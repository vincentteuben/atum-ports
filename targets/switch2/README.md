# ATUM FLAME@512 — Nintendo Switch 2

One bounded experiment. No BURNER, persistent storage, network, JIT, or
application runtime. ATUM upstream is unchanged.

## Acceptance

- SPARK regression: original 32x16 1BPP bitmap, 0x1337, three poisoned boots.
- FLAME@512: 512 KiB, 128 x 4096 byte chunks, independent stream checksum
  FNV-1a 18465aa7, guards, rejected invalid transfers, corruption and repair.
- Visual FLAME: original 512x512 RGB565 logo (512 KiB, FNV-1a c956eba4),
  transferred to guarded RAM using the same core. Only verified RAM is
  presented. The logo is centred on a static 1280x720 framebuffer.
- Green border = SPARK and FLAME RAM tests passed; red screen = failure.
  The border is NOT a certification of physical framebuffer readback.
  Plus exits. No animation or frame-rate benchmark.

## Independent qualification (Linux)

Dependencies: make, C99 compiler, Python 3, Node.js 20+. For the AArch64
Linux CPU test add gcc-aarch64-linux-gnu and qemu-user.

    sh build.sh host
    sh build.sh aarch64

Host and QEMU run the same acceptance functions and framebuffer composition
against a padded stride, test invalid inputs and compare exact RGB565 pixels.
The AArch64 ELF is a **Linux test executable**, not a Switch 2 application.

## Experimental console build

Requires an existing, authorized compatible Switch 2 homebrew development
environment with devkitPro and [libounce](https://github.com/ouncebrew/ounce-devkit).
The public libounce API is experimental; it is not Nintendo's official SDK.
The optional CI packaging job uses the upstream ounce-devkit Docker recipe
at commit 707bcc9f2ce4042bd34eff03b6d3f7eb2670aa2b (its package repository
can still change). It does not modify a console or run external code there.

    export DEVKITPRO=/opt/devkitpro
    sh build.sh switch2

Output: build/switch2/atum-flame512.nro. The project requires the Switch 2
toolchain and refuses to build with the Switch 1 headers. The NRO is an
experimental application, not a signed retail title. No installation,
exploit, firmware modification or security bypass is provided. A stock
retail console cannot be assumed to run this file. Nintendo's official
development access is separate:
https://developer.nintendo.com/home/developing-for-switch2

The public API adapter uses framebufferCreate, framebufferMakeLinear,
framebufferBegin/End, and pad input. Its physical operation is unverified.
A packaged NRO or a green CPU test does not constitute hardware acceptance.

## Physical evidence

On a compatible authorized environment: launch the built application, check
the full-colour logo and green border, exit, relaunch and repeat. Record
actual console model, runtime/SDK version, NRO SHA-256 and a photo or
video of the display. Until this evidence exists, Switch 2 is a candidate.

## Provenance

Exact ATUM sources at 4892f7fa0c927e933148eaf86b6be623a5d367bf: spark.c, transfer.c and their headers,
plus the original offline RGB565 fixture generator. The independent SPARK
oracle is pinned to the original binary blob
c467c612ec5245c60b41f6c8f5e4f315a84dfbb7.
No ATUM core changes or application dependencies.
