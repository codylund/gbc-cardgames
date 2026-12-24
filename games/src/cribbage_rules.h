U cribDown,h[2][6],crib[4],starter,stack[8],n,total,used[2],left[2],fif,pairs,runs,flush,nobs;
// Constant-time lookups keep each discard evaluation inside a flight frame.
const U cardRank[]={0,1,2,3,4,5,6,7,8,9,10,11,12,0,1,2,3,4,5,6,7,8,9,10,11,12,0,1,2,3,4,5,6,7,8,9,10,11,12,0,1,2,3,4,5,6,7,8,9,10,11,12};
const U cardSuit[]={0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,3,3,3,3,3};
const U cardValue[]={1,2,3,4,5,6,7,8,9,10,10,10,10,1,2,3,4,5,6,7,8,9,10,10,10,10,1,2,3,4,5,6,7,8,9,10,10,10,10,1,2,3,4,5,6,7,8,9,10,10,10,10};
#undef rank
#undef suit
#define rank(c) cardRank[(c)]
#define suit(c) cardSuit[(c)]
#define val(c) cardValue[(c)]
U count(U*a,U cut,U box){
 U freq[13],values[5],i,j,sum=0,c,len=0,mult=1;
 memset(freq,0,13);fif=pairs=runs=nobs=0;flush=4;
 for(i=0;i<5;i++){
 c=i==4?cut:a[i];
 values[i]=val(c);sum+=values[i];
 pairs+=2*freq[rank(c)]++;
 if(i<4){
 if(suit(c)!=suit(a[0]))flush=0;
 if(rank(c)==10&&suit(c)==suit(cut))nobs=1;
 }}
 if(flush){if(suit(cut)==suit(a[0]))flush++;else if(box)flush=0;}
 for(i=0;i<=13;i++){
 if(i<13&&freq[i]){len++;mult*=freq[i];}
 else{if(len>=3)runs=len*mult;len=0;mult=1;}
 }
 // Five cards, four by excluding one, and triples by excluding pairs.
 if(sum==15)fif=2;
 for(i=0;i<5;i++){
 if(sum-values[i]==15)fif+=2;
 for(j=0;j<i;j++){
 c=values[i]+values[j];
 if(c==15)fif+=2;
 if(sum-c==15)fif+=2;
 }}
 return fif+pairs+runs+flush+nobs;
}
U peg(U c){
 U i,r=rank(c),lo=r,hi=r,k=1,v=total+val(c),pts=(v==15||v==31)?2:0;
 unsigned seen=1u<<r;
 for(i=n;i&&rank(stack[i-1])==r;i--)k++;
 if(k>1)return pts+k*(k-1);
 for(i=n;i;i--){
 r=rank(stack[i-1]);if(seen&(1u<<r))break;
 seen|=1u<<r;
 if(r<lo)lo=r;if(r>hi)hi=r;
 if(n+2-i>=3&&hi-lo==n+1-i)k=hi-lo+1;
 }
 return pts+(k>=3?k:0);
}

// Bit positions refer to original slots, even after the display compacts.
U pegOptions(U p){
 U i,mask=0;
 for(i=0;i<4;i++)if(!(used[p]&(1<<i))&&total+val(h[p][i])<=31)mask|=1<<i;
 return mask;
}
