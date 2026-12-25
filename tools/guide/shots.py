#!/usr/bin/env python3
"""Turns script.json and the voice clips into the shot list tools/film.c reads. python3 tools/guide/shots.py SEED HERO > build/out/guide.txt
A shot is an event and a tick offset, or an event and "at": how far through the line it should happen."""
import json, re, subprocess, sys
from pathlib import Path
here = Path(__file__).resolve().parent
out = here.parent.parent / "build/out/voice"
out.mkdir(parents=True, exist_ok=True)
seed, hero = sys.argv[1:3]
script = json.loads((here / "script.json").read_text())
for i, x in enumerate(script):
    raw = out / f"{x['id']}.raw"
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", here / "voice" / f"{x['id']}.mp3", "-af", "loudnorm=I=-17:TP=-2", "-f", "s16le", "-ar", "44100", "-ac", "1", raw], check=True)
    ticks = raw.stat().st_size // 2 // 735
    event, n, *off = x["shot"].split()
    off = int(off[0]) if off else -int(ticks * x["at"])
    text = re.sub(r"\[[^\]]*\]\s*", "", x["say"]).upper().replace("/", " ")
    lines = []
    for part in re.split(r"(?<=[.!?,])\s+", text):
        words = part.split()
        while words:                      # never wider than the picture
            line = words.pop(0)
            while words and len(line) + 1 + len(words[0]) <= 30:
                line += " " + words.pop(0)
            if lines and len(lines[-1]) + len(line) < 24 and lines[-1][-1] in ",.":
                lines[-1] += " " + line
            else:
                lines.append(line)
    flags = "fd" + ("i" if i == 0 else "o" if i == len(script) - 1 else "")
    print(seed, hero, event, n, off, ticks + (70 if i == len(script) - 1 else 12), flags + "|" + " / ".join(lines[:12]) + "|" + str(raw))
