# ATUM — M5Stack Cardputer ADV

Target: K132-ADV, Stamp-S3A / ESP32-S3FN8, 8 MiB flash, no PSRAM,
240x135 ST7789V2 screen. [Official board documentation](https://docs.m5stack.com/en/core/Cardputer-Adv).
This port does not require the keyboard, audio, IMU, SD, expansion modules,
Wi-Fi or Bluetooth. USB CDC and the display are the only host interfaces.
Arduino supplies startup, SPI and USB; Adafruit GFX/ST7789 supplies the display.
ATUM core and Bootloader contract remain unchanged.

## Build and upload

Install PlatformIO Core, Python 3 and Node.js. From this directory:

    sh build.sh all
    sh build.sh spark
    pio run -e cardputer-adv-spark -t upload
    pio device monitor -e cardputer-adv-spark

Select cardputer-adv-flame or cardputer-adv-burner for other images. Each
uses the previous stage as a regression. Firmware overwrites the existing
application; back up the original firmware/data first. Do not erase the
entire flash. No partition-table change is required on a standard 8 MiB
Arduino default_8MB layout; initial upload may replace a different existing
partition table. Back up before proceeding. No explicit NVS erase.
Use the manual G0 download procedure: unplug USB, switch OFF, hold G0,
connect USB, release G0. Keep upload speed at 115200. Specify --upload-port
/dev/ttyACM0 if detected there. After upload, disconnect USB and power on
normally. USB CDC 115200. See acceptance.md for physical observations.

## SPARK

Three poisoned RAM boots, magic 0x1337, all 64 original 1BPP bytes checked
against an independent oracle. The verified bitmap is drawn on the LCD.
Expected: SPARK PASS | 0x1337 | 64/64 bytes | 3/3.

## FLAME

The board has no PSRAM. This is a target-specific 64 KiB internal RAM
profile, NOT a successful 512 KiB transfer. 16 x 4096-byte chunks, 100
transfers, pinned FNV-1a, bounds and guard checks, corruption and repair.
A second transfer verifies the complete native 240x135 RGB565 screen
(64,800 bytes) using the upstream 512x512 artwork, independently verified
at build time then deterministically downsampled and centred. The panel
receives only verified RAM pixels; no physical LCD readback is claimed.
Expected: FLAME PASS | 65536 bytes | 100 rounds and VISUAL RAM PASS.
Green status text is an overlay on the verified image, not part of its hash.

## BURNER

4 KiB logical NVS store in namespace atum_cardadv, 64-byte durable pages.
The unchanged six-operation contract tests all 256 loopback and storage
values, bounds, header/CRC rejection, independent native Xtensa windowed
ABI v1 (returns 42) and v2 (opaque context increments 41 to 42).
The port replaces the upstream PSRAM staging allocation with internal
8-bit RAM and retains aligned executable IRAM writes and instruction sync.
Trusted local images only. No external input, network, OTA, A/B or
whole-image power-loss transaction guarantee. CRC32 is not authentication.

First boot displays BURNER INSTALL PASS. Shut down using the side switch
and unplug USB so the battery/USB cannot keep the device running; power
on again without uploading or clearing data. The next boot must display BURNER PASS / STORED / 42 (serial: BURNER ACCEPTED), with exact storage and kernel bytes verified and no writes
or reinstall on this path. A reset alone does not demonstrate power loss.
Failure is visible in red and repeated over serial. To deliberately repeat
first-install acceptance, use a fresh dedicated NVS namespace in a test
build; do not erase shared device storage indiscriminately.

## Status / provenance

All three firmware builds and independent kernel ABI checks are required
in CI. Hardware acceptance requires actual board logs, screen evidence
and real cold restart. No physical PASS is implied by compilation.

Upstream ATUM 4892f7fa0c927e933148eaf86b6be623a5d367bf. The core files, contract and kernel build script
are exact snapshots. The local adapter changes only NVS namespace and
staging allocation; see vendor/README.md. Display pins: GPIO33 reset,
34 D/C, 35 MOSI, 36 SCK, 37 CS, 38 backlight. No MISO.
