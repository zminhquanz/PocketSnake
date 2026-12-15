#include "gpu.h"
#include "SDL_syswm.h"
#include <webgpu/wgpu.h>
#include <atomic>
#include <stdexcept>
#include <cstring>

namespace {
WGPUStringView str(const char* s){return {s,std::strlen(s)};}
void require(bool ok,const char* what){
    if(!ok)throw std::runtime_error(what);
}
template<typename T,void(*release)(T)> struct Handle {
    T value=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    void operator=(T next){if(value)release(value);value=next;}
    operator T() const{return value;}
    ~Handle(){if(value)release(value);}
};
#define RESOURCE(type) Handle<WGPU##type,wgpu##type##Release>
}

struct NativeGPU::Impl {
    std::atomic<bool> failed{false};
    RESOURCE(Instance) instance;
    RESOURCE(Surface) surface;
    RESOURCE(Adapter) adapter;
    RESOURCE(Device) device;
    RESOURCE(Queue) queue;
    RESOURCE(RenderPipeline) pipeline;
    RESOURCE(BindGroupLayout) layout;
    RESOURCE(Buffer) instances;
    RESOURCE(Texture) atlas,world;
    RESOURCE(BindGroup) sprites,worldGroup;
    WGPUSurfaceConfiguration config=WGPU_SURFACE_CONFIGURATION_INIT;
    bool configured=false;

    ~Impl(){
        if(device)wgpuDevicePoll(device,true,nullptr);
        if(configured)wgpuSurfaceUnconfigure(surface);
    }

    void open(SDL_Window* window){
        SDL_SysWMinfo wm{};
        SDL_VERSION(&wm.version);
        require(SDL_GetWindowWMInfo(window,&wm)==SDL_TRUE,"No SDL native window");
        WGPUInstanceExtras extras{};
        extras.chain.sType=static_cast<WGPUSType>(WGPUSType_InstanceExtras);
        extras.backends=WGPUInstanceBackend_Vulkan;
#ifdef __ANDROID__
        WGPUSurfaceSourceAndroidNativeWindow src=WGPU_SURFACE_SOURCE_ANDROID_NATIVE_WINDOW_INIT;
        src.window=wm.info.android.window;
#else
        extras.backends|=WGPUInstanceBackend_DX12;
        extras.dx12ShaderCompiler=WGPUDx12Compiler_Fxc;
        WGPUSurfaceSourceWindowsHWND src=WGPU_SURFACE_SOURCE_WINDOWS_HWND_INIT;
        src.hinstance=wm.info.win.hinstance;src.hwnd=wm.info.win.window;
#endif
        WGPUInstanceDescriptor desc=WGPU_INSTANCE_DESCRIPTOR_INIT;
        desc.nextInChain=&extras.chain;
        instance=wgpuCreateInstance(&desc);
        require(instance,"WebGPU instance creation failed");
        WGPUSurfaceDescriptor sd=WGPU_SURFACE_DESCRIPTOR_INIT;
        sd.nextInChain=&src.chain;
        surface=wgpuInstanceCreateSurface(instance,&sd);
        require(surface,"WebGPU surface creation failed");

        // The pinned wgpu-native implementation completes both requests inline.
        WGPURequestAdapterOptions options=WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
        options.compatibleSurface=surface;
        WGPURequestAdapterCallbackInfo ac=WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
        ac.mode=WGPUCallbackMode_AllowSpontaneous;
        ac.userdata1=this;
        ac.callback=[](WGPURequestAdapterStatus status,WGPUAdapter a,WGPUStringView,void* ctx,void*){
            if(status==WGPURequestAdapterStatus_Success)static_cast<Impl*>(ctx)->adapter=a;
        };
        wgpuInstanceRequestAdapter(instance,&options,ac);
        require(adapter,"No compatible WebGPU adapter");
        WGPUDeviceDescriptor dd=WGPU_DEVICE_DESCRIPTOR_INIT;
        dd.uncapturedErrorCallbackInfo.userdata1=this;
        dd.uncapturedErrorCallbackInfo.callback=[](WGPUDevice const*,WGPUErrorType,WGPUStringView msg,void* ctx,void*){
            SDL_Log("WebGPU error: %.*s",int(msg.length),msg.data);
            static_cast<Impl*>(ctx)->failed=true;
        };
        dd.deviceLostCallbackInfo.mode=WGPUCallbackMode_AllowSpontaneous;
        dd.deviceLostCallbackInfo.userdata1=this;
        dd.deviceLostCallbackInfo.callback=[](WGPUDevice const*,WGPUDeviceLostReason,WGPUStringView,void* ctx,void*){
            static_cast<Impl*>(ctx)->failed=true;
        };
        WGPURequestDeviceCallbackInfo dc=WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
        dc.mode=WGPUCallbackMode_AllowSpontaneous;dc.userdata1=this;
        dc.callback=[](WGPURequestDeviceStatus status,WGPUDevice d,WGPUStringView,void* ctx,void*){
            if(status==WGPURequestDeviceStatus_Success)static_cast<Impl*>(ctx)->device=d;
        };
        wgpuAdapterRequestDevice(adapter,&dd,dc);
        require(device,"WebGPU device creation failed");
        queue=wgpuDeviceGetQueue(device);
        WGPUSurfaceCapabilities caps=WGPU_SURFACE_CAPABILITIES_INIT;
        require(wgpuSurfaceGetCapabilities(surface,adapter,&caps)==WGPUStatus_Success,"Unsupported surface");
        config.device=device;
        config.usage=WGPUTextureUsage_RenderAttachment;
        config.presentMode=WGPUPresentMode_Fifo;
        if(caps.alphaModeCount)config.alphaMode=caps.alphaModes[0];
        for(size_t i=0;i<caps.formatCount;i++){
            auto f=caps.formats[i];
            if(f==WGPUTextureFormat_BGRA8Unorm||f==WGPUTextureFormat_RGBA8Unorm){
                config.format=f;break;
            }
        }
        wgpuSurfaceCapabilitiesFreeMembers(caps);
        require(config.format!=WGPUTextureFormat_Undefined,"No compatible WebGPU color format");
    }

