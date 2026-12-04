"""Lectura de objetos ELF MIPS (little endian) y normalización de funciones.

Sirve a tools/fingerprints.py y tools/compare_units.py. Usa readelf/objcopy de las binutils
fijadas (tools/bin/binutils). Normalizar una función significa:
  - poner a cero los campos de cada instrucción que lleva relocalización (HI16/LO16/26/GPREL16);
  - resolver cada relocalización a una dirección absoluta (símbolo + addend), de modo que el
    resultado no depende de cómo se llame el símbolo (renombrar no cambia la huella).
Las relocalizaciones contra secciones locales (cadenas o tablas del propio .c) no tienen
dirección conocida sin enlazar: se registran como ("local", sección, addend).
"""

from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

import common

BINUTILS = common.ROOT / "tools/bin/binutils/bin/mipsel-linux-gnu-"
SPLAT_ADDR = re.compile(r"^(?:(?:func|D|jtbl|B|sub|alt|jlabel)_|\.L)([0-9A-Fa-f]{6,8})$")
# Etiquetas de splat (`.L8006199C`): empiezan por punto pero NO son secciones; su nombre lleva
# la dirección, así que se resuelven como cualquier otro símbolo de splat.
SPLAT_LABEL = re.compile(r"^\.L[0-9A-Fa-f]{8}$")


def run(*args: str) -> str:
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


@dataclass
class Reloc:
    offset: int        # desde el inicio de la sección
    type: str
    symbol: str        # nombre, o la sección si es una relocalización de sección
    is_section: bool


@dataclass
class Function:
    name: str
    offset: int
    size: int
    words: list[int]
    relocs: list[Reloc] = field(default_factory=list)


def section_bytes(obj: Path, section: str) -> bytes:
    with tempfile.NamedTemporaryFile() as tmp:
        subprocess.run([f"{BINUTILS}objcopy", "-O", "binary", "-j", section, str(obj), tmp.name],
                       check=True, capture_output=True)
        return Path(tmp.name).read_bytes()


def symbols(obj: Path) -> list[tuple[str, int, int, str, str, str]]:
    """(nombre, valor, tamaño, tipo, ámbito, índice de sección) de `readelf -sW`."""
    out = []
    for line in run(f"{BINUTILS}readelf", "-sW", str(obj)).splitlines():
        p = line.split()
        if len(p) >= 8 and p[0].endswith(":") and p[0][:-1].isdigit():
            out.append((p[7], int(p[1], 16), int(p[2], 0), p[3], p[4], p[6]))
    return out


def text_relocs(obj: Path, section: str = ".text") -> list[Reloc]:
    out: list[Reloc] = []
    in_text = False
    for line in run(f"{BINUTILS}readelf", "-rW", str(obj)).splitlines():
        if line.startswith("Relocation section"):
            in_text = f"'.rel{section}'" in line
            continue
        if not in_text:
            continue
        p = line.split()
        if len(p) >= 5 and re.fullmatch(r"[0-9a-f]{8}", p[0]):
            name = p[4]
            out.append(Reloc(int(p[0], 16), p[2], name,
                             name.startswith(".") and not SPLAT_LABEL.match(name)))
    return out


def text_section_index(obj: Path) -> str:
    for line in run(f"{BINUTILS}readelf", "-SW", str(obj)).splitlines():
        m = re.match(r"\s*\[\s*(\d+)\]\s+\.text\s", line)
        if m:
            return m.group(1)
    return ""


