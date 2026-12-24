U orderOf(U c){return byRank?rank(c)*4+suit(c):c;}
void sort(U*h,U n){
 U i,j,c;for(i=1;i<n;i++){c=h[i];for(j=i;j&&orderOf(h[j-1])>orderOf(c);j--)h[j]=h[j-1];h[j]=c;}
}
void removeCard(U*h,U n,U i){while(++i<n)h[i-1]=h[i];}

U move(U i,U n,U k){
 if(k&(J_LEFT|J_UP))return i?i-1:n-1;
 if(k&(J_RIGHT|J_DOWN))return i+1==n?0:i+1;
 return i;
}
// Both selectors use a nonempty mask of playable slots. Moving wraps
// through the original hand, skipping illegal and already played cards.
U firstLegal(U mask){
 U i=0;
 while(!(mask&(1<<i)))i++;
 return i;
}
U nextLegal(U i,U n,U mask,U k){
 do{i=move(i,n,k);}while(!(mask&(1<<i)));
 return i;
}
