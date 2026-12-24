#ifdef EU
// A 12 by 3 tile strip covering the six hand slots. CGB general DMA copies
// the completed strip during VBlank to tiles used only on the title screen.
__at (0xD000) U strip[576];
U *edgePtr;
U spanBytes;

// Shift each bitplane by one pixel across adjacent tiles. Read the neighbor
// before writing it, and repeat its outermost pixel to preserve the rail.
void shiftWest(void) __naked {
 __asm
 ld a,(_edgePtr)
 ld l,a
 ld a,(_edgePtr+1)
 ld h,a
 ld d,h
 ld e,l
 ld bc,#16
 add hl,bc
 ld a,(_spanBytes)
 ld b,a
 or a
 jr z,002$
001$:
 ld a,(hl+)
 rlca
 ld a,(de)
 rla
 ld (de),a
 inc de
 dec b
 jr nz,001$
002$:
 ld b,#16
003$:
 ld a,(de)
 rrca
 rla
 rla
 ld (de),a
 inc de
 dec b
 jr nz,003$
 ret
 __endasm;
}
void shiftEast(void) __naked {
 __asm
 ld a,(_edgePtr)
 ld l,a
 ld a,(_edgePtr+1)
 ld h,a
 ld d,h
 ld e,l
 ld bc,#-16
 add hl,bc
 ld a,(_spanBytes)
 ld b,a
 or a
 jr z,012$
011$:
 ld a,(hl-)
 rrca
 ld a,(de)
 rra
 ld (de),a
 dec de
 dec b
 jr nz,011$
012$:
 ld b,#16
013$:
 ld a,(de)
 rlca
 rra
 rra
 ld (de),a
 dec de
 dec b
 jr nz,013$
 ret
 __endasm;
}
// A played card vacates two tiles. Both sides move one tile to
// meet at the gap center. A pickup runs the same motion in reverse.
void shiftStrip(U split,U opening){
 U y;U *row=strip;
 for(y=0;y<3;y++,row+=192){
 spanBytes=split-16;
 if(opening){edgePtr=row;shiftWest();}
 else{edgePtr=row+split-1;shiftEast();}
 spanBytes=176-split;
 if(opening){edgePtr=row+191;shiftEast();}
 else{edgePtr=row+split;shiftWest();}
 }
}
void publishStrip(void){
 HDMA1_REG=0xD0;HDMA2_REG=0;
 HDMA3_REG=9;HDMA4_REG=0;HDMA5_REG=35;
}
void stripColors(U*h,U n,U slot,U gap){
 U i,j,x;
 for(i=0;i<n;i++){
 x=handX(n+gap/2,i)+(i>=slot?gap:0);
 for(j=0;j<4;j++)pal[20*HAND_Y+x+20*(j/2)+(j%2)]=cp(h[i]);
 }
}
// Commit these rows first so the LCD never sees a mixture of the room
// background and card tiles when changing the hand representation.
void commitHand(U tiles){
 unsigned i;
 for(i=20*HAND_Y+4;i<20*(HAND_Y+3)+4;i+=20){
 set_bkg_attributes(4,i/20,12,1,pal+i);
 if(tiles)set_bkg_tiles(4,i/20,12,1,map+i);
 }
 for(i=20*HAND_Y+4;i<20*(HAND_Y+3)+4;i+=20){
 memcpy(attr+i,pal+i,12);
 if(tiles)memcpy(old+i,map+i,12);
 }
}
// A private discard closes the gap without drawing a travelling card.
#define HIDDEN_DISCARD 99
void slide(U*h,U n,U slot,U c,U motionX,U motionY){
 U opening=motionY==HAND_Y;
 U i,j,x,y,t,target=handX(n+1,slot),split=(target-3)*16;
 memset(strip,0,384);
 for(x=0;x<12;x++)memcpy(strip+384+16*x,art+16*RAIL_TILE,16);
 for(i=0;i<n;i++){
 x=handX(n+!opening,i)-4+(!opening&&i>=slot?2:0);
 for(j=0;j<6;j++)memcpy(strip+16u*(x+j%2+12*(j/2)),art+16u*(j<4?ct(h[i],j):FOOT_TILE+j-4),16);
 }
 for(y=0;y<3;y++)for(x=0;x<12;x++)put(4+x,HAND_Y+y,144+12*y+x,y==2?4:2);
 stripColors(h,n,slot,opening?0:2);
 if(c!=HIDDEN_DISCARD){
 loadFlight(c);
 positionFlight(opening?9:target,opening?5:HAND_Y,opening?target:motionX,opening?HAND_Y:motionY,0);
 }
 vsync();publishStrip();commitHand(1);show();tone(55);
 for(t=0;t<16;t++){
 if(t&1)shiftStrip(split,opening);
 if(t==7)stripColors(h,n,slot,opening?2:0);
 if(c!=HIDDEN_DISCARD)positionFlight(opening?9:target,opening?5:HAND_Y,opening?target:motionX,opening?HAND_Y:motionY,t);
 if(!fastCards||(t&1)){
 vsync();publishStrip();
 if(t==7)commitHand(0);
 }
 }
 for(x=4;x<16;x+=2)clearSlot(x);
 for(i=0;i<n;i++)card(handX(n+opening,i)+(opening&&i>=slot?2:0),HAND_Y,h[i]);
 if(opening)card(target,HAND_Y,c);else if(c!=HIDDEN_DISCARD)card(motionX,motionY,c);
 vsync();commitHand(1);show();endFlight();tone(160);
}
#endif
