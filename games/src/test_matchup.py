"""Verify both routes to the first deal, full-screen motion and seat portraits."""
from pathlib import Path
import re
from pyboy import PyBoy
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Euchre.map').read_text())}
for directory,settings in [('.',False),('../classic',True)]:
 rom=Path(directory)/'Euchre.gbc'
 g=PyBoy(str(rom),window='null',sound_emulated=False)
 g.set_emulation_speed(0)
 m=g.memory
 g.tick(340,False)
 if settings:
  for k in ['b','up']:
   g.button(k,4);g.tick(70,False)
 g.button('a',4)
 entrance=[];exit=[];rest=0
 for f in range(290):
  g.tick(1,False)
  if m[0xff4a] or not (m[0xff40]&32):continue
  x=m[0xff4b]-7
  if m[0xff40]&8:
   assert m[0xff43]+x==160
   entrance.append(x)
  else:
   exit.append(x)
   if x==0:
    rest+=1
    if rest==12:
     heads=rom.read_bytes()[sym['teamHead']:sym['teamHead']+768]
     for who in range(4):
      off=0x9c00+32*(11 if who&1 else 2)+(12 if who&2 else 4)
      for j in range(12):
       t=m[0,off+j%4+32*(j//4)]
       assert bytes(m[0,0x9000+t*16:0x9010+t*16])==heads[who*192+j*16:who*192+j*16+16]
 assert entrance==sorted(entrance) and entrance[0]==0 and entrance[-1]==160
 assert exit==sorted(exit) and exit[-1]>=159 and rest>=60
 assert m[0xff4a]==32 and m[0xff43]==0 and not m[0xff40]&32
 print(rom, 'settings' if settings else 'direct',rest,'full-screen frames')
 g.stop(False)
