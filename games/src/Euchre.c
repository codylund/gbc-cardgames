#define EU
#include "table.h"
U h[4][6],size[4],tr,up,maker,out,played[4],wins[2],taken[4],lead,high,best,goal,stick;

const U suitIcon[]={91,93,94,95};
const U px[]={9,5,9,13},py[]={7,5,4,5};
// Opponents play from the inside edge of their seat. The whole
// 16x24 flight sprite clears the seated character, even at rest.
const U fx[]={9,3,9,15},fy[]={HAND_Y,4,3,4};
U effective(U c){return rank(c)==10&&suit(c)==(tr^1)?tr:suit(c);}
U power(U c){
 U s=effective(c);
 if(s==tr&&rank(c)==10)return suit(c)==tr?60:59;
 return (s==tr?40:s==lead?20:0)+(rank(c)?rank(c):13);
}
U options(U p,U discard){
 U i,m=0;
 if(!discard&&lead<4)for(i=0;i<size[p];i++)if(effective(h[p][i])==lead)m|=1<<i;
 return m?m:(1<<size[p])-1;
}
U choices;
const U badgeX[]={141,8,89,136},badgeY[]={104,34,16,34};
void trickCounts(void){
 U i,p,j;
 for(p=0;p<4;p++)for(j=0;j<4;j++){
 i=6+4*p+j;if(i>=19)i++;
 if(p==out||maker>=4){hide_sprite(i);continue;}
 set_sprite_tile(i,40+4*taken[p]+j);set_sprite_prop(i,7);
 move_sprite(i,badgeX[p]+8+8*(j%2),badgeY[p]+16+8*(j/2));
 }}
void table(U sel,const char*msg){
 U p;
 interior(out);seatScores();trickCounts();
 if(maker<4){
 for(p=0;p<6;p++)put(p%3,13+p/3,240+p,p%3==1?6:4);
 for(p=0;p<4;p++)if(played[p]<52)card(px[p],py[p],played[p]);
 }
 if(maker==4&&!secondBid)card(9,5,up);

 if(*msg)center(16,msg,0);
 hand(h[0],size[0],sel,sel<size[0]?choices:255);
}
void bidBoard(void){
 interior(4);seatScores();
 if(!secondBid)card(9,5,up);
 hand(h[0],5,99,255);BOX();
}
U humanBid(U round,U forced){
 U k,sel=forced?1:0,s,i,v,solo,yes;
 for(;;){
 bidBoard();
 if(!forced)for(i=0;i<3;i++)put(3+i,16,19+i,PAPER);
 if(round)label(8,16,"CALL",PAPER);
 else for(i=0;i<6;i++)put(7+i,16,22+i,PAPER);
 for(i=0;i<3;i++)put(15+i,16,28+i,PAPER);
 cursor(sel==2?14:sel?(round?7:6):2,16);
 k=key();
 if(k&J_B)sel=2;
 else if(!(k&J_A)){
 if(k&(J_LEFT|J_RIGHT))sel=forced?3-sel:move(sel,3,k);
 if(k&(J_UP|J_DOWN))sel=sel==1?(forced?2:0):1;
 continue;
 }
 if(!sel)return 4;
 solo=sel==2;s=suit(up);
 if(round){
 v=0;
 for(;;){
 bidBoard();label(2,16,"Trump?",PAPER);
 for(i=0;i<3;i++){
 s=i+(i>=suit(up));put(10+3*i,16,suitIcon[s],PAPER);
 }
 cursor(9+3*v,16);k=key();
 if(k&(J_A|J_B))break;
 v=move(v,3,k);
 }
 if(k&J_B)continue;
 s=v+(v>=suit(up));
 }
 if(!solo)return s;
 yes=1;
 for(;;){
 bidBoard();label(2,16,"Solo?",PAPER);put(8,16,suitIcon[s],INK);
 label(10,16,"YES",PAPER);label(15,16,"NO",PAPER);
 cursor(yes?9:14,16);k=key();
 if(k&J_B)break;
 if(k&J_A){if(yes){out=2;return s;}break;}
 if(k&15)yes=!yes;
 }
 }}
