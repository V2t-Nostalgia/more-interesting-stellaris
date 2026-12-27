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
        (dll.parent / "main.lua").write_bytes(source)
        pair = ("watch_record", "watch_changed") if watch else ("relay_send", "relay_matches")
        p = subprocess.run([build / "probe.exe", dll, *pair, result],
                           capture_output=True, timeout=5)
        out = (p.stdout + p.stderr).decode(errors="replace")
        if p.returncode != 0 or marker not in out:
            raise RuntimeError((p.returncode, out))
        print(out.strip())
        if hashlib.sha256(dll.read_bytes()).hexdigest() != digest:
            raise RuntimeError("DLL changed")

    relay = (root / "examples/relay/main.lua").read_bytes()
    run(relay, "1")
    run((root / "examples/watch/main.lua").read_bytes(), "0", watch=True)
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
