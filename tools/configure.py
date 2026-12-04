#!/usr/bin/env python3
"""Genera build.ninja a partir de la receta (config/units.json) y la config de splat.

Uso: python3 tools/configure.py

Pasos:
  1. Valida config/units.json contra config/units.schema.json y comprueba los rangos
     (salida 1 indicando la entrada).
  2. Comprueba la huella de cada ejecutable (salida 10) y ejecuta splat si hace falta.
  3. Lee el linker script de splat para saber qué objetos hay y escribe build.ninja.

build.ninja se regenera solo cuando cambian la receta, la config de splat, los símbolos o este
script. Objetivos: por defecto el build verificado; `ninja shifted`, los mismos objetos enlazados
con todo desplazado en build/shifted/ (tools/shifted.py, research BX1); `ninja portable`, los cuatro con
-DPORTABLE (sin los trucos de matching de include/common.h) en build/portable/ (research CA3, CD2); `ninja report`,
los objetos de comparación de objdiff (expected/ y build/skipasm/, que usa tools/try_func.py).
"""

from __future__ import annotations

import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402

common.ensure_venv()

import jsonschema  # noqa: E402
import yaml  # noqa: E402  (dependencia de splat)

ROOT = common.ROOT
PY = ".venv/bin/python"
BINUTILS = "tools/bin/binutils/bin/mipsel-linux-gnu-"
# Build sin trucos de matching (-DPORTABLE, include/common.h; research CA1, CD2): los cuatro ejecutables.
PORTABLE_EXES = ("slus_009.74", "shell", "level", "level2p")
AS_FLAGS = "-Iinclude -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0"


def fail(msg: str) -> None:
    common.die(msg, common.EXIT_RECIPE)


def validate_recipe(units: dict) -> None:
    schema = json.loads(common.UNITS_SCHEMA.read_text(encoding="utf-8"))
    try:
        jsonschema.validate(units, schema)
    except jsonschema.ValidationError as e:
        where = "/".join(str(p) for p in e.absolute_path) or "(raíz)"
        fail(f"config/units.json no cumple el esquema en {where}: {e.message}")
    exes = units["executables"]
    by_exe: dict[str, list[tuple[int, int, str]]] = {}
    seen_sources: set[str] = set()
    for i, u in enumerate(units["units"]):
        tag = f"units[{i}] ({u['source']})"
        if u["exe"] not in exes:
            fail(f"{tag}: el ejecutable '{u['exe']}' no está en 'executables'")
        if u["source"] in seen_sources:
            fail(f"{tag}: fuente repetida")
        seen_sources.add(u["source"])
        start, end = (int(x, 16) for x in u["range"])
        if start >= end:
            fail(f"{tag}: rango vacío o invertido")
        by_exe.setdefault(u["exe"], []).append((start, end, u["source"]))
    for i, u in enumerate(units["units"]):
        d = exes[u["exe"]]["defaults"]
        asm = pick(u, d, "assembler", "")
        if asm != "maspsx" and pick(u, d, "maspsx", []):
            fail(f"units[{i}] ({u['source']}): tiene flags de maspsx pero su ensamblador es "
                 f"'{asm}' (se ignorarían)")
    for exe, ranges in by_exe.items():
        ranges.sort()
        for (s1, e1, a), (s2, _e2, b) in zip(ranges, ranges[1:]):
            if s2 < e1:
                fail(f"{exe}: los rangos de {a} y {b} se solapan")


def shared_sources(src: str) -> list[str]:
    """Los `.c` y `.h` de otro directorio que un fuente incluye (`#include "../level/walls.c"`)."""
    path = ROOT / src
    if not path.exists():
        return []
    return [os.path.relpath(path.parent / f, ROOT)
            for f in re.findall(r'^#include "(\.\./[^"]+)"', path.read_text(encoding="utf-8"), re.M)]


def shared_asm_deps(src: str) -> list[str]:
    """El asm que incluye el C compartido de otro ejecutable (`src/level/x.c` -> `asm/level/nonmatchings/x/*.s`): sin
    esta dependencia, una unidad de LEVEL2P puede compilarse mientras el splat de LEVEL rehace `asm/level`."""
    out: list[str] = []
    for f in shared_sources(src):
        p = Path(f)
        if p.suffix == ".c" and len(p.parts) == 3 and p.parts[0] == "src":
            d = ROOT / "asm" / p.parts[1] / "nonmatchings" / p.stem
            out += sorted(str(q.relative_to(ROOT)) for q in d.glob("*.s"))
    return out


