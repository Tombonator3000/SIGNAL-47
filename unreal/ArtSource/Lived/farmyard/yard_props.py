"""The working farm's own things for the Alderete place (FARM-AIR-20261106-13): original procedural props, no downloads.
Pure geometry over geo.Geo, in the game's three.js metres (x, up, z); every prop stands on the ground at its own origin.
build_farmyard.py turns them into meshes; `python3 build_farmyard.py --dry` counts them without Blender."""
import math,random
from yard_atlas import uv as AUV

WOOD,BOARD,TIN,STEEL,CONC,GLASS='M_Farm_Wood','M_Farm_Board','M_Farm_Tin','M_Farm_Steel','M_Farm_Concrete','M_Farm_Glass'
HAY,RED,GREEN,WHITE,YELLOW,BLUE,RUST,PRINT,BURLAP='M_Yard_Hay','M_Yard_PaintRed','M_Yard_PaintGreen','M_Yard_PaintWhite','M_Yard_PaintYellow','M_Yard_PaintBlue','M_Yard_Rust','M_Yard_Print','M_Yard_Burlap'
RUBBER,LEATHER,CLOTH,TWINE,WIRE,BLACK,SALT,MINERAL,GALV,TARP,BLANKET,ROPE,ENAMEL='M_Yard_Rubber','M_Yard_Leather','M_Yard_Cloth','M_Yard_Twine','M_Yard_Wire','M_Yard_Black','M_Yard_Salt','M_Yard_Mineral','M_Yard_Galv','M_Yard_Tarp','M_Yard_Blanket','M_Yard_Rope','M_Yard_Enamel'
G=None  # geo.Geo, set by the caller (the real one in Blender, a stand-in for --dry)
TAU=2*math.pi

_K=None
def new(seed=47):
    """geo.Geo with two things it lacks: a bevelled box whose every face looks outward (geo's own turns its top, bottom and some
    chamfers inward; the house was built with it, so it is left alone there), and a lathe seen from the inside."""
    global _K
    if _K is None:
        class K(G):
            def box(self,mat,at,size,yaw=0.,pitch=0.,roll=0.,bevel=0.):
                mark=len(self.f);G.box(self,mat,at,size,yaw,pitch,roll,bevel)
                if bevel<=0:return
                for k in range(mark,len(self.f)):
                    idx,m,sm,uv=self.f[k];P=[self.v[i] for i in idx];n=[0.,0.,0.]
                    for i in range(len(P)):
                        a,b=P[i],P[(i+1)%len(P)];n[0]+=(a[1]-b[1])*(a[2]+b[2]);n[1]+=(a[2]-b[2])*(a[0]+b[0]);n[2]+=(a[0]-b[0])*(a[1]+b[1])
                    c=[sum(q[j] for q in P)/len(P)-at[j] for j in range(3)]
                    if n[0]*c[0]+n[1]*c[1]+n[2]*c[2]<0:self.f[k]=(idx[::-1],m,sm,uv)
            def lathe(self,mat,at,prof,sides=16,axis='y',cap=False):
                """geo's lathe, with one point where the profile meets the axis: geo makes a ring of `sides` points there and quads
                with an edge of no length, which the import drops and then counts as missing triangles."""
                cx,cy,cz=at;rings=[]
                for r,h in prof:
                    ring=[]
                    for i in range(sides if r>1e-9 else 1):
                        a=i/sides*2*math.pi;ca,sa=math.cos(a)*r,math.sin(a)*r
                        ring.append(self.vert((cx+ca,cy+h,cz+sa) if axis=='y' else (cx+h,cy+ca,cz+sa) if axis=='x' else (cx+ca,cy+sa,cz+h)))
                    rings.append(ring)
                rev=(axis=='y')!=((prof[-1][1]-prof[0][1])<0)
                for a,b in zip(rings,rings[1:]):
                    if len(a)==1 and len(b)==1:continue
                    for i in range(sides):
                        j=(i+1)%sides
                        q=[a[i],a[j],b[j],b[i]] if len(a)>1 and len(b)>1 else [a[0],b[j],b[i]] if len(a)==1 else [a[i],a[j],b[0]]
                        self.face(q[::-1] if rev else q,mat,True)
                if cap:
                    top=rings[-1];bot=rings[0]
                    if len(top)>1:self.face(top[::-1] if rev else top,mat)
                    if len(bot)>1:self.face(bot if rev else bot[::-1],mat)
            def lathe_in(self,mat,at,prof,sides=16,axis='y'):
                mark=len(self.f);self.lathe(mat,at,prof,sides,axis)
                for k in range(mark,len(self.f)):
                    idx,m,sm,uv=self.f[k];self.f[k]=(idx[::-1],m,sm,uv)
        _K=K
    return _K(seed)
def bx(g,mat,x0,x1,y0,y1,z0,z1,bevel=0.,yaw=0.,pitch=0.,roll=0.):
    g.box(mat,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2),(abs(x1-x0),abs(y1-y0),abs(z1-z0)),yaw,pitch,roll,bevel)
def rod(g,mat,a,b,r,sides=6):g.tube(mat,[a,b],r,sides)
def ring(g,mat,c,r,rr,axis='y',sides=20,tsides=5,a0=0.,a1=TAU):
    pts=[]
    for i in range(sides+1):
        a=a0+(a1-a0)*i/sides;u,v=math.cos(a)*r,math.sin(a)*r
        pts.append((c[0]+u,c[1],c[2]+v) if axis=='y' else (c[0],c[1]+u,c[2]+v) if axis=='x' else (c[0]+u,c[1]+v,c[2]))
    g.tube(mat,pts,rr,tsides)
def merge(dst,src,at=(0,0,0),yaw=0.,scale=1.):
    """src into dst, turned by a three.js yaw (x toward (cos, -sin) in x, z) and set down at `at`."""
    c,s=math.cos(yaw),math.sin(yaw);base=len(dst.v)
    for x,y,z in src.v:dst.v.append((at[0]+(x*c+z*s)*scale,at[1]+y*scale,at[2]+(-x*s+z*c)*scale))
    for idx,mat,smooth,uv in src.f:dst.f.append((tuple(i+base for i in idx),mat,smooth,uv))
def tyre(g,at,ro,w,axis='y',ri=None,hub=None,sides=16):
    """A wheel or a loose tyre: `at` is the middle of one side wall, the axis runs on from there."""
    ri=ri or ro*.58
    g.lathe(RUBBER,at,[(ri,.012),(ro-.05,0),(ro,.045),(ro,w-.045),(ro-.05,w),(ri,w-.012)],sides,axis)
    g.lathe_in(RUBBER,at,[(ri,.012),(ri,w-.012)],sides,axis)
    if hub:g.lathe(hub,at,[(0,w*.42),(ri*.45,w*.38),(ri,w*.3),(ri,w*.7),(ri*.45,w*.62),(0,w*.58)],sides,axis)
def print_quad(g,cell,axis,fixed,c,w,h,flip=False,roll=0.):g.plane_on(PRINT,axis,fixed,c,w,h,roll,AUV(cell),flip)

# ---------------------------------------------------------------- hay
BALE=(.92,.36,.46)  # a two-string bale: long, high, wide
def hay_bale(g=None,at=(0,0,0),yaw=0.,r=None):
    b=new();L,H,W=BALE
    b.box(HAY,(0,H/2,0),(L,H,W),bevel=.035)
    for x in(-.2,.2):
        for y0,z0,y1,z1 in((.0,-W/2-.004,.0,W/2+.004),(H+.004,-W/2-.004,H+.004,W/2+.004),(.0,-W/2-.004,H+.004,-W/2-.004),(.0,W/2+.004,H+.004,W/2+.004)):
            rod(b,TWINE,(x,y0,z0),(x,y1,z1),.005,3)
    if g is None:return b
    merge(g,b,at,yaw);return g
def bale_stack(nx,nz,ny,seed,tarp=False,gaps=()):
    """A stack nx bales long (x), nz wide, ny high, every other layer laid crosswise; `gaps` are (ix,iz,iy) of a layer's own grid
    taken out, as a stack that is being fed from."""
    g=new(seed);r=random.Random(seed);L,H,W=BALE;SX,SZ=nx*(L+.01),nz*(W+.008)
    for iy in range(ny):
        cross=iy%2==1
        cx=max(1,round(SX/(W+.008))) if cross else nx;cz=max(1,round(SZ/(L+.01))) if cross else nz
        for iz in range(cz):
            for ix in range(cx):
                if (ix,iz,iy) in gaps:continue
                hay_bale(g,((ix+.5)*SX/cx-SX/2+r.uniform(-.015,.015),iy*(H-.004),(iz+.5)*SZ/cz-SZ/2+r.uniform(-.012,.012)),(math.pi/2 if cross else 0)+r.uniform(-.03,.03))
    if tarp:
        # a tarp over the top and down the sides, held with two tyres
        hx,hz,top=SX/2+.1,SZ/2+.08,ny*(H-.004)+.02
        g.quad([(-hx,top,-hz),(-hx,top,hz),(hx,top,hz),(hx,top,-hz)],TARP)
        for q in([(-hx,top,hz),(-hx,top-.9,hz+.1),(hx,top-.75,hz+.12),(hx,top,hz)],[(-hx,top,-hz),(hx,top,-hz),(hx,top-.4,-hz-.08),(-hx,top-.55,-hz-.07)],[(hx,top,-hz),(hx,top,hz),(hx+.08,top-.5,hz),(hx+.07,top-.35,-hz)]):
            g.quad(q,TARP);g.quad(q[::-1],TARP)
        for x in(-hx*.5,hx*.45):tyre(g,(x,top+.004,r.uniform(-.2,.2)),.33,.19)
    for i in range(5):  # what has fallen off it
        a=r.uniform(0,TAU)
        g.box(HAY,(math.cos(a)*(SX/2+r.uniform(.2,.6)),.03,math.sin(a)*(SZ/2+r.uniform(.2,.5))),(r.uniform(.3,.6),.06,r.uniform(.25,.5)),r.uniform(0,3),bevel=.025)
    return g
def round_bale(g=None,at=(0,0,0),yaw=0.):
    b=new();R_,L=.76,1.22
    b.lathe(HAY,(-L/2,R_-.03,0),[(0,0),(R_*.55,.0),(R_-.06,.02),(R_,.09),(R_,L-.09),(R_-.06,L-.02),(R_*.55,L),(0,L)],20,'x')
    for x in(-.4,-.13,.13,.4):ring(b,TWINE,(x,R_-.03,0),R_+.004,.005,'x',20,3)
    b.box(HAY,(0,.04,0),(L*.9,.08,R_*1.3),bevel=.03)  # it sags on the ground
    if g is None:return b
    merge(g,b,at,yaw);return g
