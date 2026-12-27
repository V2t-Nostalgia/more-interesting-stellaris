# SPDX-License-Identifier: MIT
"""Make a standalone edition from the bundled lantern example. No peer is run."""
import argparse
from pathlib import Path
import shutil

HERE = Path(__file__).resolve().parent


def build(out, source):
    if out.resolve().is_relative_to(HERE):
        raise ValueError("choose an output outside lantern")
    out.mkdir(parents=True)
    shutil.copytree(HERE / "mod", out / "mod")
    site = out / "mod/lantern"
    events = site / "events/lantern.txt"
    layout = site / "interface/lantern.gui"
    local = site / "localisation/simp_chinese/lantern_l_simp_chinese.yml"
    script = events.read_text("utf8")
    gui = layout.read_text("utf8")
    loc = local.read_text("utf8")
    if source == "policy":
        # Only read the player's own public policy when the reader clicks.
        script = script.replace('name = lantern_reply custom_gui',
                                'name = lantern_reply trigger = { has_policy_flag = first_contact_cautious } custom_gui')
        loc = loc.replace("查看回音", "谨慎协议下的回音").replace(
            "认领时请哼出下一句。", "认领时请哼出下一句。仅在本国采用谨慎首次接触协议时开放回音。")
    elif source in ("peer", "news"):
        # Change the letter only. Keep a readable offline body.
        external = source == "peer"
        control = "lantern_note" if external else "gir4_newstext"
        channel = "lantern.letters" if external else "news.contact"
        gui = gui.replace('name = "lantern_note"', f'name = "{control}"')
        before, letter = script.split("    id = lantern.2\n")
        letter = letter.replace("hidden_effect = { country_event = { id = lantern.2",
                                'hidden_effect = { mis_refresh_text = { channel = "' +
                                channel + '" } country_event = { id = lantern.2')
        script = before + "    id = lantern.2\n" + letter
        loc = loc.replace("值夜员回信      ·      已认领", "读者来信" if external else "银河通讯社    /    首次接触")
        loc = loc.replace("查看回音", "读者来信" if external else "通讯社来稿")
        loc = "\n".join(' lantern_note:0 "暂无来稿。可点顶部圆箭头取稿。"' if line.startswith(
            " lantern_note:") else line for line in loc.splitlines()) + "\n"
        if external:
            (site / "mis").mkdir()
            (site / "mis/controls.txt").write_bytes(f"{control}={channel}\n".encode())
            peer = (HERE.parent / "tideport/responder.py").read_text("utf8")
            head, tail = peer.split("BULLETINS = [")
            _, rest = tail.split("\n]", 1)
            text = head.replace("tideport.arrivals", channel) + '''BULLETINS = [
    ("领航员来信", "那是我家的茶壶。请替我留到下一班船。"),
    ("值夜员回信", "茶壶已归还。今夜的候船室很安静。"),
]''' + rest
            (out / "responder.py").write_bytes(text.encode())
    events.write_bytes(script.encode())
    layout.write_bytes(gui.encode())
    local.write_bytes(loc.encode())


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", choices=["static", "policy", "peer", "news"])
    cli.add_argument("out", type=Path)
    args = cli.parse_args()
    build(args.out, args.source)
