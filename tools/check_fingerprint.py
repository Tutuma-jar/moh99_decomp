#!/usr/bin/env python3
"""Comprueba la huella SHA-256 del ejecutable original antes de cualquier paso del build.

Uso: python3 tools/check_fingerprint.py <exe> [--stamp <ruta>]

<exe> es la clave de config/units.json (p. ej. slus_009.74). Sale con 10 si el archivo falta o
su SHA-256 no coincide con config/checksums.sha256 (FR-001/FR-002). Con --stamp, escribe el
sello si todo va bien y lo borra si falla, para que ninja no continúe.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402


def check(exe: str, units: dict | None = None, root: Path = common.ROOT,
          checksums: Path = common.CHECKSUMS_SHA256) -> tuple[bool, str]:
    units = units if units is not None else common.load_units()
    try:
        target = units["executables"][exe]["target"]
    except KeyError:
        return False, f"'{exe}' no está en config/units.json"
    expected = common.read_checksums(checksums).get(target)
    if expected is None:
        return False, f"no hay SHA-256 para {target} en {checksums.name}"
    path = root / target
    if not path.is_file():
        return False, (f"no existe {target}. Pon tu copia del juego en disc/ "
                       f"(ver README, \"Preparar tu copia del juego\").")
    got = common.file_hash(path, "sha256")
    if got != expected:
        return False, (f"la huella de {target} no coincide: no es la versión objetivo "
                       f"(otra región, revisión o archivo dañado).\n"
                       f"  esperado: {expected}\n  obtenido: {got}")
    return True, f"huella OK {target} sha256={got}"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("exe")
    ap.add_argument("--stamp", type=Path)
    args = ap.parse_args()
    ok, msg = check(args.exe)
    if args.stamp:
        if ok:
            args.stamp.parent.mkdir(parents=True, exist_ok=True)
            args.stamp.write_text(msg + "\n", encoding="utf-8")
        elif args.stamp.exists():
            args.stamp.unlink()
    if not ok:
        print(f"ERROR: {msg}", file=sys.stderr)
        return common.EXIT_FINGERPRINT
    print(msg)
    return 0


if __name__ == "__main__":
    sys.exit(main())
