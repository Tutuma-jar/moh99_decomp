"""Utilidades compartidas por los scripts de tools/.

Ningún script de tools/ escribe bytes del juego fuera de directorios ignorados por git
(asm/, assets/, build/, expected/).
"""

from __future__ import annotations

import hashlib
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config"
UNITS_JSON = CONFIG / "units.json"
UNITS_SCHEMA = CONFIG / "units.schema.json"
CHECKSUMS_SHA1 = CONFIG / "checksums.sha1"
CHECKSUMS_SHA256 = CONFIG / "checksums.sha256"
BUILD = ROOT / "build"
VENV_PYTHON = ROOT / ".venv" / "bin" / "python"

# Códigos de salida
EXIT_RECIPE = 1
EXIT_FINGERPRINT = 10
EXIT_SHA1 = 11
EXIT_CODE_DIFF = 12
EXIT_HYGIENE = 13
EXIT_STATUS_STALE = 14


def ensure_venv() -> None:
    """Re-ejecuta el script con el Python de .venv si no se está usando ya."""
    if VENV_PYTHON.exists() and Path(sys.prefix).resolve() != (ROOT / ".venv").resolve():
        os.execv(str(VENV_PYTHON), [str(VENV_PYTHON), *sys.argv])


def file_hash(path: Path, algo: str) -> str:
    h = hashlib.new(algo)
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def read_checksums(path: Path) -> dict[str, str]:
    """Lee un archivo con formato sha1sum/sha256sum -> {ruta relativa: hash}."""
    out: dict[str, str] = {}
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        digest, name = line.split(None, 1)
        out[name.lstrip("*").strip()] = digest.lower()
    return out


def load_units() -> dict:
    with open(UNITS_JSON, encoding="utf-8") as f:
        return json.load(f)


def symbol_files(exe: str, root: Path = ROOT) -> list[Path]:
    """Archivos de símbolos del espacio de direcciones de `exe` (symbol_addrs_path de su yaml).

    Un archivo por espacio de direcciones. Los overlays incluyen
    también config/symbols.txt porque llaman al SLUS."""
    import yaml  # dependencia de splat; solo hace falta aquí
    units = json.loads((root / "config/units.json").read_text(encoding="utf-8"))
    with open(root / units["executables"][exe]["splat"], encoding="utf-8") as f:
        paths = yaml.safe_load(f)["options"].get("symbol_addrs_path", [])
    paths = [paths] if isinstance(paths, str) else paths
    return [root / p for p in paths]


def g_flag(cflags: list[str]) -> str:
    """-G de unos cflags (`-G8` o `-G`, `8`), para pasárselo igual al ensamblador. Por defecto -G0."""
    g = "-G0"
    for i, f in enumerate(cflags):
        if f.startswith("-G") and len(f) > 2:
            g = f
        elif f == "-G" and i + 1 < len(cflags):
            g = "-G" + cflags[i + 1]
    return g


def die(msg: str, code: int) -> "NoReturn":  # type: ignore[name-defined]
    print(f"ERROR: {msg}", file=sys.stderr)
    sys.exit(code)


INCLUDED_C = re.compile(r'^#include "(\.\./[^"]+\.c)"[ \t]*$', re.M)


def _resolve(text: str, flag: str, on: bool) -> str:
    """Quita las líneas que `#ifdef/#ifndef flag` descarta y las propias directivas."""
    out, stack = [], []                  # stack: (es de flag, activa)
    for line in text.split("\n"):
        m = re.match(r"#\s*(ifdef|ifndef|if|else|endif)\b\s*(\w*)", line)
        mine = False
        if m:
            d, name = m.groups()
            if d in ("ifdef", "ifndef", "if"):
                mine = d != "if" and name == flag
                stack.append([mine, (d == "ifdef") == on if mine else True])
            elif stack:
                mine = stack[-1][0]
                if d == "endif":
                    stack.pop()
                elif mine:
                    stack[-1][1] = not stack[-1][1]
        if not mine and all(a for _, a in stack):
            out.append(line)
    return "\n".join(out)


def unit_text(src: str | Path, exe: str | None = None) -> str:
    """El C de una unidad como lo ve su ejecutable: si es un `#include "../level/x.c"`, el texto de ese archivo; y con
    los `#ifdef LEVEL2P` resueltos (`exe`: para quién, si no lo dice la carpeta; las cabeceras de LEVEL2P son las de LEVEL)."""
    path = Path(src)
    text = path.read_text(encoding="utf-8", errors="replace")
    inc = INCLUDED_C.search(text)
    if inc:
        text = text[:inc.start()] + (path.parent / inc.group(1)).read_text(encoding="utf-8") + text[inc.end():]
        text = re.sub(r"^#if 0\b.*?^#endif$", "", text, flags=re.M | re.S)
    if "LEVEL2P" not in text:
        return text
    return _resolve(text, "LEVEL2P", (exe or path.parent.name) == "level2p")
