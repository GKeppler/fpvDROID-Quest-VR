# Local Windows iteration using the flight-tested RC1 decoder and a rebuilt XR bridge.
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    $tools = (Resolve-Path .tools).Path
    $env:JAVA_HOME = (Get-ChildItem .tools/jdk-17* -Directory | Select-Object -First 1).FullName
    $env:ANDROID_SDK_ROOT = $env:ANDROID_HOME = "$tools\sdk"
    $clang = "$tools\sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin\clang++.exe"
    $apk = 'artifacts/fpvdroid-quest1-rc1.apk'
    if ((Get-FileHash $apk -Algorithm SHA256).Hash -ne '708881f7bacda5f8bd74003838660388c4b54de897a4dfe2de3ccc5dc6ab756e') {
        throw 'Expected the original Quest RC1 APK'
    }
    tar -xf $apk -C .tools lib/arm64-v8a/libfpvdroid.so lib/arm64-v8a/libopenxr_loader.so
    if ($LASTEXITCODE) { throw 'Missing RC1 libraries' }
    if (!(Test-Path .tools/prefab/modules/headers/include/openxr/openxr.h)) {
        curl.exe -fsSL https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.63/openxr_loader_for_android-1.1.63.aar -o .tools/xr.zip
        if ($LASTEXITCODE) { throw 'OpenXR download failed' }
        tar -xf .tools/xr.zip -C .tools prefab
        if ($LASTEXITCODE) { throw 'OpenXR extraction failed' }
    }
    & $clang --target=aarch64-linux-android26 -std=c++17 -DQUEST_STANDALONE -shared -fPIC -O2 -static-libstdc++ `
        -I.tools/prefab/modules/headers/include native/quest/quest_bridge.cpp -L.tools/lib/arm64-v8a `
        -lopenxr_loader -landroid -llog -lEGL -lGLESv3 -o .tools/lib/arm64-v8a/libquestmenu.so
    if ($LASTEXITCODE) { throw 'Bridge compilation failed' }
    & "$tools\gradle-8.11.1\bin\gradle.bat" -p android -Pquest1 "-PquestPrebuilt=$tools\lib" assembleQuest1Debug
    if ($LASTEXITCODE) { throw 'APK build failed' }
    Copy-Item android/app/build/outputs/apk/quest1/debug/app-quest1-debug.apk artifacts/fpvdroid-quest1-r8.apk
} finally {
    Pop-Location
}
