"""Author and export the rescue helicopter of the last minutes.
blender -b --factory-startup --python-exit-code 1 -P tools/heli.py -- draft
Same drafting space as forge.py, here in metres x 1000: x forward, y left, z up;
the origin is the winch under the open door. Shades are ware.frag's own.
"""
from pathlib import Path
import struct,sys
ROOT=Path(__file__).resolve().parents[1]
exec(compile((ROOT/'tools/forge.py').read_text().split('# A tank built')[0].replace('__file__','"%s"'%(ROOT/'tools/forge.py')),'forge.py','exec'))
# palette index -> shade byte read by ware.frag
RED,WHITE,IRON,GREY,GLASSY,LAMP=range(6)
SHADE={RED:69,WHITE:120,IRON:43,GREY:94,GLASSY:-20,LAMP:-60}
TINT={RED:0xc2501c,WHITE:0xd8d2c0,IRON:0x23282a,GREY:0x7c8082,GLASSY:0x10181e,LAMP:0xff3020}
materials.clear()
for k in range(6):
    m=bpy.data.materials.new(str(k));m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=linear(TINT[k]);b.inputs['Roughness'].default_value=.12 if k==GLASSY else .5;materials.append(m)
piece={'hull':[],'rotor':[],'tail':[]}
def into(n,was):piece[n]+=objects[was:]
M=1000
def loft(name,secs,mat,n=28,power=2.6,edge=0):
    v=[];f=[]
    for x,w,lo,hi in secs:
        for j in range(n):
            a=tau*j/n;c,s=cos(a),sin(a);q=2/power
            v.append((x*M,w*M*abs(c)**q*(1 if c>0 else -1),((hi+lo)/2+(hi-lo)/2*abs(s)**q*(1 if s>0 else -1))*M))
    for k in range(len(secs)-1):
        for j in range(n):
            a,b=k*n+j,k*n+(j+1)%n;f.append((a,b,b+n,a+n))
    f+= [list(range(n)),list(range(len(v)-n,len(v)))]
    return model(name,v,f,mat,edge,0,True)
at=len(objects)
# Cabin: white over red, with the break at the sill.
body=[(3.55,.10,.55,.75),(3.35,.48,.30,1.10),(2.95,.80,.12,1.55),(2.3,1.02,.0,2.02),(1.4,1.14,-.06,2.24),(-.2,1.16,-.08,2.28),(-1.5,1.08,-.02,2.24),(-2.4,.78,.35,2.10),(-3.1,.46,.90,1.90)]
loft('Cabin',body,WHITE)
loft('Belly',[(x,w*1.012,lo-.015,lo+(hi-lo)*.43) for x,w,lo,hi in body],RED,28,3.2)
loft('Boom',[(-2.6,.50,.88,1.92),(-4.2,.33,1.16,1.78),(-7.4,.17,1.42,1.76),(-8.1,.13,1.48,1.74)],WHITE)
loft('Boom stripe',[(-4.9,.285,1.24,1.77),(-5.5,.255,1.28,1.77)],RED)
slab('Fin',[(-7.5*M,1.6*M),(-8.35*M,3.25*M),(-8.95*M,3.25*M),(-8.55*M,1.45*M),(-8.0*M,1.35*M)],110,RED,14)
slab('Tail skid',[(-7.9*M,1.45*M),(-8.3*M,.85*M),(-8.36*M,.88*M),(-8.15*M,1.45*M)],50,IRON,6)
box('Stabiliser',(-6.9*M,0,1.62*M),(.62*M,2.9*M,.07*M),WHITE,12)
for s in (-1,1):box('End plate',(-6.95*M,1.45*M*s,1.72*M),(.72*M,.05*M,.62*M),RED,10)
# Glass, doors and what shows through them
loft('Windscreen',[(3.30,.47,.72,1.16),(2.96,.805,.80,1.56),(2.42,.985,.92,1.95),(2.30,1.0,1.0,1.98)],GLASSY,28,2.5)
for s in (-1,1):
    slab('Front window',[(2.15*M,1.02*M),(2.2*M,1.72*M),(1.55*M,1.86*M),(1.45*M,1.02*M)],30,GLASSY,8,1.095*M*s)
    slab('Rear window',[(-1.35*M,1.12*M),(-1.35*M,1.78*M),(-1.95*M,1.72*M),(-1.95*M,1.18*M)],30,GLASSY,8,1.03*M*s)
slab('Open door',[(1.15*M,.12*M),(1.15*M,1.94*M),(-.95*M,1.94*M),(-.95*M,.12*M)],46,IRON,10,1.176*M)
slab('Slid door',[(-.95*M,.10*M),(-.95*M,1.98*M),(-2.35*M,1.86*M),(-2.35*M,.34*M)],46,RED,10,1.19*M)
slab('Slid window',[(-1.2*M,1.06*M),(-1.2*M,1.74*M),(-2.05*M,1.68*M),(-2.05*M,1.10*M)],20,GLASSY,6,1.222*M)
box('Sill',(.1*M,1.17*M,.07*M),(2.2*M,.16*M,.07*M),GREY,8)
pipe('Hoist arm',(.3*M,.9*M,2.12*M),(.3*M,1.62*M,2.18*M),55,IRON,6,14);pipe('Winch',(.1*M,1.56*M,2.08*M),(.5*M,1.56*M,2.08*M),110,GREY,10,18)
# Engine deck, mast, exhausts
loft('Engine deck',[(1.15,.40,2.10,2.30),(.75,.56,2.08,2.62),(-.9,.60,2.05,2.70),(-2.0,.46,1.95,2.45),(-2.5,.26,1.85,2.10)],WHITE,24,3.2)
loft('Deck stripe',[(.35,.60,2.10,2.70),(-.15,.615,2.10,2.72)],RED,24,3.2)
for s in (-1,1):
    pipe('Intake',(.72*M,.34*M*s,2.40*M),(.90*M,.34*M*s,2.40*M),170,IRON,10,20);pipe('Exhaust',(-1.6*M,.46*M*s,2.34*M),(-2.15*M,.66*M*s,2.40*M),125,IRON,8,18)
