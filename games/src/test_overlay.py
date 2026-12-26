"""Run from games. Check every pixel outside the art against the moving ribbon."""
from pathlib import Path
import sys,re
from pyboy import PyBoy
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Euchre.map').read_text())}
rom=Path('../classic/Euchre.gbc' if 'classic' in sys.argv else 'Euchre.gbc')
data=rom.read_bytes()
g=PyBoy(str(rom),window='null',sound_emulated=False)
g.set_emulation_speed(0);m=g.memory
def check(start,x,width,assets):
 tiles=bytes(m[0,start:start+width*48])
 for src in assets:
  mask=bytearray()
  for j in range(0,len(src),2):
   v=src[j]|src[j+1];mask.extend([v,v])
  if all((t&v)==s for t,v,s in zip(tiles,mask,src)):break
 else:raise AssertionError('art changed')
 for n in range(width*3):
  stripe=0x8f80+16*((x+n%width+3+n//width)&7)
  for i in range(0,16,2):
   k=n*16+i
   blank=255-mask[k]
   for plane in (0,1):assert (tiles[k+plane]&blank)==(m[1,stripe+i]&blank),(x,n,i,plane)
heads=[data[sym['teamHead']+i*192:sym['teamHead']+(i+1)*192] for i in range(4)]
suits=[data[sym['art']+268*16+i*144:sym['art']+268*16+(i+1)*144] for i in range(4)]
seen={12:set(),21:set(),24:set()}
g.tick(340,False)
for t in range(5500):
 if t%45==10:g.button('a',4)
 g.tick(1,False)
 if m[sym['ribbonX']]!=7 or m[0xff4b]!=7:continue
 count=m[sym['panelCou']]
 phase=m[sym['stripePh']]
 if phase in seen[count]:continue
 # At every phase the upper and lower patterned edges must be
 # continuous with the main pattern and retain their solid borders.
 for j in range(8):
  center=bytes(m[1,0x8f80+16*j:0x8f90+16*j])
  top=bytes(m[0,0x8c00+16*j:0x8c10+16*j])
  bottom=bytes(m[0,0x8c80+16*j:0x8c90+16*j])
  assert top==bytes([0,255])*4+bytes([255,255])+center[10:],(j,phase,top,center)
  assert bottom==center[:8]+bytes([255,255,0,255,255,255,255,0]),(j,phase,bottom,center)
 # Compare the actual rendered lettering against the compact font.
 line=bytes(m[sym['headline']:sym['headline']+26]).split(bytes([0]))[0]
 assert 0<len(line)<26
 for row in range(7):
  pixels=''.join(f'{m[0,0x8ac2+16*j+2*row]:08b}' for j in range(20))
  letters=''.join(f'{data[sym["art"]+16*ch+row*2]:08b}'[:6] for ch in line)
  assert pixels==letters.center(160,'0'),(line,row,pixels)
 check(0x8900,3 if count==24 else 5,4,heads)
 if count==21:check(0x89c0,11,3,suits)
 if count==24:check(0x89c0,13,4,heads)
 seen[count].add(phase)
 if all(len(s)==8 for s in seen.values()):break
g.stop(False)
assert all(len(s)==8 for s in seen.values()),seen
print(rom,'all eight phases match for suit, trick and partner banners')
