"""Where the farm's dressing stands (FARM-AIR-20261106-13). The one place to move a prop: edit the tables, then
  python3 layout.py            checks them against what the game uses on the farm and draws <root>/Preview/layout.png (needs Pillow for the map)
  python3 layout.py --cpp      also writes unreal/Signal47/Source/Signal47/Private/S47FarmDressingRows.inl
Road-local metres as S47FarmWorld (x east, z south). A yaw is where a mesh's +x points: 0 east, 90 north, 180 west, 270 south.
`barn`, `shed` and `house` rows are in that building's own metres (x east, y north) and follow its turn (S47FarmBuildings::Sites)."""
import math,os,sys
from pathlib import Path
YAW=.12
SITES={'barn':(136.,170.,YAW),'shed':(116.5,170.,YAW)}
def to_road(site,x,y):
    sx,sz,yaw=SITES[site];c,n=math.cos(yaw),math.sin(yaw);return (sx+x*c-y*n,sz-x*n-y*c)
def site_yaw(site,yaw):return yaw+math.degrees(SITES[site][2])
def rz(x):return 196+(x-15)*.012+math.sin(x*.021)*1.2      # S47RoadTerrain::RanchZ
P='/Game/Lived/Farmyard/SM_Yard_'
COVER,FIT,NOSHADOW,OPEN=1,2,4,8      # OPEN: one walks through or under it (a line, a gate stood open): no solid is asked of it
# name, mesh, frame, x, z (or y), yaw, flags, cull distance in metres
PROPS=[
 # the machine shed and the row west of it
 ('tractor','Tractor','shed',-3.08,-.1,270,COVER,350),
 ('disc','DiscHarrow','road',107.9,169.2,100,0,300),
 ('rake','HayRake','road',108.6,160.4,190,0,300),
 ('scrap','ScrapPile','road',119.,162.4,10,COVER,300),
 ('fuel','FuelTank','road',110.2,176.2,97,COVER,400),
 ('tyres','/Game/EastWing/Props/Workshop/SM_EW_TyreStack','road',110.9,169.6,0,FIT,200),
 ('cans','/Game/EastWing/Props/Extras/SM_EW_JerryCans','road',111.4,177.2,0,FIT,150),
 # hay east of the barn, and by its doors
 ('stack','BaleStack','road',149.5,168.5,97,COVER,450),
 ('round1','RoundBale','road',150.,175.2,97,COVER,400),('round2','RoundBale','road',150.16,176.46,277,COVER,400),('round3','RoundBale','road',150.3,177.72,97,COVER,400),
 ('bale1','HayBale','barn',5.3,-6.05,4,0,200),('bale2','HayBale','barn',6.25,-6.1,-8,0,200),('bale3','HayBale','barn',5.8,-6.6,60,0,200),
 ('hydrant_barn','Hydrant','barn',-5.2,-6.0,200,0,150),
 # the working pen by the windmill, the chute and the trailer backed up to it
 ('chute','LoadingChute','road',157.1,215.5,90,COVER,400),
 ('trailer','StockTrailer','road',157.1,207.9,90,COVER,450),
 ('corral_gate','PipeGate','road',149.4,215.5,250,OPEN,300),
 ('lick_tank','SaltLick','road',154.2,212.6,200,0,200),
 # the cattle pen: its gates stood open, bunks along the fence, the ring feeder in the empty corner, salt by the trough
 ('pen_gate_w','PipeGate','road',66.,215.,105,OPEN,300),('pen_gate_e','PipeGate','road',75.,215.,78,OPEN,300),
 ('bunk1','FeedBunk','road',40.,214.2,0,0,250),('bunk2','FeedBunk','road',46.4,214.25,2,0,250),
 ('feeder','BaleFeeder','road',35.5,220.5,30,COVER,400),
 ('lick_pen','SaltLick','road',78.5,247.4,90,0,200),
 # round the house (clear of both houses: the old one-storey one and V2 with its outside stair and walk strip on the pen's side)
 ('pickup','/Game/Free/Vehicles/pickup_c10_1966/StaticMeshes/pickup_c10_1966','road',108.6,221.4,90,FIT|COVER,450),
 ('propane','PropaneTank','road',101.2,229.8,0,COVER,350),
 ('clothesline','Clothesline','road',93.5,233.6,90,OPEN,300),
 ('burn','BurnBarrel','road',106.8,231.6,0,0,250),
 ('woodpile','Woodpile','road',104.6,223.6,90,0,200),
 ('hydrant_house','Hydrant','road',106.6,213.2,300,0,150),
 ('doghouse','DogHouse','road',91.,209.8,140,COVER,250),
 ('coop','ChickenCoop','road',85.5,220.4,270,COVER,300),
 ('barrow','Wheelbarrow','road',86.9,218.4,30,0,200),
 # water for the alfalfa: the check at the field's corner
 ('headgate','Headgate','road',99.4,187.9,180,0,300),
]
# name, mesh, x0, z0, x1, z1, the mesh's own span, flags, cull. Drawn as instances of one mesh (S47FarmDressing).
RUNS=[
 ('field_fence_s','BarbedSpan',104.,189.5,30.,189.5,3.6,NOSHADOW,250),
 ('field_fence_e','BarbedSpan',104.,152.,104.,189.5,3.6,NOSHADOW,250),
 ('gated_pipe','GatedPipe',96.,188.4,42.,188.4,9.,NOSHADOW,250),
 ('corral_n1','PipePanel',149.4,215.5,156.6,215.5,3.6,0,300),('corral_n2','PipePanel',157.6,215.5,160.2,215.5,3.6,0,300),
 ('corral_e','PipePanel',160.2,215.5,160.2,226.3,3.6,0,300),
 ('corral_s1','PipePanel',160.2,226.3,156.6,226.3,3.6,0,300),('corral_s2','PipePanel',153.,226.3,149.4,226.3,3.6,0,300),
 ('corral_w','PipePanel',149.4,226.3,149.4,219.1,3.6,0,300),
]
# The interiors, each laid over its building at the building's own anchor. `when`: which house stands ('v1' the one-storey house,
# 'v2' Tom's two-storey shell, S47FarmHouseV2::Has; '' always).
SETS=[('house','HouseDressing','house','v1',0,70),('house_v2','HouseDressingV2','house','v2',0,70),('barn','BarnDressing','barn','',COVER,160),('shed','ShedDressing','shedA','',0,120)]
# What holds the truck and one on foot (US47World::ReconcileFarm), each with the row it belongs to: it is there only while that row
# is drawn. ('c', frame, x, z, r, owner) or ('b', x0, x1, z0, z1, owner) road-local.
SOLIDS=[
 ('c','shed',-3.08,-1.0,.95,'tractor'),('c','shed',-3.08,.75,.95,'tractor'),('c','shed',-.75,2.2,.6,'shed'),('c','shed',.35,2.15,.45,'shed'),
 ('c','road',107.9,169.2,1.5,'disc'),('c','road',108.6,160.4,1.6,'rake'),('c','road',119.3,162.5,1.4,'scrap'),('c','road',110.2,176.2,.85,'fuel'),('c','road',110.9,169.6,.5,'tyres'),('c','road',111.4,177.2,.4,'cans'),
 ('c','road',149.27,166.6,1.5,'stack'),('c','road',149.5,168.5,1.5,'stack'),('c','road',149.73,170.4,1.5,'stack'),('c','road',150.,175.2,.8,'round1'),('c','road',150.16,176.46,.8,'round2'),('c','road',150.3,177.72,.8,'round3'),
 ('c','barn',5.75,-6.2,.6,'bale1'),
 ('c','barn',-3.4,3.7,.9,'barn'),('c','barn',-2.25,3.7,.9,'barn'),('c','barn',-2.9,.1,.75,'barn'),('c','barn',-3.55,-5.05,.42,'barn'),('c','barn',-2.9,-5.05,.42,'barn'),('c','barn',-2.3,-5.05,.42,'barn'),
 ('c','barn',6.6,2.6,.45,'barn'),('c','barn',6.6,4.2,.45,'barn'),
 ('c','road',157.1,214.7,.7,'chute'),('c','road',157.1,213.4,.7,'chute'),('c','road',157.1,212.1,.7,'chute'),('c','road',157.1,210.9,.7,'chute'),
 ('c','road',157.1,209.3,1.2,'trailer'),('c','road',157.1,207.9,1.2,'trailer'),('c','road',157.1,206.5,1.2,'trailer'),
 ('b',149.4,156.6,215.5,215.5,'corral_n1'),('b',157.6,160.2,215.5,215.5,'corral_n2'),('b',160.2,160.2,215.5,226.3,'corral_e'),('b',156.6,160.2,226.3,226.3,'corral_s1'),('b',149.4,153.,226.3,226.3,'corral_s2'),('b',149.4,149.4,219.1,226.3,'corral_w'),
 ('c','road',39.,214.2,.45,'bunk1'),('c','road',40.,214.2,.45,'bunk1'),('c','road',41.,214.2,.45,'bunk1'),('c','road',45.4,214.25,.45,'bunk2'),('c','road',46.4,214.25,.45,'bunk2'),('c','road',47.4,214.25,.45,'bunk2'),
 ('c','road',35.5,220.5,1.3,'feeder'),
 ('c','road',108.6,220.2,1.1,'pickup'),('c','road',108.6,222.6,1.1,'pickup'),
 ('c','road',100.3,229.8,.6,'propane'),('c','road',101.2,229.8,.6,'propane'),('c','road',102.1,229.8,.6,'propane'),('c','road',106.8,231.6,.35,'burn'),
 ('c','road',104.6,223.6,.45,'woodpile'),('c','road',86.9,218.4,.5,'barrow'),
 ('c','road',91.,209.8,.6,'doghouse'),('c','road',85.5,220.4,1.0,'coop'),('c','road',85.5,222.3,.85,'coop'),('c','road',85.5,223.9,.85,'coop'),
 ('c','road',99.2,187.9,.9,'headgate'),
]
# FIT-SOLIDS-20261125 (Looks M6, the farm): two rows' circles stood off what is drawn. "drive saro#381": the hay rake's one circle
# (r 1.6 round its origin) where the rake is a slanted row of five tined wheels, 47 % of the circle's edge over bare ground;
# "drive saro#386": the bale stack's three circles (r 1.5, 1.9 m apart) reach a metre past each end of the 4.65 m stack.
# In their place while s47.farm.FitSolids is 1 (S47FarmDressing): circles on the mesh's own parts (yard_props.py hay_rake: wheels
# at (-1.6 + 0.8 i, -1 + 0.5 i), 0.74 round, the tyres, the drawbar's stand; bale_stack(5, 6, ...): 4.65 x 2.81 m), in the mesh's
# own metres (x, z), turned by the row's yaw as the game turns the mesh (S47FarmDressing::Reconcile: Unreal yaw = -yaw). The wheels'
# circles are 0.6 round (the wheels, 60 degrees across the row, reach 0.64 out of it): measured as S47Blockers does (every half metre
# of the edge, something drawn within 0.35 m), the old circle is 48 % bare, these at most 12 %.
def fitted(owner,parts):
    p=[q for q in PROPS if q[0]==owner][0];x0,z0,a=p[3],p[4],math.radians(p[5]);c,n=math.cos(a),math.sin(a)
    return [('c','road',round(x0+x*c+z*n,3),round(z0-x*n+z*c,3),r,owner) for x,z,r in parts]
