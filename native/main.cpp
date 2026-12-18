#include "SDL.h"
#include "gpu.h"
#include <functional>
#include "audio.h"
#include "music_pack.h"
#include <memory>
#include "wasm3.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>
#include <utility>
#include <cstdio>
#ifdef _WIN32
#include <filesystem>
#endif
#ifdef __ANDROID__
#include <GLES3/gl3.h>
#include <jni.h>
#include <atomic>
static std::atomic<int> safe[4]{};
static void applyOrientation(int mode){
    static int applied=-1;
    if(mode==applied)return;
    auto *env=static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    if(!env)return;
    jobject activity=static_cast<jobject>(SDL_AndroidGetActivity());
    if(!activity)return;
    jclass type=env->GetObjectClass(activity);
    jmethodID set=env->GetMethodID(type,"setGameOrientation","(I)V");
    if(set)env->CallVoidMethod(activity,set,mode);
    // Wasm still fits the layout when rotation is unavailable.
    if(env->ExceptionCheck())env->ExceptionClear();
    env->DeleteLocalRef(type);
    env->DeleteLocalRef(activity);
    applied=mode;
}
extern "C" JNIEXPORT void JNICALL
Java_com_quanvu_pocketsnake_PocketActivity_setInsets(JNIEnv*,jclass,jint l,jint t,jint r,jint b){
    safe[0]=l;safe[1]=t;safe[2]=r;safe[3]=b;
}
const char* prefix="#version 300 es\nprecision highp float;\nprecision highp int;\n";
#else
#include "SDL_opengl.h"
const char* prefix="#version 330 core\n";
#define GL_LOAD(name, type) auto gl##name=reinterpret_cast<PFNGL##type##PROC>(SDL_GL_GetProcAddress("gl" #name)); if(!gl##name) throw std::runtime_error("Missing GL " #name)
#endif

