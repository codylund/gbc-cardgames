// Shared CGB layout in 8px tiles. A 16px card adds one tile on
// either side of center. The fifth pixel of overlap ends at line 116.
#define HAND_Y 12
#define handX(count,index) (10-(count)+2*(index))
#define RAIL_TILE 35
#define FOOT_TILE 36
void clearColumn(U x){
 put(x,HAND_Y,32,0);put(x,HAND_Y+1,32,0);
 put(x,HAND_Y+2,RAIL_TILE,4);
}
void clearSlot(U x){clearColumn(x);clearColumn(x+1);}
void drawCard(U x,U y,U c,U ink){
 U i;
 for(i=0;i<(y==HAND_Y?4:6);i++)put(x+i%2,y+i/2,ct(c,i),ink);
 if(y==HAND_Y){
 i=FOOT_TILE+(ink==1?4:ink>=5?2:0);
 ink=i==FOOT_TILE?4:7;
 put(x,y+2,i,ink);put(x+1,y+2,i+1,ink);
 }
}
#ifdef EU
#define SIDE_TILE(x) ((x)==5?240:248)
#endif
void card(U x,U y,U c){
#ifndef EU
 if(y==7 && c==52){
 U i;for(i=0;i<8;i++)put(x+i%2,y+i/2,14+i,BACK_INK);
 return;
 }
#else
 if(y==7&&(x==5||x==13)){
 U i;
 for(i=0;i<8;i++)put(x+i%2,y+i/2,SIDE_TILE(x)+i,cp(c));
 return;
 }
#endif
 drawCard(x,y,c,cp(c));
}
// Use the same outline and face inks above and below the table edge.
// Palette 7 has room for both hand states alongside the timber and outline.
#define SELECTED RGB(31,26,8)
const palette_color_t selectedInk[]={F,D,SELECTED,D, F,RGB(22,1,5),SELECTED,D};
const palette_color_t handFoot[]={RGB(14,18,17),RGB(29,20,12),SELECTED,D};
void highlight(U x,U y,U c){
 // Only one selected card is visible. Share palette 5 between suits.
 set_bkg_palette(5,1,selectedInk+(c>=26?4:0));
 set_bkg_palette(7,1,handFoot);
 drawCard(x,y,c,5);
}
// Both games supply cards in display order and a mask of legal slots.
void hand(U*h,U n,U sel,U legal){
 U i,c,x;
 if(sel>=n && legal!=255)set_bkg_palette(7,1,handFoot);
 for(i=0;i<n;i++){
 x=handX(n,i);c=h[i];
 if(i==sel)highlight(x,HAND_Y,c);
 else drawCard(x,HAND_Y,c,(legal&(1<<i))?cp(c):1);
 }
}