pipe('Mast',(-.25*M,0,2.6*M),(-.25*M,0,3.16*M),85,IRON,6,16)
# Skids
for s in (-1,1):
    hose('Skid',[(2.75*M,1.22*M*s,-.40*M),(2.55*M,1.25*M*s,-.60*M),(2.2*M,1.25*M*s,-.68*M),(-1.9*M,1.25*M*s,-.68*M)],50,IRON,12)
    for x in (1.35,-1.1):hose('Strut',[(x*M,.55*M*s,.02*M),(x*M,.95*M*s,-.18*M),(x*M,1.25*M*s,-.66*M)],42,IRON,10)
for p in ((3.3,0,.22),(-8.95,0,3.25),(.2,0,-.12)):revolve('Lamp',(p[0]*M,p[1]*M,p[2]*M),(0,0,1),[(-60,20),(-30,55),(30,55),(60,20)],LAMP,12)
into('hull',at);at=len(objects)
pipe('Hub',(0,0,-.10*M),(0,0,.12*M),190,IRON,14,18)
for k in range(4):
    a=tau*k/4;ob=slab('Blade',[(.15*M,-.05*M),(.9*M,-.05*M),(1.3*M,-.16*M),(6.1*M,-.15*M),(6.15*M,.13*M),(1.3*M,.14*M),(.9*M,.05*M),(.15*M,.05*M)],34,IRON,4)
    # slab drafts in xz; lay it flat, droop it a little, and turn it to its place
    ob.data.transform(Matrix.Rotation(a,4,'Z')@Matrix.Rotation(.035,4,'Y')@Matrix.Rotation(-pi/2+.07,4,'X'))
into('rotor',at);at=len(objects)
pipe('Tail hub',(0,-.07*M,0),(0,.07*M,0),85,IRON,8,14)
for k in range(2):
    ob=box('Tail blade',(0,0,.52*M),(.17*M,.022*M,.95*M),GREY,5);ob.data.transform(Matrix.Rotation(pi*k,4,'Y'))
into('tail',at)
bpy.context.view_layer.update();graph=bpy.context.evaluated_depsgraph_get()
def game(p):return p.y,p.z,p.x
def sn(p):return tuple(max(-127,min(127,round(t*127))) for t in game(p))
blob=struct.pack('<4sI',b'HEL1',3)
for name in ('hull','rotor','tail'):
    vs={};ix=[]
    for ob in piece[name]:
        ev=ob.evaluated_get(graph);me=ev.to_mesh();me.calc_loop_triangles()
        for tri in me.loop_triangles:
            if tri.area<1e-9:continue
            for ci in tri.loops:
                p=me.vertices[me.loops[ci].vertex_index].co;n=me.corner_normals[ci].vector
                v=struct.pack('<3f4b4b2f8B',*game(p),*sn(n),SHADE[ob['finish']],0,0,0,127,0.,0.,0,0,0,0,255,0,0,0);ix.append(vs.setdefault(v,len(vs)))
        ev.to_mesh_clear()
    blob+=struct.pack('<2I',len(vs),len(ix))+b''.join(vs)+struct.pack('<%dI'%len(ix),*ix);print(name,len(vs),'verts',len(ix)//3,'triangles')
(ROOT/'assets/horde/heli.bin').write_bytes(blob);print('mesh',len(blob),'bytes')
if 'mesh' in sys.argv:sys.exit(0)
for ob in piece['rotor']:ob.location=(-.25,0,3.22)
for ob in piece['tail']:ob.location=(-8.5,.16,2.9)
def aim(ob,at):ob.rotation_euler=(Vector(at)-ob.location).to_track_quat('-Z','Y').to_euler()
scene.world=bpy.data.worlds.new('Sky');scene.world.use_nodes=True;bg=scene.world.node_tree.nodes['Background'];bg.inputs[0].default_value=(.45,.55,.68,1);bg.inputs[1].default_value=.8
sun=bpy.data.lights.new('Sun','SUN');sun.energy=3.2;s_=link('Sun',sun);s_.rotation_euler=(.7,.3,.6)
scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=20;scene.cycles.use_denoising=True;scene.view_settings.view_transform='AgX'
cam=link('Lens',bpy.data.cameras.new('Lens'));scene.camera=cam;cam.data.lens=50;scene.render.resolution_x=1100;scene.render.resolution_y=620
for n,p in (('heli-left',(11,15,1.5)),('heli-below',(9,11,-7)),):
    cam.location=p;aim(cam,(-1.9,0,1.2));scene.render.filepath=str(OUT/(n+'.png'));bpy.ops.render.render(write_still=True)
print('HELI_OK')
