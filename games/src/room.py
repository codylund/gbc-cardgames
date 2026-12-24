from backs import stamp
from badges import counter, portrait, outline
from pathlib import Path
# Interior art. The frame of the card table is independent of the game logic.
def decode(b):
 return [[((b[y*2]>>(7-x))&1)+2*((b[y*2+1]>>(7-x))&1) for x in range(8)] for y in range(8)]
def encode(a):
 return bytes(sum(((c>>k)&1)<<(7-x) for x,c in enumerate(r)) for r in a for k in (0,1))
tiles=[]
def tile(a):
 t=encode(a)
 if t not in tiles:tiles.append(t)
 return 128+tiles.index(t)
def draw(eu):
 # Warm floorboards, a timber rail, and green felt. Attribute 8 selects VRAM bank 1.
 m=[];p=[]
 for j in range(17):
  for i in range(20):
   data=[];palette=4
   for v in range(8):
    row=[]
    for u in range(8):
     x=i*8+u;y=j*8+v
     c=1
     if y%8==0:c=2
     elif y%8==1:c=0
     elif (x+16*(j%2))%32==0:c=2
     elif (x+5*j)%23 in (0,1,2) and v==5:c=0
     if j==0:
      c=[3,2,1,0,1,1,2,3][v]
      if x%16==0:c=3
     left=24 if eu else 16
     a=min(x-left,159-left-x);b=min(y-16,111-y)
     d=min(a,b)
     if d>=8:
      palette=0 if eu else 1;c=0
     elif d>=0:
      # Square corner blocks and recessed timber rails.
      if max(a,b)<8:
       h=min(d,7-a,7-b)
       c=3 if h==0 else 0 if h==1 and d==1 else 1 if h==2 else 2
      else:
       c=([3,2,2,1,1,0,2,3] if y>=104 or x>=160-left-8 else [3,0,1,1,2,2,2,3])[d]
       if d==3 and (x if b<a else y)%32 in (3,4,5):c=0
     if y in (110,111) and a>=0:c=2 if y==110 else 1
     if y==109 and a>=0:c=3
     row.append(c)
    data.append(row)
   m.append(tile(data));p.append(palette+8)
 def put(x,y,a,pal):
  m[y*20+x]=tile(a);p[y*20+x]=pal+8
 if eu:
  for x in (0,17):
   for tx in range(3):
    for ty in range(3):
     a=[]
     for v in range(8):
      r=[]
      for u in range(8):
       q=tx*8+u
       if x:q=23-q
       z=ty*8+v;d=min(q-2,21-q,z-2,20-z)
       c=2 if v==0 else 1
       if d>=0:c=3 if d==0 else 0 if d==1 else 2
       if q in (3,4,5,6) and 3<z<20:c=[3,0,1,3][q-3]
       if d>=3 and q>7:c=1
       r.append(c)
      a.append(r)
     put(x+tx,5+ty,a,4)
 # Chair at the far end of the table.
 for j in range(2):
  for tx in range(4):
   a=[]
   for v in range(8):
    r=[]
    for u in range(8):
     x=min(tx*8+u,31-tx*8-u)
     y=j*8+v
     c=[3,2,1,0,1,1,2,3][v] if not j else (2 if v==0 else 0 if v==1 else 1)
     d=min(x-6,y,15-y)
     if d>=0:
      c=3 if d==0 else 0 if d==1 else 2 if d==2 else 1
      if y<5:c=[3,0,1,2,3][y] if x>6 else 3
     r.append(c)
    a.append(r)
   put(8+tx,j,a,4)
 # Blank felt shares the card tile bank. When a trick clears, tile 32
 # must never be interpreted as the other bank's lettering for one scanline.
 if eu:
  for i in range(len(m)):
   if p[i]==8 and tiles[m[i]-128]==bytes(16):
    m[i]=32;p[i]=0
 return bytes(m+p)
