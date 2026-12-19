# Waveshare ESP32-S3-Touch-AMOLED-1.8 V1
Candidate, not physical acceptance. V1 label: SH8601 / FT3168; V2 is deliberately unsupported.
368×448 portrait RGB565, 16 MiB flash, 8 MiB OPI PSRAM, native USB CDC.
The board driver uses the ESP-IDF SPI master (Arduino-ESP32 2.x) with bounded
internal DMA stripes and native physical geometry. It preserves unrelated
TCA9554 outputs and keeps the audio amplifier disabled.

Pinout and panel initialization are independently implemented from the
[official V1 Arduino board examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8/tree/main/examples/arduino)
and [device documentation](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.8).
QSPI CS12 CLK11 D0..3 4/5/6/7; I2C SDA15 SCL14; expander 0x20;
FT3168 0x38; SDMMC CLK2 CMD1 D0 3, expander bit7.
Audio ES8311, PMIC, RTC, IMU and SD filesystem are later peripherals,
not SPARK requirements.

```sh
c++ -std=c++17 -Iinclude test/geometry.cpp -o /tmp/waveshare-geometry && /tmp/waveshare-geometry
python3 build.py all
```

Builds reuse ATUM revision 235cc76ee0e51faa3487a875a4f2c26d9e31c93a.
Flash individual images manually from the printed build directory, preserving
NVS, or run PlatformIO upload from that checkout. Open native USB CDC at
115200. SPARK: independent 64-byte oracle and original crown on panel.
FLAME: verify native PSRAM test and corruption guards.
BURNER: verify BOOT v3/v4 native execution, power-cycle and retest stored
image. No automatic flash, no automatic card formatting. Serial scanout
submission is not proof of visible pixels. Record photos and serial logs.

## Performance scanout candidate
Native portrait wire bytes are copied directly into internal DMA buffers
(16 lines, fallback 8); other orientations use the same tested mapping.
Logical damage windows expand to 4-column/2-line boundaries and transfer
only their physical rectangle. Full-frame scanout remains available for
SPARK and first/rotated frames. The 40 MHz QSPI clock is unchanged.
Host tests compare every copied byte with the reference mapping and verify
damage coverage at edges in all four orientations. Real panel acceptance
of partial windows is separate from build acceptance.

## Shared I2C bus
FT3168 register reads use STOP before the read phase. GPIO21 (TP_INT) is
latched on falling edges; the touch controller is read on a pending IRQ,
asserted interrupt level or active contact, rather than polled while idle.
This avoids querying the sleeping controller between accesses to other I2C
devices. Failed reads do not fabricate contact data. Host regression tests
cover the register transaction and idle/contact/release gating; verify actual
touch, minute rollover and idle serial output on the board.
