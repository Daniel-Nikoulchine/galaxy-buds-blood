"""Restrict the private wgpu-native build to the C API used by this renderer."""
from pathlib import Path
import re
import sys

if len(sys.argv) == 1:
    root = Path(__file__).resolve().parents[1]
    names = set()
    for folder in (root / ".build/pkg/ui/linux", root / "native"):
        for path in folder.glob("*.[ch]"):
            names.update(re.findall(r"\bwgpu[A-Z]\w*", path.read_text()))
    if "wgpuCreateInstance" not in names:
        sys.exit("Missing WGPU renderer sources")
    print("\n".join(sorted(names)))
else:
    used = set(Path(sys.argv[1]).read_text().split())
    exports = re.compile(r'#\[no_mangle\](\s*pub (?:unsafe )?extern "C" fn (wgpu\w+))')
    found = set()

    def retain(match):
        found.add(match[2])
        if match[2] in used:
            return match[0]
        return "#[allow(non_snake_case)]" + match[1]

    for path in Path(sys.argv[2]).glob("*.rs"):
        path.write_text(exports.sub(retain, path.read_text()))
    if used - found:
        sys.exit(f"Unmatched WGPU functions: {sorted(used - found)}")
