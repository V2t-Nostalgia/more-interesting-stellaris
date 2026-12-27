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
        "galaxyinternet", "northpost", "starletter", "tideport", "giindex", "gir4", "givisits", "gistars"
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


def sidebar():
    return (option("gi_visits", "gi_visits", "givisits.1")
            + option("gi_stars", "gi_stars", "gistars.1"))


def button(key, x, y):
    return f"""    containerWindowType = {{
        name = "{key}"
        position = {{ x = 0 y = 0 }}
        size = {{ width = 1120 height = 1 }}
        moveable = no
        buttonType = {{
            name = "option_button"
            quadTextureSprite = "GFX_gir4_open"
            position = {{ x = {x} y = {y} }}
            font = "cg_16b"
            text = "OPTION_TEXT"
        }}
        OverlappingElementsBoxType = {{ name = "trigger_icons" position = {{ x = {x} y = {y} }} size = {{ x = 18 y = 18 }} }}
        OverlappingElementsBoxType = {{ name = "effect_icons" position = {{ x = {x+164} y = {y} }} size = {{ x = 18 y = 18 }} format = right }}
    }}
"""


def visit(key, site, label, gui, condition=""):
    return (f'option = {{ name = {label} custom_gui = "{gui}" {condition}'
            f'hidden_effect = {{ set_country_flag = gi_seen_{key} '
            f'country_event = {{ id = {site["entry"]} }} }} }}\n')


def bookmark(key, entry):
    flag = "gi_star_" + key
    return (f'option = {{ name = gi_add custom_gui = "gi_mark" '
            f'trigger = {{ NOT = {{ has_country_flag = {flag} }} }} '
            f'hidden_effect = {{ set_country_flag = {flag} country_event = {{ id = {entry} }} }} }}\n'
            f'option = {{ name = gi_remove custom_gui = "gi_mark" '
            f'trigger = {{ has_country_flag = {flag} }} '
            f'hidden_effect = {{ remove_country_flag = {flag} country_event = {{ id = {entry} }} }} }}\n')


def frame(header, tag, marker, page, prev):
    body = header.replace("gir4_sites_prev", tag).replace("GIR4 page sites view 7", "GIINDEX " + marker)
    body = body.replace("id = gir4.7\n", f"id = {page}\n")
    targets = [prev, page, "gir4.1", *[f"gir4.{n}" for n in range(1, 8)]]
    routes = iter(targets)
    if body.count("country_event = { id = gir4.") != len(targets):
        raise ValueError("unexpected navigation in gir4.7")
    return re.sub(r"country_event = \{ id = gir4\.\d+ \}",
                  lambda _: "country_event = { id = " + next(routes) + " }", body)


def library(layout, header, sites, gui, loc, mode, title, flag):
    # Reuse the three existing directory buttons. Inactive entries have no button.
    namespace = "gi" + mode
    events = [f"namespace = {namespace}\n"]
    buttons = ("gir4_open_272_593_11", "gi_site_b", "gi_site_c")
    pages = (len(sites) + len(buttons) - 1) // len(buttons)
    for n in range(1, pages + 1):
        tag = f"{namespace}_{n}"
        page = f"{namespace}.{n}"
        prev = f"{namespace}.{n-1}" if n > 1 else "gir4.7"
        gui.append(layout.replace("gir4_sites_prev", tag)
                   .replace("gir4_sitestitle", namespace)
                   .replace("gir4_sitesmeta", tag + "_meta")
                   .replace("gir4_sitestext", tag + "_text"))
        loc.extend([f' {tag}_meta:0 "§E扩展站点    第 {n} / {pages} 页§!"\n',
                    f' {tag}_text:0 "下方显示本页{title}的网站。点击站名重新访问。游览其他网站请点左侧「发现网站」。"\n'])
        events.extend(["country_event = {\n", frame(header, tag, page, page, prev)])
        for (key, site), control in zip(sites[(n-1)*len(buttons):], buttons):
            condition = f"trigger = {{ has_country_flag = gi_{flag}_{key} }} "
            events.append(visit(key, site, "giindex_" + key + "_name", control, condition))
        if n < pages:
            events.append(option("gir4_more", "gi_more", f"{namespace}.{n+1}"))
        events.extend([sidebar(), "}\n"])
    return "".join(events)


def directory(base, sites):
    layout, header = templates(base)
    files = {"common/inline_scripts/gi/more.txt": option("gir4_more", "gi_more", "giindex.1") + sidebar()}
    gui = ["guiTypes = {\n"]
    events = ["namespace = giindex\n"]
    loc = ["\ufeffl_simp_chinese:\n"]
    gui.extend([button("gi_visits", 20, 455), button("gi_stars", 20, 507),
                button("gi_mark", 486, 590)])
    loc.extend([' gi_visits:0 "浏览历史"\n', ' gi_stars:0 "网站收藏"\n',
                ' givisits:0 "浏览历史"\n', ' gistars:0 "网站收藏"\n',
                ' gi_add:0 "收藏网站"\n', ' gi_remove:0 "取消收藏"\n'])
    for i, (key, site) in enumerate(sites, 1):
        page = f"giindex.{i}"
        prev = f"giindex.{i-1}" if i > 1 else "gir4.7"
        tag = "giindex_" + key
        files[f"common/inline_scripts/gi/return_{key}.txt"] = option(
            "gir4_back", "gir4_back_276_13_1", page) + bookmark(key, site["entry"]) + sidebar()
        gui.append(layout.replace("gir4_sites_prev", tag)
                   .replace("GFX_gir4_media6", site["image"])
                   .replace("gir4_sitesmeta", tag + "_meta")
                   .replace("gir4_sitestext", tag + "_text"))
        loc.extend([f' {tag}_meta:0 "§E本地站点目录    第 {i+1} / {len(sites)+1} 页§!"\n',
                    f' {tag}_text:0 "{site["name"]}\\n\\n点站名阅读，点左上角箭头返回目录。"\n',
                    f' {tag}_open:0 "进入{site["name"]}"\n'])
        loc.append(f' {tag}_name:0 "{site["name"]}"\n')
        events.extend(["country_event = {\n", frame(header, tag, key, page, prev),
                       visit(key, site, tag + "_open", "gir4_open_272_593_11"),
                       option("gir4_prev", "gi_site_b", prev)])
        if i < len(sites):
            events.append(option("gir4_more", "gi_site_c", f"giindex.{i+1}"))
        events.extend([sidebar(), "}\n"])
    for mode, title, flag in (("visits", "访问过", "seen"), ("stars", "已收藏", "star")):
        files[f"events/gi{mode}.txt"] = library(layout, header, sites, gui, loc, mode, title, flag)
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
