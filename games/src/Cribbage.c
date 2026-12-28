#include "table.h"
#include "cribbage_rules.h"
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

 if(!impactAge){tone(195);delayf(6);tone(235);}
 dialog(p,why);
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
 show();riffle();dealing=1;
 for(i=0;i<12;i++){
 x=handX(6,i/2);
 if((i+1+dealer)&1)fly(52,9,7,x,4);
 else fly(h[0][i/2],9,7,x,HAND_Y);
 }
 dealing=0;
}
#include "cribbage_cpu.h"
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
 for(t=0;t<16;t++){
 static const U travel[]={0,1,2,3,4,5,5,6,6,7,7,8,7,7,7,8};
 U offset=travel[t];
 moveFace(x,16+8*HAND_Y+(raised[sel]?offset-8:-offset));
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
 U i,k,sel=0,num=0,focus=0,first=1;
 startThinking();
 dealCards();
 // Fast dealing still provides 96 frames for the 60 evaluations.
 crib[2]=h[1][dropA];crib[3]=h[1][dropB];
 removeCard(h[1],6,dropB);removeCard(h[1],5,dropA);
 crib[0]=crib[1]=99;
 memset(raised,0,6);
 for(;;){
 discardView(focus?9:sel,9);
 if(first){prepareBoard();endFlight();vsync();commitBoard();}
 actionStrip();
 label(num==2?7:6,16,num==2?"CONFIRM":"DISCARD 2",6);
 if(focus)put(6,16,220,6);
 if(first){slideStrip(1);first=0;}
 // Latch the entire dialog and the card positions together, including
 // the first DISCARD prompt and the switch to CONFIRM.
 prepareBoard();endFlight();vsync();commitBoard();
 set_win_tiles(5,1,11,1,map+325);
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
 dismissStrip();discardPair();dialog(0,"TWO TO CRIB");dialog(1,"TWO TO CRIB");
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
void northHand(void){
 static const char left[]="4332322132212110";
 put(12,1,59,6);put(13,1,left[used[1]],6);
}
void playview(U sel){
 U i,legal=0,mask=pegOptions(0);

 packHand();board();totalBadge();
 northHand();
 for(i=0;i<2;i++)if(piled[i])faceDown(pileX[i],pileY[i],BACK_INK);
 for(i=0;i<n;i++)pegCard(i);
 for(i=0;i<4;i++)if(mask&(1<<i))legal|=1<<slots[i];
 hand(remaining,remainingCount,sel<4?slots[sel]:99,legal);
}
U pick(U p){
 U legal=pegOptions(p),sel,k;
 if(!legal)return 9;
 if(p)return cpuPeg(legal);
 sel=firstLegal(legal);
 for(;;){
 playview(sel);k=key();
 if(k&J_A)return sel;
 sel=nextLegal(sel,4,legal,k);
 }
}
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
 slideEnd=ROW_START;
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
 if(!go){playview(9);dialog(p,p?"CPU CALLS GO!":"YOU CALL GO!");go=1;p^=1;continue;}
 award(last,1,"LAST CARD");collectCount();p=last^1;go=0;continue;
 }
 c=h[p][i];
 // Update the count at takeoff.
 if(p)used[1]|=1<<i;
 spread();slot=p?0:slots[i];
 // Leave two objects per scanline free for the dust.
 if(slideEnd==32||(!p && slideEnd+6*(remainingCount-1)>32)){
 liftPeg();for(v=0;v<8;v++){slidePeg();vsync();}
 settleRow();slideEnd=ROW_START;
 }
 if(!p){
 tailEnd=slideEnd;pivot=slideEnd+6*slot;
 for(v=0;v<remainingCount;v++)if(v!=slot){
 movingFace(tailEnd,remaining[v],handX(remainingCount,v));tailEnd+=6;
 }
 }
 slam=v=peg(c);
 fly(c,p?12:handX(remainingCount,slot),p?1:HAND_Y,pegX(n),PEG_Y);
 if(!p){used[0]|=1<<i;packHand();hand(remaining,remainingCount,99,255);}
 settleRow();
 owner[n]=p;
 total+=val(c);stack[n++]=c;last=p;rest--;
 playview(9);show();
 if(v)award(p,v,total==31?"31!":total==15?(v==2?"FIFTEEN!":"15 COMBO"):n>1&&rank(stack[n-2])==rank(c)?(v==2?"PAIR!":v==6?"TRIPLET":"QUADS"):"RUN!");else settlePlay();
 if(done()){collectCount();return;}
 if(total==31){collectCount();go=0;p^=1;}
 else if(!rest){award(p,1,"LAST");collectCount();}
 else if(!go)p^=1;
 }

}
// Fold returned cards into the deck or the north hand indicator.
void landBacks(U count,U x,U y){
 backs(count,8,8);
 if(y==7)card(x,y,52);else northHand();
 show();vsync();releaseCards();delayf(4);
}
void clearDeal(void){
 U i,k=0;
 packHand();
 for(i=0;i<remainingCount;i++)route(k++,handX(remainingCount,i),HAND_Y,9,7);
 if(used[1]!=15)route(k++,12,1,9,7);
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
 if(rank(starter)==10)award(dealer,2,"HEELS");else dialog(dealer^1,"CUTS THE DECK");
 // The four kept backs travel to the north player before pegging.
 used[0]=used[1]=piled[0]=piled[1]=0;
 for(i=0;i<4;i++)route(i,6+2*i,4,12,1);
 board();hand(h[0],4,99,255);landBacks(4,12,1);
 if(!done())pegging();
 clearDeal();
 if(!done())countDeal();
}
#include "matchup.h"
void main(void){
 U a,b,k;
 init();
 for(;;){
 if(title()&J_B){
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
 matchup();
 do{
 shuffle(52);a=deck[5];b=deck[17];dealer=rank(b)<rank(a);
 interior(4);scoreBadge(0);scoreBadge(1);hide_sprite(CHIP);hide_sprite(SHADOW);
 card(9,7,52);fly(a,9,7,9,HAND_Y);fly(b,9,7,9,4);
 dialog(rank(a)==rank(b)?4:dealer,rank(a)==rank(b)?"TIE! CUT AGAIN.":dealer?"CPU DEALS.":"YOU DEAL.");
 route(0,9,HAND_Y,9,7);route(1,9,4,9,7);
 interior(4);scoreBadge(0);scoreBadge(1);card(9,7,52);landBacks(2,9,7);
 }while(rank(a)==rank(b));
 while(!done()){deal();dealer^=1;}
 finish(score[0]>=121);
 }}
