"""Build the 0.9 fieldbook from matched captures of v0.8.0 and this tree.

python3 fieldbook09.py CAPTURES OUTPUT.html
CAPTURES holds before/, after/ and iter/ JPEGs and au/ clips, made with
shot.mm --view and listen.cpp. Page design and controls come from fieldbook.py.
"""
import base64,sys
from html import escape
from pathlib import Path
import fieldbook as old
B,A='before','after'
groups=[
('entrances','The way in',[
 ('mouth','8',(B,'mouth'),(A,'mouth'),'0.8.0','0.9.0','Veil Falls from the right bank','The old roof was a lid laid across a trench. The hill is now solid rock that has broken along its own beds and joints, and the mouth sits back behind the water and the blocks that came off the cliff.'),
 ('near','8',(B,'near'),(A,'near'),'0.8.0','0.9.0','Closer to the mouth','Ledges hold grass and fern where soil could gather. Stain runs straight down. Nothing repeats from one bay of rock to the next.'),
 ('raven','9',(B,'raven'),(A,'raven'),'0.8.0','0.9.0','Raven Hollow, the door','A slit between basalt columns, barely wider than a pair of shoulders. From the usual approach it is easy to miss.'),
 ('ravenWide','9',(B,'ravenWide'),(A,'ravenWide'),'0.8.0','0.9.0','Raven Hollow from the meadow','The flow cooled slowly below and fast above, so straight columns give way to a leaning tangle.'),
 ('ravenTop','',(B,'ravenTop'),(A,'ravenTop'),'0.8.0','0.9.0','Standing on the roof','The same spot in both builds. Before, you stood under a green crust. Now the top of the cave is simply the hill.'),
 ('far','',(B,'far'),(A,'far'),'0.8.0','0.9.0','From across Mirror Tarn','The cliff picks up the colour of the mountain behind it and comes down to the shore at both ends.')]),
('inside','Under the hill',[
 ('ceilingUp','8',(B,'ceilingUp'),(A,'ceilingUp'),'0.8.0','0.9.0','The roof of the great hall','Slabs hang from the beds they belong to, and the gap is where others fell.'),
 ('hall','8',(B,'hall'),(A,'hall'),'0.8.0','0.9.0','Noon in the great hall','The old build had a passage wall here. The shaft leans toward the midday sun, and the light that lands on the floor goes on to light the room.'),
 ('out','8',(B,'out'),(A,'out'),'0.8.0','0.9.0','Looking back to daylight','Darkness follows from how much sky each point can see, traced through the rock. A bend really does shut the light out.'),
 ('wall','8 + L',(B,'wall'),(A,'wall'),'0.8.0','0.9.0','A wall by lamplight','The lamp now throws shadows, and what it cannot see stays dark.'),
 ('floor','8 + L',(B,'floor'),(A,'floor'),'0.8.0','0.9.0','The floor','Grit, silt in the low places, loose stone and chips of the roof.'),
 ('rift','9 + L',(B,'rift'),(A,'rift'),'0.8.0','0.9.0','Inside the rift','Columns, broken joints and rust. The passage divides a few steps further on.'),
 ('exit','',(B,'exit'),(A,'exit'),'0.8.0','0.9.0','The high way out','A climb from the hall ends at a small opening on the hillside. Before, this was open slope.')]),
('water','Falling water',[
 ('source','',(B,'source'),(A,'source'),'0.8.0','0.9.0','Where it begins','A spring at the foot of the mountain. You can follow it all the way down.'),
 ('stream','',(B,'stream'),(A,'stream'),'0.8.0','0.9.0','The stream above the cliff','It divides here. One arm goes over the cliff, the other drops through the broken roof.'),
 ('impact','8',(B,'impact'),(A,'impact'),'0.8.0','0.9.0','Where it lands','Each strand is followed until it meets rock or water, so the ledges really split it. Foam and swell spread unevenly over the pool.'),
 ('ledge','8',(B,'ledge'),(A,'ledge'),'0.8.0','0.9.0','On the ledge beside the fall','Walk on and you are behind it.'),
 ('behind','8',(B,'behind'),(A,'behind'),'0.8.0','0.9.0','From behind the water','Looking out over the tarn through the spray.')]),
('light','Hours and weather',[
 ('dawn','8 + T',(B,'dawn'),(A,'dawn'),'0.8.0','0.9.0','Seven in the morning','Low sun on the cliff while the pool is still in shade.'),
 ('rain','8 + C',(B,'rain'),(A,'rain'),'0.8.0','0.9.0','Heavy rain','The stream swells over a few minutes, and the falls with it.'),
 ('moon','8 + T',(B,'moon'),(A,'moon'),'0.8.0','0.9.0','Half past eleven at night','Only the water finds any moonlight.'),
 ('lampFalls','8 + L',(B,'lampFalls'),(A,'lampFalls'),'0.8.0','0.9.0','The lamp at the falls','Near stone is lit softly. The hill behind it is not.')]),
('found','Places with no before',[
 ('nave','9',(A,'naveLate'),(A,'nave'),'16:30','12:12','The nave of Raven Hollow','For about two hours around noon a blade of sun gets in. For the rest of the day there is almost nothing.'),
 ('hallNight','8 + L',(A,'hallDark'),(A,'hallLamp'),'Lamp off','Lamp on','The great hall at night','Real darkness, and what a headlamp makes of it.'),
 ('boat','',(A,'boatDark'),(A,'boat'),'Lamp off','Lamp on','Beside the black lake','Nobody could have rowed here.'),
 ('swept','',(A,'sweptDark'),(A,'swept'),'Lamp off','Lamp on','A passage','The floor is clear. The stones are all along one side.')]),
('process','How it got here',[
 ('iter1','8',('iter','rock1'),('iter','rock2'),'First try','Second try','Bricks, then bedrock','Every block had been the same size and equally loose. Real cliffs are mostly large clean faces with a few broken zones.'),
 ('iter2','8',('iter','water1'),('iter','final'),'First water','Final','The falls, first and last','The first stream ran out past the cliff into thin air, and the mist was two white balls.'),
 ('iter3','8',('iter','hall1'),(A,'hall'),'First light','Final','The hall, first and last','The turf had been casting a shadow over its own hole, so no sun got in.')]),
('rest','The rest of the island',[
 ('forest','4',(B,'forest'),(A,'forest'),'0.8.0','0.9.0','Juniper Wood','Unchanged on purpose, apart from falling leaves, drips after rain and midges in a warm evening.'),
 ('coast','1',(B,'coast'),(A,'coast'),'0.8.0','0.9.0','Kestrel Head','A check that work under the hills changed nothing out here.')]),
]
clips={'mouth':('bank','On the bank'),'out':('inside','Inside, past the first bend'),'hall':('hall','In the great hall'),'rift':('rift','In the rift')}
def table(rows,head):
    return '<table><thead><tr>'+''.join(f'<th>{h}</th>' for h in head)+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td>{c}</td>' for c in r)+'</tr>' for r in rows)+'</tbody></table>'
