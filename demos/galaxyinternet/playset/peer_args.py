# SPDX-License-Identifier: MIT
"""Build arguments for the standalone examples. No discovery or execution."""
import re
from build import CONTROLS, digest, merge, require

MAILBOX = "mis/mailbox.txt"


def peer_args(active, staged, peers, approved):
    """Use verified active mod_resources rows, staged Mod bytes and peer bytes.

    approved maps owner to (declaration path, declaration digest, peer digest).
    Supply approvals independently of the Mod and the generated review.
    """
    result, names, routes, seen = {}, {}, {}, set()
    letter = False
    for row in active:
        owner, files = row["folder"], row["files"]
        require(owner.casefold() not in seen, "duplicate owner")
        seen.add(owner.casefold())
        paths = {MAILBOX, CONTROLS}.intersection(files)
        if not paths:
            continue
        require(len(paths) == 1 and owner in peers, "expected one program per publisher")
        path = paths.pop()
        raw = staged[f"mod/{owner}/{path}"]
        require(digest(raw) == files[path] and
                approved.get(owner) == (path, digest(raw), digest(peers[owner])),
                f"{owner}: unapproved declaration or program")
        if path == MAILBOX:
            match = re.fullmatch(rb"channel=([a-z0-9_-]{1,48})\r?\npicture=GFX_[A-Za-z0-9_]{1,59}(?:\r?\n)?", raw)
            require(not letter and match, "duplicate or invalid mailbox")
            letter = True
            channels = [match[1].decode("ascii")]
        else:
            channels = merge(owner, raw, names, routes)
        result[owner] = [f"--channel={key}" for key in channels]
    require(set(peers) == set(result), "inactive program")
    require(sum(len(k) + len(v) + 2 for k, v in names.items()) <= 4096, "controls too large")
    return result
