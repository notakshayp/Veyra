"""Turns the downloaded models into assets/armed/kit.bin.
  SRC=folder blender -b --disable-autoexec --factory-startup SRC/swat/source/swat.blend --python tools/armed/convert.py
SRC holds swat/ (S.W.A.T. Operator by SpatialNeglect, M4 by bobeer), carbine/ and pistol/ (DJMaesen), as unpacked.
Space: x right, y up, z back, metres. A gun's own origin is where its animation keeps it at rest."""
import bpy,os,sys,struct,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);from gltf import G,m2q
SRC=os.environ['SRC'];OUT=os.path.join(HERE,'../../assets/armed');U=.0081;np.set_printoptions(suppress=True,precision=3)
FLIP=np.diag([-1.,1.,-1.,1.])
M4_AT=np.array([0,.034,.140])   # where the M4 sits on the carbine's hands, in the gun's frame before the flip
parts=[];rigs=[];ROOTS={'shotgun':'shotgun'};MORE={'ak':{'Mag':'mag','Bolt':'bolt','Release':'release','Trigger':'trigger','Round':'bullet'},'shotgun':{'Pump':'pump','Lid':'lid','Slug':'slug','Trigger':'trigger'}};RESTS={'shotgun':128,'ak':198} # what the later guns call their pieces, and a frame where they are held still
def weld(pos,nor,tan,uv,bone,wei):
    key=np.c_[np.round(pos,6),np.round(nor,3),np.round(tan,3),np.round(uv,5),bone,np.round(wei,3)];_,first,inv=np.unique(key,axis=0,return_index=True,return_inverse=True);return [a[first] for a in (pos,nor,tan,uv,bone,wei)]+[inv.ravel()]
