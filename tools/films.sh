#!/bin/sh
# Records all three films into build/out, two at a time. sh tools/films.sh
cd "$(dirname "$0")/.."; O="$PWD/build/out"; mkdir -p "$O"
cp build/film3 "$O/film" 2>/dev/null || cc -std=c99 -O2 -Icore tools/film.c -o "$O/film"
python3 tools/guide/shots.py 8 0 > "$O/guide.txt"
(nice "$O/film" list tools/trailer.txt "$O/trailer" 3 > "$O/trailer.log" 2>&1; nice "$O/film" list "$O/guide.txt" "$O/letsplay" 0 > "$O/letsplay.log" 2>&1) &
nice "$O/film" night 20 0 "$O/gameplay" > "$O/gameplay.log" 2>&1 &
wait; echo done > "$O/finished"