FIT=fitted('rake',[(-1.6+i*.8,-1.+i*.5,.6) for i in range(5)]+[(-1.2,.57,.3),(1.3,-.23,.3),(2.8,-.55,.25)])+\
    fitted('stack',[(-1.2,0.,1.3),(0.,0.,1.3),(1.2,0.,1.3)])
FIT_OWNERS=sorted({t[-1] for t in FIT})
def solids_road(fit=False):
    if fit:return [('c',s[2],s[3],s[4],s[5]) for s in FIT]
    out=[]
    for s in SOLIDS:
        if s[0]=='b':out.append(s)
        else:
            x,z=(s[2],s[3]) if s[1]=='road' else to_road(s[1],s[2],s[3]);out.append(('c',x,z,s[4],s[5]))
    return out
def props_road():
    out=[]
    for name,mesh,frame,x,z,yaw,flags,cull in PROPS:
        if frame!='road':x,z=to_road(frame,x,z);yaw=site_yaw(frame,yaw)
        out.append((name,mesh if mesh.startswith('/') else P+mesh,x,z,yaw%360,flags,cull))
    return out
# ------------------------------------------------------------------ what must stay free
def keep_clear():
    """(x, z, radius, what): places the game walks, drives, looks from or stands something on."""
    K=[]
    for x in range(6,127,2):K.append((x,rz(x),2.6,'the ranch road'))
    a=(114,rz(114)-.6);b=to_road('barn',1.8,-6.5)
    for i in range(21):K.append((a[0]+(b[0]-a[0])*i/20,a[1]+(b[1]-a[1])*i/20,2.4,'the ruts to the barn'))
    for y in [v*.5 for v in range(-40,11)]:K.append((*to_road('barn',1.3,y),.9,'the barn aisle and the way to its doors'))
    for y in [v*.5 for v in range(-11,11)]:K.append((*to_road('barn',1.8,y),.9,'the barn aisle (mission)'))
    K.append((*to_road('barn',6.6,-.3),1.2,'the middle east stall (mission)'));K.append((*to_road('barn',1.8,5.2),1.,'the barn back door'))
    K.append((*to_road('barn',1.0,.6),.8,'the loft ladder'))
    K+=[(98,209,2.,'the yard in front of the house (mission)'),(128,196,2.,'mission spot'),(95,205,1.5,'the dog\'s home'),(60,240,6.,'the farm site\'s middle: hoof prints, casts')]
    for cx,cz in((-27.,538.5),(-33.5,542.),(-26.5,549.5),(-40.5,547.5),(-30.5,557.5),(-46.,556.),(-38.,563.5),(-52.5,566.5),(-34.,575.)):K.append((cx+92,cz-316,3.,'a cow'))
    K+=[(76,251,1.6,'the trough')]
    for z in(213.,214.5,216.):K.append((98,z,1.3,'the front door and steps'))
    for z in(225.5,227.,228.3):K.append((98,z,1.3,'the back door'))
    for x in(67.5,70.5,73.5):K.append((x,215,1.4,'the pen\'s gateway'))
    K.append((83.5,209.8,1.5,'the feed shed\'s door'));K.append((104.6,219.,.8,'the east window (glow, door visit)'))
    for y in(-2.,-.8,.4):K.append((*to_road('shed',-.1,y),.8,'the machine shed\'s middle bay'))
    for y in(-2.,-.5):K.append((*to_road('shed',3.,y),.9,'the machine shed\'s east bay'))
    for i in range(9):K.append((124.4,164.+i*1.5,1.2,'the way between the shed and the barn'))
    for i in range(9):K.append((146.2,163.+i*1.8,1.1,'the way behind the barn'))
    path=[(79,203),(70,212),(70,220),(55,240),(70,220),(70,212),(79,203),(91,200)]   # S47FarmWorldTest's walk into the pasture and back
    for (ax,az),(bx_,bz) in zip(path,path[1:]):
        for i in range(11):K.append((ax+(bx_-ax)*i/10,az+(bz-az)*i/10,1.,'the farm test\'s walk'))
    for vx,vz in((137.5,186),(125,191),(117,180),(90,213),(86,260)):K.append((vx,vz,1.2,'a test\'s standing place'))
    # ALDERETE-V2 (plan.py; road = (104 - x, 216 + y)): its outside stair T2 and the walk strip along that wall, D03 under the landing
    for i in range(9):K.append((90.5,214.+i*1.45,1.6,'V2: the outside stair and the walk strip'))
    K.append((91.2,223.8,1.4,'V2: D03'))
    K.append((146,214,1.9,'the windmill'));K.append((150.7,210.2,2.6,'the stock tank'))
    return K
