#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "art.h"
#include "room.h"
typedef unsigned char U;
#define F RGB(2,12,12)
#define W RGB(31,30,26)
#define D RGB(3,4,9)
#define G RGB(31,24,8)
#define R RGB(26,4,8)
#define M RGB(12,30,22)
const palette_color_t colors[]={
 F,W,M,D, F,G,W,D, F,D,W,D, F,R,W,D,
 F,RGB(31,27,20),RGB(30,9,10),D, F,D,RGB(31,26,8),RGB(18,10,2),
 D,M,W,G, F,RGB(22,1,5),RGB(31,26,8),RGB(18,10,2)};
const palette_color_t goldInk[]={F,D,RGB(14,18,17),D};
const palette_color_t lightInk[]={D,W,RGB(30,6,10),RGB(10,22,31)};
const palette_color_t timber[]={W,RGB(29,20,12),RGB(19,10,8),D};
const palette_color_t cast[]={F,RGB(31,27,20),RGB(30,6,10),D,
 F,RGB(31,26,19),RGB(10,22,31),D,
 F,RGB(31,26,19),RGB(29,7,13),D,
 F,RGB(31,26,19),RGB(31,30,27),D};
U fastCards,byRank,inRoom,textRate=1,frameType;
U map[360],pal[360],old[360],attr[360],deck[52],score[2],dealer;
unsigned seed=4531;
U rnd(U n){
 if(!seed)seed=321;seed^=seed<<7;seed^=seed>>9;seed^=seed<<8;
 return seed%n;
}
void shuffle(U n){
 U i,j,c;
 for(i=0;i<n;i++){
 j=rnd(i+1);c=i;
#ifdef EU
 c=(i/6)*13+(i%6?i%6+7:0);
#endif
 deck[i]=deck[j];deck[j]=c;
 }
}
#define rank(c) ((c)%13)
#define suit(c) ((c)/13)
void tone(U n){
 NR11_REG=0x99;NR12_REG=0x82;NR13_REG=n;NR14_REG=0xc6;
}
void clear(void){
 U i;
 if(inRoom){
 for(i=6;i<40;i++)hide_sprite(i);
 set_bkg_palette(1,1,colors+4);set_bkg_palette(6,1,colors+24);set_bkg_palette(4,1,colors+16);inRoom=0;
 }
 memset(map,32,360);memset(pal,0,360);}
void put(U x,U y,U t,U p){unsigned i=y*20u+x;map[i]=t;pal[i]=p;}
void label(U x,U y,const char*s,U p){while(*s&&x<20)put(x++,y,*s++,p);}
void center(U y,const char*s,U p){label((20-strlen(s))/2,y,s,p);}
void bar(U y,const char*s){memset(map+20u*y,32,20);memset(pal+20u*y,6,20);center(y,s,6);}
void num(U x,U y,U n,U p){
#ifndef EU
 if(n>=100)put(x++,y,'1',p);
#endif
 if(n>=10)put(x++,y,48+n/10%10,p);
 put(x,y,48+n%10,p);
}
void show(void){
 U y;unsigned i;
 for(y=0,i=0;y<18;y++,i+=20){
 if(memcmp(old+i,map+i,20)||memcmp(attr+i,pal+i,20)){
 set_bkg_attributes(0,y,20,1,pal+i);set_bkg_tiles(0,y,20,1,map+i);
 memcpy(old+i,map+i,20);memcpy(attr+i,pal+i,20);
 }}
}
void delayf(U n){while(n--)vsync();}
U key(void){
 U k;
 show();
 while(joypad())vsync();
 do{vsync();seed+=17;k=joypad();}while(!k);
 tone(k&J_A?210:100);
 return k;
}
void next(void){while(!(key()&(J_A|J_START|J_B)));}
// Composite sprites use OAM coordinates, with the hardware offsets included.
#define GRID_X(x,i) ((x)+8*((i)%2))
#define GRID_Y(y,i) ((y)+8*((i)/2))
void moveFace(U x,U y){
 // Publish all six tiles together, even if VBlank falls inside the loop.
 DISABLE_OAM_DMA;
 U i;for(i=0;i<6;i++)move_sprite(i,GRID_X(x,i),GRID_Y(y,i));
 ENABLE_OAM_DMA;
}
void seat(U pos,U id,U x,U y,U flip){
 U j,i=20+pos*4;
 for(j=0;j<4;j++,i++){
 set_sprite_tile(i,20+id*4+(j^flip));
 set_sprite_prop(i,(id==2?1:0)|(flip?32:0));
 move_sprite(i,GRID_X(x+8,j),GRID_Y(y+16,j));
 }}
