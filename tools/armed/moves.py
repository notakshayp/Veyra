"""Cuts recorded walking and running into single, closed steps the game can join freely.
  SRC=folder blender -b --python tools/armed/moves.py
SRC holds mocap/ (100STYLE by Ian Mason, CC-BY 4.0) and cmu/ (CMU Graphics Lab, BVH by B. Hahne).
Space: x left, y up, z the way he faces; lengths for a leg of one metre. A step pair starts with the left foot furthest ahead."""
import os,sys,struct,csv,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);from bvh import fk
SRC=os.environ['SRC'];OUT=os.path.join(HERE,'../../assets/armed/moves.bin');N=48
A=dict(hips='Hips',spine='Chest2',chest='Chest4',head='Head',L=('LeftHip','LeftKnee','LeftAnkle','LeftToe'),R=('RightHip','RightKnee','RightAnkle','RightToe'),l=('LeftShoulder','LeftElbow','LeftWrist'),r=('RightShoulder','RightElbow','RightWrist'))
B=dict(hips='Hips',spine='Spine',chest='Spine1',head='Head',L=('LeftUpLeg','LeftLeg','LeftFoot','LeftToeBase'),R=('RightUpLeg','RightLeg','RightFoot','RightToeBase'),l=('LeftArm','LeftForeArm','LeftHand'),r=('RightArm','RightForeArm','RightHand'))
cuts={r['STYLE_NAME']:r for r in csv.DictReader(open(SRC+'/mocap/Frame_Cuts.csv'))}
def smooth(v,s):
    n=int(3*s)|1;k=np.exp(-.5*(np.arange(-n,n+1)/s)**2);k/=k.sum();p=np.pad(v,((n,n),(0,0)),'edge');return np.stack([np.convolve(p[:,i],k,'valid') for i in range(v.shape[1])],1)
def m2q(m): # many at once; x y z w
    m=m.reshape(-1,3,3);q=np.empty((len(m),4))
    K=np.stack([np.stack([m[:,0,0]-m[:,1,1]-m[:,2,2],m[:,0,1]+m[:,1,0],m[:,0,2]+m[:,2,0],m[:,2,1]-m[:,1,2]],-1),np.stack([m[:,0,1]+m[:,1,0],m[:,1,1]-m[:,0,0]-m[:,2,2],m[:,1,2]+m[:,2,1],m[:,0,2]-m[:,2,0]],-1),np.stack([m[:,0,2]+m[:,2,0],m[:,1,2]+m[:,2,1],m[:,2,2]-m[:,0,0]-m[:,1,1],m[:,1,0]-m[:,0,1]],-1),np.stack([m[:,2,1]-m[:,1,2],m[:,0,2]-m[:,2,0],m[:,1,0]-m[:,0,1],m[:,0,0]+m[:,1,1]+m[:,2,2]],-1)],-2)/3
    return np.linalg.eigh(K)[1][:,:,3]
def basis(f,u): # rotation whose z is f, whose y leans to u
    z=f/np.linalg.norm(f,axis=-1,keepdims=True);x=np.cross(u,z);x/=np.linalg.norm(x,axis=-1,keepdims=True);return np.stack([x,np.cross(z,x),z],-1)
WHOLE=None # set by horde_moves.py: every bone's turn instead of the six the soldier needs
def features(path,M,a=None,b=None,short=False):
    n,par,off,ends,L,W,P,dt=fk(path);I={k:([n.index(q) for q in v] if isinstance(v,tuple) else n.index(v)) for k,v in M.items()}
    if a is None:a,b=2,len(P)
    P,W=P[a:b],W[a:b];leg=np.linalg.norm(off[I['L'][1]])+np.linalg.norm(off[I['L'][2]]);P=P/leg;t=np.arange(len(P))*dt;h=P[:,I['hips']]
    floor=np.percentile(np.r_[P[:,I['L'][3],1],P[:,I['R'][3],1]],4);P=P-[0,floor,0];h=P[:,I['hips']]
    side=P[:,I['L'][0]]-P[:,I['R'][0]];sh=P[:,I['l'][0]]-P[:,I['r'][0]];ch=np.stack([-(side+sh)[:,2],(side+sh)[:,0]],1) # facing, on the floor: x z
    ch=np.stack([ch[:,0],ch[:,1]],1);ch/=np.linalg.norm(ch,axis=1)[:,None]
    if short:
        c=[np.polyfit(t,h[:,i],2) for i in(0,2)];p=np.stack([np.polyval(q,t) for q in c],1);v=np.stack([np.polyval(np.polyder(q),t) for q in c],1);f=v/np.linalg.norm(v,axis=1)[:,None]
    else:
        s=.45/dt;p=smooth(h[:,[0,2]],s);v=np.gradient(p,dt,axis=0);f=smooth(ch,s);f/=np.linalg.norm(f,axis=1)[:,None]
    F=np.zeros((len(P),3,3));F[:,1,1]=1;F[:,0,0]=f[:,1];F[:,2,0]=-f[:,0];F[:,0,2]=f[:,0];F[:,2,2]=f[:,1];Ft=F.transpose(0,2,1) # columns: left, up, ahead
    o=np.stack([p[:,0],0*t,p[:,1]],1);rel=np.einsum('tij,tkj->tki',Ft,P-o[:,None]);R=np.einsum('tij,tkjl->tkil',Ft,W);vel=np.einsum('tij,tj->ti',Ft,np.stack([v[:,0],0*t,v[:,1]],1))
    # trunk and arms by how they turned from the pose with arms out; feet by where they point
    V=[rel[:,I['hips']]];Q=[R[:,I[k]] for k in('hips','spine','chest','head')]
    for s_ in 'LR':
        _,k,an,toe=I[s_];V+=[rel[:,k],rel[:,an],rel[:,toe]]
        d=rel[:,toe]-rel[:,an];z=d/np.linalg.norm(d,axis=1)[:,None];x=R[:,I['hips'],:,0];x=x-z*(x*z).sum(1)[:,None];x/=np.linalg.norm(x,axis=1)[:,None];Q.append(np.stack([x,np.cross(z,x),z],-1)) # a foot hinges about the line across the hips, however far it swings
    for s_ in 'lr':
        a_,e,w=I[s_];V+=[rel[:,a_],rel[:,e],rel[:,w]]
    if WHOLE:Q=WHOLE(n,off,R)
    return dict(t=t,dt=dt,V=np.stack(V,1),Q=np.stack(Q,1),vel=vel,leg=leg)
