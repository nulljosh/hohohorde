#!/usr/bin/env python3
"""Draws every sprite in Ho Ho Horde and writes core/art.h and icon.svg. No dependencies: python3 tools/art.py [--preview DIR]

Everything is drawn here, as text or as shapes, with the 30 colours in PAL. Nothing is borrowed.
One art pixel is one pixel of the game's picture. Light comes from the top left. Things have an ink outline.
Only the one you play has a gold rim: you are the light.

Five extra letters are not colours but slots the game fills in as it draws: 1 wall, 2 wall in shade, 3 trim,
4 window glass, 5 window glint. That is how one drawing becomes twelve houses, dark or lit, and one gift becomes many.
"""
import math, struct, sys, zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAL = {
    "k": "0c1024", "n": "1a2550", "d": "2a3f86", "b": "3d6bd0", "B": "66a8f2", "q": "a4e4fa", "i": "f4faff",
    "T": "d2def5", "S": "95a3cc", "s": "566190",
    "w": "6f1d3c", "r": "d42f48", "o": "f26d3d", "P": "ff9bb5",
    "a": "f5a524", "y": "ffdf70", "c": "fff7dc",
    "m": "0f3b3c", "g": "1c7d54", "G": "4fc56e", "M": "c2f3a0",
    "h": "43262f", "H": "93503c", "t": "d08c50", "p": "f8cda4",
    "v": "3b2b74", "V": "7c5ed6", "l": "bfa9f7",
    "e": "1aa39c", "E": "0f5f6b",
}
RGB = {k: tuple(bytes.fromhex(v)) for k, v in PAL.items()}
SLOTS = "12345"
SLOT_LOOK = {"1": "H", "2": "h", "3": "w", "4": "y", "5": "c"}   # how a slot looks in a preview
ART = {}      # name: [Grid, ...]
GROUND = {}   # name: rows of ramp steps, 0 dark to 4 light, 5 and 6 accents, 7 ink


class Grid:
    def __init__(self, w, h):
        self.w, self.h, self.px = w, h, {}

    def set(self, x, y, c):
        x, y = int(x), int(y)
        if 0 <= x < self.w and 0 <= y < self.h:
            if c == ".":
                self.px.pop((x, y), None)
            else:
                self.px[x, y] = c

    def stamp(self, rows, ox=0, oy=0):
        for y, row in enumerate(rows):
            for x, c in enumerate(row):
                if c != ".":
                    self.set(ox + x, oy + y, c)
        return self

    def blob(self, cx, cy, rx, ry, ramp):
        """An ellipse lit from the top left. ramp runs dark to light."""
        for y in range(self.h):
            for x in range(self.w):
                dx, dy = (x + .5 - cx) / rx, (y + .5 - cy) / ry
                if dx * dx + dy * dy <= 1:
                    lit = (-dx * .5 - dy * .85 + 1) / 2
                    self.set(x, y, ramp[min(len(ramp) - 1, max(0, int(lit * len(ramp))))])
        return self

    def poly(self, pts, c):
        for y in range(self.h):
            for x in range(self.w):
                px, py, inside = x + .5, y + .5, False
                for (x1, y1), (x2, y2) in zip(pts, pts[1:] + pts[:1]):
                    if (y1 > py) != (y2 > py) and px < (x2 - x1) * (py - y1) / (y2 - y1) + x1:
                        inside = not inside
                if inside:
                    self.set(x, y, c(x, y) if callable(c) else c)
        return self

    def line(self, x0, y0, x1, y1, c):
        n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
        for i in range(n + 1):
            self.set(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
        return self

    def mirror(self):
        for (x, y), c in list(self.px.items()):
            if x < self.w / 2:
                self.px[self.w - 1 - x, y] = c
        return self

    def outline(self, c="k"):
        edge = {(x + a, y + b) for x, y in self.px for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))} - set(self.px)
        for x, y in edge:
            self.set(x, y, c)
        return self

    def copy(self):
        n = Grid(self.w, self.h)
        n.px = dict(self.px)
        return n

    def moved(self, dy, rows):
        """A copy with the rows given moved down by dy. The rest stays."""
        n = Grid(self.w, self.h)
        for (x, y), c in self.px.items():
            if y not in rows:
                n.px[x, y] = c
        for (x, y), c in self.px.items():
            if y in rows:
                n.set(x, y + dy, c)
        return n


def text(rows):
    rows = [r.strip() for r in rows.split("\n") if r.strip()]
    w = max(map(len, rows))
    assert all(len(r) == w for r in rows), [(i, len(r), r) for i, r in enumerate(rows) if len(r) != w]
    return Grid(w, len(rows)).stamp(rows)


def framed(g, c="k"):
    """Room for an outline on every side, then the outline."""
    out = Grid(g.w + 2, g.h + 2)
    out.px = {(x + 1, y + 1): v for (x, y), v in g.px.items()}
    return out.outline(c)


def turns(g):
    """Quarter turns only. Any other angle breaks the pixel grid."""
    out = [g]
    for _ in range(3):
        n = Grid(g.h, g.w)
        n.px = {(g.h - 1 - y, x): c for (x, y), c in g.px.items()}
        out.append(n)
        g = n
    return out


def ring(size, r, thick, c):
    g = Grid(size, size)
    for y in range(size):
        for x in range(size):
            d = math.hypot(x + .5 - size / 2, y + .5 - size / 2)
            if r - thick < d <= r:
                g.set(x, y, c(x, y) if callable(c) else c)
    return g


def bobbed(g, rows, dy=1):
    return [g, g.moved(dy, set(rows))]


# --- The ones you play. Sixteen wide, a big head, and something in the hand. ---

FEET = {"stand": ["....kHHkkHHk....", "....kkkkkkkk...."], "left": ["....kHHkkkk.....", "....kkkk........"], "right": [".....kkkkHHk....", "........kkkk...."]}


def player(rows, boot="H"):
    """Three frames: stand, left foot, right foot. The body drops a pixel on the stand. The gold rim is the lamp."""
    body = text(rows)
    assert body.w == 16, body.w
    out = []
    for pose in ("stand", "left", "right"):
        g = Grid(18, body.h + 4)
        g.stamp([r.replace("H", boot) for r in FEET[pose]], 1, body.h + 1)
        for (x, y), c in body.px.items():
            g.set(x + 1, y + 1 + (pose == "stand"), c)
        out.append(g.outline("y"))
    return out


ART["lamplighter"] = player("""
    ......kk........
    .....kiik.......
    ....kkrrkkk.....
    ...krrrorrrk....
    ..krrrrrrorrk...
    ..kiiiiiiiiTk...
    ..kHpppppppHk...
    ..kppkpppkppk...
    ..kppkpppkppk.kk
    ..kPpppppppPkkak
    ...kGGGGGGGGkyck
    ..kdGdddddddkyak
    .kpkdddbdddkpkk.
    ..kddddbdddk....
    ..kdddddddddk...
    ...kkkkkkkkk....
""")
ART["wren"] = player("""
    ................
    .....kkkkkk.....
    ....kHHHHHHk....
    ...kHHtHHHHhk.k.
    ...kHHHHHHHhkktk
    ...kooooooookkHk
    .kkkHHHHHHHHkkHk
    kHHtHHHHHHHHhhHk
    .kkkhhhhhhhhkkHk
    ..khppkppkpphkHk
    ..kpppkppkpppkHk
    ..ktppppppppkkHk
    ...kiooooooikkHk
    ..kooioooiookpHk
    .kpkoooyoookkkHk
    ..kwwooooowwk.k.
""")
ART["raccoon"] = player("""
    .......kk.......
    ......kyyk......
    ......krrk......
    .....kryrrk.....
    ..kkkrrrryrkkk..
    .kSSkiiiiiikSSk.
    .kSsSSSSSSSSsSk.
    .kSkkkkSSkkkkSk.
    .kSkkikSSkikkSk.
    .kSSkkTTTTkkSSk.
    ..kSTTTkkTTTSk..
    ...kTTTTTTTTk...
    ..kkrrrrrrrrkkk.
    ..kSrSTTTTSrSksk
    .kskSTTTTTTSkSsk
    ..kSSTTTTTTSSkk.
""", "s")
ART["witch"] = player("""
    .........kk.....
    ........keEk....
    .......keeEk....
    ......keeeek....
    .....keeeeEk....
    ....krryrrrrk...
    .kkkeeeeeeeekkk.
    keeeeeeeeeeeeEEk
    .kkkTpppppppTkk.
    ..kTppkppkppTk..
    ..kTppkppkppTk..
    ..kTTpppPppTTk..
    ...kvVVVVVVvk...
    ..kvVVyVVVVVvk..
    .kpkVVVVVVVVkpk.
    ..kvvVVVVVVvvk..
""", "v")
ART["jack"] = player("""
    ..........kk....
    .........kiik...
    ......kkkrrk....
    .....krrrrrk....
    ....krrrrrrk....
    ...kiiiiiiiTk...
    ..kooaoooaoook..
    .kooaoooooaooHk.
    .kokkaoookkaoHk.
    .koykaoooykaoHk.
    .kooaokkkoaooHk.
    .kokykykykykoHk.
    ..kookkkkkkooHk.
    ...kkwwGwwwkkk..
    .kykwwwwwwwwkyk.
    ..kwwrwwwwrwwk..
""", "h")

