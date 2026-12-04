#!/usr/bin/env python3
"""Build desplazado: `ninja shifted` (eje D de la auditoría, research BX1).

Los mismos objetos del build verificado, enlazados con todo movido: PAD bytes de relleno delante del `.text` y
del `.data` de cada ejecutable, el punto de carga de los overlays detrás del SLUS que crece y el `.bss` del SLUS
detrás del overlay más grande que crece. Los números que cruzan de un ejecutable a otro (lo que los overlays
llaman y leen del SLUS, su `.bss`, los datos de los overlays que lee el dibujo del SLUS, las entradas `*_entry`
que fija `main_text2.c`) se regeneran con el mismo desplazamiento. Si el juego hace lo mismo que el original, no
queda ninguna dirección fija.

Pasos (los escribe tools/configure.py en build.ninja; salida en build/shifted/):
  shifted.py ld EXE          EXE.ld (el de splat con el relleno y las direcciones de segmento movidas) y
                             EXE.syms.ld (los undefined_*_auto de splat con los números regenerados)
  shifted.py fix EXE RAW OUT comprueba cada símbolo del ELF desplazado contra el desplazamiento calculado y
                             escribe el ejecutable (SLUS: cabecera PS-X EXE, __new_handler y su tamaño original)
  shifted.py addr EXE 0xDIR  la dirección desplazada (los `or32` de los guiones de mando)

El desplazamiento se calcula, no se lee del enlace: se sabe dónde va cada relleno (los símbolos `*_TEXT_START` y
`*_DATA_START` del enlace original), y `fix` comprueba que el enlace dio lo mismo para todos los símbolos.

Con SHIFT_MODE=portable en el entorno (`ninja portable`, research CA3, CD2), lo mismo para el build sin trucos de
matching: los cuatro ejecutables compilados con -DPORTABLE, cuyo código mide otra cosa. El código queda donde lo deje
el enlazador y cada zona de datos empieza un relleno fijo más arriba que en el original (PORTABLE_PAD en los overlays,
el mismo número en los tres porque el dibujo del SLUS lee datos de los overlays en las mismas direcciones;
PORTABLE_MAIN_PAD delante de las dos zonas de datos del SLUS); el .bss del SLUS sube detrás. Como el código del SLUS
ya no está donde se calcula, los overlays toman sus números del SLUS ya enlazado; y el SLUS necesita las entradas
`*_entry` de los overlays, que no dependen de esos números: primero cada overlay se enlaza con los números calculados
(`ld EXE --pre`, solo para leer sus entradas), luego el SLUS y al final cada overlay con los del SLUS (`fix`
comprueba que sus entradas no cambian). `fix` no comprueba los símbolos del código (todo lo demás, sí). Salida en
build/portable/.
"""

from __future__ import annotations

import os
import re
import struct
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common  # noqa: E402

