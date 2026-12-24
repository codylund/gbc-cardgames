"""Run from games with 'python src/test_seats.py Euchre'."""
import io
exec(open('src/test_routes.py').read().split('for t in range(2300)')[0])
state=io.BytesIO();g.save_state(state)
def force(_):m[sym['dealer']]=d
g.hook_register(1,sym['deal'],force,None)
for d in range(4):
 state.seek(0);g.load_state(state)
 picked=landed=confirmed=False
 for t in range(3200):
  if t%22==0:
   if 22 in m[0x9a00:0x9a14] and m[0x9a02]==6:g.button('right',4)
   else:g.button('a',4)
  g.tick(1,False)
  if m[sym['maker']]>=4 or m[0xfe90]!=120 or m[0xfe92]!=64:continue
  assert m[sym['secondBi']]==0
  assert 138 not in (m[0,0x9904],m[0,0x990e],m[0,0x98a9])
  y,x,tile=m[0xfe00:0xfe03]
  if y and tile==138:assert x==104 and y==74,(d,t,x,y)
  if not picked:
   if y and tile==96+2*(m[sym['up']]%13):
    if (x,y)==(80,56):confirmed=True
    if d:landed|=(x,y)==[(0,0),(32,78),(80,40),(128,78)][d]
    else:landed|=y==112 and 40<=x<=120
   if m[sym['size']+d]==6:
    assert confirmed and landed,(d,confirmed,landed)
    for i in range(4):
     assert tuple(m[0xfe90+4*i:0xfe94+4*i])==(120+8*(i//2),12+8*(i%2),64+i,7 if m[sym['tr']]<2 else 6)
    assert (m[0xfe4d]-8,m[0xfe4c]-16)==[(128,104),(24,68),(64,24),(128,68)][d]
    picked=True
  if sum(m[sym['taken']:sym['taken']+4])==5:
   assert picked
   print('dealer',d,'direct pickup, no deck through five tricks',flush=True)
   break
 else:raise Exception((d,row(16)))
g.stop(False)
