import sys,struct
sys.path.insert(0,r'C:\Users\clare\Desktop\Game Dev\larp-tinkering\newcar\tool'); import pe
f=lambda r:struct.unpack('<f',struct.pack('<I',pe.d(r)))[0]
v=lambda r,n:[f(r+4*i) for i in range(n)]
A,B,H,one=f(0x5fc6f8c),f(0x5fc6f98),f(0x5fc6edc),f(0x5fc6ed8)
print('F8C',A,'F98',B,'EDC',H,'6F90',f(0x5fc6f90),'AE90',f(0x615ae90)); print('AC0',v(0x6179ac0,4),'AD0',v(0x6179ad0,4),'AE0',v(0x6179ae0,2),'7510',v(0x6177510,2))
def tab(S):
    T={0x80:one,0x88:one,0x8c:one,**{0xb4+4*i:one for i in range(4)},0xc4:one,0xe0:one,0xfc:one,0xec:.5}
    T[0xdc]=A if S else B
    T[0xc8]=f(0x615ae90) if S else H
    x=v(0x6179ac0,4) if S else [A]*4          # vblendvps a,a,mem,mask: mask set -> mem
    x=[x[0],x[1],x[1],x[1]]                   # shufps 54h = 0,1,1,1
    for i in range(4): T[0xcc+4*i]=x[i]
    y=v(0x6179ad0,4) if S else v(0x6177510,2)+[0,0]
    T[0xf8]=y[0]; T[0xe4],T[0xe8]=y[0],y[1]
    z=[f(0x5fc6f90)]*2 if S else v(0x6179ae0,2)
    T[0xf0],T[0xf4]=z
    T[0x90]=H if S else A
    for i in range(8): T[0x94+4*i]=one        # written last, over b4? 0x94..0xb3
    return T
X,S=tab(False),tab(True)
for k in sorted(X): print(f'+{k:02x} X {X[k]:.4g}  S {S[k]:.4g}  '+('' if abs(X[k]-S[k])<1e-6 else f'S/X {S[k]/X[k]:.2f}  <<<'))
with open('F:/dev/pop-in-scratch/table.txt','w') as o: o.write('\n'.join(f'{k:x} {X[k]!r} {S[k]!r}' for k in sorted(X)))
