"""package.py: Steady Hands 0.1 -> ready\\steady-hands-0.1-20261223: two new files"""
import os,re,json,shutil,hashlib
L='C:/Users/clare/Desktop/Game Dev/larp-tinkering'; H=f'{L}/weapon-fixes/addon'; O=f'{L}/ready/steady-hands-0.1-20261223'; rd=lambda p:open(p,'rb').read()
G={'SteadyHands.asi':f'{H}/build/SteadyHands.asi','SteadyHands.ini':f'{H}/SteadyHands.ini'}
shutil.rmtree(O,ignore_errors=True)
for f,src in G.items(): assert not re.search(rb'(?<!de)clare(?!d)|poirier|c\0l\0a\0r\0e',rd(src),re.I),f; os.makedirs(os.path.dirname(f'{O}/mods/{f}'),exist_ok=True); shutil.copyfile(src,f'{O}/mods/{f}')
json.dump({f:hashlib.sha1(rd(src)).hexdigest() for f,src in G.items()},open(f'{O}/files.json','w'),indent=1); print(len(G),'files,',sum(os.path.getsize(x) for x in G.values()),'bytes; the add-on',os.path.getsize(G['SteadyHands.asi']))
