# SPDX-License-Identifier: MIT
"""Check an input ZIP against its follow-enabled output, without extraction."""
import re
import sys
from zipfile import ZipFile
from follow import ROOT, WINDOW, EVENT, compose

def contents(path):
    with ZipFile(path) as z:
        assert not z.testzip() and len(set(z.namelist())) == len(z.namelist())
        return {n:z.read(n) for n in z.namelist()}

def audit(source, output):
    before, after = contents(source), contents(output)
    assert __debug__ and compose(dict(before)) == after
    changed = {n.removeprefix(ROOT) for n in after if before.get(n) != after[n]}
    assert changed == {"events/gir4.txt","interface/gir4.gui","interface/gir4.gfx",
        "localisation/simp_chinese/gir4_l_simp_chinese.yml","gfx/gir4/gifive_add.dds","gfx/gir4/gifive_drop.dds"}
    def read(n):
        return after[ROOT+n].decode("utf-8-sig")
    g,e,s = read("interface/gir4.gui"),read("events/gir4.txt"),read("interface/gir4.gfx")
    for body in (g,e,s):
        assert body.count("{")==body.count("}")
    windows = re.split("^"+re.escape(WINDOW),g,flags=re.M)[1:]
    byname = {x.split('"')[1]:x for x in windows}
    assert len(windows)==len(byname)
    assert set(re.findall(r'custom_gui = "([^"]+)"',e))<=byname.keys()
    assert set(re.findall(r'"(GFX_gi\w+)"',g))<=set(re.findall(r'"(GFX_gi\w+)"',s))
    blocks = e.split(EVENT)[1:]
    ids = {int(re.search(r'id = gir4\.(\d+)',x)[1]):x for x in blocks}
    assert len(ids)==len(blocks)
    assert {int(i) for i in re.findall(r'country_event = { id = gir4\.(\d+)',e)}<=ids.keys()
    for mask in range(4):
        page = byname["gifive_view"+str(mask)]
        for j in (0,1):
            present = bool(mask & (1<<j))
            assert (f'gir4_p{j}body' in page)==present
            assert (f'gir4_p{j}read' in ids[8500+mask])==present
        assert ("GFX_gir4_earth" in page or "GFX_gir4_postfilm" in page)==bool(mask&1)
        assert ("gifive_blank" in page)==(mask==0)
    for k in (1,8500,8501,8502,8503):
        assert ids[k].count("set_country_flag")==ids[k].count("remove_country_flag")==2
        assert "gir4_sites" in ids[k]
    assert all(f"gir4_p{i}body={key}" in read("mis/controls.txt") for i,key in enumerate(("lin.departure","shen.watch")))
    print(output, len(ids),"events,",len(windows),"windows, masks 0/1/2/3 OK, six changes only")

if __name__ == "__main__":
    audit(*sys.argv[1:])
