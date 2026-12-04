#!/usr/bin/env bash
# Compila una unidad C: cpp -> cc1 -> (ensamblador según la receta) -> objeto.
# Uso (lo llama build.ninja): tools/cc.sh <compilador> <ensamblador> <salida.o> <entrada.c> \
#        "<cflags>" "<flags maspsx>" "<defines>" <-G del ensamblador>
#   <ensamblador> = gnu-as : GNU as con relleno de huecos de retardo (-O2), como el juego
#                            (research R1), pasando por tools/gas_compat.py.
#                 = maspsx : emulación de ASPSX de PSY-Q (por si alguna parte lo necesita).
# pipefail: si falla cualquier paso, falla la regla (sin objetos vacíos).
set -euo pipefail

compiler="$1"; assembler="$2"; out="$3"; src="$4"; cflags="$5"; maspsx_flags="$6"; defines="$7"
# -G que recibe el ensamblador: el mismo que cc1 (common.g_flag en la receta). Con -G8, cc1 deja
# en manos del ensamblador el acceso por $gp a las globales pequeñas (docs/research.md, sección 2).
gval="${8:--G0}"
# TOOLROOT: raíz donde está la toolchain (por defecto, el directorio actual). compare_units.py
# compila en worktrees de otras revisiones usando la toolchain del checkout principal.
root="${TOOLROOT:-.}"
bin="$root/tools/bin/$compiler"
as="$root/tools/bin/binutils/bin/mipsel-linux-gnu-as"
py="$root/.venv/bin/python"

case "$assembler" in
    gnu-as) filter=("$py" "$root/tools/gas_compat.py" "$compiler"); as_opt=(-O2) ;;
    # shellcheck disable=SC2206
    maspsx)
        filter=("$py" "$root/tools/maspsx/maspsx.py" $maspsx_flags)
        # maspsx necesita saber el -G (y no forzar -G0 en as) si la unidad usa $gp.
        [[ "$gval" != "-G0" ]] && filter+=("$gval" --dont-force-G0)
        as_opt=(-O1) ;;
    *) echo "cc.sh: ensamblador desconocido '$assembler'" >&2; exit 2 ;;
esac

as_cmd=("$as" -Iinclude -march=r3000 -mtune=r3000 -no-pad-sections "${as_opt[@]}" "$gval")

# shellcheck disable=SC2086  # los flags se separan a propósito
"$bin/cpp" -Iinclude -undef -Wall -lang-c -Dmips -D__GNUC__=2 -D__OPTIMIZE__ -D__mips__ \
    -D__mips -Dpsx -D__psx__ -D__psx -D_PSYQ -D__EXTENSIONS__ -D_MIPSEL -D_LANGUAGE_C \
    -DLANGUAGE_C $defines "$src" \
  | "$bin/cc1" -msoft-float $cflags -quiet -mcpu=3000 -fgnu-linker -mgas \
  | "${filter[@]}" \
  | "${as_cmd[@]}" -o "$out"

# Con -G distinto de 0, una global pequeña definida en C iría a .sdata/.sbss, y el linker
# script de splat no las coloca (las descarta). Hasta añadirlas, es un error explícito.
if [[ "$gval" != "-G0" ]]; then
    small=""
    while read -r name size; do
        (( 16#$size > 0 )) && small+="$name "
    done < <("$root/tools/bin/binutils/bin/mipsel-linux-gnu-readelf" -SW "$out" \
             | sed -nE 's/^ *\[ *[0-9]+\] +(\.(sdata|sbss|scommon)) +[A-Z_]+ +[0-9a-f]+ +[0-9a-f]+ +([0-9a-f]+) .*/\1 \3/p')
    if [[ -n "$small" ]]; then
        echo "cc.sh: $src define datos pequeños ($small) con $gval; el linker script no los" \
             "coloca. Decláralos extern o añade la sección a la config de splat." >&2
        rm -f "$out"
        exit 3
    fi
fi
