"""field.py <hex offset> [more offsets all needed in the same function]: functions with a memory access [reg+offset]"""
import sys,os
sys.path.insert(0,'C:/Users/clare/Desktop/Game Dev/larp-tinkering/map-collision/tool')
import xref as X, numpy as np, collections
def f(o):
    p=o.to_bytes(4,'little'); T=X.T
    m=np.flatnonzero((T[:-3]==p[0])&(T[1:-2]==p[1])&(T[2:-1]==p[2])&(T[3:]==p[3]))
    m=m[(T[m-1]&0xC0)==0x80]; r=collections.defaultdict(list)
    for i in m: r[X.fn(int(i)+X.tv)].append(hex(int(i)+X.tv))
    return r
R=[f(int(a,16)) for a in sys.argv[1:]]
K=set(R[0]).intersection(*R[1:]) if len(R)>1 else set(R[0])
print(len(K)); [print(f'{a:X}..{b:X} size {b-a}',[r[(a,b)][:4] for r in R]) for a,b in sorted(K)[:60]]
