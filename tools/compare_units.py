#!/usr/bin/env python3
"""CI: compara el código generado por las unidades afectadas entre dos revisiones (research R4).

Uso: python3 tools/compare_units.py --base <ref> --head <ref>

1. Unidades afectadas: .c cambiados, todas si cambian include/, config/symbols.txt o la
   toolchain, y las entradas cambiadas de config/units.json.
2. Compila solo su C (-DSKIP_ASM: el CI no tiene el ensamblador del juego) en las dos
   revisiones, cada una con su propia receta.
3. Por función, con los símbolos resueltos a dirección (renombrar no cuenta como cambio):
   - si es C en las dos revisiones: el código normalizado debe ser idéntico;
   - si es C nueva en el PR: debe coincidir con la huella del original
     (config/fingerprints/<exe>.json).
Sale con 12 si hay diferencias. Escribe un informe Markdown en stdout y, en GitHub Actions,
en $GITHUB_STEP_SUMMARY.
"""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402
import objfile  # noqa: E402
import fingerprints  # noqa: E402

ROOT = common.ROOT
# Cambios que pueden alterar el código de cualquier unidad o la propia verificación: se
# recompilan y comparan todas las unidades.
GLOBAL_TRIGGERS = ("include/", "config/symbols.txt", "config/toolchain.json", "tools/patches/", "config/fingerprints/",
                   "config/units.schema.json", "tools/cc.sh", "tools/gas_compat.py", "tools/maspsx", "tools/objfile.py",
                   "tools/fingerprints.py", "tools/compare_units.py")


def git(*args: str, cwd: Path = ROOT) -> str:
    return subprocess.run(["git", *args], cwd=cwd, check=True, capture_output=True,
                          text=True).stdout


def units_at(tree: Path) -> dict:
    p = tree / "config/units.json"
    return json.loads(p.read_text(encoding="utf-8")) if p.is_file() else {"executables": {},
                                                                           "units": []}


def affected(base_units: dict, head_units: dict, changed: list[str]) -> list[str]:
    head_src = {u["source"]: u for u in head_units["units"]}
    base_src = {u["source"]: u for u in base_units["units"]}
    if any(c.startswith(GLOBAL_TRIGGERS) for c in changed):
        return sorted(head_src)
    # Archivos de un solo ejecutable: su yaml de splat y su archivo de símbolos.
    per_exe = {}
    for exe, cfg in head_units["executables"].items():
        per_exe[cfg["splat"]] = exe
        per_exe[f"config/symbols.{exe}.txt"] = exe
    touched = {per_exe[c] for c in changed if c in per_exe}
    # Cualquier otro archivo de src/ que no sea una unidad (cabeceras, .inc incluidos) puede
    # estar incluido por cualquier unidad: se comparan todas (conservador).
    if any(c.startswith("src/") and c not in head_src for c in changed):
        return sorted(head_src)
    out = {c for c in changed if c in head_src}
    out |= {s for s, u in head_src.items() if u["exe"] in touched}
    out |= {s for s, u in head_src.items() if base_src.get(s) != u}
    # Los módulos de LEVEL2P que son un `#include "../level/x.c"` cambian con ese archivo.
    for s in head_src:
        text = (ROOT / s).read_text(encoding="utf-8") if (ROOT / s).is_file() else ""
        if any(os.path.normpath(Path(s).parent / f) in changed for f in common.INCLUDED_C.findall(text)):
            out.add(s)
    if head_units["executables"] != base_units["executables"]:
        out |= set(head_src)
    return sorted(out)