PAD = 0x80
# Dónde va el relleno: delante de estos símbolos de sección del enlace de splat. En el SLUS, el principio del código
# (lo mueve todo) y de las dos zonas de datos; 3 × 0x80 caben en los 0x270 bytes a cero del final del archivo
# (g_OverlayArea), así que SLUS_009.74 sigue ocupando sus 85 sectores. En cada overlay, 2 × 0x80 caben en el último
# sector (holgura: SHELL 344 bytes, LEVEL2P 480, LEVEL 752): el disco desplazado no cambia ningún LBA.
PADS = {
    "slus_009.74": ["main_TEXT_START", "main_lib_DATA_START", "main2_DATA_START"],
    "shell": ["shell_TEXT_START", "shell_DATA_START"],
    "level": ["level_TEXT_START", "level_DATA_START"],
    "level2p": ["level2p_TEXT_START", "level2p_DATA_START"],
}
MAIN = "slus_009.74"
BSS_PAD = 0x80  # entre el final del overlay más grande y el .bss del SLUS (CdLoadFile escribe un byte de más)
# Punteros crudos que splat no puede escribir como símbolo (research BV1, BX1): se reubican aquí, como lo haría
# el enlazador. __new_handler apunta a una función pegada a ChangeClearRCnt dentro de un INCLUDE_ASM del SDK.
RAW_POINTERS = {MAIN: ["__new_handler"]}
# Build sin trucos (SHIFT_MODE=portable): los datos de cada overlay, 0x100 más arriba. El código de PORTABLE mide
# hasta 0xC4 bytes más (LEVEL; LEVEL2P 0x7C: research CJ1), y con 0x100 cada archivo crece lo mismo que en
# `ninja shifted`: los mismos sectores y la misma carga, así que sus capturas sirven de control (research BX3, CA3).
# En el SLUS, 0x80 delante de cada zona de datos (el código sin trucos mide menos: research CD2); los overlays se
# cargan 0x100 más arriba.
PORTABLE_EXES = (MAIN, "shell", "level", "level2p")
PORTABLE_PAD = 0x100
PORTABLE_MAIN_PAD = 0x80
PORTABLE_MARKS = {MAIN: ["main_lib_DATA_START", "main2_DATA_START"], "shell": ["shell_DATA_START"],
                  "level": ["level_DATA_START"], "level2p": ["level2p_DATA_START"]}
# Lo que va delante de cada marca: el código (con su .rodata) de ese segmento, que en el build sin trucos es libre.
PORTABLE_FREE = {MAIN: [("main_lib_VRAM", "main_lib_DATA_START"), ("main2_VRAM", "main2_DATA_START")],
                 "shell": [("shell_VRAM", "shell_DATA_START")], "level": [("level_VRAM", "level_DATA_START")],
                 "level2p": [("level2p_VRAM", "level2p_DATA_START")]}
MODE = os.environ.get("SHIFT_MODE", "")
HEADER = 0x800
SECTOR = 0x800
LINKER_SYM = re.compile(r"^\w+_(ROM_START|ROM_END|VRAM|VRAM_END|(RODATA|TEXT|DATA|BSS)_(START|END|SIZE))$")
SYM_LINE = re.compile(r"^\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;")
SEG_LINE = re.compile(r"^(\s*\.(\w+)\s+)(0x[0-9A-Fa-f]+)(\s*:\s*AT\()")
BINUTILS = common.ROOT / "tools/bin/binutils/bin/mipsel-linux-gnu-"
OUT = Path("build/portable" if MODE == "portable" else "build/shifted")


def read_elf_symbols(elf: Path) -> dict[str, list[int]]:
    """Nombre -> valores (un nombre local puede repetirse en varios objetos)."""
    out: dict[str, list[int]] = {}
    text = subprocess.run([f"{BINUTILS}readelf", "-sW", str(elf)], check=True, capture_output=True,
                          text=True).stdout
    for line in text.splitlines():
        p = line.split()
        if len(p) == 8 and p[0].endswith(":") and p[0][:-1].isdigit() and p[6] != "UND" \
                and p[3] not in ("FILE", "SECTION"):
            out.setdefault(p[7], []).append(int(p[1], 16))
    return out


def one(syms: dict[str, list[int]], name: str) -> int:
    v = syms.get(name)
    if not v or len(v) != 1:
        raise SystemExit(f"shifted: el símbolo {name} no está (o está repetido) en el enlace original")
    return v[0]


