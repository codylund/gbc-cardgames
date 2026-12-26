// A hardware window keeps the entrance independent of the stationary hand.
// Leave it up for half-tile centering. Tile-aligned menus can switch to BG.
const palette_color_t shaded[]={F,W,RGB(6,6,9),D};
void actionStrip(void){
 U i;
 set_bkg_palette(0,1,shaded);
 memset(map+300,217,20);memset(map+320,32,20);memset(map+340,218,20);
 memset(pal+300,0,60);memset(pal+320,6,20);
 for(i=0;i<20;i+=4){map[300+i]=231;map[340+i]=232;}
}
#define BUTTON_TILE 205
void cap(U x,U b){
 U i;for(i=0;i<6;i++)put(x+i%2,15+i/2,BUTTON_TILE+6*b+i,6);
}
// Each key occupies two columns. Its inset supplies the label gap.
void prompt(U x,U b,const char *text){
 cap(x,b);label(x+2,16,text,6);
}
// The flight sprite is free once a play lands. Keep the reaction in
// place until the same press that dismisses the player portrait.
U reacting;
void slideStrip(U odd){
 static const U y[]={143,142,141,140,139,137,135,133,131,129,128,127,126,125,124,123,122,121,121,120};
 U i;
 set_win_tiles(0,0,20,3,map+300);
 VBK_REG=1;set_win_tiles(0,0,20,3,pal+300);VBK_REG=0;
 // Half-tile offset for odd-length messages. Pad the exposed right edge.
 if(odd){
 static const U pad[]={231,32,232},inks[]={0,6,0};
 set_win_tiles(20,0,1,3,pad);VBK_REG=1;set_win_tiles(20,0,1,3,inks);VBK_REG=0;
 }
 for(i=textRate?0:1;i<20;i+=textRate?1:2){
 if(reacting&&i<12)shadow_OAM[0].y=reacting-lift[i]/(reacting==17?7:3);
 vsync();WX_REG=odd?3:7;WY_REG=y[i];SHOW_WIN;
 if(textRate==2)vsync();
 }
 show();
}
void closeStrip(void){
 vsync();HIDE_WIN;
#ifdef EU
 WY_REG=32;
#else
 WY_REG=0;
#endif
}
void rise(void){slideStrip(0);closeStrip();}
void dismissStrip(void){
 // Restore the matching floorboards under the window before hiding it.
 memcpy(map+300,roomMap+280,60);memcpy(pal+300,roomMap+620,60);
 show();closeStrip();
}
void dialog(U p,const char *text){
#ifdef EU
 static const U x[]={24,25,76,127},y[]={34,70,17,70};
 // Seat order is Red, Ethan, Kris, Silver. Scores group partners.
 static const U face[]={0,2,1,3};
#else
 static const U x[]={24,76},y[]={34,17},face[]={0,1};
#endif
 U i;
 show();actionStrip();
 if(p<4){
 U head=PLAQUE+STRIP_HEAD+6*face[p];
 for(i=0;i<6;i++)put(1+i/3,15+i%3,head+i,14);
 if(p){
 reacting=y[p];
 set_sprite_data(69,1,art+221u*16u);
 set_sprite_tile(0,69);set_sprite_prop(0,0);
 move_sprite(0,x[p]+8,reacting);
 }
 }
 label(p<4?4:1,16,text,6);
 put(18,16,220,6);slideStrip(0);
 while(joypad()&J_A)vsync();
 while(!(joypad()&J_A))vsync();
 reacting=0;hide_sprite(0);dismissStrip();tone(210);
}
// Leave the landed card visible for a beat before the next turn.
void settlePlay(void){
 delayf(fastCards?8:15);
}
