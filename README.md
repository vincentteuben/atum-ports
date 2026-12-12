# ATUM Ports

Independent platform qualification for [ATUM](https://github.com/vincentteuben/atum).
The reference product and its Bootloader contract remain unchanged.

| Target | SPARK | FLAME | BURNER |
| --- | --- | --- | --- |
| [Arduino Uno R3 / ATmega328P](targets/atmega328p) | implemented | implemented | implemented (ISP) |
| [Android native ARM64 / x86-64](targets/android) | implemented | implemented | implemented |
| [Nintendo Switch 2](targets/switch2) | FLAME prerequisite | candidate: FLAME@512 | not in scope |
| [M5Stack Cardputer ADV K132-ADV](targets/cardputer-adv) | LCD/serial PASS | LCD PASS (64 KiB) | INSTALL/STORED LCD PASS; see acceptance record |
| [iPad Pro / iPadOS native](targets/ipados) | candidate | candidate: FLAME@512 | interpreted only; native unsupported |

Implementation and compilation are not physical acceptance. See each target's
acceptance instructions before flashing. No network or external radio is used.

Upstream reference: `4892f7fa0c927e933148eaf86b6be623a5d367bf`. The exact upstream contract,
SPARK and bounded transfer core are vendored with provenance in the target.
