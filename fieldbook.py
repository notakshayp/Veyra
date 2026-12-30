"""Recreate the offline comparison from two native builds on Apple silicon."""
from pathlib import Path
from html import escape
import base64, subprocess, sys

root = Path(__file__).resolve().parent
base = root/'build'/'fieldbook'/'original'
stops = ('overlook,inversion,lake,forest,dry,beach,coast,pass,scar,dawn,'
         'falls,curtain,raven,mouth,well,pool,fallsWide,ravenArch,'
         'lampBeach,lampWood,lampRidge,lampFog,lampRain,ridgeMap,veilMap')
options = ['--size','1920x1080','--quality','2','--settle','14','--shots',stops,
           '--view','detail:-1044,805,.35,-.85,13.5,1,.2',
           '--view','shelf:-1460,-66,-.72,.148,15.6,1,.17',
           '--view','arch:-281,85,.70,.18,15.6,1,.17']
extra = ',grottoOff,grotto,darkRidge,spurMap'
def prepare():
    # Only the camera harness gets a patch. Baseline game code and assets stay intact.
    base.mkdir(parents=True,exist_ok=True)
    archive=subprocess.Popen(['git','archive','v0.6.2'],stdout=subprocess.PIPE,cwd=root)
    subprocess.run(['tar','-xf','-'],stdin=archive.stdout,cwd=base,check=True)
    if archive.wait(): raise SystemExit('Could not export v0.6.2')
    after=(root/'shot.mm').read_text()
    poses=after[after.index(' else if(n=="overlook"'):after.index(' else if(n=="lampWood"')]
    poses=poses.replace('visitOverlook();','p.x=-824;p.z=-840;p.yaw=-2.639f;p.pitch=-.47f;resetMotion();')
    poses=poses.replace('visitHollow(n=="raven"||n=="ravenArch");',
        'bool second=n=="raven"||n=="ravenArch";p.x=second?-274:-1466;p.z=second?80:-80;p.yaw=second?.60f:-.60f;p.pitch=second?.055f:.19f;')
    poses=poses.replace('hollows::run(0,41)','-2.96f')
    src=base/'shot.mm'
    code=src.read_text()
    j=code.index(' else if(n=="lampWood"')
    src.write_text(code[:j]+poses+code[j:])

def args(current):
    a=options.copy()
    if current:
        a[a.index(stops)]+=extra
        a.append('--selftest')
    return a

def capture():
    prepare()
    for current,tree,folder in ((False,base,'before'),(True,root,'after')):
        subprocess.run(['sh','shot.sh',str(base.parent/folder),*args(current)],cwd=tree,check=True)

def sound_samples():
    import io, wave
    bank={}
    for tree in [base,root]:
        exe=base.parent/'listen'
        subprocess.run(['clang++','-O3','-std=c++17','-ffp-contract=off','-I',str(tree),str(root/'listen.cpp'),'-o',str(exe)],check=True)
        for i,name in enumerate(['falls','well']):
            raw=base.parent/'listen.pcm'
            subprocess.run([str(exe),str(i),str(raw)],cwd=tree,check=True)
            buf=io.BytesIO()
            with wave.open(buf,'wb') as a:
                a.setparams((2,2,48000,0,'NONE','none'))
                a.writeframes(raw.read_bytes())
            bank.setdefault(name,[]).append(base64.b64encode(buf.getvalue()).decode())
    return bank

