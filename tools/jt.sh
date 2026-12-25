#!/bin/sh
# Copies the game into a Joshua Tree checkout: sh tools/jt.sh PATH. The core becomes three headers, each under that repo's
# limit of 2,000 lines: _art.h the pictures, _view.h the drawing, _core.h the rest. The shell is copied as it is.
set -e
cd "$(dirname "$0")/.."
to="${1:?usage: sh tools/jt.sh JOSHUATREE}/user"; test -f "$to/jtsys.h"
python3 - "$to" "$(git log -1 --format=%h -- core)" <<'PY'
import re, sys
to, rev = sys.argv[1:]
PART = {"art.h": "art", "draw.h": "view", "ui.h": "view"}   # what they include goes with them; hohohorde.c keeps the order
SAYS = {"core": "the rules, the menus and the sound", "art": "the pictures, as numbers", "view": "the drawing"}
out, seen = {k: [f"/* Ho Ho Horde, {SAYS[k]}: nulljosh/hohohorde at {rev}. Made by its tools/jt.sh: change the game there, never here. */\n"] for k in SAYS}, set()
def put(name, part):
    if name in seen: return
    seen.add(name)
    for line in open("core/" + name, encoding="utf-8"):
        m = re.match(r'\s*#include "([^"]+)"', line)
        if not m: out[part].append(line); continue
        sub = PART.get(m[1], part)
        if sub != part and f'#include "hohohorde_{sub}.h"\n' not in out[part]: out[part].append(f'#include "hohohorde_{sub}.h"\n')
        put(m[1], sub)
put("hohohorde.c", "core")
for k, lines in out.items():
    assert len(lines) <= 2000, k
    open(f"{to}/hohohorde_{k}.h", "w", encoding="utf-8").write("".join(lines))
    print(k, len(lines), "lines")
PY
cp shells/jt/hohohorde.c "$to/hohohorde.c"
