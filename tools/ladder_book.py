#!/usr/bin/env python3
"""Test openings like the ladder's: random legal 4-move lines, kept when Stockfish calls them roughly level (EPD, one per line).

    python3 ladder_book.py ./stockfish ladder.epd 4000 [MAX_CP]
"""
import random,re,subprocess,sys
from concurrent.futures import ProcessPoolExecutor
SF,OUT,N=sys.argv[1],sys.argv[2],int(sys.argv[3]);CP=int(sys.argv[4]) if len(sys.argv)>4 else 60;W=20
def work(seed):
    r=random.Random(seed);p=subprocess.Popen([SF],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1);out=[]
    def ask(cmd,end):
        p.stdin.write(cmd+"\n");p.stdin.flush();L=[]
        while True:
            l=p.stdout.readline().strip();L.append(l)
            if l.startswith(end):return L
    ask("setoption name Hash value 8\nisready","readyok")
    while len(out)<N/W:
        mv=[]
        for _ in range(8):
            ms=[l.split(":")[0] for l in ask("position startpos moves "+" ".join(mv)+"\ngo perft 1","Nodes searched") if re.match(r"[a-h][1-8][a-h][1-8]\w?:",l)]
            if not ms:break
            mv.append(r.choice(ms))
        if len(mv)<8:continue
        L=ask("position startpos moves "+" ".join(mv)+"\ngo depth 11","bestmove");s=[l for l in L if " score " in l][-1:]
        if not s or " mate " in s[0]:continue
        if abs(int(re.search(r"score cp (-?\d+)",s[0])[1]))>CP:continue
        out.append([l for l in ask("d","Checkers") if l.startswith("Fen:")][0][5:])
    return out
if __name__=="__main__":
    with ProcessPoolExecutor(W) as ex:L=sorted({x for o in ex.map(work,range(W)) for x in o})
    random.Random(7).shuffle(L);open(OUT,"w").write("\n".join(L)+"\n");print(len(L),"lines");print("\n".join(L[:4]))
