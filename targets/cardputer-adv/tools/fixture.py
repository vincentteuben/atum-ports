"""Generate the board's native RGB565 fixture from the pinned ATUM artwork."""
Import("env")
import pathlib
import struct
import subprocess

root = pathlib.Path(env.subst("$PROJECT_DIR"))
build = pathlib.Path(env.subst("$BUILD_DIR")).resolve()
build.mkdir(parents=True, exist_ok=True)
original = build / "flame-original.bin"
subprocess.run(["node", str(root / "tools/make_flame_fixture.mjs"), str(original)], check=True)
source = original.read_bytes()

def fnv(data):
    h = 2166136261
    for byte in data:
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return h

assert len(source) == 524288 and fnv(source) == 0xc956eba4
# 128x128 downsample by 4, centred on a 240x135 black screen.
pixels = [0] * (240 * 135)
for y in range(128):
    for x in range(128):
        i = ((y * 4 + 2) * 512 + x * 4 + 2) * 2
        pixels[(y + 3) * 240 + x + 56] = source[i] | source[i + 1] << 8
data = struct.pack("<" + "H" * len(pixels), *pixels)
stream = bytearray()
seed = 0x1337
for i in range(65536):
    seed ^= (seed << 13) & 0xffffffff
    seed ^= seed >> 17
    seed ^= (seed << 5) & 0xffffffff
    stream.append(seed & 255)
lines = ["#pragma once", "#include <stdint.h>",
         f"#define STREAM_HASH 0x{fnv(stream):08x}u",
         f"#define VISUAL_HASH 0x{fnv(data):08x}u",
         "static const uint8_t flame_logo[] = {"]
for i in range(0, len(data), 32):
    lines.append(",".join(f"0x{x:02x}" for x in data[i:i+32]) + ",")
lines.append("};")
(build / "fixture.h").write_text("\n".join(lines) + "\n")
env.Append(CPPPATH=[str(build)])
