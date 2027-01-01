"""Author and export Veyra's signal pistol: a break-open 26 mm flare gun.
blender -b --factory-startup --python-exit-code 1 -P tools/flare.py -- draft
Same drafting space as forge.py (mm: x forward, y left, z up). The grip and the
trigger sit where the sidearm's do, so the same recorded hands hold it.
"""
from pathlib import Path
import struct,sys
ROOT=Path(__file__).resolve().parents[1]
# The drafting tools are forge.py's own, everything above its first part.
exec(compile((ROOT/'tools/forge.py').read_text().split('# A tank built')[0].replace('__file__','"%s"'%(ROOT/'tools/forge.py')),'forge.py','exec'))
INK={'green':0x1f7a2c,'blue':0x204fa6,'orange':0xc8600f,'violet':0x6f2fa6}
STEEL,BRONZE,COLD,CARBON,GREEN_,OCHRE,CREAM,RUST,SCALE,GRIP,GLASS,DARK,PAINT,CAP=range(14)
for name,rough,bump in (('Own colour, enamel',.44,.35),('Own colour, flare cap',.52,.1)):
    m=materials[OCHRE].copy();m.name=name;materials.append(m)
    m.node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value=.05
def paint(hexa):
    for m in materials[PAINT:]:
        r=next(n for n in m.node_tree.nodes if n.type=='VALTORGB').color_ramp;c=linear(hexa)
        r.elements[0].color=tuple(a*.62 for a in c[:3])+(1,);r.elements[1].color=c
        for e in list(r.elements)[2:]:e.color=linear(0x77706a) if m is materials[PAINT] else c
        r.elements[2].position=.70;r.elements[3].position=.73
piece={'body':[],'live':[],'spare1':[],'spare2':[]}
def into(name,was):piece[name]+=objects[was:]
FRAME,BARREL,TRIGGER,HAMMER,Z=0,2,3,5,55
at=len(objects)
# ---- Frame: standing breech, tongue and hinge ----
slab('Breech',[(-24,24),(-31,38),(-31,58),(-25,69),(-16,73),(7,73),(9,70),(9,24)],27,STEEL,3.2)
slab('Tongue',[(5,20),(5,39),(94,39),(104,33),(102,25),(90,20),(40,17)],20,STEEL,2.2)
revolve('Recoil plate',(8,0,Z),(1,0,0),[(-3,17),(0,18.5),(2,18.5)],COLD,40,.5)
pipe('Hinge',(92,-13,29),(92,13,29),8.5,STEEL,1,28)
for s in (-1,1):
    pipe('Hinge cap',(92,13*s,29),(92,15*s,29),6,BRONZE,.6,24)
    pipe('Hinge slot',(92,14.8*s,29),(92,15.3*s,29),2.4,DARK,.1,6)
    slab('Side plate',[(-24,31),(-24,57),(-15,66),(3,66),(3,27),(-14,27)],2,GREEN_,.8,13.7*s)
    for x,z in ((-18,35),(-2,31),(-3,61)):bolt(x,15*s,z,2.9)
# Barrel catch under the thumb
slab('Catch',[(-22,70),(-20,78),(-4,79),(12,77),(18,73),(10,71)],9,BRONZE,1.2)
for i in range(5):box('Catch tread',(-17+3.1*i,0,78.6),(1.3,9.4,1.5),DARK,.25)
# ---- Grip ----
slab('Grip frame',[(-22,26),(30,26),(27,2),(20,-25),(13,-54),(9,-70),(5,-73),(-44,-73),(-49,-68),(-48,-50),(-41,-28),(-29,-4)],21,STEEL,3)
for s in (-1,1):
    slab('Grip panel',[(-19,17),(21,17),(20,0),(13,-25),(6,-52),(2,-64),(-41,-64),(-43,-50),(-36,-28),(-24,-4)],6,GRIP,2.6,11*s)
    for i in range(13):
        z=-57+5.4*i;x=-3+.27*z
        box('Chequer',(x,14.1*s,z),(27,1.1,2.3),GRIP,.45)
    pipe('Grip screw',(-4,13.5*s,8),(-4,15.2*s,8),3.6,BRONZE,.5,20)
