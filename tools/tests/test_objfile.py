"""Tests de la normalización de funciones (tools/objfile.py) con ensamblador sintético."""

import subprocess
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import objfile  # noqa: E402

AS = Path(str(objfile.BINUTILS) + "as")
pytestmark = pytest.mark.skipif(not AS.exists(), reason="binutils no instaladas (tools/setup.sh)")

TEMPLATE = """
.set noreorder
.set noat
.text
.globl f
.type f, @function
.ent f
f:
    lui $v0, %hi({sym})
    lw $v0, %lo({sym})($v0)
    jal {call}
    nop
    jr $ra
    {last}
.end f
.size f, . - f
"""


def build(tmp_path: Path, name: str, sym="D_80001000", call="func_80002000",
          last="nop") -> objfile.Function:
    src = tmp_path / f"{name}.s"
    src.write_text(TEMPLATE.format(sym=sym, call=call, last=last))
    obj = tmp_path / f"{name}.o"
    subprocess.run([str(AS), "-march=r3000", "-G0", "-o", str(obj), str(src)], check=True)
    [fn] = objfile.functions(obj)
    return fn


def norm(fn, named=None):
    named = named or {}
    return objfile.normalize(fn, lambda n: objfile.resolve_by_name(n, named), 0x80003000)


def test_rename_does_not_change_fingerprint(tmp_path):
    a = norm(build(tmp_path, "a"))
    b = norm(build(tmp_path, "b", sym="gPlayerCount", call="InitPlayer"),
             {"gPlayerCount": 0x80001000, "InitPlayer": 0x80002000})
    assert a == b


def test_symbol_plus_addend_resolves_to_same_address(tmp_path):
    a = norm(build(tmp_path, "a"))
    b = norm(build(tmp_path, "b", sym="D_80000FF0+0x10"))
    assert a == b


def test_instruction_change_is_detected(tmp_path):
    a = norm(build(tmp_path, "a"))
    b = norm(build(tmp_path, "b", last="addiu $v0, $v0, 1"))
    assert a["code_sha256"] != b["code_sha256"]


def test_different_target_is_detected(tmp_path):
    a = norm(build(tmp_path, "a"))
    b = norm(build(tmp_path, "b", sym="D_80001004"))
    assert a["code_sha256"] == b["code_sha256"]
    assert a["relocs"] != b["relocs"]


# Versión con el `sw` ya colocado a mano en el hueco del `jal` (noreorder).
HAND_ORDERED = """
.set noreorder
.set noat
.text
.globl f
.type f, @function
.ent f
f:
    lui $at, %hi(D_80001000)
    jal func_80002000
    sw $zero, %lo(D_80001000)($at)
    jr $ra
    nop
.end f
.size f, . - f
"""

# La misma función escrita como la emite cc1: gas (.set reorder, -O2) expande el `sw` con
# $at, lo mueve al hueco del `jal` y emite las relocalizaciones en otro orden.
GAS_REORDERED = (".text\n.globl f\n.type f, @function\n.ent f\nf:\n"
                 "    sw $zero, D_80001000\n    jal func_80002000\n    jr $ra\n"
                 ".end f\n.size f, . - f\n")


def assemble(tmp_path, name, src, opt="-O2"):
    p = tmp_path / f"{name}.s"
    p.write_text(src)
    obj = p.with_suffix(".o")
    subprocess.run([str(AS), "-march=r3000", opt, "-G0", "-o", str(obj), str(p)], check=True)
    [fn] = objfile.functions(obj)
    return fn


def test_gas_reordered_relocs_give_same_fingerprint(tmp_path):
    a = assemble(tmp_path, "a", HAND_ORDERED)
    b = assemble(tmp_path, "b", GAS_REORDERED)
    # gas realmente emite las relocalizaciones fuera de orden (si no, el test no prueba nada)
    assert [r.offset for r in b.relocs] != sorted(r.offset for r in b.relocs)
    assert a.words == b.words
    assert norm(a) == norm(b)


