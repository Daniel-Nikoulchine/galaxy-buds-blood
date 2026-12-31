"""Generate a shared key pool and language ranges for native/i18n.c."""
from pathlib import Path
import struct
import sys

dest = Path(sys.argv[1])
pool = bytearray()
offsets = {}
rows = bytearray()
ranges = {}
for line in Path("assets/languages.tsv").read_bytes().splitlines():
    code, key, value = line.split(b"\t")
    if len(code) != 2 or not code.isalpha() or b"\0" in line:
        raise ValueError(line)
    if key not in offsets:
        offsets[key] = len(pool)
        pool.extend(key + b"\0")
    start, end = ranges.get(code, (len(rows), len(rows)))
    if end != len(rows):
        raise ValueError(f"Non-contiguous language {code!r}")
    if offsets[key] > 65535:
        raise ValueError("Translation key pool exceeds 16-bit offsets")
    rows.extend(struct.pack("<H", offsets[key]) + value + b"\0")
    ranges[code] = start, len(rows)

(dest / "translations.bin").write_bytes(pool + rows)
with (dest / "translations.h").open("w") as out:
    print('static const char data[] = {\n#embed "translations.bin"\n};', file=out)
    print('static const struct { char code[3]; unsigned start, end; } ranges[] = {', file=out)
    for code, (start, end) in ranges.items():
        print(f'    {{"{code.decode("ascii")}", {len(pool)+start}, {len(pool)+end}}},', file=out)
    print('};', file=out)
