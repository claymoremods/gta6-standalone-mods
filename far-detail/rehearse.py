"""rehearse.py: pop-in.py on copies (F:\\dev\\pop-in-scratch\\r*, made here), never on the game. Each scene has its own copy; all run at the same time."""
import os,shutil,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
H=os.path.dirname(os.path.abspath(__file__)); I=r'D:\Games\vodka'; R=tempfile.mkdtemp(prefix='r-',dir=r'F:\dev\pop-in-scratch')
INI=os.path.join('data','7952987A','settings.ini'); PS='launch.ps1'; A=os.path.join('mods','FarDetail.asi'); K=['texture_streaming_quality','tree_quality','grass_lod','vehicle_lod_bias','vehicle_hd_count']
def rd(p): return open(p,'rb').read()
def files(d): return {os.path.relpath(os.path.join(r,f),d):rd(os.path.join(r,f)) for r,_,F in os.walk(d) for f in F if 'backups' not in os.path.relpath(r,d)}
class C:
    def __init__(s,n):
        s.d=os.path.join(R,n); os.makedirs(os.path.join(s.d,'data','7952987A')); os.makedirs(os.path.join(s.d,'backups')); os.makedirs(os.path.join(s.d,'mods')); open(os.path.join(s.d,'mods','CalmHaze.asi'),'wb').write(b'x')
        shutil.copy2(os.path.join(I,PS),s.d); shutil.copy2(os.path.join(I,INI),os.path.join(s.d,INI)); shutil.copytree(os.path.join(I,'data','7952987A','saves'),os.path.join(s.d,'data','7952987A','saves')); s.was=files(s.d)
    def run(s,*a): r=subprocess.run([sys.executable,os.path.join(H,'pop-in.py'),*a],env={**os.environ,'VODKA_HOME':s.d},capture_output=True,text=True); s.o=r.stdout+r.stderr; return r.returncode
    def sub(s,f,a,b): p=os.path.join(s.d,f); t=rd(p); assert t.count(a)==1,(f,a); open(p,'wb').write(t.replace(a,b))
    def diff(s): n=files(s.d); return sorted(k for k in set(n)|set(s.was) if n.get(k)!=s.was.get(k))
def inout():
    c=C('inout'); a=c.run('--install')==0; two=c.diff()==sorted([INI,PS,A,A[:-3]+'ini']); i=files(c.d); again=c.run('--install')==0 and files(c.d)==i
    b=os.path.join(c.d,'backups','before-pop-in-20261223'); sv=files(os.path.join(b,'saves'))==files(os.path.join(c.d,'data','7952987A','saves')) and len(files(os.path.join(b,'saves')))>0
    lines=sum(x!=y for x,y in zip(c.was[INI].split(b'\n'),i[INI].split(b'\n')))==5 and len(c.was[INI].split(b'\n'))==len(i[INI].split(b'\n'))
    u=c.run('--undo')==0 and files(c.d)==c.was
    return {'in: two files changed, two new, nothing else':a and two,'five lines in settings.ini':lines,'saves are in the backup':sv,'a second install changes nothing':again,'out again byte for byte':u,'in again after undo':c.run('--install')==0 and files(c.d)==i}
def look(): c=C('look'); r=c.run()==0; return {'only looking changes nothing':r and not c.diff()}
def one():
    c=C('one'); c.run('--install'); r=c.run('--undo','tree_quality')==0; t=rd(os.path.join(c.d,INI))
    return {'one part out, the rest stays':r and b'\ntree_quality = default' in t and b'\ngrass_lod = 1' in t}
def hers():
    c=C('hers'); c.sub(INI,b'\ngrass_lod = default',b'\ngrass_lod = 2'); c.run('--install'); t=rd(os.path.join(c.d,INI)); a=b'\ngrass_lod = 2' in t and b'\ntree_quality = medium' in t
    c.run('--undo'); t=rd(os.path.join(c.d,INI)); return {'a value of her own is left alone, in and out':a and b'\ngrass_lod = 2' in t and b'\ntree_quality = default' in t}
def later():
    c=C('later'); c.run('--install'); c.sub(INI,b'\nheat_haze = default',b'\nheat_haze = off'); open(os.path.join(c.d,PS),'ab').write(b"\n# newer line\n"); c.run('--undo')
    return {'undo keeps changes made after us':b'\nheat_haze = off' in rd(os.path.join(c.d,INI)) and b'# newer line' in rd(os.path.join(c.d,PS)) and b'stream-budget' not in rd(os.path.join(c.d,PS))}
def other():
    c=C('other'); p=os.path.join(c.d,A); open(p,'wb').write(b'another'); c.run('--install'); a=rd(p)==b'another'; c.run('--undo'); return {'another FarDetail.asi is left alone':a and rd(p)==b'another'}
def number():
    c=C('number'); c.run('--install'); p=os.path.join(c.d,A[:-3]+'ini'); open(p,'wb').write(b'strength = 80'); c.run('--undo','far_detail'); k=os.path.join(c.d,'backups','before-pop-in-20261223','FarDetail.ini.hers')
    return {'only the add-on out, her number kept':not os.path.exists(os.path.join(c.d,A)) and rd(k)==b'strength = 80' and b'\ntree_quality = medium' in rd(os.path.join(c.d,INI))}
def nosaves(): c=C('nosaves'); shutil.move(os.path.join(c.d,'data','7952987A','saves'),os.path.join(c.d,'x')); w=files(c.d); return {'refuses without her saves':c.run('--install')==1 and files(c.d)==w}
def noini(): c=C('noini'); os.remove(os.path.join(c.d,INI)); w=files(c.d); return {'refuses without settings.ini':c.run('--install')==1 and files(c.d)==w}
def word(): c=C('word'); return {'refuses an unknown word':c.run('--install','cars')==1 and not c.diff()}
with ThreadPoolExecutor(8) as p: res=[x for d in p.map(lambda f:f(),(inout,look,one,hers,later,other,number,nosaves,noini,word)) for x in d.items()]
for k,v in res: print('ok  ' if v else 'BAD ',k)
shutil.rmtree(R); print('REHEARSAL GOOD' if all(v for _,v in res) else 'REHEARSAL BAD')
