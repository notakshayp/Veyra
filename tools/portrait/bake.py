"""Bake Veyra's closest HRD2 meshes. Run in background Blender, see README.md."""
from pathlib import Path
from math import cos, sin, pi
from random import Random
import struct
import sys
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

V = np.dtype([("p","<3f"),("n","4i1"),("t","4i1"),("uv","<2f"),("bone","4u1"),("weight","4u1")])
HEADER = struct.Struct("<16s66f12I")
assert V.itemsize == 36


def unit(a):
    return a / np.maximum(1.e-8, np.linalg.norm(a, axis=-1, keepdims=True))


def smooth(a, b, x):
    t = np.clip((x-a)/(b-a), 0., 1.)
    return t*t*(3.-2.*t)


def pack(a):
    return np.rint(unit(a)*127).astype('i1')


def vertex(p, normal, tangent, uv, occlusion):
    n = tuple(round(k*127) for k in normal.normalized())
    t = tuple(round(k*127) for k in tangent.normalized())
    return (tuple(p), n+(round(127*occlusion),), t+(127,), uv, (4,0,0,0), (255,0,0,0))


def teeth(v, tri, head, rng, added, faces):
    # The two original dental shells share no vertices with the lips.
    # Recess them to form dark gum beds under the individual crowns.
    u, w = v['uv'].T
    x, y, z = (v['p']-head).T
    # Isolate both connected components before tagging UVs. Several
    # atlas islands overlap in the tongue and the gingival returns.
    def connected(mid):
        seed=np.argmin((u-mid)**2+(w-.405)**2+np.maximum(.052-z,0.))
        inside=np.zeros(len(v),dtype=bool)
        inside[seed]=True
        while True:
            old=inside.sum()
            inside[tri[inside[tri].any(axis=1)]]=True
            if old==inside.sum():
                return inside
    bottom=connected(.510)
    top=connected(.559)
    assert bottom.sum()==56 and 80<=top.sum()<=84
    lips=(u>.70)&(w>.2013)&(w<.2027)&(abs(x)<.001)&(z>.092)
    assert lips.sum()==2
    split=y[lips].mean()
    for upper, mask in enumerate((bottom,top)):
        direction = 1 if upper else -1
        depth = z[mask].max()
        span = np.clip(abs(x[mask]).max()/.028,.90,1.12)
        incisor = (.0072 if upper else .0057)*span
        front = depth - (.0001 if upper else .0013)
        v["p"][mask,2] -= .005*smooth(.055,.096,z[mask])
        v["p"][mask,1] += direction*.003
        # Mark gums and teeth separately in the otherwise unused UV tiles.
        v["uv"][mask,0] = 6.2+upper
        for sign in (-1,1):
            offset=0.
            for j,scale in enumerate((1.,.84,.90,.86)):
                width = incisor*scale
                centre = offset+.5*width
                offset += width
                if j>0 and rng.random()<.13:
                    continue
                broken = rng.random()<.26
                extent = (.0106 if upper else .0086)*rng.uniform(.87,1.08)
                gap = .0008+(.0027 if broken else 0.)+.0006*(j==1)
                yy = split+direction*(extent+.0007)-(.0038 if upper else .0022)
                bend = 12.6*centre*centre
                root = Vector(head)+Vector((sign*centre,yy,front-bend))
                outward = Vector((sign*centre*28,0,1)).normalized()
                across = Vector((outward.z,0,-outward.x))
                tilt = rng.uniform(-.16,.16)
                start = len(v)+len(added)
                for k,(level,diameter) in enumerate(((0.,.75),(.35,1.),(1.,.62 if j==2 else .87))):
                    for i in range(6):
                        a = (i+.5)*pi/3
                        side = cos(a)
                        edge = level*(extent-gap)
                        chip = (max(side,0.)*.0024 if broken else .0004*abs(side))*(k==2)
                        p = root+across*(side*width*.57*diameter+tilt*edge)
                        p += outward*(sin(a)*.00275*diameter)
                        p.y -= direction*(edge-chip)
                        n = across*side+outward*sin(a)+Vector((0,-direction*.33*(k==2),0))
                        added.append(vertex(p,n,across,(2.+upper+.8*level,.5+.47*side),.57+.35*level))
                        if k:
                            b=start+(k-1)*6
                            c=b+i
                            d=b+(i+1)%6
                            faces.extend([(c,d,d+6),(c,d+6,c+6)] if upper else [(c,d+6,d),(c,c+6,d+6)])
                for i in range(1,5):
                    b=start+12
                    faces.append((b,b+i,b+i+1) if upper else (b,b+i+1,b+i))
    return split


