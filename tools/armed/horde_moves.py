"""The horde's movement: whole bodies, arms and all, cut into closed steps. See moves.py.
  SRC=folder blender -b --python tools/armed/horde_moves.py
SRC holds mocap/ (100STYLE by Ian Mason, the Zombie style), cmu/ and cmuz/ (CMU Graphics Lab)."""
import os,sys,struct,numpy as np
HERE=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,HERE);import moves as M
SRC=os.environ['SRC'];OUT=os.path.join(HERE,'../../assets/horde/moves.bin')
S=['Hips','Chest','Chest3','Neck','Head','LeftCollar','LeftShoulder','LeftElbow','LeftWrist','RightCollar','RightShoulder','RightElbow','RightWrist','LeftHip','LeftKnee','LeftAnkle','LeftToe','RightHip','RightKnee','RightAnkle','RightToe']
C=['Hips','Spine','Spine1','Neck','Head','LeftShoulder','LeftArm','LeftForeArm','LeftHand','RightShoulder','RightArm','RightForeArm','RightHand','LeftUpLeg','LeftLeg','LeftFoot','LeftToeBase','RightUpLeg','RightLeg','RightFoot','RightToeBase']
M.SQ=[0,1,2,3,4,9,10,11,12,5,6,7,8,17,18,19,20,13,14,15,16]
def arc(a,b):
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=a@b;K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+K+K@K/(1+c)
def whole(n,off,R):
    N=S if 'Chest3' in n else C;I=[n.index(k) for k in N];o=[]
    for b,i in enumerate(I): # our people stand with arms straight out and legs straight down; allow for what the recording calls rest
        F=np.eye(3)
        if b in(6,7,10,11):F=arc(np.array([1.,0,0]) if b<9 else np.array([-1.,0,0]),off[I[b+1]])
        elif b in(13,14,17,18):F=arc(np.array([0,-1.,0]),off[I[b+1]])
        elif b in(15,19):d=off[I[b+1]]*[1,0,1];F=arc(np.array([0,0,1.]),d) if np.linalg.norm(d)>.1 else F
        o.append(R[:,i]@F)
    return o
M.WHOLE=whole
def style(s,m):return M.features(SRC+'/mocap/%s_%s.bvh'%(s,m),M.A,int(M.cuts[s][m+'_START']),int(M.cuts[s][m+'_STOP']))
def cmu(*w):return [M.features(SRC+'/'+k+'.bvh',M.B,short=True) for k in w]
D=style('Zombie','ID');i=np.linspace(40,40+int(7/D['dt']),M.N+1).astype(int);V=D['V'][i];q=M.m2q(D['Q'][i]).reshape(M.N+1,-1,4);V,q=M.close(V,q,.5*(V[0]+V[-1]),q[0].copy());M.gaits.append(('sway',7.,np.zeros(3),[(V[:-1],q[:-1])]*4))
M.gait('shuffle',[style('Zombie','FW')],80);M.gait('hurry',[style('Zombie','FR')],92)
M.gait('jog',cmu('cmu/16_35','cmu/16_36','cmu/35_17','cmu/104_04'),2.95/.87,both=True)
M.gait('run',cmu(*['cmu/09_%02d'%i for i in range(1,12)],'cmu/35_19','cmu/35_21','cmu/35_22','cmu/35_24','cmu/35_26'),3.65/.87,both=True)
M.gait('sprint',cmu('cmu/16_45','cmu/16_46','cmu/16_55','cmu/104_37','cmu/104_48'),4.4/.87,both=True)
with open(OUT,'wb') as f:
    f.write(struct.pack('<4sIII',b'MOV2',len(M.gaits),4,M.N))
    for n,T,v,K in M.gaits:
        low=min(min(V[:,2,1].min(),V[:,5,1].min()) for V,q in K);f.write(struct.pack('<16sf3f',n.encode(),T,*v))
        for V,q in K:clear=np.minimum(V[:,2,1],V[:,5,1])-low;f.write(np.concatenate([V[:,0],clear[:,None],q.reshape(M.N,-1)],1).astype('<f4').tobytes())
        print(n,'%.2f m/s  %.2fs  clearance up to %.2f'%(np.linalg.norm(v)*.87,T,max((np.minimum(V[:,2,1],V[:,5,1])-low).max() for V,q in K)),q.shape)
print('SIZE',os.path.getsize(OUT))
