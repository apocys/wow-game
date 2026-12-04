#!/usr/bin/env python3
"""Convert animated glTF 2.0 GLB (skinned mesh) to WoWee WOM3 with bones + keyframes.

Bakes glTF joint animations into WOM per-bone TRS keyframes matching the WoWee
renderer convention: local = T(pivot) * T(kt) * R(kr) * S(ks) * T(-pivot),
identity at rest, composed parent-first.

Anim name -> WoW animation ID mapping via keywords (idle=0, death=1, walk=4,
run=5, attack=16). Unknown anims get sequential ids starting at 100.
"""
import argparse, json, math, pathlib, re, struct, sys, zlib

try:
    import numpy as np
except ImportError:
    sys.exit("needs numpy: pip3 install numpy")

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
    if max(emis) * strength > max(base):
        c = [min(1.0, e * strength) for e in emis]
    else:
        c = base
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

FPS = 30.0
SCALE = 30.0

ANIM_ID_MAP = [
    (r'idle|stand', 0), (r'death|die', 1), (r'walk', 4), (r'run|gallop', 5),
    (r'attack|bite|punch|hit|headbutt', 16), (r'jump', 37), (r'swim', 42),
    (r'fly', 158), (r'eat|graze', 61), (r'sit', 97), (r'spin|dance', 69),
    (r'survey|look', 0),
]

def anim_id(name, used, counter):
    n = name.lower()
    for pat, aid in ANIM_ID_MAP:
        if re.search(pat, n) and aid not in used:
            return aid
    while counter[0] in used:
        counter[0] += 1
    return counter[0]

def chunks(p):
    d = pathlib.Path(p).read_bytes()
    if d[:1] == b'{':  # .gltf JSON with embedded base64 buffer
        import base64
        g = json.loads(d)
        uri = g['buffers'][0].get('uri', '')
        assert uri.startswith('data:'), "external .bin buffers not supported"
        return g, base64.b64decode(uri.split(',', 1)[1])
    magic, ver, n = struct.unpack_from('<III', d)
    assert magic == 0x46546C67 and ver == 2
    out = {}
    o = 12
    while o < n:
        ln, typ = struct.unpack_from('<II', d, o); o += 8
        out[typ] = d[o:o+ln]; o += ln
    return json.loads(out[0x4E4F534A]), out.get(0x004E4942, b'')

def access(g, b, i):
    a = g['accessors'][i]
    v = g['bufferViews'][a['bufferView']]
    fm = {5120: 'b', 5121: 'B', 5122: 'h', 5123: 'H', 5125: 'I', 5126: 'f'}[a['componentType']]
    nc = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}[a['type']]
    sz = struct.calcsize('<' + fm)
    stride = v.get('byteStride', sz * nc)
    off = v.get('byteOffset', 0) + a.get('byteOffset', 0)
    rows = [struct.unpack_from('<' + fm * nc, b, off + j * stride) for j in range(a['count'])]
    if a.get('normalized') and fm in 'bBhH':
        mx = {'b': 127, 'B': 255, 'h': 32767, 'H': 65535}[fm]
        rows = [tuple(x / mx for x in r) for r in rows]
    return rows

def trs_matrix(t, r, s):
    x, y, z, w = r
    R = np.array([
        [1-2*y*y-2*z*z, 2*x*y-2*z*w, 2*x*z+2*y*w],
        [2*x*y+2*z*w, 1-2*x*x-2*z*z, 2*y*z-2*x*w],
        [2*x*z-2*y*w, 2*y*z+2*x*w, 1-2*x*x-2*y*y]])
    M = np.eye(4)
    M[:3, :3] = R * np.array(s)
    M[:3, 3] = t
    return M

def node_matrix(n):
    if 'matrix' in n:
        x = n['matrix']
        return np.array([[x[c*4+r] for c in range(4)] for r in range(4)], dtype=float)
    return trs_matrix(n.get('translation', [0, 0, 0]), n.get('rotation', [0, 0, 0, 1]),
                      n.get('scale', [1, 1, 1]))

