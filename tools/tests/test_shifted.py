"""Tests del build desplazado (tools/shifted.py), con un mapa de memoria de juguete parecido al real."""

import struct
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import shifted  # noqa: E402

AREA = 0x80039D90


def toy_syms():
    s = {"main_VRAM": [0x80010000], "main2_VRAM_END": [0x8003A000], "main_TEXT_START": [0x80010000],
         "main_lib_DATA_START": [0x8002D4F8], "main2_DATA_START": [0x80037D90], "g_OverlayArea": [AREA],
         "g_CrtSavedRa": [0x800CA2A0], "g_BssEnd": [0x800D17E8], "__start": [0x8001DFD4],
         "__new_handler": [0x80035D1C], "SetSp": [0x8001535C]}
    syms = {shifted.MAIN: s}
    ends = {"shell": 0x8008FC38, "level": 0x800CA2A0, "level2p": 0x800B63B0}
    for e, end in ends.items():
        syms[e] = {f"{e}_VRAM": [AREA], f"{e}_VRAM_END": [end], f"{e}_TEXT_START": [AREA + 0x3000],
                   f"{e}_DATA_START": [AREA + 0x50000], f"{e}_entry": [AREA + 0x4000]}
    return syms


def test_layout_moves_each_part():
    lay = shifted.Layout(toy_syms())
    m = shifted.MAIN
    assert lay.move(0x80010000, m) == 0x80010080        # el relleno del .text va delante de la primera función
    assert lay.segment(m, 0x80010000) == 0x80010000     # ...pero el segmento sigue cargándose donde estaba
    assert lay.move(0x8001535C, m) == 0x800153DC
    assert lay.move(0x80035D1C, m) == 0x80035E1C        # .data: dos rellenos delante
    assert lay.base["level"] == 0x180                   # g_OverlayArea, tras los tres rellenos del SLUS
    assert lay.move(AREA + 0x4000, "level") == AREA + 0x4000 + 0x200
    # .bss del SLUS: detrás del LEVEL desplazado (+0x100) y BSS_PAD, alineado a 16
    assert lay.bss_shift == 0x180 + 0x100 + 0x80
    assert lay.move(0x800CA2A0, "level") == 0x800CA2A0 + lay.bss_shift   # g_CrtSavedRa visto desde un overlay
    assert lay.move(0x1F800000, "level") == 0x1F800000  # scratchpad: no se mueve
    assert lay.move(0x8003A100, "level") == 0x8003A100 + 0x180  # rodata del overlay, no el SLUS
    assert lay.move(0x8003A100, m) == 0x8003A100 + 0x180      # visto desde el SLUS: dato de los overlays


def test_overlay_data_seen_from_main_must_move_the_same():
    syms = toy_syms()
    syms["shell"]["shell_DATA_START"] = [AREA + 0x60000]   # en SHELL esa dirección es código
    lay = shifted.Layout(syms)
    with pytest.raises(SystemExit):
        lay.move(AREA + 0x55000, shifted.MAIN)


def test_transform_ld_pads_and_moves_segments():
    lay = shifted.Layout(toy_syms())
    ld = ("SECTIONS\n{\n    _gp = 0x80035D1C;\n    .level 0x80039D90 : AT(level_ROM_START) SUBALIGN(2)\n    {\n"
          "        level_TEXT_START = .;\n        build/a.o(.text);\n        level_DATA_START = .;\n    }\n}\n")
    out = shifted.transform_ld(ld, "level", lay)
    assert "_gp = 0x80035E1C;" in out
    assert ".level 0x80039F10 : AT(level_ROM_START)" in out
    assert out.count(". += 0x80;") == 2
    assert out.index(". += 0x80;") < out.index("level_TEXT_START = .;")
    with pytest.raises(SystemExit):
        shifted.transform_ld(ld.replace("level_DATA_START = .;", ""), "level", lay)


