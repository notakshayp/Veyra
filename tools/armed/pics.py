"""Packs pictures for the game: .pic files hold ASTC 4x4 blocks with every smaller size."""
import os,struct,subprocess,tempfile,numpy as np
def shrink(a):return .25*(a[::2,::2]+a[1::2,::2]+a[::2,1::2]+a[1::2,1::2])
def pack(a,out,sized,how):
    lv=[]
    while max(a.shape[:2])>sized:a=how(a)
    while True:
        lv.append(a)
        if min(a.shape[:2])<=4:break
        a=how(a)
    d=tempfile.mkdtemp();res=b''
    for i,l in enumerate(lv):
        n,m=l.shape[:2];p='%s/%d'%(d,i);px=np.clip(l*255+.5,0,255).astype(np.uint8);h=struct.pack('>IIIIIII',0,0,0,0,0,0,0)
        # an uncompressed DDS keeps every channel exactly as it is
        hd=struct.pack('<4sIIIIIII44xIIIIIIIIIIIII',b'DDS ',124,0x100f,n,m,m*4,0,0,32,0x41,0,32,0xff,0xff00,0xff0000,0xff000000,0x1000,0,0,0,0)
        open(p+'.dds','wb').write(hd+px.tobytes())
        r=subprocess.run(['xcrun','TextureConverter','--compression_format=ASTC4x4','--compression_quality=Production','--max_mipmaps=1','--channel_weighting=Linear','--alpha_mode=Preserve','--output='+p+'.ktx',p+'.dds'],capture_output=True,text=True)
        if not os.path.exists(p+'.ktx'):raise SystemExit(r.stdout+r.stderr)
        k=open(p+'.ktx','rb').read();kv,=struct.unpack('<I',k[60:64]);z,=struct.unpack('<I',k[64+kv:68+kv]);assert z==max(1,n//4)*max(1,m//4)*16,(z,n,m);res+=k[68+kv:68+kv+z]
    open(out,'wb').write(struct.pack('<4sIII',b'PIC1',lv[0].shape[1],lv[0].shape[0],len(lv))+res)
def lin(a): # average light, not numbers
    b=a.copy();b[...,:3]=a[...,:3]**2.2;b=shrink(b);b[...,:3]=np.maximum(b[...,:3],0)**(1/2.2);return b
def slope(a):
    v=a.copy();v[...,:2]=a[...,:2]*2-1;z=np.sqrt(np.maximum(1-(v[...,:2]**2).sum(-1),0));s=shrink(np.dstack([v,z]));l=np.sqrt(s[...,0]**2+s[...,1]**2+s[...,4]**2);r=np.sqrt(np.clip(s[...,2]**2+(1-np.minimum(l,1))*.5,0,1)) # what the slopes lose, roughness gains
    o=s[...,:4].copy();o[...,0]=s[...,0]/np.maximum(l,.01)*.5+.5;o[...,1]=s[...,1]/np.maximum(l,.01)*.5+.5;o[...,2]=r;return o