static std::string base;
static std::string asset(const char* name){
    size_t n;
    char* bytes=(char*)SDL_LoadFile((base+name).c_str(),&n);
    if(!bytes)throw std::runtime_error(std::string(name)+" "+SDL_GetError());
    std::string s(bytes,n);SDL_free(bytes);return s;
}
static std::string musicAsset(int id){
    std::unique_ptr<SDL_RWops,decltype(&SDL_RWclose)> file(
        SDL_RWFromFile((base+"music.bin").c_str(),"rb"),SDL_RWclose);
    if(!file)throw std::runtime_error("Cannot open music.bin");
    char header[musicHeaderSize];
    Sint64 size=SDL_RWsize(file.get());
    MusicRange range;
    if(size<0||SDL_RWread(file.get(),header,1,sizeof header)!=sizeof header||
       !musicRange(header,sizeof header,uint64_t(size),id,range))
        throw std::runtime_error("Invalid music pack");
    std::string data(range.size,'\0');
    if(SDL_RWseek(file.get(),range.offset,RW_SEEK_SET)!=range.offset||
       SDL_RWread(file.get(),data.data(),1,data.size())!=data.size()||
       data.compare(0,4,"OggS"))
        throw std::runtime_error("Cannot read music track");
    return data;
}
static void check(M3Result r){if(r)throw std::runtime_error(r);}
struct Game {
    IM3Environment env=m3_NewEnvironment();
    IM3Runtime runtime=m3_NewRuntime(env,256*1024,nullptr);
    IM3Module module=nullptr;
    std::string wasm=asset("game.wasm");
    IM3Function loadPlayers,playersData,storageError,key,pointer,frame,sound,state,insets;
    int data,save,size;
    IM3Function find(const char* name){
        IM3Function fn;check(m3_FindFunction(&fn,runtime,name));return fn;
    }
    template<typename...Args> int result(IM3Function fn,Args...args){
        int n=0;check(m3_CallV(fn,args...));check(m3_GetResultsV(fn,&n));return n;
    }
    uint8_t* bytes(int offset,int length){
        uint32_t n;
        auto p=m3_GetMemory(runtime,&n,0);
        if(!p||offset<0||length<0||uint64_t(offset)+length>n)throw std::runtime_error("Invalid game buffer");
        return p+offset;
    }
    Game(){
        check(m3_ParseModule(env,&module,(uint8_t*)wasm.data(),uint32_t(wasm.size())));
        check(m3_LoadModule(runtime,module));
        loadPlayers=find("loadPlayers");playersData=find("playersData");storageError=find("storageError");
        key=find("key");pointer=find("pointer");frame=find("frame");
        sound=find("sound");state=find("state");
        insets=find("insets");
#ifdef __ANDROID__
        check(m3_CallV(find("touchPlatform"),1));
#else
        check(m3_CallV(find("touchPlatform"),0));
#endif
        data=result(find("buffer"));save=result(playersData);size=result(find("playersSize"));
    }
    ~Game(){m3_FreeRuntime(runtime);m3_FreeEnvironment(env);}
};
// Replace only after the complete roster has been written and closed.
static bool writePlayers(const std::string& path,const uint8_t* data,int size){
    if(path.empty())return false;
    auto tmp=path+".tmp";
    auto file=SDL_RWFromFile(tmp.c_str(),"wb");
    if(!file)return false;
    bool ok=SDL_RWwrite(file,data,size,1)==1;
    if(SDL_RWclose(file)||!ok)return false;
#ifdef _WIN32
    std::error_code error;
    std::filesystem::rename(std::filesystem::u8path(tmp),std::filesystem::u8path(path),error);
    return !error;
#else
    return std::rename(tmp.c_str(),path.c_str())==0;
#endif
}
static int binding(SDL_Keycode k,int screen,bool editing){
    if(editing){
        if(k>=SDLK_a&&k<=SDLK_z)return 100+'A'+k-SDLK_a;
        if((k>=SDLK_0&&k<=SDLK_9)||k==SDLK_SPACE||k==SDLK_MINUS)return 100+k;
        if(k==SDLK_BACKSPACE)return 67;
    }else if(screen==12){
        if(k==SDLK_n)return 63;
        if(k==SDLK_e)return 64;
        if(k==SDLK_DELETE)return 65;
    }
    switch(k){
        case SDLK_w: case SDLK_UP:return 1;
        case SDLK_d: case SDLK_RIGHT:return 2;
        case SDLK_s: case SDLK_DOWN:return 3;
        case SDLK_a: case SDLK_LEFT:return 4;
        case SDLK_RETURN:return 5;
        case SDLK_ESCAPE:case SDLK_AC_BACK:return 6;
        case SDLK_SPACE:return 7;
        case SDLK_m:return 8;
        case SDLK_b:return 11;
        case SDLK_h:return 12;
        case SDLK_c:return 83;
        case SDLK_q:return 22;
        case SDLK_l:return 23;
        case SDLK_o:return 33;
        case SDLK_p:return 62;
        default:return 0;
    }
}
struct Audio {
    AudioMixer mixer;
    SDL_AudioDeviceID dev=0;
    int track=0,musicLevel=-1,sfxLevel=-1;
    bool hidden=false;