def test_gen_syms_regenerates_cross_references():
    lay = shifted.Layout(toy_syms())
    lines = ["SetSp = 0x8001535C;", "g_CrtSavedRa = 0x800CA2A0;", "D_1F800006 = 0x1F800006;", "g_Mine = 0x80050001;"]
    out, count = shifted.gen_syms(lines, "level", lay, {"g_Mine"}, {})
    assert out == ["SetSp = 0x800153DC;", f"g_CrtSavedRa = 0x{0x800CA2A0 + lay.bss_shift:08X};",
                   "D_1F800006 = 0x1F800006;"]
    assert count == {"igual": 1, "movido": 2, "quitado": 1, "entrada": 0}
    # el SLUS: las entradas de los overlays (absolute:True) se fijan con el valor del overlay desplazado
    out, count = shifted.gen_syms([], shifted.MAIN, lay, set(),
                                  {"level_entry": AREA + 0x4000, "__main": 0x8001E07C})
    assert out == [f"level_entry = 0x{AREA + 0x4200:08X}; /* entrada de level */"]
    with pytest.raises(SystemExit):
        shifted.gen_syms([], shifted.MAIN, lay, set(), {"nadie": AREA + 0x4000})


def test_check_symbols_and_patch_main():
    syms = toy_syms()
    lay = shifted.Layout(syms)
    m = shifted.MAIN
    new = {k: [lay.move(v[0], m)] for k, v in syms[m].items()}
    assert shifted.check_symbols(syms[m], new, m, lay) == []
    new["SetSp"] = [0x8001535C]
    assert shifted.check_symbols(syms[m], new, m, lay) == ["SetSp: 0x8001535C -> 0x8001535C, se esperaba 0x800153DC"]
    new["SetSp"] = [0x800153DC]
    # cabecera, __new_handler y recorte de la cola a cero hasta el tamaño original
    size = 0x2A800
    orig = bytearray(size)
    struct.pack_into("<IIII", orig, 0x10, 0x8001DFD4, 0, 0x80010000, size - 0x800)
    struct.pack_into("<I", orig, 0x80035D1C - 0x80010000 + 0x800, 0x80022530)
    raw = bytearray(size + 0x180)
    raw[:0x20] = orig[:0x20]
    struct.pack_into("<I", raw, 0x80035E1C - 0x80010000 + 0x800, 0x80022530)
    out = shifted.patch_main(raw, size, new, bytes(orig), syms[m], lay)
    assert len(out) == size
    assert struct.unpack_from("<I", out, 0x10)[0] == lay.move(0x8001DFD4, m)
    assert struct.unpack_from("<I", out, 0x1C)[0] == size - 0x800
    assert struct.unpack_from("<I", out, 0x80035E1C - 0x80010000 + 0x800)[0] == 0x800225B0


def test_ovl_pad_zero_moves_overlays_whole():
    lay = shifted.Layout(toy_syms(), ovl_pad=0)
    assert lay.move(AREA + 0x4000, "level") == AREA + 0x4000 + 0x180
    assert lay.move(AREA + 0x50000, "level") == AREA + 0x50000 + 0x180
    assert lay.bss_shift == 0x180 + 0x80
    ld = "    .level 0x80039D90 : AT(x)\n        level_TEXT_START = .;\n        level_DATA_START = .;\n"
    assert "+=" not in shifted.transform_ld(ld, "level", lay)


