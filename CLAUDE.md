# Block Strike

A browser FPS in the spirit of CS:GO with a realistic, Call of Duty 4 look. three.js r160, one HTML file, plus a small Node server that turns it into a PC game with online lobbies.

This repo is public and is also the live update channel: players' copies read `latest.json` on `main`. Pushing a changed `latest.json` ships to everyone, so only do it as a release.

## Where things are
- `dev/pc/public/index.html`: THE game source (all code, CSS and markup, ~7,600 lines). Edit this one.
- `dev/pc/server.js`, `dev/pc/core.js`: launcher and server (lobbies, profiles, updater).
- `tex/`, `chars/`: photo textures (Poly Haven, CC0) and soldier models. The game loads these from jsDelivr at pinned commits (`PHOTO_REF`, `CHAR_REF`, `LOOK_REF`, `GUN_REF`). After changing an asset: commit and push it, then point the constant at that commit.
- `env/`, `props/`: photographed skies, tree cards, backdrops, decals and scanned props (Poly Haven, CC0), loaded at `LOOK_REF`. `dev/look/` has the recipes.
- `guns/`: gun models with baked shading, loaded at `GUN_REF`. Made in Blender by `dev/guns/`.
- `dev/props/`: recipes for our own Blender props (the last row of `PROP_FILES`): tram, burnt car, kiosk, ladle, containers, sandbags, grenades, bomb and more.
- `snd/`: eight sound banks built from real recordings by `dev/sound/build.py`, loaded at `SND_REF`; `SNDX` in the game says where each take starts. Credits in `snd/CREDITS.md` (one source is CC BY: keep the credit there and in Settings).
- `fx/`: effect flipbooks and bullet holes, loaded at `FX_REF`. `dev/fx/` has the gas simulator that made them.
- `releases/`, `latest.json`: written by the release tool. Never edit by hand.
- `dev/chars/`: character recipes (made with the ara3d CLI) and `glbtex.py`, which shrinks GLB textures. `dev/chars/kit/` dresses them in Blender: draped cloth, gear and baked textures; `arms.py` there does the first-person gloves and sleeves (`vm_*.glb`).
- `dev/knives/`: the six knives, made in Blender like the guns (`guns/k_*.glb`, loaded at `GUN_REF`).

## Run and test
    cd dev && npm install
    npm run dev            # http://localhost:27115, restart it after an edit
    npm test               # full solo match against bots
    npm run test:online    # two players; needs `npm run dev` running
    npm run test:online-kh # co-op Kill House; same

`npm run dev` uses its own data folder and disables the updater. Starting `pc/server.js` directly may run a downloaded release instead of your edits.

Tests use installed Chrome. `SOFTWARE_GL=1` for no GPU, `CHROME_PATH` for a specific browser. Pictures go to `dev/out/`.
- `shot-guns` (inspect view), `shot-reload` (frames of a reload or bolt cycle), `shot-ingame`, `shot-hands`, `shot-skins`, `shot-maps`, `killcam`: pictures. `sound-levels`, `arm-motion`, `hitboxes`, `prop-boxes`, `killhouse-spawns`, `bots`, `grenades`, `fps`: measurements.
- `shot-effects out.jpg map '["hit9","blood14","vm_ak","boom1","smoke"]'` and `shot-arms out.jpg map '["CT ak","T k_karambit"]'`: effects and first-person holds.
- `shot-finishes out.jpg all`, `shot-case out.jpg skinId caseKey 1,3,-0.6` (negative = seconds after the lid opens), `shot-shop`, `shot-settings`: finishes, a case opening, the shop screens, settings.
- `shot-deaths out.jpg map '["chest front","head side","blast front"]' 0.12,0.3,0.55,0.9,2.5` and `shot-hud out.jpg map`: falls over time, and every in-match screen.
- `spawnaudit [maps] [draw]`: how soon each spawn can be seen. `hitfit [pose]`: hitboxes against the drawn soldiers.
- `market-trades`: trades against a real server, with lost replies, a killed server and double buys. Run it after any change to `core.js`.
- `invite-link`: ten cases of the two invite links with stand-ins. Run it after touching either.
- `fullscreen`: real Chrome window with real clicks and keys, under Xvfb (command in the file). Run it after touching `lock`, `grabMouse` or `goFull`.
- `online`, `online-killhouse`, `online-plant-defuse`, `market-online`: two players; need `npm run dev`.

