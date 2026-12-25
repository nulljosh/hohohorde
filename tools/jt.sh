#!/bin/sh
# Copies the game into a Joshua Tree checkout: sh tools/jt.sh PATH. The core becomes one header; the shell is copied as it is.
set -e
cd "$(dirname "$0")/.."
to="${1:?usage: sh tools/jt.sh JOSHUATREE}/user"; test -f "$to/jtsys.h"
rev=$(git log -1 --format=%h -- core)
{
  echo "/* Ho Ho Horde's core, nulljosh/hohohorde at $rev. Made by its tools/jt.sh: change the game there, never here. */"
  python3 - <<'PY'
import re
seen = set()
def put(name):
    if name in seen: return
    seen.add(name)
    for line in open("core/" + name, encoding="utf-8"):
        m = re.match(r'\s*#include "([^"]+)"', line)
        if m: put(m.group(1))
        else: print(line, end="")
put("hohohorde.c")
PY
} > "$to/hohohorde_core.h"
cp shells/jt/hohohorde.c "$to/hohohorde.c"
wc -c "$to/hohohorde.c" "$to/hohohorde_core.h"