def bale_feeder():
    g=new();R_=1.2
    for h,rr in((.08,.022),(.5,.02),(1.12,.022)):ring(g,RED,(0,h,0),R_,rr,'y',24,5)
    for i in range(16):
        a=i/16*TAU;c,s=math.cos(a),math.sin(a);a2=a+.16
        rod(g,RED,(c*R_,.5,s*R_),(math.cos(a2)*R_,1.12,math.sin(a2)*R_),.014,5)
    for i in range(8):
        a=i/8*TAU;c,s=math.cos(a),math.sin(a);rod(g,RED,(c*R_,.08,s*R_),(c*R_,.5,s*R_),.016,5)
    # sheet round the foot
    g.lathe(RUST,(0,.08,0),[(R_+.012,0),(R_+.012,.42)],24)
    g.lathe_in(RUST,(0,.08,0),[(R_-.004,0),(R_-.004,.42)],24)
    round_bale(g,(0,0,0),.4)
    g.lathe(HAY,(0,0,0),[(R_-.05,.0),(R_-.2,.1),(.6,.14)],18)
    return g

# ---------------------------------------------------------------- fences, pens
def pipe_panel(L=3.6,H=1.6):
    """A corral panel of drill-stem pipe, from its origin along +x. Posts in the ground at both ends."""
    g=new()
    for x in(0,L):g.cyl(RUST,(x,-.3,0),.036,H+.38,'y',8)
    for h in(.32,.62,.92,1.22,1.52):rod(g,RUST,(0,h,0),(L,h,0),.022,6)
    rod(g,RUST,(L/2,.32,0),(L/2,1.52,0),.016,5)
    return g
def pipe_gate(L=3.0,H=1.45):
    """A tube gate hinged at its origin, shut along +x, with its chain."""
    g=new()
    for x in(.05,L-.03):rod(g,GREEN,(x,.22,0),(x,H,0),.02,6)
    for h in(.22,.5,.78,1.06,H):rod(g,GREEN,(.05,h,0),(L-.03,h,0),.018,6)
    rod(g,GREEN,(.05,.22,0),(L-.03,H,0),.014,5);rod(g,GREEN,(L/2,.22,0),(L/2,H,0),.014,5)
    g.cyl(RUST,(0,-.3,0),.05,H+.6,'y',8)
    g.tube(WIRE,[(L-.03,1.0,0),(L+.02,.92,.02),(L-.03,.86,.03),(L-.1,.7,.03)],.009,4)
    return g
def cedar_post(g,x,z,h,r,lean,seed):
    rr=random.Random(seed);a=rr.uniform(0,TAU);dx,dz=math.cos(a)*lean,math.sin(a)*lean
    # crooked juniper: three short runs that do not line up
    pts=[(x,-.35,z),(x+dx*.2+rr.uniform(-.012,.012),h*.35,z+dz*.2),(x+dx*.6+rr.uniform(-.02,.02),h*.7,z+dz*.6),(x+dx,h,z+dz)]
    g.tube(WOOD,pts,r,6);g.cyl(WOOD,(x+dx,h-.005,z+dz),r*.9,.006,'y',6)
    return (x+dx,z+dz)
def barbed_span(L=3.6,seed=1,stays=True):
    """One post at the origin and four strands of barbed wire on to the next post, +x. Wire is modelled thicker than it is so it holds at a distance."""
    g=new(seed);r=random.Random(seed)
    cedar_post(g,0,0,1.38,.058,.05,seed)
    for k,h in enumerate((.42,.68,.94,1.2)):
        sag=r.uniform(.015,.045)
        pts=[(L*i/6,h-sag*math.sin(math.pi*i/6),0) for i in range(7)]
        g.tube(WIRE,pts,.0055,3)
        for i in range(1,12):  # the barbs
            x=L*i/12;y=h-sag*math.sin(math.pi*i/12);g.box(WIRE,(x,y,0),(.006,.032,.006),0,0,.8 if i%2 else -.8)
    if stays:
        for x in(L/3,2*L/3):rod(g,WOOD,(x,.34,.006),(x+r.uniform(-.03,.03),1.26,.006),.011,4)
    return g
def fence_post():
    g=new(5);cedar_post(g,0,0,1.38,.062,.04,5);return g
def loading_chute():
    """From its low end at the origin up +x to a 1.05 m deck: where the trailer backs up."""
    g=new();W=.82;L=3.6;TOP=1.05;DECK=.9
    n=12
    for i in range(n):
        x0,x1=L*i/n,L*(i+1)/n;y0,y1=TOP*i/n,TOP*(i+1)/n
        g.quad([(x0,y0,-W/2),(x0,y0,W/2),(x1,y1,W/2),(x1,y1,-W/2)],BOARD)
        g.quad([(x0,y0-.05,-W/2),(x1,y1-.05,-W/2),(x1,y1-.05,W/2),(x0,y0-.05,W/2)],BOARD)
        if i:g.box(WOOD,(x0,y0+.02,0),(.05,.035,W-.04),0,0,math.atan2(TOP,L))
    bx(g,BOARD,L,L+DECK,TOP-.05,TOP,-W/2,W/2)
    for s in(-1,1):
        z=s*(W/2+.06)
        for x in(0,.9,1.8,2.7,L,L+DECK):
            base=min(TOP,TOP*x/L);bx(g,WOOD,x-.06,x+.06,-.3,base+1.5,z-.06,z+.06,.01)
        for k in range(5):
            h=.16+k*.31
            g.box(BOARD,(L/2,TOP/2+h,z-s*.07),(math.hypot(L,TOP)+.1,.14,.035),0,0,math.atan2(TOP,L))
            bx(g,BOARD,L-.05,L+DECK+.05,TOP+h-.07,TOP+h+.07,z-s*.07-.018,z-s*.07+.018)
    # cross ties under the deck, a pipe across the top
    for x in(L,L+DECK):rod(g,RUST,(x,TOP+1.46,-W/2-.06),(x,TOP+1.46,W/2+.06),.024,6)
    for x in(1.8,2.7,L):bx(g,WOOD,x-.05,x+.05,TOP*min(1,x/L)-.2,TOP*min(1,x/L)-.08,-W/2-.06,W/2+.06)
    return g
def feed_bunk(L=3.0):
    g=new()
    for s in(-1,1):
        g.quad([(-L/2,.42,s*.06),(L/2,.42,s*.06),(L/2,.72,s*.36),(-L/2,.72,s*.36)][::s],STEEL)
        g.quad([(-L/2,.42,s*.06),(-L/2,.72,s*.36),(L/2,.72,s*.36),(L/2,.42,s*.06)][::s],GALV)
    g.quad([(-L/2,.42,-.06),(-L/2,.42,.06),(L/2,.42,.06),(L/2,.42,-.06)],GALV)
    g.quad([(-L/2,.42,-.06),(L/2,.42,-.06),(L/2,.42,.06),(-L/2,.42,.06)],STEEL)
    for x in(-L/2,L/2):
        q=[(x,.42,-.06),(x,.72,-.36),(x,.72,.36),(x,.42,.06)];g.quad(q,STEEL);g.quad(q[::-1],STEEL)
    for x in(-L/2+.25,0,L/2-.25):
        for s in(-1,1):rod(g,RUST,(x,.6,s*.24),(x,0,s*.42),.02,5)
        rod(g,RUST,(x,.22,-.36),(x,.22,.36),.016,5)
    g.box(HAY,(.2,.5,0),(L*.7,.1,.3),bevel=.04)
    return g
def salt_lick():
    g=new()
    tyre(g,(0,0,0),.36,.2)
    g.box(SALT,(0,.2,0),(.2,.24,.2),.3,bevel=.045)
    g.lathe(BLACK,(1.0,0,.2),[(.3,0),(.36,.22),(.33,.22),(.28,.03)],14);g.lathe(MINERAL,(1.0,.03,.2),[(.28,0),(.3,.09),(0,.07)],14)
    return g

# ---------------------------------------------------------------- machines
def stock_trailer():
    """A sixteen-foot bumper-pull stock trailer, its tongue toward +x and its gate at -x."""
    g=new();L,W,H,F=4.9,1.9,1.95,.55
    hx,hz=L/2,W/2
    bx(g,RED,-hx,hx,F,F+.06,-hz,hz)                     # floor
    bx(g,BOARD,-hx+.03,hx-.03,F+.06,F+.1,-hz+.03,hz-.03)
    for s in(-1,1):
        bx(g,RED,-hx,hx,F,F+.95,s*hz-.02,s*hz+.02)      # the solid lower sides
        for k in range(4):bx(g,RED,-hx,hx,F+1.08+k*.2,F+1.16+k*.2,s*hz-.015,s*hz+.015)  # slats
        for x in [-hx+i*(L/7) for i in range(8)]:bx(g,RED,x-.025,x+.025,F,F+H,s*hz-.03,s*hz+.03)
        bx(g,RUST,-.95,.95,F+.02,F+.3,s*hz+.02,s*hz+.3) # fender
        for x in(-.48,.48):
            tyre(g,(x,.36,s*hz+.05 if s>0 else s*hz-.05-.2),.36,.2,'z',.2,WHITE)
    bx(g,RED,hx-.02,hx+.02,F,F+H,-hz,hz)                 # front wall
    for z in(-hz,0,hz):bx(g,RED,-hx,hx,F+H-.04,F+H+.02,z-.03,z+.03)
    g.quad([(-hx,F+H+.02,-hz),(-hx,F+H+.02,hz),(hx,F+H+.02,hz),(hx,F+H+.02,-hz)],RED)   # the roof
    g.quad([(-hx,F+H+.01,-hz),(hx,F+H+.01,-hz),(hx,F+H+.01,hz),(-hx,F+H+.01,hz)],RUST)
    # the gate, half open
    gate=new();bx(gate,RED,0,.03,0,H-.1,0,-W+.06)
    for k in range(5):bx(gate,RUST,-.012,.042,.15+k*.36,.21+k*.36,0,-W+.06)
    merge(g,gate,(-hx-.02,F+.04,hz-.03),-1.0)
    rod(g,RUST,(-.48,.36,-hz),(-.48,.36,hz),.035,6);rod(g,RUST,(.48,.36,-hz),(.48,.36,hz),.035,6)
    # tongue, coupler and jack
    for s in(-1,1):rod(g,RUST,(hx,F,s*hz*.8),(hx+1.25,F,0),.04,5)
    bx(g,RUST,hx+1.2,hx+1.42,F-.05,F+.05,-.05,.05);g.cyl(RUST,(hx+1.0,.03,0),.03,F+.45,'y',8);bx(g,RUST,hx+.9,hx+1.1,0,.03,-.1,.1)
    print_quad(g,'plate','x',-hx-.03,(-.5,F+.25),.3,.15,True)
    return g
