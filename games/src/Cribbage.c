#include "table.h"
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
void faceDown(U x,U y,U ink){
 U i;for(i=0;i<6;i++)put(x+i%2,y+i/2,234+i,ink);
}
void board(void){
 interior(4);seatScores();
 if(cribDown)faceDown(3,4,BACK_INK);
 if(starter<52)card(15,4,starter);
}
void award(U p,U points,const char*why){
 if(!points)return;
 score[p]+=points;if(score[p]>121)score[p]=121;seatScores();

 tone(195);delayf(6);tone(235);
 dialog(why,"");
}
U done(void){return score[0]>=121||score[1]>=121;}
U shownTotal=99,baseTile=243;
#include "spotlight.h"
// Six face-down cards at the far seat. The two outside backs go
// to the crib, keeping the four hidden cards centered.
void dealtBoard(U start,U count){
 U i;
 board();
 if(starter==99)card(9,7,52);
 if(dealer)marker(count>4?129:112,36);
 for(i=0;i<count;i++)card(start+2*i,4,52);
}
void dealCards(void){
 U i,x;
 board();if(dealer)marker(129,36);
 card(9,7,52);
 if(LCDC_REG&LCDCF_WINON){show();sweep(1,0);set_bkg_palette(7,1,colors+28);}
 for(i=0;i<12;i++){
 x=handX(6,i/2);
 if((i+1+dealer)&1)fly(52,9,7,x,4);
 else fly(h[0][i/2],9,7,x,HAND_Y);
 }
}
// Evaluate one of the 60 discard samples per frame, while cards travel.
const U samples[]={2,18,34,50};
U aiI,aiJ,sample,kept[4],dropA,dropB;
int bestKeep,keep;
void thinkStep(void){
 U i,z,m=h[1][aiI],q=h[1][aiJ],b;
 if(!sample){
 for(i=z=0;i<6;i++)if(i!=aiI&&i!=aiJ)kept[z++]=h[1][i];
 keep=0;
 }
 keep+=count(kept,samples[sample],0);
 if(++sample<4)return;
 sample=0;
 b=(rank(m)==rank(q)||val(m)+val(q)==15)?7:0;
 if(val(m)==5||val(q)==5)b+=5;
 if(dealer)keep+=b;else keep-=b;
 if(keep>bestKeep){bestKeep=keep;dropA=aiI;dropB=aiJ;}
 if(++aiJ==6){aiI++;aiJ=aiI+1;if(aiI==5)thinking=0;}
}
// Raised cards remain in their original slots until confirmation.
U raised[6],picks[2];
void discardView(U sel,U skip){
 U i,x,y;
 if(crib[0]==99)dealtBoard(4,6);else dealtBoard(6,crib[1]==99?5:4);
 for(i=0;i<6;i++)if(i!=skip&&h[0][i]<52){
 x=handX(6,i);y=HAND_Y-raised[i];
 if(i==sel)highlight(x,y,h[0][i]);else card(x,y,h[0][i]);
 }
}
void toggle(U sel){
 U j,t,x=8+8*handX(6,sel);
 // Lift only this card off the felt. Keep the prompt intact during the slide.
 clearSlot(handX(6,sel));
 if(raised[sel])for(j=0;j<2;j++)put(handX(6,sel)+j,HAND_Y-1,32,0);
 loadFlight(h[0][sel]);
 for(t=0;t<=8;t++){
 for(j=0;j<6;j++)move_sprite(j,x+8*(j%2),16+8*HAND_Y+8*(j/2)+(raised[sel]?t-8:-t));
 if(!t)show();
 vsync();
 }
 raised[sel]^=1;
}
void prepareBoard(void){
 U i;
 // Stage both VRAM planes so an animated row never changes mid-scanline.
 // Use the review scratch area only while the table is visible.
 for(i=0;i<18;i++){
 memcpy(sheets[0]+32u*i,map+20u*i,20);
 memcpy(sheets[1]+32u*i,pal+20u*i,20);
 }
 memcpy(old,map,360);memcpy(attr,pal,360);
}
void commitBoard(void){sheetDMA(0);sheetDMA(1);VBK_REG=0;}
void discardPair(void){
 U i,k=0,end=8,middle=8;
 dealtBoard(6,4);
 for(i=0;i<6;i++){
 if(raised[i]){route(k++,handX(6,i),HAND_Y-1,3,4);continue;}
 if(k==1)card(handX(6,i),HAND_Y,h[0][i]);
 else{movingFace(end,h[0][i],handX(6,i));end+=6;if(!k)middle=end;}
 }
 route(2,4,4,3,4);route(3,14,4,3,4);
 backs(4,middle,end);
 for(i=0;i<2;i++)removeCard(h[0],6-i,picks[i]);
 cribDown=1;dealtBoard(6,4);hand(h[0],4,99,255);
 show();vsync();releaseCards();
}
void choose(void){
 U i,k,sel=0,num=0,focus=0;
 bestKeep=-100;aiI=sample=0;aiJ=thinking=1;
 dealCards();
 // Fast dealing still provides 96 frames for the 60 evaluations.
 crib[2]=h[1][dropA];crib[3]=h[1][dropB];
 removeCard(h[1],6,dropB);removeCard(h[1],5,dropA);
 crib[0]=crib[1]=99;
 memset(raised,0,6);
 for(;;){
 discardView(focus?9:sel,9);BOX();
 center(16,num==2?"CONFIRM":"DISCARD 2",PAPER);
 if(focus)cursor(5,16);
 // Commit the change from DISCARD to CONFIRM in one vertical blank.
 if(old[326]!=map[326]){
 vsync();set_bkg_attributes(0,16,20,1,pal+320);set_bkg_tiles(0,16,20,1,map+320);
 memcpy(old+320,map+320,20);memcpy(attr+320,pal+320,20);
 }
 show();vsync();endFlight();
 k=key();
 if(focus){if(k&J_A)break;focus=0;continue;}
 if(num==2&&(k&J_DOWN)){focus=1;continue;}
 if(k&J_A){
 if(raised[sel])num--;
 else if(num<2)num++;
 else continue;
 toggle(sel);focus=num==2;
 }else sel=move(sel,6,k);
 }
 num=0;
 for(i=6;i--; )if(raised[i]){
 picks[num]=i;crib[num++]=h[0][i];
 }
 discardPair();
}
// Ten tile columns fit between the left margin and the total badge.
// Each play beyond five covers half of the next two oldest cards.
U width;
U pegX(U i){
 if(i<overlap)return 5+i;
 return width>5?5+2*i-overlap:handX(width,i);
}
void pegCard(U i){
 U c=stack[i],x=pegX(i),ink=cp(c);
 if(i>=overlap){card(x,PEG_Y,c);return;}
 put(x,PEG_Y,144+rank(c),ink);
 put(x,PEG_Y+1,157+suit(c),ink);
 put(x,PEG_Y+2,161,ink);
}
void totalBadge(void){
 U i;
 if(total!=shownTotal){
 baseTile=baseTile==243?247:243;
 if(total<10)set_bkg_data(baseTile,4,pegBadges+64u*total);
 else{
 set_bkg_data(baseTile,2,pegBadges+32u*(29+total/10));
 set_bkg_data(baseTile+2,2,pegBadges+32u*(20+total%10));
 }
 shownTotal=total;
 }
 for(i=0;i<4;i++)put(15+i%2,8+i/2,baseTile+i/2+2*(i%2),0);
}
U owner[8],piled[2];
const U pileX[]={14,6},pileY[]={11,4};
U remaining[4],slots[4],remainingCount;
void packHand(void){
 U i;
 remainingCount=0;
 for(i=0;i<4;i++)if(!(used[0]&(1<<i))){
 slots[i]=remainingCount;remaining[remainingCount++]=h[0][i];
 }
}
void playview(U sel){
 U i,legal=0;

 packHand();board();totalBadge();
 if(used[1]!=15)faceDown(11,1,BACK_INK);
 for(i=0;i<2;i++)if(piled[i])faceDown(pileX[i],pileY[i],BACK_INK);
 for(i=0;i<n;i++)pegCard(i);
 for(i=0;i<remainingCount;i++)if(total+val(remaining[i])<=31)legal|=1<<i;
 hand(remaining,remainingCount,sel<4?slots[sel]:99,legal);
}
U legal(U p,U i){return !(used[p]&(1<<i))&&total+val(h[p][i])<=31;}
U pick(U p){
 U i,k,sel=9,c;
 int v,b=-100;
 for(i=0;i<4;i++)if(legal(p,i)){
 if(!p){sel=i;break;}
 c=h[1][i];v=peg(c)*10+val(c);
 if(total+val(c)==5||total+val(c)==21)v-=8;
 if(v>b){sel=i;b=v;}
 }
 if(p||sel==9)return sel;
 for(;;){
 playview(sel);k=key();
 if(k&J_A)return sel;
 do{sel=move(sel,4,k);}while(!legal(0,sel));
 }}