def test_hoisted_luis_pair_with_their_own_lo16(tmp_path):
    """Dos `lui` adelantados contra el mismo símbolo con mitades altas distintas."""
    src = """
.set noreorder
.set noat
.text
.globl f
.type f, @function
.ent f
f:
    lui $a0, %hi(D_80001000)
    lui $a1, %hi(D_80001000+0x10000)
    addiu $a0, $a0, %lo(D_80001000)
    addiu $a1, $a1, %lo(D_80001000+0x10000)
    jr $ra
    nop
.end f
.size f, . - f
"""
    fp = norm(assemble(tmp_path, "h", src))
    assert [t[2] for t in fp["relocs"]] == ["0x80001000", "0x80011000",
                                           "0x80001000", "0x80011000"]


def test_global_dot_label_in_text_resolves_as_text_offset(tmp_path):
    """splat exporta etiquetas `.L…` como globales; un salto desde otra función hacia una de
    ellas se resuelve por la dirección de su nombre, no como sección desconocida."""
    src = """
.set noreorder
.set noat
.text
.globl f
.type f, @function
.ent f
f:
    j .L00000010
    nop
.end f
.size f, . - f
.globl g
.type g, @function
.ent g
g:
    nop
    nop
.globl .L00000010
.L00000010:
    jr $ra
    nop
.end g
.size g, . - g
"""
    p = tmp_path / "l.s"
    p.write_text(src)
    obj = p.with_suffix(".o")
    subprocess.run([str(AS), "-march=r3000", "-G0", "-o", str(obj), str(p)], check=True)
    f = next(fn for fn in objfile.functions(obj) if fn.name == "f")
    assert f.relocs and not f.relocs[0].is_section
    # sin enlazar ni conocer la sección: el nombre de splat lleva la dirección
    fp = objfile.normalize(f, lambda n: objfile.resolve_by_name(n, {}), 0x80001000)
    assert fp["relocs"][0][2] == "0x00000010"  # R_MIPS_26 hacia .L00000010


def test_local_branch_matches_original_pc16_reloc():
    # Original (asm): `beqz` a una etiqueta de tabla de saltos, con R_MIPS_PC16 y campo a cero.
    # C: el mismo salto resuelto por el ensamblador, sin relocalización.
    beqz, nop = 0x10400000, 0
    orig = objfile.Function("f", 0, 16, [beqz, nop, nop, nop], [objfile.Reloc(0, "R_MIPS_PC16", ".L80001008", False)])
    mine = objfile.Function("f", 0, 16, [beqz | 1, nop, nop, nop], [])
    want = objfile.normalize(orig, lambda n: 0x80001008, 0x80001000)
    assert objfile.normalize(mine, lambda n: None, 0x80001000) != want
    assert objfile.normalize(mine, lambda n: None, 0x80001000, local_branches=[0]) == want
    # otro destino: el código enmascarado coincide, pero el destino no
    other = objfile.Function("f", 0, 16, [beqz | 2, nop, nop, nop], [])
    got = objfile.normalize(other, lambda n: None, 0x80001000, local_branches=[0])
    assert got["code_sha256"] == want["code_sha256"] and got["relocs"] != want["relocs"]


def test_hi16_emitted_after_its_lo16_takes_the_previous_lo16():
    """gas puede emitir el HI16 detrás de su LO16 (Attachment_SetGteMatrix, research AQ2):
    `g_DrawCtx+0x21E4` debe resolver igual que una etiqueta en esa dirección."""
    words = [0] * 4
    words[1] = 0x3C020000            # lui  $v0, %hi(sym+0x21E4) -> 0
    words[3] = 0x244221E4            # addiu $v0, $v0, %lo(sym+0x21E4)
    relocs = [objfile.Reloc(12, "R_MIPS_LO16", "g_DrawCtx", False),
              objfile.Reloc(4, "R_MIPS_HI16", "g_DrawCtx", False)]
    fn = objfile.Function("f", 0, 16, words, relocs)
    fp = objfile.normalize(fn, lambda n: {"g_DrawCtx": 0x8009A620}.get(n))
    assert sorted(t[2] for t in fp["relocs"]) == ["0x8009C804", "0x8009C804"]
