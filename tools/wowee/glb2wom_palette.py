#!/usr/bin/env python3
"""GLB -> WOM3 with material colors baked into a palette PNG.

The source GLBs use flat pbr baseColorFactor materials (no texture images),
which the WOM/M2 pipeline can't represent -> models render flat white.
This tool bakes each material color into an 8px block of a palette texture
and remaps every vertex UV to the center of its material block.

Usage: glb2wom_palette.py input.glb output.wom texture_out.png texture_gamepath [--match-radius R]
"""
import argparse, json, math, pathlib, struct, sys, zlib

def chunks(p):
    d = pathlib.Path(p).read_bytes()
    magic, ver, n = struct.unpack_from('<III', d)
    assert magic == 0x46546C67 and ver == 2
    out = {}; o = 12
    while o < n:
        ln, typ = struct.unpack_from('<II', d, o); o += 8
        out[typ] = d[o:o+ln]; o += ln
    return json.loads(out[0x4E4F534A]), out.get(0x004E4942, b'')

def matmul(a, b):
    return [[sum(a[r][k]*b[k][c] for k in range(4)) for c in range(4)] for r in range(4)]

def node_matrix(n):
    if 'matrix' in n:
        x = n['matrix']; return [[x[c*4+r] for c in range(4)] for r in range(4)]
    t = n.get('translation', [0,0,0]); s = n.get('scale', [1,1,1])
    x, y, z, w = n.get('rotation', [0,0,0,1])
    R = [[1-2*y*y-2*z*z, 2*x*y-2*z*w, 2*x*z+2*y*w, 0],
         [2*x*y+2*z*w, 1-2*x*x-2*z*z, 2*y*z-2*x*w, 0],
         [2*x*z-2*y*w, 2*y*z+2*x*w, 1-2*x*x-2*y*y, 0],
         [0, 0, 0, 1]]
    for r in range(3):
        for c in range(3):
            R[r][c] *= s[c]
    R[0][3], R[1][3], R[2][3] = t
    return R

def transform(m, p, w=1):
    return [sum(m[r][c]*(p[c] if c < 3 else w) for c in range(4)) for r in range(3)]

def access(g, b, i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]
    fm = {5120:'b',5121:'B',5122:'h',5123:'H',5125:'I',5126:'f'}[a['componentType']]
    nc = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
    sz = struct.calcsize('<'+fm); stride = v.get('byteStride', sz*nc)
    off = v.get('byteOffset', 0) + a.get('byteOffset', 0)
    return [struct.unpack_from('<'+fm*nc, b, off+j*stride) for j in range(a['count'])]

def mat_color(g, mi):
    """Effective sRGB display color for a material (base or emissive)."""
    mats = g.get('materials', [])
    if mi is None or mi >= len(mats):
        return (200, 200, 200)
    m = mats[mi]
    pbr = m.get('pbrMetallicRoughness', {})
    base = pbr.get('baseColorFactor', [1, 1, 1, 1])[:3]
    emis = m.get('emissiveFactor', [0, 0, 0])
    strength = (m.get('extensions', {})
                 .get('KHR_materials_emissive_strength', {})
                 .get('emissiveStrength', 1.0))
    # Emissive-dominant materials (crystals, lantern glow): use emissive color.
    if max(emis) * strength > max(base):
        c = [min(1.0, e * strength) for e in emis]
    else:
        c = base
    # linear -> sRGB for display texture
    return tuple(int(round(255 * (x ** (1/2.2)))) for x in c)

