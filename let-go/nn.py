"""nn.py <regex> : natives by name: id, confidence, args, calls and scripts in the readable scripts"""
import json,sys,re,collections
S='C:/Users/clare/Desktop/Game Dev/larp-tinkering/'
d=json.load(open(S+'menu-look/upstream/hook-src/data/natives-1794606036.json',encoding='utf8'))['natives']
c=collections.Counter();s=collections.defaultdict(set)
for l in open('F:/dev/stuck-looks-scratch/calls.tsv',encoding='utf8'):
    p=l.split('\t',2);c[p[0]]+=1;s[p[0]].add(p[1])
if __name__=='__main__':
    for n,v in d.items():
        if re.search(sys.argv[1],n) or sys.argv[1] in str(v.get('id',v.get('hash',''))): print(n,{k:x for k,x in v.items() if k not in('name',)},'calls',c[n],'scripts',len(s[n]))
