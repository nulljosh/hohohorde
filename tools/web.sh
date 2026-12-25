#!/bin/sh
# Builds site/hohohorde.wasm. Needs uv, which fetches the zig compiler.
set -e
cd "$(dirname "$0")/.."
E=""; for f in hh_boot hh_size hh_keys hh_stick hh_touch hh_tick hh_frame hh_look hh_save hh_load hh_bot hh_hash web_sound web_kept; do E="$E -Wl,--export=$f"; done
uv tool run --from ziglang python-zig cc --target=wasm32-freestanding -std=c99 -O3 -fno-builtin -nostdlib -Wl,--no-entry -Wl,--strip-all $E -Icore shells/web/web.c -o site/hohohorde.wasm
ls -l site/hohohorde.wasm | awk '{print $5, "bytes"}'
