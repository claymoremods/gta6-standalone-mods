"""natidx.py build : one pass over all scripts -> F:/dev/stuck-looks-scratch/calls.tsv (native, file, line, function, text)"""
import re,sys,os,glob
from concurrent.futures import ProcessPoolExecutor as P
D='F:/dev/map-collision-scratch/dec/'; O='F:/dev/stuck-looks-scratch/calls.tsv'
C=re.compile(r'\b[A-Z_]{2,}::([A-Za-z_0-9]+)\('); FN=re.compile(r'^    \S.*?\b(func_[0-9A-F]+|[A-Za-z_]\w*)\(.*\)$')
def one(f):
    o=[]; fn='?'; n=os.path.basename(f)[:-2]
    for i,l in enumerate(open(f,encoding='utf8',errors='replace'),1):
        if l[:4]=='    ' and l[4:5] not in ' {}/' :
            m=FN.match(l.rstrip()); 
            if m: fn=m[1]
        if '::' in l:
            for m in C.finditer(l): o.append(f'{m[1]}\t{n}\t{i}\t{fn}\t{l.strip()[:170]}\n')
    return ''.join(o)
if __name__=='__main__':
    os.makedirs('F:/dev/stuck-looks-scratch',exist_ok=True)
    with P(6) as p, open(O,'w',encoding='utf8') as w:
        for t in p.map(one,sorted(glob.glob(D+'*.c')),chunksize=8): w.write(t)
