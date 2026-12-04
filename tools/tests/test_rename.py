"""tools/rename.py: símbolo nuevo, sustitución en el fuente y nombres viejos por dirección."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import rename  # noqa: E402


def tree(tmp_path: Path) -> Path:
    (tmp_path / 'src/level').mkdir(parents=True)
    (tmp_path / 'src/level2p').mkdir(parents=True)
    (tmp_path / 'config').mkdir()
    (tmp_path / 'src/level/a.c').write_text(
        'void func_80066EA0(int);\n'
        'void func_80066EA0_87308(int) __asm__("func_80066EA0");\n'
        'void f(void) { func_80066EA0(1); func_80066EA00(); }\n'
        'extern int D_8009CC64;\n')
    (tmp_path / 'src/level2p/a.c').write_text('void func_80066EA0(int);\n')
    (tmp_path / 'config/symbols.level.txt').write_text(
        '// cabecera\nD_8009CC64 = 0x8009CC64; // force_not_migration:True origen=string conf=alta (nota)\n')
    (tmp_path / 'config/symbols.level2p.txt').write_text('')
    return tmp_path


def test_rename_function(tmp_path):
    root = tree(tmp_path)
    out = rename.rename('level', '80066EA0', 'SendMessage', 'string', 'alta', 'imprime su nombre', root=root)
    assert out == 'level: func_80066EA0 -> SendMessage (3 usos)'
    src = (root / 'src/level/a.c').read_text()
    assert 'void SendMessage(int);' in src
    assert 'void func_80066EA0_87308(int) __asm__("SendMessage");' in src      # el alias conserva su nombre de C
    assert 'func_80066EA00()' in src                                           # solo palabras enteras
    assert 'func_80066EA0(' in (root / 'src/level2p/a.c').read_text()          # el otro overlay no se toca
    sym = (root / 'config/symbols.level.txt').read_text()
    assert 'SendMessage = 0x80066EA0; // type:func origen=string conf=alta (imprime su nombre)' in sym
    assert rename.old_names('level', root) == {'func_80066EA0': 'SendMessage'}
    assert rename.canon('level', 'F func_80066EA0 a0 func_80066EA0/0x90 func_80011111', root) == \
        'F SendMessage a0 SendMessage/0x90 func_80011111'


def test_rename_shared(tmp_path):
    root = tree(tmp_path)
    (root / 'src/level/a.c').write_text('void Both(int);\n#ifdef LEVEL2P\nvoid Only2(int);\n#endif\n')
    (root / 'src/level2p/a.c').write_text('#include "../level/a.c"\n')
    (root / 'config/symbols.level.txt').write_text('Both = 0x80060000; // type:func origen=guess conf=baja\n')
    (root / 'config/symbols.level2p.txt').write_text('Both = 0x80050000; // type:func origen=guess conf=baja\n'
                                                     'Only2 = 0x80050100; // type:func origen=guess conf=baja\n')
    assert 'también en level2p' in rename.rename('level', '80060000', 'Shared', root=root)
    rename.rename('level2p', '80050100', 'New2', root=root)
    assert (root / 'src/level/a.c').read_text() == 'void Shared(int);\n#ifdef LEVEL2P\nvoid New2(int);\n#endif\n'
    sym = (root / 'config/symbols.level2p.txt').read_text()
    assert 'Shared = 0x80050000; // type:func' in sym and 'New2 = 0x80050100; // type:func' in sym


def test_rename_data_keeps_attributes(tmp_path):
    root = tree(tmp_path)
    rename.rename('level', '8009CC64', 'g_pSceneDef', root=root)
    sym = (root / 'config/symbols.level.txt').read_text()
    assert 'g_pSceneDef = 0x8009CC64; // force_not_migration:True origen=guess conf=media' in sym
    assert 'D_8009CC64' not in sym
    assert 'extern int g_pSceneDef;' in (root / 'src/level/a.c').read_text()
    assert rename.old_names('level', root) == {'D_8009CC64': 'g_pSceneDef'}


def test_rename_refuses(tmp_path):
    root = tree(tmp_path)
    with pytest.raises(ValueError):
        rename.rename('level', '80011111', 'Nada', root=root)                  # no está en el fuente
    with pytest.raises(ValueError):
        rename.rename('level', '80066EA0', 'f', root=root)                     # el nombre ya se usa
    with pytest.raises(ValueError):
        rename.rename('level', '80066EA0', 'X', nota='a;b', root=root)


def test_rename_named(tmp_path):
    root = tree(tmp_path)
    rename.rename('level', '80066EA0', 'SendMessage', nota='vieja', root=root)
    rename.rename('level', '80066EA0', 'Otra', 'guess', 'alta', 'nueva', root=root)   # renombre de un nombre puesto
    assert 'void Otra(int);' in (root / 'src/level/a.c').read_text()
    assert 'Otra = 0x80066EA0; // type:func origen=guess conf=alta (nueva)' in \
        (root / 'config/symbols.level.txt').read_text()
    assert 'SendMessage' not in (root / 'config/symbols.level.txt').read_text()
    with pytest.raises(ValueError):
        rename.rename('level', '8009CC64', 'Otra', root=root)                  # ese nombre ya es de otro símbolo


def test_field_decl_and_uses():
    h = ('typedef struct Obj {\n    s32 unk0; /* 0x0 */\n    void *unk4; /* 0x4: nota */\n    s16 unk8[2]; /* 0x8 */\n} Obj;\n'
         'typedef struct Otro {\n    s32 unk4; /* 0x4 */\n} Otro;\n')
    new, ren = rename.rename_decl(h, 'Obj', [('0x4', 'next'), ('0x8', 'par')])
    assert ren == {'unk4': 'next', 'unk8': 'par'}
    assert '    void *next; /* 0x4: nota */' in new and '    s16 par[2]; /* 0x8 */' in new
    assert '    s32 unk4; /* 0x4 */\n} Otro;' in new            # la otra estructura no se toca
    lines = ['a = p->unk4;', 'b = q->unk4 + p->unk8[1];', 'c = FOO(p);']
    n, bad = rename.fix_uses(lines, {(1, 'unk4'), (2, 'unk8'), (3, 'unk4'), (2, 'zzz')}, ren)
    assert lines == ['a = p->next;', 'b = q->unk4 + p->par[1];', 'c = FOO(p);']
    assert n == 2 and bad == [(2, 'zzz'), (3, 'unk4')]


def test_field_decl_errors():
    h = 'typedef struct Obj {\n    s32 unk0; /* 0x0 */\n    s32 next; /* 0x4 */\n} Obj;\n'
    for pairs in ([('0x8', 'x')], [('0x0', 'next')]):
        try:
            rename.rename_decl(h, 'Obj', pairs)
            assert False
        except ValueError:
            pass
