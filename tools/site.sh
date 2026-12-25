#!/bin/sh
# Puts the site live: the game, then the films from build/out made small enough for the host (25 MB a file). sh tools/site.sh
set -e
cd "$(dirname "$0")/.."
mkdir -p site/film
small() { # name, second for the still
  [ -s "build/out/$1.mp4" ] || { [ -s "site/film/$1.mp4" ] && return; echo "missing $1: sh tools/films.sh" >&2; exit 1; }
  [ "site/film/$1.mp4" -nt "build/out/$1.mp4" ] && return
  L=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "build/out/$1.mp4" | cut -d. -f1)
  R=$((22 * 8000 / L)); [ $R -gt 5000 ] && R=5000
  ffmpeg -v error -y -i "build/out/$1.mp4" -vf "scale=1440:810:flags=area" -threads 2 -c:v libx264 -preset fast -crf 24 -maxrate "$((R - 140))k" -bufsize "$((R * 2))k" -pix_fmt yuv420p -c:a aac -b:a 128k -movflags +faststart "site/film/$1.mp4"
  ffmpeg -v error -y -ss "$2" -i "build/out/$1.mp4" -frames:v 1 -vf scale=1440:810:flags=area -q:v 4 "site/film/$1.jpg"
}
small trailer 14; small letsplay 45
for f in site/film/*.mp4; do [ "$(wc -c < "$f")" -lt 26000000 ] || { echo "$f is over 25 MB" >&2; exit 1; }; done
sh tools/web.sh
cp icon.svg site/icon.svg
V=$(git rev-parse --short HEAD)$(date +%H%M); perl -pi -e "s/HH_BUILD = '[^']*'/HH_BUILD = '$V'/" site/index.html
(cd site && wrangler deploy)
curl -s "https://hohohorde.jaybulb.com/?$V" | grep -q "$V" && echo "LIVE $V"
for f in hohohorde.wasm film/trailer.mp4 film/letsplay.mp4 film/trailer.jpg; do curl -s -o /dev/null -w "$f %{http_code}\n" -r 0-99 "https://hohohorde.jaybulb.com/$f"; done