# --- The crowd. Things left out in the cold, which got up. Ink outline, one loud colour each. ---

ART["flurry"] = [framed(text(r)) for r in ("""
    ....i....
    .q..i..q.
    ..q.i.q..
    ...qiq...
    iiiiBiiii
    ...qiq...
    ..q.i.q..
    .q..i..q.
    ....i....
""", """
    i.......i
    .i..q..i.
    ..i.q.i..
    ...iqi...
    .qqqBqqq.
    ...iqi...
    ..i.q.i..
    .i..q..i.
    i.......i
""")]
SNOWLING = text("""
    ....kkkkkk....
    ...kiiiiiik...
    ..kiiiiiiiTk..
    ..kikkiikkTk..
    ..kiiiooaiTk..
    ..kTikkkkiSk..
    ...kkTTTTkk...
    ..kbBBBBBBbk..
    .kkiiiiibBbkk.
    kTiiiiikiibTSk
    kiiiiiiiiiiTSk
    kiiiiikiiiTTSk
    kTiiiiiiiTTSSk
    .kTTTTTTTSSSk.
    ..kkkkkkkkkk..
""")
ART["snowling"] = bobbed(SNOWLING, range(0, 7))
COAL = text("""
    ..........
    ..kkkkkk..
    .kSSSsssk.
    kSqkSsqksk
    kSsssssssk
    ksqkqkqksk
    ksssssssnk
    .knnnnnnk.
    ..kkkkkk..
""")
ART["coal"] = [COAL, COAL.moved(-1, set(range(1, 9)))]
GINGER = """
    ....kkkkkk....
    ...kttttttk...
    ..kttttttttk..
    ..ktikttiktk..
    ..kttttttttk..
    ..ktittiittk..
    ...kttiittk...
    .kkkkttttkkkk.
    kttittrttittHk
    ktHittttttiHHk
    .kkkttrtttkkk.
    ...kttttttk...
"""
ART["ginger"] = [text(GINGER + f) for f in ("""
    ..ktttkkttHk..
    ..kttikkitHk..
    ..ktHk..kHHk..
    ..kkk....kkk..
""", """
    ..ktttkkttHk..
    ..kttikkitHk..
    ..ktHk...kkk..
    ..kkk.........
""")]
PUDDING = text("""
    ......kk.kk.....
    .....kGGkGGk....
    ....kkGrrrGkk...
    ...kiiiirriiik..
    ..kiiiiiiiiiiTk.
    .kiiiiiiiiiiiTTk
    .kihiihhiihiihTk
    khhhhqkhhqkhhhhk
    khHhhqkhhqkhHhhk
    khhhhhhhhhhhhhhk
    khhHhkkkkkkhhHhk
    .khhhhhhhhhhhhk.
    ..kkhhhhhhhhkk..
    ....kkkkkkkk....
""")
ART["pudding"] = bobbed(PUDDING, range(0, 7))
NUT = """
    ....kkkkkkkk....
    ...kdBddddddk...
    ...kdBddddddk...
    ...kdBddddddk...
    ...kyyayyayyk...
    ..kkkkkkkkkkkk..
    ..kipppppppiTk..
    ..kikkppkkpiTk..
    ..kipqpppqpiTk..
    ..kiiiiiiiiiTk..
    ..kkikikikikkk..
    ..kkikikikikkk..
    .kkrrrrrrrrrrkk.
    kyyrryrrryrrwyyk
    kprrrrrrrrrrwwpk
    kpkrryrrryrrwkpk
    .kkrrrrrrrrwwkk.
    ..kkyyyyyyyykk..
"""
ART["nutcracker"] = [text(NUT + f) for f in ("""
    ..kdddkkkkdddk..
    ..kddbk..kddbk..
    ..kkkkk..kkkkk..
    ..kkkkk..kkkkk..
""", """
    ..kdddkkkkdddk..
    ..kddbk..kkkkk..
    ..kkkkk..kkkkk..
    ..kkkkk.........
""")]


def line_arm(g, x0, y0, x1, y1, twig=True):
    g.line(x0, y0, x1, y1, "H")
    g.line(x0, y0 + 1, x1, y1 + 1, "h")
    if twig:
        g.line(x1, y1, x1 + (2 if x1 > x0 else -2), y1 - 3, "H")
        g.line(x1, y1, x1 + (3 if x1 > x0 else -3), y1 + 1, "H")


