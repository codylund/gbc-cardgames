"""Exercise per-hand summaries, backward navigation and one-time scoring."""
import sys
from pathlib import Path
setup=Path('src/test_piles.py').read_text().split('state=io.')[0]
if 'classic' in sys.argv:setup=setup.replace("'Cribbage.gbc'","'../classic/Cribbage.gbc'")
exec(setup)
if "fast" in sys.argv:m[sym["fastCard"]]=1
press('a',32);press('right');press('a',32)
def scroll():
 g.tick(1,True)
 offsets=[r[0] for r in g.screen.tilemap_position_list]
 assert set(offsets[:40]+offsets[120:])=={4},offsets
 assert len(set(offsets[40:120]))==1,offsets
 return (offsets[70]-4)%256
def waitSummary():
 for _ in range(200):
  if m[0xff43]==4:break
  press('a',22)
 else:raise AssertionError(line())
 # The final combination also waits for input.
 while m[0xff40]&32:g.tick(1,False)
 travel=[]
 for frame in range(2600):
  if frame%45==40 and 'New score' not in row(14):g.button('a',4)
  x=scroll()
  assert not m[0xff40]&32
  if x:travel.append(x if x<100 else x-96);continue
  if 'New score' in row(14):break
 else:raise AssertionError('Final combination did not advance')
 assert len(set(travel))>=9 and travel==sorted(travel),travel
 g.tick(18,False)
 assert 'New score' in row(14)
 n=read('matchCou')[0]
 assert ord(line()[(20-n)//2+n])==91 and line().count(chr(91))==1
def row(y):return ''.join(map(chr,m[0x9800+y*32:0x9814+y*32]))
waitSummary()
dealer=read('dealer')
def check(page):
 assert read('showPage')==[page] and dealer==read('dealer')
 assert 'New score' in row(14)
 assert ('Crib total' if page==2 else 'Hand total') in row(12)
 vals=[int(row(y)[14:17]) for y in (6,7,8,9,10,12,14)]
 assert sum(vals[:5])==vals[5] and vals[6]==read('scoreAft',3)[page]
 return vals
pages=[]
for page in range(3):
 if page:press('a',110);waitSummary()
 pages.append(check(page))
 capture('handpage'+str(page))
scores=read('score',2)
assert pages[1][6]+pages[2][5]==pages[2][6]==scores[dealer[0]]
for button in ('right','b','start'):
 press(button);assert check(2)==pages[2]
assert line()[18:]==chr(86)+chr(87) and ord(line()[1])==6
for page in (2,1,0):
 g.button('left',4);travel=[]
 for _ in range(70):
  x=scroll()
  if x:travel.append(x if x<100 else x-96)
 assert len(set(travel))>=9 and travel==sorted(travel,reverse=True),travel
 assert 'New score' not in row(14) and read('showPage')==[page]
 assert ord(line()[19])==6 and chr(9) not in line()
 capture('combination'+str(page))
 if page:
  for _ in range(read('matchCou')[0]-1):press('left',45)
  press('left',115)
  assert check(page-1)==pages[page-1]
 assert scores==read('score',2)
for page in range(3):
 if page:press('a',115)
 for j in range(read('matchCou')[0]):
  press('a' if page==1 else 'right',74 if j+1==read('matchCou')[0] else 47)
 assert check(page)==pages[page] and scores==read('score',2)
press('a',130)
assert scores==read('score',2) and dealer!=read('dealer')
print('Per-hand score review passed',pages)
g.stop(False)
