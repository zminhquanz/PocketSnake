# Pocket Snake native packages

Run from the repository root with 64-bit PowerShell on Windows.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\native.ps1
```

Append `-Platform Windows` or `-Platform Android` for a single target. Running the script again reuses the CMake caches in `.work/native-build` and copies the current assets even when the C++ binary is unchanged.

## Inputs and tools

- Provide the native sources and third-party decoder in `native/`, plus `web/game.wasm`, `web/atlas.bin`, `web/scene.vert`, `web/scene.frag`, `web/scene.wgsl`, `web/audio.bin` and `web/music.bin`. The music pack contains twelve OGG tracks. Native hosts read only the selected track.
- Install VS 18 Community in its default location with x64 C++ tools, Windows SDK, CMake and Ninja. Use Windows `curl.exe` and `tar.exe` for missing dependencies.
- Android uses `C:\Program Files (x86)\Android\android-sdk` with platform android-36 and build-tools 36.0.0. Set `JAVA_HOME` to the JDK root. Tested with JDK 25.
- The script uses `.work/SDL-release-2.32.10`, `.work/wasm3-0.5.0` and, for Android, `.work/android-ndk-r27d`. Missing trees are extracted from SHA-256 checked archives in `.work` or downloaded if needed. Pre-extracted trees are trusted.

- The build downloads [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1) for the target architecture and verifies archive SHA-256 hashes. Keep the matching headers, library and notices together.

## Host contract

Use C++17, include `SDL.h` and `wasm3.h`, and provide `int SDL_main(int argc, char **argv)`. Keep SDL's entry-point declarations enabled. The static wasm3 interpreter excludes WASI. SDL2 audio is enabled on both targets.

On Android, use `SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN_DESKTOP` and add `SDL_WINDOW_OPENGL` for GLES or `SDL_WINDOW_VULKAN` for WebGPU. SDLActivity can override the manifest orientation for a fixed-size window. Handle size changes and refresh the GL viewport after rotation. Use SDL file APIs with asset basenames on Android. On Windows, resolve files relative to the executable, for example with `SDL_GetBasePath()`.

## Outputs

- `dist/windows/PocketSnake.exe` is an x64 Release build with static SDL2 and MSVC runtime. Distribute the entire `dist/windows` directory, including `wgpu_native.dll`, the Wasm module, shaders, audio, atlas and `licenses/`.
- `dist/PocketSnake.apk` is a debuggable arm64-v8a APK for API 23 and above, targeting API 36, with GLES 3, fullscreen theme, portrait and landscape support. The package is `com.quanvu.pocketsnake`. The APK includes `lib/arm64-v8a/libwgpu_native.so`. The assets are at the APK assets root with notices under `assets/licenses/`.
- The Android build uses SDLActivity, D8, AAPT2, zipalign and apksigner directly. It checks the exported entry point, signature and 16 KB ZIP alignment. The local debug key at `.work/native-build/debug.keystore` is for development only. Keep it to update existing debug installs. A new key changes the signing identity.

The script copies the SDL2, HIDAPI, yuv2rgb and wasm3 license files from the dependency sources. Android also includes notices for the NDK CPU features code and LLVM runtime.

## Runtime checks

Run `PocketSnake.exe --smoke` for OpenGL and `PocketSnake.exe --smoke-gpu` for WebGPU. Both tests use an isolated profile. The GPU check switches to GL and back during a game and fails if WebGPU is unavailable. Use the process exit code to check the result.

## Isolated smoke builds

Append `-Scratch` to use a separate host at `.work/native-smoke/main.cpp` and the four files in `.work/native-smoke/web/`. This mode keeps its own build directories, debug key and outputs under `.work/native-smoke/`. Its packages go to `.work/native-smoke/dist/`. Scratch inputs are local test fixtures and are excluded from version control.