def cloth(v, tex, head, seed):
    # Only displace cloth. Weld coincident positions for the displacement
    # field so cuffs, lapels and UV splits stay closed when animated.
    uv = np.floor(v['uv']*2048).astype(int)%2048
    mask = (tex[uv[:,1],uv[:,0],3]>145)&(v['p'][:,1]<head[1]-.043)
    positions, ids = np.unique(v['p'], axis=0, return_inverse=True)
    ids=ids.reshape(-1)
    eligible=np.ones(len(positions),dtype=bool)
    np.logical_and.at(eligible,ids,mask)
    idx=np.flatnonzero(eligible[ids])
    n=unit(v['n'][idx,:3].astype(float))
    axis=np.zeros_like(positions)
    np.add.at(axis,ids[idx],n)
    axis=unit(axis[ids[idx]])
    p=v['p'][idx].astype(float)
    def pleats(p):
        x,y,z=p.T
        a=abs(x)
        sleeve=smooth(.145,.244,a)*smooth(1.21,1.43,y)
        hem=smooth(.17,.05,abs(y-.98))
        bend=smooth(.20,.035,abs(a-.455))*sleeve
        knee=smooth(.19,.02,abs(y-.50))
        diagonal=y+.19*a+.05*np.sin(x*13+seed)+z*.22
        phase=np.sin(17*z+seed+5*x)
        fold=diagonal*63+1.06*phase
        fabric=(.0022+.0031*hem+.0024*knee)*(np.sin(fold)+.35*np.sin(2*fold+.8))
        cuff=(.0014+.0039*bend)*np.sin(80*a+phase+z*26+y*16)
        return (fabric*(1.-sleeve)+cuff*sleeve)*smooth(.07,.22,y)
    offset=pleats(p)
    # Keep the displacements within the support of the actual mesh.
    v['p'][idx]=p+axis*offset[:,None]
    grad=np.stack([(pleats(p+t)-pleats(p-t))*500 for t in np.eye(3)*.001],axis=1)
    v['n'][idx,:3]=pack(n-.78*(grad-n*(n*grad).sum(1)[:,None]))
    v['n'][idx,3]=np.rint(v['n'][idx,3]*(.95+.05*np.clip(offset/.004,-1.,1.)))
    return len(idx)


def groom(v, tri, head, rng, who, added, faces):
    # Cast rays in the rest head's own axes. The surface may be the
    # existing coiffure, shaved scalp or the edge of a sideburn.
    tree = BVHTree.FromPolygons(v['p'].tolist(), tri.tolist(), all_triangles=True)
    origin = Vector(head)+Vector((0.,.104,.008))
    short=who in (8,9,10,11,13,14,15,16,19,20)
    count=114 if short else 164
    length=rng.uniform(.009,.018) if short else rng.uniform(.029,.050)
    if who in (13,14,20):
        length=.0048
    part=rng.choice((-1,1))
    for i in range(count):
        # Clusters of three share a root region and grooming direction.
        if i%3==0:
            theta=rng.uniform(-pi,pi)
            pitch=rng.uniform(-.14,1.42)
            if cos(theta)>0:
                pitch=max(pitch,cos(theta)**2*.88+.22+rng.uniform(-.11,.11))
            if who in (9,13,14,20) and cos(theta)>.25:
                theta+=pi
            length_=length*rng.uniform(.53,1.47)
        a=theta+rng.uniform(-.065,.065)
        b=pitch+rng.uniform(-.04,.04)
        ray=Vector((sin(a)*cos(b),sin(b),cos(a)*cos(b)))
        loc, normal, index, _=tree.ray_cast(origin+ray*.196,-ray,.150)
        if loc is None or loc.y<head[1]+.078:
            continue
        n=normal if normal.dot(ray)>0 else -normal
        n=(ray*.67+n*.33).normalized()
        start=len(added)+len(v)
        direction=Vector((.16*part, -.83+.71*max(0.,n.y),-.70-.46*n.y))
        direction=(direction-n*n.dot(direction)).normalized()
        across=n.cross(direction).normalized()
        sway=rng.uniform(-.20,.20)
        drop=length_*rng.uniform(.76,1.16)
        width=min(drop*.056,rng.uniform(.00029,.00065))
        light=rng.uniform(.56,1.07)
        # Sink the root slightly, then bow over the skull and taper.
        for j in range(5):
            t=j/4
            position=loc+direction*(t*drop)+across*(sway*t*t*drop)
            arch=drop*(.096*sin(t*2.82)+.11*t)-.00061-t*t*drop*drop*3.6
            position+=n*arch
            position.y-=drop*.16*t*t
            for sign in (-1,1):
                p=position+across*(width*sign*(1.-.94*t*t))
                added.append(vertex(p,n+across*sign*.35,direction,(4.+t*.88,light),.66+.31*t))
            if j:
                k=start+2*j
                faces.extend(((k-2,k,k+1),(k-2,k+1,k-1)))


