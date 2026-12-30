# SPDX-License-Identifier: MPL-2.0
"""Generate x64 tail jumps. Only the export ABI goes into the binary."""
import ctypes
from pathlib import Path
import pefile


def system_library(name):
    get = ctypes.windll.kernel32.GetSystemDirectoryW
    buf = ctypes.create_unicode_buffer(get(None, 0))
    if not 0 < get(buf, len(buf)) < len(buf):
        raise OSError("Cannot locate system directory")
    return Path(buf.value) / name


def main():
    symbols = pefile.PE(str(system_library("d3d9.dll"))).DIRECTORY_ENTRY_EXPORT.symbols
    defs = ["LIBRARY d3d9", "EXPORTS"]
    slots = ["EXTERN bind_system:PROC", ".data", "PUBLIC slots", "slots LABEL QWORD"]
    code = [".code"]
    lookup = []
    for i, symbol in enumerate(symbols):
        n = symbol.ordinal
        if symbol.name:
            name = symbol.name.decode("ascii")
            defs.append(f"{name}=jump{n} @{n}")
            lookup.append(f'"{name}",')
        else:
            defs.append(f"jump{n} @{n} NONAME")
            lookup.append(f"MAKEINTRESOURCEA({n}),")
        slots.append(f"slot{n} dq cold{n}")
        code.extend([f"PUBLIC jump{n}", f"jump{n}: jmp QWORD PTR [slot{n}]",
                     f"cold{n}: mov eax, {i}", "jmp cold"])
    # Preserve register arguments and leave stack arguments in the caller's frame.
    code.append("""cold PROC FRAME
    sub rsp, 88h
    .allocstack 88h
    .endprolog
    mov [rsp+20h], rcx
    mov [rsp+28h], rdx
    mov [rsp+30h], r8
    mov [rsp+38h], r9
    movdqu [rsp+40h], xmm0
    movdqu [rsp+50h], xmm1
    movdqu [rsp+60h], xmm2
    movdqu [rsp+70h], xmm3
    mov ecx, eax
    call bind_system
    mov rcx, [rsp+20h]
    mov rdx, [rsp+28h]
    mov r8, [rsp+30h]
    mov r9, [rsp+38h]
    movdqu xmm0, [rsp+40h]
    movdqu xmm1, [rsp+50h]
    movdqu xmm2, [rsp+60h]
    movdqu xmm3, [rsp+70h]
    add rsp, 88h
    jmp rax
cold ENDP
END""")
    for suffix, lines in [("asm", slots + code), ("def", defs), ("inc", lookup)]:
        Path("forward." + suffix).write_text("\n".join(lines) + "\n", encoding="ascii")


if __name__ == "__main__":
    main()