def mat_to_trs(M):
    t = M[:3, 3].copy()
    R3 = M[:3, :3].copy()
    s = np.array([np.linalg.norm(R3[:, c]) for c in range(3)])
    s[s < 1e-9] = 1e-9
    R3 = R3 / s
    # rotation matrix -> quat (x,y,z,w)
    tr = R3[0, 0] + R3[1, 1] + R3[2, 2]
    if tr > 0:
        S = math.sqrt(tr + 1.0) * 2
        w = 0.25 * S
        x = (R3[2, 1] - R3[1, 2]) / S
        y = (R3[0, 2] - R3[2, 0]) / S
        z = (R3[1, 0] - R3[0, 1]) / S
    elif R3[0, 0] > R3[1, 1] and R3[0, 0] > R3[2, 2]:
        S = math.sqrt(1.0 + R3[0, 0] - R3[1, 1] - R3[2, 2]) * 2
        w = (R3[2, 1] - R3[1, 2]) / S; x = 0.25 * S
        y = (R3[0, 1] + R3[1, 0]) / S; z = (R3[0, 2] + R3[2, 0]) / S
    elif R3[1, 1] > R3[2, 2]:
        S = math.sqrt(1.0 + R3[1, 1] - R3[0, 0] - R3[2, 2]) * 2
        w = (R3[0, 2] - R3[2, 0]) / S; y = 0.25 * S
        x = (R3[0, 1] + R3[1, 0]) / S; z = (R3[1, 2] + R3[2, 1]) / S
    else:
        S = math.sqrt(1.0 + R3[2, 2] - R3[0, 0] - R3[1, 1]) * 2
        w = (R3[1, 0] - R3[0, 1]) / S; z = 0.25 * S
        x = (R3[0, 2] + R3[2, 0]) / S; y = (R3[1, 2] + R3[2, 1]) / S
    return t, (x, y, z, w), s