def fray(v,tex,head,who,added,faces):
    """Loose fabric at the outer shoulder and frayed cuffs, never on bare arms."""
    rng=Random(who*722+11)
    uv=np.floor(v['uv']*2048).astype(int)%2048
    fabric=tex[uv[:,1],uv[:,0],3]>229
    x,y,z=v['p'].T
    # Look for outward-facing fibres at the underside of the upper
    # arm. Each thread inherits all four skin weights from its anchor.
    allowed=fabric&(y>head[1]-.31)&(y<head[1]-.02)&(v['n'][:,1]<-23)&(abs(x)>.195)&(abs(x)<.56)
    for side in [-1,1]:
        pool=np.flatnonzero(allowed&(x*side>0))
        if not len(pool):
            continue
        centre=x[pool].max() if side==1 else x[pool].min()
        for index in sorted(pool,key=lambda i:abs(x[i]-centre))[:6]:
            anchor=v[index]
            n=Vector(anchor['n'][:3]).normalized()
            root=Vector(anchor['p'])-n*.001
            d=Vector((side*rng.uniform(-.12,.45),-1,rng.uniform(-.24,.24))).normalized()
            width=Vector((1,0,.24)).normalized()*rng.uniform(.001,.0045)
            size=rng.uniform(.013,.043)
            for j in range(3):
                t=j*.5
                for edge in (-1,1):
                    a=anchor.copy()
                    a['p']=root+d*(t*size)+n*(.006*sin(t*2.6))+width*edge*(1.-.86*t)
                    a['n'][3]=round(83+29*t)
                    added.append(a)
                if j:
                    k=len(v)+len(added)-2
                    faces.extend(((k-2,k,k+1),(k-2,k+1,k-1)))


