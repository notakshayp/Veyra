"""Turns the seven downloaded zombies into assets/horde/horde.bin (and, with -- pictures, z0..z6 .pic).
  SRC=folder blender -b --disable-autoexec --python tools/armed/horde.py [-- pictures]
SRC/z holds zombie_male_1, zombie_female_1, zombie_type_female_2 (martinezequielgorno) and
animated_zombie_characters_walking_dead_loop (LasquetiSpice), as unpacked. All end on the same 21 bones, arms straight out.
Space: x left, y up, z ahead, metres."""
import bpy,bmesh,os,sys,struct,numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);from gltf import G
SRC=os.environ['SRC']+'/z/';OUT=os.path.join(HERE,'../../assets/horde');os.makedirs(OUT,exist_ok=True);np.set_printoptions(suppress=True,precision=3)
BONES=['hips','spine','chest','neck','head','Lclav','Lup','Lfore','Lhand','Rclav','Rup','Rfore','Rhand','Lthigh','Lcalf','Lfoot','Ltoe','Rthigh','Rcalf','Rfoot','Rtoe'];B={k:i for i,k in enumerate(BONES)}
PAR=[-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19]
LODS=(1.,.45,.15,.045)
HOOK=np.array([.42,.72,.46]) # knuckle, middle, end: how far each joint of a hooked finger is bent
def meshes(d): # every drawn piece: positions, uv, triangles, material, joints and weights where there are any
    g=G.__new__(G);import json;g.g=json.load(open(d+'/scene.gltf'));g.b=open(d+'/'+g.g['buffers'][0]['uri'],'rb').read();g.n=g.g['nodes'];g.par=[-1]*len(g.n)
    for i,n in enumerate(g.n):
        for c in n.get('children',[]):g.par[c]=i
    g.tracks={};out=[]
    for i,n in enumerate(g.n):
        if 'mesh' not in n:continue
        for p in g.g['meshes'][n['mesh']]['primitives']:
            a=p['attributes']
            if 'TEXCOORD_0' not in a:continue
            r=dict(node=i,skin=n.get('skin'),mat=g.g['materials'][p['material']]['name'],p=g.acc(a['POSITION']).astype(float),uv=g.acc(a['TEXCOORD_0']).astype(float),n=g.acc(a['NORMAL']).astype(float),t=g.acc(p['indices']).reshape(-1,3).astype(np.int64))
            if 'JOINTS_0' in a:r['j']=g.acc(a['JOINTS_0']).astype(int);w=g.acc(a['WEIGHTS_0']).astype(float);r['w']=w/np.maximum(w.sum(1),1e-9)[:,None]
            out.append(r)
    return g,out
def full(w,j,m): # few weights a point to one column a bone
    W=np.zeros((len(w),21));[np.add.at(W,(np.arange(len(w)),m[j[:,k]]),w[:,k]) for k in range(4)];return W
def turnz(p,c,a): # about a line running front to back through c
    x,y=p[:,0]-c[0],p[:,1]-c[1];co,si=np.cos(a),np.sin(a);p[:,0]=c[0]+co*x-si*y;p[:,1]=c[1]+si*x+co*y