def shared_splat_stamps(src: str) -> list[str]:
    """El splat de los ejecutables cuyo C comparte un fuente: orden aunque `asm/` aún no exista al configurar."""
    exes = {Path(f).parts[1] for f in shared_sources(src)
            if Path(f).suffix == ".c" and len(Path(f).parts) == 3 and Path(f).parts[0] == "src"}
    return [f"build/{e}.splat.stamp" for e in sorted(exes)]


def splat_outputs_stale(cfg: dict, stamp: Path) -> bool:
    if not stamp.exists() or not (ROOT / splat_options(cfg)["asm_path"]).is_dir():
        return True
    t = stamp.stat().st_mtime
    inputs = [ROOT / cfg["splat"], *(ROOT / p for p in splat_symbol_files(cfg))]
    return any(p.stat().st_mtime > t for p in inputs if p.exists())


def splat_options(cfg: dict) -> dict:
    with open(ROOT / cfg["splat"], encoding="utf-8") as f:
        return yaml.safe_load(f)["options"]


def splat_symbol_files(cfg: dict) -> list[str]:
    paths = splat_options(cfg).get("symbol_addrs_path", [])  # misma lectura que common.symbol_files
    return [paths] if isinstance(paths, str) else list(paths)


def run_splat(exe: str, cfg: dict) -> None:
    stamp = common.BUILD / f"{exe}.splat.stamp"
    if not splat_outputs_stale(cfg, stamp):
        return
    print(f"==> splat {cfg['splat']}")
    # Borrar asm/ antes de dividir para que no queden .s de funciones renombradas o fusionadas.
    shutil.rmtree(ROOT / splat_options(cfg)["asm_path"], ignore_errors=True)
    r = subprocess.run([sys.executable, "-m", "splat", "split", cfg["splat"]], cwd=ROOT,
                       capture_output=True, text=True)
    if r.returncode != 0:
        sys.stderr.write(r.stdout[-4000:] + r.stderr[-4000:])
        fail(f"splat falló para {exe}")
    stamp.parent.mkdir(parents=True, exist_ok=True)
    stamp.touch()


def ld_objects(ld_script: Path) -> list[str]:
    objs: list[str] = []
    for m in re.finditer(r"^\s*(build/\S+?\.o)\(", ld_script.read_text(encoding="utf-8"), re.M):
        if m.group(1) not in objs:
            objs.append(m.group(1))
    return objs


def pick(unit: dict, defaults: dict, key: str, empty):
    """Valor de la unidad si está declarado (aunque sea vacío); si no, el de `defaults`."""
    v = unit.get(key)
    return v if v is not None else defaults.get(key, empty)


def emit_cc(out: str, src: str, unit: dict, defaults: dict, defines: str, deps: list[str],
            order_only: list[str]) -> list[str]:
    """Arista `cc` de ninja con la receta de la unidad (una sola definición para todos los
    builds: oficial, portable e informe)."""
    return [
        f"build {out}: cc {src} | tools/cc.sh tools/gas_compat.py tools/maspsx/maspsx.py "
        f"{' '.join(deps)} || {' '.join(order_only)}",
        f"  compiler = {pick(unit, defaults, 'compiler', '')}",
        f"  assembler = {pick(unit, defaults, 'assembler', 'gnu-as')}",
        f"  cflags = {shlex.join(pick(unit, defaults, 'cflags', []))}",
        f"  maspsx = {shlex.join(pick(unit, defaults, 'maspsx', []))}",
        f"  defines = {defines}",
        f"  asg = {common.g_flag(pick(unit, defaults, 'cflags', []))}",
    ]


def q(s: str) -> str:
    return s.replace("$", "$$").replace(" ", "$ ").replace(":", "$:")


