"""Microsoft Rocketbox people (MIT) as the infected: assets/horde/horde.bin and, with -- pictures, z0.._a/_n.pic
  blender -b --factory-startup --python tools/armed/rocketbox.py [-- pictures k,k,..]
Reads build/sources/rocketbox (see its pick.txt). Every figure ends on the game's 21 bones with
the arms straight out, fingers hooked, the jaw a little slack. Space: x left, y up, z ahead, metres."""
import bpy,bmesh,os,sys,struct,math,numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);ROOT=os.path.join(HERE,'../..');SRC=ROOT+'/build/sources/rocketbox/';OUT=os.environ.get('OUT',ROOT+'/assets/horde');np.set_printoptions(suppress=True,precision=3)
BONES=['hips','spine','chest','neck','head','Lclav','Lup','Lfore','Lhand','Rclav','Rup','Rfore','Rhand','Lthigh','Lcalf','Lfoot','Ltoe','Rthigh','Rcalf','Rfoot','Rtoe'];B={k:i for i,k in enumerate(BONES)}
LODS=(1.,.42,.14,.045);HOOK=(.34,.52,.36)
AT={'body':(0,0,.5,1),'head':(.5,0,.5,.5),'opacity':(.5,.5,.5,.5)} # one picture for each person
PICK=[l.strip() for l in open(SRC+'pick.txt') if l.strip()]
BIP={'Pelvis':'hips','Spine':'spine','Spine1':'chest','Spine2':'chest','Neck':'neck','Head':'head'}
for s in 'LR':
    for k,v in (('Clavicle','clav'),('UpperArm','up'),('Forearm','fore'),('Hand','hand'),('Thigh','thigh'),('Calf','calf'),('Foot','foot'),('Toe0','toe')):BIP[s+' '+k]=s+v
def game_bone(n):
    n=n.replace('Bip01 ','')
    if n in BIP:return BIP[n]
    if 'Finger' in n:return n[0]+'hand'
    if 'Toe' in n:return n[0]+'toe'
    return 'head' # eyes, lids, lips, brows
def T(v):m=np.eye(4);m[:3,3]=v;return m
def aim(a,b): # the shortest turn from a to b
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=a@b;k=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);R=np.eye(4);R[:3,:3]=np.eye(3)+k+k@k/(1+c);return R
def turn(axis,a):
    x,y,z=np.asarray(axis,float)/np.linalg.norm(axis);c,s=math.cos(a),math.sin(a);C=1-c;R=np.eye(4);R[:3,:3]=[[c+x*x*C,x*y*C-z*s,x*z*C+y*s],[y*x*C+z*s,c+y*y*C,y*z*C-x*s],[z*x*C-y*s,z*y*C+x*s,c+z*z*C]];return R