def array(n,b):return 'const unsigned char '+n+'[]={'+','.join(map(str,b))+'};\n'
cr=draw(False);crSize=len(tiles);eu=draw(True)
print('room tiles',len(tiles));assert len(tiles)<=128
out='#ifdef EU\n#define ROOM_TILES '+str(len(tiles))+'\n#else\n#define ROOM_TILES '+str(crSize)+'\n#endif\n'
out+='#ifdef EU\n'+array('roomMap',eu)+'#else\n'+array('roomMap',cr)+'#endif\n'
out+='#ifdef EU\n'+array('roomTiles',b''.join(tiles))+'#else\n'+array('roomTiles',b''.join(tiles[:crSize]))+'#endif\n'
players=bytearray(Path('seats.2bpp').read_bytes())
out+='#ifdef EU\n'+array('players',players)+'#else\n'+array('players',players[256:])+'#endif\n'
f=Path('frames.bin').read_bytes()
out+='#ifdef EU\n'+array('borders',bytes(z for x in f for z in (x,255-x)))+'#else\n'+array('borders',f)+'#endif\n'
# Composite only the exterior of each border over its exact room tile.
def framed(room,style,left,top,atlas):
 width=(20-2*left)*8
 mask=[[0]*width for _ in range(24)]
 for j in range(3):
  for i in range(width//8):
   a=i==0;b=i==width//8-1
   k=(0 if a else 2 if b else 1) if j==0 else (4 if a else 5 if b else 1) if j==2 else 3 if a or b else None
   if k is None:continue
   for y in range(8):
    for x in range(8):
     if f[style*48+k*8+y]&(128>>x):mask[j*8+y][i*8+x]=3
 todo=[(x,y) for x in range(width) for y in (0,23)]+[(x,y) for y in range(24) for x in (0,width-1)]
 while todo:
  x,y=todo.pop()
  if 0<=x<width and 0<=y<24 and mask[y][x]==0:
   mask[y][x]=-1
   todo.extend(((x-1,y),(x+1,y),(x,y+1),(x,y-1)))
 assert mask[12][70]==0
 ids=[]
 for j in range(3):
  for i in range(width//8):
   if j not in (0,2) and i not in (0,width//8-1):continue
   pos=(top-1+j)*20+left+i
   bg=decode(tiles[room[pos]-128])
   vals=[[mask[8*j+y][8*i+x] for x in range(8)] for y in range(8)]
   t=encode([[c if c>=0 else bg[y][x] for x,c in enumerate(row)] for y,row in enumerate(vals)])
   if t not in atlas:atlas.append(t)
   ids.append(128+(crSize if room is cr else len(tiles))+atlas.index(t))
 return bytes(ids)
def frames(room):
 allframes=[];ids=b''
 for style in range(8):
  atlas=[]
  ids+=framed(room,style,1,15,atlas)
  allframes.append(b''.join(atlas))
 size=max(map(len,allframes))
 print('frame tiles',size//16)
 assert size//16+len(tiles)<=128
 return '#define EDGE_TILES '+str(size//16)+'\n'+array('edgeIds',ids)+array('edgeArt',b''.join(a.ljust(size,b'\0') for a in allframes))
out+='#ifdef EU\n'+frames(eu)+'#else\n'+frames(cr)+'#endif\n'
# 15x13 transparent trick counters on a 16x16 hardware sprite grid.
digits=[
 [14,17,17,17,17,17,14],[4,12,4,4,4,4,31],[14,17,1,2,4,8,31],
 [30,1,1,14,1,1,30],[2,6,10,18,31,2,2],[31,16,16,30,1,1,30],
 [14,16,16,30,17,17,14],[31,1,2,4,8,8,8],[14,17,17,14,17,17,14],[14,17,17,15,1,1,14],[0]*7]
badges=[]
for glyph in digits[:6]:
 a=counter()
 for y,g in enumerate(glyph):
  for x in range(5):
   if g&(16>>x):a[y+3][x+5]=3
 for y in (0,8):
  for x in (0,8):badges.append(encode([r[x:x+8] for r in a[y:y+8]]))
out+='#ifdef EU\n'+array('badges',b''.join(badges))+'#endif\n'
# Pegging totals use the same digit shapes as the score plaques.
totals=[]
for value in range(23):
 a=[[0]*16 for _ in range(16)]
 for y in range(2,16):
  d=[3,2,1,0,0,0,0,0,0,0,0,1,2,3][y-2]
  for x in range(d,16-d):
   a[y][x]=1 if y in (2,15) or x in (d,15-d) else 3
 for k,char in enumerate(str((value-19)*10 if 20<=value<=22 else value)):
  for y,g in enumerate(digits[int(char)]):
   for x in range(5):
    if g&(16>>x):a[y+5][x+(5 if value<10 else 2+7*k)]=1
 for x in ((0,8) if value<10 else (8,) if value<20 else (0,)):
  for y in (0,8):totals.append(encode([r[x:x+8] for r in a[y:y+8]]))
out+='#ifndef EU\n'+array('pegBadges',b''.join(totals))+'#endif\n'
# Rounded score badges with team-color accents and room pixels outside the rim.
heads=Path('heads.2bpp').read_bytes()
def scoreTiles(room,people):
 art=[]
 def append(a):
  for x in range(0,len(a[0]),8):
   for y in (0,8):art.append(encode([r[x:x+8] for r in a[y:y+8]]))
 def base(w):
  return [[1 if y==1 else 0 for x in range(w)] for y in range(16)]
 for glyph in digits[:10]:
  a=base(8)
  for y,g in enumerate(glyph):
   for x in range(5):
    if g&(16>>x):a[y+6][x+1]=1
  append(a)
 for person in people:
  a=base(16)
  # Carry the banner silhouette into the score without spending OAM
  # on separate caps. Both teams share one four-colour background palette.
  mask=[[0]*16 for _ in range(16)]
  mask[4:15]=portrait(heads,person)
  ink=3 if person in (0,1) else 2
  for y,row in enumerate(outline(mask)):
   for x,v in enumerate(row):
    if v:a[y][x]=(0,1,ink,0)[v]
  append(a)
 # The inner end moves one tile for each additional score digit.
 for tx in ([0,19,6,13,7,12] if len(people)==4 else [0,19,4,15,5,14,6,13]):
  a=[]
  for y in range(16):
   row=decode(tiles[room[tx+(300 if y<8 else 0)]-128])[y%8]
   cut=max(3,7-y)
   for x in range(8):
    u=x if tx==0 or 10<=tx<19 else 7-x
    if u>=cut:row[x]=0 if u==cut+1 and 1<=y else 3
   a.append(row)
  append(a)
 # The last four pixels of each 20px plaque share a straight lower
 # rim and a rounded end. Flip the end tile for the right edge.
 for end in (False,True):
  bottom=[]
  for y in range(8):
   row=[2 if y==0 else 0 if y==1 else 1]*8
   if y<4:
    cut=4+y if end else 0
    for x in range(cut,8):
     row[x]=0 if (end and x==cut+1 and y<3) or (not end and y==2) else 3
   bottom.append(row)
  art.append(encode(bottom))
 # Keep VRAM clear of the ribbon at 246 and counting stripes at 231.
 euGame=len(people)==4
 edgeCount=int(out.split("#define EDGE_TILES ")[1 if euGame else 2].split()[0])
 assert 128+(len(tiles) if euGame else crSize)+len(art)+edgeCount<=(246 if euGame else 231)
 return '#define SCORE_TILES '+str(len(art))+'\n'+array('plaques',b''.join(art))
out+='#ifdef EU\n'+scoreTiles(eu,[0,1,2,3])+'#else\n'+scoreTiles(cr,[0,4])+'#endif\n'
# Euchre trick collection. Keep each scale centered on the same 16x24 canvas.
stackFrames=[]
for w,h,depth in [(14,3,0),(14,10,0),(14,17,0),(14,21,3),(11,16,2),(8,11,2),(5,7,1),(3,4,0)]:
 a=[[0]*16 for _ in range(24)]
 for d in range(depth,-1,-1):
  for y in range(h):
   for x in range(w):
    edge=x in (0,w-1) or y in (0,h-1)
    c=3 if edge else 2
    if y==h-1 and d%2 and 0<x<w-2:c=2
    a[(24-h-depth)//2+y+d][(16-w)//2+x]=c
 stamp(a,(16-w)//2,(24-h-depth)//2,w,h)
 for y in (0,8,16):
  for x in (0,8):stackFrames.append(encode([r[x:x+8] for r in a[y:y+8]]))
out+='#ifdef EU\n'+array('stackFrames',b''.join(stackFrames))+'#endif\n'
# A high-priority GBC window moves over the table during a count change.
# Nonzero inks hide the hardware sprites underneath the moving edge.
# Twelve diagonal phases. The VBlank handler streams them in a loop.
swatches=[]
for tx in range(13):
 a=[]
 for y in range(8):
  row=[]
  for x in range(8):
   z=(8*(tx-1)+x+y)%96
   c=2 if z<25 or 28<=z<32 or 64<=z<67 else 1
   if z in (0,28):c=3
   if tx==0:c=3 if x<2 else 2 if x<6 else 1
   row.append(c)
  a.append(row)
 swatches.append(encode(a))
out+='#ifndef EU\n'+array('slashTiles',b''.join(swatches))+'#endif\n'
# A shallow team ribbon uses the last ten bank-one tiles above the
# Euchre score badges. Two trim rows cap eight moving diagonal phases.
band=[]
# The bottom four lines of the heading and the lower trim share
# the scrolling tiles with the patterned interior.
for strip in ((1,3,2,3,1,2,2,2),(1,1,1,1,3,2,3,1)):
 band.append(encode([[v]*8 for v in strip]))
for n in range(8):
 a=[]
 for y in range(8):
  row=[]
  for x in range(8):
   z=(x+8*n+y)%64
   row.append(2 if z<15 or 19<=z<22 or 47<=z<49 else 1)
  a.append(row)
 band.append(encode(a))
out+='#ifdef EU\n'+array('bandArt',b''.join(band))+'#endif\n'
# Keep both cartridges at 32 KiB. The boot graphics share their scratch
# space with the two review screens, which aren't needed until counting.
import os,re,subprocess,tempfile
def branch(eu):
 active=True
 for line in out.splitlines(True):
  if line.startswith('#ifdef'):active=eu
  elif line.startswith('#ifndef'):active=not eu
  elif line.startswith('#else'):active=not active
  elif line.startswith('#endif'):active=True
  elif active:yield line
# The two moving edges start at DAB0, aligned for CGB DMA.
movingEdges=b''.join(bytes((0,255))*4+bytes((255,255))+t[10:] for t in band[2:])
movingEdges+=b''.join(t[:8]+bytes([255,255,0,255,255,255,255,0]) for t in band[2:])
assert len(movingEdges)==256
eu=''.join(branch(True))+array('results',bytes(8)+movingEdges+bytes(24)+Path('results.2bpp').read_bytes()[288:])
from matchup import versus
eu+=array('intro',versus(encode))
crib=''.join(branch(False))
for name,base,limit,names in [('euTrim',0xc800,0xd400,'borders edgeArt'),('euIntro',0xc800,0xd400,'intro'),('euGame',0xd500,0xde00,'roomMap stackFrames results'),('euBoot',0xd400,0xde00,'roomTiles plaques players badges'),('felt',0xc800,0xd300,'roomMap edgeIds edgeArt borders'),('boot',0xd500,0xdd00,'roomTiles plaques slashTiles players')]:
 source=eu if name.startswith('eu') else crib
 data=b''
 for k in names.split():
  match=re.search(r'const unsigned char '+k+r'\[\]=\{([0-9,]+)\};',source)
  source=source.replace(match[0],f'#define {k} ({name}+{len(data)}u)')
  data+=bytes(map(int,match[1].split(',')))
 assert base+len(data)<=limit
 with tempfile.TemporaryDirectory() as d:
  raw=Path(d)/'input';packed=Path(d)/'output';raw.write_bytes(data)
  subprocess.run([os.getenv('GBDK','/opt/gbdk')+'/bin/gbcompress',raw,packed],capture_output=True,check=True)
  source+=f'__at ({hex(base)}) unsigned char {name}[{len(data)}];\n'+array(name+'Data',packed.read_bytes())
 if name.startswith('eu'):eu=source
 else:crib=source
back=[[3 if x in (0,7) or y in (0,15) else 2 for x in range(8)] for y in range(16)]
stamp(back,1,1,6,14)
common=array('littleBack',encode(back[:8])+encode(back[8:]))
Path('room.h').write_text('#include <gb/gbdecompress.h>\n'+common+'#ifdef EU\n'+eu+'#else\n'+crib+'#endif\n')
