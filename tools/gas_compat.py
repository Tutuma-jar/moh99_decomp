#!/usr/bin/env python3
"""Filtro entre cc1 y GNU as: reproduce las codificaciones del GNU as de 1997-1999.

El juego se ensambló con GNU as (research R1 de la feature 001), no con ASPSX. Las binutils
actuales codifican algunas pseudoinstrucciones de otra forma; aquí se reescriben a la forma
antigua antes de ensamblar:
  - `move $a,$b` -> `addu $a,$b,$0` (las binutils modernas usan `or`).
  - `div`/`divu`/`rem`/`remu` de 3 operandos -> la expansión antigua, con la división antes de
    la comprobación de división por cero.
  - Etiqueta entre una carga y la instrucción que usa el registro cargado: el as de la época
    dejaba la etiqueta DELANTE del `nop` de retardo de carga; el moderno la mueve detrás. Aquí
    se escribe el `nop` a mano tras la etiqueta (clase `LabelNop`; no en las unidades de gcc 2.7.2).
  - `mflo`/`mfhi` final de la expansión de `div`/`rem`: si la siguiente instrucción lee su
    registro, el as de la época metía un `nop` entre ambas (clase `DivNop`).
  - `li.d` a registros enteros: la palabra baja delante (`li`), no la alta.
  - el as de la época no rellenaba los huecos de retardo: deja un `nop` donde cc1 no ha metido nada; el
    moderno mueve ahí la instrucción anterior (clase `NoSwap`; solo con gcc 2.8.1).
Lee ensamblador de stdin y lo escribe en stdout. Argumento opcional: el compilador de la unidad
(`cc.sh` lo pasa); `DivNop` y `NoSwap` solo se aplican con gcc 2.8.1 (los overlays). Las bibliotecas de PSY-Q (gcc
2.7.2) se ensamblaron con otro programa: la etiqueta va detrás del `nop` y un `swr` sí va al hueco, como
los deja el as moderno (research BA).

Por verificar cuando aparezcan en funciones decompiladas: otras macros cuya expansión pueda
haber cambiado desde las binutils de la época (mul, la/li de 32 bits). Si una función no
coincide solo por eso, se añade aquí la regla con su evidencia y un test.
"""

import re
import struct
import sys

MOVE = re.compile(r"^(\s*)move(\s+)(\$\w+)\s*,\s*(\$\w+)(\s*(?:#.*)?)$")


# div/divu/rem/remu de 3 operandos: las binutils de la época expandían la macro poniendo
# primero la división y después la comprobación de división por cero con `nop` en el hueco
# (`div $0,s,t; bnez t,1f; nop; break 7`); las modernas meten la división en el hueco del
# `bnez`. En el juego hay 139 `div` y 7 `divu` así.
DIV = re.compile(r"^(\s*)(div|divu|rem|remu)(\s+)(\$\w+)\s*,\s*(\$\w+)\s*,\s*(\$\w+)(\s*(?:#.*)?)$")


def expand_div(ind: str, op: str, d: str, s: str, t: str) -> str:
    signed = op in ("div", "rem")
    lines = [".set\tpush", ".set\tnoreorder", ".set\tnoat",
             f"{'div' if signed else 'divu'}\t$0,{s},{t}",
             f"bnez\t{t},1f", "nop", "break\t7", "1:"]
    if signed:  # división con signo: también INT_MIN / -1
        lines += ["addiu\t$1,$0,-1", f"bne\t{t},$1,2f", "lui\t$1,0x8000",
                  f"bne\t{s},$1,2f", "nop", "break\t6", "2:"]
    lines += [f"{'mflo' if op.startswith('div') else 'mfhi'}\t{d}", ".set\tpop"]
    return "\n".join(ind + x for x in lines)


# `li.d` a un par de enteros (coma flotante por software): el as de la época cargaba primero la palabra baja
# con `li`; el moderno, primero la alta y un cero con `move` (PmEval_ShowOverall de SHELL).
LI_D = re.compile(r"^(\s*)li\.d\s+\$(\d+)\s*,\s*([-+.\deE]+)\s*$")


def expand_li_d(ind: str, reg: int, value: str) -> str:
    lo, hi = struct.unpack("<II", struct.pack("<d", float(value)))
    return f"{ind}li\t${reg},{lo:#x}\n{ind}li\t${reg + 1},{hi:#x}"


def convert(line: str) -> str:
    m = LI_D.match(line)
    if m:
        return expand_li_d(m.group(1), int(m.group(2)), m.group(3))
    m = DIV.match(line)
    if m and m.group(4) not in ("$0", "$zero"):  # `div $0,s,t` ya es la instrucción
        return expand_div(m.group(1), m.group(2), m.group(4), m.group(5), m.group(6))
    m = MOVE.match(line)
    if m:
        return f"{m.group(1)}addu{m.group(2)}{m.group(3)},{m.group(4)},$0{m.group(5)}"
    return line