BUILDINGS=[(127.3,144.7,163.5,176.5,'barn'),(111.6,121.4,166.6,173.3,'machine shed'),(82.,87.,204.5,208.5,'feed shed'),(92.,104.,214.,225.,'house')]
def check():
    bad=[];S=solids_road()+solids_road(True);K=keep_clear()
    for s in S:
        pts=[(s[1],s[2],s[3])] if s[0]=='c' else [(s[1]+(s[2]-s[1])*i/20,s[3]+(s[4]-s[3])*i/20,0.) for i in range(21)]
        for x,z,r in pts:
            if not(27<=x<=161 and 150<=z<=268):bad.append(f'solid {s} lies outside the farm\'s open ground')
            for kx,kz,kr,what in K:
                if math.hypot(x-kx,z-kz)<r+kr:bad.append(f'solid at {x:.1f},{z:.1f} r{r} within {what} ({kx:.1f},{kz:.1f} r{kr})')
    names={p[0] for p in PROPS}|{r[0] for r in RUNS}|{t[0] for t in SETS}
    for t in SOLIDS:
        if t[-1] not in names:bad.append(f'solid {t} belongs to no row')
    for x0,x1,z0,z1,b in ((90.36,104.,216.,225.,'V2 house and its outside stair'),):
        for t in S:
            if t[0]=='c' and x0-t[3]<t[1]<x1+t[3] and z0-t[3]<t[2]<z1+t[3]:bad.append(f'solid at {t[1]:.1f},{t[2]:.1f} reaches into the {b}')
    for name,mesh,x,z,yaw,flags,cull in props_road():
        for x0,x1,z0,z1,b in BUILDINGS:
            frame=[p for p in PROPS if p[0]==name][0][2]
            if x0<x<x1 and z0<z<z1 and frame=='road':bad.append(f'{name} stands inside the {b}')
    return sorted(set(bad))
