import json,struct,numpy as np
CT={5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'};NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
class G:
    def __init__(s,d):
        s.g=json.load(open(d+'/scene.gltf'));s.b=open(d+'/'+s.g['buffers'][0]['uri'],'rb').read();s.n=s.g['nodes'];s.par=[-1]*len(s.n)
        for i,n in enumerate(s.n):
            for c in n.get('children',[]):s.par[c]=i
        s.tracks={}
        for c in s.g['animations'][0]['channels']:
            a=s.g['animations'][0]['samplers'][c['sampler']];s.tracks[(c['target']['node'],c['target']['path'])]=(s.acc(a['input'])[:,0],s.acc(a['output']),a.get('interpolation','LINEAR'))
        s.dur=max(t[0][-1] for t in s.tracks.values())
    def acc(s,i):
        a=s.g['accessors'][i];v=s.g['bufferViews'][a['bufferView']];o=v.get('byteOffset',0)+a.get('byteOffset',0);k=NC[a['type']];dt=np.dtype(CT[a['componentType']]);st=v.get('byteStride',0) or dt.itemsize*k
        raw=np.frombuffer(s.b,np.uint8,st*(a['count']-1)+dt.itemsize*k,o);idx=np.arange(a['count'])[:,None]*st+np.arange(dt.itemsize*k);return raw[idx].copy().view(dt).reshape(a['count'],k)
    def trs(s,i,t):
        n=s.n[i]
        if 'matrix' in n:
            M=np.array(n['matrix']).reshape(4,4).T;sc=np.linalg.norm(M[:3,:3],axis=0);T,R,S=M[:3,3],m2q(M[:3,:3]/sc),sc
        else:T,R,S=np.array(n.get('translation',[0,0,0.])),np.array(n.get('rotation',[0,0,0,1.])),np.array(n.get('scale',[1,1,1.]))
        for p,k in(('translation',0),('rotation',1),('scale',2)):
            q=s.tracks.get((i,p))
            if q is None:continue
            ts,v,_=q;j=np.clip(np.searchsorted(ts,t)-1,0,max(0,len(ts)-2));
            if len(ts)<2:val=v[0]
            else:
                f=np.clip((t-ts[j])/(ts[j+1]-ts[j]),0,1);a,b=v[j].astype(float),v[j+1].astype(float)
                if p=='rotation' and np.dot(a,b)<0:b=-b
                val=a+(b-a)*f
                if p=='rotation':val=val/np.linalg.norm(val)
            if k==0:T=val
            elif k==1:R=val
            else:S=val
        return T,R,S
    def world(s,t):
        W=[None]*len(s.n)
        def go(i):
            if W[i] is None:
                T,R,S=s.trs(i,t);M=np.eye(4);M[:3,:3]=q2m(R)*S;M[:3,3]=T;W[i]=M if s.par[i]<0 else go(s.par[i])@M
            return W[i]
        for i in range(len(s.n)):go(i)
        return W
def q2m(q):
    x,y,z,w=q;return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def m2q(m):
    t=np.trace(m)
    if t>0:s=np.sqrt(t+1)*2;q=[(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,s/4]
    else:
        i=int(np.argmax(np.diag(m)));j,k=(i+1)%3,(i+2)%3;s=np.sqrt(m[i,i]-m[j,j]-m[k,k]+1)*2;q=[0]*4;q[i]=s/4;q[j]=(m[j,i]+m[i,j])/s;q[k]=(m[k,i]+m[i,k])/s;q[3]=(m[k,j]-m[j,k])/s
    q=np.array(q);return q/np.linalg.norm(q)
