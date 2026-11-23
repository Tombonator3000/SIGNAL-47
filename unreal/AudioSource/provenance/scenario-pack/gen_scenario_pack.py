import math, random, wave, struct
SR=48000
OUT="/home/tom/scratch-bm/sound-to-tom-20261122/scenario-pack/"
def buf(s): return [0.0]*int(SR*s)
def bq(x,kind,f,q=0.707):
    w=2*math.pi*f/SR; a=math.sin(w)/(2*q); c=math.cos(w)
    if kind=='lp': b0=(1-c)/2;b1=1-c;b2=b0
    elif kind=='hp': b0=(1+c)/2;b1=-(1+c);b2=b0
    else: b0=a;b1=0;b2=-a
    a0=1+a;a1=-2*c;a2=1-a
    b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0
    y=[0.0]*len(x);x1=x2=y1=y2=0.0
    for i,v in enumerate(x):
        o=b0*v+b1*x1+b2*x2-a1*y1-a2*y2
        x2=x1;x1=v;y2=y1;y1=o;y[i]=o
    return y
def noise(n): return [random.uniform(-1,1) for _ in range(n)]
def add(dst,src,t,g=1.0):
    o=int(t*SR)
    for i,v in enumerate(src):
        if 0<=o+i<len(dst): dst[o+i]+=v*g
def env(n,a,d):
    return [min(1,i/max(1,a*SR))*math.exp(-i/SR/d) for i in range(n)]
def save(name,x,peak=0.7,fade=0.05):
    m=max(abs(v) for v in x) or 1
    n=len(x);f=int(fade*SR)
    w=wave.open(OUT+name,'wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(SR)
    fr=bytearray()
    for i,v in enumerate(x):
        g=min(1,i/f,(n-i)/f)
        fr+=struct.pack('<h',int(max(-1,min(1,v/m*peak*g))*32767))
    w.writeframes(bytes(fr));w.close()
random.seed(47)
# K whimper
def whimper(f0,dur,rise=1.4):
    n=int(dur*SR);ph=0;o=[];nz=noise(n)
    for i in range(n):
        t=i/n
        f=f0*(1+0.55*math.sin(math.pi*min(1,t*1.15))**1.0*(rise-1)/0.4*0.4 - 0.25*t)
        f*=1+0.012*math.sin(2*math.pi*6*i/SR)
        ph+=2*math.pi*f/SR
        v=sum(math.sin(k*ph)/k**1.3*(1.6 if abs(k*f-1100)<500 else 1) for k in range(1,9))
        a=math.sin(math.pi*t)**0.8
        o.append((v*0.8+nz[i]*0.25)*a)
    return bq(o,'lp',4500)
K=buf(9)
for t,f,d in [(0.4,620,0.8),(1.6,520,1.0),(2.9,780,0.7),(3.6,600,0.9),(5.0,500,1.2),(6.5,700,0.8),(7.3,560,1.0)]:
    add(K,whimper(f,d),t,0.5)
for t in (1.2,4.4,6.1):  # sighs
    n=int(0.9*SR);s=bq(noise(n),'bp',700,0.8);add(K,[v*math.sin(math.pi*i/n)**2*0.5 for i,v in enumerate(s)],t)
n=len(K);w=bq(noise(n),'lp',900)
for i in range(n):
    K[i]+=w[i]*(0.35+0.3*math.sin(2*math.pi*0.37*i/SR))*(0.5+0.5*math.sin(2*math.pi*1.7*i/SR+1))*0.6
save('K_dogs_whimper_water.wav',K)
# L claws
L=buf(9)
def scrape(dur,f,q,g,hp,rate):
    n=int(dur*SR);x=noise(n)
    x=[v*(0.5+0.5*math.sin(2*math.pi*rate*i/SR+random.random()))**2 for i,v in enumerate(x)] # claw teeth
    y=bq(bq(x,'bp',f,q),'hp',hp)
    return [v*g*math.sin(math.pi*i/n)**0.6 for i,v in enumerate(y)]
for t in (0.3,1.3,2.0,3.1):  # roof drags
    d=random.uniform(0.45,0.8);add(L,scrape(d,random.uniform(250,420),1.2,3.0,120,random.uniform(18,30)),t)
for t in (0.9,2.6,3.5):  # thuds of weight
    n=int(0.25*SR);add(L,[math.sin(2*math.pi*(75-30*i/n)*i/SR)*math.exp(-i/SR/0.05)*0.6 for i in range(n)],t)
modes=[(840,1.0),(1630,.7),(2710,.5),(4100,.3)]
for t in (4.4,5.5,6.3,7.4):  # tin
    d=random.uniform(0.35,0.7);sc=[0]*int(d*SR)
    for f,g in modes:
        y=scrape(d,f*random.uniform(.97,1.03),25,g*6,300,random.uniform(25,50))
        sc=[a+b for a,b in zip(sc,y)]
    add(L,sc,t)
    for k in range(5):
        n=int(0.12*SR);add(L,[math.sin(2*math.pi*(1200+k*300)*i/SR)*math.exp(-i/SR/0.02)*0.15 for i in range(n)],t+random.uniform(0,d))
save('L_claws_roof_and_tin.wav',L)
# M heartbeat + warning
M=buf(10)
def thump(g,f=55,dec=0.09):
    n=int(0.5*SR);ph=0;o=[]
    for i in range(n):
        ph+=2*math.pi*(f*(1+0.8*math.exp(-i/SR/0.03)))/SR
        o.append(math.sin(ph)*math.exp(-i/SR/dec)*g)
    return o
for k in range(5):
    add(M,thump(1.0),k*2.0);add(M,thump(0.7,48),k*2.0+0.30)
ph=0
for i in range(len(M)):
    t=i/SR
    if t<3: continue
    p=(t-3)/7;f=220*(4**p)
    trem=0.5+0.5*math.sin(2*math.pi*(2+8*p)*t)
    ph+=2*math.pi*f/SR
    M[i]+=(math.sin(ph)+0.4*math.sin(2*ph)+0.2*math.sin(3*ph))*0.18*p**1.3*(0.4+0.6*trem)
save('M_double_heartbeat_rising_warning.wav',M)
# N dead CB
N=buf(7)
def click(g=1):
    n=int(0.04*SR);return [(random.uniform(-1,1)*math.exp(-i/SR/0.004)+math.sin(2*math.pi*180*i/SR)*math.exp(-i/SR/0.012))*g for i in range(n)]
def burst(dur):
    n=int(dur*SR);h=bq(bq(noise(n),'hp',400),'lp',3800)
    c=[math.sin(2*math.pi*1000*i/SR)*0.01 for i in range(n)]
    return [(v*0.28+c[i])*min(1,i/(0.03*SR),(n-i)/(0.06*SR)) for i,v in enumerate(h)]
for t,d in [(0.5,2.1),(3.9,1.4)]:
    add(N,click(1.0),t);add(N,burst(d),t+0.03);add(N,click(0.8),t+d+0.03)
    add(N,[v*0.5 for v in burst(0.18)],t+d+0.07)
save('N_dead_CB_keyed_no_voice.wav',N)