# Etiqueta delante del `nop` de retardo de carga. En los cuatro binarios, toda etiqueta situada
# entre una carga y el uso del registro queda delante del `nop` (LEVEL 103 casos, LEVEL2P 116,
# SHELL 286; detrás, ninguno): `lw a0,4(v0)` / etiqueta / `nop` / `lw v0,0xC(a0)`. El as moderno
# mueve las etiquetas pendientes detrás de los `nop` que inserta, así que un salto a la etiqueta
# se ahorra el `nop` y la reubicación cambia. Para reproducirlo se emite el `nop` explícito
# después de la etiqueta cuando el as lo iba a insertar: en modo reorder y si la primera
# instrucción máquina de lo que sigue lee el registro cargado.
REGNUM = {n: i for i, n in enumerate(
    "zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra".split())}
REGNUM["s8"] = 30
LOADS = {"lw", "lh", "lhu", "lb", "lbu", "lwl", "lwr", "mfc0", "mfc2", "cfc2"}
MEMOPS = {"lw", "lh", "lhu", "lb", "lbu", "lwl", "lwr", "sw", "sh", "sb", "swl", "swr"}
# Primer operando = destino que no se lee (con 3 operandos, o 2 en las que son de 2 por naturaleza).
DEST3 = {"addu", "addiu", "add", "addi", "subu", "sub", "and", "andi", "or", "ori", "xor", "xori",
         "nor", "slt", "slti", "sltu", "sltiu", "sll", "srl", "sra", "sllv", "srlv", "srav",
         "seq", "sne", "sge", "sgeu", "sgt", "sgtu", "sle", "sleu", "mul"}
DEST2 = {"lui", "li", "la", "move", "neg", "negu", "not", "abs", "mflo", "mfhi"} | LOADS
COP_WRITE = {"mtc0", "mtc2", "ctc2"}   # el segundo operando es un registro del coprocesador
INSN = re.compile(r"^\s+([a-z][a-z0-9]*)\b\s*([^#]*)")
LABEL = re.compile(r"^\s*[\w$.]+:\s*(#.*)?$")
REG = re.compile(r"\$(\w+)")
SIMPLE_MEM = re.compile(r"(-?(?:0x[0-9a-fA-F]+|\d+))?\(\$\w+\)")   # desplazamiento(registro)


def _regs(text: str) -> set:
    out = set()
    for r in REG.findall(text):
        if r.isdigit():
            out.add(int(r))
        elif r in REGNUM:
            out.add(REGNUM[r])
    return out


def _operands(args: str) -> list:
    return [a.strip() for a in args.split(",")] if args.strip() else []


def reads_reg(op: str, args: str, reg: int) -> bool:
    """¿La primera instrucción máquina de `op args` lee el registro `reg`?"""
    ops = _operands(args)
    if op in MEMOPS and len(ops) == 2:
        m = SIMPLE_MEM.fullmatch(ops[1])
        if not m or not -0x8000 <= int(m.group(1) or "0", 0) <= 0x7FFF:
            return False                  # dirección simbólica o desplazamiento largo: empieza por `lui`
    if op in COP_WRITE:
        return reg in _regs(ops[0]) if ops else False
    if op in ("mfc0", "mfc2", "cfc2"):
        return False
    if (op in DEST3 and len(ops) >= 3) or (op in DEST2 and len(ops) >= 2):
        if op in DEST3 and re.fullmatch(r"-?(0x[0-9a-fA-F]+|\d+)", ops[2]):
            v = int(ops[2], 0)
            lim = (0, 0xFFFF) if op in ("and", "andi", "or", "ori", "xor", "xori") else (-0x8000, 0x7FFF)
            if not lim[0] <= v <= lim[1]:
                return False              # inmediato de 32 bits: empieza cargándolo en $at
        ops = ops[1:]
    return any(reg in _regs(o) for o in ops)


class LabelNop:
    """Filtro con estado, línea a línea (después de `convert`)."""

    def __init__(self):
        self.reorder = True
        self.stack = []
        self.load = None      # registro destino de la última instrucción, si fue una carga
        self.label = False    # hay una etiqueta entre esa carga y la línea actual
        self.first = False    # la línea actual es la primera instrucción de un bloque noreorder

    def feed(self, line: str) -> list:
        code = line.split("#", 1)[0].strip()
        if not code:
            return [line]
        if LABEL.match(line):
            self.label = self.load is not None
            return [line]
        if code.startswith("."):
            d = code.split()
            if d[0] != ".set":
                self.load, self.label = None, False
                return [line]
            arg = d[1] if len(d) > 1 else ""
            if arg == "push":
                self.stack.append(self.reorder)
            elif arg == "pop":
                if self.stack:
                    self.reorder = self.stack.pop()
                self.load, self.label = None, False
            elif arg == "reorder":
                self.reorder = True
            elif arg == "noreorder":
                # Comprobado con el as 2.35: si la primera instrucción del bloque lee el registro
                # de la carga pendiente, mete el `nop` al abrirlo, delante de una etiqueta que haya
                # entre medias; el as antiguo lo dejaba detrás. Se decide en esa instrucción.
                self.reorder = False
                self.first = True
                return [line]
            return [line]
        m = INSN.match(line)
        if not m:
            self.load, self.label = None, False
            return [line]
        op, args = m.group(1), m.group(2)
        out = [line]
        if (self.reorder or self.first) and self.label and self.load is not None and reads_reg(op, args, self.load):
            out = ["\tnop"] + out
        self.label = self.first = False
        ops = _operands(args)
        dest = _regs(ops[0]) if op in LOADS and ops else set()
        self.load = dest.pop() if len(dest) == 1 else None
        return out


