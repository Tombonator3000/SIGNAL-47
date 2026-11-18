"""Own procedural maps for the farm's dressing (FARM-AIR-20261106-13). No downloads, no photos.
  <python with numpy and Pillow> yard_tex.py <out dir>
Writes T_Yard_Hay_BC/N/R, T_Yard_WornPaint_BC/R, T_Yard_Rust_BC/R, T_Yard_Burlap_BC and the print atlas T_Yard_Print_BC.
Normals are DirectX (green down), as the rest of the project. Fonts are the project's own (Content/Fonts)."""
import math,sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageFont
sys.path.insert(0,str(Path(__file__).resolve().parent))
from yard_atlas import CELLS,N
OUT=Path(sys.argv[1]);OUT.mkdir(parents=True,exist_ok=True)
FONTS=Path.home()/'SIGNAL-47/unreal/Signal47/Content/Fonts'
def font(name,size):return ImageFont.truetype(str(FONTS/name),size)
OSW,SER,SERB,HAND='Oswald-Medium.ttf','LiberationSerif-Regular.ttf','LiberationSerif-Bold.ttf','ReenieBeanie-Regular.ttf'
def vn(rng,nx,ny,n=N):
    g=rng.random((ny,nx)).astype(np.float32);g=np.pad(g,((0,1),(0,1)),mode='wrap')
    tx=np.arange(n,dtype=np.float32)*nx/n;ty=np.arange(n,dtype=np.float32)*ny/n
    ix,iy=tx.astype(int),ty.astype(int);fx,fy=tx-ix,ty-iy;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy)
    a=g[iy[:,None],ix[None,:]]*(1-fx)[None,:]+g[iy[:,None],ix[None,:]+1]*fx[None,:]
    b=g[iy[:,None]+1,ix[None,:]]*(1-fx)[None,:]+g[iy[:,None]+1,ix[None,:]+1]*fx[None,:]
    return a*(1-fy)[:,None]+b*fy[:,None]
def fbm(rng,nx,ny,octs=4,gain=.5):
    out=np.zeros((N,N),np.float32);amp=1.;tot=0.
    for i in range(octs):out+=vn(rng,nx*2**i,ny*2**i)*amp;tot+=amp;amp*=gain
    return out/tot
def sst(a,b,v):
    t=np.clip((v-a)/(b-a),0,1);return t*t*(3-2*t)
def save_rgb(name,a):Image.fromarray(np.clip(a,0,255).astype('uint8'),'RGB').save(OUT/name)
def save_l(name,a):Image.fromarray(np.clip(a*255,0,255).astype('uint8'),'L').save(OUT/name)
def save_n(name,h,strength):
    dx=(np.roll(h,-1,1)-np.roll(h,1,1))*.5*strength;dy=(np.roll(h,-1,0)-np.roll(h,1,0))*.5*strength
    n=np.stack([-dx,dy,np.ones_like(h)],axis=2);n/=np.linalg.norm(n,axis=2)[:,:,None]
    save_rgb(name,(n*.5+.5)*255)
