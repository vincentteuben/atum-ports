# ATUM — Android Native

Android 7.0 (API 24) and later; arm64-v8a and x86_64. This is a native Android
APK, not WebView, browser, WebAssembly or an Arduino application.
A small Java Activity provides UI, private storage path and display; all
ATUM acceptance, RAM transfer, persistent byte operations and native kernel
execution are C/C++ compiled with the Android NDK.

## Build / install

Install JDK 17, Gradle 8.9, Node.js 20+, Python 3, Android SDK (platform 35,
build-tools 35.0.0, NDK 27.2.12479018 and CMake 3.22.1). Set ANDROID_HOME.

```sh
cd targets/android
sh build.sh
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Alternatively download ATUM-Android-native from a successful GitHub Actions
build and install the debug APK on your test phone. The APK is signed with
a debug key, not a production release. The app requires no permissions,
network, root, storage access, or special device configuration.
On Android 16 KiB page devices the NDK build requests flexible page support.

## Acceptance

- IGNITE SPARK: independent original 64-byte 1BPP oracle, 0x1337, three
  poisoned RAM boots; the actual verified RAM bitmap is displayed.
- IGNITE FLAME: SPARK regression, 512 KiB in 128 x 4096-byte chunks, pinned
  FNV-1a 18465aa7, guards, rejected invalid arguments, corruption detection and
  repair. A second transfer verifies the original ATUM 512x512 RGB565 artwork
  against c956eba4. The UI displays only the verified RAM bytes.
- INSTALL BURNER: SPARK and FLAME regressions, local one-byte loopback, all
  256 byte values, 1 MiB app-private file, durable writes, invalid address
  and header/CRC rejection, independent BOOT v1 and v2 native kernels.
  V1 returns 42; v2 increments an opaque context from 41 to 42.
- BOOT STORED: repeat regressions and boot only the two previously installed
  images after comparing persistent bytes. No install or repair is performed.
  Expected BURNER STORED PASS. Force-stop the app and reopen, then repeat.
  For physical cold acceptance, reboot the phone and repeat without reinstalling.
  Do not clear app data between tests. Uninstall/clear-data deletes storage.

The same upstream POSIX adapter is compiled for Android's libc, with the
unmodified six-operation Bootloader contract. Its anonymous mappings are
written RW, instruction cache flushed, and then transitioned RX (never RWX).
If the OS or device policy disallows executable mappings, BURNER fails closed.
No bypass is attempted. Only the two trusted compile-time embedded images
are exposed by the Activity; no external image import or network access.
CRC32 is not an authenticity mechanism. No OTA/A/B or transactional install
guarantee; no claim of Android store policy acceptance.

Kernel machine IDs are the existing CPU/ABI IDs 1 (x86-64) and 2 (AArch64).
The independent kernels use the same platform calling convention and have
no imports or relocations. They are built as separate objects, extracted to
flat native code and embedded as BOOT images, not linked as callable symbols
into the app.

## CI / physical qualification

CI builds a universal debug APK and attempts x86-64 emulator acceptance
(including separate process restart). An emulator pass does not establish
ARM64 physical-device execution or reboot persistence.
Report the actual app status on the phone for all stages, including reboot.
Upstream ATUM is pinned at 4892f7fa0c927e933148eaf86b6be623a5d367bf; files under vendor/ are unchanged.

## RAITH / Spectacle (0.2.0)

The original ten-chapter 1280x720 Spectacle from Demo is built natively using
the same pinned RAITH, RASTA, KEHMRA and TinyXML2 revisions as its desktop build.
The standalone freestanding RAITH kernel is cross-compiled for each APK ABI,
checked for imports and relocations, packed as a BOOT v2 image and loaded by
the existing ATUM POSIX adapter. The application supplies the original renderer
and an Android NativeWindow presenter; no browser, SDL or WebView is involved.

- INSTALL SPECTACLE installs the trusted local RAITH image and starts the
  full-screen landscape demo. Back returns to the existing acceptance screen.
- BOOT SPECTACLE verifies and boots the stored image without reinstalling.
  The separate app-private raith.nv does not overwrite bootloader.nv.
- FPS is measured on the native presentation thread (adb logcat -s ATUM_SPECTACLE).
- CI headless stages show-install and show-stored verify all ten chapters,
  30 frames, exact RGB565 transport, animation and repeatability across
  a force-stop. Emulator and physical surface presentation remain separate tests.

Install the APK with the same signing key to retain the previous acceptance
store; a differently signed debug APK cannot replace it in place. Do not
uninstall or clear app data if preserving previous results is important.
