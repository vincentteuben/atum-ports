"""Build the three ATUM stages using the existing ESP32-S3 oracle and strict loader."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parent
REV="235cc76ee0e51faa3487a875a4f2c26d9e31c93a"
def run(*a,cwd=None):
    subprocess.check_call(a,cwd=cwd)
def build(stage):
    base=ROOT/".build"
    base.mkdir(exist_ok=True)
    repo=Path(tempfile.mkdtemp(prefix="atum-",dir=base))
    run("git","init",cwd=repo)
    run("git","remote","add","origin","https://github.com/vincentteuben/atum.git",cwd=repo)
    run("git","fetch","--depth=1","origin",REV,cwd=repo)
    run("git","checkout","--detach","FETCH_HEAD",cwd=repo)
    if subprocess.check_output(["git","rev-parse","HEAD"],cwd=repo,text=True).strip()!=REV:
        raise RuntimeError("ATUM revision mismatch")
    for p in (ROOT/"include").glob("*.h"):
        shutil.copyfile(p,repo/"include"/p.name)
    shutil.copyfile(ROOT/"src/spark_main.cpp",repo/"src/target/esp32s3/spark_main.cpp")
    with (repo/"platformio.ini").open("a") as f:
        for name,base_env in (("spark","esp32s3"),("flame","esp32s3-flame"),("burner","esp32s3-burner")):
            f.write(f"""
[env:waveshare-amoled-{name}]
extends = env:{base_env}
board_upload.flash_size = 16MB
board_build.flash_mode = qio
board_build.partitions = default_16MB.csv
build_flags = ${{env:{base_env}.build_flags}} -DARDUINO_USB_CDC_ON_BOOT=1 -DARDUINO_USB_MODE=1
""")
    # Keep upstream oracle check (SPARK crown decoded from independent PNG).
    run("python3","-c","import re,pathlib,sys;sys.path.insert(0,'tools');from check import logo_bytes;s=pathlib.Path('src/target/esp32s3/spark_main.cpp').read_text().split('expected[] = {',1)[1].split('};',1)[0];assert bytes(int(x,16) for x in re.findall(r'0x[0-9a-f]{2}',s))==logo_bytes()",cwd=repo)
    for name in (("spark","flame","burner") if stage=="all" else (stage,)):
        run("pio","run","-e","waveshare-amoled-"+name,cwd=repo)
    print("Build directory:",repo/".pio/build")
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("stage",nargs="?",default="all",choices=["all","spark","flame","burner"])
    build(p.parse_args().stage)
