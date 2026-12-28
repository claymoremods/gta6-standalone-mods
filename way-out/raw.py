"""raw.py <rva>[+len] ... : disassemble from a place that has no .pdata entry (small leaf functions), until ret/jmp/int3 or len bytes (hex)"""
import sys; sys.path.insert(0,'C:/Users/clare/Desktop/Game Dev/larp-tinkering/map-collision/tool')
import d as D
for a in sys.argv[1:]:
    x,_,n=a.partition('+'); r=int(x,16); L=D.G.dis(r,r+int(n or '180',16))[2]; print('==',x)
    for l in L:
        print(l+D.note(l))
        if not n and (l.split(': ')[1].startswith(('ret','int 3')) or l.split(': ')[1].startswith('jmp 4')): break
