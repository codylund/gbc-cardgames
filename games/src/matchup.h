// The full-screen window carries the outgoing scene to the right. Scroll
// the incoming scene at the same speed, with a gold slash at their seam.
const palette_color_t blueSide[]={RGB(4,9,18),RGB(31,28,21),RGB(10,23,31),D};
const palette_color_t redSide[]={RGB(15,4,10),RGB(31,28,21),RGB(31,7,12),D};
const U introSlide[]={0,1,2,4,6,9,13,18,23,29,36,43,51,59,67,76,85,94,102,110,118,125,132,138,143,148,152,155,157,158,159,160};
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
void teamArt(void){
 U i;
 gb_decompress(INTRO_DATA,INTRO_BUFFER);
 set_bkg_data(112,14,intro+720);
#ifdef EU
 set_bkg_data(0,32,teamHeads);
 set_bkg_data(96,16,teamHeads+512);
 set_bkg_data(164,10,intro+944);
#else
 // Keep background tiles 14..21 intact while the centered deck emerges.
 set_bkg_data(0,12,stageHeads);set_bkg_data(96,12,stageHeads+192);
 set_sprite_palette(7,1,enamel);
#endif
 for(i=0;i<128;i+=2)strip[i]=strip[i+1]=STREAKS[i];
 memcpy(strip+128,strip,128);
 for(i=0;i<128;i++)strip[256u+i]=(i&15)<10?strip[i]:0;
 memcpy(strip+384,strip+256,128);
 set_bkg_palette(5,1,blueSide);set_bkg_palette(7,1,redSide);
 set_bkg_palette(1,1,colors+4);
}
void restoreTeamArt(void){
 set_bkg_palette(1,1,goldInk);set_bkg_palette(5,1,colors+20);set_bkg_palette(7,1,colors+28);
 set_bkg_data(0,32,art);set_bkg_data(88,40,art+88u*16u);
}
void matchup(void){
 U i,j,d,t=0;
 teamArt();
 set_sprite_data(18,1,slash);
 for(j=0;j<18;j++){
 set_sprite_tile(j,18);set_sprite_prop(j,7);move_sprite(j,0,16+8*j);
 }

 set_win_tiles(0,0,20,18,intro);
 VBK_REG=1;set_win_tiles(0,0,20,18,intro+360);VBK_REG=0;
 for(i=0;i<32;i++){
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
 for(i=0;i<102;i++){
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
 WY_REG=0;
#endif
 restoreTeamArt();
}

// Reprise the winning half of the matchup between the score and replay strips.
const U paperBits[]={0,0,0,12,0,28,0,24,0,0,0,0,0,0,0,0};
const U partyInk[]={0,5,1,0,5,1,5,5};
void celebrate(U won){
 U i,t=0;
 waveform(bell);note=age=0;
 while(joypad())vsync();
 do{
 vsync();chime(won);
 if(!(t&3))streak((t<<2)&127);
 for(i=0;i<24;i++){
 OAM_item_t *bit=&shadow_OAM[i];
 U x=(i*5&15)+confettiLift[(i+(t>>2))&15]/2;
 bit->x=i&1?164-x:6+x;
 bit->y=40+((t+i*37)&127);
 bit->tile=0;bit->prop=partyInk[i&7];
 }
 t++;
 }while(!(joypad()&(J_A|J_START)));
}
// The table badges include floor pixels. For the finale use plain
// rounded ends and a lower rim on navy, mirrored for the right ends.
const U plainRim[]={
 0,1,2,4,8,8,8,8, 8,8,8,8,8,8,8,8,
 4,3,0,0,0,0,0,0, 0,255,0,0,0,0,0,0
};
void finish(U won){
 U *half=intro+(won?0:200);
 clear();
 set_bkg_palette(6,1,lightInk);
 set_1bpp_colors(1,0);set_bkg_1bpp_data(144,4,plainRim);set_1bpp_colors(1,2);
 memset(pal,6,300);
 scoreBadge(0);scoreBadge(1);
 teamArt();
 center(4,won?"* WIN! *":"* DEFEAT *",6);
 memcpy(map+120,half,160);memcpy(pal+120,half+360,160);
#ifndef EU
 // The lower matchup portrait starts one row higher. Use the same
 // baseline for either winner and leave a full row for the stars.
 if(!won){
 memcpy(map+160,intro+220,60);memcpy(pal+160,intro+580,60);
 memcpy(map+140,intro+300,20);memcpy(pal+140,intro+660,20);
 }
 center(11,score[won]<=90?" SKUNK! ":" *  *  *  * ",won?5:7);
#endif
 // The stripes occupy tiles 88..95. Use ~ (126) for the Y in PLAY AGAIN.
 set_bkg_data(126,1,art+16u*'Y');
 actionStrip();prompt(4,0,"PLA~ AGAIN");
 vsync();streak(0);show();
 set_sprite_data(0,1,paperBits);
 celebrate(won);NR32_REG=NR22_REG=0;
 memset(shadow_OAM,0,96);
 restoreTeamArt();
}