def write_png(path, w, h, rgba):
    raw = b''.join(b'\x00' + bytes(rgba[y*w*4:(y+1)*w*4]) for y in range(h))
    def chunk(t, d):
        c = t + d
        return struct.pack('>I', len(d)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    png = (b'\x89PNG\r\n\x1a\n'
           + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
           + chunk(b'IDAT', zlib.compress(raw, 9))
           + chunk(b'IEND', b''))
    pathlib.Path(path).parent.mkdir(parents=True, exist_ok=True)
    pathlib.Path(path).write_bytes(png)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('input'); ap.add_argument('output')
    ap.add_argument('tex_out'); ap.add_argument('tex_gamepath')
    ap.add_argument('--match-radius', type=float, default=0.0,
                    help='rescale so bound radius matches this value')
    a = ap.parse_args()
    g, b = chunks(a.input)

    ident = [[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]
    world = {}
    def walk(i, parent):
        m = matmul(parent, node_matrix(g['nodes'][i])); world[i] = m
        for c in g['nodes'][i].get('children', []):
            walk(c, m)
    roots = []
    for sc in g.get('scenes', []):
        roots += sc.get('nodes', [])
    if not roots:
        roots = list(range(len(g.get('nodes', []))))
    for i in roots:
        if i not in world:
            walk(i, ident)

    # Collect used materials in order of first use.
    mat_order = []
    verts = []; inds = []
    for ni, n in enumerate(g.get('nodes', [])):
        if 'mesh' not in n:
            continue
        m = world.get(ni, ident)
        for pr in g['meshes'][n['mesh']]['primitives']:
            if pr.get('mode', 4) != 4:
                continue
            mi = pr.get('material')
            if mi not in mat_order:
                mat_order.append(mi)
            slot = mat_order.index(mi)
            pos = access(g, b, pr['attributes']['POSITION'])
            norms = (access(g, b, pr['attributes']['NORMAL'])
                     if 'NORMAL' in pr['attributes'] else [(0,0,1)]*len(pos))
            base = len(verts)
            for p, no in zip(pos, norms):
                q = transform(m, p)
                nn = transform(m, no, 0)
                ll = math.sqrt(sum(x*x for x in nn)) or 1
                verts.append((q, [x/ll for x in nn], slot))
            ii = ([x[0] for x in access(g, b, pr['indices'])]
                  if 'indices' in pr else list(range(len(pos))))
            inds += [base + x for x in ii]

    nmat = max(1, len(mat_order))
    # Palette: 8px block per material, 8px tall.
    W, H = nmat * 8, 8
    rgba = bytearray(W * H * 4)
    for s, mi in enumerate(mat_order or [None]):
        r, gg, bb = mat_color(g, mi)
        for y in range(H):
            for x in range(s*8, s*8+8):
                o = (y*W + x) * 4
                rgba[o:o+4] = bytes((r, gg, bb, 255))
    write_png(a.tex_out, W, H, rgba)

    # Y-up -> Z-up, then normalize scale.
    conv = []
    for p, n, slot in verts:
        conv.append(([p[0], -p[2], p[1]], [n[0], -n[2], n[1]], slot))
    radius = max(math.sqrt(sum(x*x for x in p)) for p, _, _ in conv) or 1.0
    scale = (a.match_radius / radius) if a.match_radius > 0 else 1.0
    mn = [1e30]*3; mx = [-1e30]*3
    out_verts = []
    for p, n, slot in conv:
        p = [x * scale for x in p]
        for k in range(3):
            mn[k] = min(mn[k], p[k]); mx[k] = max(mx[k], p[k])
        # UV at center of material block.
        u = (slot * 8 + 4) / W; v = 0.5
        out_verts.append((p, n, (u, v)))
    radius *= scale

    name = pathlib.Path(a.input).stem.encode()
    tex = a.tex_gamepath.encode()
    out = bytearray(struct.pack('<4sIII f 3f 3f H', b'WOM3',
                                len(out_verts), len(inds), 1, radius,
                                *mn, *mx, len(name)) + name)
    for p, n, uv in out_verts:
        out += struct.pack('<3f3f2f4B4B', *p, *n, *uv, 255, 0, 0, 0, 0, 0, 0, 0)
    out += struct.pack('<' + 'I'*len(inds), *inds)
    out += struct.pack('<H', len(tex)) + tex   # texture path table
    out += struct.pack('<II', 0, 0)            # bones, animations
    out += struct.pack('<I', 0)                # batches (single implicit batch)
    dest = pathlib.Path(a.output)
    dest = dest if dest.suffix == '.wom' else dest.with_suffix('.wom')
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(out)
    print(f'{dest}: WOM3 {len(out_verts)} verts, {len(inds)//3} tris, '
          f'{nmat} materials -> {a.tex_out}, radius {radius:.2f}')

if __name__ == '__main__':
    main()
