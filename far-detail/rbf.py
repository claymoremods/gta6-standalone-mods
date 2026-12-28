import struct,sys
b=open(sys.argv[1],'rb').read(); p=4+4 if b[4:6]==b'\xfb\xff' else 4
D=[];S=[];out=[];rows=[]
def u16():
    global p; v=struct.unpack_from('<H',b,p)[0]; p+=2; return v
def add(nm,v): out.append('  '*len(S)+f'{nm} = {v}'); rows.append(('/'.join(x for x in S if x not in('presets','Item'))+'/'+nm,v))
while p<len(b):
    i,ty=b[p],b[p+1]; p+=2
    if i==0xFF and ty==0xFF:
        if S: S.pop()
        if not S: break
        continue
    if i==0xFD and ty==0xFF:
        n=struct.unpack_from('<I',b,p)[0];p+=4; add('=',b[p:p+n].rstrip(b'\0').decode('latin1'));p+=n; continue
    if i==len(D):
        n=u16(); D.append(b[p:p+n].decode('latin1'));p+=n
    if i>=len(D): out.append(f'?? idx {i} type {ty:x} at {p-2:x}'); break
    nm=D[i]
    if ty==0: p+=6; out.append('  '*len(S)+nm); S.append(nm)
    elif ty==0x10: add(nm,struct.unpack_from('<q',b,p)[0]);p+=8
    elif ty==0x20: add(nm,True)
    elif ty==0x30: add(nm,False)
    elif ty==0x40: add(nm,'%g'%struct.unpack_from('<d',b,p)[0]);p+=8
    elif ty==0x50: add(nm,struct.unpack_from('<3f',b,p));p+=12
    elif ty==0x60: n=u16(); add(nm,b[p:p+n].decode('latin1'));p+=n
    else: out.append(f'?? type {ty:x} idx {i} at {p:x}'); break
print('\n'.join(out))
