# SPDX-License-Identifier: MIT
"""Filter only native log effects emitted by our country event."""
import re
import sys
import time
from pathlib import Path

ROW = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"events/gi_news\.txt line: [0-9]+\. GI_NEWS (cautious|proactive) country=([0-9a-f]{8})\r?\n"
)

def domestic(match, country):
    return (match is not None and type(country) is int and 0 <= country < 0xffffffff
            and int(match.groups()[-1], 16) == country)

def first(stream, country):
    for row in stream:
        match = ROW.fullmatch(row)
        if domestic(match, country):
            date, policy, _ = match.groups()
            return policy + b" " + date + b"\n"

def export(log, dest, country):
    with log.open("rb") as stream:
        fact = first(stream, country)
    if fact:
        tmp = dest.with_suffix(".tmp")
        with tmp.open("xb") as out:
            out.write(f"{country:08x} ".encode() + fact)
        tmp.rename(dest)
        return True
    return False

if __name__ == "__main__":
    log, box = map(Path, sys.argv[1:3])
    while not export(log, box / "contact.fact", int(sys.argv[3])):
        time.sleep(.5)