def hay():
    # Stems laid mostly one way, in three depths: each stroke drawn nine times so the map tiles.
    rng=np.random.default_rng(1986);img=Image.new('RGB',(N,N),(58,44,22));hgt=Image.new('L',(N,N),30)
    d=ImageDraw.Draw(img);dh=ImageDraw.Draw(hgt)
    for layer,(count,lum) in enumerate(((5200,.55),(4200,.8),(2600,1.))):
        for i in range(count):
            x,y=rng.random()*N,rng.random()*N;a=rng.normal(0,.28)+(math.pi/2 if rng.random()<.08 else 0);l=rng.uniform(40,150)
            dx,dy=math.cos(a)*l/2,math.sin(a)*l/2;t=rng.random()
            col=(int((150+70*t)*lum),int((118+62*t)*lum),int((52+40*t)*lum))
            if rng.random()<.06:col=(int(90*lum),int(96*lum),int(44*lum)) # a green stem of alfalfa left in it
            w=1 if rng.random()<.6 else 2;hv=int(70+60*layer+50*t)
            for ox in(-N,0,N):
                for oy in(-N,0,N):
                    if -160<x+ox<N+160 and -160<y+oy<N+160:
                        d.line((x-dx+ox,y-dy+oy,x+dx+ox,y+dy+oy),fill=col,width=w);dh.line((x-dx+ox,y-dy+oy,x+dx+ox,y+dy+oy),fill=hv,width=w)
    c=np.asarray(img).astype(np.float32);h=np.asarray(hgt.filter(ImageFilter.GaussianBlur(.6))).astype(np.float32)/255
    shade=.72+.5*fbm(rng,6,6)[:,:,None];save_rgb('T_Yard_Hay_BC.png',c*shade);save_n('T_Yard_Hay_N.png',h,9.);save_l('T_Yard_Hay_R.png',.82+.14*(1-h))
def worn_paint():
    # Near white so each material tints it: chalked paint, rust where it has chipped and in runs downward.
    rng=np.random.default_rng(47);f=fbm(rng,5,5,5);fine=fbm(rng,48,48,3);chips=sst(.66,.71,fbm(rng,26,26,4)*.72+fine*.3)*sst(.42,.6,f)
    runs=sst(.62,.85,vn(rng,110,4))*sst(.4,.75,f)*.4
    k=np.clip(chips+runs,0,1)[:,:,None]
    paint=np.array([232,230,222],np.float32)*(.86+.2*f)[:,:,None]
    rust=np.array([112,58,30],np.float32)*(.7+.6*fine)[:,:,None]
    save_rgb('T_Yard_WornPaint_BC.png',paint*(1-k)+rust*k);save_l('T_Yard_WornPaint_R.png',.5+.18*f+.3*k[:,:,0])
def rust():
    rng=np.random.default_rng(1947);f=fbm(rng,6,6,5);fine=fbm(rng,60,60,3);pit=sst(.5,.75,fbm(rng,22,22,3))
    a=np.array([96,50,26],np.float32);b=np.array([150,84,40],np.float32);c=np.array([52,34,26],np.float32)
    col=a*(1-f)[:,:,None]+b*f[:,:,None];col=col*(1-pit*.6)[:,:,None]+c*(pit*.6)[:,:,None];col*=(.8+.4*fine)[:,:,None]
    save_rgb('T_Yard_Rust_BC.png',col);save_l('T_Yard_Rust_R.png',.72+.2*fine)
def burlap():
    rng=np.random.default_rng(86);y,x=np.mgrid[0:N,0:N].astype(np.float32)
    warp=np.sin(x*2*math.pi*64/N)*.5+.5;weft=np.sin(y*2*math.pi*64/N)*.5+.5;over=((np.floor(x*64/N)+np.floor(y*64/N))%2)
    w=np.where(over>0,warp*.9+.1,weft*.9+.1)*(.75+.5*fbm(rng,40,40,3))
    col=np.array([150,120,78],np.float32)*(.45+.65*w)[:,:,None]*(.85+.3*fbm(rng,4,4))[:,:,None]
    save_rgb('T_Yard_Burlap_BC.png',col)
# ---------------- the print atlas
def centred(d,box,y,text,f,fill):
    x0,_,x1,_=box;w=d.textlength(text,font=f);d.text(((x0+x1-w)/2,y),text,font=f,fill=fill)
def sepia(im,rng,tone=(1.,.86,.62),fade=.0):
    a=np.asarray(im.convert('L')).astype(np.float32)/255;h,w=a.shape
    yy,xx=np.mgrid[0:h,0:w].astype(np.float32);v=1-.45*(((xx/w-.5)*2)**2+((yy/h-.5)*2)**2)
    a=np.clip(a*v+rng.normal(0,.035,a.shape)+fade,0,1)
    return Image.fromarray(np.clip(np.stack([a*255*t for t in tone],2),0,255).astype('uint8'),'RGB')