def tractor():
    """A utility tractor of the 1950s and 60s, nobody's make: nose toward +x. Red gone to rust, one flat front tyre's worth of lean."""
    g=new()
    RR,RW,FR_,FW=.72,.36,.36,.17
    for s in(-1,1):
        z=s*.78
        tyre(g,(-.75,RR,z-(0 if s>0 else RW)),RR,RW,'z',.42,RED,20)
        for i in range(20):  # the lugs
            a=i/20*TAU;c,sn=math.cos(a),math.sin(a)
            g.box(RUBBER,(-.75+c*(RR+.012),RR+sn*(RR+.012),z+(RW/2 if s>0 else -RW/2)),(.035,.11,RW*.8),0,0,a+.5*s)
        tyre(g,(1.25,FR_,s*.62-(0 if s>0 else FW)),FR_,FW,'z',.2,RED,14)
        # fenders: a quarter round over each rear wheel
        for i in range(6):
            a0,a1=math.pi*.15+i*math.pi*.14,math.pi*.15+(i+1)*math.pi*.14;r=RR+.09
            p0=(-.75+math.cos(a0)*r,RR+math.sin(a0)*r);p1=(-.75+math.cos(a1)*r,RR+math.sin(a1)*r)
            zi,zo=s*.52,s*.98
            q=[(p0[0],p0[1],zi),(p1[0],p1[1],zi),(p1[0],p1[1],zo),(p0[0],p0[1],zo)]
            g.quad(q[::s],RED);g.quad(q[::-s],RUST)
        bx(g,RED,-1.35,-.2,RR+.06,RR+.62,s*.5-.012,s*.5+.012)
    rod(g,RUST,(-.75,RR,-.8),(-.75,RR,.8),.06,8)                 # rear axle
    bx(g,RUST,-1.05,-.3,.5,1.02,-.24,.24,.03)                    # transmission and final drive
    bx(g,RUST,-.3,.75,.52,.98,-.17,.17,.02)                      # engine block
    bx(g,BLACK,-.2,.6,.36,.52,-.15,.15,.02)                      # pan
    bx(g,RED,-.28,1.38,.98,1.36,-.25,.25,.06)                    # hood
    bx(g,RED,-.62,-.28,.98,1.3,-.22,.22,.04)                     # tank and dash
    bx(g,BLACK,1.385,1.4,.62,1.3,-.2,.2)                         # the grille's dark
    for i in range(9):bx(g,RED,1.4,1.415,.64+i*.073,.68+i*.073,-.21,.21)
    bx(g,RED,1.2,1.42,.56,.98,-.24,.24,.03)
    rod(g,RUST,(1.25,FR_,-.6),(1.25,FR_,.6),.04,6);bx(g,RUST,1.15,1.35,FR_-.04,.6,-.07,.07)
    for s in(-1,1):g.lathe(GLASS,(1.36,1.06,s*.36),[(.085,0),(.07,.05),(0,.06)],10,'x');g.lathe(RED,(1.36,1.06,s*.36),[(.02,-.1),(.09,-.02),(.09,0)],10,'x');rod(g,RED,(1.3,1.06,s*.36),(1.2,1.0,s*.25),.012,4)
    g.cyl(RUST,(.45,1.36,.12),.028,.62,'y',8);g.lathe(RUST,(.45,1.36,.12),[(.06,0),(.06,.22)],8)   # the stack and its muffler
    g.cyl(BLACK,(.1,1.36,-.1),.07,.16,'y',10)                    # air cleaner
    # seat on its spring, wheel on its column
    rod(g,RUST,(-.95,1.0,0),(-1.2,1.22,0),.02,5);g.lathe(RED,(-1.2,1.22,0),[(0,0),(.2,.02),(.24,.1),(.2,.1),(0,.05)],12)
    bx(g,RED,-1.44,-1.4,1.26,1.5,-.2,.2,.01)
    rod(g,BLACK,(-.5,1.25,0),(-.86,1.52,0),.014,5);ring_tilt(g,(-.88,1.535,0),.19,.014)
    # drawbar and the two lift arms
    bx(g,RUST,-1.75,-1.0,.36,.4,-.035,.035)
    for s in(-1,1):rod(g,RUST,(-1.05,.5,s*.28),(-1.78,.46,s*.36),.02,5)
    rod(g,RUST,(-1.1,1.0,0),(-1.7,.86,0),.016,5)
    # oil under it
    g.quad([(-.5,.004,-.3),(-.5,.004,.3),(.5,.004,.3),(.5,.004,-.3)],BLACK)
    return g
def ring_tilt(g,c,r,rr):
    """The steering wheel: a ring tipped back toward the seat."""
    pts=[]
    for i in range(17):
        a=i/16*TAU;u,v=math.cos(a)*r,math.sin(a)*r
        pts.append((c[0]+u*.75,c[1]+u*.66,c[2]+v))
    g.tube(BLACK,pts,rr,5)
    for a in(0,TAU/3,2*TAU/3):
        u,v=math.cos(a)*r,math.sin(a)*r;rod(g,BLACK,c,(c[0]+u*.75,c[1]+u*.66,c[2]+v),.008,4)
def disc_harrow():
    """A tandem disc left where it was unhitched, its tongue toward +x."""
    g=new()
    for sx,ang in((.55,.3),(-.55,-.3)):
        for side in(-1,1):
            gang=new()
            for i in range(6):
                z=(i+.5)*.265
                gang.lathe(RUST,(0,.31,z),[(0,-.03),(.15,-.026),(.3,0),(.15,-.02),(0,-.024)],14,'z')
            rod(gang,RUST,(0,.3,0),(0,.3,1.6),.022,5)
            bx(gang,RUST,-.03,.03,.56,.62,0,1.6)
            for z in(.2,.8,1.4):rod(gang,RUST,(0,.3,z),(0,.58,z),.018,5)
            merge(g,gang,(sx,0,side*.08 if side>0 else -.08),ang*side+(0 if side>0 else math.pi))
    bx(g,RUST,-.9,.9,.6,.66,-.05,.05);bx(g,RUST,-.04,.04,.6,.66,-1.3,1.3)
    rod(g,RUST,(.9,.63,0),(2.4,.42,0),.035,6);bx(g,RUST,2.35,2.5,.38,.46,-.05,.05)
    g.cyl(RUST,(2.1,0,.0),.025,.46,'y',6)
    return g
def hay_rake():
    """A wheel rake: five tined wheels along a slanted beam, on two small tyres."""
    g=new()
    for i in range(5):
        x,z=-1.6+i*.8,-1.0+i*.5;w=new()
        ring(w,YELLOW,(0,0,0),.62,.014,'z',20,4);ring(w,YELLOW,(0,0,0),.16,.012,'z',10,4)
        for k in range(20):
            a=k/20*TAU;c,s=math.cos(a),math.sin(a)
            rod(w,RUST,(c*.16,s*.16,0),(c*.62,s*.62,0),.006,3)
            rod(w,RUST,(c*.62,s*.62,0),(math.cos(a+.22)*.74,math.sin(a+.22)*.74,.03),.006,3)
        merge(g,w,(x,.72,z),.5)
        rod(g,YELLOW,(x,.72,z),(x+.12,1.05,z+.2),.02,5)
    rod(g,YELLOW,(-1.5,1.05,-.8),(1.75,1.05,1.2),.04,6)
    for x,z in((-1.2,.5),(1.3,-.3)):
        tyre(g,(x,.3,z),.3,.14,'z',.16,YELLOW,12);rod(g,YELLOW,(x,.3,z+.07),(x,1.05,z+.07 if False else z+.07),.02,5)
    rod(g,YELLOW,(-1.2,1.05,.57),(1.3,1.05,-.23),.03,5)
    rod(g,YELLOW,(1.3,1.05,-.23),(3.0,.5,-.6),.035,6);g.cyl(RUST,(2.8,0,-.55),.022,.58,'y',6)
    return g

# ---------------------------------------------------------------- tanks
def fuel_tank():
    """An overhead farm fuel tank: three hundred gallons on an angle-iron stand, hose down the side. Its length along x."""
    g=new();R_,L,B=.48,1.7,1.75
    g.lathe(WHITE,(-L/2,B+R_,0),[(0,0),(R_*.7,.03),(R_,.1),(R_,L-.1),(R_*.7,L-.03),(0,L)],18,'x')
    for x in(-.6,.6):
        for s in(-1,1):
            rod(g,RUST,(x,B+.1,s*.3),(x+(.12 if x>0 else -.12),-.2,s*.62),.03,4)
        rod(g,RUST,(x,B+.08,-.34),(x,B+.08,.34),.03,4)
        rod(g,RUST,(x+(.08 if x>0 else -.08),.55,-.52),(x+(.02 if x>0 else -.02),1.45,.36),.016,4);rod(g,RUST,(x+(.08 if x>0 else -.08),.55,.52),(x+(.02 if x>0 else -.02),1.45,-.36),.016,4)
    for s in(-1,1):rod(g,RUST,(-.68,.6,s*.52),(.68,1.4,s*.38),.016,4);rod(g,RUST,(-.66,1.4,s*.38),(.7,.6,s*.52),.016,4)
    g.cyl(RUST,(.3,B+2*R_-.01,0),.05,.09,'y',8)                   # filler cap
    g.cyl(RUST,(L/2-.12,B-.12,0),.025,.14,'y',6)                  # valve
    g.tube(BLACK,[(L/2-.12,B-.12,0),(L/2-.1,B-.5,.05),(L/2-.02,.7,.12),(L/2-.1,.5,.2),(L/2-.22,.75,.24),(L/2-.3,1.25,.3),(L/2-.3,1.5,.36)],.018,6)
    bx(g,RUST,L/2-.34,L/2-.26,1.42,1.62,.33,.39);rod(g,RUST,(L/2-.3,1.6,.36),(L/2-.12,1.52,.36),.012,4)
    print_quad(g,'diesel','z',R_+.004,(0,B+R_),.75,.25)
    g.quad([(-.5,.004,-.5),(-.5,.004,.6),(.9,.004,.6),(.9,.004,-.5)],BLACK)   # what has dripped
    return g
def propane_tank():
    g=new();R_,L=.47,2.9
    g.lathe(WHITE,(-L/2,R_+.28,0),[(0,0),(R_*.5,.03),(R_*.87,.14),(R_,.34),(R_,L-.34),(R_*.87,L-.14),(R_*.5,L-.03),(0,L)],20,'x')
    for x in(-.85,.85):bx(g,CONC,x-.12,x+.12,-.1,.34,-.4,.4,.015)
    g.lathe(WHITE,(0,R_*2+.26,0),[(.2,0),(.2,.16),(.15,.2),(0,.21)],12)
    g.cyl(RUST,(.6,R_*2+.26,0),.03,.07,'y',6)
    print_quad(g,'farmuse','z',R_+.004,(.3,R_+.3),.62,.2)
    g.tube(RUST,[(.0,R_*2+.3,.12),(.0,R_*2+.3,.4),(.0,.05,.55),(.0,-.1,.55)],.012,4)   # the line to the house
    return g

# ---------------------------------------------------------------- round the house
def clothesline():
    """Two T posts 7 m apart along x, three lines, what was hung out and not taken in."""
    g=new(3);r=random.Random(3);S=3.5
    for s in(-1,1):
        g.cyl(GALV,(s*S,-.3,0),.03,2.3,'y',8);rod(g,GALV,(s*S,1.98,-.6),(s*S,1.98,.6),.024,6)
        for z in(-.6,.6):rod(g,GALV,(s*S,1.98,z),(s*S,1.55,0),.012,4)
    for z in(-.5,0,.5):
        g.tube(WIRE,[(-S+2*S*i/8,1.97-.07*math.sin(math.pi*i/8),z) for i in range(9)],.004,3)
    def hung(x0,x1,z,drop,mat,n=8):
        # cloth over the line, hanging in slow folds; both sides drawn
        for i in range(n):
            a0,a1=x0+(x1-x0)*i/n,x0+(x1-x0)*(i+1)/n
            def fold(x,k):return z+.035*math.sin(x*9+k)*k
            top=1.93
            q=[(a0,top,z),(a1,top,z),(a1,top-drop,fold(a1,1)),(a0,top-drop,fold(a0,1))]
            g.quad(q,mat);g.quad(q[::-1],mat)
        for x in(x0+.04,x1-.04):g.box(WOOD,(x,top+.02,z),(.012,.07,.02))
    hung(-2.6,-.6,-.5,1.35,CLOTH);hung(.2,1.1,-.5,.8,BLANKET,4);hung(-1.4,-.7,.5,.75,CLOTH,4);hung(1.6,2.3,0,.7,CLOTH,4)
    # the basket left under it
    g.lathe(ROPE,(-1.9,0,.5),[(.2,0),(.27,.26),(.25,.26),(.19,.02)],12)
    return g