def sling(v,tri,head,who,added,faces):
    """Fit a worn cross-body sling to the dressed torso in bind space."""
    if who not in (0,3,6,9,11,13,19,20):
        return
    lean = (-1 if who%3==1 else 1)*(.43+.018*(who%4))
    up = Vector((lean,1.,0.)).normalized()
    across = Vector((up.y,-up.x,0.))
    forward = Vector((0,0,1))
    mid = Vector((0,head[1]-.355,head[2]-.022))
    # Exclude arms, hair and the inside of the collar.
    x,y,z=v['p'].T
    torso=(abs(x)<.265)&(y<head[1]-.045)&(y>.75)
    shell=tri[torso[tri].all(axis=1)]
    tree=BVHTree.FromPolygons(v['p'].tolist(),shell.tolist(),all_triangles=True)
    width=.020+.002*(who%3)
    rows=53
    start=len(v)+len(added)
    last=None
    travel=0.
    for j,a in enumerate(np.linspace(-2.56,2.56,rows)):
        ray=(up*cos(a)+forward*sin(a)).normalized()
        # Resample the surface along the band. Keep both edges on
        # the same garment while allowing for convex shoulders.
        section=[]
        for edge in (-1.,-.82,0.,.82,1.):
            origin=mid+across*(edge*width+.005*sin(a*3.+who))
            point,n,i,_=tree.ray_cast(origin+ray*.58,-ray,.58)
            assert point is not None,(who,j,edge)
            if n.dot(ray)<0:
                n=-n
            # Barycentric interpolation through the top four influences.
            t=shell[i]
            A,B,C=[Vector(v['p'][k]) for k in t]
            area=(B-A).cross(C-A)
            ab=(point-A).cross(C-A).dot(area)/area.length_squared
            ac=(B-A).cross(point-A).dot(area)/area.length_squared
            weights=np.zeros(21)
            for k,w in zip(t,(1.-ab-ac,ab,ac)):
                np.add.at(weights,v['bone'][k],max(w,0.)*v['weight'][k])
            bones=np.argsort(-weights)[:4]
            blend=np.rint(weights[bones]*255/weights[bones].sum()).astype(int)
            blend[0]+=255-blend.sum()
            assert blend.min()>=0
            section.append((point,n,bones,blend,edge))
        centre=section[2][0]
        if last is not None:
            travel+=(centre-last).length
            assert (centre-last).length<.115,(who,j,centre,last)
        last=centre
        for point,n,bones,blend,edge in section:
            bulge=.009-.0045*abs(edge)**4
            if j==0 or j==rows-1:
                bulge=-.009
            p=point+n*bulge
            normal=(n+across*(edge**5*.52)).normalized()
            vert=vertex(p,normal,across,(8.5+.48*edge,travel),.93-.21*edge**4)
            added.append((*vert[:4],tuple(bones),tuple(blend)))
        if j:
            for k in range(start+(j-1)*5,start+(j-1)*5+4):
                faces.extend(((k,k+5,k+1),(k+1,k+5,k+6)))


def bake(source, cache, target):
    import hashlib
    assert hashlib.sha256(source.read_bytes()).hexdigest()=='0a6556698dc7be4b8119a91d0bc3b82f111cd0d2e099b709323a2150150385aa'
    chunks=[]
    with source.open('rb') as f:
        h=f.read(16)
        assert struct.unpack('<4s3I',h)==(b'HRD2',21,4,21)
        headers=[list(HEADER.unpack(f.read(HEADER.size))) for i in range(21)]
        for who, meta in enumerate(headers):
            head=np.array(meta[13:16])
            rng=Random(6841+who*991)
            tex=np.memmap(cache/f'z{who}_a.pic.bin',dtype='u1',mode='r',shape=(2048,2048,4))
            for level in range(4):
                k=67+3*level
                nv,ns,nh=meta[k:k+3]
                raw=f.read(nv*36+(ns+nh)*4)
                if level:
                    chunks.append(raw)
                    continue
                v=np.frombuffer(raw,dtype=V,count=nv).copy()
                tri=np.frombuffer(raw,dtype='<u4',offset=nv*36).reshape(-1,3)
                altered=cloth(v,tex,head,rng.random()*6.28)
                added, crowns, locks=[],[],[]
                split=teeth(v,tri,head,rng,added,crowns)
                # Quantized weights on existing avatars may total 254 or 256.
                sling(v,tri[:ns//3],head,who,added,crowns)
                rigid=len(added)
                fray(v,tex,head,who,added,crowns)
                ribbon_start=len(added)
                groom(v,tri,head,rng,who,added,locks)
                # The existing two-sided cutout pass also draws the ribbons.
                v=np.concatenate([v,np.array(added,dtype=V)])
                triangles=np.concatenate([tri[:ns//3],crowns,tri[ns//3:],locks]).astype('<u4')
                assert triangles.max()<len(v) and np.isfinite(v['p']).all()
                assert np.all(v['weight'][nv:nv+rigid].sum(axis=1)==255)
                assert np.all(v['weight'][nv+ribbon_start:].sum(axis=1)==255)
                meta[k:k+3]=len(v),ns+len(crowns)*3,nh+len(locks)*3
                print(who,'split',round(split*1000,2),'cloth',altered,'crown and cloth tris',len(crowns),'locks',len(locks)//8)
                chunks.append(v.tobytes()+triangles.tobytes())
        assert not f.read(1)
    target.write_bytes(h+b''.join(HEADER.pack(*meta) for meta in headers)+b''.join(chunks))


if __name__=='__main__':
    bake(*map(Path,sys.argv[sys.argv.index('--')+1:]))
