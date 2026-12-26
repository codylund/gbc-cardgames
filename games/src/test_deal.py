# Run from games/ with the current Cribbage.map and both ROMs.
import io
from pathlib import Path
def verify_deal(folder):
 import re
 from pyboy import PyBoy
 g=PyBoy(str(folder/'Cribbage.gbc'),window='null',sound_emulated=False)
 g.set_emulation_speed(0)
 m=g.memory
 sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Cribbage.map').read_text())}
 def get(n,i=0):return m[sym[n]+i]
 def step(k,n=16):g.button(k,4);g.tick(n,False)
 def line(y):return ''.join(chr(c) for c in m[0x9800+y*32:0x9814+y*32])
 g.tick(340,False)
 step('a',355)
 assert 'DEAL' in line(16)
 save=io.BytesIO();g.save_state(save)
 for dealer in [0,1]:
  for speed in [0,1]:
   save.seek(0);g.load_state(save)
   m[sym['dealer']]=dealer;m[sym['fastCard']]=speed
   g.button('a',4)
   landed=[False]*6; upper=0
   for frame in range(400):
    g.tick(1,True)
    if "DISCARD 2" in line(16) and m[0xff4a]==120 and m[0xff40]&32:
     # Both rails of the dialog must already be visible on its first frame.
     for y in (15,17):
      assert all(m[1,0x9c00+32*(y-15)+x]==0 for x in range(20))
     break
    if get('map',149)!=14 or m[0xfe02]==69:continue
    if 16<m[0xfe00]<64:
     upper+=1
     for j in range(6):
      assert m[0xfe02+4*j]==138+j,(frame,j,m[0xfe02+4*j])
    for slot in range(6):
     x=32+slot*16
     if get('map',84+2*slot)!=138:continue
     # Check all six tiles once landed, including the next flight's first frame.
     for j in range(6):
      a=0x9800+(4+j//2)*32+x//8+j%2
      if landed[slot]:assert m[0,a]==138+j
     landed[slot]=True
   assert all(landed) and upper>20
   print(folder,dealer,speed,upper,'hidden flight frames OK',flush=True)
 g.stop(False)

if __name__=="__main__":
 for folder in [Path("."),Path("../classic")]:verify_deal(folder)
