Knives, built like the guns (see `dev/guns`; needs its `gunlib.py` and `post.py` on the path). Millimetres: u along the knife, v towards the spine, x the thickness.
- `python3 knives.py pic m9` renders a picture; `python3 knives.py bake m9` writes the model, a light one and its baked shading; `python3 post.py out ../../guns` packs them. Then point `GUN_REF` at the commit.
- Folding knives are drawn open with the pivot at u = 0. Parts flagged `blade` turn with the blade, `safe` with the butterfly's free handle, `skin` take the finish.
- The outside size of every handle, and each blade's outline, matches what the hands and animations were fitted to. Keep them (`KNIFEM` in the game holds each knife's frame).