def sample_channel(times, values, t, interp, is_quat):
    if len(times) == 0:
        return None
    if t <= times[0]:
        return values[0]
    if t >= times[-1]:
        return values[-1]
    import bisect
    i1 = bisect.bisect_right(times, t)
    i0 = i1 - 1
    t0, t1 = times[i0], times[i1]
    f = (t - t0) / (t1 - t0) if t1 > t0 else 0.0
    v0, v1 = np.array(values[i0], dtype=float), np.array(values[i1], dtype=float)
    if is_quat:
        if np.dot(v0, v1) < 0:
            v1 = -v1
        v = v0 + (v1 - v0) * f
        n = np.linalg.norm(v)
        return tuple(v / n) if n > 1e-9 else tuple(v0)
    return tuple(v0 + (v1 - v0) * f)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('input'); ap.add_argument('output')
    ap.add_argument('--scale', type=float, default=SCALE)
    ap.add_argument('--tex-out', help='write material palette PNG here')
    ap.add_argument('--tex-gamepath', help='in-game path for the palette texture')
    a = ap.parse_args()
    g, b = chunks(a.input)
    bake_palette = bool(a.tex_out and a.tex_gamepath)
    mat_order = []

    # world matrices at bind pose
    parent_of = {}
    for ni, n in enumerate(g.get('nodes', [])):
        for c in n.get('children', []):
            parent_of[c] = ni
    world = {}
    def get_world(i):
        if i in world:
            return world[i]
        m = node_matrix(g['nodes'][i])
        p = parent_of.get(i)
        world[i] = m if p is None else get_world(p) @ m
        return world[i]

    skins = g.get('skins', [])
    if not skins:
        sys.exit("no skin in GLB — use glb2wom.py for static models")
    skin = skins[0]
    joints = skin['joints']  # node indices
    njoints = len(joints)

    # topological order: parents before children
    jset = set(joints)
    def depth(j):
        d = 0; p = parent_of.get(j)
        while p is not None:
            if p in jset: d += 1
            p = parent_of.get(p)
        return d
    order = sorted(range(njoints), key=lambda k: depth(joints[k]))
    remap = {old: new for new, old in enumerate(order)}  # glTF joint idx -> WOM bone idx

    # axis conversion (Y-up -> Z-up) + scale, as 4x4
    C = np.array([[1, 0, 0, 0], [0, 0, -1, 0], [0, 1, 0, 0], [0, 0, 0, 1]], dtype=float) * a.scale
    C[3, 3] = 1.0
    Cinv = np.linalg.inv(C)

    bind_world = [get_world(j) for j in joints]      # per glTF joint
    pivots = [(C @ np.append(bw[:3, 3], 1.0))[:3] for bw in bind_world]

    # geometry: gather skinned primitives
    verts = []; inds = []; batches = []
    for ni, n in enumerate(g.get('nodes', [])):
        if 'mesh' not in n or 'skin' not in n:
            continue
        for pr in g['meshes'][n['mesh']]['primitives']:
            if pr.get('mode', 4) != 4:
                continue
            attrs = pr['attributes']
            mi = pr.get('material')
            if mi not in mat_order:
                mat_order.append(mi)
            slot = mat_order.index(mi)
            pos = access(g, b, attrs['POSITION'])
            norms = access(g, b, attrs['NORMAL']) if 'NORMAL' in attrs else [(0, 0, 1)] * len(pos)
            uvs = access(g, b, attrs['TEXCOORD_0']) if 'TEXCOORD_0' in attrs else [(0, 0)] * len(pos)
            if bake_palette:
                uvs = [(0, 0)] * len(pos)  # replaced with palette-block UV below
            jts = access(g, b, attrs['JOINTS_0']) if 'JOINTS_0' in attrs else [(0, 0, 0, 0)] * len(pos)
            wts = access(g, b, attrs['WEIGHTS_0']) if 'WEIGHTS_0' in attrs else [(1, 0, 0, 0)] * len(pos)
            base = len(verts)
            for p, no, uv, jt, wt in zip(pos, norms, uvs, jts, wts):
                q = (C @ np.array([p[0], p[1], p[2], 1.0]))[:3]
                nn = (C[:3, :3] @ np.array(no[:3]))
                ln = np.linalg.norm(nn) or 1.0
                nn = nn / ln
                tot = sum(wt) or 1.0
                w8 = [max(0, min(255, round(w / tot * 255))) for w in wt]
                # fix rounding so weights sum to 255
                diff = 255 - sum(w8)
                w8[0] = max(0, min(255, w8[0] + diff))
                bidx = [remap.get(int(j), 0) for j in jt]
                verts.append([q, nn, (uv[0], uv[1]), w8, bidx, slot])
            ii = [x[0] for x in access(g, b, pr['indices'])] if 'indices' in pr else list(range(len(pos)))
            start = len(inds)
            inds += [base + x for x in ii]
            batches.append((start, len(ii), pr.get('material', 0), 0, 0))
    if not verts:
        sys.exit("no skinned primitives found")

    mn = np.min([v[0] for v in verts], axis=0)
    mx = np.max([v[0] for v in verts], axis=0)
    radius = float(max(np.linalg.norm(v[0]) for v in verts))

    # animations: bake at FPS
    anims_out = []
    used_ids = set(); counter = [100]
    for anim in g.get('animations', []):
        # per-joint channel data
        chan = {}  # joint node -> {path: (times, values)}
        for ch in anim['channels']:
            tgt = ch['target']
            if tgt.get('node') is None or tgt['path'] not in ('translation', 'rotation', 'scale'):
                continue
            sampler = anim['samplers'][ch['sampler']]
            times = [t[0] for t in access(g, b, sampler['input'])]
            values = access(g, b, sampler['output'])
            if sampler.get('interpolation', 'LINEAR') == 'CUBICSPLINE':
                values = values[1::3]  # keep the value component only
            chan.setdefault(tgt['node'], {})[tgt['path']] = (times, values)
        dur = max((t[-1] for c in chan.values() for (t, _) in c.values() if t), default=0.0)
        if dur <= 0:
            continue
        nframes = max(2, int(round(dur * FPS)) + 1)
        aid = anim_id(anim.get('name', ''), used_ids, counter)
        used_ids.add(aid)

        # local matrix per joint per frame (animated channels override bind TRS)
        bone_keys = [[] for _ in range(njoints)]
        frame_worlds = [None] * len(g['nodes'])
        for fi in range(nframes):
            t = min(dur, fi / FPS)
            tms = int(round(t * 1000))
            # compute local matrices for animated nodes
            local = {}
            for nid, paths in chan.items():
                nd = g['nodes'][nid]
                tr = nd.get('translation', [0, 0, 0])
                ro = nd.get('rotation', [0, 0, 0, 1])
                sc = nd.get('scale', [1, 1, 1])
                if 'translation' in paths:
                    tr = sample_channel(*paths['translation'], t, 'LINEAR', False)
                if 'rotation' in paths:
                    ro = sample_channel(*paths['rotation'], t, 'LINEAR', True)
                if 'scale' in paths:
                    sc = sample_channel(*paths['scale'], t, 'LINEAR', False)
                local[nid] = trs_matrix(tr, ro, sc)
            wcache = {}
            def wmat(i):
                if i in wcache:
                    return wcache[i]
                m = local.get(i)
                if m is None:
                    m = node_matrix(g['nodes'][i])
                p = parent_of.get(i)
                wcache[i] = m if p is None else wmat(p) @ m
                return wcache[i]
            for k in range(njoints):
                j = joints[k]
                bw = bind_world[k]
                p = parent_of.get(j)
                # nearest ancestor that is also a joint (for parent bind)
                pj = p
                while pj is not None and pj not in jset:
                    pj = parent_of.get(pj)
                if pj is None:
                    Bp = np.eye(4)
                    Wp = np.eye(4)
                else:
                    ji = joints.index(pj)
                    Bp = bind_world[ji]
                    Wp = wmat(pj)
                # needed local (model space): N = (Wp * Bp^-1)^-1 * W * B^-1
                # = Bp * Wp^-1 * W * B^-1;  W = Wp * L  =>  N = Bp * L * B^-1... 
                W = wmat(j)
                N = Bp @ np.linalg.inv(Wp) @ W @ np.linalg.inv(bw)
                Nc = C @ N @ Cinv
                bone = remap[k]
                piv = pivots[k]
                Tp = np.eye(4); Tp[:3, 3] = piv
                Tpn = np.eye(4); Tpn[:3, 3] = -piv
                M = Tpn @ Nc @ Tp   # = T(kt)*R*S
                kt, kr, ks = mat_to_trs(M)
                bone_keys[bone].append((tms, tuple(kt), kr, tuple(ks)))
        anims_out.append((aid, int(round(dur * 1000)), 0.0, bone_keys))
        print(f"  anim '{anim.get('name','?')}' -> id {aid}, {nframes} frames, {dur:.2f}s")

    # --- bake material palette texture + per-vertex palette UVs ---
    ntex = 0
    tex_path_bytes = b''
    if bake_palette:
        nmat = max(1, len(mat_order))
        W, H = nmat * 8, 8
        rgba = bytearray(W * H * 4)
        for s, mi in enumerate(mat_order or [None]):
            r, gg, bb = mat_color(g, mi)
            for y in range(H):
                for x in range(s*8, s*8+8):
                    o = (y*W + x) * 4
                    rgba[o:o+4] = bytes((r, gg, bb, 255))
        write_png(a.tex_out, W, H, rgba)
        for v in verts:
            v[2] = ((v[5] * 8 + 4) / W, 0.5)
        ntex = 1
        tex_path_bytes = a.tex_gamepath.encode()
        print(f'  palette: {nmat} materials -> {a.tex_out} ({a.tex_gamepath})')

    # --- write WOM3 ---
    name = pathlib.Path(a.input).stem.encode()
    out = bytearray(struct.pack('<4sIII f 3f 3f H', b'WOM3', len(verts), len(inds), ntex,
                                radius, *mn, *mx, len(name)) + name)
    for p, n, uv, w8, bidx, _slot in verts:
        out += struct.pack('<3f3f2f4B4B', *p, *n, *uv, *w8, *bidx)
    out += struct.pack('<' + 'I' * len(inds), *inds)
    if ntex:
        out += struct.pack('<H', len(tex_path_bytes)) + tex_path_bytes
    # bones
    out += struct.pack('<I', njoints)
    for new in range(njoints):
        old = order[new]
        j = joints[old]
        pj = parent_of.get(j)
        while pj is not None and pj not in jset:
            pj = parent_of.get(pj)
        parent = -1 if pj is None else remap[joints.index(pj)]
        piv = pivots[old]
        out += struct.pack('<ih3fI', -1, parent, *piv, 0)
    # animations
    out += struct.pack('<I', len(anims_out))
    for aid, durms, mspeed, bone_keys in anims_out:
        out += struct.pack('<IIf', aid, durms, mspeed)
        for bone in range(njoints):
            keys = bone_keys[bone]
            out += struct.pack('<I', len(keys))
            for tms, kt, kr, ks in keys:
                out += struct.pack('<I3f4f3f', tms, *kt, *kr, *ks)
    # batches (when palette-baked there is a single texture: force tex index 0)
    out += struct.pack('<I', len(batches))
    for x in batches:
        if bake_palette:
            x = (x[0], x[1], 0, x[3], x[4])
        out += struct.pack('<IIIHH', *x)
    dest = pathlib.Path(a.output)
    dest = dest if dest.suffix == '.wom' else dest.with_suffix('.wom')
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(out)
    print(f'{dest}: WOM3 {len(verts)} verts, {len(inds)//3} tris, {njoints} bones, '
          f'{len(anims_out)} anims, radius {radius:.2f}')

if __name__ == '__main__':
    main()
