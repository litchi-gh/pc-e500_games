# makes the maps, and checks that the game can be finished: python world.py
import random
from collections import deque
W,H=24,4; GW=6; ROWS=12
random.seed(11)
TW,TH=GW*W,ROWS*H
# tiles: ' ' floor  . grass  T tree  M mountain  ~ water  # wall  , sand  ' snow  A conifer  Y cactus  L lava  = bridge ; X label
g=[['#']*TW for _ in range(TH)]
SOL=set('TM~#AYLX')
REG=["SSSVVK","SSSVVK","FFFDDD","PPFDDD","PPFDDD"]
AREA=dict(P=1,F=2,D=3,S=4,V=5,K=6)
GROUND=dict(P='.',F='.',D=',',S="'",V=' ',K=' ')
MIX=dict(P="TTM~",F="TTTTM~",D="YMYM",S="AAAM~",V="MMLL",K="MM#L")
BORD=dict(P='M',F='T',D='M',S='M',V='M',K='M')
def reg(x,y): return REG[y//H][x//W] if 0<=x<TW and 0<=y<5*H else None
# ground and natural obstacles
for y in range(5*H):
    for x in range(TW): g[y][x]=GROUND[reg(x,y)]
def blob(x,y,t):
    r=reg(x,y); w=random.randint(2,6)
    for dy in range(random.choice((1,1,2))):
        xx=x+random.randint(-1,1)
        if t=='M': xx-=xx%2; w+=w%2
        for dx in range(w):
            if reg(xx+dx,y+dy)==r and (xx+dx)//W==xx//W: g[y+dy][xx+dx]=t
for r in range(5):
    for c in range(GW):
        k=REG[r][c]
        for _ in range({'P':5,'F':8,'D':5,'S':6,'V':7,'K':7}[k]): blob(c*W+random.randint(0,W-3),r*H+random.randint(0,H-1),random.choice(MIX[k]))
def border():
    for y in range(5*H):
        for x in range(TW):
            r=reg(x,y)
            for dx,dy in((1,0),(-1,0),(0,1),(0,-1)):
                n=reg(x+dx,y+dy)
                if n!=r:
                    t=BORD[r]
                    if n is None and r in'PF': t='~' if r=='P' else 'T'
                    g[y][x]=t
                    if dx and t=='M':  # keep the two halves of a mountain together
                        g[y][x-1 if x%2 else x+1]=t
border()
ev={} # screen -> list of [pos,kind,arg]
def sc(x,y): return (y//H)*GW+x//W, (y%H)*W+x%W
def add(x,y,k,a):
    s,p=sc(x,y); ev.setdefault(s,[]).append([p,k,a])
def at(c,r,x,y): return (c*W+x,r*H+y)
pathset=set()
def isedge(p): return any(reg(p[0]+i,p[1]+j)!=reg(*p) for i,j in((1,0),(-1,0),(0,1),(0,-1)))
def seam(a,b): return reg(*b) is not None and (a[0]//W!=b[0]//W or a[1]//H!=b[1]//H)
def carve(a,b,allow=()):
    """cheapest path; prefers open ground, stays in its region except for tiles in allow"""
    import heapq
    rg=reg(*a); dist={a:0};prev={};q=[(0,a)]
    while q:
        d,p=heapq.heappop(q)
        if p==b: break
        if d>dist[p]: continue
        for dx,dy in((1,0),(-1,0),(0,1),(0,-1)):
            n=(p[0]+dx,p[1]+dy)
            if reg(*n)is None: continue
            edge=any(reg(n[0]+i,n[1]+j)!=reg(*n) for i,j in((1,0),(-1,0),(0,1),(0,-1)))
            if n not in allow and (edge or any(seam(n,m) and isedge(m) for m in((n[0]+1,n[1]),(n[0]-1,n[1]),(n[0],n[1]+1),(n[0],n[1]-1)))): continue
            if n in SPECIAL and n!=b: continue
            t=g[n[1]][n[0]]
            c=1 if n in pathset else (5 if t in SOL else 2)+hash((n[0]*7919+n[1]*104729)%97)%4
            if d+c<dist.get(n,1e9): dist[n]=d+c;prev[n]=p;heapq.heappush(q,(d+c,n))
    assert b in dist,(a,b)
    p=b
    while True:
        pathset.add(p)
        if g[p[1]][p[0]] in SOL: g[p[1]][p[0]]='=' if g[p[1]][p[0]] in '~L' else ' '
        elif reg(*p) in 'PF': g[p[1]][p[0]]=' '
        if p==a: break
        p=prev[p]
# key places on the overworld
TOWN=[at(0,4,6,1),at(2,4,14,1),at(3,4,8,2),at(1,1,8,1),at(3,1,14,1)]
DUN=[at(1,3,15,1),at(0,2,5,1),at(5,3,17,1),at(0,0,6,2),at(4,0,16,2),at(5,0,16,1)]
GATE=[(at(1,4,23,1),at(2,4,0,1)),(at(2,3,23,2),at(3,3,0,2)),(at(1,2,13,0),at(1,1,13,3)),(at(2,0,23,2),at(3,0,0,2)),(at(4,1,23,2),at(5,1,0,2))]
TREAS=[at(0,3,18,2),at(1,2,19,2),at(2,3,4,2),at(4,2,17,1),at(4,4,18,2),at(2,1,17,2),at(1,0,17,1),at(4,1,8,1),at(5,1,18,1)]
al=set()
for a,b in GATE: al|={a,b}
SPECIAL=set(TOWN+DUN+TREAS)
def door(p):
    for d in((0,1),(0,-1),(1,0),(-1,0)):
        n=(p[0]+d[0],p[1]+d[1])
        if not isedge(n) and n not in SPECIAL and reg(*n)==reg(*p) and not any(seam(n,m) and isedge(m) for m in((n[0]+1,n[1]),(n[0]-1,n[1]),(n[0],n[1]+1),(n[0],n[1]-1))): return n
def link(pts):
    for p in pts:
        if p in SPECIAL: carve(door(p),p)
    pts=[door(p) if p in SPECIAL else p for p in pts]
    for a,b in zip(pts,pts[1:]): carve(a,b,al)
link([TOWN[0],DUN[0]]);link([TOWN[0],GATE[0][0]]);link([TOWN[0],TREAS[0]])
link([GATE[0][1],TOWN[1],GATE[1][0]]);link([GATE[1][0],GATE[2][0],DUN[1]]);link([GATE[2][0],TREAS[1]]);link([GATE[1][0],TREAS[2]])
link([GATE[1][1],TOWN[2],TREAS[4],DUN[2],TREAS[3]])
link([GATE[2][1],TOWN[3],TREAS[6],DUN[3]]);link([TOWN[3],TREAS[5],GATE[3][0]])
link([GATE[3][1],TOWN[4],TREAS[7],GATE[4][0]]);link([GATE[3][1],DUN[4]])
link([GATE[4][1],TREAS[8],DUN[5]])
# gates must be 1 tile wide passages: border() already closed everything else
for i,(a,b) in enumerate(GATE): add(*a,10,i+1)
# screen edges: both sides agree
def fix_edges():
    for y in range(5*H):
        for x in range(TW):
            for dx,dy in((1,0),(0,1)):
                n=(x+dx,y+dy)
                if n[0]>=TW or n[1]>=5*H or (x//W==n[0]//W and y//H==n[1]//H): continue
                a,b=g[y][x] in SOL,g[n[1]][n[0]] in SOL
                if a!=b:
                    o,s=((n,(x,y)) if a else ((x,y),n))
                    if o in pathset or reg(*s)==reg(*o) and not any(reg(s[0]+i,s[1]+j)!=reg(*s) for i,j in((1,0),(-1,0),(0,1),(0,-1))):
                        g[s[1]][s[0]]=GROUND[reg(*s)]
                    else: g[o[1]][o[0]]=g[s[1]][s[0]]
for _ in range(6): fix_edges()
# --- dungeons: rooms of 3x1/2 joined by a random maze ---
def dungeon(c0,r0,cw,seed,theme='#',floor=' '):
    rnd=random.Random(seed);ox,oy=c0*W,r0*H;nx=cw*W//4;ys=(1,3,6)
    for y in range(8):
        for x in range(cw*W): g[oy+y][ox+x]=theme
    cell=[(i,j) for i in range(nx) for j in range(3)]
    par={c:c for c in cell}
    def f(c):
        while par[c]!=c:c=par[c]
        return c
    E=[((i,j),(i+1,j)) for i in range(nx-1) for j in range(3)]+[((i,j),(i,j+1)) for i in range(nx) for j in range(2)]
    rnd.shuffle(E);adj={c:[] for c in cell}
    for a,b in E:
        if f(a)!=f(b) or rnd.random()<.12: par[f(a)]=f(b);adj[a].append(b);adj[b].append(a)
    P=lambda c:(ox+c[0]*4+1,oy+ys[c[1]])
    for c in cell:
        x,y=P(c)
        for k in range(3):
            g[y][x+k]=floor
            if c[1]==1: g[y+1][x+k]=floor
    for a in cell:
        for b in adj[a]:
            if b[0]>a[0]:
                for k in range(1+(a[1]==1)): g[P(a)[1]+k][P(a)[0]+3]=floor
            if b[1]>a[1]:
                for y in range(P(a)[1]+1+(a[1]==1),P(b)[1]): g[y][P(a)[0]+1]=floor
    ent=(0,2);d={ent:0};q=deque([ent])
    while q:
        u=q.popleft()
        for v in adj[u]:
            if v not in d:d[v]=d[u]+1;q.append(v)
    for y in range(8):
        g[oy+y][ox+cw*W-1]=theme
        for k in range(1,cw): g[oy+y][ox+k*W-1]=g[oy+y][ox+k*W]
    # boss: farthest dead end that is not on a screen seam; blocks nothing else
    dead=sorted([c for c in cell if len(adj[c])==1 and c!=ent],key=lambda c:-d[c])
    return [P(ent)]+[(P(c)[0]+1,P(c)[1]) for c in dead],d
DG=[(0,5,2,3),(2,5,2,5),(0,7,3,8),(3,7,3,13),(0,9,3,21),(3,9,3,34)]
chest=0;CH=[]
def addchest(x,y,item):
    add(x,y,4,len(CH));CH.append(item)
# chest contents: kind(0-4 item,5 gold,6 weapon,7 armour),amount or tier,member
for t,i in zip(TREAS,[(0,3,0),(5,150,0),(1,2,0),(5,500,0),(2,2,0),(1,3,0),(3,2,0),(2,3,0),(3,3,0)]): addchest(*t,i)
DC=[[(6,1,0),(0,3,0)],[(7,2,1),(2,1,0),(5,200,0)],[(6,3,2),(3,1,0),(1,2,0)],[(7,4,0),(2,2,0),(5,900,0)],[(6,4,1),(1,4,0),(3,2,0)],[(6,5,1),(7,5,0),(6,5,2),(2,4,0)]]
DENT=[]
for n,(c,r,cw,sd) in enumerate(DG):
    spots,d=dungeon(c,r,cw,sd)
    ent=spots[0];b=spots[1];DENT.append(ent)
    if n<5: add(*b,5,n+1)
    else: THR_FROM=b
    for i,s in zip(DC[n],spots[2:]): addchest(*s,i)
    assert len(spots)-2>=len(DC[n]),(n,len(spots))
# --- towns ---
TPOS=[(4,5),(5,5),(4,6),(5,6),(0,11)]; TT=['T','T','Y','A','M']
def town(i):
    c,r=TPOS[i];t=TT[i];ox,oy=c*W,r*H;fl=GROUND['PFDSV'[i]]
    a=[t*2+'#1111#'+t+'#2222#'+t+'#33333#'+t, t*2+'##_###'+t+'##_###'+t+'##_####'+t, ' '+fl*22+t, t*3+fl*5+t*2+fl*5+t*2+fl*4+t*3]
    for y in range(4):
        assert len(a[y])==24,(y,len(a[y]))
        for x in range(24): g[oy+y][ox+x]=a[y][x]
    add(ox+4,oy+1,7,i+1);add(ox+11,oy+1,8,i+1);add(ox+18,oy+1,9,i+1)
    x,y=TOWN[i];s,p=sc(ox+1,oy+2);add(x,y,1,s*96+p)
    s,p=sc(x,y);add(ox,oy+2,3,s*96+p)
for i in range(5): town(i)
def npc(i,x,y,k,a): c,r=TPOS[i];add(c*W+x,r*H+y,k,a)
SOL|=set('123_')
npc(0,5,3,12,0);npc(0,13,3,6,1);npc(0,19,3,13,2)
npc(1,5,3,11,1);npc(1,12,3,6,4);npc(1,19,3,6,5)
npc(2,5,3,11,2);npc(2,12,3,6,7);npc(2,19,3,6,8)
npc(3,5,3,6,9);npc(3,12,3,6,10);npc(3,19,3,6,11)
npc(4,5,3,6,12);npc(4,12,3,6,13);npc(4,19,3,6,14)
# dungeon doors
for n in range(6):
    x,y=DUN[n];ex,ey=DENT[n]
    s,p=sc(ex+1,ey);add(x,y,2,s*96+p);s,p=sc(x,y);add(ex,ey,3,s*96+p)
# throne
ox,oy=1*W,11*H
for y,r in enumerate(["#"*24,"#"+" "*22+"#","  "+" "*21+"#","#"*24]):
    for x in range(24): g[oy+y][ox+x]=r[x]
g[oy+2][ox]=' '
for x in (4,8,12,16): g[oy+1][ox+x]='#'
add(ox+20,oy+1,5,6);g[oy+2][ox+20]=' '
for x in range(21,24): g[oy+1][ox+x]='#';g[oy+2][ox+x]='#'
x,y=THR_FROM;s,p=sc(ox+1,oy+2);add(x,y,3,s*96+p);s,p=sc(x,y);add(ox,oy+2,3,s*96+p)
USED=[s for s in range(GW*ROWS) if s//GW<11 or s%GW<2]
AR={}
for s in USED:
    c,r=s%GW,s//GW
    if r<5: a=AREA[REG[r][c]]
    elif (c,r) in TPOS: a=14+TPOS.index((c,r))
    elif s==67: a=13
    else:
        a=next(7+n for n,(c0,r0,cw,_) in enumerate(DG) if c0<=c<c0+cw and r0<=r<r0+2)
    AR[s]=a
BOSSOUT=[ (lambda q:q[0]*96+q[1])(sc(*DUN[n])) for n in range(5)]
def tile(x,y): return g[y][x]
def events_at(x,y):
    s,p=sc(x,y); return [e for e in ev.get(s,[]) if e[0]==p]
def reach(start,R,warps=True):
    q=deque([start]);seen={start:None};bump=set()
    while q:
        u=q.popleft()
        for dx,dy in((1,0),(-1,0),(0,1),(0,-1)):
            n=(u[0]+dx,u[1]+dy)
            if not(0<=n[0]<TW and 0<=n[1]<TH) : continue
            if sc(*n)[0] not in USED: continue
            e=events_at(*n)
            if e:
                e=e[0]
                if e[1]>3 and not(e[1]==10 and R>=e[2]) and not(e[1]==5 and R>=e[2]): bump.add((n,u));continue
                if e[1]<=3:
                    s,p=divmod(e[2],96);t=(s%GW*W+p%W,s//GW*H+p//W)
                    if t not in seen: seen[t]=u;q.append(t)
                    continue
            elif g[n[1]][n[0]] in SOL: continue
            if n not in seen: seen[n]=u;q.append(n)
    return seen,bump
START=(TPOS[0][0]*W+8,TPOS[0][1]*H+2)
def seam_any(a,b): return a[0]//W!=b[0]//W or a[1]//H!=b[1]//H
if __name__=='__main__':
    for y in range(TH):
        if y%4==0: print('-'*TW)
        l=list(g[y])
        for x in range(TW):
            e=events_at(x,y)
            if e: l[x]=chr(ord('a')+e[0][1]-1)
        print(''.join(l))
    # nobody can stand on a tile whose neighbour screen tile is solid only on the far side
    for y in range(TH):
        for x in range(TW):
            for dx,dy in((1,0),(0,1)):
                X2,Y2=x+dx,y+dy
                if X2<TW and Y2<TH and (x//W!=X2//W or y//H!=Y2//H) and y//H<11 and Y2//H<11:
                    if AR[sc(x,y)[0]]>13 or AR[sc(X2,Y2)[0]]>13: continue
                    a=g[y][x] in SOL;b=g[Y2][X2] in SOL
                    assert a==b,('edge',x,y,X2,Y2,g[y][x],g[Y2][X2])
    for R in range(6):
        seen,bump=reach(START,R)
        ks=sorted((k,a) for (n,u) in bump for _,k,a in events_at(*n))
        print('R',R,len(seen),'boss',sorted({a for k,a in ks if k==5}),'chest',sorted({a for k,a in ks if k==4}),'towns',sorted({a for k,a in ks if k==7}),'gates',sorted({a for k,a in ks if k==10}))
    for R in range(6):
        seen,_=reach(START,R)
        for p in seen:
            for dx,dy in((1,0),(-1,0),(0,1),(0,-1)):
                n=(p[0]+dx,p[1]+dy)
                if 0<=n[0]<TW and 0<=n[1]<TH and seam_any(p,n) and AR[sc(*p)[0]]<13:
                    for e in events_at(*n): assert e[1] in(4,5) or e[1]<4 or R>=e[2],('gate on a seam',p,n,e)
    for s,e in ev.items():
        assert len({p for p,_,_ in e})==len(e),('two events on one tile',s,e)
    print('max events',max(map(len,ev.values())),'chests',len(CH))
