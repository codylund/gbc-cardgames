"""Check every pegging row length, including the rare eight-card count."""
from pathlib import Path
import sys
setup=Path('src/test_piles.py').read_text().split('state=io.')[0]
if 'classic' in sys.argv:setup=setup.replace("'Cribbage.gbc'","'../classic/Cribbage.gbc'")
exec(setup)
def low_cards(_):
 # All four aces and twos keep the count below 31.
 for p in range(2):
  for k in range(4):m[sym['h']+6*p+k]=13*k+p
 m[sym['fastCard']]=int('fast' in sys.argv)
g.hook_register(1,sym['pegging'],low_cards,None)
press('a',32);press('right');press('a',32)
assert 'CONFIRM' in line()
seen=set()
for i in range(1500):
 if i%36==0:g.button('a',4)
 g.tick(1,False)
 n=read('n')[0]
 if not 1<=n<=8 or n in seen or n!=read('width')[0]:continue
 cards=read('stack',n)
 def tile(x,y):return m[0,0x9800+32*y+x]
 if tile(15,8) not in (243,247) or read('shownTot')[0]!=read('total')[0]:continue
 if any(tile(10-len(row)+2*k,y)!=96+2*(c%13) for row,y in [(cards[:5],8),(cards[5:],4)] for k,c in enumerate(row)):continue
 g.tick(6,False);seen.add(n);capture('peg'+str(n))
 if n==8:break
assert seen==set(range(1,9)),seen
print('Centered rows and count badge verified for 1 through 8 cards')
g.stop(False)
