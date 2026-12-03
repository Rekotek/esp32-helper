import sys,glob,os,re,json
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from codeblocks import blocks
REPO=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','docs','snippets')
def norm(s): return re.sub(r'\s+',' ',s).strip()
snip={}
for f in glob.glob(REPO+'/*/*.ino'):
    snip[os.path.basename(f)[:-4]]=[norm(l) for l in open(f).read().split('\n')]
allset={}
for n,ls in snip.items():
    for l in ls: allset.setdefault(l,set()).add(n)
def codey(l): return len(l)>=8 and re.search(r'[;{}]|^#|^//',l)
def analyze(pdf):
    bl=blocks(pdf); lines=[norm(l) for b in bl for l in b]
    text=open(pdf[:-4]+'.txt').read() if os.path.exists(pdf[:-4]+'.txt') else ''
    miss=[];i=0;found=set()
    while i<len(lines):
        l=lines[i]
        if l in allset: found.add(l); i+=1; continue
        ok=False
        for k in (1,2):
            if i+k<len(lines):
                for sep in (' ',''):
                    j=norm(sep.join(lines[i:i+k+1]))
                    if j in allset: found.add(j); i+=k+1; ok=True; break
            if ok: break
        if ok: continue
        if codey(l): miss.append(l)
        i+=1
    # coverage of snippets mentioned in the doc
    mentioned=sorted({m for m in re.findall(r'\b((?:lesson\d\d|game)_[a-z0-9_]+)\b',' '.join(lines)+' '+text)} & set(snip))
    cov={}
    for n in mentioned:
        cl=[l for l in snip[n] if codey(l)]
        if cl: cov[n]=round(100*sum(l in found for l in cl)/len(cl))
    return miss,cov
if __name__=='__main__':
    for p in sorted(glob.glob(os.path.join(sys.argv[1] if len(sys.argv)>1 else 'pdf','*.pdf'))):
        os.system(f'pdftotext -layout "{p}" "{p[:-4]}.txt" 2>/dev/null')
        name=open(p[:-4]+'.name').read() if os.path.exists(p[:-4]+'.name') else p
        miss,cov=analyze(p)
        print('====',name); print('  coverage:',cov)
        for m in miss: print('  ?',m[:150])
