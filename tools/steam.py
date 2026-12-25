#!/usr/bin/env python3
"""The Steam pictures, drawn from the game itself: python3 tools/steam.py (needs Pillow). Writes docs/steam/."""
import subprocess, sys
from pathlib import Path
from PIL import Image
ROOT = Path(__file__).resolve().parent.parent; sys.path.insert(0, str(ROOT / "tools"))
import art
OUT, TICK = ROOT / "docs/steam", sys.argv[1] if len(sys.argv) > 1 else "18000"
subprocess.run(["clang", "-O2", "-std=gnu99", "-w", "-o", "build/steam", "tools/steam.c"], cwd=ROOT, check=True)


def look(g):
    im = Image.new("RGBA", (g.w, g.h))
    for (x, y), c in g.px.items():
        if c and 0 <= x < g.w and 0 <= y < g.h: im.putpixel((x, y), (*art.shown(c), 255))
    return im


def big(im, k): return im.resize((im.width * k, im.height * k), Image.NEAREST)


def scene(w, h, k, right=0, down=0):
    aw, ah = -(-w // k), -(-h // k)
    subprocess.run(["build/steam", TICK, str(aw), str(ah), str(right), str(down), "build/steam.ppm"], cwd=ROOT, check=True)
    return big(Image.open(ROOT / "build/steam.ppm").convert("RGB"), k).crop((0, 0, w, h))


def capsule(name, w, h, k, word, wk, right, down, left=None, top=None):
    im = scene(w, h, k, right, down); m = big(word, wk)
    im.paste(m, ((w - m.width) // 2 if left is None else left, (h - m.height) // 2 if top is None else top), m); im.save(OUT / name, optimize=True)


two = look(art.wordmark(("HO HO", "HORDE")))
capsule("header_920x430.png", 920, 430, 3, two, 4, 76, 26, left=36)
capsule("small_462x174.png", 462, 174, 2, two, 2, 58, 20, left=14)
capsule("main_1232x706.png", 1232, 706, 4, two, 6, 82, 32, left=36)
capsule("vertical_748x896.png", 748, 896, 4, two, 6, -6, 76, top=36)
capsule("library_600x900.png", 600, 900, 4, two, 5, -8, 70, top=50)
scene(3840, 1240, 5).save(OUT / "hero_3840x1240.png", optimize=True)
logo = Image.new("RGBA", (1280, 512)); m = big(two, 7); logo.paste(m, ((1280 - m.width) // 2, (512 - m.height) // 2), m); logo.save(OUT / "logo_1280x512.png", optimize=True)
face = look(art.icon())
big(face, 4).save(OUT / "shortcut_256x256.png"); big(face, 3).crop((4, 4, 188, 188)).convert("RGB").save(OUT / "app_184x184.jpg", quality=95)
# Five screenshots, exactly what a player sees: 480 by 270, four times up.
subprocess.run(["clang", "-O2", "-std=gnu99", "-w", "-DSHOTS", "-o", "build/steam_shots", "tools/steam.c"], cwd=ROOT, check=True)
for n in range(1, 7):
    subprocess.run(["build/steam_shots", str(n), "build/steam.ppm"], cwd=ROOT, check=True)
    big(Image.open(ROOT / "build/steam.ppm").convert("RGB"), 4).save(OUT / f"shot_{n}.png", optimize=True)