def dog_house():
    g=new()
    W,D,H=.8,1.05,.6
    for z in(-D/2,D/2):
        if z<0:bx(g,BOARD,-W/2,W/2,.06,H,z-.012,z+.012)
        else:
            bx(g,BOARD,-W/2,-.19,.06,H,z-.012,z+.012);bx(g,BOARD,.19,W/2,.06,H,z-.012,z+.012);bx(g,BOARD,-.19,.19,.5,H,z-.012,z+.012)
            g.quad([(-.19,.06,z-.02),(.19,.06,z-.02),(.19,.5,z-.02),(-.19,.5,z-.02)],BLACK)
        g.quad([(-W/2,H,z),(W/2,H,z),(0,H+.3,z)][::(1 if z>0 else -1)],BOARD)
    for x in(-W/2,W/2):bx(g,BOARD,x-.012,x+.012,.06,H,-D/2,D/2)
    bx(g,WOOD,-W/2,W/2,0,.06,-D/2,D/2)
    for s in(-1,1):
        q=[(0,H+.33,-D/2-.08),(0,H+.33,D/2+.1),(s*(W/2+.1),H-.04,D/2+.1),(s*(W/2+.1),H-.04,-D/2-.08)]
        g.quad(q[::-s],TIN);g.quad(q[::s],TIN)
    # the stake, the chain run out, the bowl
    g.cyl(RUST,(.9,-.1,.9),.015,.4,'y',5)
    g.tube(WIRE,[(.9,.25,.9),(.95,.02,1.1),(1.3,.012,1.5),(1.2,.012,2.1),(.7,.012,2.4)],.012,4)
    g.lathe(GALV,(-.75,0,.9),[(.11,0),(.15,.07),(.13,.07),(.1,.015),(0,.015)],12)
    return g
def chicken_coop():
    """The coop at the origin, its wired run on along +x."""
    g=new()
    bx(g,BOARD,-.9,.9,.5,1.5,-.7,.7,.0)
    for x in(-.85,.85):
        for z in(-.65,.65):bx(g,WOOD,x-.04,x+.04,-.2,.5,z-.04,z+.04)
    q=[(-1.05,1.78,-.85),(-1.05,1.78,.85),(1.05,1.45,.85),(1.05,1.45,-.85)];g.quad(q,TIN);g.quad(q[::-1],TIN)
    for z in(-.7,.7):g.quad([(-.9,1.5,z),(.9,1.5,z),(-.9,1.75,z)][::(1 if z>0 else -1)],BOARD)
    g.quad([(.905,.55,-.16),(.905,.55,.16),(.905,.9,.16),(.905,.9,-.16)],BLACK)          # the pop hole
    g.box(BOARD,(1.35,.27,0),(1.0,.025,.28),0,0,-.5)                                    # the ramp
    for k in range(4):g.box(WOOD,(1.05+k*.2,.42-k*.1,0),(.02,.02,.28),0,0,-.5)
    bx(g,BOARD,-.6,.6,.75,1.15,-1.0,-.7);q=[(-.62,1.2,-1.03),(-.62,1.22,-.68),(.62,1.22,-.68),(.62,1.2,-1.03)];g.quad(q,TIN);g.quad(q[::-1],TIN)   # nest boxes
    # the run: a frame of two by twos and wire
    X0,X1,Z=.9,4.2,.75
    for x in(X0,(X0+X1)/2,X1):
        for z in(-Z,Z):bx(g,WOOD,x-.025,x+.025,-.2,1.3,z-.025,z+.025)
    for z in(-Z,Z):
        for h in(.04,1.3):bx(g,WOOD,X0,X1,h-.02,h+.02,z-.02,z+.02)
        for k in range(1,9):rod(g,WIRE,(X0,k*.14,z),(X1,k*.14,z),.0035,3)
        for k in range(1,22):rod(g,WIRE,(X0+k*.15,.04,z),(X0+k*.15,1.3,z),.0035,3)
    for h in(.04,1.3):bx(g,WOOD,X1-.02,X1+.02,h-.02,h+.02,-Z,Z)
    for k in range(1,9):rod(g,WIRE,(X1,k*.14,-Z),(X1,k*.14,Z),.0035,3)
    for k in range(1,10):rod(g,WIRE,(X1,.04,-Z+k*.15),(X1,1.3,-Z+k*.15),.0035,3)
    for k in range(1,22,2):rod(g,WIRE,(X0+k*.15,1.3,-Z),(X0+k*.15,1.3,Z),.0035,3)
    g.lathe(GALV,(2.4,0,.2),[(.16,0),(.16,.05),(.07,.08),(.09,.3),(0,.34)],10)          # the waterer
    return g
def scrap_pile():
    g=new(9);r=random.Random(9)
    tyre(g,(-.9,0,.2),.36,.2);tyre(g,(-.8,.2,.3),.36,.2);tyre(g,(-1.5,.34,-.3),.4,.22,'x');tyre(g,(.2,0,-.9),.52,.3)
    d=new();d.lathe(RUST,(0,0,0),[(0,0),(.29,0),(.29,.3),(.3,.31),(.29,.32),(.29,.58),(.3,.59),(.29,.6),(.29,.88),(0,.88)],14,'x');merge(g,d,(.1,.29,.5),.4)
    # a bedstead's spring frame, leaning
    f=new()
    for z in(0,1.9):rod(f,RUST,(0,0,z),(1.35,0,z),.014,4)
    for x in(0,1.35):rod(f,RUST,(x,0,0),(x,0,1.9),.014,4)
    for k in range(1,9):rod(f,RUST,(k*.15,0,0),(k*.15,0,1.9),.005,3)
    for k in range(1,12):rod(f,RUST,(0,0,k*.158),(1.35,0,k*.158),.005,3)
    for i,(x,y,z) in enumerate(f.v):f.v[i]=(x,y+z*.55,z*.83)
    merge(g,f,(1.1,.02,-1.0),.25)
    for i in range(7):  # steel T posts in a heap
        a=r.uniform(-.12,.12);rod(g,RUST,(-1.2+i*.05,.04+i%3*.035,1.0+i*.04),(.8+i*.05,.05+i%3*.035,1.1+a+i*.04),.016,4)
    for i in range(4):ring(g,WIRE,(1.3,.03+i*.025,.6),.3+i*.01,.012,'y',14,4)   # a roll of wire
    for i in range(3):  # roofing tin
        q=[(-.2,.03+i*.03,-2.0),(-.2,.05+i*.03,-1.1),(1.9,.1+i*.05,-1.0+i*.1),(1.9,.07+i*.05,-1.9+i*.1)];g.quad(q[::-1],TIN);g.quad(q,TIN)
    bx(g,RUST,-.3,.35,0,.42,-.2,.25,.04);g.cyl(RUST,(.0,.42,.02),.1,.08,'y',8)   # an engine block
    return g
def wheelbarrow():
    g=new()
    q=[(-.38,.3,-.26),(.3,.3,-.2),(.3,.3,.2),(-.38,.3,.26)];t=[(-.52,.6,-.34),(.46,.56,-.3),(.46,.56,.3),(-.52,.6,.34)]
    g.quad(q[::-1],RUST);g.quad(q,RUST)
    for i in range(4):
        j=(i+1)%4;s=[q[i],q[j],t[j],t[i]];g.quad(s,RUST);g.quad(s[::-1],RUST)
    tyre(g,(.62,.2,-.04),.2,.08,'z',.08,RUST,12)
    for s in(-1,1):
        rod(g,WOOD,(.62,.2,s*.07),(-1.1,.56,s*.3),.02,5);rod(g,RUST,(-.25,.3,s*.24),(-.3,0,s*.26),.014,4)
    return g
def burn_barrel():
    g=new(2)
    g.lathe(RUST,(0,0,0),[(.29,0),(.29,.3),(.3,.31),(.29,.32),(.29,.58),(.3,.59),(.29,.6),(.29,.88)],14)
    g.lathe_in(BLACK,(0,0,0),[(0,.5),(.285,.5),(.285,.88)],14)
    for a in(.3,1.4,2.6,3.9,5.1):bx(g,BLACK,math.cos(a)*.292-.015,math.cos(a)*.292+.015,.12,.19,math.sin(a)*.292-.015,math.sin(a)*.292+.015)
    g.lathe(BLACK,(0,0,0),[(.7,.004),(.2,.006),(0,.006)],12)   # the scorched ground
    return g
def woodpile(n=7,rows=4,L=.42,seed=4):
    g=new(seed);r=random.Random(seed)
    for row in range(rows):
        for i in range(n-(row%2)):
            rr=r.uniform(.055,.085);x=(i-(n-1)/2)*.165+(.08 if row%2 else 0)
            g.lathe(WOOD,(x,.085+row*.145,-L/2+r.uniform(-.02,.02)),[(0,0),(rr,0),(rr,L),(0,L)],6,'z')
    # the block and the axe
    g.lathe(WOOD,(1.1,0,.3),[(0,0),(.2,0),(.19,.42),(0,.42)],9)
    rod(g,WOOD,(1.1,.44,.3),(1.42,.86,.36),.016,5);g.box(STEEL,(1.12,.46,.3),(.16,.09,.03),.2,0,.9,.004)
    return g
def hydrant():
    """A frost-free yard hydrant with its bucket."""
    g=new()
    g.cyl(GALV,(0,-.2,0),.02,1.1,'y',6);bx(g,RED,-.04,.04,.86,.98,-.035,.035,.008);rod(g,RED,(0,.98,0),(-.2,1.08,0),.012,4)
    rod(g,GALV,(.03,.9,0),(.12,.84,0),.014,5)
    g.lathe(GALV,(.2,0,.05),[(.11,0),(.14,.26)],12);g.lathe_in(GALV,(.2,0,.05),[(0,.01),(.105,.01),(.135,.26)],12)
    ring(g,WIRE,(.2,.27,.05),.14,.005,'z',10,3,0,math.pi)
    return g
def headgate():
    """A small concrete check with its slide gate, where the ditch water is turned onto the field."""
    g=new()
    for s in(-1,1):
        bx(g,CONC,-.12,.12,-.4,.75,s*.5,s*1.3,.02);bx(g,CONC,.12,1.0,-.4,.5,s*.5-.08*s,s*.5+.08*s,.02)
    bx(g,CONC,-.12,1.0,-.45,-.3,-.58,.58)
    for s in(-1,1):bx(g,RUST,-.03,.03,-.3,1.55,s*.5-.04,s*.5+.04)
    bx(g,RUST,-.03,.03,1.47,1.55,-.5,.5);bx(g,RUST,-.015,.015,-.3,.42,-.48,.48)
    g.cyl(RUST,(0,.42,0),.016,1.3,'y',6);ring(g,RUST,(0,1.72,0),.17,.014,'y',14,4)
    for a in(0,math.pi/2):rod(g,RUST,(math.cos(a)*.17,1.72,math.sin(a)*.17),(-math.cos(a)*.17,1.72,-math.sin(a)*.17),.008,3)
    return g
