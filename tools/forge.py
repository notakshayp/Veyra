"""Author and export The Pale Shore's original salvage projector.
blender -b --factory-startup --python-exit-code 1 -P tools/forge.py -- draft
Use 'finish' instead of 'draft' for final renders. Units in the drafting
functions are mm. Blender and the game both receive metre coordinates.
"""
from pathlib import Path
import math, struct, sys, os
import bpy, bmesh
from mathutils import Vector, Matrix, Quaternion
from math import pi, sin, cos, tau
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'build'/'look'
OUT.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
draft='finish' not in sys.argv
def V(v):return Vector(v)*.001
def link(name,data):
    ob=bpy.data.objects.new(name,data)
    scene.collection.objects.link(ob)
    return ob
# Paint, cast alloys, heat-blue oxide, cured rubber and dial enamel.
palette=[
 ('Parkerized steel',0x313435,.76,.45),('Tarnished bronze',0x865c2d,.84,.39),
 ('Cold steel',0x656866,.89,.34),('Carbon',0x1a1c1c,.04,.79),
 ('Field enamel',0x464933,.32,.54),('Ochre',0xaa5a21,.26,.53),
 ('Porcelain',0xdfd1a8,.13,.50),('Iron oxide',0x963622,.36,.48),
 ('Heat scale',0x393138,.74,.58),('Oiled leather',0x38251b,.07,.66),
 ('Glass',0x16232b,.53,.19),('Shadow',0x0c0d0e,.05,.79)]
materials=[]
def linear(col):
    return tuple(((col>>i&255)/255)**2.2 for i in (16,8,0))+(1.,)
for i,(name,col,metal,rough) in enumerate(palette):
    m=bpy.data.materials.new(name);m.diffuse_color=linear(col);m.metallic=metal;m.roughness=rough
    m.use_nodes=True;nodes=m.node_tree.nodes;wire=m.node_tree.links.new
    bs=nodes.get('Principled BSDF');bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=rough
    p=nodes.new('ShaderNodeTexCoord')
    def noise(f,d):
        n=nodes.new('ShaderNodeTexNoise');wire(p.outputs['Object'],n.inputs['Vector'])
        n.inputs['Scale'].default_value=f;n.inputs['Detail'].default_value=d;n.inputs['Roughness'].default_value=.68
        return n.outputs['Fac']
    grain=noise(490,3);patina=noise(62,5)
    t=nodes.new('ShaderNodeValToRGB');r=t.color_ramp
    r.elements[0].position=.36;r.elements[0].color=tuple(a*.37 for a in linear(col)[:3])+(1.,)
    r.elements[1].position=.565;r.elements[1].color=linear(col)
    if i in (0,1,2,4,5,7,8):
        r.elements.new(.619).color=linear(0x34281f)
        r.elements.new(.673).color=linear(0x938371)
    wire(patina,t.inputs[0]);wire(t.outputs['Color'],bs.inputs['Base Color'])
    t=nodes.new('ShaderNodeMapRange');t.inputs['To Min'].default_value=rough-.17;t.inputs['To Max'].default_value=rough+.19
    wire(noise(148,3),t.inputs['Value']);wire(t.outputs[0],bs.inputs['Roughness'])
    b=nodes.new('ShaderNodeBump');b.inputs['Strength'].default_value=.54 if i!=3 else .75
    b.inputs['Distance'].default_value=.00026;wire(grain,b.inputs['Height']);wire(b.outputs[0],bs.inputs['Normal'])
    materials.append(m)
objects=[]
def model(name,pts,faces,mat,edge=0,bone=0,smooth=False):
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata([V(p) for p in pts],[],faces)
    bm=bmesh.new();bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh);bm.free();mesh.update()
    ob=link(name,mesh);mesh.materials.append(materials[mat])
    ob['bone']=bone;ob['finish']=mat
    for poly in mesh.polygons:poly.use_smooth=smooth or bool(edge)
    if edge:
        mod=ob.modifiers.new('Rolled edges','BEVEL')
        mod.width=edge*.001;mod.segments=2 if edge<1.15 else 3
        mod.limit_method='ANGLE';mod.angle_limit=.55;mod.harden_normals=True
        mod=ob.modifiers.new('Panel normals','WEIGHTED_NORMAL')
        mod.keep_sharp=True;mod.weight=55
    objects.append(ob)
    return ob
