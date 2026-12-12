# ATUM — Arduino Uno / ATmega328P

16 MHz Uno R3, 32 KiB program flash, 2 KiB SRAM, 1 KiB EEPROM.
Freestanding AVR C/C++ and avr-libc; no Arduino framework or application dependencies.

## Build

On Ubuntu: `sudo apt install gcc-avr avr-libc binutils-avr avrdude make g++ python3`.

```sh
cd targets/atmega328p
sh build.sh all
make check
```

Three independent firmware images in build/. Host tests exercise the exact
upstream core and the BOOT image parser; the AVR build checks linker layout,
kernel entry, image size and static SRAM budget. CI is not board acceptance.

## SPARK — serial upload, stock Optiboot retained

```sh
avrdude -p m328p -c arduino -P /dev/ttyACM0 -b 115200 -D -U flash:w:build/spark.hex:i
```

Monitor UART at 115200 8N1. Expected: `SPARK PASS | 0x1337 | 64/64 bytes | 3/3`.
Reset and power-cycle. This uses the upstream code and independently pinned
64-byte bitmap oracle. Three poisoned RAM passes per boot; LED D13 on success.

## FLAME — serial upload, stock Optiboot retained

Use the same upload command with build/flame.hex. SPARK runs first, then
100 transfers of 1024 bytes in 16 x 64-byte chunks, with independent FNV-1a,
guard bytes, bad arguments, corrupt-byte detection and repair.
Expected: `FLAME PASS | 1024 bytes | 100 rounds`.
This is explicitly the AVR FLAME profile, not the reference 512 KiB test.
Local RAM transfer only; no UART throughput claim.

## BURNER — ISP ONLY, replaces Optiboot

The ATmega328P cannot execute SRAM or EEPROM. A real native kernel must
execute from flash. This build reserves one application flash page at
byte address 0x7000 and installs a tiny SPM helper in the stock 512-byte
boot section (0x7e00–0x7fff). The reset stub at 0x7e00 jumps to the
normal firmware reset vector. The independently linked AVR kernel
returns a 32-bit 42. The exact upstream six-operation C++ interface is
implemented using one-byte local loopback, EEPROM and native flash execution.

**Do not upload burner.hex through Optiboot.** Use a spare Uno and an ISP
programmer (USBasp or Arduino as ISP). Back up existing sketch, EEPROM,
fuses and lock bits first. Verify board signature 0x1e950f and standard
Uno high fuse 0xDE, low 0xFF, extended low three bits 0x05.
Do not change fuses. If they differ, stop. ISP chip erase clears lock
bits and may erase EEPROM; this firmware replaces the existing sketch
and bootloader. Restore stock operation with Arduino IDE "Burn Bootloader"
using the ISP programmer and the correct Uno board selection.

Example for USBasp (adjust programmer/port to your setup; no fuse writes):
```sh
avrdude -p m328p -c usbasp -U hfuse:r:-:h -U lfuse:r:-:h -U efuse:r:-:h
avrdude -p m328p -c usbasp -e -U flash:w:build/burner.hex:i
```

Open UART at 115200 8N1. First boot runs SPARK and FLAME, checks all 256
loopback and EEPROM byte values, installs a BOOT v1 image in EEPROM,
rejects invalid headers/CRC, copies the verified kernel to its fixed flash
page and calls it. It then writes a durable marker.
Expected: `BURNER INSTALL PASS | native AVR | 42`.

Disconnect power, reconnect without uploading or using ISP again.
Expected: `BURNER ACCEPTED | cold boot | 42`. The persisted EEPROM image
and stored bytes must match; an identical flash page is not rewritten.
The cold-boot message proves a subsequent startup, not the cause of reset;
a human must actually power-cycle for physical acceptance.

The image uses the existing 20-byte BOOT v1 format with provisional
port-local AVR machine ID 6 and entry offset zero. Maximum payload is
128 bytes, even length; kernel must be linked for 0x7000, AVR GCC ABI,
no imports, trusted local code only. CRC32 detects corruption, not
authenticity. No atomic power-loss guarantee, no automatic boot policy,
no OTA, no A/B. The rest of EEPROM remains byte-addressable.
The stock Optiboot bootloader is not needed for BURNER and is not retained.

## Qualification

Record toolchain versions, actual UART logs for each independent firmware,
and a genuine cold restart of BURNER. A green build is not hardware PASS.