    static void SDLCALL render(void* data,Uint8* out,int bytes){
        static_cast<AudioMixer*>(data)->render(reinterpret_cast<float*>(out),bytes/(2*sizeof(float)));
    }
    void open(){
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0)return;
        SDL_AudioSpec spec={};
        spec.freq=44100;spec.channels=2;spec.format=AUDIO_F32SYS;spec.samples=512;
        spec.callback=render;spec.userdata=&mixer;
        dev=SDL_OpenAudioDevice(nullptr,0,&spec,nullptr,0);
        if(!dev)return;
        if(!mixer.loadEffects(asset("audio.bin")))throw std::runtime_error("Invalid audio bank");
        SDL_PauseAudioDevice(dev,0);
    }
    ~Audio(){if(dev)SDL_CloseAudioDevice(dev);}
    void background(bool value){
        hidden=value;
        if(!dev)return;
        SDL_PauseAudioDevice(dev,value?1:0);
        if(hidden){
            SDL_LockAudioDevice(dev);
            mixer.stopEffects();
            SDL_UnlockAudioDevice(dev);
        }
    }
    void frame(Game& game){
        int id=game.result(game.state,11);
        if(id<0||id>12)id=0;
        int volume=game.result(game.state,14),sfx=game.result(game.state,15);
        if(dev&&(musicLevel!=volume||sfxLevel!=sfx)){
            musicLevel=volume;sfxLevel=sfx;
            SDL_LockAudioDevice(dev);
            mixer.setVolume(volume,sfx);
            SDL_UnlockAudioDevice(dev);
        }
        if(dev&&id!=track){
            std::string data;
            if(id)data=musicAsset(id);
            SDL_LockAudioDevice(dev);
            if(id)mixer.music(std::move(data));
            else mixer.stopMusic();
            SDL_UnlockAudioDevice(dev);
            track=id;
        }
        while(int fx=game.result(game.sound)){
            if(!dev||!sfxLevel||hidden)continue;
            SDL_LockAudioDevice(dev);
            mixer.effect(fx);
            SDL_UnlockAudioDevice(dev);
        }
    }
};
#ifdef __ANDROID__
constexpr int hostId=2;
#else
constexpr int hostId=1;
#endif
struct Display{
    SDL_Window* win=nullptr;
    SDL_GLContext ctx=nullptr;
    std::unique_ptr<NativeGPU> gpu;
    std::function<void(uint8_t*,int,int,int,int)> gl;
    void close(){
        gpu.reset();gl={};
        if(ctx){SDL_GL_DeleteContext(ctx);ctx=nullptr;}
        if(win){SDL_DestroyWindow(win);win=nullptr;}
    }
    ~Display(){close();}
    void open(int flags,int x,int y,int w,int h,int id,const std::string& atlas){
        close();
        if(id==1)flags|=SDL_WINDOW_OPENGL;
#ifdef __ANDROID__
        else flags|=SDL_WINDOW_VULKAN;
#endif
        win=SDL_CreateWindow("Pocket Snake",x,y,w,h,flags);
        if(!win)throw std::runtime_error(SDL_GetError());
        if(id==2){
            gpu=std::make_unique<NativeGPU>(win,atlas,asset("scene.wgsl"));
            return;
        }
        ctx=SDL_GL_CreateContext(win);
        if(!ctx)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetSwapInterval(1);
        setupGL(atlas);
    }
    void setupGL(const std::string& atlas){
#ifndef __ANDROID__
        GL_LOAD(CreateShader,CREATESHADER); GL_LOAD(ShaderSource,SHADERSOURCE);
        GL_LOAD(CompileShader,COMPILESHADER); GL_LOAD(GetShaderiv,GETSHADERIV);
        GL_LOAD(GetShaderInfoLog,GETSHADERINFOLOG); GL_LOAD(CreateProgram,CREATEPROGRAM);
        GL_LOAD(AttachShader,ATTACHSHADER); GL_LOAD(LinkProgram,LINKPROGRAM);
        GL_LOAD(GetProgramiv,GETPROGRAMIV); GL_LOAD(UseProgram,USEPROGRAM);
        GL_LOAD(GenVertexArrays,GENVERTEXARRAYS); GL_LOAD(BindVertexArray,BINDVERTEXARRAY);
        GL_LOAD(GenBuffers,GENBUFFERS); GL_LOAD(BindBuffer,BINDBUFFER);
        GL_LOAD(BufferData,BUFFERDATA); GL_LOAD(EnableVertexAttribArray,ENABLEVERTEXATTRIBARRAY);
        GL_LOAD(VertexAttribPointer,VERTEXATTRIBPOINTER); GL_LOAD(VertexAttribDivisor,VERTEXATTRIBDIVISOR);
        GL_LOAD(DrawArraysInstanced,DRAWARRAYSINSTANCED);
#endif
        auto shader=[&](GLenum type,const char* name){
            GLuint id=glCreateShader(type);auto s=asset(name);const char* sources[]={prefix,s.c_str()};
            glShaderSource(id,2,sources,nullptr);glCompileShader(id);
            int ok;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
            if(!ok){char msg[2048]={};glGetShaderInfoLog(id,sizeof(msg),nullptr,msg);throw std::runtime_error(msg);}
            return id;
        };
        GLuint scene;
        glGenTextures(1,&scene);glBindTexture(GL_TEXTURE_2D,scene);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        int sceneW=0,sceneH=0;
        GLuint program=glCreateProgram(),vao,buf,tex;
        glAttachShader(program,shader(GL_VERTEX_SHADER,"scene.vert"));
        glAttachShader(program,shader(GL_FRAGMENT_SHADER,"scene.frag"));glLinkProgram(program);
        int ok;glGetProgramiv(program,GL_LINK_STATUS,&ok);
        if(!ok)throw std::runtime_error("Link failed");
        glUseProgram(program);glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        glGenBuffers(1,&buf);glBindBuffer(GL_ARRAY_BUFFER,buf);
        for(int k=0;k<3;k++){
            glEnableVertexAttribArray(k);glVertexAttribPointer(k,4,GL_FLOAT,GL_FALSE,48,(void*)(uintptr_t)(16*k));
            glVertexAttribDivisor(k,1);
        }
        glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1024,1024,0,GL_RGBA,GL_UNSIGNED_BYTE,atlas.data());
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

