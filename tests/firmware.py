"""Exercise the actual CLI trust boundary without connecting to Bluetooth."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib


def run(*args):
    return subprocess.run(args, check=True)


with tempfile.TemporaryDirectory() as tmp:
    os.environ["XDG_CONFIG_HOME"] = tmp
    trust = Path(tmp, "galaxy-buds-blood", "firmware")
    trust.mkdir(parents=True)
    file = Path(tmp, "test.bin")
    key = Path(tmp, "test.key")
    payload = b"SM-R177"
    data = struct.pack("<7I", 0xcafecafe, 39, 1, 5, zlib.crc32(payload), 28, 7)
    file.write_bytes(data + payload + bytes(4))

    def signature():
        return trust / (hashlib.sha256(file.read_bytes()).hexdigest() + ".sig")

    def rejected(*args):
        result = subprocess.run(["./buds", *args], capture_output=True, text=True)
        assert result.returncode == 1 and "Firmware blocked" in result.stderr, result

    rejected("--device", "1", "--flash", file, "--confirm")
    run("openssl", "genpkey", "-algorithm", "Ed25519", "-out", key)
    run("openssl", "pkeyutl", "-sign", "-rawin", "-inkey", key, "-in", file,
        "-out", signature())
    rejected("--firmware", file)
    run("openssl", "pkey", "-in", key, "-pubout", "-out", trust / "trusted.pem")
    run("./buds", "--firmware", file)
    valid = signature().read_bytes()
    signature().write_bytes(valid + b"x")
    rejected("--firmware", file)
    # Changing the trailer preserves all segment CRCs.
    file.write_bytes(file.read_bytes()[:-1] + b"x")
    signature().write_bytes(valid)
    rejected("--device", "1", "--flash", file, "--confirm")
