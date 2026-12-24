// Evaluate one of the 60 discard samples per frame, while cards travel.
const U samples[]={2,18,34,50};
U aiI,aiJ,sample,kept[4],dropA,dropB;
int bestKeep,keep;
void startThinking(void){
 bestKeep=-100;aiI=sample=0;aiJ=thinking=1;
}
void thinkStep(void){
 U i,z,m=h[1][aiI],q=h[1][aiJ],b;
 if(!sample){
 for(i=z=0;i<6;i++)if(i!=aiI&&i!=aiJ)kept[z++]=h[1][i];
 keep=0;
 }
 keep+=count(kept,samples[sample],0);
 if(++sample<4)return;
 sample=0;
 b=(rank(m)==rank(q)||val(m)+val(q)==15)?7:0;
 if(val(m)==5||val(q)==5)b+=5;
 if(dealer)keep+=b;else keep-=b;
 if(keep>bestKeep){bestKeep=keep;dropA=aiI;dropB=aiJ;}
 if(++aiJ==6){aiI++;aiJ=aiI+1;if(aiI==5)thinking=0;}
}

// Return a slot, or 9 when no card fits under 31.
U cpuPeg(U legal){
 U i,sel=9,c;
 int v,b=-100;
 for(i=0;i<4;i++)if(legal&(1<<i)){
 c=h[1][i];v=peg(c)*10+val(c);
 if(total+val(c)==5||total+val(c)==21)v-=8;
 if(v>b){sel=i;b=v;}
 }
 return sel;
}
