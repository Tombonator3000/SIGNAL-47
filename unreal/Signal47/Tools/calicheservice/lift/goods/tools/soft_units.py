import sys, math, numpy as np
sys.path.insert(0,'/home/tom/scratch-bm/wt-lift/unreal/Signal47/Tools/calicheservice/lift/goods')
import goods_spec as G
from PIL import Image
O='/home/tom/scratch-bm/night-20261207/lift/goods/out/'
M=G.build_all(); L,_=G.pack()
tex=np.asarray(Image.open(O+'T_CalicheLift_Goods_BC.png').convert('RGB'),np.float32)/255
names=sys.argv[2].split(','); yawdeg=float(sys.argv[3]) if len(sys.argv)>3 else 0
W,H=1800,700
img=np.zeros((H,W,3),np.float32)+0.25; zb=np.full((H,W),1e9,np.float32)
cam=np.array([0.0,-1.0,0.55]); tgt=np.array([0.0,0.0,0.08])
f=(tgt-cam); f/=np.linalg.norm(f); r=np.cross(f,[0,0,1]); r/=np.linalg.norm(r); u=np.cross(r,f)
foc=float(sys.argv[4]) if len(sys.argv)>4 else 1500
def proj(p):
    d=p-cam; z=d@f; return np.array([W/2+foc*(d@r)/z, H/2-foc*(d@u)/z, z])
x=-(len(names)-1)*0.075
lightd=np.array([-0.4,-0.6,0.7]); lightd/=np.linalg.norm(lightd)
for n in names:
    fs=M[G.PREFIX+n]['lod0']; c,s=math.cos(math.radians(yawdeg)),math.sin(math.radians(yawdeg))
    for pts,key,uv in fs:
        P=[np.array([p[0]*c-p[1]*s+x,p[0]*s+p[1]*c,p[2]]) for p in pts]; T=[G.uv01(L,key,*q) for q in uv]
        for i in range(1,len(P)-1):
            tri=[P[0],P[i],P[i+1]]; tuv=np.array([T[0],T[i],T[i+1]])
            nrm=np.cross(tri[1]-tri[0],tri[2]-tri[0]); nl=np.linalg.norm(nrm)
            if nl<1e-12: continue
            nrm/=nl; back=(nrm@(tri[0]-cam))>0
            q=np.array([proj(p) for p in tri])
            x0,x1=int(max(0,q[:,0].min())),int(min(W-1,q[:,0].max())+1); y0,y1=int(max(0,q[:,1].min())),int(min(H-1,q[:,1].max())+1)
            if x1<=x0 or y1<=y0: continue
            xs,ys=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5)
            d=(q[1,1]-q[2,1])*(q[0,0]-q[2,0])+(q[2,0]-q[1,0])*(q[0,1]-q[2,1])
            if abs(d)<1e-9: continue
            a=((q[1,1]-q[2,1])*(xs-q[2,0])+(q[2,0]-q[1,0])*(ys-q[2,1]))/d; b=((q[2,1]-q[0,1])*(xs-q[2,0])+(q[0,0]-q[2,0])*(ys-q[2,1]))/d; g=1-a-b
            ins=(a>=0)&(b>=0)&(g>=0)
            z=a*q[0,2]+b*q[1,2]+g*q[2,2]
            ok=ins&(z<zb[y0:y1,x0:x1])
            if not ok.any(): continue
            uu=a*tuv[0,0]+b*tuv[1,0]+g*tuv[2,0]; vv=a*tuv[0,1]+b*tuv[1,1]+g*tuv[2,1]
            tx=np.clip((uu*4096).astype(int),0,4095); ty=np.clip(((1-vv)*4096).astype(int),0,4095)
            col=tex[ty,tx]*(0.55+0.45*max(0,nrm@lightd)) if not back else np.array([1,0,1.0])+0*tex[ty,tx]
            reg=img[y0:y1,x0:x1]; reg[ok]=col[ok]; zb[y0:y1,x0:x1][ok]=z[ok]
    x+=0.15
Image.fromarray((np.clip(img,0,1)*255).astype(np.uint8)).save(sys.argv[1])
