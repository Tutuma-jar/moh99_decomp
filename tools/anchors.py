"""Códigos de research citados en el código y los documentos, y su ancla en `docs/research.md` (research CM1).

Desde la raíz:  python3 tools/anchors.py [lista|check|entradas]

Los códigos son los del diario de trabajo del proyecto original (`docs/research.md` de aquel repositorio, que no está
aquí): sus entradas (`**X1.**`) y sesiones (`### Sesión X:`) están copiadas abajo, en ENTRIES y SESSIONS. Este
repositorio lleva el diario destilado por tema, con esos códigos como anclas. Un hallazgo nuevo con código propio se
anota como ancla en `docs/research.md` y cuenta igual que los del diario.

- `lista` (por omisión): cada código citado en `src/`, `include/`, `config/symbols*.txt`, `tools/` (sin `tests/` ni
  datos), `docs/motor/`, `README.md` y `CONTRIBUTING.md`, con cuántas citas tiene y dónde está la primera.
- `check`: los códigos citados que no salen como ancla en `docs/research.md` (un encabezado `#…` o una línea
  `Anclas: …` justo debajo de él); sale con 1 si falta alguno.
- `entradas`: los códigos conocidos (los del diario y las anclas), uno por línea.

Un código es una entrada del diario (`**BC1.**`, `**L12.**`) o una sesión (`BA`, `CK`). Formas que se reconocen:
«research X1», «(X1)», «(X1, X2)», «X1–X5» y «X1-X5» (rango: se expanden los de en medio que existan), «X1/X2»,
«X1 y X2». Para no tomar registros (`S0`, `A1`, `T4`, `V0`) ni opciones (`-G8`) por citas, un código suelto solo
cuenta dentro de una lista de citas: tras «research», entre paréntesis o en una lista con otro código ya citado; un
código de sesión sin número, solo tras «research» o solo entre paréntesis.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / "docs/research.md"
CODE = r"[A-Z]{1,2}[0-9]+[a-z]?"
SEP = r"(?:\s*[,;/]\s*|\s*[–-]\s*|\s+y\s+|\s*…\s*|\s+)"
LIST = rf"(?:{CODE}|[A-Z]{{1,2}})(?![\w])(?:{SEP}(?:{CODE}|[A-Z]{{1,2}})(?![\w]))*"
RESEARCH = re.compile(rf"research:?\s+(?:\*\*)?({LIST})", re.I)
PAREN = re.compile(r"(?<![\w])\(([^()]{0,600})\)")  # no tras un identificador: `JUMP(L1)`, `setRGB1(…, R1, G1, B1)`
ITEM = re.compile(rf"(?<![\w-])({CODE}|[A-Z]{{2}})(?![\w])")  # `-G8` es una opción
BUTTONS = re.compile(r"\b[LR][12](?:\s*[/+]\s*[LR][12]\b)+")  # botones del mando: «L1/R1», «L1+L2+R1+R2»
FEATURE = re.compile(r"\(feature 00\d, research [A-Z]\d+\)|research [A-Z]\d+ de la feature 00\d")  # otros diarios, ya no están
RANGE = re.compile(rf"({CODE})\s*[–-]\s*({CODE})")


# Entradas y sesiones del diario original, en el momento de destilarlo (no cambian).
ENTRIES = set("""
A1 A2 A3 AB1 AB2 AB3 AB4 AB5 AB6 AB7 AC1 AC2 AC3 AC4 AC5 AC6 AD1 AD2 AD3 AD4 AE1 AE2 AE3 AE4 AF1 AF2 AF3 AF4 AF5 AF6
AG1 AG2 AG3 AG4 AH1 AH2 AH3 AI1 AI2 AI3 AJ1 AJ2 AJ3 AJ4 AK1 AK2 AK3 AL1 AL2 AL3 AL4 AM1 AM2 AM3 AM4 AN1 AN2 AN3 AO1
AO2 AO3 AO4 AO5 AP1 AP2 AP3 AQ1 AQ2 AQ3 AQ4 AR1 AR2 AR3 AR4 AR5 AS1 AS2 AS3 AS4 AS5 AT1 AT2 AT3 AT4 AT5 AT6 AU1 AU2
AU3 AU4 AU5 AU6 AV1 AV2 AV3 AV4 AV5 AV6 AV7 AW1 AW2 AW3 AW4 AW5 AW6 AX1 AX2 AX3 AX4 AX5 AX6 AX7 AX8 AY1 AY2 AY3 AY4
AY5 AY6 AY7 AY8 AY9 AY10 BA1 BA2 BA3 BA4 BA5 BA6 BA7 BA8 BA9 BB1 BB2 BB3 BB4 BB5 BB6 BB7 BB8 BB9 BC1 BC2 BC3 BC4 BC5
BC6 BC7 BC8 BC9 BC10 BD1 BD2 BD3 BD4 BD5 BD6 BE1 BE2 BE3 BE4 BE5 BE6 BE7 BE8 BE9 BE10 BE11 BE12 BE13 BE14 BE15 BE16
BE17 BE18 BE19 BE20 BE21 BE22 BE23 BE24 BE25 BE26 BE27 BE28 BE29 BE30 BE31 BE32 BE33 BE34 BE35 BF1 BF2 BF3 BF4 BF5
BF6 BF7 BF8 BF9 BG1 BG2 BG3 BG4 BH1 BH2 BI1 BI2 BJ1 BJ2 BJ3 BJ4 BJ5 BJ6 BJ7 BJ8 BJ9 BJ10 BK1 BL1 BL2 BL3 BL4 BL5 BL6
BL7 BM1 BM2 BN1 BN2 BN3 BN4 BN5 BO1 BO2 BO3 BO4 BO5 BO6 BO7 BO8 BP1 BP2 BP3 BP4 BP5 BQ1 BQ2 BQ3 BR1 BR2 BR3 BS1 BS2
BT1 BT2 BT3 BT4 BU1 BU2 BU3 BU4 BU5 BV1 BV2 BV3 BV4 BW1 BW2 BW3 BW4 BW5 BX1 BX2 BX3 BX4 BX5 BY1 BY2 BY3 BY4 BY5 BY6
BZ1 BZ2 BZ3 C1 C2 C3 C4 C5 C6 C7 C8 C9 C10 C11 C12 C13 CA1 CA2 CA3 CB1 CB2 CB3 CB4 CC1 CC2 CC3 CC4 CC5 CC6 CD1 CD2
CD3 CE1 CE2 CE3 CE4 CF1 CF2 CF3 CF4 CF5 CF6 CF7 CF8 CG1 CG2 CG3 CG4 CG5 CH1 CH2 CH3 CH4 CH5 CI1 CI2 CI3 CI4 CI5 CJ1
CJ2 CJ3 CJ4 CK1 CK2 CK3 CK4 CK5 CL1 CL2 CL3 CL4 CL5 CM1 CM2 D1 D2 E1 E2 E3 E4 E5 E6 E7 E8 E9 E10 E11 E12 E13 E14 E15
F0 F1 F2 F3 F4 F5 F6 G1 G2 G3 G4 G5 G6 G7 G8 G9 G10 H1 H2 H3 H4 H5 H6 H7 H8 H9 H10 H11 H12 H13 H14 H15 H16 H17 H18
H19 H20 H21 H22 H23 H24 H25 H26 H27 H28 H29 H30 H31 H32 H33 H34 H35 H36 H37 H38 H39 H40 H41 H42 H43 H44 H45 H46 H47
H48 H49 H50 H51 H52 J1 J2 J3 J4 J5 K1 K2 K6 L1 L2 L3 L4 L5 L6 L7 L8 L9 L10 L11 L12 L13 L14 L15 L16 L17 L18 L19 L20
L21 L22 L23 L24 L25 L26 L27 L28 L29 L30 L31 L32 L33 L34 L35 L36 L37 L38 L39 L40 L41 L42 L43 L44 L45 L46 L47 L48 L49
L50 L51 L52 L53 L54 L55 L56 L57 L58 L59 L60 L61 L62 L63 L64 L65 L66 L67 L68 L69 L70 L71 L72 L73 L74 L75 L76 L77 L78
L79 L80 L81 L82 L83 L84 L85 L86 L87 L88 L89 L90 L91 L92 L93 L94 L95 L96 L97 L98 L99 L100 L101 L102 L103 L104 L105
L106 L107 L108 L109 L110 L111 L112 L113 L114 L115 L116 L117 L118 L119 L120 L121 L122 L123 L124 L125 L126 L127 L128
L129 L130 N1 N2 N3 N4 N5 P1 P2 P3 P4 P5 P6 Q1 Q2 Q3 Q4 Q5 Q6 Q7 Q8 R1 R2 R3 R4 R5 R6 R7 R9 R10 S1 S2 S3 S4 S5 S6 S7
S8 S9 S10 S11 S12 S13 S14 S15 S16 S17 S18 S19 S20 S21 S22 S23 S24 S25 S26 S27 S28 S29 S30 S31 S32 S33 S34 S35 S36
S37 S38 S39 S40 S41 S42 S43 S44 S45 S46 S47 S48 S49 S50 S51 S52 S53 S54 S55 S56 S57 S58 S59 S60 S61 S62 S63 S64 S65
SH1 SH2 SH3 SH4 SH5 T1 T2 T3 T4 V1 V2 V3 V4 V5 V6 W1 W2 W3 W4 X1 X2 X3 X4 X5 Y1 Y2 Y3 Y4 Y5 Z1 Z2 Z3 Z4 Z5 Z6 Z7 Z8
Z9 Z10 Z11 Z12 Z13 Z14 Z15 Z16 Z17 Z18
""".split())
SESSIONS = set("""
A AB AC AD AE AF AG AH AI AJ AK AL AM AN AO AP AQ AR AS AT AU AV AW AX AY B BA BB BC BD BE BF BG BH BI BJ BK BL BM
BN BO BP BQ BR BS BT BU BV BW BX BY BZ CA CB CC CD CE CF CG CH CI CJ CK CL CM D E F G H K L M N W X Y Z
""".split())


def diary_codes() -> tuple[set[str], set[str]]:
    """Los códigos conocidos: los del diario y las anclas de `docs/research.md` (los hallazgos nuevos)."""
    new = anchors()
    return ENTRIES | {c for c in new if re.fullmatch(CODE, c)}, SESSIONS | {c for c in new if re.fullmatch(r"[A-Z]{1,2}", c)}


def expand(chunk: str, entries: set[str]) -> list[str]:
    out = []
    for a, b in RANGE.findall(chunk):
        pa, na = re.match(r"([A-Z]+)(\d+)", a).groups()
        pb, nb = re.match(r"([A-Z]+)(\d+)", b).groups()
        if pa == pb and int(na) < int(nb) <= int(na) + 40:
            out += [f"{pa}{i}" for i in range(int(na), int(nb) + 1) if f"{pa}{i}" in entries]
    return out


def sources() -> list[Path]:
    files = [p for d in ("src", "include") for p in (ROOT / d).rglob("*") if p.suffix in (".c", ".h", ".inc")]
    files += sorted((ROOT / "config").glob("symbols*.txt"))
    skip = ("tools/anchors.py", "tools/tests", "tools/cache", "tools/bin", "tools/maspsx")  # este, tests, datos
    files += [p for p in sorted((ROOT / "tools").rglob("*")) if p.suffix in (".py", ".sh", ".md")
              and not str(p.relative_to(ROOT)).startswith(skip)]
    files += sorted((ROOT / "docs/motor").glob("*.md"))
    return files + [p for p in (ROOT / "README.md", ROOT / "CONTRIBUTING.md") if p.exists()]


def cited() -> dict[str, list[str]]:
    entries, sessions = diary_codes()
    found: dict[str, list[str]] = {}

    def add(code: str, where: str) -> None:
        if code in entries or code in sessions:
            found.setdefault(code, []).append(where)

    for p in sources():
        rel = p.relative_to(ROOT)
        text = p.read_text(encoding="utf-8", errors="replace")
        text = BUTTONS.sub(lambda m: " " * len(m.group(0)), text)
        text = FEATURE.sub(lambda m: " " * len(m.group(0)), text)
        line_of = lambda pos: f"{rel}:{text.count(chr(10), 0, pos) + 1}"
        for m in RESEARCH.finditer(text):  # «research X1, X2–X5»
            for code in re.findall(rf"\b(?:{CODE}|[A-Z]{{1,2}})\b", m.group(1)):
                add(code, line_of(m.start()))
            for code in expand(m.group(1), entries):
                add(code, line_of(m.start()))
        for m in PAREN.finditer(text):  # «(X1)», «(… X1, X2)», también en varias líneas
            for code in ITEM.findall(m.group(1)):  # y sesiones de dos letras («(BT)», «(CA, CD)»)
                if re.fullmatch(CODE, code) or session_ok(m.group(1), code):
                    add(code, line_of(m.start()))
            for code in expand(m.group(1), entries):
                add(code, line_of(m.start()))
        if p.suffix == ".md":  # las listas «- Research: Z8 (…), Z17 (…)» de docs/motor, con sus líneas de seguida
            inlist = False
            for ln, line in enumerate(text.splitlines(), 1):
                if re.match(r"\s*[-*]\s*(\*\*)?research", line, re.I):
                    inlist = True
                elif not (inlist and re.match(r"\s+\S", line)):
                    inlist = False
                if inlist:
                    for code in ITEM.findall(re.sub(r"\([^()]*\)", " ", line)):
                        if re.fullmatch(CODE, code):
                            add(code, f"{rel}:{ln}")
                    for code in expand(line, entries):
                        add(code, f"{rel}:{ln}")
    return found


def session_ok(chunk: str, code: str) -> bool:
    """Una sesión de dos letras entre paréntesis cuenta como cita si va sola o en una lista: «(BT)», «(CA, CD)»,
    «(probadas dos formas, CF)»; no en «(también los del CD)» ni «(gráficos, CD, sonido)»."""
    chunk = chunk.strip()
    return bool(re.fullmatch(LIST, chunk) or re.search(rf"(?:[,;:]\s*|research\s+){code}$", chunk))


def anchors() -> set[str]:
    out: set[str] = set()
    if not TARGET.exists():
        return out
    prev_heading = False
    for line in TARGET.read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or (prev_heading and line.startswith("Anclas:")):
            out |= set(re.findall(rf"\b(?:{CODE}|[A-Z]{{1,2}})\b", line.split("Anclas:")[-1] if "Anclas:" in line
                                  else (line[line.index("(") :] if "(" in line else "")))
            prev_heading = line.startswith("#") or line.startswith("Anclas:")
        elif line.strip():
            prev_heading = False
    return out


def main() -> int:
    mode = sys.argv[1] if len(sys.argv) > 1 else "lista"
    if mode == "entradas":
        entries, sessions = diary_codes()
        print("\n".join(sorted(entries | sessions)))
        return 0
    found = cited()
    key = lambda c: (re.match(r"[A-Z]+", c).group(0), int(re.sub(r"\D", "", c) or 0))
    if mode == "lista":
        for code in sorted(found, key=key):
            print(f"{code}\t{len(found[code])}\t{found[code][0]}")
        print(f"{len(found)} códigos citados", file=sys.stderr)
        return 0
    if mode == "check":
        have = anchors()
        miss = sorted((c for c in found if c not in have), key=key)
        for c in miss:
            print(f"sin ancla: {c} ({found[c][0]})")
        print(f"{len(found)} códigos citados, {len(found) - len(miss)} con ancla, {len(miss)} sin ancla")
        return 1 if miss else 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
