const {execFileSync}=require('node:child_process');
const {readFileSync,existsSync,mkdirSync,statSync,readdirSync}=require('node:fs');
const root=__dirname+'/../';
const ndk=root+'.work/android-ndk-r27d/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe';
mkdirSync(root+'.work',{recursive:true});
const out=root+'.work/power-fixture.wasm';
const deps=['tests/power-fixture.cpp',...readdirSync(root+'core').map(p=>'core/'+p)];
if(!existsSync(out)||deps.some(p=>statSync(root+p).mtimeMs>statSync(out).mtimeMs))
execFileSync(process.env.WASM_CLANG||(existsSync(ndk)?ndk:'clang++'),[
 '--target=wasm32-unknown-unknown','-std=c++17','-ffreestanding','-nostdlib','-fno-builtin',
 '-fno-exceptions','-fno-rtti','-O2','-Wl,--no-entry,--export-memory','tests/power-fixture.cpp','-o',out
],{cwd:root});
module.exports=new WebAssembly.Module(readFileSync(out));
