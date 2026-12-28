# SPDX-License-Identifier: MIT
"""Render the native GalaxyInternet skin into a staging copy of the main mod."""
from pathlib import Path
import re
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED

import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageOps

ICE = "#85e1fa"
WHITE = "#edf7ff"
SUN = "#ffce86"
S = 4


def texture(name, im):
    im.convert("RGBA").save(art / (name + ".dds"))


def sky(w, h, seed, slope, center):
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[:h, :w]
    dust = np.zeros((h, w))
    for k in (88, 44, 22, 11, 6, 3, 1):
        noise = rng.standard_normal((h//k+2, w//k+2)).astype("f")
        dust += np.array(Image.fromarray(noise).resize((w, h), Image.Resampling.BICUBIC))*k**.22
    dy = y-center-(x-w*.61)*slope
    band = np.exp(-abs(dy+dust*2.4)/(h*.19+6))
    fog = np.exp(.13*dust)*band
    rgb = np.array([5., 11., 21.]) + fog[..., None]*[20, 51, 85]
    rgb += (band**3*np.exp(-.25*dust))[..., None]*[24, 18, 12]
    for _ in range(w*h//34):
        a, b = rng.integers(w), rng.integers(h)
        v = rng.random()**5
        rgb[b, a] += (v+.06)*np.array([195, 213, 233])
        if v > .94:
            rgb[max(0,b-1):b+2, max(0,a-1):a+2] += [17, 22, 27]
    return rgb, x, y, dust


def flare(rgb, x, y, a, b, scale):
    u, v = (x-a)/scale, (y-b)/scale
    d = np.hypot(u, v)
    light = 2*np.exp(-d/4)+.8*np.exp(-d/34)+np.exp(-abs(v)*2-abs(u)/55)
    rgb += light[..., None]*[229, 145, 70]


def pixels(rgb):
    return Image.fromarray(np.clip(rgb, 0, 255).astype("uint8"))


def panorama(news):
    w, h = (800, 252) if news else (540, 177)
    rgb, x, y, dust = sky(w, h, 81 if news else 62, -.34 if news else .26, 80)
    # Low sun over a curved terminator. Cloud banks and scattered night lights.
    u = x/w
    altitude = y-h*(.36+.57*(u-.76)**2 if news else .42+.74*(u-.24)**2)
    depth = np.maximum(altitude, 0)
    clouds = np.clip((dust+2)/10, 0, 1)
    day = np.exp(-depth/58)*np.exp(-((u-(.74 if news else .31))/.35)**2)
    sea = (day*(.24+clouds))[..., None]*[78, 134, 179]+[4, 10, 21]
    lights = np.random.default_rng(76).random(x.shape)**24
    sea += (lights*(dust>4)*(1-day))[..., None]*[242, 143, 48]
    rgb = np.where((altitude>0)[..., None], sea, rgb)
    rgb += np.exp(-abs(altitude)/6)[..., None]*[71, 152, 220]
    rgb += np.exp(-abs(altitude)/1.3)[..., None]*[140, 158, 164]
    a = int(w*(.74 if news else .31))
    flare(rgb, x, y, a, int(-altitude[0,a]), 1.35)
    if news:
        # A foreshortened orbital relay. Individual segments catch the dawn.
        # Supersample the narrow light strips and the silhouette separately.
        layer = np.zeros_like(rgb)
        for ox in (-.33, 0, .33):
            for oy in (-.33, 0, .33):
                ring = rgb.copy()
                dx, dy = x-203+ox, y-121+oy
                p, q = (dx+.42*dy)*1.74, dy-.42*dx
                r, t = np.hypot(p,q), np.arctan2(q,p)
                outer = 169+5*(np.cos(24*t)>.75)+13*(np.cos(8*t)>.92)
                mask = (r>138)&(r<outer)
                metal = 9+np.maximum(0,np.cos(t))*(15+8*np.cos(84*t))
                metal += 80*((r<141)|(r>outer-2))+32*(np.cos(44*t)>.94)
                ring[mask] = metal[mask,None]*[.85,1.,1.23]
                ring[(abs(r-147)<1.4)&(np.cos(48*t)>.03)] = [120,223,255]
                ring[(abs(r-160)<2)&(np.cos(8*t)>.97)] = [255,193,105]
                layer += ring
        rgb = layer/9
    im = pixels(rgb)
    d = ImageDraw.Draw(im)
    for a,b,k in ([(435,80,4),(493,100,2),(389,69,1),(534,114,1)] if news
                  else [(422,42,2),(464,31,1)]):
        d.polygon([(a,b),(a-14*k,b-2*k),(a-18*k,b-4*k),(a-17*k,b),(a-19*k,b+2*k),(a-5*k,b+k)], "#060e1b")
        d.line((a-14*k,b-2*k,a,b), "#f2c388")
        d.line((a-21*k,b,a-17*k,b), ICE, 2)
    return im


def background(feed):
    im = Image.new("RGB", (1140,664), "#0c1420")
    rgb,x,y,_ = sky(1140,64,47,-.21,34)
    flare(rgb,x,y,760,26,.68)
    rgb *= (.29+.71*np.exp(-((x-745)/226)**2))[...,None]
    im.paste(pixels(rgb))
    side,x,y,_ = sky(204,598,93,-.58,456)
    side *= (.16+.38*np.exp(-((y-451)/59)**2))[...,None]
    # A foreground limb crosses only the unoccupied foot of the site rail.
    r = np.hypot(x+95, y-712)-305
    side = np.where((r<0)[...,None], side*.12+[2,6,13], side)
    side += np.exp(-abs(r)/5)[...,None]*[20,63,96]
    side += np.exp(-abs(r)/.86)[...,None]*[86,131,155]
    flare(side,x,y,75,458,.36)
    im.paste(pixels(side+[5,10,17]),(0,64))
    d = ImageDraw.Draw(im)
    rule = "#253546"
    d.line((204,64,204,663),rule)
    d.line((20,565,182,565),rule)
    if feed:
        d.rectangle((850,64,1139,663),"#09101b")
        d.line((850,64,850,663),rule)
        d.line((205,120,849,120), rule)
        d.line((877,314,1115,314),rule)
    d.line((0,63,1139,63),"#385369")
    d.rectangle((0,0,1139,663),outline="#4a6778")
    return im


class Pen:
    def __init__(self,w,h):
        self.size = w,h
        self.im = Image.new("RGBA",(w*S,h*S))
        self.d = ImageDraw.Draw(self.im)

    def finish(self):
        return self.im.resize(self.size,Image.Resampling.LANCZOS)

    def line(self, points, color, width=1.7):
        self.d.line([round(v*S) for v in points],color,round(width*S),joint="curve")

    def disk(self,x,y,r,color,outline=None):
        self.d.ellipse(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),color,outline,S)

    def poly(self,points,color):
        self.d.polygon([round(v*S) for v in points],color)


# Author identity follows the post across filters, window changes and replies.
PORTRAITS = {0:"lin", 1:"shen", 2:"gardener", 4:"zhou", 6:"luo", 7:"qiao", 8:"watch"}


def insignia(i):
    if i in PORTRAITS:
        path = Path(__file__).with_name("portraits") / (PORTRAITS[i]+".png")
        with Image.open(path) as tile:
            face = tile.convert("RGBA").resize((44,44), Image.Resampling.LANCZOS)
        mask = Pen(44,44)
        mask.disk(22,22,21.8,WHITE)
        face.putalpha(mask.finish().getchannel("A"))
        return face
    # Companies, press and relay stations use square marks instead of portraits.
    p = Pen(44,44)
    bg, fg = {3:("#73371b","#ffda89"),5:("#193c62",WHITE),9:("#124247",ICE)}[i]
    p.poly([1,1,43,1,43,43,1,43],bg)
    if i==3:
        p.disk(21,25,11,fg)
        p.poly([21,14,25,7,34,6,30,12], "#c3eca4")
        p.line([11,25,16,28,28,21,31,23],bg,2)
    elif i==5:
        p.disk(22,22,14,None,fg)
        p.line([7,22,37,22],fg)
        p.line([22,8,16,16,16,28,22,36,28,28,28,16,22,8],fg)
        p.disk(34,14,3,SUN)
    else:
        for y in (14,21,28):
            p.line([8,y+2,16,y-2,27,y+2,36,y-2],fg,2)
    return p.finish()


def brand(font):
    p = Pen(230,48)
    for x,y,r in [(23,24,18),(23,24,12)]:
        p.d.arc(((x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S),113,342,ICE,2*S)
    p.poly([8,35,23,21,43,13,26,27],WHITE)
    p.disk(36,36,3.3,SUN)
    p.d.text((56*S,23*S),"银河网",WHITE,ImageFont.truetype(font,26*S),anchor="lm")
    return p.finish()


NAV = {
    "start": [[-11,0,0,-10,11,0],[-8,-2,-8,9,-2,9,-2,3,2,3,2,9,8,9,8,-2]],
    "news": [[-10,-9,6,-9,6,8,10,8,10,-5,7,-5],[-10,-9,-10,8,6,8],
             [-7,-4,3,-4],[-7,0,3,0],[-7,4,0,4]],
    "social": [[-10,-8,10,-8,10,6,0,6,-6,10,-6,6,-10,6,-10,-8]],
    "wiki": [[0,-6,-5,-9,-10,-9,-10,6,-5,6,0,9,5,6,10,6,10,-9,5,-9,0,-6,0,9]],
    "market": [[-10,-4,-7,-9,7,-9,10,-4,-10,-4],[-8,-4,-8,9,8,9,8,-4],[-3,9,-3,2,3,2,3,9]],
    "saved": [[-7,-10,-7,10,0,5,7,10,7,-10,-7,-10]],
    "sites": [[-5,5,-2,-2,5,-5,2,2,-5,5]],
    "back": [[8,0,-8,0,-1,-7],[-8,0,-1,7]],
    "forward": [[-8,0,8,0,1,-7],[8,0,1,7]],
    "exit": [[-6,-6,6,6],[-6,6,6,-6]],
    "reload": [[7,-9,7,-3,1,-3]]
}


def control(key, size, state):
    w,h = size
    p = Pen(w,h)
    name = key.removesuffix("On").removesuffix("Dim")
    selected = key.endswith("On") or key=="active"
    nav = name in NAV and w==180
    ink = "#48617b" if key.endswith("Dim") else ICE if selected else WHITE
    if state or (selected and nav) or key in ("gifive_add","gifive_drop","page","open"):
        fill = ("#123447" if selected or key=="gifive_add" else "#152536",
                "#0a202d","#25475d")[state]
        p.d.rectangle((0,0,w*S,h*S),fill)
    if key.startswith("gifive"):
        p.d.rectangle((0,0,w*S-1,h*S-1),outline=ICE if key=="gifive_add" else "#4c7081",width=S)
    if selected:
        if nav:
            p.line([2,3,2,h-3],ICE,3)
        else:
            p.line([w//2-38,h-2,w//2+38,h-2],ICE,3)
    if key=="text":
        p.line([94,12,98,16,94,20],ICE)
    if name in NAV:
        x,y = (25 if nav else w/2), h/2+(state==1)
        for pts in NAV[name]:
            p.line([v+(x if i%2==0 else y) for i,v in enumerate(pts)],ink)
        if name=="social":
            for k in (-5,0,5):
                p.disk(x+k,y-1,1.3,ink)
        if name=="sites":
            p.disk(x,y,10,None,ink)
        if name=="reload":
            p.d.arc(((x-8)*S,(y-8)*S,(x+8)*S,(y+8)*S),0,330,ink,2*S)
    return p.finish()


def render():
    for i in range(10):
        texture("face"+str(i),insignia(i))
    texture("brand",brand(sys.argv[3]))
    texture("feed",background(True))
    texture("article",background(False))
    texture("earth",panorama(False))
    for key, source in (("fruit","fruit"), ("media3","fruit"), ("dishes","lift"), ("media4","array")):
        with Image.open(Path(__file__).with_name("scenes") / (source+".jpg")) as photo:
            with Image.open(art/(key+".dds")) as old:
                size = old.size
            texture(key, ImageOps.fit(photo, size, Image.Resampling.LANCZOS))
    rule = Image.new("RGBA", (598, 1), "#263749")
    texture("postrule",rule)
    scene = panorama(True)
    texture("media0",scene)
    texture("gate",scene.resize((540,177),Image.Resampling.LANCZOS))
    rule = Pen(740,1)
    rule.line([0,0,740,0],"#385369",2)
    texture("threadline",rule.finish())
    for key in [*NAV, *(n+"On" for n in NAV if n not in ("back","forward","exit","reload")),
                "backDim","forwardDim","home","active","tab","text","page","hot","open",
                "gifive_add","gifive_drop"]:
        frames = 1 if key.endswith("Dim") else 3
        with Image.open(art/(key+".dds")) as orig:
            w,h = orig.size
        im = Image.new("RGBA",(w,h))
        for i in range(frames):
            im.paste(control(key,(w//frames,h),i),(i*w//frames,0))
        texture(key,im)


def interface(root):
    gui = root/"interface/gir4.gui"
    gfx = gui.with_suffix(".gfx")
    loc = root/"localisation/simp_chinese/gir4_l_simp_chinese.yml"
    s = gui.read_text(encoding="utf8")
    if "GFX_gi_threadline" in s:
        raise ValueError("Expected an unstyled follow template")
    keys = ["gir4_p0body","gir4_p1body","gir4_r0post","gir4_r1post","gir4_newstext"]
    if sys.argv[4:] == ["--still"]:
        if 'name = "mis_film"' in s or 'spriteType = "GFX_gir4_earth"' not in s:
            raise ValueError("expected a still-image feed")
    else:
        keys.append("mis_film")
    for key in keys:
        if f'name = "{key}"' not in s:
            raise ValueError(key)
    # Preserve positions of every option and every dynamic field.
    s = re.sub(r'(name = "gir4_r\d+header".*?font = ")cg_16b',r'\1malgun_goth_24',s)
    s = re.sub(r'(?m)^        instantTextBoxType = \{ name = "gir4_r\d+header"',
               '        iconType = { name = "gi_threadline" spriteType = "GFX_gi_threadline" '
               'position = { x = 340 y = 413 } alwaysTransparent = yes }\n'+r'\g<0>',s)
    # Keep the replies as text. A small seal identifies the speaker.
    def speaker(m):
        post, row = int(m[2]), int(m[3])
        faces = ([7,8,6,4,6,2,0,2,0,0,4,9], [0,1,3,2,5,0,1,3,4,6,6,4])
        return (f'        iconType = {{ name = "gi_speaker{row}" spriteType = "GFX_gir4_face{faces[row][post]}" '
                f'position = {{ x = 302 y = {459+41*row} }} scale = 0.62 alwaysTransparent = yes }}\n'+m[1])
    s = re.sub(r'(?m)^(        instantTextBoxType = \{ name = "gir4_r(\d+)reply([01])")',speaker,s)
    # The second post moves up in the overlapping feed. Anchor the rule to it.
    def divider(m):
        y = int(m[2])
        if y <= 137:
            return m[1]
        return ('        iconType = { name = "gi_postrule" spriteType = "GFX_gi_postrule" '
                f'position = {{ x = 226 y = {y-18} }} alwaysTransparent = yes }}\n'+m[1])
    s = re.sub(r'(?m)^(        iconType = \{ name = "\w+" spriteType = "GFX_gir4_face\d" '
               r'position = \{ x = 226 y = (\d+) .*?$)', divider, s)
    g = gfx.read_text(encoding="utf8").rstrip()
    if not g.endswith("}"):
        raise ValueError("Malformed sprite table")
    g = g[:-1]+'    spriteType = { name = "GFX_gi_threadline" textureFile = "gfx/gir4/threadline.dds" }\n}\n'
    g = g.rstrip()[:-1]+'    spriteType = { name = "GFX_gi_postrule" textureFile = "gfx/gir4/postrule.dds" }\n}\n'
    for i in (7,8,9):
        g = g.rstrip()[:-1]+f'    spriteType = {{ name = "GFX_gir4_face{i}" textureFile = "gfx/gir4/face{i}.dds" }}\n}}\n'
    l = loc.read_text(encoding="utf-8-sig")
    # Fallback and live copy must both make sense with the same reader comments.
    lin = r"地球这边下着雨。\n隔着半个站台，先看见了妈妈的黄伞。"
    shen = r"收到从家里寄来的菜种。\n全舰最好的阳光在舰桥，借一小块窗台。"
    for key,value in {"p0body":lin, "r0post":lin, "p1body":shen, "r1post":shen,
                      "sample":"太阳系    地球",
                      "r0reply0":"§L南乔§!    隔了三年，阿姨还是撑那把黄伞。",
                      "r0reply1":"§L林小满§!    站台上全是人，我一眼就认出来了。",
                      "r1reply0":"§L舰桥值班员§!    那袋种子，真的能在舰上长出来吗？",
                      "r1reply1":"§L沈上尉§!    咱们下次靠港，给他们带一盆回去。"}.items():
        l = re.sub(r'(?m)^ gir4_'+key+r':0 ".*"$',lambda _: f' gir4_{key}:0 "{value}"',l)
    l = re.sub(r'(gir4_r\d+author:0 ".*?) 的动态',r'\1的动态',l)
    render()
    gui.write_bytes(s.encode())
    gfx.write_bytes(g.encode())
    loc.write_bytes(l.encode("utf-8-sig"))


if __name__ == "__main__":
    with ZipFile(sys.argv[1]) as source, TemporaryDirectory(dir=Path(sys.argv[2]).parent) as temp:
        root = Path(temp)/"galaxyinternet"
        art = root/"gfx/gir4"
        names = source.namelist()
        if len(set(k.casefold() for k in names)) != len(names):
            raise ValueError("Duplicate archive member")
        for name in names:
            if name == "galaxyinternet.mod":
                continue
            if (not name.startswith("galaxyinternet/") or ":" in name or chr(92) in name or
                    any(k in ("", ".", "..") for k in name.split("/"))):
                raise ValueError(name)
            if name.startswith(("galaxyinternet/interface/", "galaxyinternet/gfx/gir4/",
                                "galaxyinternet/localisation/")):
                source.extract(name, temp)
        interface(root)
        with ZipFile(sys.argv[2], "x", ZIP_DEFLATED) as out:
            extra = ["galaxyinternet/gfx/gir4/"+k+".dds" for k in ("threadline","postrule","face7","face8","face9")]
            if set(names).intersection(extra):
                raise ValueError("Skin assets already present")
            for name in names + extra:
                file = Path(temp)/name
                out.writestr(name, file.read_bytes() if file.exists() else source.read(name))
