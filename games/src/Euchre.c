#define EU
#include "table.h"
#include "euchre_rules.h"
const U px[]={9,5,9,13},py[]={8,7,4,7};
// Opponents play from the inside edge of their seat. The whole
// 16x24 flight sprite clears the seated character, even at rest.
const U fx[]={9,3,9,15},fy[]={HAND_Y,7,3,7};
const U badgeX[]={141,8,89,136},badgeY[]={104,48,18,48};
void trickCounts(void){
 U i,p,j;
 for(p=0;p<4;p++)for(j=0;j<4;j++){
 i=6+4*p+j;if(i>=19)i++;
 if(p==out||maker>=4){hide_sprite(i);continue;}
 set_sprite_tile(i,40+4*taken[p]+j);set_sprite_prop(i,7);
 move_sprite(i,badgeX[p]+8+8*(j%2),badgeY[p]+16+8*(j/2));
 }
 // Mirror the south tally across the felt. Slots 36..39 remain above
 // the rail throughout play and are clear of the ribbon and seat sprites.
 for(j=0;j<4;j++){
 i=36+j;
 if(maker>=4){hide_sprite(i);continue;}
 set_sprite_tile(i,64+j);set_sprite_prop(i,tr<2?7:6);
 move_sprite(i,8+160-15-badgeX[0]+8*(j%2),badgeY[0]+16+8*(j/2));
 }}
