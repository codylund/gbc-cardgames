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
void cap(U x,U b){
 U i;for(i=0;i<6;i++)put(x+i%2,15+i/2,205+6*b+i,6);
}
void slideStrip(U odd){
 static const U y[]={143,141,138,134,130,127,124,122,121,120};
 U i;
 set_win_tiles(0,0,20,3,map+300);
 VBK_REG=1;set_win_tiles(0,0,20,3,pal+300);VBK_REG=0;
 // Half-tile offset for odd-length messages. Pad the exposed right edge.
 if(odd){
 static const U pad[]={231,32,232},inks[]={0,6,0};
 set_win_tiles(20,0,1,3,pad);VBK_REG=1;set_win_tiles(20,0,1,3,inks);VBK_REG=0;
 }
 for(i=textRate?0:1;i<10;i+=textRate?1:2){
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
// One otherwise idle flight object. The top seat has only eight pixels
// of headroom and the local player is represented by the blue portrait.
void react(U p){
#ifdef EU
 static const U x[]={24,12,76,140},y[]={26,62,9,62};
#else
 static const U x[]={24,76},y[]={26,9};
#endif
 U i;
 set_sprite_data(69,1,art+221u*16u);
 set_sprite_tile(0,69);set_sprite_prop(0,0);
 for(i=0;i<16;i++){
 move_sprite(0,x[p]+8,y[p]+8-lift[i]/(x[p]==76?7:3));vsync();
 }
 hide_sprite(0);
}
void dismissStrip(void){
 // Restore the matching floorboards under the window before hiding it.
 memcpy(map+300,roomMap+280,60);memcpy(pal+300,roomMap+620,60);
 show();closeStrip();
}
void dialog(const char*a,const char*b){
 U x,len,prev,t=180,ok=0;
 show();actionStrip();
 len=strlen(a)+(*b?1+strlen(b):0);x=(21-len)/2;
 label(x,16,a,6);
 if(*b)label(x+strlen(a)+1,16,b,6);
 put(18,16,220,6);slideStrip(len&1);
 prev=joypad();
 do{
 U k;vsync();k=joypad();
 if((k&J_A)&&!(prev&J_A))ok=1;
 prev=k;if(t)t--;
 }while(!ok||t);
 while(joypad()&J_A)vsync();
 dismissStrip();tone(210);
}