class Layout:
    """Desplazamiento de cada dirección del original, por ejecutable."""

    def __init__(self, syms: dict[str, dict[str, list[int]]], pad: int = PAD, bss_pad: int = BSS_PAD,
                 ovl_pad: int | None = None, pads: dict[str, int] | None = None,
                 marks: dict[str, list[str]] | None = None):
        """`pads`/`marks` (build sin trucos): el relleno de cada ejecutable y delante de qué símbolos va."""
        self.syms = syms
        ovl_pad = pad if ovl_pad is None else ovl_pad
        self.pad = pads or {e: pad if e == MAIN else ovl_pad for e in PADS}
        self.marks = marks or PADS
        s = syms[MAIN]
        self.points = {e: sorted(one(syms[e], m) for m in self.marks[e]) for e in PADS}
        self.range = {MAIN: (one(s, "main_VRAM"), one(s, "main2_VRAM_END"))}
        self.base = {MAIN: 0}
        self.area = one(s, "g_OverlayArea")
        for e in PADS:
            if e != MAIN:
                self.range[e] = (one(syms[e], f"{e}_VRAM"), one(syms[e], f"{e}_VRAM_END"))
                if self.range[e][0] != self.area:
                    raise SystemExit(f"shifted: {e} no se carga en g_OverlayArea")
                self.base[e] = self._move(MAIN, self.area) - self.area
        self.bss = (one(s, "g_CrtSavedRa"), one(s, "g_BssEnd"))
        ovl_end = max(self.range[e][1] for e in PADS if e != MAIN)
        new_end = max(self._move(e, self.range[e][1]) for e in PADS if e != MAIN)
        if ovl_end > self.bss[0]:
            raise SystemExit("shifted: un overlay del original pasa del principio del .bss del SLUS")
        new_bss = (new_end + bss_pad + 0xF) & ~0xF
        self.bss_shift = new_bss - self.bss[0]

    def _move(self, exe: str, addr: int, strict: bool = False) -> int:
        """Dentro de la imagen de `exe`: la base más los rellenos que quedan delante (`strict`: sin el que va justo
        en esa dirección, para el principio de un segmento)."""
        return addr + self.base[exe] + sum(self.pad[exe] for a in self.points[exe] if a < addr or (a == addr and not strict))

    def owner(self, addr: int, seen_from: str) -> str | None:
        """Qué ejecutable mueve esta dirección vista desde `seen_from` (None: no se mueve)."""
        lo, hi = self.range[MAIN]
        if lo <= addr < hi and (seen_from == MAIN or addr < self.area):
            return MAIN
        if self.bss[0] <= addr <= self.bss[1]:
            return "bss"
        if self.area <= addr < self.bss[0]:
            if seen_from != MAIN:
                return seen_from if addr <= self.range[seen_from][1] else None
            return "overlay"
        return None

    def move(self, addr: int, seen_from: str) -> int:
        o = self.owner(addr, seen_from)
        if o is None:
            return addr
        if o == "bss":
            return addr + self.bss_shift
        if o == "overlay":  # el SLUS lee un dato de un overlay: el desplazamiento tiene que ser el mismo en todos
            cands = {self._move(e, addr) for e in PADS
                     if e != MAIN and self.range[e][0] <= addr <= self.range[e][1]}
            if len(cands) != 1:
                raise SystemExit(f"shifted: 0x{addr:08X}, que el SLUS lee de un overlay, se mueve distinto en cada "
                                 f"overlay ({sorted(hex(c) for c in cands)}): hace falta saber de cuál es")
            return cands.pop()
        return self._move(o, addr)

    def segment(self, exe: str, addr: int) -> int:
        return self._move(exe, addr, strict=True)