def test_portable_layout_moves_data_and_frees_code(monkeypatch):
    """Build sin trucos (SHIFT_MODE=portable, research CA3, CD2): el código de los cuatro queda donde lo deje el
    enlazador; las zonas de datos, un relleno fijo más arriba (0x80 en el SLUS, PORTABLE_PAD en los overlays)."""
    monkeypatch.setattr(shifted, "MODE", "portable")
    syms = toy_syms()
    syms[shifted.MAIN].update({"main_lib_VRAM": [0x8001476C], "main2_VRAM": [0x800361E0]})
    for e in ("shell", "level", "level2p"):
        syms[e][f"{e}_VRAM"] = [AREA]
    lay = shifted.portable_layout(syms)
    m, pad, mpad = shifted.MAIN, shifted.PORTABLE_PAD, shifted.PORTABLE_MAIN_PAD
    assert lay.move(0x8001535C, m) == 0x8001535C                       # código del SLUS: delante de las marcas
    assert lay.move(0x80035D1C, m) == 0x80035D1C + mpad                # .data de main_lib
    assert lay.base["level"] == 2 * mpad                               # g_OverlayArea, tras las dos marcas
    assert lay.move(AREA + 0x50000, "level") == AREA + 0x50000 + 2 * mpad + pad
    assert lay.move(AREA + 0x57000, m) == AREA + 0x57000 + 2 * mpad + pad  # dato de un overlay que lee el SLUS
    assert lay.bss_shift == 2 * mpad + pad + shifted.BSS_PAD
    ld = ("    .level 0x80039D90 : AT(x)\n    {\n        level_TEXT_START = .;\n        build/a.o(.text);\n"
          "        level_DATA_START = .;\n    }\n")
    out = shifted.transform_ld(ld, "level", lay, pin=True)
    assert f"        . = 0x{0x50000 + pad:X};" in out                  # relativo al principio de la sección
    assert out.index(f". = 0x{0x50000 + pad:X}") < out.index("level_DATA_START = .;")
    # SLUS: cada marca, relativa al principio de su propia sección
    ld = ("    .main_lib 0x8001476C : AT(x)\n    {\n        main_lib_DATA_START = .;\n    }\n"
          "    .main2 0x800361E0 : AT(y)\n    {\n        main2_DATA_START = .;\n    }\n")
    out = shifted.transform_ld(ld, m, lay, pin=True)
    assert f". = 0x{0x8002D4F8 + mpad - 0x8001476C:X};" in out
    assert f".main2 0x{0x800361E0 + mpad:08X}" in out
    assert f". = 0x{0x80037D90 + 2 * mpad - (0x800361E0 + mpad):X};" in out
    # el código libre no se comprueba; las entradas, contra el enlace previo
    free = shifted.free_ranges(syms["level"], "level")
    assert free == [(AREA, AREA + 0x50000)]
    orig = syms["level"]
    new = {k: [lay.move(v[0], "level")] for k, v in orig.items()}
    new["level_entry"] = [AREA + 0x4010]
    assert shifted.check_symbols(orig, new, "level", lay) != []
    assert shifted.check_symbols(orig, new, "level", lay, free=free) == []
    out, count = shifted.gen_syms([], m, lay, set(), {"level_entry": AREA + 0x4000}, {"level_entry": AREA + 0x4010})
    assert out == [f"level_entry = 0x{AREA + 0x4010:08X}; /* entrada de level */"]
    # los números del SLUS para un overlay: por nombre, o por el símbolo de debajo dentro del código libre
    mo = {"VectorNormalS": [0x800169FC], "main_lib_VRAM": [0x8001476C], "main_lib_DATA_START": [0x8002D4F8],
          "main2_VRAM": [0x800361E0], "main2_DATA_START": [0x80037D90]}
    mn = {"VectorNormalS": [0x800169F0]}
    ex = shifted.MainExact(mo, mn)
    assert ex.get("VectorNormalS", 0x800169FC) == 0x800169F0
    assert ex.get("VectorNormal", 0x80016A10) == 0x80016A04
    assert ex.get("g_Dato", 0x8002E000) is None                        # en los datos: se calcula
    lines = ["VectorNormal = 0x80016A10;", "g_Dato = 0x8002E000;"]
    out, _ = shifted.gen_syms(lines, "level", lay, set(), {}, None, ex)
    assert out == ["VectorNormal = 0x80016A04;", f"g_Dato = 0x{0x8002E000 + mpad:08X};"]
