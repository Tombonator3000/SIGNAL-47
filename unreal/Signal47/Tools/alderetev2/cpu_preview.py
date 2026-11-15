"""Rask forhåndsvisning av Alderete_V2.blend på CPU (z-buffer i numpy, ingen renderer, ingen GPU), til kontroll mens motoren er opptatt.
blender -b <blend> -t 4 --python cpu_preview.py -- ut.png x,y,h mål_x,mål_y,mål_h [linse] [objekter,som,hoppes,over]   (planakse som plan.py)"""
import bpy,sys,math,numpy as np
from mathutils import Vector
a=sys.argv[sys.argv.index('--')+1:]
out=a[0];cam=Vector([float(v) for v in a[1].split(',')]);tgt=Vector([float(v) for v in a[2].split(',')]);lens=float(a[3]) if len(a)>3 else 24
skip=a[4].split(',') if len(a)>4 else []
def m(p):return Vector((p.x-6,p.y-4.5,p.z))
cam=m(cam);tgt=m(tgt)
Wd,Ht=960,540
fwd=(tgt-cam).normalized();right=fwd.cross(Vector((0,0,1))).normalized();up=right.cross(fwd)
f=lens/36*Wd
zb=np.full((Ht,Wd),1e9,np.float32);img=np.zeros((Ht,Wd,3),np.float32);img[:]=(.55,.62,.75)
L=Vector((.4,-.6,.7)).normalized()
tex={}
for im in bpy.data.images:
    if im.size[0]>0:
        im.scale(1024,1024);px=np.empty(1024*1024*4,np.float32);im.pixels.foreach_get(px);tex[im.name]=px.reshape(1024,1024,4)
def matcol(mat,uv):
    if mat is None:return np.array((.5,.5,.5))
    nt=mat.node_tree
    for n in nt.nodes:
        if n.type=='TEX_IMAGE' and n.image and n.image.name in tex:
            t=tex[n.image.name];u=int((uv[0]%1)*1023);v=int((uv[1]%1)*1023);return t[v,u,:3]
    b=nt.nodes.get('Principled BSDF');return np.array(b.inputs['Base Color'].default_value[:3])
# ground
for o in bpy.data.objects:
    if o.type!='MESH' or o.name.startswith('UCX_') or o.name=='SM_Alderete_DoorLeaf' or o.name in skip:continue
    me=o.data;me.calc_loop_triangles();uvl=me.uv_layers.active
    co=np.array([tuple(o.matrix_world@v.co) for v in me.vertices],np.float64)
    rel=co-np.array(cam);X=rel@np.array(right);Y=rel@np.array(up);Z=rel@np.array(fwd)
    sx=Wd/2+f*X/np.maximum(Z,1e-3);sy=Ht/2-f*Y/np.maximum(Z,1e-3)
    for t in me.loop_triangles:
        i=t.vertices
        if min(Z[i[0]],Z[i[1]],Z[i[2]])<.05:continue
        n=(o.matrix_world.to_3x3()@t.normal).normalized()
        cen=(co[i[0]]+co[i[1]]+co[i[2]])/3
        if n.dot(Vector(cen)-cam)>0:n=-n
        uv=uvl.data[t.loops[0]].uv if uvl else (0,0)
        if uvl:uv=sum((Vector(uvl.data[l].uv) for l in t.loops),Vector((0,0)))/3
        c=matcol(me.materials[t.material_index] if me.materials else None,uv)*(.35+.65*max(0,n.dot(L)))
        xs=sx[list(i)];ys=sy[list(i)];zs=Z[list(i)]
        x0=max(int(xs.min()),0);x1=min(int(xs.max())+1,Wd-1);y0=max(int(ys.min()),0);y1=min(int(ys.max())+1,Ht-1)
        if x0>x1 or y0>y1:continue
        gx,gy=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5)
        d=(ys[1]-ys[2])*(xs[0]-xs[2])+(xs[2]-xs[1])*(ys[0]-ys[2])
        if abs(d)<1e-9:continue
        w0=((ys[1]-ys[2])*(gx-xs[2])+(xs[2]-xs[1])*(gy-ys[2]))/d;w1=((ys[2]-ys[0])*(gx-xs[2])+(xs[0]-xs[2])*(gy-ys[2]))/d;w2=1-w0-w1
        inside=(w0>=0)&(w1>=0)&(w2>=0)
        z=1/np.maximum(w0/zs[0]+w1/zs[1]+w2/zs[2],1e-9)
        sub=zb[y0:y1+1,x0:x1+1];mask=inside&(z<sub)
        sub[mask]=z[mask];img[y0:y1+1,x0:x1+1][mask]=c
o=bpy.data.images.new('out',Wd,Ht);rgba=np.ones((Ht,Wd,4),np.float32);rgba[:,:,:3]=np.clip(img[::-1],0,1)
o.pixels.foreach_set(rgba.ravel());o.filepath_raw=out;o.file_format='PNG';o.save();print('WROTE',out)
