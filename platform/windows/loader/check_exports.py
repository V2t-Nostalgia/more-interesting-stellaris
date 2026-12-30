# SPDX-License-Identifier: MPL-2.0
"""Compare the complete export surface and resolved addresses on the build host."""

import ctypes
import sys
from ctypes import wintypes
from pathlib import Path

import pefile
from exports import system_library


def symbols(path):
    return {
        (x.ordinal, x.name) for x in pefile.PE(str(path)).DIRECTORY_ENTRY_EXPORT.symbols
    }


def check(path):
    source = system_library(path.name)
    expected = symbols(source)
    if symbols(path) != expected:
        raise ValueError("name or ordinal mismatch")

    proxy = ctypes.WinDLL(str(path))
    # Exercise the cold path before inspecting every x64 jmp [rip+disp32].
    proxy.D3DPERF_GetStatus()
    library = ctypes.WinDLL(str(source))
    if proxy._handle == library._handle:
        raise ValueError("test needs two distinct modules")
    resolve = ctypes.windll.kernel32.GetProcAddress
    resolve.argtypes = [wintypes.HMODULE, ctypes.c_void_p]
    resolve.restype = ctypes.c_void_p
    for ordinal, name in sorted(expected):
        stub = resolve(proxy._handle, ordinal)
        if not stub or ctypes.string_at(stub, 2) != b"\xff\x25":
            raise ValueError(f"unexpected stub {ordinal}")
        slot = stub + 6 + ctypes.c_int32.from_address(stub + 2).value
        print(ordinal, name, hex(ctypes.c_void_p.from_address(slot).value or 0))
        target = resolve(library._handle, ordinal)
        if not target or ctypes.c_void_p.from_address(slot).value != target:
            raise ValueError(f"ordinal {ordinal}")
        if name and (
            resolve(proxy._handle, name) != stub
            or resolve(library._handle, name) != target
        ):
            raise ValueError(name)
    print(f"{len(expected)} ordinals, {sum(bool(x[1]) for x in expected)} names")


if __name__ == "__main__":
    check(Path(sys.argv[1]).resolve())