def functions(obj: Path) -> list[Function]:
    """Funciones de .text con sus palabras y relocalizaciones."""
    data = section_bytes(obj, ".text")
    idx = text_section_index(obj)
    syms = [s for s in symbols(obj) if s[3] == "FUNC" and s[5] == idx]
    syms.sort(key=lambda s: s[1])
    relocs = text_relocs(obj)
    out: list[Function] = []
    for i, (name, value, size, _t, _b, _n) in enumerate(syms):
        if size == 0:  # cc1 no siempre emite .size: hasta la siguiente función o el final
            size = (syms[i + 1][1] if i + 1 < len(syms) else len(data)) - value
        chunk = data[value:value + size]
        words = list(struct.unpack(f"<{len(chunk) // 4}I", chunk[: len(chunk) // 4 * 4]))
        # Se conserva el orden del ELF: addend() empareja cada HI16 con su LO16 según ese orden
        # (gas pone cada HI16 justo antes de su LO16). normalize() ordena el resultado.
        fr = [Reloc(r.offset - value, r.type, r.symbol, r.is_section)
              for r in relocs if value <= r.offset < value + size]
        out.append(Function(name, value, size, words, fr))
    return out


def _sext16(v: int) -> int:
    return struct.unpack("<h", struct.pack("<H", v & 0xFFFF))[0]


def addend(fn: Function, i: int) -> int:
    """Addend REL de la relocalización i. HI16/LO16 se combinan como AHL (hi << 16 + lo)."""
    r = fn.relocs[i]
    w = fn.words[r.offset // 4]
    if r.type == "R_MIPS_26":
        return (w & 0x03FFFFFF) << 2
    if r.type == "R_MIPS_PC16":
        # Destino relativo al PC: el campo del objeto ya codifica (destino - PC - 4) >> 2.
        return 0
    if r.type == "R_MIPS_GPREL16":
        return _sext16(w)
    if r.type == "R_MIPS_HI16":
        # Su LO16 es el siguiente del mismo símbolo; si gas lo emitió antes (el `lui` va en el
        # hueco de un salto tras el reorg), el anterior más cercano (research AQ2).
        lo = next((x for x in fn.relocs[i + 1:] if x.type == "R_MIPS_LO16"
                   and x.symbol == r.symbol), None) or \
            next((x for x in reversed(fn.relocs[:i]) if x.type == "R_MIPS_LO16"
                  and x.symbol == r.symbol), None)
        lo_val = 0 if lo is None else _sext16(fn.words[lo.offset // 4])
        return ((w & 0xFFFF) << 16) + lo_val
    if r.type == "R_MIPS_LO16":
        hi = next((x for x in reversed(fn.relocs[:i]) if x.type == "R_MIPS_HI16"
                   and x.symbol == r.symbol), None)
        hi_val = 0 if hi is None else (fn.words[hi.offset // 4] & 0xFFFF) << 16
        return hi_val + _sext16(w)
    return 0


def mask(word: int, rtype: str) -> int:
    if rtype == "R_MIPS_26":
        return word & 0xFC000000
    if rtype in ("R_MIPS_HI16", "R_MIPS_LO16", "R_MIPS_GPREL16", "R_MIPS_PC16"):
        return word & 0xFFFF0000
    return word


def resolve_by_name(name: str, named: dict[str, int]) -> int | None:
    """Dirección de un símbolo: config/symbols.txt o el sufijo de dirección de splat."""
    if name in named:
        return named[name]
    m = SPLAT_ADDR.search(name)
    return int(m.group(1), 16) if m else None


def normalize(fn: Function, resolve, fn_addr: int | None = None,
              section_base=None, local_branches=()) -> dict:
    """Huella normalizada: hash del código enmascarado + destinos de relocalización.

    resolve(nombre) -> dirección | None.  fn_addr: dirección real de la función (para resolver
    referencias a .text dentro de la propia función).  section_base(sección) -> dirección | None
    para objetos ya colocados (p. ej. el build original).
    local_branches: desplazamientos de saltos relativos que en el original llevan R_MIPS_PC16
    (su destino es una etiqueta de tabla de saltos, global en el asm) y que el compilador
    resuelve sin relocalización. Se tratan como si la llevaran: se enmascara el campo y el
    destino, calculado del propio salto, se compara con el de la huella.
    """
    words = list(fn.words)
    targets = []
    have = {r.offset for r in fn.relocs}
    for off in local_branches:
        k = off // 4
        if off in have or fn_addr is None or not 0 <= k < len(words):
            continue
        tgt = (fn_addr + off + 4 + (_sext16(words[k]) << 2)) & 0xFFFFFFFF
        words[k] = mask(words[k], "R_MIPS_PC16")
        targets.append([off, "R_MIPS_PC16", f"0x{tgt:08X}"])
    for i, r in enumerate(fn.relocs):
        k = r.offset // 4
        a = addend(fn, i)
        words[k] = mask(words[k], r.type)
        base: int | None
        if r.is_section:
            base = section_base(r.symbol) if section_base else None
            if base is None and r.symbol == ".text" and fn_addr is not None \
                    and fn.offset <= a < fn.offset + fn.size:
                base = fn_addr - fn.offset
        else:
            base = resolve(r.symbol)
        if base is None:
            targets.append([r.offset, r.type, "local" if r.is_section else "unresolved",
                            r.symbol, a])
            continue
        tgt = (base + a) & 0xFFFFFFFF
        if r.type == "R_MIPS_26":
            tgt &= 0x0FFFFFFF
        targets.append([r.offset, r.type, f"0x{tgt:08X}"])
    blob = struct.pack(f"<{len(words)}I", *words)
    # Orden por posición: GNU as puede emitir las relocalizaciones en otro orden al rellenar
    # huecos de retardo (p. ej. el R_MIPS_26 del `jal` antes que el HI16 del store que movió).
    targets.sort(key=lambda t: t[0])
    return {"size": fn.size, "code_sha256": hashlib.sha256(blob).hexdigest(), "relocs": targets}


SYMBOL_LINE = re.compile(r"\s*([A-Za-z_.$][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+|\d+)\s*;")


def parse_symbol_lines(lines) -> dict[str, int]:
    """Nombre -> dirección de líneas con formato de splat (`nombre = 0x...; // ...`)."""
    out: dict[str, int] = {}
    for line in lines:
        m = SYMBOL_LINE.match(line)
        if m:
            out[m.group(1)] = int(m.group(2), 0)
    return out


def read_symbols_txt(paths: Path | list[Path] = common.CONFIG / "symbols.txt") -> dict[str, int]:
    """Nombre -> dirección de uno o varios archivos de símbolos (los últimos mandan)."""
    out: dict[str, int] = {}
    for path in ([paths] if isinstance(paths, Path) else paths):
        if path.is_file():
            out.update(parse_symbol_lines(path.read_text(encoding="utf-8").splitlines()))
    return out