def person(d,x,base,h,shade=40,hat=False,dress=False):
    head=h*.13;d.ellipse((x-head*.5,base-h,x+head*.5,base-h+head),fill=shade+18)
    if hat:d.rectangle((x-head*.95,base-h+head*.18,x+head*.95,base-h+head*.3),fill=shade-10);d.rectangle((x-head*.5,base-h-head*.25,x+head*.5,base-h+head*.25),fill=shade-10)
    sh=h*.17
    d.polygon([(x-sh,base-h+head*1.25),(x+sh,base-h+head*1.25),(x+sh*(1.5 if dress else .95),base),(x-sh*(1.5 if dress else .95),base)],fill=shade)
def photos(atlas,rng):
    # The Alderetes in front of the house; a wedding portrait; the windmill and the pickup; a boy and a calf.
    x0,y0,x1,y1=CELLS['photo_family'];w,h=x1-x0,y1-y0;im=Image.new('L',(w,h),170);d=ImageDraw.Draw(im)
    d.rectangle((0,h*.62,w,h),fill=120);d.rectangle((w*.08,h*.2,w*.92,h*.62),fill=148);d.rectangle((w*.4,h*.34,w*.52,h*.62),fill=70)
    for wx in(.16,.66):d.rectangle((w*wx,h*.32,w*(wx+.14),h*.5),fill=60)
    for i,(px,ph) in enumerate(((.3,.62),(.42,.58),(.55,.4),(.66,.33),(.76,.56))):person(d,w*px,h*.93,h*ph,38+i*4,hat=i==0,dress=i in(1,4))
    atlas.paste(sepia(im.filter(ImageFilter.GaussianBlur(.8)),rng),(x0,y0))
    x0,y0,x1,y1=CELLS['photo_wedding'];w,h=x1-x0,y1-y0;im=Image.new('L',(w,h),150);d=ImageDraw.Draw(im)
    d.ellipse((w*.05,h*.05,w*.95,h*1.2),fill=186);person(d,w*.38,h*1.02,h*.8,32);
    head=h*.8*.13;d.ellipse((w*.62-head*.5,h*1.02-h*.72,w*.62+head*.5,h*1.02-h*.72+head),fill=70)
    d.polygon([(w*.62-h*.1,h*.44),(w*.62+h*.1,h*.44),(w*.95,h),(w*.4,h)],fill=228);d.polygon([(w*.62-head*.6,h*.28),(w*.62+head*.6,h*.28),(w*.62+head*1.3,h*.6),(w*.62-head*1.3,h*.6)],fill=236)
    atlas.paste(sepia(im.filter(ImageFilter.GaussianBlur(1.)),rng,(1.,.9,.72),.04),(x0,y0))
    x0,y0,x1,y1=CELLS['photo_land'];w,h=x1-x0,y1-y0;im=Image.new('L',(w,h),200);d=ImageDraw.Draw(im)
    d.polygon([(0,h*.6),(w*.3,h*.5),(w*.6,h*.56),(w,h*.48),(w,h),(0,h)],fill=128);d.rectangle((0,h*.66,w,h),fill=104)
    for a,b in(((.2,.66),(.24,.18)),((.3,.66),(.26,.18)),((.2,.5),(.3,.5)),((.215,.34),(.285,.34))):d.line((w*a[0],h*a[1],w*b[0],h*b[1]),fill=50,width=2)
    for k in range(12):
        an=k*math.pi/6;d.line((w*.25,h*.17,w*.25+math.cos(an)*h*.14,h*.17+math.sin(an)*h*.14),fill=46,width=2)
    d.rectangle((w*.52,h*.56,w*.84,h*.68),fill=58);d.rectangle((w*.58,h*.46,w*.7,h*.57),fill=58);d.ellipse((w*.55,h*.64,w*.62,h*.75),fill=30);d.ellipse((w*.75,h*.64,w*.82,h*.75),fill=30)
    person(d,w*.9,h*.78,h*.34,36,hat=True)
    atlas.paste(sepia(im.filter(ImageFilter.GaussianBlur(.7)),rng),(x0,y0))
    x0,y0,x1,y1=CELLS['photo_boy'];w,h=x1-x0,y1-y0;im=Image.new('L',(w,h),180);d=ImageDraw.Draw(im)
    d.rectangle((0,h*.7,w,h),fill=120);person(d,w*.3,h*.95,h*.6,40,hat=True);d.ellipse((w*.5,h*.5,w*.8,h*.76),fill=70);d.ellipse((w*.76,h*.42,w*.88,h*.6),fill=70)
    for lx in(.54,.6,.7,.75):d.rectangle((w*lx,h*.7,w*(lx+.02),h*.95),fill=64)
    atlas.paste(sepia(im.filter(ImageFilter.GaussianBlur(.6)),rng,(.95,.95,.9)),(x0,y0))