def halves(D):
    L,R=cycles(D,True);return L
def cycles(D,half=False):
    v=D['vel'];sp=np.linalg.norm(v,axis=1);d=v/np.maximum(sp,1e-6)[:,None];an=((D['V'][:,2]-D['V'][:,5])*d).sum(1);an=smooth(an[:,None],.03/D['dt'])[:,0] # left ankle ahead of the right, along the way he goes
    up=[i for i in range(2,len(an)-2) if an[i]>=an[i-1] and an[i]>an[i+1] and an[i]>.12];lo=[i for i in range(2,len(an)-2) if an[i]<=an[i-1] and an[i]<an[i+1] and an[i]<-.12]
    ev=sorted([(i,1) for i in up]+[(i,-1) for i in lo]);o=[]
    for e in ev: # one top, one bottom, and so on
        if o and o[-1][1]==e[1]:
            if an[e[0]]*e[1]>an[o[-1][0]]*e[1]:o[-1]=e
        else:o.append(e)
    if half:return [(o[i][0],o[i+1][0],o[i][1]) for i in range(len(o)-1)],0
    return [(o[i][0],o[i+1][0],o[i+2][0]) for i in range(len(o)-2) if o[i][1]>0],[(o[i][0],o[i+1][0],o[i+2][0]) for i in range(len(o)-2) if o[i][1]<0]
SW=[0,4,5,6,1,2,3,10,11,12,7,8,9];SQ=[0,1,2,3,5,4]
def mirror(V,Q):
    V=V[:,SW]*[-1,1,1];S=np.diag([-1.,1,1]);Q=S@Q[:,SQ]@S;return V,Q
