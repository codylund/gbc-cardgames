"""Watch actual OAM destinations on the first deal. Run from games."""
import sys
from pyboy import PyBoy
from pathlib import Path
import re
name=sys.argv[1]
crib=name=="Cribbage"
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path(name+'.map').read_text())}
g=PyBoy(name+'.gbc',window='null',sound_emulated=False)
g.set_emulation_speed(0)
m=g.memory
record='record' in sys.argv
f=open('/tmp/'+name+'Routes.raw','wb') if record else None
def row(y):return ''.join(map(chr,m[0x9800+32*y:0x9814+32*y]))
def hit(n,x,y):
 return all(m[0xfe02+8*i]==94 and m[0xfe01+8*i]==12+x*8 and m[0xfe00+8*i]==20+y*8+4*(crib and y==7) for i in range(n))
seen=set()
g.tick(340,False)
focus=False
if not crib:
 # A deterministic all-pass first round exercises the second-round route.
 def deal_fixture(_):
  m[sym['dealer']]=0
  m[sym['seed']]=28
  m[sym['seed']+1]=0
 g.hook_register(sym['shuffle']//16384,sym['shuffle'],deal_fixture,None)
for t in range(6500):
 if t%45==10:
  if crib and 'DISCARD 2' in row(16):
   if not focus:g.button('a',4);focus=True
   else:g.button('right',4)
  elif not crib and row(16)[3:6] == "".join(map(chr,range(228,231))) and not m[sym['secondBi']]:g.button('b',4)
  else:g.button('a',4)
 if t%45==32 and focus and 'DISCARD 2' in row(16) and not m[0xfe00]:g.button('a',4)
 g.tick(1,record)
 if f:f.write(g.screen.image.tobytes('raw','RGBA'))
 if hit(5,9,9):seen.add('title fan')
 if crib:
  if hit(2,9,7) and 'crib' not in seen:seen.add('opening cut')
  if hit(4,3,4):seen.add('crib')
  if hit(4,12,1):seen.add('north hand')
  if hit(4,9,7):seen.add('collection')
  if m[0xff43]==4 and not m[0xff40]&8:break
 else:
  if 'title fan' not in seen:continue
  if m[sym['secondBi']] and 'call' not in seen:
   if m[0,0x98a9]==32:seen.add('round two')
  if 'round two' in seen:
   assert 138 not in (m[0,0x9904],m[0,0x990e])
   if m[0xfe00] and m[0xfe02]==138:assert m[0xfe01]==104
   if m[sym['maker']]<4 and m[sym['secondBi']] and m[0xfe90]==120 and m[0xfe92]==64:seen.add('call')
   if 'call' in seen and sum(m[sym['taken']:sym['taken']+4])==5:seen.add('five tricks')
   if 'five tricks' in seen and m[sym['maker']]==4 and m[0,0x98a9]==138:
    seen.add('next deal')
    break
if f:f.close()
g.stop(False)
print(name,t,seen)
assert 'title fan' in seen
assert ({'opening cut','north hand','crib','collection'} if crib else {'round two','call','five tricks','next deal'})<=seen
