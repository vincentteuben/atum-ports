"""Build two independent, relocation-free Xtensa kernels before firmware compilation."""
Import("env")
import pathlib, re, struct, subprocess, zlib
root = pathlib.Path(env.subst("$PROJECT_DIR"))
build = pathlib.Path(env.subst("$BUILD_DIR")).resolve()
build.mkdir(parents=True, exist_ok=True)
package = env.PioPlatform().get_package_dir("toolchain-xtensa-esp32s3")
if not package:
    raise RuntimeError("Xtensa-S3 toolchain missing")
def tool(name):
    p = pathlib.Path(package) / "bin" / ("xtensa-esp32s3-elf-" + name)
    return str(p if p.exists() else p.with_suffix(".exe"))
parts = ["#pragma once", "#include <stdint.h>"]
for version, source in [(1, "hello.c"), (2, "context.c")]:
    obj = build / f"kernel-v{version}.o"
    raw = build / f"kernel-v{version}.bin"
    image = build / f"kernel-v{version}.img"
    subprocess.run([tool("gcc"), "-c", "-Os", "-ffreestanding", "-fno-stack-protector",
                    "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
                    "-mtext-section-literals",
                    str(root / "kernel" / source), "-o", str(obj)], check=True)
    # Espressif GCC 8.4 uses the configured windowed ABI; -mabi is unsupported.
    disasm = subprocess.check_output([tool("objdump"), "-d", "-j", ".text", str(obj)], text=True)
    if not re.search(r"\bentry\s", disasm) or not re.search(r"\bretw(?:\.n)?\b", disasm):
        raise RuntimeError("Kernel does not use the expected Xtensa windowed ABI")
    reloc = subprocess.check_output([tool("objdump"), "-r", "-j", ".text", str(obj)], text=True)
    if "RELOCATION RECORDS" in reloc:
        raise RuntimeError("Kernel .text contains unresolved relocations")
    symbols = subprocess.check_output([tool("nm"), "-P", str(obj)], text=True).splitlines()
    kernel = [line.split() for line in symbols if line.split() and line.split()[0]=="kernel"]
    if len(kernel)!=1 or kernel[0][1].upper()!="T" or int(kernel[0][2],16)!=0:
        raise RuntimeError("Kernel entry must be at .text offset zero")
    subprocess.run([tool("objcopy"), "-O", "binary", "-j", ".text", str(obj), str(raw)], check=True)
    payload = raw.read_bytes()
    if not 0 < len(payload) < 236:
        raise RuntimeError("Unexpected kernel size")
    data = struct.pack("<4sHHIII", b"BOOT", version, 5, len(payload), 0, zlib.crc32(payload)) + payload
    image.write_bytes(data)
    parts.append("static const uint8_t atum_kernel_v%d[] = {%s};" %
                 (version, ",".join("0x%02x" % b for b in data)))
generated = build / "atum_esp32s3_images.h"
text = "\n".join(parts) + "\n"
if not generated.exists() or generated.read_text()!=text:
    generated.write_text(text)
env.Append(CPPPATH=[str(build)])
