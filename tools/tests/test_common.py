"""Tests de tools/common.py."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import common  # noqa: E402


def test_g_flag_forms():
    assert common.g_flag(["-O2", "-G8"]) == "-G8"
    assert common.g_flag(["-O2", "-G", "8"]) == "-G8"
    assert common.g_flag(["-O2"]) == "-G0"
    assert common.g_flag(["-G4", "-O2", "-G8"]) == "-G8"
