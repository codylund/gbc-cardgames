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
 put(x,y+2,i,4);put(x+1,y+2,i+1,4);
 }
}
void card(U x,U y,U c){
 drawCard(x,y,c,cp(c));
}
void highlight(U x,U y,U c){
 drawCard(x,y,c,c>=26?7:5);
}
// Both games supply cards in display order and a mask of legal slots.
void hand(U*h,U n,U sel,U legal){
 U i,c,x;
 for(i=0;i<n;i++){
 x=handX(n,i);c=h[i];
 if(i==sel)highlight(x,HAND_Y,c);
 else drawCard(x,HAND_Y,c,(legal&(1<<i))?cp(c):1);
 }
}
