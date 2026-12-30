"""Generate a host-specific Blood manifest without editing tracked files."""
import json
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

build = Path(".build/blood")
build.mkdir(parents=True, exist_ok=True)
for name in ("src", "native", "assets", "tests"):
    target = build / name
    if target.is_symlink():
        target.unlink()
    elif target.exists():
        shutil.rmtree(target)
    shutil.copytree(name, target)


def flags(option):
    return shlex.split(subprocess.check_output(
        ["pkg-config", option, *sys.argv[1:]], text=True))


manifest = Path("package.blood").read_text()
manifest = manifest.replace('["-std=c23"]', json.dumps(["-std=c23", *flags("--cflags-only-I")]))
libs = [flag[2:] for flag in flags("--libs-only-l")]
manifest = manifest.replace('libs: []', 'libs: ' + json.dumps(list(dict.fromkeys([*libs, "m"]))))
output = build / "package.blood"
if not output.exists() or output.read_text() != manifest:
    output.write_text(manifest)