def about(c,R):return T(c)@R@T(-np.asarray(c))
def person(k):
    d=SRC+'Assets/Avatars/'+PICK[k];name=PICK[k].split('/')[1];bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.fbx(filepath=d+'/Export/'+name+'.fbx')
    arm=[o for o in bpy.data.objects if o.type=='ARMATURE'][0];obs=[o for o in bpy.data.objects if o.type=='MESH'];ob=max(obs,key=lambda o:len(o.data.vertices));me=ob.data
    G=lambda v:np.array([v[0],v[2],-v[1]]);H={b.name.replace('Bip01 ',''):G(arm.matrix_world@b.head_local) for b in arm.data.bones};par={b.name.replace('Bip01 ',''):(b.parent.name.replace('Bip01 ','') if b.parent else None) for b in arm.data.bones}
    P=np.array([G(ob.matrix_world@v.co) for v in me.vertices]);names=[g.name.replace('Bip01 ','') for g in ob.vertex_groups];W=np.zeros((len(P),len(names)))
    for v in me.vertices:
        for g in v.groups:W[v.index,g.group]=g.weight
    W/=np.maximum(W.sum(1),1e-9)[:,None]
    # From the pose they were built in to the one the movement was recorded from.
    M={n:np.eye(4) for n in set(names)|set(H)};p1=lambda m,v:(m@np.r_[v,1])[:3]
    for s,q in(('L',1.),('R',-1.)):
        S,E,Wr=H[s+' UpperArm'],H[s+' Forearm'],H[s+' Hand'];out=np.array([q,0,0]);G1=about(S,aim(E-S,out));e=p1(G1,E);G2=about(e,aim(p1(G1,Wr)-e,out))@G1;w=p1(G2,Wr);f=p1(G2,H[s+' Finger2']);G3=about(w,aim(f-w,np.array([q,-.03,0])))@G2
        M[s+' UpperArm'],M[s+' Forearm'],M[s+' Hand']=G1,G2,G3
        for n in names:
            if n.startswith(s+' ') and any(t in n for t in('UpArm','Twist')):M[n]=G1 if 'Up' in n else G2
        for fi in range(5):
            m=G3
            for j,nm in enumerate(('%s Finger%d'%(s,fi),'%s Finger%d1'%(s,fi),'%s Finger%d2'%(s,fi))):
                if nm not in H:continue
                a=HOOK[j]*(1+.24*math.sin(fi*2.3+(0 if q>0 else 1.7)+k))*(.35 if fi==0 else 1);m=about(p1(m,H[nm]),turn((0,0,1),-q*a))@m;M[nm]=m
    slack=math.radians((2,4,7,3,5)[k%5]);J_=about(H['MJaw'],turn((1,0,0),slack)) if 'MJaw' in H else np.eye(4)
    def under(n,top):
        while n:
            if n==top:return True
            n=par.get(n)
        return False
    for n in names:
        if under(n,'MJaw'):M[n]=J_
    lid=.0010*(k%3) # tired lids, some more than others
    for n in names:
        if 'BlinkTop' in n:M[n]=T((0,-lid,0))
    Q=np.einsum('vj,jab,vb->va',W,np.array([M[n] for n in names]),np.c_[P,np.ones(len(P))])[:,:3];low=Q[:,1].min()
    J=np.zeros((21,3))
    for n,b in BIP.items():
        if n in H and n not in('Spine2',):J[B[b]]=p1(M[n],H[n])
    J[:,1]-=low;Q[:,1]-=low
    for s in 'LR':J[B[s+'toe']][1]=max(.012,J[B[s+'toe']][1])
    eye=(H['LEye']-H['Head'])*[1,1,1];W21=np.zeros((len(P),21))
    for i,n in enumerate(names):W21[:,B[game_bone(n)]]+=W[:,i]
    me.calc_loop_triangles();uvl=me.uv_layers.active.data;kinds={i:('opacity' if 'opacity' in m.name.lower() else 'head' if 'head' in m.name.lower() else 'body') for i,m in enumerate(me.materials)};groups={}
    for t in me.loop_triangles:groups.setdefault(kinds[t.material_index],[]).append((t.vertices[:],t.loops[:]))
    dark=shadow(Q,[t for g in groups.values() if g is not groups.get('opacity') for t,_ in g]);parts=[]
    for kind,g in groups.items():
        ids={};p=[];uv=[];w=[];dk=[];tr=[]
        for vs,ls in g:
            f=[]
            for v,l in zip(vs,ls):
                u=uvl[l].uv;key=(v,round(u[0],5),round(u[1],5))
                if key not in ids:ids[key]=len(p);p.append(Q[v]);uv.append((u[0],1-u[1]));w.append(W21[v]);dk.append(dark[v])
                f.append(ids[key])
            tr.append(f)
        parts.append(dict(p=np.array(p),uv=np.array(uv),t=np.array(tr),W=np.array(w),dark=np.array(dk)*(0 if kind=='opacity' else 1),hair=kind=='opacity',kind=kind,mat=kind))
    print(k,name,'tall %.2f'%Q[:,1].max(),'tris',sum(len(m['t']) for m in parts),'eye',eye,flush=True)
    return dict(name=name,parts=parts,J=J,eye=eye,dir=d)
def shadow(P,tris): # how much of the sky each point sees past its own body
    tr=BVHTree.FromPolygons([Vector(v) for v in P],[tuple(t) for t in tris]);n=np.zeros_like(P);F=np.array([list(t) for t in tris]);fn=np.cross(P[F[:,1]]-P[F[:,0]],P[F[:,2]]-P[F[:,0]]);[np.add.at(n,F[:,k],fn) for k in range(3)];n/=np.maximum(np.linalg.norm(n,axis=1),1e-12)[:,None];o=np.zeros(len(P))
    for i in range(len(P)):
        d=Vector(n[i])
        if d.length<.5:continue
        a=d.orthogonal().normalized();b=d.cross(a);v=Vector(P[i])+d*.004;hit=0
        for r in range(20):
            t=r*2.39996;q=((r+.5)/20)**.5;h=tr.ray_cast(v,(d*math.sqrt(1-q*q*.98)+a*(q*math.cos(t))+b*(q*math.sin(t))).normalized(),.22);hit+=0 if h[0] is None else 1-(h[3]/.22)*.7
        o[i]=min(1,1.25*hit/20)
    return o
