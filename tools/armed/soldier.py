"""Turns the downloaded soldier into assets/armed/soldier.bin and his pictures m0..m7 (.pic, ASTC).
  SRC=folder blender -b --disable-autoexec --python tools/armed/soldier.py [-- pictures]
SRC holds soldier/ (Soldier Full Tactical Gear by DanlyVostok, CC-BY), as unpacked. Run after convert.py: his hands learn
the way the weapon's own recorded hands are held, from kit.bin. Space: x left, y up, z ahead, metres, arms a little out."""
import bpy,os,sys,struct,subprocess,tempfile,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);from gltf import G,m2q,q2m
SRC=os.environ['SRC'];OUT=os.path.join(HERE,'../../assets/armed');np.set_printoptions(suppress=True,precision=3)
g=G(SRC+'/soldier');nm=[n.get('name','') for n in g.n];sk=g.g['skins'][0];J=sk['joints'];ib=g.acc(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype(float);bind=np.array([np.linalg.inv(m)[:3,3] for m in ib])
TALL=1.025e-4 # his own units to metres; the eyes end up where the walker's are
short=lambda s:s.replace('CC_Base_','').rsplit('_',1)[0]
names=[short(nm[j]) for j in J];real=[i for i in range(len(J)) if np.abs(bind[i]).max()>1e-3 or names[i]=='Hip'];at={names[i]:bind[i]*TALL for i in real}
ORDER=['Hip','Waist','Spine01','Spine02','NeckTwist01','NeckTwist02','Head']
for s in 'LR':ORDER+=[s+'_'+k for k in('Clavicle','UpperarmTwist01','UpperarmTwist02','ForearmTwist01','ForearmTwist02','Hand','Thumb1','Thumb2','Thumb3','Index1','Index2','Index3','Mid1','Mid2','Mid3','Ring1','Ring2','Ring3','Pinky1','Pinky2','Pinky3')]
for s in 'LR':ORDER+=[s+'_'+k for k in('ThighTwist01','ThighTwist02','CalfTwist01','CalfTwist02','Foot','ToeBase')]
ORDER+=['Pouch%d.00%d'%(k,j) for k in(1,2,3,4) for j in(1,2)]
slot={k:i for i,k in enumerate(ORDER)};print(len(ORDER),'bones',[k for k in ORDER if k not in at])
MAT={'Mark_Plate_1':0,'Mark_Kitel_1':1,'Mark_Pouches_1':2,'Mark_Pants_1':3,'Mark_Boots_2':4,'Mark_Gloves_1':5,'Mark_HeadMasked':6,'Mark_Eye':7,'Mark_SunGlusses_Glus':8}
def tangents(pos,nor,uv,ix):
    t=ix.reshape(-1,3);a,b,c=pos[t[:,0]],pos[t[:,1]],pos[t[:,2]];ua,ub,uc=uv[t[:,0]],uv[t[:,1]],uv[t[:,2]];e,f=b-a,c-a;d,h=ub-ua,uc-ua;r=d[:,0]*h[:,1]-h[:,0]*d[:,1];r=np.where(abs(r)<1e-12,1e-12,r)[:,None]
    T=(e*h[:,1:]-f*d[:,1:])/r;B=(f*d[:,:1]-e*h[:,:1])/r;st=np.zeros_like(pos);sb=np.zeros_like(pos)
    for k in range(3):np.add.at(st,t[:,k],T);np.add.at(sb,t[:,k],B)
    st-=nor*(st*nor).sum(1)[:,None];st/=np.maximum(np.linalg.norm(st,axis=1),1e-9)[:,None];s=np.where((np.cross(nor,st)*sb).sum(1)<0,-1.,1.);return np.c_[st,s]
ARM=[slot[s+'_'+k] for s in 'LR' for k in('UpperarmTwist01','UpperarmTwist02','ForearmTwist01','ForearmTwist02','Hand')]+[i for k,i in slot.items() if k[2:].rstrip('123') in('Thumb','Index','Mid','Ring','Pinky')]
parts=[];tips={}
for i,n in enumerate(g.n):
    if 'mesh' not in n or 'skin' not in n:continue
    for p in g.g['meshes'][n['mesh']]['primitives']:
        a=p['attributes'];mat=g.g['materials'][p['material']]['name'];pos=g.acc(a['POSITION']).astype(float)*TALL;lo,hi=pos.min(0),pos.max(0)
        if mat=='Mark_Helmet1':print('left out',mat,len(pos),lo,hi);continue # the helmet, and the two badges that share its picture
        nor=g.acc(a['NORMAL']).astype(float);nor/=np.maximum(np.linalg.norm(nor,axis=1),1e-9)[:,None];uv=g.acc(a['TEXCOORD_0']).astype(float) if 'TEXCOORD_0' in a else np.zeros((len(pos),2));ix=g.acc(p['indices']).ravel().astype(np.int64)
        jo=g.acc(a['JOINTS_0']).astype(int);we=g.acc(a['WEIGHTS_0']).astype(float);we/=np.maximum(we.sum(1),1e-9)[:,None];b=np.vectorize(lambda v:slot.get(names[v],-1))(jo);assert not((b<0)&(we>.001)).any(),mat;b[b<0]=0
        tan=tangents(pos,nor,uv,ix);arm=(np.isin(b,ARM)*we).sum(1);tri=ix.reshape(-1,3);isarm=arm[tri].min(1)>.5
        if mat=='Mark_Gloves_1':
            for k,q in slot.items():
                if k.endswith('3') and k[2:-1] in('Thumb','Index','Mid','Ring','Pinky'):
                    w=(np.where(b==q,we,0)).sum(1)>.6;v=pos[w];d=np.linalg.norm(v-at[k],axis=1);tips[k]=v[d>np.percentile(d,80)].mean(0)
        head=mat in('Mark_HeadMasked','Mark_Eye','Mark_SunGlusses_Glus') or (mat=='Mark_Pouches_1' and lo[1]>1.36)
        for grp,sel in((0,None),(1,~isarm),(2,isarm)) if not head else ((0,np.ones(len(tri),bool)),):
            if sel is None or not sel.any():continue
            t=tri[sel].ravel();u,inv=np.unique(t,return_inverse=True);parts.append((mat,MAT[mat],grp,pos[u],nor[u],tan[u],uv[u],b[u],we[u],inv));print('%-20s group %d verts %5d tris %5d'%(mat,grp,len(u),len(t)//3),pos[u].min(0),pos[u].max(0))
# one drawing for each picture and group
merged=[]
for m in range(9):
    for k in range(3):
        P=[p for p in parts if p[1]==m and p[2]==k]
        if not P:continue
        o=np.cumsum([0]+[len(p[3]) for p in P]);merged.append((m,k)+tuple(np.concatenate([p[c] for p in P]) for c in range(3,9))+(np.concatenate([p[9]+o[i] for i,p in enumerate(P)]),))
# ---- His hands on the weapon ---------------------------------------------------
f=open(OUT+'/kit.bin','rb');_,n1,n2=struct.unpack('<4sII',f.read(12));KP=[struct.unpack('<16sIII',f.read(28)) for _ in range(n1)];KR=[struct.unpack('<16sII',f.read(24)) for _ in range(n2)]
VT=np.dtype([('p','<f4',3),('n','i1',4),('t','i1',4),('uv','<f4',2),('b','u1',4),('w','u1',4)]);arms=None
for p in KP:
    v=np.frombuffer(f.read(p[2]*36),VT);f.read(p[3]*4)
    if p[0].startswith(b'rifle.arms'):arms=v
kn=[f.read(16).strip(b'\0').decode() for _ in range(KR[0][1])];inv=np.frombuffer(f.read(KR[0][1]*48),'<f4').reshape(-1,3,4);fr=np.frombuffer(f.read(KR[0][1]*KR[0][2]*28),'<f4').reshape(KR[0][2],-1,7).astype(float);first=kn.index('L_arm')
unit=lambda v:v/np.linalg.norm(v)
def frame(d,ax):z=unit(d);x=unit(ax-z*np.dot(ax,z));return np.stack([x,np.cross(z,x),z],1)
KF=['thumb','point','middle','ring','pink'];SF=['Thumb','Index','Mid','Ring','Pinky'];hand=[];ref=180
for s in 'LR':
    K={k:fr[ref,kn.index(s+'_'+k)] for k in ['wrist']+[a+str(b) for a in KF for b in(1,2,3)]};kp={k:v[:3] for k,v in K.items()};kq={k:q2m(v[3:]) for k,v in K.items()}
    for a in KF: # the finger's end, from the glove that hangs on its last bone
        i=kn.index(s+'_'+a+'3');w=(np.where(arms['b']==i,arms['w'],0)).sum(1)>160;v=arms['p'][w].astype(float);M=inv[kn.index(s+'_'+a+'3')];l=(M[:,:3]@v.T).T+M[:,3];d=np.linalg.norm(l,axis=1);kp[a+'4']=kp[a+'3']+kq[a+'3']@l[d>np.percentile(d,80)].mean(0)
    sp={a+str(b):at[s+'_'+SF[i]+str(b)] for i,a in enumerate(KF) for b in(1,2,3)};sp['wrist']=at[s+'_Hand']
    for i,a in enumerate(KF):sp[a+'4']=tips[s+'_'+SF[i]+'3']
    def axes(p):
        side=p['point1']-p['pink1'];mid=(p['point1']+p['middle1']+p['ring1']+p['pink1'])/4;H=frame(mid-p['wrist'],side);o={'wrist':H};
        for a in KF:
            ax=side if a!='thumb' else np.cross(p['thumb2']-p['thumb1'],np.cross(mid-p['wrist'],side)*(1 if s=='L' else -1)) # the thumb folds across the palm
            for b in(1,2,3):o[a+str(b)]=frame(p[a+str(b+1)]-p[a+str(b)],ax)
        return o,mid
    ko,km=axes(kp);so,sm=axes(sp);C=[]
    for k in ['wrist']+[a+str(b) for a in KF for b in(1,2,3)]:C.append((kn.index(s+'_'+k)-first,m2q(kq[k].T@ko[k]@so[k].T)))
    # knuckles meet knuckles: their middle, seen from the recorded wrist
    hand.append((C,kq['wrist'].T@(km-kp['wrist']),sm-sp['wrist']));print(s,'palm: recorded %.3f his %.3f'%(np.linalg.norm(km-kp['wrist']),np.linalg.norm(sm-sp['wrist'])),'finger lengths',[(round(np.linalg.norm(kp[a+'4']-kp[a+'1']),3),round(np.linalg.norm(sp[a+'4']-sp[a+'1']),3)) for a in KF])
with open(OUT+'/soldier.bin','wb') as f:
    f.write(struct.pack('<4sII',b'SOL1',len(merged),len(ORDER)))
    for m in merged:f.write(struct.pack('<IIII',m[0],m[1],len(m[2]),len(m[8])))
    for k in ORDER:f.write(struct.pack('<16s3f',k.encode()[:15],*at[k]))
    for C,a,b in hand:
        f.write(struct.pack('<6f',*a,*b))
        for k,q in C:f.write(struct.pack('<I4f',k,*q))
    for m,k,p,no,ta,uv,b,w,ix in merged:
        v=np.zeros(len(p),VT);q=lambda a:np.clip(np.round(a*127),-127,127).astype(np.int8);v['p']=p;v['n'][:,:3]=q(no);v['n'][:,3]=127;v['t']=q(ta);v['uv']=uv;v['b']=b;W=np.round(w*255);W[np.arange(len(W)),W.argmax(1)]+=255-W.sum(1);v['w']=W;f.write(v.tobytes());f.write(ix.astype('<u4').tobytes())
print('SIZE',os.path.getsize(OUT+'/soldier.bin'),'verts',sum(len(m[2]) for m in merged),'tris',sum(len(m[8]) for m in merged)//3,'top %.3f'%max(m[2][:,1].max() for m in merged))
if 'pictures' not in sys.argv:sys.exit()
# ---- Pictures: colour with metal, and slope with roughness and shelter -----------
T=SRC+'/soldier/textures/'
def load(name,size):
    for e in('.png','.jpeg'):
        if os.path.exists(T+name+e):break
    else:return None
    im=bpy.data.images.load(T+name+e);im.colorspace_settings.name='Non-Color';im.alpha_mode='CHANNEL_PACKED';n=im.size[0];a=np.empty(n*n*4,np.float32);im.pixels.foreach_get(a);bpy.data.images.remove(im);a=a.reshape(n,n,4)[::-1]
    return a
def shrink(a):return .25*(a[::2,::2]+a[1::2,::2]+a[::2,1::2]+a[1::2,1::2])
def pack(a,out,sized,how):
    lv=[]
    while a.shape[0]>sized:a=how(a)
    while True:
        lv.append(a)
        if a.shape[0]<=4:break
        a=how(a)
    d=tempfile.mkdtemp();res=b''
    for i,l in enumerate(lv):
        n=l.shape[0];p='%s/%d'%(d,i);px=np.clip(l*255+.5,0,255).astype(np.uint8);h=struct.pack('>IIIIIII',0,0,0,0,0,0,0)
        # an uncompressed DDS keeps every channel exactly as it is
        hd=struct.pack('<4sIIIIIII44xIIIIIIIIIIIII',b'DDS ',124,0x100f,n,n,n*4,0,0,32,0x41,0,32,0xff,0xff00,0xff0000,0xff000000,0x1000,0,0,0,0)
        open(p+'.dds','wb').write(hd+px.tobytes())
        r=subprocess.run(['xcrun','TextureConverter','--compression_format=ASTC4x4','--compression_quality=Production','--max_mipmaps=1','--channel_weighting=Linear','--output='+p+'.ktx',p+'.dds'],capture_output=True,text=True)
        if not os.path.exists(p+'.ktx'):raise SystemExit(r.stdout+r.stderr)
        k=open(p+'.ktx','rb').read();kv,=struct.unpack('<I',k[60:64]);z,=struct.unpack('<I',k[64+kv:68+kv]);assert z==max(1,n//4)**2*16,(z,n);res+=k[68+kv:68+kv+z]
    open(out,'wb').write(struct.pack('<4sIII',b'PIC1',lv[0].shape[0],lv[0].shape[0],len(lv))+res)
def lin(a): # average light, not numbers
    b=a.copy();b[...,:3]=a[...,:3]**2.2;b=shrink(b);b[...,:3]=np.maximum(b[...,:3],0)**(1/2.2);return b
def slope(a):
    v=a.copy();v[...,:2]=a[...,:2]*2-1;z=np.sqrt(np.maximum(1-(v[...,:2]**2).sum(-1),0));s=shrink(np.dstack([v,z]));l=np.sqrt(s[...,0]**2+s[...,1]**2+s[...,4]**2);r=np.sqrt(np.clip(s[...,2]**2+(1-np.minimum(l,1))*.5,0,1)) # what the slopes lose, roughness gains
    o=s[...,:4].copy();o[...,0]=s[...,0]/np.maximum(l,.01)*.5+.5;o[...,1]=s[...,1]/np.maximum(l,.01)*.5+.5;o[...,2]=r;return o
for name,k,size in(('Plate_1',0,2048),('Kitel_1',1,2048),('Pouches_1',2,2048),('Pants_1',3,2048),('Boots_2',4,1024),('Gloves_1',5,2048),('HeadMasked',6,1024),('Eye',7,512)):
    if os.environ.get('ONLY') and str(k) not in os.environ['ONLY']:continue
    c=load('Mark_%s_baseColor'%name,size).copy();n=load('Mark_%s_normal'%name,size);r=load('Mark_%s_metallicRoughness'%name,size)
    if r is not None and r.shape[0]<c.shape[0]:r=np.repeat(np.repeat(r,c.shape[0]//r.shape[0],0),c.shape[0]//r.shape[0],1)
    c[...,3]=0 if r is None else r[...,2];s=np.zeros_like(c);s[...,:2]=.5 if n is None else n[...,:2];s[...,2]=(.25 if name=='Eye' else .86) if r is None else r[...,1];s[...,3]=1 if r is None else r[...,0]
    print(name,'colour',c.reshape(-1,4).mean(0),'slope',s.reshape(-1,4).mean(0),flush=True);pack(c,OUT+'/m%d_a.pic'%k,size,lin);pack(s,OUT+'/m%d_n.pic'%k,size,slope)
