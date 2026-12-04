"""Tests de tools/gas_compat.py."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import gas_compat  # noqa: E402


def test_move_becomes_addu():
    assert gas_compat.convert("\tmove\t$4,$0") == "\taddu\t$4,$0,$0"
    assert gas_compat.convert("\tmove\t$fp,$sp") == "\taddu\t$fp,$sp,$0"
    assert gas_compat.convert("\tmove\t$31, $2") == "\taddu\t$31,$2,$0"


def test_move_with_comment():
    assert gas_compat.convert("\tmove\t$2,$4\t\t# tmp") == "\taddu\t$2,$4,$0\t\t# tmp"


def test_other_lines_untouched():
    for line in ("\taddu\t$2,$3,$4", "\tlw\t$31,16($sp)", "move_label:", "\t.set\tnoreorder",
                 "\tjal\tmove"):
        assert gas_compat.convert(line) == line


def test_signed_div_old_expansion():
    out = gas_compat.convert("\tdiv\t$2,$5,$3").split("\n")
    ops = [x.strip().split("\t")[0] for x in out]
    # La división va antes de la comprobación, con nop en el hueco del bnez (as de la época).
    assert ops[:3] == [".set", ".set", ".set"]
    assert out[3] == "\tdiv\t$0,$5,$3"
    assert out[4:7] == ["\tbnez\t$3,1f", "\tnop", "\tbreak\t7"]
    assert "\tbreak\t6" in out  # INT_MIN / -1
    assert out[-2:] == ["\tmflo\t$2", "\t.set\tpop"]


def test_unsigned_and_rem():
    out = gas_compat.convert("\tdivu\t$2,$4,$5").split("\n")
    assert out[3] == "\tdivu\t$0,$4,$5" and "\tbreak\t6" not in out and out[-2] == "\tmflo\t$2"
    assert gas_compat.convert("\tremu\t$2,$4,$5").split("\n")[-2] == "\tmfhi\t$2"
    rem = gas_compat.convert("\trem\t$2,$4,$5").split("\n")
    assert rem[3] == "\tdiv\t$0,$4,$5" and "\tbreak\t6" in rem and rem[-2] == "\tmfhi\t$2"


def test_li_d_loads_low_word_first():
    # PmEval_ShowOverall de SHELL: 0.75 a $6/$7
    assert gas_compat.convert("\tli.d\t$6,7.50000000000000000000e-1") == "\tli\t$6,0x0\n\tli\t$7,0x3fe80000"
    assert gas_compat.convert("\tli\t$6,7") == "\tli\t$6,7"


def test_explicit_div_untouched():
    for line in ("\tdiv\t$0,$4,$5", "\tdivu\t$zero,$4,$5", "\tdiv\t$4,$5"):
        assert gas_compat.convert(line) == line


def _run(lines):
    st = gas_compat.LabelNop()
    return [o for line in lines for o in st.feed(line)]


def test_label_stays_before_load_delay_nop():
    src = ["\tlw\t$4,4($2)", "$L250:", "\tlw\t$2,12($4)"]
    assert _run(src) == ["\tlw\t$4,4($2)", "$L250:", "\tnop", "\tlw\t$2,12($4)"]


def test_no_nop_without_label_or_without_use():
    for src in (["\tlw\t$4,4($2)", "\tlw\t$2,12($4)"],              # sin etiqueta: lo pone el as
                ["\tlw\t$4,4($2)", "$L1:", "\tlw\t$2,12($5)"],      # no usa $4
                ["\tlw\t$4,4($2)", "$L1:", "\taddu\t$4,$5,$6"],     # $4 solo como destino
                ["\tlw\t$4,4($2)", "$L1:", "\tsw\t$4,D_80012345"],  # macro: empieza por lui $at
                ["\taddu\t$4,$5,$6", "$L1:", "\tlw\t$2,12($4)"],    # lo anterior no es una carga
                ["\tlw\t$4,4($2)", "\t.align\t2", "$L1:", "\tlw\t$2,12($4)"]):
        assert _run(src) == src


def test_label_nop_reads():
    assert gas_compat.reads_reg("sw", "$4,0($2)", 4)
    assert gas_compat.reads_reg("beq", "$2,$0,$L3", 2)
    assert gas_compat.reads_reg("addu", "$2,$2,1", 2)
    assert gas_compat.reads_reg("addu", "$a0,$v0", 4)          # forma de dos operandos: lee el destino
    assert gas_compat.reads_reg("lw", "$2,0($2)", 2)
    assert not gas_compat.reads_reg("lw", "$2,0($3)", 2)
    assert not gas_compat.reads_reg("li", "$2,5", 2)
    assert not gas_compat.reads_reg("lw", "$2,D_80012345($4)", 4)   # lui $at primero
    assert not gas_compat.reads_reg("sw", "$5,0x12345($4)", 5)
    assert gas_compat.reads_reg("sw", "$5,-4($4)", 4) and gas_compat.reads_reg("lw", "$5,($4)", 4)
    assert not gas_compat.reads_reg("addu", "$3,$2,0x12345", 2)  # inmediato largo: lui $at primero
    assert gas_compat.reads_reg("mtc2", "$9,$9", 9) and not gas_compat.reads_reg("mtc2", "$8,$9", 9)


def test_label_nop_noreorder_blocks():
    # la primera instrucción del bloque lee la carga: el as 2.35 mete el nop delante de la
    # etiqueta y el antiguo detrás; se escribe a mano detrás (func_8004C21C de SHELL)
    src = ["\tlw\t$2,0($4)", "$L5:", "\t.set\tnoreorder", "\t.set\tnomacro", "\tbeq\t$2,$0,$L9",
           "\tnop", "\t.set\tmacro", "\t.set\treorder"]
    assert _run(src) == src[:4] + ["\tnop"] + src[4:]
    # no la lee, o no hay etiqueta: nada
    other = ["\tlw\t$2,0($4)", "$L5:", "\t.set\tnoreorder", "\tbeq\t$5,$0,$L9", "\tnop", "\t.set\treorder"]
    assert _run(other) == other
    nolabel = ["\tlw\t$2,0($4)", "\t.set\tnoreorder", "\tbeq\t$2,$0,$L9", "\tnop", "\t.set\treorder"]
    assert _run(nolabel) == nolabel
    # dentro de noreorder el as no inserta nada
    inside = ["\t.set\tnoreorder", "\tlw\t$2,0($4)", "$L5:", "\taddu\t$3,$2,$2", "\t.set\treorder"]
    assert _run(inside) == inside
    # carga en el hueco de retardo, etiqueta ya en modo reorder
    slot = ["\t.set\tnoreorder", "\tbeq\t$3,$0,$L9", "\tlw\t$2,0($4)", "\t.set\treorder", "$L5:", "\taddu\t$3,$2,$2"]
    assert _run(slot) == slot[:5] + ["\tnop", slot[5]]


def _pipe(lines, compiler="gcc-2.8.1-psx"):
    import io
    old_in, old_out = sys.stdin, sys.stdout
    sys.stdin, sys.stdout = io.StringIO("".join(x + "\n" for x in lines)), io.StringIO()
    try:
        gas_compat.main([compiler] if compiler else [])
        out = sys.stdout.getvalue().split("\n")[:-1]
    finally:
        sys.stdin, sys.stdout = old_in, old_out
    return out


def _after_mf(out):
    i = max(k for k, x in enumerate(out) if x.split("\t")[1:2] in (["mflo"], ["mfhi"]))
    return [x for x in out[i + 1:] if not x.strip().startswith(".set")]


def test_div_nop_when_next_reads_result():
    # func_80045084: mflo $v0 / nop / addiu $v0,$v0,1
    assert _after_mf(_pipe(["\tdiv\t$2,$3,$4", "\taddiu\t$2,$2,1"])) == ["\tnop", "\taddiu\t$2,$2,1"]
    # rem: mfhi; el `move` reescrito a `addu` también cuenta como siguiente instrucción
    assert _after_mf(_pipe(["\trem\t$6,$3,$4", "\tmove\t$4,$6"])) == ["\tnop", "\taddu\t$4,$6,$0"]


def test_div_no_nop_otherwise():
    # La siguiente no lee el resultado: nada (func_8007F084: mflo $s1 / sw $a0,...)
    assert _after_mf(_pipe(["\tdiv\t$17,$3,$4", "\tsw\t$4,392($16)"])) == ["\tsw\t$4,392($16)"]
    # Solo cuenta la primera instrucción: la lectura posterior no mete nop
    assert _after_mf(_pipe(["\trem\t$6,$3,$4", "\tmove\t$4,$20", "\taddu\t$6,$18,$6"])) == \
        ["\taddu\t$4,$20,$0", "\taddu\t$6,$18,$6"]
    # Etiqueta en medio: no se toca
    assert _after_mf(_pipe(["\tdiv\t$2,$3,$4", "$L5:", "\taddiu\t$2,$2,1"])) == ["$L5:", "\taddiu\t$2,$2,1"]


def test_div_nop_only_for_overlay_compiler():
    # SDK del SLUS (gcc 2.7.2): ratan2 hace mflo $a0 / sll $v0,$a0,1 sin nop
    out = _pipe(["\tdiv\t$4,$3,$2", "\tsll\t$2,$4,1"], compiler="gcc-2.7.2-psx")
    assert _after_mf(out) == ["\tsll\t$2,$4,1"]
    assert _after_mf(_pipe(["\tdiv\t$4,$3,$2", "\tsll\t$2,$4,1"], compiler="")) == ["\tsll\t$2,$4,1"]


NOSWAP = ["\t.set\tnoreorder", "\t.set\treorder"]


def test_no_instruction_moves_into_delay_slot():
    # func_800539C8: swl/swr delante del jal; Movie_NextFrame: `sh` volátil / `j`; Coll_FloorAt: `move` tras la
    # etiqueta de un `abs` / `bgez`; Obj_GetRot: último `sw` de una copia de estructura / `jr`
    for prev, jump in (("\tswr\t$7,944($4)", "\tjal\tg"), ("\tsh\t$3,48($16)", "\tj\t$L1"),
                       ("\taddu\t$4,$2,$0", "\tbgez\t$3,1f"), ("\tsw\t$8,8($5)", "\tj\t$31")):
        assert _pipe([prev, jump]) == [prev] + NOSWAP + [jump]


def test_no_swap_only_in_reorder_mode_and_game_compiler():
    src = ["\t.set\tnoreorder", "\tswr\t$7,944($4)", "\tjal\tg", "\tnop", "\t.set\treorder"]
    assert _pipe(src) == src
    src = ["\taddu\t$2,$3,$4", "\tj\t$31"]
    assert _pipe(src, "gcc-2.7.2-psx-lib") == src


def test_psyq_library_compiler_skips_label_and_swap_rules():
    # bibliotecas de PSY-Q (gcc 2.7.2): DS_vsync_task y DS_on_sync_cw del SLUS
    label = ["\tlw\t$4,4($2)", "$L250:", "\tlw\t$2,12($4)"]
    assert _pipe(label, "gcc-2.7.2-psx-lib") == label
    assert _pipe(label) == [label[0], label[1], "\tnop", label[2]]
    swr = ["\tswr\t$2,0($4)", "\tj\t$L9"]
    assert _pipe(swr, "gcc-2.7.2-psx-lib") == swr
    assert len(_pipe(swr)) == 4
