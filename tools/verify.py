#!/usr/bin/env python3
"""Comprueba que el ejecutable reconstruido es idéntico al original (SHA-1).

Uso: python3 tools/verify.py <exe> [--built <ruta>] [--map <ruta>]

Compara el SHA-1 del build con config/checksums.sha1. Si no coincide, sale con 11 e indica el
primer desplazamiento distinto y, si hay mapa del enlazador, el símbolo que lo contiene. Para
eso lee el original de disc/ (solo en local; nunca en CI).
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402

HEADER_SIZE = 0x800


def symbol_at(map_path: Path, vram: int) -> str | None:
    """Busca en el mapa de GNU ld el símbolo con la mayor dirección <= vram."""
    if not map_path.is_file():
        return None
    best: tuple[int, str] | None = None
    pat = re.compile(r"^\s+0x([0-9a-fA-F]{8,16})\s+([A-Za-z_.$][\w.$]*)\s*$")
    for line in map_path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = pat.match(line)
        if not m:
            continue
        addr = int(m.group(1), 16) & 0xFFFFFFFF
        if addr <= vram and (best is None or addr >= best[0]):
            best = (addr, m.group(2))
    return f"{best[1]}+0x{vram - best[0]:X}" if best else None


def first_segment_vram(exe: dict) -> int:
    import yaml
    with open(common.ROOT / exe["splat"], encoding="utf-8") as f:
        segs = yaml.safe_load(f)["segments"]
    return next(int(s["vram"]) for s in segs if isinstance(s, dict) and "vram" in s)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("exe")
    ap.add_argument("--built", type=Path)
    ap.add_argument("--map", type=Path)
    args = ap.parse_args()

    units = common.load_units()
    exe = units["executables"][args.exe]
    target = exe["target"]
    built = args.built or (common.BUILD / Path(target).name)
    if not built.is_file():
        return common.die(f"no existe {built}", common.EXIT_SHA1)
    expected = common.read_checksums(common.CHECKSUMS_SHA1)[target]
    got = common.file_hash(built, "sha1")
    rel = built.relative_to(common.ROOT) if built.is_absolute() else built
    if got == expected:
        print(f"OK {rel} sha1={got}")
        return 0

    msg = [f"{rel} NO es idéntico al original", f"  esperado: {expected}", f"  obtenido: {got}"]
    orig_path = common.ROOT / target
    if orig_path.is_file():
        a = orig_path.read_bytes()
        b = built.read_bytes()
        if len(a) != len(b):
            msg.append(f"  tamaño: original 0x{len(a):X}, build 0x{len(b):X}")
        n = min(len(a), len(b))
        off = next((i for i in range(n) if a[i] != b[i]), n)
        msg.append(f"  primer byte distinto: desplazamiento 0x{off:X}")
        vram = None
        if a.startswith(b"PS-X EXE"):
            if off >= HEADER_SIZE:
                text_vram = int.from_bytes(a[0x18:0x1C], "little")  # cabecera PS-X EXE
                vram = text_vram + off - HEADER_SIZE
        else:  # overlay sin cabecera: el vram del primer segmento de su yaml
            vram = first_segment_vram(exe) + off
        if vram is not None:
            sym = symbol_at(args.map, vram) if args.map else None
            msg.append(f"  dirección 0x{vram:08X}" + (f" ({sym})" if sym else ""))
    print("ERROR: " + "\n".join(msg), file=sys.stderr)
    return common.EXIT_SHA1


if __name__ == "__main__":
    sys.exit(main())
