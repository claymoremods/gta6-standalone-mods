t=open('F:/dev/pop-in-scratch/presets.txt').read().split('\n'); P=[];cur=None;last=None
for l in t:
    s=l.strip()
    if s.startswith('key ='): cur={}; P.append((s[6:],cur)); continue
    if cur is None: continue
    if s.startswith('= = '): cur[last]=s[4:]
    elif ' = ' in s: k,v=s.split(' = ',1); cur[k]=v
    else: last=s
print([k for k,_ in P],[len(c) for _,c in P])
ks=[]
for _,c in P:
    for k in c:
        if k not in ks: ks.append(k)
for k in ks:
    v=[c.get(k,'-') for _,c in P]
    print(('  ' if len(set(v))==1 else '* ')+k.ljust(40),' | '.join(x[:9].ljust(9) for x in v))
