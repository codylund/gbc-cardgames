"""Draw a miniature four-point compass on the backs of the cards."""
def stamp(a,x,y,w,h):
    if min(w,h)<5:return
    cx,cy=x+w//2,y+h//2
    r=min((w-2)//2,(h-2)//2)
    for i in range(-r,r+1):
        for j in range(-r,r+1):
            d=max(abs(i),abs(j))+2*min(abs(i),abs(j))
            if d<=r:a[cy+j][cx+i]=3 if d==r or not i and not j else 1
    if w>=11:
        for u in (x+2,x+w-3):
            for v in (y+2,y+h-3):a[v][u]=1