def slab(name,outline,depth,mat,edge=1,y=0,bone=0):
    v=[(x,y+i*depth/2,z) for i in (-1,1) for x,z in outline];l=len(outline)
    f=[list(range(l)),list(range(l,l*2))]+[(j,(j+1)%l,(j+1)%l+l,j+l) for j in range(l)]
    return model(name,v,f,mat,edge,bone)
def box(name,p,d,mat,edge=1,bone=0):
    x,y,z=p;a,b,c=Vector(d)*.5
    return slab(name,[(x-a,z-c),(x+a,z-c),(x+a,z+c),(x-a,z+c)],b*2,mat,edge,y,bone)
def revolve(name,p,axis,profile,mat,n=32,edge=0,bone=0,loop=False):
    axis=Vector(axis).normalized();a=axis.orthogonal().normalized();b=axis.cross(a)
    v=[];f=[]
    for t,r in profile:
        for j in range(n):
            u=tau*j/n;v.append(Vector(p)+t*axis+r*(cos(u)*a+sin(u)*b))
    L=len(profile)
    for k in range(L if loop else L-1):
        for j in range(n):
            lo=k*n;hi=(k+1)%L*n;i=(j+1)%n
            f.append((lo+j,lo+i,hi+i,hi+j))
    if not loop:f.extend((list(range(n)),list(range((L-1)*n,L*n))))
    ob=model(name,v,f,mat,edge,bone,n>=14)
    if n>=14:ob.data.set_sharp_from_angle(angle=.69)
    return ob
def pipe(name,a,b,r,mat,edge=.45,n=20,bone=0):
    d=Vector(b)-Vector(a)
    return revolve(name,a,d,[(0,r),(d.length,r)],mat,n,edge,bone)
def ring(name,x,t,r,m,edge=.65,y=0,z=84,n=32):
    return pipe(name,(x-t/2,y,z),(x+t/2,y,z),r,m,edge,n)
def hose(name,points,r,m,n=10):
    pts=[Vector(p) for p in points];v=[];f=[];ref=Vector((0,1,0))
    for k,p in enumerate(pts):
        ax=(pts[min(k+1,len(pts)-1)]-pts[max(0,k-1)]).normalized()
        if abs(ax.dot(ref))>.999:ref=ax.orthogonal()
        a=ax.cross(ref).normalized();ref=a.cross(ax)
        for j in range(n):
            t=tau*j/n;v.append(p+r*(cos(t)*a+sin(t)*ref))
            if k:
                l=k*n;u=l+j;w=l+(j+1)%n;f.append((u,w,w-n,u-n))
    f.extend((list(range(n)),list(range(len(v)-n,len(v)))))
    return model(name,v,f,m,0,0,True)
def curve(name,ctrl,r,m,n=24):
    a,b,c,d=map(Vector,ctrl)
    return hose(name,[a*(1-t)**3+3*t*(1-t)**2*b+3*t*t*(1-t)*c+t**3*d for t in (i/n for i in range(n+1))],r,m)
def bolt(x,y,z,r=5):
    s=1 if y>0 else -1
    pipe('Hex head',(x,y-s,z),(x,y+s*2.2,z),r,2,.32,6)
    pipe('Socket',(x,y+s*2,z),(x,y+s*2.4,z),r*.52,11,.06,6)
def label(text,at,size,mat,side=1,bone=0):
    font=bpy.data.curves.new('Stencil','FONT');font.body=text;font.align_x='CENTER';font.align_y='CENTER'
    font.size=size*.001;font.extrude=.00011;font.resolution_u=2;font.space_character=1.17
    fontpath='/System/Library/Fonts/Supplemental/Arial Bold.ttf'
    if Path(fontpath).exists():font.font=bpy.data.fonts.load(fontpath)
    ob=link('Stencil '+text,font);ob.location=V(at);ob.rotation_euler=(pi/2,0,pi if side>0 else 0)
    bpy.context.view_layer.update()
    m=bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    m.transform(ob.matrix_world);bpy.data.objects.remove(ob,do_unlink=True)
    ob=link('Stencil '+text,m);ob['finish']=mat;ob['bone']=bone;m.materials.append(materials[mat]);objects.append(ob)
# A tank built into a curved shoulder cradle. No rifle geometry.
slab('Heel',[(-263,-10),(-266,84),(-254,108),(-228,108),(-211,17),(-229,-14)],56,3,5)
for i in range(7):box('Butt tread',(-264,0,1+i*12),(6,54,5),0,1.2)
slab('Saddle',[(-248,84),(-222,114),(-193,100),(-44,78),(-15,53),(-25,26),(-184,27),(-211,0),(-244,0)],49,0,5)
revolve('Accumulator',(0,0,78),(1,0,0),[(-237,24),(-233,34),(-225,41),(-212,45),(-197,46),(-79,46),(-68,45),(-56,40),(-47,32),(-42,23)],4,44)
for x in (-208,-86):
    ring('Collar',x,18,48,0,1,0,78)
    for j in (-1,1):
        ring('Rolled lip',x+7*j,2,48.8,2,.36,0,78)
        box('Clamp foot',(x,32*j,34),(21,15,26),0,2);bolt(x,39*j,34)
