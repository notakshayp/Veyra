from pathlib import Path
from html import escape
import subprocess,re,base64,json
B=Path('build/v2')
F=B/'final'
report=Path('../../outputs/Veyra-0.2-Fieldbook.html')
def uri(file,t='image/jpeg'):
 return 'data:'+t+';base64,'+base64.b64encode(file.read_bytes()).decode()
def still(folder,name,w=1536):
 cache=B/'proof'/f'{folder.name}-{name}-{w}.jpg'
 cache.parent.mkdir(exist_ok=True)
 if not cache.exists() or cache.stat().st_mtime < (folder/(name+'.ppm')).stat().st_mtime:
  subprocess.run(['ffmpeg','-y','-loglevel','error','-i',str(folder/(name+'.ppm')),'-vf',f'scale={w}:-2:flags=lanczos','-q:v','2',str(cache)],check=True)
 return uri(cache)
def stats(folder):
 s=(folder/'runtime.log').read_text()
 rows=re.findall(r'Scene (\d) 399 frames at (\d+x\d+), ([.\d]+) fps, median [.\d]+ms p95 ([.\d]+)ms p99 [.\d]+ms worst ([.\d]+)ms .*?GPU median ([.\d]+)ms.*?GL (\d+)\s+stages ms:.*?water ([.\d]+)',s)
 assert [r[0] for r in rows[-4:]]==list('0123') and all(r[6]=='0' for r in rows[-4:]),folder
 return rows[-4:]
base,bal,fine=[stats(f) for f in (Path('build/after'),F,B/'quality')]
long=re.search(r'Continuous .*', (F/'runtime.log').read_text())[0]
assert 'GL 0' in long
names=['Headland','Woodland','Rain on the strand','Tarn']
grid=''
for prev,cur,hi in zip(base,bal,fine):
 grid+='<tr>'+''.join(f'<td>{c}</td>' for c in [names[int(cur[0])],prev[2],cur[2],hi[2],cur[3],cur[4],cur[5],prev[7]+' → '+cur[7]])+'</tr>'
