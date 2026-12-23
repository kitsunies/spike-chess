#!/usr/bin/env python3
"""Opening positions like the ladder's: random legal 4-move lines, kept when roughly level, played on by Stockfish and labelled
by its searches. One process per CPU; each writes headerless SPKD-72 records (score from White's side, result unknown).

    python3 gen_openings.py ./stockfish OUTDIR SECONDS SEED [NODES]
    (head -c 16 /dev/zero; cat OUTDIR/*.bin) > gen.spkd
"""
import os,random,re,struct,subprocess,sys,time
from multiprocessing import Process
SF,OUT,SEC,SEED=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4]);ND=int(sys.argv[5]) if len(sys.argv)>5 else 5000;T0=time.time()
START=[3,1,2,4,5,2,1,3]+[0]*8+[12]*32+[6]*8+[9,7,8,10,11,8,7,9]
def attacked(b,k,by):
    o=by*6;x,y=k%8,k//8;d=-1 if by==0 else 1
    for dx in(-1,1):
        if 0<=x+dx<8 and 0<=y+d<8 and b[(y+d)*8+x+dx]==o:return True
    for dx,dy in((1,2),(2,1),(-1,2),(-2,1),(1,-2),(2,-1),(-1,-2),(-2,-1)):
        if 0<=x+dx<8 and 0<=y+dy<8 and b[(y+dy)*8+x+dx]==o+1:return True
    for dx in(-1,0,1):
        for dy in(-1,0,1):
            if not(dx or dy):continue
            i,j,n=x+dx,y+dy,1
            while 0<=i<8 and 0<=j<8:
                q=b[j*8+i]
                if q<12:
                    t=q-o
                    if 0<=t<6 and(t==4 or t==(3 if dx==0 or dy==0 else 2)or(t==5 and n==1)):return True
                    break
                i+=dx;j+=dy;n+=1
    return False
def push(b,stm,m):
    f,to=(ord(m[0])-97)+8*(int(m[1])-1),(ord(m[2])-97)+8*(int(m[3])-1);p=b[f];cap=b[to]<12 or(p%6==0 and f%8!=to%8)
    b[f]=12
    if p%6==0 and cap and b[to]==12:b[to+(8 if stm else -8)]=12
    if p%6==5 and abs(f%8-to%8)==2:
        a,z=(to+1,to-1)if to>f else(to-2,to+1);b[z]=b[a];b[a]=12
    b[to]=p if len(m)==4 else stm*6+"pnbrq".index(m[4])
def iscap(b,m):
    f,to=(ord(m[0])-97)+8*(int(m[1])-1),(ord(m[2])-97)+8*(int(m[3])-1);return b[to]<12 or(b[f]%6==0 and f%8!=to%8) or len(m)>4
def work(i):
    r=random.Random(SEED*1000+i);e=subprocess.Popen([SF],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1);n=0
    def ask(c,end):
        e.stdin.write(c+"\n");e.stdin.flush();L=[]
        while True:
            l=e.stdout.readline();L.append(l)
            if l.startswith(end):return L
    ask("setoption name Hash value 16\nisready","readyok");legal=lambda mv:[l.split(":")[0] for l in ask("position startpos moves "+" ".join(mv)+"\ngo perft 1","Nodes searched") if re.match(r"[a-h][1-8][a-h][1-8]\w?:",l)]
    with open(f"{OUT}/g{SEED}_{i}.bin","wb") as o:
        while time.time()-T0<SEC:
            b=START[:];mv=[]
            for k in range(8):
                L=legal(mv)
                if not L:break
                m=r.choice(L);push(b,k&1,m);mv.append(m)
            if len(mv)<8:continue
            lim=r.choice((40,60,80,120))
            for k in range(8,8+r.randint(16,34)):
                L=ask("position startpos moves "+" ".join(mv)+f"\ngo nodes {ND}","bestmove");m=L[-1].split()[1];s=[x for x in L if " score " in x and "bound" not in x][-1:]
                if m=="(none)" or not s or " mate " in s[0]:break
                cp=int(re.search(r"score cp (-?\d+)",s[0])[1]);stm=k&1
                if k==8 and abs(cp)>lim or abs(cp)>900:break
                if not iscap(b,m) and not attacked(b,b.index(11 if stm else 5),1-stm):
                    sq=[x for x in range(64) if b[x]<12];w=-cp if stm else cp
                    o.write(bytes(sq+[0]*(32-len(sq)))+bytes([b[x] for x in sq]+[255]*(32-len(sq)))+bytes([len(sq),stm,b.index(5),b.index(11),255,k])+struct.pack("<h",w));n+=1
                if r.random()<.04:m=r.choice(legal(mv))
                push(b,stm,m);mv.append(m)
    print(i,n,flush=True)
if __name__=="__main__":
    os.makedirs(OUT,exist_ok=True);P=[Process(target=work,args=(i,)) for i in range(os.cpu_count())];[p.start() for p in P];[p.join() for p in P]
