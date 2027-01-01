"""Bring Ashley Aslett's Mi-24 (CC BY 4.0, see CREDITS.md) into the game.
blender -b --factory-startup --python-exit-code 1 -P tools/hind.py -- MODEL.glb
Writes assets/horde/hind.bin and two pictures.
"""
import sys,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
import bpy
from mathutils import Vector
src=sys.argv[sys.argv.index('--')+1]
bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=src);bpy.context.view_layer.update()
# Centimetres, nose along -y, up z. The game wants metres with the nose along -z.
AT={'hull':(0,0,80),'rotor':(.5,8,420),'tail':(50,1062,372)};out={k:({},[]) for k in AT}
for o in bpy.context.scene.objects:
    if o.type!='MESH' or o.name.startswith(('rotorblades_low','rotorbladeclamps_low','tailrotorblades_low')):continue # a camera never sees the blades, only their blur
    n=o.name;k='tail' if n.startswith('tailrotor') and 'stub' not in n else 'rotor' if n.startswith('rotor') else 'hull';c=Vector(AT[k]);vs,ix=out[k]
    me=o.data;me.calc_loop_triangles();uv=me.uv_layers.active.data;M=o.matrix_world;N=M.to_3x3().inverted().transposed();flip=M.determinant()<0
    for t in me.loop_triangles:
        for li in (reversed(t.loops) if flip else t.loops):
            p=(M@me.vertices[me.loops[li].vertex_index].co-c)*.01;q=(N@me.corner_normals[li].vector).normalized();u=uv[li].uv
            s=lambda a:max(-127,min(127,round(a*127)))
            v=struct.pack('<3f4b4b2f8B',-p.x,p.z,p.y,s(-q.x),s(q.z),s(q.y),127,0,0,0,127,u.x,1-u.y,0,0,0,0,255,0,0,0);ix.append(vs.setdefault(v,len(vs)))
# The blades turn too fast to be seen: a thin dish for each rotor, on which ware.frag
# smears them along the way they went while the shutter was open. Its last normal number is 0,
# and its 864 corners come last in the part (dishN in rescue.h).
import math
def dish(k,near,far,rise,at):
    vs,ix=out[k];n=72;ring=[]
    for i in range(n):
        a=i*math.tau/n;row=[]
        for r in (near,(near+far)/2,far):
            h=rise*((r-near)/(far-near))**1.5;c,s=math.cos(a)*r,math.sin(a)*r
            p,q=((at,s,c),(127,0,0)) if k=='tail' else ((c,at+h,s),(0,127,0))
            v=struct.pack('<3f4b4b2f8B',*p,*q,0,0,0,0,127,0,0,0,0,0,0,255,0,0,0);row.append(vs.setdefault(v,len(vs)))
        ring.append(row)
    for i in range(n):
        a,b=ring[i],ring[(i+1)%n]
        for j in range(2):ix.extend([a[j],b[j],b[j+1],a[j],b[j+1],a[j+1]])
dish('rotor',.85,8.62,.30,.0);dish('tail',.24,1.98,0,-.01)
b=struct.pack('<4sI',b'HEL1',3)
for k in ('hull','rotor','tail'):vs,ix=out[k];b+=struct.pack('<2I',len(vs),len(ix))+b''.join(vs)+struct.pack('<%dI'%len(ix),*ix);print(k,len(vs),'verts',len(ix)//3,'triangles')
(ROOT/'assets/horde/hind.bin').write_bytes(b);print('mesh',len(b))
sys.path.insert(0,str(ROOT/'tools/armed'));import numpy as np;from pics import pack,lin,slope
def im(k):
    p=next(i for i in bpy.data.images if i.name.split('.')[0]=='Image_%d'%k);a=np.empty(p.size[0]*p.size[1]*4,np.float32);p.pixels.foreach_get(a);return a.reshape(p.size[1],p.size[0],4)[::-1]
col,orm,nor=im(0),im(1),im(2) # occlusion, roughness and metal share the second
pack(np.dstack([col[...,:3],orm[...,2]]),str(ROOT/'assets/horde/hind_a.pic'),2048,lin)
pack(np.dstack([nor[...,0],nor[...,1],orm[...,1],orm[...,0]]),str(ROOT/'assets/horde/hind_n.pic'),2048,slope);print('pictures')
