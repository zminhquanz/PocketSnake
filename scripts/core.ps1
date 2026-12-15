$ErrorActionPreference = "Stop"
Set-Location "$PSScriptRoot/.."
$compiler = ".work/android-ndk-r27d/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe"
if ($env:WASM_CLANG) { $compiler = $env:WASM_CLANG }
elseif (!(Test-Path $compiler)) { $compiler = "clang++" }
node scripts/art.mjs
if ($LASTEXITCODE) { throw "Art generation failed" }
& $compiler --target=wasm32-unknown-unknown -std=c++17 -ffreestanding -nostdlib -fno-builtin -fno-exceptions -fno-rtti -mno-bulk-memory -mno-sign-ext -O3 -Wall -Wextra "-Wl,--no-entry,--export-memory,--strip-all" core/game.cpp -o web/game.wasm
if ($LASTEXITCODE) { throw "Wasm compilation failed" }
