# Effects
- `fluid.c`: a small 3D gas simulator and renderer. `gcc -O3 -march=native -ffast-math fluid.c -lm -o fluid`, then `./fluid kind seed frames px out.raw` (0 fireball, 1 dust, 2 smoke).
- `sheets.py`: packs the frames into `fx/fx.webp` (red = light, green = heat, alpha = thickness) and draws the bullet holes, blood and scorch marks (`fx/hole.webp`, `fx/hole_n.webp`). The tile layout matches `FT` and `HOLES` in the game.
