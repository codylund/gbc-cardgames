// Keep the deal, scores and hand visible either side of the moving ribbon.
// Refresh the stripe pattern and its matching portraits together in VBlank.
// Reuse the hand strip while the hand is stationary, and the boot buffer
// once the room tiles are loaded. Eight phases of two 32x24 panels.
__at (0xC800) U panels[8][384];
__at (0xD400) U bandLoop[256];
// The window can only enter from the right. For the left exit, shift
// both tile and palette rows together, revealing the stationary table.
__at (0xDC40) U ribbonMap[280];
__at (0xDD60) U shifted[448];
volatile U refreshBand;
U panelCount;
volatile U ribbonX;
U stripePhase;
const palette_color_t ribbons[]={
 F,D,RGB(5,14,25),RGB(13,25,31),
 F,D,RGB(21,5,10),RGB(31,15,12),
 F,D,RGB(22,12,4),RGB(31,25,9)};
void endRibbonLine(void){HIDE_WIN;}
// Two eight-tile strips, each rotated by the same phase as the field.
// Split the DMA at the wrap so the solid trim never moves vertically.
void edgeStrip(unsigned base,U tile){
 unsigned start=base+stripePhase;
 U phase=stripePhase>>4;
 HDMA1_REG=start>>8;HDMA2_REG=start;HDMA3_REG=12;HDMA4_REG=tile;
 HDMA5_REG=7-phase;
 if(phase){
 HDMA1_REG=base>>8;HDMA2_REG=base;HDMA3_REG=12;HDMA4_REG=tile+128-stripePhase;
 HDMA5_REG=phase-1;
 }
}
void rollRibbon(void){
 if(!ribbonX)return;
 // Upload both map planes in a dedicated VBlank. The entrance starts
 // offscreen, so the first visible frame can safely load the portraits.
 // During the exit the map itself scrolls the last complete stripe phase.
 if(!refreshBand){
 VBK_REG=1;
 HDMA1_REG=0xd4;HDMA2_REG=stripePhase;
 HDMA3_REG=15;HDMA4_REG=128;HDMA5_REG=7;
 VBK_REG=0;
 HDMA1_REG=0xc8+(stripePhase>>4)+(stripePhase>>5);
 HDMA2_REG=stripePhase<<3;
 HDMA3_REG=9;HDMA4_REG=0;HDMA5_REG=panelCount-1;
 edgeStrip(0xdab0,0);edgeStrip(0xdb30,128);
 stripePhase=(stripePhase+16)&127;
 }else{
 HDMA1_REG=0xdd;HDMA2_REG=96;HDMA3_REG=28;HDMA4_REG=0;HDMA5_REG=13;
 VBK_REG=1;HDMA1_REG=0xde;HDMA2_REG=64;HDMA3_REG=28;HDMA4_REG=0;HDMA5_REG=13;
 VBK_REG=0;refreshBand=0;
 }
 WX_REG=ribbonX;SHOW_WIN;
}
void setupRibbon(void){
 U y,x;
 LCDC_REG|=LCDCF_WIN9C00;WY_REG=32;
 VBK_REG=1;set_bkg_data(246,10,bandArt);
 memset(ribbonMap+140,8,140);VBK_REG=0;
 for(y=0;y<7;y++)for(x=0;x<20;x++)
 ribbonMap[20*y+x]=!y?246:248+((x+y)&7);
 for(x=0;x<20;x++){
 ribbonMap[40+x]=192+((x+2)&7);ribbonMap[120+x]=200+((x+6)&7);
 ribbonMap[180+x]=ribbonMap[260+x]=0;
 }
 memcpy(bandLoop,bandArt+32,128);
 memcpy(bandLoop+128,bandLoop,128);
 add_VBL(rollRibbon);add_LCD(endRibbonLine);
 LYC_REG=87;STAT_REG=STATF_LYC;
}
#define CALL_BAND 0
#define TRICK_BAND 1
#define HAND_BAND 2
const U ride[]={167,162,159,151,143,119,92,63,39,31,23,15,10,7,7};
// The window owns its portraits. OAM slots 6..39 stay with the seats,
// scores and counters even when the ribbon is only partly on screen.
void bandPanel(U x,U width,U tile,U ink){
 U y,j,*row;
 for(y=3;y<6;y++){
 row=ribbonMap+20*y+x;
 for(j=0;j<width;j++){
 row[j]=ink?tile++:248+((x+j+y)&7);
 row[140+j]=ink?ink:8;
 }

 }
}
// In the icon palettes index 3 matches the base ink of the ribbon and
// index 0 matches its diagonal stripes. Only replace zero-valued pixels.
void composite(U x,U width,U offset,const U *src){
 U y,j,k,f,mask;
 U *dst,*bg;
 const U *part;
 for(f=0;f<8;f++){
 dst=panels[f]+offset;part=src;
 for(y=3;y<6;y++){
 bg=bandLoop+16*((x+y+f)&7);
 for(j=0;j<width;j++){
 for(k=0;k<8;k++){
 mask=*bg&~(part[0]|part[1]);bg+=2;
 *dst++=*part++|mask;
 *dst++=*part++|mask;
 }
 }
 }
 }
}
// One centered line rides in the window with the portraits.
// Seat order: Red, Ethan, Kris, Silver.
const char *names[]={"RED","ETHAN","KRIS","SILVER"};
U secondBid,alone;
char headline[26];
// Shift each 1bpp glyph row into a pair of neighboring tile columns.
// SDCC passes the row in A and the shift in E, returning the pair in BC.
unsigned glyphPair(U row,U shift) __naked {
 row;shift;
 __asm
 ld b,a
 ld c,#0
 inc e
001$:
 dec e
 ret z
 srl b
 rr c
 jr 001$
 __endasm;
}
void caption(U kind,U who,U award){
 const char *name=names[who],*verb;
 U i,j,x,*dst,*buf=(U*)panels;
 const U *src;
 if(kind==HAND_BAND){
 name=who?"ETHAN + SILVER":"RED + KRIS";
 verb=award<16?" MADE IT":award<32?" EUCHRE!":" MARCH!";
 }else if(kind==TRICK_BAND)verb=" WINS TRICK";
 else if(secondBid)verb=alone?" CALLS SOLO":" CALLS TRUMP";
 else verb=alone?" ORDERS UP SOLO":" ORDERS UP";
 strcpy(headline,name);strcat(headline,verb);
 // Center a six-pixel font. The text ends on line 47. An inner highlight and three lines
 // of live stripes sit above the portraits. Four striped lines sit below.
 memset(buf,0,320);
 x=80-3*strlen(headline);
 for(i=0;headline[i];i++,x+=6){
 src=art+16u*headline[i];
 dst=buf+16u*(x>>3)+2;
 for(j=0;j<7;j++,dst+=2,src+=2){
 unsigned pair=glyphPair(*src,x&7);
 *dst|=(U)(pair>>8);dst[16]|=(U)pair;
 }
 }
 set_bkg_data(172,20,buf);
 for(i=0;i<20;i++)ribbonMap[20+i]=172+i;
 memset(ribbonMap+160,7,20);
}
void prepareBand(U kind,U who,U cardId){
 U team=who&1;
 const palette_color_t *stripe=ribbons+4*team;
 palette_color_t ink[4];
 // Pattern range 144..167 is free between hand animations.
 U left=kind==HAND_BAND?3:5;
 caption(kind,who,cardId);
 panelCount=12;composite(left,4,0,teamHeads+192u*who);
 memcpy(ink,cast+4*(1-team),8);ink[0]=stripe[2];ink[3]=stripe[1];
 set_bkg_palette(7,1,ink);
 bandPanel(3,6,0,0);bandPanel(11,6,0,0);
 bandPanel(left,4,144,7);
 if(kind==CALL_BAND){
 panelCount=21;composite(11,3,192,art+268u*16u+144u*cardId);
 memcpy(ink,colors+4*cp(13*cardId),8);ink[0]=stripe[2];ink[3]=stripe[1];
 set_bkg_palette(1,1,ink);bandPanel(11,3,156,1);
 }else if(kind==HAND_BAND){
 panelCount=24;composite(13,4,192,teamHeads+192u*(who^2));
 bandPanel(13,4,156,7);
 }
 set_bkg_palette(0,1,stripe);
}
// At the seats, the moving edge steps exactly along 8px sprite boundaries.
// Hide only covered columns. The captured card stays above the ribbon.
U seatY[36];
void drawBand(U frame){
 U edge=ride[frame],j;
 for(j=10;j<36;j++){
 if(seatY[j]>=48 && seatY[j]<96)
 shadow_OAM[j].y=shadow_OAM[j].x>edge?0:seatY[j];
 }
 ribbonX=edge;
 delayf(2);
}
const U reveal[]={0,1,2,3,4,5,7,10,13,15,16,17,18,19,20,20};
void stageBand(U n){
 U w=20-n,j;
 U *dst=shifted,*src=ribbonMap+n,*room=map+80;
 for(j=0;j<14;j++){
 if(j==7)room=pal+80;
 if(w)memcpy(dst,src,w);
 if(n)memcpy(dst+w,room+w,n);
 dst+=32;src+=20;room+=20;
 }
 refreshBand=1;
}
void exitBand(U frame){
 U j,w=20-reveal[frame];
 stageBand(reveal[frame]);
 for(j=10;j<36;j++){
 if(seatY[j]>=48 && seatY[j]<96)
 shadow_OAM[j].y=shadow_OAM[j].x>8*w?seatY[j]:0;
 }

 delayf(2);
}
void captureCard(U winner,U t);
void clearTrick(void);
void bankTrick(U winner);
void trickCounts(void);
// Require a fresh A press so playing the last card cannot skip the win.
void confirmBand(void){
 set_sprite_data(18,1,results+384u);
 set_sprite_tile(12,18);set_sprite_prop(12,7);
 while(joypad()&J_A)vsync();
 // OAM Y includes 16px. The four visible rows end at 82, just above the trim at 84.
 do{
 move_sprite(12,84,94+((sys_time>>4)&1));vsync();
 }while(!(joypad()&J_A));
 trickCounts();
}
void resultBand(U team,U award){
 U i,t,x,y,points=award&15;
 set_sprite_data(6,2,results+288u+32u*(points==4?2:points-1));
 // Two slots from the covered west tally carry the award to its score.
 for(i=0;i<2;i++){
 set_sprite_tile(10+i,6+i);set_sprite_prop(10+i,7);
 move_sprite(10+i,80+8*i,76);
 }
 delayf(24);
 for(t=0;t<16;t++){
 static const U scoreEase[]={1,3,7,13,21,32,45,59,74,88,100,110,118,124,127,128};
 x=80+((team?44:-36)*(int)scoreEase[t])/128;
 y=76-(54u*scoreEase[t])/128;
 move_sprite(10,x,y);move_sprite(11,x+8,y);vsync();
 }
 hide_sprite(10);hide_sprite(11);
 score[team]+=points;scoreBadge(team);show();tone(205);
 confirmBand();endFlight();
}
void eventBand(U kind,U who,U cardId){
 U i;
 for(i=10;i<36;i++)seatY[i]=shadow_OAM[i].y;
 prepareBand(kind,who,cardId);
 stageBand(0);
 set_interrupts(VBL_IFLAG|LCD_IFLAG);
 for(i=0;i<15;i++){
 if(kind==TRICK_BAND)captureCard(who,i+1);
 drawBand(i);
 }
 if(kind==TRICK_BAND){
 clearTrick();
 confirmBand();
 drawBand(14);
 bankTrick(who);
 }else{
 if(kind==HAND_BAND)resultBand(who,cardId);
 else{
 // The incoming ribbon covers the seat. Anchor the mark to its portrait.
 set_sprite_data(69,1,art+221u*16u);
 set_sprite_tile(0,69);set_sprite_prop(0,0);
 if(who)move_sprite(0,42,71);
 confirmBand();hide_sprite(0);
 }
 for(i=0;i<16;i++)exitBand(i);
 }
 ribbonX=0;HIDE_WIN;
 set_interrupts(VBL_IFLAG);

 set_bkg_palette(0,1,colors);set_bkg_palette(1,1,goldInk);
 set_bkg_palette(7,1,colors+28);vsync();
}
