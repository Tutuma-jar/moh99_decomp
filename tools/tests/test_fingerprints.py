"""Tests de la comparación contra la huella (tools/fingerprints.py)."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import fingerprints  # noqa: E402

ORIG = {"size": 16, "code_sha256": "aa", "relocs": [[0, "R_MIPS_HI16", "0x80001000"],
                                                    [4, "R_MIPS_LO16", "0x80001000"],
                                                    [8, "R_MIPS_26", "0x00002000"]]}


def got(**kw):
    d = {"size": 16, "code_sha256": "aa", "relocs": [r[:] for r in ORIG["relocs"]]}
    d.update(kw)
    return d


def test_identical_matches():
    ok, notes = fingerprints.compare_to_fingerprint(ORIG, got())
    assert ok and notes == []


def test_size_or_code_mismatch_fails():
    assert not fingerprints.compare_to_fingerprint(ORIG, got(size=20))[0]
    assert not fingerprints.compare_to_fingerprint(ORIG, got(code_sha256="bb"))[0]


def test_wrong_target_fails():
    g = got()
    g["relocs"][2] = [8, "R_MIPS_26", "0x00002004"]
    assert not fingerprints.compare_to_fingerprint(ORIG, g)[0]


def test_hi16_compares_only_the_high_half():
    g = got()
    g["relocs"][0] = [0, "R_MIPS_HI16", "0x800010D0"]
    assert fingerprints.compare_to_fingerprint(ORIG, g)[0]
    g["relocs"][0] = [0, "R_MIPS_HI16", "0x80009000"]          # otra mitad alta, redondeada
    assert not fingerprints.compare_to_fingerprint(ORIG, g)[0]
    g = got()
    g["relocs"][1] = [4, "R_MIPS_LO16", "0x800010D0"]          # la baja sigue siendo exacta
    assert not fingerprints.compare_to_fingerprint(ORIG, g)[0]


def test_unresolved_symbol_fails():
    g = got()
    g["relocs"][2] = [8, "R_MIPS_26", "unresolved", "InitPlayr", 0]
    ok, notes = fingerprints.compare_to_fingerprint(ORIG, g)
    assert not ok and "InitPlayr" in notes[0]


def test_local_reloc_is_only_a_warning():
    g = got()
    g["relocs"][0] = [0, "R_MIPS_HI16", "local", ".rodata", 0x10]
    g["relocs"][1] = [4, "R_MIPS_LO16", "local", ".rodata", 0x10]
    ok, notes = fingerprints.compare_to_fingerprint(ORIG, g)
    assert ok and len(notes) == 2
