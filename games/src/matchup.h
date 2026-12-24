// Reuse the two full CGB maps. The outgoing screen lives in the
// window, while SCX brings in the new background from the left.
const palette_color_t blueSide[]={RGB(4,9,18),RGB(31,28,21),RGB(10,23,31),D};
const palette_color_t redSide[]={RGB(15,4,10),RGB(31,28,21),RGB(31,7,12),D};
const U sweep[]={0,2,5,9,14,21,30,41,54,68,83,98,112,125,136,145,152,156,159,160};
void matchup(void){
 U i,j,d,t=0;
 gb_decompress(euIntroData,euIntro);
 set_bkg_data(0,32,teamHeads);
 set_bkg_data(96,16,teamHeads+512);
 set_bkg_data(112,16,intro+720);set_bkg_data(164,10,intro+976);
 set_win_tiles(0,0,20,18,intro);
 VBK_REG=1;set_win_tiles(0,0,20,18,intro+360);VBK_REG=0;
 // Turn the ribbon pattern into light and dark team-colored streaks.
 for(i=0;i<128;i+=2)strip[i]=strip[i+1]=bandLoop[i];
 memcpy(strip+128,strip,128);
 set_bkg_palette(5,1,blueSide);set_bkg_palette(7,1,redSide);
 set_bkg_palette(1,1,colors+4);
 for(i=0;i<20;i++){
 vsync();WY_REG=0;
 LCDC_REG=(LCDC_REG&~LCDCF_WIN9C00)|LCDCF_WINON|LCDCF_BG9C00;
 SCX_REG=160-sweep[i];WX_REG=7+sweep[i];
 VBK_REG=1;HDMA1_REG=0xd0;HDMA2_REG=t;HDMA3_REG=15;HDMA4_REG=128;HDMA5_REG=7;VBK_REG=0;
 t=(t+16)&127;
 }
 vsync();WX_REG=7;HIDE_SPRITES;
 LCDC_REG=(LCDC_REG&~LCDCF_BG9C00)|LCDCF_WIN9C00;
 // Build the first deal behind the matchup before uncovering any seat.
 interior(4);seatScores();card(9,5,52);
 set_bkg_palette(1,1,colors+4);show();
 for(j=0;j<40;j++){euIntro[j]=shadow_OAM[j].y;hide_sprite(j);}
 for(i=0;i<90;i++){
 d=i<70?0:sweep[i-70];
 if(d)for(j=19;j<40;j++)if(shadow_OAM[j].x<=d)shadow_OAM[j].y=euIntro[j];
 vsync();WX_REG=7+d;SHOW_SPRITES;
 VBK_REG=1;HDMA1_REG=0xd0;HDMA2_REG=t;HDMA3_REG=15;HDMA4_REG=128;HDMA5_REG=7;VBK_REG=0;
 t=(t+16)&127;
 }
 HIDE_WIN;WY_REG=32;
 set_bkg_palette(1,1,goldInk);set_bkg_palette(5,1,colors+20);set_bkg_palette(7,1,colors+28);
 set_bkg_data(0,32,art);set_bkg_data(96,32,art+96u*16u);
}
