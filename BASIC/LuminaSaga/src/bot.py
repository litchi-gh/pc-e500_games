# autopilot: python bot.py FOLDER writes bot1.bas - bot6.bas, one per chapter. e500 run bot1.bas --ram 64 --seconds 600 must end with BOT OK
import sys
from collections import deque
import world as w
D=[(0,-1),(0,1),(-1,0),(1,0)]
def ev(n,opened,N,R):
    for e in w.events_at(*n):
        p,k,a=e
        if k==4 and a in opened or k in(5,10) and R>=a or k==11 and N!=a: continue
        return e
def path(start,goal,opened,N,R):
    q=deque([start]);prev={start:None}
    while q:
        u=q.popleft()
        for i,(dx,dy) in enumerate(D):
            n=(u[0]+dx,u[1]+dy)
            if not(0<=n[0]<w.TW and 0<=n[1]<w.TH) or w.sc(*n)[0] not in w.USED: continue
            if w.AR[w.sc(*u)[0]]>12 and w.sc(*n)[0]!=w.sc(*u)[0]: continue
            e=ev(n,opened,N,R);t=n
            if n==goal and e and e[1]>3:
                r=[i+1];
                while prev[u]: u,m=prev[u];r.append(m)
                return ''.join(map(str,r[::-1]))
            if e and e[1]>3: continue
            if not e and not w.events_at(*n) and w.g[n[1]][n[0]] in w.SOL: continue
            if e:
                s,p=divmod(e[2],96);t=(s%6*24+p%24,s//6*4+p//24)
            if t not in prev: prev[t]=(u,i+1);q.append(t)
def simulate(pos,moves,opened,N,R):
    for m in moves:
        n=(pos[0]+D[int(m)-1][0],pos[1]+D[int(m)-1][1]);e=ev(n,opened,N,R)
        if e and e[1]>3: return n if e[1]==4 and w.seam_any(pos,n) else pos
        if e: s,p=divmod(e[2],96);n=(s%6*24+p%24,s//6*4+p//24)
        pos=n
    return pos
allev={}
for s,l in w.ev.items():
    for p,k,a in l: allev.setdefault((k,a),[]).append((s%6*24+p%24,s//6*4+p//24))
SEG=[dict(R=0,N=1,lv=7,t=1,goals=[(12,0),(6,1),(13,2),(4,0),(4,9),(4,10),(5,1)]),
 dict(R=1,N=1,lv=14,t=2,goals=[(11,1),(6,4),(4,1),(4,2),(4,11),(4,12),(4,13),(5,2)]),
 dict(R=2,N=2,lv=20,t=3,goals=[(11,2),(4,3),(4,4),(4,14),(4,15),(4,16),(5,3)]),
 dict(R=3,N=3,lv=26,t=4,goals=[(7,4),(4,5),(4,6),(4,17),(4,18),(4,19),(5,4)]),
 dict(R=4,N=3,lv=31,t=5,goals=[(7,5),(4,7),(4,20),(4,21),(4,22),(5,5)]),
 dict(R=5,N=3,lv=70,t=5,goals=[(4,8),(4,23),(4,24),(4,25),(4,26),(5,6)])]
OUT=sys.argv[1]
def make(k):
    g=SEG[k];town=min(k,4);cx,cy=w.TPOS[town];pos=(cx*24+1,cy*4+2);op=set();N=g['N'];R=g['R'];data=[]
    s0,p0=w.sc(*pos)
    for goal in g['goals']:
        best=None
        for t in allev[goal]:
            m=path(pos,t,op,N,R)
            if m and (best is None or len(m)<len(best)): best=m
        assert best,(k,goal)
        pos=simulate(pos,best,op,N,R)
        if goal[0]==4: op.add(goal[1])
        if goal[0]==11: N+=1
        if goal[0]==5 and goal[1]<6: v=w.BOSSOUT[goal[1]-1];R+=1;pos=(v//96%6*24+v%96%24,v//96//6*4+v%96//24)
        s,p=w.sc(*pos)
        data.append((best,s,p%24,p//24))
    src=open('../LUMINA.BAS',encoding='utf8').read().strip().split('\n')
    L={int(l.split(' ',1)[0]):l.split(' ',1)[1] for l in src}
    L[20]='CLEAR:CLS:WAIT 0:RANDOMIZE:GOSUB 4000:GOSUB 9000'
    L[110]='GOSUB 9100';L[120]='IF K=0 THEN 110'
    L[1710]='K=5:IF BT THEN IF RND 3=1 THEN K=4';del L[1720];del L[1730]
    L[1990]='READ B:GOTO 1985';L[2910]='RETURN'
    L[3850]='CLS:PRINT "BOT OK ENDING";R;N;O$;" FRE";FRE 0:END'
    L[3410]='PRINT "BOT LOST";S;X;Y;BO:STOP'
    L[3420]='BT=0:BC=BC+1:FOR I=0 TO N-1:HP(I)=MH(I):MP(I)=MM(I)'
    L[9000]='S=%d:X=%d:Y=%d:N=%d:R=%d:Z=500:T=%d:U=12:O$="0000000000000000000000000000":FOR I=0 TO 4:IT(I)=9:NEXT I'%(s0,p0%24,p0//24,g['N'],g['R'],town+1)
    L[9010]='FOR I=0 TO 2:LV(I)=%d:L=LV(I)-1:GOSUB 1940:EX(I)=V:WP(I)=%d:AR(I)=%d:GOSUB 1900:NEXT I:GOSUB 3040:SG=0:PP=1:RETURN'%(g['lv'],g['t'],g['t'])
    L[9100]='IF PP>LEN PA$ THEN GOSUB 9200';L[9110]='K=VAL MID$(PA$,PP,1):PP=PP+1:RETURN'
    line=9500;n=0
    chunks=[]
    for m,s,x,y in data:
        cs=[m[i:i+200] for i in range(0,len(m),200)]
        for i,cc in enumerate(cs): chunks.append((cc,s if i==len(cs)-1 else -1,x,y))
    L[9200]='IF SG>0 THEN IF CS>=0 AND (CS<>S OR CX<>X OR CY<>Y) THEN PRINT "BOT BAD";SG;CS;CX;CY;S;X;Y:STOP'
    L[9210]='IF SG=%d THEN CLS:PRINT "BOT OK";R;N;BC;Z;LV(0);O$;" FRE";FRE 0:END'%len(chunks)
    L[9220]='RESTORE 9500+SG:READ PA$,CS,CX,CY:SG=SG+1:PP=1:RETURN'
    for i,ch in enumerate(chunks): L[9500+i]='DATA "%s",%d,%d,%d'%ch
    open(f'{OUT}/bot{k+1}.bas','w',encoding='utf8',newline='\n').write(''.join(f'{n} {L[n]}\n' for n in sorted(L)))
    print(k+1,'steps',[len(d[0]) for d in data],sum(len(d[0]) for d in data))
for k in range(6): make(k)
