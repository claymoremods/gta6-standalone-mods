"""bytef.py <hex offset>: byte-sized accesses to [reg+offset] (cmp/mov/movzx/test) and their function"""
import sys; sys.path.insert(0,'C:/Users/clare/Desktop/Game Dev/larp-tinkering/map-collision/tool')
import xref as X,numpy as np
T=X.T; p=int(sys.argv[1],16).to_bytes(4,'little')
m=np.flatnonzero((T[:-3]==p[0])&(T[1:-2]==p[1])&(T[2:-1]==p[2])&(T[3:]==p[3]))
for i in m:
    i=int(i)
    if T[i-1]&0xC0!=0x80 or T[i-1]&7==4: continue
    op=T[i-2]
    if op in(0x80,0xC6,0x88,0x8A,0xF6,0x38,0x3A) or (T[i-3]==0x0F and op in(0xB6,)) or (T[i-3]==0x0F and 0x90<=op<=0x9F):
        f=X.fn(i+X.tv); print(hex(i+X.tv),f'{f[0]:X}',bytes(T[i-4:i+6]).hex())
