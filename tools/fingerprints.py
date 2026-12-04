#!/usr/bin/env python3
"""Huellas por función del original: lo que el CI compara sin tener el juego (docs/research.md, sección 2.4).

  python3 tools/fingerprints.py generate <exe>     # local, con disc/ y build idéntico
  python3 tools/fingerprints.py check <exe> <obj.o> [--only F...]

`generate` lee los objetos del build (idéntico al original, verificado antes) y el ELF
enlazado, y escribe config/fingerprints/<exe>.json: por dirección de función, su tamaño, el
SHA-256 del código con los campos de relocalización a cero y los destinos de cada
relocalización como direcciones. Solo hashes y direcciones: ningún byte del juego.

`check` compara las funciones de un objeto compilado (p. ej. con -DSKIP_ASM en el CI) con esa
huella; sale con 12 si alguna no coincide. Las referencias a datos locales del propio .c
(cadenas, tablas de salto) no se pueden resolver sin enlazar: se avisan como "sin verificar en
CI" y las cubre el build local (`ninja`, que compara el SHA-1 de cada ejecutable).
"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402
import objfile  # noqa: E402

GENERATOR = "tools/fingerprints.py 2"  # 2: relocalizaciones ordenadas por posición


def elf_symbols(elf: Path) -> dict[str, int]:
    return {name: value for name, value, *_ in objfile.symbols(elf)}


def generate(exe: str) -> int:
    units = common.load_units()
    cfg = units["executables"][exe]
    elf = common.BUILD / f"{exe}.elf"
    r = subprocess.run([sys.executable, str(common.ROOT / "tools/verify.py"), exe,
                        "--built", str(common.BUILD / Path(cfg["target"]).name)])
    if r.returncode != 0 or not elf.is_file():
        return common.die("el build no es idéntico al original: no se genera la huella",
                          common.EXIT_SHA1)
    addr = elf_symbols(elf)
    mapf = (common.BUILD / f"{exe}.map").read_text()
    out: dict[str, dict] = {}
    for u in units["units"]:
        if u["exe"] != exe:
            continue
        obj = common.BUILD / (u["source"][:-2] + ".o")
        fns = objfile.functions(obj)
        if not fns:
            continue
        m = re.search(r"^ \.rodata +0x([0-9a-f]+) +0x[0-9a-f]+ %s$" % re.escape(str(obj.relative_to(common.ROOT))),
                      mapf, re.M)
        base = {".text": addr[fns[0].name] - fns[0].offset, ".rodata": m and int(m.group(1), 16) & 0xFFFFFFFF}
        for fn in fns:
            fa = addr[fn.name]
            fp = objfile.normalize(fn, lambda n: addr.get(n, objfile.resolve_by_name(n, {})), fa,
                                   lambda sec, b=base: b.get(sec))
            unresolved = [t for t in fp["relocs"] if t[2] in ("local", "unresolved")]
            if unresolved:
                return common.die(f"{fn.name}: relocalizaciones sin resolver {unresolved}",
                                  common.EXIT_RECIPE)
            out[f"0x{fa:08X}"] = fp
    path = common.ROOT / cfg["fingerprint"]
    doc = {
        "exe": exe,
        "exe_sha256": common.read_checksums(common.CHECKSUMS_SHA256)[cfg["target"]],
        "generator": GENERATOR,
        "functions": dict(sorted(out.items())),
    }
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(dump(doc), encoding="utf-8")
    print(f"{path.relative_to(common.ROOT)}: {len(out)} funciones")
    return 0


def dump(doc: dict) -> str:
    """JSON con una función por línea (diffs legibles y archivo compacto)."""
    head = {k: v for k, v in doc.items() if k != "functions"}
    lines = [json.dumps(head, ensure_ascii=False)[:-1] + ', "functions": {']
    items = list(doc["functions"].items())
    for i, (k, v) in enumerate(items):
        sep = "," if i < len(items) - 1 else ""
        lines.append(f" {json.dumps(k)}: {json.dumps(v, separators=(',', ':'))}{sep}")
    lines.append("}}")
    return "\n".join(lines) + "\n"


def gp_value(exe: str, root: Path = common.ROOT) -> int | None:
    import yaml
    cfg = json.loads((root / "config/units.json").read_text(encoding="utf-8"))["executables"][exe]
    with open(root / cfg["splat"], encoding="utf-8") as f:
        return yaml.safe_load(f)["options"].get("gp_value")


def same_target(rtype: str, orig: str, got: str) -> bool:
    """La instrucción de un HI16 solo lleva la mitad alta (redondeada) del destino: basta que esa coincida. Con un
    `lui` duplicado en un hueco de salto no se sabe cuál es su LO16 (research AY6); la baja se compara en el LO16."""
    if rtype == "R_MIPS_HI16" and orig.startswith("0x") and got.startswith("0x"):
        return (int(orig, 16) + 0x8000) >> 16 == (int(got, 16) + 0x8000) >> 16
    return orig == got


def compare_to_fingerprint(fp: dict, got: dict) -> tuple[bool, list[str]]:
    """(coincide, avisos). Coincide si tamaño, código y relocalizaciones resolubles son iguales."""
    notes: list[str] = []
    if fp["size"] != got["size"]:
        return False, [f"tamaño 0x{got['size']:X}, original 0x{fp['size']:X}"]
    if fp["code_sha256"] != got["code_sha256"]:
        return False, ["el código (sin relocalizaciones) es distinto"]
    if len(fp["relocs"]) != len(got["relocs"]):
        return False, [f"{len(got['relocs'])} relocalizaciones, original {len(fp['relocs'])}"]
    for a, b in zip(fp["relocs"], got["relocs"]):
        if a[0] != b[0] or a[1] != b[1]:
            return False, [f"relocalización distinta en +0x{b[0]:X}: {b[1]} vs {a[1]}"]
        if b[2] == "unresolved":
            return False, [f"+0x{b[0]:X} {b[1]} -> `{b[3]}`: símbolo sin dirección conocida "
                           f"(añádelo al archivo de símbolos de su ejecutable, config/symbols*.txt); original {a[2]}"]
        if b[2] == "local":
            notes.append(f"+0x{b[0]:X} {b[1]} -> {b[3]}+0x{b[4]:X} sin verificar en CI "
                         f"(original {a[2]})")
        elif not same_target(b[1], a[2], b[2]):
            return False, [f"+0x{b[0]:X} {b[1]} apunta a {b[2]}, original {a[2]}"]
    return True, notes


def check(exe: str, obj: Path, only: set[str] | None = None,
          root: Path = common.ROOT) -> tuple[int, list[str]]:
    """Devuelve (nº de funciones que no coinciden, líneas de informe).

    root: árbol cuya receta, huella y símbolos se usan (la revisión que se comprueba)."""
    cfg = json.loads((root / "config/units.json").read_text(encoding="utf-8"))["executables"][exe]
    doc = json.loads((root / cfg["fingerprint"]).read_text(encoding="utf-8"))
    if doc.get("generator") != GENERATOR:
        return 1, [f"FALLO huella desactualizada ({doc.get('generator')}, se espera {GENERATOR}): "
                   "regenerar con `tools/fingerprints.py generate` (riesgo alto)"]
    fps = doc["functions"]
    named = objfile.read_symbols_txt(common.symbol_files(exe, root))
    gp = gp_value(exe, root)
    if gp is not None:
        named.setdefault("_gp", gp)
    resolve = lambda n: objfile.resolve_by_name(n, named)  # noqa: E731
    bad, report = 0, []
    for fn in objfile.functions(obj):
        if only is not None and fn.name not in only:
            continue
        fa = resolve(fn.name)
        key = f"0x{fa:08X}" if fa is not None else None
        if key is None or key not in fps:
            bad += 1
            report.append(f"FALLO {fn.name}: no hay huella del original para esa dirección")
            continue
        pc16 = [r[0] for r in fps[key]["relocs"] if r[1] == "R_MIPS_PC16"]
        ok, notes = compare_to_fingerprint(fps[key], objfile.normalize(fn, resolve, fa, local_branches=pc16))
        bad += not ok
        report.append(f"{'OK   ' if ok else 'FALLO'} {fn.name} ({key})" +
                      "".join(f"\n        {n}" for n in notes))
    return bad, report


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("generate")
    g.add_argument("exe")
    c = sub.add_parser("check")
    c.add_argument("exe")
    c.add_argument("obj", type=Path)
    c.add_argument("--only", nargs="*")
    args = ap.parse_args()
    if args.cmd == "generate":
        return generate(args.exe)
    bad, report = check(args.exe, args.obj, set(args.only) if args.only is not None else None)
    print("\n".join(report))
    return common.EXIT_CODE_DIFF if bad else 0


if __name__ == "__main__":
    sys.exit(main())
