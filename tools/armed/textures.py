"""Packs the models' pictures: sN_a.jpg colour, sN_n.jpg normal (OpenGL way up), sN_m.jpg roughness, metal, spare."""
import bpy,os,numpy as np
SRC=os.environ['SRC'];OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../assets/armed');sw=SRC+'/swat/textures/'
def load(f,size):
    im=bpy.data.images.load(f);im.colorspace_settings.name='Non-Color';w=im.size[0]
    if im.size[0]!=size or im.size[1]!=size:im.scale(size,size)
    a=np.empty(size*size*4,np.float32);im.pixels.foreach_get(a);bpy.data.images.remove(im);return a.reshape(size,size,4),w
def save(a,name,q):
    n=a.shape[0];im=bpy.data.images.new(name,n,n,alpha=False);im.colorspace_settings.name='Non-Color';b=np.ones((n,n,4),np.float32);b[...,:3]=a[...,:3];im.pixels.foreach_set(b.ravel());im.file_format='JPEG';sc=bpy.context.scene;sc.render.image_settings.quality=q;im.filepath_raw=OUT+'/'+name;im.save(quality=q);bpy.data.images.remove(im)
sets=[('swat_g3',2048),('swat_g5',2048),('swat_g4',1024),('swat_g2',1024),('swat_lambert1.003',1024)]
for k,(n,z) in enumerate(sets):
    c,w=load(sw+n+'_BaseColor.jpeg',z);save(c,'s%d_a.jpg'%k,92);nm,_=load(sw+n+'_Normal.jpeg',z);print('SET',n,'source',w,'mean normal',nm.reshape(-1,4).mean(0)[:3]);save(nm,'s%d_n.jpg'%k,95);r,_=load(sw+n+'_Roughness.jpeg',z);m,_=load(sw+n+'_Metallic.jpeg',z);r[...,1]=m[...,0];r[...,2]=0;save(r,'s%d_m.jpg'%k,92)
for k,(d,b,z) in {5:('pistol','Mat_0',2048),6:('carbine','arms',2048),8:('ak',None,2048),9:('shotgun',None,2048),10:('smg',None,2048)}.items():
    if b is None:
        import glob
        f=[x for x in glob.glob(SRC+'/%s/textures/*_baseColor.*'%d) if not os.path.basename(x).startswith(('arms','material'))]
        if not f:continue
        b=os.path.basename(f[0]).split('_baseColor')[0]
    p=SRC+'/%s/textures/%s_'%(d,b);c,w=load(p+'baseColor.png',z);print('SET',b,'source',w);save(c,'s%d_a.jpg'%k,92);nm,_=load(p+'normal.png',z);save(nm,'s%d_n.jpg'%k,95);r,_=load(p+'metallicRoughness.png',z);q=r.copy();q[...,0]=r[...,1];q[...,1]=r[...,2];q[...,2]=0;save(q,'s%d_m.jpg'%k,92)
