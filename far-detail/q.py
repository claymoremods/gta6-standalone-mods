"""q.py ref:<lo>[-hi] call:<rva> dis:<rva>[-end] fl:<lo>-<hi> ... : many lookups in one pass, dumpbin runs in parallel. Index cached in idx.npz"""
import sys,os
T=r'C:\Users\clare\Desktop\Game Dev\larp-tinkering\newcar\tool'
import numpy as np, dis as _s
from concurrent.futures import ThreadPoolExecutor
sys.modules.pop('dis',None); sys.path.insert(0,T)
import natives as N, dis as D, pe, struct
t=[s for s in N.S if s[0]=='.text'][0]; va,ro,rs=t[2],t[4],t[3]
I='F:/dev/pop-in-scratch/idx.npz'
if not os.path.exists(I):
    a=np.frombuffer(N.d,np.uint8,rs,ro)
    w=(a[:-3].astype(np.uint32)|a[1:-2].astype(np.uint32)<<8|a[2:-1].astype(np.uint32)<<16|a[3:].astype(np.uint32)<<24).astype(np.int32).astype(np.int64)
    tg=np.arange(len(w),dtype=np.int64)+va+4+w
    lo=[s for s in N.S if s[0]=='.rdata'][0][2]; ok=(tg>=lo)&(tg<0xabcf000); ok[1:]&=(a[:-4]&0xC7)==5
    g=np.flatnonzero(ok); o=np.argsort(tg[g],kind='stable'); G=g[o]
    op=np.zeros(len(w),bool); op[1:]=(a[:-4]==0xE8)|(a[:-4]==0xE9); ck=op&(tg>=va)&(tg<va+rs)
    c=np.flatnonzero(ck); o2=np.argsort(tg[c],kind='stable'); C=c[o2]
    np.savez(I,gt=tg[G],gi=G+va,ct=tg[C],ci=C+va-1)
z=np.load(I); gt,gi,ct,ci=z['gt'],z['gi'],z['ct'],z['ci']
def fn(r):
    f=D.bounds(int(r)); return f[0] if f[0]<=r<f[1] else None
def one(q):
    k,v=q.split(':'); lo,_,hi=v.partition('-'); lo=int(lo,16); hi=int(hi,16) if hi else None; out=['## '+q]
    if k=='ref':
        i,j=np.searchsorted(gt,[lo,hi or lo+1]); d={}
        for x in range(i,j): d.setdefault(int(gt[x]),set()).add(fn(gi[x]))
        out+=[f'  {g:x}: '+' '.join('%x'%f for f in sorted(x for x in s if x)) for g,s in sorted(d.items())]
    elif k=='call':
        i,j=np.searchsorted(ct,[lo,lo+1]); out.append(f'  {j-i} calls: '+' '.join(f'{int(ci[x]):x}(in {fn(ci[x]) or 0:x})' for x in range(i,min(j,i+25))))
    elif k=='dis':
        s,e,L=D.dis(lo,hi) if hi else D.dis(lo); out+=[l for l in L if not l.endswith(': int 3')]
    elif k=='fl':
        out+=[f'  {r:x} {pe.d(r):x} %.6g'%struct.unpack('<f',struct.pack('<I',pe.d(r)))[0] for r in range(lo,hi,4)]
    return '\n'.join(out)
with ThreadPoolExecutor(8) as p: print('\n'.join(p.map(one,sys.argv[1:])))
