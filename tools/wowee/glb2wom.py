#!/usr/bin/env python3
"""Convert glTF 2.0 GLB static meshes to WoWee WOM3 (open model format).
Supports indexed triangle primitives, node transforms, normals/UVs and material batches.
"""
import argparse, json, math, pathlib, struct, sys

def chunks(p):
 d=pathlib.Path(p).read_bytes(); magic,ver,n=struct.unpack_from('<III',d); assert magic==0x46546C67 and ver==2
 out={}; o=12
 while o<n:
  ln,typ=struct.unpack_from('<II',d,o); o+=8; out[typ]=d[o:o+ln]; o+=ln
 return json.loads(out[0x4E4F534A]),out.get(0x004E4942,b'')

def matmul(a,b): return [[sum(a[r][k]*b[k][c] for k in range(4)) for c in range(4)] for r in range(4)]
def node_matrix(n):
 if 'matrix' in n:
  x=n['matrix']; return [[x[c*4+r] for c in range(4)] for r in range(4)]
 t=n.get('translation',[0,0,0]); s=n.get('scale',[1,1,1]); x,y,z,w=n.get('rotation',[0,0,0,1])
 R=[[1-2*y*y-2*z*z,2*x*y-2*z*w,2*x*z+2*y*w,0],[2*x*y+2*z*w,1-2*x*x-2*z*z,2*y*z-2*x*w,0],[2*x*z-2*y*w,2*y*z+2*x*w,1-2*x*x-2*y*y,0],[0,0,0,1]]
 for r in range(3):
  for c in range(3): R[r][c]*=s[c]
 R[0][3],R[1][3],R[2][3]=t; return R
def transform(m,p,w=1): return [sum(m[r][c]*(p[c] if c<3 else w) for c in range(4)) for r in range(3)]
def access(g,b,i):
 a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; ct=a['componentType']; fm={5120:'b',5121:'B',5122:'h',5123:'H',5125:'I',5126:'f'}[ct]; nc={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]; sz=struct.calcsize('<'+fm); stride=v.get('byteStride',sz*nc); off=v.get('byteOffset',0)+a.get('byteOffset',0)
 return [struct.unpack_from('<'+fm*nc,b,off+j*stride) for j in range(a['count'])]
def main():
 ap=argparse.ArgumentParser(); ap.add_argument('input'); ap.add_argument('output'); a=ap.parse_args(); g,b=chunks(a.input)
 ident=[[1,0,0,0],[0,1,0,0],[0,0,1,0],[0,0,0,1]]; world={}
 def walk(i,parent):
  m=matmul(parent,node_matrix(g['nodes'][i])); world[i]=m
  for c in g['nodes'][i].get('children',[]): walk(c,m)
 roots=[]
 for sc in g.get('scenes',[]): roots += sc.get('nodes',[])
 if not roots: roots=list(range(len(g.get('nodes',[]))))
 for i in roots:
  if i not in world: walk(i,ident)
 verts=[]; inds=[]; batches=[]; mn=[1e30]*3; mx=[-1e30]*3
 for ni,n in enumerate(g.get('nodes',[])):
  if 'mesh' not in n: continue
  m=world.get(ni,ident)
  for pr in g['meshes'][n['mesh']]['primitives']:
   if pr.get('mode',4)!=4: continue
   pos=access(g,b,pr['attributes']['POSITION']); norms=access(g,b,pr['attributes']['NORMAL']) if 'NORMAL' in pr['attributes'] else [(0,0,1)]*len(pos); uvs=access(g,b,pr['attributes']['TEXCOORD_0']) if 'TEXCOORD_0' in pr['attributes'] else [(0,0)]*len(pos)
   base=len(verts)
   for p,no,uv in zip(pos,norms,uvs):
    q=transform(m,p); nn=transform(m,no,0); ll=math.sqrt(sum(x*x for x in nn)) or 1; nn=[x/ll for x in nn]
    for k in range(3): mn[k]=min(mn[k],q[k]); mx[k]=max(mx[k],q[k])
    verts.append((q,nn,uv))
   ii=[x[0] for x in access(g,b,pr['indices'])] if 'indices' in pr else list(range(len(pos)))
   start=len(inds); inds += [base+x for x in ii]; batches.append((start,len(ii),pr.get('material',0),0,0))
 # WoWee is Z-up; glTF is Y-up: (x,y,z)->(x,-z,y), scale to WoW units
 scale=30.0
 conv=[]; mn=[1e30]*3; mx=[-1e30]*3
 for p,n,uv in verts:
  p=(p[0]*scale,-p[2]*scale,p[1]*scale); n=(n[0],-n[2],n[1]); conv.append((p,n,uv))
  for k in range(3): mn[k]=min(mn[k],p[k]); mx[k]=max(mx[k],p[k])
 radius=max(math.sqrt(sum(x*x for x in p)) for p,_,_ in conv)
 name=pathlib.Path(a.input).stem.encode(); out=bytearray(struct.pack('<4sIII f 3f 3f H',b'WOM3',len(conv),len(inds),0,radius,*mn,*mx,len(name))+name)
 for p,n,uv in conv: out += struct.pack('<3f3f2f4B4B',*p,*n,*uv,255,0,0,0,0,0,0,0)
 out += struct.pack('<'+'I'*len(inds),*inds); out += struct.pack('<II',0,0) # bones, animations
 out += struct.pack('<I',len(batches))
 for x in batches: out += struct.pack('<IIIHH',*x)
 dest=pathlib.Path(a.output); dest=dest if dest.suffix=='.wom' else dest.with_suffix('.wom'); dest.parent.mkdir(parents=True,exist_ok=True); dest.write_bytes(out)
 print(f'{dest}: WOM3 {len(conv)} vertices, {len(inds)//3} triangles, {len(batches)} batches, radius {radius:.2f}')
if __name__=='__main__': main()
