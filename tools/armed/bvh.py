import numpy as np,re
def load(p):
    L=open(p).read().split('\n');names=[];par=[];chan=[];off=[];ends={};st=[];i=0;cur=-1
    while not L[i].startswith('MOTION'):
        t=L[i].split()
        if t:
            if t[0] in('ROOT','JOINT'):names.append(t[1]);par.append(st[-1] if st else -1);off.append(None);pend=len(names)-1
            elif t[0]=='End':pend=-2
            elif t[0]=='{':st.append(pend)
            elif t[0]=='}':st.pop()
            elif t[0]=='CHANNELS':chan.append(t[2:])
            elif t[0]=='OFFSET':
                v=np.array([float(x) for x in t[1:4]])
                if st[-1]==-2:ends[st[-2]]=v
                else:off[st[-1]]=v
        i+=1
    n=int(L[i+1].split()[1]);dt=float(L[i+2].split()[2]);M=np.array([[float(x) for x in l.split()] for l in L[i+3:i+3+n]])
    return names,par,np.array(off),ends,M,dt,chan
def ry(a):c,s,z,o=np.cos(a),np.sin(a),0*a,0*a+1;return np.stack([np.stack([c,z,s],-1),np.stack([z,o,z],-1),np.stack([-s,z,c],-1)],-2)
def rx(a):c,s,z,o=np.cos(a),np.sin(a),0*a,0*a+1;return np.stack([np.stack([o,z,z],-1),np.stack([z,c,-s],-1),np.stack([z,s,c],-1)],-2)
def rz(a):c,s,z,o=np.cos(a),np.sin(a),0*a,0*a+1;return np.stack([np.stack([c,-s,z],-1),np.stack([s,c,z],-1),np.stack([z,z,o],-1)],-2)
def fk(p):
    names,par,off,ends,M,dt,chan=load(p);r=np.radians(M);F=len(M);J=len(names);L=np.zeros((F,J,3,3));W=L.copy();P=np.zeros((F,J,3))
    k=0;turn={'X':rx,'Y':ry,'Z':rz}
    for j in range(J): # each file says in which order its turns are made
        A=None;at=np.zeros((F,3))
        for c in chan[j]:
            if c[1:]=='position':at[:,'XYZ'.index(c[0])]=M[:,k]
            else:t=turn[c[0]](r[:,k]);A=t if A is None else A@t
            k+=1
        L[:,j]=A
        if par[j]<0:W[:,j]=L[:,j];P[:,j]=at
        else:W[:,j]=W[:,par[j]]@L[:,j];P[:,j]=P[:,par[j]]+(W[:,par[j]]@off[j])
    return names,par,off,ends,L,W,P,dt