# Scene key, shortcut, title, field note. Grotto compares two states of 0.8.
scenes=[
 ('overlook','7','Above Mirror Tarn','Look for the dark fingers of woodland below the snow. A short spur takes you beyond the marked summit to a clear view of the lake.'),
 ('inversion','7','Cloud below the ridge','At first light, low cloud gathers in the basin. The wind pulls gaps through it, so the shoreline comes and goes while you stand still.'),
 ('scar','6','A broken shoreline','West Scar faces the new headland and islands. On a clear day you can trace the route from the treeline down to the water.'),
 ('lake','3','At the waterline','The new contour of Mirror Tarn also changes what you see from the bank. Follow the shore towards the north and listen for falling water.'),
 ('coast','1','The headland','Flowers grow in loose clusters on exposed slopes. Watch the air above the cliffs for seabirds that bank, glide and beat their wings in short bursts.'),
 ('forest','4','Under the canopy','Juniper Wood has more ferns in patches of shelter. Look past the first trunks for the gaps between one group of trees and the next.'),
 ('detail','4 + Z','A closer look','Zoom towards the forest floor. Fine grain breaks up the soil between the fronds, and flecks of ochre lichen interrupt the moss on larger stones.'),
 ('falls','8','Veil Falls','A 17-metre fall drops over a rock shelf. Approach on the right bank and follow the spray into the opening. Turn your head and the sound shifts between your ears.'),
 ('curtain','8','Behind the water','Step just inside and turn back. Separate streams stretch into the pool, with drifting mist over the point of impact.'),
 ('well','8','A break in the roof','Keep walking until a strip of daylight cuts across the passage. The wind falls away under stone. Listen for droplets in the quiet.'),
 ('raven','9','Raven Hollow','A second passage opens by the fjord. Both routes go around a pillar of rock, cross an open section and come back together before the far exit.'),
 ('grotto','8 + L','One pool of light','In this pair, both pictures are from 0.8. The lamp picks out the wet floor while the bend beyond it stays dark. The sunlit opening is your way out.'),
 ('lampWood','4 + L','Night in the wood','The old build already had a lamp. The revised beam has a near spill, a softer edge and a defined end. Compare the pine boughs with the hillside behind them.'),
 ('lampBeach','2 + L','Where the light stops','The rock at your feet catches the light. The opposite headland and clear sky stay outside its reach. The beam fades to zero by 38 metres in clear air.'),
 ('lampFog','4 + C','Into the mist','Thick fog shortens the throw to 17.1 metres. Heavy rain cuts it to 24.32 metres, and underwater the beam reaches 8 metres.'),
 ('veilMap','M + G','Find the new routes','Press M for the map, then G to zoom. Use 7, 8 or 9 to reach an overlook or cave entrance directly. Click a marker to travel there.'),
 ('ridgeMap','5 + M','The last 121 metres','On island 7321, the optional spur takes you from the summit to the overlook. The other two islands have their own paths, chosen to follow walkable slopes.')
]
header="""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Veyra · Island fieldbook 08</title>
<style>
:root{--paper:#f5f3eb;--ink:#172f29;--muted:#53655b;--line:#c8cec1;--accent:#bc4d2a;--lime:#dae893;--measure:1260px}
*{box-sizing:border-box}html{scroll-padding-top:82px}body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.58 -apple-system,BlinkMacSystemFont,'Helvetica Neue',sans-serif;font-variant-numeric:tabular-nums}a{color:inherit;text-decoration:none}a:hover{text-decoration:underline}
.wrap,main,footer{width:min(92%,var(--measure));margin:auto}nav{position:sticky;top:0;z-index:8;background:var(--paper);border-bottom:1px solid var(--line)}nav .wrap,nav div,.tools,.seg,.key,.bar{display:flex;align-items:center}nav .wrap{min-height:58px;justify-content:space-between;gap:18px}nav div{gap:clamp(13px,2vw,30px)}nav a{font-size:14px}nav .brand{font:27px Georgia,serif;letter-spacing:-1px;display:flex;gap:9px;align-items:center}.brand svg{width:40px}
.mono,.stamp,kbd,.idx,.badge{font:500 12px/1.45 'SFMono-Regular',Menlo,monospace;letter-spacing:.095em;text-transform:uppercase}.stamp,.idx{color:var(--accent)}.intro{display:grid;grid-template-columns:1.1fr 1fr;align-items:end;gap:32px;margin:clamp(36px,6vw,85px) 0 36px}
h1,h2,h3,p{margin:0}h1,h2,h3{font-family:Georgia,'Times New Roman',serif;font-weight:400;text-wrap:balance}h1{font-size:clamp(65px,8.7vw,140px);letter-spacing:-.068em;line-height:.97;margin:15px 0 0 -4px}h1 i{font-weight:400;color:#547268}h2{font-size:clamp(28px,3vw,46px);letter-spacing:-.038em;line-height:1.12}h3{font-size:30px;letter-spacing:-.035em}.intro p{font-size:clamp(16px,1.45vw,21px);max-width:50ch;color:var(--muted);margin-bottom:14px}.intro a{display:inline-block;font-size:14px;border-bottom:1px solid}
.bar{gap:20px;justify-content:space-between;flex-wrap:wrap;padding:15px 0;border-top:1px solid var(--line);color:var(--muted)}.key{gap:8px}kbd{border:1px solid #aeb9ad;border-radius:5px;padding:3px 7px;background:#faf9f4;white-space:nowrap;color:var(--ink);letter-spacing:0}
article{margin:0 0 clamp(36px,6vw,94px);position:relative;scroll-margin-top:16px}article+article{border-top:1px solid var(--line);padding-top:30px}.cap{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1.1fr);align-items:center;gap:32px;margin-bottom:20px}.cap p{color:var(--muted);max-width:65ch}.idx{display:flex;align-items:center;gap:13px;margin-bottom:8px}
figure{margin:0;position:relative;--cut:50%;--zoom:1}.frame{position:relative;isolation:isolate;aspect-ratio:16/9;overflow:hidden;background:#122725;border-radius:6px;touch-action:pan-y;user-select:none;-webkit-user-select:none;cursor:ew-resize}.frame img,.early,.frame input{position:absolute;inset:0;width:100%;height:100%;display:block;margin:0;object-fit:cover}.frame img{transform-origin:var(--x,50%) var(--y,50%);transform:scale(var(--zoom));pointer-events:none}.early{clip-path:inset(0 calc(100% - var(--cut)) 0 0)}.frame input{opacity:0;z-index:4;cursor:ew-resize;touch-action:pan-y}.frame:has(input:focus-visible){outline:3px solid var(--accent);outline-offset:3px}
.badge{position:absolute;top:18px;color:white;padding:6px 11px;border-radius:4px;background:#13251fba;backdrop-filter:blur(12px);font-size:11px}.old{left:18px}.new{right:18px}.rail{position:absolute;top:0;bottom:0;left:var(--cut);width:2px;margin-left:-1px;background:white;box-shadow:0 0 8px #0005;pointer-events:none}.handle{width:48px;height:48px;background:var(--paper);box-shadow:0 2px 16px #0005;border-radius:50%;position:absolute;top:50%;left:50%;transform:translate(-50%,-50%);display:grid;place-items:center}.handle svg{width:24px;stroke:var(--ink)}.tools{justify-content:space-between;gap:10px;margin-top:12px}.seg{gap:3px}button{appearance:none;background:transparent;border:1px solid transparent;font:500 14px -apple-system,BlinkMacSystemFont,sans-serif;padding:9px 13px;border-radius:5px;cursor:pointer;color:inherit}button:hover{border-color:#80968b}button[aria-pressed=true],.seg button[aria-pressed=true]:hover{background:var(--ink);color:white}button:focus-visible,a:focus-visible{outline:3px solid var(--accent)}.edge{border-color:var(--line)}
.listen{display:flex;gap:12px;align-items:center;flex-wrap:wrap;margin-top:15px;border-left:2px solid var(--accent);padding-left:15px}.listen p{color:var(--muted);font-size:14px;margin-right:auto}.listen button{border:1px solid var(--line)}.listen button.playing{background:var(--ink);color:white}.listen audio{display:none}
footer{padding:30px 0 55px;border-top:1px solid var(--line)}footer p{color:var(--muted);max-width:85ch;margin:15px 0}footer a{border-bottom:1px solid}.intro .mono{font-size:11px}
figure.big{position:fixed;z-index:10;inset:0;background:#0f1c19;color:white;display:flex;flex-direction:column;align-items:center;justify-content:center;padding:2vh 1vw;--ink:#e2eca9}figure.big .frame,figure.big .tools{width:min(98vw,151vh)}figure.big .frame{border-radius:0}figure.big button[aria-pressed=true]{background:var(--lime);color:#142922}figure.big .handle svg{stroke:#142922}body:has(.big){overflow:hidden}
@media(max-width:720px){.intro,.cap{grid-template-columns:1fr;gap:15px}.intro{margin:34px 0 19px}nav .brand svg{display:none}nav .brand{font-size:23px}nav a{font-size:12px}.wrap,main,footer{width:93%}.mono,.stamp,.idx{font-size:10px}.handle{width:35px;height:35px}.handle svg{width:20px}.badge{font-size:9px;top:8px;padding:4px 6px}.old{left:8px}.new{right:8px}.cap p{font-size:15px}.bar{gap:8px}.tools,.seg{gap:1px}button{font-size:12px;padding:9px 7px}.listen{gap:8px}.listen p{width:100%}nav .wrap{gap:8px}nav div{gap:10px}h1{font-size:clamp(54px,14vw,87px)}.intro p{margin-bottom:5px}}
</style></head><body id="top">
<nav><div class="wrap"><a class="brand" href="#top"><svg viewBox="0 0 44 24" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M1 21 15 5l6 6L29 2l14 19H1ZM11 21l10-10 8 10M6 21l9-10 3 3m6-6 5 5 4-5"/></svg>Veyra</a>
<div><a href="#overlook">Ridge</a><a href="#forest">Woods</a><a href="#falls">Caves</a><a href="#grotto">Light</a><a href="#veilMap">Map</a></div></div></nav>
<main>
<header class="intro"><div><div class="stamp">Island fieldbook &nbsp; / &nbsp; 08 &nbsp; · &nbsp; 23 Dec 2026</div><h1>Above <i>&amp;</i> below</h1></div>
<div><p>Start at the summit. Find the lake through the cloud, then follow the sound of water under the mountain.</p><a href="#falls">Go straight to Veil Falls &nbsp; ↓</a></div></header>
<div class="bar mono"><span>Veyra &nbsp; 0.6.2 → 0.8.0 &nbsp; / &nbsp; Island 7321</span><span>Drag across any view &nbsp; ↔ &nbsp; or use the arrow keys</span></div>
"""
footer="""
</main><footer><h3>How to read these views</h3>
<p>The native Mac renderer drew both sides at 1920 × 1080 on Fine, saved here at 1600 × 900. Both builds use the same island seed, horizontal position, viewing direction, time of day and weather settings. Camera height follows each surface. Where the lake has become a bank, or a hill now has a tunnel, the horizon can shift.</p>
<p>Sixteen pairs compare the original 0.6.2 build with 0.8.0. The lamp switch inside the new passage compares two 0.8.0 frames. The sound clips use the game’s stereo mix at the falls and inside the first tunnel. Both versions use the same volume setting. The new passage gets very quiet.</p>
<p>The route tests walked 60 existing routes and both forks of each cave on three islands. This pass focuses on exploring the environment. The story and creature are still ahead.</p>
<a href="#top">Back to the summit ↑</a></footer>
<script>
const all=(s,p=document)=>Array.from(p.querySelectorAll(s))
let expanded
for(const f of all('figure')){
 const q=s=>f.querySelector(s),slider=q('input'),frame=q('.frame')
 function set(value){
  slider.value=value
  const v=Number(slider.value)
  f.style.setProperty('--cut',v+'%')
  q('.old').hidden=v<19
  q('.new').hidden=v>81
  q('.rail').hidden=v===0||v===100
  all('[data-cut]',f).forEach(b=>b.setAttribute('aria-pressed',Number(b.dataset.cut)===v))
  slider.setAttribute('aria-valuetext',v+'% '+q('.old').textContent+', '+(100-v)+'% '+q('.new').textContent)
 }
 set(slider.value)
 slider.addEventListener('input',()=>set(slider.value))
 all('[data-cut]',f).forEach(b=>b.onclick=()=>set(b.dataset.cut))
 const zoom=q('.zoom'),expand=q('.expand')
 zoom.onclick=()=>{
  const on=zoom.getAttribute('aria-pressed')!=='true'
  zoom.setAttribute('aria-pressed',on)
  f.style.setProperty('--zoom',on?2:1)
  f.style.setProperty('--x','50%')
  f.style.setProperty('--y','50%')
 }
 frame.addEventListener('pointermove',e=>{
  if(zoom.getAttribute('aria-pressed')!=='true'||e.buttons)return
  const r=frame.getBoundingClientRect()
  f.style.setProperty('--x',100*(e.clientX-r.left)/r.width+'%')
  f.style.setProperty('--y',100*(e.clientY-r.top)/r.height+'%')
 })
 expand.onclick=()=>{
  const active=f.classList.toggle('big')
  expanded=active?f:null
  expand.textContent=active?'Close ×':'Expand'
  expand.setAttribute('aria-expanded',active)
  ;(active?slider:expand).focus({preventScroll:true})
 }
}
document.addEventListener('keydown',e=>{
 if(!expanded)return
 if(e.key==='Escape')expanded.querySelector('.expand').click()
 if(e.key==='Tab'){
  const list=all('input,button',expanded)
  const next=(list.indexOf(document.activeElement)+(e.shiftKey?-1:1)+list.length)%list.length
  e.preventDefault()
  list[next].focus()
 }
})
for(const b of all('.listen button')){
 const media=b.nextElementSibling
 const reset=()=>{b.textContent='▶ '+b.dataset.label;b.classList.remove('playing');b.setAttribute('aria-pressed','false')}
 media.onended=media.onpause=reset
 b.onclick=async()=>{
  if(!media.paused){media.pause();return}
  all('audio').forEach(a=>a.pause())
  media.currentTime=0
  try{await media.play();b.textContent='Ⅱ Pause';b.classList.add('playing');b.setAttribute('aria-pressed','true')}
  catch(e){b.textContent='Retry audio'}
 }
}
</script></body></html>"""

