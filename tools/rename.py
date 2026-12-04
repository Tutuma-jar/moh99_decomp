#!/usr/bin/env python3
"""Da nombre a una función o a un dato: símbolo en config/symbols*.txt y el nombre viejo sustituido en el fuente.

  .venv/bin/python tools/rename.py EXE DIRECCIÓN NOMBRE [ORIGEN [CONF [NOTA...]]]
  .venv/bin/python tools/rename.py --file LISTA          # una línea por símbolo, con esos mismos campos
  .venv/bin/python tools/rename.py field EXE STRUCT 0xOFF=nombre ...   # campos de una estructura del .h

EXE = slus | shell | level | level2p. El nombre viejo es el que el símbolo ya tenga en config/symbols*.txt (renombre
de un nombre mal puesto) o, si no tiene, `func_DIRECCIÓN` o `D_DIRECCIÓN`, el que haya en el fuente.
ORIGEN = guess | string | sdk | read… (por defecto guess; ver CONTRIBUTING.md); CONF = alta | media | baja (por defecto media); la NOTA va
entre paréntesis en el comentario del símbolo (sin `;` ni `clave:valor`).
LEVEL y LEVEL2P comparten fuentes y cabeceras: si el nombre viejo está en los dos, se cambia en los dos.
Sustituye el nombre viejo, como palabra entera, en `src/` del ejecutable (en todo `src/` si es del SLUS: los overlays
lo llaman). Los alias `func_X_YYYYY … __asm__("func_X")` conservan su nombre de C y pasan a apuntar al nuevo.
Después: `python3 tools/configure.py` (splat vuelve a sacar el asm con el nombre nuevo) y `ninja`, que tiene que dar
los cuatro `OK … sha1=`.
`field` cambia el nombre del campo en el .h del ejecutable y deja que el compilador diga dónde se usa: compila los
objetos del build (`build/src/…`, hace falta build.ninja) y, en cada línea con «structure has no member named
`viejo'», sustituye `->viejo` y `.viejo`; repite hasta que no queda ninguna. Un `->viejo` de otra estructura en la
misma línea sale en la pasada siguiente como «otro campo» y se corrige a mano. Después, `ninja`: un campo renombrado
no cambia ningún byte (research Z6).
Lo grabado antes con el nombre viejo `func_DIRECCIÓN`/`D_DIRECCIÓN` se sigue encontrando por la dirección:
`old_names()`.
"""
from __future__ import annotations

import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = {'slus': 'src', 'shell': 'src/shell', 'level': 'src/level', 'level2p': 'src/level2p'}
TWIN = {'level': 'level2p', 'level2p': 'level'}                   # comparten fuentes: se renombran a la vez
SYMS = {'slus': 'config/symbols.txt', 'shell': 'config/symbols.shell.txt', 'level': 'config/symbols.level.txt',
        'level2p': 'config/symbols.level2p.txt'}
SYMBOL = re.compile(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]{8})\s*;')


def old_names(exe: str, root: Path = ROOT) -> dict[str, str]:
    """`func_DIRECCIÓN` / `D_DIRECCIÓN` -> nombre actual, para lo que se grabó antes de dar el nombre."""
    out = {}
    for line in (root / SYMS[exe]).read_text(encoding='utf-8').splitlines():
        m = SYMBOL.match(line)
        if m and not re.fullmatch(r'(?:func|D)_[0-9A-Fa-f]{8}', m.group(1)):
            pre = 'func_' if 'type:func' in line else 'D_'
            out[pre + m.group(2).upper()] = m.group(1)
    return out


def canon(exe: str, text: str, root: Path = ROOT) -> str:
    """text con cada nombre viejo de `exe` cambiado por el actual."""
    names = old_names(exe, root)
    return re.sub(r'\b(?:func|D)_[0-9A-F]{8}\b', lambda m: names.get(m.group(0), m.group(0)), text) if names else text


def rename(exe: str, addr: str, new: str, origen: str = 'guess', conf: str = 'media', nota: str = '',
           root: Path = ROOT) -> str:
    """Hace el cambio y devuelve una línea de resumen; ValueError si no se puede."""
    if exe not in SRC:
        raise ValueError(f'ejecutable desconocido: {exe}')
    twin, before = TWIN.get(exe), names_at(exe, root)
    out = rename_one(exe, addr, new, origen, conf, nota, root)
    old = before.get(int(addr, 16))
    other = [a for a, n in names_at(twin, root).items() if n == old] if twin and old else []
    if other:
        sym_line(twin, other[0], old, new, origen, conf, nota, root)
        out += f' (también en {twin})'
    return out