void collectCount(void){
 U i,p,count=n;
 for(i=0;i<n;i++){
 p=owner[i];route(i,pegX(i),PEG_Y,pileX[p],pileY[p]);
 if(i<overlap)bx[i]-=4;
 }
 n=0;playview(9);backs(count,8,8);
 for(i=0;i<count;i++)piled[owner[i]]=1;
 total=0;playview(9);show();vsync();releaseCards();
}
// At most four cards move at once. Newer cards get lower OAM
// indices so they pass over the old faces without exceeding 10 sprites.
void spread(void){
 U i,j,base;
 width=n+1;
 overlap=width>5?2*(width-5):0;
 base=overlap?overlap-1:0;
 i=n;n=base;playview(9);n=i;
 if(base){
 // Complete the stationary face until its neighbor slides over it.
 U x=5+base,ink=cp(stack[base-1]);
 put(x,PEG_Y,162,ink);put(x,PEG_Y+1,163,ink);put(x,PEG_Y+2,ct(0,5),ink);
 }
 slideEnd=6;
 for(i=n;i>base;){
 U c=stack[--i],x=pegX(i)+(i<overlap||!base?1:2);
 // Keep Y hidden until liftPeg. Flight slots 0..5 belong to the next card.
 for(j=0;j<6;j++){
 set_sprite_prop(slideEnd+j,cp(c));set_sprite_tile(slideEnd+j,ct(c,j));
 shadow_OAM[slideEnd+j].x=8+8*x+8*(j%2);
 }
 if(i<overlap){
 set_sprite_tile(slideEnd,144+rank(c));set_sprite_tile(slideEnd+1,162);
 set_sprite_tile(slideEnd+2,157+suit(c));set_sprite_tile(slideEnd+3,163);
 set_sprite_tile(slideEnd+4,161);
 }
 slideEnd+=6;
 }
}
void settleRow(void){
 U i;
 for(i=0;i<n;i++)pegCard(i);
 prepareBoard();releaseCards();vsync();commitBoard();tailEnd=slideEnd=0;
}
void pegging(void){
 U p=dealer^1,i,c,v,slot,go=0,last=0,rest=8;
 used[0]=used[1]=piled[0]=piled[1]=n=total=0;
 while(rest&&!done()){
 i=pick(p);
 if(i==9){
 if(!go){playview(9);dialog(p?"CPU calls go!":"You call go!","");go=1;p^=1;continue;}
 score[last]++;collectCount();p=last^1;go=0;continue;
 }
 c=h[p][i];
 // Lift the last north card out of its stack at takeoff.
 if(p)used[1]|=1<<i;
 spread();slot=p?0:slots[i];
 if(!p){
 // If both rows won't fit into OAM, make room at center first.
 if(slideEnd+6*(remainingCount-1)>30){
 liftPeg();for(v=0;v<8;v++){slidePeg();vsync();}
 settleRow();slideEnd=6;
 }
 tailEnd=slideEnd;pivot=slideEnd+6*slot;
 for(v=0;v<remainingCount;v++)if(v!=slot){
 movingFace(tailEnd,remaining[v],handX(remainingCount,v));tailEnd+=6;
 }
 }
 fly(c,p?11:handX(remainingCount,slot),p?1:HAND_Y,pegX(n),PEG_Y);
 if(!p){used[0]|=1<<i;packHand();hand(remaining,remainingCount,99,255);}
 settleRow();
 owner[n]=p;
 v=peg(c);total+=val(c);stack[n++]=c;last=p;rest--;
 playview(9);show();
 if(v)award(p,v,total==31?"31!":total==15?(v==2?"Fifteen!":"15 combo"):n>1&&rank(stack[n-2])==rank(c)?(v==2?"Pair!":v==6?"Triplet":"Quads"):"Run!");else delayf(fastCards?8:15);
 if(done()){collectCount();return;}
 if(total==31){collectCount();go=0;p^=1;}
 else if(!rest){award(p,1,"Last");collectCount();}
 else if(!go)p^=1;
 }

}
// Keep returned cards visible as a stack until the next scene.
void landBacks(U count,U x,U y){
 backs(count,8,8);faceDown(x,y,BACK_INK);show();vsync();releaseCards();delayf(4);
}
void clearDeal(void){
 U i,k=0;
 packHand();
 for(i=0;i<remainingCount;i++)route(k++,handX(remainingCount,i),HAND_Y,9,7);
 if(used[1]!=15)route(k++,11,1,9,7);
 for(i=0;i<2;i++)if(piled[i])route(k++,pileX[i],pileY[i],9,7);
 route(k++,3,4,9,7);route(k++,15,4,9,7);
 interior(4);seatScores();landBacks(k,9,7);
}
void deal(void){
 U i,cut;
 shuffle(52);starter=99;cribDown=0;
 for(i=0;i<12;i++)h[(i+1+dealer)%2][i/2]=deck[i];
 sort(h[0],6);choose();
 // Cut four to 36 cards from the 40-card stock.
 cut=4+rnd(33);
 dealtBoard(6,4);hand(h[0],4,99,255);card(9,7,52);
 show();delayf(fastCards?5:10);
 starter=deck[12+cut];
 dealtBoard(6,4);hand(h[0],4,99,255);
 fly(52,9,7,15,4);
 dealtBoard(6,4);hand(h[0],4,99,255);
 if(rank(starter)==10)award(dealer,2,"HEELS");else show();
 // The four kept backs travel to the north player before pegging.
 used[0]=used[1]=piled[0]=piled[1]=0;
 for(i=0;i<4;i++)route(i,6+2*i,4,11,1);
 board();hand(h[0],4,99,255);landBacks(4,11,1);
 if(!done())pegging();
 clearDeal();
 if(!done())countDeal();
}
void main(void){
 U a,b,k;
 init();
 for(;;){
 if(title("CRIBBAGE")&J_B){
 for(;;){
 settingsScreen();
 option(0,"SORT BY",byRank?"RANK":"SUIT");
 option(1,"CARD SPEED",fastCards?"FAST":"NORMAL");
 k=menuInput();
 if(k&J_B)break;
 if(menuRow==5&&(k&(J_A|J_START)))break;
 if(k&(J_LEFT|J_RIGHT)){
 if(menuRow==0)byRank=!byRank;
 if(menuRow==1)fastCards=!fastCards;
 }
 }
 if(k&J_B)continue;
 }
 do{
 shuffle(52);a=deck[5];b=deck[17];dealer=rank(b)<rank(a);
 interior(4);scoreBadge(0);scoreBadge(1);hide_sprite(CHIP);hide_sprite(SHADOW);
 card(9,7,52);fly(a,9,7,9,HAND_Y);fly(b,9,7,9,4);
 dialog(rank(a)==rank(b)?"Tie!":dealer?"CPU deals.":"You deal.",rank(a)==rank(b)?"Cut again.":"");
 route(0,9,HAND_Y,9,7);route(1,9,4,9,7);
 interior(4);scoreBadge(0);scoreBadge(1);card(9,7,52);landBacks(2,9,7);
 }while(rank(a)==rank(b));
 while(!done()){deal();dealer^=1;}
 finish(score[0]>=121);
 }}
