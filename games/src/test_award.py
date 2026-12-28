"""Replay the end of a trick with controlled hand totals for both teams."""
import io,sys,re
from pathlib import Path
from pyboy import PyBoy
sym={n:int(a,16) for a,n in re.findall(r'([0-9A-F]{8})  _(\w+)',Path('Euchre.map').read_text())}
g=PyBoy('Euchre.gbc',window='null',sound_emulated=False)
g.set_emulation_speed(0);m=g.memory
g.tick(340,False)
for t in range(5100):
 if t%45==10:g.button('a',4)
 g.tick(1,False)
 if sum(m[sym['taken']:sym['taken']+4])==5:break
else:raise AssertionError('no complete hand')
save=io.BytesIO();g.save_state(save)
for team,kind,points in [(0,0,1),(1,1,2),(0,2,2),(1,2,4),(0,2,4)]:
 save.seek(0);g.load_state(save)
 m[sym['maker']]=team^(kind==1)
 m[sym['wins']+team]=5 if kind==2 else 3
 m[sym['wins']+1-team]=5-m[sym['wins']+team]
 m[sym['out']]=team^2 if points==4 else 4
 # Kris wins alone. The user's five unplayed cards must stay behind
 # the page until the player dismisses the award.
 if points==4 and not team:
  m[sym['maker']]=2
  m[sym['out']]=0
  m[sym['size']]=5
  m[sym['h']:sym['h']+5]=[0,8,9,10,11]
 path=[]
 for t in range(450):
  if t%40==10:g.button('a',4)
  g.tick(1,True)
  if m[sym['panelCou']]!=24 or m[0xff4b]!=7:continue
  if points==4 and not team:
   assert m[sym['size']]==5 and m[0,0x9985]==96
  if m[0xfe2a]==6 and m[0xfe28]:
   path.append((m[0xfe29],m[0xfe28]))
   if len(path)==14:g.screen.image.resize((480,432),0).save(f'/tmp/reward{points}{kind}.png')
  if m[sym['score']+team]:
   assert m[sym['score']+team]==points and m[sym['score']+1-team]==0
   assert path[0]==(80,76) and path[-1]==((124 if team else 44),22) and len(set(path))>12,path
   line=bytes(m[sym["headline"]:sym["headline"]+26]).split(bytes([0]))[0]
   assert line==((b"RED + KRIS",b"ETHAN + SILVER")[team]+(b" MADE IT",b" EUCHRE!",b" MARCH!")[kind]),line
   assert m[0xff4a]==0 and m[0,0x9c80]==246
   g.tick(40,True)
   assert m[0xfe30] in (146,147) and m[0xfe32]==18
   assert not any(m[0xfe34:0xfea0:4]), 'seat or counter over result'
   if points==4 and not team:
    assert m[sym['size']]==5
    g.button('a',4)
    revealed=[]
    for _ in range(110):
     g.tick(1,True)
     if m[0xff4b]>7:
      revealed.append(m[0xff4b])
      assert m[sym['size']]==0 and m[0,0x9985]==32 and m[0,0x98a9]==138
     if m[0xff4a]==32:break
    assert len(set(revealed))>=10 and revealed==sorted(revealed),revealed
   print(team,kind,points,'arrived',flush=True);break
 else:raise AssertionError((team,kind,points,path))
g.stop(False)
