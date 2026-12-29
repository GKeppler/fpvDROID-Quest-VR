# Building the Quest 1 variant

Clone with submodules and install JDK 17, Gradle 8.11.1, Android SDK 35, build-tools 35.0.1, NDK 28.2.13676358 and Android CMake 3.31.6. Use a short path on Windows.

```sh
git clone https://github.com/GKeppler/fpvDROID-Quest-VR.git
cd fpvDROID-Quest-VR
git submodule update --init third_party/libusb third_party/wifi-sdr
git -C third_party/wifi-sdr submodule update --init external/devourer
cd android
gradle --no-daemon -Pquest1 assembleQuest1Debug
adb install -r app/build/outputs/apk/quest1/debug/app-quest1-debug.apk
```

This builds the native receiver and XR bridge together. RC1 itself was built with the Windows iteration path below. The package ID is `com.fpvdroid.app.quest1.r3`. RC1 uses a debug signature. A local build signed with a different key cannot update it in place.

## Windows iteration with the RC1 receiver

For UI or XR changes, put the RC1 release APK in `artifacts/fpvdroid-quest1-rc1.apk`. Place JDK 17, Gradle and the SDK in `.tools/jdk-17*`, `.tools/gradle-8.11.1` and `.tools/sdk`. Run `scripts/build-quest.ps1` in PowerShell. It reuses the native receiver and loader from the APK and rebuilds the Android UI and separate OpenXR bridge. Use the full native build for decoder changes.

Upstream Android and desktop release workflows target the original project. Do not use them to publish Quest builds.
