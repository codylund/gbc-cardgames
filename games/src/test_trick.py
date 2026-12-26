"""Run from games with PyBoy. Check banner coverage, sprite continuity, capture and badge delivery."""
import sys
from pathlib import Path
import re
from pyboy import PyBoy
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Euchre.map').read_text())}
g=PyBoy(('../classic/' if 'classic' in sys.argv else '')+'Euchre.gbc',window='null',sound_emulated=False)
g.set_emulation_speed(0);m=g.memory
def get(n,i=0):return m[sym[n]+i]
def counters():return [get('taken',p) for p in range(4)]
def step(k,n=18):g.button(k,4);g.tick(n,False)
record='record' in sys.argv
active=0;won=set();sizes=set();tested=0;frames=[]
# Track the capture, full coverage, cleared felt, and badge delivery.
exposed=covered=clean=0
origin=target=0
def check_winner():
 # Measure visible pixels, ignoring the three transparent rows below the face.
 rows=[]
 for i in range(6):
  y,x,tile,ink=m[0xfe00+4*i:0xfe04+4*i]
  pixels=m[0,0x8000+16*tile:0x8010+16*tile]
  rows.extend(y-16+r for r in range(8) if any(pixels[2*r:2*r+2]))
 assert min(rows)-53==83-max(rows)==5,(min(rows),max(rows))
 # Verify the source portrait independently of the in-ROM banner ordering.
 raw=Path("src/heads.2bpp").read_bytes()
 person=(0,2,1,3)[winner]
 title=("RED WINS TRICK","ETHAN WINS TRICK","KRIS WINS TRICK","SILVER WINS TRICK")[winner]
 assert bytes(m[sym['headline']:sym['headline']+26]).split(bytes([0]))[0]==title.encode()
 def pixel(data,w,x,y):
  pos=16*(w*(y//8)+x//8)+2*(y%8)
  return sum((data[pos+k]>>(7-x%8)&1)<<k for k in (0,1))
 actual=bytes(m[0,0x8900:0x89c0])
 for y in range(10):
  for x in range(16):
   if not person and y<5 and 4<=x<=11:continue # customized cap
   c=pixel(raw[64*person:],2,x,y)
   if c:assert pixel(actual,4,x*2,1+y*2)==c,(winner,x,y)
 g.screen.image.resize((320,288),0).save(f"/tmp/winner{winner}.png")
def inspect():
 global exposed,covered,clean,origin,target,folds,landed,last
 tile=m[0xfe02] if m[0xfe00] else -1
 x,y=m[0xfe01],m[0xfe00]
 if tile==96+2*(winning%13):
  assert y>=48,(winner,x,y)
  if (x,y)==(8+8*xs[winner],16+8*ys[winner]+6*(winner%2)):origin=1
  if (x,y)==(104,74):target=1
 if tile==70 and last!=70:folds+=1
 if tile==12 and last in (6,12) and folds:
  dest=([141,8,89,136][winner]+8,[104,48,18,48][winner]+11)
  landed|=(x,y)==dest
 last=tile
 edge=get('ribbonX')
 if not edge:return
 if edge==167 and get("refreshB"):return # Previous window still in VRAM until VBlank
 # Verify clipping against the actual LCD window edge and restoration.
 width=0
 while width<20 and m[0,0x9c00+width]==246:width+=1
 if width<20:
  assert m[0xff4b]==7
  for row in range(7):
   for bank in (0,1):
    addr=0x9c00+32*row
    for col in range(width,20):
     pos=addr+col
     if m[bank,pos]==m[bank,pos-896]:continue
     # A cleared trick can retain the old card palette on blank felt.
     assert bank==1 and m[0,pos]==32 and m[1,pos]==0 and m[1,pos-896] in (2,3),(row,bank,width,col,m[bank,pos],m[bank,pos-896])
 for j in range(6,40):
  if j==12 and m[0xfe32]==18:
   if m[0xfe30] in (94,95):assert m[0xfe31]==84
   continue
  y,x,tile,attr=sprites[j]
  if 48<=y<96 and m[0xff4b]<x<=m[0xff4b]+width*8:y=0
  actual=tuple(m[0xfe00+j*4:0xfe04+j*4])
  assert actual==(y,x,tile,attr),(j,edge,m[0xff4b],winner,actual,(y,x,tile,attr))
 others=[p for p in range(4) if p!=winner and cards[p]<52]
 if edge==7 and width==20:covered=1
 if not covered:
  exposed=1
  for p in others:
   assert m[0,0x9800+32*ys[p]+xs[p]]==([0,240,0,248][p] if p%2 else 96+2*(cards[p]%13))
 elif width<20:
  for p in range(4):
   for j in range(8 if p%2 else 6):
    pos=0x9800+32*(ys[p]+j//2)+xs[p]+j%2
    # Empty felt can be a room tile in bank 1 or the blank in bank 0.
    assert (m[1,pos]&8) or m[0,pos]==32,(p,j,m[0,pos],m[1,pos])
  clean=1

xs=[9,5,9,13];ys=[8,7,4,7]
def start(_):
 global active,old,winner,num,last,folds,landed,reference,held
 held=0
 reference=None
 global sprites,winning,cards,exposed,covered,clean,origin,target
 exposed=covered=clean=origin=target=0
 sprites=[tuple(m[0xc000+4*j:0xc004+4*j]) for j in range(40)]
 assert not active
 active=1;old=counters();winner=get('best');last=folds=0;landed=False
 cards=[get("played",p) for p in range(4)];winning=cards[winner]
 num=sum(get('played',p)<52 for p in range(4))
 assert num==(3 if get('out')<4 else 4)
g.hook_register(1,sym['collectT'],start,None)
# Give the player first bid for the solo test, independent of shuffle timing.
if 'solo' in sys.argv:
 def east_deals(_):m[sym['dealer']]=3
 g.hook_register(sym['deal']//0x4000,sym['deal'],east_deals,None)
g.tick(340,False);step('a',240)
for i in range(15000):
 if not active:
  if tested==0 and 'solo' in sys.argv and list(m[0x9a03:0x9a06])==[228,229,230]:
   g.tick(8,False);g.button('a',310);g.tick(320,False)
  step('a')
  continue
 g.tick(1,True)
 # Compare the entire card rectangle (including the transparent corners)
 # across the background-to-sprite handoff before the ribbon starts.
 if not get('ribbonX'):
  x,y=xs[winner]*8,ys[winner]*8+6*(winner%2)
  face=g.screen.image.crop((x,y,x+16,y+24)).tobytes()
  if not origin:reference=face
  elif reference is not None:assert face==reference,('capture flash',winner,i)

 if record and tested<3:frames.append(g.screen.image.tobytes('raw','RGBA'))
 inspect()
 if m[0xfe32]==18 and m[0xfe30] in (94,95):
  assert counters()==old and m[0xfe01]==104 and m[0xfe00]==74
  held+=1
  if held==5:check_winner()
  if held==20:g.button('b',4)
  if held==90:g.button('a',4)
 if counters()!=old:
  assert 90<=held<100,held
  old[winner]+=1
  assert counters()==old and folds==1 and landed,(old,counters(),winner,folds,num,landed)
  assert exposed and covered and clean and origin and target,(exposed,covered,clean,origin,target)
  active=0;tested+=1;won.add(winner);sizes.add(num)
  print(tested,winner,num,flush=True)
  if record and tested<=3:
   for _ in range(48):
    g.tick(1,True);frames.append(g.screen.image.tobytes('raw','RGBA'))
   if tested==3:Path('/tmp/tricks.raw').write_bytes(b''.join(frames));frames=[]
  if len(won)==4 and tested>=5:break
  if 'solo' in sys.argv and tested>=5:break
else:raise AssertionError((won,sizes))
if 'solo' in sys.argv:assert 3 in sizes
print('verified',won,sizes)
g.stop(False)