def compile_unit(tree: Path, units: dict, source: str, out: Path) -> tuple[bool, str]:
    """Compila con tools/cc.sh (la misma receta que el build local) y -DSKIP_ASM."""
    u = next(x for x in units["units"] if x["source"] == source)
    d = units["executables"][u["exe"]]["defaults"]
    pick = lambda k, e: u.get(k) if u.get(k) is not None else d.get(k, e)  # noqa: E731
    # Recetas anteriores al campo `assembler` usaban maspsx.
    cmd = [str(ROOT / "tools/cc.sh"), pick("compiler", ""), pick("assembler", "maspsx"),
           str(out), source,
           " ".join(pick("cflags", [])), " ".join(pick("maspsx", [])), "-DSKIP_ASM",
           common.g_flag(pick("cflags", []))]
    r = subprocess.run(cmd, cwd=tree, capture_output=True, text=True,
                       env={**os.environ, "TOOLROOT": str(ROOT)})
    return r.returncode == 0, r.stderr[-2000:]


def supports_skip_asm(tree: Path) -> bool:
    h = tree / "include/include_asm.h"
    return h.is_file() and "SKIP_ASM" in h.read_text(encoding="utf-8", errors="replace")


def comparable(fp: dict) -> dict:
    """Para main ↔ PR: en las relocalizaciones locales (cadenas, tablas del propio .c) solo
    cuentan posición, tipo y sección; su desplazamiento cambia si cambia otra función."""
    relocs = [r[:4] if r[2] == "local" else r for r in fp["relocs"]]
    return {**fp, "relocs": relocs}


def table_relocs(fp: dict, tables: set[int]) -> set[int]:
    """Posiciones de las relocalizaciones locales que apuntan a una tabla de saltos de .rodata (`tables`:
    desplazamientos con direcciones de código)."""
    return {r[0] for r in fp["relocs"] if r[2:4] == ["local", ".rodata"] and r[4] in tables}


def same_code(head: dict, base: dict, switches: frozenset | set = frozenset()) -> bool:
    """`head` (PR) genera el mismo código que `base` (main). Una relocalización local a .rodata
    en main (una cadena literal del .c) que en el PR apunta a un símbolo con dirección (la misma
    cadena como INCLUDE_RODATA + extern, ver CONTRIBUTING.md) cuenta igual si coinciden posición y tipo: la
    dirección no se puede comprobar sin el juego, y el build local la verifica byte a byte. Al revés
    solo vale en `switches`: una tabla de saltos con dirección que pasa a ser el `switch` del .c."""
    if {k: v for k, v in head.items() if k != "relocs"} != {k: v for k, v in base.items() if k != "relocs"}:
        return False
    if len(head["relocs"]) != len(base["relocs"]):
        return False
    for h, b in zip(head["relocs"], base["relocs"]):
        if h == b or (h[0] in switches and len(b) == 3 and h[:2] == b[:2]):
            continue
        if not (b[2] == "local" and str(b[3]).startswith(".rodata") and len(h) == 3 and h[:2] == b[:2]):
            return False
    return True


