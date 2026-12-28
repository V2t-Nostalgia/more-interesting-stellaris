# SPDX-License-Identifier: MIT
"""Turn one Lua callback into an isolated fleet survey example and a review request."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
import shutil
import tempfile

HERE = Path(__file__).resolve().parent
PACKS = HERE.parent / "fleet-packs"


def render(name, body):
    spec = dict(folder=name, publisher="mis_lua.dll", entry="mis/main.lua",
                scope="fleet", action=name + "_survey",
                trigger=name + "_can_chart", effect=name + "_chart")
    first = body.partition("\n")[0]
    if re.match(r"--\s*@action\b", first):
        match = re.fullmatch(r"--\s*@action\s+([a-z][a-z0-9_]{0,62})\s*", first)
        if not match or match[1] in (spec["trigger"], spec["effect"]):
            raise ValueError("expected a distinct action, e.g. -- @action reef_scan")
        spec["action"] = match[1]
        if not body.partition("\n")[2].strip():
            raise ValueError("missing callback body")
    lua = f"""return {{
    action = "{spec['action']}",
    trigger = "{spec['trigger']}",
    effect = "{spec['effect']}",
    execute = function(fleet, rules)
{body}
    end
}}
"""
    if not body.strip() or "\0" in body or len(lua.encode()) > 65536:
        raise ValueError("need nonempty Lua text, at most 64 KiB including wrapper")
    files = {
        "descriptor.mod": f'name="Fleet Survey {name}"\nsupported_version="4.6.*"\n',
        spec["entry"]: lua,
        f"common/on_actions/{name}.txt": (
            f"on_single_player_save_game_load = {{ events = {{ {name}.1 }} }}\n"
            f"on_monthly_pulse = {{ events = {{ {name}.975 }} }}\non_{name}_dispatch = {{ events = {{ {name}.1 }} }}\n"),
        f"common/scripted_triggers/{name}.txt": f"""{spec['trigger']} = {{
    has_fleet_flag = {name}_assigned
    NOT = {{ has_fleet_flag = {name}_charted }}
}}
""",
        f"common/scripted_effects/{name}.txt": f"""{spec['effect']} = {{
    set_fleet_flag = {name}_charted
    change_variable = {{ which = {name}_charts value = 1 }}
    log = "{name} charted"
}}

{spec['action']} = {{ log = "{name} fallback" }}
""",
        f"events/{name}.txt": f"""namespace = {name}
event = {{
    id = {name}.1
    is_triggered_only = yes
    hide_window = yes
    immediate = {{
        every_country = {{
            limit = {{ is_ai = no NOT = {{ has_country_flag = {name}_started }} }}
            random_owned_fleet = {{
                limit = {{ is_mobile = yes }}
                set_fleet_flag = {name}_assigned
                log = "{name} assigned [This.GetName]"
                {spec['action']} = yes
                if = {{
                    limit = {{ has_fleet_flag = {name}_charted }}
                    log = "{name} confirmed [This.GetName] [This.{name}_charts]"
                }}
                owner = {{ set_country_flag = {name}_started }}
            }}
        }}
    }}
}}

event = {{
    id = {name}.975
    hide_window = yes
    is_triggered_only = yes
    trigger = {{
        is_multiplayer = yes
        any_country = {{ is_ai = no NOT = {{ has_country_flag = {name}_started }} }}
    }}
    immediate = {{ fire_on_action = {{ on_action = on_{name}_dispatch }} }}
}}
""",
    }
    return spec, files


def prepare(source):
    name = source.stem
    if (source.name != name + ".lua" or not re.fullmatch("[a-z][a-z0-9_]{2,31}", name)
            or name in {"hello", "con", "prn", "aux", "nul"}
            or re.fullmatch("(com|lpt)[0-9]", name)):
        raise ValueError("use a unique lowercase identifier (3-32 characters) + .lua")
    body = source.read_text(encoding="utf-8-sig").rstrip()
    spec, files = render(name, body)
    return spec, files, body


def write_files(folder, files):
    for path, text in files.items():
        target = folder / path
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as f:
            f.write(text.encode())


def submission(source):
    spec, files, body = prepare(source)
    return {source.name: body + "\n",
            "pending.json": json.dumps(spec, indent=2) + "\n",
            **{source.stem + "/" + k: v for k, v in files.items()}}


def create(source, output):
    spec, files, _ = prepare(source)
    name = source.stem
    loader = importlib.util.spec_from_file_location("stage", PACKS / "stage.py")
    stage = importlib.util.module_from_spec(loader)
    loader.loader.exec_module(stage)
    output.mkdir(parents=True, exist_ok=False)
    with tempfile.TemporaryDirectory(dir=output) as tmp:
        examples = Path(tmp)
        write_files(examples / name, files)
        shutil.copytree(HERE.parents[3] / "examples/hello/mod", examples / "hello")
        stage.install(examples, output / "userdir", ["hello", name])
    (output / "pending.json").write_bytes((json.dumps(spec, indent=2) + "\n").encode())
    print("Review before registration:", output / "pending.json", output / "userdir/mod")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--submit", action="store_true",
                        help="write a portable review folder without Hello or userdir")
    args = parser.parse_args()
    if args.submit:
        files = submission(args.source)
        args.output.mkdir(parents=True, exist_ok=False)
        write_files(args.output, files)
        print("Pending review:", args.output / "pending.json")
    else:
        create(args.source, args.output.resolve())
