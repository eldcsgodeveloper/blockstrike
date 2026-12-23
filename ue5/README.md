# Block Strike in Unreal Engine 5.9

A separate game from the browser one. The owner's copy lives in `D:\Games\BlockStrikeUE`; this folder is its source, without the models and textures.

- `Source/BlockStrike`: all C++. `BSMovement` (Source-style movement), `BSCharacter` (soldier, weapons, hits), `BSGuns.h` (weapon numbers), `BSGame` (match, bots, input, on-screen display), `BSMenu`, `BSOnline` (Epic peer-to-peer with a six-letter code, no account needed), `BSAnim` (fades between animations, no blueprint).
- `tools/export.mjs`, `tools/export_guns.mjs`: photograph the browser game's maps, guns, hands and soldiers into `export/`. `tools/pack.py` and `tools/sounds.py` turn that into `Import/`.
- `Setup/build_map.py`: runs inside Unreal, imports `Import/` and builds the level. Writes `Saved/import_report.json`.
- `Setup/2 Build Game.bat` compiles, builds the map once (`map` as an argument builds it again) and takes test pictures into `Saved/Shots`. `4 Make File For Friend.bat` packages it.
- `Content/Online/EpicKeys.ini` holds the owner's Epic keys on his PC. Never commit the filled-in file.

Notes from the first builds:
- `Setup/rebuild_map.txt` (stage names: `level`, `skins`, `harbor`, `guns`, `all`...) makes the next build run just those parts of `build_map.py`; the build deletes it.
- Items of an Unreal list are copies in Python: change them, then set the whole list again.
- The boxes that stop feet are hollow to overlap tests. `BuildGrid` reads their bounds instead (873 open squares on Harbor, the same as the browser game).
- Don't take a picture of the desktop while `-BSShots` runs: it hides the game's window and nothing is saved.
