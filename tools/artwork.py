"""Pack the embedded earbud pictures and verify all RGBA samples."""
from concurrent.futures import ThreadPoolExecutor
from tempfile import NamedTemporaryFile
from hashlib import sha256
from pathlib import Path
import re
from PIL import Image

cache = Path(".build/artwork")
cache.mkdir(exist_ok=True)
header = Path(".build/blood/native/images.h")


def encode(name):
    source = Path("assets", name)
    with Image.open(source) as image:
        if max(image.size) > 320:
            raise ValueError(f"{name} exceeds the 320px artwork buffer")
    target = cache / (sha256(b"cairo-rgba-v1" + source.read_bytes()).hexdigest() + ".webp")
    if not target.is_file():
        with Image.open(source) as image:
            rgba = image.convert("RGBA")
            # Match Cairo's premultiplied PNG rounding once, before embedding.
            pixels = bytearray(rgba.tobytes())
            for i in range(0, len(pixels), 4):
                alpha = pixels[i + 3]
                if alpha == 255:
                    continue
                for j in range(i, i + 3):
                    part = (pixels[j] * alpha + 127) // 255
                    pixels[j] = (part * 255 + alpha // 2) // alpha if alpha else 0
            rgba = Image.frombytes("RGBA", rgba.size, bytes(pixels))
            with NamedTemporaryFile(dir=cache, delete=False) as temp:
                path = Path(temp.name)
            try:
                rgba.save(path, format="WEBP", lossless=True, exact=True, method=5)
                with Image.open(path) as packed:
                    if packed.size != rgba.size or packed.convert("RGBA").tobytes() != rgba.tobytes():
                        raise ValueError(source)
                path.replace(target)
            finally:
                path.unlink(missing_ok=True)
    return f'#embed "../../artwork/{target.name}"'


pattern = re.compile(r'#embed "../assets/([^"]+\.png)"')
for path in Path("assets/line").glob("*.png"):
    with Image.open(path) as image:
        if max(image.size) > 108:
            raise ValueError(f"{path} exceeds the 108px line art buffer")
text = header.read_text()
names = pattern.findall(text)
with ThreadPoolExecutor(max_workers=8) as pool:
    paths = dict(zip(names, pool.map(encode, names)))
header.write_text(pattern.sub(lambda match: paths[match[1]], text))