def make(src,out,numbers):
    data=lambda p,m:f'data:{m};base64,'+base64.b64encode(p.read_bytes()).decode()
    pic=lambda k:data(src/k[0]/(k[1]+'.jpg'),'image/jpeg')
    h=old.header;i=h.index('<main>')
    top=h[:i].replace('fieldbook 08','fieldbook 09').replace('</style>','table{border-collapse:collapse;width:100%;margin:18px 0 34px;font-size:15px}th,td{text-align:left;padding:9px 14px 9px 0;border-bottom:1px solid var(--line)}th{font-weight:500;color:var(--muted)}.part{margin:clamp(40px,7vw,100px) 0 26px;scroll-margin-top:70px}.notes{max-width:78ch}.notes h3{margin:26px 0 8px}.notes li{margin:7px 0}</style>')
    a=top.index('<div><a href="#overlook">');b=top.index('</div></div></nav>',a)
    top=top[:a]+'<div>'+''.join(f'<a href="#{g}">{t}</a>' for g,t in [('entrances','Entrances'),('inside','Inside'),('water','Water'),('found','Found'),('numbers','Numbers')])+top[b:]
    total=sum(len(g[2]) for g in groups);n=0
    with out.open('w',encoding='utf-8') as f:
        f.write(top+f'''<main><header class="intro"><div><div class="stamp">Island fieldbook &nbsp; / &nbsp; 09 &nbsp; · &nbsp; 23 Dec 2026</div><h1>Into <i>the</i> rock</h1></div>
<div><p>Two caves, dug again as solid rock. Drag any picture to compare version 0.8.0 with 0.9.0 from the same spot, at the same hour, in the same weather.</p><a href="#inside">Go straight under the hill &nbsp; ↓</a></div></header>
<div class="bar mono"><span>Veyra &nbsp; 0.8.0 → 0.9.0 &nbsp; / &nbsp; Island 7321</span><span>Drag across any view &nbsp; ↔ &nbsp; or use the arrow keys</span></div>''')
        for gid,gt,items in groups:
            f.write(f'<h2 class="part" id="{gid}">{gt}</h2>')
            for key,short,x,y,la,lb,title,cap in items:
                n+=1;t=escape(title);k=f' <kbd>{short}</kbd>' if short else ''
                f.write(f'''<article id="{key}"><div class="cap"><div><div class="idx">{n:02} / {total}{k}</div><h2>{t}</h2></div><p>{escape(cap)}</p></div>
<figure aria-label="{t}"><div class="frame"><img draggable="false" src="{pic(y)}" alt="{t} · {lb}"><div class="early"><img draggable="false" src="{pic(x)}" alt="{t} · {la}"></div>
<span class="badge old">{la}</span><span class="badge new">{lb}</span><div class="rail"><div class="handle"><svg viewBox="0 0 28 20" fill="none" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"><path d="M9 4 3 10l6 6m10-12 6 6-6 6"/></svg></div></div>
<input type="range" min="0" max="100" step="0.5" value="50" aria-label="Compare {t}"></div><div class="tools"><div class="seg"><button data-cut="100">{la}</button><button data-cut="50">Split</button><button data-cut="0">{lb}</button></div>
<div class="seg"><button aria-pressed="false" class="zoom" title="Move the pointer to inspect a detail">2×</button><button aria-expanded="false" class="expand edge">Expand</button></div></div></figure>''')
                if key in clips:
                    c,label=clips[key];f.write(f'<div class="listen"><p>{label} &nbsp; · &nbsp; 8 seconds of stereo game audio</p>')
                    for text,v in (('0.8.0','base'),('0.9.0','veyra')):f.write(f'<button aria-pressed="false" aria-label="{label}, {text}" data-label="{text}">▶ {text}</button><audio preload="none" src="{data(src/"au"/f"{v}-{c}.m4a","audio/mp4")}"></audio>')
                    f.write('</div>')
                f.write('</article>')
        f.write(f'<h2 class="part" id="numbers">Numbers and limits</h2><div class="notes">{numbers}</div>')
        j=old.footer.index('<script>')
        f.write('</main><footer><p>Every picture is a frame from the game, rendered at 1920 × 1080 on Fine and saved at 1600 × 900, with no retouching. Both builds share island, position, direction, hour and weather. Eye height follows the ground, which has moved in places. The clips are the game’s own stereo mix.</p><a href="#top">Back to the top ↑</a></footer>'+old.footer[j:])
    print(out,out.stat().st_size)
if __name__=='__main__':
    src=Path(sys.argv[1]);make(src,Path(sys.argv[2]),(src/'numbers.html').read_text())