def draw(path):
    from PIL import Image,ImageDraw
    X0,X1,Z0,Z1,S=20,170,145,275,10;im=Image.new('RGB',((X1-X0)*S,(Z1-Z0)*S),(196,170,130));d=ImageDraw.Draw(im)
    def T(x,z):return ((x-X0)*S,(z-Z0)*S)
    for kx,kz,kr,what in keep_clear():d.ellipse((*T(kx-kr,kz-kr),*T(kx+kr,kz+kr)),fill=(170,200,150))
    for x0,x1,z0,z1,b in BUILDINGS:d.rectangle((*T(x0,z0),*T(x1,z1)),fill=(120,100,90));d.text(T(x0+.3,z0+.3),b,fill=(255,255,255))
    d.rectangle((*T(30,215),*T(80,265)),outline=(90,60,40),width=2)
    for s in solids_road():
        if s[0]=='c':d.ellipse((*T(s[1]-s[3],s[2]-s[3]),*T(s[1]+s[3],s[2]+s[3])),outline=(200,30,30),width=2)
        else:d.line((*T(s[1],s[3]),*T(s[2],s[4])),fill=(200,30,30),width=3)
    for name,mesh,x0,z0,x1,z1,span,flags,cull in RUNS:d.line((*T(x0,z0),*T(x1,z1)),fill=(40,40,160),width=1)
    for name,mesh,x,z,yaw,flags,cull in props_road():
        a=math.radians(yaw);d.line((*T(x,z),*T(x+math.cos(a)*1.5,z-math.sin(a)*1.5)),fill=(0,0,0),width=2);d.ellipse((*T(x-.2,z-.2),*T(x+.2,z+.2)),fill=(0,0,0));d.text(T(x+.3,z+.2),name,fill=(20,20,20))
    im.save(path)
