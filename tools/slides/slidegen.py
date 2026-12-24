import json,datetime,html,os,shutil
FACES={"rubik":{"family":"Rubik","href":"https://fonts.googleapis.com/css2?family=Rubik:wght@400..700&display=swap"},"nunito-sans":{"family":"Nunito Sans","href":"https://fonts.googleapis.com/css2?family=Nunito+Sans:wght@400;700&display=swap"},"jetbrains-mono":{"family":"JetBrains Mono","href":"https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@400;600&display=swap"}}
def head(k,t): return f'<div class="head"><p class="kicker">{k}</p><h2 class="title">{t}</h2></div>'
def code(lines):
    out=[]
    for l in lines:
        e=html.escape(l)
        if '//' in l: i=e.index('//'); e=e[:i]+'<span class="cm">'+e[i:]+'</span>'
        n=len(l)-len(l.lstrip(' ')); e='&nbsp;'*n+e.lstrip(' ')  # Slides drops leading spaces
        out.append(f'<p class="ln">{e if e else "&nbsp;"}</p>')
    return '<div class="code">'+''.join(out)+'</div>'
def cover(num,title_html,sub):
    return ('dark',f'''<div style="flex:1;display:flex;flex-direction:column;justify-content:center;gap:40px">
<p style="font-size:32px;font-weight:700;color:#9DC1E8;margin:0">Урок {num} · ESP32-S3 SuperMini на практике</p>
<h1 style="font-family:'Rubik',Arial,sans-serif;font-size:112px;font-weight:600;line-height:1.05;margin:0;color:#F7F5EF">{title_html}</h1>
<p style="font-size:32px;color:#BFC8D8;margin:0">{sub}</p>
</div>''')
def codeslide(kicker,title,lines,cards,width=900):
    c=''.join(f'<div class="card{" warm" if i else ""}"><h3>{h}</h3><p class="txt">{t}</p></div>' for i,(h,t) in enumerate(cards))
    return f'''<div class="row" style="gap:56px;align-items:flex-start">
<div style="flex:0 0 {width}px;display:flex;flex-direction:column;gap:32px">{head(kicker,title)}{code(lines)}</div>
<div style="flex:1;display:flex;flex-direction:column;gap:24px;padding-top:150px">{c}</div></div>'''
def cards(items):
    return '<div class="row">'+''.join(f'<div class="card{" warm" if w else ""}"><h3>{h}</h3><p class="txt">{t}</p></div>' for h,t,w in items)+'</div>'
def build(root,title,footer,order,sections,S):
    P=root+'/project/'
    os.makedirs(P+'slides',exist_ok=True)
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)),'deck.css'),P+'deck.css')
    deck={"v":5,"createdOnFiles":{"v":1,"at":datetime.datetime.now(datetime.UTC).strftime("%Y-%m-%dT%H:%M:%SZ")},"lists":"css","format":{"v":1,"shared":["project/deck.css"]},"title":title,"order":order,"sections":sections,"cover":order[0],"faces":FACES,"designSystems":[]}
    json.dump(deck,open(P+'deck.json','w'),ensure_ascii=False,indent=1)
    for i,sid in enumerate(order,1):
        cls,body,note=S[sid]
        c='s'+(' '+cls if cls else '')
        pad=' style="padding:128px"' if i==1 else ''
        f='' if i==1 else f'<p class="foot">{footer} · {i}</p>'
        open(P+f'slides/{sid}.html','w').write(f'<section id="{sid}" class="{c}" data-transition="fade"{pad}>\n{body}\n{f}\n<aside>{html.escape(note)}</aside>\n</section>\n')
    return [{"as":"project/deck.json","path":P+"deck.json"},{"as":"project/deck.css","path":P+"deck.css"}]+[{"as":f"project/slides/{s}.html","path":P+f"slides/{s}.html"} for s in order]
