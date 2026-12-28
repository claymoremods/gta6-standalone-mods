"""package.py: Way Out 0.3 -> ready\\way-out-0.3-20261224: two new files"""
import os,re,json,shutil,hashlib
L='C:/Users/clare/Desktop/Game Dev/larp-tinkering'; H=f'{L}/warps/addon'; O=f'{L}/ready/way-out-0.3-20261224'; rd=lambda p:open(p,'rb').read()
G={'WayOut.asi':f'{H}/out/WayOut.asi','WayOut.ini':f'{H}/WayOut.ini'}
shutil.rmtree(O,ignore_errors=True)
for f,src in G.items(): assert not re.search(rb'(?<!de)clare(?!d)|poirier|c\0l\0a\0r\0e',rd(src),re.I),f; os.makedirs(os.path.dirname(f'{O}/mods/{f}'),exist_ok=True); shutil.copyfile(src,f'{O}/mods/{f}')
json.dump({f:hashlib.sha1(rd(src)).hexdigest() for f,src in G.items()},open(f'{O}/files.json','w'),indent=1); print(len(G),'files,',sum(os.path.getsize(x) for x in G.values()),'bytes; the add-on',os.path.getsize(G['WayOut.asi']))