        gl=[=](uint8_t* data,int n,int split,int w,int h)mutable{
            glViewport(0,0,w,h);
            auto draw=[&](int first,int amount){
                if(!amount)return;
                glBufferData(GL_ARRAY_BUFFER,amount*48,data+first*48,GL_STREAM_DRAW);
                glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,amount);
            };
            draw(0,split);
            if(split<n){
                glBindTexture(GL_TEXTURE_2D,scene);
                if(w!=sceneW||h!=sceneH){
                    sceneW=w;sceneH=h;
                    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,nullptr);
                }
                glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
                draw(split,1);
                glBindTexture(GL_TEXTURE_2D,tex);
                draw(split+1,n-split-1);
            }

        };
    }
};

static int run(bool smoke,bool smokeGPU,bool smokeHigh){
#ifdef _WIN32
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS,"permonitorv2");
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_SCALING,"1");
#endif
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS,"0");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)!=0)throw std::runtime_error(SDL_GetError());
    int flags=SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI;
#ifdef __ANDROID__
    flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#else
    char* root=SDL_GetBasePath();if(root){base=root;SDL_free(root);}
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
#endif
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    if(smoke)flags|=SDL_WINDOW_HIDDEN;
    int initialW=1152,initialH=648;
#ifdef _WIN32
    SDL_Rect work;
    if(!smoke&&SDL_GetDisplayUsableBounds(0,&work)==0){
        float fit=std::min(1.f,std::min(.9f*work.w/initialW,.86f*work.h/initialH));
        initialW=int(initialW*fit);initialH=int(initialH*fit);
    }
