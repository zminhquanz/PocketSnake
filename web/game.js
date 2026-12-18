import {gameAudio} from './audio.js';
let canvas=document.querySelector('canvas');
const message=document.querySelector('p');
const fetchAsset=async (name,binary=false)=>{
  const response=await fetch(name);
  if(!response.ok)throw Error('Cannot load '+name);
  return binary?response.arrayBuffer():response.text();
};

// -28 samples the completed world image once, before the HUD is drawn.
function distortionIndex(bytes,n){
  const data=new Float32Array(bytes.buffer,bytes.byteOffset,n*12);
  for(let i=0;i<n;i++)if(data[i*12+6]===-28)return i;
  return n;
}
async function gpuRenderer(atlas,target=canvas,lost=()=>{}){
  const adapter=await navigator.gpu?.requestAdapter();
  if(!adapter)throw Error('WebGPU unavailable');
  const device=await adapter.requestDevice();
  try{
    const format=navigator.gpu.getPreferredCanvasFormat();
    const module=device.createShaderModule({code:await fetchAsset('scene.wgsl')});
    const blend={operation:'add',srcFactor:'src-alpha',dstFactor:'one-minus-src-alpha'};
    const pipeline=await device.createRenderPipelineAsync({
      layout:'auto',primitive:{topology:'triangle-strip'},
      vertex:{module,entryPoint:'vs',buffers:[
        {arrayStride:48,stepMode:'instance',attributes:[0,1,2].map(i=>({
          shaderLocation:i,offset:i*16,format:'float32x4'
        }))}
      ]},
      fragment:{module,entryPoint:'fs',targets:[{format,blend:{color:blend,alpha:{}}}]}
    });
    const texture=device.createTexture({size:[1024,1024],format:'rgba8unorm',
      usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST});
    device.queue.writeTexture({texture},atlas,{bytesPerRow:4096},[1024,1024]);
    const group=device.createBindGroup({layout:pipeline.getBindGroupLayout(0),
      entries:[{binding:0,resource:texture.createView()}]});
    const buffer=device.createBuffer({size:4096*48,usage:GPUBufferUsage.VERTEX|GPUBufferUsage.COPY_DST});
    const ctx=target.getContext('webgpu');
    ctx.configure({device,format,alphaMode:'opaque',usage:GPUTextureUsage.RENDER_ATTACHMENT|GPUTextureUsage.COPY_SRC});
    let scene,sceneGroup;
    let disposed=false;
    device.lost.then(()=>{if(!disposed)lost(target)});
    target.dataset.backend='WebGPU';
    const draw=(bytes,n)=>{
      device.queue.writeBuffer(buffer,0,bytes);
      const encoder=device.createCommandEncoder();
      const screen=ctx.getCurrentTexture(),view=screen.createView();
      const i=distortionIndex(bytes,n);
      const pass=encoder.beginRenderPass({colorAttachments:[{view,
        clearValue:[0,0,0,1],loadOp:'clear',storeOp:'store'}]});
      pass.setPipeline(pipeline);pass.setBindGroup(0,group);pass.setVertexBuffer(0,buffer);
      pass.draw(4,i);pass.end();
      if(i<n){
        const size=[target.width,target.height];
        if(!scene||scene.width!==size[0]||scene.height!==size[1]){
          scene?.destroy();
          scene=device.createTexture({size,format,usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST});
          sceneGroup=device.createBindGroup({layout:pipeline.getBindGroupLayout(0),
            entries:[{binding:0,resource:scene.createView()}]});
        }
        encoder.copyTextureToTexture({texture:screen},{texture:scene},size);
        const post=encoder.beginRenderPass({colorAttachments:[{view,loadOp:'load',storeOp:'store'}]});
        post.setPipeline(pipeline);post.setVertexBuffer(0,buffer);
        post.setBindGroup(0,sceneGroup);post.draw(4,1,0,i);
        post.setBindGroup(0,group);post.draw(4,n-i-1,0,i+1);post.end();
      }
      device.queue.submit([encoder.finish()]);
    };
    draw.limit=device.limits.maxTextureDimension2D;
    draw.dispose=()=>{disposed=true;ctx.unconfigure();device.destroy()};
    return draw;
  }catch(e){device.destroy();throw e}
}

