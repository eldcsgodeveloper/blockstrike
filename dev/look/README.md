How the scenery assets in `env/` and `props/` were made. All sources are CC0 from polyhaven.com.
1. `get.py <model ids>` downloads models. `opt.mjs` simplifies them and shrinks their textures into `props/*.glb`.
2. `trees.mjs <model> <node,...>` renders a full-detail tree from two sides; `cards.py` adds snow, cleans the edges and packs tree cards, and crops the photographed skies.
3. `pano.c` (`gcc -O3 -ffast-math pano.c -lm`) ray-marches the Alpine mountains (arg 1) and villa hills (arg 0) for a sun direction; `pano.py` packs them.
4. `decals.py` paints the stain, crack, streak, bullet-hole and poster sheet.
Paths point at /tmp/ph; change them to your own folder.

`tex/<id>_h.jpg` are Poly Haven's `_disp_1k` maps shrunk to 512 px grey. `tex/detail.jpg` (fine grain) and `tex/weave.jpg` (cloth weave) are generated noise and thread patterns stored as relief.
