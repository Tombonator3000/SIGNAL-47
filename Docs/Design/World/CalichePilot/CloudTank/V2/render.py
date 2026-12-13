"""Render the default V2 shot on Linux with Mesa EGL, GLES3 and ffmpeg."""
import os, subprocess, math, pathlib, ctypes as c
os.environ.update(EGL_PLATFORM="surfaceless", LIBGL_ALWAYS_SOFTWARE="1", LP_NUM_THREADS="4")
mesa="/usr/share/glvnd/egl_vendor.d/50_mesa.json"
if os.path.isfile(mesa):
    os.environ["__EGL_VENDOR_LIBRARY_FILENAMES"]=mesa
root=pathlib.Path(__file__).resolve().parent
source=(root/"index.html").read_text().split("gl.FRAGMENT_SHADER,"+chr(96))[1].split(chr(96))[0]
e=c.CDLL("libEGL.so.1")
g=c.CDLL("libGLESv2.so.2")
ptr=c.c_void_p
ref=c.byref
for fn in (e.eglGetDisplay,e.eglCreateContext,e.eglCreatePbufferSurface):
    fn.restype=ptr
def ints(*a):
    return (c.c_int*len(a))(*a)
w,h=640,320
d=ptr(e.eglGetDisplay(0))
cfg=ptr()
n=c.c_int()
if not e.eglInitialize(d,None,None) or not e.eglChooseConfig(d,ints(12339,1,12352,64,12344),ref(cfg),1,ref(n)) or not n.value:
    raise RuntimeError("Mesa EGL unavailable")
ctx=ptr(e.eglCreateContext(d,cfg,None,ints(12440,3,12344)))
surf=ptr(e.eglCreatePbufferSurface(d,cfg,ints(12375,w,12374,h,12344)))
if not e.eglMakeCurrent(d,surf,surf,ctx):
    raise RuntimeError("GLES3 unavailable")
p=g.glCreateProgram()
vertex="void main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.);}"
for i,src in enumerate([vertex,source]):
    sh=g.glCreateShader(35633-i)
    s=c.c_char_p(("#version 300 es\n"+src).encode())
    g.glShaderSource(sh,1,ref(s),None)
    g.glCompileShader(sh)
    g.glGetShaderiv(sh,35713,ref(n))
    if not n.value:
        log=c.create_string_buffer(4096)
        g.glGetShaderInfoLog(sh,4096,None,log)
        raise RuntimeError(log.value)
    g.glAttachShader(p,sh)
g.glLinkProgram(p)
g.glGetProgramiv(p,35714,ref(n))
if not n.value:
    raise RuntimeError("Shader link failed")
g.glUseProgram(p)
a=c.create_string_buffer(w*h*4)
seed=47
for i in range(262144):
    seed=(1664525*seed+1013904223)&0xffffffff
    a[i]=seed>>24
g.glGenTextures(1,ref(n))
g.glBindTexture(32879,n)
g.glTexImage3D(32879,0,33321,64,64,64,0,6403,5121,a)
g.glTexParameteri(32879,10241,9729)
g.glUniform2f(g.glGetUniformLocation(p,b'res'),c.c_float(w),c.c_float(h))
with subprocess.Popen(['ffmpeg','-n','-loglevel','error','-f','rawvideo','-pixel_format','rgba','-video_size',f'{w}x{h}','-framerate','12','-i','-','-vf','vflip,format=yuv420p','-c:v','libx264','-threads','3','-crf','17','-movflags','faststart',str(root/'reveal.mp4')],stdin=subprocess.PIPE) as proc:
    for j in range(565):
        t=j/12
        op=0 if t<30 else .5-.5*math.cos((t-30)*math.pi/17)
        for k,v in zip("TLFRAB",[6+t,.35,.86,.72,op,t]):
            g.glUniform1f(g.glGetUniformLocation(p,k.encode()),c.c_float(v))
        g.glDrawArrays(4,0,3)
        g.glReadPixels(0,0,w,h,6408,5121,a)
        if g.glGetError():
            raise RuntimeError("Frame failed")
        proc.stdin.write(a.raw)
        if j%100==0:
            print(j,flush=True)
if proc.returncode:
    raise SystemExit(proc.returncode)

subprocess.run(['ffmpeg','-n','-nostdin','-v','error','-i',str(root/'reveal.mp4'),
                '-threads','3','-c:v','libvpx-vp9','-deadline','realtime',
                '-cpu-used','6','-b:v','570k',str(root/'reveal.webm')],check=True)
