# Extracts code blocks (lines set entirely in the mono font) from a docs PDF
import pdfplumber,sys,json
def blocks(path):
    out=[];cur=[];lastbottom=None;lastpage=None
    with pdfplumber.open(path) as pdf:
        for pi,page in enumerate(pdf.pages):
            lines={}
            for ch in page.chars:
                key=round(page.height-ch['matrix'][5])
                lines.setdefault(key,[]).append(ch)
            for top in sorted(lines):
                chs=sorted(lines[top],key=lambda c:c['x0'])
                txt=''.join(c['text'] for c in chs)
                if not txt.strip(): continue
                mono=sum('Mono' in c['fontname'] for c in chs)/len(chs)
                other=all('Mono' in c['fontname'] or 'DejaVu' in c['fontname'] for c in chs)
                if mono>0.5 and other:
                    x0=chs[0]['x0']
                    # rebuild indentation from x position, char width ~ size*0.6
                    w=chs[0]['width'] or 5
                    gap = lastbottom is not None and lastpage==pi and abs(top-lastbottom)>30
                    if cur and gap: out.append(cur);cur=[]
                    # reconstruct spaces inside line from x gaps
                    s='';px=None
                    for c in chs:
                        if px is not None and c['x0']-px>w*0.5: s+=' '*max(1,round((c['x0']-px)/w))
                        s+=c['text'];px=c['x1']
                    cur.append((x0,s));lastbottom=top;lastpage=pi
                else:
                    if cur: out.append(cur);cur=[]
                    lastbottom=None
    if cur: out.append(cur)
    res=[]
    for b in out:
        mn=min(x for x,_ in b); w=5.4
        res.append([' '*round((x-mn)/w)+s for x,s in b])
    return res
if __name__=='__main__':
    for b in blocks(sys.argv[1]): print('-----');print('\n'.join(b))