slab('Butt cap',[(-50,-79),(-51,-71),(-47,-69),(9,-69),(12,-72),(10,-79)],25,STEEL,2)
ob=revolve('Lanyard ring',(-20,0,-87),(0,1,0),[(1.9*sin(tau*i/10),8+1.9*cos(tau*i/10)) for i in range(10)],COLD,28,0,0,True)
slab('Trigger bow',[(24,1),(57,0),(70,8),(75,20),(70,22),(66,11),(56,5),(26,6)],12,STEEL,1.5)
slab('Trigger',[(42,30),(54,30),(52,19),(54,9),(51,7),(47,10),(45,19)],7,COLD,1.3,0,TRIGGER)
# ---- Hammer ----
slab('Hammer',[(-22,46),(-30,46),(-38,60),(-46,70),(-55,73),(-55,77),(-44,79),(-34,74),(-27,65),(-21,62)],9,STEEL,1.6,0,HAMMER)
for i in range(4):box('Spur',(-53+3*i,0,77.3+.4*i),(1.3,9.3,1.6),DARK,.25,HAMMER)
# ---- Barrel ----
def tube(name,profile,mat,edge=.5):return revolve(name,(0,0,Z),(1,0,0),profile,mat,56,edge,BARREL,True)
def band(x,t,r,mat,edge=.6):return revolve('Band',(x,0,Z),(1,0,0),[(-t/2,r-2.5),(-t/2,r),(t/2,r),(t/2,r-2.5)],mat,56,edge,BARREL,True)
tube('Chamber',[(11,13.4),(11,19),(13,20),(40,20),(44,18),(44,13.4)],STEEL,.8)
band(16.5,4,21,COLD)
tube('Painted barrel',[(43,13.4),(43,17.6),(46,18.2),(153,17.2),(155,16.6),(155,13.4)],PAINT,.5)
band(47,5,19.8,BRONZE);band(126,3,18.4,CREAM,.3);band(132,3,18.4,CREAM,.3)
tube('Muzzle',[(150,13.3),(152,18.6),(156,21.4),(174,22.2),(177,21),(177,17.4),(172,14.8),(160,13.3)],STEEL,.9)
band(161,2.2,22.6,COLD,.4)
tube('Scorch',[(171,14),(176.9,17.3),(177.3,17.8),(177.3,20.6),(176.6,20.9)],SCALE,.2)
tube('Bore',[(60,12.5),(60,13.45),(172,13.45),(172,13.1),(66,13.1)],DARK,0)
box('Lump',(76,0,38),(52,15,10),STEEL,2,BARREL)
# Sighting rib
box('Rib',(99,0,74.3),(110,7,3.6),STEEL,.7,BARREL)
for i in range(17):box('Rib cut',(50+6*i,0,76),(2,7.3,1),DARK,.15,BARREL)
slab('Front sight',[(157,74),(173,74),(172,80),(168,82.5),(163,80)],3.2,STEEL,.5,0,BARREL)
pipe('Bead',(167,0,82),(167,0,83.4),1.5,CREAM,.3,12,BARREL)
for s in (-1,1):slab('Rear leaf',[(19,73),(28,73),(28,81),(22,81.5)],3,STEEL,.6,4*s,BARREL)
label('SIGNAL 26',(92,-18.05,55),8.6,CREAM,-1,BARREL)
# ---- Side carrier, two to hand ----
slab('Carrier',[(54,45),(54,66),(58,70),(110,70),(114,66),(114,45),(110,41),(58,41)],3,STEEL,1,19.6,BARREL)
for x in (69,99):
    revolve('Clip',(x,32,55.5),(0,0,1),[(-7,12.1),(-7,13.6),(7,13.6),(7,12.1)],STEEL,40,.5,BARREL,True)
    for z in (51,60):pipe('Rivet',(x+15 if x<80 else x-15,20.8,z),(x+15 if x<80 else x-15,22.6,z),2,BRONZE,.5,12,BARREL)