def add(name,mat,pos,nor,tan,uv,bone,wei,ix):
    tri=pos[ix.reshape(-1,3)];gn=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]);parts.append((name,mat,pos,nor,tan,uv,bone,wei,ix));print('PART %-10s mat %d verts %6d tris %6d  %s %s'%(name,mat,len(pos),len(ix)//3,pos.min(0),pos.max(0)))
def tangents(pos,nor,uv,ix):
    t=ix.reshape(-1,3);a,b,c=pos[t[:,0]],pos[t[:,1]],pos[t[:,2]];ua,ub,uc=uv[t[:,0]],uv[t[:,1]],uv[t[:,2]];e,f=b-a,c-a;d,g=ub-ua,uc-ua;r=d[:,0]*g[:,1]-g[:,0]*d[:,1];r=np.where(abs(r)<1e-12,1e-12,r)[:,None]
    T=(e*g[:,1:]-f*d[:,1:])/r;B=(f*d[:,:1]-e*g[:,:1])/r;st=np.zeros_like(pos);sb=np.zeros_like(pos)
    for k in range(3):np.add.at(st,t[:,k],T);np.add.at(sb,t[:,k],B)
    st-=nor*(st*nor).sum(1)[:,None];st/=np.maximum(np.linalg.norm(st,axis=1),1e-9)[:,None];s=np.where((np.cross(nor,st)*sb).sum(1)<0,-1.,1.);return np.c_[st,s]
def rigid(M):
    c=np.linalg.norm(M[:3,0]);R=M[:3,:3]/c;return R,M[:3,3],c
def rig(name,folder,root,scale,pieces,rest,mats,replace):
    g=G(os.path.join(SRC,folder));nm=[n['name'] for n in g.n];W0=g.world(rest/30);o=(FLIP@W0[nm.index(root)])[:3,3]*scale;C=np.eye(4);C[:3,:3]=FLIP[:3,:3]*scale;C[:3,3]=-o
    sk=g.g['skins'][0];J=sk['joints'];ibm=g.acc(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype(float);F=int(round(g.dur*30))+1;used=[k for k in range(len(J)) if not nm[J[k]].startswith(('Joint','_root'))]
    names=[k for k in pieces]+[nm[J[k]].rsplit('_',1)[0] for k in used];fr=np.zeros((F,len(names),7),np.float32);inv=[]
    Croot0=C@W0[nm.index(root)];Rr0,pr0,cr=rigid(Croot0)
    for f in range(F):
        W=g.world(f/30);R,p,c=rigid(C@W[nm.index(root)]);Gr=np.eye(4);Gr[:3,:3]=R;Gr[:3,3]=p;Xr=np.linalg.inv(W[nm.index(root)])
        for i,k in enumerate(pieces):
            if pieces[k]==root:M=Gr
            else:
                n=nm.index(pieces[k]);d=(Xr@W[n])@np.linalg.inv(np.linalg.inv(W0[nm.index(root)])@W0[n]);D=np.eye(4);D[:3,:3]=d[:3,:3]/np.cbrt(np.linalg.det(d[:3,:3]));D[:3,3]=d[:3,3]*cr;M=Gr@D
            fr[f,i,:3]=M[:3,3];fr[f,i,3:]=m2q(M[:3,:3])
        for q,k in enumerate(used):
            R,p,c=rigid(C@W[J[k]]);fr[f,len(pieces)+q,:3]=p;fr[f,len(pieces)+q,3:]=m2q(R)
    for b in range(fr.shape[1]): # quaternions keep to one side, so blending never takes the long way
        for f in range(1,F):
            if np.dot(fr[f,b,3:],fr[f-1,b,3:])<0:fr[f,b,3:]*=-1
    inv=[np.eye(4)[:3]]*len(pieces)
    for k in used:
        M=C@W0[J[k]];R,p,c=rigid(M);Gi=np.eye(4);Gi[:3,:3]=R.T;Gi[:3,3]=-R.T@p;inv.append((Gi@M@ibm[k])[:3])
    rigs.append((name,names,np.array(inv,np.float32),fr));print('RIG',name,len(names),'bones',F,'frames',names[:len(pieces)])
    slot={k:len(pieces)+q for q,k in enumerate(used)};up={}
    for k in range(len(J)): # weight on a tip joint belongs to the bone before it
        n=J[k]
        while nm[n].startswith(('Joint','_root')) and g.par[n] in J:n=g.par[n]
        up[k]=slot.get(J.index(n),len(pieces))
    for i,n in enumerate(g.n):
        if 'mesh' not in n:continue
        pr=g.g['meshes'][n['mesh']]['primitives'][0];at=pr['attributes'];pos=g.acc(at['POSITION']).astype(float);nor=g.acc(at['NORMAL']).astype(float);uv=g.acc(at['TEXCOORD_0']).astype(float);ix=g.acc(pr['indices']).ravel().astype(np.int64)
        if 'skin' in n:
            jo=g.acc(at['JOINTS_0']);we=g.acc(at['WEIGHTS_0']).astype(float);we=we/np.maximum(we.sum(1),1e-6)[:,None];jo=np.vectorize(lambda v:up[v])(jo);add(name+'.arms',mats['arms'],pos,nor,tangents(pos,nor,uv,ix),uv,jo,we,ix)
        elif not replace:
            node=nm[g.par[i]];b=next((q for q,k in enumerate(pieces) if pieces[k]==node),0);M=np.linalg.inv(W0[nm.index(root)])@W0[i];L=M[:3,:3]/np.linalg.norm(M[:3,0]);p=(M[:3,:3]@pos.T).T+M[:3,3];p=p*cr*[1,1,1];nn=(L@nor.T).T
            Rb=Rr0 if False else np.eye(3);add(name+'.'+node[:9],mats['gun'],p,nn,tangents(p,nn,uv,ix),uv,np.tile([b,0,0,0],(len(p),1)),np.tile([1.,0,0,0],(len(p),1)),ix)
    return names
# ---- The rifle: the carbine's hands on the M4 -----------------------------------
rig('rifle','carbine','carbine',U/.0208,{'Gun':'carbine','Mag':'clip','Bolt':'bolt','Handle':'handle','Trigger':'trigger','Cover':'lid'},180,{'arms':6,'gun':0},True)
g=bpy.data.objects['part_2_low'];g.constraints.clear();g.parent=None;dg=bpy.context.evaluated_depsgraph_get();me=g.evaluated_get(dg).to_mesh();me.calc_loop_triangles()
co=np.array([v.co for v in me.vertices]);root=np.arange(len(co))
def find(a):
    while root[a]!=a:root[a]=root[root[a]];a=root[a]
    return a
for e in me.edges:
    a,b=find(e.vertices[0]),find(e.vertices[1])
    if a!=b:root[a]=b
seen={}
for i,c in enumerate(np.round(co,5)):
    k=tuple(c)
    if k in seen:
        a,b=find(i),find(seen[k])
        if a!=b:root[a]=b
    else:seen[k]=i
root=np.array([find(i) for i in range(len(co))]);bone=np.zeros(len(co),int);matv=np.zeros(len(co),int)
for p in me.polygons:matv[list(p.vertices)]=p.material_index
mn=[m.name for m in g.data.materials];small=[]
for r in np.unique(root):
    s=root==r;lo,hi=co[s].min(0),co[s].max(0);m=mn[matv[s][0]];b=0
    if m.startswith('lambert') and lo[1]<.0 and hi[1]<.03 and lo[2]>-.06:b=1
    elif m.startswith('lambert') and lo[1]>.007 and hi[1]<.029 and lo[2]>-.05 and hi[2]<.01:b=1
    elif m=='g4' and lo[1]>.066 and lo[2]>-.16 and hi[2]<-.12:b=3
    elif m=='g3' and lo[2]<-.075 and .01<hi[2]<.02 and hi[0]<.0095 and lo[0]>-.0095 and lo[1]>.04:b=2
    elif m=='g3' and lo[1]<-.02 and lo[2]>-.092 and hi[2]<-.07 and hi[0]<.005:b=4
    bone[s]=b
    if False and abs(lo[0])<.02 and lo[2]>-.12 and hi[2]<.04 and lo[1]>.03 and hi[1]<.075:small.append((s.sum(),m,lo,hi))
for q in sorted(small,key=lambda x:-x[0])[:14]:print('NEAR PORT',*q)
uvl=np.empty(len(me.loops)*2);me.uv_layers.active.data.foreach_get('uv',uvl);uvl=uvl.reshape(-1,2);cn=np.array([c.vector[:] for c in me.corner_normals]);lt=np.array([t.loops[:] for t in me.loop_triangles]);lm=np.array([t.material_index for t in me.loop_triangles]);lv=np.array([l.vertex_index for l in me.loops])
order={'g3':0,'g5':1,'g4':2,'g2':3,'lambert1.003':4}
for k,name in enumerate(mn):
    L=lt[lm==k]
    if name=='g2': # the panes and the printed mark come out: one looks through a real opening
        c=co[lv[L]]+M4_AT;own=root[lv[L[:,0]]];keep=np.ones(len(L),bool)
        for r in np.unique(own):
            q=c[own==r].reshape(-1,3);lo,hi=q.min(0),q.max(0)
            if lo[0]>-.0152 and hi[0]<.0170 and lo[1]>.140 and hi[1]<.1645 and lo[2]>.190 and hi[2]<.214 and hi[2]-lo[2]<.0045:keep[own==r]=False;print('GLASS out',(own==r).sum())
        L=L[keep]
    L=L.ravel()
    if not len(L):continue
    p=co[lv[L]]+M4_AT;n=cn[L];uv=np.c_[uvl[L][:,0],1-uvl[L][:,1]];b=np.c_[bone[lv[L]],np.zeros((len(L),3),int)];w=np.tile([1.,0,0,0],(len(L),1));p,n,_,uv,b,w,ix=weld(p,n,np.zeros((len(L),4)),uv,b,w);add('m4.'+name[:7],order[name],p,n,tangents(p,n,uv,ix),uv,b,w,ix)
rig('pistol','pistol','BPpistol',U,{'Gun':'BPpistol','Mag':'clip','Slide':'slide','Trigger':'trigger','Catch':'slidecatch','Barrel':'lid','Round':'bullet','RoundB':'bullet_1'},180,{'arms':6,'gun':5},False)
for who,root,mat,extra in (('ak','ak',8,{}),('shotgun','shotgun',9,{}),('smg','smg45',10,{'Mag':'clip','Bolt':'bolt','Carrier':'carrier','Trigger':'trigger','Round':'bullet'})):
    if not os.path.exists(os.path.join(SRC,who,'scene.gltf')):print('NOT THERE',who);continue
    extra=MORE.get(who,extra);rig(who,who,ROOTS.get(who,root),U,{'Gun':ROOTS.get(who,root),**extra},RESTS.get(who,180),{'arms':6,'gun':mat},False)
a=[p for p in parts if p[0].endswith('.arms')];assert np.allclose(a[0][2],a[1][2]) and (a[0][6]-6==a[1][6]-8).all();parts=[p for p in parts if not p[0].endswith('.arms') or p[0]=='rifle.arms'] # one pair of arms, bones counted from the first joint
from mathutils.bvhtree import BVHTree
from mathutils import Vector
sky={}
for who in ('m4','pistol','ak','shotgun','smg'):
    own=[q for q in parts if q[0].startswith(who+'.')];vs=[];ts=[];o=0
    for q in own:vs+=[tuple(v) for v in q[2]];ts+=[tuple(int(x)+o for x in t) for t in q[8].reshape(-1,3)];o+=len(q[2])
    tree=BVHTree.FromPolygons(vs,ts);K=20;gold=np.pi*(3-5**.5)
    for q in own:
        P,Nn=q[2],q[3];Nn=Nn/np.maximum(np.linalg.norm(Nn,axis=1),1e-9)[:,None];a=np.where(abs(Nn[:,:1])<.9,[[1.,0,0]],[[0,1.,0]]);A=np.cross(a,Nn);A/=np.linalg.norm(A,axis=1)[:,None];B=np.cross(Nn,A);acc=np.zeros(len(P))
        for k in range(K):
            r=np.sqrt((k+.5)/K);h=np.sqrt(1-r*r);D=A*(r*np.cos(k*gold))+B*(r*np.sin(k*gold))+Nn*h;S=P+Nn*.0009
            for i in range(len(P)):
                d=tree.ray_cast(Vector(S[i]),Vector(D[i]),.06)[3];acc[i]+=1 if d is None else (d/.06)**.5
        sky[q[0]]=acc/K
print('SKY',{k:round(float(v.mean()),2) for k,v in sky.items()})
with open(OUT+'/kit.bin','wb') as f:
    f.write(struct.pack('<4sII',b'KIT2',len(parts),len(rigs)))
    for n,m,p,no,ta,uv,b,w,ix in parts:f.write(struct.pack('<16sIII',n.encode()[:15],m,len(p),len(ix)))
    for n,names,inv,fr in rigs:f.write(struct.pack('<16sII',n.encode(),len(names),len(fr)))
    for n,m,p,no,ta,uv,b,w,ix in parts:
        v=np.zeros(len(p),np.dtype([('p','<f4',3),('n','i1',4),('t','i1',4),('uv','<f4',2),('b','u1',4),('w','u1',4)]));q=lambda a:np.clip(np.round(a*127),-127,127).astype(np.int8)
        v['p']=p;v['n'][:,:3]=q(no/np.maximum(np.linalg.norm(no,axis=1),1e-9)[:,None]);v['t']=q(ta);v['n'][:,3]=np.round(127*sky.get(n,np.ones(len(p))));v['uv']=uv;v['b']=b;W=np.round(w*255);W[:,0]+=255-W.sum(1);v['w']=W;f.write(v.tobytes());f.write(ix.astype('<u4').tobytes())
    for n,names,inv,fr in rigs:
        for k in names:f.write(struct.pack('<16s',k.encode()[:15]))
        f.write(inv.astype('<f4').tobytes());f.write(fr.astype('<f4').tobytes())
print('SIZE',os.path.getsize(OUT+'/kit.bin'))
