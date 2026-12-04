#!/usr/bin/env python3
"""Guardián de higiene: rechaza archivos del juego o derivados de sus bytes.

Uso:
  python3 tools/hygiene.py --staged            # lo que se va a commitear (hook pre-commit)
  python3 tools/hygiene.py --range A..B        # archivos añadidos/modificados en un rango (CI)
  python3 tools/hygiene.py --all-history       # todos los blobs de todo el historial
  python3 tools/hygiene.py --files F [F ...]   # archivos concretos del disco

Sale con 13 si encuentra algo prohibido (research R9 de la feature 001).
"""

from __future__ import annotations

import argparse
import hashlib
import re
import subprocess
import sys
from pathlib import Path, PurePosixPath

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402

FORBIDDEN_DIRS = ("disc/", "asm/", "assets/", "expected/", "build/")
FORBIDDEN_EXT = {".bin", ".cue", ".iso", ".img", ".exe", ".o", ".elf", ".tim", ".vb",
                 ".rsc", ".str", ".bsd", ".taf", ".tsp", ".vh", ".xa", ".mdec"}
FORBIDDEN_NAMES = re.compile(r"^(SLUS|SLES|SCUS|SLPS)_\d{3}\.?\d{2}", re.I)
# Configuración propia que lleva el nombre del ejecutable (no contiene bytes del juego).
ALLOWED_CONFIG = re.compile(r"^config/(fingerprints/)?[\w.]+\.(ya?ml|json)$")
MAX_BINARY = 64 * 1024
ASM_LINE = re.compile(rb"^\s*(glabel|dlabel|jlabel|nonmatching)\s+\w+|^\s*/\* [0-9A-F]+ [0-9A-F]{8} [0-9A-F]{8} \*/", re.M)
ASM_CHECK_DIRS = ("src/", "include/", "config/", "tools/")
# Unidades del SDK de Sony: solo INCLUDE_ASM.
SDK_UNIT = re.compile(r"^src/[^/]+/sdk/[^/]+\.c$")
SDK_ALLOWED = re.compile(rb"^\s*(#include\s.*|INCLUDE_ASM\(.*\);|INCLUDE_RODATA\(.*\);|//.*|/\*.*\*/)?\s*$")
# Los tests de este guardián generan contenido prohibido a propósito, pero solo en memoria/tmp.


def known_hashes() -> set[str]:
    try:
        return set(common.read_checksums(common.CHECKSUMS_SHA1).values())
    except FileNotFoundError:
        return set()


def is_binary(data: bytes) -> bool:
    return b"\0" in data[:8192]


def problems(path: str, data: bytes, hashes: set[str]) -> list[str]:
    out: list[str] = []
    p = PurePosixPath(path)
    if any(path.startswith(d) or f"/{d}" in path for d in FORBIDDEN_DIRS):
        out.append("ruta prohibida (archivos del juego o generados)")
    if p.suffix.lower() in FORBIDDEN_EXT:
        out.append(f"extensión prohibida {p.suffix}")
    if FORBIDDEN_NAMES.match(p.name) and not ALLOWED_CONFIG.match(path):
        out.append("nombre de ejecutable de PlayStation")
    if data.startswith(b"PS-X EXE"):
        out.append("cabecera PS-X EXE")
    if hashlib.sha1(data).hexdigest() in hashes:
        out.append("SHA-1 igual a un archivo del juego")
    if is_binary(data) and len(data) > MAX_BINARY:
        out.append(f"binario de {len(data)} bytes (> {MAX_BINARY})")
    if path.startswith(ASM_CHECK_DIRS) and not path.startswith("tools/tests/") and ASM_LINE.search(data):
        out.append("contiene ensamblador generado por splat")
    if SDK_UNIT.match(path):
        bad = [l for l in data.splitlines() if not SDK_ALLOWED.match(l)]
        if bad:
            out.append("unidad del SDK de Sony con código que no es INCLUDE_ASM (el SDK no se "
                       f"decompila): {bad[0][:60].decode(errors='replace')!r}")
    return out


def git(*args: str, input: bytes | None = None) -> bytes:
    return subprocess.run(["git", *args], cwd=common.ROOT, check=True, capture_output=True,
                          input=input).stdout


def parse_raw(raw: bytes) -> list[tuple[str, str]]:
    """(ruta, sha del blob nuevo) de una salida `--raw -z`; omite submódulos (modo 160000)."""
    fields = raw.split(b"\0")
    out: list[tuple[str, str]] = []
    i = 0
    while i < len(fields) - 1:
        meta = fields[i].decode()
        if not meta.startswith(":"):
            i += 1
            continue
        _old_mode, new_mode, _old_sha, new_sha, status = meta[1:].split(" ")
        n_paths = 2 if status[0] in "RC" else 1
        path = fields[i + n_paths].decode()
        i += 1 + n_paths
        if new_mode != "160000":
            out.append((path, new_sha))
    return out


def read_blobs(pairs: list[tuple[str, str]]) -> list[tuple[str, bytes]]:
    """Lee muchos blobs con un solo proceso `git cat-file --batch`."""
    if not pairs:
        return []
    shas = list(dict.fromkeys(sha for _, sha in pairs))
    raw = git("cat-file", "--batch", input=("\n".join(shas) + "\n").encode())
    data: dict[str, bytes] = {}
    pos = 0
    for sha in shas:
        nl = raw.index(b"\n", pos)
        header = raw[pos:nl].decode().split()
        size = int(header[2])
        data[sha] = raw[nl + 1:nl + 1 + size]
        pos = nl + 1 + size + 1
    return [(path, data[sha]) for path, sha in pairs]


def staged() -> list[tuple[str, bytes]]:
    raw = git("diff", "--cached", "--raw", "--no-abbrev", "--diff-filter=ACMR", "-z")
    return read_blobs(parse_raw(raw))


def in_range(rng: str) -> list[tuple[str, bytes]]:
    """Cada blob añadido o modificado por CADA commit del rango, no solo el diff neto."""
    pairs: list[tuple[str, str]] = []
    for commit in git("rev-list", rng).decode().split():
        raw = git("diff-tree", "-r", "--raw", "--no-abbrev", "--diff-filter=ACMR", "-z",
                  "--root", "--no-commit-id", commit)
        pairs += parse_raw(raw)
    return read_blobs(pairs)


def all_history() -> list[tuple[str, bytes]]:
    listing = git("rev-list", "--all", "--objects").decode().splitlines()
    named = [tuple(l.split(" ", 1)) for l in listing if " " in l]
    check = git("cat-file", "--batch-check=%(objectname) %(objecttype)",
                input=("\n".join(sha for sha, _ in named) + "\n").encode()).decode().split("\n")
    blobs = {l.split()[0] for l in check if l.endswith(" blob")}
    pairs = list({sha: (path, sha) for sha, path in named if sha in blobs}.values())
    return read_blobs(pairs)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--staged", action="store_true")
    g.add_argument("--range")
    g.add_argument("--all-history", action="store_true")
    g.add_argument("--files", nargs="+")
    args = ap.parse_args()

    if args.staged:
        items = staged()
    elif args.range:
        items = in_range(args.range)
    elif args.all_history:
        items = all_history()
    else:
        items = [(f, Path(f).read_bytes()) for f in args.files]

    hashes = known_hashes()
    bad = [(path, why) for path, data in items for why in problems(path, data, hashes)]
    if bad:
        print("ERROR: material del juego o derivado:", file=sys.stderr)
        for path, why in bad:
            print(f"  {path}: {why}", file=sys.stderr)
        return common.EXIT_HYGIENE
    print(f"hygiene OK ({len(items)} archivos revisados)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