def drift(step):
    """Old Drift: the snowman nobody finished, three storeys tall."""
    w, h = 46, 48
    g = Grid(w, h)
    cx = 23
    line_arm(g, cx - 9, 23 + step, cx - 21, 14 + step * 2)
    line_arm(g, cx + 9, 23 + step, cx + 21, 16 - step)
    g.blob(cx, 36, 15, 11, "sSTTii")
    g.blob(cx, 23 + step, 11.5, 9, "sSTTii")
    g.blob(cx, 11 + step, 8.5, 7.5, "SSTiii")
    for x in range(cx - 8, cx + 9):
        for y in (17 + step, 18 + step):
            g.set(x, y, "r" if (x // 2) % 2 else "w")
    g.poly([(cx + 3, 19 + step), (cx + 8, 19 + step), (cx + 9, 29 + step), (cx + 4, 29 + step)], lambda x, y: "r" if (y // 2) % 2 else "w")
    g.poly([(cx - 6, 0 + step), (cx + 6, 0 + step), (cx + 7, 5 + step), (cx - 7, 5 + step)], lambda x, y: "S" if x < cx - 2 else "s")
    for x in range(cx - 9, cx + 10):
        g.set(x, 5 + step, "s")
        g.set(x, 6 + step, "k")
    for ex in (cx - 5, cx + 2):
        for a, b, c in ((0, 0, "k"), (1, 0, "k"), (2, 0, "k"), (0, 1, "k"), (1, 1, "q"), (2, 1, "k")):
            g.set(ex + a, 9 + step + b, c)
    g.poly([(cx - 1, 11.5 + step), (cx + 7, 13 + step), (cx - 1, 14.5 + step)], lambda x, y: "o" if y < 13 + step else "a")
    for i, mx in enumerate(range(cx - 5, cx + 5, 2)):
        g.set(mx, 15 + step + (0 if i in (0, 4) else 1), "k")
    for by in (23, 27):
        g.set(cx - 1, by + step, "k")
        g.set(cx, by + step, "k")
    for by in (33, 38):
        g.set(cx - 1, by, "k")
        g.set(cx, by, "k")
    return framed(g)


def fruitcake(step):
    """The Fruitcake. Nobody wanted it, so it has had years to get this big."""
    w, h = 40, 30
    g = Grid(w, h)
    for lx in (8, 27):
        up = step if lx == 8 else 1 - step
        for x in range(lx, lx + 5):
            for y in range(24, 29 - up):
                g.set(x, y, "h")
    for y in range(6, 25):
        inset = 2 if y in (6, 24) else 1 if y in (7, 23) else 0
        for x in range(2 + inset, 38 - inset):
            g.set(x, y, "t" if y < 10 and x < 26 else "H" if x < 27 else "h")
    for i, (x, y) in enumerate(((5, 13), (10, 20), (9, 15), (17, 12), (20, 21), (28, 14), (32, 20), (31, 11), (25, 19), (14, 17))):
        c = "rGyrPGyrGP"[i]
        g.set(x, y, c)
        g.set(x + 1, y, c)
        g.set(x, y + 1, c)
        g.set(x + 1, y + 1, "w" if c == "r" else "g" if c == "G" else "a")
    for x in range(3, 37):
        drip = 3 + (x * 7 % 5 == 0) * 3 + (x * 3 % 7 == 0) * 2
        for y in range(4, 4 + drip):
            g.set(x, y, "i" if x < 24 else "T")
    for x in range(5, 35):
        g.set(x, 3, "i" if x < 24 else "T")
    for ex in (12, 23):
        for a in range(4):
            g.set(ex + a, 13, "k")
            g.set(ex + a, 14, "q" if a in (1, 2) else "k")
            g.set(ex + a, 15, "k")
    for x in range(15, 24):
        g.set(x, 19 + (1 if x in (15, 23) else 0), "k")
    return framed(g)


def wreath(step):
    """The Wreath: holly with nothing in the middle but two cold eyes. It rolls."""
    s = 38
    g = Grid(s, s)
    c0 = s / 2
    for y in range(s):
        for x in range(s):
            dx, dy = x + .5 - c0, y + .5 - c0
            d = math.hypot(dx, dy)
            a = math.atan2(dy, dx) + step * .22
            lobe = 1.6 * abs(math.sin(a * 7))
            if d < 8.5:
                g.set(x, y, "n" if d < 7.5 else "k")
            elif d <= 15 + lobe:
                c = "G" if dx + dy < -5 else "g" if dx + dy < 9 else "m"
                if int((a + math.pi) * 21 / math.pi) % 3 == 0 and c != "G":
                    c = "m"
                g.set(x, y, c)
    for i in range(6):
        a = i * math.pi / 3 + .5 + step * .22
        g.blob(c0 + 12 * math.cos(a), c0 + 12 * math.sin(a), 2.4, 2.4, "wrrP")
    for ex in (c0 - 5, c0 + 2):
        for b in range(3):
            g.set(ex, c0 - 2 + b, "q")
            g.set(ex + 1, c0 - 2 + b, "i" if b == 0 else "q")
    return framed(g)


ART["drift"] = [drift(0), drift(1)]
ART["fruitcake"] = [fruitcake(0), fruitcake(1)]
ART["wreath"] = [wreath(0), wreath(1)]


def snuffer(step):
    """The Snuffer. A lamplighter's coat and pole, a brass cone where the flame should be, cold light where his face was."""
    w, h = 58, 66
    g = Grid(w, h)
    cx = 27
    for y in range(24, 63):
        half = 9 + (y - 24) * .24
        for x in range(w):
            d = x + .5 - cx
            if abs(d) < half and y < 61 + ((x * 5 + step * 2) % 4) - 2:
                c = "v" if d < half * .45 else "n"
                if int(d + 40) % 6 == 0 and y > 34:
                    c = "n"
                if d < -half + 2:
                    c = "V"
                g.set(x, y, c)
    for y in range(30, 60, 5):
        g.set(cx, y, "q")
    g.blob(cx - 10, 27 + step, 6, 5, "nvvVV")
    g.blob(cx + 10, 27 + step, 6, 5, "nnvvV")
    g.poly([(cx - 15, 28), (cx - 10, 28), (cx - 11, 44), (cx - 16, 44)], lambda x, y: "V" if x < cx - 13 else "v")
    g.poly([(cx + 10, 28), (cx + 16, 28), (cx + 20, 40), (cx + 15, 42)], "n")
    for y in range(44, 54):
        for x in range(cx - 19, cx - 9):
            g.set(x, y, "s" if x in (cx - 19, cx - 10) or y in (44, 53) else "E")
    g.blob(cx - 14.5, 49.5 + step * .5, 2.6, 3.2, "eqqii" if step else "Eeqqi")
    g.set(cx - 15, 43, "S")
    g.set(cx - 14, 43, "S")
    g.poly([(cx - 9, 21), (cx + 9, 21), (cx + 9, 26), (cx - 9, 26)], lambda x, y: "E" if (x // 3) % 2 else "e")
    g.poly([(cx + 5, 26), (cx + 10, 26), (cx + 12 + step, 40), (cx + 7 + step, 40)], lambda x, y: "E" if (y // 3) % 2 else "e")
    g.blob(cx, 16, 7, 6.5, "kk")
    for x, y in ((cx - 4, 15), (cx - 3, 15), (cx + 2, 15), (cx + 3, 15)):
        g.set(x, y, "q")
        g.set(x, y + 1, "i" if step else "q")
    for y in range(0, 11):
        for x in range(cx - 6, cx + 6):
            g.set(x, y, "q" if y in (8, 9) else "v" if x < cx - 3 else "n")
    for x in range(cx - 10, cx + 10):
        g.set(x, 11, "v" if x < cx else "n")
        g.set(x, 12, "n")
    for x in range(cx - 6, cx + 4):
        g.set(x, 0, "i")
    px = cx + 21
    for y in range(13, 64):
        g.set(px, y, "t" if y % 7 else "H")
        g.set(px + 1, y, "H")
    for y in range(1, 14):
        half = 1 + (y - 1) * .42
        for x in range(w):
            d = x + .5 - (px + 1)
            if abs(d) <= half:
                g.set(x, y, "y" if d < -half * .3 else "a" if d < half * .4 else "H")
    for x in range(px - 5, px + 8):
        g.set(x, 14, "h")
    g.blob(cx + 19, 38, 3.5, 3, "sSST")
    return framed(g)


ART["snuffer"] = [snuffer(0), snuffer(1)]

# --- The eight from Ringtails, out carolling. One body, eight heads. ---

BODY = """
    ..11111111..
    .1111111112.
    .11k1111k12.
    .1113nn3112.
    .1133333312.
    ..ssssssss..
    .S1133331t..
    .1113333112.
    .1113333112.
    ..11....11..
"""


def critter(ears, swap, extra=()):
    rows = [r.strip() for r in (ears + BODY).split("\n") if r.strip()]
    g = Grid(12, len(rows))
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != ".":
                g.set(x, y, swap.get(c, c))
    for x, y, c in extra:
        g.set(x, y, c)
    return [framed(g), framed(g.moved(1, set(range(len(rows) - 1))))]


ART["c_raccoon"] = critter(".11......11.\n.111....111.", {"1": "S", "2": "s", "3": "T", "n": "k", "s": "r", "S": "r", "t": "S"},
                           [(2, 4, "s"), (3, 4, "i"), (4, 4, "s"), (7, 4, "s"), (8, 4, "i"), (9, 4, "s"), (2, 5, "s"), (9, 5, "s")])
ART["c_penguin"] = critter("............\n...111111...", {"1": "d", "2": "n", "3": "i", "n": "a", "s": "B", "S": "B", "t": "d"}, [(3, 4, "i"), (8, 4, "i")])
ART["c_duck"] = critter("............\n....1111....", {"1": "y", "2": "a", "3": "y", "n": "o", "s": "g", "S": "g", "t": "y"}, [(4, 6, "o"), (5, 6, "o"), (6, 6, "o"), (7, 6, "o")])
ART["c_bear"] = critter(".11......11.\n.1h1....1h1.", {"1": "H", "2": "h", "3": "t", "n": "k", "s": "G", "S": "G", "t": "H"})
ART["c_cat"] = critter(".1........1.\n.11......11.", {"1": "T", "2": "S", "3": "i", "n": "P", "s": "V", "S": "V", "t": "T"}, [(1, 5, "S"), (10, 5, "S")])
ART["c_fox"] = critter(".k........k.\n.11......11.", {"1": "o", "2": "w", "3": "i", "n": "k", "s": "b", "S": "b", "t": "i"}, [(1, 5, "i"), (2, 5, "i"), (9, 5, "i"), (10, 5, "i")])
ART["c_frog"] = critter("..11....11..\n.1i11111i11.", {"1": "G", "2": "g", "3": "M", "n": "g", "s": "o", "S": "o", "t": "G"},
                        [(2, 1, "k"), (8, 1, "k"), (3, 4, "G"), (8, 4, "G"), (4, 6, "g"), (5, 6, "g"), (6, 6, "g"), (7, 6, "g")])
ART["c_rabbit"] = critter("...11..11...\n...1P..P1...\n...1P..P1...\n...1P..P1...", {"1": "i", "2": "T", "3": "i", "n": "P", "s": "q", "S": "q", "t": "i"})

# --- Light to gather, and things to pick up. ---

ART["spark"] = [framed(text(r)) for r in ("""
    ..y..
    .yay.
    yacay
    .yay.
    ..y..
""", """
    .....
    ..y..
    .ycy.
    ..y..
    .....
""")]
ART["star"] = [framed(text(r)) for r in ("""
    ...M...
    ...M...
    .GMiMG.
    MMiiiMM
    .GMiMG.
    ...M...
    ...M...
""", """
    .......
    ...M...
    ..GMG..
    .MMiMM.
    ..GMG..
    ...M...
    .......
""")]
ART["comet"] = [framed(text("""
    ....l....
    ....l....
    ..V.P.V..
    ...PiP...
    llPiiiPll
    ...PiP...
    ..V.P.V..
    ....l....
    ....l....
"""))]
ART["cocoa"] = [text("""
    ..i...i....
    ...i.i.....
    .kkkkkkkk..
    kiiiiiiiikk
    khHHHHHHkTk
    krrrrrrrkTk
    krrirrrrkk.
    krrrrrrwk..
    .kwwwwwk...
    ..kkkkk....
""")]
ART["mistletoe"] = [framed(text("""
    ....rr.....
    ...rrrr....
    ....HH.....
    .gG.Hh.Gg..
    gGGgHhgGGg.
    .gGGiiGGg..
    ..ggiiigg..
    ...giiig...
    ....iii....
"""))]
ART["cracker"] = [text("""
    k..kkkkkkk..k
    kkkrryrryrkkk
    kyrgyrryrgyrk
    kkkrryrryrkkk
    k..kkkkkkk..k
""")]
ART["gift"] = [text("""
    ..kk.kk..
    .k3kkk3k.
    kkk333kkk
    k1113111k
    k1113112k
    k3333333k
    k1113112k
    k1113122k
    kkkkkkkkk
""")]
ART["bauble"] = [text("""
    ..kkk..
    ..kyk..
    .kkkkk.
    k11511k
    k15112k
    k11112k
    k11122k
    .k222k.
    ..kkk..
""")]
ART["sled"] = [text("""
    .kkkkkkkkkkkkkkk..
    kHtHHtHHtHHtHHtHk.
    kHtHHtHHtHHtHHtHkk
    khhhhhhhhhhhhhhhrk
    .kkrkkkkkkkkkrkkrk
    ..krk.......krkrk.
    kkkrkkkkkkkkkrrk..
    krrrrrrrrrrrrrk...
    .kkkkkkkkkkkkk....
""")]
ART["bell"] = [framed(text("""
    ...aa...
    ..yyya..
    .yyyyaa.
    .yiyyaa.
    .yiyyaa.
    yyyyyaaa
    yyyyyaaa
    ...oo...
"""))]

# --- What your weapons look like in the air. Warm, always. ---

ART["snowball"] = [framed(text(r)) for r in ("""
    .iii.
    iiiiT
    iiiTT
    iiTTS
    .TTS.
""", """
    .iiT.
    iiiTT
    iiiTS
    iTTTS
    .TSS.
""")]
ART["cane"] = turns(text("""
    ...kkkkk....
    ..kiriirk...
    .kirkkkirk..
    .krk...kik..
    .kik...krk..
    .kkk...kik..
    .......krk..
    .......kik..
    .......krk..
    .......kik..
    .......krk..
    .......kkk..
"""))
ART["holly"] = turns(framed(text("""
    ....G....
    .G.GGG.g.
    .GGGGGgg.
    GGGGGgggg
    .GGGgggg.
    .G.ggg.g.
    ...rrw...
    ...rrw...
""")))
ART["firespark"] = [framed(text(r)) for r in ("""
    .c.
    cyc
    .c.
""", """
    y.y
    .c.
    y.y
""")]
ART["chestnut"] = [framed(text("""
    ..HH..
    .HHHh.
    HHtHhh
    HttHhh
    .hhhh.
"""))]
ART["glow"] = [framed(text(r), "a") for r in ("""
    .yy.
    yccy
    yccy
    .yy.
""", """
    ....
    .cy.
    .yc.
    ....
""")]
ART["note"] = [text("""
    ...kkk.
    ...kyyk
    ...kyak
    ...kyk.
    .kkkyk.
    kyyyyk.
    kyyyak.
    .kkkk..
""")]
ART["pop"] = [ring(26, 6, 9, "c"), ring(26, 10, 7, lambda x, y: "c" if (x * y) % 5 else "y"), ring(26, 12.6, 4.5, lambda x, y: "a" if (x + y * 2) % 7 else "y"), ring(26, 13, 2, lambda x, y: "o" if (x * 3 + y) % 5 < 2 else ".")]
ART["puff"] = [ring(14, 4.5, 9, "i"), ring(14, 6, 3.4, lambda x, y: "i" if y < 7 else "T"), ring(14, 6.8, 1.6, lambda x, y: "T" if (x + y) % 5 else "."), ring(14, 7, 1.2, lambda x, y: "S" if (x * 3 + y) % 7 < 2 else ".")]
for n, w, h in (("shadow_s", 12, 4), ("shadow_m", 18, 6), ("shadow_l", 32, 9), ("shadow_xl", 48, 12)):
    ART[n] = [Grid(w, h).blob(w / 2, h / 2, w / 2, h / 2, "k")]

# --- Cards. Twelve across. ---

ICONS = {
    "snowball": """
        ..........
        ...iiii...
        ..iiiiiT..
        .iiiiiiTT.
        .iiiiiTTT.
        .iiiiTTTS.
        .iiTTTTSS.
        ..TTTTSS..
        ...TSSS...
        ..........
    """,
    "holly": """
        ...G......
        ..GGG..g..
        .GGGGGgg..
        GGGGGgggg.
        .GGGgggg..
        ..GGggg...
        ...rrgrr..
        ..rrPrrrw.
        ..rrrwrrw.
        ...ww.ww..
    """,
    "hearth": """
        ....y.....
        ...yy..y..
        ..yay.yy..
        ..aaayay..
        .oaayaao..
        .oaycyao..
        .ooaccao..
        ..ooaao...
        hHHHHHHHHh
        .hHhHhHhh.
    """,
    "sparkler": """
        .c...c..y.
        ..y.c..c..
        .c.ycy....
        ...ycyc.c.
        .y.cyc....
        ..c..s.y..
        ......s...
        .......s..
        ........s.
        .........s
    """,
    "chestnut": """
        ....yy....
        ...ycc....
        ....y.....
        ...HHHH...
        ..HHHHHh..
        .HHHtHHhh.
        .HHttHHhh.
        .HtttHhhh.
        ..hhhhhh..
        ..........
    """,
    "bell": """
        ....aa....
        ...yyya...
        ..yyyyaa..
        ..yiyyaa..
        ..yiyyaa..
        ..yyyyaa..
        .yyyyyaaa.
        yyyyyyaaaa
        ....oo....
        ....oo....
    """,
    "staff": """
        .......tt.
        ......tHHt
        ......HHt.
        .....HH...
        ....HH....
        ...HH.....
        ..HH......
        .HH.......
        hH........
        h.........
    """,
    "mittens": """
        ..........
        ..rrr.....
        .rrrrr.r..
        .rorrrrrr.
        .rorrrrrw.
        .rrrrrrww.
        .rrrrrrw..
        ..rrrrww..
        ..iiiiiT..
        ..iiiiTT..
    """,
    "cocoa": """
        ..i...i...
        ...i.i....
        ..........
        iiiiiii...
        hHHHHHHTT.
        rrrrrrr.T.
        rrirrrrTT.
        rrrrrrw...
        .rrrrww...
        ..wwww....
    """,
    "boots": """
        ..iiiiT...
        ..iiiiT...
        ..HHHHh...
        ..HHHHh...
        ..HtHHh...
        ..HHHHhh..
        .HHHHHHhh.
        HHtHHHHHhh
        HHHHHHHhhh
        kkkkkkkkkk
    """,
    "scarf": """
        ..GGGGGG..
        .GGGGGGGg.
        .GiGiGiGg.
        .GGGGGGGg.
        ..ggGGGg..
        ....GGg...
        ....GiG...
        ....GGg...
        ....GiG...
        ....g.g...
    """,
    "tinsel": """
        y.........
        ya...c....
        .ya.cyc...
        ..ya.c....
        ..aya.....
        ...aya..c.
        ....ayaycy
        c....aya..
        yc....aya.
        c......ay.
    """,
    "coat": """
        ...dd.dd..
        ..dddBddd.
        .dddbbdddd
        dddbydbddn
        dd.bbdb.dn
        dd.bydb.dn
        ...bbdb...
        ...bydb...
        ...bbdn...
        ...dddn...
    """,
    "stocking": """
        ..iiiiiiT.
        ..iiiiiTT.
        ...rrrrw..
        ...rrorw..
        ...rrrrw..
        ..rrrrrw..
        .rrrrrrw..
        rrorrrww..
        rrrrrww...
        .wwwww....
    """,
    "mistletoe": """
        ....rr....
        ...rrrr...
        ....HH....
        .gG.Hh.Gg.
        gGGgHhgGGg
        .gGGiiGGg.
        ..ggiiigg.
        ...giiig..
        ....iii...
        ..........
    """,
    "cane": """
        ...iiri...
        ..ir..ir..
        ..ri...ri.
        ..ir...ir.
        .......ri.
        .......ir.
        .......ri.
        .......ir.
        .......ri.
        ..........
    """,
}
for n, rows in ICONS.items():
    ART["icon_" + n] = [framed(text(rows))]


# --- Trees, lamps, the clock and the houses. ---

def pine(w, h):
    """A pine under snow: tiers lit on the left, snow lying on each."""
    g = Grid(w, h)
    cx, trunk = w / 2, max(3, h // 7)
    for y in range(h - trunk - 1, h):
        g.set(int(cx - 1), y, "H")
        g.set(int(cx), y, "h")
    tiers, body = (3 if h >= 24 else 2), h - trunk
    for t in range(tiers):
        y0, y1 = int(body * t / (tiers + .8)), int(body * (t + 1.8) / (tiers + .8))
        wide = w / 2 * (t + 1.9) / (tiers + .9)
        for y in range(y0, y1):
            k = (y - y0 + 1) / (y1 - y0)
            half = max(.6, wide * k)
            for x in range(w):
                d = x + .5 - cx
                if abs(d) > half:
                    continue
                c = "G" if d < -half * .2 else "m" if d > half * .5 else "g"
                snow = (y - y0) < 1.5 + (y1 - y0) * .22 + (2 if d < 0 else 0) - abs(d) * .16 + ((x * 5 + t * 3) % 3 == 0)
                if snow:
                    c = "i" if d < half * .25 else "T"
                elif (x * 3 + y * 5 + t) % 11 == 0:
                    c = "m"
                g.set(x, y, c)
    return framed(g)


ART["pine"] = [pine(21, 31)]
ART["pine_s"] = [pine(13, 19)]
ART["lamp"] = [text("""
    ...kkk...
    ..kkskk..
    .ks555sk.
    .k54445k.
    .k54445k.
    .ks444sk.
    ..kkskk..
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ...ksk...
    ..kkskk..
    .kiissTk.
    .kkkkkkk.
""")]


def clock():
    """The Gastown Steam Clock: bronze, a glass case, whistles on top. The game draws the hands and the steam."""
    w, h = 24, 58
    g = Grid(w, h)
    cx = w // 2
    for y in range(49, 57):
        for x in range(3, cx):
            g.set(x, y, "S" if y < 51 else "s")
    for x in range(1, cx):
        g.set(x, 56, "i" if x < 9 else "T")
    for y in range(22, 49):
        for x in range(6, cx):
            edge = x == 6 or y in (22, 48)
            g.set(x, y, "H" if edge else "h" if x == 7 else "d" if (y // 3 + x) % 4 else "b")
    for y in range(26, 46, 4):
        g.set(cx - 1, y, "y")
        g.set(cx - 1, y + 1, "a")
    for y in range(18, 22):
        for x in range(4, cx):
            g.set(x, y, "t" if y == 18 else "H")
    for y in range(4, 18):
        for x in range(2, cx):
            g.set(x, y, "H" if x < 4 or y in (4, 17) else "h")
    for y in range(6, 16):
        for x in range(5, cx):
            if (x + .5 - cx) ** 2 + (y + .5 - 11) ** 2 < 27:
                g.set(x, y, "4")
    for x in range(3, cx):
        g.set(x, 3, "i")
        g.set(x, 2, "i" if x > 5 else ".")
    for x, top in ((5, 1), (8, 0), (11, 0)):
        for y in range(top, 3):
            g.set(x, y, "y" if y == top else "a")
    g.mirror()
    for y in range(4, 49):
        for x in range(cx + 3, w):
            if g.px.get((x, y)) == "H":
                g.set(x, y, "h")
    return framed(g)


ART["clock"] = [clock()]


def window(g, x, y, w=8, h=9, round_=False):
    for b in range(h):
        for a in range(w):
            if round_ and (a + .5 - w / 2) ** 2 + (b + .5 - h / 2) ** 2 > (w / 2) ** 2:
                continue
            edge = a in (0, w - 1) or b in (0, h - 1)
            bar = a == w // 2 or b == h // 2
            g.set(x + a, y + b, "3" if edge else "k" if bar and not round_ else "5" if a < w // 2 and b < h // 2 and (a + b) % 3 == 0 else "4")
    if not round_:
        for a in range(-1, w + 1):
            g.set(x + a, y + h, "i" if a < w - 2 else "T")


def door(g, x, y, w=9, h=13):
    for b in range(h):
        for a in range(w):
            edge = a in (0, w - 1) or b == 0
            g.set(x + a, y + b, "k" if edge else "3" if (a - 1) % 3 or b < 2 else "k")
    g.set(x + w - 3, y + h // 2 + 2, "y")
    for a, b, c in ((3, 2, "g"), (4, 2, "G"), (5, 2, "g"), (2, 3, "g"), (6, 3, "g"), (2, 4, "G"), (6, 4, "m"), (2, 5, "g"), (6, 5, "m"), (3, 6, "m"), (4, 6, "r"), (5, 6, "m")):
        g.set(x + a, y + b, c)
    for a in range(-2, w + 2):
        g.set(x + a, y + h, "S" if a < w - 1 else "s")
        g.set(x + a, y + h + 1, "s")


def wall(g, x0, y0, x1, y1, brick):
    for y in range(y0, y1):
        for x in range(x0, x1):
            if brick:
                c = "2" if (y - y0) % 4 == 3 or (x + ((y - y0) // 4 % 2) * 3) % 6 == 0 else "1"
            else:
                c = "2" if (x - x0) % 5 == 4 else "1"
            if x > x1 - 4 or y < y0 + 2:
                c = "2"
            g.set(x, y, c)


def snow_roof(g, pts, drip_y=None, x0=0, x1=0):
    lo, hi = min(y for _, y in pts), max(y for _, y in pts)
    g.poly(pts, lambda x, y: "i" if (y - lo) < (hi - lo) * .5 and x < g.w * .62 else "T" if y < hi - 1 else "S")
    if drip_y is not None:
        for x in range(x0, x1):
            if (x * 7) % 5 == 0:
                g.set(x, drip_y, "i")
                if (x * 3) % 4 == 0:
                    g.set(x, drip_y + 1, "q")


def chimney(g, x, y, h=8):
    for b in range(h):
        for a in range(5):
            g.set(x + a, y + b, "h" if a > 2 or (b % 3 == 2) else "H")
    for a in range(-1, 6):
        g.set(x + a, y - 1, "i" if a < 4 else "T")
        g.set(x + a, y, "T" if a in (-1, 5) else g.px.get((x + a, y), "H"))


def cottage():
    """Low and wide, snow on a hipped roof. The plain house."""
    w, h = 50, 44
    g = Grid(w, h)
    wall(g, 3, 17, w - 3, h - 3, False)
    for x in range(3, w - 3):
        g.set(x, h - 3, "S")
        g.set(x, h - 4, "s" if x % 6 else "S")
    chimney(g, 35, 2)
    snow_roof(g, [(8, 5), (w - 8, 5), (w, 18), (0, 18)], 19, 1, w - 1)
    for x in range(0, w):
        g.set(x, 18, "3" if x % 2 else "k")
    window(g, 7, 24)
    window(g, w - 15, 24)
    door(g, 21, 27, 9, 14)
    return framed(g)


def gable():
    """A tall front under a steep roof, with a round window in the loft."""
    w, h = 40, 52
    g = Grid(w, h)
    cx = w / 2
    for y in range(6, 26):
        half = (y - 4) * .95
        for x in range(w):
            if abs(x + .5 - cx) < half - 1:
                g.set(x, y, "2" if (x % 5 == 4) or x + .5 > cx + half - 5 else "1")
    wall(g, 4, 26, w - 4, h - 3, False)
    for x in range(4, w - 4):
        g.set(x, h - 3, "S")
    chimney(g, 27, 1, 10)
    for y in range(0, 27):
        half = (y + 1) * .95 + 1
        for x in range(w):
            d = abs(x + .5 - cx)
            if half - 5 <= d <= half:
                g.set(x, y, ("i" if x + .5 < cx else "T") if d < half - 1.2 else ("3" if (x + y) % 2 else "k"))
    window(g, int(cx) - 4, 11, 8, 8, True)
    window(g, 22, 31)
    door(g, 8, 35, 9, 14)
    return framed(g)


def saloon():
    """A false front in brick with a cornice, as Water Street was built. Three windows and a wide door."""
    w, h = 62, 46
    g = Grid(w, h)
    wall(g, 2, 8, w - 2, h - 3, True)
    for x in range(2, w - 2):
        g.set(x, h - 3, "S")
    for y in range(3, 8):
        for x in range(0, w):
            g.set(x, y, "3" if y in (3, 7) else "2" if x % 4 == 0 else "1")
    snow_roof(g, [(0, 0), (w, 0), (w, 3), (0, 3)], 8, 1, w - 1)
    for y in range(10, 17):
        for x in range(16, w - 16):
            g.set(x, y, "k" if y in (10, 16) or x in (16, w - 17) else "i" if (x * 3 + y * 5) % 7 < 3 and 12 <= y <= 14 else "3")
    window(g, 6, 22, 9, 11)
    window(g, w - 15, 22, 9, 11)
    window(g, 36, 22, 9, 11)
    door(g, 20, 26, 11, 15)
    return framed(g)


def tall():
    """Two floors, narrow, with stacked windows."""
    w, h = 36, 58
    g = Grid(w, h)
    wall(g, 3, 16, w - 3, h - 3, True)
    for x in range(3, w - 3):
        g.set(x, h - 3, "S")
    chimney(g, 6, 0, 9)
    snow_roof(g, [(10, 3), (w - 4, 3), (w, 17), (0, 17)], 18, 1, w - 1)
    for x in range(0, w):
        g.set(x, 17, "3" if x % 2 else "k")
    window(g, 6, 21, 8, 9)
    window(g, w - 14, 21, 8, 9)
    window(g, w - 14, 37, 8, 9)
    door(g, 6, 40, 9, 15)
    return framed(g)


ART["house_a"] = [cottage()]
ART["house_b"] = [gable()]
ART["house_c"] = [saloon()]
ART["house_d"] = [tall()]

# --- Things lying on the snow. Steps on the ground ramp, so the night colours them. ---

GROUND.update({
    "drift": ["...3444433....", ".34444444443..", "3444444444443.", ".3344444443332", "..22222222222."],
    "drift2": ["..344443..", ".34444443.", "3344444332", ".22222222."],
    "bench": [".777777777777.", "74444444444437", "77777777777777", ".7..........7.", ".1..........1."],
    "barrel": [".77777.", "7445437", "7777777", "7445437", "7334327", "7777777", ".11111."],
    "sign": [".777777777.", "74444444437", "74777477437", "74444444437", ".777777777.", "....737....", "....727....", "...11111..."],
    "fence": ["7...7...7...7", "7777777777777", "7444744474447", "7777777777777", "7...7...7...7", "1...1...1...1"],
    "crate": [".7777777.", "744444437", "737773737", "744444437", "733333327", ".1111111."],
    "logs": ["..77..77..", ".7447744737", "7455745573.", "7445744573.", ".777.777...", "1111111111."],
    "post": [".777.", "74447", "73337", ".737.", ".727.", ".727.", "11111"],
    "stone": ["..3344..", ".334444.", "23333443", "12233331", ".111111."],
    "tuft": ["3..4.3.", ".3.4.3.", ".33433.", "..333.."],
})
GROUND["logs"] = ["..77..77...", ".7447744737", "7455745573.", "7445744573.", ".777.777...", "1111111111."]

# --- Letters. Our own, five by seven, capitals only. ---

FONT = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,:!?+-%/'()*<>=&", """
.###. #...# #...# ##### #...# #...# #...#|####. #...# #...# ####. #...# #...# ####.|.###. #...# #.... #.... #.... #...# .###.|####. #...# #...# #...# #...# #...# ####.
##### #.... #.... ####. #.... #.... #####|##### #.... #.... ####. #.... #.... #....|.###. #...# #.... #.### #...# #...# .###.|#...# #...# #...# ##### #...# #...# #...#
### .#. .#. .#. .#. .#. ###|..### ...#. ...#. ...#. ...#. #..#. .##..|#...# #..#. #.#.. ##... #.#.. #..#. #...#|#.... #.... #.... #.... #.... #.... #####
#...# ##.## #.#.# #.#.# #...# #...# #...#|#...# ##..# ##..# #.#.# #..## #..## #...#|.###. #...# #...# #...# #...# #...# .###.|####. #...# #...# ####. #.... #.... #....
.###. #...# #...# #...# #.#.# #..#. .##.#|####. #...# #...# ####. #.#.. #..#. #...#|.#### #.... #.... .###. ....# ....# ####.|##### ..#.. ..#.. ..#.. ..#.. ..#.. ..#..
#...# #...# #...# #...# #...# #...# .###.|#...# #...# #...# #...# .#.#. .#.#. ..#..|#...# #...# #...# #.#.# #.#.# ##.## #...#|#...# #...# .#.#. ..#.. .#.#. #...# #...#
#...# #...# .#.#. ..#.. ..#.. ..#.. ..#..|##### ....# ...#. ..#.. .#... #.... #####|.###. #...# #..## #.#.# ##..# #...# .###.|..#.. .##.. ..#.. ..#.. ..#.. ..#.. .###.
.###. #...# ....# ...#. ..#.. .#... #####|####. ....# ....# .###. ....# ....# ####.|...#. ..##. .#.#. #..#. ##### ...#. ...#.|##### #.... ####. ....# ....# #...# .###.
.###. #.... #.... ####. #...# #...# .###.|##### ....# ...#. ..#.. ..#.. ..#.. ..#..|.###. #...# #...# .###. #...# #...# .###.|.###. #...# #...# .#### ....# ....# .###.
. . . . . . #|.. .. .. .. .. .# #.|. . # . . # .|# # # # # . #|.###. #...# ....# ...#. ..#.. ..... ..#..|... ... .#. ### .#. ... ...|... ... ... ### ... ... ...
##..# ##..# ...#. ..#.. .#... #..## #..##|...# ...# ..#. ..#. .#.. #... #...|# # . . . . .|.# #. #. #. #. #. .#|#. .# .# .# .# .# #.|..... #.#.# .###. ##### .###. #.#.# .....
...# ..#. .#.. #... .#.. ..#. ...#|#... .#.. ..#. ...# ..#. .#.. #...|.... .... #### .... #### .... ....|.##.. #..#. #..#. .##.. #..#. #..#. .##.#
""".replace("\n", "|").strip("|").split("|")))
FONT = {c: g.split(" ") for c, g in FONT.items()}
assert all(len(g) == 7 and len({len(r) for r in g}) == 1 for g in FONT.values()), [c for c, g in FONT.items() if len(g) != 7 or len({len(r) for r in g}) != 1]


def write(g, msg, x, y, c):
    for ch in msg.upper():
        if ch in FONT:
            g.stamp([r.replace("#", c) for r in FONT[ch]], x, y)
            x += len(FONT[ch][0])
        else:
            x += 2
        x += 1
    return x


# --- The name: red letters with snow lying on them, and a lit window in every O. ---

LETTERS = {
    "H": [[(0, 0), (7, 0), (7, 9), (11, 9), (11, 0), (18, 0), (18, 24), (11, 24), (11, 15), (7, 15), (7, 24), (0, 24)]],
    "O": [[(5, 0), (13, 0), (18, 5), (18, 19), (13, 24), (5, 24), (0, 19), (0, 5)], [(7, 6), (11, 6), (13, 8), (13, 16), (11, 18), (7, 18), (5, 16), (5, 8)]],
    "R": [[(0, 0), (14, 0), (18, 4), (18, 11), (15, 14), (18, 17), (18, 24), (11, 24), (11, 18), (9, 16), (7, 16), (7, 24), (0, 24)], [(7, 6), (11, 6), (11, 10), (7, 10)]],
    "D": [[(0, 0), (13, 0), (18, 5), (18, 19), (13, 24), (0, 24)], [(7, 6), (10, 6), (11, 7), (11, 17), (10, 18), (7, 18)]],
    "E": [[(0, 0), (18, 0), (18, 6), (7, 6), (7, 9), (14, 9), (14, 15), (7, 15), (7, 18), (18, 18), (18, 24), (0, 24)]],
}


def wordmark(lines=("HO HO HORDE",)):
    def wide_of(line):
        return sum(9 if ch == " " else 21 for ch in line) - 3
    wide, high = max(map(wide_of, lines)) + 6, 33 * len(lines) + 3
    face, panes = {}, []
    for n, line in enumerate(lines):
        x, y = (wide - wide_of(line)) // 2, 5 + n * 33
        for ch in line:
            if ch == " ":
                x += 9
                continue
            solid, *holes = LETTERS[ch]
            shape = Grid(wide, high).poly([(a + x, b + y) for a, b in solid], "r")
            for hole in holes:
                cut = Grid(wide, high).poly([(a + x, b + y) for a, b in hole], "y")
                for p in cut.px:
                    shape.px.pop(p, None)
                if ch == "O":
                    panes.append(cut)
            face.update(shape.px)
            x += 21
    g = Grid(wide, high)
    for (a, b) in face:  # the letters stand three pixels deep
        for d in (1, 2, 3):
            g.set(a + (d > 1), b + d, "w")
    for cut in panes:  # a window in each O: bars, a glint, and the lamp low in it
        x0, y0 = min(a for a, _ in cut.px), min(b for _, b in cut.px)
        x1, y1 = max(a for a, _ in cut.px), max(b for _, b in cut.px)
        for (a, b) in cut.px:
            bar = a == (x0 + x1) // 2 or b == (y0 + y1) // 2
            g.set(a, b, "w" if bar else "c" if a - x0 < 3 and b - y0 < 4 else "a" if b > (y0 + y1) // 2 else "y")
    for (a, b), c in face.items():
        g.set(a, b, "o" if (a, b - 1) in face and (a - 1, b) not in face else c)
    lit = {p for cut in panes for p in cut.px}
    for (a, b) in face:  # snow lies where nothing is above
        if (a, b - 1) not in face and (a, b - 1) not in lit:
            deep = 2 + (a * 7 % 5 == 0) + (a * 3 % 7 == 0)
            for d in range(-1, deep):
                if d < 0 or (a, b + d) in face:
                    g.set(a, b + d, "i" if d < deep - 1 else "T")
    return g.outline()


ART["wordmark"] = [wordmark()]
ART["wordmark2"] = [wordmark(("HO HO", "HORDE"))]


def icon():
    """A round window with the lamp lit behind it, a wreath round it and snow on the sill."""
    g = Grid(64, 64)
    for x in range(64):
        for y in range(64):
            g.set(x, y, "k" if x % 11 == 10 else "d" if y < 20 and (x + y) % 23 < 2 else "n")
    cx, cy = 32, 30
    for y in range(64):
        for x in range(64):
            d = math.hypot(x + .5 - cx, y + .5 - cy)
            if d < 20:
                v = (y + .5 - cy) / 20
                g.set(x, y, "c" if v < -.5 and abs(x - cx + 5) < 7 else "y" if v < .05 else "a" if v < .62 else "o")
            elif d < 27.5:
                a = math.atan2(y - cy, x - cx)
                lobe = 1.3 * abs(math.sin(a * 9))
                if d < 26 + lobe:
                    g.set(x, y, "G" if (x + y) < 50 and int((a + 4) * 11) % 3 else "g" if (x + y) < 76 else "m")
            if 20 <= d < 21.2:
                g.set(x, y, "k")
    for x in range(cx - 20, cx + 20):
        if (x + .5 - cx) ** 2 < 392:
            g.set(x, cy, "k")
            g.set(x, cy + 1, "k")
    for y in range(cy - 20, cy + 20):
        if (y + .5 - cy) ** 2 < 392:
            g.set(cx - 1, y, "k")
            g.set(cx, y, "k")
    for x, y in ((13, 17), (51, 17), (8, 34), (56, 36), (17, 50), (47, 50), (32, 5)):
        g.blob(x, y, 2.8, 2.8, "wrrP")
    g.poly([(24, 47), (31, 51), (24, 57)], lambda x, y: "r" if y < 52 else "w")
    g.poly([(40, 47), (33, 51), (40, 57)], lambda x, y: "r" if y < 52 else "w")
    g.blob(32, 51.5, 2.8, 2.8, "wrro")
    for x in range(64):
        top = int(57.5 - 2.4 * math.sin(x * .15 + .8) - 1.3 * math.sin(x * .43))
        for y in range(top, 64):
            g.set(x, y, "i" if y < top + 2 else "T")
    for x, y in ((6, 8), (58, 9), (4, 25), (60, 27), (45, 3), (19, 3), (11, 44), (54, 46)):
        g.set(x, y, "i")
    return g


# --- Writing it all out. ---

def png(path, w, h, at, scale=1):
    raw = bytearray()
    for y in range(h):
        row = b"".join(bytes(at(x, y)) * scale for x in range(w))
        raw += (b"\0" + row) * scale

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    Path(path).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w * scale, h * scale, 8, 6 if len(at(0, 0)) == 4 else 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def shown(c):
    return RGB[SLOT_LOOK.get(c, c)]


def sheet(sprites, path, scale=6, width=250, bg=(26, 37, 80, 255)):
    names = sorted(sprites, key=lambda n: (-sprites[n][0].h, n))
    x, y, tall, spots = 2, 2, 0, []
    for n in names:
        for f in sprites[n]:
            if x + f.w + 2 > width:
                x, y, tall = 2, y + tall + 3, 0
            spots.append((f, x, y))
            x, tall = x + f.w + 3, max(tall, f.h)
    px = {}
    for f, ox, oy in spots:
        px.update({(ox + a, oy + b): c for (a, b), c in f.px.items()})
    png(path, width, y + tall + 2, lambda a, b: (*shown(px[a, b]), 255) if (a, b) in px else bg, scale)


def svg(g, size, body, clip):
    """Runs of pixels as rects, so the icon stays sharp at any size."""
    cell, off = body / g.w, (size - body) / 2
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {size} {size}" shape-rendering="crispEdges">',
           f'<clipPath id="c"><rect x="{off}" y="{off}" width="{body}" height="{body}" rx="{clip}"/></clipPath><g clip-path="url(#c)">']
    for y in range(g.h):
        x = 0
        while x < g.w:
            c, n = g.px.get((x, y)), 1
            while x + n < g.w and g.px.get((x + n, y)) == c:
                n += 1
            if c:
                out.append(f'<path fill="#{PAL[c]}" d="M{off + x * cell:g} {off + y * cell:g}h{n * cell:g}v{cell:g}h-{n * cell:g}z"/>')
            x += n
    return "\n".join(out + ["</g></svg>", ""])


def emit():
    """core/art.h: every frame as bytes. 0 clear, 1 to 30 the palette, 31 to 35 the slots; ground art is ramp steps plus one."""
    letters = list(PAL)
    code = {c: i + 1 for i, c in enumerate(letters)}
    code.update({s: len(letters) + 1 + i for i, s in enumerate(SLOTS)})
    ground = {n: [text("\n".join(r))] for n, r in GROUND.items()}
    out = ["/* Written by tools/art.py. Do not edit. */", "#ifndef HOHOHORDE_ART_H", "#define HOHOHORDE_ART_H", ""]
    out.append("#define HH_COLOURS %d" % len(letters))
    out.append("static const unsigned HH_PAL[%d] = {0, " % (len(letters) + 1) + ", ".join("0x%s" % PAL[c] for c in letters) + "};")
    out.append("enum { C_NONE, " + ", ".join("C_%s" % (c * 2 if c.isupper() else c) for c in letters) + ", C_WALL, C_WALL2, C_TRIM, C_GLASS, C_GLINT, C_CODES };")
    pix, frames, first, count, names = [], [], [], [], []
    for group, prefix, value in ((ART, "S_", lambda c: code[c]), (ground, "G_", lambda c: int(c) + 1)):
        for n in sorted(group):
            names.append(prefix + n)
            first.append(len(frames))
            count.append(len(group[n]))
            for f in group[n]:
                assert f.w < 256 and f.h < 256, n
                frames.append((len(pix), f.w, f.h))
                pix += [value(f.px[x, y]) if (x, y) in f.px else 0 for y in range(f.h) for x in range(f.w)]
    out.append("enum { " + ", ".join(names) + ", S__N };")
    out.append("static const struct { unsigned off; unsigned char w, h; } HH_FRAME[%d] = {" % len(frames))
    out += ["\t" + " ".join("{%d,%d,%d}," % f for f in frames[i:i + 8]) for i in range(0, len(frames), 8)]
    out.append("};")
    out.append("static const unsigned short HH_FIRST[S__N] = {" + ",".join(map(str, first)) + "};")
    out.append("static const unsigned char HH_COUNT[S__N] = {" + ",".join(map(str, count)) + "};")
    out.append("static const unsigned char HH_PIX[%d] = {" % len(pix))
    out += ["\t" + ",".join(map(str, pix[i:i + 64])) + "," for i in range(0, len(pix), 64)]
    out.append("};")
    out.append("/* Letters from space to underscore: width, then seven rows of bits, the left pixel in bit 0. */")
    out.append("static const unsigned char HH_FONT[64][8] = {")
    for i in range(64):
        gl = FONT.get(chr(32 + i))
        if gl is None:
            out.append("\t{%d,0,0,0,0,0,0,0}," % (3 if i == 0 else 0))
        else:
            out.append("\t{%d,%s}," % (len(gl[0]), ",".join(str(sum(1 << x for x, v in enumerate(r) if v == "#")) for r in gl)))
    out += ["};", "", "#endif", ""]
    (ROOT / "core/art.h").write_text("\n".join(out))
    return len(frames), len(pix)


def main():
    frames, size = emit()
    ico = icon()
    (ROOT / "icon.svg").write_text(svg(ico, 1024, 832, 186))
    if "--icns" in sys.argv:      # the Mac icon: the same picture with round corners and room round it
        d = Path(sys.argv[sys.argv.index("--icns") + 1])
        d.mkdir(parents=True, exist_ok=True)
        for size in (16, 32, 128, 256, 512):
            for k in (1, 2):
                n = size * k
                body = n * 13 / 16
                off, r = (n - body) / 2, body * .225

                def at(x, y):
                    a, b = x + .5 - off, y + .5 - off
                    if not (0 <= a < body and 0 <= b < body):
                        return 0, 0, 0, 0
                    dx, dy = max(r - a, a - body + r, 0), max(r - b, b - body + r, 0)
                    return (*RGB[ico.px[int(a * 64 / body), int(b * 64 / body)]], 255) if dx * dx + dy * dy <= r * r else (0, 0, 0, 0)
                png(d / f"icon_{size}x{size}{'@2x' if k == 2 else ''}.png", n, n, at)
    if "--ios" in sys.argv:       # the iPhone icon: edge to edge, Apple rounds it
        png(Path(sys.argv[sys.argv.index("--ios") + 1]), 1024, 1024, lambda x, y: RGB[ico.px[x // 16, y // 16]])   # the store refuses an icon with see-through
    if "--preview" in sys.argv:
        d = Path(sys.argv[sys.argv.index("--preview") + 1])
        d.mkdir(parents=True, exist_ok=True)
        big = {n: f for n, f in ART.items() if f[0].h > 24 or n.startswith("wordmark")}
        small = {n: f for n, f in ART.items() if n not in big}
        sheet(small, d / "small.png", 7, 170)
        sheet(big, d / "big.png", 5, 250)
        png(d / "icon.png", 64, 64, lambda x, y: (*RGB[ico.px[x, y]], 255), 8)
        words = Grid(190, 40)
        write(words, "THE QUICK BROWN FOX JUMPS OVER", 2, 2, "i")
        write(words, "THE LAZY DOG. 0123456789", 2, 12, "y")
        write(words, "HOLD THE STEP! 9:42 +15% (A/B)?", 2, 22, "q")
        write(words, "IT'S 1, 2 * 3 <> = &", 2, 32, "P")
        png(d / "font.png", words.w, words.h, lambda x, y: (*RGB[words.px[x, y]], 255) if (x, y) in words.px else (12, 16, 36, 255), 5)
        sw = Grid(len(PAL) * 6, 6)
        for i, c in enumerate(PAL):
            for a in range(6):
                for b in range(6):
                    sw.px[i * 6 + a, b] = c
        png(d / "palette.png", sw.w, sw.h, lambda x, y: (*RGB[sw.px[x, y]], 255), 8)
    print(f"{frames} frames, {size} bytes of pixels, {len(PAL)} colours")


if __name__ == "__main__":
    main()
