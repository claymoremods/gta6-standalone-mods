"""who.py <8 hex module>: scripts that import a module, with their own number and sweat calls"""
import sys,glob,os,collections
D='F:/dev/map-collision-scratch/dec/'
sw=collections.defaultdict(list)
for l in open('F:/dev/stuck-looks-scratch/calls.tsv',encoding='utf8'):
    if l.startswith('SET_PED_SWEAT\t'): p=l.rstrip().split('\t'); sw[p[1]].append(p[4][19:])
for f in sorted(glob.glob(D+'*.c')):
    h=open(f,encoding='utf8',errors='replace').read(900); n=os.path.basename(f)[:-2]
    if 'module_0x'+sys.argv[1] in h: print(n,h.split('\n')[0][3:],len(sw[n]),'sweat calls',sum('-1.0f' in x for x in sw[n]),'release')
