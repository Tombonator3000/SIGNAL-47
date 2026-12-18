import json,sys
from PIL import Image
O='/home/tom/scratch-bm/night-20261207/lift/goods/out/'
a=json.load(open(O+'goods_atlas.json'))['patches']
im=Image.open(O+'T_CalicheLift_Goods_'+sys.argv[2]+'.png')
keys=sys.argv[3:]
tiles=[im.crop((a[k]['px'][0],a[k]['px'][1],a[k]['px'][0]+a[k]['px'][2],a[k]['px'][1]+a[k]['px'][3])) for k in keys]
W=sum(t.width for t in tiles)+8*len(tiles); H=max(t.height for t in tiles)
s=Image.new('RGB',(W,H),(40,40,40)); x=0
for t in tiles: s.paste(t,(x,0)); x+=t.width+8
if s.width>1900: s=s.resize((1900,int(s.height*1900/s.width)),Image.LANCZOS)
s.save(sys.argv[1])