def resolver(tree: Path, exe: str):
    try:
        named = objfile.read_symbols_txt(common.symbol_files(exe, tree))
        gp = fingerprints.gp_value(exe, tree)
    except (KeyError, FileNotFoundError):  # el ejecutable no existe en esa revisión
        named, gp = {}, None
    if gp is not None:
        named.setdefault("_gp", gp)
    return lambda n: objfile.resolve_by_name(n, named)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--base", required=True)
    ap.add_argument("--head", required=True)
    args = ap.parse_args()

    merge_base = git("merge-base", args.base, args.head).strip()
    changed = git("diff", "--name-only", f"{merge_base}..{args.head}").split()
    report: list[str] = ["## Comparación de código (main ↔ PR)", ""]
    bad = 0

    with tempfile.TemporaryDirectory() as tmp:
        trees = {}
        for label, ref in (("base", merge_base), ("head", args.head)):
            t = Path(tmp) / label
            git("worktree", "add", "--detach", "-q", str(t), ref)
            trees[label] = t
        try:
            bu, hu = units_at(trees["base"]), units_at(trees["head"])
            todo = affected(bu, hu, changed)
            if not todo:
                report.append("Ninguna unidad afectada: no hay código que comparar.")
            # unidades de main que ya no existen: sus funciones están ahora en otras (unidad partida o renombrada)
            gone = [u for u in bu["units"] if not any(h["source"] == u["source"] for h in hu["units"])
                    and u.get("category") != "sdk"]
            moved: dict[str, dict] = {}
            for exe in sorted({u["exe"] for u in gone}):
                rb, moved[exe] = resolver(trees["base"], exe), {}
                for u in gone:
                    o = Path(tmp) / f"gone-{u['source'].replace('/', '_')}.o"
                    if u["exe"] == exe and compile_unit(trees["base"], bu, u["source"], o)[0]:
                        for fn in objfile.functions(o):
                            a = rb(fn.name)
                            moved[exe][a] = comparable(objfile.normalize(fn, rb, a))
            for src in todo:
                exe = next(u["exe"] for u in hu["units"] if u["source"] == src)
                objs = {}
                for label, units in (("base", bu), ("head", hu)):
                    if not any(u["source"] == src for u in units["units"]) or \
                            not (trees[label] / src).is_file():
                        continue
                    o = Path(tmp) / f"{label}-{src.replace('/', '_')}.o"
                    ok, err = compile_unit(trees[label], units, src, o)
                    if not ok and label == "base" and not supports_skip_asm(trees["base"]):
                        # p. ej. una base anterior a SKIP_ASM: todo se compara con la huella
                        report.append(f"- ⚠️ `{src}`: la base es anterior a SKIP_ASM y no compila "
                                      "sin el juego; se compara solo con la huella del original")
                        continue
                    if not ok:
                        bad += 1
                        report.append(f"- ❌ `{src}` no compila en {label}:\n```\n{err}\n```")
                        continue
                    objs[label] = o
                if "head" not in objs:
                    continue
                rb = resolver(trees["base"], exe)
                rh = resolver(trees["head"], exe)
                base_fns = dict(moved.get(exe, {}))
                if "base" in objs:
                    for fn in objfile.functions(objs["base"]):
                        a = rb(fn.name)
                        base_fns[a] = comparable(objfile.normalize(fn, rb, a))
                head_fns = objfile.functions(objs["head"])
                tables = {r.offset for r in objfile.text_relocs(objs["head"], ".rodata") if r.is_section}
                new_names = []
                lines = []
                for fn in head_fns:
                    a = rh(fn.name)
                    if a is None:
                        bad += 1
                        lines.append(f"  - ❌ `{fn.name}`: no se puede saber su dirección "
                                     "(añádela al archivo de símbolos de su ejecutable, config/symbols*.txt)")
                        continue
                    if a in base_fns:
                        raw = objfile.normalize(fn, rh, a)
                        same = same_code(comparable(raw), base_fns[a], table_relocs(raw, tables))
                        if not same:        # distinto de main: vale si es el del original (huella)
                            new_names.append(fn.name)
                    else:
                        new_names.append(fn.name)
                if new_names:
                    nb, rep = fingerprints.check(exe, objs["head"], set(new_names),
                                                 trees["head"])
                    bad += nb
                    for r in rep:
                        ok = r.startswith("OK")
                        head, *notes = r.split("\n        ")
                        lines.append(f"  - {'✅' if ok else '❌'} {head[6:]}")
                        lines += [f"    - {'⚠️ ' if ok else ''}{n}" for n in notes]
                n_same = len(head_fns) - len(new_names)
                report.append(f"- `{src}`: {len(head_fns)} funciones en C "
                              f"({n_same} como en main, {len(new_names)} contra la huella)")
                report += lines
        finally:
            for t in trees.values():
                git("worktree", "remove", "--force", str(t))

    report += ["", "**Resultado:** " + ("❌ hay diferencias" if bad else "✅ código idéntico")]
    text = "\n".join(report)
    print(text)
    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write(text + "\n")
    return common.EXIT_CODE_DIFF if bad else 0


if __name__ == "__main__":
    sys.exit(main())