for j in range(2):ring('Identification',-180+j*7,4,46.45,5,.24,0,78)
box('Shoulder pad',(-145,0,120),(99,49,14),9,5)
for s in (-1,1):
    box('Serial plate',(-136,46*s,78),(62,2,20),0,.6)
    label('S  //  046',(-136,47.12*s,78),9.8,6,s)
    for x in [-163,-109]:bolt(x,47*s,78,2.65)
# Cast spine, inspection panels, control housing and swept trigger guard
slab('Chassis',[(-68,51),(-58,101),(-26,119),(133,119),(202,104),(219,85),(201,53),(158,36),(90,34),(71,44),(-13,32)],75,0,4)
slab('Cover',[(-52,91),(-32,122),(-22,130),(139,130),(176,114),(189,92)],79,4,3.8)
for s in (-1,1):
    slab('Inspection plate',[(-34,70),(-17,98),(136,98),(167,83),(159,61),(2,58)],5,4,1.5,39*s)
    for x,z in [(-17,78),(16,69),(130,87),(150,74),(14,112),(135,111)]:bolt(x,(41 if z<99 else 39)*s,z,4)
    box('Stamp',(69,42*s,78),(94,1.8,24),3,.55)
    label('V E Y R A   /   0 6',(69,43.05*s,78),9,6,s)
    for i in range(5):box('Louver',(25+18*i,39.2*s,114),(11,2,5),11,.6)
    for x in [0,119,155]:box('Lock',(x,33*s,115),(7,16,26),2,.8)
slab('Pistol grip',[(-40,-60),(-31,-11),(-14,37),(8,56),(48,47),(20,6),(2,-50),(-7,-61)],33,3,4)
for i in range(8):
    z=-47+9*i;box('Grip ridges',(-13+z*.32,0,z),(37,35,3),0,.75)
slab('Trigger bow',[(5,-3),(58,-3),(75,17),(73,46),(68,46),(68,20),(56,3),(9,3)],15,0,1.65)
slab('Lever',[(39,49),(51,48),(44,23),(46,14),(39,17),(35,25)],10,2,1,0,4)
# Short detachable fuel cell in a bell socket
pipe('Socket',(121,0,22),(121,0,53),43,0,1.5,32)
pipe('Socket edge',(121,0,21),(121,0,29),45,2,.9,32)
revolve('Fuel cartridge',(121,0,0),(0,0,1),[(-129,23),(-126,30),(-121,35),(-113,38),(-104,38),(-4,38),(6,36),(14,29),(27,27)],5,36,0,1)
for z,r,h,m in [(-119,38,8,0),(-102,39,4,2),(-96,39,4,0),(-11,39,9,0),(14,33,8,1)]:
    pipe('Cell band',(121,0,z-h/2),(121,0,z+h/2),r,m,.7,32,1)
for s in (-1,1):
    box('Danger plate',(121,37.5*s,-52),(37,3,56),0,1,1)
    label('06',(121,39.15*s,-45),23,6,s,1)
    for j in range(4):box('Warning',(111+j*6.5,39.16*s,-65),(3,.5,7),5,.12,1)
# Palm saddle, insulated ribs, taper into the forward jacket
ring('Front boss',207,29,37,0,2)
ring('Gland',218,12,34,1,1.1)
box('Insulated forend',(292,0,87),(152,50,52),3,9)
for x in range(228,361,12):box('Grip',(x,0,87),(6,53,54),0,2.35)
ring('Front nut',369,20,35,0,1.5,n=12)
ring('Lock ring',380,8,34,2)
ring('Core',493,236,22,8,1)
# Vented outer shell. Build around the slots rather than painting black stripes.
for i in range(9):
    a=i*tau/9
    for x0,x1 in [(389,458),(473,542)]:
        t=Matrix.Translation(V((0,0,84))) @ Matrix.Rotation(a,4,'X')
        o=box('Heat shield',(0.5*(x0+x1),0,40),(x1-x0+5,17,4),4,1.75)
        o.data.transform(t)
    for x in [390,466,545]:
        ringRadius=43.8
        if x==390:
            o=pipe('Sleeve rivets',(x,0,41),(x,0,45),3.9,2,.4,8)
            o.data.transform(Matrix.Translation(V((0,0,84))) @ Matrix.Rotation(a,4,'X'))
