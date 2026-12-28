"""holds.py : per script, what is put on the PLAYER (frozen, collision off, invisible, blocked, no ragdoll...) and whether the same script ever takes it off again.
Player = PLAYER_PED_ID() handed over directly, or a local/t_ that was set from it within 25 lines before in the same function."""
import re,collections
D='F:/dev/map-collision-scratch/dec/'
W={'FREEZE_ENTITY_POSITION':1,'SET_ENTITY_COLLISION':0,'SET_ENTITY_VISIBLE':0,'SET_ENTITY_COMPLETELY_DISABLE_COLLISION':0,'_0xA60F156AFF14261A':1}
H=collections.defaultdict(list)
for l in open('F:/dev/warps-scratch/calls.tsv',encoding='utf8'):
    p=l.rstrip('\n').split('\t')
    if p[0] in W: H[p[1]].append((p[0],int(p[2]),p[3],p[4]))
R=[]; tot=collections.Counter()
for f in sorted(H):
    L=open(D+f+'.c',encoding='utf8').read().split('\n'); S=collections.defaultdict(lambda:collections.defaultdict(list))
    for n,ln,fn,tx in H[f]:
        s=L[ln-1]; a=s[s.index(n)+len(n)+1:]; d=0; args=[]; cur=''
        for c in a:
            if c==')' and d==0: args.append(cur.strip()); break
            if c in '([': d+=1
            if c in ')]': d-=1
            if c==',' and d==0: args.append(cur.strip()); cur=''; continue
            cur+=c
        e=args[0]; pl='PLAYER_PED_ID()' in e
        if not pl and re.match(r'(local_|t_|s_)\d+$',e):
            for k in range(ln-2,max(0,ln-27),-1):
                m=re.search(r'\b'+e+r' = (.*);',L[k])
                if m: pl='PLAYER_PED_ID()' in m[1]; break
                if L[k].startswith('    // '): break
        if not pl: continue
        v=args[1] if len(args)>1 else '1?'      # the decompiler drops an argument it cannot see: unknown
        if v not in ('0','1'):
            for k in range(ln-2,max(0,ln-15),-1):
                m=re.search(r'\b'+re.escape(v)+r' = (\d)( == 0)?;',L[k]) if v!='1?' else None
                if m: v=str(int((m[1]=='0') if m[2] else m[1])); break
        S[n][v].append(f'{fn}:{ln}'); tot[n,v]+=1
    for n in S:
        on=str(W[n]); off=str(1-W[n])
        if on in S[n] and off not in S[n]: R.append((f,n,{k:v[:5] for k,v in S[n].items()}))
print({f'{a} {b}':c for (a,b),c in tot.items()}); print(len(R),'scripts put it on and show no taking off')
for r in R: print(*r)