def make(before,after,destination):
    sounds=sound_samples()
    def jpg(folder,key):
        content=(folder/(key+'.jpg')).read_bytes()
        assert content.startswith(b'\xff\xd8') and content.endswith(b'\xff\xd9')
        return 'data:image/jpeg;base64,'+base64.b64encode(content).decode()
    with destination.open('w',encoding='utf-8') as page:
        page.write(header)
        for num,(key,shortcut,title,caption) in enumerate(scenes,1):
            lamp=key=='grotto'
            a,b=('Lamp off','Lamp on') if lamp else ('Before','After')
            early=jpg(after,'grottoOff') if lamp else jpg(before,key)
            late=jpg(after,key)
            title=escape(title)
            page.write(f"""
<article id="{key}"><div class="cap">
<div><div class="idx">{num:02} / {len(scenes)} <kbd>{shortcut}</kbd></div><h2>{title}</h2></div>
<p>{escape(caption)}</p></div>
<figure aria-label="{title}"><div class="frame">
<img draggable="false" src="{late}" alt="{title} · {b}">
<div class="early"><img draggable="false" src="{early}" alt="{title} · {a}"></div>
<span class="badge old">{a}</span><span class="badge new">{b}</span>
<div class="rail"><div class="handle"><svg viewBox="0 0 28 20" fill="none" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M9 4 3 10l6 6m10-12 6 6-6 6"/></svg></div></div>
<input type="range" min="0" max="100" step="0.5" value="50" aria-label="Compare {title}"></div>
<div class="tools"><div class="seg">
<button data-cut="100">{a}</button><button data-cut="50">Split</button><button data-cut="0">{b}</button>
</div><div class="seg"><button aria-pressed="false" class="zoom" title="Move the pointer to inspect a detail">2×</button>
<button aria-expanded="false" class="expand edge">Expand</button></div></div></figure>""")
            if key in sounds:
                label='At the pool' if key=='falls' else 'Inside the first tunnel'
                page.write(f'<div class="listen"><p>{label} &nbsp; · &nbsp; 7 seconds of stereo game audio</p>')
                for text,src in zip(['Before','After'],sounds[key]):
                    page.write(f'<button aria-pressed="false" aria-label="{label}, {text}" data-label="{text}">▶ {text}</button><audio preload="none" src="data:audio/wav;base64,{src}"></audio>')
                page.write('</div>')
            page.write('</article>')
        page.write(footer)
    print(destination,destination.stat().st_size)

if __name__=='__main__':
    if len(sys.argv)==1:
        capture()
        make(base.parent/'before',base.parent/'after',root/'build'/'Veyra-0.8-Fieldbook.html')
    elif len(sys.argv)==4:
        make(*(Path(s) for s in sys.argv[1:]))
    else:
        sys.exit('python3 fieldbook.py [original-directory updated-directory output.html]')
