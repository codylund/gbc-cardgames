"""Build the versus screen from the same four portraits used for tricks."""
def versus(encode, duel=False):
    ids=[];inks=[]
    # Palette 5 is blue, 7 is red. Mirror the two fields of speed lines.
    for y in range(18):
        for x in range(20):
            ids.append(248+(((x+y) if y<9 else -(x+y))&7))
            inks.append(13 if y<9 else 15|96)
    def put(x,y,t,p):
        ids[y*20+x]=t
        inks[y*20+x]=p
    # Tile IDs 112..125 are only borrowed between the title and the deal.
    vs=[[3]*32 for _ in range(16)]
    for i,rows in enumerate([['1100011','1100011','1100011','1100011','0110110','0110110','0011100'],
                             ['0111111','1100000','1100000','0111110','0000011','0000011','1111110']]):
        for y,row in enumerate(rows):
            for x,c in enumerate(row):
                if c=='1':
                    for v in range(2):
                        for u in range(2):
                            vs[1+y*2+v][x*2+i*16+u+(6-y)//3]=2 if y<2 else 1
    tiles=[encode([r[x:x+8] for r in vs[y:y+8]]) for y in (0,8) for x in (0,8,16,24)]
    # Navy recess, double keyline, bevels for the faces, and speed ticks.
    tiles.extend([encode([[3]*8 for _ in range(8)]),
                  encode([[c]*8 for c in [3,2,2,3,2,0,0,0]]),
                  encode([[0 if x+y>=7 else 3 for x in range(8)] for y in range(8)]),
                  encode([[0 if x>y else 3 for x in range(8)] for y in range(8)]),
                  encode([[2 if y==3 or y==4 and x>=4 else 3 for x in range(8)] for y in range(8)]),
                  encode([[2 if y==3 and x>=3 else 3 for x in range(8)] for y in range(8)])])
    for x in range(20):
        for y,p in [(0,5),(7,5|64),(10,7),(17,7|64)]:put(x,y,121,p)
        put(x,8,120,5);put(x,9,120,7)
        if 8<=x<12:
            put(x,8,112+x-8,1);put(x,9,116+x-8,1)
        elif 2<=x<=6 or 13<=x<=17:
            for y in (8,9):
                put(x,y,125 if x in (2,17) else 124,(5 if x<8 else 7)|(32 if x>8 else 0)|(64 if y==9 else 0))
    # Tiles 88..95 follow the same moving pattern as 248..255 but end
    # in three solid rows. The lower field already flips them vertically.
    inset=6 if duel else 2
    for row,team in [(1,5),(14 if duel else 16,7|96)]:
        for x in range(inset,20-inset):
            put(x,row,ids[20*row+x]-160,team)
    if duel:
        # A single portrait per side, framed by converging speed marks.
        for side,team in enumerate((5,7)):
            row=2+9*side
            for y in range(3):
                for x in range(6,14):put(x,row+y,32,team)
                put(5,row+y,122,team)
                put(14,row+y,122,team|96)
            for i in range(12):
                put(8+i%4,row+i//4,side*96+i,team)
        return bytes(ids+inks)+b''.join(tiles)
    for row,team in [(2,5),(11,7)]:
        for y in range(4):
            for x in range(2,18):put(x,row+y,32,team)
            put(1,row+y,122,team);put(18,row+y,122,team|96)
        for x in (4,12):
            player=(x==12)*2+(team==7)
            for j in range(12):
                tile=player*12+j
                put(x+j%4,row+j//4,tile if tile<32 else 96+tile-32,team)
        for x in range(3,17):put(x,row+4,32,team)
        for x,word in ([(4,'RED'),(12,'KRIS')] if team==5 else [(3,'ETHAN'),(11,'SILVER')]):
            for i,c in enumerate(word):put(x+i,row+4,ord(c),team)
        put(2,row+4,122,team);put(17,row+4,122,team|96)
    # Center odd-length names to the pixel with half-tile offsets.
    # The ten borrowed title tiles are free after the title fan closes.
    import re
    from pathlib import Path
    font=bytes(map(int,re.search(r'art\[\]=\{([\d,\n]+)',Path('art.h').read_text())[1].replace('\n','').rstrip(',').split(',')))
    for name,x,y,p in [('RED',4,6,5),('ETHAN',3,15,7)]:
        for i in range(len(name)+1):
            left=ord(name[i-1]) if i else 32
            right=ord(name[i]) if i<len(name) else 32
            put(x+i,y,164+len(tiles)-14,p)
            tiles.append(bytes(((font[16*left+j]<<4)&255)|(font[16*right+j]>>4) for j in range(16)))
    return bytes(ids+inks)+b''.join(tiles)
