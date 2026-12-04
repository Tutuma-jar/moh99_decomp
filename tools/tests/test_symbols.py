"""Símbolos por espacio de direcciones."""

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import common  # noqa: E402
import objfile  # noqa: E402


def setup(tmp_path: Path) -> Path:
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.txt").write_text("main_fn = 0x80010000; // type:func\n")
    (tmp_path / "config/symbols.a.txt").write_text("menu_init = 0x8005FC28; // type:func\n")
    (tmp_path / "config/symbols.b.txt").write_text("level_init = 0x8005FC28; // type:func\n")
    exes = {}
    for k in ("a", "b"):
        (tmp_path / f"config/{k}.yaml").write_text(
            "options:\n  symbol_addrs_path:\n    - config/symbols.txt\n"
            f"    - config/symbols.{k}.txt\n")
        exes[k] = {"splat": f"config/{k}.yaml"}
    (tmp_path / "config/units.json").write_text(json.dumps({"executables": exes, "units": []}))
    return tmp_path


def test_same_address_different_names_per_overlay(tmp_path):
    root = setup(tmp_path)
    a = objfile.read_symbols_txt(common.symbol_files("a", root))
    b = objfile.read_symbols_txt(common.symbol_files("b", root))
    assert a["menu_init"] == b["level_init"] == 0x8005FC28
    assert "level_init" not in a and "menu_init" not in b
    assert a["main_fn"] == b["main_fn"] == 0x80010000  # el SLUS se ve desde los dos