def main() -> int:
    units = common.load_units()
    validate_recipe(units)

    from check_fingerprint import check  # noqa: E402

    lines: list[str] = [
        "# Generado por tools/configure.py a partir de config/units.json. No editar.",
        "ninja_required_version = 1.10",
        "",
        f"rule configure\n  command = {PY} tools/configure.py\n  generator = 1\n"
        "  description = configure",
        f"rule fingerprint\n  command = {PY} tools/check_fingerprint.py $exe --stamp $out\n"
        "  description = huella $exe",
        "rule cc\n"
        "  command = tools/cc.sh $compiler $assembler $out $in '$cflags' '$maspsx' '$defines' $asg\n"
        "  description = cc $in",
        f"rule as\n  command = {BINUTILS}as " + AS_FLAGS + " -o $out $in\n"
        "  description = as $in",
        f"rule ld\n  command = {BINUTILS}ld -nostdlib --no-check-sections -T $ldscript"
        " $ldextra -Map $map -o $out\n  description = ld $out",
        f"rule objcopy\n  command = {BINUTILS}objcopy -O binary $in $out\n"
        "  description = objcopy $out",
        f"rule verify\n  command = {PY} tools/verify.py $exe --built $in --map $map && touch $out\n"
        "  description = verify $exe",
        f"rule splat\n  command = rm -rf $asm_path && {PY} -m splat split $in > build/splat.log"
        " && touch $stamp\n"
        "  description = splat $in\n  restat = 1",
        "rule copy\n  command = cp $in $out\n  description = expected $out",
        f"rule shift_ld\n  command = mkdir -p build/shifted && {PY} tools/shifted.py ld $exe > build/shifted/$exe.ld.log\n"
        "  description = ld script desplazado $exe",
        f"rule shift_fix\n  command = {PY} tools/shifted.py fix $exe $in $out\n"
        "  description = desplazado $out",
        f"rule port_ld\n  command = mkdir -p build/portable && SHIFT_MODE=portable {PY} tools/shifted.py ld $exe"
        " > build/portable/$exe.ld.log\n  description = ld script sin trucos $exe",
        f"rule port_ld_pre\n  command = mkdir -p build/portable && SHIFT_MODE=portable {PY} tools/shifted.py ld $exe"
        " --pre > build/portable/$exe.pre.ld.log\n  description = ld script previo sin trucos $exe",
        f"rule port_fix\n  command = SHIFT_MODE=portable {PY} tools/shifted.py fix $exe $in $out\n"
        "  description = sin trucos $out",
        "",
    ]
    regen_inputs = ["config/units.json", "config/units.schema.json", "tools/configure.py",
                    "tools/common.py"]
    defaults: list[str] = []
    portable: list[str] = []
    shifted: list[str] = []
    orig_elfs = [f"build/{e}.elf" for e in units["executables"]]
    report_objs: list[str] = []
    objdiff_units: list[dict] = []
    includes = sorted(str(p.relative_to(ROOT)) for p in (ROOT / "include").rglob("*")
                      if p.is_file())

    for exe, cfg in units["executables"].items():
        ok, msg = check(exe, units)
        if not ok:
            common.die(msg, common.EXIT_FINGERPRINT)
        run_splat(exe, cfg)
        regen_inputs += [cfg["splat"], *splat_symbol_files(cfg)]

        opts = splat_options(cfg)
        ld_script = opts["ld_script_path"]
        extra_ld = [opts.get("undefined_syms_auto_path"), opts.get("undefined_funcs_auto_path")]
        extra_ld = [p for p in extra_ld if p]
        target_name = Path(cfg["target"]).name
        stamp = f"build/.fingerprint_ok.{exe}"
        lines.append(f"build {stamp}: fingerprint {q(cfg['target'])} | config/checksums.sha256")
        lines.append(f"  exe = {exe}")

        # splat regenera asm/ si falta algo, siempre después de la huella.
        splat_stamp = f"build/{exe}.splat.stamp"
        splat_outs = sorted(str(p.relative_to(ROOT))
                            for p in (ROOT / opts["asm_path"]).rglob("*.s"))
        splat_outs += [ld_script, *extra_ld]
        lines.append(f"build {splat_stamp} {' '.join(splat_outs)}: splat {cfg['splat']} | "
                     f"{' '.join(splat_symbol_files(cfg))} || {stamp}")
        lines.append(f"  stamp = {splat_stamp}")
        lines.append(f"  asm_path = {opts['asm_path']}")

        unit_by_src = {u["source"]: u for u in units["units"] if u["exe"] == exe}
        objs = ld_objects(ROOT / ld_script)
        c_in_ld = {o[len("build/"):-len(".o")] + ".c" for o in objs if o.startswith("build/src/")}
        missing = sorted(c_in_ld - unit_by_src.keys())
        extra = sorted(unit_by_src.keys() - c_in_ld)
        if missing:
            fail(f"{exe}: estos C de splat no tienen entrada en config/units.json: {missing}")
        if extra:
            fail(f"{exe}: estas unidades de config/units.json no están en splat: {extra}")
        for src in unit_by_src:
            if not (ROOT / src).is_file():
                fail(f"{exe}: no existe {src} (splat no lo ha generado)")

        variants = [("matching", "build/", "")]
        if exe in PORTABLE_EXES:
            variants.append(("portable", "build/portable/", "-DPORTABLE"))
        for variant, prefix, defines in variants:
            outs: list[str] = []
            for obj in objs:
                if variant != "matching" and obj.startswith("build/asm/"):
                    outs.append(obj)  # el asm no cambia: se reutiliza el objeto del build oficial
                    continue
                out = prefix + obj[len("build/"):]
                rel = obj[len("build/"):-len(".o")]
                if obj.startswith("build/src/"):
                    src = rel + ".c"
                    u = unit_by_src[src]
                    d = cfg["defaults"]
                    # asm/<exe>/nonmatchings/<ruta del .c dentro de src_path, sin .c>
                    if "src_path" not in opts or "asm_path" not in opts:
                        fail(f"{cfg['splat']}: hacen falta src_path y asm_path en options")
                    inner = Path(rel).relative_to(opts["src_path"])
                    asm_dir = ROOT / opts["asm_path"] / "nonmatchings" / inner
                    asm_deps = sorted(str(p.relative_to(ROOT)) for p in asm_dir.glob("*.s"))
                    # headers propios del ejecutable (src/<exe>/*.h, p. ej. level.h)
                    local_h = [str(p.relative_to(ROOT)) for p in sorted((ROOT / src).parent.glob("*.h"))]
                    if exe == "level2p":        # sus cabeceras son las de LEVEL
                        local_h += [str(p.relative_to(ROOT)) for p in sorted((ROOT / "src/level").glob("*.h"))]
                    lines += emit_cc(out, src, u, d, defines,
                                     includes + local_h + asm_deps + shared_sources(src) + shared_asm_deps(src),
                                     [stamp, *shared_splat_stamps(src)])
                elif obj.startswith("build/asm/"):
                    src = rel + ".s"
                    lines.append(f"build {out}: as {src} | {' '.join(includes)} || {stamp}")
                else:
                    fail(f"{exe}: objeto inesperado en el linker script: {obj}")
                outs.append(out)

            if variant == "portable":  # se enlaza abajo, con los datos en su sitio (tools/shifted.py)
                portable_outs = outs
                continue
            elf = f"build/{exe}.elf"
            mapf = f"build/{exe}.map"
            lines.append(f"build {elf} | {mapf}: ld {' '.join(outs)} | {ld_script} "
                         f"{' '.join(extra_ld)}")
            lines.append(f"  ldscript = {ld_script}")
            lines.append(f"  ldextra = {' '.join('-T ' + p for p in extra_ld)}")
            lines.append(f"  map = {mapf}")
            binary = f"build/{target_name}"
            lines.append(f"build {binary}: objcopy {elf}")
            ok_stamp = f"build/{exe}.ok"
            lines.append(f"build {ok_stamp}: verify {binary} | {mapf} config/checksums.sha1")
            lines.append(f"  exe = {exe}")
            lines.append(f"  map = {mapf}")
            defaults.append(ok_stamp)
            matching_outs = outs
        # Build desplazado (research BX1): los mismos objetos, con relleno y los números entre ejecutables
        # regenerados por tools/shifted.py. No es parte del build verificado.
        sh = f"build/shifted/{exe}"
        lines.append(f"build {sh}.ld {sh}.syms.ld: shift_ld | {' '.join(orig_elfs)} {ld_script} "
                     f"{' '.join(extra_ld)} tools/shifted.py tools/common.py tools/objfile.py config/units.json "
                     f"{' '.join(splat_symbol_files(cfg))}")
        lines.append(f"  exe = {exe}")
        lines.append(f"build {sh}.elf | {sh}.map: ld {' '.join(matching_outs)} | {sh}.ld {sh}.syms.ld")
        lines.append(f"  ldscript = {sh}.ld")
        lines.append(f"  ldextra = -T {sh}.syms.ld")
        lines.append(f"  map = {sh}.map")
        lines.append(f"build {sh}.raw: objcopy {sh}.elf")
        lines.append(f"build build/shifted/{target_name}: shift_fix {sh}.raw | {sh}.elf {' '.join(orig_elfs)} "
                     "tools/shifted.py tools/common.py")
        lines.append(f"  exe = {exe}")
        shifted.append(f"build/shifted/{target_name}")
        # Build sin trucos (research CA3, CD2): los cuatro compilados con -DPORTABLE; los datos, en su sitio + un
        # relleno, y el código donde lo deje el enlazador (tools/shifted.py, SHIFT_MODE). Cada overlay se enlaza dos
        # veces: antes del SLUS, para sus entradas (`.pre`), y después, con los números del SLUS enlazado.
        pt = f"build/portable/{exe}"
        link_objs = portable_outs if exe in PORTABLE_EXES else matching_outs
        ld_deps = list(orig_elfs)
        if exe in PORTABLE_EXES:
            ld_deps += [o for o in portable_outs if o.startswith("build/portable/")]
        ovls = [e for e in units["executables"] if e != "slus_009.74"]
        common_deps = (f"{ld_script} {' '.join(extra_ld)} tools/shifted.py tools/common.py tools/objfile.py "
                       f"config/units.json {' '.join(splat_symbol_files(cfg))}")
        fix_deps = ""
        if exe == "slus_009.74":
            ld_deps += [f"build/portable/{e}.pre.elf" for e in ovls]
            fix_deps = " ".join(f"build/portable/{e}.pre.elf" for e in ovls)
        else:
            lines.append(f"build {pt}.pre.ld {pt}.pre.syms.ld: port_ld_pre | {' '.join(ld_deps)} {common_deps}")
            lines.append(f"  exe = {exe}")
            lines.append(f"build {pt}.pre.elf | {pt}.pre.map: ld {' '.join(link_objs)} | {pt}.pre.ld "
                         f"{pt}.pre.syms.ld")
            lines.append(f"  ldscript = {pt}.pre.ld")
            lines.append(f"  ldextra = -T {pt}.pre.syms.ld")
            lines.append(f"  map = {pt}.pre.map")
            ld_deps.append("build/portable/slus_009.74.elf")
            fix_deps = f"{pt}.pre.elf"
        lines.append(f"build {pt}.ld {pt}.syms.ld: port_ld | {' '.join(ld_deps)} {common_deps}")
        lines.append(f"  exe = {exe}")
        lines.append(f"build {pt}.elf | {pt}.map: ld {' '.join(link_objs)} | {pt}.ld {pt}.syms.ld")
        lines.append(f"  ldscript = {pt}.ld")
        lines.append(f"  ldextra = -T {pt}.syms.ld")
        lines.append(f"  map = {pt}.map")
        lines.append(f"build {pt}.raw: objcopy {pt}.elf")
        lines.append(f"build build/portable/{target_name}: port_fix {pt}.raw | {pt}.elf {' '.join(orig_elfs)} "
                     f"{fix_deps} tools/shifted.py tools/common.py")
        lines.append(f"  exe = {exe}")
        portable.append(f"build/portable/{target_name}")
        # Objetos de comparación para objdiff y tools/try_func.py: target = objeto del build verificado
        # (copiado a expected/), base = solo el C decompilado (-DSKIP_ASM).
        for src, u in sorted(unit_by_src.items()):
            rel = src[:-2]
            expected = f"expected/{rel}.o"
            base = f"build/skipasm/{rel}.o"
            lines.append(f"build {expected}: copy build/{rel}.o || build/{exe}.ok")
            d = cfg["defaults"]
            lines += emit_cc(base, src, u, d, "-DSKIP_ASM", includes,
                             [stamp, splat_stamp])
            report_objs += [expected, base]
            objdiff_units.append({
                "name": f"{exe}/{Path(rel).relative_to('src')}",
                "target_path": expected,
                "base_path": base,
                "metadata": {"progress_categories": [u["category"]],
                             "source_path": src},
            })
        lines.append("")

    lines.append(f"build build.ninja: configure | {' '.join(sorted(set(regen_inputs)))}")
    lines.append(f"build report: phony {' '.join(report_objs)}")
    lines.append(f"build shifted: phony {' '.join(shifted)}")
    lines.append(f"build portable: phony {' '.join(portable)}")
    lines.append(f"default {' '.join(defaults)}")
    (ROOT / "build.ninja").write_text("\n".join(lines) + "\n", encoding="utf-8")
    objdiff = {
        "$schema": "https://raw.githubusercontent.com/encounter/objdiff/main/config.schema.json",
        "custom_make": ".venv/bin/ninja",
        "custom_args": ["report"],
        "build_target": False,
        "build_base": True,
        "watch_patterns": ["*.c", "*.h", "*.json", "*.txt", "*.yaml"],
        "progress_categories": [{"id": "game", "name": "Juego"}, {"id": "sdk", "name": "SDK"}],
        "units": objdiff_units,
    }
    (ROOT / "objdiff.json").write_text(json.dumps(objdiff, indent=2) + "\n", encoding="utf-8")
    print("build.ninja generado")
    return 0


if __name__ == "__main__":
    sys.exit(main())