for x in [391,466,545]:ring('Hoop',x,17,43,4,1.7)
for j in range(6):ring('Hot ribs',403+23*j,4,26.5,2,.65)
for x,r,t,m in [(556,37,9,0),(564,40,7,1),(572,35,11,8)]:
    ring('Lip',x,t,r,m,.8)
revolve('Bell',(0,0,84),(1,0,0),[(570,34),(594,45),(606,48),(666,38),(671,35),(671,29),(659,26),(618,29),(581,23)],8,48,1,0,True)
for x,r in [(605,49),(613,48),(664,40)]:
    revolve('Rolled edge',(x,0,84),(1,0,0),[(-2,r-3),(-2,r+.5),(2,r+.5),(2,r-3)],0,48,.5,0,True)
revolve('Inset',(0,0,84),(1,0,0),[(609,25),(620,24),(651,17),(651,11),(635,9),(607,10)],2,32,.7,0,True)
ring('Recess',619,5,17,11)
for i in range(8):
    a=tau*i/8
    pipe('Rim stud',(618,42*cos(a),84+42*sin(a)),(618,48*cos(a),84+48*sin(a)),3.4,2,.3,6)
# Pilot rail
ring('Lower rail',523,272,6,1,.48,0,37,16)
ring('Rear boot',390,18,10,0,.62,0,37,12)
for x in (399,539,625):
    box('Bracket',(x,0,41),(11,19,24),0,1.1)
    ring('Fitting',x,13,11,0,.8,0,35,8)
ring('Pilot guard',657,61,10,8,1,0,37,20)
ring('Pilot end',682,12,8,1,.8,0,37,16)
ring('Pilot recess',689,3,5,11,.2,0,37,12)
# Flexible braided return between two bolted bosses
for x,z in [(-191,60),(174,79)]:
    pipe('Outlet',(x,26,z),(x,63,z),14,0,1,22)
    pipe('Hose union',(x,56,z),(x,74,z),16,1,.9,6)
    pipe('Ferrule',(x,74,z),(x,87,z),12,2,.8,20)
def return_line():
    pts=[]
    for a,b,c,d in [[(-191,84,60),(-190,130,42),(-141,90,-48),(-26,90,-53)],[(-26,90,-53),(89,90,-58),(174,140,22),(174,84,79)]]:
        a,b,c,d=map(Vector,(a,b,c,d))
        for i in range(0 if not pts else 1,41):
            t=i/40
            pts.append(a*(1-t)**3+3*t*(1-t)**2*b+3*t*t*(1-t)*c+t**3*d)
    hose('Return',pts,10,3,16)
    for i in list(range(1,8))+list(range(73,80))+[36,37,38]:
        p=pts[i];v=(pts[i+1]-pts[i-1]).normalized()
        pipe('Crimp',p-1.3*v,p+1.3*v,10.9,0 if i!=37 else 2,.25,14)
return_line()
for s in (-1,1):
    curve('Control cable',[(-113,s*36,63),(-117,s*58,8),(-42,s*47,14),(-2,s*37,53)],5,1)
for x in [-150,102]:
    pipe('Cable anchor',(x,0,119),(x,0,135),10,1,.7,8)
    pipe('Socket',(x,0,134),(x,0,139),7,0,.4,12)
curve('Spine',[(-150,0,130),(-151,0,151),(103,0,151),(102,0,130)],5,0)
# Off-axis enamel pressure dial facing the firing eye
dial=Vector((-14,64,109));front=Vector((-.91,.13,.41)).normalized()
u=front.cross(Vector((0,0,1))).normalized();up=u.cross(front).normalized()
def D(x,y,z):return dial+x*u+y*up+z*front
pipe('Stem',(-1,25,85),D(0,0,-12),9,1,.65,8)
revolve('Instrument',dial,front,[(-16,22),(-13,26),(0,26),(5,23),(5,19),(0,18)],0,40,.9,0,True)
revolve('Bezel',dial,front,[(2,22),(3,24),(5.7,23),(5.7,19.7),(4,19.3)],1,40,.4,0,True)
pipe('Backplate',D(0,0,-16),D(0,0,-6),22,0,.6,32)
pipe('Enamel',D(0,0,-3),D(0,0,3.9),20.3,6,.2,48)
for i in range(25):
    a=pi*(-.23+1.46*i/24)
    pipe('Scale',D(18*cos(a),18*sin(a),4.18),D((12 if i%4==0 else 15)*cos(a),(12 if i%4==0 else 15)*sin(a),4.18),.56 if i%4==0 else .35,7 if i<6 else 11,0,6)
