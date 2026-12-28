"""install-way-out.py [--install|--undo|--back]: Way Out 0.3, a way out of a black screen or a place she is stuck in. Without a word: only look.
 Two new files only: WayOut.asi and WayOut.ini (its switches; hers to change). No game file, no table, nobody else's file. Can go in and out by itself at any time.
 0.3 (2026-12-24): a second hold no longer leads back to the place she was stuck in. --install also takes 0.2 over (her .ini stays); --back puts 0.2 back; --undo takes all of it out.
 The saves are copied first. Game and launcher closed. For a rehearsal: VODKA_MODS, VODKA_BACKUPS, VODKA_DATA."""
import sys,os,json,shutil,hashlib,subprocess,time; H=os.path.dirname(os.path.abspath(__file__)); N=os.path.abspath(H+'/../ready/way-out-0.3-20261224'); M=os.environ.get('VODKA_MODS','D:/Games/vodka/mods'); BB=os.environ.get('VODKA_BACKUPS','D:/Games/vodka/backups'); DATA=os.environ.get('VODKA_DATA','D:/Games/vodka/data')
rd=lambda p:open(p,'rb').read(); m=lambda f:os.path.join(M,f); n=lambda f:os.path.join(N,'mods',f); say=print; X=json.load(open(N+'/files.json'))
def stop(t): say(t+' Nothing changed.'); sys.exit(1)
for f in X: assert hashlib.sha1(rd(n(f))).hexdigest()==X[f],f
def state(): has=[f for f in X if os.path.exists(m(f))]; other=[f for f in has if f.endswith('.asi') and rd(m(f))!=rd(n(f))]; return ('out' if not has else 'other' if other else 'in' if len(has)==len(X) else 'part'),has,other
OLD=os.path.abspath(H+'/../ready/way-out-0.2-20261223')+'/mods/WayOut.asi'
def old(): return os.path.exists(m('WayOut.asi')) and os.path.exists(m('WayOut.ini')) and rd(m('WayOut.asi'))==rd(OLD)
def needs(): return [t for f,t in(('ModMenu.asi','the mod menu'),('ViceHook.dll','ViceHook')) if not os.path.exists(m(f))]

s,has,other=state(); say('now: Way Out 0.2 is in, 0.3 is ready' if old() else {'out':'now: no Way Out','in':'now: Way Out 0.3 is in','part':f'now: a part of it, {len(has)} of {len(X)} files','other':'now: other files under these names: '+', '.join(other)}[s])
w=sys.argv[1] if len(sys.argv)>1 else ''
if not w: sys.exit(0)
if any(l.lower().startswith(('maple', 'vodka','larp.exe','larp-l','launcher','game_scarlett')) for l in subprocess.run(['tasklist'],capture_output=True,text=True).stdout.splitlines()): stop('The game or its launcher is open.')
if w=='--install':
    take=old()
    if s!='out' and not take: stop('Not as it was when this was made.')
    if needs(): stop('Missing: '+', '.join(needs())+'.')
    B=f'{BB}/before-way-out-0.3-{time.strftime("%Y%m%d-%H%M%S")}'; k=0
    for d,_,fs in os.walk(DATA):
        if 'saves' in os.path.relpath(d,DATA).replace(os.sep,'/').split('/'):
            for f in fs: t=f'{B}/saves/{os.path.relpath(d,DATA)}'; os.makedirs(t,exist_ok=True); shutil.copy2(f'{d}/{f}',f'{t}/{f}'); assert rd(f'{d}/{f}')==rd(f'{t}/{f}'); k+=1
    if not k: stop('No saves found to copy.')
    say(f'{k} save files copied to {B}')
    for f in [f for f in sorted(X,key=lambda f:f.endswith('.asi')) if not(take and f.endswith('.ini'))]: os.makedirs(os.path.dirname(m(f)),exist_ok=True); shutil.copyfile(n(f),m(f)+'.new'); assert rd(n(f))==rd(m(f)+'.new'); os.replace(m(f)+'.new',m(f))      # the add-on last
    assert state()[0]=='in'; say(f'installed: {len(X)} new files, compared')
elif w=='--back':
    if s!='in': stop('0.3 is not in.')
    shutil.copyfile(OLD,m('WayOut.asi')+'.new'); assert rd(OLD)==rd(m('WayOut.asi')+'.new'); os.replace(m('WayOut.asi')+'.new',m('WayOut.asi')); assert old(); say('back to 0.2')
elif w=='--undo':
    if s not in('in','part'): stop('Not as I put it in.')
    for f in sorted(X,key=lambda f:not f.endswith('.asi')):
        if os.path.exists(m(f)): os.remove(m(f))
    assert state()[0]=='out'; say('taken out')
else: stop('--install or --undo.')
