# Cardputer ADV — physical acceptance, 2026-12-12

Operator: Vincent Teuben. Ubuntu, PlatformIO Core 6.2.0, USB CDC /dev/ttyACM0. Tested source: ad8583e40ba86cf2d8becf9c9202f8feb225a91d with local upload_speed=115200. No firmware source change reported.

| Stage | Observed evidence |
| --- | --- |
| SPARK | LCD bitmap and serial SPARK PASS / 0x1337 / 64/64 bytes / 3/3 visible in photo |
| FLAME @64 KiB | LCD FLAME PASS and RGB565 artwork visible |
| BURNER install | LCD BURNER PASS / INSTALL / 42 visible |
| BURNER stored | LCD BURNER PASS / STORED / 42 visible in subsequent photo |

Initial uploads failed after esptool stub startup, including at 115200 and with a second cable. Manual G0 download procedure succeeded. Keep 115200 as conservative tested setting.

Visual milestones passed. The full serial logs, exact local Git diff and explicit confirmation of USB-disconnected battery power cycle have not been archived; formal cold-power qualification remains conditional. Photos were supplied in the test conversation, not included in this repository. No claim of 512 KiB FLAME, LCD readback, OTA or RAITH acceptance.

RC1 freezes this observed baseline for downstream integration; it is not a production release.
