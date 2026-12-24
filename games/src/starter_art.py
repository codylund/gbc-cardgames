"""Generate an original tile set for a standalone build. Preserve local overrides."""
from pathlib import Path
from font import font
from hashlib import sha256

# Upgrade only the two earlier generated sheets. Preserve custom artwork.
previous = {
    'seats.2bpp':'b5ff1984e4434c97678590de44f357b58d914c9b235832a9e13be41b27443cb7',
    'heads.2bpp':'9eb23cd7441e332a6a44f5a77e4ba93399f9cac9dd2d3f211546f54b30d3c160',
}

def save(name,data):
    if not Path(name).exists() or sha256(Path(name).read_bytes()).hexdigest()==previous.get(name):
        Path(name).write_bytes(bytes(data))

# Each row uses transparent, skin, team colour and navy ink. Seat order
# is different from the score order because the two partners sit opposite.
def token(rows):
    pixels=[]
    for row in rows:
        assert len(row)<=16, row
        pixels.append(['.oX#'.index(c) for c in row.center(16,'.')])
    assert len(pixels)==16
    return bytes(sum(((pixels[y+j][x+i]>>bit)&1)<<(7-i) for i in range(8))
                 for y in (0,8) for x in (0,8) for j in range(8) for bit in (0,1))

# Front views. Keep a transparent margin for the coloured silhouette.
red = [
    '######','##XXXXXX##','#XXoXXoXX#','#XXXXXXXX#',
    '##XXXXXXXX##','###o######o###','#o#oooooooo#o#',
    '#oo#o#oo#o#oo#','##oo#oo#oo##','##oooooo##','######']
kris = [
    '####','##oXXo##','##XXooXX##','#XXX##XXX#',
    '##XX#oo#XX##','#X##o##o##X#','##X#oooooo#X##',
    '#X#oo#oo#oo#X#','#X#oo#oo#oo#X#','#X##oooooo##X#','######']
ethan = [
    '######','##XXXXXX##','#XXXXXXXX#','#XX####XX#',
    '##X#oooo#X##','##XXXXXXXX##','#o##########o#',
    '#o#oo#oo#oo#o#','##oo#oo#oo##','#oooooooo#','######']
silver = [
    '###..##','##XXX##X#','#XXXXXXXX##','##XX#XXXXXX#',
    '#XXX#o#XXX#X#','#XX#ooo##X#X#','#X#o##oo##o#X#',
    '#X#oo#oo#oo#X#','#XX#oooooo#XX#','#X##oooo##X#','######']
dealer = [
    '######','##XXXXXX##','#XXoXXoXX#','##XXooooXX##',
    '#XX######XX#','#X#oooooo#X#','#o####oo####o#',
    '#o#Xo####oX#o#','##oooooo##','##ooXXoo##','######']
heads=[red,kris,ethan,silver,dealer]
# The side players face the felt. The left seat is mirrored by the CGB.
side_cap = [
    '######','##XXXXXX##','#XXXXXXXX#','###oo#XXXXX#',
    '#XXXXXXX####','#######oo#X#','#o#ooo#o###',
    '#o#oo#oo##','#oooooo###','##ooo##XX#','######oo#']
side_fringe = [
    '###..##','##XXX##X#','##XXXXXXXX#','#XXXXXXXXXX#',
    '#XX#XX#XXXXX#','#X#o#XX#XXXX#','##o#o#XX##XX#',
    '#o#oo#X#o#X#','#oooo#X#o##','##ooo##XX#','######XX#']
jacket=['##X#oo#X##','#oo#XX#oo#','#oo####oo#','##XX##XX##','###..###']
sleeve=['##X#oo#XX#','#oo#XX#XX#','###X##XX#','#XX#XX##','#######']
seats=[red+jacket,side_cap+sleeve,kris+jacket,side_fringe+sleeve,dealer+jacket]
save('heads.2bpp',b''.join(token(rows+['']*5) for rows in heads))
save('seats.2bpp',b''.join(map(token,seats)))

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
