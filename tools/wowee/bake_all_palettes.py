#!/usr/bin/env python3
"""Batch-run glb2wom_palette conversion for all demozone props."""
import subprocess, sys, pathlib

HERE = pathlib.Path(__file__).parent
WG = HERE.parent.parent  # wow-game root
WZ = pathlib.Path('/Users/apocys/.openclaw/workspace/tmp/wowee-mac/WoWee/custom_zones/demozone')

SPECS = [
    # (glb stem, match radius, palette name, wom rel path)
    ('morph_shrine', 21.3, 'pal_morph_shrine', 'Prop/morph_shrine'),
    ('lantern_post', 12.3, 'pal_lantern_post', 'Prop/lantern_post'),
    ('fence_wood', 12.4, 'pal_fence_wood', 'Prop/fence_wood'),
    ('tree_oak_stylized', 14.3, 'pal_tree_oak', 'Prop/tree_oak_stylized'),
    ('tree_pine_stylized', 17.2, 'pal_tree_pine', 'Prop/tree_pine_stylized'),
    ('rock_boulder_a', 12.1, 'pal_rock_a', 'Prop/rock_boulder_a'),
    ('rock_boulder_b', 12.1, 'pal_rock_b', 'Prop/rock_boulder_b'),
    ('mushroom_giant', 12.0, 'pal_mushroom', 'Prop/mushroom_giant'),
    ('purrli_v2', 8.0, 'pal_purrli', 'Creature/Clean/Purrli/purrli_v2'),
]

fails = 0
for stem, radius, pal, womrel in SPECS:
    cmd = [sys.executable, str(HERE / 'glb2wom_palette.py'),
           str(WG / 'dist/assets' / f'{stem}.glb'),
           str(WZ / 'models' / f'{womrel}.wom'),
           str(WZ / 'textures' / f'{pal}.png'),
           f'custom_zones/demozone/textures/{pal}.png',
           '--match-radius', str(radius)]
    r = subprocess.run(cmd)
    if r.returncode != 0:
        print(f'FAIL: {stem}')
        fails += 1
sys.exit(1 if fails else 0)