def cpp(path):
    L=['// Generated by python3 unreal/ArtSource/Lived/farmyard/layout.py --cpp (FARM-AIR-20261106-13). Edit the tables there, not here.',
       '// Road-local metres. Yaw: where the mesh\'s +x points, 0 east, 90 north. Flags: 1 stops a ray and a look, 2 a mesh of another kit set down by its bounds,',
       '// 4 no shadow, 8 walked through or under (no solid asked of it). Cull in metres.',
       'const FPropRow PropRows[]={']
    for name,mesh,x,z,yaw,flags,cull in props_road():
        leaf=mesh.rsplit('/',1)[1];L.append(f' {{TEXT("{name}"),TEXT("{mesh}.{leaf}"),{x:.3f},{z:.3f},{yaw:.2f},{flags},{cull}}},')
    L+=['};','const FRunRow RunRows[]={']
    for name,mesh,x0,z0,x1,z1,span,flags,cull in RUNS:L.append(f' {{TEXT("{name}"),TEXT("{P}{mesh}.SM_Yard_{mesh}"),{x0},{z0},{x1},{z1},{span},{flags},{cull}}},')
    L+=['};','// When: v1 the one-storey house, v2 Tom\'s two-storey shell, empty always.','const FSetRow SetRows[]={']
    for name,mesh,site,when,flags,cull in SETS:L.append(f' {{TEXT("{name}"),TEXT("{P}{mesh}.SM_Yard_{mesh}"),TEXT("{site}"),TEXT("{when}"),{flags},{cull}}},')
    L+=['};','// Circles (x, z, radius) and thin boxes (x0, x1, z0, z1): what holds the truck and one on foot, and the row each belongs to.','const FSolidRow SolidRows[]={']
    for s in solids_road():L.append(f' {{true,{s[1]:.3f},{s[2]:.3f},{s[3]},0,TEXT("{s[4]}")}},' if s[0]=='c' else f' {{false,{s[1]},{s[2]},{s[3]},{s[4]},TEXT("{s[5]}")}},')
    L+=['};','// FIT-SOLIDS-20261125: these rows\' circles on the mesh\'s own parts, in the place of their rows above while s47.farm.FitSolids is 1.','const FSolidRow FitSolidRows[]={']
    for s in solids_road(True):L.append(f' {{true,{s[1]:.3f},{s[2]:.3f},{s[3]},0,TEXT("{s[4]}")}},')
    L+=['};','const TCHAR* const FitOwners[]={'+','.join(f'TEXT("{o}")' for o in FIT_OWNERS)+'};']
    L+=['// What the game itself uses on the farm (layout.py keep_clear): no solid may reach into these. x, z, radius.','const FClearRow ClearRows[]={']
    for kx,kz,kr,what in keep_clear():L.append(f' {{{kx:.3f},{kz:.3f},{kr},TEXT("{what}")}},')
    L.append('};')
    Path(path).write_text('\n'.join(L)+'\n')
if __name__=='__main__':
    bad=check()
    for b in bad:print('BAD',b)
    print(len(PROPS),'props',len(RUNS),'runs',len(SETS),'sets',len(SOLIDS),'solids',len(keep_clear()),'clear spots;','OK' if not bad else f'{len(bad)} faults')
    root=Path(os.environ.get('S47_YARD_ROOT',str(Path.home()/'scratch-bm/farm-real-20261118')))
    try:(root/'Preview').mkdir(parents=True,exist_ok=True);draw(root/'Preview'/'layout.png')
    except ImportError:print('no Pillow: map not drawn')
    if '--cpp' in sys.argv and not bad:
        out=Path(__file__).resolve().parents[3]/'Signal47/Source/Signal47/Private/S47FarmDressingRows.inl';cpp(out);print('wrote',out)
    sys.exit(1 if bad else 0)
