# SPDX-License-Identifier: MIT
"""Create a fresh news edition of the sample site."""
from pathlib import Path
import re
import shutil
import sys

def edition(site, dest):
    here = Path(__file__).resolve().parent
    loc = Path("localisation/simp_chinese/gir4_l_simp_chinese.yml")
    text = (site / loc).read_text(encoding="utf-8-sig")
    values = {
        "sample": "本国政策    本局快讯",
        "p0name": "银河新闻", "p0by": "§L外交政策组§!", "p0time": "§L本国§!",
        "p0body": "正在等候本地通讯社来稿。",
        "p0like": "—", "p0reply": "—", "p0share": "—",
        "p0read": "§E刷新快讯§!",
    }
    for key, value in values.items():
        text, count = re.subn(f" gir4_{key}:0 .*", f' gir4_{key}:0 "{value}"', text)
        if count != 1:
            raise ValueError(key)
    events = Path("events/gir4.txt")
    script = (site / events).read_text(encoding="utf-8-sig")
    target = 'name = gir4_p0read custom_gui = "gir4_text_713_393_13" hidden_effect = { country_event = { id = gir4.9 }'
    if target not in script or dest.resolve().is_relative_to(site.resolve()):
        raise ValueError("expected the sample site and a separate destination")
    script = script.replace(target, target.replace("country_event = { id = gir4.9 }",
                            "gir4_refresh_lin = yes country_event = { id = gir4.1 }"), 1)
    shutil.copytree(site, dest)
    (dest / loc).write_text(text, encoding="utf-8-sig", newline="\n")
    (dest / events).write_text(script, encoding="utf-8", newline="\n")
    (dest / "mis/controls.txt").write_bytes(b"gir4_p0body=news.contact\n")
    (dest / "common/scripted_effects/lin.txt").write_bytes(
        b'gir4_refresh_lin = { mis_refresh_text = { channel = "news.contact" } }\n')
    for folder, name in (("common/scripted_loc", "gi_country.txt"), ("common/decisions", "gi_open.txt"),
                         ("localisation/simp_chinese", "gi_open_l_simp_chinese.yml")):
        (dest / folder).mkdir(parents=True, exist_ok=True)
        shutil.copyfile(here / name, dest / folder / name)
    shutil.copyfile(here / "gi_news.txt", dest / "events/gi_news.txt")
    shutil.copyfile(here / "contact.txt", dest / "common/on_actions/contact.txt")

if __name__ == "__main__":
    edition(*map(Path, sys.argv[1:]))
