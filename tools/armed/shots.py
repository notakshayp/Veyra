"""Builds assets/armed/shots.bin from real recordings.  SRC=folder blender -b --python tools/armed/shots.py
SRC/fire holds the unpacked Free Firearm Sound Library (CC0). Each take joins a close microphone (the crack), a distant one
(the roll) and a low thump, at slightly different pitch and balance. Needs ffmpeg."""
import os,struct,subprocess,numpy as np
SRC=os.environ['SRC']+'/fire/x/Prepared SFX Library/';OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../assets/armed/shots.bin');R=48000;rng=np.random.default_rng(4)
def shots(name,n):
    a=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',SRC+name+'.wav','-ac','1','-ar',str(R),'-f','f32le','-'],capture_output=True,check=True).stdout,'<f4').astype(float);e=np.abs(a);out=[];i=0;top=e.max()
    while i<len(a) and len(out)<n:
        j=i+np.argmax(e[i:]>.22*top)
        if e[j]<=.22*top:break
        k=max(0,j-int(.0006*R));out.append(a[k:k+int(1.7*R)]);i=j+int(1.6*R)
    return out
def alone(x,tail,rate): # one shot out of a burst: cut before the next, then the hills of a shot that stood alone
    n=int(.004*R);e=np.array([np.abs(x[i:i+n]).max() for i in range(0,len(x)-n,n)]);top=e.max();cut=len(x);low=1.
    for i in range(int(.05*R/n),len(e)):
        low=min(low,e[max(0,i-6):i-1].max()/top) if i>20 else 1.
        if i*n>.06*R and e[i]>.16*top and e[i]>3.2*e[max(0,i-5):i-1].max():cut=(i-2)*n;break
    if cut>=len(x)-n:return x
    y=np.zeros(int(1.7*R));f=int(.03*R);h=x[:cut].copy();h[-f:]*=np.linspace(1,0,f);y[:cut]=h;t=pitch(tail,rate);t=t/np.abs(t).max();k=min(len(t),len(y));q=max(1e-6,np.sqrt((x[cut-2*f:cut-f]**2).mean())/max(1e-6,np.sqrt((t[cut-2*f:cut-f]**2).mean())));m=np.clip((np.arange(k)-(cut-2*f))/(1.*f),0,1);y[:k]+=t[:k]*m*q*.9;return y
def pitch(x,r):return np.interp(np.arange(0,len(x)-1,r),np.arange(len(x)),x)
def low(x,hz):
    k=1-np.exp(-2*np.pi*hz/R);y=np.empty_like(x);s=0.
    for i,v in enumerate(x):s+=k*(v-s);y[i]=s
    return y
def band(x,lo,hi):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/R);g=1/np.sqrt(1+(lo/np.maximum(f,1.))**4)/np.sqrt(1+(f/hi)**6);return np.fft.irfft(X*g,len(x))
def make(near,far,thump,length,takes,body=1.,snap=1.,room=.45):
    """The close microphone as it is, for the first tenth of a second; the distant one for the air round it; under both a
    push of low air, from the recording's own lows. Only the very peak is rounded off, so the crack stays a crack."""
    o=[]
    for t in range(takes):
        r=rng.uniform(.975,1.025);n=int(length*R);a=pitch(near[t%len(near)],r)[:n];b=pitch(far[(t//2)%len(far)],rng.uniform(.98,1.02))[:n];x=np.zeros(n);s=np.arange(n)/R
        a=a/np.abs(a).max();b=b/np.abs(b).max();x[:len(a)]+=a*(np.exp(-s[:len(a)]/.16)*.75+.25)*snap;d=int(.0022*R);m=min(len(b),n-d);x[d:d+m]+=band(b,60,7000)[:m]*room*(1-np.exp(-s[:m]/.010))
        low_=band(x,34,150);p=np.exp(-s/.070)*np.minimum(1,s/.0015)*np.sin(2*np.pi*(thump*s+thump*.55*(1-np.exp(-s*38))/38*6));x=x+low_*.55*body+.42*body*p
        x=band(x,38,14500);x+=.10*np.roll(band(x,900,5200),int(.0007*R));k=.72;m_=np.abs(x).max();x=x/m_*1.45;y=np.where(np.abs(x)>k,np.sign(x)*(k+(1-k)*np.tanh((np.abs(x)-k)/(1-k))),x)
        e=np.ones(n);q=int(.5*n);e[-q:]=np.linspace(1,0,q)**1.8;y*=e;y/=np.abs(y).max();o.append(np.round(y*.97*32000).astype('<i2'))
    return o
T=shots('AR-15/D_24P',1)[0]
sets=[make(shots('AR-15/D_32P',2),shots('AR-15/D_24P',2),62,1.5,16,1.,1.,.42),make(shots('Walther PPQ/X_39P',3),shots('Walther PPQ/X_31P',2),84,1.1,16,.75,1.,.38),
 make([alone(x,T,.86) for x in shots('AK-47/C_31P',2)+shots('AK-47/C_36P',2)],[alone(x,T,.84) for x in shots('AK-47/C_27P',2)],54,1.6,14,1.2,1.,.48),make(shots('Mossberg/N_30P',2),shots('Mossberg/N_26P',2),42,1.9,12,1.55,.95,.60),
 make([alone(x,T,1.2) for x in shots('Carl Gustav M45/G_35P',2)+shots('Carl Gustav M45/G_33P',2)],[alone(x,T,1.2) for x in shots('Carl Gustav M45/G_22P',2)],88,1.1,14,.70,.9,.34)]
with open(OUT,'wb') as f:
    f.write(struct.pack('<4sI',b'SHT1',len(sets)))
    for s in sets:
        f.write(struct.pack('<I',len(s)))
        for x in s:f.write(struct.pack('<I',len(x))+x.tobytes())
for n,s in zip(('rifle','pistol','ak','shotgun','smg'),sets):
    x=s[0]/32000.;print(n,len(s),'takes, level by time',[round(float(20*np.log10(np.sqrt((x[int(a*R):int((a+d)*R)]**2).mean())+1e-9)),1) for a,d in((0,.01),(.01,.03),(.04,.06),(.1,.1),(.2,.2),(.5,.3))])
print('SIZE',os.path.getsize(OUT))
