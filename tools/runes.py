"""The mark of every power, drawn by hand on a nine by nine grid as a few straight
cuts, each showing what the power does. Writes the table in shaders/ui.frag.
Order is the order of the ids in src/raid/deck.h, fusions last. y grows downwards."""
import os,re
R=[
('Frenzy','-2,0 0,-3 2,0; -2,2 0,-1 2,2; -2,4 0,1 2,4'),                     # faster, faster, faster
('Executioner','0,-4 0,4; 0,-3 3,-4 3,0 0,-1'),                              # an axe
('Hollow Point','-2,4 -2,-2 -1,-4 0,-2 1,-4 2,-2 2,4 -2,4'),                 # the round itself
('Piercing','-4,0 4,0; 2,-1 4,0 2,1; -2,-3 -2,3; 1,-3 1,3'),                 # an arrow through two bodies
('Ricochet','-4,3 4,3; -4,-3 0,3 4,-2; 2,-2 4,-2 4,0'),                      # off the ground and on
('Double Tap','-2,4 -2,-4; -3,-2 -2,-4 -1,-2; 2,4 2,-4; 1,-2 2,-4 3,-2'),    # two shots side by side
('Inferno','0,-4 -1,-1 -3,1 -1,4 1,4 3,1 1,-1 0,-4; 0,1 0,3'),               # a flame
('Venom','0,-4 -2,1 0,4 2,1 0,-4; 0,0 0,2'),                                 # a drop with something in it
('Thunder','1,-4 -2,0 2,0 -1,4; -1,2 -1,4 1,3'),                             # a bolt
('Frostbite','0,-4 0,4; -3,-2 3,2; -3,2 3,-2; -1,-4 0,-3 1,-4; -1,4 0,3 1,4'), # a snowflake
('Corrosion','-4,2 -1,2 0,4 1,2 4,2; 0,-4 -1,-1 0,0 1,-1 0,-4'),             # a drop eating a plate
('Volatile','0,-1 0,-4; 0,1 0,4; -1,0 -4,0; 1,0 4,0; -1,-1 -3,-3; 1,-1 3,-3; -1,1 -3,3; 1,1 3,3'), # a burst
('Breakwater','0,-4 0,4; -2,-2 -4,0 -2,2; 2,-2 4,0 2,2'),                    # a shove both ways
('Hellgate','-3,4 -3,-2 0,-4 3,-2 3,4; 0,-1 -1,1 1,2 0,4'),                  # a gate with the ground split in it
('Static','0,-4 4,0 0,4 -4,0 0,-4; 1,-2 -1,0 1,0 -1,2'),                     # a charge held in a ring
('Blood Moon','2,-4 -2,-2 -3,1 0,4; 2,-4 0,-1 1,2 0,4; 3,1 3,3'),            # a crescent and a drop
('Ghost','-4,0 0,-2 4,0 0,2 -4,0; -3,4 3,-4'),                               # an eye struck out
('Aftershock','0,-4 0,0; -3,0 0,2 3,0; -4,2 0,4 4,2'),                       # a blow and its rings
('Thorns','0,4 0,-4; 0,2 3,0; 0,0 -3,-2; 0,-2 3,-4; 0,3 -3,1'),              # a thorned stem
('Iron Skin','-3,-3 3,-3 3,1 0,4 -3,1 -3,-3; 0,-3 0,4'),                     # a shield
('Vampire','-4,-3 4,-3; -3,-3 -2,3 -1,-3; 1,-3 2,3 3,-3'),                   # two fangs
('Second Wind','-4,4 4,4; 0,4 0,-4; -3,-1 0,-4 3,-1; -2,2 2,2'),             # up off the ground
('Sanctuary','-4,4 -4,1 0,-4 4,1 4,4; 0,0 0,4; -1,1 1,1'),                   # somebody under a roof
('Retaliation','4,-2 -3,-2 -3,2 4,2; 2,0 4,2 2,4'),                          # turned back where it came from
('Haste','-4,-3 -1,0 -4,3; 0,-3 3,0 0,3'),                                   # forward, forward
('Featherweight','0,4 0,-4 2,-2 2,1 0,2 -2,1 -2,-2 0,-4'),                   # a feather
('Momentum','-4,3 4,-3; 1,-3 4,-3 4,0; -4,0 -1,-2; 0,3 3,1'),                # a run that turns into a blow
('Trailblazer','-3,4 -1,-4; 3,4 1,-4; 0,4 0,2; 0,1 0,-1; 0,-2 0,-3'),        # the way behind you
('Thunderstep','0,-4 0,3; -2,1 0,3 2,1; -4,4 4,4; -4,3 -3,1; 4,3 3,1'),      # a landing that throws sparks
('Phantom','-2,-4 -2,4; -4,-1 0,-1; 2,-4 2,-2; 2,-1 2,1; 2,2 2,4; 1,-1 3,-1'), # a figure and what it leaves
('Bloodlust','-3,4 -1,-4; -1,4 1,-4; 1,4 3,-4'),                             # three slashes
('Reaper','1,4 -1,-4 3,-3 4,0 2,-2 -1,-3'),                                  # a scythe
('Deadeye','0,-4 0,-2 2,0 0,2 -2,0 0,-2; 0,2 0,4; -4,0 -2,0; 2,0 4,0'),      # a sight
('Harvest','0,4 0,-4; -2,-4 0,-2 2,-4; -2,-2 0,0 2,-2; -2,0 0,2 2,0'),       # an ear of corn
('Rampage','-4,4 4,4; -3,4 -3,1; -1,4 -1,-1; 1,4 1,-2; 3,4 3,-4'),           # more each time
('Overkill','-3,-3 3,-3 3,1 1,2 1,4 -1,4 -1,2 -3,1 -3,-3'),                  # a skull
('Gravity Well','-4,-4 -1,-1; -1,-3 -1,-1 -3,-1; 4,4 1,1; 1,3 1,1 3,1'),     # everything inwards
('Meteor','-2,0 0,2 -2,4 -4,2 -2,0; 0,0 3,-3; 1,2 4,-1; -2,-1 1,-4'),        # a stone with its tail
('Judgement','0,-4 0,4; -1,2 0,4 1,2; -4,0 -2,-2 2,-2 4,0'),                 # a sword come down
('Necromancy','-4,3 4,3; 0,3 0,-4; -2,-3 0,0 2,-3; -3,-1 0,1 3,-1'),         # a hand out of the ground
('Spectral Twin','-2,-4 -2,4; 2,-4 2,4; -4,1 -2,-1 2,-1 4,1'),               # two of you, arm in arm
('Time Fracture','-3,-4 3,-4 -3,4 3,4 -3,-4; -4,0 -2,0; 2,0 4,0'),           # an hourglass
('Brotherhood','-4,3 -1,-3 2,3 -4,3; 4,3 1,-3 -2,3 4,3'),                    # two joined
('Field Medic','0,-4 0,4; -4,0 4,0; -1,-4 1,-4; -1,4 1,4; -4,-1 -4,1; 4,-1 4,1'), # a cross
('Guardian','-4,1 -4,-2 0,-4 4,-2 4,1; 0,-1 0,4; -2,1 0,-1 2,1'),            # a shield over a friend
('War Cry','-4,-1 0,-3 0,3 -4,1 -4,-1; 2,-1 2,1; 4,-3 4,3'),                 # a horn, sounding
('Sacrifice','0,4 -4,-1 -2,-4 0,-2 2,-4 4,-1 0,4; 0,-2 -1,1 0,4'),           # a broken heart
('Last Stand','-2,4 -2,-4 4,-3 2,-1 4,1 -2,0; -4,4 0,4'),                    # a flag still up
('Steady Hand','-4,2 4,2; 0,-4 0,1; -2,-1 0,1 2,-1; -4,4 4,4'),              # held down, level
('Quick Hands','-2,0 -2,4 2,4 2,0; 0,2 0,-4; -2,-2 0,-4 2,-2'),              # a magazine going in
('Headhunter','0,-4 2,-2 0,0 -2,-2 0,-4; -2,1 -2,4; 0,1 0,4; 2,1 2,4'),      # a head, and rounds for it
('Stopping Power','-4,0 0,0; -2,-2 0,0 -2,2; 1,-4 1,4; 3,-3 3,3'),           # run into a wall
('Supernova','0,-4 1,-1 4,0 1,1 0,4 -1,1 -4,0 -1,-1 0,-4'),
('Chain Reaction','-4,-3 -1,1 1,-2 4,3; 2,3 4,3 4,1; -4,-1 -4,-3 -2,-3'),
('Shatter','0,-4 3,-1 1,4 -1,4 -3,-1 0,-4; 0,-4 1,0 -1,1 1,4'),
('Plague Core','0,-4 4,0 0,4 -4,0 0,-4; 0,-2 -1,1 1,1 0,-2'),
('Solar Flare','-4,3 4,3; -2,3 0,0 2,3; 0,-1 0,-4; -2,0 -4,-2; 2,0 4,-2'),
('Blood God','-4,-4 -2,-1 2,-1 4,-4; -2,-1 0,4 2,-1; 0,-1 0,1'),
('Armageddon','-3,-4 -3,2; 0,-4 0,3; 3,-4 3,2; -1,1 0,3 1,1; -4,4 4,4'),
('Firing Squad','-3,4 -3,-2; 0,4 0,-4; 3,4 3,-2; -1,-2 0,-4 1,-2; -4,4 4,4'),
('Electric Field','-4,-4 4,-4 4,4 -4,4 -4,-4; 1,-3 -1,0 1,0 -1,3'),
('Hellhound','-3,1 -4,-4 -2,-1 2,-1 4,-4 3,1 0,4 -3,1'),
('Railgun','0,4 0,-4; -2,3 2,3; -2,1 2,1; -2,-1 2,-1; -1,-3 0,-4 1,-3'),
('Singularity','-4,0 -1,0 0,-1 1,0 4,0; 0,-4 0,-1; -1,0 0,1 1,0; 0,1 0,4'),
]
def cuts(s):
    out=[]
    for line in s.split(';'):
        p=[tuple(int(v) for v in q.split(',')) for q in line.split()];out+=list(zip(p,p[1:]))
    return out
