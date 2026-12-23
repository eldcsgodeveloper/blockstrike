The soldiers' clothes and gear, made in Blender over the characters in `chars/`. `bodylib.py` drapes loose cloth over the tight garment with a cloth simulation, wraps gear round the measured body, bakes one set of textures and writes the GLB with the original skeleton, weights and animations untouched.
- It reads the plain characters from `SRC` in `bodylib.py`: take them from commit ede58b8 (`git show ede58b8:chars/ct_a.glb`). `python3 soldiers.py ct_a ct_b t_a t_b`, about 3 minutes each, then `python3 view.py out.jpg ct_a`.
- The build prints how many vertices sit far from their bone. Only shins may appear there: anything else means weights went to the wrong vertices.

## First-person arms
`arms.py vm_ct vm_t` dresses `vm_*.glb` in gloves and draped sleeves to match the soldiers; `varm.py` renders them. The skeleton and the glove's fit are the original ones, which is why the tuned grips still hold: keep both unchanged. Inputs are the originals (the `vm_*.glb` before 1.18.0 in git history).

`faces.py` paints the heads (pores, stubble, wrinkles, scars and their relief); `soldiers.py` calls it. Cloth folds go into the relief only: putting them in the colour too looks like tiger stripes. A build takes about ten minutes a man.