VT=np.dtype([('p','<f4',3),('n','i1',4),('t','i1',4),('uv','<f4',2),('b','u1',4),('w','u1',4)])
def tangents(pos,nor,uv,t):
    a,b,c=pos[t[:,0]],pos[t[:,1]],pos[t[:,2]];ua,ub,uc=uv[t[:,0]],uv[t[:,1]],uv[t[:,2]];e,f=b-a,c-a;d,h=ub-ua,uc-ua;r=d[:,0]*h[:,1]-h[:,0]*d[:,1];r=np.where(abs(r)<1e-12,1e-12,r)[:,None];T=(e*h[:,1:]-f*d[:,1:])/r;Bt=(f*d[:,:1]-e*h[:,:1])/r;st=np.zeros_like(pos);sb=np.zeros_like(pos)
    for k in range(3):np.add.at(st,t[:,k],T);np.add.at(sb,t[:,k],Bt)
    st-=nor*(st*nor).sum(1)[:,None];st/=np.maximum(np.linalg.norm(st,axis=1),1e-9)[:,None];return np.c_[st,np.where((np.cross(nor,st)*sb).sum(1)<0,-1.,1.)]
def lighter(q,share): # all of him as one mesh, thinned, seams kept closed
    bpy.ops.wm.read_factory_settings(use_empty=True);P=[];T=[];U=[];W=[];Hh=[];Dk=[];o=0
    for m in q['parts']:
        Dk.append(m['dark']);x,y,w,h=AT[m['kind']];u=m['uv'].copy();u=np.where((u<0)|(u>1),u-np.floor(u),u);P.append(m['p']);T.append(m['t']+o);U.append(u*[w,h]+[x,y]);W.append(m['W']);Hh.append(np.full(len(m['t']),m['hair']));o+=len(m['p'])
    P=np.concatenate(P);T=np.concatenate(T);U=np.concatenate(U);W=np.concatenate(W);Hh=np.concatenate(Hh);Dk=np.concatenate(Dk)
    used,inv=np.unique(T,return_inverse=True);T=inv.reshape(-1,3);P,U,W,Dk=P[used],U[used],W[used],Dk[used];nw,first,wi=np.unique(np.round(P,5),axis=0,return_index=True,return_inverse=True);wi=wi.ravel();F=wi[T];ok=(F[:,0]!=F[:,1])&(F[:,1]!=F[:,2])&(F[:,0]!=F[:,2]);F=F[ok];lu=U[T[ok]].reshape(-1,2);Hh=Hh[ok];W=W[first];Dk=Dk[first]
    me=bpy.data.meshes.new('m');me.from_pydata([tuple(v) for v in nw],[],[tuple(map(int,f)) for f in F])
    if len(me.polygons)!=len(F):raise SystemExit('faces lost')
    uvl=me.uv_layers.new();uvl.data.foreach_set('uv',lu.ravel());me.polygons.foreach_set('material_index',Hh.astype(np.int32));me.materials.append(bpy.data.materials.new('s'));me.materials.append(bpy.data.materials.new('h'));ob=bpy.data.objects.new('m',me);bpy.context.collection.objects.link(ob)
    gs=[ob.vertex_groups.new(name=k) for k in BONES]
    for b in range(21):
        for i in np.where(W[:,b]>.003)[0]:gs[b].add([int(i)],float(W[i,b]),'REPLACE')
    shade=ob.vertex_groups.new(name='shade')
    for i in np.where(Dk>.04)[0]:shade.add([int(i)],float(Dk[i]),'REPLACE')
    keepface=ob.vertex_groups.new(name='face');hy=q['J'][B['head']][1] # faces and hands are looked at most
    if share<1:
        hairy=np.zeros(len(nw),bool);hairy[F[Hh].ravel()]=True
        for i in np.where((nw[:,1]>hy-.02)&~hairy)[0]:keepface.add([int(i)],.35 if share>.05 else .1,'REPLACE')
        d=ob.modifiers.new('d','DECIMATE');d.ratio=share;d.vertex_group='face';d.invert_vertex_group=True;d.vertex_group_factor=.8;d.use_collapse_triangulate=True
    ev=ob.evaluated_get(bpy.context.evaluated_depsgraph_get());m=ev.to_mesh();m.calc_loop_triangles();n=len(m.vertices);co=np.empty(n*3);m.vertices.foreach_get('co',co);co=co.reshape(-1,3);lt=np.empty(len(m.loop_triangles)*3,int);m.loop_triangles.foreach_get('loops',lt);lv=np.empty(len(m.loops),int);m.loops.foreach_get('vertex_index',lv);mi=np.empty(len(m.loop_triangles),int);m.loop_triangles.foreach_get('material_index',mi);uv=np.empty(len(m.loops)*2);m.uv_layers.active.data.foreach_get('uv',uv);uv=uv.reshape(-1,2);WW=np.zeros((n,21));DD=np.zeros(n)
    for v in m.vertices:
        for e in v.groups:
            if e.group<21:WW[v.index,e.group]=e.weight
            elif e.group==21:DD[v.index]=e.weight
    F=lv[lt].reshape(-1,3);fn=np.cross(co[F[:,1]]-co[F[:,0]],co[F[:,2]]-co[F[:,0]]);nor=np.zeros((n,3));[np.add.at(nor,F[:,k],fn) for k in range(3)];nor/=np.maximum(np.linalg.norm(nor,axis=1),1e-12)[:,None]
    key=np.c_[lv[lt],np.round(uv[lt]*8192).astype(int)];_,fi,iv=np.unique(key,axis=0,return_index=True,return_inverse=True);iv=iv.ravel();vi=lv[lt][fi];p,no,u,w=co[vi],nor[vi],uv[lt][fi],WW[vi];t=iv.reshape(-1,3);tan=tangents(p,no,u,t);t=np.concatenate([t[mi==0],t[mi==1]]);nh=(mi==1).sum()
    o4=np.argsort(-w,1)[:,:4];w4=np.take_along_axis(w,o4,1);w4/=np.maximum(w4.sum(1),1e-9)[:,None];v=np.zeros(len(p),VT);qn=lambda a:np.clip(np.round(a*127),-127,127).astype(np.int8);v['p']=p;v['n'][:,:3]=qn(no);v['n'][:,3]=np.round(127*(1-.86*np.clip(DD[vi],0,1)));v['t']=qn(tan);v['uv']=u;v['b']=o4;z=np.round(w4*255);z[:,0]+=255-z.sum(1);v['w']=z;return v,t.astype('<u4'),nh

