# Steam page, ready to paste

Nothing here has been sent to Valve.

## Short description (300 characters at most)
Every window in town is dark. Light twelve houses before midnight. Your weapons go off by themselves, and behind every door is fifteen seconds of a different game. Each house you light fights back with you, until the Snuffer comes.

## About this game
The long text is `docs/appstore/description.txt`.

## Tags to ask for
Action Roguelike, Bullet Heaven, Pixel Graphics, Survival, Singleplayer, 2D, Arcade, Minigames, Casual, Indie

## Features to tick
Single-player, Steam Cloud. Full controller support only after a real pad has been tried on Windows. No achievements yet.

## Cloud saves
| System | Root | File |
| --- | --- | --- |
| Windows | WinAppDataRoaming | `Ho Ho Horde.save` |
| Linux | LinuxXdgDataHome | `jaybulb/hohohorde/save` |

The Mac app keeps its save in its preferences, so it needs a file of its own before Steam can copy it.

## System requirements (a guess, not measured on old machines)
Any 64-bit computer from about 2015. 100 MB of memory, 10 MB of disk. Windows 10, macOS 11 or a current Linux.

## Content survey
- Cartoon violence: snowmen and gingerbread pop. No people are hurt.
- No sex, drugs, gambling, swearing or chat.
- AI, made before release: yes. "The game's code, art, sound and music were made with an AI assistant. The store text and the voice in the video were too."
- AI, made while playing: no.

## Pictures
`python3 tools/steam.py` draws them all from the game. Capsules carry the name and no other words.

## Open
- [ ] An app credit for this game, then create the app
- [ ] The price. `docs/research/steam.md` says US$4.99, but the game is free on the web, GitHub and the App Store
- [ ] Coming Soon page up at least 14 days before release
- [ ] Builds uploaded with steamcmd, then played once through Steam
- [ ] Check that no other game's name shown behind the doors is a trademark problem, Joshémon first
