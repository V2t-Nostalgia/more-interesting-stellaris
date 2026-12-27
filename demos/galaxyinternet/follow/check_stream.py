# SPDX-License-Identifier: MIT
"""Check a stream ZIP after follow/stream.py and optionally the site skin."""
import re
import sys
from zipfile import ZipFile


def check(z):
    def read(name):
        return z.read("galaxyinternet/"+name).decode("utf-8-sig").replace("\r\n","\n")

    gui,events = read("interface/gir4.gui"),read("events/gir4.txt")
    def need(ok, message):
        if not ok:
            raise ValueError(message)

    windows = re.split(r"^    containerWindowType = \{\n",gui,flags=re.M)[1:]
    views = {s.split('"')[1]:s for s in windows}
    blocks = events.split("country_event = {\n")[1:]
    ids = {int(re.search(r'id = gir4\.(\d+)',s)[1]):s for s in blocks}
    need(len(windows)==len(views) and len(blocks)==len(ids),"duplicate name or id")
    need(set(re.findall(r'custom_gui = "([^"]+)"',events))<=views.keys(),"missing GUI")
    need({int(k) for k in re.findall(r'country_event = { id = gir4\.(\d+)',events)}<=ids.keys(),
         "missing event")
    need(not re.search(r'name = gir4_(prev|more) ',events),"page option")
    need(not re.search(r'name = "gir4_f[0145]count"',gui),"page counter")
    for key in ('gir4_p0body=lin.departure','gir4_r0post=lin.departure',
                'gir4_p1body=shen.watch','gir4_r1post=shen.watch'):
        need(key in read('mis/controls.txt').splitlines(),key)

    def view(i):
        return views[re.search(r'custom_gui = "([^"]+)"',ids[i])[1]]

    def link(i,k,j):
        line = next(x for x in ids[i].splitlines() if "name = "+k+" " in x)
        need(f'country_event = {{ id = gir4.{j} }}' in line and 'refresh_' not in line, (i,k,j))

    for lane,start,mid,last in ((0,1,8600,11),(8,8,8601,71)):
        link(start,'gi7_down',mid)
        link(mid,'gi7_up',start)
        link(mid,'gi7_down',last)
        link(last,'gi7_up',mid)
        for j,event in enumerate((start,mid,last)):
            page=view(event)
            seen=[int(x) for x in re.findall(r'name = "gir4_p(\d+)body"',page)]
            if event==8 and seen==[4,9]:
                need('gir4_p4body=news.contact' in read('mis/controls.txt').splitlines(),event)
            else:
                need(seen==[lane+j,lane+j+1],(event,seen))
            need(('name = "gi7_up"' in page)==(j!=0) and
                 ('name = "gi7_down"' in page)==(j!=2),event)
            need('name = "mis_film"' not in page or event==1,event)
            print(event,seen)
        for p in (lane+1,lane+2):
            link(mid,f'gir4_p{p}read',8604+p)
            link(8604+p,'gir4_back',mid)
            link(8604+p,'gir4_goFeed',mid)
            need(f'name = "gir4_r{p}post"' in view(8604+p),p)
        for f in range(8500,8504):
            link(f,'gir4_tab2' if lane else 'gir4_tab0',mid)
            link(f,'gir4_back',mid)
    print("anchors, quotes, edges and channels checked")


if __name__ == '__main__':
    with ZipFile(sys.argv[1]) as package:
        check(package)

