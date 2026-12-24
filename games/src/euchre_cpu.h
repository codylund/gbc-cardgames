// CPU decisions use the current deal, without rendering or polling input.
// Return suit 0..3 or pass (4). A lone call sidelines the opposite seat.
U cpuBid(U p,U round,U forced){
 U i,s,c,v,b=0,choice=4;
 for(s=0;s<4;s++){
 if((s==suit(up))==round)continue;
 tr=s;v=0;
 for(i=0;i<5;i++){
 c=h[p][i];if(effective(c)==s)v+=power(c)>=59?5:rank(c)==0?4:3;
 else if(!rank(c))v+=2;
 }
 if(!round){if(p==dealer)v+=rank(up)==10?5:3;else if((p^2)==dealer)v+=2;}
 if(v>=b){choice=s;b=v;}
 }
 if(b<10&&!forced)return 4;
 if(b>=17)out=p^2;
 return choice;
}

// A discard takes the weakest card. Preserve a partner's winning trick.
U cpuPick(U p,U discard,U legal){
 U i,a=99,weak=99,w=99,win=99,v;
 for(i=0;i<size[p];i++){
 if(!(legal&(1<<i)))continue;
 v=power(h[p][i]);
 if(v<w){weak=i;w=v;}
 if(v>high&&v<win){a=i;win=v;}
 }
 if(discard||a==99||(lead<4&&(p^2)==best))return weak;
 if(lead==4){
 for(i=0;i<size[p];i++)if(power(h[p][i])>power(h[p][a]))a=i;
 }
 return a;
}
