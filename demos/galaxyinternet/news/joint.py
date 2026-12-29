# SPDX-License-Identifier: MIT
from pathlib import Path
import shutil,re
def integrate(site,news):
    for folder,name in [('common/scripted_loc','gi_country.txt'),('common/decisions','gi_open.txt'),('common/on_actions','contact.txt'),('events','gi_news.txt'),('localisation/simp_chinese','gi_open_l_simp_chinese.yml')]:
        dest=site/folder/name
        dest.parent.mkdir(exist_ok=True,parents=True)
        if dest.exists() and dest.read_bytes()!=(news/name).read_bytes():raise ValueError(name)
        shutil.copyfile(news/name,dest)
    p=site/'mis/controls.txt'
    controls=p.read_text('utf8').splitlines()
    if any(x.startswith('gir4_newstext=') for x in controls):raise ValueError('news already installed')
    assert 'name = "gir4_newstext"' in (site/'interface/gir4.gui').read_text('utf8')
    p.write_bytes(('\n'.join(controls)+'\ngir4_newstext=news.contact\n').encode())
    p=site/'events/gir4.txt'
    pages=p.read_text('utf8').split('\ncountry_event = {')
    changed=0
    for i,s in enumerate(pages):
        if 'GIR4 page news view ' not in s:continue
        s,n=re.subn(r'(name = gir4_reload [^\n]*?hidden_effect = \{ )(country_event)',r'\1mis_refresh_text = { channel = "news.contact" } \2',s)
        assert n==1
        pages[i]=s
        changed+=1
    assert changed
    p.write_bytes('\ncountry_event = {'.join(pages).encode())
    p=site/'localisation/simp_chinese/gir4_l_simp_chinese.yml'
    s=p.read_text('utf-8-sig')
    for k,v in [('newstitle','首次接触协议　今日简报'),('newsmeta','§E银河通讯社    外交政策组§!'),('newstext','银河新闻尚未收到本国政策变更通报。')]:
        s,n=re.subn(' gir4_'+k+':0 .*',' gir4_'+k+':0 "'+v+'"',s)
        assert n==1
    p.write_bytes(s.encode('utf-8-sig'))
    print('news variants',changed)
def combine(peer,news):
    src=(news/'source.py').read_text('utf8')
    report=(news/'responder.py').read_text('utf8')
    extra=src[src.index('ROW ='):src.index('if __name__')]+report[report.index('COPY ='):report.index('def run(')].replace('def generate(','def dispatch_news(')
    peer = peer.replace("    args=ap.parse_args()", "    ap.add_argument('--country',type=int)\n    args=ap.parse_args()")
    return peer.replace('from itertools import cycle',extra+'\nfrom itertools import cycle').replace('feeds={','feeds={\n    "news.contact": (0,None),').replace('msg=generate(nonce,ch)','''if ch=="news.contact":
                log=box.parents[2]/"userdir/logs/game.log"
                dest=box/"contact.fact"
                if not dest.exists() and log.is_file() and log.resolve()==log:
                    export(log,dest,args.country)
                msg=dispatch_news(nonce,ch,box,args.country)
            else:
                msg=generate(nonce,ch)''')
if __name__=='__main__':
    import sys
    site,peer,out=map(Path,sys.argv[1:])
    news=Path(__file__).resolve().parent
    assert not out.exists() and not out.resolve().is_relative_to(site.resolve())
    shutil.copytree(site,out/'site')
    integrate(out/'site',news)
    (out/'responder.py').write_text(combine(peer.read_text('utf8'),news),encoding='utf8',newline='\n')
