U h[4][6],size[4],tr,up,maker,out,played[4],wins[2],taken[4],lead,high,best,goal,stick;

const U suitIcon[]={91,93,94,95};
U effective(U c){return rank(c)==10&&suit(c)==(tr^1)?tr:suit(c);}
U power(U c){
 U s=effective(c);
 if(s==tr&&rank(c)==10)return suit(c)==tr?60:59;
 return (s==tr?40:s==lead?20:0)+(rank(c)?rank(c):13);
}
U options(U p,U discard){
 U i,m=0;
 if(!discard&&lead<4)for(i=0;i<size[p];i++)if(effective(h[p][i])==lead)m|=1<<i;
 return m?m:(1<<size[p])-1;
}
U choices;