def tga(path):
    im=bpy.data.images.load(path);im.colorspace_settings.name='Non-Color';im.alpha_mode='CHANNEL_PACKED';w,h=im.size;a=np.empty(w*h*4,np.float32);im.pixels.foreach_get(a);bpy.data.images.remove(im);return a.reshape(h,w,4)[::-1]
def half(a,ax):return .5*(a[::2]+a[1::2]) if ax==0 else .5*(a[:,::2]+a[:,1::2])
def fit(a,w,h):
    while a.shape[1]>w:a=half(a,1)
    while a.shape[0]>h:a=half(a,0)
    while a.shape[1]<w:a=np.repeat(a,2,1)
    while a.shape[0]<h:a=np.repeat(a,2,0)
    return a
def paint(q,kind,values,n=512): # a value at every corner, laid out as the picture is
    o=np.zeros((n,n));seen=np.zeros((n,n),bool);m=[m for m in q['parts'] if m['kind']==kind][0];uv=(m['uv']-np.floor(m['uv']))*n
    for t in m['t']:
        a,b,c=uv[t];x0,y0=np.floor(np.min([a,b,c],0)).astype(int);x1,y1=np.ceil(np.max([a,b,c],0)).astype(int)
        if x1-x0>n/2 or y1-y0>n/2:continue
        X,Y=np.meshgrid(np.arange(max(0,x0-1),min(n,x1+2))+.5,np.arange(max(0,y0-1),min(n,y1+2))+.5);d=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if abs(d)<1e-9 or not X.size:continue
        u=((b[1]-c[1])*(X-c[0])+(c[0]-b[0])*(Y-c[1]))/d;v=((c[1]-a[1])*(X-c[0])+(a[0]-c[0])*(Y-c[1]))/d;w=1-u-v;i=(u>-.15)&(v>-.15)&(w>-.15);yy,xx=(Y-.5).astype(int)[i],(X-.5).astype(int)[i];o[yy,xx]=(u*values[t[0]]+v*values[t[1]]+w*values[t[2]])[i];seen[yy,xx]=True
    return o,seen
