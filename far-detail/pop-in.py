"""pop-in.py [--install | --undo] [part ...]: fewer pop-ins, by giving Clare's game Rockstar's own Series X detail settings. Without a word: only look. Installing needs Clare's own yes.
Up to five lines in Vodka's settings.ini, one in launch.ps1, and one new add-on (FarDetail.asi with FarDetail.ini). No game file, no exe, no shader cache, no other mod.
Parts: far_detail texture_streaming_quality tree_quality grass_lod vehicle_lod_bias vehicle_hd_count budget (none named: all). Game and launcher closed. For a rehearsal: VODKA_HOME."""
import os,re,sys,shutil,subprocess,filecmp,hashlib
D=os.environ.get('VODKA_HOME',r'D:\Games\vodka'); INI=os.path.join(D,'data','7952987A','settings.ini'); PS=os.path.join(D,'launch.ps1'); SV=os.path.join(D,'data','7952987A','saves')
SET={'texture_streaming_quality':'medium','tree_quality':'medium','grass_lod':'1','vehicle_lod_bias':'0.5','vehicle_hd_count':'2'}
OLD=b"'--console', 'series-s', '--',"; NEW=b"'--console', 'series-s', '--stream-budget', '3977', '--',"
B=os.path.join(D,'backups','before-pop-in-20261223')
N=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','ready','pop-in-0.1-20261223'); M=os.path.join(D,'mods'); ASI,CFG=(os.path.join(M,f) for f in('FarDetail.asi','FarDetail.ini'))
def die(t): print(t+' Nothing changed.'); sys.exit(1)
def closed():
    t=subprocess.run(['tasklist'],capture_output=True,text=True).stdout
    if any(re.match(r'(?i)(vodka|larp|launcher|game_scar)[^ ]*\.exe',l) and not re.match(r'(?i)larp-menu-preview\.exe',l) for l in t.splitlines()): die('The game or its launcher is open.')
def rd(p):
    with open(p,'rb') as f: return f.read()
def pack(f): return rd(os.path.join(N,f))
def line(k): return re.compile(rb'(?m)^'+k.encode()+rb' = ([^\r\n]*)')
def value(b,k):
    m=line(k).findall(b); return m[0].decode() if len(m)==1 else None
def state(ini,ps):
    s={k:('in' if value(ini,k)==v else 'default' if value(ini,k)=='default' else 'other: '+str(value(ini,k))) for k,v in SET.items()}
    s['budget']='in' if ps.count(NEW)==1 else 'default' if ps.count(OLD)==1 else 'other'
    s['far_detail']='default' if not os.path.exists(ASI) else 'in' if rd(ASI)==pack('FarDetail.asi') else 'other'
    return s
def write(p,b):
    with open(p+'.new','wb') as f: f.write(b); f.flush(); os.fsync(f.fileno())
    if rd(p+'.new')!=b: die('Could not write '+p)
    os.replace(p+'.new',p)
def main(a):
    for p in (INI,PS):
        if not os.path.isfile(p): die(p+' is not there.')
    if not os.path.isdir(M): die('No mods folder.')
    for l in pack('sum.txt').decode().split('\n'):
        if l and hashlib.sha256(pack(l.split('*')[-1].strip())).hexdigest()!=l.split()[0]: die('The package is not whole.')
    ini,ps=rd(INI),rd(PS); s=state(ini,ps)
    for k,v in s.items(): print(f'  {k:28}{v}'+('' if k in('budget','far_detail') or v=='in' else f'   (ours: {SET[k]})'))
    if not a: return
    do,parts=a[0],a[1:] or list(s)
    if do not in('--install','--undo') or any(p not in s for p in parts): die('Say --install or --undo, and parts by the names above.')
    closed(); want='default' if do=='--install' else 'in'; go=[p for p in parts if s[p]==want]
    for p in parts:
        if s[p].startswith('other'): print(f'left alone, not ours and not the default: {p}')
    if not go: print('nothing to do'); return
    if do=='--install' and not os.path.isdir(B):
        if not os.path.isdir(SV): die('Her saves are not where I know them.')
        T=B+'.part'; 
        if os.path.exists(T): die(T+' is left from a broken try; look at it first.')
        shutil.copytree(SV,os.path.join(T,'saves')); shutil.copy2(INI,T); shutil.copy2(PS,T)
        for r,_,F in os.walk(SV):
            for f in F:
                q=os.path.join(r,f)
                if not filecmp.cmp(q,os.path.join(T,'saves',os.path.relpath(q,SV)),False): die('A save did not copy whole.')
        os.rename(T,B)
    i2,p2=ini,ps
    for k in go:
        if k=='far_detail': continue
        if k=='budget': p2=p2.replace(*((OLD,NEW) if do=='--install' else (NEW,OLD)))
        else: i2=line(k).sub((k+' = '+(SET[k] if do=='--install' else 'default')).encode(),i2)
    closed()
    if i2!=ini: write(INI,i2)
    if p2!=ps: write(PS,p2)
    if 'far_detail' in go:
        if do=='--install':
            if not os.path.exists(CFG): write(CFG,pack('FarDetail.ini'))
            write(ASI,pack('FarDetail.asi'))
        else: os.remove(ASI); os.path.exists(CFG) and os.replace(CFG,os.path.join(B if os.path.isdir(B) else M,'FarDetail.ini.hers')) # her number is kept
    e=state(rd(INI),rd(PS)); ok=all(e[k]==('in' if do=='--install' else 'default') for k in go)
    print(('installed: ' if do=='--install' else 'out again: ')+', '.join(go)+(f'\nsaves and both files copied to {B}' if do=='--install' else '') if ok else 'SOMETHING IS NOT RIGHT, tell Claude')
    sys.exit(0 if ok else 1)
main(sys.argv[1:])
