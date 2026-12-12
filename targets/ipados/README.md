# ATUM — iPadOS native (experimental)

Target: iPad Pro 11-inch (M5, 2025), stock iPadOS, arm64, deployment target iPadOS 16.
Native UIKit application and C/C++ core. No browser, WebView, JIT, jailbreak, special entitlement or network.
ATUM upstream and other ports are untouched.

## Build and install

On a Mac with Xcode and Node.js:

    cd targets/ipados
    sh test.sh
    sh build.sh

The latter produces an unsigned device build, NOT an installable signed IPA.
To install: open ATUM.xcodeproj in Xcode after generating flame.rgb565 (build.sh
does this), select the ATUM target, set your own signing team and a unique
bundle identifier if needed, enable automatic signing, choose your connected
iPad, enable Developer Mode if prompted, and Run. Do not remove the app between
persistence tests. No App Store or TestFlight approval is claimed.

## Acceptance

- SPARK: unchanged ATUM core, independent 64-byte 1BPP oracle, 0x1337,
  three poisoned RAM boots. Actual verified RAM bitmap on screen.
- FLAME: SPARK regression, 512 KiB, 128 x 4096 bytes, FNV 18465aa7,
  bounds, guards, corruption and repair. Original 512x512 RGB565 artwork
  transferred separately and checked against c956eba4 before display.
- BURNER / ARM64-INTERPRETED: same six-operation Bootloader contract,
  all 256 loopback and storage values, 1 MiB private file, fsync per byte,
  bounds and invalid header/CRC rejection, BOOT v1 (42) and v2 (41 to 42).
  The independent ARM64 fixture instructions are read from persistent storage
  and interpreted, not executed as native machine code. Exact instruction
  subset MOVZ, ADD, LDR/STR of one context cell, RET; 64 bytes max, no branches,
  external payload import, host pointer access or executable memory.
- BOOT STORED: force-quit and reopen; select BOOT STORED. Then reboot the iPad
  and repeat without reinstalling. The stored path opens read-only, verifies
  exact bytes and executes the same interpreted fixtures without repair.
  Missing store fails and does not create one.

This is NOT native BURNER parity: arbitrary native stored kernels and RAITH
native image boot are unsupported. iPadOS enforces code signing; no attempt to
circumvent this. CRC32 is not authentication. No whole-image transaction or
power-cut durability guarantee. No physical PASS before device evidence.

Host tests build the C/C++ core, run install and stored in separate processes,
verify unchanged stored bytes and missing-store behavior. CI also requests
an unsigned arm64 iPadOS build; CI does not establish physical acceptance.