// The first contact (11), rebound (13) and landing (15) share a
// clock with the jolts. Fast play still shows each pulse and reset.
U slam;
#ifdef EU
// All 40 objects are occupied. Stamp the two clear felt cells beside
// the destination in VBlank, leaving the tallies and seats untouched.
U *dustCells;
#else
// Keep dust ahead of the pegging row so earlier cards cannot mask it.
#define PUFF 6
#define ROW_START 8
#endif
void flightFrame(U t){
 if(!slam || t<11){vsync();return;}
 U d=3-((t-11)>>1), shake=t&1?d:0;
#ifdef EU
 if(t==11)dustCells=(U*)0x9800+(shadow_OAM[0].y<60?6*32:10*32)+(shadow_OAM[0].x/8-2);
 vsync();
 VBK_REG=1;dustCells[0]=2;dustCells[3]=34;VBK_REG=0;
 dustCells[0]=dustCells[3]=63-d;
#else
 U x=shadow_OAM[0].x;
 set_sprite_prop(PUFF,2);set_sprite_prop(PUFF+1,2|S_FLIPX);
 set_sprite_tile(PUFF,3-d);set_sprite_tile(PUFF+1,3-d);
 move_sprite(PUFF,x-8,96-shake);move_sprite(PUFF+1,x+16,96-shake);
 vsync();
#endif
 SCY_REG=shake;
 if(fastCards||t==15){vsync();SCY_REG=0;}
 if(t==15){
#ifdef EU
 dustCells[0]=dustCells[3]=32;
 VBK_REG=1;dustCells[0]=dustCells[3]=0;VBK_REG=0;
#else
 hide_sprite(PUFF);hide_sprite(PUFF+1);
#endif
 slam=0;
 }
}
void roomBackground(void){
 if(!inRoom){
 // Continue the floor beneath the screen during impact.
 set_bkg_tiles(0,18,20,1,roomMap+300);set_bkg_attributes(0,18,20,1,roomMap+640);
 set_bkg_palette(1,1,goldInk);set_bkg_palette(6,1,lightInk);set_bkg_palette(4,1,timber);inRoom=1;
 }
 memcpy(map,roomMap+300,20);memcpy(pal,roomMap+640,20);
 memcpy(map+20,roomMap,340);memcpy(pal+20,roomMap+340,340);
}
void clearColumn(U x);
void interior(U away){
 U i;roomBackground();
 // Keep exposed felt in the hand on the same VRAM bank as the cards.
 // Otherwise the LCD can briefly interpret a blank tile as window art.
 for(i=4;i<16;i++)clearColumn(i);
 if(away<4)for(i=20+4*away;i<24+4*away;i++)hide_sprite(i);

#ifdef EU
 if(away!=1)seat(1,1,8,64,1);
 if(away!=2)seat(2,2,72,8,0);
 if(away!=3)seat(3,3,136,64,0);
#else
 seat(3,4,72,8,0);
#endif
}
#ifdef EU
#define CHIP 19
#define SHADOW 23
#else
// OAM slots 6..29 carry the four sliding cards during a play.
#define CHIP 38
#define SHADOW 39
#endif
void marker(U x,U y){
 set_sprite_tile(SHADOW,68);set_sprite_prop(SHADOW,5);move_sprite(SHADOW,x+8,y+17);
 set_sprite_tile(CHIP,19);set_sprite_prop(CHIP,5);move_sprite(CHIP,x+8,y+16);
}
#define PLAQUE ((U)(128u+ROOM_TILES+EDGE_TILES))
void scoreColumn(U x,U id,U color){
 put(x,0,PLAQUE+id,color);put(x,1,PLAQUE+id+1,color);
 if(color==14)put(x,2,(U)(PLAQUE+(SCORE_TILES-2u)),12);
 else put(x,2,(U)(PLAQUE+(SCORE_TILES-1u)),(x==19||(x>0&&x<10))?44:12);
}
void scoreBadge(U p){
 U n=score[p],i,j,x;
#ifdef EU
 U faces=2,extra=(n>=10);
#else
 U faces=1,extra=(n>=10)+(n>=100);
#endif
 scoreColumn(p?19:0,20+8*faces+2*p,12);
 scoreColumn(p?17-2*faces-extra:2+2*faces+extra,24+8*faces+4*extra+2*p,12);
 x=p?19-2*faces:1;
 for(i=0;i<faces;i++){
 j=p*faces+i;
 scoreColumn(x,20+4*j,14);scoreColumn(x+1,22+4*j,14);
 x+=2;
 }
 x=p?18-2*faces:1+2*faces+extra;
 scoreColumn(x,2*(n%10),14);
 if(n>=10)scoreColumn(x-1,2*(n/10%10),14);
 if(n>=100)scoreColumn(x-2,2,14);
}
#ifdef EU
// Align each dealer button with the eight-pixel rail.
const U dealerX[]={128,24,64,128},dealerY[]={104,68,24,68};

