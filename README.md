<p align="center"><img src="icon.svg" width="128" alt="A lit window in a wreath"></p>

# Ho Ho Horde

![version](https://img.shields.io/badge/version-0.1.0-d42f48)

It is Christmas Eve in Gastown and every window is dark. Light twelve houses before midnight, because that is when the Snuffer comes.

![The hero lights a house, then plays Vancouver Vice, Snake, Joshémon and more behind the doors](docs/play.gif)

A survivors game made out of all our other games. Your weapons go off by themselves and you choose where to stand. Every house you light joins in: its windows fire back, its street lamps come on, and an animal comes out to sing behind you.

- Five heroes, eight weapons, eight things that make them better, eight best versions to find.
- Twelve doors, and behind each one fifteen seconds of a different game: Bricks, Snake, Toroid, Hamurapi, Joshémon, Mirage, Ringtails, Vancouver Vice, Keyrate, Coda, Patois and Gastown.
- Three big ones to beat and then keep.
- A boss whose frost spreads by Conway's Game of Life. Lit houses melt it.
- Old carols on a music box that fills in as the town lights up.

## Play

Move with WASD, the arrows, a game pad or a finger. Choose with Enter or 1, 2, 3. P pauses, M mutes.

## Build

The whole game is one C file with no libraries, no floats and no allocation, so it draws the same pixels on every machine.

```sh
python3 tools/art.py                                  # draw the sprites
cc -O2 -Icore tools/check.c -o build/check && build/check   # play ten nights with no window
cc -O2 -Icore tools/doors.c -o build/doors && build/doors   # play the game behind every door
sh tools/web.sh                                       # build the browser version (needs uv)
```

Code and art are Apache 2.0. The carols are long out of copyright.