def names_at(exe: str, root: Path) -> dict[int, str]:
    p = root / SYMS[exe]
    ls = p.read_text(encoding='utf-8').splitlines() if p.is_file() else []
    return {int(m.group(2), 16): m.group(1) for x in ls if (m := SYMBOL.match(x))}


def rename_one(exe: str, addr: str, new: str, origen: str, conf: str, nota: str, root: Path) -> str:
    a = int(addr, 16)
    if not re.fullmatch(r'[A-Za-z_]\w*', new) or re.fullmatch(r'(?:func|D)_[0-9A-Fa-f]{8}', new):
        raise ValueError(f'nombre no válido: {new}')
    if ';' in nota or re.search(r'\w:\w', nota):
        raise ValueError('la nota no puede llevar `;` ni `clave:valor`')
    known = names_at(exe, root).get(a)
    shared = known is not None and exe in TWIN and known in names_at(TWIN[exe], root).values()
    # lo de LEVEL2P puede estar en los fuentes de LEVEL, dentro de un `#ifdef LEVEL2P`
    dirs = [SRC[exe]] + ([SRC[TWIN[exe]]] if shared or (known and exe == 'level2p') else [])
    files = [p for d in dirs for p in sorted((root / d).rglob('*'))
             if p.suffix in ('.c', '.h') and 'sdk' not in p.parts]
    texts = {p: p.read_text(encoding='utf-8') for p in files}
    sym = root / SYMS[exe]
    lines = sym.read_text(encoding='utf-8').splitlines()
    named = {int(m.group(2), 16): (m.group(1), 'type:func' in x) for x in lines if (m := SYMBOL.match(x))}
    old = named[a][0] if a in named else next((o for o in (f'func_{a:08X}', f'D_{a:08X}')
                if any(re.search(rf'\b{o}\b', t) for t in texts.values())), None)
    if old is None:
        raise ValueError(f'{exe}: ni func_{a:08X} ni D_{a:08X} aparecen en {SRC[exe]}')
    if any(re.search(rf'\b{re.escape(new)}\b', t) for t in texts.values()):
        raise ValueError(f'{exe}: {new} ya se usa en {SRC[exe]}')
    if any(n == new for n, _ in named.values()):
        raise ValueError(f'{new} ya está en {SYMS[exe]}')
    pat = re.compile(rf'\b{old}\b')
    n = 0
    for p, t in texts.items():
        t2, k = pat.subn(new, t)
        if k:
            p.write_text(t2, encoding='utf-8')
            n += k
    sym_line(exe, a, old, new, origen, conf, nota, root)
    return f'{exe}: {old} -> {new} ({n} usos)'


def sym_line(exe: str, a: int, old: str, new: str, origen: str, conf: str, nota: str, root: Path) -> None:
    """Pone la línea de `new` en los símbolos de `exe`, en lugar de la de `old`."""
    sym = root / SYMS[exe]
    lines = sym.read_text(encoding='utf-8').splitlines()
    isfunc = next(('type:func' in x for x in lines if (m := SYMBOL.match(x)) and int(m.group(2), 16) == a),
                  old.startswith('func_'))
    kind = 'type:func ' if isfunc else ''
    entry = f'{new} = 0x{a:08X}; // {kind}origen={origen} conf={conf}' + (f' ({nota})' if nota else '')
    # el símbolo viejo podía tener ya una línea (atributos de splat): se sustituye conservándolos
    for i, line in enumerate(lines):
        m = SYMBOL.match(line)
        if m and m.group(1) == old:
            note = line.split('//', 1)[-1].split('(', 1)[0]
            attrs = ' '.join(x for x in re.findall(r'\b\w+:\S+', note) if x != 'type:func')
            lines[i] = entry.replace('// ', f'// {attrs} ', 1) if attrs else entry
            break
    else:
        lines.append(entry)
    sym.write_text('\n'.join(lines) + '\n', encoding='utf-8')


HDR = {'shell': 'src/shell/shell.h', 'level': 'src/level/level.h', 'level2p': 'src/level/level.h'}
NO_MEMBER = re.compile(r"^(src/\S+):(\d+): (?:structure|union) has no member named `(\w+)'", re.M)