def take(D,c,half=False):
    a,m,b=c;x=np.r_[np.linspace(a,m,N//2+1)[:-1],np.linspace(m,b,N//2+1)];b=m if half else b;x=x[:N//2+1] if half else x;i=np.minimum(np.floor(x).astype(int),len(D['V'])-2);w=(x-i)
    V=D['V'][i]*(1-w)[:,None,None]+D['V'][i+1]*w[:,None,None];q0=m2q(D['Q'][i]).reshape(len(x),-1,4);q1=m2q(D['Q'][i+1]).reshape(len(x),-1,4);s=np.sign((q0*q1).sum(-1,keepdims=True));q=q0*(1-w)[:,None,None]+s*q1*w[:,None,None];q/=np.linalg.norm(q,axis=-1,keepdims=True)
    T=(b-a)*D['dt'];vel=D['vel'][a:b].mean(0);return V,q,T,vel
def flip(V,q): # the other foot first: the same step seen in a mirror
    V=V[:,SW]*[-1,1,1];q=q[:,SQ]*[1,-1,-1,1];return V,q
def close(V,q,V0,q0): # ends meet at a shared pose, the drift spread along the way
    n=len(V)-1;w=np.linspace(0,1,n+1);e=lambda x:x*x*x*(x*(6*x-15)+10)
    a=e(np.clip(1-w/.5,0,1))[:,None,None];b=e(np.clip((w-.5)/.5,0,1))[:,None,None];V=V+(V0-V[0])*a+(V0-V[-1])*b
    for k in range(1,len(q)):q[k]*=np.where((q[k]*q[k-1]).sum(-1,keepdims=True)<0,-1,1)
    s0=np.where((q0*q[0]).sum(-1,keepdims=True)<0,-1,1);s1=np.where((q0*q[-1]).sum(-1,keepdims=True)<0,-1,1);q=q+(q0*s0-q[0])*a+(q0*s1-q[-1])*b;return V,q/np.linalg.norm(q,axis=-1,keepdims=True)
gaits=[]
def gait(name,src,want,K=4,both=False,ready=None):
    C=list(ready or [])
    for D in src or []:
        L,R=cycles(D);C+=[take(D,c) for c in L]
        if both:
            for c in R:
                V,q,T,v=take(D,c);V,q=flip(V,q);C.append((V,q,T,v*[-1,1,1]))
            for a,b,k in halves(D):
                V,q,T,v=take(D,(a,b,b+(b-a)) if b+(b-a)<len(D['V'])-1 else (a,b,b),half=True)
                if k<0:V,q=flip(V,q);v=v*[-1,1,1]
                V2,q2=flip(V,q);C.append((np.r_[V[:-1],V2],np.r_[q[:-1],q2],2*T,v*[0,1,1]))
    C=[c for c in C if .55<c[2]<(1. if both else 1.6)]
    if not C:print('NOTHING',name);return
    sp=np.array([np.linalg.norm(c[3]) for c in C]);ok=np.argsort(abs(sp-(np.percentile(sp,want) if want>5 else want)))[:max(K,min(len(C),24))];C=[C[i] for i in ok]
    mV=np.median([c[0] for c in C],0);sc=[np.sqrt(((c[0]-mV)**2).mean())+.5*np.linalg.norm(c[0][0]-c[0][-1],axis=-1).max() for c in C];C=[C[i] for i in np.argsort(sc)[:K]]
    ref=C[0][1];al=[]
    for V,q,T,v in C:al.append((V,q*np.where((q*ref).sum(-1,keepdims=True)<0,-1,1),T,v))
    V0=np.mean([.5*(c[0][0]+c[0][-1]) for c in al],0);q0=sum(c[1][0]+c[1][-1]*np.where((c[1][0]*c[1][-1]).sum(-1,keepdims=True)<0,-1,1) for c in al);q0/=np.linalg.norm(q0,axis=-1,keepdims=True)
    out=[]
    for V,q,T,v in al:
        gap=np.linalg.norm(V[0]-V[-1],axis=-1).max();V,q=close(V,q.copy(),V0,q0);out.append((V[:-1],q[:-1],T,v));print('  %-8s %.2fs  %.2f m/s (%.2f, %.2f)  pair %.2f  gap %.3f'%(name,T,np.linalg.norm(v)*.87,v[0]*.87,v[2]*.87,np.linalg.norm(v)*T*.87,gap))
    while len(out)<K:out.append(out[len(out)%len(al)])
    T=np.mean([o[2] for o in out]);v=np.mean([o[3] for o in out],0);gaits.append((name,T,v,[(o[0],o[1]) for o in out]))
def style(s,m):return features(SRC+'/mocap/%s_%s.bvh'%(s,m),A,int(cuts[s][m+'_START']),int(cuts[s][m+'_STOP']))
def cmu(*w):return [features(SRC+'/cmu/%s.bvh'%k,B,short=True) for k in w]
if __name__=='__main__':
    D=style('Swat','ID');i=np.linspace(60,60+int(6/D['dt']),N+1).astype(int);V=D['V'][i];q=m2q(D['Q'][i]).reshape(N+1,-1,4)
    V,q=close(V,q,.5*(V[0]+V[-1]),q[0].copy());gaits.append(('idle',6.,np.zeros(3),[(V[:-1],q[:-1])]*4))
    gait('walk',[style('Swat','FW')],85);gait('brisk',[style('Swat','FR')],90)
    gait('back',[style('Swat','BW')],85);gait('backrun',[style('Swat','BR')],92)
    gait('jog',cmu('16_35','16_36','35_17'),2.95/.87,both=True);gait('run',cmu(*['09_%02d'%i for i in range(1,12)],'35_19','35_21','35_22','35_24','35_26'),3.65/.87,both=True);gait('fast',cmu('16_45','16_46','16_55','104_37','104_48'),4.4/.87,both=True)
    n,T,v,C=next(x for x in gaits if x[0]=='jog');gaits.append(('backjog',T,-v,[(np.roll(V[::-1],1+N//2,0),np.roll(q[::-1],1+N//2,0)) for V,q in C])) # a quick retreat is a jog run backwards
    with open(OUT,'wb') as f:
        f.write(struct.pack('<4sIII',b'MOV1',len(gaits),4,N))
        for n,T,v,C in gaits:
            f.write(struct.pack('<16sf3f',n.encode(),T,*v))
            for V,q in C:f.write(np.concatenate([V.reshape(N,-1),q.reshape(N,-1)],1).astype('<f4').tobytes())
    print('SIZE',os.path.getsize(OUT),V.shape,q.shape)
