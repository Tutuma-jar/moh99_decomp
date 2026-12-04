import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import common  # noqa: E402

MASTER = '''#include "game.h"
#ifndef LEVEL2P
a1;
#else
#ifdef NON_MATCHING
b1;
#endif
#endif
c;
'''


def test_unit_text(tmp_path):
    (tmp_path / 'level').mkdir()
    (tmp_path / 'level2p').mkdir()
    m, s = tmp_path / 'level/x.c', tmp_path / 'level2p/x.c'
    m.write_text(MASTER)
    s.write_text('#include "game.h"\n#include "../level/x.c"\n\n#if 0\nINCLUDE_ASM("d", f);\n#endif\n')
    lv, l2 = common.unit_text(m), common.unit_text(s)
    assert lv.split() == ['#include', '"game.h"', 'a1;', 'c;']
    assert l2.split() == ['#include', '"game.h"'] * 2 + ['#ifdef', 'NON_MATCHING', 'b1;', '#endif', 'c;']
