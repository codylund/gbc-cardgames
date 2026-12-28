// A thin edge slips, springs back, and settles. Leave the end silent
// so the length counter stops the wave before the next cycle.
const U edge[][16]={
 {0x01,0x63,0x17,0x31,0x24,0x52,0x01,0x23,0x21,0x11,0x00,0x00,0,0,0,0},
 {0x01,0x42,0x06,0x51,0x03,0x42,0x11,0x12,0x21,0x10,0x00,0x00,0,0,0,0},
 {0x01,0x24,0x76,0x31,0x01,0x34,0x32,0x10,0x01,0x21,0x10,0x00,0,0,0,0}
};
void flick(U shape,unsigned divisor){
 volatile U *wave=(volatile U*)0xff30;
 NR30_REG=0;
 for(U i=0;i<16;i++)wave[i]=edge[shape][i];
 NR30_REG=128;NR31_REG=253;NR32_REG=32;
 NR33_REG=divisor;NR34_REG=0xc0|(divisor>>8);
}
void riffle(void){
 static const U gap[]={4,3,3,2,3,2,2,2,2,2,2,2,3,2,3,3,4,5};
 static const U pace[]={95,118,105,129,122,140,114,131,143,128,146,121,136,117,105,124,92,98};
 vsync();
 for(U i=0;i<sizeof(gap);i++){
  flick(i&1,1100+pace[i]);
  for(U f=0;f<gap[i];f++)vsync();
 }
 flick(2,1000);
}
// Only the initial hand uses the slide and landing. Other flights keep
// their own cues. The first four audio frames run at either card speed.
U dealing;
void dealSound(U frame){
 static const U lengths[]={4,5,5,6,4};
 static const U volumes[]={0x30,0x61,0x51,0x31,0x50};
 static const U rates[]={0x47,0x44,0x46,0x54,0x54};
 NR41_REG=64-lengths[frame];NR42_REG=volumes[frame];
 NR43_REG=rates[frame];NR44_REG=0xc0;
}
