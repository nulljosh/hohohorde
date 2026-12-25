"""Draws the footer's pictures from the game: uv run --with pillow python tools/street.py"""
import subprocess
from pathlib import Path
from PIL import Image
R = Path(__file__).resolve().parent.parent; B = R / "build"
subprocess.run(["cc", "-O2", "-w", "-Icore", "tools/street.c", "-o", "build/street"], cwd=R, check=True)
size = {l.split()[0]: tuple(map(int, l.split()[1:])) for l in subprocess.run(["build/street", "build"], cwd=R, check=True, capture_output=True, text=True).stdout.splitlines()}
im = {n: Image.frombytes("RGBA", s, (B / f"{n}.rgba").read_bytes()) for n, s in size.items()}
w, h = size["cold"]; both = Image.new("RGB", (w, h * 2)); both.paste(im["cold"], (0, 0)); both.paste(im["warm"], (0, h))
both.quantize(128, dither=0).save(R / "site/street.png", optimize=True); im["walkers"].save(R / "site/walkers.png", optimize=True)
print(*(f"{p.name} {p.stat().st_size}" for p in (R / "site/street.png", R / "site/walkers.png")))
