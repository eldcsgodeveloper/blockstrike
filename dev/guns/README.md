The guns are modelled in Python with Blender (`pip install bpy numpy opencv-python`), in millimetres: u along the gun from the butt, v up from the bore, x to the shooter's right.
- `python3 sheet.py ak` renders a workshop picture. `python3 bake.py ak` writes the detailed model, a light one for other players and the baked shading picture (red contact shadow, green worn edges, blue grime).
- `python3 post.py out ../../guns` packs them for the game. Commit and push, then point `GUN_REF` in the game at that commit.
- `ak.py` is measured from the owner's reference pictures of a milled AK-47. `r700.py` is a Remington 700P with a Mark 4 style scope.
- `bake2.py` is for the Unreal game: a 2048 picture and no light model (see `ue5/README.md`).
- `crate.py` is the case that finishes come in (Unreal game).
- The rounder AK, M4, G3 and G36 (December 2026) are only in the Unreal game so far; the browser game still loads the earlier `guns/*.glb`.
