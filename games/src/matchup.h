// The full-screen window carries the outgoing scene to the right. Scroll
// the incoming scene at the same speed, with a gold slash at their seam.
const palette_color_t blueSide[]={RGB(4,9,18),RGB(31,28,21),RGB(10,23,31),D};
const palette_color_t redSide[]={RGB(15,4,10),RGB(31,28,21),RGB(31,7,12),D};
const U introSlide[]={0,2,5,9,14,21,30,41,54,68,83,98,112,125,136,145,152,156,159,160};
const U slash[]={78,60,78,60,156,120,156,120,78,60,78,60,156,120,156,120};
#ifdef EU
#define INTRO_BUFFER euIntro
#define INTRO_DATA euIntroData
#define STREAKS bandLoop
#define INTRO_PAGE 0xd0
#else
#define INTRO_BUFFER crIntro
#define INTRO_DATA crIntroData
#define STREAKS (intro+944)
#define INTRO_PAGE 0xda
__at(0xda00) U strip[512];
const palette_color_t enamel[]={F,D,G,W};
#endif
// The second page of the temporary strip supplies padded stripes for
// the portrait and name edges. Both copies advance in the same VBlank.
U streak(U t){
 VBK_REG=1;HDMA1_REG=INTRO_PAGE;HDMA2_REG=t;HDMA3_REG=15;HDMA4_REG=128;HDMA5_REG=7;VBK_REG=0;
 HDMA1_REG=(U)(INTRO_PAGE+1u);HDMA2_REG=t;HDMA3_REG=0x15;HDMA4_REG=128;HDMA5_REG=7;
 return (t+16)&127;
}
void actionEdge(U d){
 U j;
 if(d==160)d=0;
 if(d)d+=4;
 for(j=0;j<18;j++)shadow_OAM[j].x=d;
}
void matchup(void){
 U i,j,d,t=0;
 gb_decompress(INTRO_DATA,INTRO_BUFFER);
#ifdef EU
 set_bkg_data(0,32,teamHeads);
 set_bkg_data(96,16,teamHeads+512);
 set_bkg_data(164,10,intro+944);
#else
 // Keep background tiles 14..21 intact while the centered deck emerges.
 set_bkg_data(0,12,stageHeads);set_bkg_data(96,12,stageHeads+192);
 set_sprite_palette(7,1,enamel);
#endif
 set_sprite_data(18,1,slash);
 for(j=0;j<18;j++){
 set_sprite_tile(j,18);set_sprite_prop(j,7);move_sprite(j,0,16+8*j);
 }
 set_bkg_data(112,14,intro+720);
 set_win_tiles(0,0,20,18,intro);
 VBK_REG=1;set_win_tiles(0,0,20,18,intro+360);VBK_REG=0;
 for(i=0;i<128;i+=2)strip[i]=strip[i+1]=STREAKS[i];
 memcpy(strip+128,strip,128);
 for(i=0;i<128;i++)strip[256u+i]=(i&15)<10?strip[i]:0;
 memcpy(strip+384,strip+256,128);
 set_bkg_palette(5,1,blueSide);set_bkg_palette(7,1,redSide);
 set_bkg_palette(1,1,colors+4);
 for(i=0;i<20;i++){
 d=introSlide[i];actionEdge(d);
 vsync();WY_REG=0;
 LCDC_REG=(LCDC_REG&~LCDCF_WIN9C00)|LCDCF_WINON|LCDCF_BG9C00;
 SCX_REG=160-d;WX_REG=7+d;
 t=streak(t);
 }
 vsync();WX_REG=7;HIDE_SPRITES;
 LCDC_REG=(LCDC_REG&~LCDCF_BG9C00)|LCDCF_WIN9C00;
 // Stage the table under the matchup. No dealer before the low cut.
 interior(4);
#ifdef EU
 seatScores();card(9,5,52);
#else
 scoreBadge(0);scoreBadge(1);card(9,7,52);
#endif
 set_bkg_palette(1,1,colors+4);show();
 for(j=19;j<40;j++){INTRO_BUFFER[j]=shadow_OAM[j].y;hide_sprite(j);}
 for(i=0;i<90;i++){
 d=i<70?0:introSlide[i-70];
 if(d){
 actionEdge(d);
 for(j=19;j<40;j++)if(shadow_OAM[j].x<=d)shadow_OAM[j].y=INTRO_BUFFER[j];
 }
 vsync();WX_REG=7+d;SHOW_SPRITES;
 t=streak(t);
 }
 HIDE_WIN;for(j=0;j<18;j++)hide_sprite(j);
#ifdef EU
 WY_REG=32;
#else
 // Restore the priority window used between scoring pages.
 for(i=0;i<18;i++){
 intro[i*20]=231;
 for(j=1;j<20;j++)intro[i*20+j]=232+(i+j)%12;
 }
 set_win_tiles(0,0,20,18,intro);
 memset(intro,0x8f,360);
 VBK_REG=1;set_win_tiles(0,0,20,18,intro);VBK_REG=0;
#endif
 set_bkg_palette(1,1,goldInk);set_bkg_palette(5,1,colors+20);set_bkg_palette(7,1,colors+28);
 set_bkg_data(0,32,art);set_bkg_data(88,40,art+88u*16u);
}
