#!/usr/bin/env python3
"""Slice the studio reels into mono 48 kHz PCM using cue times and quiet boundaries.
Run from the source root with a private JSON mapping of reel names to WAV paths.
The public cue sheet carries only timing, never local paths or account data.
"""
import argparse, array, json, math, re, subprocess, wave
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
HZ=48000
def load(name):
    raw=subprocess.check_output(['ffmpeg','-v','error','-i',str(name),'-f','s16le','-ac','1','-ar',str(HZ),'-'])
    return array.array("h",raw)

def write(folder,key,raw):
    folder.mkdir(parents=True,exist_ok=True)
    with wave.open(str(folder/(key+'.wav')),'wb') as f:
        f.setparams((1,2,HZ,0,'NONE','not compressed'))
        f.writeframes(raw.tobytes())

def rms(buf):
    return math.sqrt(sum(x*x for x in buf)/max(1,len(buf)))
def extract(samples,labels,speech):
    # 10 ms RMS, smoothed over either side of a prospective cut.
    chunk=480
    energy=[rms(samples[j:j+chunk]) for j in range(0,len(samples),chunk)]
    def boundary(k):
        mid=round((labels[k][2]+labels[k+1][1])*50)
        reach=57 if speech else 21
        def penalty(i):
            n=6 if speech else 3
            return rms(energy[i-n:i+n])+abs(i-mid)*.9
        return min(range(max(1,mid-reach),min(len(energy)-1,mid+reach)),key=penalty)
    edges=[0]+[boundary(k) for k in range(len(labels)-1)]+[len(energy)]
    for k,(key,start,end) in enumerate(labels):
        a,b=edges[k:k+2]
        level=sorted(energy[a:b])
        if not level or level[-1]<18:
            print(key,'EMPTY')
            continue
        ref=level[int(len(level)*.90)]
        threshold=max(10,ref*.028,level[-1]*.012)
        nz=[j for j in range(a,b) if energy[j]>threshold]
        if not nz:
            print(key,'EMPTY')
            continue
        lo,hi=max(a,nz[0]-(8 if speech else 2)),min(b,nz[-1]+(15 if speech else 6))
        data=samples[lo*chunk:hi*chunk]
        top=max(map(abs,data))
        gain=min(12,26000/max(1,top),(4600 if speech else 5600)/max(1,ref))
        mean=sum(data)//len(data)
        fade=290 if speech else 55
        for i,x in enumerate(data):
            data[i]=int(max(-31000,min(31000,(x-mean)*gain*min(1,i/fade,(len(data)-1-i)/(fade*3)))))
        # Flag unlikely alignment, including heads or tails touching the cut.
        warn=(lo==a and energy[lo]>threshold*1.5) or (hi==b and energy[hi-1]>threshold*1.5)
        warn|=speech and (len(data)/HZ<(end-start)*.43 or (hi-lo)>(end-start+.84)*100)
        print('%-12s %7.2f %7.2f %6.2f %5.2f %s'%(key,lo/100,hi/100,len(data)/HZ,gain,'CHECK' if warn else ''))
        yield key,data
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('mapping',type=Path)
    p.add_argument('--output',type=Path,default=ROOT/'build'/'session')
    a=p.parse_args()
    reels=json.loads(a.mapping.read_text())
    sheet=json.loads(Path(__file__).with_name('takes.json').read_text())
    approved=set(re.findall(r'\{"(\w+)","?\'[RFX]\'', (ROOT/'src'/'raid'/'script.h').read_text()))
    for name,path in reels.items():
        dialogue=name in ('Rao1','Finch','Stone','FinchPickups','FinchDramatic','RaoDramatic')
        samples=load(path)
        if name=='FinchPickups': samples=samples[:HZ*15]
        for key,data in extract(samples,sheet[name],dialogue):
            if key=='skip' or (name=='Finch' and key in ('boat4','after2','after4')): continue
            if name=='fx' and key in ('pump','shell','seam','key'): continue
            if name=='field' and key in ('flyL','barewater','bootwater'): continue
            if key=='flesh': data=data[:int(HZ*.63)]
            if key=='distant': data=data[:int(HZ*5.7)]
            if dialogue: assert key in approved,key
            write(a.output/('radio' if dialogue else 'foley'),key,data)
