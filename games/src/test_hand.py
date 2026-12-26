"""Inspect CGB tile data, hand placement and per-frame movement in both games."""
from pathlib import Path
import re, sys
from pyboy import PyBoy
from card_pixels import CardPixels

def verify(game):
    crib = game == "Cribbage"
    folder = Path("../classic" if "classic" in sys.argv else ".")
    sym = {n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path(game+".map").read_text())}
    g = PyBoy(str(folder/(game+".gbc")),window="null",sound_emulated=False)
    g.set_emulation_speed(0)
    m = g.memory
    cards=CardPixels(folder/(game+".gbc"),sym["art"])
    flights=0
    plays=[]
    def get(key): return m[sym[key]]
    def row(y): return list(m[0,0x9804+32*y:0x9810+32*y])
    def tile(t): return bytes(m[0,0x9000+t*16:0x9010+t*16])
    g.tick(340,False)
    # Replay the dealer pickup as well as the normal plays.
    if not crib:
        def south(_): m[sym['dealer']]=0
        g.hook_register(sym['deal']//16384,sym['deal'],south,None)
    seen=set()
    slides=[]
    in_motion=False
    focus=False
    prev=None
    for frame in range(2700):
        line=bytes(m[0,0x9a00:0x9a14])
        if crib:
            if frame%45==10:
                g.button('right' if b'DISCARD 2' in line and focus else 'a',4)
                focus |= b'DISCARD 2' in line
            if frame%45==32 and focus and b'DISCARD 2' in line and not m[0xfe00]:g.button('a',4)
        elif frame%22==0:
            g.button('right' if 22 in line and line[2]==6 else 'a',4)
        # PyBoy draws the frame with the OAM latched at its start.
        sprites=m[0xfe00:0xfe18]
        sliding=not crib and row(12)==list(range(144,156))
        g.tick(1,True)
        if frame<150:continue
        flights+=cards.check_flight(g,frame,sprites)
        top=row(12)
        if crib and get('tailEnd')>get('slideEnd'):
            # Pegging uses OAM for all remaining cards during the flight.
            offsets=range(get('slideEnd'),get('tailEnd'),6)
            if len(offsets)==get('remainin')-1 and all(m[0xfe00+i*4]==112 for i in offsets):
                if not in_motion:slides.append([])
                in_motion=True
                slides[-1].append([m[0xfe01+i*4] for i in offsets])
                continue
        if sliding:
            # Track each play while the rest of the hand slides. The
            # reverse move starts at the upcard and is a dealer pickup.
            if not in_motion:
                plays.append([])
            if sprites[0]:
                plays[-1].append((sprites[1]-8, sprites[0]-16))
            # Reconstruct the first scanline directly from the sliding strip.
            bits=''.join(f'{m[0,0x8900+16*k]:08b}' for k in range(12))
            xs=[p.start() for p in re.finditer('1+',bits)]
            if not in_motion:slides.append([])
            in_motion=True
            if xs:slides[-1].append(xs)
            continue
        in_motion=False
        if crib and not get('cribDown') and any(m[sym['raised']:sym['raised']+6]):continue
        n=(6 if b'DISCARD 2' in line else get('remainin')) if crib else get('size')
        if not 1<=n<=6 or n in seen or m[0xfe00]:continue
        if sum(96<=t<122 and t%2==0 for t in top)!=n:continue
        if top!=prev:
            prev=top
            continue
        left=6-n
        rail=row(14)
        for i in range(n):
            x=left+2*i
            assert 96<=top[x]<122 and top[x+1]==top[x]+1,(game,n,top)
            assert rail[x] in (36,38,40) and rail[x+1]==rail[x]+1,(game,n,rail)
            # A five-pixel overlap leaves the last three scanlines of timber intact.
            for t in rail[x:x+2]:
                assert tile(t)[10:]==tile(35)[10:] and tile(t)[8:10]!=tile(35)[8:10]
        assert rail[:left]+rail[12-left:]==[35]*(2*left),(game,n,rail)
        seen.add(n)
        if crib and n==1:break
        if not crib and len(seen)==6:break
    g.stop(False)
    if not crib:
        played=[path for path in plays if path and path[0][1]>=95]
        discards=[path for path in played if path[-1]==(72,120)]
        assert discards,plays
        for path in discards:
            ys=[y for x,y in path]
            assert min(ys[ys.index(120):])==116 and max(ys)==120,path
        played=[path for path in played if path not in discards]
        assert len(played)>=4,plays
        for path in played:
            assert path[-1]==(72,64),path
            ys=[y for x,y in path]
            land=ys.index(64)
            assert ys[:land]==sorted(ys[:land],reverse=True),path
            assert set(ys[land:])=={64,65},path
    assert flights>50,(game,folder,flights)
    assert seen==({1,2,3,4,6} if crib else set(range(1,7))),(game,seen)
    assert len(slides)>=(3 if crib else 6),len(slides)
    for path in slides:
        if not path:continue
        assert all(len(xs)==len(path[0]) for xs in path)
        for trajectory in zip(*path):
            assert abs(trajectory[-1]-trajectory[0])==8,trajectory
            assert sorted(trajectory,reverse=trajectory[-1]<trajectory[0])==list(trajectory)
            assert max(abs(b-a) for a,b in zip(trajectory,trajectory[1:]))==1
    print(game,folder,'centered over rail',sorted(seen),'slides',len(slides),'flight frames',flights,flush=True)

for game in ('Euchre','Cribbage'):verify(game)
