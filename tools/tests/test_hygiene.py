"""Tests de tools/hygiene.py. Todo el contenido "prohibido" se genera aquí, nunca es del juego."""

import hashlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import hygiene  # noqa: E402

FAKE = b"contenido sintetico de prueba\n"


def check(path, data=FAKE, hashes=frozenset()):
    return hygiene.problems(path, data, set(hashes))


def test_clean_files_pass():
    assert check("src/main/main_text1.c", b'#include "common.h"\nINCLUDE_ASM("x", f);\n') == []
    assert check("README.md") == []
    assert check("config/checksums.sha1", b"34d1  disc/extracted/SLUS_009.74\n") == []


def test_forbidden_dirs():
    for d in ("disc/x.txt", "asm/main/f.s", "assets/a", "expected/a.o", "build/x"):
        assert check(d), d


def test_forbidden_extensions_case_insensitive():
    for p in ("a.bin", "b.CUE", "LEVEL.BIN", "x.TIM", "y.o", "z.elf", "w.iso"):
        assert check(p), p


def test_psx_exe_name():
    assert check("SLUS_009.74")
    assert check("foo/SLES_123.45")
    assert check("SLUS_009.74.bak")
    assert check("SLUS_00974")
    assert check("config/slus_009.74.yaml") == []
    assert check("config/fingerprints/slus_009.74.json") == []
    assert check("src/SLUS_009.74.json")


def test_psx_header():
    assert any("PS-X EXE" in w for w in check("doc.txt", b"PS-X EXE" + b"\0" * 10))


def test_known_hash():
    h = hashlib.sha1(FAKE).hexdigest()
    assert any("SHA-1" in w for w in check("notes.txt", FAKE, {h}))


def test_large_binary():
    assert check("data.dat", b"\0" * (64 * 1024 + 1))
    assert check("small.dat", b"\0" * 100) == []


def test_sdk_units_only_include_asm():
    ok = b'#include "common.h"\n\nINCLUDE_ASM("asm/main/nonmatchings/sdk/sdk_1", func_1);\n'
    assert check("src/main/sdk/sdk_80015000.c", ok) == []
    c = ok + b"int func_2(void) {\n    return 1;\n}\n"
    assert any("SDK" in w for w in check("src/main/sdk/sdk_80015000.c", c))
    assert check("src/main/game_80010000.c", c) == []  # en el juego sí se puede


def test_splat_asm_in_source():
    asm = b"glabel func_80010000\n    /* 800 80010000 D0FFBD27 */  addiu $sp, $sp, -0x30\n"
    assert check("src/main/x.c", asm)
    assert check("include/x.h", asm)


def _git(repo, *args):
    import subprocess
    subprocess.run(["git", "-C", str(repo), *args], check=True, capture_output=True)


def test_range_checks_every_commit(tmp_path, monkeypatch):
    """Un archivo añadido y borrado dentro del rango también se detecta."""
    repo = tmp_path
    _git(repo, "init", "-q", "-b", "main")
    _git(repo, "config", "user.email", "t@example.invalid")
    _git(repo, "config", "user.name", "t")
    (repo / "a.txt").write_text("hola\n")
    _git(repo, "add", "a.txt")
    _git(repo, "commit", "-qm", "base")
    (repo / "x.bin").write_bytes(b"sintetico")
    _git(repo, "add", "x.bin")
    _git(repo, "commit", "-qm", "add")
    _git(repo, "rm", "-q", "x.bin")
    _git(repo, "commit", "-qm", "del")
    monkeypatch.setattr(hygiene.common, "ROOT", repo)
    items = hygiene.in_range("HEAD~2..HEAD")
    assert any(path == "x.bin" for path, _ in items)
    hist = hygiene.all_history()
    assert {p for p, _ in hist} == {"a.txt", "x.bin"}
