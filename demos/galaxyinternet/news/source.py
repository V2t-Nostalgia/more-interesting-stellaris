# SPDX-License-Identifier: MIT
"""Filter only native log effects emitted by our single-player event."""
import re
import sys
import time
from pathlib import Path

ROW = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"events/gi_news\.txt line: [0-9]+\. GI_NEWS (cautious|proactive)\r?\n"
)

def first(stream):
    for row in stream:
        match = ROW.fullmatch(row)
        if match:
            date, policy = match.groups()
            return policy + b" " + date + b"\n"

def export(log, dest):
    with log.open("rb") as stream:
        fact = first(stream)
    if fact:
        tmp = dest.with_suffix(".tmp")
        with tmp.open("xb") as out:
            out.write(fact)
        tmp.rename(dest)
        return True
    return False

if __name__ == "__main__":
    log, box = map(Path, sys.argv[1:])
    while not export(log, box / "contact.fact"):
        time.sleep(.5)