s='''<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Veyra · Fieldbook 02</title>
<style>
*{box-sizing:border-box}html{scroll-behavior:smooth}body{background:#f5f4ec;color:#182f2c;margin:0;font:17px/1.59 -apple-system,BlinkMacSystemFont,Arial,sans-serif}nav,main,.in{width:min(1130px,90vw);margin:auto}nav,.row,.tags,.pair,.tabs{display:flex;align-items:center;gap:18px;flex-wrap:wrap}nav{justify-content:space-between;padding:18px 0}a{color:inherit;text-decoration-thickness:1px;text-underline-offset:4px}nav a{text-decoration:none}nav a:hover{text-decoration:underline}nav b{margin-right:auto}header{height:min(75vh,790px);min-height:360px;position:relative;display:flex;align-items:flex-end;overflow:hidden;color:white;background:#23483d}header img{width:100%;height:100%;object-fit:cover;position:absolute;inset:0}header:after{content:'';position:absolute;inset:0;background:linear-gradient(0deg,#071e21bf,transparent 60%)}.in{position:relative;z-index:2;margin:0 auto 3.6vw}small,nav,.tag,figcaption,th,summary,label{font:12px/1.6 ui-monospace,Menlo,monospace;letter-spacing:.07em;text-transform:uppercase}h1,h2,h3{font:normal clamp(40px,5vw,72px)/1.04 Georgia,serif;letter-spacing:-.047em;margin:14px 0}h1{font-size:clamp(82px,12vw,156px);margin:0}h3{font-size:30px;letter-spacing:-.025em}p{max-width:770px}section{margin:66px 0;padding-top:22px;border-top:1px solid #8eaaa1}small{color:#3c675a}header small{color:inherit}.row{align-items:flex-start}.row>*{flex:1 1 320px}figure{margin:18px 0}video,.still,img{display:block;width:100%;border-radius:2px}figcaption{color:#556c64;margin:12px 0;letter-spacing:.025em;text-transform:none}button{border:1px solid #9fb1a7;color:inherit;background:none;padding:9px 16px;font-size:15px;cursor:pointer;border-radius:30px}button.on,button:hover{color:white;background:#23483d;border-color:#23483d}.tabs{gap:8px;margin:22px 0}.still{overflow:hidden;aspect-ratio:5/3;position:relative;--cut:44%;background:#274b41}.still img,.still input,.bar{position:absolute;inset:0;height:100%;width:100%}.still img{object-fit:cover}.still .older{clip-path:inset(0 calc(100% - var(--cut)) 0 0)}.bar{pointer-events:none;left:var(--cut);width:2px;background:white}.bar:after{content:'↔';background:white;color:#1a443b;position:absolute;top:50%;left:50%;width:40px;height:40px;border-radius:50%;transform:translate(-50%,-50%);text-align:center;line-height:40px}.still input{opacity:0;z-index:4;cursor:ew-resize;margin:0}.still:focus-within{outline:3px solid #aa5d2b}.tag{position:absolute;top:16px;color:white;background:#0e221fb8;padding:6px 12px}.tag:first-of-type{left:16px}.tag:last-of-type{right:16px}article{padding:20px 0;display:grid;grid-template-columns:1fr 2fr;gap:30px;border-bottom:1px solid #d7dbcd}article p{margin:6px 0}.scroll{overflow:auto}table{width:100%;border-collapse:collapse;font-size:15px;white-space:nowrap;font-variant-numeric:tabular-nums}td,th{text-align:right;border-bottom:1px solid #c3d0c5;padding:14px 12px}td:first-child,th:first-child{text-align:left}td:nth-child(3),th:nth-child(3){background:#e2ead8}.pair>div{flex:1 1 240px}audio{display:block;width:100%;margin:8px 0 18px}details{border-top:1px solid #bacabf;padding:18px 0}summary{cursor:pointer}pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:13px}footer{padding:34px 0 70px}kbd{background:#dce7d7;border-radius:3px;padding:3px 6px;font-size:14px}strong{font-weight:600}@media(max-width:710px){article{display:block}nav{gap:9px}section{margin:40px 0}body{font-size:16px}.tag{top:6px;padding:4px 7px;font-size:10px}.bar:after{width:28px;height:28px;line-height:28px}}@media(prefers-reduced-motion:reduce){html{scroll-behavior:auto}}
</style></head><body>
<nav><b>The Mountains &nbsp; / &nbsp; Fieldbook 02</b><a href="#walk">Walk</a><a href="#compare">Compare</a><a href="#sound">Listen</a><a href="#log">Phases</a><a href="#numbers">Results</a></nav>'''
s+=f'''<header><img src="{still(F,'coast',1920)}" alt="Late sunlight on the headland above a mountain inlet"><div class="in"><small>Mac prototype 0.2 &nbsp; / &nbsp; 22 December 2026</small><h1>Veyra</h1><div>From the waterline to the ridge.</div></div></header><main>
<section id="walk"><small>01 &nbsp; / &nbsp; In motion</small><h2>Walk into the lake.</h2><p>Press <kbd>3</kbd> and hold <kbd>W</kbd> to head into Mirror Tarn. Hold Shift to move faster. The camera settles just above the surface as the bottom drops away. Turn back toward the reeds to walk out.</p>
<figure><video controls playsinline preload="none" poster="{still(F,'lake')}" src="{uri(B/'reel2/walk.mp4','video/mp4')}"></video><figcaption>00:00 &nbsp; Kestrel Head &nbsp; · &nbsp; 00:10 &nbsp; Mirror Tarn &nbsp; · &nbsp; 00:20 &nbsp; Black Strand</figcaption></figure>
<p>Three ten-second walks recorded directly from the game and its stereo mixer. The capture uses scripted input and a fixed 30 Hz simulation at Balanced quality. Frame timing is measured in separate real-time runs.</p></section>
<section id="compare"><small>02 &nbsp; / &nbsp; Same island · seed 7321</small><h2>Look across the water.</h2><p>Drag the divider or use the arrow keys. The earlier frames come from the previous rendering pass. Each comparison uses the same landmark and approximate time of day. Wind and clouds move between takes.</p><div class="tabs" id="tabs"></div>
<div class="still" id="stage"><img id="newShot" alt="Updated game frame"><img class="older" id="oldShot" alt="Previous game frame"><span class="tag">Earlier</span><span class="tag">0.2</span><div class="bar"></div><input id="split" aria-label="Amount of earlier frame visible" type="range" value="44" min="0" max="100"></div><p id="note" aria-live="polite"></p></section>
<section id="sound"><small>03 &nbsp; / &nbsp; Stereo field recordings</small><h2>Quieter underfoot.</h2><p>Try both meadow clips at the same volume. The recorded footstep layer fell from −40.10 to −51.72 dBFS RMS in this test. The full mix fell by 6.55 dB. Wind, rain and waves continue between steps. There is no music.</p>'''
for track,title in [('meadow','Crossing the meadow'),('water','Entering the tarn'),('shore','At the strand')]:
 s+=f'<h3>{title}</h3><div class="pair">'
 for version,l in [('before','Earlier'),('after','0.2')]:
  s+=f'<div><label>{l} · 14 s<audio controls preload="none" src="{uri(B/("audio/"+track+"-"+version+".mp3"),"audio/mpeg")}"></audio></label></div>'
 s+='</div>'