def gated_pipe(L=9.0):
    """One joint of aluminium gated pipe along +x, with its little slide gates."""
    g=new()
    g.lathe(GALV,(0,.12,0),[(.1,0),(.1,L-.25),(.115,L-.24),(.115,L)],12,'x');g.lathe_in(GALV,(0,.12,0),[(.095,0),(.095,L)],8,'x')
    for i in range(11):bx(g,BLACK,.5+i*.76,.6+i*.76,.1,.15,.094,.106)
    return g

# ---------------------------------------------------------------- small things used inside
def boots(g,at,yaw=0.,fallen=False):
    b=new()
    for s,lean in((-1,.0),(1,1.35 if fallen else .12)):
        one=new()
        one.box(LEATHER,(0,.045,.03),(.095,.09,.29),bevel=.03);one.box(BLACK,(0,.012,-.075),(.09,.03,.07),bevel=.008)
        one.lathe(LEATHER,(0,.07,-.07),[(.05,0),(.055,.2),(.062,.3)],8);one.lathe_in(BLACK,(0,.07,-.07),[(.05,.05),(.058,.3)],8)
        for i,(x,y,z) in enumerate(one.v):
            if lean:
                c,sn=math.cos(lean),math.sin(lean);x,y=x*c+y*sn,-x*sn+y*c
                if fallen:y+=.05
            one.v[i]=(x,y,z)
        merge(b,one,(s*.075+(.16 if fallen and s>0 else 0),0,0),s*-.12)
    merge(g,b,at,yaw)
def cap(g,at,cell,mat,axis_out=(1,0)):
    """A feed-store cap hung on a hook: `at` is the hook, the crown stands out from the wall along x (+1 or -1)."""
    sx=axis_out[0]
    g.lathe(mat,(at[0],at[1]-.06,at[2]),[(.098,0),(.094,.05*sx),(.066,.092*sx),(0,.108*sx)],12,'x')
    g.box(mat,(at[0]+sx*.03,at[1]-.2,at[2]),(.018,.16,.17),0,0,.12*sx,bevel=.006)
    print_quad(g,cell,'x',at[0]+sx*.112,(at[2],at[1]-.045),.09,.055,sx<0)
def sack(g,at,yaw=0.,flat=True,label=True):
    s=new()
    s.box(BURLAP,(0,.085,0),(.42,.17,.7),bevel=.06)
    if label:print_quad(s,'sack','y',.172,(0,0),.3,.4)
    merge(g,s,at,yaw)
def saddle(g,at,yaw=0.):
    """A stock saddle on a sawhorse rack."""
    s=new()
    for z in(-.32,.32):
        for sx in(-1,1):rod(s,WOOD,(sx*.34,0,z),(sx*.04,.95,z),.028,4)
    bx(s,WOOD,-.07,.07,.9,.99,-.45,.45,.02)
    s.box(LEATHER,(0,1.07,0),(.36,.12,.56),bevel=.05)                       # seat
    for sx in(-1,1):
        s.box(LEATHER,(sx*.2,.92,.0),(.03,.36,.62),0,0,sx*-.32,bevel=.012)   # skirts
        s.box(LEATHER,(sx*.25,.72,.06),(.025,.42,.2),0,0,sx*-.18,bevel=.01)  # fenders
        ring(s,WOOD,(sx*.29,.47,.06),.065,.012,'x',10,4)                     # stirrups
    s.box(LEATHER,(0,1.2,-.26),(.32,.16,.06),0,.35,0,bevel=.03)             # cantle
    s.box(LEATHER,(0,1.17,.2),(.24,.12,.12),bevel=.04);s.lathe(LEATHER,(0,1.2,.22),[(.025,0),(.02,.09),(.045,.11),(.04,.13),(0,.135)],8)   # swell and horn
    s.box(BLANKET,(0,1.0,0),(.46,.02,.66),bevel=.008)                       # the blanket under it
    ring(s,ROPE,(-.24,.98,.28),.17,.012,'x',14,4)                           # a rope on the horn side
    merge(g,s,at,yaw)
def hand_tool(g,kind,foot,top):
    """A long-handled tool leaning from `foot` on the ground to `top` against something."""
    rod(g,WOOD,foot,top,.016,5)
    fx,fy,fz=foot
    if kind=='fork':
        for k in(-1.5,-.5,.5,1.5):rod(g,STEEL,(fx+k*.045,fy+.3,fz),(fx+k*.05,fy-.0,fz+.03),.005,3)
        rod(g,STEEL,(fx-.07,fy+.3,fz),(fx+.07,fy+.3,fz),.006,3)
    elif kind=='shovel':g.box(STEEL,(fx,fy+.15,fz+.01),(.2,.28,.012),bevel=.004)
    else:g.box(STEEL,(fx,fy+.03,fz),(.36,.06,.01))
def rifle(g,at,length=.98,shotgun=False):
    """Lying along z in a rack: `at` is the butt's end."""
    x,y,z=at
    g.box(WOOD,(x,y-.01,z+.16),(.035,.11,.32),0,-.07,0,bevel=.012)
    g.box(STEEL if not shotgun else BLACK,(x,y+.01,z+.41),(.032,.075,.2),bevel=.006)
    g.box(WOOD,(x,y-.012,z+.62),(.034,.04,.24),bevel=.01)
    rod(g,BLACK,(x,y+.028,z+.5),(x,y+.028,z+length),.0095,6)
    if not shotgun:rod(g,BLACK,(x,y+.004,z+.5),(x,y+.004,z+length-.12),.008,5);ring(g,STEEL,(x,y-.06,z+.4),.035,.005,'x',8,3)
def frame(g,cell,axis,fixed,c,w,h,flip=False):
    """A picture in a dark wooden frame on a wall."""
    d=-.012 if flip else .012
    if axis=='z':g.box(WOOD,(c[0],c[1],fixed+d/2),(w+.05,h+.05,.014),bevel=.004)
    else:g.box(WOOD,(fixed+d/2,c[1],c[0]),(.014,h+.05,w+.05),bevel=.004)
    print_quad(g,cell,axis,fixed+d*1.25,c,w,h,flip)