#endif
void seatScores(void){
 scoreBadge(0);scoreBadge(1);
#ifdef EU
 marker(dealerX[dealer],dealerY[dealer]);
#else
 if(dealer)marker(112,36);else marker(27,78);
#endif
}
U ct(U c,U i){if(c>=52)return 138+i;return i<2?96+2*rank(c)+i:120+4*suit(c)+i;}
#define BACK_INK 3
U cp(U c){return c>=26?BACK_INK:2;}
#include "hand.h"
const U confettiLift[]={0,3,6,9,11,12,13,13,13,12,11,9,6,3,1,0};
// Cribbage's pegging curve, sampled once for every card path. Land on
// frame 11, rebound along the path, then settle again on frame 15.
const U lift[]={0,3,9,12,13,12,11,9,6,3,1,0,1,3,1,0};
const U ease[]={1,3,13,32,59,88,100,110,118,124,127,128,127,124,127,128};

// The face and back tiles (96..143) are already resident in VRAM.
// Never rewrite a tile while the previous sprite can still be on screen.
void loadFlight(U c){
#ifndef EU
 if(slam)set_sprite_data(0,3,art+60u*16u);
#endif
 U i;
 for(i=0;i<6;i++){
 set_sprite_tile(i,ct(c,i));set_sprite_prop(i,cp(c));
 }
}
void positionFlight(U sx,U sy,U dx,U dy,U t){
 U x,y;
 x=8+sx*8+((int)(dx-sx)*ease[t])/16;
 y=16+sy*8+((int)(dy-sy)*ease[t])/16;
#ifdef EU
 // The side faces sit six pixels below tile row seven. Carry the
 // same offset through the landing, pickup and winner capture.
 if(sy==7 && sx!=9)y+=dx==12?(6u*(128-ease[t])+64)/128:6;
 else if(dy==7 && (dx==3||dx==15))y+=(6u*ease[t]+64)/128;
 // The north rail touches the bottom of the portrait. Keep that
 // short vertical move straight and give side plays a shallow arc.
 // Keep the short play above the hand from overshooting its landing.
 if(sy!=3 && dy!=3 && !(sy==HAND_Y && dy==8))y-=(sx==3||sx==15)?lift[t]/3:lift[t];
#else
 // The deck starts six pixels into row seven.
 if(sy==7)y+=(6u*(128-ease[t])+64)/128;
 y-=sy==1?lift[t]/3:lift[t];
#endif
 moveFace(x,y);
}
void endFlight(void){
 DISABLE_OAM_DMA;
 U i;for(i=0;i<6;i++)hide_sprite(i);
 ENABLE_OAM_DMA;
}
#include "motion.h"
#ifndef EU
U thinking,slideEnd,tailEnd,pivot;
void slideFaces(U from,U to,U amount){
 for(;from<to;from++)shadow_OAM[from].x-=amount;
}
#define PEG_Y 8
U overlap;
// Latch every moving card together before erasing the background row.
void prepareBoard(void);
void commitBoard(void);
void liftPeg(void){
 U i;
 prepareBoard();
 for(i=ROW_START;i<slideEnd;i++)shadow_OAM[i].y=16+8*PEG_Y+8*(((U)(i-ROW_START)%6)/2);
 vsync();commitBoard();
}
// Move the newer cards twice as far as the one they are covering.
void slidePeg(void){
 slideFaces(ROW_START,slideEnd,1);
 if(overlap && slideEnd>ROW_START)slideFaces(ROW_START,slideEnd-6,1);
}
void movingFace(U start,U c,U x){
 DISABLE_OAM_DMA;
 U j;
 for(j=0;j<6;j++,start++){
 set_sprite_prop(start,cp(c));set_sprite_tile(start,ct(c,j));
 move_sprite(start,GRID_X(8+8*x,j),GRID_Y(16+8*HAND_Y,j));
 }
 ENABLE_OAM_DMA;
 clearSlot(x);
}
void thinkStep(void);
#endif
void fly(U c,U sx,U sy,U dx,U dy){
 U t;
 loadFlight(c);
 if(sy==HAND_Y)clearSlot(sx);
 positionFlight(sx,sy,dx,dy,0);
#ifdef EU
 // Latch the flying face before replacing the upcard with felt.
 if(sy==5 && dy!=HAND_Y)vsync();
 show();
#else
 if(slideEnd>ROW_START)liftPeg();else show();
#endif
 tone(55);
 for(t=0;t<16;t+=fastCards?2:1){
 positionFlight(sx,sy,dx,dy,t+fastCards);
#ifndef EU
 if(thinking)thinkStep();

 if(fastCards||t&1){
 slidePeg();
 if(tailEnd){slideFaces(slideEnd,pivot,255);slideFaces(pivot,tailEnd,1);}
 }
#endif
 flightFrame(t+fastCards);
 }
#ifdef EU
 // A dealer takes the upcard directly. Never stamp a card over a seat.
 if(dx==3||dx==15||dy==3){vsync();endFlight();return;}
#endif
 card(dx,dy,c);show();vsync();
 endFlight();tone(160);
}
// One narrow back per scanline lets even an eight-card count fly together.
U bx[8],by[8],tx[8],ty[8];
void route(U i,U x,U y,U dx,U dy){
 bx[i]=12+x*8;by[i]=20+y*8;tx[i]=dx;ty[i]=20+8*dy;
#ifndef EU
 if(dy==7)ty[i]+=4; // Center the 16px collection back on the same deck.
#endif
 i*=2;
 set_sprite_tile(i,94);set_sprite_tile(i+1,95);
 set_sprite_prop(i,BACK_INK);set_sprite_prop(i+1,BACK_INK);
}
void backs(U count,U middle,U end){
 U i,t,x,y,f,step=fastCards?2:1;
#ifndef EU
 prepareBoard();
#endif
 tone(55);vsync();
 for(t=0;t<=16;t+=step){
 f=t?ease[t-1]:0;
 for(i=0;i<count;i++){
 x=bx[i]+((int)(12+8*tx[i]-bx[i])*f)/128;
 y=by[i]+((int)(ty[i]-by[i])*f)/128;
 move_sprite(2*i,x,y);move_sprite(2*i+1,x,y+8);
 }
#ifndef EU
 if(t){
 slideFaces(8,middle,(U)-step);
 slideFaces(middle,end,step);
 }
 vsync();
 if(!t)commitBoard();
#else
 if(!t)show();
 vsync();
#endif
 }
 tone(160);
}
void releaseCards(void){
 U i;for(i=0;i<32;i++)hide_sprite(i);
}
// Fold the title fan into the deck before changing screens.
void gatherFan(U x,U y,U dx,U dy){
 U i,j;
 for(i=0;i<5;i++){
 route(i,x,y,dx,dy);
 if(y==HAND_Y)clearSlot(x);else for(j=0;j<6;j++)put(x+j%2,y+j/2,32,0);
 x+=2;
 }
 backs(5,8,8);card(dx,dy,52);show();vsync();
 for(i=0;i<10;i++)hide_sprite(i);
 delayf(3);
}
#include "cards.h"
#ifdef EU
#include "ribbon.h"
const palette_color_t enamel[]={F,D,G,RGB(30,6,9), F,D,G,W};
#endif
#ifndef EU
// A repeated strip lets one DMA request shift all 12 diagonal phases
// even while the CPU is preparing the next set of scoring graphics.
__at (0xD300) U speedLines[384];
U phase;
void scrollLines(void){
 U bank;
 if(!(LCDC_REG&LCDCF_WINON))return;
 bank=VBK_REG;VBK_REG=1;
 HDMA1_REG=0xd3;HDMA2_REG=phase;
 HDMA3_REG=14;HDMA4_REG=128;HDMA5_REG=11;
 VBK_REG=bank;
 phase=phase==176?0:phase+16;
}
#endif
void init(void){
 DISPLAY_OFF;LCDC_REG=0x03;set_bkg_data(0,243,art);VBK_REG=1;
#ifdef EU
 gb_decompress(windowArt,(U*)panels);set_bkg_data(0,128,(U*)panels);
 gb_decompress(euBootData,euBoot);gb_decompress(euTrimData,euTrim);
#else
 gb_decompress(windowArt,boot);
 set_1bpp_colors(1,2);set_bkg_1bpp_data(0,128,boot);
 gb_decompress(feltData,felt);gb_decompress(bootData,boot);
#endif
 set_bkg_data(128,ROOM_TILES,roomTiles);set_bkg_data((U)(128u+ROOM_TILES),EDGE_TILES,edgeArt);VBK_REG=0;
 // Signed background tiles 96..127 live above the sprite range. Mirror
 // them once for sprites. Tiles 128..143 already share both ranges.
 set_sprite_data(94,2,littleBack);set_sprite_data(96,32,art+96u*16u);
#ifdef EU
 set_sprite_data(20,20,players);
#else
 set_sprite_data(36,4,players);
 LCDC_REG|=LCDCF_WIN9C00;WY_REG=0;
 VBK_REG=1;set_bkg_data(231,13,slashTiles);
 VBK_REG=0;
 memcpy(speedLines,slashTiles+16,192);
 memcpy(speedLines+192,speedLines,192);
 add_VBL(scrollLines);
#endif
 set_sprite_data(68,1,art+241u*16u);
 VBK_REG=1;set_bkg_data(PLAQUE,SCORE_TILES,plaques);VBK_REG=0;
#ifdef EU
 set_sprite_data(19,1,art+233u*16u);
#else

 set_sprite_data(19,1,art+240u*16u);
#endif
 set_bkg_palette(0,8,colors);set_sprite_palette(0,8,colors);set_sprite_palette(0,2,cast);set_sprite_palette(4,1,cast+12);
#ifdef EU
 set_sprite_data(40,24,badges);set_sprite_palette(6,2,enamel);setupRibbon();gb_decompress(euGameData,euGame);
#endif
 clear();memset(old,255,360);show();DISPLAY_ON;SHOW_SPRITES;
 NR52_REG=128;NR50_REG=119;NR51_REG=17;
}
void keycap(U x,U y,U b,const char*text){
 U i;
 for(i=0;i<4;i++)put(x+i%2,y+i/2,197+b*4+i,4);
 x+=3;
 while(*text){
 for(i=0;i<7 && "BACKGIN"[i]!=*text;i++);
 if(i<7){put(x,y,i*2,0);put(x,y+1,i*2+1,0);}
 x++;text++;
 }
}
#define PAPER 10
#define INK 11
void panel(U top,U bottom){
 U x,y,t,left=top==15?1:0,right=19-left;
 const U*edge=edgeIds+38u*frameType;
 for(y=top;y<=bottom;y++){
 for(x=left;x<=right;x++){
 t=32;
 if(y==top)t=x==left?0:x==right?2:1;
 else if(y==bottom)t=x==left?4:x==right?5:1;
 else if(x==left||x==right)t=3;
 if(inRoom&&t<6)put(x,y,*edge++,12);else put(x,y,t,PAPER);
 }}
}
#define BOX() panel(15,17)
void cursor(U x,U y){put(x,y,6,INK);}
U menuRow;
void option(U row,const char*name,const char*value){
 U y=4+row*2;
 label(2,y,name,PAPER);
 put(10,y+1,':',PAPER);label(11,y+1,value,PAPER);
}
void settingsScreen(void){
 clear();panel(2,15);
 option(2,"TEXT SPEED",textRate==0?"FAST":textRate==1?"MID":"SLOW");
 option(3,"FRAME","TYPE");
 put(16,11,'1'+frameType,PAPER);
 label(2,12,"HOW TO PLAY",PAPER);
 label(2,14,"START GAME",PAPER);
 cursor(1,4+2*menuRow);
}
#ifndef EU
void dialog(const char*a,const char*b){
 U line,x=2,k,prev,skip=0,t=0,arrow=16;
 const char*msg;
 BOX();show();prev=joypad();
 for(line=0;line<2;line++){
 msg=line?b:a;
 if(line&&*msg)x++;
 for(;*msg&&x<17;x++){
 put(x,16,*msg++,PAPER);
 if(!skip){
 show();delayf(1+textRate);k=joypad();
 if((k&J_A)&&!(prev&J_A))skip=1;
 prev=k;
 }
 }}
 put(17,arrow,7,INK);show();
 while(joypad()&J_A)vsync();
 while(!(joypad()&J_A)){
 vsync();if(++t==24){put(17,arrow,32,PAPER);show();}
 if(t==36){put(17,arrow,7,INK);show();t=0;}
 }
 tone(210);while(joypad()&J_A)vsync();
}
#endif
void howToPlay(void){
 clear();bar(0,"HOW TO PLAY");
#ifdef EU
 center(2,"RED + KRIS",1);center(4,"ORDER THE UP CARD",0);center(5,"OR PASS. ROUND TWO",0);center(6,"PICK A NEW SUIT.",0);
 center(8,"TRUMP JACK IS HIGH",1);center(9,"SAME COLOR JACK IS",0);center(10,"NEXT AND IS TRUMP.",0);
 center(12,"FOLLOW IF YOU CAN.",0);center(13,"TAKE 3 OF 5 TRICKS",0);center(14,"OR LOSE 2 POINTS.",0);
#else
 center(2,"DISCARD TWO TO CRIB",1);center(4,"TAKE TURNS PLAYING",0);center(5,"UP TO 31. GO WHEN",0);center(6,"NO CARD FITS.",0);
 center(8,"15 OR 31 SCORES 2",1);center(9,"PAIRS AND RUNS ADD",0);center(10,"POINTS TOO.",0);
 center(12,"PONE COUNTS FIRST",0);center(13,"THEN DEALER AND",0);center(14,"DEALER CRIB.",0);
#endif
 keycap(6,16,0,"BACK");next();
}
U menuInput(void){
 U k=key();
 if(k&J_UP)menuRow=menuRow?menuRow-1:5;
 if(k&J_DOWN)menuRow=menuRow==5?0:menuRow+1;
 if(menuRow==4&&(k&J_A)){howToPlay();return 0;}
 if(k&(J_LEFT|J_RIGHT)){
 if(menuRow==2)textRate=move(textRate,3,k);
 if(menuRow==3){
 frameType=move(frameType,8,k);
 vsync();VBK_REG=1;
#ifdef EU
 gb_decompress(euTrimData,euTrim);set_bkg_data(0,6,borders+96u*frameType);
#else
 set_bkg_1bpp_data(0,6,borders+48u*frameType);
#endif
 set_bkg_data((U)(128u+ROOM_TILES),EDGE_TILES,edgeArt+(16u*EDGE_TILES)*frameType);VBK_REG=0;
 }}
 return k;
}
const palette_color_t buttonInk[]={W,RGB(29,20,12),RGB(30,9,10),D};
U title(void){
 U i,k;
#ifdef EU
 const U w=10,first=144;
#else
 const U w=12,first=164;
#endif
 clear();set_bkg_data(144,36,art+144u*16u);
 set_bkg_data(243,9,art+243u*16u);roomBackground();
 set_bkg_palette(1,1,colors+4);set_bkg_palette(6,1,buttonInk);
 for(i=0;i<w*2;i++)put(10-w/2+i%w,6+i/w,first+i,1);
 for(i=0;i<5;i++)fly((i%4)*13+(i==2?0:10+i%3),9,9,5+2*i,9);
 for(i=0;i<18;i++)put(2+i%6,15+i/6,i<8?188+i:197+i,i%6<2?6:4);
 for(i=0;i<27;i++)put(9+i%9,15+i/9,i<18?215+i:225+i,i%9<2?6:4);
 do{k=key();}while(!(k&(J_A|J_B|J_START)));
 score[0]=score[1]=0;dealer=rnd(2);menuRow=0;
 gatherFan(5,9,9,9);
 if(!(k&J_B)){inRoom=0;return k;}
 // Reset the title palettes even when skipping settings.
 clear();return k;
}
void finish(U won){
 U i,t;
 clear();bar(1,"*  FINAL SCORE  *");center(5,won?"YOU WIN!":"TABLE WINS",1);
 label(4,8,"YOU",0);num(4,10,score[0],1);label(12,8,"THEM",0);num(12,10,score[1],1);
#ifndef EU
 if(score[won?1:0]<=90)center(13,"SKUNK",1);
#endif
 keycap(6,15,0,"AGAIN");show();
 set_sprite_data(0,1,art+196*16u);
 for(i=0;i<20;i++){set_sprite_tile(i,0);set_sprite_prop(i,6);}
 for(t=0;t<110;t++){
 vsync();if(!(t%12))tone(48+t);
 for(i=0;i<20;i++)move_sprite(i,i*8+6+confettiLift[(i+t/3)%16]/2,(t*2+i*37)%159);
 }
 for(i=0;i<20;i++)hide_sprite(i);
 next();
}
