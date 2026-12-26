// Five bits identify the four kept cards and the starter. Each entry is
// one scoring combination, including each copy of a duplicated run.
U faces[5],matches[20],kinds[20],matchCount;
const char *const category[]={"No matches","Fifteen!","Pair!","Run!","Flush!","Nobs!"};
void addMatch(U mask,U kind){
 matches[matchCount]=mask;kinds[matchCount++]=kind;
}
void combinations(U *a){
 U i,m,size,sum,lo,hi,r,distinct,start,longest=2;
 unsigned seen;
 memcpy(faces,a,4);faces[4]=starter;
 matchCount=0;
 for(m=1;m<32;m++){
 sum=0;
 for(i=0;i<5;i++)if(m&(1<<i))sum+=val(faces[i]);
 if(sum==15)addMatch(m,1);
 }
 for(i=0;i<4;i++)for(r=i+1;r<5;r++)
 if(rank(faces[i])==rank(faces[r]))addMatch((1<<i)|(1<<r),2);
 start=matchCount;
 if(runs)for(m=7;m<32;m++){
 lo=13;hi=size=seen=0;distinct=1;
 for(i=0;i<5;i++)if(m&(1<<i)){
 r=rank(faces[i]);
 if(seen&(1u<<r)){distinct=0;break;}
 seen|=1u<<r;size++;
 if(r<lo)lo=r;
 if(r>hi)hi=r;
 }
 if(distinct&&size>=3&&size>=longest&&hi-lo+1==size){
 if(size>longest){longest=size;matchCount=start;}
 addMatch(m,3);
 }}
 if(flush)addMatch(flush==5?31:15,4);
 if(nobs)for(i=0;i<4;i++)if(rank(a[i])==10&&suit(a[i])==suit(starter))addMatch(16|(1<<i),5);
 if(!matchCount)addMatch(0,0);
}
const palette_color_t stageColors[]={D,RGB(5,8,12),RGB(12,16,18),RGB(1,2,6)};
// The table and spotlight never coexist. Reuse the 0xc800–0xd2ff
// work area while the full-screen action stripes cover each change.
__at(0xc800) U focusArt[2674];
void beamLevel(U level){
 const palette_color_t *r=beamRamp+12u*level;
 vsync();set_bkg_palette(2,2,r);set_bkg_palette(5,1,r+8);
}
const palette_color_t lettering[]={D,W,D,G};
// Lead with a diagonal speed stripe, then spring the portrait and
// playfield into place at different speeds. Never scroll into stale VRAM.
const palette_color_t slashInk[]={
 D,RGB(3,7,15),RGB(5,14,25),RGB(13,25,31),
 D,RGB(10,4,10),RGB(21,5,10),RGB(31,15,12),
 D,RGB(10,6,8),RGB(22,12,4),RGB(31,25,9)};