def transform_ld(text: str, exe: str, lay: Layout, pin: bool = False) -> str:
    """El linker script de splat con el relleno y las direcciones de segmento movidas. `pin` (build sin trucos): en vez
    de sumar el relleno, lleva el contador a la dirección calculada (el código de delante mide otra cosa; si no cabe,
    ld se para: «cannot move location counter backwards»). `.` cuenta desde el principio de la sección de la marca."""
    out, done = [], set()
    start = lay.segment(exe, lay.range[exe][0])
    for line in text.splitlines():
        m = SYM_LINE.match(line)
        if m and m.group(1) == "_gp":
            line = f"    _gp = 0x{lay.move(int(m.group(2), 16), exe):08X};"
        m = SEG_LINE.match(line)
        if m:
            start = lay.segment(exe, int(m.group(3), 16))
            line = f"{m.group(1)}0x{start:08X}{m.group(4)}{line[m.end():]}"
        stripped = line.strip()
        for mark in lay.marks[exe]:
            if stripped == f"{mark} = .;":
                if pin:  # dentro de una sección, `.` cuenta desde su principio
                    want = lay._move(exe, one(lay.syms[exe], mark))
                    out.append(f"        . = 0x{want - start:X}; /* {mark} = 0x{want:08X}, build sin trucos */")
                elif lay.pad[exe]:
                    out.append(f"        . += 0x{lay.pad[exe]:X}; /* relleno del build desplazado */")
                done.add(mark)
        out.append(line)
    missing = set(lay.marks[exe]) - done
    if missing:
        raise SystemExit(f"shifted: no están en el linker script de {exe}: {sorted(missing)}")
    return "\n".join(out) + "\n"


def gen_syms(lines: list[str], exe: str, lay: Layout, own_defined: set[str],
             absolutes: dict[str, int], entries: dict[str, int] | None = None,
             exact: MainExact | None = None) -> tuple[list[str], dict[str, int]]:
    """Los `nombre = 0x…;` de splat con los números regenerados. Los que ya define un objeto propio se quitan (en el
    original la asignación del script daba el mismo valor; aquí lo pondría en su sitio viejo). `absolutes`: los
    `absolute:True` de los archivos de símbolos del ejecutable: los que caen en la zona de los overlays (las entradas
    que cita el SLUS, con un .set en main_text2.c) se fijan aquí con su valor nuevo, que manda sobre el del .set.
    `entries`: ese valor, leído del overlay ya enlazado (build sin trucos), en vez de calculado. `exact` (build sin
    trucos, un overlay): los números del SLUS enlazado."""
    out, count = [], {"igual": 0, "movido": 0, "quitado": 0, "entrada": 0}
    for line in lines:
        m = SYM_LINE.match(line)
        if not m:
            continue
        name, addr = m.group(1), int(m.group(2), 16)
        if name in own_defined:
            count["quitado"] += 1
            continue
        if MODE == "portable" and lay.owner(addr, exe) == exe and in_ranges(addr, free_ranges(lay.syms[exe], exe)):
            raise SystemExit(f"shifted: {exe}: {name} = 0x{addr:08X} cae en su propio código libre sin que lo defina "
                             "un objeto: en el build sin trucos no se puede calcular")
        new = exact.get(name, addr) if exact and lay.owner(addr, exe) == MAIN else None
        if new is None:
            new = lay.move(addr, exe)
        count["igual" if new == addr else "movido"] += 1
        out.append(f"{name} = 0x{new:08X};")
    for name, addr in sorted(absolutes.items()):
        if lay.owner(addr, exe) != "overlay":
            continue  # p. ej. __main o D_80000000: los fija un .set del propio C, que se mueve (o no) con él
        ovls = [e for e in PADS if e != MAIN and lay.syms[e].get(name) == [addr]]
        if len(ovls) != 1:
            raise SystemExit(f"shifted: {name} = 0x{addr:08X} no es un símbolo de un solo overlay ({ovls})")
        new = entries[name] if entries and name in entries else lay._move(ovls[0], addr)
        out.append(f"{name} = 0x{new:08X}; /* entrada de {ovls[0]} */")
        count["entrada"] += 1
    return out, count


