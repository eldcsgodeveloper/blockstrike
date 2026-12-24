# Block Strike in Unreal Engine 5.9

A separate game from the browser one. The owner's copy lives in `D:\Games\BlockStrikeUE`; this folder is its source, without the models and textures.

- `Source/BlockStrike`: all C++, no blueprints.
  - `BSMovement` Source-style movement, `BSCharacter` the soldier (shots, wallbangs, throws, pick-ups), `BSRig` first-person hands and weapon played from `Content/Data/VM`, `BSAnim` soldier animation.
  - `BSGuns.h` weapon numbers, `BSNade` grenades, smoke, the bomb and dropped guns, `BSFx` particles, marks, cases and glass.
  - `BSGame` the match (Bomb, Team, Free for all, Kill House), spawns, bot takeover and the test tour; `BSBot` the bots; `BSKillCam`.
  - `BSWorld` builds a map at runtime from `Content/Data/Maps/<id>.json` and `looks.json`; doors, breakables, weather.
  - `BSHud`, `BSMenu`, `BSProfile` (`%LOCALAPPDATA%/BlockStrike/Profile.json`, shared by every copy on a PC, with a `.bak`; settings beside it; tour and test runs never write there), `BSMarket` (the host's `Saved/Market.json`), `BSOnline` (Epic peer-to-peer, six-letter code).
- `tools/export*.mjs` photograph and measure the browser game into `export/`; `tools/pack*.py`, `sounds.py`, `looks.py`, `merge_ai.py` and `fx2hlsl.py` (finish shaders, GLSL to HLSL) turn that into `Import/` and `Content/Data`.
- `Setup/build_map.py` runs inside Unreal and imports `Import/` in stages. Writes `Saved/import_report.json`.
- `tools/code.sh "<stages>" "<maps>"` packs code for the owner's PC. `Setup/2 Build Game.bat` unpacks `Setup/Parts/*.zip`, compiles, runs the stages and takes pictures into `Saved/Shots`. A map with `+` in the list is a 100-second bot match at three times speed, logged as `Block Strike: ...` in `Saved/shots_log.txt`.
- `Setup/5 Test Online.bat` runs two copies that play each other over the local network and write `Saved/net_host.txt` and `net_join.txt`.
- `Setup/4 Make File For Friend.bat` packages it into `ForFriend/BlockStrike.zip` (about three minutes after the first time). The zip holds the owner's Epic keys. Always open the packaged game afterwards: engine files that the code asks for by name (`/Engine/EngineSky`, `BasicShapes`, `EngineFonts`) are only packed because `DefaultGame.ini` lists them, and the sky was missing without that.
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
- Smoothness: `UBSAssets::Warm` lists every sound, weapon, move and effect and reads them before a match; `ABSFx::Rehearse` draws each effect once behind a black screen (`Curtain`). Memory is tidied between rounds. A tour map with `~` plays a normal bot match at the screen's own size and logs frame times and every stutter with its cause ("FRAMES", "stutter", "fetched late").
- Soldiers: `UBSAnim::Drive` takes what a man is doing (`FBSMotion`) and works out the rest: eight directions from the forward moves by turning the hips, planted feet, lean, landings, the left hand on each gun (`BSHolds.inc`, made by `tools/export_holds.mjs` and `pack_holds.py`) and through its reload. Deaths are loose bodies that still try to follow the recorded fall for the first second. A tour map with `@` takes pictures of every move and five falls.
- Map dressing: `tools/kit`. `geo.py` is a small mesh kit, `kit.py` and `kit2.py` hold the pieces (`K_*`), `desert.py` dresses Dunes, Souk, Sandstorm and Duel, `towns.py` the rest, `render.py` previews a map in Blender. Rule: nothing may change a layout, a wall people collide with or a line of sight, so pieces sit above head height, flat on a wall, or are low and soft. `air`, `wisp`, `motes` and `flicker` in a map's data are the steam, dust and failing lamps (`ABSWorld::TickAir`).
- Only `M_SurfSway` and `M_MaskedSway` move in the wind: a moving surface costs more to draw, so never add wind to `M_Surf`.
- First-person moves: `tools/export_vm.mjs` must record with the pull-out finished (`VM.draw = 0` after `vmRefresh`), or every gun rests in a mid-draw pose. `tools/repack_vm.py` writes new recordings for meshes already imported, so no import is needed.
- Menu: lists use `SRoll` in `BSMenu.cpp`. The engine scales the page by its own DPI curve, so `SDPIScaler` divides by that; without it the menu ran off a 1440p screen. A tour map with `#` logs which parts of the menu the mouse can reach (`B` is a button) and presses the Tramline card. Clicks sent by remote control sometimes get lost near the top right of the owner's screen: that is the remote control, not the game.

- Menu pages follow the browser game's layout. `BSWidgets.h` holds the small parts (`SBSPress` buttons, `SBSRoll` lists that remember their place, `SBSLine` sliders, `FBSPen` drawing), `BSFont.h` the letters (Barlow, in `Content/Data/Fonts`). A tour map with `!` photographs every page as `n_*.png` with a pretend profile that is never saved.
- In-match display (`BSHud`): canvas text has no letter spacing, so wide-set lines are drawn letter by letter in `Text`. The radar picture is made once per map from the grid.
- Hits (`BSHits`): bullets are tested against the soldier's own surface, cut up by bone (`tools/bake_hits.py` writes `Content/Data/hits_*.bin`), not against capsules. The pictures `x_pose_1` and `x_pose_3` draw that shape over a soldier held still. Aerials and cords are left out.
- `TP_*` guns (in other people's hands, on the ground, in the menu's viewer) have the full first-person detail with three lighter steps: `tools/pack_near.py`, stage `near`. First-person arms are smoothed by `tools/smooth_arms.py`.
- `M_Gun`: normal strength, worn edges and grime are per material (`gunmat` decides by the material's kind), stage `regun`. `M_Skin` adds a weave and a soft edge to cloth, judged by its roughness.
- `BSShow` lights the viewer with its own lamps only; the map's sky is switched off there, or the finishes look chalky.
- Low delay: NVIDIA Reflex (engine plugin) is switched on in `QuickMouse`. Harbor at night: 39.6 ms from mouse to picture without it, 20.6 with. A `~` probe measures the first half without it and the second with it, and logs "DELAY".
- Shooting: `tools/muzzles.py` measures every gun's barrel tip, direction and case port from the models into `Content/Data/muzzles.json`. Flash, tracer, light, smoke and cases all start there (`UBSRig::Ports`, `Where`), never from made-up numbers: run it again after changing a gun. Automatic guns and the pistol recoil on springs (`UBSRig::Shoot`); only bolt rifles play the recorded `fire` move.
- First-person moves can be written here without the browser game: `tools/anim`. `karclips.py` holds the karambit's (Counter-Strike 2 style), `gunclips.py` the gun inspects, `bake.py` writes them. `kit.sheet` draws frames offline. `kar0`/`gun0.pkl.gz` are the recordings they start from. M9, Butterfly and Flip stay as they are: the owner likes them.
- Finishes made for this engine: `tools/lux.py` (HLSL, `Setup/lux.json`, stage `lux`), collection Masterworks (`mw_*`, case `masters`). Tune them with `node luxview.mjs [part of id]`, which draws them flat in Chrome: far quicker than an import. Bodies must stay inside their own braces, because Unreal pastes them into a scope that already has `n` and `w`.
- Cards in the menu: a tour map with `=` photographs every weapon and finish in the studio into `Import/UI`; stage `reui` then imports them. Do both after changing a finish, a gun or the studio's lamps.
- A tour map with `$` films guns firing and inspecting and the karambit's moves with time almost stopped (`f_*.png`). Quote it in bash.
- A picture tour that crashes leaves the game's crash window open, which locks the DLL: the next build fails at the link step until that window is closed.
- Mood: `tools/looks.py`, `MOOD`: a tint for shadows and one for light, contrast, colour and white point per map.
- `NearClipPlane` is 1.5: first-person things are drawn at 0.4 scale, and at 5 the sleeve was cut open.