const U sweepX[]={7,11,21,37,58,82,107,130,148,160,166,167,167,167,167};
const signed char pushX[]={48,46,43,38,33,27,20,13,7,3,0,-2,-2,-1,0};
void sweep(U enter,U stage){
 U i,j,t;
 for(i=0;i<15;i+=fastCards?2:1){
 t=enter?i:14-i;
 if(stage)for(j=0;j<12;j++)shadow_OAM[j].x=72+8*(j%4)-2*pushX[t];
 vsync();
 if(stage)SCX_REG=4+pushX[t];
 WX_REG=sweepX[t];SHOW_WIN;
 if(!fastCards)vsync();
 }
 if(enter){HIDE_WIN;SCX_REG=stage?4:0;}
 else WX_REG=7;
}
void cover(U stage,U color){
 if(!stage){
 U i,j;
 for(i=0;i<18;i++){
 intro[i*20]=231;
 for(j=1;j<20;j++)intro[i*20+j]=232+(i+j)%12;
 }
 set_win_tiles(0,0,20,18,intro);
 memset(intro,0x8f,360);
 VBK_REG=1;set_win_tiles(0,0,20,18,intro);VBK_REG=0;
 }
 set_bkg_palette(7,1,slashInk+4*color);
 sweep(0,stage);
}
void blankStage(void){
 U i;
 for(i=0;i<40;i++)hide_sprite(i);
 memset(map,32,360);memset(pal,0,360);
 show();
}
void portrait(U p,U slot,U x){
 U i;
 set_sprite_data(70+slot,12,stageHeads+192u*p);
 for(i=0;i<12;i++){
 set_sprite_tile(slot+i,70+slot+i);set_sprite_prop(slot+i,1-p);
 move_sprite(slot+i,x+8*(i%4),20+8*(i/4));
 }
}
void stageFrame(U p,U box){
 U i;
 blankStage();
 portrait(p,0,72);
 if(box)for(i=0;i<10;i++)put(8+i%5,3+i/5,22+i,0);
 show();
}
void twinkle(U t){
 if(t==0||t==8)set_bkg_data(70,1,t?focusArt+2530u:stageHeads+384u);
 if(t==14||t==22)set_bkg_data(72,1,t==22?focusArt+2562u:stageHeads+400u);
}
// Two overlapping views of a 40-column spread. Swap views at the
// midpoint so the 32-column hardware map can show both full pages.
__at(0xd500) U sheets[4][576];
void sheetRows(U *dest,U *left,U *right){
 U y;
 for(y=0;y<18;y++,dest+=32,left+=20,right+=20){
 memcpy(dest,left,20);memcpy(dest+20,right,12);
 memcpy(dest+1152,right,20);dest[1172]=*right;
 memcpy(dest+1173,left+9,11);
 // The header and navigation stay at x=4 in both map views.
 if(y<5||y>=15)dest[1172]=dest[20]=32;
 }
}
void sheetDMA(U index){
 VBK_REG=index&1;
 HDMA1_REG=0xd5+index*2;HDMA2_REG=index*64;
 HDMA3_REG=0x18;HDMA4_REG=0;HDMA5_REG=35;
}
const U travel[]={0,1,3,7,12,19,28,39,52,66,80,94,108,121,132,141,148,153,157,159,160};
// Change scroll during the horizontal blank immediately before a row.
void scrollAt(U line,U offset){
 while(LY_REG!=line){}
 while(STAT_REG&3){}
 SCX_REG=offset;
}
void pageSlide(U reverse){
 U t,x,view=9,next;
 sheetRows(sheets[0],reverse?map:old,reverse?old:map);
 sheetRows(sheets[1],reverse?pal:attr,reverse?attr:pal);
 for(t=0;t<=20;t+=fastCards?2:1){
 x=travel[reverse?20-t:t];next=x>=80?2:0;
 vsync();
 if(view!=next){view=next;sheetDMA(view);sheetDMA(view+1);VBK_REG=0;}
 scrollAt(39,next?x-156:x+4);
 scrollAt(119,4);
 }
 memcpy(old,map,360);memcpy(attr,pal,360);
}
U reversePage;
// The tile lists for each size are built with the ROM. Only move
// the lit faces during the zoom, leaving the other three slots still.
void lightCards(U mask,U size){
 U i,j,x,c,on,shade,*row;
 const U *part;
 for(i=0;i<5;i++){
 on=mask&(1<<i);
 if(size&&!on)continue;
 x=3+3*i;c=faces[i];
 if(!size){
 shade=on?cp(c):1;
 for(j=0;j<9;j++)put(x+j%3,j<6?5+j/3:11,on?70+j:32,5);
 for(j=0;j<4;j++)memset(pal+140+x+20*j,shade,3);
 }
 row=map+140+x;
 part=focusArt+1792u+102u*size;
 memcpy(row,part+6u*rank(c),3);
 memcpy(row+20,part+6u*rank(c)+3,3);
 memcpy(row+40,part+78+6u*suit(c),3);
 memcpy(row+60,part+81+6u*suit(c),3);
 }
 if(reversePage){pageSlide(1);reversePage=0;beamLevel(0);return;}
 // Commit the four face rows before the LCD reaches the cards.
 vsync();
 for(i=0;i<4;i++)set_bkg_tiles(3,7+i,15,1,map+143+20*i);
 show();
}
// Reverse the same steps on exit, including when skipping or going back.
void beam(U mask,U opening){
 U i,t;
 if(opening)lightCards(mask,0);
 if(!mask)return;
 for(i=0;i<8;i++){
 t=opening?i:7-i;
 if((t&1)!=opening)set_bkg_data(70,9,focusArt+2098u+144u*(t/2));
 if(t==2||t==5)lightCards(mask,(t==5)+opening);
 if(!fastCards||(i&1))beamLevel(t+opening);
 }
}
// Keep the score as it stood after each count, even when revisiting
// the dealer's hand after the crib has been added.
U scoreAfter[3],counted,showPage;
// Keep the portrait in place and use the hand counters computed by count().
const palette_color_t summaryInk[]={D,RGB(15,18,22),D,D, D,G,D,D};
const U ruleTile[]={0,0,0,0,0,0,255,0,0,0,0,0,0,0,0,0};
void scoreRow(U y,const char *name,U v,U ink){
 label(4,y,name,ink);
 num(16-(v>=10)-(v>=100),y,v,ink);
}
// Two centered circles. Only the active stop uses the gold ink.
const U dots[]={0,0,0,0,0,0,24,0,24,0,0,0,0,0,0,0,
 0,0,60,60,126,126,126,126,126,126,126,126,60,60,0,0};