# ---------------------------------------------------------------- the three dressed interiors
def house_dressing():
    """In the house's own frame (build_house.py's plan: px 0..12, py 0..9, the veranda on to py 11), laid over SM_Lived_FarmHouse.
    Everything hangs on a wall or stands on furniture that is already there: no new footprints, the hall and every door's swing stay clear."""
    g=new(86)
    def p(px,up,py):return (px-6.,up,py-4.5)
    def hb(mat,x0,x1,u0,u1,y0,y1,bevel=0.):bx(g,mat,x0-6.,x1-6.,u0,u1,y0-4.5,y1-4.5,bevel)
    # the hall's hook board (px 5.25..5.29, py 3.4..4.3, 1.6 up): two caps and a rope
    cap(g,p(5.295,1.6,3.6),'cap_red',RED);cap(g,p(5.295,1.6,4.1),'cap_green',GREEN)
    ring(g,ROPE,p(5.31,1.44,3.85),.16,.012,'x',14,4);ring(g,ROPE,p(5.33,1.43,3.86),.15,.012,'x',14,4)
    # boots inside the front door against the wall; another pair kicked off on the veranda, a bucket, a bench with a blanket, a broom
    boots(g,p(5.45,0,8.3),1.57);boots(g,p(4.9,-.04,9.35),.2,True)
    g.lathe(GALV,p(4.45,-.04,9.3),[(.11,0),(.14,.26)],12);g.lathe_in(GALV,p(4.45,-.04,9.3),[(0,.01),(.105,.01),(.135,.26)],12)
    hb(WOOD,7.4,9.0,.4,.44,9.1,9.44,.008)
    for x in(7.46,8.94):
        for y in(9.14,9.4):hb(WOOD,x-.025,x+.025,-.04,.4,y-.025,y+.025)
    hb(BLANKET,7.5,7.95,.44,.52,9.14,9.4,.02)
    rod(g,WOOD,p(3.6,-.04,9.3),p(3.55,1.35,9.04),.014,5);g.box(HAY,p(3.6,.08,9.31),(.3,.22,.05),bevel=.02)
    # kindling and split wood by the door, on the veranda
    for i in range(9):
        rr=.05+.01*(i%3);g.lathe(WOOD,p(2.2+(i%5)*.15+(.07 if i>4 else 0),.02+(.13 if i>4 else 0),9.06),[(0,0),(rr,0),(rr,.4),(0,.4)],6,'z')
    # --- kitchen: the calendar on the wall to the hall, the base station on the counter, the table as it was left
    print_quad(g,'calendar','x',5.1-6.-.004,(7.6-4.5,1.52),.3,.48,True)
    hb(BLACK,2.55,2.93,.9,1.03,4.62,4.9,.008);hb(GALV,2.57,2.91,.915,1.015,4.9,4.905)                      # the CB base: black case, bright face
    for i,x in enumerate((2.62,2.69,2.76)):g.cyl(BLACK,p(x,.94,4.905),.014,.02,'z',8)
    hb(ENAMEL,2.8,2.89,.95,1.0,4.905,4.908)                                                                # its meter
    g.lathe(BLACK,p(2.3,.9,4.95),[(.05,0),(.04,.015),(.012,.03),(.012,.2)],10);g.box(GALV,p(2.3,1.14,4.97),(.05,.075,.045),bevel=.012)   # desk microphone
    g.tube(BLACK,[p(2.3,.92,4.9),p(2.4,.905,4.78),(2.56-6.,.95,4.7-4.5)],.004,4)
    g.tube(BLACK,[p(2.9,1.0,4.6),p(3.05,1.0,4.585),p(3.05,2.58,4.585)],.006,4)                             # coax up the wall to the roof
    g.plane_on(PRINT,'y',.9+.004,(2.0-6.,4.82-4.5),.16,.125,.2,AUV('photo_boy'))                            # a snapshot left on the counter
    g.lathe(GALV,p(2.25,.76,7.02),[(.07,0),(.075,.02),(.06,.2),(.03,.23),(0,.25)],12);g.tube(BLACK,[p(2.33,.8,7.02),p(2.39,.86,7.02),p(2.37,.95,7.02),p(2.31,.97,7.02)],.007,4)   # the percolator
    g.lathe(ENAMEL,p(1.72,.76,7.42),[(0,0),(.04,0),(.044,.09),(.038,.09),(0,.012)],10)
    g.plane_on(PRINT,'y',.762,(2.02-6.,7.45-4.5),.3,.46,-.3,AUV('paper'))
    g.lathe(BLACK,p(.5,.932,7.82),[(0,0),(.11,0),(.13,.04),(.12,.04),(0,.01)],12);rod(g,BLACK,p(.6,.96,7.76),p(.82,.975,7.62),.01,4)   # the skillet left on the stove
    hb(ENAMEL,3.8,4.2,1.62,1.82,4.66,4.92,.02);hb(BLACK,3.84,4.0,1.66,1.78,4.92,4.925)                     # a radio on the fridge
    # the refrigerator's door: what a child drew; the counter under the cupboards: bread box and canisters; dishes left to dry by the sink
    print_quad(g,'drawing','z',5.25-4.5+.006,(3.95-6.,1.3),.2,.16,False,.06)
    hb(ENAMEL,1.0,1.42,.9,1.1,4.62,4.9,.03)
    for i,x in enumerate((1.62,1.8,1.96)):g.lathe(ENAMEL,p(x,.9,4.76),[(0,0),(.07-.008*i,0),(.07-.008*i,.2-.03*i),(.03,.21-.03*i),(0,.215-.03*i)],10)
    for y0,y1 in((5.34,5.36),(5.8,5.82)):rod(g,GALV,p(.44,.93,y0),p(.86,.93,y0),.004,3)
    for x in(.44,.86):rod(g,GALV,p(x,.93,5.34),p(x,.93,5.82),.004,3)
    for i in range(4):g.lathe(ENAMEL,p(.65,1.02,5.42+i*.07),[(0,0),(.1,.004),(.11,.012),(0,.014)],12,'z')
    for y in(5.72,5.77):g.lathe(ENAMEL,p(.55 if y<5.75 else .76,.905,y),[(.04,0),(.036,.085),(0,.09)],10)
    hb(CLOTH,1.006,1.014,.46,.75,7.84,8.06);hb(CLOTH,.99,1.014,.74,.752,7.84,8.06)                         # a towel over the oven's handle
    g.lathe(ENAMEL,p(1.8,.76,6.98),[(0,0),(.07,.004),(.11,.016),(0,.01)],12);hb(GALV,1.93,1.945,.762,.766,6.9,7.06)   # a plate and its fork
    # --- living room: the gun rack on the wall to the hall, the family over the sofa
    for py in(7.5,8.25):
        hb(WOOD,6.9,6.93,1.3,1.86,py-.03,py+.03)
        for up in(1.42,1.68):hb(WOOD,6.93,7.02,up-.035,up-.015,py-.02,py+.02);hb(WOOD,7.0,7.02,up-.015,up+.03,py-.02,py+.02)
    rifle(g,p(6.965,1.45,7.38),.98);rifle(g,p(6.965,1.71,7.36),1.06,True)
    hb(YELLOW,6.93,7.0,1.3,1.36,7.75,7.9,.004)                                                             # a box of shells on the lower bracket's shelf
    frame(g,'photo_family','z',4.55-4.5,(8.45-6.,1.55),.34,.25);frame(g,'photo_wedding','z',4.55-4.5,(9.12-6.,1.58),.22,.29);frame(g,'photo_land','z',4.55-4.5,(9.78-6.,1.55),.34,.25)
    hb(BLANKET,9.55,10.15,.9,.94,4.6,4.82,.012);hb(BLANKET,9.6,10.1,.5,.9,4.585,4.6)                       # the afghan over the sofa's back
    # a toy truck left on the rug, the yarn by the rocking chair, an ashtray on the low table
    tk=new();bx(tk,YELLOW,-.12,.02,.035,.085,-.05,.05,.008);bx(tk,YELLOW,.02,.1,.035,.12,-.05,.05,.01);bx(tk,BLACK,-.12,.1,.02,.035,-.04,.04)
    for x in(-.08,.06):
        for s_ in(-1,1):tk.lathe(BLACK,(x,.025,s_*.05-(0 if s_>0 else .02)),[(0,0),(.025,0),(.025,.02),(0,.02)],8,'z')
    merge(g,tk,p(9.35,.005,7.25),.7)
    g.lathe(ROPE,p(10.55,0,7.5),[(.13,0),(.17,.2),(.16,.2),(.12,.02),(0,.02)],12)
    for i,(dx,dz,m) in enumerate(((0,0,RED),(.07,.04,CLOTH),(-.05,.06,BLUE))):g.lathe(m,p(10.55+dx,.12+.02*i,7.5+dz),[(0,0),(.04,.015),(.055,.055),(.04,.095),(0,.11)],8)
    rod(g,GALV,p(10.5,.2,7.46),p(10.66,.36,7.58),.003,3);rod(g,GALV,p(10.6,.2,7.44),p(10.47,.36,7.6),.003,3)
    g.lathe(GLASS,p(8.62,.42,6.72),[(0,0),(.06,0),(.07,.025),(.06,.025),(.05,.008),(0,.008)],10)
    # --- bedroom: slippers by the bed, the book and the clock on the nightstand; the bath's towel over the tub's rim
    for dx in(0,.11):g.box(BLANKET,p(2.12+dx,.03,1.45),(.09,.06,.24),.1,bevel=.025)
    hb(BLACK,2.32,2.46,.58,.615,.46,.66,.006);g.lathe(GALV,p(2.13,.625,.76),[(0,-.03),(.045,-.03),(.045,.0),(0,.0)],10,'z');hb(GALV,2.11,2.15,.58,.585,.73,.76)
    hb(CLOTH,10.55,10.95,.3,.552,1.1,1.112);hb(CLOTH,10.55,10.95,.542,.552,.98,1.112)
    # --- bedroom: the cross over the bed, a hat on the wardrobe
    hb(WOOD,1.2,1.25,1.5,1.92,.3,.318);hb(WOOD,1.09,1.36,1.76,1.81,.3,.318)
    g.lathe(LEATHER,p(4.5,2.02,.62),[(.2,.01),(.19,0),(.085,.012),(.08,.1),(.06,.125),(0,.12)],14)
    return g
