"""Check independent ELF object and embed a flat native BOOT image."""
import pathlib
import struct
import subprocess
import sys
import zlib

obj, output, objcopy, readelf, nm, machine, version, name = sys.argv[1:9]
section = sys.argv[9] if len(sys.argv) == 10 else ".text"
obj = pathlib.Path(obj)
output = pathlib.Path(output)
machine, version = int(machine), int(version)
symbols = subprocess.check_output([nm, "--defined-only", str(obj)], text=True)
assert any(line.split() == ["0000000000000000", "T", "kernel"]
           for line in symbols.splitlines()), symbols
assert not subprocess.check_output([nm, "--undefined-only", str(obj)], text=True).strip()
relocations = subprocess.check_output([readelf, "-r", str(obj)], text=True)
assert "There are no relocations" in relocations, relocations
raw = output.with_suffix(".bin")
subprocess.run([objcopy, "-O", "binary", "-j", section, str(obj), str(raw)], check=True)
payload = raw.read_bytes()
assert 0 < len(payload) <= 4096
assert machine != 2 or len(payload) % 4 == 0
image = struct.pack("<4sHHIII", b"BOOT", version, machine, len(payload), 0,
                    zlib.crc32(payload)) + payload
output.write_text("#pragma once\n#include <stdint.h>\n"
                  f"static const uint8_t {name}[] = {{"
                  + ",".join(f"0x{x:02x}" for x in image) + "};\n")