def claw(q): # fingers one by one, joint by joint, as fingers bend
    P=np.concatenate([m['p'] for m in q['parts']]);T=[];o=0
    for m in q['parts']:T.append(m['t']+o);o+=len(m['p'])
    T=np.concatenate(T);W=np.concatenate([m['W'] for m in q['parts']]);_,wi=np.unique(np.round(P,5),axis=0,return_inverse=True);wi=wi.ravel();told=[]
    for s,g in(('L',1.),('R',-1.)):
        hand=W[:,B[s+'hand']]>.5
        if hand.sum()<60:continue
        x=P[:,0]*g;wrist=q['J'][B[s+'hand']][0]*g;tip=x[hand].max();best=None
        if tip-wrist<.10:continue
        for k in np.linspace(tip-.045,tip-.115,29): # slide a cut towards the wrist while it still meets four separate fingers
            v=hand&(x>k);tt=wi[T[v[T].all(1)]]
            if len(tt)<20:continue
            up=np.arange(wi.max()+1)
            def f(a):
                while up[a]!=a:up[a]=up[up[a]];a=up[a]
                return a
            for a,b,c in tt:
                a=f(a);b=f(b);c=f(c);up[b]=a;up[c]=a
            r=np.array([f(a) for a in wi[v]]);ids,n=np.unique(r,return_counts=True);big=ids[n>14]
            if len(big)==4:best=(k,np.where(v)[0],r,big)
            elif best is not None:break
        if best is None:told.append(s+': fingers not found');continue
        k,vi,r,big=best;big=sorted(big,key=lambda b:-P[vi[r==b]][:,2].mean())
        for n,b in enumerate(big):
            v=vi[r==b];p=P[v];L=(p[:,0]*g).max()-k;y=np.median(p[p[:,0]*g<k+.012][:,1]);y2=np.median(p[p[:,0]*g>k+L*.7][:,1]);a=HOOK*(1+.22*np.sin(n*2.3+(0 if g>0 else 1.7)))*(1,1,1)
            for at_,ang in((.66,a[2]),(.36,a[1]),(.02,a[0])): # the end first, so that each joint carries what lies beyond it
                c=(g*(k+L*at_),y+(y2-y)*at_);w=np.clip((q['rest'][v][:,0]*g-(k+L*at_)+.005)/.010,0,1);w=w*w*(3-2*w);turnz(p,c,-g*ang*w)
            P[v]=p
        told.append('%s: four fingers of %.0f mm from %.3f'%(s,L*1000,k))
    o=0
    for m in q['parts']:m['p']=P[o:o+len(m['p'])];o+=len(m['p'])
    print(q['name'],told)
people=[]
# ---- The four that come with skeletons ------------------------------------------
g,M=meshes(SRC+'animated_zombie_characters_walking_dead_loop');nm=[n.get('name','') for n in g.n]
def bone_of(n):
    n=n.rsplit('_',1)[0];s='L' if n.startswith('Left') else 'R' if n.startswith('Right') else '';k=n.replace('Left','').replace('Right','')
    t={'Hips':'hips','Spine':'spine','Spine1':'chest','Spine2':'chest','Neck':'neck','Head':'head','HeadTop_End':'head'}
    if k in t:return t[k]
    for a,b in(('Shoulder','clav'),('ForeArm','fore'),('Arm','up'),('Hand','hand'),('UpLeg','thigh'),('Leg','calf'),('Foot','foot'),('Toe','toe')):
        if k.startswith(a):return s+b
    return 'hips'
