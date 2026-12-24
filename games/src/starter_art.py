"""Generate an original tile set for a standalone build. Preserve local overrides."""
from pathlib import Path
from font import font

def save(name,data):
    if not Path(name).exists():
        Path(name).write_bytes(bytes(data))

# Player tokens, 16 by 16. The top eleven lines double as scoreboard portraits.
def token(person,body):
    a=[[0]*16 for _ in range(16)]
    def draw(y,pattern):
        x=(16-len(pattern))//2
        a[y][x:x+len(pattern)]=map(int,pattern)
    style=[
        ['333333','32222223','321221223','3222222223','333333333333'],
        ['33','33223333','3222222233','33223333223','322311113223'],
        ['33333333','3222222223','333333333333','322222222223','333311113333'],
        ['33','332233','3222223333','3322222223','322333311323'],
        ['333333','31111113','3111111113','3333333333','322222222223']
    ][person]
    for y,row in enumerate(style):draw(y,row)
    for y,row in enumerate(['331111111133','311131131113','311131131113','331111111133','3111331113','33333333'],5):draw(y,row)
    if person==4:draw(6,'313333333313')
    if body:
        for y,row in enumerate(['3332222333','321122221123','3332222333','33222233','33300333'],11):draw(y,row)
    return bytes(sum(((a[y+j][x+i]>>bit)&1)<<(7-i) for i in range(8))
                 for y in (0,8) for x in (0,8) for j in range(8) for bit in (0,1))

save('heads.2bpp',b''.join(token(i,False) for i in range(5)))
save('seats.2bpp',b''.join(token(i,True) for i in range(5)))

# Six unique tiles are shared with the dialog renderer.
frames=[]
for i in range(8):
    # Indices 0,1,2,3,4,5 map to top-left, horizontal, top-right,
    # left, bottom-left and bottom-right. Use a centered vertical stroke.
    corner=[0,31,16,16,16,16,31,24]
    if i&1:corner[3:5]=[22,22]
    if i&2:corner[2]=24
    if i&4:corner[4:6]=[28,28]
    right=[int(f'{n:08b}'[::-1],2) for n in corner]
    frames+=corner+[0,255,0,0,0,0,255,0]+right+[24]*8+corner[::-1]+right[::-1]
save('frames.bin',frames)
def glyph(ch):
    cols=bytes.fromhex(font[ch.upper()])
    return [sum(((b>>y)&1)<<(6-x) for x,b in enumerate(cols)) for y in range(8)]
window=frames[:48]
for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz':window+=glyph(c)
window += [0,64,96,112,96,64,0,0]+[0,0,0,126,60,24,0,0]
for c in '0123456789?!.':window+=glyph(c)
save('window.1bpp',window)
