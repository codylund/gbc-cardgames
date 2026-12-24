import re,sys
from pyboy import PyBoy
name=sys.argv[1]
rom=open(name+'.gbc','rb').read()
assert len(rom)==32768 and rom[323]==192 and (sum(rom[308:334])+25)%256==0
assert sum(rom[:334]+rom[336:])%65536==int.from_bytes(rom[334:336],'big')
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',open(name+'.map').read())}
g=PyBoy(name+'.gbc',window='null',sound_emulated=False)
g.set_emulation_speed(0);m=g.memory
def get(n,i=0):return m[sym[n]+i]
def check(x):
 if name=='Euchre':
  assert g.register_file.A<4
  assert all(get('size',j)<=6 for j in range(4))
 else:assert get('total')<=31 and get('n')<=8
g.hook_register(sym['pick']//0x4000,sym['pick'],check,0)
g.tick(340,False)
def line(y):return ''.join(chr(c) for c in m[0x9800+y*32:0x9814+y*32])
def step(k,n=16):g.button(k,4);g.tick(n,False)
def snap(s):g.tick(2);g.screen.image.resize((480,432),0).save('/tmp/'+name+s+'.png')
snap('title')

import io
saved=io.BytesIO()
g.save_state(saved)
for button in ('a','start'):
 saved.seek(0);g.load_state(saved)
 step(button,270)
 assert 'START GAME' not in line(14)
 if name=='Euchre':assert get('size')==5 and get('goal')==10
 else:assert 'deal' in line(16) or 'Tie!' in line(16)
 snap('direct')
saved.seek(0);g.load_state(saved)
step('b',58)
assert ('FIRST TO' if name=='Euchre' else 'SORT BY') in line(4)
assert line(4)[1]==chr(6) and line(5)[10]==':' and 'START GAME' in line(14)
snap('settings')
step('up');assert get('menuRow')==5 and line(14)[1]==chr(6)
step('down');assert get('menuRow')==0
step('right');assert ('5' if name=='Euchre' else 'RANK') in line(5)
step('down');step('left');step('down')
assert get('menuRow')==2
step('left');assert 'FAST' in line(9)
step('down');step('right');assert 'TYPE 2' in line(11)
step('left');step('down');assert 'TYPE 1' in line(11) and get('menuRow')==4
assert 'HOW TO PLAY' in line(12)
step('a',30);assert 'HOW TO PLAY' in line(0)
step('b',58);assert line(12)[1]==chr(6)
step('b',185);step('b',58)
assert ('5' if name=='Euchre' else 'RANK') in line(5)
step('up');assert get('menuRow')==5
snap('start')
step('a',240)
snap('deal')
if name=='Euchre':
 if chr(22) in line(16):
  step('b',25);assert 'Solo?' in line(16)
  snap('solo')
  step('b');assert chr(22) in line(16)
  step('left');step('right');step('a');assert 'Solo?' in line(16)
  step('a',70);assert get('out')==2
  snap('bid')
else:
 step('a',410);snap('discard')
old=None
seen=set()
for i in range(2200):
 scores=(get('score'),get('score',1))
 if old!=scores:print(i,scores,flush=True);old=scores
 if 'FINAL' in line(1):
  assert name!='Cribbage' or 'summary' in seen
  print('complete',i,flush=True)
  break
 assert 'Follow suit!' not in line(16)
 assert '+' not in line(16)
 if name=='Cribbage' and m[0xff43]==4:
  assert 'CUT' not in line(12) and 'HAND' not in line(4)
  if 'New score' in line(14) and line(14)[14:17].strip().isdigit():
   vals=[int(line(y)[14:17]) for y in (6,7,8,9,10,12,14)]
   assert sum(vals[:5])==vals[5]
   assert vals[6]==get('scoreAft',get('showPage'))
   assert ('Crib total' if get('showPage')==2 else 'Hand total') in line(12)
   seen.add('summary')
 if ((name=='Cribbage' and m[0xff43]==4 and line(14).strip()) or any(s in line(16) for s in ('Euchre!', 'March!', 'Made it'))) and 'points' not in seen:
  g.tick(50,False);snap('points');seen.add('points')
 if 'Trick' in line(16) and 'trick' not in seen:
  g.tick(50,False);snap('trick');seen.add('trick')
 if name=='Cribbage' and 'DISCARD 2' in line(16):
  step('a',32);step('right',22);step('a',32)
  assert 'CONFIRM' in line(16)
  snap('confirm')
 step('a',18)
else:raise Exception([line(i) for i in range(18)])
g.stop(False)
