import sys, glob, os
import numpy as np
from PIL import Image, ImageFilter
SRC='/home/tom/SIGNAL-47/unreal/Signal47/Content/WebData/art'
OUT='/home/tom/scratch-bm/notebook-icons-20261123/new'
GRAPHITE=np.array([58,58,64],np.float32)
def blur(a,r):
    r=max(float(r),0.05); n=int(r*3)+1
    k=np.exp(-0.5*(np.arange(-n,n+1)/r)**2); k/=k.sum()
    a=a.astype(np.float32)
    p=np.pad(a,((0,0),(n,n)),mode='edge'); a=sum(k[i]*p[:,i:i+a.shape[1]] for i in range(2*n+1))
    p=np.pad(a,((n,n),(0,0)),mode='edge'); a=sum(k[i]*p[i:i+a.shape[0],:] for i in range(2*n+1))
    return a
def wobble(a, seed, amp, scale):
    # smooth random displacement field
    rng=np.random.default_rng(seed); h,w=a.shape
    dx=blur(rng.standard_normal((h,w)),scale)*amp*scale*1.6
    dy=blur(rng.standard_normal((h,w)),scale)*amp*scale*1.6
    yy,xx=np.mgrid[0:h,0:w].astype(np.float32)
    xs=np.clip((xx+dx).round().astype(int),0,w-1); ys=np.clip((yy+dy).round().astype(int),0,h-1)
    return a[ys,xs]
def pencil(path, seed):
    im=Image.open(path).convert('RGBA'); W,H=im.size
    S=2 # work at 2x then downsample for crisp thin lines
    im2=im.resize((W*S,H*S),Image.LANCZOS)
    a=np.asarray(im2,np.float32)/255.
    alpha=a[...,3]; lum=(0.3*a[...,0]+0.59*a[...,1]+0.11*a[...,2])
    # fill transparent with mid so silhouette edge is found via alpha
    m=(alpha>0.5).astype(np.float32)
    ls=blur(lum*m+0.5*(1-m),1.6*S/2)
    # edges: difference of gaussians + sobel
    dog=blur(lum*m,1.0*S/2)-blur(lum*m,3.2*S/2)
    gx=np.gradient(ls,axis=1); gy=np.gradient(ls,axis=0)
    mag=np.hypot(gx,gy)
    sil=np.abs(np.gradient(blur(m,1.2),axis=1))+np.abs(np.gradient(blur(m,1.2),axis=0))
    edge=np.clip(mag*14,0,1)*0.8+np.clip(-dog*9,0,1)*0.6+np.clip(sil*5,0,1)
    edge=np.clip(edge,0,1)**1.2
    edge=np.clip((edge-0.15)/0.6,0,1)
    # shade: darkness -> hatching layers
    dark=np.clip(1-blur(lum,2.0*S),0,1)
    dark=np.clip((dark-0.35)/0.55,0,1)*m
    h,w=lum.shape; yy,xx=np.mgrid[0:h,0:w].astype(np.float32)
    rng=np.random.default_rng(seed)
    def lines(ang,period,width):
        t=np.deg2rad(ang); u=xx*np.cos(t)+yy*np.sin(t)
        # slight per-line irregularity
        u=u+np.sin(yy*0.013*S+seed)*1.2*S+np.sin(xx*0.021*S)*0.8*S
        f=np.abs(((u/(period*S))%1.0)-0.5)*2   # 0 at line centre? -> 1 at centre
        return np.clip((1-f)*(period/width)-(period/width-1),0,1)
    h1=lines(45,3.2,1.1)
    h2=lines(-40,3.6,1.0)
    hatch=np.maximum(h1*(dark>0.25),h2*(dark>0.62))
    # grain so lines are broken like graphite on paper
    grain=blur(rng.random((h,w)),0.7*S/2); grain=(grain-grain.min())/(np.ptp(grain)+1e-6)
    hatch*=np.clip((grain-0.28)*3,0,1)
    soft=dark*0.16*np.clip((grain-0.1)*2,0,1)   # light smudge
    ink=np.clip(np.maximum(edge*(0.55+0.45*grain),0)+hatch*0.62+soft,0,1)
    ink=wobble(ink,seed,0.55,2.2*S)
    ink=blur(ink,0.55*S/2)
    # downsample
    ink=np.asarray(Image.fromarray((np.clip(ink,0,1)*255).astype(np.uint8)).resize((W,H),Image.LANCZOS),np.float32)/255.
    ink=np.clip(ink*1.15,0,1)
    out=np.zeros((H,W,4),np.float32); out[...,:3]=GRAPHITE
    out[...,3]=ink*0.92*255
    return Image.fromarray((out).astype(np.uint8),'RGBA')
if __name__=='__main__':
    files=sorted(glob.glob(SRC+'/field_notebook_*.png'))+[SRC+'/nb_flashlight.png']
    only=sys.argv[1:]
    for i,f in enumerate(files):
        b=os.path.basename(f)
        if only and not any(o in b for o in only): continue
        pencil(f,1000+i).save(OUT+'/pencil_'+b,optimize=True); print(b)