def calendar(atlas):
    # April 1986, from the feed store in Caliche (the town's own invented store, as on the line shack's 1971 one). 1 April 1986 was a Tuesday.
    box=CELLS['calendar'];x0,y0,x1,y1=box;d=ImageDraw.Draw(atlas);d.rectangle(box,fill=(226,218,196))
    d.rectangle((x0+14,y0+14,x1-14,y0+206),fill=(168,120,70))
    for i in range(140):
        t=i/140;d.line((x0+14,y0+14+i,x1-14,y0+14+i),fill=(int(214-90*t),int(150-60*t),int(90-20*t)))
    d.polygon([(x0+14,y0+206),(x0+14,y0+150),(x0+90,y0+120),(x0+170,y0+146),(x0+240,y0+112),(x1-14,y0+140),(x1-14,y0+206)],fill=(92,58,40))
    d.ellipse((x0+210,y0+40,x0+250,y0+80),fill=(248,226,160))
    for a,b in(((70,206),(86,96)),((106,206),(90,96)),((74,150),(102,150))):d.line((x0+a[0],y0+a[1],x0+b[0],y0+b[1]),fill=(40,28,22),width=2)
    for k in range(10):
        an=k*math.pi/5;d.line((x0+88,y0+94,x0+88+math.cos(an)*22,y0+94+math.sin(an)*22),fill=(40,28,22),width=2)
    centred(d,box,y0+214,'CALICHE FEED & SEED',font(OSW,26),(120,30,24));centred(d,box,y0+246,'Hay · Grain · Salt · Vet Supplies    Ph. 555-0132',font(SER,11),(60,50,40))
    centred(d,box,y0+266,'APRIL  1986',font(SERB,28),(30,28,26))
    gx,gy,cw,ch=x0+20,y0+304,40,32
    for i,n in enumerate('SMTWTFS'):d.text((gx+i*cw+13,gy),n,font=font(OSW,14),fill=(120,30,24) if i==0 else (40,38,36))
    for day in range(1,31):
        col=(day+1)%7;row=(day+1)//7
        cx,cy=gx+col*cw,gy+22+row*ch;d.rectangle((cx,cy,cx+cw,cy+ch),outline=(150,140,120))
        d.text((cx+4,cy+2),str(day),font=font(SERB,15),fill=(120,30,24) if col==0 else (30,28,26))
        if day<13:d.line((cx+8,cy+ch-6,cx+cw-8,cy+10),fill=(40,60,130),width=2)
    d.text((gx+2*cw+3,gy+22+2*ch+17),'vet 9',font=font(HAND,15),fill=(40,60,130));d.text((gx+5*cw+2,gy+22+3*ch+16),'water',font=font(HAND,15),fill=(40,60,130))
    d.ellipse((x0+153,y0+3,x0+167,y0+17),fill=(40,36,30))
