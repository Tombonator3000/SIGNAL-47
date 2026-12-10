"""SIGNAL / 47: SARO from outside: painted concrete block with real joints, metal coping on every parapet, galvanised downspouts with straps, a trunk tray to the array, rusted cooling on the roof, dust up the foot of every wall.
blender -b -t 2 --python build_saro.py            (the skin: SM_Lived_SaroExterior, set saro)
blender -b -t 2 --python build_saro.py -- shell   (SARO-SHELL-20261127: SM_Lived_SaroShell, set shell; the skin is built for context only)
A skin 6 mm in front of the walls the game already has; all NoCollision, room-origin in the ext group's terms (road-area metres). Nothing of the doors, signs or lamps is touched.
"""
import json,math,random,sys
from pathlib import Path
import bpy
ROOT=Path(__file__).resolve().parent
sys.path.insert(0,str(ROOT.parent))
import geo as G
bpy.ops.wm.read_factory_settings(use_empty=True)
R=random.Random(47)
g=G.Geo()
BLOCK,WING,DIRT,COP,GALV,RUST,CAB,CABG='M_Lived_BlockSaro','M_Lived_BlockWing','M_Lived_OutGrime','M_Lived_Coping','M_Lived_Downspout','M_Lived_RustSteel','M_Lived_CableBlack','M_Lived_CableGrey'
OFF=.006
SHELL='shell' in (sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
OPENINGS={} # (axis,at,face) -> the wall's openings (a0,a1,y0,y1): the grime bands leave them open (SARO-DOOR-20261203)
def wall(axis,at,face,a0,a1,y0,y1,openings=(),mat=BLOCK):
    """axis 'z': wall on constant z, along x, facing +z (face 1) or -z. axis 'x': wall on constant x, along z, facing +x or -x."""
    OPENINGS.setdefault((axis,at,face),[]).extend(openings)
    plane=at+face*OFF
    def Q(u0,u1,v0,v1):
        if u1-u0<.002 or v1-v0<.002:return
        if axis=='z':
            q=[(u0,v0,plane),(u1,v0,plane),(u1,v1,plane),(u0,v1,plane)]
            g.quad(q if face>0 else q[::-1],mat)
        else:
            q=[(plane,v0,u1),(plane,v0,u0),(plane,v1,u0),(plane,v1,u1)]
            g.quad(q if face>0 else q[::-1],mat)
    at_=a0
    for o0,o1,oy0,oy1 in sorted(openings):
        Q(at_,o0,y0,y1);Q(o0,o1,y0,oy0);Q(o0,o1,oy1,y1);at_=o1
    Q(at_,a1,y0,y1)
def band(axis,at,face,a0,a1,y0,y1,which,off=.012,scale=3.,u=None):
    """one of the grime bands, wrapping in U. which: 0 dust from the foot, 1 rain under a coping, 2 rust, 3 damp."""
    plane=at+face*off
    if u is None:u=R.random()
    r0,r1=[(0,512),(512,1024),(1024,1536),(1536,2048)][which]
    vt,vb=1-r0/2048,1-r1/2048   # the picture's row r0 is the band's top
    if which==0:vt,vb=vb,vt # dust: its strong end (row 511) sits at the ground
    if axis=='z':
        q=[(a0,y0,plane),(a1,y0,plane),(a1,y1,plane),(a0,y1,plane)]
    else:
        q=[(plane,y0,a1),(plane,y0,a0),(plane,y1,a0),(plane,y1,a1)]
    L=(a1-a0)/scale
    uv=[(u,vb),(u+L,vb),(u+L,vt),(u,vt)]
    if face<0:q=q[::-1];uv=uv[::-1]
    if which==0:uv=[(a,1-r0/2048 if abs(b-(1-r0/2048))>1e-6 else 1-r1/2048) for a,b in uv]
    g.quad(q,DIRT,uv)
def wall_band(axis,at,face,a0,a1,y0,y1,which,off=.012,scale=3.):
    """SARO-DOOR-20261203 (the owner: a speckled plane in front of every door, there with the door open): a band over a whole wall
    ran across its doors and windows, a sheet of dust 1.4 cm before the opening. Split round every opening of the wall it lies on
    that it overlaps in height, the texture running on across the gap (one random draw, as before: the rest of the skin unchanged)."""
    u=R.random()
    ops=sorted((max(o0,a0),min(o1,a1),oy0,oy1) for o0,o1,oy0,oy1 in OPENINGS.get((axis,at,face),()) if o1>a0 and o0<a1 and oy0<y1 and oy1>y0)
    s0=a0
    for c0,c1,oy0,oy1 in ops+[(a1,a1,y1,y1)]:
        if c0-s0>.002:band(axis,at,face,s0,c0,y0,y1,which,off,scale,u+(s0-a0)/scale)
        if c1-c0>.002:
            # under a window's sill and over an opening's head the band goes on (as at Dale's window), never across the opening
            if oy0-.04-y0>.05:band(axis,at,face,c0,c1,y0,oy0-.04,which,off,scale,u+(c0-a0)/scale)
            if y1-(oy1+.04)>.05:band(axis,at,face,c0,c1,oy1+.04,y1,which,off,scale,u+(c0-a0)/scale)
        s0=max(s0,c1)
def coping(path,y,w=.34,t=.055,lip=.05):
    (x0,z0),(x1,z1)=path
    mx,mz=(x0+x1)/2,(z0+z1)/2;L=math.hypot(x1-x0,z1-z0);yaw=-math.atan2(z1-z0,x1-x0)
    g.box(COP,(mx,y+t/2,mz),(L,t,w),yaw,bevel=.006)
    nx,nz=-(z1-z0)/L,(x1-x0)/L
    for s in(-1,1):g.box(COP,(mx+nx*s*(w/2+.006),y-lip/2,mz+nz*s*(w/2+.006)),(L,lip,.012),yaw)
    # joints every 2.4 m: a small dark line, a seam strap
    n=int(L/2.4)
    for i in range(1,n+1):
        t_=i*2.4/L
        px,pz=x0+(x1-x0)*t_,z0+(z1-z0)*t_
        g.box(GALV,(px,y+t+.002,pz),(.03,.006,w+.02),yaw)
def downspout(x,z,top,nx,nz,bottom=-.45):
    # On the wall, facing (nx,nz): a rect pipe, straps, swan neck at the top from a scupper, a shoe at the foot.
    px,pz=x+nx*.055,z+nz*.055
    g.box(GALV,(px,(top+bottom)/2-.05,pz),(.075,top-bottom-.1,.075),bevel=.006)
    for y in [bottom+.5+i*.95 for i in range(4)]:
        if y<top-.2:g.box(RUST,(px,y,pz),(.095,.022,.095))
    g.box(GALV,(px-nx*.0,top-.04,pz-nz*.0),(.1,.09,.1))
    g.box(GALV,(x+nx*.11,bottom+.02,z+nz*.11),(.09,.06,.22) if abs(nz)>abs(nx) else (.22,.06,.09))
    band('z' if abs(nz)>abs(nx) else 'x',z if abs(nz)>abs(nx) else x,int(math.copysign(1,nz if abs(nz)>abs(nx) else nx)),(x if abs(nz)>abs(nx) else z)-.28,(x if abs(nz)>abs(nx) else z)+.28,bottom,top,3,.012,.6)
# ---- the control room: north wall with its window bays and the trunk tray over them
bays=[(-5.4+k*1.8+.05,-5.4+(k+1)*1.8-.05,.95,2.75) for k in range(6)]
wall('z',-4.8,-1,-6.3,6.3,-.6,3.6,bays)
wall('x',-6.3,-1,-4.8,4.8,-.6,3.6)
wall('x',6.3,1,-4.8,4.8,-.6,3.6,[(1.1,2.1,-.6,2.12)])
wall('z',4.8,1,2.3,6.3,-.6,3.6)
# ---- the annex: the fire exit's door in its west wall, and Dale's window in the south wall (DALE-WINDOW-20261108: the opening
# S47OfficeWindow.cpp cuts in the old walls, Left -.55 Right 1.30 Bottom 1.08 Top 2.40; the skin was solid over it from outside)
DALE_WIN=(-.55,1.30,1.08,2.40)
wall('z',10.8,1,-6.3,2.3,-.6,3.2,[DALE_WIN])
wall('x',-6.3,-1,4.8,10.8,-.6,3.2,[(5.22,6.18,-.6,2.12)])
wall('x',2.3,1,4.8,10.8,-.6,3.2)
# ---- the lab
wall('z',1.0,1,12.6,19.2,-.6,3.0);wall('x',19.2,1,-6.,1.,-.6,3.0);wall('z',-6.,-1,12.6,19.2,-.6,3.0);wall('x',12.6,-1,-6.,1.,-.6,3.0,[(-1.7,-.7,-.6,2.1)])
# ---- the east wing, by its own gaps (S47EastWing.cpp SouthGaps, NorthGaps): door, roll-up, windows
wall('z',5.5,1,20.6,38.6,-.6,3.6,[(21.3,22.4,-.6,2.15),(33.2,37.6,-.6,3.0)],WING)
wall('z',-5.5,-1,20.6,38.6,-.6,3.6,[(21.4,23.0,1.0,2.25),(23.6,25.2,1.0,2.25),(27.0,28.6,1.0,2.25),(29.2,30.8,1.0,2.25),(33.0,34.6,1.6,2.4),(35.6,37.2,1.6,2.4)],WING)
wall('x',20.6,-1,-5.5,5.5,-.6,3.6,(),WING);wall('x',38.6,1,-5.5,5.5,-.6,3.6,[(1.2,2.3,-.6,2.15)],WING)
# ---- dust up the foot of everything
# Dale's window: the dust stops under its sill, the rain streaks start over its head.
band('z',10.8,1,DALE_WIN[0],DALE_WIN[1],-.5,DALE_WIN[2]-.04,0,.014)
band('z',10.8,1,DALE_WIN[0],DALE_WIN[1],DALE_WIN[3]+.04,3.18,1,.016)
for axis,at,face,a0,a1,top in(('z',-4.8,-1,-6.3,6.3,3.6),('x',-6.3,-1,-4.8,4.8,3.6),('x',6.3,1,-4.8,4.8,3.6),('z',4.8,1,2.3,6.3,3.6),('z',10.8,1,-6.3,DALE_WIN[0],3.2),('z',10.8,1,DALE_WIN[1],2.3,3.2),('x',-6.3,-1,4.8,10.8,3.2),('x',2.3,1,4.8,10.8,3.2),('z',1.,1,12.6,19.2,3.),('x',19.2,1,-6.,1.,3.),('z',-6.,-1,12.6,19.2,3.),('x',12.6,-1,-6.,1.,3.),('z',5.5,1,20.6,33.2,3.6),('z',5.5,1,37.6,38.6,3.6),('z',-5.5,-1,20.6,38.6,3.6),('x',20.6,-1,-5.5,5.5,3.6),('x',38.6,1,-5.5,5.5,3.6)):
    wall_band(axis,at,face,a0,a1,-.5,1.15,0,.014)
    wall_band(axis,at,face,a0,a1,top-1.0,top-.02,1,.016)
    # rust below each fixing of the coping, patchy
    for k in range(int((a1-a0)/2.4)):
        u=a0+k*2.4+R.uniform(0,1.)
        if R.random()<.55:wall_band(axis,at,face,u,u+R.uniform(.25,.6),top-.8,top-.02,2,.018,.8)
# ---- copings
for p in(((-6.42,-4.92),(6.42,-4.92)),((-6.42,4.92),(6.42,4.92)) ,((-6.42,-4.92),(-6.42,4.92)),((6.42,-4.92),(6.42,4.92))):coping(p,3.6)
for p in(((-6.42,10.92),(2.42,10.92)),((-6.42,4.92),(-6.42,10.92)),((2.42,4.92),(2.42,10.92))):coping(p,3.2)
for p in(((12.48,1.12),(19.32,1.12)),((12.48,-6.12),(19.32,-6.12)),((12.48,-6.12),(12.48,1.12)),((19.32,-6.12),(19.32,1.12))):coping(p,3.0)
for p in(((20.48,5.62),(38.72,5.62)),((20.48,-5.62),(38.72,-5.62)),((20.48,-5.62),(20.48,5.62)),((38.72,-5.62),(38.72,5.62))):coping(p,3.66,.26,.05)
# ---- downspouts (the game's old square ones stand at the same corners and go under these)
for x,z,top,nx,nz in((23.,5.5,3.6,0,1),(32.4,5.5,3.6,0,1),(38.2,5.5,3.6,0,1),(22.,-5.5,3.6,0,-1),(32.,-5.5,3.6,0,-1),(-6.3,-4.5,3.55,-1,0),(6.3,-4.5,3.55,1,0),(-6.3,4.5,3.55,-1,0),(-6.3,10.5,3.15,-1,0),(2.3,10.5,3.15,1,0),(19.2,.6,2.95,1,0),(12.6,-5.6,2.95,-1,0)):
    downspout(x,z,top,nx,nz)
# ---- the trunk tray: out of the north wall over the windows and down the north-east corner, to a pull box at the foot. The array's coax.
TY=2.92;TZ=-5.03
for s in(-1,1):g.box(GALV,(-.2,TY+.0,TZ+s*.11),(11.2,.05,.012))
for i in range(47):
    x=-5.8+i*.24;g.box(GALV,(x,TY-.02,TZ),(.022,.008,.22))
for i in range(9):
    x=-5.4+i*1.35;g.box(RUST,(x,TY-.045,TZ+.1),(.03,.02,.26));g.box(RUST,(x,TY-.1,TZ+.22),(.04,.11,.012))
for i in range(8):
    z=TZ+.0;pts=[(-5.76,TY+.005,TZ-.09+.026*i+R.uniform(-.008,.008))]
    x=-5.76
    while x<5.4:
        x+=R.uniform(.4,.7);pts.append((min(x,5.4),TY+.005+R.uniform(0,.016),TZ-.09+.026*i+R.uniform(-.01,.01)))
    # round the corner and down
    pts+=[(5.72,TY-.01,TZ+.0+.01*i),(5.9,TY-.3,TZ+.02+.014*i),(5.94,TY-1.2,TZ+.05+.012*i),(5.94,.7,TZ+.08+.012*i),(5.94,.42,TZ+.08+.012*i)]
    g.tube(CAB if i<6 else CABG,pts,.009,5)
g.box(RUST,(5.94,.25,TZ+.12),(.34,.5,.2),bevel=.012)
g.box(GALV,(5.94,1.6,TZ+.1),(.12,1.0,.18))
# Through the wall at the tray's west end.
g.box(RUST,(-5.85,TY,-4.9),(.34,.2,.22))
# ---- rusted cooling on the control room's roof: a condenser on legs, above the parapet where it can be seen
CX,CZ,CY=2.5,-1.5,3.6
for dx in(-.95,.95):
    for dz in(-.55,.55):g.box(RUST,(CX+dx,CY+.2,CZ+dz),(.07,.4,.07))
g.box(RUST,(CX,CY+.82,CZ),(2.1,.86,1.3),bevel=.015)
for i in range(13):g.box(GALV,(CX-.95+i*.158,CY+.82,CZ-.656),(.1,.7,.008))
for i in range(13):g.box(GALV,(CX-.95+i*.158,CY+.82,CZ+.656),(.1,.7,.008))
for dx in(-.55,.55):
    g.lathe(RUST,(CX+dx,CY+1.25,CZ),[(.46,0),(.46,.1),(.42,.12)],16)
    g.lathe('M_Lived_BlackPlastic',(CX+dx,CY+1.3,CZ),[(.41,0),(.04,.02),(0,.03)],12)
    for k in range(5):
        a=k/5*6.283;g.box(GALV,(CX+dx+math.cos(a)*.22,CY+1.33,CZ+math.sin(a)*.22),(.34,.006,.09),-a)
g.tube(GALV,[(CX+1.0,CY+.5,CZ-.3),(CX+1.45,CY+.32,CZ-.3),(CX+1.8,CY+.12,CZ-.6)],.022,6)
g.tube(GALV,[(CX+1.0,CY+.5,CZ+.1),(CX+1.45,CY+.3,CZ+.1),(CX+1.9,CY+.1,CZ-.3)],.016,6)
band('z',CZ-.665,-1,CX-1.05,CX+1.05,CY+.4,CY+1.25,2,.002,1.)
# ==== SARO-SHELL-20261127: what the web model still drew of the shell, as a 1980s desert station is built ====
# Built-up flat roofs (asphalt and aggregate) on CMU block, the control room's with a 25 cm parapet and its return, the annex's and the
# lab's to a gravel stop (the skin's coping); galvanised counterflashing, scuppers into wide conductor heads, a gravity ventilator and
# two plumbing vents with lead boots, the condenser's curb, disconnect and line set, an EMT run over the parapet to the service
# disconnect; hollow-metal frames and precast sills at the windows, frames and drip caps at the doors. UV0 in metres everywhere (the
# FAB surfaces on M_TR_Surface take UVScale = 1/2 m: the same 1024 px/m as the skin's cinder block in S47SaroHero). NoCollision.
# The old web pieces this replaces (S47Lived, s47.look.SaroShell): node 23 (house:roof: the control room's slab, both plinths) hidden;
# the annex's and the lab's slabs are merged with their walls (g313, g259), so their decks lie 5 mm over them.
SHELL_MATS={'M_Lived_ShellBlock':'/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_CinderBlocks',
 'M_Lived_ShellSlab':'/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteSlab',
 'M_Lived_ShellConcrete':'/Game/Licensed/Fab20261126/Surfaces/MI_Fab1126_ConcreteWall',
 'M_Lived_ShellRoof':'/Game/Licensed/Fab20261116/Asphalt/M_Fab1116_Asphalt',
 'M_Lived_ShellFlashing':'/Game/Lived/Saro/Materials/M_Lived_Downspout',
 'M_Lived_ShellCoping':'/Game/Lived/Saro/Materials/M_Lived_Coping',
 'M_Lived_ShellTrim':'/Game/EastWing/Shell/Materials/EW_Shell_GreenTrim',
 'M_Lived_ShellPipe':'/Game/Lived/Control/Materials/M_Lived_BlackPlastic'}
# (for the Blender pictures only: the FAB pictures the game's materials are made from, and a flat colour for the rest)
SHELL_PICS={'M_Lived_ShellBlock':'CinderBlocks','M_Lived_ShellSlab':'ConcreteSlab','M_Lived_ShellConcrete':'ConcreteWall'}
SHELL_FLAT={'M_Lived_ShellRoof':(.09,.085,.08,.9,0),'M_Lived_ShellFlashing':(.40,.40,.38,.5,.75),'M_Lived_ShellCoping':(.30,.30,.28,.55,.7),
 'M_Lived_ShellTrim':(.10,.147,.105,.55,0),'M_Lived_ShellPipe':(.02,.02,.02,.6,0)}
def shell(skin,bays,dale):
    SB,SS,SC_,SR,SF,SC,ST,SK=list(SHELL_MATS)
    h=G.Geo(48)
    def quadn(mat,pts,n):
        a=[pts[1][k]-pts[0][k] for k in range(3)];b=[pts[2][k]-pts[0][k] for k in range(3)]
        c=(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
        h.quad(pts if sum(c[k]*n[k] for k in range(3))>0 else pts[::-1],mat)
    def fx(mat,x,s,z0,z1,y0,y1):quadn(mat,[(x,y0,z0),(x,y0,z1),(x,y1,z1),(x,y1,z0)],(s,0,0))
    def fz(mat,z,s,x0,x1,y0,y1):quadn(mat,[(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)],(0,0,s))
    def fy(mat,y,x0,x1,z0,z1):quadn(mat,[(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],(0,1,0))
    def bx(mat,x0,x1,y0,y1,z0,z1,bevel=0.):h.box(mat,((x0+x1)/2,(y0+y1)/2,(z0+z1)/2),(x1-x0,y1-y0,z1-z0),bevel=bevel)
    # ---- the plinths node 23 drew (the control room's and the wing's), as they were
    bx(SS,-6.7,6.7,-.61,-.01,-5.9,5.9);bx(SS,20.2,39.0,-.61,-.01,-5.9,5.9)
    # ---- the control room: deck 25 cm under the parapet's top, walls 30 cm (the web room's inside faces at x 6, z 4.5)
    DECK,TOP,XI,ZI=3.35,3.6,6.0,4.5
    fy(SR,DECK,-XI,XI,-ZI,ZI)
    for s in(-1,1):
        fx(SB,s*XI,-s,-ZI,ZI,DECK,TOP);fz(SB,s*ZI,-s,-XI,XI,DECK,TOP)
        # cant strip at the foot (the felts turn up over it), galvanised counterflashing over that
        quadn(SR,[(s*(XI-.1),DECK,-ZI+.1),(s*(XI-.1),DECK,ZI-.1),(s*XI,DECK+.1,ZI),(s*XI,DECK+.1,-ZI)],(-s,1,0))
        quadn(SR,[(-XI+.1,DECK,s*(ZI-.1)),(XI-.1,DECK,s*(ZI-.1)),(XI,DECK+.1,s*ZI),(-XI,DECK+.1,s*ZI)],(0,1,-s))
        bx(SF,s*XI-s*.012 if s>0 else s*XI,s*XI if s>0 else s*XI+.012,DECK+.08,DECK+.18,-ZI,ZI)
        bx(SF,-XI,XI,DECK+.08,DECK+.18,s*ZI-.012 if s>0 else s*ZI,s*ZI if s>0 else s*ZI+.012)
        # the cap over the parapet's inner half, to the skin's coping (its inner lip at 6.238 / 4.738), and a drip on the roof side
        bx(SC,*(sorted((s*(XI-.045),s*6.238))),TOP,TOP+.052,-4.738,4.738);bx(SC,-6.238,6.238,TOP,TOP+.052,*(sorted((s*(ZI-.045),s*4.738))))
        bx(SC,*(sorted((s*(XI-.045),s*(XI-.057)))),TOP-.035,TOP+.02,-ZI,ZI);bx(SC,-XI,XI,TOP-.035,TOP+.02,*(sorted((s*(ZI-.045),s*(ZI-.057)))))
    # over the annex the parapet's outside is bare above the annex's deck (the skin runs from x 2.3): block, felts and counterflashing
    fz(SB,4.806,1,-6.3,2.3,3.2,TOP)
    fz(SR,4.812,1,-6.3,2.3,3.205,3.31);bx(SF,-6.3,2.3,3.29,3.38,4.806,4.818)
    # the condenser's curb (its legs at 3.6, the web's box under it from 3.55), the web's roof vent's curb
    bx(SC_,1.35,3.65,DECK,TOP,-2.25,-.75,.01);bx(SF,-3.35,-2.65,DECK,TOP,1.65,2.35,.006)
    # the condenser's line set (the skin's two lines end in the air 35 cm over this deck) down into a pitch pan
    for x,z,r in((2.5+1.8,-1.5-.6,.022),(2.5+1.9,-1.5-.3,.016)):
        y=3.6+(.12 if r>.02 else .1);h.tube(SF,[(x,y,z),(x,y-.04,z),(x,DECK+.04,z)],r,6)
    bx(SF,4.2,4.5,DECK,DECK+.09,-2.2,-1.7,.006)
    # its disconnect on a strut stand, a flex whip into the unit, EMT along the deck on blocks, over the south parapet and down
    DX,DZ=4.0,-1.2
    for z in(DZ-.13,DZ+.13):bx(SF,DX+.04,DX+.08,DECK,DECK+.86,z-.02,z+.02)
    bx(SF,DX+.03,DX+.09,DECK+.4,DECK+.44,DZ-.16,DZ+.16);bx(SF,DX-.07,DX+.07,DECK+.51,DECK+.85,DZ-.13,DZ+.13,.008)
    h.tube(SK,[(DX-.07,DECK+.62,DZ),(DX-.2,DECK+.58,DZ),(3.72,DECK+.7,DZ-.02),(3.6,4.15,DZ-.04),(3.54,4.2,DZ-.04)],.012,6)
    EY=DECK+.075;CX_=5.6
    run=[(DX,DECK+.51,DZ),(DX,EY+.05,DZ),(DX+.05,EY,DZ),(CX_-.05,EY,DZ),(CX_,EY,DZ+.05),(CX_,EY,ZI-.15),(CX_,EY+.05,ZI-.05),(CX_,TOP-.05,ZI-.03),
         (CX_,TOP+.09,ZI+.03),(CX_,TOP+.10,4.9),(CX_,TOP+.09,5.13),(CX_,TOP-.02,5.16),(CX_,3.42,5.14),(CX_,3.3,4.86),(CX_,3.22,4.84),(CX_,1.87,4.84)]
    h.tube(SF,run,.0105,6)
    for i in range(int((ZI-.3-DZ)/1.4)+1):bx(SS,CX_-.05,CX_+.05,DECK,EY-.011,DZ+.4+i*1.4-.08,DZ+.4+i*1.4+.08)
    for x in(DX+.6,DX+1.2):bx(SS,x-.08,x+.08,DECK,EY-.011,DZ-.05,DZ+.05)
    bx(SF,CX_-.15,CX_+.15,1.40,1.87,4.806,4.93,.01)          # the service disconnect on the south wall (the toilet stands from x 2.32 to 4.30)
    bx(SF,CX_-.05,CX_+.05,1.80,1.84,4.93,4.945)
    h.tube(SF,[(CX_,1.40,4.84),(CX_,.4,4.84),(CX_,-.02,4.84)],.0105,6)
    for y in(.35,1.1,2.1,2.75,3.1):bx(SF,CX_-.025,CX_+.025,y,y+.035,4.806,4.858)
    # ---- the annex and the lab: built up to the gravel stop (the skin's coping), 5 mm over the web's slabs
    fy(SR,3.205,-6.3,2.3,4.8,10.8);fy(SR,3.005,12.5,19.3,-6.1,1.1)
    # ---- scuppers: the control room's through the parapet into a wide conductor head over the skin's downspout (at the gravel stops the
    # skin's swan necks already come from under the coping)
    for x,z,s in((-6.3,-4.5,-1),(6.3,-4.5,1),(-6.3,4.5,-1)):
        zc=z+.11 if z<0 else z-.11
        bx(SF,*(sorted((s*(XI-.01),s*6.43))),DECK+.05,DECK+.15,zc-.1,zc+.1)
        bx(SK,*(sorted((s*(XI-.012),s*(XI+.02)))),DECK+.065,DECK+.135,zc-.085,zc+.085)
        bx(SF,*(sorted((s*6.302,s*6.45))),3.28,3.58,min(z,zc)-.09,max(z,zc)+.09,.006)
    # ---- vents: plumbing vents with lead boots (the toilet's by the annex's east edge, the darkroom's on the lab), the control room's ventilator
    for x,y,z,tall in((1.95,3.205,5.45,.42),(17.6,3.005,-4.8,.38)):
        h.lathe(SF,(x,y,z),[(.13,0),(.12,.012),(.06,.09),(.05,.12)],14)
        h.lathe(SK,(x,y,z),[(.045,.06),(.045,tall),(.038,tall),(.038,tall-.06)],12)
    VX,VZ=-4.2,-2.6
    bx(SF,VX-.25,VX+.25,DECK,DECK+.25,VZ-.25,VZ+.25,.008)
    b=DECK+.25
    h.lathe(SF,(VX,b,VZ),[(.17,0),(.17,.24)],16)
    h.lathe(SF,(VX,b,VZ),[(.33,.16),(.34,.21),(.29,.28),(.09,.33),(.0,.335)],16)
    h.lathe(SF,(VX,b,VZ),[(.17,.16),(.33,.16)],16);h.lathe(SF,(VX,b,VZ),[(.33,.161),(.17,.161)],16)
    for k in range(4):
        a=k*math.pi/2+.4;h.box(SF,(VX+math.cos(a)*.25,b+.2,VZ+math.sin(a)*.25),(.012,.09,.03),-a)
    # ---- windows: hollow-metal frames set in the reveal (glass behind at -4.56), a transom; precast sills 5 cm proud
    for x0,x1,y0,y1 in bays:
        Z0,Z1=-4.70,-4.62
        bx(ST,x0,x0+.05,y0,y1,Z0,Z1);bx(ST,x1-.05,x1,y0,y1,Z0,Z1);bx(ST,x0,x1,y1-.05,y1,Z0,Z1);bx(ST,x0,x1,y0,y0+.05,Z0,Z1);bx(ST,x0+.05,x1-.05,1.95,1.99,Z0,Z1)
        bx(SC_,x0-.06,x1+.06,y0-.065,y0+.004,-4.862,Z0,.006)
    x0,x1,y0,y1=dale
    Z0,Z1=10.70,10.78
    bx(ST,x0,x0+.05,y0,y1,Z0,Z1);bx(ST,x1-.05,x1,y0,y1,Z0,Z1);bx(ST,x0,x1,y1-.05,y1,Z0,Z1);bx(ST,x0,x1,y0,y0+.05,Z0,Z1)
    bx(SC_,x0-.06,x1+.06,y0-.065,y0+.004,Z1,10.862,.006)
    # ---- doors: hollow-metal frames 5 cm on the wall face, a galvanised drip cap over each (the leaves are the game's own, untouched)
    for x,s,z0,z1,top in((6.3,1,1.1,2.1,2.12),(-6.3,-1,5.22,6.18,2.12),(12.6,-1,-1.7,-.7,2.1)):
        a,b_=sorted((x,x+s*.03))
        bx(ST,a,b_,0,top+.05,z0-.05,z0);bx(ST,a,b_,0,top+.05,z1,z1+.05);bx(ST,a,b_,top,top+.05,z0-.05,z1+.05)
        a,b_=sorted((x,x+s*.10));bx(SF,a,b_,top+.08,top+.102,z0-.1,z1+.1)
    ob2,tr=G.build(h,'SM_Lived_SaroShell')
    Export=ROOT/'Export';Export.mkdir(exist_ok=True)
    vs=[v.co for v in ob2.data.vertices];bd=[[min(v[k] for v in vs) for k in range(3)],[max(v[k] for v in vs) for k in range(3)]]
    if 'render' in sys.argv:shell_pictures(skin,ob2)
    tr=G.export_fbx(ob2,Export/'SM_Lived_SaroShell.fbx')
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Lived_SaroShell.blend'))
    used={m.name for m in ob2.data.materials}
    (ROOT.parent/'lived-shell-materials.json').write_text(json.dumps([{'name':n,'reuse':SHELL_MATS[n]} for n in sorted(used)],indent=1))
    (ROOT.parent/'lived-shell-contract.json').write_text(json.dumps({'export_dir':'saro/Export','meshes':{'SM_Lived_SaroShell':{'triangles':tr,'materials':sorted(used),'bounds_local_m':bd}}},indent=1))
    print('DONE',tr,sorted(used),bd)
def shell_pictures(skin,shell_ob):
    """Clay, material and texel-checker pictures of the shell over the skin (Cycles on the CPU), to S47_SHELL_PICS."""
    import os
    out=Path(os.environ.get('S47_SHELL_PICS',str(Path.home()/'scratch-bm/saro-shell-20261127')));out.mkdir(parents=True,exist_ok=True)
    fab=Path(os.environ.get('S47_FAB_SURFACES',str(Path.home()/'Assets/fab-20261126/prepared/surfaces')))
    sc=bpy.context.scene
    sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=24;sc.cycles.use_denoising=True
    sc.render.threads_mode='FIXED';sc.render.threads=max(2,(os.cpu_count() or 4)-4)
    sc.render.resolution_x,sc.render.resolution_y=1280,720
    try:sc.view_settings.view_transform='AgX'
    except TypeError:pass
    w=bpy.data.worlds.new('W');sc.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.42,.5,.62,1);w.node_tree.nodes['Background'].inputs[1].default_value=.6
    sun=bpy.data.objects.new('Sun',bpy.data.lights.new('Sun','SUN'));sc.collection.objects.link(sun);sun.data.energy=3.2;sun.rotation_euler=(math.radians(50),0,math.radians(150))
    # ground and the web's walls behind the skin, so the views read (three (x,y,z) -> Blender (x,-z,y))
    me=bpy.data.meshes.new('ground');me.from_pydata([(-60,-60,-.02),(80,-60,-.02),(80,60,-.02),(-60,60,-.02)],[],[(0,1,2,3)]);gob=bpy.data.objects.new('ground',me);sc.collection.objects.link(gob)
    def flat(name,rgb,rough=.8,metal=0.):
        m=bpy.data.materials.new(name);m.use_nodes=True;p=m.node_tree.nodes['Principled BSDF'];p.inputs['Base Color'].default_value=(*rgb,1);p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metal;return m
    gob.data.materials.append(flat('ground',(.33,.27,.2),1.))
    def texmat(name,role):
        m=bpy.data.materials.new(name+'_pic');m.use_nodes=True;N=m.node_tree.nodes;L=m.node_tree.links;p=N['Principled BSDF']
        tc=N.new('ShaderNodeTexCoord');mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.5,.5,.5);L.new(tc.outputs['UV'],mp.inputs['Vector'])
        def img(suffix,non_color=False):
            t=N.new('ShaderNodeTexImage');t.image=bpy.data.images.load(str(fab/f'T_Fab1126_{role}_{suffix}.png'));L.new(mp.outputs['Vector'],t.inputs['Vector'])
            if non_color:t.image.colorspace_settings.name='Non-Color'
            return t
        L.new(img('BaseColor').outputs['Color'],p.inputs['Base Color'])
        orh=img('ORH',True);sp=N.new('ShaderNodeSeparateColor');L.new(orh.outputs['Color'],sp.inputs['Color']);L.new(sp.outputs['Green'],p.inputs['Roughness'])
        nm=N.new('ShaderNodeNormalMap');nt=img('Normal',True);L.new(nt.outputs['Color'],nm.inputs['Color']);L.new(nm.outputs['Normal'],p.inputs['Normal'])
        return m
    def checker(name):
        m=bpy.data.materials.new(name);m.use_nodes=True;N=m.node_tree.nodes;L=m.node_tree.links;p=N['Principled BSDF']
        tc=N.new('ShaderNodeTexCoord');ck=N.new('ShaderNodeTexChecker');ck.inputs['Scale'].default_value=2.;ck.inputs['Color1'].default_value=(.8,.8,.8,1);ck.inputs['Color2'].default_value=(.15,.3,.6,1)
        L.new(tc.outputs['UV'],ck.inputs['Vector']);L.new(ck.outputs['Color'],p.inputs['Base Color']);return m
    keep_skin=[s.material for s in skin.material_slots];keep_shell=[s.material for s in shell_ob.material_slots]
    clay=flat('clay',(.6,.6,.6),.7);skin_flat=flat('skin',(.62,.56,.46),.9);ck=checker('checker')
    views={'yard':((15.,1.7,24.),(1.,2.6,6.)),'aerial':((-18.,13.,26.),(5.,2.,1.)),'annexroof':((-4.5,4.9,10.4),(2.5,3.4,-2.)),
           'north':((-3.,1.7,-13.),(-1.,1.9,-4.8)),'labdoor':((8.,1.7,-1.2),(12.6,1.6,-1.2)),'deck':((-9.,7.5,-8.),(1.,3.4,0.))}
    cam=bpy.data.objects.new('Cam',bpy.data.cameras.new('Cam'));sc.collection.objects.link(cam);sc.camera=cam;cam.data.lens=24
    from mathutils import Vector
    def B(p):return Vector((p[0],-p[2],p[1]))
    for mode in('clay','mat','checker'):
        for i,sl in enumerate(skin.material_slots):sl.material=clay if mode!='mat' else skin_flat
        for i,sl in enumerate(shell_ob.material_slots):
            n=keep_shell[i].name
            if mode=='clay':sl.material=clay
            elif mode=='checker':sl.material=ck
            elif n in SHELL_PICS:sl.material=texmat(n,SHELL_PICS[n])
            else:sl.material=flat(n+'_pic',SHELL_FLAT[n][:3],SHELL_FLAT[n][3],SHELL_FLAT[n][4])
        for v,(eye,at) in views.items():
            if mode=='checker' and v not in('aerial','north'):continue
            cam.location=B(eye);cam.rotation_euler=(B(at)-B(eye)).to_track_quat('-Z','Y').to_euler()
            sc.render.filepath=str(out/f'{mode}-{v}.png');bpy.ops.render.render(write_still=True)
    for i,sl in enumerate(skin.material_slots):sl.material=keep_skin[i]
    for i,sl in enumerate(shell_ob.material_slots):sl.material=keep_shell[i]
    for o in(sun,gob,cam):bpy.data.objects.remove(o)
ob,tr=G.build(g,'SM_Lived_SaroExterior',uvscale={BLOCK:1.6,WING:1.6,COP:2.,GALV:1.5,RUST:1.5})
if SHELL:
 shell(ob,bays,DALE_WIN)
else:
 Export=ROOT/'Export'
 tr=G.export_fbx(ob,Export/'SM_Lived_SaroExterior.fbx')
 vs=[v.co for v in ob.data.vertices];bd=[[min(v[k] for v in vs) for k in range(3)],[max(v[k] for v in vs) for k in range(3)]]
 bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'Lived_Saro.blend'))
 BL={'base_color':'textures/T_Lived_Block_BC.png','roughness':'textures/T_Lived_Block_R.png','normal':'textures/T_Lived_Block_N.png'}
 EN={'base_color':'textures/T_Lived_Enamel_BC.png','roughness':'textures/T_Lived_Enamel_R.png'}
 rows=[{'name':WING,'textures':BL,'texture_tint_linear':[.74,.71,.65],'roughness':.85,'metallic':0,'specular':.3,'normal_strength':.9,'normal_convention':'DirectX','base_color_linear':[1,1,1,1]},{'name':BLOCK,'textures':BL,'texture_tint_linear':[.80,.74,.62],'roughness':.85,'metallic':0,'specular':.3,'normal_strength':.9,'normal_convention':'DirectX','base_color_linear':[1,1,1,1]},
  {'name':DIRT,'textures':{'base_color':'textures/T_Lived_OutGrime_BC.png'},'texture_tint_linear':[1,1,1],'roughness':.9,'metallic':0,'specular':.2,'opacity_from_base_color':True,'alpha_mode':'dithered_masked','base_color_linear':[1,1,1,1]},
  {'name':COP,'textures':EN,'texture_tint_linear':[.30,.30,.28],'metallic':.7,'specular':.5,'roughness':.55,'base_color_linear':[1,1,1,1]},
  {'name':GALV,'textures':EN,'texture_tint_linear':[.40,.40,.38],'metallic':.75,'specular':.5,'roughness':.55,'base_color_linear':[1,1,1,1]},
  {'name':RUST,'textures':EN,'texture_tint_linear':[.26,.115,.05],'metallic':.1,'specular':.35,'roughness':.85,'base_color_linear':[1,1,1,1]},
  {'name':CAB,'reuse':'/Game/Lived/Control/Materials/M_Lived_CableBlack'},{'name':CABG,'reuse':'/Game/Lived/Control/Materials/M_Lived_CableGrey'},{'name':'M_Lived_BlackPlastic','reuse':'/Game/Lived/Control/Materials/M_Lived_BlackPlastic'}]
 used={m.name for m in ob.data.materials}
 (ROOT.parent/'lived-saro-materials.json').write_text(json.dumps([r for r in rows if r['name'] in used],indent=1))
 (ROOT.parent/'lived-saro-contract.json').write_text(json.dumps({'export_dir':'saro/Export','meshes':{'SM_Lived_SaroExterior':{'triangles':tr,'materials':sorted(used),'bounds_local_m':bd}}},indent=1))
 print('DONE',tr,sorted(used))
