"""Run from games with PyBoy and matching Cribbage.map."""
import io, itertools, re
from pathlib import Path
from pyboy import PyBoy
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Cribbage.map').read_text())}
g=PyBoy('Cribbage.gbc',window='null',sound_emulated=False)
g.set_emulation_speed(0)
m=g.memory
def read(name,n=1):
 return list(m[sym[name]:sym[name]+n])
def line():
 return ''.join(map(chr,m[0,0x9a00:0x9a14]))
def press(k,n=24):
 g.button(k,4);g.tick(n,False)
def border():
 return tuple(m[b,0x9800+32*y+x] for b in (0,1) for y in (15,16,17)
              for x in range(20) if y!=16 or x<6 or x>14)
def animate(up):
 frame=border()
 ys=[]
 g.button('a',4)
 for _ in range(32):
  g.tick(1,False)
  assert border()==frame, "discard dialog frame changed"
  assert 'DISCARD 2' in line() or 'CONFIRM' in line(),repr(line())
  if m[0xfe00]:ys.append(m[0xfe00])
 travel=[112-y if up else y-104 for y in ys]
 assert set(travel)==set(range(9)) and travel[-1]==8,ys
 assert 7 in travel[travel.index(8):],ys
def capture(tag):
 g.tick(1,True)
 g.screen.image.resize((480,432),0).save('/tmp/check'+tag+'.png')
g.tick(340,False);press('a',300);press('a',405)
assert 'DISCARD 2' in line(),line()
state=io.BytesIO();g.save_state(state)
hand=read('h',6)
for a,b in itertools.combinations(range(6),2):
 state.seek(0);g.load_state(state)
 for i in range(a):press('right')
 animate(True)
 for i in range(b-a):press('right')
 animate(True)
 assert 'CONFIRM' in line() and read('cribDown')==[0]
 press('b');animate(False)
 assert read('raised',6)==[int(i==a) for i in range(6)]
 animate(True);press('up');press('down')
 assert 'CONFIRM' in line() and m[0x9a06]==220
 g.button('a',4)
 shifted=[i for i in range(6) if i<a or i>b]
 frames=[]
 for _ in range(130):
  g.tick(1,False)
  if m[0xfe02]==94 and m[0xfe00]:
   frames.append(tuple(m[0xfe21+24*j] for j in range(len(shifted))))
  # Inspect the settled discard before the peg cursor highlights a card.
  if frames and read('cribDown')==[1] and not m[0xfe00]:break
 else:raise AssertionError(('discard never landed',a,b))
 expected=[tuple(40+16*i+(t if i<a else -t) for i in shifted) for t in range(17)]
 assert all(f in frames for f in expected),(a,b,frames)
 assert frames==sorted(frames,key=expected.index)
 for i,card in enumerate(read("h",4)):
  assert m[0,0x9800+32*12+6+2*i]==96+2*(card%13)
  assert m[0,0x9800+32*14+6+2*i]==36
 for x in [4,5,14,15]:assert m[0,0x9800+32*14+x]==35
 assert read('crib',2)==[hand[b],hand[a]]
 assert read('h',4)==[v for i,v in enumerate(hand) if i not in (a,b)]
print('15 pairs, animated toggles, reselect and confirm passed',flush=True)
counts=[]
def collect(_):
 n=read('n')[0]
 owners=read('owner',n)
 cards=read('stack',n)
 for p,c in zip(owners,cards):assert c in read('h',12)[6*p:6*p+4]
 counts.extend(owners)
g.hook_register(1,sym['collectC'],collect,None)
landed=[]
for i in range(1800):
 if i%23==0:g.button('a',4)
 g.tick(1,False)
 assert line().strip() != 'GO'
 if len(counts)>len(landed) and m[0xfe02]==94:
  batch=counts[len(landed):]
  if all((m[0xfe01+8*j],m[0xfe00+8*j])==((60,52) if p else (124,108)) for j,p in enumerate(batch)):
   landed.extend(batch)
 if len(landed)==8:break
 if read('piled',2)==[1,1] and read('total')==[0] and not m[0xfe00]:
  capture('piles')
assert len(landed)==8 and sum(landed)==4,(counts,landed)
print('Eight cards collected into owner piles',landed)
g.stop(False)
