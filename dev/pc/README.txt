BLOCK STRIKE — PC version
=========================

3v3 bomb defusal, a co-op Kill House, ranked play, cases and skins, and online lobbies that your
own PC hosts.

NEW IN 1.4: automatic updates, a tidier menu with a map dropdown, and settings split into
Controls, Video, Crosshair and About.

NEW IN 1.3: three maps (Harbor, Alpine, Villa), the Kill House co-op mode, Ranked with placements
and divisions, a server leaderboard, the Frontier Case, weapon drops you can pick up (with the
owner's skin), kill-feed icons, a headshot sound, a "Get invite link" button, and new characters.


START PLAYING (Windows)
-----------------------
1. Unzip this folder anywhere (for example your Desktop).
2. Double-click BlockStrike.exe.
   - Windows may show "Windows protected your PC" because the app isn't code-signed.
     Click "More info", then "Run anyway".
   - Windows Firewall may ask about network access. Tick "Private networks" and allow it,
     otherwise friends can't join.
3. A black window opens (that's the game server) and your browser opens the game at
   http://localhost:27015 . Keep the black window open while you play; close it to quit.

The game runs in your browser and works offline. For the best experience use Chrome or Edge
and press F11 for full screen.


UPDATES
-------
From version 1.4 the game keeps itself up to date: while BlockStrike.exe is running it checks
for new versions, downloads them in the background and checks each file before using it.
A new game version goes live straight away (the menu shows "Reload"); a server update shows a
"Restart" button. Friends who join your lobby always get your version automatically.
Settings > About shows your version and has "Check now" and an auto-update switch.
Updates are saved in %APPDATA%\BlockStrike\updates. If one ever fails to start, the game
skips it and opens the version from this download instead.


KEEP YOUR SKINS AND RANK (profiles)
-----------------------------------
Click your rank (next to your coins in the menu) and create a profile with a name and a PIN.
Your coins, skins, knife and rank then save on the host's PC, in a folder outside the game:
  Windows: %APPDATA%\BlockStrike\profiles.json
So they stay when you unzip a newer version of the game, and when the invite link changes.
Friends do the same on your server: next time, even with a new link, they sign in with the
same name and PIN. Anyone can also download a backup file from that page and load it into
any version of Block Strike.


PLAY WITH FRIENDS (your PC hosts the match)
-------------------------------------------
1. Start BlockStrike.exe on your PC.
2. In the game menu open the "Online" tab, type your name, and click "Host a lobby".
3. Friends open the address shown in the lobby in their own browser. They don't need to
   download anything.
     - Same Wi-Fi / home network: http://YOUR-PC-LAN-ADDRESS:27015  (shown in the lobby
       and in the black window, for example http://192.168.1.20:27015)
     - Over the internet, easiest: in the lobby's "Invite friends" box press "Get invite link".
       The game starts a free Cloudflare quick tunnel for you and shows the link when it's
       live; press "Copy link" and send it. If Cloudflare's tool isn't installed yet, the box
       has an "Install it" button (it runs winget in a PowerShell window), then press
       "I've installed it, get the link". The link changes each time; "Stop link" closes it.
       To do it by hand instead, run this in PowerShell while the game is running:
           cloudflared tunnel --url http://localhost:27015
     - Or:
         a) Port forwarding: on your router, forward TCP port 27015 to your PC, then send
            friends http://YOUR-PUBLIC-IP:27015 (search "what is my IP" to find it).
         b) A free VPN such as Tailscale or ZeroTier: everyone installs it and joins your
            network, then friends use your VPN address, e.g. http://100.x.y.z:27015
4. Friends type a name and press "Join the lobby". Everyone picks Terrorists or
   Counter-Terrorists, and you (the host) press "Start match". Empty slots fill with bots.

How it works: your game is the "server". It runs the bots, rounds, the bomb and all the
damage, and sends updates to your friends 20 times a second. Each friend moves their own
player on their own machine, so movement feels instant for everyone. Your upload speed and
your PC carry the match, so keep the host's game window in focus (browsers slow down
background tabs).