void table(U sel){
 U p;
 interior(out);seatScores();trickCounts();
 if(maker<4){
 for(p=0;p<4;p++)if(played[p]<52)card(px[p],py[p],played[p]);
 }
 if(maker==4&&!secondBid)card(9,5,up);

 hand(h[0],size[0],sel,sel<size[0]?choices:255);
}
const palette_color_t accent[]={D,G,W,RGB(6,6,9)};
U humanBid(U round,U forced){
 U k,s=suit(up),i,v=0,holding;
 unsigned start,elapsed;
 // Ribbon edges occupy tiles 192..207 until the previous hand ends.
 if(!round)set_bkg_data(BUTTON_TILE,3,art+BUTTON_TILE*16u);
 for(;;){
 table(99);show();actionStrip();set_bkg_palette(1,1,accent);
 if(!forced){
 cap(1,1);for(i=0;i<3;i++)put(3+i,16,228+i,6);
 }
 cap(7,0);
 if(round)label(9,16,"CALL",6);
 else for(i=0;i<6;i++)put(9+i,16,14+i,6);
 for(i=0;i<(round?4:6);i++)put(9+i,17,219,1);
 for(i=0;i<9;i++)put(16+i%3,15+i/3,i,1);
 rise();
 do{k=key();}while(!(k&(forced?J_A:J_A|J_B)));
 if(k&J_A){
 holding=0;start=sys_time;
 while(joypad()&J_A){
 vsync();elapsed=sys_time-start;
 if(elapsed>=299){put(12,16,53,1);put(15,17,219,1);show();out=2;break;}
 if(elapsed>=12&&!holding){
 holding=1;actionStrip();prompt(4,0,"SOLO");label(12,16,"0/5S",1);show();
 }
 if(elapsed>=12){
 if(!(elapsed%60))put(12,16,48+elapsed/60,1);
 if(elapsed==12||!(elapsed%30))put(6+elapsed/30,17,219,1);
 show();
 }
 }
 }else s=4;
 table(99);show();set_bkg_palette(1,1,goldInk);
 if(s==4||!round)return s;
 do{
 actionStrip();label(2,16,"TRUMP",6);
 for(i=0;i<3;i++)put(10+3*i,16,suitIcon[i+(i>=suit(up))],6);
 put(9+3*v,16,220,6);
 if(k&J_A)rise();
 k=key();
 if(k&J_A)return v+(v>=suit(up));
 v=move(v,3,k);
 }while(!(k&J_B));
 out=4;
 }
}
#include "euchre_cpu.h"
U bid(U p,U round){
 U forced=round&&stick&&p==dealer;
 return p?cpuBid(p,round,forced):humanBid(round,forced);
}
const U turns[]={1,2,3,1, 2,2,3,0, 1,3,3,0, 1,2,0,0, 1,2,3,0};
U advance(U p){return turns[out*4+p];}
U pick(U p,U discard){
 U i,k,j=0;
 choices=options(p,discard);
 if(p)return cpuPick(p,discard,choices);
 i=firstLegal(choices);
 for(;;){
 table(i);
 if(discard){
 if(!j)show();
 actionStrip();label(7,16,"DISCARD",6);
 if(!j)slideStrip(1);
 j=1;
 }
 k=key();
 if(k&J_A){if(discard)dismissStrip();return i;}
 if(k&15)i=nextLegal(i,size[0],choices,k);
 }
}
// Vertically foreshorten the back and then the face around the card center.
// Alternate the two unused six-tile ranges so updates stay off screen.
static U flipTiles[128];
// Reuse the upcard tiles after bidding. A six-pixel inset centers the
// 20px face (plus its shadow) on line 72 without moving the other cards.
void prepareSide(U x,U c){
 U i;
 memset(flipTiles,0,sizeof(flipTiles));
 for(i=0;i<6;i++){
 const U*src=art+16u*ct(c,i);
 memcpy(flipTiles+16*i+12,src,4);
 memcpy(flipTiles+16*i+32,src+4,12);
 }
 set_bkg_data(SIDE_TILE(x),8,flipTiles);
}
static const U flipHeights[]={18,13,7,2,7,13,18};
void revealUp(void){
 U f,c,y,h,src,dst,i,base;
 const U*row;
 delayf(fastCards?2:5);
 for(f=0;f<7;f++){
 h=flipHeights[f];c=f<4?52:up;base=(f&1)?249:243;
 memset(flipTiles,0,sizeof(flipTiles));
 for(i=0;i<h;i++){
 y=(21-h)/2+i;
 src=h==2?0:(20u*i+(h-1)/2)/(h-1);
 dst=(y/8)*32+(y%8)*2;
 row=art+16u*ct(c,(src/8)*2)+2*(src%8);
 flipTiles[dst]=row[0];flipTiles[dst+1]=row[1];
 flipTiles[dst+16]=row[16];flipTiles[dst+17]=row[17];
 }
 set_bkg_data(base,6,flipTiles);
 for(i=0;i<6;i++)put(9+i%2,5+i/2,base+i,cp(c));
 vsync();show();if(!fastCards)vsync();
 }
 card(9,5,up);vsync();show();tone(175);delayf(fastCards?3:7);
}
// Two compressed views of the actual card face precede the edge and back.
// Build them before lifting the card so the visible tiles never change.
void foldFace(U c,U h,U base){
 U y,src,dst;
 const U *row;
 memset(flipTiles,0,96);
 for(y=0;y<h;y++){
 src=20u*y/(h-1);dst=(21-h)/2+y;
 dst=(dst/8)*32+(dst%8)*2;
 row=art+16u*ct(c,(src/8)*2)+2*(src%8);
 flipTiles[dst]=row[0];flipTiles[dst+1]=row[1];
 flipTiles[dst+16]=row[16];flipTiles[dst+17]=row[17];
 }
 set_sprite_data(base,6,flipTiles);
}
void trickSprite(U x,U y,U base,U ink){
 U i;
 for(i=0;i<6;i++){
 set_sprite_tile(i,base+i);set_sprite_prop(i,ink);
 }
 moveFace(x+8,y+16);
}
// Lift the actual winner from its seat. The remaining faces stay on the
// felt until the window has crossed the full width of the table.
U heldCard;
// Keep the face palette until all six tiles are blank. Swapping VRAM
// banks first flashes unrelated artwork through the transparent edges.
void clearFace(U p){
 U j,ink=cp(played[p]);
 for(j=0;j<((p&1)?8:6);j++)put(px[p]+j%2,py[p]+j/2,32,ink);
 played[p]=99;
}
void collectTrick(U winner){
 U c=played[winner];
 table(99);show();
 heldCard=c;foldFace(c,16,0);foldFace(c,9,6);
 set_sprite_data(12,6,stackFrames);
 set_sprite_data(70,24,stackFrames+96);

 clearFace(winner);
 loadFlight(c);
 vsync();
 positionFlight(px[winner],py[winner],12,7,0);
 vsync();show();
 eventBand(TRICK_BAND,winner,c);
}
// Striped rows 53..83 center on 68. Faces use 21 visible rows,
// while the edge and stack frames are centered in a 24-row canvas.
#define BAND_FACE_Y 58
#define BAND_STACK_Y 57
void captureCard(U winner,U t){
 U j;
 // Keep the capture inside the ribbon, below the north tally.
 U correction=winner==2?lift[t]+lift[t]/2:lift[t];
 correction+=((BAND_FACE_Y-56)*ease[t]+64)/128;
 positionFlight(px[winner],py[winner],12,7,t);
 for(j=0;j<6;j++)shadow_OAM[j].y+=correction;
}
void clearTrick(void){
 U p;
 for(p=0;p<4;p++)if(played[p]<52)clearFace(p);
 show();
}
void bankTrick(U winner){
 U t,x,y;
 const U face[]={0,0,6,12,70,76,138,138};
 const U scale[]={82,82,82,82,82,88,88,88,88,0,0,0,6,6,12,12};
 // Turn the captured face into the collected stack in the same spot.
 for(t=0;t<8;t++){
 trickSprite(96,t<3?BAND_FACE_Y:t<6?BAND_STACK_Y:BAND_FACE_Y,face[t],t<3?cp(heldCard):BACK_INK);
 vsync();
 }
 trickSprite(96,BAND_STACK_Y,82,BACK_INK);vsync();
 set_sprite_data(0,18,stackFrames+480);
 for(t=0;t<16;t++){
 x=96+((int)(badgeX[winner]-96)*ease[t])/128;
 y=BAND_STACK_Y+((int)(badgeY[winner]-5-BAND_STACK_Y)*ease[t])/128-lift[t]/2;
 trickSprite(x,y,scale[t],BACK_INK);
 exitBand(t);
 }
 endFlight();taken[winner]++;trickCounts();vsync();
}
void closeHand(void){
 // Only a passed-out hand or a lone partner leaves cards to gather.
 if(size[0]){gatherFan(handX(5,0),HAND_Y,9,5);size[0]=0;}
}
void deal(void){
 U i,j,p,t,c,r,s,points;
 secondBid=0;
 shuffle(24);up=deck[20];out=maker=lead=4;wins[0]=wins[1]=0;memset(taken,0,4);
 memset(played,99,4);
 for(i=0;i<4;i++){
 p=(dealer+1+i)&3;size[p]=5;
 for(j=0;j<5;j++)h[p][j]=deck[j<2?2*i+j:8+3*i+j-2];
 sort(h[p],5);
 }
 size[0]=0;table(99);card(9,5,52);
 show();riffle();dealing=1;
 for(i=0;i<5;i++)fly(h[0][i],9,5,handX(5,i),HAND_Y);
 dealing=0;size[0]=5;revealUp();
 for(r=0;r<2;r++){
 for(i=0;i<4;i++){
 p=(dealer+i+1)&3;s=bid(p,r);
 if(s<4){maker=p;tr=s;break;}
 if(p){table(99);strcpy(headline,names[p]);strcat(headline," PASSES");dialog(p,headline);}
 }
 if(maker<4)break;
 secondBid=1;
 }
 if(maker==4){table(99);dialog(4,"ALL PASSED");closeHand();return;}
 set_sprite_data(64,4,art+252u*16u+64u*tr);
 table(99);
 if(!r)card(9,5,up);
 alone=out<4;
 show();WY_REG=32;eventBand(CALL_BAND,maker,tr);
 if(!r){
 if(!dealer){
 for(i=0;i<5&&orderOf(h[0][i])<orderOf(up);i++);
 table(99);slide(h[0],5,i,up,0,HAND_Y);
 for(j=5;j>i;j--)h[0][j]=h[0][j-1];
 h[0][i]=up;
 }else{
 h[dealer][5]=up;
 table(99);
 // Only the upcard is public. The dealer discards privately.
 fly(up,9,5,fx[dealer],fy[dealer]);
 }
 size[dealer]=6;
 i=pick(dealer,1);
 c=h[dealer][i];
 if(!dealer)table(99);
 removeCard(h[dealer],6,i);size[dealer]=5;
 if(!dealer)slide(h[0],5,i,c,9,DISCARD_Y);
 else sort(h[dealer],5);
 }
 p=advance(dealer);
 for(t=0;t<5;t++){
 lead=4;high=0;memset(played,99,4);
 for(j=0;j<(out<4?3:4);j++){
 i=pick(p,0);c=h[p][i];
 table(99);
 if(lead==4)lead=effective(c);
 s=power(c);
 if(s>high){high=s;best=p;slam=1;}
 if(p&1)prepareSide(px[p],c);
 if(p)fly(c,fx[p],fy[p],px[p],py[p]);
 removeCard(h[p],size[p],i);size[p]--;played[p]=c;
 if(!p)slide(h[0],size[0],i,c,px[p],py[p]);
 table(99);show();settlePlay();
 p=advance(p);
 }
 p=best;wins[p&1]++;collectTrick(p);
 }
 i=maker&1;c=wins[i];if(c<3)i^=1;
 points=c<3?2:c<5?1:out<4?4:2;
 table(99);show();eventBand(HAND_BAND,i,points|(c<3?16:c==5?32:0));closeHand();
}
#include "matchup.h"
void main(void){
 U k,i;
 init();goal=10;stick=0;
 for(;;){
 if(title()&J_B){
 for(;;){
 settingsScreen();
 option(0,"FIRST TO",goal==10?"10":goal==5?"5":"7");
 option(1,"DEALER",stick?"STICK":"PASS");
 k=menuInput();
 if(k&J_B)break;
 if(menuRow==5&&(k&(J_A|J_START)))break;
 if(k&(J_LEFT|J_RIGHT)){
 if(menuRow==0){
 i=move(goal==10?2:goal==5?0:1,3,k);goal=i==0?5:i==1?7:10;
 }else if(menuRow==1)stick=!stick;
 }
 }
 if(k&J_B)continue;
 }
 dealer=rnd(4);matchup();
 while(score[0]<goal&&score[1]<goal){deal();dealer=(dealer+1)&3;}
 set_bkg_data(172,36,art+172u*16u);
 finish(score[0]>=goal);
 }}
