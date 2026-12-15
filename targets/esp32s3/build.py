"""Independently compile the pinned ATUM ESP32-S3 stages; never upload."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
PORT = json.loads((ROOT / "port.json").read_text())

def blob(data):
    return hashlib.sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()

def verify():
    actual = {p.relative_to(ROOT / "overlay").as_posix()
              for p in (ROOT / "overlay").rglob("*") if p.is_file()}
    if actual != set(PORT["files"]):
        raise RuntimeError("Unexpected overlay files")
    for path, digest in PORT["files"].items():
        data = (ROOT / "overlay" / path).read_bytes()
        if blob(data) != digest and blob(data.replace(b"\r\n", b"\n")) != digest:
            raise RuntimeError("Imported source hash mismatch: " + path)
    print("ATUM-PORTS | ESP32-S3 provenance PASS")

def run(*args, cwd):
    subprocess.check_call(args, cwd=cwd)

def build(envs):
    verify()
    build_root = ROOT / ".build"
    build_root.mkdir(exist_ok=True)
    checkout = Path(tempfile.mkdtemp(prefix="atum-", dir=build_root))
    run("git", "init", cwd=checkout)
    run("git", "remote", "add", "origin", PORT["upstream"], cwd=checkout)
    run("git", "fetch", "--depth=1", "origin", PORT["revision"], cwd=checkout)
    run("git", "checkout", "--detach", "FETCH_HEAD", cwd=checkout)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=checkout, text=True).strip()
    if head != PORT["revision"]:
        raise RuntimeError("Upstream pin mismatch")
    for path in PORT["files"]:
        shutil.copyfile(ROOT / "overlay" / path, checkout / path)
    # Reuse the original independent PNG oracle check.
    run("python3", "-c",
        "import re,pathlib,sys;sys.path.insert(0,'tools');from check import logo_bytes;"
        "source=pathlib.Path('src/target/esp32s3/spark_main.cpp').read_text();"
        "oracle=source.split('expected[] = {',1)[1].split('};',1)[0];"
        "assert bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}',oracle))==logo_bytes()",
        cwd=checkout)
    for env in envs:
        run("pio", "run", "-e", env, cwd=checkout)
        print(f"ATUM-PORTS | {env} compile PASS")
    print("Build directory:", checkout / ".pio" / "build")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", nargs="?", default="all",
                        choices=["all", "spark", "flame", "burner"])
    parser.add_argument("--verify", action="store_true")
    args = parser.parse_args()
    if args.verify:
        verify()
    else:
        selected = dict(zip(("spark","flame","burner"), PORT["environments"]))
        build(PORT["environments"] if args.stage == "all" else [selected[args.stage]])

if __name__ == "__main__":
    main()