def house_dressing_v2():
    """The two-storey house (ALDERETE-V2, Tools/alderetev2/plan.py: x 0..12, y from the front 0 to the back 9, h over the floor of
    plan 01, upstairs at 2.80; the mesh's own frame is (x - 6, h, 4.5 - y) in these metres, on the same pivot as the old house).
    The shell has rooms and no furniture yet. Nothing here stands further than .3 m from a wall, which is as near as anyone on foot
    comes to one, or lies flat on the floor: no new footprints, every route of the plan stays as it was walked. Clear of every door,
    its swing and the free openings, the stair, the windows from the sill up, and the kitchen's bench with the time note."""
    g=new(87);F2=2.8
    def q(x,h,y):return (x-6.,h,4.5-y)
    def hb(mat,x0,x1,h0,h1,y0,y1,bevel=0.):bx(g,mat,x0-6.,x1-6.,h0,h1,4.5-y1,4.5-y0,bevel)
    def rug(x0,x1,y0,y1,h=.006):g.quad([q(x0,h,y0),q(x1,h,y0),q(x1,h,y1),q(x0,h,y1)],'M_House_Rug',[(0,0),(1,0),(1,1),(0,1)])
    def shelf(x0,x1,h,y0,y1):
        hb(WOOD,x0,x1,h-.03,h,y0,y1,.004)
        along_y=(y1-y0)>(x1-x0)
        for k in(.12,.88):
            if along_y:hb(WOOD,x0,x1,h-.2,h-.03,y0+(y1-y0)*k-.015,y0+(y1-y0)*k+.015)
            else:hb(WOOD,x0+(x1-x0)*k-.015,x0+(x1-x0)*k+.015,h-.2,h-.03,y0,y1)
    # --- the hall: caps and a rope on the hook board, boots under it, a bench across from it, the family on the wall, a runner
    hb(WOOD,5.275,5.31,1.55,1.66,3.4,4.3,.004)
    for y in(3.6,3.85,4.1):g.cyl(BLACK,q(5.31,1.6,y),.008,.05,'x',6)
    cap(g,q(5.32,1.6,3.6),'cap_red',RED);cap(g,q(5.32,1.6,4.1),'cap_green',GREEN)
    ring(g,ROPE,q(5.335,1.44,3.85),.16,.012,'x',14,4);ring(g,ROPE,q(5.355,1.43,3.86),.15,.012,'x',14,4)
    boots(g,q(5.42,0,3.7),1.57)
    hb(WOOD,6.445,6.725,.4,.44,3.3,4.5,.008)
    for y in(3.36,4.44):
        for x in(6.47,6.7):hb(WOOD,x-.02,x+.02,0,.4,y-.02,y+.02)
    hb(BLANKET,6.47,6.71,.44,.52,3.4,3.85,.02)
    frame(g,'photo_land','x',6.725-6.,(4.5-3.9,1.55),.34,.25,True);frame(g,'photo_family','x',6.725-6.,(4.5-4.95,1.55),.34,.25,True);frame(g,'photo_wedding','x',6.725-6.,(4.5-5.45,1.58),.22,.29,True)
    rug(5.65,6.35,1.0,8.0)
    # --- the veranda, against the front wall and clear of the door: boots kicked off, a bucket, a bench, a broom
    boots(g,q(4.2,0,-.3),.2,True)
    g.lathe(GALV,q(3.8,0,-.3),[(.11,0),(.14,.26)],12);g.lathe_in(GALV,q(3.8,0,-.3),[(0,.01),(.105,.01),(.135,.26)],12)
    hb(WOOD,7.2,8.8,.4,.44,-.42,-.08,.008)
    for x in(7.26,8.74):
        for y in(-.38,-.12):hb(WOOD,x-.025,x+.025,0,.4,y-.025,y+.025)
    rod(g,WOOD,q(3.3,0,-.3),q(3.25,1.35,-.04),.014,5);g.box(HAY,q(3.3,.1,-.31),(.3,.22,.05),bevel=.02)
    # --- living room: the gun rack and a low shelf under it on the wall to the hall, the wood box, the yarn, a rug and a toy left on it
    for y in(.62,1.42):
        hb(WOOD,5.095,5.125,1.3,1.86,y-.03,y+.03)
        for h in(1.42,1.68):hb(WOOD,5.005,5.095,h-.035,h-.015,y-.02,y+.02);hb(WOOD,5.005,5.025,h-.015,h+.03,y-.02,y+.02)
    rifle(g,(5.06-6.,1.45,4.5-1.52),.98);rifle(g,(5.06-6.,1.71,4.5-1.54),1.06,True)
    hb(WOOD,4.865,5.125,0,.8,.5,1.6,.01);hb(BOARD,4.86,4.865,.06,.76,.54,1.56)
    hb(ENAMEL,4.9,5.1,.8,.98,.62,.98,.02);hb(BLACK,4.895,4.9,.84,.94,.66,.82)                      # the radio
    g.lathe(GLASS,q(4.98,.8,1.3),[(0,0),(.06,0),(.07,.025),(.06,.025),(.05,.008),(0,.008)],10)
    hb(YELLOW,4.93,5.0,.8,.86,1.42,1.56,.004)                                                      # a box of shells
    hb(BOARD,.3,.58,0,.42,.5,1.3,.006)
    for i in range(5):
        rr=.05+.01*(i%3);g.lathe(WOOD,q(.36+.05*(i%2),.42+rr*.6,.56+i*.14),[(0,0),(rr,0),(rr,.2),(0,.2)],6,'x')
    g.lathe(ROPE,q(.5,0,1.5),[(.13,0),(.17,.2),(.16,.2),(.12,.02),(0,.02)],12)
    for i,(dx,dz,m) in enumerate(((0,0,RED),(.07,.04,CLOTH),(-.05,.06,BLUE))):g.lathe(m,(.5-6.+dx,.12+.02*i,4.5-1.5+dz),[(0,0),(.04,.015),(.055,.055),(.04,.095),(0,.11)],8)
    rug(2.3,4.7,.8,3.4)
    tk=new();bx(tk,YELLOW,-.12,.02,.035,.085,-.05,.05,.008);bx(tk,YELLOW,.02,.1,.035,.12,-.05,.05,.01);bx(tk,BLACK,-.12,.1,.02,.035,-.04,.04)
    for x in(-.08,.06):
        for s_ in(-1,1):tk.lathe(BLACK,(x,.025,s_*.05-(0 if s_>0 else .02)),[(0,0),(.025,0),(.025,.02),(0,.02)],8,'z')
    merge(g,tk,q(3.6,.008,2.4),.7)
    # --- dining room: the sideboard on the far wall with the pitcher and the paper, the cross over it, the boy and his calf by the door
    hb(WOOD,11.42,11.7,0,.86,.6,2.3,.01);hb(BOARD,11.415,11.42,.08,.8,.66,2.24)
    g.lathe(ENAMEL,q(11.56,.86,.9),[(0,0),(.06,0),(.08,.12),(.05,.2),(.06,.25),(0,.24)],10)
    for i,y in enumerate((1.9,2.05,2.18)):g.lathe(ENAMEL,q(11.57,.86,y),[(0,0),(.055-.006*i,0),(.055-.006*i,.16-.03*i),(0,.17-.03*i)],10)
    g.plane_on(PRINT,'y',.866,(11.56-6.,4.5-1.4),.2,.3,0.,AUV('paper'))
    hb(WOOD,11.682,11.7,1.5,1.92,1.425,1.475);hb(WOOD,11.682,11.7,1.76,1.81,1.31,1.59)
    frame(g,'photo_boy','x',6.875-6.,(4.5-.95,1.5),.2,.16)
    rug(7.8,10.9,.9,3.5)
    # --- kitchen: the shelf on the wall to the hall with the base station, the calendar over it; the pot rail and canisters by the stove wall
    shelf(6.875,7.135,.9,7.1,8.5)
    hb(BLACK,6.9,7.1,.9,1.03,7.25,7.62,.008);hb(GALV,7.1,7.105,.915,1.015,7.27,7.6);hb(ENAMEL,7.105,7.108,.95,1.0,7.3,7.39)
    for y in(7.44,7.5,7.56):g.cyl(BLACK,q(7.105,.94,y),.014,.02,'x',8)
    g.lathe(BLACK,q(7.03,.9,7.85),[(.05,0),(.04,.015),(.012,.03),(.012,.2)],10);g.box(GALV,q(7.05,1.14,7.85),(.045,.075,.05),bevel=.012)
    g.tube(BLACK,[q(7.0,.92,7.8),q(7.08,.905,7.72),q(7.06,.95,7.63)],.004,4);g.tube(BLACK,[q(6.9,1.0,7.24),q(6.89,1.0,7.18),q(6.89,2.5,7.18)],.006,4)
    hb(ENAMEL,6.9,7.11,.9,1.08,8.02,8.42,.03)
    print_quad(g,'calendar','x',6.875-6.+.004,(4.5-8.05,1.6),.3,.48)
    shelf(9.9,11.6,1.23,4.275,4.5)
    for i,x in enumerate((10.05,10.22,10.37)):g.lathe(ENAMEL,q(x,1.23,4.39),[(0,0),(.07-.008*i,0),(.07-.008*i,.2-.03*i),(.03,.21-.03*i),(0,.215-.03*i)],10)
    for x in(11.2,11.35):g.lathe(ENAMEL,q(x,1.23,4.39),[(0,0),(.04,0),(.044,.09),(.038,.09),(0,.012)],10)
    rod(g,GALV,q(10.0,1.74,4.31),q(11.5,1.74,4.31),.008,4)
    g.lathe(BLACK,q(10.35,1.5,4.3),[(0,0),(.11,0),(.13,-.04),(.12,-.04),(0,-.01)],12,'z');rod(g,BLACK,q(10.35,1.6,4.31),q(10.35,1.74,4.31),.01,4)
    g.lathe(GALV,q(10.8,1.5,4.3),[(0,0),(.09,0),(.1,-.1),(.09,-.1),(0,-.01)],12,'z');rod(g,GALV,q(10.8,1.58,4.31),q(10.8,1.74,4.31),.008,4)
    rod(g,GALV,q(11.2,1.74,4.31),q(11.2,1.42,4.31),.006,4);g.lathe(GALV,q(11.2,1.38,4.31),[(0,0),(.04,.01),(.045,.04)],8)
    # --- the wash room behind the living room: work clothes, the lantern and the tub on the back wall, feed along it
    hb(WOOD,2.7,4.2,1.6,1.7,8.67,8.7,.004)
    for x in(2.95,3.45,3.95):rod(g,BLACK,q(x,1.65,8.67),q(x,1.66,8.62),.008,4)
    hb(CLOTH,2.72,3.18,.72,1.64,8.55,8.66,.03);hb(CLOTH,2.62,2.76,1.0,1.6,8.57,8.65,.03);hb(CLOTH,3.14,3.28,1.0,1.6,8.57,8.65,.03)
    g.lathe(RUST,q(3.95,1.3,8.6),[(.05,0),(.06,.03),(.03,.05)],8);g.lathe(GLASS,q(3.95,1.35,8.6),[(.03,0),(.05,.07),(.03,.15)],8);g.lathe(RUST,q(3.95,1.5,8.6),[(.035,0),(.045,.03),(.01,.06)],8)
    rod(g,WIRE,q(3.95,1.56,8.6),q(3.95,1.65,8.63),.004,3)
    g.lathe(GALV,q(4.7,1.3,8.69),[(0,0),(.28,0),(.32,.2)],14,'z');g.lathe_in(GALV,q(4.7,1.3,8.69),[(0,.012),(.27,.012),(.31,.2)],14,'z')
    sack(g,q(4.72,0,8.47),math.pi/2);sack(g,q(4.7,.165,8.48),math.pi/2+.06)
    hb(CLOTH,.7,1.15,.9,1.36,6.975,6.99)                                                           # the bath's towel
    # --- upstairs. The front bedroom toward the barn: the cross, a chest with a quilt, a shelf with the clock and the book, a rag rug
    hb(WOOD,2.075,2.093,F2+1.5,F2+1.92,2.875,2.925);hb(WOOD,2.075,2.093,F2+1.76,F2+1.81,2.76,3.04)
    hb(WOOD,2.075,2.38,F2,F2+.45,3.6,4.7,.012);hb(BLANKET,2.09,2.37,F2+.45,F2+.53,3.7,4.3,.02)
    shelf(5.785,6.025,F2+.75,1.0,1.9)
    hb(BLACK,5.82,5.96,F2+.75,F2+.785,1.1,1.3,.006);g.lathe(GALV,q(5.9,F2+.795,1.55),[(0,-.03),(.045,-.03),(.045,.0),(0,.0)],10,'x')
    g.lathe(LEATHER,q(5.9,F2+.75,1.75),[(.12,.01),(.115,0),(.07,.012),(.065,.09),(.05,.11),(0,.105)],12)
    rug(3.0,5.2,1.6,4.0,F2+.006)
    for dx in(0,.11):g.box(BLANKET,q(3.3+dx,F2+.036,1.75),(.09,.06,.24),.1,bevel=.025)
    # --- the other bedroom, a child's: drawings on the wall, books on a shelf, a rug
    print_quad(g,'drawing','x',6.175-6.+.004,(4.5-2.0,F2+1.3),.26,.2,False,.05);print_quad(g,'drawing','x',6.175-6.+.004,(4.5-2.45,F2+1.18),.2,.16,False,-.08)
    shelf(9.8,11.2,F2+1.1,5.485,5.725)
    for i,(w,m) in enumerate(((.04,RED),(.05,BLUE),(.03,GREEN),(.045,YELLOW),(.04,BLACK),(.05,RED),(.035,BLUE))):hb(m,9.9+i*.06,9.9+i*.06+w,F2+1.1,F2+1.1+.2+.02*(i%3),5.55,5.7)
    rug(7.6,10.4,1.6,4.0,F2+.006)
    # --- the upstairs hall: a runner and the place seen from the road
    rug(2.6,11.0,6.75,7.55,F2+.006)
    frame(g,'photo_land','z',4.5-5.875,(6.6-6.,F2+1.55),.34,.25,True)
    return g
