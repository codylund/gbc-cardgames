from backs import stamp
from badges import counter, portrait, outline
from font import font
def grid(w,h,c=0):return [[c]*w for _ in range(h)]
small={
 '[':[8,28,62,127,127,8,28],
 ']':[28,28,8,127,127,8,8],
 '^':[54,127,127,127,62,28,8],
 '_':[8,28,62,127,62,28,8]}
large={
 '[':[1,3,5,7,9,11,13,13,13,11,3,3,5],
 ']':[3,5,5,5,3,0b0111011101110,13,13,13,0b0111011101110,3,3,3],
 '^':[0b0011100011100,0b0111110111110,13,13,13,13,11,9,7,5,3,1],
 '_':[1,3,5,7,9,11,13,11,9,7,5,3,1]}
import sys
if '--classic' not in sys.argv:
 from types_art import small,large
else:
 large={k:[w if w>13 else ((1<<w)-1)<<((13-w)//2) for w in rows] for k,rows in large.items()}
def glyph(ch,c=1):
 if ch in small:return [[c*((r>>i)&1) for i in range(8)] for r in small[ch]+[0]]
 a=grid(8,8)
 for x,v in enumerate(bytes.fromhex(font.get(ch,font[' ']))):
  for y in range(7):a[y][x+1]=c*((v>>y)&1)
 return a
def tiles(a):
 for y in range(0,len(a),8):
  for x in range(0,len(a[0]),8):
   yield [sum(((a[j][x+i]>>b)&1)<<(7-i) for i in range(8)) for j in range(y,y+8) for b in [0,1]]
# Compact card faces with a one-pixel cast shadow.
def card(ch):
 a=grid(16,24)
 for y in range(21):
  for x in range(1,15):
   if x==14 and y==0 or y==20 and x==1:continue
   if x in (1,13,14) or y in (0,19,20):a[y][x]=3
   else:a[y][x]=2
 if ch=='B':stamp(a,1,0,13,20)
 if ch in small:
  for y,row in enumerate(small[ch]):
   for x in range(7):
    if row>>x&1:a[9+y][4+x]=1
 return a
t=[next(tiles(glyph(chr(i)))) for i in range(96)]
rankRows=[
 [14,17,17,31,17,17],[14,17,2,4,8,31],[30,1,14,1,17,14],
 [2,6,10,31,2,2],[31,16,30,1,17,14],[14,16,30,17,17,14],
 [31,1,2,4,8,8],[14,17,14,17,17,14],[14,17,17,15,1,14],
 [39,101,37,37,37,119],[1,1,1,1,17,14],[14,17,17,21,18,13],[17,18,28,20,18,17]]
for i,ranks in enumerate(rankRows):
 a=card(' ')
 for y,r in enumerate(ranks):
  for x in range(7):
   if r&(1<<x):a[2+y][(10 if i==9 else 9)-x]=1
 t+=list(tiles(a))[:2]
for ch in '[]^_':
 a=card(ch)
 t+=list(tiles(a))[2:]
t+=list(tiles(card('B')))
# The final 5 pixels of a held card cover the top 5 pixels of the rail.
# Its lower trim stays continuous. Reuse unused punctuation tiles.
rail=[3,2,0,1,1,3,1,1]
# Unused <, = and > glyph slots hold the left dust plume. Mirror for the right.
for i,rows in enumerate([
 ['00000000','00000000','00000000','00011000','00122100','01122211','01111111','00003333'],
 ['00000000','00100000','00000000','00011000','00122100','01122101','00111000','00000000'],
 ['01000000','00000000','00000110','00000000','00110000','00100000','00000001','00000000'],
]):
 t[60+i]=next(tiles([list(map(int,row)) for row in rows]))
t[35]=next(tiles([[v]*8 for v in rail]))
# The highlighted and disabled tiles share a palette with one wood shade.
for mode,ink in enumerate((0,2,0)):
 a=[[1 if mode and v!=3 else v]*16 for v in rail]
 for y,row in enumerate(card(' ')[16:]):
  for x,v in enumerate(row):
   if v:a[y][x]=3 if v==3 else ink
 t[36+2*mode:38+2*mode]=list(tiles(a))
# Center the two gold wordmarks on the felt using a one-pixel shadow.
assert len(t)==144
for word,width in [('EUCHRE',80),('CRIBBAGE',96)]:
 a=grid(width,16)
 start=(width-12*len(word))//2+1
 for shift,color in [(1,3),(0,1)]:
  for i,ch in enumerate(word):
   for y,row in enumerate(glyph(ch)):
    for x,v in enumerate(row):
     if v:
      for dy in range(2):
       for dx in range(2):a[2*y+dy+shift][start+12*i+2*(x-1)+dx+shift]=color
 t+=list(tiles(a))
t.extend([[0]*16 for _ in range(196-len(t))])
t+=list(tiles(glyph('*',2)))
# A and B keycaps with a dark underside.
for ch in 'AB':
 a=grid(16,16)
 for y in range(16):
  for x in range(16):
   if (x-7.5)**2+(y-8.5)**2<=49:a[y][x]=3
   if (x-7.5)**2+(y-6.5)**2<=47:a[y][x]=2
 for y,row in enumerate(glyph(ch)):
  for x,v in enumerate(row):
   if v:a[y+3][x+5]=1
 t+=list(tiles(a))
# Title controls sit on the floor, centered below the rail.
controls=[]
for tx,ch,word,width in [(2,'A','PLAY',48),(9,'B','SETTINGS',72)]:
 a=grid(width,24)
 for y in range(24):
  j=14+y//8
  for x in range(width):
   u=tx*8+x
   c=2 if y%8==0 else 0 if y%8==1 else 2 if (u+16*(j%2))%32==0 else 0 if (u+5*j)%23 in (0,1,2) and y%8==5 else 1
   # Match the inset light rim on the score plaques.
   if x<16 and c==2:c=3
   dy=min(y-2,21-y)
   inset=max(0,5-dy)
   edge=min(x,width-1-x)-inset
   if dy>=0 and edge>=0:
    c=0 if dy>=1 and edge>=1 and (dy==1 or edge==1) else 3
   if (x-9)**2+(y-11.5)**2<=34:c=2
   a[y][x]=c
 for y,row in enumerate(glyph(ch)):
  for x,v in enumerate(row):
   if v:a[y+8][x+6]=0
 for i,letter in enumerate(word):
  for y,row in enumerate(glyph(letter)):
   for x,v in enumerate(row):
    if v:a[y+8][x+17+(7 if ch=='A' else 6)*i]=0
 controls+=list(tiles(a))
t[188:196]=controls[:8]
t+=controls[8:36]
# Align the labels with the centers of their button icons.
for i,ch in enumerate('BACKGIN'):
 a=grid(8,16)
 a[4:12]=glyph(ch)
 t[2*i:2*i+2]=list(tiles(a))
# Dark keyline and separate shadow for the dealer and crib chips.
def chip(letter):
 rows=['00111100','01222210',*['12'+line+'21' for line in letter],'01222210','00111100']
 return list(tiles([[int(v) for v in row] for row in rows]))
t+=chip(['1112','1221','1221','1112'])
# Two offset edges beneath a patterned face-down card.
a=grid(16,24)
for offset in (2,1,0):
 for y in range(19):
  for x in range(13):
   edge=min(x,12-x,y,18-y)
   v=3 if edge==0 else 2
   if offset:v=2 if offset==1 else 3
   a[2*offset+y][offset+x]=v
stamp(a,0,0,13,19)
t+=list(tiles(a))
t+=chip(['2111','1222','1222','2111'])
t+=list(tiles([[3 if d<=x<8-d else 0 for x in range(8)] for d in (2,1,0,0,0,0,1,2)]))
t+=list(tiles(grid(8,8)))
assert len(t)==243
# The extended settings badge shares scratch VRAM with gameplay.
t+=controls[36:]
assert len(t)==252
# One four-tile trump sprite, using the exact trick-counter rim.
for ch in '[]^_':
 a=counter()
 for y,row in enumerate(small[ch]):
  for x in range(7):
   if row>>x&1:a[3+y][4+x]=3
 t+=list(tiles(a))
assert len(t)==268
# Enlarged trump medallions for the Euchre call banner. Keep both
# decks in sync with the glyphs used by the small chips.
for ch in '[]^_':
 a=grid(24,24)
 for y in range(24):
  for x in range(24):
   r=(x-11.5)**2+(y-11.5)**2
   if r<138:a[y][x]=3 if r>111 else 2
 for y,row in enumerate(small[ch]):
  for x in range(7):
   if row>>x&1:
    for i in range(4):a[5+2*y+i//2][5+2*x+i%2]=1
 t+=list(tiles(a))
# Three sizes sharing blank areas and repeated border tiles.
focus=[];parts=[]
def focusTile(a):
 for b in tiles(a):
  if b not in focus:focus.append(b)
  parts.append(focus.index(b))
for mode in range(3):
 for index,rows in enumerate(rankRows+[small[key] for key in '[]^_']):
  rank=index<13
  w=(6,8,10)[mode];h=(11,14,16)[mode]
  a=grid(24,32)
  for y in range(32):
   for x in range(24):
    d=min(x-12+w,11+w-x,y-16+h,15+h-y)
    if d>=0:a[y][x]=3 if d==0 else 2
  k=2 if mode==2 else 1
  width=(7 if index>=13 or index==9 else 5)
  for y,r in enumerate(rows):
   for x in range(width):
    if r&(1<<(width-1-x if rank else x)):
     for u in range(k):
      for v in range(k):a[(16-len(rows)*k-k if rank else (16 if k==2 else 17))+k*y+v][12-width*k//2+k*x+u]=1
  focusTile(a[:16] if rank else a[16:])
print('focus',len(focus),len(parts))
assert len(focus)<=112
focusData=[v for t0 in focus for v in t0]+[0]*(16*(112-len(focus)))+[144+b for b in parts]
# Open the cone from its centerline. The pool and glints follow the beam.
for aperture in (.23,.50,.78,1):
 cone=grid(24,24)
 for y in range(2,16):
  for x in range(24):
   d=abs(x-11.5)
   if d<(2+y*.62)*aperture:cone[y][x]=1 if d>(1+y*.56)*aperture else 2
 for y in range(16,24):
  for x in range(24):
   d=((x-11.5)/(12*aperture))**2+((y-16)/(3+2*aperture))**2
   if d<=1:cone[y][x]=1 if d>.65 else 2
 for x,y in [(3,6),(19,3)]:
  if aperture>=.78:
   cone[y][x]=3
   if aperture==1:
    for u,v in [(1,0),(-1,0),(0,-1),(0,1)]:cone[y+v][x+u]=3
 focusData.extend(v for t0 in tiles(cone) for v in t0)

# Cribbage reuses the twenty tiles occupied by the other title's wordmark.
# Keep the rank and suit on the exposed eight pixels of a covered card.
def peg_edges():
 edge=grid(8,24)
 for y in range(21):
  edge[y]=[3]+[3 if y in (0,19,20) else 2]*7
 out=[]
 for i,rows in enumerate(rankRows):
  if i==9:rows=[23,21,21,21,21,23] # narrow 10
  for y,bits in enumerate(rows):
   for x in range(5):edge[2+y][2+x]=1 if bits&(16>>x) else 2
  out.append(next(tiles(edge)))
 # Five-pixel miniatures leave white space between markings and borders.
 marks=([4,14,31,31,4,14],[4,14,4,31,31,4],[10,31,31,14,4,0],[4,14,31,14,4,0]) if '--classic' in sys.argv else (
        [4,4,14,31,23,14],[1,7,15,29,24,16],[4,6,14,23,19,14],[7,14,31,6,12,24])
 for rows in marks:
  for y,bits in enumerate(rows):
   for x in range(5):edge[10+y][2+x]=1 if bits&(16>>x) else 2
  out.append(list(tiles(edge))[1])
 blank=list(tiles(card(' ')))
 return out+[list(tiles(edge))[2],blank[1],blank[3]]
cribTiles=t[:144]+peg_edges()+t[164:252]
assert len(cribTiles)==252
# Align the Euchre plumes to the top of the felt row. Move the
# trailing flecks outward as the cloud breaks up.
for i in range(3):
 # Use ivory on felt, keeping the alternate font bank's mint out of play.
 plume=t[60+i][6-2*i:]+[0]*(6-2*i)
 for j in range(0,16,2):
  a,b=plume[j:j+2]
  plume[j:j+2]=[(a|b)<<i & 255,(a&b)<<i & 255]
 t[60+i]=plume
# After the BACK and AGAIN keycaps, slots 14..31 are free for Cribbage.
# Center the face on y=72, with its one-pixel shadow just below it.
cribTiles[14:22]=list(tiles(grid(16,6)+card('B')+grid(16,2)))
# Five tiles offset by the scoring scroll (4px) center the gold badge.
badge=grid(40,16)
for y in range(5,16):
 inset=max(0,8-y,y-12)
 for x in range(2+inset,38-inset):
  badge[y][x]=1 if y==5 else 3
for i,ch in enumerate('CRIB'):
 for y,row in enumerate(glyph(ch)):
  for x,v in enumerate(row):
   if v:badge[y+7][x+6+7*i]=0
cribTiles[22:32]=list(tiles(badge))
# Euchre uses the same free slots for a compact on-table dialog.
# Felt outside the clipped corners, navy keylines and ivory paper.
prompt=grid(64,16)
for y in range(16):
 for x in range(64):
  dx,dy=min(x,63-x),min(y,15-y)
  if dx+dy<3:continue
  prompt[y][x]=3 if min(dx,dy) in (0,2) or dx+dy in (3,6) else 2
for i,ch in enumerate('DISCARD'):
 for y,row in enumerate(glyph(ch)):
  for x,v in enumerate(row):
   if v:prompt[y+4][x+5+8*i]=1
t[14:30]=list(tiles(prompt))
# Keep one fixed-size slot for either deck's compressed counting art.
# The classic cartridge is built by swapping assets in the linked ROM.
import os, subprocess, tempfile
from pathlib import Path
def pack(raw):
 with tempfile.TemporaryDirectory() as directory:
  source=Path(directory)/'tiles'; dest=Path(directory)/'packed'
  source.write_bytes(bytes(raw))
  subprocess.run([os.getenv('GBDK','/opt/gbdk')+'/bin/gbcompress',source,dest],check=True,capture_output=True)
  return dest.read_bytes()
assert len(focusData)<=0xb00
packedFocus=pack(focusData)
assert len(packedFocus)<=1440
packedFocus=packedFocus.ljust(1440,b'\0')
if '--classic' in sys.argv:
 import re
 for game in ['Euchre','Cribbage']:
  b=bytearray(Path('../'+game+'.gbc').read_bytes())
  offset=int(re.search(r'([0-9A-F]{8})  _art ',Path('../'+game+'.map').read_text())[1],16)
  data=bytes(v for tile in (t if game=='Euchre' else cribTiles) for v in tile)
  assert b[offset:offset+128]==data[:128]
  b[offset:offset+len(data)]=data
  if game=='Cribbage':
   foff=int(re.search(r'([0-9A-F]{8})  _packedFo ',Path('../'+game+'.map').read_text())[1],16)
   b[foff:foff+len(packedFocus)]=packedFocus
  b[334:336]=((sum(b[:334])+sum(b[336:]))%65536).to_bytes(2,'big')
  Path('../../classic').mkdir(exist_ok=True)
  Path('../../classic/'+game+'.gbc').write_bytes(b)
 sys.exit(0)
def tile_text(items):
 return ',\n'.join(','.join(map(str,r)) for r in items)
def atlas(items):
 return 'const unsigned char art[]={\n'+tile_text(items)+'\n};\n'
open('art.h','w').write('#ifdef EU\n'+atlas(t)+'#else\n'+atlas(cribTiles)+'#endif\n')

# Frame, lettering and pointer on the second tile bank.
raw=open('window.1bpp','rb').read()
chars=list(range(6))+list(range(65,91))+list(range(97,123))+[6,7]+list(range(48,58))+[63,33,46]
win=[next(tiles([[1 if v else 2 for v in r] for r in glyph(chr(i))])) for i in range(128)]
for i,n in enumerate(chars):
 win[n]=[v for x in raw[i*8:i*8+8] for v in (x,255-x)]
# Centered actual arrow keycaps and framed directional markers.
for i,ch in enumerate('<>'):
 a=grid(8,8,2)
 for y,row in enumerate(glyph(ch)):
  for x,v in enumerate(row):
   if v:a[y][x]=1
   if min(y,x,7-x,7-y)==0:a[y][x]=3
 win[14+i]=next(tiles(a))
a=grid(24,8,2)
for i,ch in enumerate('10'):
 for y,r in enumerate(raw[(61-i)*8:(62-i)*8]):
  for x in range(8):
   if r&(128>>x):a[y][4+8*i+x]=1
win[16:19]=list(tiles(a))
for offset,word,width in [(19,'PASS',24),(22,'ORDER UP',48),(28,'SOLO',24)]:
 a=grid(width,8,2)
 for i,ch in enumerate(word):
  for y,row in enumerate(glyph(ch)):
   for x,v in enumerate(row):
    if v:a[y][6*i+x]=1
 win[offset:offset+width//8]=list(tiles(a))
win[58]=[v for x in [0,0,24,24,0,24,24,0] for v in (x,255-x)]
# The Cribbage window only needs two ink colors. Expand it in VRAM.
# Pack the dialogue tiles for the Euchre boot buffer.
packedFont=pack(v for tile in win for v in tile)
with open('art.h','a') as output:
 output.write('#ifdef EU\nconst unsigned char windowArt[]={'+','.join(str(v) for v in packedFont)+'};\n')
 rows=[tile[::2] for tile in win]
 rows[8]=[126,231,219,219,195,219,219,126]
 rows[9]=[126,199,219,199,219,219,199,126]
 output.write('#else\nconst unsigned char windowArt[]={'+','.join(map(str,pack(v for row in rows for v in row)))+'};\n#endif\n')


open('art.h','a').write('#ifndef EU\nconst unsigned char packedFocus[]={'+','.join(map(str,packedFocus))+'};\n#endif\n')

# Ease the card faces, gold halo and spotlight together. The first step
# exactly matches the unlit cards, so switching combinations is invisible.
dark=(3,4,9);ivory=(31,30,26);gold=(31,24,8)
unlit=[dark,(5,8,12),(12,16,18),(1,2,6)]*2+[dark]*4
lit=[gold,dark,ivory,dark,gold,(26,4,8),ivory,dark,dark,(15,10,6),gold,ivory]
ramp=[]
for i in range(9):
 u=i/8; t=u*u*(3-2*u)
 for a,b in zip(unlit,lit):
  ramp.append(sum(round(x+t*(y-x))<<(5*n) for n,(x,y) in enumerate(zip(a,b))))
open('art.h','a').write('#ifndef EU\nconst unsigned int beamRamp[]={'+','.join(map(str,ramp))+'};\n#endif\n')

# Portraits use the same source and team colors as the score badges.
heads=open('heads.2bpp','rb').read()
stageHeads=[]
# Badge order is You, North, West, East. Emit banner art in seat order.
for person in (0,2,1,3,4):
 a=grid(32,24)
 for y,row in enumerate(portrait(heads,person)):
  for x,c in enumerate(row):
   for v in range(2):
    for u in range(2):a[1+2*y+v][2*x+u]=c
 a=outline(a)
 stageHeads.extend(v for block in tiles(a) for v in block)
open('art.h','a').write('#ifdef EU\nconst unsigned char teamHeads[]={'+','.join(map(str,stageHeads[:4*192]))+'};\n#endif\n')
stageHeads=stageHeads[:192]+stageHeads[768:]
# Keep the outside of each light fixed while the two glints wink separately.
for x,y in [(3,6),(19,3)]:
 for u,v in [(1,0),(-1,0),(0,-1),(0,1)]:cone[y+v][x+u]=0
stageHeads.extend(v for block in list(tiles(cone))[0:3:2] for v in block)
open('art.h','a').write('#ifndef EU\nconst unsigned char stageHeads[]={'+','.join(map(str,stageHeads))+'};\n#endif\n')

from pathlib import Path
# Team result text uses transparent backgrounds and a one-pixel shadow.
result=[]
for word in ('MADE IT','EUCHRE!','MARCH!','+1','+2','+4'):
 w=16 if word[0]=='+' else 48
 a=grid(w,8)
 for off,v in ((1,1),(0,2 if w==16 else 3)):
  for i,ch in enumerate(word):
   for y,row in enumerate(glyph(ch)):
    for x,on in enumerate(row):
     if on:a[y+off][(w-6*len(word))//2+6*i+x+off]=v
 result+=list(tiles(a))
result+=list(tiles([[2 if y<4 and y<=x<8-y else 0 for x in range(8)] for y in range(8)]))
Path('results.2bpp').write_bytes(bytes(v for tile in result for v in tile))