def check_symbols(orig: dict[str, list[int]], new: dict[str, list[int]], exe: str, lay: Layout,
                  free: list[tuple[int, int]] | None = None, expect: dict[str, int] | None = None) -> list[str]:
    """Cada símbolo de nombre único que está en los dos enlaces tiene que estar donde dice el desplazamiento.
    `free` (build sin trucos): los de esos tramos del original (su código) no se comprueban;
    `expect`: el valor que tiene que tener un símbolo, si no es el calculado (las entradas de los overlays sin trucos)."""
    bad = []
    for name, vals in orig.items():
        if len(vals) != 1 or len(new.get(name, [])) != 1 or LINKER_SYM.match(name) or name in ("_gp", "__romPos"):
            continue
        if free and in_ranges(vals[0], free):
            continue
        want = expect[name] if expect and name in expect else lay.move(vals[0], exe)
        if new[name][0] != want:
            bad.append(f"{name}: 0x{vals[0]:08X} -> 0x{new[name][0]:08X}, se esperaba 0x{want:08X}")
    return bad


def patch_main(raw: bytearray, orig_size: int, new_syms: dict[str, list[int]], orig_bin: bytes,
               orig_syms: dict[str, list[int]], lay: Layout, free: list[tuple[int, int]] | None = None) -> bytes:
    """SLUS: entrada de la cabecera, punteros crudos y el tamaño del archivo (los 0x270 bytes a cero del final caben
    en el relleno: se recortan si no llevan nada)."""
    vram0 = struct.unpack_from("<I", raw, 0x18)[0]
    struct.pack_into("<I", raw, 0x10, one(new_syms, "__start"))
    for name in RAW_POINTERS.get(MAIN, []):
        old_off = one(orig_syms, name) - vram0 + HEADER
        new_off = one(new_syms, name) - vram0 + HEADER
        old = struct.unpack_from("<I", orig_bin, old_off)[0]
        if struct.unpack_from("<I", raw, new_off)[0] != old:
            raise SystemExit(f"shifted: {name} no vale lo mismo que en el original")
        moved = exact_move(old, orig_syms, new_syms) if free and in_ranges(old, free) else lay.move(old, MAIN)
        struct.pack_into("<I", raw, new_off, moved)
    size = orig_size if len(raw) >= orig_size and not any(raw[orig_size:]) else -(-len(raw) // SECTOR) * SECTOR
    raw = raw[:size] + bytes(size - len(raw[:size]))
    struct.pack_into("<I", raw, 0x1C, size - HEADER)
    return bytes(raw)


def layout_from_build() -> Layout:
    """SHIFT_OVL_PAD (variable de entorno, para medir): otro relleno dentro de los overlays; 0 = cada overlay se mueve
    entero con g_OverlayArea y sus archivos no cambian de tamaño (research BX3). ninja no la ve: `touch tools/shifted.py`."""
    units = common.load_units()
    syms = {e: read_elf_symbols(common.ROOT / f"build/{e}.elf") for e in units["executables"]}
    if MODE == "portable":
        return portable_layout(syms)
    ovl_pad = int(os.environ["SHIFT_OVL_PAD"], 0) if os.environ.get("SHIFT_OVL_PAD") else None
    return Layout(syms, ovl_pad=ovl_pad)


def portable_layout(syms: dict[str, dict[str, list[int]]]) -> Layout:
    """El build sin trucos: las zonas de datos suben su relleno (PORTABLE_MAIN_PAD o PORTABLE_PAD); el código, libre."""
    pads = {e: (PORTABLE_MAIN_PAD if e == MAIN else PORTABLE_PAD) if e in PORTABLE_EXES else 0 for e in PADS}
    marks = {e: PORTABLE_MARKS[e] if e in PORTABLE_EXES else [] for e in PADS}
    return Layout(syms, pads=pads, marks=marks)


def free_ranges(syms: dict[str, list[int]], exe: str) -> list[tuple[int, int]]:
    """Build sin trucos: los tramos del original [desde, hasta) cuyo código queda donde lo deje el enlazador."""
    if MODE != "portable" or exe not in PORTABLE_EXES:
        return []
    return [(one(syms, a), one(syms, b)) for a, b in PORTABLE_FREE[exe]]


def in_ranges(addr: int, ranges: list[tuple[int, int]]) -> bool:
    return any(lo <= addr < hi for lo, hi in ranges)


def exact_move(addr: int, orig: dict[str, list[int]], new: dict[str, list[int]]) -> int:
    """Una dirección del original en el enlace nuevo, por el símbolo de nombre único más cercano por debajo (el código
    libre del build sin trucos, donde el desplazamiento no se calcula)."""
    best = None
    for name, vals in orig.items():
        if len(vals) == 1 and vals[0] <= addr and len(new.get(name, [])) == 1 and not LINKER_SYM.match(name) \
                and (best is None or vals[0] > orig[best][0]):
            best = name
    if best is None:
        raise SystemExit(f"shifted: no hay símbolo por debajo de 0x{addr:08X}")
    return new[best][0] + addr - orig[best][0]


def splat_paths(exe: str) -> dict:
    import yaml
    units = common.load_units()
    with open(common.ROOT / units["executables"][exe]["splat"], encoding="utf-8") as f:
        return yaml.safe_load(f)["options"]


def defined_globals(ld_text: str) -> set[str]:
    objs = sorted(set(re.findall(r"(build/\S+?\.o)\(", ld_text)))
    text = subprocess.run([f"{BINUTILS}nm", "-g", "--defined-only", *objs], check=True, capture_output=True,
                          text=True, cwd=common.ROOT).stdout
    return {p[2] for p in (l.split() for l in text.splitlines()) if len(p) == 3}


def overlay_entries(elf: Path) -> dict[str, int]:
    return {n: v[0] for n, v in read_elf_symbols(elf).items() if n.endswith("_entry") and len(v) == 1}


def portable_entries(exe: str) -> dict[str, int] | None:
    """Build sin trucos, SLUS: las entradas `*_entry` de los overlays, de su enlace previo (`ld EXE --pre`)."""
    if MODE != "portable" or exe != MAIN:
        return None
    entries = {}
    for e in PORTABLE_EXES:
        if e != MAIN:
            entries.update(overlay_entries(common.ROOT / OUT / f"{e}.pre.elf"))
    return entries


class MainExact:
    """Build sin trucos, un overlay: los números del SLUS ya enlazado. Por nombre si lo tiene; si no y cae en su código
    libre (p. ej. VectorNormal, una entrada dentro de VectorNormalS), por el símbolo más cercano por debajo."""

    def __init__(self, orig: dict[str, list[int]], new: dict[str, list[int]]):
        self.orig, self.new = orig, new
        self.free = free_ranges(orig, MAIN)

    def get(self, name: str, addr: int) -> int | None:
        if len(self.new.get(name, [])) == 1:
            return self.new[name][0]
        if in_ranges(addr, self.free):
            return exact_move(addr, self.orig, self.new)
        return None


def main_exact(exe: str, pre: bool) -> MainExact | None:
    """Los números del SLUS sin trucos para un overlay; en el enlace previo (`pre`), ninguno: solo se leen las entradas."""
    if MODE != "portable" or exe == MAIN or MAIN not in PORTABLE_EXES or pre:
        return None
    return MainExact(read_elf_symbols(common.ROOT / f"build/{MAIN}.elf"),
                     read_elf_symbols(common.ROOT / OUT / f"{MAIN}.elf"))


def cmd_ld(exe: str, pre: bool = False) -> int:
    """`pre` (build sin trucos, un overlay): el enlace previo, con los números del SLUS calculados (EXE.pre.ld)."""
    lay = layout_from_build()
    opts = splat_paths(exe)
    ld_text = (common.ROOT / opts["ld_script_path"]).read_text(encoding="utf-8")
    out = common.ROOT / OUT
    out.mkdir(parents=True, exist_ok=True)
    portable = MODE == "portable" and exe in PORTABLE_EXES
    if portable:
        ld_text = ld_text.replace("build/src/", "build/portable/src/")
    stem = f"{exe}.pre" if pre else exe
    (out / f"{stem}.ld").write_text(transform_ld(ld_text, exe, lay, pin=portable), encoding="utf-8")
    lines = []
    for k in ("undefined_syms_auto_path", "undefined_funcs_auto_path"):
        if opts.get(k):
            lines += (common.ROOT / opts[k]).read_text(encoding="utf-8").splitlines()
    import objfile
    absolutes = {}
    for f in common.symbol_files(exe):
        for line in f.read_text(encoding="utf-8").splitlines():
            if "absolute:True" in line:
                absolutes.update(objfile.parse_symbol_lines([line]))
    syms, count = gen_syms(lines, exe, lay, defined_globals(ld_text), absolutes, portable_entries(exe),
                           main_exact(exe, pre))
    (out / f"{stem}.syms.ld").write_text("\n".join(syms) + "\n", encoding="utf-8")
    print(f"{exe}: " + ", ".join(f"{k} {v}" for k, v in count.items()))
    return 0


def cmd_fix(exe: str, raw_path: str, out_path: str) -> int:
    lay = layout_from_build()
    units = common.load_units()
    new_syms = read_elf_symbols(common.ROOT / OUT / f"{exe}.elf")
    free = free_ranges(lay.syms[exe], exe)
    expect = portable_entries(exe) or {}
    ex = main_exact(exe, False)
    if ex:  # los números del SLUS que el overlay tomó del SLUS enlazado
        for name, vals in lay.syms[exe].items():
            if len(vals) == 1 and lay.owner(vals[0], exe) == MAIN and ex.get(name, vals[0]) is not None:
                expect[name] = ex.get(name, vals[0])
    bad = check_symbols(lay.syms[exe], new_syms, exe, lay, free, expect)
    if free and exe != MAIN:  # las entradas que el SLUS tomó del enlace previo
        pre = overlay_entries(common.ROOT / OUT / f"{exe}.pre.elf")
        bad += [f"{n}: 0x{v:08X} en el enlace previo, 0x{new_syms[n][0]:08X} en el final"
                for n, v in pre.items() if new_syms.get(n) != [v]]
    if bad:
        print(f"shifted: {exe}: {len(bad)} símbolos fuera de su sitio:\n  " + "\n  ".join(bad[:20]), file=sys.stderr)
        return common.EXIT_RECIPE
    raw = bytearray(Path(raw_path).read_bytes())
    target = common.ROOT / units["executables"][exe]["target"]
    if exe == MAIN:
        data = patch_main(raw, target.stat().st_size, new_syms, target.read_bytes(), lay.syms[exe], lay, free)
    else:
        data = bytes(raw)
        end = lay.range[exe][1]
        if lay._move(exe, end) + 1 > lay.bss[0] + lay.bss_shift:  # +1: el byte de buf[size] = 0 de CdLoadFile
            print(f"shifted: {exe} pisa el .bss del SLUS desplazado", file=sys.stderr)
            return common.EXIT_RECIPE
    Path(out_path).write_bytes(data)
    orig = target.stat().st_size
    fits = -(-len(data) // SECTOR) <= -(-orig // SECTOR)
    print(f"{exe}: {len(data)} bytes ({len(data) - orig:+d}; {'cabe' if fits else 'NO cabe'} en sus sectores del disco)")
    return 0


def main(argv: list[str]) -> int:
    if len(argv) >= 2 and argv[0] == "ld":
        return cmd_ld(argv[1], pre="--pre" in argv[2:])
    if len(argv) == 4 and argv[0] == "fix":
        return cmd_fix(*argv[1:])
    if len(argv) == 3 and argv[0] == "addr":
        print(f"{layout_from_build().move(int(argv[2], 16), argv[1]):08X}")
        return 0
    print(__doc__, file=sys.stderr)
    return common.EXIT_RECIPE


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
