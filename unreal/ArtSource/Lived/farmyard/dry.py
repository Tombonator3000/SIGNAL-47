"""python3 dry.py: build every prop without Blender and print triangles and bounds (a check of the geometry code only)."""
import sys,types,math
from pathlib import Path
class V(tuple):
    def __new__(c,p):return tuple.__new__(c,[float(x) for x in p])
    def __add__(a,b):return V([x+y for x,y in zip(a,b)])
    def __sub__(a,b):return V([x-y for x,y in zip(a,b)])
    def __mul__(a,k):return V([x*k for x in a])
    def dot(a,b):return sum(x*y for x,y in zip(a,b))
    def cross(a,b):return V([a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]])
    @property
    def length(a):return math.sqrt(a.dot(a))
    def normalized(a):
        l=a.length;return V([x/l for x in a]) if l>1e-12 else V((0,0,0))
for n in('bpy','bmesh'):sys.modules[n]=types.ModuleType(n)
m=types.ModuleType('mathutils');m.Vector=V;sys.modules['mathutils']=m
H=Path(__file__).resolve().parent;sys.path[:0]=[str(H),str(H.parent)]
import geo
_tube=geo.Geo.tube
def tube(self,mat,path,r,sides=5):
    # the stand-in vector has no in-place normalize(): same frames, by value
    P=[V(p) for p in path];n=len(P);up=V((0,1,0));prev=None;rings=[]
    for i,p in enumerate(P):
        t=(P[min(i+1,n-1)]-P[max(i-1,0)]).normalized()
        if prev is None:
            side=t.cross(up)
            if side.length<.01:side=t.cross(V((1,0,0)))
        else:side=prev-t*prev.dot(t)
        side=side.normalized();prev=side;nor=side.cross(t).normalized()
        rings.append([self.vert(p+side*(math.cos(a)*r)+nor*(math.sin(a)*r)) for a in[j/sides*2*math.pi for j in range(sides)]])
    for a,b in zip(rings,rings[1:]):
        for i in range(sides):
            j=(i+1)%sides;self.face([a[i],b[i],b[j],a[j]],mat,True)
geo.Geo.tube=tube
import yard_props as Y
Y.G=geo.Geo
tot=0
for name,fn in Y.PROPS.items():
    g=fn();tris=sum(len(f[0])-2 for f in g.f);tot+=tris
    lo=[min(v[k] for v in g.v) for k in range(3)];hi=[max(v[k] for v in g.v) for k in range(3)]
    bad=[v for v in g.v if any(c!=c for c in v)];thin=0
    for f in g.f:
        P=[V(g.v[i]) for i in f[0]]
        for k in range(1,len(P)-1):
            if (P[k]-P[0]).cross(P[k+1]-P[0]).length<1e-9:thin+=1
    print(f'{name:14s} {tris:6d} tris  x {lo[0]:6.2f}..{hi[0]:5.2f}  up {lo[1]:5.2f}..{hi[1]:5.2f}  z {lo[2]:6.2f}..{hi[2]:5.2f}  mats {len({f[1] for f in g.f})}'+('  NaN!' if bad else '')+(f'  {thin} triangles of no area' if thin else ''))
    assert not any(f[1] is None for f in g.f),name
print('total',tot)
