# Run with Windows PowerShell 5.1 or later. See native.md for prerequisites.
param(
    [ValidateSet('All', 'Windows', 'Android')]
    [string]$Platform = 'All',
    [switch]$Scratch
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Invoke-Tool($Executable) {
    & $Executable @args
    if ($LASTEXITCODE -ne 0) { throw "$Executable failed with exit code $LASTEXITCODE" }
}

function Require-File($Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Required file missing: $Path" }
}

function Get-Dependency($Folder, $Marker, $Archive, $Url, $Sha256) {
    if (Test-Path -LiteralPath "$Folder\$Marker") { return }
    $zip = "$work\$Archive"
    if (!(Test-Path -LiteralPath $zip)) {
        Invoke-Tool curl.exe --fail --location --retry 3 --output "$zip.part" $Url
        if ((Get-FileHash -LiteralPath "$zip.part").Hash -ne $Sha256) {
            throw "Unexpected SHA256 from $Url"
        }
        Move-Item -LiteralPath "$zip.part" -Destination $zip
    } elseif ((Get-FileHash -LiteralPath $zip).Hash -ne $Sha256) {
        throw "SHA256 mismatch for $zip. Check the cached download."
    }
    if ($Archive -like 'wgpu-*') {
        New-Item -ItemType Directory -Force $Folder | Out-Null
        Invoke-Tool tar.exe -xf $zip -C $Folder
        Require-File "$Folder\$Marker"
        return
    }
    # These unused sample projects contain symlinks that require privileges on Windows.
    Invoke-Tool tar.exe -xf $zip -C $work --exclude 'SDL-release-2.32.10/android-project-ant' --exclude 'wasm3-0.5.0/platforms'
    Require-File "$Folder\$Marker"
}

function Copy-GameFiles($Destination) {
    New-Item -ItemType Directory -Force "$Destination\licenses" | Out-Null
    foreach ($file in $assets) {
        Copy-Item -LiteralPath "$web\$file" -Destination "$Destination\$file" -Force
    }
    # Remove only the twelve obsolete music aliases from previous builds.
    foreach ($letter in 'abcdefghijkl'.ToCharArray()) {
        $legacy = Join-Path $Destination "audio$letter.ogg"
        if (Test-Path -LiteralPath $legacy) { Remove-Item -LiteralPath $legacy }
    }
    Copy-Item -LiteralPath "$sdl\LICENSE.txt" -Destination "$Destination\licenses\SDL2.txt" -Force
    Copy-Item -LiteralPath "$sdl\src\hidapi\LICENSE-orig.txt" -Destination "$Destination\licenses\HIDAPI.txt" -Force
    Copy-Item -LiteralPath "$sdl\src\video\yuv2rgb\LICENSE" -Destination "$Destination\licenses\yuv2rgb.txt" -Force
    Copy-Item -LiteralPath "$wasm3\LICENSE" -Destination "$Destination\licenses\wasm3.txt" -Force
    Copy-Item -LiteralPath "$root\native\third_party\stb_vorbis.txt" -Destination "$Destination\licenses\stb_vorbis.txt" -Force
    foreach ($notice in 'wgpu-LICENSE.APACHE', 'wgpu-LICENSE.MIT') {
        Copy-Item -LiteralPath "$root\native\third_party\$notice" -Destination "$Destination\licenses\$notice.txt" -Force
    }
}

$root = Split-Path -Parent $PSScriptRoot
$work = "$root\.work"
$base = "$work\native-build"
$dist = "$root\dist"
$main = "$root\native\main.cpp"
$web = "$root\web"
if ($Scratch) {
    # Separate CMake caches and destinations prevent a test host from shipping.
    $base = "$work\native-smoke"
    $main = "$base\main.cpp"
    $web = "$base\web"
    $dist = "$base\dist"
}
$assets = 'game.wasm', 'atlas.bin', 'scene.vert', 'scene.frag', 'scene.wgsl'
if (!$Scratch -or (Test-Path -LiteralPath "$web\audio.bin")) {
    $assets += 'audio.bin', 'music.bin'
}
Require-File $main
foreach ($file in $assets) { Require-File "$web\$file" }

$vs = "$env:ProgramFiles\Microsoft Visual Studio\18\Community"
$tools = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake"
$cmake = "$tools\CMake\bin\cmake.exe"
Require-File $cmake
New-Item -ItemType Directory -Force $base | Out-Null
$sdl = "$work\SDL-release-2.32.10"
$wasm3 = "$work\wasm3-0.5.0"
Get-Dependency $sdl 'include\SDL.h' 'SDL.zip' 'https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.32.10.zip' '7A3C207B8509EDC487D658DF357AD764CD852D68FE248D307B25C0741D52FDF0'
Get-Dependency $wasm3 'source\wasm3.h' 'wasm3.zip' 'https://github.com/wasm3/wasm3/archive/refs/tags/v0.5.0.zip' 'BB8C636AC2DDB1AACF853D5C5D46B883CC44B91CD0C0F1BD655EC9EC162CFC61'

$gpuUrl='https://github.com/gfx-rs/wgpu-native/releases/download/v29.0.1.1'
if ($Platform -ne 'Android') {
    Get-Dependency "$work\wgpu-windows-x86_64-msvc" 'lib\wgpu_native.dll' 'wgpu-windows-x86_64-msvc-release.zip' "$gpuUrl/wgpu-windows-x86_64-msvc-release.zip" '7e67d7445c42aeb85e30f88930fd8d7d83ee769e3390aeb1ada75ebf3cf78132'
    $win = "$base\win"
    Invoke-Tool $cmake -S "$root\native" -B $win -G 'Visual Studio 18 2026' -A x64 "-DPOCKET_MAIN=$main"
    Invoke-Tool $cmake --build $win --config Release --parallel 8
    Invoke-Tool $cmake --install $win --config Release --prefix "$dist\windows"
    Copy-GameFiles "$dist\windows"
    Write-Host "Built $dist\windows\PocketSnake.exe"
}

if ($Platform -ne 'Windows') {
    Get-Dependency "$work\wgpu-android-aarch64" 'lib\libwgpu_native.so' 'wgpu-android-aarch64-release.zip' "$gpuUrl/wgpu-android-aarch64-release.zip" '721741f1b05a20c1738166bedf7a5efb2ba4b382da689526d3fc33de22bdd573'
    $ndk = "$work\android-ndk-r27d"
    Get-Dependency $ndk 'build\cmake\android.toolchain.cmake' 'ndk.zip' 'https://dl.google.com/android/repository/android-ndk-r27d-windows.zip' '82094F53E66A76B6A9EC4FC35A5076091A92DE3B91D13C5D4A7CFDB226304C59'
    $sdk = "$([Environment]::GetFolderPath('ProgramFilesX86'))\Android\android-sdk"
    $bt = "$sdk\build-tools\36.0.0"
    $androidJar = "$sdk\platforms\android-36\android.jar"
    $jdk = "$env:JAVA_HOME\bin"
    $ninja = "$tools\Ninja\ninja.exe"
    foreach ($file in $ninja, $androidJar, "$bt\aapt2.exe", "$bt\zipalign.exe", "$bt\lib\d8.jar",
        "$bt\lib\apksigner.jar", "$jdk\javac.exe", "$jdk\jar.exe", "$jdk\java.exe", "$jdk\keytool.exe") {
        Require-File $file
    }

    $arm = "$base\arm64"
    $options = @(
        '-G', 'Ninja', "-DCMAKE_MAKE_PROGRAM=$ninja", "-DPOCKET_MAIN=$main",
        "-DCMAKE_TOOLCHAIN_FILE=$ndk\build\cmake\android.toolchain.cmake",
        '-DANDROID_ABI=arm64-v8a', '-DANDROID_PLATFORM=android-23', '-DANDROID_STL=c++_static',
        '-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON', '-DCMAKE_BUILD_TYPE=Release',
        '-DCMAKE_WARN_DEPRECATED=OFF'
    )
    Invoke-Tool $cmake -S "$root\native" -B $arm @options
    Invoke-Tool $cmake --build $arm --parallel 8
    $stage = "$base\apk"
    Invoke-Tool $cmake --install $arm --strip --prefix $stage
    $symbols = Invoke-Tool "$ndk\toolchains\llvm\prebuilt\windows-x86_64\bin\llvm-readelf.exe" --dyn-syms "$stage\lib\arm64-v8a\libmain.so"
    if (!($symbols -match '\bGLOBAL\s+DEFAULT\s+\d+\s+SDL_main$')) {
        throw 'libmain.so must export SDL_main for SDLActivity'
    }
    Copy-GameFiles "$stage\assets"
    Copy-Item "$ndk\sources\android\cpufeatures\NOTICE" "$stage\assets\licenses\cpufeatures.txt" -Force
    Copy-Item "$ndk\toolchains\llvm\prebuilt\windows-x86_64\NOTICE" "$stage\assets\licenses\LLVM.txt" -Force

    # Compile the SDLActivity shipped with the native SDL version.
    $classes = "$base\classes"
    New-Item -ItemType Directory -Force $classes | Out-Null
    $javaSources = (Get-ChildItem "$sdl\android-project\app\src\main\java\org\libsdl\app\*.java").FullName
    $javaSources += "$root\native\android\PocketActivity.java"
    # Keep javac's LambdaMetafactory for SDLAudioManager. D8 desugars lambdas.
    Invoke-Tool "$jdk\javac.exe" -encoding UTF-8 --release 11 -classpath $androidJar -d $classes @javaSources
    Invoke-Tool "$jdk\jar.exe" cf "$base\sdl.jar" -C $classes .
    Invoke-Tool "$jdk\java.exe" -cp "$bt\lib\d8.jar" com.android.tools.r8.D8 --min-api 23 --lib $androidJar --output $stage "$base\sdl.jar"

    $unsigned = "$base\unsigned.apk"
    $aligned = "$base\aligned.apk"
    $signed = "$base\PocketSnake.apk"
    Invoke-Tool "$bt\aapt2.exe" compile --dir "$root\native\android\res" -o "$base\icons.zip"
    Invoke-Tool "$bt\aapt2.exe" link -I $androidJar --manifest "$root\native\android\AndroidManifest.xml" -o $unsigned "$base\icons.zip"
    # jar keeps ZIP paths portable on Windows. Leave game files seekable.
    Invoke-Tool "$jdk\jar.exe" uf $unsigned -C $stage assets/licenses
    $entries = @()
    foreach ($file in $assets) { $entries += '-C', $stage, "assets/$file" }
    Invoke-Tool "$jdk\jar.exe" u0f $unsigned -C $stage classes.dex -C $stage lib/arm64-v8a/libSDL2.so -C $stage lib/arm64-v8a/libmain.so -C $stage lib/arm64-v8a/libwgpu_native.so @entries
    Invoke-Tool "$bt\zipalign.exe" -f -P 16 4 $unsigned $aligned

    # Local debug signing only. Keep the key across incremental installs.
    $key = "$base\debug.keystore"
    if (!(Test-Path -LiteralPath $key)) {
        Invoke-Tool "$jdk\keytool.exe" -genkeypair -keystore $key -storepass android -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 -dname 'CN=Android Debug,O=Android,C=US'
    }
    $signer = "$bt\lib\apksigner.jar"
    Invoke-Tool "$jdk\java.exe" --enable-native-access=ALL-UNNAMED -jar $signer sign --ks $key --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --v4-signing-enabled false --out $signed $aligned
    Invoke-Tool "$jdk\java.exe" --enable-native-access=ALL-UNNAMED -jar $signer verify --verbose $signed
    Invoke-Tool "$bt\zipalign.exe" -c -P 16 4 $signed
    New-Item -ItemType Directory -Force $dist | Out-Null
    Copy-Item -LiteralPath $signed -Destination "$dist\PocketSnake.apk" -Force
    Write-Host "Built $dist\PocketSnake.apk"
}
