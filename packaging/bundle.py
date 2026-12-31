"""Stage the runtime libraries and notices used by the Linux bundles."""
from pathlib import Path
import re
import shutil
import subprocess
import sys

kind, prefix = sys.argv[1:]
dest = Path(prefix)
lib = dest / "lib"
licenses = dest / "share/licenses"
lib.mkdir(parents=True, exist_ok=True)
licenses.mkdir(parents=True, exist_ok=True)
shutil.copy("LICENSE", licenses / "galaxy-buds-blood.txt")
# pkg/ui is compiled in. make install-prebuilt already placed wgpu-native, which
# is available under the Apache License 2.0 or MIT. Ours is a modified build.
shutil.copy(".build/pkg/LICENSE", licenses / "blood.txt")
wgpu = Path(".build/deps/wgpu")
(licenses / "wgpu-native.txt").write_text(
    "wgpu-native 29.0.1.1, modified: small memory blocks and command buffer batches, Vulkan and WGSL only, C exports limited to renderer calls.\n\n"
    + (wgpu / "LICENSE.MIT").read_text() + "\n" + (wgpu / "LICENSE.APACHE").read_text())

# GNOME Platform supplies the rest. AppImage leaves the C runtime and
# driver-facing libraries to the distribution running the application.
extras = ("liblua", "libwebp.")
system = ("libc.", "libm.", "libpthread.", "libdl.", "librt.", "ld-linux",
          "libGL", "libEGL", "libvulkan.", "libdrm.", "libgbm.", "libudev.",
          "libgcc_s.", "libstdc++.", "libwayland-", "libX", "libxcb")
report = subprocess.check_output(["ldd", "buds"], text=True)
if "not found" in report:
    sys.exit(report)
paths = []
for name, path in re.findall(r"^\s*(\S+) => (/\S+) \(", report, re.M):
    if kind == "flatpak" and not name.startswith(extras):
        continue
    if "/" in name or name.startswith((*system, "libwgpu_native.")):
        continue
    shutil.copy2(path, lib / name)
    paths.append(path)

# Binary packaging is performed on Arch. Include the package-specific license
# notices and the standard license texts for libraries without separate notices.
packages = subprocess.check_output(["pacman", "-Qqo", *paths], text=True)
with (licenses / "packages.txt").open("w") as out:
    for package in sorted(set(packages.splitlines())):
        subprocess.run(["pacman", "-Q", package], stdout=out, check=True)
        notices = Path("/usr/share/licenses") / package
        if notices.is_dir():
            shutil.copytree(notices, licenses / package, dirs_exist_ok=True)
if kind == "appimage":
    for name in ("LGPL-2.0-only", "LGPL-2.1-only", "LGPL-3.0-only", "GPL-2.0-only",
                 "Apache-2.0", "MPL-2.0"):
        shutil.copy(Path("/usr/share/licenses/spdx") / (name + ".txt"), licenses)
