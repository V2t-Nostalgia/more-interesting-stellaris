# SPDX-License-Identifier: MIT
"""Run against a trusted build directory, never overwrite a deployed mod."""
from pathlib import Path
import hashlib
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent
build = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(dir=build) as work:
    dll = Path(work) / "mis_lua.dll"
    shutil.copyfile(build / dll.name, dll)
    digest = hashlib.sha256(dll.read_bytes()).hexdigest()
    print(digest)

    def run(source, result, marker="", watch=False):
        pair = ("watch_record", "watch_changed") if watch else ("relay_send", "relay_matches")
        p = subprocess.run([build / "probe.exe", dll, *pair, result],
                           input=source, capture_output=True, timeout=5)
        out = (p.stdout + p.stderr).decode(errors="replace")
        if p.returncode != 0 or marker not in out:
            raise RuntimeError((p.returncode, out))
        print(out.strip())
        if hashlib.sha256(dll.read_bytes()).hexdigest() != digest:
            raise RuntimeError("DLL changed")

    relay = (root / "examples/relay/mis/main.lua").read_bytes()
    run(relay, "1")
    run((root / "examples/watch/mis/main.lua").read_bytes(), "0", watch=True)
    run(relay.replace(b"last ==", b"last ~="), "0")
    run(b"return (", "reject", "main.lua:1:")
    run(b"\x1bLua", "reject", "binary")
    run(b"while true do end", "reject", "instruction limit")
    run(b"local a='x' for i=1,25 do a=a..a end", "reject", "memory")
    run(relay.replace(b"relay_matches", b"relay_send"), "reject", "duplicate word")
    run(relay.replace(b"return last", b"return os.time() and last"), "error", "main.lua:7:")
    run(relay.replace(b"return last", b"return 1 or last"), "error", "boolean")
    run(relay.replace(b"return kind", b"leak = true return kind").replace(
        b"return last", b"return not leak and last"), "1")
    run(b"if io or os or require or package or debug or load or loadfile or dofile or "
        b"math or coroutine or mis or _G then denied() end\n" + relay, "1")
    print("PASS Lua checks")
    def fleet(source, tests, outcome, policy="convoy", scenario="ok"):
        subprocess.run([build / "fleet_probe.exe", dll, str(tests), outcome, policy, scenario],
                       input=source, check=True, timeout=5)
        if hashlib.sha256(dll.read_bytes()).hexdigest() != digest:
            raise RuntimeError("DLL changed")

    normal = (root / "examples/convoy/mis/main.lua").read_bytes()
    fleet(normal, 3, "1")
    fleet(normal.replace(b") then", b") and false then"), 3, "0")
    fleet(normal.replace(b"if fleet:test", b"if false and fleet:test"), 0, "0")
    fleet(normal, 3, "expired")
    fleet(normal.replace(b"rules.trigger", b"rules.effect"), 0, "error")
    fleet(normal.replace(b"fleet:test(rules.trigger)", b"true"), 0, "error")
    fleet(normal.replace(b"fleet:run(rules.effect)", b"fleet:run(rules.effect) missing()"), 3, "error")
    fleet(normal.replace(b"fleet:run(rules.effect)", b"fleet:run(rules.effect) fleet:run(rules.effect)"), 3, "error")
    fleet(b"if token or io or os or debug or load or require or mis or arg or package then fail() end\n" + normal, 3, "1")
    academy = (root / "examples/academy/mis/main.lua").read_bytes()
    fleet(academy, 4, "2", "academy")
    fleet(academy.replace(b") then", b") and false then"), 4, "0", "academy")
    fleet(academy, 1, "reject")
    fleet(normal, 1, "reject", "academy")
    fleet(normal.replace(b"convoy_grant", b"academy_lesson"), 2, "reject")
    fleet(normal.replace(b"convoy_resupply", b"other_action"), 2, "reject")
    for bad in (b"free = yes", b"123", b"convoy_grant", b"x"*64, b"x\x00y"):
        fleet(normal.replace(b"convoy_eligible", bad), 0, "reject")
    fleet(b"return function() end", 0, "reject")
    print("PASS fleet checks")
    # A valid legacy neighbor must not rescue an absent or invalid snapshot.
    (dll.parent / "main.lua").write_bytes(academy)
    for scenario in ("no-slot", "no-run", "missing", "silent", "twice", "revoked"):
        fleet(academy, 0, "reject", "academy", scenario)
    fleet(b"", 0, "reject", "academy")
    fleet(academy.ljust(65536), 4, "2", "academy")
    fleet(academy.ljust(65537), 0, "reject", "academy")
    print("PASS snapshot checks")
