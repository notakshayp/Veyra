"""Packs the recorded voices into assets/horde/voices.bin.  SRC=folder blender -b --python tools/armed/voices.py
SRC/voices/x/zombies holds zombie-1.wav to zombie-24.wav (Zombies Sound Pack by artisticdude, CC0). Needs ffmpeg."""
import os,subprocess,struct,numpy as np
SRC=os.environ['SRC']+'/voices/x/zombies/zombie-%d.wav';OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../assets/horde/voices.bin')
SETS=[[15,16,17,18,19,20,21,23],[8,9,10,11,12,13,14],[1,2,3,4,5,6,7,22,24]] # groans, snarls, cries
with open(OUT,'wb') as f:
    f.write(struct.pack('<4sI',b'VOX1',len(SETS)))
    for s in SETS:
        f.write(struct.pack('<I',len(s)))
        for k in s:
            a=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',SRC%k,'-ac','1','-ar','48000','-f','f32le','-'],capture_output=True,check=True).stdout,'<f4').copy();e=np.abs(a)>.012;i=np.where(e)[0];a=a[max(0,i[0]-200):i[-1]+1500];n=min(len(a)//6,1800);a[-n:]*=np.linspace(1,0,n);a[:120]*=np.linspace(0,1,120)
            a*=.20/max(np.sqrt((a**2).mean()),1e-6);a=np.tanh(a/.8)*.8;f.write(struct.pack('<I',len(a))+np.round(a*32000).astype('<i2').tobytes())
print('SIZE',os.path.getsize(OUT))
