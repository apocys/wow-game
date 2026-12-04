#!/usr/bin/env python3
"""Convert the 11 MorphDeck creature GLBs to WOM3 + palette textures
into the WoWee dev build's global custom_zones roots (online-mode bridge)."""
import subprocess, sys, pathlib

HERE = pathlib.Path(__file__).parent
WG = HERE.parent.parent  # wow-game root
BIN = pathlib.Path('/Users/apocys/.openclaw/workspace/tmp/wowee-mac/WoWee/build/bin')

# name -> match radius (world units; toM2 keeps as-is when >= 5)
CREATURES = {
    'faylix':   7.0,
    'bunbelle': 5.0,
    'hootor':   6.0,
    'terrapin': 5.0,
    'aqualotl': 5.0,
    'dewfawn':  6.0,
    'pandyre':  8.0,
    'oteri':    6.0,
    'lilypad':  5.0,
    'lumoth':   5.0,
    'pengi':    5.0,
}

fails = 0
for name, radius in CREATURES.items():
    wom = BIN / 'custom_zones/models/Creature/MorphDeck' / f'{name}.wom'
    tex = BIN / 'custom_zones/textures' / f'pal_{name}.png'
    cmd = [sys.executable, str(HERE / 'glb2wom_palette.py'),
           str(WG / 'dist/assets' / f'{name}.glb'),
           str(wom), str(tex),
           f'custom_zones/textures/pal_{name}.png',
           '--match-radius', str(radius)]
    r = subprocess.run(cmd)
    if r.returncode != 0:
        print(f'FAIL: {name}')
        fails += 1
    else:
        print(f'OK: {name}')
sys.exit(1 if fails else 0)