def sack(atlas):
    box=CELLS['sack'];x0,y0,x1,y1=box;d=ImageDraw.Draw(atlas);d.rectangle(box,fill=(196,178,138))
    for i in range(0,y1-y0,3):d.line((x0,y0+i,x1,y0+i),fill=(184,166,126))
    for yb in(y0+40,y1-70):d.rectangle((x0,yb,x1,yb+26),fill=(150,36,28))
    centred(d,box,y0+92,'RANGE CUBES',font(OSW,58),(150,36,28));centred(d,box,y0+166,'20% PROTEIN CATTLE SUPPLEMENT',font(OSW,22),(40,36,30))
    d.ellipse((x0+122,y0+214,x0+262,y0+354),outline=(40,36,30),width=5);centred(d,box,y0+244,'C F&S',font(SERB,46),(40,36,30));centred(d,box,y0+300,'CALICHE, N.M.',font(OSW,18),(40,36,30))
    centred(d,box,y0+372,'50 LBS NET',font(OSW,40),(40,36,30));centred(d,box,y0+424,'FEED AS DIRECTED · KEEP DRY',font(SER,16),(60,54,44))
def small(atlas):
    d=ImageDraw.Draw(atlas)
    for name,bg,fg,txt in(('cap_red',(150,30,26),(236,226,200),'CALICHE F&S'),('cap_green',(30,84,44),(240,210,70),'RIO SALADO SEED')):
        box=CELLS[name];d.rectangle(box,fill=bg);x0,y0,x1,y1=box;d.rounded_rectangle((x0+10,y0+16,x1-10,y1-16),10,fill=fg);centred(d,box,y0+30,txt,font(OSW,22 if len(txt)<12 else 17),bg)
    box=CELLS['plate'];x0,y0,x1,y1=box;d.rectangle(box,fill=(214,176,52));d.rectangle((x0+6,y0+6,x1-6,y1-6),outline=(140,30,26),width=3)
    centred(d,box,y0+10,'NEW MEXICO  86',font(OSW,20),(140,30,26));centred(d,box,y0+34,'FRM·318',font(OSW,62),(140,30,26))
    box=CELLS['diesel'];x0,y0,x1,y1=box;d.rectangle(box,fill=(232,230,222));centred(d,box,y0+14,'DIESEL',font(OSW,84),(150,36,28))
    box=CELLS['farmuse'];x0,y0,x1,y1=box;d.rectangle(box,fill=(232,230,222));centred(d,box,y0+8,'PROPANE',font(OSW,58),(30,30,30));centred(d,box,y0+84,'NO SMOKING · FLAMMABLE',font(OSW,24),(150,36,28))
    # the county fair's poster in the barn
    box=CELLS['poster'];x0,y0,x1,y1=box;d.rectangle(box,fill=(222,204,160));d.rectangle((x0+10,y0+10,x1-10,y1-10),outline=(110,40,26),width=4)
    centred(d,box,y0+30,'CALICHE VALLEY',font(OSW,36),(110,40,26));centred(d,box,y0+76,'FAIR & RODEO',font(OSW,54),(30,28,26))
    centred(d,box,y0+150,'AUG. 29 – SEPT. 1, 1985',font(SERB,24),(110,40,26))
    d.ellipse((x0+90,y0+190,x0+230,y0+330),fill=(110,40,26));centred(d,box,y0+212,'35th',font(OSW,52),(222,204,160));centred(d,box,y0+276,'ANNUAL',font(OSW,22),(222,204,160))
    for i,t in enumerate(('JUNIOR LIVESTOCK SALE','TEAM ROPING · BARRELS · DANCE')):centred(d,box,y0+342+i*28,t,font(OSW,20),(30,28,26))
    # what a child drew and somebody put on the refrigerator: the house, the sun, the family, the cows
    box=CELLS['drawing'];x0,y0,x1,y1=box;d.rectangle(box,fill=(236,232,220));d.line((x0+4,y0+104,x1-4,y0+100),fill=(60,130,60),width=4)
    d.rectangle((x0+16,y0+62,x0+62,y0+102),outline=(120,70,40),width=3);d.polygon([(x0+12,y0+62),(x0+39,y0+38),(x0+66,y0+62)],outline=(180,40,30));d.line((x0+12,y0+62,x0+39,y0+38,x0+66,y0+62),fill=(180,40,30),width=3)
    d.ellipse((x0+118,y0+10,x0+146,y0+38),outline=(230,170,20),width=4)
    for k in range(8):
        an=k*math.pi/4;d.line((x0+132+math.cos(an)*17,y0+24+math.sin(an)*17,x0+132+math.cos(an)*25,y0+24+math.sin(an)*25),fill=(230,170,20),width=2)
    for i,(fx,fh) in enumerate(((78,34),(92,30),(104,20))):
        col=((40,60,150),(170,40,110),(40,60,150))[i];d.ellipse((x0+fx-4,y0+100-fh-8,x0+fx+4,y0+100-fh),outline=col,width=2);d.line((x0+fx,y0+100-fh,x0+fx,y0+92),fill=col,width=2)
        d.line((x0+fx-6,y0+100-fh*.6,x0+fx+6,y0+100-fh*.6),fill=col,width=2);d.line((x0+fx,y0+92,x0+fx-5,y0+101),fill=col,width=2);d.line((x0+fx,y0+92,x0+fx+5,y0+101),fill=col,width=2)
    for cx in(122,144):d.ellipse((x0+cx-9,y0+84,x0+cx+9,y0+96),outline=(90,60,40),width=2);d.line((x0+cx-6,y0+96,x0+cx-6,y0+102),fill=(90,60,40),width=2);d.line((x0+cx+6,y0+96,x0+cx+6,y0+102),fill=(90,60,40),width=2)
    # the paper on the kitchen table
    box=CELLS['paper'];x0,y0,x1,y1=box;d.rectangle(box,fill=(206,200,184));centred(d,box,y0+12,'The Caliche Sentinel',font(SERB,30),(24,24,24))
    d.line((x0+12,y0+52,x1-12,y0+52),fill=(30,30,30),width=2);d.text((x0+14,y0+56),'Friday, April 11, 1986',font=font(SER,11),fill=(40,40,40));d.text((x1-70,y0+56),'25 cents',font=font(SER,11),fill=(40,40,40))
    centred(d,box,y0+78,'CATTLE PRICES SLIP',font(OSW,36),(24,24,24));centred(d,box,y0+124,'AS DRY SPRING HOLDS',font(OSW,30),(24,24,24))
    d.rectangle((x0+14,y0+176,x0+150,y0+290),fill=(120,116,108))
    rng=np.random.default_rng(11)
    for colx in(x0+14,x0+166):
        yy=y0+(300 if colx==x0+14 else 176)
        while yy<y1-16:
            d.line((colx,yy,colx+int(rng.uniform(110,140)),yy),fill=(70,68,64),width=2);yy+=7
    centred(d,(x0+160,0,x1,0),y0+420,'LIGHTS SEEN',font(OSW,20),(24,24,24)) if False else None
def atlas():
    rng=np.random.default_rng(1986);im=Image.new('RGB',(N,N),(200,196,184))
    calendar(im);sack(im);small(im);photos(im,rng)
    a=np.asarray(im).astype(np.float32);a*=(.9+.16*fbm(rng,5,5,4))[:,:,None]
    save_rgb('T_Yard_Print_BC.png',a)
hay();worn_paint();rust();burlap();atlas()
print('DONE',sorted(p.name for p in OUT.glob('T_Yard_*.png')))