def rename_decl(header: str, struct: str, pairs: list[tuple[str, str]]) -> tuple[str, dict[str, str]]:
    """Cambia en `typedef struct STRUCT {…}` el nombre del campo de cada offset; devuelve el .h y {viejo: nuevo}."""
    a = header.index(f'typedef struct {struct} {{')
    b = header.index(f'}} {struct};', a)
    body, ren = header[a:b], {}
    for off, new in pairs:
        m = re.search(rf'^(.*?)\b(\w+)((?:\[[^\]]*\])*; /\* 0x{int(off, 16):X}\b)', body, re.M)
        if not m:
            raise ValueError(f'{struct}: no hay campo en {off}')
        if re.search(rf'\b{new}\b', body):
            raise ValueError(f'{struct}: {new} ya existe')
        ren[m.group(2)] = new
        body = body[:m.start()] + m.group(1) + new + m.group(3) + body[m.end():]
    return header[:a] + body + header[b:], ren


def fix_uses(lines: list[str], errs: set[tuple[int, str]], ren: dict[str, str]) -> tuple[int, list[tuple[int, str]]]:
    """Aplica a `lines` los errores (línea, campo) de gcc; devuelve sustituciones y los errores que no arregla."""
    n, bad = 0, []
    for ln, mem in sorted(errs):
        new, k = re.subn(rf'(->|\.){mem}\b', rf'\g<1>{ren[mem]}', lines[ln - 1]) if mem in ren else ('', 0)
        if k:
            lines[ln - 1] = new
            n += k
        else:
            bad.append((ln, mem))
    return n, bad


def cmd_field(exe: str, struct: str, args: list[str], root: Path = ROOT) -> int:
    import subprocess
    h = root / HDR[exe]
    text, ren = rename_decl(h.read_text(encoding='utf-8'), struct, [tuple(a.split('=', 1)) for a in args])
    h.write_text(text, encoding='utf-8')
    objs = re.findall(rf'^build (build/(?:{SRC[exe]}|{SRC[TWIN.get(exe, exe)]})/\S+\.o):', (root / 'build.ninja').read_text(), re.M)
    for it in range(8):
        r = subprocess.run([str(root / '.venv/bin/ninja'), '-j', '2', '-k', '0'] + objs, cwd=root,
                           capture_output=True, text=True)
        byfile: dict[str, set[tuple[int, str]]] = {}
        for f, ln, mem in NO_MEMBER.findall(r.stdout + r.stderr):
            byfile.setdefault(os.path.normpath(f), set()).add((int(ln), mem))
        if not byfile:
            print(f'{exe}: {struct}: {len(ren)} campos; ninja {"bien" if r.returncode == 0 else "con otros errores"}')
            return r.returncode
        n = 0
        for f, errs in byfile.items():
            lines = (root / f).read_text(encoding='utf-8').split('\n')
            k, bad = fix_uses(lines, errs, ren)
            n += k
            (root / f).write_text('\n'.join(lines), encoding='utf-8')
            for ln, mem in bad:
                print(f'  {"otro campo" if mem not in ren else "sin sustituir"}: {f}:{ln}: {mem}: {lines[ln - 1].strip()[:90]}')
        print(f'{exe}: pasada {it}: {sum(map(len, byfile.values()))} errores, {n} sustituciones')
        if n == 0:
            return 1
    return 1


def main(argv: list[str]) -> int:
    if len(argv) >= 4 and argv[0] == 'field':
        try:
            return cmd_field(argv[1], argv[2], argv[3:])
        except ValueError as e:
            print(f'rename: {e}', file=sys.stderr)
            return 1
    if len(argv) >= 2 and argv[0] == '--file':
        jobs = [l.split(None, 5) for l in Path(argv[1]).read_text(encoding='utf-8').splitlines()
                if l.strip() and not l.lstrip().startswith('#')]
    elif len(argv) >= 3:
        jobs = [argv[:5] + ([' '.join(argv[5:])] if len(argv) > 5 else [])]
    else:
        print(__doc__, file=sys.stderr)
        return 2
    bad = 0
    for j in jobs:
        try:
            print(rename(*j))
        except (ValueError, TypeError) as e:
            print(f'rename: {e}', file=sys.stderr)
            bad += 1
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