// One extra stop for the score sheet, including hands with no matches.
void pageDots(U index){
 U j,left=(20-matchCount)/2;
 for(j=0;j<=matchCount;j++)put(left+j,16,j==index?91:90,0);
 // Mirror the menu cursor for Back. Only the last page needs a button.
 put(1,16,showPage||index?6:32,8|32);
 if(index<matchCount)put(19,16,6,8);
 else for(j=0;j<6;j++)put(18+j%2,15+j/2,84+j,6);
}
U summary(U box,U earned){
 U i;
 memset(map+100,32,260);memset(pal+100,0,260);
 set_bkg_palette(2,2,summaryInk);
 set_bkg_data(70,1,ruleTile);
 for(i=4;i<=16;i++){put(i,5,70,1);put(i,11,70,1);}
 scoreRow(6,"Fifteens",fif,fif?8:10);
 scoreRow(7,"Pairs",pairs,pairs?8:10);
 scoreRow(8,"Runs",runs,runs?8:10);
 scoreRow(9,"Flush",flush,flush?8:10);
 scoreRow(10,"Nobs",nobs,nobs?8:10);
 scoreRow(12,box?"Crib total":"Hand total",earned,8);
 scoreRow(14,"New score",scoreAfter[showPage],11);
 pageDots(matchCount);
 if(LCDC_REG&LCDCF_WINON){show();sweep(1,1);}else pageSlide(0);
 do{i=key();}while(!(i&(J_A|J_LEFT)));
 return i&J_A;
}
U spotlight(U *a,U p,U box){
 U i=0,j,t,k,prev,mask,back=0;
 if(LCDC_REG&LCDCF_WINON){stageFrame(p,box);beamLevel(0);}
 else{i=matchCount-1;memset(map+100,32,260);memset(pal+100,0,260);reversePage=1;}
 prev=joypad();
 for(;;){
 for(j=2;j<18;j++)put(j,14,32,0);
 label((22-strlen(category[kinds[i]]))/2,14,category[kinds[i]],8);
 pageDots(i);
 mask=matches[i];
 if(LCDC_REG&LCDCF_WINON){lightCards(mask,0);sweep(1,1);prev=joypad();}
 if(reversePage)lightCards(0,0);
 beam(mask,1);
 for(t=0;;t++){
 vsync();twinkle(t&31);k=joypad();j=k&~prev;prev=k;
 if(j&J_LEFT){
 if(i){i--;break;}
 if(showPage){back=1;goto close;}
 }
 if(j&(J_A|J_RIGHT)){
 if(++i==matchCount)goto close;
 break;
 }
 }
 beam(mask,0);
 }
close:
 beam(mask,0);if(!back)lightCards(0,0);
 return back;
}
const palette_color_t nextInk[]={D,W,RGB(30,9,10),RGB(14,3,7)};
void countDeal(void){
 U p,*a,v,box,previous=0;
 cover(0,dealer^1);
 gb_decompress(packedFocus,focusArt);
 set_bkg_palette(0,1,lettering);blankStage();
 set_bkg_tiles(20,0,1,18,map);set_bkg_attributes(20,0,1,18,pal);
 SCX_REG=4;
 // Align the 16px keycap with the center of the 8px navigation row.
 memset(sheets[0],0,96);
 for(v=0;v<4;v++){
 memcpy(sheets[0]+v*16+8,art+(197u+v)*16,8);
 memcpy(sheets[0]+v*16+32,art+(197u+v)*16+8,8);
 }
 set_bkg_data(90,2,dots);set_bkg_data(84,6,sheets[0]);set_bkg_palette(6,1,nextInk);
 set_bkg_data(144,112,focusArt);
 set_bkg_palette(1,1,stageColors);
 shownTotal=99;
 counted=showPage=0;
 for(;;){
 p=showPage?dealer:dealer^1;
 box=showPage==2;a=box?crib:h[p];
 v=count(a,starter,box);combinations(a);
 if(showPage==counted){
 score[p]+=v;if(score[p]>121)score[p]=121;
 scoreAfter[counted++]=score[p];
 }
 // The previous page before a hand is the preceding hand's summary.
 if(previous){stageFrame(p,box);previous=0;}
 else{
 U back=spotlight(a,p,box);
 if(back){cover(1,showPage==1?dealer^1:dealer);showPage--;previous=1;continue;}
 }
 if(!summary(box,v))continue;
 cover(1,showPage==0?dealer:2);
 if(box||scoreAfter[showPage]==121)break;
 showPage++;
 }
 // Hide the stage before replacing the tiles it uses.
 blankStage();SCX_REG=0;
 gb_decompress(feltData,felt);

 set_bkg_palette(1,1,goldInk);set_bkg_palette(2,2,colors+8);set_bkg_palette(5,1,colors+20);
 set_bkg_data(144,99,art+144u*16u);set_bkg_data(70,22,art+70u*16u);
 set_bkg_palette(0,1,colors);set_bkg_palette(6,1,lightInk);
 if(done())HIDE_WIN;

 if(done())set_bkg_palette(7,1,colors+28);
}