pipe('Indicator',D(3,-4,4.7),D(-9,12,4.7),.75,7,0,8)
pipe('Hub',D(0,0,4),D(0,0,5.7),2.4,0,.2,16)
# Round-trip the exact draw buffer. A split normal per corner preserves hard edges.
bpy.context.view_layer.update()
graph=bpy.context.evaluated_depsgraph_get()
vertices={};indices=[];bounds=[]
def game(p):return p.y,p.z,p.x
def snorm(p):return tuple(round(t*127) for t in game(p))
for ob in objects:
    ev=ob.evaluated_get(graph);me=ev.to_mesh();me.calc_loop_triangles()
    assert len(me.loop_triangles),ob.name
    for tri in me.loop_triangles:
        if tri.area<1.e-13:continue
        for ci in tri.loops:
            p=me.vertices[me.loops[ci].vertex_index].co
            n=me.corner_normals[ci].vector
            v=struct.pack('<3f4b4b2f8B',*game(p),*snorm(n),127,*snorm(n.orthogonal().normalized()),127,
                float(10+ob['finish'])+.25,0.,ob['bone'],0,0,0,255,0,0,0)
            indices.append(vertices.setdefault(v,len(vertices)))
            bounds.append(p.x)
    ev.to_mesh_clear()
data=struct.pack('<4sII',b'FJP1',len(vertices),len(indices))+b''.join(vertices)+struct.pack('<%dI'%len(indices),*indices)
out=ROOT/'assets/armed/projector.bin';out.write_bytes(data)
tag,nv,ni=struct.unpack('<4sII',out.read_bytes()[:12])
assert tag==b'FJP1' and ni%3==0 and nv<110000 and len(data)==12+nv*36+ni*4
assert max(indices)<nv and min(bounds)<-.25 and max(bounds)>.68
print('mesh',len(objects),'parts',nv,'verts',ni//3,'triangles',len(data),'bytes',flush=True)
if 'mesh' in sys.argv:sys.exit(0)
def aim(ob,at):
    ob.rotation_euler=(Vector(at)-ob.location).to_track_quat('-Z','Y').to_euler()
def light(name,power,sz,where,rgb):
    lamp=bpy.data.lights.new(name,'AREA');lamp.energy=power;lamp.shape='RECTANGLE';lamp.size=sz;lamp.size_y=sz*.55;lamp.color=rgb
    ob=link(name,lamp);ob.location=where;aim(ob,(.13,0,.04))
scene.world=bpy.data.worlds.new('Workshop')
scene.world.use_nodes=True
scene.world.node_tree.nodes['Background'].inputs[0].default_value=(.13,.145,.17,1.)
scene.world.node_tree.nodes['Background'].inputs[1].default_value=.58
light('Skylight',20,.92,(.15,.38,.86),(1,.93,.81))
light('Return',11,.8,(-.32,.67,.17),(.68,.83,1))
light('Rim',27,.74,(.09,-.62,.43),(.69,.83,1))
light('Warm bounce',6,.46,(.88,.29,.14),(1,.7,.46))
light('Low bounce',2,.69,(.22,-.2,-.22),(.76,.71,.62))
scene.view_settings.exposure=-.42
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=3 if draft else 12
scene.cycles.max_bounces=3;scene.cycles.use_denoising=True
scene.render.threads_mode='FIXED';scene.render.threads=4
scene.render.resolution_percentage=100;scene.render.image_settings.file_format='PNG'
scene.render.resolution_x=1040 if draft else 1880;scene.render.resolution_y=500 if draft else 902
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
cam=link('Lens',bpy.data.cameras.new('Lens'));scene.camera=cam
cam.data.lens=59
for name,pos,focus in [('kiln',(1.08,1.59,.54),(.238,0,.02)),('kiln-back',(-.67,-1.39,.61),(.155,0,.018)),('kiln-dial',(-.48,.426,.326),(-.025,.035,.070))]:
    cam.location=pos;aim(cam,focus)
    scene.render.filepath=str(OUT/(name+'.png'))
    if name=='kiln':
        bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'Kiln.blend'),compress=True,copy=True)
    bpy.ops.render.render(write_still=True)
print('FORGE_OK',flush=True)
