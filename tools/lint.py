"""Check all Blood rules except unavoidable Copy advice for C snapshots."""
import json
import subprocess
import sys

# Ptr.read() requires Copy. These types mirror fixed-size C state and buffers.
snapshots = {"buds.Chart", "buds.ConsoleHiddenState", "buds.ConsoleState",
             "buds.Levels", "buds.ScriptState"}
result = subprocess.run(["blood", "lint", "--json"], stdout=subprocess.PIPE, text=True)
if result.returncode:
    print(result.stdout, file=sys.stderr)
    sys.exit(result.returncode)
for item in json.loads(result.stdout)["findings"]:
    if (item["severity"] == "advice" and item["rule"] == "large_copy_struct"
            and item["def_name"] in snapshots):
        continue
    span = item["span"]
    print(f'{span["file"]}:{span["line"]} {item["rule"]} {item["message"]}')