async function glRenderer(atlas,target=canvas,lost=()=>{}){
  const gl=target.getContext('webgl2',{alpha:false,antialias:false});
  if(!gl)throw Error('WebGL 2 or WebGPU required');
  const limit=Math.min(gl.getParameter(gl.MAX_RENDERBUFFER_SIZE),...gl.getParameter(gl.MAX_VIEWPORT_DIMS));
  const program=gl.createProgram();
  for(const [name,type] of [['scene.vert',gl.VERTEX_SHADER],['scene.frag',gl.FRAGMENT_SHADER]]){
    const id=gl.createShader(type);
    gl.shaderSource(id,'#version 300 es\nprecision highp float;\nprecision highp int;\n'+await fetchAsset(name));
    gl.compileShader(id);
    if(!gl.getShaderParameter(id,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(id));
    gl.attachShader(program,id);
  }
  gl.linkProgram(program);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  gl.useProgram(program);
  const sprites=gl.createTexture(),scene=gl.createTexture();
  gl.bindTexture(gl.TEXTURE_2D,scene);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
  let w=0,h=0;
  gl.bindTexture(gl.TEXTURE_2D,sprites);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);
  gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,1024,1024,0,gl.RGBA,gl.UNSIGNED_BYTE,atlas);
  gl.bindBuffer(gl.ARRAY_BUFFER,gl.createBuffer());
  for(let i=0;i<3;i++){
    gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,4,gl.FLOAT,false,48,i*16);
    gl.vertexAttribDivisor(i,1);
  }
  gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);
  target.dataset.backend='WebGL2';
  target.onwebglcontextlost=e=>{e.preventDefault();lost(target)};
  const draw=(bytes,n)=>{
    gl.viewport(0,0,target.width,target.height);
    const i=distortionIndex(bytes,n);
    gl.bufferData(gl.ARRAY_BUFFER,bytes,gl.STREAM_DRAW);
    gl.drawArraysInstanced(gl.TRIANGLE_STRIP,0,4,i);
    if(i<n){
      gl.bindTexture(gl.TEXTURE_2D,scene);
      if(w!==target.width||h!==target.height){
        w=target.width;h=target.height;
        gl.texImage2D(gl.TEXTURE_2D,0,gl.RGB8,w,h,0,gl.RGB,gl.UNSIGNED_BYTE,null);
      }
      gl.copyTexSubImage2D(gl.TEXTURE_2D,0,0,0,0,0,w,h);
      gl.bufferData(gl.ARRAY_BUFFER,bytes.subarray(i*48/bytes.BYTES_PER_ELEMENT),gl.STREAM_DRAW);
      gl.drawArraysInstanced(gl.TRIANGLE_STRIP,0,4,1);
      gl.bindTexture(gl.TEXTURE_2D,sprites);
      gl.bufferData(gl.ARRAY_BUFFER,bytes.subarray((i+1)*48/bytes.BYTES_PER_ELEMENT),gl.STREAM_DRAW);
      gl.drawArraysInstanced(gl.TRIANGLE_STRIP,0,4,n-i-1);
    }
  };
  draw.limit=limit;
  draw.dispose=()=>{
    target.onwebglcontextlost=null;
    gl.getExtension('WEBGL_lose_context')?.loseContext();
  };
  return draw;
}

