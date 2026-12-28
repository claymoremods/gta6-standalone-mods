"""package.py: Let Go 0.2 -> ready\\let-go-0.2-20261224: two new files"""
import os,re,json,shutil,hashlib
L='C:/Users/clare/Desktop/Game Dev/larp-tinkering'; H=f'{L}/stuck-looks/addon'; O=f'{L}/ready/let-go-0.2-20261224'; rd=lambda p:open(p,'rb').read()
G={'LetGo.asi':f'{H}/out/LetGo.asi','LetGo.ini':f'{H}/LetGo.ini'}
shutil.rmtree(O,ignore_errors=True)
for f,src in G.items(): assert not re.search(rb'(?<!de)clare(?!d)|poirier|c\0l\0a\0r\0e',rd(src),re.I),f; os.makedirs(os.path.dirname(f'{O}/mods/{f}'),exist_ok=True); shutil.copyfile(src,f'{O}/mods/{f}')
json.dump({f:hashlib.sha1(rd(src)).hexdigest() for f,src in G.items()},open(f'{O}/files.json','w'),indent=1); print(len(G),'files,',sum(os.path.getsize(x) for x in G.values()),'bytes; the add-on',os.path.getsize(G['LetGo.asi']))
