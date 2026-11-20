#!/usr/bin/env python3
# Prüft, ob jedes Symbol, das printercontrol.dll importiert, in den DLLs der Veyon-Installation
# vorhanden ist (veyon-core.dll, Qt6*.dll, libstdc++-6.dll, ...). Systembibliotheken von
# Windows (KERNEL32, ADVAPI32, msvcrt) werden nur aufgelistet.
#
# Copyright (c) 2026 Julian Rahn [mcjura03]
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Aufruf: check-dll-imports.py <plugin.dll> <entpackter-veyon-installer-ordner>

import os
import re
import subprocess
import sys

OBJDUMP = "x86_64-w64-mingw32-objdump"


def dump(path: str) -> str:
    return subprocess.run([OBJDUMP, "-p", path], capture_output=True, text=True, check=True).stdout


def imports(dll: str) -> dict:
    result, current = {}, None
    for line in dump(dll).splitlines():
        m = re.match(r"\s*DLL Name: (\S+)", line)
        if m:
            current = m.group(1)
            result[current] = []
            continue
        m = re.match(r"\s+[0-9a-f]+\s+\d+\s+(\S+)$", line)
        if current and m:
            result[current].append(m.group(1))
    return result


def exports(dll: str) -> set:
    text = dump(dll)
    if "[Ordinal/Name Pointer] Table" not in text:
        return set()
    return set(re.findall(r"\]\s+(\S+)", text.split("[Ordinal/Name Pointer] Table", 1)[1]))


def main() -> int:
    plugin, veyon_dir = sys.argv[1], sys.argv[2]
    ok = True
    for name, symbols in imports(plugin).items():
        path = os.path.join(veyon_dir, name)
        if not os.path.exists(path):
            print(f"  {name:20} {len(symbols):3} Symbole (Windows-Systembibliothek)")
            continue
        missing = [s for s in symbols if s not in exports(path)]
        ok &= not missing
        print(f"  {name:20} {len(symbols):3} Symbole, fehlend: {len(missing)}")
        for symbol in missing:
            print(f"      {symbol}")
    print("Importprüfung:", "OK" if ok else "FEHLER")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