#endif
    Game game;
    std::string savePath;
    std::vector<uint8_t> prior(game.size);
    int loaded=0;
    if(!smoke){
        char* path=SDL_GetPrefPath("PocketSnake","PocketSnake");
        if(path){savePath=std::string(path)+"profile.bin";SDL_free(path);}
        if(!savePath.empty())if(auto f=SDL_RWFromFile(savePath.c_str(),"rb")){
            auto size=SDL_RWsize(f);
            auto n=SDL_RWread(f,prior.data(),1,game.size);
            SDL_RWclose(f);
            if(!n||size!=Sint64(n))throw std::runtime_error("Cannot read player data");
            loaded=int(n);
            std::memcpy(game.bytes(game.save,game.size),prior.data(),n);
        }
    }
    if(smoke){
        // Isolated v2 profile with enough fruit for the first paid revival.
        const int32_t fixture[]={2,5,0,0,1,1,0,0,0,0,0,0,1};
        loaded=sizeof(fixture);
        std::memcpy(game.bytes(game.save,game.size),fixture,loaded);
    }
    if(!game.result(game.loadPlayers,smoke?123:int(SDL_GetPerformanceCounter()),loaded))
        throw std::runtime_error("Invalid player data. Original save preserved.");
    if(loaded!=game.size)std::fill(prior.begin(),prior.end(),0);
    Uint32 retrySave=0;
    auto persist=[&](){
        if(smoke||(retrySave&&!SDL_TICKS_PASSED(SDL_GetTicks(),retrySave)))return;
        auto current=game.bytes(game.result(game.playersData),game.size);
        if(!std::memcmp(prior.data(),current,game.size))return;
        bool ok=writePlayers(savePath,current,game.size);
        if(ok)std::memcpy(prior.data(),current,game.size);
        retrySave=ok?0:SDL_GetTicks()+2000;
        check(m3_CallV(game.storageError,ok?0:1));
    };
    std::string prefPath=savePath.empty()?"":savePath+".renderer";
    int preferred=smokeGPU?2:1;
    if(!prefPath.empty())if(auto f=SDL_RWFromFile(prefPath.c_str(),"rb")){
        unsigned char value=0;SDL_RWread(f,&value,1,1);SDL_RWclose(f);
        if(value==2)preferred=2;
    }
    const auto atlas=asset("atlas.bin");
    if(atlas.size()!=1024*1024*4)throw std::runtime_error("Incomplete atlas");
    Display display;
    auto report=game.find("renderer");
    int active=0;
    auto selectRenderer=[&](int id,int unavailable){
        int x=SDL_WINDOWPOS_CENTERED,y=SDL_WINDOWPOS_CENTERED;
        if(display.win){
            SDL_GetWindowSize(display.win,&initialW,&initialH);
            SDL_GetWindowPosition(display.win,&x,&y);
        }
        try{
            display.open(flags,x,y,initialW,initialH,id,atlas);
        }catch(const std::exception& error){
            SDL_Log("Renderer %d failed: %s",id,error.what());
            if(smokeGPU||unavailable)throw;
            unavailable=id;id=3-id;
            display.open(flags,x,y,initialW,initialH,id,atlas);
        }
        active=id;
        check(m3_CallV(report,hostId,active,unavailable));
    };
    selectRenderer(preferred,0);
    check(m3_CallV(game.find("launch"),0));
    bool remember=false;
    Audio audio;
    if(!smoke)audio.open();
    bool running=true;
    int index=0,probePosition=0;
    Uint64 arenaTime=0;
    auto cpuSample=game.find("cpuSample");
    Uint32 last=SDL_GetTicks();
    while(running){
        SDL_Window *win=display.win;
        SDL_Event e;
        int w,h;SDL_GetWindowSize(win,&w,&h);
        while(SDL_PollEvent(&e)){
            switch(e.type){
            case SDL_QUIT:case SDL_APP_TERMINATING:retrySave=0;persist();running=false;break;
            case SDL_APP_WILLENTERBACKGROUND:
                retrySave=0;persist();audio.background(true);check(m3_CallV(game.key,20));break;
            case SDL_APP_DIDENTERFOREGROUND:audio.background(false);break;
            case SDL_WINDOWEVENT:
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)check(m3_CallV(game.key,20));
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST||e.window.event==SDL_WINDOWEVENT_MINIMIZED)
                    audio.background(true);
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED||e.window.event==SDL_WINDOWEVENT_RESTORED)
                    audio.background(false);
                if(e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)SDL_GetWindowSize(win,&w,&h);
                break;
            case SDL_KEYUP:case SDL_KEYDOWN:{
                int a=binding(e.key.keysym.sym,game.result(game.state,0),game.result(game.state,20)!=0);
                if(a&&!e.key.repeat)check(m3_CallV(game.key,e.type==SDL_KEYUP?-a:a));
                break;
            }
            case SDL_FINGERDOWN:case SDL_FINGERMOTION:case SDL_FINGERUP:
                check(m3_CallV(game.pointer,e.type==SDL_FINGERDOWN?0:e.type==SDL_FINGERUP?2:1,e.tfinger.x,e.tfinger.y));
                break;
            case SDL_MOUSEBUTTONDOWN:case SDL_MOUSEBUTTONUP:
                if(w&&h&&e.button.button==SDL_BUTTON_LEFT)
                    check(m3_CallV(game.pointer,e.type==SDL_MOUSEBUTTONDOWN?0:2,float(e.button.x)/w,float(e.button.y)/h));
                break;
            case SDL_MOUSEMOTION:
                if(w&&h&&(e.motion.state&SDL_BUTTON_LMASK))
                    check(m3_CallV(game.pointer,1,float(e.motion.x)/w,float(e.motion.y)/h));
                break;
            }
        }
        persist();
        SDL_GetWindowSizeInPixels(win,&w,&h);
        if(w<1||h<1){SDL_Delay(40);continue;}
