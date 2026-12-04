"""Tests de la selección de unidades y la comparación main ↔ PR (tools/compare_units.py)."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import compare_units  # noqa: E402

EXE = {"x": {"target": "t", "splat": "s", "fingerprint": "f",
             "defaults": {"compiler": "c", "cflags": []}}}


def units(*srcs, **over):
    us = [{"exe": "x", "source": s, "category": "game", "range": ["0x80000000", "0x80000010"]}
          for s in srcs]
    for u in us:
        u.update(over.get(u["source"], {}))
    return {"executables": EXE, "units": us}


A, B = "src/main/a.c", "src/main/b.c"


def test_only_changed_unit():
    assert compare_units.affected(units(A, B), units(A, B), [A]) == [A]


def test_docs_only_affects_nothing():
    assert compare_units.affected(units(A, B), units(A, B), ["README.md"]) == []


def test_global_triggers_affect_all():
    for f in ("include/common.h", "config/symbols.txt", "config/fingerprints/x.json",
              "tools/objfile.py"):
        assert compare_units.affected(units(A, B), units(A, B), [f]) == [A, B], f


def test_included_file_under_src_affects_all():
    assert compare_units.affected(units(A, B), units(A, B), ["src/main/player.h"]) == [A, B]


def test_recipe_change_affects_that_unit():
    head = units(A, B, **{B: {"cflags": ["-O1"], "variant_reason": "evidencia de prueba"}})
    assert compare_units.affected(units(A, B), head, ["config/units.json"]) == [B]


def test_local_reloc_offsets_do_not_count():
    a = {"size": 8, "code_sha256": "h", "relocs": [[0, "R_MIPS_HI16", "local", ".rodata", 0x10]]}
    b = {"size": 8, "code_sha256": "h", "relocs": [[0, "R_MIPS_HI16", "local", ".rodata", 0x28]]}
    assert compare_units.comparable(a) == compare_units.comparable(b)
    c = {"size": 8, "code_sha256": "h", "relocs": [[0, "R_MIPS_HI16", "0x80001000"]]}
    assert compare_units.comparable(a) != compare_units.comparable(c)


def test_overlay_symbol_file_affects_only_that_exe():
    exes = {"x": dict(EXE["x"], splat="config/x.yaml"), "y": dict(EXE["x"], splat="config/y.yaml")}
    def u(*pairs):
        return {"executables": exes, "units": [{"exe": e, "source": s, "category": "game",
                                                "range": ["0x80000000", "0x80000010"]}
                                               for e, s in pairs]}
    both = u(("x", A), ("y", B))
    assert compare_units.affected(both, both, ["config/symbols.y.txt"]) == [B]
    assert compare_units.affected(both, both, ["config/y.yaml"]) == [B]
    assert compare_units.affected(both, both, ["config/symbols.txt"]) == [A, B]


FP = {"size": 8, "code_sha256": "x"}


def test_literal_to_named_rodata_is_same():
    base = {**FP, "relocs": [[0, "R_MIPS_HI16", "local", ".rodata"], [4, "R_MIPS_26", "0x00012345"]]}
    head = {**FP, "relocs": [[0, "R_MIPS_HI16", "0x8003CEC0"], [4, "R_MIPS_26", "0x00012345"]]}
    assert compare_units.same_code(head, base)


def test_named_to_literal_or_other_type_differs():
    base = {**FP, "relocs": [[0, "R_MIPS_HI16", "0x8003CEC0"]]}
    head = {**FP, "relocs": [[0, "R_MIPS_HI16", "local", ".rodata"]]}
    assert not compare_units.same_code(head, base)
    base = {**FP, "relocs": [[0, "R_MIPS_HI16", "local", ".rodata"]]}
    head = {**FP, "relocs": [[0, "R_MIPS_LO16", "0x8003CEC0"]]}
    assert not compare_units.same_code(head, base)
    assert not compare_units.same_code({**head, "code_sha256": "y"}, base)


def test_named_jump_table_to_switch_is_same_code():
    base = {**FP, "relocs": [[0, "R_MIPS_HI16", "0x80014F9C"]]}
    raw = {**FP, "relocs": [[0, "R_MIPS_HI16", "local", ".rodata", 8]]}
    head = compare_units.comparable(raw)
    assert compare_units.same_code(head, base, compare_units.table_relocs(raw, {8, 12}))
    assert not compare_units.same_code(head, base, compare_units.table_relocs(raw, {16}))
