"""Tests de tools/check_fingerprint.py con archivos sintéticos (nunca bytes del juego)."""

import hashlib
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import check_fingerprint  # noqa: E402

DATA = b"PS-X EXE" + bytes(range(256)) * 8  # contenido sintético


def setup(tmp_path: Path, content: bytes | None):
    target = "disc/extracted/GAME.EXE"
    if content is not None:
        (tmp_path / "disc/extracted").mkdir(parents=True)
        (tmp_path / target).write_bytes(content)
    sums = tmp_path / "checksums.sha256"
    sums.write_text(f"{hashlib.sha256(DATA).hexdigest()}  {target}\n")
    units = {"executables": {"game": {"target": target}}, "units": []}
    return units, sums


def test_ok(tmp_path):
    units, sums = setup(tmp_path, DATA)
    ok, msg = check_fingerprint.check("game", units, tmp_path, sums)
    assert ok and "huella OK" in msg


def test_one_byte_changed(tmp_path):
    bad = bytearray(DATA)
    bad[100] ^= 1
    units, sums = setup(tmp_path, bytes(bad))
    ok, msg = check_fingerprint.check("game", units, tmp_path, sums)
    assert not ok
    assert hashlib.sha256(DATA).hexdigest() in msg
    assert hashlib.sha256(bytes(bad)).hexdigest() in msg


def test_missing_file(tmp_path):
    units, sums = setup(tmp_path, None)
    ok, msg = check_fingerprint.check("game", units, tmp_path, sums)
    assert not ok and "disc/extracted/GAME.EXE" in msg and "README" in msg


def test_unknown_exe(tmp_path):
    units, sums = setup(tmp_path, DATA)
    ok, _ = check_fingerprint.check("otro", units, tmp_path, sums)
    assert not ok