for si,name in((0,None),(1,None),(2,None),(3,None)):
    P=[m for m in M if m['skin']==si]
    if not P:continue
    sk=g.g['skins'][si];J_=sk['joints'];ib=g.acc(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype(float);bind=np.array([np.linalg.inv(m)[:3,3] for m in ib]);mp=np.array([B[bone_of(nm[j])] for j in J_]);main=[k for k in range(len(J_)) if bone_of(nm[J_[k]]) in B]
    J=np.zeros((21,3));got=set()
    for k in range(len(J_)):
        b=mp[k];raw=nm[J_[k]].rsplit('_',1)[0]
        if raw in('Spine2','HeadTop_End','LeftToe_End','RightToe_End') or raw[-1].isdigit() and 'Hand' in raw or 'root' in raw:continue
        J[b]=bind[k];got.add(b)
    top=max(m['p'].max(0).max() for m in P);lo=np.min([m['p'].min(0) for m in P],0);hi=np.max([m['p'].max(0) for m in P],0)
    print('SKIN',si,[m['mat'] for m in P],'box',lo,hi,'joints',len(got),'\n',np.c_[np.arange(21),J][[0,2,4,6,7,8,13,14,15,16]])
    # these have bones in their fingers: hook them, then let the hand carry the fingers as they are
    raws=[nm[j].rsplit('_',1)[0] for j in J_];M4=[np.eye(4) for _ in J_]
    def about(c,a):
        R=np.eye(4);co,si=np.cos(a),np.sin(a);R[:2,:2]=[[co,-si],[si,co]];T0=np.eye(4);T0[:3,3]=-c;T1=np.eye(4);T1[:3,3]=c;return T1@R@T0
    for side,sg in(('Left',1.),('Right',-1.)):
        for fi,fn in enumerate(('Thumb','Index','Middle','Ring','Pinky')):
            M_=np.eye(4)
            for jn in(1,2,3,4):
                nme='%sHand%s%d'%(side,fn,jn)
                if nme not in raws:break
                k=raws.index(nme);a=0 if jn==4 else (HOOK[jn-1]*(1+.22*np.sin(fi*2.3+(0 if sg>0 else 1.7)))*(.30 if fn=='Thumb' else 1));M_=M_@about(bind[k],-sg*a);M4[k]=M_
    M4=np.array(M4)
    for m in P:
        h=np.c_[m['p'],np.ones(len(m['p']))];m['p']=np.einsum('vj,vjab,vb->va',m['w'],M4[m['j']],h)[:,:3]
    people.append(dict(name=P[0]['mat'],parts=[dict(p=m['p'],uv=m['uv'],t=m['t'],mat=m['mat'],W=full(m['w'],m['j'],mp),hair='hair' in m['mat']) for m in P],J=J,box=(lo,hi)))

TALL={'WhiteClown_material':1.80,'Prisoner_material':1.71,'body_M':1.80,'yaku_zombie_material':1.84}
for q in people:
    k=TALL[q['name']]/(q['box'][1][1]-q['box'][0][1]);lift=q['box'][0][1]
    for m in q['parts']:m['p']=(m['p']-[0,lift,0])*k
    q['J']=(q['J']-[0,lift,0])*k
# ---- The three bare ones: joints found from the shape, weights spread by heat ----
def rigged(name):
    g,M=meshes(SRC+name);parts=[dict(p=np.c_[m['p'][:,0],m['p'][:,2],-m['p'][:,1]]*.01,uv=m['uv'],t=m['t'],mat=m['mat'],hair=m['mat']=='Hair') for m in M];warm=[m for m in parts if m['mat'] in('Body','material','Bottom')];b=np.concatenate([m['p'] for m in warm]);lo=b[:,1].min()
    for m in parts:m['p']=m['p']-[0,lo,0]
    b=b-[0,lo,0];H=b[:,1].max();J=np.zeros((21,3))
    def ring(ax,at,w,sel):
        v=b[sel&(abs(b[:,ax]-at)<w)];return (v.min(0)+v.max(0))/2
    allv=np.ones(len(b),bool);L=b[:,0]>0;arm=b[:,1]>.72*H;tip=b[:,0].max();mid=abs(b[:,0])<.03
    crotch=.470*H # trousers and shadows hide the real one
    sh=.118*H;el=sh+(tip-sh)*.372;wr=sh+(tip-sh)*.735
    c=ring(1,.53*H,.02,allv);J[B['hips']]=[0,crotch+.052*H,c[2]];c=ring(1,.60*H,.02,abs(b[:,0])<.25);J[B['spine']]=[0,.595*H,c[2]-.012];c=ring(1,.70*H,.02,abs(b[:,0])<.2);J[B['chest']]=[0,.69*H,c[2]-.02]
    c=ring(1,.855*H,.012,abs(b[:,0])<.09);J[B['neck']]=[0,.838*H,c[2]-.012];J[B['head']]=[0,.888*H,c[2]+.004]
    for s_,q in(('L',1),('R',-1)):
        side=(b[:,0]*q>0)&arm
        for k,x in(('up',sh),('fore',el),('hand',wr)):r=ring(0,q*x,.012,side&(b[:,1]<.90*H));J[B[s_+k]]=[q*x,r[1] if k!='up' else r[1]+.005,r[2]]
        J[B[s_+'clav']]=[q*.022*H,J[B[s_+'up']][1]+.012,J[B[s_+'up']][2]+.01];leg=(b[:,0]*q>.012)&(b[:,1]<.6*H)&(abs(b[:,0])<.3)
        r=ring(1,.285*H,.012,leg);J[B[s_+'calf']]=[r[0],.285*H,r[2]-.004];r2=ring(1,.052*H,.010,leg);J[B[s_+'foot']]=[r2[0],.052*H,b[leg&(b[:,1]<.04*H),2].min()+.055];f=b[leg&(b[:,1]<.03*H)];J[B[s_+'toe']]=[np.median(f[f[:,2]>np.percentile(f[:,2],70),0]),.012,f[:,2].max()-.075];J[B[s_+'thigh']]=[q*max(.052*H,abs(r[0])*.92),J[0][1]-.012,J[0][2]]
    # with the arms straight out, where a point lies says which bones carry it
    ss=lambda a,b_,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b_-a),0,1))
    def weigh(p):
        W=np.zeros((len(p),21));x,y,z=p.T;ax=abs(x);shy=J[B['Lup']][1]
        arm=ss(sh-.060,sh+.040,ax)*ss(shy-.175,shy-.070,y)*(y<J[4][1]+.02);far=ax>sh+.09;arm=np.where(far&(y>shy-.25),1,arm);clav=.75*ss(.035,.14,ax)*ss(shy-.085,shy+.035,y)*(1-ss(J[4][1]-.03,J[4][1]+.02,y))*(1-arm)
        leg=(1-ss(crotch-.02,J[0][1]+.055,y-.35*np.maximum(ax-.05,0)))*ss(-.004,.012,ax)
        core=(1-arm-clav)*(1-leg);h=[J[k][1] for k in range(5)];up=[ss(h[1]-.05,h[1]+.05,y),ss(h[2]-.06,h[2]+.06,y),ss(h[3]-.02,h[3]+.035,y),ss(h[4]-.022,h[4]+.028,y)]
        W[:,0]=core*(1-up[0]);W[:,1]=core*(up[0]-up[1]*up[0]);W[:,2]=core*(up[1]*(1-up[2]));W[:,3]=core*(up[2]*(1-up[3]));W[:,4]=core*up[3]
        for s_,q in(('L',1),('R',-1)):
            o=(x*q>0).astype(float);e1=ss(el-.026,el+.026,ax);e2=ss(wr-.020,wr+.018,ax);W[:,B[s_+'clav']]+=o*clav;W[:,B[s_+'up']]+=o*arm*(1-e1);W[:,B[s_+'fore']]+=o*arm*(e1-e2*e1);W[:,B[s_+'hand']]+=o*arm*e2
            kn=J[B[s_+'calf']][1];an=J[B[s_+'foot']];k1=1-ss(kn-.038,kn+.038,y);k2=1-ss(an[1]-.030,an[1]+.040,y);k2=np.maximum(k2,ss(an[2]+.045,an[2]+.085,z)*(y<an[1]+.05));k3=ss(J[B[s_+'toe']][2]-.03,J[B[s_+'toe']][2]+.02,z)*k2;l=o*leg*(1-arm-clav);W[:,B[s_+'thigh']]+=l*(1-k1);W[:,B[s_+'calf']]+=l*(k1-k1*k2);W[:,B[s_+'foot']]+=l*(k1*k2-k3*k1);W[:,B[s_+'toe']]+=l*k3*k1
        W=np.maximum(W,0);return W/np.maximum(W.sum(1),1e-9)[:,None]
    for m in parts:
        if m['hair']:m['W']=np.zeros((len(m['p']),21));m['W'][:,B['head']]=1
        else:m['W']=weigh(m['p'])
    print(name,'H %.3f crotch %.3f'%(H,crotch),'joints',{k:J[B[k]].round(3).tolist() for k in('hips','neck','head','Lup','Lfore','Lhand','Lthigh','Lcalf','Lfoot','Ltoe')})
    return dict(name=name,parts=parts,J=J)