rows=[];seen={}
for name,s in R:
    c=cuts(s);assert 0<len(c)<=8,(name,len(c));key=frozenset(frozenset(q) for q in c);assert key not in seen,(name,seen.get(key));seen[key]=name
    h=[]
    for (a,b),(x,y) in c:assert max(map(abs,(a,b,x,y)))<=4,name;h.append(a+4|b+4<<4|x+4<<8|y+4<<12)
    h+=[0xffff]*(8-len(h));rows.append('uvec4(%s)'%','.join('0x%08xu'%(h[2*i]|h[2*i+1]<<16) for i in range(4)))
here=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..');deck=open(here+'/src/raid/deck.h').read()
names=re.findall(r'^ \{"([^"]+)",(?:Starter|Branch|Advanced)',deck,re.M)+re.findall(r'^ \{\w+,\w+,"([^"]+)"',deck,re.M)
assert names==[n for n,_ in R],[(a,b) for a,b in zip(names,[n for n,_ in R]) if a!=b][:3] or (len(names),len(R))
p=here+'/shaders/ui.frag';t=open(p).read();new='const uvec4 runes[%d]=uvec4[%d](%s); // by tools/runes.py'%(len(R),len(R),',\n '.join(rows))
t=re.sub(r'const uvec4 runes\[.*?// by tools/runes\.py',lambda m:new,t,flags=re.S);open(p,'w').write(t);print(len(R),'runes')