U bid(U p,U round){
 U i,s,c,v,b=0,choice=4,forced=round&&stick&&p==dealer;
 if(!p)return humanBid(round,forced);
 for(s=0;s<4;s++){
 if((s==suit(up))==round)continue;
 tr=s;v=0;
 for(i=0;i<5;i++){
 c=h[p][i];if(effective(c)==s)v+=power(c)>=59?5:rank(c)==0?4:3;
 else if(!rank(c))v+=2;
 }
 if(!round){if(p==dealer)v+=rank(up)==10?5:3;else if((p^2)==dealer)v+=2;}
 if(v>=b){choice=s;b=v;}
 }
 if(b<10&&!forced)return 4;
 if(b>=17)out=p^2;
 return choice;
}
const U turns[]={1,2,3,1, 2,2,3,0, 1,3,3,0, 1,2,0,0, 1,2,3,0};
U advance(U p){return turns[out*4+p];}
U pick(U p,U discard){
 U i,k,a=99,weak=99,w=99,win=99,v;
 choices=options(p,discard);
 if(!p){
 for(i=0;!(choices&(1<<i));i++);
 for(;;){
 table(i,discard?"DISCARD":"");
 k=key();
 if(k&J_A)return i;
 if(k&15)do{i=move(i,size[0],k);}while(!(choices&(1<<i)));
 }}
 for(i=0;i<size[p];i++){
 if(!(choices&(1<<i)))continue;
 v=power(h[p][i]);
 if(v<w){weak=i;w=v;}
 if(v>high&&v<win){a=i;win=v;}
 }
 if(discard||a==99||(lead<4&&(p^2)==best))return weak;
 if(lead==4){
 for(i=0;i<size[p];i++)if(power(h[p][i])>power(h[p][a]))a=i;
 }
 return a;
}
// Vertically foreshorten the back and then the face around the card center.
// Alternate the two unused six-tile ranges so updates stay off screen.
static U flipTiles[96];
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
 move_sprite(i,x+8+8*(i%2),y+16+8*(i/2));
 }
}
// Lift the actual winner from its seat. The remaining faces stay on the
// felt until the window has crossed the full width of the table.
U heldCard;
// Keep the face palette until all six tiles are blank. Swapping VRAM
// banks first flashes unrelated artwork through the transparent edges.
void clearFace(U p){
 U j,ink=cp(played[p]);
 for(j=0;j<6;j++)put(px[p]+j%2,py[p]+j/2,32,ink);
 played[p]=99;
}
void collectTrick(U winner){
 U c=played[winner];
 table(99,"");show();
 heldCard=c;foldFace(c,16,0);foldFace(c,9,6);
 set_sprite_data(12,6,stackFrames);
 set_sprite_data(70,24,stackFrames+96);
 delayf(17);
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
 size[0]=0;table(99,"");card(9,5,52);
 for(i=0;i<5;i++)fly(h[0][i],9,5,handX(5,i),HAND_Y);
 size[0]=5;revealUp();
 for(r=0;r<2;r++){
 for(i=0;i<4;i++){
 p=(dealer+i+1)&3;s=bid(p,r);
 if(s<4){maker=p;tr=s;break;}
 table(99,"");BOX();label(3,16,names[p],PAPER);label(10,16,"PASSES",PAPER);show();delayf(14+9*textRate);
 }
 if(maker<4)break;
 secondBid=1;
 }
 if(maker==4){table(99,"");BOX();center(16,"ALL PASSED",PAPER);show();delayf(38+9*textRate);closeHand();return;}
 // The upcard flip releases its scratch tiles once bidding ends.
 set_bkg_data(240,6,art+252u*16u+96u*tr);
 table(99,"");
 if(!r)card(9,5,up);
 alone=out<4;
 show();eventBand(CALL_BAND,maker,tr);
 if(!r){
 if(!dealer){
 for(i=0;i<5&&orderOf(h[0][i])<orderOf(up);i++);
 table(99,"");slide(h[0],5,i,up,0,HAND_Y);
 for(j=5;j>i;j--)h[0][j]=h[0][j-1];
 h[0][i]=up;
 }else{
 h[dealer][5]=up;
 table(99,"");
 // Only the upcard is public. The dealer discards privately.
 fly(up,9,5,fx[dealer],fy[dealer]);
 }
 size[dealer]=6;
 i=pick(dealer,1);
 if(!dealer)table(99,"");
 removeCard(h[dealer],6,i);size[dealer]=5;
 if(!dealer)slide(h[0],5,i,HIDDEN_DISCARD,0,0);
 else sort(h[dealer],5);
 }
 p=advance(dealer);
 for(t=0;t<5;t++){
 lead=4;high=0;memset(played,99,4);
 for(j=0;j<(out<4?3:4);j++){
 i=pick(p,0);c=h[p][i];
 table(99,"");
 if(p)fly(c,fx[p],fy[p],px[p],py[p]);
 removeCard(h[p],size[p],i);size[p]--;played[p]=c;
 if(!p)slide(h[0],size[0],i,c,px[p],py[p]);
 if(lead==4)lead=effective(c);
 if(power(c)>high){high=power(c);best=p;}
 p=advance(p);
 }
 p=best;wins[p&1]++;collectTrick(p);
 }
 i=maker&1;c=wins[i];if(c<3)i^=1;
 points=c<3?2:c<5?1:out<4?4:2;
 table(99,"");show();eventBand(HAND_BAND,i,points|(c<3?16:c==5?32:0));closeHand();
}
#include "matchup.h"
void main(void){
 U k,i;
 init();goal=10;stick=0;
 for(;;){
 if(title("EUCHRE")&J_B){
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
