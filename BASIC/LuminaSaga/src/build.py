# game.txt (program) + text.txt (talk) + world.py (maps) + art.py + data.py -> ../LUMINA.BAS
import sys
import world as w
from data import *
from art import ART,AI,GL,HERO,g6,hexrows,rows_to_img
out={}
def L(n,t):
    assert n not in out,n
    out[n]=t
for l in open('game.txt',encoding='utf8').read().strip().split('\n'):
    n,t=l.split(' ',1);L(int(n),t)
q=lambda s:'"'+s+'"'
# run codes: one character = tile kind and length, codes 35..
T=[(' ',32,32,12),('.',46,46,12),('T',235,235,8),('M',228,229,8),('~',126,126,10),('#',135,135,12),(',',44,44,8),("'",39,39,6),('A',232,232,4),('Y',89,89,2),('L',87,87,3),('=',61,61,2)]
code={};c=35
for ch,_,_,m in T:
    for k in range(1,m+1): code[ch,k]=chr(c);c+=1
LAB={'1':chr(c),'2':chr(c+1),'3':chr(c+2)};assert c+2<127,c
# a bridge '=' is shown as '+': codes below 48 can be walked on
def enc(s):
    o='';i=0
    while i<len(s):
        ch=s[i]
        if ch in LAB: o+=LAB[ch];i+=4 if ch!='3' else 5;continue
        if ch=='_':ch='#'
        j=i
        while j<len(s) and s[j].replace('_','#')==ch and j-i<max(k for a,k in code if a==ch) and (j//24==i//24): j+=1
        if ch=='M' and (j-i)%2 and j-i>1: j-=1
        o+=code[ch,j-i];i=j
    return o
L(5000-1,'REM --- MAPS: RUN-CODED TILES,AREA,EVENTS,(POS,KIND,ARG)... ---')
for s in w.USED:
    c0,r0=s%6,s//6
    m=''.join(''.join(w.g[r0*4+y][c0*24:c0*24+24]) for y in range(4))
    ev=w.ev.get(s,[])
    L(5000+s,'DATA '+q(enc(m))+',%d,%d'%(w.AR[s],len(ev))+''.join(',%d,%d,%d'%tuple(e) for e in ev))
L(5900,'REM --- TOWNS 1-5, DUNGEON EXITS 1-5 ---')
for i in range(5):
    s,p=w.sc(w.TPOS[i][0]*24+1,w.TPOS[i][1]*4+2);L(5901+i,'DATA %d'%(s*96+p));L(5911+i,'DATA %d'%w.BOSSOUT[i])
L(5999,'REM --- TALK: PAIRS OF LINES, "" ENDS ---')
for l in open('text.txt',encoding='utf8').read().strip().split('\n'):
    n,t=l.split(' ',1)
    parts=[p.split('","') for p in t.strip('"').split('"/"')]
    for p in parts:
        assert len(p)==2,(n,p)
        for x in p: assert len(x)<=39,(n,len(x),x); assert '"' not in x
    L(int(n),'DATA '+','.join(q(x) for p in parts for x in p)+',""')
L(7000,'REM --- FOES OF AREA 1-12 ---')
for i,a in enumerate(AREAE): L(7001+i,'DATA %d,%d,%d'%a)
L(7099,'REM --- FOE: NAME,PICTURE,HP,ATK,DEF,SPD,EXP,GOLD,WEAK,SKILL ---')
f=lambda n,a,*r:'DATA '+q(n)+',%d,'%AI[a]+','.join(map(str,r))
for i in range(len(E)): L(7100+i,f(*foe(i)))
for i,b in enumerate(B): L(7131+i,f(*b))
L(7199,'REM --- FOE PICTURES: 3 ROWS ---')
for i,(k,im) in enumerate(ART): h=hexrows(im);k=2 if len(h[0])>48 else 3;L(7200+2*i,'DATA '+','.join(map(q,h[:k])));k<3 and L(7201+2*i,'DATA '+q(h[2]))
# logo, 5x7 letters doubled with rounded corners
F=dict(L="#....|#....|#....|#....|#....|#....|#####",U="#...#|#...#|#...#|#...#|#...#|#...#|.###.",M="#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",I="###|.#.|.#.|.#.|.#.|.#.|###",N="#...#|##..#|##..#|#.#.#|#..##|#..##|#...#",A=".###.|#...#|#...#|#####|#...#|#...#|#...#",S=".####|#....|#....|.###.|....#|....#|####.",G=".###.|#...#|#....|#.###|#...#|#...#|.###.")
rows=['']*7
for ch in "LUMINA SAGA":
    a=F[ch].split('|') if ch in F else ['.']*7
    rows=[r+x+'.' for r,x in zip(rows,a)]
rows=[r[:-1] for r in rows];W=len(rows[0]);P=lambda x,y:0<=x<W and 0<=y<7 and rows[y][x]=='#'
big=[['.']*(2*W) for _ in range(16)]
for y in range(7):
    for x in range(W):
        p=P(x,y);a,b,c1,d=P(x,y-1),P(x+1,y),P(x-1,y),P(x,y+1)
        e=[p]*4
        if c1==a and c1!=d and a!=b:e[0]=a
        if a==b and a!=c1 and b!=d:e[1]=b
        if d==c1 and d!=b and c1!=a:e[2]=c1
        if b==d and b!=a and d!=c1:e[3]=d
        for k,v in enumerate(e):
            if v: big[1+y*2+k//2][x*2+k%2]='#'
logo=hexrows(rows_to_img('\n'.join(''.join(r) for r in big),2*W,16,False));assert len(logo[0])<250,len(logo[0])
L(8000,'DATA '+q(logo[0]));L(8001,'DATA '+q(logo[1]));print('logo width',2*W)
L(8010,'REM --- MAP SIGNS (13), HERO (2), AREA NAMES, TILES: CODE,CODE,LONGEST RUN ---')
L(8011,'DATA '+','.join(q(g6(GL[k])) for k in range(1,14)))
L(8012,'DATA '+','.join(q(g6(h)) for h in HERO))
L(8013,'DATA '+','.join(map(q,["ﾙﾐﾅﾍｲｹﾞﾝ","ﾏﾖｲﾉﾓﾘ","ｱｶｲｻﾊﾞｸ","ﾊｸｷﾞﾝｺｳｹﾞﾝ","ﾎﾉｵﾉﾀﾞｲﾁ","ﾔﾐﾉｸﾆ","ｺﾀﾞﾏﾉﾄﾞｳｸﾂ","ﾓﾘﾉｼﾝﾃﾞﾝ","ｽﾅﾉﾋﾟﾗﾐｯﾄﾞ","ｺｵﾘﾉﾄｳ","ﾖｳｶﾞﾝｸﾂ","ﾉｸｽﾉｼﾛ","ﾔﾐﾉｷﾞｮｸｻﾞ","ﾎｼﾐﾑﾗ","ﾓﾘﾉﾏﾁ ﾘｰﾌ","ｵｱｼｽ ｻﾝﾄﾞﾗ","ﾕｷﾉﾏﾁ ﾈｰｼﾞｭ","ｶｼﾞﾉﾏﾁ ﾊﾞﾙｶ"])))
TC=[(a if ch!='=' else 43,b if ch!='=' else 43,m) for ch,a,b,m in T]
L(8014,'DATA '+','.join('%d,%d,%d'%t for t in TC)+',0,0,0,"ﾔﾄﾞﾔ","ﾌﾞｷﾔ","ﾄﾞｳｸﾞ"')
L(8050,'REM --- PARTY: NAME,JOB,WEAPON; TIERS; PRICES; ITEMS ---')
L(8051,'DATA "ｿﾗ","ｹﾝｼ","ｹﾝ","ﾐﾗ","ﾏﾎｳﾂｶｲ","ﾂｴ","ｾﾅ","ｿｳﾘｮ","ﾔﾘ"')
L(8052,'DATA "ｷﾉ","ﾄﾞｳﾉ","ﾃﾂﾉ","ﾊｶﾞﾈﾉ","ｷﾞﾝﾉ","ﾎｼﾉ","ﾙﾐﾅﾉ",'+','.join(map(str,WPRICE)))
L(8053,'DATA '+','.join('%s,%d'%(q(n),p) for n,p,_ in IT))
L(8060,'REM --- SPELLS: OWNER,LEVEL,NAME,MP,TYPE,POWER,ELEMENT ---')
for i,s in enumerate(SP): L(8061+i,'DATA %d,%d,"%s",%d,%d,%d,%d'%s)
L(8099,'REM --- CHESTS: KIND,AMOUNT OR TIER,MEMBER ---')
for i,h in enumerate(w.CH): L(8100+i,'DATA %d,%d,%d'%h)
L(8299,'REM --- TUNES: PITCH,LENGTH, -1 ENDS ---')
N=dict(C4=222,G4=141,A4=123,B4=107,C=100,D=86,E=75,F=69,G=59,A=50,B=42,c=39,d=32,e=26,g=18)
tn=lambda s:'DATA '+','.join('%d,%d'%(N[x.split(':')[0]],int(int(x.split(':')[1])*256000/(90+4*N[x.split(':')[0]])/1000)) for x in s.split())+',-1'
L(8300,tn('G:90 c:90 e:90 g:260'));L(8310,tn('C:70 E:70 G:70 c:200'));L(8320,tn('E:160 D:160 C:160 G4:320'))
L(8330,tn('E:200 D:200 C:200 B4:200 A4:500'));L(8340,tn('C:120 C:60 C:60 E:120 G:120 c:400'))
L(8350,tn('E:300 G:300 c:450 B:150 A:300 G:300 E:600 F:300 A:300 G:450 F:150 E:300 D:300 C:800'))
txt=''.join('%d %s\n'%(n,out[n]) for n in sorted(out))
for l in txt.split('\n'): assert len(l)<=250,(len(l),l[:60])
open(sys.argv[1] if len(sys.argv)>1 else '../LUMINA.BAS','w',encoding='utf8',newline='\n').write(txt)
print('lines',len(out),'chars',len(txt))
