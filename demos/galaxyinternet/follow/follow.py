# SPDX-License-Identifier: MIT
"""Compose the two-author native follow rail after packaging GalaxyInternet."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import re
import struct
import sys

AUTHORS = ("lin", "shen")
ROOT = "galaxyinternet/"
WINDOW = "    containerWindowType = {\n"
EVENT = "country_event = {\n"


def pill(active):
    # BGRA, three frames. The engine draws all text.
    header = [124, 4111, 32, 240, 960, 0, 0] + [0]*11
    header += [32, 65, 0, 32, 0xff0000, 0xff00, 255, 0xff000000, 4096, 0, 0, 0, 0]
    data = bytearray(b"DDS " + struct.pack("<31I", *header))
    for y in range(32):
        for x in range(240):
            d = max(abs(x % 80 - 39.5)-25, 0)**2 + max(abs(y-15.5)-1, 0)**2
            colors = ["233346" if active else "205250", "193244", "346068"]
            color = ("506477" if active else "65c5bb") if d > 186 else colors[x//80]
            data.extend(bytes.fromhex(color)[::-1] + bytes([255 if d < 221 else 0]))
    return bytes(data)


def label(key, x, y, large=False):
    font = "malgun_goth_24" if large else "cg_16b"
    return (f'        instantTextBoxType = {{ name = "{key}" text = "{key}" font = "{font}" '
            f'position = {{ x = {x} y = {y} }} maxWidth = {840-x if x<840 else 1126-x} '
            'maxHeight = 32 alwaysTransparent = yes }\n')


def rail(page):
    if 'name = "gir4_who0"' not in page:
        return page
    page = re.sub(r'GFX_gir4_face[23](?=" position = { x = 877 y = (394|472))',
                  lambda m: "GFX_gir4_face" + str(int(m[1]=="472")), page)
    page = re.sub(r'^ +.*(?:x = 877 y = 550|gir4_(?:who|bio)2").*\n', '', page, flags=re.M)
    return page[:-6] + label("gifive_scope",877,556) + label("gifive_tip",877,581) + "    }\n"


def view(home, mask):
    out = home[:home.index('        iconType = { name = "gir4_img7"')]
    out = out.replace("gir4_f0_initial", f"gifive_view{mask}")
    out = re.sub('^.*GFX_gir4_backDim.*\n', '', out, flags=re.M)
    blocks = [home.index('        iconType = { name = "gir4_img'+str(i)+'"') for i in (7,19)]
    end = home.index('        instantTextBoxType = { name = "gir4_f0count"')
    if mask & 1:
        out += home[blocks[0]:blocks[1]]
    if mask & 2:
        post = home[blocks[1]:end]
        if mask == 2:
            post = re.sub(r'y = (\d+)', lambda m: "y = "+str(int(m[1])-318),post)
        out += post
    if not mask:
        out += label("gifive_blank",282,224,True) + label("gifive_intro",283,281)
        out += label("gifive_intro2",283,311)
    if mask != 3:
        out += label("gifive_end" if mask else "gifive_empty",283,489)
    return out + home[home.index('        instantTextBoxType = { name = "gir4_hot"'):]


def jump(i):
    return f"country_event = {{ id = gir4.{i} }}"


def route():
    parts = []
    for mask in (3,1,2,0):
        test = " ".join("has_country_flag = gifive_"+a for i,a in enumerate(AUTHORS) if mask & (1<<i))
        branch = "if" if mask==3 else "else_if" if mask else "else"
        limit = f"limit = {{ {test} }} " if mask else ""
        parts.append(f"{branch} = {{ {limit}{jump(8500+mask)} }}")
    return " ".join(parts)


def compose(files):
    def get(path):
        return files[ROOT+path].decode("utf-8-sig").replace("\r\n","\n")
    def put(path,text):
        files[ROOT+path] = text.encode("utf-8-sig" if path.endswith(".yml") else "utf-8")
    gui, gfx, events = "interface/gir4.gui","interface/gir4.gfx","events/gir4.txt"
    loc = "localisation/simp_chinese/gir4_l_simp_chinese.yml"
    g, e, l = get(gui), get(events), get(loc)
    if "gifive_" in g or "gir4_f0_initial" not in g or "gir4.850" in e:
        raise ValueError("requires unmodified R4 feed names and free event range 8500-8505")
    sprites = get(gfx).rstrip()[:-1]
    for active, name in enumerate(("gifive_add","gifive_drop")):
        files[ROOT+"gfx/gir4/"+name+".dds"] = pill(active)
        sprites += f'    spriteType = {{ name = "GFX_{name}" textureFile = "gfx/gir4/{name}.dds" noOfFrames = 3 effectFile = "gfx/FX/buttonstate_onlydisable.shader" }}\n'
    put(gfx,sprites+"}\n")
    for i in (0,1):
        name = re.search(fr'gir4_p{i}name:0 "([^"]+)"',l)[1]
        l = re.sub(fr'gir4_who{i}:0 ".*"',f'gir4_who{i}:0 "{name}"',l)
    for i,bio in enumerate(("摄影师  太阳系","后勤  南门二")):
        l = re.sub(fr'gir4_bio{i}:0 ".*"',f'gir4_bio{i}:0 "§L{bio}§!"',l)
    put(loc,l.rstrip()+'''
 gifive_add:0 "＋ 关注"
 gifive_drop:0 "取消关注"
 gifive_scope:0 "§E我的关注§!"
 gifive_tip:0 "§L关注列表随本局保存§!"
 gifive_blank:0 "还没有关注的人"
 gifive_intro:0 "从右侧选一位想常见到的人吧。"
 gifive_intro2:0 "§L他们发的动态会按时间出现在这里。§!"
 gifive_end:0 "§L已读完所有关注动态§!"
 gifive_empty:0 "§L也可以去「为你推荐」看看大家在聊什么。§!"
''')
    g = g.rstrip()[:-1]
    chunks = [rail(x) for x in re.split("^"+re.escape(WINDOW),g,flags=re.M)]
    windows = {x.split('"')[1]:x for x in chunks[1:]}
    home = windows["gir4_f0_initial"]
    g = WINDOW.join(chunks)
    rows = {}

    def button(key, sprite, x, y, index, effect, trigger=""):
        name = f"gifive_{sprite}_{x}_{y}_{index}"
        pos = f"x = {x} y = {y-index}"
        rows[name] = WINDOW + f'''        name = "{name}"
        position = {{ x = 0 y = 0 }}
        size = {{ width = 1120 height = 1 }}
        moveable = no
        buttonType = {{ name = "option_button" quadTextureSprite = "GFX_{sprite}" position = {{ {pos} }} font = "cg_16b" text = "OPTION_TEXT" }}
        OverlappingElementsBoxType = {{ name = "trigger_icons" position = {{ {pos} }} size = {{ x = 18 y = 18 }} }}
        OverlappingElementsBoxType = {{ name = "effect_icons" position = {{ {pos} }} size = {{ x = 18 y = 18 }} format = right }}
    }}
'''
        return f'    option = {{ name = {key} custom_gui = "{name}" {trigger}hidden_effect = {{ {effect} }} }}\n'

    def choices(n,target):
        result = ""
        for i,a in enumerate(AUTHORS):
            for drop in (False,True):
                flag = "gifive_"+a
                condition = "has_country_flag = "+flag
                if not drop:
                    condition = "NOT = { "+condition+" }"
                key = "gifive_drop" if drop else "gifive_add"
                op = "remove" if drop else "set"
                result += button(key,key,1038,390+i*78,n+i,
                    f'{op}_country_flag = {flag} log = "GI5 {op} {a}" '+jump(target),
                    "trigger = { "+condition+" } ")
        return result

    parts = e.split(EVENT)
    by_id = {}
    for i,block in enumerate(parts[1:],1):
        ident = int(re.search(r'id = gir4\.(\d+)',block)[1])
        by_id[ident] = block
        kind = re.search(r'custom_gui = "gir4_f(\d)_',block)
        if not kind:
            continue
        if kind[1] in "23":
            # Keep all inbound history IDs live, without stale sample posts.
            parts[i] = f"    id = gir4.{ident}\n    hide_window = yes\n    is_triggered_only = yes\n    immediate = {{ {route()} }}\n}}\n\n"
        else:
            parts[i] = block.rstrip()[:-1]+choices(block.count("    option ="),ident)+"}\n\n"
    for mask in range(4):
        g += WINDOW + view(home,mask)
        header = by_id[1].split("    option =")[0].replace("id = gir4.1",f"id = gir4.{8500+mask}")
        header = header.replace("gir4_f0_initial",f"gifive_view{mask}").replace("GIR4 page f0 view 1",f"GI5 feed {mask}")
        opts = [next(x for x in by_id[1].splitlines(True) if 'name = gir4_exit ' in x)]
        def add(key,sprite,x,y,target):
            opts.append(button("gir4_"+key,"gir4_"+sprite,x,y,len(opts),jump(target)))
        add("back","back",276,13,1)
        add("reload","reload",376,13,3)
        add("home","home",430,13,1)
        for j,key in enumerate(("start","news","social","wiki","market","saved","sites")):
            add(key,key+("On" if j==2 else ""),12,81+j*54,j+1)
        for j,target in enumerate((1,3,8)):
            add("tab"+str(j),"active" if j==1 else "tab",235+j*197,70,target)
        if mask&1:
            add("p0read","text",713,393,8504)
        if mask&2:
            add("p1read","text",713,539 if mask==3 else 221,8505)
        for j,target in enumerate((2,5,10)):
            add("hot"+str(j),"hot",924,124+j*60,target)
        parts.append(header+"".join(opts)+choices(len(opts),3)+"}\n\n")
    for j in (0,1):
        reply = by_id[9+j].replace(f"id = gir4.{9+j}"+'\n',f"id = gir4.{8504+j}\n",1)
        reply = re.sub(r'(?m)(name = gir4_(?:back|goFeed|reload) .*?id = gir4\.)\d+',
                       lambda m:m[1]+str(8504+j if "reload" in m[1] else 3),reply)
        parts.append(reply)
    put(events, EVENT.join(parts))
    put(gui,g+"".join(rows.values())+"}\n")
    return files


def build(source,dest):
    with ZipFile(source) as z:
        files = {n:z.read(n) for n in z.namelist()}
    compose(files)
    with ZipFile(dest,"x",ZIP_DEFLATED) as z:
        for n,b in files.items():
            z.writestr(n,b)


if __name__ == "__main__":
    build(Path(sys.argv[1]),Path(sys.argv[2]))
