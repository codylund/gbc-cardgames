# Run on the host to check scoring functions and bowers.
import pathlib, subprocess, tempfile
p=pathlib.Path
defs='typedef unsigned char U;\n#include <string.h>\n#include <assert.h>\n#define rank(c) ((c)%13)\n#define suit(c) ((c)/13)\n'
crib='#include "cribbage_rules.h"\n'
eu='#include "euchre_rules.h"\n'
def run(source,tests):
 with tempfile.TemporaryDirectory() as d:
  c=p(d)/'test.c'
  c.write_text(defs+source+'\nint main(){\n'+tests+'}\n')
  subprocess.run(['cc','-std=c99','-I.',str(c),'-o',d+'/check'],check=True)
  subprocess.run([d+'/check'],check=True,timeout=30)
run(crib,"""
U perfect[]={4,17,30,49}, same[]={0,2,6,8}, dbl[]={1,14,2,15};
assert(count(perfect,43,0)==29);
count(same,19,0);assert(flush==4);
count(same,19,1);assert(flush==0);
count(same,10,1);assert(flush==5);
count(dbl,3,0);assert(runs==12 && pairs==4);
stack[0]=3;stack[1]=1;n=2;total=6;assert(peg(2)==3);
stack[0]=2;stack[1]=15;stack[2]=28;n=3;total=9;assert(peg(41)==12);
n=0;total=21;assert(peg(12)==2);
total=5;assert(peg(10)==2);
""")
run(eu,"""
for(tr=0;tr<4;tr++){
 U l=(tr^1)*13+10,r=tr*13+10;
 lead=tr^1;assert(suitIcon[tr]==(tr?92+tr:91));assert(effective(l)==tr && power(r)>power(l));
 assert(power(l)>power(13*tr)&&power(13*tr+8)>power(lead*13));
 assert(power(lead*13)>power((tr^2)*13));
 size[0]=5;
 h[0][0]=(tr^2)*13;h[0][1]=l;h[0][2]=(tr^1)*13;h[0][3]=r;h[0][4]=tr*13;
 assert(options(0,0)==4);
 lead=tr;assert(options(0,0)==26);
 lead=tr^3;assert(options(0,0)==31);
 lead=4;assert(options(0,0)==31);
 lead=tr;assert(options(0,1)==31);
 size[0]=2;assert(options(0,0)==2);
 lead=tr^1;assert(options(0,0)==3);
}
""")
print('Rules checks passed')
# The animated groups must account for the same score as the rules engine.
groups=p('spotlight.h').read_text().split('const palette_color_t')[0]
run(crib+groups+'''\n#include <stdlib.h>\n''',"""
U a[5],i,j,m,len,v,pts;
for(long k=0;k<50000;k++){
 for(i=0;i<5;i++){
  do{
   a[i]=rand()%52;
   for(j=0;j<i&&a[j]!=a[i];j++);
  }while(j<i);
 }
 starter=a[4];v=count(a,starter,k%2);combinations(a);
 assert(matchCount>0 && matchCount<=20);
 pts=0;
 for(i=0;i<matchCount;i++){
  m=matches[i];len=0;
  for(j=0;j<5;j++)len+=(m>>j)&1;
  for(j=0;j<i;j++)assert(m!=matches[j] || kinds[i]!=kinds[j]);
  pts+=kinds[i]==0?0:kinds[i]<=2?2:kinds[i]==5?1:len;
 }
 assert(pts==v);
}
""")
print('Combination display checks passed')

# Exercise the cartridge's CPU code with no input or graphics stubs.
for game, source in [('euchre', eu), ('cribbage', crib)]:
 run(source + 'U dealer, thinking;\n#include "' + game + '_cpu.h"\n',
     '#include "test_' + game + '_cpu.inc"\n')
 print(game, 'CPU checks passed')

run("""
U byRank;
enum {J_RIGHT=1,J_LEFT=2,J_UP=4,J_DOWN=8};
#include "cards.h"
""","""
U hand[]={51,13,1,0,20,3},suits[]={0,1,3,13,20,51},ranks[]={0,13,1,3,20,51};
sort(hand,6);assert(!memcmp(hand,suits,6));
byRank=1;sort(hand,6);assert(!memcmp(hand,ranks,6));
for(U n=1;n<=6;n++){
 for(U i=0;i<n;i++){
  U copy[6];memcpy(copy,hand,6);removeCard(copy,n,i);
  for(U j=0;j<n-1;j++)assert(copy[j]==hand[j+(j>=i)]);
 }
 for(U mask=1;mask<(1<<n);mask++){
  U legal[6],count=0;
  for(U i=0;i<n;i++)if(mask&(1<<i))legal[count++]=i;
  assert(firstLegal(mask)==legal[0]);
  for(U i=0;i<count;i++){
   U prev=legal[(i+count-1)%count],next=legal[(i+1)%count];
   assert(nextLegal(legal[i],n,mask,J_LEFT)==prev);
   assert(nextLegal(legal[i],n,mask,J_UP)==prev);
   assert(nextLegal(legal[i],n,mask,J_RIGHT)==next);
   assert(nextLegal(legal[i],n,mask,J_DOWN)==next);
   assert(nextLegal(legal[i],n,mask,0)==legal[i]);
  }
 }
}
""")
print('Shared sorting, removal and all 120 nonempty selection masks passed')
