# Block Strike updates

Releases for the Block Strike PC version. The game checks `latest.json` while it runs, downloads the files it lists from `releases/<version>/`, and checks each against its SHA-256 before using it.

- `latest.json`: the current version, its files and their hashes
- `releases/<version>/index.html`: the game
- `releases/<version>/core.js`: the PC server (only in releases that change it)
- `dev/`: the game's source, server and tests. See `CLAUDE.md`
