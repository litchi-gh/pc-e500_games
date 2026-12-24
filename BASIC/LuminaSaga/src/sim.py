# plays the campaign 300 times with the same formulas as the game, for balance: python sim.py
import random,sys
from data import *
# per stage: party, area battles before the dungeon, dungeon battles, boss, town tier, levels expected
ST=[(1,1,7,7,8,0,1),(2,2,9,8,12,1,2),(3,3,10,9,14,2,3),(3,4,10,10,14,3,4),(3,5,8,11,15,4,5),(3,6,6,12,18,5,5)]
def run(seed):
    R=random.Random(seed);G=60;lv=[1]*3;ex=[0]*3;w=[0]*3;a=[0]*3;it=[3,0,0,0];log=[];hp=[0]*3;mp=[0]*3
    def st(i): return stats(i,lv[i],w[i],a[i])
    def rest(n):
        for i in range(n): s=st(i);hp[i]=s[0];mp[i]=s[1]
    def shop(n,t):
        nonlocal G
        G-=min(G,4*n*t)
        for i in range(n):
            if w[i]<t and G>=WPRICE[t]:G-=WPRICE[t];w[i]=t
            if a[i]<t and G>=WPRICE[t]*3//4:G-=WPRICE[t]*3//4;a[i]=t
        k=0 if t<3 else 1
        while it[k]<8 and G>=IT[k][1]:G-=IT[k][1];it[k]+=1
        while t>1 and it[2]<4 and G>=100*4:G-=100;it[2]+=1
        while t>2 and it[3]<2 and G>=200*4:G-=200;it[3]+=1
    def fight(fs,n,boss=False):
        nonlocal G
        fs=[list(f) for f in fs];hm=[f[2] for f in fs];gu=1;rounds=0
        while True:
            rounds+=1;order=[]
            for i in range(n):
                if hp[i]>0: order.append((st(i)[4]*(50+R.randint(1,100)),0,i))
            for j,f in enumerate(fs):
                if f[2]>0: order.append((f[5]*(50+R.randint(1,100)),1,j))
            for _,side,k in sorted(order,reverse=True):
                al=[f for f in fs if f[2]>0]
                if not al: break
                if side==0:
                    if hp[k]<=0: continue
                    s=st(k);low=[i for i in range(n) if 0<hp[i]<st(i)[0]*.45];dead=[i for i in range(n) if hp[i]<=0]
                    know=[p for p in SP if p[0]==k and p[1]<=lv[k] and p[3]<=mp[k]]
                    h=[p for p in know if p[4] in(3,4)]
                    if dead and it[3]>0: it[3]-=1;hp[dead[0]]=st(dead[0])[0]//2;continue
                    if low and h and (k!=0 or n==1):
                        p=max(h,key=lambda p:p[4] if len(low)>1 else -p[4]);mp[k]-=p[3]
                        for i in (range(n) if p[4]==4 else [low[0]]):
                            if hp[i]>0: hp[i]=min(st(i)[0],hp[i]+p[5]*s[5]//10)
                        continue
                    if low and (it[0]+it[1]) and (k==0 or n==1):
                        q=1 if it[1] else 0;it[q]-=1;i=low[0];hp[i]=min(st(i)[0],hp[i]+IT[q][2]);continue
                    if mp[k]<st(k)[1]*.2 and it[2] and boss and k: it[2]-=1;mp[k]=min(st(k)[1],mp[k]+40);continue
                    at=[p for p in know if p[4]<3 and (p[4]==1)==(len(al)==1)]
                    if at and k!=2 and (boss or (k==1 and mp[k]>st(k)[1]*.35)):
                        p=max(at,key=lambda p:p[5]*(1.5 if p[6]==al[0][8] else 1));mp[k]-=p[3]
                        for f in (al if p[4]==2 else al[:1]):
                            d=p[5]*s[5]/10*(1.5 if p[6] and p[6]==f[8] else 1)-f[4]/4
                            f[2]-=max(1,int(d*R.uniform(.8,1.2)))
                    else:
                        d=(s[2]-al[0][4]/2)*(2 if R.random()<1/16 else 1);al[0][2]-=max(1,int(d*R.uniform(.8,1.2)))
                else:
                    f=fs[k]
                    if f[2]<=0: continue
                    if f[9]==2 and f[2]<hm[k]/2 and R.random()<.25: f[2]+=hm[k]//5;continue
                    if f[9]==1 and R.random()<.33:
                        for i in range(n):
                            if hp[i]>0: hp[i]=max(0,hp[i]-max(1,int((f[3]*.6-st(i)[3]/4)*R.uniform(.8,1.2))))
                    else:
                        for _ in range(2 if f[9]==3 else 1):
                            t=[i for i in range(n) if hp[i]>0]
                            if not t: break
                            i=R.choice(t);hp[i]=max(0,hp[i]-max(1,int((f[3]-st(i)[3]/2)*R.uniform(.8,1.2)*(.7 if f[9]==3 else 1))))
                if not any(hp[:n]): return 0,rounds
            if not any(f[2]>0 for f in fs):
                x=sum(f[6] for f in fs);G+=sum(f[7] for f in fs)
                for i in range(n):
                    if hp[i]>0:
                        ex[i]+=x
                        while ex[i]>=need(lv[i]):
                            o=st(i);lv[i]+=1;q=st(i);hp[i]+=q[0]-o[0];mp[i]+=q[1]-o[1]
                return 1,rounds
    for si,(n,ar,n1,da,n2,b,t) in enumerate(ST):
        if si==1: lv[1]=max(1,lv[0]-1);ex[1]=need(lv[1]-1) if lv[1]>1 else 0;w[1]=a[1]=1
        if si==2: lv[2]=max(1,lv[0]-1);ex[2]=need(lv[2]-1);w[2]=a[2]=2
        tries=0;fails=[0,0,0]
        while True:
            tries+=1
            if tries>12: return log+[(si+1,'STUCK',lv[:n])]
            rest(n);shop(n,t);ok=1;rs=[]
            for phase,(area,cnt) in enumerate(((ar,n1),(da,n2))):
                for _ in range(cnt):
                    q=min(n,R.randint(1,3));ok,r=fight([foe(R.choice(AREAE[area-1])) for _ in range(q)],n);rs.append(r)
                    # patch up between fights
                    for i in range(n):
                        while 0<hp[i]<st(i)[0]*.6:
                            c=2 if n>2 and hp[2]>0 and mp[2]>=3 else 0 if lv[0]>=4 and mp[0]>=3 and hp[0]>0 else None
                            if c is not None: mp[c]-=3;hp[i]=min(st(i)[0],hp[i]+(26 if c else 20)*st(c)[5]//10)
                            elif it[1 if it[1] else 0]: k=1 if it[1] else 0;it[k]-=1;hp[i]=min(st(i)[0],hp[i]+IT[k][2])
                            else: break
                    if not ok: break
                if not ok: fails[phase]+=1;break
            blv=lv[:n]
            if ok:
                if t>1 and it[2]:
                    for i in range(1,n):
                        while it[2]>1 and mp[i]<st(i)[1]*.6: it[2]-=1;mp[i]=min(st(i)[1],mp[i]+40)
                bs=B[5:7] if si==5 else B[si:si+1];br=0
                for bb in bs:
                    ok,r=fight([bb],n,True);br+=r
                    if not ok: break
                if ok: log.append((si+1,tries,fails,blv,br,sum(rs)/len(rs),G,hp[:n]));break
                fails[2]+=1
            G//=2
    return log
if __name__=='__main__':
    for s in range(4): print(*run(s),sep='\n');print()
    import collections
    c=collections.defaultdict(list)
    for s in range(300):
        for l in run(s): c[l[0]].append(l)
    for k in sorted(c):
        ok=[l for l in c[k] if l[1]!='STUCK']
        print(k,'stuck',len(c[k])-len(ok),'tries %.2f'%(sum(l[1] for l in ok)/len(ok)),'fails(area,dungeon,boss)',[round(sum(l[2][j] for l in ok)/len(ok),2) for j in range(3)],'lv %.1f'%(sum(l[3][0] for l in ok)/len(ok)),'boss rounds %.1f'%(sum(l[4] for l in ok)/len(ok)),'avg rounds %.1f'%(sum(l[5] for l in ok)/len(ok)),'gold %d'%(sum(l[6] for l in ok)/len(ok)))
