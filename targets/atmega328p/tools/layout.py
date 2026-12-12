"""Fail build if native image placement or static RAM budget is violated."""
import subprocess
import sys

def sections(path):
    output = subprocess.check_output(["avr-objdump", "-h", path], text=True)
    result = {}
    for line in output.splitlines():
        p = line.split()
        if len(p) >= 7 and p[0].isdigit():
            result[p[1]] = tuple(int(x, 16) for x in p[2:5])
    return result

mode, path = sys.argv[1:]
s = sections(path)
if mode == "kernel":
    assert s[".text"][1:] == (0x7000, 0x7000)
    assert 0 < s[".text"][0] <= 128
    assert all(s.get(k, (0,))[0] == 0 for k in (".data", ".bss"))
    nm = subprocess.check_output(["avr-nm", path], text=True)
    assert any(line.split() == ["00007000", "T", "kernel"] for line in nm.splitlines())
else:
    assert s[".text"][1:] == (0, 0)
    static = sum(s.get(k, (0,))[0] for k in (".data", ".bss", ".noinit"))
    # Reserve at least 512 bytes of SRAM for stack and compiler temporaries.
    assert static <= 1536, static
    limit = 0x7000 if mode == "burner" else 0x7e00
    for name in (".text", ".data"):
        size, _, lma = s.get(name, (0, 0, 0))
        assert not size or lma + size <= limit, (name, size, lma)
    if mode == "burner":
        assert s[".bootreset"] == (4, 0x7e00, 0x7e00)
        size, vma, lma = s[".bootloader"]
        assert vma == lma == 0x7e10 and 0 < size <= 0x1f0
        dis = subprocess.check_output(["avr-objdump", "-d", "-j", ".bootloader", path], text=True)
        assert any(line.rstrip().endswith("spm") for line in dis.splitlines())
    print(f"{mode}: static SRAM {static}/2048, flash layout OK")
