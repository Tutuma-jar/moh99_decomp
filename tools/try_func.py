#!/usr/bin/env python3
"""try_func.py [--asm] SRC.c FUNC CFILE [N] : prueba otra versión en C de una función contra el original.

Sustituye en una copia de la unidad SRC.c la definición de FUNC (desde su firma, en la columna 0, hasta la `}` de la
columna 0 que la cierra; o un `INCLUDE_ASM(…, FUNC);`) por el contenido de CFILE, compila con SKIP_ASM (con --asm, con
el asm de splat: hace falta si la unidad aún lleva INCLUDE_ASM delante de una tabla de saltos) y da el % de objdiff y
las N primeras líneas distintas (30 por omisión) contra `expected/` (`ninja report`). No toca el fuente.
Uso desde la raíz del repo: `.venv/bin/python tools/try_func.py src/level/camera.c Camera_Create mi_version.c`;
los temporales quedan en build/try_func/."""
import json, os, re, subprocess, sys
import common
asm = '--asm' in sys.argv
if asm: sys.argv.remove('--asm')
if len(sys.argv) < 4:
    sys.exit(__doc__)
src, fn, cfile = sys.argv[1:4]; nd = int(sys.argv[4]) if len(sys.argv) > 4 else 30
S = os.path.abspath('build/try_func'); os.makedirs(S, exist_ok=True)
nin = open('build.ninja').read()
m = re.search(r'^build build/%s\.o: cc .*\n((?:  .*\n)+)' % re.escape(src[:-2]), nin, re.M)
var = dict(re.findall(r'  (\w+) = (.*)\n', m.group(1)))
s = common.unit_text(src); c = open(cfile).read()
pat = re.compile(r'INCLUDE_ASM\("[^"]+", %s\);\n' % fn)
if pat.search(s):
    s = pat.sub(lambda m: c, s, 1)
else:  # la definición en C: firma en la columna 0 y `}` de cierre en la columna 0
    m = re.search(r'^[A-Za-z_][^;{}()]*\b%s\([^;{}]*\)\s*\{' % re.escape(fn), s, re.M)
    assert m, f'{fn}: ni INCLUDE_ASM ni definición en {src}'
    end = s.index('\n}\n', m.end()) + 3
    s = s[:m.start()] + c + ('' if c.endswith('\n') else '\n') + s[end:]
tag = fn; tp = f'{S}/try_{tag}.c'; o = f'{S}/try_{tag}.o'; open(tp, 'w').write(s)
r = subprocess.run(['tools/cc.sh', var['compiler'], 'gnu-as', o, tp, var['cflags'], '', ('' if asm else '-DSKIP_ASM ') + f'-I{os.path.dirname(src)}', var['asg']], capture_output=True, text=True)
if r.returncode:
    print('\n'.join(l for l in r.stderr.split('\n') if 'warning' not in l and 'In function' not in l)[:1500]); sys.exit(1)
exp = f'expected/{src[:-2]}.o'
subprocess.run(['tools/bin/objdiff-cli/objdiff-cli', 'diff', '-1', exp, '-2', o, fn, '-o', f'{S}/try_{tag}.json'], capture_output=True)
R = next(x for x in json.load(open(f'{S}/try_{tag}.json'))['right']['symbols'] if x['name'] == fn)
print('match', R.get('match_percent'))
OD = 'tools/bin/binutils/bin/mipsel-linux-gnu-objdump'
def dis(p):
    t = subprocess.run([OD, '-dr', '--no-show-raw-insn', p], capture_output=True, text=True).stdout
    t = t.split(f'<{fn}>:\n', 1)[1].split('\n\n', 1)[0]
    out = []
    for l in t.split('\n'):
        l = re.sub(r'^\s*[0-9a-f]+:\s*', '', l).replace('\t', ' ')
        l = re.sub(r'[0-9a-f]+ <%s\+(0x[0-9a-f]+)>' % fn, r'\1', l)
        l = re.sub(r'^jal 0 <\w+>$', 'jal', l)  # llamada externa: el destino lo da la reubicación de la línea siguiente
        out.append(l)
    return out
import difflib
a, b = dis(exp), dis(o); k = 0
for l in difflib.unified_diff(a, b, 'orig', 'mine', n=1, lineterm=''):
    print(l); k += 1
    if k >= nd: break
