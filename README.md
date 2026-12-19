# ATUM Ports

## License — MIT

ATUM Ports is free to use, modify, distribute and commercialize under the [MIT License](LICENSE), including in closed-source products. Retain the copyright and permission notices as required by MIT. Third-party components retain their own licenses.

### A little request from the creator

<img src="license/crown.svg" alt="Vincent Teuben's original crown" width="100">

If ATUM Ports becomes part of your creation, I kindly ask you to display my original crown somewhere in your product, splash screen or About page, and credit me by name.

This is a personal request, not a licensing requirement.

Build whatever you dream of. Just leave a little sparkle.

**Vincent Teuben**  
vincentteuben@gmail.com

Original artwork: [SVG](license/crown.svg) · [PNG](license/crown.png). See [attribution and project policy](license/ATTRIBUTION.md).

Independent platform qualification for [ATUM](https://github.com/vincentteuben/atum).
The reference product and its Bootloader contract remain unchanged.

| Target | SPARK | FLAME | BURNER |
| --- | --- | --- | --- |
| [Arduino Uno R3 / ATmega328P](targets/atmega328p) | implemented | implemented | implemented (ISP) |
| [Android native ARM64 / x86-64](targets/android) | implemented | implemented | implemented |
| [Nintendo Switch 2](targets/switch2) | FLAME prerequisite | candidate: FLAME@512 | not in scope |
| [M5Stack Cardputer ADV K132-ADV](targets/cardputer-adv) | LCD/serial PASS | LCD PASS (64 KiB) | INSTALL/STORED LCD PASS; see acceptance record |
| [ESP32-S3 / CrowPanel](targets/esp32s3) | imported | imported | imported; independent CI pending |
| [Waveshare AMOLED 1.8 V1](targets/waveshare-amoled-18) | candidate | candidate | candidate; hardware pending |
| [iPad Pro / iPadOS native](targets/ipados) | candidate | candidate: FLAME@512 | interpreted only; native unsupported |

Implementation and compilation are not physical acceptance. See each target's
acceptance instructions before flashing. No network or external radio is used.

Upstream reference: `4892f7fa0c927e933148eaf86b6be623a5d367bf`. The exact upstream contract,
SPARK and bounded transfer core are vendored with provenance in the target.

## Reference target policy

ATUM and RAITH share NULL, Ubuntu, Windows, iPad/WASM and LLM/WASM reference
targets. Additional hardware qualification belongs in their respective Ports
repositories. Generic ESP32-S3 is imported at `235cc76ee0e51faa3487a875a4f2c26d9e31c93a`;
its existing ATUM build entry points remain compatible during migration.
The original vendored target baselines are unchanged; see each target record
for its own pin.
