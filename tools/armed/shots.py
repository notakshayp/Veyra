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
def make(near,far,thump,length,takes):
    o=[]
    for t in range(takes):
        r=rng.uniform(.965,1.035);a=pitch(near[t%len(near)],r);b=pitch(far[(t//2)%len(far)],rng.uniform(.97,1.03));n=int(length*R);x=np.zeros(n);a=a[:n]/np.abs(a).max();b=b[:n]/np.abs(b).max();x[:len(a)]+=a*rng.uniform(.85,1.);d=int(.0015*R);m=min(len(b),n-d);x[d:d+m]+=b[:m]*rng.uniform(.55,.80)
        s=np.arange(n)/R;f0=thump*rng.uniform(.94,1.06);x+=.85*np.exp(-s/.045)*np.sin(2*np.pi*(f0*s+22*(1-np.exp(-s*30))/30))*np.minimum(1,s/.0012);x+=low(x,180)*.9
        x=np.tanh(x*2.2/np.abs(x).max()*1.25);e=np.ones(n);k=int(.45*n);e[-k:]=np.linspace(1,0,k)**1.6;x*=e;x/=np.abs(x).max();o.append(np.round(x*.97*32000).astype('<i2'))
    return o
T=shots('AR-15/D_24P',1)[0]
sets=[make(shots('AR-15/D_32P',2),shots('AR-15/D_24P',2),74,1.35,16),make(shots('Walther PPQ/X_39P',3),shots('Walther PPQ/X_31P',2),92,1.05,16),
 make([alone(x,T,.86) for x in shots('AK-47/C_31P',2)+shots('AK-47/C_36P',2)],[alone(x,T,.84) for x in shots('AK-47/C_27P',2)],62,1.45,14),make(shots('Mossberg/N_30P',2),shots('Mossberg/N_26P',2),48,1.65,12),make([alone(x,T,1.2) for x in shots('Carl Gustav M45/G_35P',2)+shots('Carl Gustav M45/G_33P',2)],[alone(x,T,1.2) for x in shots('Carl Gustav M45/G_22P',2)],98,.95,14)]
with open(OUT,'wb') as f:
    f.write(struct.pack('<4sI',b'SHT1',len(sets)))
    for s in sets:
        f.write(struct.pack('<I',len(s)))
        for x in s:f.write(struct.pack('<I',len(x))+x.tobytes())
for n,s in zip(('rifle','pistol','ak','shotgun','smg'),sets):
    x=s[0]/32000.;print(n,len(s),'takes, level by time',[round(float(20*np.log10(np.sqrt((x[int(a*R):int((a+d)*R)]**2).mean())+1e-9)),1) for a,d in((0,.01),(.01,.03),(.04,.06),(.1,.1),(.2,.2),(.5,.3))])
print('SIZE',os.path.getsize(OUT))