MODES AND MAPS
  Ranked or Casual on Dunes, Office, Tube, Harbor, Alpine or Villa: 3v3 bomb defusal, first to 8
  rounds. Sides swap after round 7. Only Ranked changes your rating.
  KILL HOUSE co-op: you and a friend (or a bot teammate if you're alone) clear waves of enemies
  through a plywood kill house. Every wave builds a brand-new random house with more rooms, more
  enemies and sharper aim. Press B in the 5 seconds before each wave to change guns. If you go
  down, you're back for the next wave as long as your partner clears this one.
  Competitive on Duel: 1v1 elimination, 60 second rounds, first to 8.
  You can buy in the first 5 seconds of each round. Press M to switch team from the next round.
  When you die you watch a teammate through their eyes; press E to take control of a bot.
  RANKED: your first 5 ranked matches are placements, then each rank (Iron to Elite) has three
  divisions. Each match's change is shown after it: the result, your performance against your
  team, a top-fragger bonus, win streaks and loss-streak protection. Against bots in Ranked the
  bots are tuned to your rating. The Profile page shows your last matches and, on a PC server,
  a leaderboard of everyone with a profile there. The host sets bot difficulty for online games.
  DEATHMATCH warmup: 5 minutes, everyone against everyone, respawn after 2.5 s,
  buy any gun at any time with B. Works on both maps and online.
  The lobby host picks the mode and map in the Online tab.

WEAPONS
  1 rifle (AK-47 / M4A4-S / AWP), 2 Desert Eagle, 3 knife, 4 smoke grenade, Q last weapon.
  When anyone dies their rifle drops; look at it and press E to swap yours for it (skin and ammo
  included).
  Pick which knife you carry in the Inventory tab. Sell duplicate skins there for coins.
  Smoke grenade: left click throws, right click lobs. The cloud fills the space it lands in,
  blocks sight (bots too), and bullets punch holes through it that close again.
  The Desert Eagle kills with one headshot but takes three body shots. Fire it one click at a time.
  Buy menu (B, first 5 seconds): 1 AK-47, 2 M4A4-S, 3 AWP, 4 Desert Eagle, 5 smoke grenade.

SETTINGS
  Crouch key: C or Ctrl. With Ctrl the game goes fullscreen and locks the keyboard so Ctrl+W can't close the tab.
  Mouse acceleration: off by default (raw input, ignores Windows' Enhance pointer precision).

GRAPHICS
  Settings > Graphics: Low turns off the colour grading pass and uses smaller shadows, for laptops.

CROSSHAIR
  Settings tab > Crosshair: style, length, thickness, gap, outline, colour,
  opacity, centre dot, T-style and dynamic. Copy the BS1-... code to share it.

CONTROLS
--------
WASD move · Shift walk (silent) · C crouch · Space jump
Mouse shoot · Right mouse: AWP scope / knife stab
1 rifle · 2 Desert Eagle · 3 knife · 4 smoke · Q last weapon · F inspect knife
R reload · E pick up a weapon, hold to plant or defuse (or take over a bot while dead) · B buy menu (first 5 s)
M switch team next round · Tab scoreboard · Esc pause
Menu setting: the mouse wheel can switch weapons or jump (wheel jump makes bunny hops easier).


MOVEMENT TIPS
-------------
- Counter-strafe: tap the opposite key (A when moving right) to stop in about 0.08 s.
  Your shots are only fully accurate below a third of your running speed.
- Jiggle peek: tap A/D to flash out from cover and back. Bots need time to react; if they
  do fire, it's at where you were. AWP bots then have to work the bolt.
- Bunny hop: jump again the instant you land (pressing jump just before landing counts)
  and air-strafe: hold A while turning the mouse left, then D while turning right.
  Speed is capped at 120% of your running speed, and spamming jumps without strafing
  slowly bleeds speed.


MAC AND LINUX
-------------
The "mac-and-linux" folder runs the same game with Node.js (version 18 or newer,
from nodejs.org):
  cd mac-and-linux
  node server.js
Then open http://localhost:27015 . Friends join the same way as above.


TROUBLESHOOTING
  If BlockStrike.exe does not open, double-click "Start Block Strike.bat" instead. It keeps the
  window open and saves any error to launch-error.txt and BlockStrike-log.txt in this folder.
  If 27015 is busy (Steam games, Hyper-V or WSL can hold it), the server now picks another
  port by itself and prints the address to use.

---------------
- Port already in use: the server picks the next free port (27016, 27017...) and prints it.
- Friends can't connect: check the Windows Firewall prompt was allowed for private networks,
  that everyone uses the address shown in the lobby, and for internet play that port 27015
  is forwarded (or that you're all on the same Tailscale/ZeroTier network).
- Custom port: run  BlockStrike.exe 28000  from a command prompt.