def barn_dressing():
    """In the barn's own frame (barn.py: x east -8..8, y north -5.5..5.5, z up from the anchor; floor at .11, loft at 2.81). The aisle
    (x -1..4.6) and the middle east stall are left as they are: the game walks and looks there."""
    g=new(61);F=.11;LOFT=2.81
    def P(x,y,up=0.):return (x,F+up,-y)
    # the hay: a stack on the ground in the west bay that is being fed from, the loft's stacks over the back half, one bale by the ladder
    merge(g,bale_stack(3,6,4,61,gaps={(0,0,3),(1,0,3),(2,0,3),(3,0,3),(4,0,3),(5,0,3),(0,1,3),(1,1,3),(0,0,2),(1,0,2),(0,1,2)}),P(-2.8,3.7))
    merge(g,bale_stack(6,6,2,62,gaps={(11,0,1),(11,1,1),(10,0,1)}),(4.25,LOFT,-3.6))
    merge(g,bale_stack(3,4,3,63,gaps={(0,0,2),(1,0,2),(0,1,2)}),(-2.5,LOFT,-3.95))
    hay_bale(g,(.2,LOFT,-1.7),.5);hay_bale(g,P(-3.6,1.6),1.2)
    for i in range(6):g.box(HAY,(-3.5+i*1.9,LOFT-.03,-.98),(.7,.1,.16),.1*i,bevel=.03)       # hay hanging over the loft's edge
    g.lathe(HAY,P(-2.6,2.0),[(1.0,.0),(.6,.06),(0,.1)],12)                                    # and loose on the floor by the stack
    # feed: a pallet of sacks between the posts, the galvanised can with the scoop
    pal=new()
    for k in range(5):bx(pal,BOARD,-.6,.6,.09,.11,-.5+k*.23,-.42+k*.23)
    for x in(-.56,0,.56):bx(pal,WOOD,x-.04,x+.04,0,.09,-.5,.5)
    for i,(x,z,up,yw) in enumerate(((-.28,0,.11,0),(.22,.02,.11,.05),(-.2,-.03,.28,.08),(.26,0,.28,-.04),(0,.02,.45,.1))):sack(pal,(x,up,z),yw)
    sk=new();sack(sk,(0,0,0),0,label=False)
    for i,(x,y,z) in enumerate(sk.v):sk.v[i]=(x,z*.92+.36,-y*.6+.0)     # one stood on end against the pile, slumped
    merge(pal,sk,(.75,0,.1),.3)
    merge(g,pal,P(-2.9,.1),.06)
    g.lathe(GALV,P(-1.75,-4.55),[(0,0),(.24,0),(.27,.62),(.275,.64),(.2,.69),(0,.7)],14);rod(g,GALV,P(-1.75,-4.55,.7),P(-1.75,-4.55,.74),.03,5)
    # the workbench along the front wall, west of the doors
    X0,X1,Y0,Y1=-4.0,-1.95,-5.34,-4.76
    bx(g,WOOD,X0,X1,F+.84,F+.9,-Y1,-Y0,.008);bx(g,BOARD,X0+.05,X1-.05,F+.24,F+.27,-Y1+.05,-Y0-.05)
    for x in(X0+.06,X1-.06):
        for y in(Y0+.06,Y1-.06):bx(g,WOOD,x-.045,x+.045,F,F+.84,-y-.045,-y+.045)
    bx(g,RUST,-3.75,-3.55,F+.9,F+1.02,4.86,5.0,.01);bx(g,RUST,-3.72,-3.58,F+1.02,F+1.1,4.8,5.06,.008);rod(g,STEEL,(-3.65,F+1.0,4.74),(-3.65,F+1.0,4.92),.008,4)   # the vise
    for x,r_,h,m in((-3.2,.05,.13,RED),(-3.05,.05,.13,BLUE),(-2.85,.065,.17,RUST),(-2.4,.04,.2,BLACK)):g.cyl(m,(x,F+.9,5.15),r_,h,'y',10)
    bx(g,RED,-2.75,-2.25,F+.27,F+.47,4.86,5.1,.01)                                           # toolbox under it
    hand_tool(g,'fork',P(-1.5,-3.42),P(-1.33,-3.6,1.45));hand_tool(g,'shovel',P(-1.58,-3.86),P(-1.33,-3.72,1.4))
    wb=wheelbarrow();merge(g,wb,P(-3.0,-2.5),1.0)
    for i in range(3):g.box(HAY,P(-3.02+i*.1,-2.5+i*.06,.42+i*.03),(.5,.06,.36),.4*i,bevel=.02)
    print_quad(g,'poster','z',5.38-.008,(-.95,F+1.62),.46,.6,True)
    # tack in the north-east stall: two saddles on their racks, bridles and a halter on the wall, a lantern on the post
    saddle(g,P(6.6,2.6),math.pi/2);saddle(g,P(6.6,4.2),math.pi/2+.08)
    for y in(2.0,3.4,4.9):
        rod(g,WOOD,(7.86,F+1.75,-y),(7.76,F+1.77,-y),.012,4)
        g.tube(LEATHER,[(7.78,F+1.77,-y),(7.74,F+1.5,-y-.09),(7.76,F+1.18,-y-.05),(7.76,F+1.16,-y+.05),(7.74,F+1.5,-y+.09),(7.78,F+1.77,-y)],.009,4)
        g.tube(LEATHER,[(7.78,F+1.76,-y),(7.72,F+.95,-y+.12),(7.74,F+.5,-y+.16)],.006,3)
    g.lathe(RUST,(4.62,F+1.62,1.15),[(.05,0),(.06,.03),(.03,.05)],8);g.lathe(GLASS,(4.62,F+1.67,1.15),[(.03,0),(.05,.07),(.03,.15)],8);g.lathe(RUST,(4.62,F+1.82,1.15),[(.035,0),(.045,.03),(.01,.06)],8)
    ring(g,WIRE,(4.62,F+1.9,1.15),.06,.004,'z',10,3);rod(g,RUST,(4.7,F+1.96,1.15),(4.62,F+1.96,1.15),.008,4)
    # the south-east stall: salt, a bucket, bedding
    g.box(SALT,P(7.2,-3.4,.12),(.2,.24,.2),.4,bevel=.045);g.lathe(BLACK,P(6.3,-4.7),[(.14,0),(.17,.28)],12);g.lathe_in(BLACK,P(6.3,-4.7),[(0,.01),(.135,.01),(.165,.28)],12)
    g.lathe(HAY,P(6.4,-3.3),[(1.3,.0),(.8,.05),(0,.08)],12)
    ring(g,ROPE,(4.72,F+1.3,3.65),.15,.012,'x',12,4)
    return g
def shed_dressing():
    """In the machine shed's frame (sheds.py: x east -4.47..4.47, y north -2.77..2.72, open to the south; floor .05, its bench at the
    back of the east bay, top .85). The tractor stands in the west bay as its own mesh."""
    g=new(21);F=.05
    def P(x,y,up=0.):return (x,F+up,-y)
    # on the bench: vise, grinder, cans, the red toolbox, a battery on charge
    bx(g,RUST,1.3,1.5,.85,.97,-2.25,-2.1,.01);bx(g,RUST,1.33,1.47,.97,1.05,-2.3,-2.04,.008);rod(g,STEEL,(1.4,.95,-1.98),(1.4,.95,-2.16),.008,4)
    g.lathe(RUST,(2.0,.85,-2.3),[(.07,0),(.07,.12),(.04,.14)],8);g.lathe(STEEL,(1.9,.99,-2.3),[(0,0),(.09,.0),(.09,.03),(0,.03)],12,'x')
    for x,r_,h,m in((2.5,.05,.13,BLUE),(2.62,.05,.13,RED),(2.8,.065,.17,RUST)):g.cyl(m,(x,.85,-2.35),r_,h,'y',10)
    bx(g,RED,3.1,3.65,.85,1.07,-2.4,-2.14,.012);rod(g,STEEL,(3.2,1.09,-2.27),(3.55,1.09,-2.27),.008,4)
    bx(g,BLACK,3.75,4.0,.32,.52,-2.3,-2.05,.012)
    g.tube(RED,[(3.82,.52,-2.2),(3.7,.6,-2.0),(3.5,.34,-1.95)],.007,4);g.tube(BLACK,[(3.93,.52,-2.2),(3.95,.62,-2.0),(3.8,.34,-1.9)],.007,4)
    # the tool board over it
    bx(g,BOARD,1.2,3.95,1.15,1.95,-2.62,-2.6)
    Z=-2.595
    g.quad([(1.4,1.35,Z),(1.95,1.42,Z),(1.95,1.5,Z),(1.4,1.52,Z)],STEEL);bx(g,WOOD,1.28,1.42,1.36,1.54,Z-.004,Z+.022,.006)      # hand saw
    rod(g,WOOD,(2.15,1.3,Z+.02),(2.15,1.62,Z+.02),.013,5);bx(g,STEEL,2.09,2.24,1.6,1.65,Z+.004,Z+.036)                         # hammer
    for i,l in enumerate((.3,.26,.22,.19,.16)):bx(g,STEEL,2.4+i*.07,2.43+i*.07,1.62-l,1.62,Z,Z+.008)                             # wrenches
    for x,r_ in((3.0,.17),(3.08,.2),(3.5,.15)):ring(g,BLACK,(x,1.6-r_*.5,Z+.014),r_,.008,'z',14,4)                             # fan belts
    ring(g,WIRE,(3.75,1.42,Z+.02),.11,.012,'z',12,4)
    g.box(GALV,(1.7,1.78,Z+.01),(.34,.012,.008));rod(g,WOOD,(1.5,1.78,Z+.016),(1.38,1.78,Z+.016),.014,5)                      # hacksaw
    # a shelf of oil in the west bay's back, two drums and the spare tyre in the middle bay
    bx(g,BOARD,-4.2,-1.9,1.5,1.53,-2.62,-2.36)
    for x in(-4.1,-3.0,-2.0):bx(g,WOOD,x-.02,x+.02,1.3,1.5,-2.62,-2.58)
    for i,(x,m) in enumerate(((-4.0,RED),(-3.85,RED),(-3.6,BLUE),(-3.3,BLACK),(-3.1,YELLOW),(-2.6,RED),(-2.4,GALV),(-2.2,BLUE))):g.cyl(m,(x,1.53,-2.5),.045+.01*(i%2),.14+.03*(i%3),'y',8)
    for x,m in((-1.1,RUST),(-.45,BLUE)):
        g.lathe(m,P(x,2.2),[(0,0),(.29,0),(.29,.3),(.3,.31),(.29,.32),(.29,.58),(.3,.59),(.29,.6),(.29,.88),(0,.88)],14)
    g.cyl(STEEL,P(-.45,2.2,.88),.02,.35,'y',6);rod(g,STEEL,P(-.45,2.2,1.2),P(-.2,2.2,1.12),.012,4)                             # the hand pump
    t=new();tyre(t,(0,0,0),.6,.32,'z',.36,None,18)
    for i,(x,y,z) in enumerate(t.v):t.v[i]=(x,y+.6,z-(y+.6)*.16)
    merge(g,t,P(.35,2.0),0)
    g.lathe(BLACK,P(1.3,1.2),[(.13,0),(.15,.3),(.14,.3),(.12,.02),(0,.02)],10)                                                  # grease pail
    for i in range(5):ring(g,RUST,P(2.3+.03*i,.9,.02+.03*i),.16+.02*(i%2),.014,'y',10,4)                                         # a log chain dropped in a heap
    g.quad([P(1.5,1.6,.004),P(1.5,.3,.004),P(3.2,.3,.004),P(3.2,1.6,.004)][::-1],BLACK)                                         # oil in the dirt
    return g

PROPS={
 'HayBale':lambda:hay_bale(),'BaleStack':lambda:bale_stack(5,6,5,7,tarp=True,gaps={(0,0,4),(1,0,4),(2,0,4),(3,0,4),(4,0,4),(0,1,4),(1,1,4),(2,1,4),(0,0,3),(1,0,3),(2,0,3)}),
 'RoundBale':lambda:round_bale(),'BaleFeeder':bale_feeder,'PipePanel':pipe_panel,'PipeGate':pipe_gate,'BarbedSpan':barbed_span,'FencePost':fence_post,
 'LoadingChute':loading_chute,'FeedBunk':feed_bunk,'SaltLick':salt_lick,'StockTrailer':stock_trailer,'Tractor':tractor,'DiscHarrow':disc_harrow,'HayRake':hay_rake,
 'FuelTank':fuel_tank,'PropaneTank':propane_tank,'Clothesline':clothesline,'DogHouse':dog_house,'ChickenCoop':chicken_coop,'ScrapPile':scrap_pile,'Wheelbarrow':wheelbarrow,
 'BurnBarrel':burn_barrel,'Woodpile':woodpile,'Hydrant':hydrant,'Headgate':headgate,'GatedPipe':gated_pipe,
 'HouseDressing':house_dressing,'HouseDressingV2':house_dressing_v2,'BarnDressing':barn_dressing,'ShedDressing':shed_dressing}
# What a ray and a pair of eyes stop at (complex collision): the things big enough to hide behind. The rest is seen through.
COVER={'BaleStack','RoundBale','BaleFeeder','LoadingChute','StockTrailer','Tractor','FuelTank','PropaneTank','DogHouse','ChickenCoop','BarnDressing','ScrapPile'}
# metres of each material's map (geo.build's uvscale); the farm buildings' own for theirs (fbkit.TILE)
UVSCALE={WOOD:1.6,BOARD:2.4,TIN:3.2,STEEL:2.0,CONC:2.0,HAY:1.1,RED:1.6,GREEN:1.6,WHITE:1.6,YELLOW:1.6,BLUE:1.6,RUST:1.2,BURLAP:.5}