#ifdef __ANDROID__
        applyOrientation(game.result(game.state,25));
        check(m3_CallV(game.insets,safe[0].load(),safe[1].load(),safe[2].load(),safe[3].load()));
#endif
        Uint32 now=SDL_GetTicks();int dt=int(now-last);last=now;
        Uint64 start=SDL_GetPerformanceCounter();
        int n=game.result(game.frame,smoke?(index<96?100:16):dt,w,h);
        if(!smoke)check(m3_CallV(cpuSample,float(1000.*(SDL_GetPerformanceCounter()-start)/SDL_GetPerformanceFrequency())));
        if(smoke&&index>=96&&index<346)arenaTime+=SDL_GetPerformanceCounter()-start;
        if(n<1||n>4096)throw std::runtime_error("Invalid instance count");
        auto data=game.bytes(game.data,n*48);
        int split=0;
        for(;split<n;++split){
            float material;
            std::memcpy(&material,data+split*48+24,sizeof(material));
            if(material==-28)break;
        }
        if(display.gpu){
            if(!display.gpu->draw(data,n,split,w,h)){
                if(smokeGPU)throw std::runtime_error("WebGPU draw failed");
                selectRenderer(1,2);remember=true;last=SDL_GetTicks();continue;
            }
        }else display.gl(data,n,split,w,h);
        if(remember&&!prefPath.empty()){
            if(auto f=SDL_RWFromFile(prefPath.c_str(),"wb")){
                unsigned char id=static_cast<unsigned char>(active);
                SDL_RWwrite(f,&id,1,1);SDL_RWclose(f);
            }
            remember=false;
        }
        if(smoke){
            if(index==0){
                if(!display.gpu){
                    std::vector<uint8_t> capture(w*h*4);
                    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,capture.data());
                    SDL_RWops* out=SDL_RWFromFile("preview.rgba","wb");
                    if(!out)throw std::runtime_error("Cannot write preview");
                    SDL_RWwrite(out,capture.data(),capture.size(),1);SDL_RWclose(out);
                }
                for(int a:{62,63,165,5,62,1,5})check(m3_CallV(game.key,a));
                if(game.result(game.state,21)!=2||game.result(game.state,22)!=0)
                    throw std::runtime_error("Player switch failed");
                // Smoke mode uses an isolated profile. Exercise options and
                // the lit materials without touching the player's settings.
                for(int a:{11,34,4,5,6})check(m3_CallV(game.key,a));
                if(!game.result(game.state,24))throw std::runtime_error("Shop Square failed");
                for(int a:{11,34,2,5,6})check(m3_CallV(game.key,a));
                if(game.result(game.state,24))throw std::runtime_error("Shop Pocket failed");
                for(int a:{33,79,79})check(m3_CallV(game.key,a));
                if(game.result(game.state,25)!=2)throw std::runtime_error("Portrait option failed");
                for(int a:{79,6})check(m3_CallV(game.key,a));
                for(int a:{33,40,32,3,5,36,6})check(m3_CallV(game.key,a));
                if(game.result(game.state,11)!=2||game.result(game.state,14)!=70||game.result(game.state,15)!=0)
                    throw std::runtime_error("Options failed");
                check(m3_CallV(game.key,33));check(m3_CallV(game.key,36));check(m3_CallV(game.key,6));
                // Equip 3D Pocket for the Rewind and Arena render passes.
                for(int a:{11,34,2,5,6})check(m3_CallV(game.key,a));
                if(game.result(game.state,24))throw std::runtime_error("3D Pocket failed");
                check(m3_CallV(game.pointer,0,.5,185./270.));
                if(game.result(game.state,0)!=3)throw std::runtime_error("Play button failed");
                check(m3_CallV(game.key,2));
            }
            if(smokeGPU&&index==16){
                probePosition=game.result(game.state,5);
                for(int a:{33,60})check(m3_CallV(game.key,a));
            }
            if(smokeGPU&&(index==17||index==18)){
                if(active!=index-16||game.result(game.state,0)!=11||game.result(game.state,5)!=probePosition)
                    throw std::runtime_error("Live API switch failed");
                check(m3_CallV(game.key,index==17?61:6));
            }
            if(index==76){
                if(game.result(game.state,0)!=6||game.result(game.state,2)<1||(!display.gpu&&glGetError()!=GL_NO_ERROR))
                    throw std::runtime_error("Rewind crash pass failed");
                check(m3_CallV(game.key,7));
                if(game.result(game.state,0)!=7||game.result(game.state,27)!=10)
                    throw std::runtime_error("Paid rewind failed");
            }
            if(index==95){
                check(m3_CallV(game.key,20));check(m3_CallV(game.key,21));
                if(smokeHigh)for(int a:{33,88,92,6,6})check(m3_CallV(game.key,a));
                check(m3_CallV(game.key,2));check(m3_CallV(game.key,26));check(m3_CallV(game.key,5));
                if(game.result(game.state,6)!=(smokeHigh?1001:101)||game.result(game.state,8)!=2)
                    throw std::runtime_error("Arena population or difficulty failed");
                check(m3_CallV(game.key,2));
            }
            if(index>=96&&index<346&&game.result(game.state,0)==6){
                check(m3_CallV(game.key,5));check(m3_CallV(game.key,2));
            }
            if(index==150){
                // Exercise the Low-poly materials in both rendering backends.
                for(int a:{33,99,6})check(m3_CallV(game.key,a));
            }
            if(index==218){
                // Check the 2D sprite path in the second half of the smoke run.
                for(int a:{33,39,6})check(m3_CallV(game.key,a));
            }
            if(index==345)check(m3_CallV(game.key,23));
            if(index==346)check(m3_CallV(game.key,4));
            if(++index==348){
                if(game.result(game.state,0)!=10||game.result(game.state,9)!=(smokeHigh?99:9)||(!display.gpu&&glGetError()!=GL_NO_ERROR))
                    throw std::runtime_error("Leaderboard failed");
                if(auto log=SDL_RWFromFile("arena-ms.txt","wb")){
                    std::string ms=std::to_string(1000.*arenaTime/SDL_GetPerformanceFrequency()/250.);
                    SDL_RWwrite(log,ms.data(),1,ms.size());SDL_RWclose(log);
                }
                running=false;
            }
        }
        if(!display.gpu)SDL_GL_SwapWindow(win);
        int request=game.result(game.state,18);
        if(request==1||request==2){
            selectRenderer(request,0);
            remember=true;last=SDL_GetTicks();
        }
        audio.frame(game);
        persist();
        if(SDL_GetTicks()==now)SDL_Delay(1);
    }
    if(smoke&&index!=348)throw std::runtime_error("Smoke run ended early");
    return 0;
}
int SDL_main(int argc,char** argv){
    bool smokeGPU=argc>1&&!std::strcmp(argv[1],"--smoke-gpu");
    bool smokeHigh=argc>1&&!std::strcmp(argv[1],"--smoke-high");
    bool smoke=smokeGPU||smokeHigh||(argc>1&&!std::strcmp(argv[1],"--smoke"));
    try {int result=run(smoke,smokeGPU,smokeHigh);SDL_Quit();return result;}
    catch(const std::exception& e){
        if(smoke){if(auto f=SDL_RWFromFile("smoke-error.txt","wb")){
            SDL_RWwrite(f,e.what(),1,std::strlen(e.what()));SDL_RWclose(f);
        }}else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Pocket Snake",e.what(),nullptr);
        SDL_Quit();return 1;
    }
}