The page exposes `window.__bs` (step, settings, player, vmPose and more) for tests.

## Release
1. Bump `GAME_VERSION` in `index.html` and `CORE_VERSION` in `core.js` to the same version. Every release ships both: a release without the server makes updated players fall back to the server from their original download.
2. Run the solo, online and market tests against the local build. A server started without `npm run dev` may serve a downloaded release instead.
3. `python3 dev/pc/tools/make_release.py . X.Y.Z --notes "..."` from the repo root.
4. Commit and push to `main`, then check that `latest.json` on GitHub shows the new version. The game's update button reads it from there.

There is also a claude.ai artifact copy of the game. It doesn't update from this repo.

## How the main systems work
- Maps are character grids with 2 m cells (`CELL`). `HM` holds heights. Props collide with the boxes of their drawn pieces (`buildPB`, `maxH`, `rayPB`), not the whole cell.
- `fire()` handles hitscan and wallbangs (`penAt`). Kill-feed flag 8 means through a wall.
- Scenery (the block marked THE LOOK): `P.model()` places a scan, `P.fb()` draws the hand-built stand-in until it loads, `P.col()` sets its collision, which must never depend on loading. `streetLife` adds litter, plants and decals that nothing collides with. `weather()` adds wear to walls and ground. Each map's mood is in its theme's `light`.
- Hitboxes: `HBC` lists capsules along the bones, `capsOf` places them, `rayMan` is what a bullet tests (parts head, body, leg). They were sized with `hitfit`, which compares them with the drawn soldiers in every pose. `hitboxes()` gives the older two boxes and is only for aiming, sight, blasts and the knife.
- Spawn safety: `SAFE` lays extra walls over the original layouts so nobody sees into a spawn early in a round. `spawnaudit` measures every map; run it after any layout change, and on every new map.
- First-person arms: `attachVMArms` / `gripHand` / `HOLD` for guns, `attachKnifeArms` / `fitFist` / `karFit` for knives. `untwist` moves hand roll into the forearm. Fingers start from the straight bind pose and are curled by `curlHand`.
- Guns: `gunGroup` builds from `GUNM`; `gunMat` adds the baked shadow, edge wear and grime to any finish. The drawn guns in `gunModel` are only the fallback. In first person the AK is mirrored so the bolt faces the player, as in Counter-Strike. `ALT` lists the second model of a gun (G3A3 for the AK, G36C for the M4, R700 for the AWP): a finish id ending in its suffix, chosen in the loadout. A new one needs a GLB, a row in `ALT`, and entries in `GUNSPEC`, `GRIP`, `SUPPORT`, `TPSUP`, `TPHALF`, `SPOT`, `RLD`, `RTILT`, `DRW`, `PORT` and `SHELL.d`. The recipes trace side-on photos (`g3.py`, `g36.py`, `deagle.py`).
- Gun animations (`GUN ANIMATIONS` block): `RLD` holds each gun's timeline in seconds, `SPOT` where a hand goes in gun millimetres, `HANDCFG` the hand shapes. `animGun` moves the `mag`, `slide` and `bolt` groups (named by flags in the GLB) and hands `handAt` poses to `gripHand`; with no animation running the tuned grips are used untouched. `SFX.reload` clicks are timed to `RLD`, so change both together.
- Pull-outs: the gun's path is keyed in Blender (`dev/guns/draw.py`, writes the `DRAWN` table), `DRW` holds hands, slide, bolt and sound. `VM.draw` runs 1 to 0; shooting, aiming or reloading speeds the rest up.
- Other soldiers' hands: `holdHands`, called from `poseReal`, reaches the left arm onto the gun (`TPSUP`) and closes the fingers, cached per man and gun; it also does their reload. `CLIP` poses are restored before each mixer update.
- Knives: `KNIFEM` turns the Blender models into the frame the hands were fitted to, `knifeGroup` assembles them (`bladeG`, `hA` move). The drawn models are only the fallback.
- Effects (`EFFECTS` block): `puff()` adds one particle to a single instanced batch that the graphics card animates from its start values; `FT` names the tiles. Recipes: `hitFx`, `bloodFx`, `muzzleFx`, `blastFx`, `flashFx`. `mark()` places bullet holes, blood and scorch marks. `vmFlash` is the flash on your own gun. Particles must draw before smoke grenades (`renderOrder` 2, smoke 3), or shots inside a smoke show through it.
- Removing a soldier: always `dropChar(model)`, never `scene.remove` alone, or his skeleton and name tag stay in graphics memory. `memory` (a test) counts textures over map changes and matches. The menu shows no soldiers, and Play stays off, until the real models are in.
- Grenades: `NADES` maps a kind to its count on the player, `releaseNade` is the only way one leaves the hand (a switch right after the click still throws it). `heBlast` does the HE: at most `HE_MAX`, `heReach` draws lines to five points of a man and any cover stops them; only the host deals damage. `throws` (a test) covers every timing. Kills by HE carry the weapon name 'HE Grenade'.
- Knife inspects (`K_ANIMS`): the fist opens by itself when the knife leaves it (`tossed`), and the forearm stays low on the right while the wrist turns. The M9 is left out of both on purpose. `<name>Snd` lists its sounds. `shot-inspect out.jpg dunes karambit 0.5,1,1.5` films one.
- Ground movement: `MV.push` keeps slow paces (crouch, walk, scoped) above ground friction. Don't remove it.
- Deaths (`DEATHS` block): `ragStart` turns the dying pose into 16 joined weights (`RG`, `RGL`), `ragStep` moves them against `maxH`, `ragPose` puts the bones on them, `ragEnd` must restore the bones before the animation mixer takes over again. `strike()` records where a man was hit: it throws the body and drives `flinch`. Looks only, never sent online.
- In-match display: styles in `<style id="hud19">` (last word over the older HUD rules), gun outlines from `sil()`. `showMsg` colours only pick a class (`MSGC`).
- Round resets happen in three places: `startRound`, the Kill House wave start and `clientRound` (the joining player). Change all three.
- Ejected cases: `SHELL`, one instanced mesh.
- Harbor, Alpine and Villa buildings (`TOWN` block): `townPlan` cuts solid cells into rectangular buildings, `townDecor` adds roofs and fronts. Looks and heights only: it must never change which cells are solid, and nothing it draws collides.
- Foundry and Tramline: original layouts (`foundryGrid`, `tramlineGrid`), themed by `ruinTheme`, dressed by `ruinDecor` and `cityFront`, props in `foundryProp` and `tramlineProp`. `TRAM` is the wreck's rectangle; its collision is sliced to follow the tilt. New maps must be our own designs, not copies of another game's.
- Hanok and Citadel (`HANOK AND CITADEL` block, 1.29.0): layouts in `hanokGrid` and `castleGrid`, surfaces, heights and light in `eastTheme`, two metres of wall at a time in `hanokFront`, `marketFront` and `castleFront`, curved tile roofs in `giwa`, everything overhead and beyond the walls in `eastDecor`. Parts of a map are told apart by cell (`palaceAt`, `marketAt`, `teaHouse`, `greatHall`, `castleRoof`), so move those with the layout. `glowAt(x, z, k)` marks a wall cell that shines (lit window, sign, torch) and the light grid picks it up. Korean signs come from `env/hanok_signs.webp` so they don't depend on the player's fonts. Material names in `EAST_MATS` must not repeat ones in `OUT_MATS`, `URBAN_MATS` or `INDOOR_MATS`: the later table wins silently.
- Office and Tube (`INDOORS` block, 1.23.0): `indoorTheme` swaps in photographed surfaces, `indoorProp` stands the Blender fittings in the solid cells (cover heights are the original ones), `indoorDress` hangs lamps, ducts, cable trays, posters and blinds and scatters litter, none of which collides. Things on ceilings go in `ceilGroup`. `T.ceil.pick` chooses a ceiling panel per cell; dead lamps (`deadLamp`) also leave a dark patch in the baked light.
- Lighting (`BOUNCED LIGHT` block, 1.26.0): `lvStart` describes the map as a cell texture, `lvPass` traces rays from a 1 m grid of probes on the graphics card over the first frames (`LV`), and `Material.onBuild` makes every standard material of the main renderer read its ambient light from that grid. `lvP` gives the first-person view one fixed place. The old baked light map is the fallback (`lvOn` 0). Per map: `skyK`, `lamp`, `lvA`, `air` in the theme's `light`. `renderAir` does haze, sun shafts and contact shadows from the depth of the frame at half size. The setting is `vid.light` (full, mid, off); `lightWatch` steps slow PCs down. Copy `lvV` only after `camera.updateMatrixWorld()`, or light trails a frame.
- Skins: ids like `ak_gem#417` carry a pattern number; `SKIN[id]` resolves both kinds. Finishes with `fx` are drawn by one shader each (`FX_PAT`), with time for the animated ones.
- Paint Shop (`THE PAINT SHOP` block): every still finish is painted on the graphics card as three pictures (colour, roughness/metal, relief or glow). `PT` holds the designs in GLSL, `PTS` gives each skin its design, colours, numbers, wear and clearcoat, `ptMat` returns the material, `ptTrim` keeps only a few at full size. A new skin needs a row in `SKINS` and one in `PTS`. Animated finishes still use `FX_PAT` (`uB` gives a finish the gun's extents, so `riviera` and `corona` can compose a picture along it); `ice` also gets the exact view angle (`vIce`) so its cracks have depth.
- Menu (`menu24` styles): the backdrop is the live chosen map, empty (the owner wants no soldiers there) and slowly drifting; `menuShot` picks the view, `MSPOT` holds hand-picked ones. A picture of the same view (`env/menu_<map>.webp`, thumbnails `map_<map>.webp`) covers it while the map loads. Retake them after a visual change.
- Ranks: `badge(rank)` shows a medal from `env/rank_*.webp`, modelled by `dev/ranks/ranks.py`.
- Challenges (`CHAL`): counts in `SAVE.ch` (merged by taking the larger), counted by `chKill`, `chAdd`; the reward is an inventory item with the fixed id `ch_<key>`. Rarity `ch` never drops and can't be sold or listed (`core.js` refuses `ch_` ids).
- Gloves (`GLOVES` block): weapon key `glove`, equipped like any finish and sent with the other skins. `gloveSplit` marks the hand part of the arm mesh, `gloveMat` paints a design from `FX_PAT` or `PT` over the glove's own cloth, `gloveModel` is the pair shown in menus. The hands' poses are untouched.
- `uK` in a finish is the kills its owner has in this match (`react: 1` finishes grow with it).
- Store: `SHELVES` groups the cases, `renderCases` draws the wall and a collection's page. A new case needs a `CASES` entry, skins with its `cs`, and a place in `SHELVES`.
- Keep finish shaders light: nested loops with noise inside crash software renderers.
- Menu item pictures: `pvPose` photographs the real model, `pvSrc` / `pvPump` fill cards in one at a time.
- Case opening: `coStart(won)` plans the reveal (`CO.steps` climbs the rarities), `coDraw(dt)` draws one frame, `caseModel` builds the case (`shell` in `CASES` sets its colour). Sounds are the `cases` bank. The item is saved before the animation starts.
- Kill cam: `KC` records positions about 20 times a second and replays them through the killer's eyes.
- Market: listings live in the server's `market.json`. Whatever a player is owed waits as a numbered receipt that the game applies once (`applyReceipts`, `settle`).
- Sound: `REALSFX` replaces the generated `SFX` methods once the banks are in; the generated ones are only the fallback. `snd(key, pos, volume)` plays a take. Levels were balanced by measurement (loudest 100 ms), own guns on top. `actFoley` plays plant and defuse sounds for everyone.
- Invite link (`runTunnel` in `core.js`): up to five attempts, every second one over http2; the first must stay the plain `cloudflared` command. An error line names `api.trycloudflare.com`, which is not a link. Connected is not live: since December 2026 Cloudflare can publish the name many minutes late, so `waitName` asks public DNS first and the state stays `publishing`. The backup (`BK`, `runBackup`: localhost.run over ssh) starts by itself after a minute (`armBackup`) or when Cloudflare gives up, and runs beside it; the first link that works wins and stops the other (`good`, `killBackup`). It has its own listener so its visitors are never treated as the person at this PC. Reasons shown to the player are in `TUNWHY`. Only stand-ins for both services have been run here, never the real ones.
- Leftover servers: a copy started by the Restart button closes after five minutes with no page open, and a new copy asks an unused older one to quit (`/api/quit`).
- Full screen (`FS`, 1.33.2): `vid.full`, on by default, F11 toggles it. The game window (`?win=1`) takes it on the first click, a browser tab when a match starts. `lock()` must ask for the mouse before full screen (which uses up the click) and before `startMatch` (Chrome forgets the click after about 5 s). Keys are held with the Keyboard Lock API so Esc pauses without leaving it.
- Volume sliders: `AUD` lists them, `AUDCAT` maps a sound bank's name to a slider, `applyVol` sets the master and ambience. A new bank needs an `AUDCAT` entry. The settings panel (`#tabSet`) moves into `#setOver` during a match (`matchSettings`).
- Stutter rules (1.30.0): never change how many lights a scene has during a match (every shader recompiles), never build or paint a gun in the middle of a fight, never let a picture reach the graphics card for the first time in one. `rdyMatch` lists every gun and finish a match can show, `rdyStep` prepares one small step a frame (`RTEX` sends one picture a frame), and a plain version stands in until `ready` says so. `vmKey = '-'` means "pick the gun again"; `vmKey = ''` means "its content changed, rebuild it" and throws work away. `persist()` waits up to 4 s while a round runs.
- Menu speed: `menuFrame` caps the backdrop at 60 frames, draws it at 3/4 size and freezes it behind the other tabs. Item and case pictures come from `pvSrc` / `previewSoon` (cases as `case:<key>`), are compiled without waiting and are kept in IndexedDB per game version. Never call `previewOf` for a list.
- Desert towns: `urbanWallDetail` gives each building a style, shops, arched doors, balconies and laundry from `WALLFIT` props (not recentred by the loader). Arabic signs come from `env/souk_signs.webp` (`dev/look/signs_ar.py`). `roomMat` draws a room behind every window; `ROOM.day` is set per theme.
- Soldier movement: `weight()` works out lean, starts, stops and landings from the speed; `poseReal` turns the hips toward the run and the spine back to the aim.
- Breaking things (`BRK`, 1.31.0): looks and light only, worked out on every player's machine from the shots it already sees, never sent. `mergeList` and `drawModels` register panes (`BRK_GLASS`), lamps (`BRK_LAMP`) and props (`BRK_PROP`: what breaks, after how many hits). A pane breaks by painting its corners, which `roomMat` reads; a prop folds into one point; a lamp goes dark in the light grid (`brkLamp`). `clearMarks` mends everything at each round. Glass material names must be in `BRK_GLASS` to break.
- Kill House (1.31.0): `killhouseGrid` lists real doors in `KH.doors`; `khWall` dresses walls (finished or frame side), `khDress` adds the walkway and brass. `DOORS` never block feet: a door opens when anyone comes within 1.2 m, after five bullets, or in a blast, so all machines agree. `castRay` adds doors to `castMap`. `khPort` lets shots through a barricade's ports; its numbers match `barric` in `dev/props/props.py`.
- Weather and night (1.32.0): `VARIANTS` lists maps under another sky (`harbor_night`, `tramline_rain`, `alpine_snow`). They share the base map's grid and theme; `WXV` overrides its `light`, applied in `setGrid`. Use `baseOf(id)` for anything keyed by map id. `wet` 0..1 wets open ground (`weather()` surfaces, `wxPud` puddles, `renderWet` screen reflections), `fall` is `rain` or `snow` (`makeFall`, all on the graphics card), `lamps` adds `nightLamps`. Each variant needs its own `menu_` and `map_` picture. The sky is Poly Haven's kloppenheim_02 (CC0).
- Repeating walls: photos matching `WX_RND` (or a material with `userData.rnd`) are sampled twice with a shift that changes from patch to patch. Never add photos with a pattern that must line up (brick, planks, tiles).
- Smoothness (`STILL` block): the map's shadows are drawn once and copied each frame, then only soldiers are drawn into them; `mapGroup` positions are frozen, so anything that moves inside it must update its own matrix. New scenery triggers a refresh and a hidden warm-up frame. Off-screen soldiers are skipped (`cullMen`).
- Avoid: refracting glass (`transmission`) and one material shared between two scenes or between skinned and plain meshes. Each makes three.js redo work every frame.
- Smoothing over time (`TAA`, 1.33.0): `taaBegin` nudges the lens by part of a pixel, `taaEnd` blends the finished picture (haze and reflections included) with the last ones. The way back to the last picture must use the un-nudged matrix (`TAA.vp`), or everything shimmers more, not less. The scene's alpha says what moves on its own: soldiers write .5, particles lower it, and those pixels keep less of the past. Anything new that moves by itself must do the same. Names over team mates are drawn afterwards (`drawTags`, layer 2 hides the originals). Setting: `vid.taa`.
- Lamp shadows (`LSH`, 1.33.0): `lampList` collects the lamps, `lampShadows` picks the nearest six soldiers with two lamps each, and `airMat` darkens along eight capsules per man. No real lights are added.
- Close-ups (1.33.0): `HGT` gives each wall and ground photo its relief depth in metres (`tex/<id>_h.jpg`, Poly Haven displacement maps, CC0), which `weather()` uses to shift the picture (parallax). `tex/detail.jpg` is a fine grain added near the camera to walls and props (`sceneGrain`). Both are off on low graphics.
- Soldiers' looks (`MANU`, `manLook`, 1.33.0): cloth weave (`tex/weave.jpg`), fuzz at the edges, loose cloth that moves with speed, light through skin. Faces are painted by `faces.py` in `dev/chars/kit`. `plantFeet` holds a standing foot in place while the body turns.
- Online movement: `updateNetEnt` plays received positions back about 0.1 s late at an even speed.
- Online: the host simulates; clients send their state and claimed hits.

## What the owner has asked for
- Realism, military, CoD4 style. Never blocky or cartoony.
- AK-47: must look like a real milled AK-47 and the Counter-Strike: Source one. It was rebuilt from their reference pictures in 1.13.0.
- Karambit: index finger through the ring, hook out past the little finger, spins round the finger. At rest it must match the owner's reference: palm-down fist, ring at the left, knife lying flat with the hook sweeping right and up, and the open left hand in view (`OPENL`, `karFit`, the `__KARV` defaults).
- No hitmarker or hit sound for hits through a surface.
- Stay on three.js.
- Menus: as little text as possible (cut back in 1.29.0). No line that repeats what a button or picture already says.

## Known rough edges
- The owner likes the hands as they are now, and the M9, Butterfly and Flip in particular. Don't retune them without being asked.
- Everything was tuned from still frames and measurements in a software renderer, never heard or seen live.
- A friend reported a distance rendering glitch. It was never reproduced; the depth range was tightened in 1.10.0.
