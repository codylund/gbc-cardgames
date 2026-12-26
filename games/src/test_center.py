"""Drive an eight-card pegging sequence. Check the actual CGB map and moving sprites."""
from pathlib import Path
import re
import sys
from PIL import Image, ImageChops
from pyboy import PyBoy

classic = 'classic' in sys.argv
fast = 'fast' in sys.argv
style = 'classic' if classic else 'types'
reference = Image.open(Path(__file__).with_name('screens') / f'pegging-{style}.png').convert('RGB')
rom = Path('../classic' if classic else '.')/'Cribbage.gbc'
sym = {k:int(a,16) for a,k in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Cribbage.map').read_text())}
g = PyBoy(str(rom), window='null', sound_emulated=False)
g.set_emulation_speed(0)
m = g.memory
def read(name):
    return m[sym[name]]

def tile(x,y,bank=0):
    return m[bank,0x9800+y*32+x]

def press(button,frames):
    g.button(button,4)
    g.tick(frames,False)

def low_cards(_):
    # Include the double-digit rank. The two hands total only 26.
    m[sym['dealer']]=1
    for p,hand in enumerate(((9,14,28,42),(0,27,41,13))):
        for j,c in enumerate(hand):
            m[sym['h']+6*p+j]=c
    m[sym['fastCard']]=int(fast)

# Expected left edges, in tiles, independent of the game's layout calculation.
rows = [(),(9,),(8,10),(7,9,11),(6,8,10,12),(5,7,9,11,13),
        (5,6,7,9,11,13),(5,6,7,8,9,11,13),(5,6,7,8,9,10,11,13)]

def check_row(n):
    cards = list(m[sym['stack']:sym['stack']+n])
    total = sum(min(c%13+1,10) for c in cards)
    assert total==read('total')==read('shownTot'),(n,total)
    # Each opponent play consumes one card, including the last one.
    left = 4 - sum(m[sym['owner']:sym['owner']+n])
    assert (tile(12,1),tile(13,1)) == (59, ord(str(left))), (n,left)
    base=tile(15,8)
    assert base in (243,247)
    for j in range(4):
        assert tile(15+j//2,8+j%2)==base+j
    # Compare the live badge pixels with the intended digits in the ROM.
    addr = sym['pegBadge']
    digits = [2*total,2*total+1] if total<10 else [29+total//10,20+total%10]
    for j,digit in enumerate(digits):
        src=addr+32*digit
        dst=0x8000+16*base+32*j
        assert bytes(m[0,dst:dst+32])==bytes(m[0,src:src+32]), (n,total,digit)
    assert rows[n][0]+rows[n][-1]+2==20
    assert rows[n][-1]+2<=15
    for i,(x,c) in enumerate(zip(rows[n],cards)):
        rank,suit=c%13,c//13
        covered=i+1<n and rows[n][i+1]==x+1
        if covered:
            cols=[(144+rank,157+suit,161)]
        else:
            cols=[(96+2*rank+j,122+4*suit+j,124+4*suit+j) for j in range(2)]
        for dx,col in enumerate(cols):
            for dy,t in enumerate(col):
                assert tile(x+dx,8+dy)==t, (n,i,x,dy,t,tile(x+dx,8+dy))
                assert tile(x+dx,8+dy,1)==2+(c>=26)
    # No pegging faces can reappear above the row, next to the crib.
    assert not any(not tile(x,4,1)&8 and (96<=tile(x,4)<122 or 144<=tile(x,4)<162) for x in range(8,15))

def check_screen(n):
    # The reference stacks the four settled rows, including the running total.
    y = (n - 5) * 24
    expected = reference.crop((0, y, 96, y + 24))
    actual = g.screen.image.convert('RGB').crop((40, 64, 136, 88))
    diff = ImageChops.difference(actual, expected)
    bounds = diff.getbbox()
    if bounds:
        out = Path('../test-results') / f"pegging-{style}-{'fast' if fast else 'normal'}-{n}"
        out.mkdir(parents=True, exist_ok=True)
        for name, image in [('actual', actual), ('expected', expected), ('diff', diff)]:
            image.save(out / f'{name}.png')
        raise AssertionError(f'Pegging row mismatch at {bounds}, see {out}')

g.tick(340,False)
press('a',355)
press('a',405)
g.hook_register(sym['pegging']//0x4000,sym['pegging'],low_cards,None)
press('a',32)
press('right',24)
press('a',32)
assert b'CONFIRM' in bytes(m[0,0x9a00:0x9a14])
record = open('/tmp/overlap.raw','wb') if 'record' in sys.argv else None
seen=set()
motion={6:set(),7:set(),8:set()}
landed=False
for frame in range(3200):
    if frame%36==0:g.button('a',4)
    g.tick(1,record is not None or len(seen)>=5)
    if record:record.write(g.screen.image.tobytes('raw','RGBA'))
    n,width=read('n'),read('width')
    if width in motion and width==n+1 and read('slideEnd')>8 and m[0xfe20]==80:
        # The leading face moves two tiles while the next covered one moves one.
        x=m[0xfe21]-8
        motion[width].add(x)
        # A stationary card's exposed lower right corner used to flash white.
        # Check the actual scanlines below that card throughout the slide.
        corner={6:48,7:64,8:80}[width]
        image=g.screen.image
        felt=image.getpixel((32,86))
        assert all(image.getpixel((u,v))==felt
                   for u in range(corner,corner+8) for v in range(85,88)),(width,frame,x)
        if x<104:
            last=0xfe00+4*(read('slideEnd')-6)
            assert m[last+1]-8==corner+8-(104-x)//2,(width,x,m[last+1])
    if n==len(seen)+1 and n==width and read('shownTot')==read('total') and not m[0xfe00]:
        # Let the badge latch and the six impact frames settle before comparing.
        for _ in range(9):
            g.tick(1,True)
            if record:record.write(g.screen.image.tobytes('raw','RGBA'))
        check_row(n)
        if n >= 5:
            check_screen(n)
        seen.add(n)
        if record:g.screen.image.resize((640,576),0).save(f'/tmp/overlap{n}.png')
    if 8 in seen and not n and m[0xfe02]==94:
        owners=m[sym['owner']:sym['owner']+8]
        if all((m[0xfe01+j*8],m[0xfe00+j*8])==((60,52) if p else (124,108))
               for j,p in enumerate(owners)):
            landed=True
            break
if record:record.close()
g.stop(False)
assert seen==set(range(1,9)) and landed,(seen,landed)
for n,xs in motion.items():
    assert set(range(88,104,2))<=xs,(n,xs)
print(rom, 'fast' if fast else 'normal', 'one row, 1–8 cards, ranks, suits, total, slides and collection OK')
