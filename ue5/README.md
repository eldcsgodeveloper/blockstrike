# Block Strike in Unreal Engine 5.9

A separate game from the browser one. The owner's copy lives in `D:\Games\BlockStrikeUE`; this folder is its source, without the models and textures.

- `Source/BlockStrike`: all C++, no blueprints.
  - `BSMovement` Source-style movement, `BSCharacter` the soldier (shots, wallbangs, throws, pick-ups), `BSRig` first-person hands and weapon played from `Content/Data/VM`, `BSAnim` soldier animation.
  - `BSGuns.h` weapon numbers, `BSNade` grenades, smoke, the bomb and dropped guns, `BSFx` particles, marks, cases and glass.
  - `BSGame` the match (Bomb, Team, Free for all, Kill House), spawns, bot takeover and the test tour; `BSBot` the bots; `BSKillCam`.
  - `BSWorld` builds a map at runtime from `Content/Data/Maps/<id>.json` and `looks.json`; doors, breakables, weather.
  - `BSHud`, `BSMenu`, `BSProfile` (`Saved/Profile.json`), `BSMarket` (the host's `Saved/Market.json`), `BSOnline` (Epic peer-to-peer, six-letter code).
- `tools/export*.mjs` photograph and measure the browser game into `export/`; `tools/pack*.py`, `sounds.py`, `looks.py`, `merge_ai.py` and `fx2hlsl.py` (finish shaders, GLSL to HLSL) turn that into `Import/` and `Content/Data`.
- `Setup/build_map.py` runs inside Unreal and imports `Import/` in stages. Writes `Saved/import_report.json`.
- `tools/code.sh "<stages>" "<maps>"` packs code for the owner's PC. `Setup/2 Build Game.bat` unpacks `Setup/Parts/*.zip`, compiles, runs the stages and takes pictures into `Saved/Shots`. A map with `+` in the list is a 100-second bot match at three times speed, logged as `Block Strike: ...` in `Saved/shots_log.txt`.
- `Setup/5 Test Online.bat` runs two copies that play each other over the local network and write `Saved/net_host.txt` and `net_join.txt`.
- `Setup/4 Make File For Friend.bat` packages it. Not until the game is complete.
- `Content/Online/EpicKeys.ini` holds the owner's Epic keys on his PC. Never commit the filled-in file.

Notes from the first builds:
- `Setup/rebuild_map.txt` (stage names: `level`, `skins`, `harbor`, `guns`, `all`...) makes the next build run just those parts of `build_map.py`; the build deletes it.
- Items of an Unreal list are copies in Python: change them, then set the whole list again.
- The boxes that stop feet are hollow to overlap tests. `BuildGrid` reads their bounds instead (873 open squares on Harbor, the same as the browser game).
- Don't take a picture of the desktop while `-BSShots` runs: it hides the game's window and nothing is saved.
- A custom material node must not have two inputs whose names differ only by case (`t` and `T`): the second counts as missing and the whole material fails.
- Particles stay in one instanced batch, but each instance must sit at its puff, or Unreal culls it.
- The player's own body needs `WorldSpaceRepresentation`, or it shadows the first-person hands black.
- Shadowed names and double-to-float in braces are compile errors.
- A soldier never gets a movement base (`SetBase` is overridden): the floor is built on each PC and has no shared name, and with a base the friend's game throws the host's corrections away.
- In a tour a map with `#` shows the main menu instead of a match. Balance over 35 bot rounds on 23 December: defenders 20, attackers 15.
