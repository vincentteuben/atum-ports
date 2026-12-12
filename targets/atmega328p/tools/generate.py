import base64
import pathlib
import struct
import sys
import zlib

# Independent upstream binary fixture, blob c467c612ec5245c60b41f6c8f5e4f315a84dfbb7.
LOGO = base64.b64decode(
    "AAGAAAARiAAACZAAAAfgAAACQAAABCAAAAgQAAAQCAAAI8QAAEwyAACxjQAB"
    "RaKAAjPMQAQH4CAP///wAAAAAA=="
)
assert len(LOGO) == 64

def array(name, data):
    return ("#pragma once\n#include <avr/pgmspace.h>\n"
            f"static const uint8_t {name}[] PROGMEM = {{"
            + ",".join(f"0x{x:02x}" for x in data) + "};\n")

if sys.argv[1] == "oracle":
    data = bytes((i * 29 + (i >> 3) + 0x53) & 255 for i in range(1024))
    checksum = 2166136261
    for byte in data:
        checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
    pathlib.Path(sys.argv[2]).write_text(array("oracle", LOGO)
                                          + f"#define FLAME_HASH 0x{checksum:08x}UL\n")
elif sys.argv[1] == "kernel":
    data = pathlib.Path(sys.argv[2]).read_bytes()
    assert 0 < len(data) <= 128 and len(data) % 2 == 0
    header = struct.pack("<4sHHIII", b"BOOT", 1, 6, len(data), 0, zlib.crc32(data))
    pathlib.Path(sys.argv[3]).write_text(array("kernel_image", header + data))
else:
    raise SystemExit("unknown generator")
