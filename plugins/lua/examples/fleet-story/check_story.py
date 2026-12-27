# SPDX-License-Identifier: MIT
"""Check one fresh fleet-story run against game.log and a zipped Stellaris save."""
import argparse
from pathlib import Path
import re
import zipfile

def require(ok, reason):
    if not ok:
        raise ValueError(reason)

def check(log, state, expected):
    section = re.search(r"(?ms)^fleet=\n\{\n(.*?)^\}$", state)
    require(section, "expected a text gamestate with a fleet section")
    fleets = re.findall(r"(?ms)^\t(\d+)=\n\t\{\n(.*?)^\t\}$", section[1])
    require(fleets, "no fleet records")
    result = {}
    for name, outcome in expected:
        require(re.fullmatch("[a-z][a-z0-9_]{2,31}", name), f"invalid folder {name}")
        require(name not in result, f"duplicate expectation for {name}")
        events = re.findall(r"(?m)(?<!\w)" + name + r" (assigned|charted|confirmed|fallback)\b", log)
        want = {"chart": ["assigned", "charted", "confirmed"], "hold": ["assigned"], "absent": []}
        require(events == want[outcome], f"{name} log {events}, expected {want[outcome]}")
        def values(key):
            pattern = r"(?m)^\s*" + name + "_" + key + r"=([^\s]+)"
            return [(number, value) for number, body in fleets for value in re.findall(pattern, body)]
        assigned = values("assigned")
        marked = values("charted")
        counts = values("charts")
        require(len(assigned) == int(outcome != "absent"), f"{name} assignments {assigned}")
        fleet = assigned[0][0] if assigned else None
        if outcome == "chart":
            require([k for k, _ in marked] == [fleet] and counts == [(fleet, "1")],
                    f"{name} expected one chart on fleet {fleet}, found {marked} {counts}")
        else:
            require(not marked and not counts, f"{name} unexpected chart {marked} {counts}")
        result[name] = (outcome, fleet)
    return result

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("save", type=Path)
    parser.add_argument("--expect", nargs=2, action="append", metavar=("FOLDER", "OUTCOME"),
                        required=True, help="one of chart, hold, absent")
    args = parser.parse_args()
    try:
        for _, outcome in args.expect:
            require(outcome in ("chart", "hold", "absent"), "expected chart, hold or absent")
        with zipfile.ZipFile(args.save) as archive:
            state = archive.read("gamestate").decode("utf8").replace("\r\n", "\n")
        result = check(args.log.read_text(encoding="utf-8-sig"), state, args.expect)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        parser.error(str(error))
    for name, (outcome, fleet) in result.items():
        print(name, outcome, "fleet", fleet or "-")
