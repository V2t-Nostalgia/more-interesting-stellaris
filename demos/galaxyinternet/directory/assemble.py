# SPDX-License-Identifier: MIT
"""Add native directory pages to an already built GalaxyInternet set."""
import argparse
import json
from pathlib import Path
import re
from zipfile import ZipFile, ZIP_DEFLATED


def read_site(folder):
    key = folder.name
    if not re.fullmatch("[a-z][a-z0-9_]{0,31}", key) or key in {
        "galaxyinternet", "northpost", "starletter", "tideport", "giindex", "gir4"
    }:
        raise ValueError(folder)
    site = json.loads((folder / "site.json").read_bytes())
    if (set(site) != {"name", "image", "entry"}
            or not re.fullmatch(r"[\w ·-]{1,8}", site["name"])
            or not site["name"].strip()
            or not re.fullmatch(r"GFX_[A-Za-z0-9_]+", site["image"])
            or not re.fullmatch(key + r"\.[1-9][0-9]*", site["entry"])):
        raise ValueError(site)
    return key, site


def option(label, button, target):
    return (f'option = {{ name = {label} custom_gui = "{button}" '
            f'hidden_effect = {{ country_event = {{ id = {target} }} }} }}\n')


def templates(base):
    with ZipFile(base) as z:
        gui = z.read("galaxyinternet/interface/gir4.gui").decode()
        events = z.read("galaxyinternet/events/gir4.txt").decode()
    prefix = '    containerWindowType = {\n        name = "gir4_sites_prev"'
    start = gui.index(prefix)
    end = "\n    }\n"
    layout = gui[start:gui.index(end, start) + len(end)]
    # Keep the standard header, close action and sidebar from the first directory.
    first = events.index("    id = gir4.7\n")
    header = events[first:events.index("    inline_script = gi/featured", first)]
    if ("inline_script = gi/more" not in events or 'name = "gi_more"' not in gui
            or header.count("    option =") != 11 or "gir4_sitestext" not in layout):
        raise ValueError("expected the paged GalaxyInternet base")
    return layout, header


def directory(base, sites):
    layout, header = templates(base)
    files = {"common/inline_scripts/gi/more.txt": option("gir4_more", "gi_more", "giindex.1")}
    gui = ["guiTypes = {\n"]
    events = ["namespace = giindex\n"]
    loc = ["\ufeffl_simp_chinese:\n"]
    for i, (key, site) in enumerate(sites, 1):
        page = f"giindex.{i}"
        prev = f"giindex.{i-1}" if i > 1 else "gir4.7"
        tag = "giindex_" + key
        files[f"common/inline_scripts/gi/return_{key}.txt"] = option(
            "gir4_back", "gir4_back_276_13_1", page)
        gui.append(layout.replace("gir4_sites_prev", tag)
                   .replace("GFX_gir4_media6", site["image"])
                   .replace("gir4_sitesmeta", tag + "_meta")
                   .replace("gir4_sitestext", tag + "_text"))
        loc.extend([f' {tag}_meta:0 "§E本地站点目录    第 {i+1} / {len(sites)+1} 页§!"\n',
                    f' {tag}_text:0 "{site["name"]}\\n\\n点站名阅读，点左上角箭头返回目录。"\n',
                    f' {tag}_open:0 "进入{site["name"]}"\n'])
        body = header.replace("gir4_sites_prev", tag).replace("GIR4 page sites view 7", "GIINDEX " + key)
        body = body.replace("id = gir4.7\n", f"id = {page}\n")
        targets = [prev, page, "gir4.1", *[f"gir4.{n}" for n in range(1, 8)]]
        routes = iter(targets)
        if body.count("country_event = { id = gir4.") != len(targets):
            raise ValueError("unexpected navigation in gir4.7")
        body = re.sub(r"country_event = \{ id = gir4\.\d+ \}",
                      lambda _: "country_event = { id = " + next(routes) + " }", body)
        events.extend(["country_event = {\n", body,
                       option(tag + "_open", "gir4_open_272_593_11", site["entry"]),
                       option("gir4_prev", "gi_site_b", prev)])
        if i < len(sites):
            events.append(option("gir4_more", "gi_site_c", f"giindex.{i+1}"))
        events.append("}\n")
    files["interface/giindex.gui"] = "".join(gui) + "}\n"
    files["events/giindex.txt"] = "".join(events)
    files["localisation/simp_chinese/giindex_l_simp_chinese.yml"] = "".join(loc)
    return files


def build(base, output, folders):
    for p in folders:
        if output.resolve().is_relative_to(p.resolve()):
            raise ValueError("choose an output outside the site")
        if not (p / "descriptor.mod").is_file() or not p.with_suffix(".mod").is_file():
            raise ValueError(f"missing descriptor for {p}")
        if (p / "common/inline_scripts/gi").exists():
            raise ValueError("site must not override directory scripts")
    sites = [read_site(p) for p in folders]
    if len(set(k for k, _ in sites)) != len(sites):
        raise ValueError("duplicate site")
    pages = directory(base, sites) if sites else {}
    output.mkdir(parents=True)
    if not sites:
        return
    for folder, (key, _) in zip(folders, sites):
        with ZipFile(output / (key + ".zip"), "x", ZIP_DEFLATED) as z:
            z.write(folder.parent / (key + ".mod"), key + ".mod")
            for p in sorted(folder.rglob("*")):
                if p.is_file() and p != folder / "site.json":
                    if (p.suffix not in {".mod", ".gui", ".gfx", ".dds", ".txt", ".yml"}
                            or not p.resolve().is_relative_to(folder.resolve())):
                        raise ValueError(p)
                    z.write(p, p.relative_to(folder.parent).as_posix())
    desc = ('name="银河网 · 站点目录"\nsupported_version="4.6.*"\n'
            'dependencies={ "GalaxyInternet | 银河日常" }\n')
    with ZipFile(output / "giindex.zip", "x", ZIP_DEFLATED) as z:
        z.writestr("giindex.mod", desc + 'path="mod/giindex"\n')
        z.writestr("giindex/descriptor.mod", desc)
        for path, text in pages.items():
            z.writestr("giindex/" + path, text)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("sites", type=Path, nargs="*")
    args = parser.parse_args()
    build(args.base, args.output, args.sites)
