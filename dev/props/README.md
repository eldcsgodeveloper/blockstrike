Our own props, modelled in Blender (`pip install bpy`) in centimetres with the gun workshop's helpers.
- `python3 props.py tram kiosk ...` builds, bakes (colour, surface and normal pictures from procedural paint, rust, stone and cloth) and writes `out/*.glb`. `JOBS` at the end lists every prop with picture size, triangle budget and wear size.
- `python3 view.py sheet.jpg tram kiosk ...` renders a contact sheet.
- Copy the files into `../../props`, push, then point `LOOK_REF` in the game at that commit. New names also go in `PROP_FILES`.
Paths point at /tmp/props; change them to your own folder.
