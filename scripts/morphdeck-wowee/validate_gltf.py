#!/usr/bin/env python3
from __future__ import annotations
import json, struct, sys
from pathlib import Path

def validate_glb(path: Path) -> dict:
    data = path.read_bytes()
    issues=[]
    if len(data) < 20: issues.append('file too small')
    magic, version, length = struct.unpack_from('<4sII', data, 0)
    if magic != b'glTF': issues.append(f'bad magic {magic!r}')
    if version != 2: issues.append(f'bad version {version}')
    if length != len(data): issues.append(f'length header {length} != actual {len(data)}')
    off=12; chunks=[]; gltf=None
    while off + 8 <= len(data):
        clen, ctype = struct.unpack_from('<I4s', data, off); off += 8
        chunk = data[off:off+clen]; off += clen
        chunks.append(ctype.decode('ascii', 'replace'))
        if ctype == b'JSON':
            gltf = json.loads(chunk.rstrip(b' \x00').decode())
    if gltf is None: issues.append('missing JSON chunk')
    else:
        if gltf.get('asset',{}).get('version') != '2.0': issues.append('asset.version is not 2.0')
        if not gltf.get('meshes'): issues.append('missing meshes')
        if not gltf.get('nodes'): issues.append('missing nodes')
    return {'ok': not issues, 'path': str(path), 'bytes': len(data), 'chunks': chunks, 'issues': issues, 'generator': (gltf or {}).get('asset',{}).get('generator')}

if __name__ == '__main__':
    results=[validate_glb(Path(p)) for p in sys.argv[1:]]
    print(json.dumps(results if len(results)>1 else results[0], indent=2))
    raise SystemExit(0 if all(r['ok'] for r in results) else 1)
