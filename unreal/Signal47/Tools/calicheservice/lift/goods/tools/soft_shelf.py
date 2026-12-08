import sys, math, json, random, numpy as np
GD='/home/tom/scratch-bm/wt-lift/unreal/Signal47/Tools/calicheservice/lift/'
sys.path.insert(0,GD+'goods'); sys.path.insert(0,GD+'gondola')
import goods_spec as G, gondola_spec as GS
from PIL import Image
O='/home/tom/scratch-bm/night-20261207/lift/goods/out/'
M=G.build_all(); L,_=G.pack()
tex=np.asarray(Image.open(O+'T_CalicheLift_Goods_BC.png').convert('RGB'),np.float32)/255
C='/home/tom/scratch-bm/wt-lift/unreal/Signal47/Config/Props/caliche_lift/'
goods=json.load(open(C+'goods.json')); gondola=json.load(open(C+'gondola.json'))
UNIT={u['name']:u for u in goods['units']}
rng=random.Random(G.SEED)
W,H=1600,900
img=np.zeros((H,W,3),np.float32)+0.12; zb=np.full((H,W),1e9,np.float32)
tris=[]  # (P list of 3 np arrays, uv or None, color)
m0,m1,atlas,PL,PXM=GS.layout()
for name,pos,yaw in GS.run_instances('B'):
    for pts,key,uv in m0[name].faces:
        P=[np.array(GS.rot(p,yaw))+np.array(pos) for p in pts]
        for i in range(1,len(P)-1): tris.append(([P[0],P[i],P[i+1]],None))
run=gondola['runs']['B']; ox,FLO,oz=run['at_town']
B=lambda p: np.array([p[0]-ox,-(p[2]-oz),p[1]-FLO]); Bd=lambda v: np.array([v[0],-v[2],v[1]])
decks={d['id']:d for d in run['decks']}
def add(name,pos,yaw):
    c,s=math.cos(yaw),math.sin(yaw)
    for pts,key,uv in M[G.PREFIX+name]['lod0']:
        P=[np.array([p[0]*c-p[1]*s,p[0]*s+p[1]*c,p[2]])+pos for p in pts]; T=[G.uv01(L,key,*q) for q in uv]
        for i in range(1,len(P)-1): tris.append(([P[0],P[i],P[i+1]],np.array([T[0],T[i],T[i+1]])))
n=0
for did,row in goods['planogram_example']['gondola'].items():
    d=decks[did]; p0,al,ou=B(d['first_facing_front_left_town']),Bd(d['along']),Bd(d['out'])
    yaw0=math.atan2(ou[0],-ou[1]); kind='gondola_side_base' if d['kind']=='base' else 'gondola_side_shelf'
    for k,nme in enumerate(row):
        if not nme: continue
        u=UNIT[nme]; f=u['fit'][kind]; span,across,rows,stack=u['facings_wide'],u['fit']['across_per_span'],f['rows_deep'],u['stack_max']
        wdt,dep=u['footprint_m']
        have=0 if rng.random()<0.14 else rng.randint(1,rows); fronted=rng.random()<0.6
        for r in range(rows):
            if not (r<have if fronted else r>=rows-have): continue
            for a in range(across):
                for s in range(stack):
                    cx=(k+0.5*span)*d['facing_width']+(a-(across-1)/2)*(wdt+G.GAP_X)
                    pos=p0+al*cx-ou*(dep/2+r*f['pitch_depth']); pos=pos+np.array([0,0,s*u['height_m']])
                    add(nme,pos,yaw0+math.radians(rng.uniform(-3,3))); n+=1
print('units',n,'tris',len(tris))
cxs=B(decks['B-N1-L2']['first_facing_front_left_town'])+Bd(decks['B-N1-L2']['along'])*0.44
cam=np.array([cxs[0]-0.15,cxs[1]-1.30,1.6]); tgt=np.array([cxs[0],cxs[1]+0.1,0.82])
f=(tgt-cam); f/=np.linalg.norm(f); r=np.cross(f,[0,0,1]); r/=np.linalg.norm(r); up=np.cross(r,f); foc=1050
lightd=np.array([-0.3,-0.5,0.8]); lightd/=np.linalg.norm(lightd)
for tri,tuv in tris:
    nrm=np.cross(tri[1]-tri[0],tri[2]-tri[0]); nl=np.linalg.norm(nrm)
    if nl<1e-12: continue
    nrm/=nl
    if nrm@(tri[0]-cam)>0: continue
    q=[]
    for p in tri:
        d=p-cam; z=d@f
        if z<0.05: q=None; break
        q.append([W/2+foc*(d@r)/z,H/2-foc*(d@up)/z,z])
    if q is None: continue
    q=np.array(q)
    x0,x1=int(max(0,q[:,0].min())),int(min(W-1,q[:,0].max())+1); y0,y1=int(max(0,q[:,1].min())),int(min(H-1,q[:,1].max())+1)
    if x1<=x0 or y1<=y0: continue
    xs,ys=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5)
    dd=(q[1,1]-q[2,1])*(q[0,0]-q[2,0])+(q[2,0]-q[1,0])*(q[0,1]-q[2,1])
    if abs(dd)<1e-9: continue
    a=((q[1,1]-q[2,1])*(xs-q[2,0])+(q[2,0]-q[1,0])*(ys-q[2,1]))/dd; b=((q[2,1]-q[0,1])*(xs-q[2,0])+(q[0,0]-q[2,0])*(ys-q[2,1]))/dd; g=1-a-b
    z=a*q[0,2]+b*q[1,2]+g*q[2,2]; ok=(a>=0)&(b>=0)&(g>=0)&(z<zb[y0:y1,x0:x1])
    if not ok.any(): continue
    sh=0.5+0.5*max(0,nrm@lightd)
    if tuv is None: col=np.zeros(xs.shape+(3,),np.float32)+np.array([0.82,0.78,0.68])*sh
    else:
        uu=a*tuv[0,0]+b*tuv[1,0]+g*tuv[2,0]; vv=a*tuv[0,1]+b*tuv[1,1]+g*tuv[2,1]
        col=tex[np.clip(((1-vv)*4096).astype(int),0,4095),np.clip((uu*4096).astype(int),0,4095)]*sh
    img[y0:y1,x0:x1][ok]=col[ok]; zb[y0:y1,x0:x1][ok]=z[ok]
Image.fromarray((np.clip(img,0,1)*255).astype(np.uint8)).save(sys.argv[1])
