// Game Boy wave RAM is only written with the DAC off.
const U bell[]={0x89,0xce,0xed,0xba,0xab,0xcc,0xa8,0x76,0x66,0x76,0x42,0x12,0x34,0x34,0x45,0x67};
const U body[]={0x89,0xce,0xff,0xed,0xba,0x98,0x99,0xab,0xba,0x86,0x31,0x00,0x12,0x33,0x45,0x67};
void waveform(const U *data){
 NR30_REG=0;
 memcpy((U*)0xff30,data,16);
 NR30_REG=128;
}
#define WAVE(hz) (2048-65536UL/(hz))
#define PULSE(hz) (2048-262144UL/(hz))
#define NOTE(hz,d) {WAVE(hz)&255,128|(WAVE(hz)>>8),PULSE(hz)&255,128|(PULSE(hz)>>8),d}
const U chimes[][5]={
 NOTE(523,6),NOTE(659,6),NOTE(784,8),NOTE(1175,5),NOTE(1047,25),
 NOTE(523,8),NOTE(392,8),NOTE(330,8),NOTE(262,9),NOTE(196,27)
};
// Run the chime alongside confetti. Finish in silence until replay.
U note,age;
void chime(U won){
 if(!age){
 if(note==5)return;
 const U *n=chimes[(won?0:5)+note];
 NR32_REG=0x40;NR33_REG=n[0];NR34_REG=n[1];
 NR21_REG=0x80;NR22_REG=won?0x32:0x22;
 NR23_REG=n[2];NR24_REG=n[3];
 age=n[4];
 }
 age--;
 if(age==0){note++;NR32_REG=0;}
 else if(age==chimes[(won?0:5)+note][4]/2)NR32_REG=0x60;
}
volatile U impactAge;
// Advance on VBlank so the pitch drop is independent of card speed.
void thudFrame(void){
 static const unsigned drop[]={WAVE(186),WAVE(118),WAVE(87),WAVE(73),WAVE(65),WAVE(60),WAVE(57),WAVE(54),WAVE(52),WAVE(50)};
 U i=impactAge;
 if(!i)return;
 if(i==10){NR32_REG=0;impactAge=0;return;}
 if(i==1){NR41_REG=51;NR42_REG=0x51;NR43_REG=0x55;NR44_REG=0xc0;}
 NR32_REG=i<3?32:i<6?64:96;
 NR33_REG=drop[i];NR34_REG=drop[i]>>8;
 impactAge++;
}
void thud(void){
 waveform(body);
 NR41_REG=60;NR42_REG=0x71;NR43_REG=0x43;NR44_REG=0xc0;
 NR32_REG=32;NR33_REG=WAVE(186)&255;NR34_REG=128|(WAVE(186)>>8);
 impactAge=1;
}