    WGPUBindGroup textureGroup(WGPUTexture texture){
        RESOURCE(TextureView) view;
        view=wgpuTextureCreateView(texture,nullptr);
        WGPUBindGroupEntry entry=WGPU_BIND_GROUP_ENTRY_INIT;
        entry.binding=0;entry.textureView=view;
        WGPUBindGroupDescriptor desc=WGPU_BIND_GROUP_DESCRIPTOR_INIT;
        desc.layout=layout;desc.entryCount=1;desc.entries=&entry;
        return wgpuDeviceCreateBindGroup(device,&desc);
    }

    void init(const std::string& pixels,const std::string& shader){
        WGPUShaderSourceWGSL source=WGPU_SHADER_SOURCE_WGSL_INIT;
        source.code={shader.data(),shader.size()};
        WGPUShaderModuleDescriptor sm=WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
        sm.nextInChain=&source.chain;
        RESOURCE(ShaderModule) module;
        module=wgpuDeviceCreateShaderModule(device,&sm);
        require(module&&!failed,"WGSL compilation failed");
        WGPUVertexAttribute attrs[3]{};
        for(int i=0;i<3;i++){
            attrs[i].format=WGPUVertexFormat_Float32x4;
            attrs[i].offset=i*16;attrs[i].shaderLocation=i;
        }
        WGPUVertexBufferLayout vb=WGPU_VERTEX_BUFFER_LAYOUT_INIT;
        vb.arrayStride=48;vb.stepMode=WGPUVertexStepMode_Instance;
        vb.attributeCount=3;vb.attributes=attrs;
        WGPUBlendState blend=WGPU_BLEND_STATE_INIT;
        blend.color.srcFactor=WGPUBlendFactor_SrcAlpha;
        blend.color.dstFactor=WGPUBlendFactor_OneMinusSrcAlpha;
        WGPUColorTargetState target=WGPU_COLOR_TARGET_STATE_INIT;
        target.format=config.format;target.blend=&blend;
        WGPUFragmentState fragment=WGPU_FRAGMENT_STATE_INIT;
        fragment.module=module;fragment.entryPoint=str("fs");
        fragment.targetCount=1;fragment.targets=&target;
        WGPURenderPipelineDescriptor pd=WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
        pd.vertex.module=module;pd.vertex.entryPoint=str("vs");
        pd.vertex.bufferCount=1;pd.vertex.buffers=&vb;
        pd.primitive.topology=WGPUPrimitiveTopology_TriangleStrip;
        pd.fragment=&fragment;
        pipeline=wgpuDeviceCreateRenderPipeline(device,&pd);
        require(pipeline&&!failed,"WebGPU pipeline failed");
        layout=wgpuRenderPipelineGetBindGroupLayout(pipeline,0);
        WGPUBufferDescriptor buffer=WGPU_BUFFER_DESCRIPTOR_INIT;
        buffer.size=4096*48;buffer.usage=WGPUBufferUsage_Vertex|WGPUBufferUsage_CopyDst;
        instances=wgpuDeviceCreateBuffer(device,&buffer);
        WGPUTextureDescriptor td=WGPU_TEXTURE_DESCRIPTOR_INIT;
        td.format=WGPUTextureFormat_RGBA8Unorm;td.size={1024,1024,1};
        td.usage=WGPUTextureUsage_TextureBinding|WGPUTextureUsage_CopyDst;
        atlas=wgpuDeviceCreateTexture(device,&td);
        WGPUTexelCopyTextureInfo dst=WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        dst.texture=atlas;
        WGPUTexelCopyBufferLayout bytes=WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
        bytes.bytesPerRow=4096;bytes.rowsPerImage=1024;
        wgpuQueueWriteTexture(queue,&dst,pixels.data(),pixels.size(),&bytes,&td.size);
        sprites=textureGroup(atlas);
        require(!failed,"WebGPU upload failed");
    }