async function start(){
  const audio=gameAudio(fetchAsset);
  let requestedStorage=false;
  // Register before loading assets so the first gesture can unlock Web Audio.
  const unlockAudio=e=>{
    if(!e.isTrusted||e.repeat||document.hidden)return;
    audio.unlock();
    // Profiles remain in localStorage even if durable storage isn't granted.
    if(!requestedStorage&&location.protocol!=='file:'){
      requestedStorage=true;
      navigator.storage?.persist?.().catch(()=>{});
    }
  };
  window.addEventListener('keydown',unlockAudio,true);
  window.addEventListener('pointerup',unlockAudio,true);
  const [module,data]=await Promise.all([fetchAsset('game.wasm',true),fetchAsset('atlas.bin',true)]);
  const {instance:{exports:g}}=await WebAssembly.instantiate(module);
  const atlas=new Uint8Array(data);
  g.touchPlatform?.(navigator.userAgentData?.platform==='Android'||/Android/i.test(navigator.userAgent)?1:0);
  const save=new Uint8Array(g.memory.buffer,g.playersData(),g.playersSize());
  const storageKey='pocket-snake-v1';
  const prior=new Uint8Array(save.length);
  let raw;
  try{raw=localStorage.getItem(storageKey)}catch{}
  const bytes=raw===null||raw===undefined?[]:JSON.parse(raw);
  if(!Array.isArray(bytes)||bytes.length>save.length||bytes.some(b=>!Number.isInteger(b)||b<0||b>255))
    throw Error('Invalid player data. Original save preserved.');
  save.set(bytes);
  if(bytes.length===save.length)prior.set(save);
  if(!g.loadPlayers(Date.now()|0,bytes.length))throw Error('Cannot load players. Original save preserved.');
  audio.background(document.hidden);
  audio.unlock();
  audio.frame(g);
  let retry=0;
  function persist(force=false){
    if(!force&&Date.now()<retry)return;
    g.playersData();
    let i=0;
    while(i<save.length&&prior[i]===save[i])i++;
    if(i===save.length)return;
    try{
      // Avoid overwriting a newer player list from another tab.
      if(localStorage.getItem(storageKey)!==raw)throw Error('Player data changed elsewhere');
      const next=JSON.stringify([...save]);
      localStorage.setItem(storageKey,next);
      raw=next;
      prior.set(save);g.storageError(0);
    }catch{
      retry=Date.now()+2000;g.storageError(1);
    }
  }
  window.addEventListener('pagehide',()=>persist(true));
  const keys={ArrowUp:1,KeyW:1,ArrowRight:2,KeyD:2,ArrowDown:3,KeyS:3,ArrowLeft:4,KeyA:4,
    Enter:5,Escape:6,Space:7,KeyM:8,KeyB:11,KeyH:12,KeyQ:22,KeyL:23,KeyO:33,KeyP:62,KeyC:83};
  window.onkeydown=window.onkeyup=e=>{
    if(e.ctrlKey||e.metaKey||e.altKey||e.isComposing)return;
    if(g.state(20)){
      const c=e.key.toUpperCase();
      const action=e.key==='Backspace'?67:e.key==='Enter'?5:e.key==='Escape'?6:
          e.key==='ArrowLeft'?4:e.key==='ArrowRight'?2:/^[A-Z0-9 -]$/.test(c)?100+c.charCodeAt(0):0;
      if(action)e.preventDefault();
      if(action&&e.type==='keydown'&&(!e.repeat||action===67))g.key(action);
      return;
    }
    if(g.state()===12&&e.type==='keydown'&&!e.repeat){
      const action={KeyN:63,KeyE:64,Delete:65}[e.code];
      if(action){e.preventDefault();g.key(action);return;}
    }
    if(!keys[e.code])return;
    e.preventDefault();if(e.repeat)return;
    g.key(keys[e.code]*(e.type==='keydown'?1:-1));
  };
  window.onblur=()=>{audio.background(true);g.key(20);persist(true)};
  window.onfocus=()=>audio.background(document.hidden);
  document.onvisibilitychange=()=>{
    audio.background(document.hidden);
    if(document.hidden){g.key(20);persist(true);}
  };
  function pointer(e){
    if(e.isPrimary===false&&!g.state(7))return;
    const type=e.type==='pointerdown'?0:e.type==='pointermove'?1:e.type==='pointercancel'?3:2;
    if(!type)canvas.setPointerCapture(e.pointerId);
    if(type===1&&!canvas.hasPointerCapture(e.pointerId))return;
    const bounds=canvas.getBoundingClientRect();
    if(bounds.width&&bounds.height)
      g.pointer(type,(e.clientX-bounds.left)/bounds.width,(e.clientY-bounds.top)/bounds.height);
  };

  const safe=document.querySelector('#safe');
  let resized=true;
  const observer=new ResizeObserver(()=>{resized=true;});
  observer.observe(safe,{box:'border-box'});
  const preference='pocket-snake-renderer';
  let render,active=0,switching=false,broken=false;
  let last=performance.now();
  async function activate(id,remember=false,failed=0){
    if(switching)return;
    switching=true;
    const next=canvas.cloneNode(false);
    const lost=target=>{
      if(target!==canvas)return;
      broken=true;g.key(20);
    };
    try{
      const ready=await (id===2?gpuRenderer:glRenderer)(atlas,next,lost);
      next.oncontextmenu=e=>e.preventDefault();
      next.onpointerdown=next.onpointermove=next.onpointerup=next.onpointercancel=pointer;
      observer.unobserve(canvas);
      canvas.replaceWith(next);
      canvas=next;observer.observe(canvas);
      render?.dispose();
      render=ready;active=id;resized=true;broken=false;
      if(remember)try{localStorage.setItem(preference,String(id))}catch{}
      g.renderer(0,id,failed);
    }catch(e){
      console.warn(e);
      if(!render||broken)throw e;
      g.renderer(0,active,id);
    }finally{
      switching=false;last=performance.now();
    }
  }
  let preferred=0;
  try{preferred=Number(localStorage.getItem(preference))}catch{}
  if(new URLSearchParams(location.search).has('gl'))preferred=1;
  const first=preferred===1?1:2;
  try{await activate(first)}
  catch{await activate(3-first,false,preferred?first:0)}
  // A cached pre-splash module can still load during a Pages rollout.
  g.launch?.(Math.round(performance.now()));
  const fatal=e=>{message.textContent=e.message;message.hidden=false;console.error(e)};
  function recover(){
    activate(3-active,false,active).catch(()=>activate(active)).then(()=>requestAnimationFrame(loop)).catch(fatal);
  }
  function loop(t){
    if(broken&&!switching){recover();return;}
    if(switching){last=t;requestAnimationFrame(loop);return;}
    const bounds=canvas.getBoundingClientRect();
    const scale=Math.min(devicePixelRatio,render.limit/Math.max(1,bounds.width,bounds.height));
    const w=Math.max(1,Math.round(bounds.width*scale)),h=Math.max(1,Math.round(bounds.height*scale));
    if(resized||canvas.width!==w||canvas.height!==h){
      if(canvas.width!==w)canvas.width=w;
      if(canvas.height!==h)canvas.height=h;
      const css=getComputedStyle(safe);
      const pad=side=>Math.round(parseFloat(css['padding'+side])*scale)||0;
      g.insets(pad('Left'),pad('Top'),pad('Right'),pad('Bottom'));
      resized=false;
    }
    const cpuStart=performance.now();
    const n=g.frame(Math.round(t-last),w,h);last=t;
    g.cpuSample?.(performance.now()-cpuStart);
    render(new Uint8Array(g.memory.buffer,g.buffer(),n*48),n);
    if(!message.hidden)message.hidden=true;
    const request=g.state(18);
    if(request)activate(request,true).catch(fatal);
    audio.frame(g);
    persist();
    requestAnimationFrame(loop);
  }
  requestAnimationFrame(loop);
}
start().catch(e=>{message.textContent=e.message;console.error(e);});
