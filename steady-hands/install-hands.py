"""install-hands.py [--install|--undo]: Steady Hands 0.1, weapons that stay hidden, float or get stuck. Without a word: only look.
 Two new files only: SteadyHands.asi and its switch SteadyHands.ini. No game file, no table, nobody else's file. Can go in and out by itself at any time.
 The saves are copied first. Game and launcher closed. For a rehearsal: VODKA_MODS, VODKA_BACKUPS, VODKA_DATA."""
import sys,os,json,shutil,hashlib,subprocess,time; H=os.path.dirname(os.path.abspath(__file__)); N=os.path.abspath(H+'/../../ready/steady-hands-0.1-20261223'); M=os.environ.get('VODKA_MODS','D:/Games/vodka/mods'); BB=os.environ.get('VODKA_BACKUPS','D:/Games/vodka/backups'); DATA=os.environ.get('VODKA_DATA','D:/Games/vodka/data')
rd=lambda p:open(p,'rb').read(); m=lambda f:os.path.join(M,f); n=lambda f:os.path.join(N,'mods',f); say=print; X=json.load(open(N+'/files.json'))
def stop(t): say(t+' Nothing changed.'); sys.exit(1)
for f in X: assert hashlib.sha1(rd(n(f))).hexdigest()==X[f],f
def state(): has=[f for f in X if os.path.exists(m(f))]; other=[f for f in has if f.endswith('.asi') and rd(m(f))!=rd(n(f))]; return ('out' if not has else 'other' if other else 'in' if len(has)==len(X) else 'part'),has,other
def needs(): return [t for f,t in(('ModMenu.asi','the mod menu'),('ViceHook.dll','ViceHook')) if not os.path.exists(m(f))]

s,has,other=state(); say({'out':'now: no Steady Hands','in':'now: Steady Hands 0.1 is in','part':f'now: a part of it, {len(has)} of {len(X)} files','other':'now: other files under these names: '+', '.join(other)}[s])
w=sys.argv[1] if len(sys.argv)>1 else ''
if not w: sys.exit(0)
if any(l.lower().startswith(('maple', 'vodka','larp.exe','larp-l','launcher','game_scarlett')) for l in subprocess.run(['tasklist'],capture_output=True,text=True).stdout.splitlines()): stop('The game or its launcher is open.')
if w=='--install':
    if s!='out': stop('Not as it was when this was made.')
    if needs(): stop('Missing: '+', '.join(needs())+'.')
    B=f'{BB}/before-steady-hands-0.1-{time.strftime("%Y%m%d-%H%M%S")}'; k=0
    for d,_,fs in os.walk(DATA):
        if 'saves' in os.path.relpath(d,DATA).replace(os.sep,'/').split('/'):
            for f in fs: t=f'{B}/saves/{os.path.relpath(d,DATA)}'; os.makedirs(t,exist_ok=True); shutil.copy2(f'{d}/{f}',f'{t}/{f}'); assert rd(f'{d}/{f}')==rd(f'{t}/{f}'); k+=1
    if not k: stop('No saves found to copy.')
    say(f'{k} save files copied to {B}')
    for f in sorted(X,key=lambda f:f.endswith('.asi')): os.makedirs(os.path.dirname(m(f)),exist_ok=True); shutil.copyfile(n(f),m(f)+'.new'); assert rd(n(f))==rd(m(f)+'.new'); os.replace(m(f)+'.new',m(f))      # the add-on last
    assert state()[0]=='in'; say(f'installed: {len(X)} new files, compared')
elif w=='--undo':
    if s not in('in','part'): stop('Not as I put it in.')
    for f in sorted(X,key=lambda f:not f.endswith('.asi')):
        if os.path.exists(m(f)): os.remove(m(f))
    assert state()[0]=='out'; say('taken out')
else: stop('--install or --undo.')
