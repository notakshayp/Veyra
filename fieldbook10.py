"""Build the 0.10 fieldbook from matched captures of v0.9.0 and this tree.

python3 fieldbook10.py CAPTURES OUTPUT.html
CAPTURES holds before/ and after/ JPEGs and numbers.html. The page itself comes
from fieldbook09.py; only the pictures and the words differ.
"""
import sys
from pathlib import Path
import fieldbook09 as page
B,A,o,n='before','after','0.9.0','0.10.0'
def pair(key,short,title,words):return (key,short,(B,key),(A,key),o,n,title,words)
page.groups=[
('entrances','What you asked for',[
 pair('hall','8','Light in the great hall','The shaft was one slab of brightness with straight sides. It is now a bundle of rays, some strong and some barely there, with a soft rim where the roof is ragged.'),
 pair('wall','8','The same light from the side','Rays spread and weaken on the way down, and the patch on the floor has lost its hard edge.'),
 pair('nave','9','The nave at noon','The same treatment in the darker cave.'),
 pair('near','8','The cliff at the falls','Cracks used to run dead straight and meet at right angles. They wander now, and weather has taken the corners first.'),
 pair('raven','9','Raven Hollow, the door','The columns keep their shape, with worn edges.'),
 pair('fallsClose','8','The falls, close','The triangles and circles were single drops drawn as cards. The water now breaks into torn veils that hang and stretch as they fall.'),
 pair('meadClose','','Grass, at the pixels of your screen','A part of the picture enlarged. The old filter threw away what thin blades had gathered, so their edges stepped.')]),
('inside','The forest',[
 pair('forest','4','Juniper Wood','Every tree had been about the same age and the same distance apart.'),
 pair('gap','','A storm gap','A few crowns came down together. Light gets in, and seedlings and tall pink spikes follow.'),
 pair('deep','','Deep wood','Ferns keep to the damp and the half shade. Moss and needles have the rest.'),
 pair('fallen','','Fallen trees','Most lie the way the worst winds blow, root plate and all. You can climb them.'),
 pair('edge','','The edge of the wood','Birch, a few leaning trunks and dead poles still standing.'),
 pair('rainWood','4 + C','Rain in the gap','A trunk that snapped a third of the way up.')]),
('water','The rest',[
 pair('coast','1','Kestrel Head','A check that the open country kept its look.'),
 pair('shore','','Mirror Tarn at evening','Fish rise here now and then.'),
 pair('meadow','','A windy meadow','Gusts cross it in long fronts, and the leaning blades turn their pale side up.')]),
]
page.clips={}
if __name__=='__main__':
    src,out=Path(sys.argv[1]),Path(sys.argv[2]);page.make(src,out,(src/'numbers.html').read_text())
    s=out.read_text()
    for a,b in (('fieldbook 09','fieldbook 10'),('/ &nbsp; 09 &nbsp;','/ &nbsp; 10 &nbsp;'),('Into <i>the</i> rock','A wood <i>with</i> a past'),
     ('Two caves, dug again as solid rock. Drag any picture to compare version 0.8.0 with 0.9.0 from the same spot, at the same hour, in the same weather.','Softer light, worn rock, finer water, cleaner grass and a forest with a history. Drag any picture to compare version 0.9.0 with 0.10.0 from the same spot, at the same hour, in the same weather.'),
     ('Go straight under the hill','Go straight to the forest'),('0.8.0 → 0.9.0','0.9.0 → 0.10.0'),
     ('>Entrances</a>','>Requests</a>'),('>Inside</a>','>Forest</a>'),('>Water</a>','>The rest</a>'),('<a href="#found">Found</a>',''),
     (' The clips are the game’s own stereo mix.',' The two close views are parts of a 2560 × 1600 frame.')):
        assert a in s,a;s=s.replace(a,b)
    out.write_text(s)
