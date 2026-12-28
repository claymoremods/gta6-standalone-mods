"""names.py <native add> <native remove> : for each script the names asked for and the names given back (name = the constant put into the t_n that is handed over)"""
import re,sys,collections
D='F:/dev/map-collision-scratch/dec/'; add,rem=sys.argv[1:3]; hits=collections.defaultdict(list)
for l in open('F:/dev/warps-scratch/calls.tsv',encoding='utf8'):
    p=l.rstrip('\n').split('\t')
    if p[0] in (add,rem): hits[p[1]].append((p[0]==add,int(p[2]),p[3],p[4]))
tot=collections.Counter()
for f in sorted(hits):
    L=open(D+f+'.c',encoding='utf8').read().split('\n'); A=collections.defaultdict(list); R=collections.defaultdict(list)
    for isadd,ln,fn,tx in hits[f]:
        a=re.search(r'(?:'+add+'|'+rem+r')\(([^,()]*)',tx); v=a[1].strip() if a else ''; nm=None
        if re.match(r'0x[0-9A-F]+$',v): nm=v
        elif v:
            for k in range(ln-2,max(0,ln-40),-1):
                s=L[k]; m=re.search(r'\b'+re.escape(v)+r'(?:\.f_0)? = (0x[0-9A-F]+);',s)
                if m: nm=m[1]; break
                m=re.search(r'(local_\d+|s_\d+) = &'+re.escape(v)+';',s)
                if m:
                    for q in range(k+1,min(ln,k+6)):
                        n=re.search(re.escape(m[1])+r'->f_0 = (\w+);',L[q])
                        if n:
                            nm=n[1]
                            for w in range(q-1,max(0,q-12),-1):
                                z=re.search(r'\b'+re.escape(n[1])+r' = (0x[0-9A-F]+);',L[w])
                                if z: nm=z[1]; break
                            break
                    break
                m=re.search(r'\(&'+re.escape(v)+r', (0x[0-9A-F]+)\)',s)
                if m: nm=m[1]; break
                if s.startswith('    void') or s.startswith('    // '): break
        (A if isadd else R)[nm or '?'+v].append(f'{fn}:{ln}')
    bad=[n for n in A if n not in R and n[0]!='?']; unk=[n for n in list(A)+list(R) if n[0]=='?']
    tot['scripts']+=1; tot['never released']+=len(bad); tot['unknown']+=len(unk)
    if bad or unk or '-v' in sys.argv: print(f,'| ONLY ASKED',{n:A[n][:4] for n in bad},'| unknown',{n:(A.get(n,[])+R.get(n,[]))[:3] for n in unk},'| only released',[n for n in R if n not in A and n[0]!='?'][:6])
print(dict(tot))