people=[rigged(k) for k in('zombie_male_1','zombie_female_1','zombie_type_female_2')]+people
for q in people:
    q['rest']=np.concatenate([m['p'] for m in q['parts']]).copy()
    if q['name'].startswith('zombie'):claw(q)
# ---- One picture for each person ---------------------------------------------------
A={'Body':(0,0,.5,1),'material':(.5,0,.25,.5),'Bottom':(.75,0,.25,.5),'Hair':(.5,.5,.25,.5),'Shoes':(.75,.5,.125,.25)};C={'body_M':(0,0,.5,1),'glass_hair_M':(.5,0,.25,.5),'glass_hair_M.001':(.75,0,.25,.5)}
def place(q,m):return A.get(m['mat']) if q['name'].startswith('zombie') else C.get(m['mat'],(0,0,1,1))
VT=np.dtype([('p','<f4',3),('n','i1',4),('t','i1',4),('uv','<f4',2),('b','u1',4),('w','u1',4)])
def tangents(pos,nor,uv,t):
    a,b,c=pos[t[:,0]],pos[t[:,1]],pos[t[:,2]];ua,ub,uc=uv[t[:,0]],uv[t[:,1]],uv[t[:,2]];e,f=b-a,c-a;d,h=ub-ua,uc-ua;r=d[:,0]*h[:,1]-h[:,0]*d[:,1];r=np.where(abs(r)<1e-12,1e-12,r)[:,None];T=(e*h[:,1:]-f*d[:,1:])/r;Bt=(f*d[:,:1]-e*h[:,:1])/r;st=np.zeros_like(pos);sb=np.zeros_like(pos)
    for k in range(3):np.add.at(st,t[:,k],T);np.add.at(sb,t[:,k],Bt)
    st-=nor*(st*nor).sum(1)[:,None];st/=np.maximum(np.linalg.norm(st,axis=1),1e-9)[:,None];return np.c_[st,np.where((np.cross(nor,st)*sb).sum(1)<0,-1.,1.)]