s+='''<figcaption>Master volume 48% throughout. These offline mixer excerpts have no loudness normalization. The water runs start together, then diverge where the old depth limit stopped the player.</figcaption></section>'''
sections=[
('01','Inspect the baseline','The previous captures showed radial bands on the sea, a checker pattern on cliff faces and a consistent strip of foam. Walking tests also exposed tufts that could start changing height half a metre from the camera. I kept that version for comparison.'),
('02','Rebuild the slopes','Three descending scales of gullies follow the local slope. The actual heights drive feet, shadows and the visible terrain. Rock textures use two differently oriented projections, offset by terrain fields. Snow collects in sheltered folds. No specific real country was modelled.'),
('03','Keep the grass planted','The old Balanced run changed 2,045 in-range tuft records over 192 refresh boundaries on seed 7321. The new replay found zero across 1,728 boundaries on three islands at three settings. Roots now stay put. Full-width blades cover the inner six metres. Farther away the blades gradually narrow. This test catches placement changes, while individual pixels can still shimmer.'),
('04','Open the shoreline','The water now combines a cached wave spectrum at several scales. The reflection pass includes extra space around the image for bent rays. The first swimming capture stretched pebbles into streaks. Tracing the refracted view to the sloping bed and smoothing the small ripples reduced that distortion. Wading and swimming leave short-lived disturbances in the water.'),
('05','Make the light travel','The sky and terrain share a moving cloud field. The amount of haze depends on the heights at both ends of the sight line, so a high ridge can stay clear above a misty valley. The forest has more branches, less uniform needle coverage and smaller trees near the treeline.'),
('06','Listen while moving','I compared the same meadow walk before and after softening the recorded brush and wind. At full swim depth the shoes stop and short pieces of a real lake recording follow movement. The pause and stop tests checked that new splashes cease.'),
('07','Check the way back','Erosion stranded one starting point on a ledge. Both ridge starts now use connected terrain. The simulation passed 60 walks, 18 swims out and back, three high climbs, plus dry and swimming save checks. At 20, 60 and 120 Hz, all swim trials returned within 15 cm of their starting positions.'),
('08','Measure the Mac','The native test harness sampled both graphics settings, changing weather and moving views. The first profiling run queried unused timer slots. I fixed that startup error and checked the final graphics logs. Windows work remains paused.')]
s+='<section id="log"><small>04 &nbsp; / &nbsp; Work log</small><h2>What changed and why.</h2>'
for i,h,p in sections:s+=f'<article><div><small>Phase {i}</small><h3>{h}</h3></div><p>{p}</p></article>'
s+=f'''</section><section><small>05 &nbsp; / &nbsp; On foot</small><h2>A way up.</h2><p>Press <kbd>5</kbd> to start at The Divide. Open <kbd>M</kbd> and follow the red line. <kbd>G</kbd> switches between the island and 840 metres around you. The close view has 20 m contour lines. Angle across a slope when it gets steep. A head-on cliff can still stop you.</p>
<div class="row"><figure><img src="{still(F,'mapui',1280)}" alt="Relief map of the island with a possible climb from point five"><figcaption>The square marks the end of the ridge route.</figcaption></figure><figure><img src="{still(F,'ridgeMap',1280)}" alt="Zoomed contour map at The Divide"><figcaption>Closer contours indicate steeper ground.</figcaption></figure></div><p>Following the map route with simulated forward input and turns reached 765 m, 751 m and 809 m on seeds 7321, 42 and 420. These are accessible ridges. The highest summits have no guarantee of a walkable approach.</p></section>
<section id="numbers"><small>06 &nbsp; / &nbsp; Apple M5 · 2560 × 1536 window</small><h2>On the laptop.</h2><p>Each row covers 399 moving frames per setting. Balanced renders at 1460 × 876 internally. Fine renders at 2180 × 1308. Frame times below are in milliseconds. A single 60 Hz refresh lasts 16.67 ms.</p><div class="scroll"><table><thead><tr><th>Location</th><th>Prior fps</th><th>Balanced fps</th><th>Fine fps</th><th>p95</th><th>Worst</th><th>GPU median</th><th>Water + rain</th></tr></thead><tbody>{grid}</tbody></table></div><figcaption>Time columns use Balanced. The last column shows mean GPU stage time before and after. The table uses the complete second Fine run. During the first run the display switched off for 19 seconds and the tarn sample fell to 15.89 fps. The source archive preserves both runs. The slowest frame in the repeat took 45.01 ms. The earlier build stopped at the depth barrier. Its camera path diverges where the new build enters deeper water.</figcaption>
<h3>Longer walk</h3><pre>{escape(long)}</pre><p>This run moves from changing conditions into rain and then clear skies. It measures application frame intervals. Isolated misses remain. Battery life and sustained thermal performance have not been measured.</p>
<h3>Where the illusion breaks</h3><p>Some pine crowns still show their layered branches up close. Small blades can shimmer in motion. Only one water level receives the full reflected landscape at a time, and the surface does not support diving or curling breakers. The islands have finite edges.</p><p><strong>Next visual work</strong> would focus on branch silhouettes, continuity between distant trees and ground cover, and motion stability on fine foliage. Reuse these walks to check each change.</p></section>'''
shots=[('coast','Headland','Look for the parallel bands below the left shore and the repeating rows on the cliff at right.'),('lake','Tarn','Compare the centre of the cliff, the reflected slopes and the foreground reed tips.'),('forest','Woodland','Look through the lower boughs. The forest floor receives more light, although the needle sprays still reveal some broad shapes.'),('beach','Strand','Check the foam around the rocks and how the cliffs break into the shallow water.'),('rain','Rain','Look for layers of mist and the way the puddles catch the sky.'),('dawn','Dawn','Compare the warm light on the water and the shaded face of the cliff. The ridge now blocks direct sun glints.'),('night','Night','Stars and drifting clouds share the sky. Watch the depth of the silhouettes.')]
pics=[[title,note,still(Path('build/after'),tag),still(F,tag)] for tag,title,note in shots]
refs=[
('SideFX · Terrain workflow','https://www.sidefx.com/docs/houdini/model/terrain_workflow.html'),
('Giliam de Carpentier · Directional noise and gullies','https://www.decarpentier.nl/scape-brush-pipeline'),
('JCGT · Randomized texture tiling','https://jcgt.org/published/0011/03/05/'),
('GPU Gems · Effective water simulation','https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models'),
('GPU Gems 2 · Reflection and refraction','https://developer.nvidia.com/gpugems/gpugems2/part-ii-shading-lighting-and-shadows/chapter-19-generic-refraction-simulation'),
('GPU Gems 3 · Vegetation motion and shading','https://developer.nvidia.com/gpugems/gpugems3/part-iii-rendering/chapter-16-vegetation-procedural-animation-and-shading-crysis'),
('SIGGRAPH · Real-time atmosphere and height fog','https://advances.realtimerendering.com/s2006/Wenzel-Real-time_Atmospheric_Effects_in_Games.pdf'),
('Guerrilla · Atmospheric lighting in Decima','https://www.guerrilla-games.com/media/News/Files/DecimaSiggraph2017.pdf'),
('USGS · Contour intervals','https://pubs.usgs.gov/publication/fs03501'),
('Epic · Walkable slopes','https://dev.epicgames.com/documentation/en-us/unreal-engine/walkable-slope-in-unreal-engine'),
('Berklee · Interactive soundscapes','https://online.berklee.edu/takenote/how-to-make-your-interactive-game-soundscapes-come-alive/')]
s+='<footer><details><summary>Research and technical references</summary>'+''.join(f'<p><a href="{url}" target="_blank" rel="noopener">{title} ↗</a></p>' for title,url in refs)+'</details><details><summary>Recordings, licence links and materials</summary><pre>'
for f in ['field/credits.txt','field/boots-credits.txt','Surfaces.txt']:s+=escape(Path('assets',f).read_text())+'\n'
s+='''Water displacement also uses short portions of the lake recording. The playback excerpts are edited stereo game mixes.</pre></details><p>Veyra &nbsp; · &nbsp; 0.2 &nbsp; / &nbsp; Offline fieldbook</p></footer></main><script>const photos='''+json.dumps(pics)+''';
const get=id=>document.getElementById(id);
photos.forEach(([label,note,oldShot,newShot],i)=>{
 const b=document.createElement('button');b.textContent=label;
 b.onclick=()=>{for(let z of get('tabs').children){z.classList.toggle('on',z===b);z.setAttribute('aria-pressed',z===b?'true':'false')}
 get('oldShot').src=oldShot;get('newShot').src=newShot;get('note').textContent=note;};
 get('tabs').append(b);if(!i)b.click();
});
get('split').oninput=e=>get('stage').style.setProperty('--cut',e.target.value+'%');
document.addEventListener('play',e=>{for(let a of document.querySelectorAll('audio,video'))if(a!==e.target)a.pause()},true)
</script></body></html>'''
assert len(pics)==7 and s.count('data:audio/mpeg')==6
report.write_text(s)
Path('../../Veyra-Live.html').write_text(s)
print(report,report.stat().st_size)