into('body',at)
# ---- Flares: brass head, coloured case, dished cap ----
def round_(name,p,axis,r,l,bone):
    was=len(objects)
    revolve('Head',p,axis,[(0,r+1.3),(2.4,r+1.3),(2.6,r+.1),(11,r)],BRONZE,40,.35,bone)
    revolve('Primer',p,axis,[(-.35,3.1),(.5,3.1)],COLD,20,.1,bone)
    revolve('Case',p,axis,[(10.5,r-.2),(l-7,r-.2),(l-2.5,r-1),(l,r-3),(l-.6,r-5)],CAP,40,.3,bone)
    revolve('Crimp',p,axis,[(l-12,r),(l-10,r+.2),(l-9,r)],CREAM,40,0,bone,True)
    into(name,was)
round_('live',(13,0,Z),(1,0,0),12.4,146,4)
for name,x,bone in (('spare1',99,6),('spare2',69,7)):round_(name,(x,32,28),(0,0,1),11.4,56,bone)
# ---- Export, and read it back ----
bpy.context.view_layer.update();graph=bpy.context.evaluated_depsgraph_get()
def game(p):return p.y,p.z,p.x
def snorm(p):return tuple(max(-127,min(127,round(t*127))) for t in game(p))
blob=struct.pack('<4sI',b'FLG1',len(piece));total=0
for name,obs in piece.items():
    vertices={};indices=[]
    for ob in obs:
        ev=ob.evaluated_get(graph);me=ev.to_mesh();me.calc_loop_triangles()
        for tri in me.loop_triangles:
            if tri.area<1e-13:continue
            for ci in tri.loops:
                p=me.vertices[me.loops[ci].vertex_index].co;n=me.corner_normals[ci].vector
                v=struct.pack('<3f4b4b2f8B',*game(p),*snorm(n),127,*snorm(n.orthogonal().normalized()),127,10.25+ob['finish'],0.,ob['bone'],0,0,0,255,0,0,0)
                indices.append(vertices.setdefault(v,len(vertices)))
        ev.to_mesh_clear()
    blob+=struct.pack('<16s2I',('flare.'+name).encode(),len(vertices),len(indices))+b''.join(vertices)+struct.pack('<%dI'%len(indices),*indices)
    total+=len(indices)//3;print(name,len(vertices),'verts',len(indices)//3,'triangles')
(ROOT/'assets/armed/flare.bin').write_bytes(blob);print('mesh',total,'triangles',len(blob),'bytes',flush=True)
if 'mesh' in sys.argv:sys.exit(0)
# ---- Studio ----
def aim(ob,at):ob.rotation_euler=(Vector(at)-ob.location).to_track_quat('-Z','Y').to_euler()
def light(power,sz,where,rgb):
    lamp=bpy.data.lights.new('Lamp','AREA');lamp.energy=power;lamp.shape='RECTANGLE';lamp.size=sz;lamp.size_y=sz*.55;lamp.color=rgb
    ob=link('Lamp',lamp);ob.location=where;aim(ob,(.06,0,.03))
scene.world=bpy.data.worlds.new('Workshop');scene.world.use_nodes=True
bg=scene.world.node_tree.nodes['Background'];bg.inputs[0].default_value=(.13,.145,.17,1);bg.inputs[1].default_value=.7
light(5,.5,(.1,.35,.55),(1,.94,.84));light(3,.5,(-.25,.45,.1),(.7,.84,1));light(5,.5,(.1,-.45,.3),(.72,.85,1));light(1.6,.3,(.5,.15,.1),(1,.8,.6))
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=16 if draft else 64;scene.cycles.max_bounces=4;scene.cycles.use_denoising=True
scene.render.image_settings.file_format='PNG';scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast';scene.view_settings.exposure=.1
cam=link('Lens',bpy.data.cameras.new('Lens'));scene.camera=cam;cam.data.lens=70;cam.data.clip_start=.01
def shoot(name,pos,focus,w,h):
    cam.location=pos;aim(cam,focus);scene.render.resolution_x=w;scene.render.resolution_y=h
    scene.render.filepath=str(OUT/(name+'.png'));bpy.ops.render.render(write_still=True)
C=(.062,.004,.004)
paint(INK['green'])
shoot('flare-left',(.17,.62,.17),C,1200,800);shoot('flare-right',(.20,-.62,.12),C,1200,800)
shoot('flare-front',(.50,.24,.16),(.08,0,.02),1200,800)
if not draft:
    for n,c in INK.items():paint(c);shoot('flare-'+n,(.17,.62,.17),C,900,640)
print('FLARE_OK',flush=True)
