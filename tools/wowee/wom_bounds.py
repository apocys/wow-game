#!/usr/bin/env python3
import struct, sys, pathlib
for p in sys.argv[1:]:
    d = pathlib.Path(p).read_bytes()
    magic, vc, ic, tc, radius = struct.unpack_from('<4sIIIf', d)
    mn = struct.unpack_from('<3f', d, 20)
    mx = struct.unpack_from('<3f', d, 32)
    print(f"{pathlib.Path(p).stem}: radius={radius:.1f} min={tuple(round(v,1) for v in mn)} max={tuple(round(v,1) for v in mx)} height(z)={mx[2]-mn[2]:.1f}")