    void pass(WGPUCommandEncoder encoder,WGPUTexture dst,int first,int end,bool post){
        RESOURCE(TextureView) view;
        view=wgpuTextureCreateView(dst,nullptr);
        WGPURenderPassColorAttachment color=WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
        color.view=view;color.loadOp=WGPULoadOp_Clear;color.storeOp=WGPUStoreOp_Store;
        color.clearValue={0,0,0,1};
        WGPURenderPassDescriptor desc=WGPU_RENDER_PASS_DESCRIPTOR_INIT;
        desc.colorAttachmentCount=1;desc.colorAttachments=&color;
        RESOURCE(RenderPassEncoder) pass;
        pass=wgpuCommandEncoderBeginRenderPass(encoder,&desc);
        wgpuRenderPassEncoderSetPipeline(pass,pipeline);
        wgpuRenderPassEncoderSetVertexBuffer(pass,0,instances,0,4096*48);
        if(post){
            wgpuRenderPassEncoderSetBindGroup(pass,0,worldGroup,0,nullptr);
            wgpuRenderPassEncoderDraw(pass,4,1,0,first++);
        }
        wgpuRenderPassEncoderSetBindGroup(pass,0,sprites,0,nullptr);
        if(end>first)wgpuRenderPassEncoderDraw(pass,4,end-first,0,first);
        wgpuRenderPassEncoderEnd(pass);
    }

    bool render(const void* data,int count,int split,unsigned w,unsigned h){
        if(failed)return false;
        if(!configured||config.width!=w||config.height!=h){
            worldGroup=nullptr;world=nullptr;
            config.width=w;config.height=h;
            wgpuSurfaceConfigure(surface,&config);
            if(failed)return false;
            configured=true;
        }
        WGPUSurfaceTexture out=WGPU_SURFACE_TEXTURE_INIT;
        wgpuSurfaceGetCurrentTexture(surface,&out);
        RESOURCE(Texture) frame;
        frame=out.texture;
        if(out.status==WGPUSurfaceGetCurrentTextureStatus_Timeout)return true;
        if(out.status==WGPUSurfaceGetCurrentTextureStatus_Outdated){config.width=0;return true;}
        if(!frame||(out.status!=WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal&&
                    out.status!=WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal))return false;
        wgpuQueueWriteBuffer(queue,instances,0,data,count*48);
        RESOURCE(CommandEncoder) encoder;
        encoder=wgpuDeviceCreateCommandEncoder(device,nullptr);
        if(split<count){
            // Avoid requiring COPY_SRC swapchains on Android. Render the world
            // into a texture only during the distortion pass.
            if(!world){
                WGPUTextureDescriptor td=WGPU_TEXTURE_DESCRIPTOR_INIT;
                td.size={w,h,1};td.format=config.format;
                td.usage=WGPUTextureUsage_RenderAttachment|WGPUTextureUsage_TextureBinding;
                world=wgpuDeviceCreateTexture(device,&td);
                worldGroup=textureGroup(world);
            }
            pass(encoder,world,0,split,false);
            pass(encoder,frame,split,count,true);
        }else pass(encoder,frame,0,count,false);
        RESOURCE(CommandBuffer) commands;
        commands=wgpuCommandEncoderFinish(encoder,nullptr);
        wgpuQueueSubmit(queue,1,&commands.value);
        return wgpuSurfacePresent(surface)==WGPUStatus_Success&&!failed;
    }
};
#undef RESOURCE

NativeGPU::NativeGPU(SDL_Window* w,const std::string& atlas,const std::string& wgsl):impl(new Impl){
    impl->open(w);impl->init(atlas,wgsl);
}
NativeGPU::~NativeGPU()=default;
bool NativeGPU::draw(const void* data,int count,int split,int width,int height){
    return impl->render(data,count,split,width,height);
}