def pictures(k,q):
    from pics import pack,lin,slope
    W=2048;c=np.zeros((W,W,4),np.float32);n=np.zeros((W,W,4),np.float32);n[...,:2]=.5;n[...,2]=.8;n[...,3]=1;files=os.listdir(q['dir']+'/Textures');pick=lambda kind,what:next((q['dir']+'/Textures/'+f for f in files if ('_%s_'%kind in f) and f.lower().endswith(what+'.tga')),None)
    face=None
    for kind in('head','body','opacity'):
        x,y,w,h=[int(v*W) for v in AT[kind]];p=pick(kind,'color')
        if not p:continue
        a=fit(tga(p),w,h)
        if kind!='opacity':a[...,3]=1
        c[y:y+h,x:x+w]=a
        if kind=='opacity':n[y:y+h,x:x+w,3]=0;continue
        nn=pick(kind,'normal');sp=pick(kind,'specular')
        if nn:n[y:y+h,x:x+w,:2]=fit(tga(nn),w,h)[...,:2]
        if sp:n[y:y+h,x:x+w,2]=np.clip(.93-.62*fit(tga(sp),w,h)[...,:3].mean(-1),.34,.95)
        l=a[...,:3]@[.299,.587,.114]+1e-4;cb=(a[...,2]-l)/l;cr=(a[...,0]-l)/l
        if kind=='head':
            m=[m for m in q['parts'] if m['kind']=='head'][0];hy=q['J'][4][1];r,seen=paint(q,'head',((m['p'][:,2]>q['J'][4][2]+.05)&(m['p'][:,1]>hy+.01)&(m['p'][:,1]<hy+.075)).astype(float),h);s=seen&(r>.9);face=(np.median(cb[s]),np.median(cr[s]),np.median(l[s])) if s.sum()>50 else (-.25,.3,.6);n[y:y+h,x:x+w,3]=0
        else: # skin on the body: the face's own colour, where a body can be bare
            m=[m for m in q['parts'] if m['kind']=='body'][0];Wt=m['W'];hy=q['J'][3][1];lim=Wt[:,[B['Lhand'],B['Rhand']]].sum(1)*2+Wt[:,[B['Lfore'],B['Rfore'],B['Lup'],B['Rup']]].sum(1)+(m['p'][:,1]>hy-.17)*1.+(m['p'][:,1]<.62)*(m['p'][:,1]>.02)*1.;r,seen=paint(q,'body',np.minimum(2,lim));up=lambda z:np.repeat(np.repeat(z,h//512,0),max(1,w//512),1)
            near=(np.abs(cb-face[0])<.13)&(np.abs(cr-face[1])<.15)&(l>face[2]*.45)&(l<face[2]*1.6);s=(near&(up(r)>.5)).astype(np.float32)
            for _ in range(3):s=.2*(s+np.roll(s,2,0)+np.roll(s,-2,0)+np.roll(s,2,1)+np.roll(s,-2,1))
            n[y:y+h,x:x+w,3]=1-np.clip((s-.45)*6,0,1);hand=up(paint(q,'body',Wt[:,[B['Lhand'],B['Rhand']]].sum(1))[0])>.6;n[y:y+h,x:x+w,3][hand&(l>.12)&(cr>.02)]=0
    side=c[...,3].copy();x,y,w,h=[int(v*W) for v in AT['opacity']];keep=side[y:y+h,x:x+w].copy();c[...,3]=n[...,3];c[y:y+h,x:x+w,3]=keep;n[...,3]=1 # where it is skin travels with the colour
    print(k,q['name'],'skin on the body %.0f%%'%(100*(1-c[:,:W//2,3]).mean()),'face',np.round(face,2),flush=True);pack(c,OUT+'/z%d_a.pic'%k,W,lin);pack(slope(n),OUT+'/z%d_n.pic'%k,W//2,slope)
if 'pictures' in sys.argv:
    for k in [int(v) for v in sys.argv[-1].split(',')]:q=person(k);pictures(k,q)
    sys.exit()
N=int(os.environ.get('PEOPLE',len(PICK)));f=open(OUT+'/horde.bin','wb');f.write(struct.pack('<4sIII',b'HRD2',N,len(LODS),21));body=[]
for k in range(N):
    q=person(k);f.write(struct.pack('<16s',q['name'][:15].encode())+q['J'].astype('<f4').tobytes()+np.asarray(q['eye'],'<f4').tobytes());line=[]
    for s_ in LODS:v,t,nh=lighter(q,s_);f.write(struct.pack('<III',len(v),len(t)*3-nh*3,nh*3));body.append((v,t));line.append('%d/%d'%(len(t),nh))
    print(q['name'],line,flush=True)
for v,t in body:f.write(v.tobytes());f.write(t.tobytes())
f.close();print('SIZE',os.path.getsize(OUT+'/horde.bin'))
