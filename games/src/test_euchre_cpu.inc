// Seat 1 bids with seat 3 opposite. Cards are zero-based, A..K per suit.
U bids[][5] = {
 {8,9,11,21,34},     // three small trumps, just below the bid threshold
 {0,8,9,21,34},      // exactly ten
 {10,23,0,12,34},    // both bowers, ace and king
 {10,23,0,13,34},    // sixteen, keep the partner
 {10,21,22,34,35},   // left bower belongs to suit 1 on the second round
 {8,9,21,34,47}      // weak tie in round two, last suit wins when forced
};
up=12;lead=4;dealer=0;out=4;
memcpy(h[1],bids[0],5);
assert(cpuBid(1,0,0)==4);
dealer=3;assert(cpuBid(1,0,0)==0);    // partner pickup bonus
dealer=1;assert(cpuBid(1,0,0)==0);    // own pickup
dealer=0;
memcpy(h[1],bids[1],5);assert(cpuBid(1,0,0)==0 && out==4);
memcpy(h[1],bids[2],5);up=8;assert(cpuBid(1,0,0)==0 && out==3);
out=4;memcpy(h[1],bids[3],5);assert(cpuBid(1,0,0)==0 && out==4);
up=9;memcpy(h[1],bids[4],5);assert(cpuBid(1,1,0)==1);
up=12;memcpy(h[1],bids[5],5);assert(cpuBid(1,1,0)==4);
dealer=1;assert(cpuBid(1,1,1)==3 && out==4);
up=10;assert(cpuBid(1,0,0)==0);       // picking up a jack
U cards[]={8,23,22,24,13,10};
memcpy(h[1],cards,6);size[1]=6;tr=0;lead=4;high=0;
assert(cpuPick(1,0,options(1,0))==5); // lead right bower
assert(cpuPick(1,1,options(1,1))==2); // discard weakest
lead=1;high=30;best=2;
assert(options(1,0)==28 && cpuPick(1,0,options(1,0))==3); // cheapest winner
best=3;assert(cpuPick(1,0,options(1,0))==2);              // protect partner
best=2;high=40;assert(cpuPick(1,0,options(1,0))==2);      // cannot win
lead=0;high=53;assert(cpuPick(1,0,options(1,0))==1);      // left bower
// Every nonhuman seat must obey the effective suit, even when void.
for(U p=1;p<4;p++)for(tr=0;tr<4;tr++)for(lead=0;lead<=4;lead++){
 for(U n=1;n<=5;n++){
  for(U i=0;i<n;i++)h[p][i]=cards[i];
  size[p]=n;
  for(high=0;high<=60;high++){
   U mask=options(p,0),i=cpuPick(p,0,mask);
   assert(i<n && (mask&(1<<i)));
  }
 }
}
