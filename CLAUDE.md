# Ho Ho Horde

A Christmas survivors game made of Joshua's other games. One C core, no libc, no floats, no allocation, so every platform draws the same pixels.

- `core/hohohorde.h` is the whole interface. `base.h` types and state, `rules.h` tables and words, `sim.h` the night, `bot.h` plays it, `doors.h` the twelve games behind the doors (`doorview.h` draws them), `menu.h` screens and calls, `draw.h` the picture, `ui.h` the top layer, `synth.h` sound.
- `rnd()` only inside `sim.h` and `doors.h`. Never roll twice in one call's arguments: Windows works them out in the other order. Drawing uses `hash2`. All mutable statics carry `HH_DATA`.
- All art comes from `tools/art.py`, which writes `core/art.h` and `icon.svg`. Never edit those by hand. Art and colours are original: never copy sprites or palettes from Lantern Jack or any other game.
- Light is yours: the hero has the gold rim, warm light means safe, cold blue means him.
- After any change: `cc -O2 -Icore tools/check.c -o build/check && build/check 40`, and `tools/doors.c` for the doors. The bot should win about half. Pictures: `tools/shot.c`. Sound: `tools/wav.c`. Page: `tools/web_test.py`. No game windows on the iMac.
- iPhone and iPad: `shells/ios/main.m`, built by `tools/ios.sh` (no Xcode project). `ios.yml` on GitHub builds it for the store and plays it on simulators; the iMac cannot run them. A notch or home bar goes to the core through `hh_safe`.
- The `PICTURE` line of the check must match on every machine; CI compares them.
- Site: `site/`, live at hohohorde.jaybulb.com. `sh tools/web.sh`, then `cd site && wrangler deploy`. `site/hohohorde.wasm` is in git.
- Words in the game are capitals. Plain English, no em dashes.
