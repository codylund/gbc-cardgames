// Six cards followed by the two discard indices and utility for each owner.
U deals[][12]={
 {4,17,30,49,5,21, 4,5,56, 4,5,70},       // preserve three fives and jack
 {12,25,8,17,21,48, 2,5,30, 2,4,41},      // pair to own crib
 {0,3,13,16,27,43, 0,4,34, 0,2,47},       // avoid helping the opponent
 {3,4,5,8,9,10, 4,5,61, 4,5,61}           // same-suit run
};
for(U d=0;d<4;d++)for(dealer=0;dealer<2;dealer++){
 U *expected=deals[d]+6+3*dealer;
 memcpy(h[1],deals[d],6);
 startThinking();
 for(U i=0;i<60;i++){
  assert(thinking && aiI<aiJ && aiJ<6 && sample==i%4);
  thinkStep();
 }
 assert(!thinking && dropA==expected[0] && dropB==expected[1]);
 assert(bestKeep==expected[2] && !memcmp(h[1],deals[d],6));
}
// Four candidates, preceding cards, count of preceding cards, used mask, slot.
U plays[][11]={
 {4,3,2,1, 0,0,0,0, 0,0,1},     // avoid leading five
 {4,3,2,1, 9,0,0,0, 1,0,0},     // fifteen
 {4,3,2,1, 9,5,0,0, 2,0,1},     // avoid 21
 {4,3,2,1, 9,12,5,0, 3,0,0},    // exactly 31
 {4,3,2,1, 9,12,5,16, 4,0,9},   // go at 30
 {4,3,2,1, 9,12,5,0, 3,1,1},    // scoring five already used
 {9,1,6,8, 14,0,0,0, 1,0,1},    // pair
 {9,1,6,8, 14,27,0,0, 2,0,1},   // triplet
 {9,1,6,8, 14,27,40,0, 3,0,1},  // quads
 {9,1,6,8, 2,0,0,0, 2,0,1},     // complete 3,A,2
 {9,11,12,10, 0,0,0,0, 0,0,0}   // equal values prefer first
};
for(U j=0;j<sizeof(plays)/sizeof(plays[0]);j++){
 U *p=plays[j];
 memcpy(h[1],p,4);memcpy(stack,p+4,4);
 n=p[8];used[1]=p[9];total=0;
 for(U i=0;i<n;i++)total+=val(stack[i]);
 assert(cpuPeg(pegOptions(1))==p[10]);
}
for(total=0;total<=31;total++)for(used[1]=0;used[1]<16;used[1]++){
 U mask=0;
 n=0;
 for(U i=0;i<4;i++){
  h[1][i]=i*3;
  if(!(used[1]&(1<<i)) && 1+3*i<=31-total)mask|=1<<i;
 }
 U slot=cpuPeg(pegOptions(1));
 assert(pegOptions(1)==mask);
 if(!mask)assert(slot==9);else assert(slot<4 && (mask&(1<<slot)));
}
