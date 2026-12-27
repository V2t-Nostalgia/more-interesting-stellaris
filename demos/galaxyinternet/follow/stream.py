# SPDX-License-Identifier: MIT
"""Build-time post identity and placement for the native feed."""
import re

# Stable control suffixes, independent of row and active filter.
CHANNELS = {0: "lin.departure", 1: "shen.watch"}
LANES = ((0, 1, 2, 3), (8, 9, 10, 11))


def fields(post):
    return dict(author=f"gir4_p{post}name", by=f"gir4_p{post}by",
                time=f"gir4_p{post}time", body=f"gir4_p{post}body",
                quote=f"gir4_r{post}post", channel=CHANNELS.get(post))


def place(lines, dy):
    """Translate generated native fields as a unit, retaining every key."""
    return re.sub(r"\by = (\d+)", lambda m: "y = "+str(int(m[1])+dy), lines)



from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys

WINDOW = "    containerWindowType = {\n"
EVENT = "country_event = {\n"
ROOT = "galaxyinternet/"


def anchor(page, directions):
    """Root children also identify which movements this native window accepts."""
    def hint(key, x):
        return (f'        instantTextBoxType = {{ name = "gi7_{key}" text = "gir4_empty" '
                f'font = "cg_16b" position = {{ x = {x} y = 614 }} '
                'maxWidth = 20 maxHeight = 24 alwaysTransparent = yes }\n')
    mark = "".join(hint(k, 421+180*i) for i,k in enumerate(directions))
    return re.sub(r'^ +instantTextBoxType = { name = "gir4_f\dcount".*\n', mark, page, flags=re.M)


def overlap(top, bottom, name):
    def split(s):
        a,b = [s.rindex("\n", 0, s.index(f"x = 226 y = {y}"))+1 for y in (137,455)]
        c = s.index('        instantTextBoxType = { name = "gir4_f', b)
        return s[:a],s[a:b],s[b:c],s[c:]
    head,_,second,_ = split(top)
    _,third,_,tail = split(bottom)
    head = re.sub(r'name = "gir4_f\d_prev"', f'name = "{name}"', head, count=1)
    third = place(third.replace('name = "gir4_img','name = "gi7_img'),146)
    return anchor(head+place(second,-318)+third+tail, ("up","down"))


def jump(target):
    return f"country_event = {{ id = gir4.{target} }}"


def target(line, dest):
    return re.sub(r'country_event = { id = gir4\.\d+ }',jump(dest),line)


def row(name, x, y, idx, hotkey=""):
    bind = f'shortcut = "{hotkey}"' if hotkey else ""
    return WINDOW+f'''        name = "{name}"
        position = {{ x = 0 y = 0 }}
        size = {{ width = 1120 height = 1 }}
        moveable = no
        buttonType = {{
            name = "option_button"
            quadTextureSprite = "GFX_gir4_text"
            position = {{ x = {x} y = {y-idx} }}
            font = "cg_16b"
            text = "OPTION_TEXT"
            {bind}
        }}
        OverlappingElementsBoxType = {{ name = "trigger_icons" position = {{ x = {x} y = {y-idx} }} size = {{ x = 18 y = 18 }} }}
        OverlappingElementsBoxType = {{ name = "effect_icons" position = {{ x = {x+90} y = {y-idx} }} size = {{ x = 18 y = 18 }} format = right }}
    }}
'''