# `nop` tras el `mflo`/`mfhi` final de la expansión de `div`/`rem`. En los cuatro binarios, cuando
# la instrucción siguiente lee el registro destino, siempre hay `nop` entre ambas (18 de 18) y,
# cuando no lo lee, nunca (92; los 12 restantes con `nop` son el riesgo de HI/LO por un
# `mult`/`div` a menos de dos instrucciones). Un `mflo` que emite cc1 por su cuenta no lleva ese
# `nop` (374 casos leídos sin él): es propio de la macro. Con una etiqueta en medio no se toca
# nada (no hay casos con lectura para comprobarlo). Solo en los overlays (gcc 2.8.1): el SDK del
# SLUS no lo hace (`ratan2`: `mflo $a0` / `sll $v0,$a0,1`) y en el código de juego del SLUS no
# quedan casos para comprobarlo.
GAME_COMPILERS = ("gcc-2.8.1",)


class DivNop:
    """Filtro con estado, línea a línea (después de `convert`, antes de `LabelNop`)."""

    def __init__(self):
        self.dest = None      # registro destino del `mflo`/`mfhi` de una expansión de `div`

    def start(self, reg: str) -> None:
        r = _regs(reg)
        self.dest = r.pop() if len(r) == 1 else None

    def feed(self, line: str) -> list:
        if self.dest is None:
            return [line]
        code = line.split("#", 1)[0].strip()
        if not code:
            return [line]
        if code == ".set\tpop" or code == ".set pop":
            return [line]     # cierre de la propia expansión
        m = INSN.match(line) if not code.startswith(".") and not LABEL.match(line) else None
        dest, self.dest = self.dest, None
        if m and reads_reg(m.group(1), m.group(2), dest):
            return ["\tnop", line]
        return [line]


# El as de la época no rellenaba los huecos de retardo: en los overlays (gcc 2.8.1) los rellena siempre cc1 y, donde
# no puede (accesos volátiles, copias de estructura, `abs`, `lwl`/`swr`…), queda un `nop`. El as moderno mete
# ahí la instrucción anterior. Un `.set noreorder` / `.set reorder` vacío delante del salto vacía la cola del as y
# evita el intercambio. Los tres overlays son idénticos con la regla para todos los saltos (research BC1).
JUMPS = {"j", "jr", "jal", "jalr", "b", "bal", "beq", "bne", "beqz", "bnez", "bgez", "bltz",
         "blez", "bgtz", "bgezal", "bltzal"}


class NoSwap:
    """Filtro con estado, línea a línea (después de `DivNop`, antes de `LabelNop`)."""

    def __init__(self):
        self.reorder = True
        self.stack = []

    def feed(self, line: str) -> list:
        code = line.split("#", 1)[0].strip()
        if not code or LABEL.match(line):
            return [line]
        if code.startswith("."):
            d = code.split()
            if d[0] == ".set" and len(d) > 1:
                if d[1] == "push":
                    self.stack.append(self.reorder)
                elif d[1] == "pop" and self.stack:
                    self.reorder = self.stack.pop()
                elif d[1] in ("reorder", "noreorder"):
                    self.reorder = d[1] == "reorder"
            return [line]
        m = INSN.match(line)
        if m and m.group(1) in JUMPS and self.reorder:
            return ["\t.set\tnoreorder", "\t.set\treorder", line]
        return [line]


PSYQ_LIB_COMPILERS = "gcc-2.7.2"


def main(argv: list) -> int:
    state = LabelNop()
    div = DivNop()
    swap = NoSwap()
    psyq_lib = bool(argv) and argv[0].startswith(PSYQ_LIB_COMPILERS)
    game = bool(argv) and argv[0].startswith(GAME_COMPILERS)
    for line in sys.stdin:
        line = line.rstrip("\n")
        m = DIV.match(line)
        conv = convert(line)
        expanded = m is not None and conv != line
        for part in conv.split("\n"):
            for c in [part] if expanded else div.feed(part):
                for u in swap.feed(c) if game else [c]:
                    for out in [u] if psyq_lib else state.feed(u):
                        sys.stdout.write(out + "\n")
        if game and expanded:
            div.start(m.group(4))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
