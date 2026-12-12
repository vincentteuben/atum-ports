import pathlib
import sys

data = pathlib.Path(sys.argv[1]).read_bytes()
assert len(data) == 524288
checksum = 2166136261
for value in data:
    checksum = ((checksum ^ value) * 16777619) & 0xffffffff
assert checksum == 0xc956eba4, hex(checksum)
pathlib.Path(sys.argv[2]).write_text(
    "#pragma once\n#include <stdint.h>\nstatic const uint8_t flame_logo[] = {\n"
    + ",\n".join(",".join(f"0x{x:02x}" for x in data[i:i+32])
                 for i in range(0, len(data), 32)) + "\n};\n")