def compose(files):
    def read(k):
        return files[ROOT+k].decode('utf-8-sig').replace('\r\n','\n')
    gui,events,loc = "interface/gir4.gui","events/gir4.txt","localisation/simp_chinese/gir4_l_simp_chinese.yml"
    g,e,l = read(gui), read(events), read(loc)
    if 'gifive_view3' not in g or 'gi7_' in g or 'gir4.86' in re.sub(r'gir4\.86\b','',e):
        raise ValueError('expected follow output with IDs 8600-8619 available')
    chunks = re.split('^'+re.escape(WINDOW), g.rstrip()[:-1],flags=re.M)
    pages = {x.split('"')[1]:x for x in chunks[1:]}
    # The input pack also uses the Earth illustration for an unrelated
    # local post. Only Lin owns the departure movie.
    for name in tuple(pages):
        if name.startswith("gir4_f5_"):
            pages[name] = pages[name].replace('name = "mis_film" spriteType = "GFX_gir4_postfilm"',
                                              'name = "gi7_earth" spriteType = "GFX_gir4_earth"')
    for f in (0,4):
        name = f"gi7_bridge{f}"
        pages[name] = overlap(pages[f'gir4_f{f}_prev'],pages[f'gir4_f{f+1}_prev'],name)
    for name,page in list(pages.items()):
        match = re.match(r'gir4_f([0145])_',name)
        if match:
            pages[name] = anchor(page,('down',) if match[1] in '04' else ('up',))
    parts = e.split(EVENT)
    ids = {int(re.search(r'id = gir4\.(\d+)',x)[1]):x for x in parts[1:]}
    rows = {}

    def button(key,x,y,n,dest,shortcut=""):
        name = f'gi7_{key}_{n}'
        rows[name] = row(name,x,y,n,shortcut)
        return f'    option = {{ name = {key} custom_gui = "{name}" hidden_effect = {{ {jump(dest)} }} }}\n'

    # The existing follow routes use shared windows. Only an explicit tab change
    # records the previous anchor. The player can always start over via Home.
    def remember(line,post):
        flags = ' '.join(('set' if i==post else 'remove')+'_country_flag = gi7_pos'+str(i)
                         for i in (1,2,8,9,10))
        return line.replace('hidden_effect = { ', 'hidden_effect = { '+flags+' ')
    def resume(line,local):
        a,b,c = (9,8601,71) if local else (1,8600,11)
        first = 8 if local else 1
        route = (f'if = {{ limit = {{ has_country_flag = gi7_pos{a} }} {jump(b)} }} '
                 f'else_if = {{ limit = {{ has_country_flag = gi7_pos{a+1} }} {jump(c)} }} '
                 f'else = {{ {jump(first)} }}')
        return re.sub(r'country_event = { id = gir4\.\d+ }',route,line)

    def history(line):
        if 'name = gir4_back ' in line:
            routes = ((1,8600),(2,11),(8,8),(9,8601),(10,71))
            body = ' '.join(('if' if i==1 else 'else_if') +
                            f' = {{ limit = {{ has_country_flag = gi7_pos{i} }} {jump(dst)} }}'
                            for i,dst in routes)
            return re.sub(r'country_event = { id = gir4\.\d+ }', body+' else = { '+jump(1)+' }',line)
        if re.search('name = gir4_tab[02] ',line):
            return resume(line,'gir4_tab2' in line)
        return line

    def rewrite(block,f,mid=False):
        local = f>=4
        bridge = 8601 if local else 8600
        post = (8 if local else 0)+(1 if mid else 2*(f%2))
        out = []
        idx = 0
        for line in block.splitlines(True):
            if not line.startswith('    option ='):
                out.append(line)
                continue
            key = line.split('name = ')[1].split()[0]
            if key in ('gir4_more','gir4_prev'):
                if mid:
                    # Keep the original row count before hot topics. Add the
                    # other direction after both mutually exclusive pairs.
                    line = button('gi7_up',282,609,idx,8 if local else 1,'UP')
                elif f%2:
                    line = button('gi7_up',282,609,idx,bridge,'UP')
                else:
                    line = button('gi7_down',711,609,idx,bridge,'DOWN')
            elif mid and re.fullmatch('gir4_p[0-9]+read',key):
                j = int(key[6:-4])%2
                p = post+j
                line = button('gir4_p'+str(p)+'read',713,221+318*j,idx,8604+p)
            elif key in ('gir4_tab1','gir4_social'):
                line = remember(line,post)
            elif mid and key in ('gir4_reload','gifive_add','gifive_drop'):
                line = target(line,bridge)
            elif mid and key=='gir4_back':
                line = target(line,8 if local else 1)
            out.append(line)
            if key!='gifive_drop':
                idx+=1
        if mid:
            return ''.join(out).rstrip()[:-1]+button('gi7_down',711,609,idx,71 if local else 11,'DOWN')+'}\n\n'
        return ''.join(out)

    for ident,block in list(ids.items()):
        k = re.search(r'custom_gui = "gir4_f([0145])_',block)
        if k:
            ids[ident] = rewrite(block,int(k[1]))
        elif 8500<=ident<=8503:
            ids[ident] = ''.join(history(x) for x in block.splitlines(True))

    for f,start,base,bridge in ((0,11,0,8600),(4,71,8,8601)):
        b = parts[next(i for i,v in enumerate(parts) if v.startswith(f'    id = gir4.{start}\n'))]
        b = b.replace(f'id = gir4.{start}\n',f'id = gir4.{bridge}\n',1)
        b = b.replace(f'gir4_f{f+1}_prev',f'gi7_bridge{f}')
        b = re.sub(r'GIR4 page f\d view \d+',f'GI7 anchor {base+1}',b)
        ids[bridge] = rewrite(b,f,True)
        for j in (base+1,base+2):
            source = next(s for s in ids.values() if f'custom_gui = "gir4_r{j}_prev"' in s)
            reply = re.sub(r'id = gir4\.\d+',f'id = gir4.{8604+j}',source,count=1)
            ids[8604+j] = ''.join(target(x,bridge) if re.search(r'name = gir4_(back|goFeed) ',x)
                else target(x,8604+j) if 'name = gir4_reload ' in x else x for x in reply.splitlines(True))
    g = chunks[0]+''.join(WINDOW+x for x in pages.values())+''.join(rows.values())+'}\n'
    files[ROOT+gui] = g.encode()
    files[ROOT+events] = EVENT.join([parts[0],*ids.values()]).encode()
    files[ROOT+loc] = (l.rstrip()+'\n gi7_up:0 "§E向上§!"\n gi7_down:0 "§E向下§!"\n').encode('utf-8-sig')
    return files


def build(src,dst):
    with ZipFile(src) as z:
        data=compose({k:z.read(k) for k in z.namelist()})
    with ZipFile(dst,'x',ZIP_DEFLATED) as z:
        for k,v in data.items():
            z.writestr(k,v)


if __name__=='__main__':
    build(Path(sys.argv[1]),Path(sys.argv[2]))