def lighter(q,share): # all of him as one mesh, thinned, seams kept closed
    bpy.ops.wm.read_factory_settings(use_empty=True);P=[];T=[];U=[];W=[];Hh=[];Dk=[];o=0
    for m in q['parts']:
        Dk.append(m['dark']);x,y,w,h=place(q,m);u=m['uv'].copy();u=np.where((u<0)|(u>1),u-np.floor(u),u);P.append(m['p']);T.append(m['t']+o);U.append(u*[w,h]+[x,y]);W.append(m['W']);Hh.append(np.full(len(m['t']),m['hair']));o+=len(m['p'])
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
if 'pictures' in sys.argv:
    from pics import pack,lin,slope
    D={'zombie_male_1':'zombie_male_1','zombie_female_1':'zombie_female_1','zombie_type_female_2':'zombie_type_female_2'}
    def load(d,name,what):
        for e in('.png','.jpeg'):
            f_=SRC+d+'/textures/%s_%s%s'%(name,what,e)
            if os.path.exists(f_):im=bpy.data.images.load(f_);im.colorspace_settings.name='Non-Color';im.alpha_mode='CHANNEL_PACKED';w,h=im.size;a=np.empty(w*h*4,np.float32);im.pixels.foreach_get(a);bpy.data.images.remove(im);return a.reshape(h,w,4)[::-1]
    def fit(a,w,h):
        while a.shape[1]>w:a=.25*(a[::2,::2]+a[1::2,::2]+a[::2,1::2]+a[1::2,1::2])
        while a.shape[1]<w:a=np.repeat(np.repeat(a,2,0),2,1)
        return a
    for k,q in enumerate(people):
        if os.environ.get('ONLY') and str(k) not in os.environ['ONLY']:continue
        split=place(q,q['parts'][0])!=(0,0,1,1) or len(q['parts'])>2;Wd,Hd=(4096,2048) if split else (2048,2048);c=np.zeros((Hd,Wd,4),np.float32);n=np.zeros((Hd,Wd,4),np.float32);n[...,:2]=.5;n[...,2]=.7;n[...,3]=1;done=set()
        for m in q['parts']:
            if m['mat'] in done:continue
            done.add(m['mat']);x,y,w,h=place(q,m);x0,y0,w0,h0=int(x*Wd),int(y*Hd),int(w*Wd),int(h*Hd);d=q['name'] if q['name'] in D else 'animated_zombie_characters_walking_dead_loop';a=fit(load(d,m['mat'],'baseColor'),w0,h0);nn=load(d,m['mat'],'normal');r=load(d,m['mat'],'metallicRoughness')
            t=a.copy()
            if not m['hair']:t[...,3]=1
            c[y0:y0+h0,x0:x0+w0]=t
            if nn is not None:n[y0:y0+h0,x0:x0+w0,:2]=fit(nn,w0,h0)[...,:2]
            wetb=np.clip((a[...,0]-1.45*np.maximum(a[...,1],a[...,2])-.04)*6,0,1) # fresh blood shines
            n[y0:y0+h0,x0:x0+w0,2]=(fit(r,w0,h0)[...,1] if r is not None else .74)*(1-.5*wetb)
        print(q['name'],Wd,Hd,'rough %.2f'%n[...,2].mean(),flush=True);pack(c,OUT+'/z%d_a.pic'%k,Wd,lin);pack(slope(n),OUT+'/z%d_n.pic'%k,Wd//2,slope)
    sys.exit()
for q in people: # skin under hair lies in its shade, so a gap in a fringe shows no bald patch
    H_=[m for m in q['parts'] if m['hair']]
    for m in q['parts']:m['dark']=np.zeros(len(m['p']))
    if not H_:continue
    vs=[];ts=[]
    for m in H_:ts+=[tuple(int(x)+len(vs) for x in f_) for f_ in m['t']];vs+=[Vector(v) for v in m['p']]
    tr=BVHTree.FromPolygons(vs,ts);c=Vector(q['J'][B['head']]+[0,.085,.02])
    for m in q['parts']:
        if m['hair']:continue
        tuck={}
        for i in np.where(m['p'][:,1]>q['J'][B['head']][1]-.02)[0]:
            v=Vector(m['p'][i]);d=(v-c).normalized();a=d.orthogonal().normalized();b_=d.cross(a);hit=0
            for r_ in range(16):t=r_*2.39996;q_=.75*((r_+.5)/16)**.5;hit+=tr.ray_cast(v+d*.0005,(d+a*(q_*np.cos(t))+b_*(q_*np.sin(t))).normalized(),.085)[0] is not None
            m['dark'][i]=min(1,1.7*hit/16)
            if v.y>q['J'][B['head']][1]+.055: # a brow that comes out through the fringe is tucked back behind it
                near=[h_ for h_ in(tr.ray_cast(v+e*.0002,e,.022) for e in(-d,(-d+a*.35).normalized(),(-d-a*.35).normalized(),(-d+b_*.35).normalized(),(-d-b_*.35).normalized())) if h_[0] is not None]
                if near:tuck[i]=max(h_[3] for h_ in near)+.005;m['dark'][i]=1
        up_=np.where(m['p'][:,1]>q['J'][B['head']][1]+.098)[0];d0=m['dark'].copy() # one lit point between dark ones makes a spot
        for i in up_:n_=up_[np.linalg.norm(m['p'][up_]-m['p'][i],axis=1)<.020];m['dark'][i]=max(m['dark'][i],np.percentile(d0[n_],70))
        for i,t in tuck.items():v=Vector(m['p'][i]);m['p'][i]=v-(v-c).normalized()*t
        if tuck:print(q['name'],m['mat'],'tucked',len(tuck))
f=open(OUT+'/horde.bin','wb');f.write(struct.pack('<4sIII',b'HRD1',len(people),len(LODS),21));body=[]
for q in people:
    f.write(struct.pack('<16s',q['name'].replace('zombie_','')[:15].encode())+q['J'].astype('<f4').tobytes());line=[]
    for s_ in LODS:v,t,nh=lighter(q,s_);f.write(struct.pack('<III',len(v),len(t)*3-nh*3,nh*3));body.append((v,t));line.append('%d tris (%d hair) %d points'%(len(t),nh,len(v)))
    print(q['name'],line,flush=True)
for v,t in body:f.write(v.tobytes());f.write(t.tobytes())
f.close();print('SIZE',os.path.getsize(OUT+'/horde.bin'))
if os.environ.get('DBG'):
    import pickle;pickle.dump([(q['name'],q['J'],body[i*len(LODS)],body[i*len(LODS)+1],body[i*len(LODS)+2],body[i*len(LODS)+3]) for i,q in enumerate(people)],open(os.environ['DBG'],'wb'))
