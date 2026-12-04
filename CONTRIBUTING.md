# Cómo contribuir

Lo que vale para cualquier cambio, y las trampas que ya costaron tiempo. Cómo compilar y las recetas para cambiar
código, datos y nombres: «Cómo compilar» y «Cómo modificar» del [README](README.md). El porqué de cada regla está en
[`docs/research.md`](docs/research.md), citado por su código («research BX2»).

## Reglas

1. **El build sigue idéntico.** Todo cambio a `main` deja los cuatro ejecutables iguales al original: `ninja` tiene
   que terminar con los cuatro `OK … sha1=`. Antes de proponer un cambio:

   ```sh
   python3 tools/configure.py && .venv/bin/ninja -j 2      # los cuatro OK … sha1=
   .venv/bin/ninja -j 2 portable && .venv/bin/ninja -j 2 shifted
   .venv/bin/python -m pytest -q tools/tests
   python3 tools/anchors.py check                          # si tocas citas de research o docs/research.md
   ```

   El CI no tiene el disco: en cada pull request compila las unidades que cambian desde la rama base y desde la tuya y
   exige el mismo código (`tools/compare_units.py`; una función nueva en C se compara con la huella del original en
   `config/fingerprints/`), y rechaza archivos del juego (`tools/hygiene.py`). No enlaza los ejecutables: el SHA-1 solo
   se comprueba en local.
   Un cambio que no tiene que ser idéntico (un mod, una función nueva) va dentro de `#ifdef PORTABLE` y se compila con
   `ninja portable` («Añadir una función» del README).
2. **Un truco de matching nuevo va detrás de su macro.** Las formas de C que solo están para que gcc 2.8.1 dé el
   código del original (`MATCH_REG`, `MATCH_OPAQUE`, `MATCH_FAKE`, `MATCH_BLOCK_BEGIN/END`, `WHILE`, `ELEM`…) están en
   [`include/common.h`](include/common.h): en el build normal expanden al truco y con `-DPORTABLE` desaparecen o se
   vuelven C llano. Un truco nuevo lleva su macro `MATCH_*` ahí (o va en `#ifndef PORTABLE`), con su porqué al lado, y
   `ninja portable` tiene que seguir compilando. `MATCH_FAKE` solo con la variable muerta en ese punto;
   `MATCH_BLOCK_BEGIN/END` sin `break` ni `continue` dentro (con `PORTABLE` saldrían de otro bucle). Research CA1.
3. **Los nombres viven en `config/symbols*.txt`** (uno por ejecutable: `symbols.txt` es el SLUS y lo leen todos;
   `symbols.shell.txt`, `symbols.level.txt`, `symbols.level2p.txt`; `symbols.slus_009.74.txt`, lo que solo ve el
   SLUS) y se cambian con `tools/rename.py`, que los pone en el símbolo y en `src/` a la vez (y en LEVEL y LEVEL2P si
   comparten el nombre). La receta de compilación vive solo en `config/units.json`. Cada símbolo lleva su origen y
   su confianza:

   - `origen=`: `guess` (leído del código; el de casi todos), `string` (lo dice una cadena del juego o de *Medal of
     Honor: Underground*), `sdk` (nombre de las bibliotecas PSY-Q), y unos pocos de casos especiales: `read` (leído de
     quién lo escribe y lo lee), `rodata` y `jtbl` (marcas de grupos de cadenas y de tablas de saltos), `constante` y
     `kseg0` (números que splat tomaría por direcciones, con `ignore:True`).
   - `conf=alta`: una fuente externa exacta (firma byte a byte, cadena de depuración, nombre del SDK).
   - `conf=media`: una fuente externa por orden o semejanza, o una lectura del código sin ambigüedad.
   - `conf=baja`: una suposición. Se apunta como tal, con lo que se miró.

   Un nombre, un campo o un comentario dicen lo que hace el código, no lo que parece: el build idéntico no ve un
   nombre falso. Un «no se puede» o «sin fuente» se escribe con la búsqueda que lo respalda.
4. **Nada del juego en el repositorio.** Ni `disc/`, ni `asm/`, ni `expected/`, ni `build/`, ni ningún archivo sacado
   de los ejecutables o del disco (`.gitignore` los excluye; `tools/hygiene.py` lo comprueba en el hook de
   `pre-commit` y en el CI). Las cadenas del juego no se copian al C: siguen como `INCLUDE_RODATA` + `extern`.
5. **El SDK no se toca.** Las unidades `src/*/sdk/sdk_*.c` son solo `INCLUDE_ASM` de las bibliotecas PSY-Q de Sony y no
   se decompilan (`hygiene.py` rechaza otra cosa en ellas). `rename.py` no entra en ellas.
6. **Poca RAM: `-j 2`.** Sin `-j`, ninja lanza un compilador por núcleo; con poca memoria o con otras cosas en marcha,
   `-j 2` como mucho.
7. **Las citas de research se resuelven.** Si el código o un documento cita un código de research («research BX2»,
   «(CA1)»), tiene que estar como ancla en `docs/research.md`; un hallazgo nuevo con código propio se anota allí como
   ancla. `tools/anchors.py check` lo comprueba (también en el CI).

## Cómo proponer un cambio

Una rama y un pull request contra `main`. El CI pasa dos comprobaciones: `hygiene` (nada del juego en ningún commit y
toda cita de research con su ancla) y `match` (tests y mismo código que `main` en las unidades que cambian). El CI no
tiene el disco: no enlaza, no comprueba los SHA-1 y no compila `ninja portable` ni `ninja shifted`; eso lo dice la
lista de la regla 1, en local, y conviene ponerlo en la descripción del pull request. Un mod o una función nueva
entra si va dentro de `#ifdef PORTABLE` y deja el build normal idéntico.

## Trampas conocidas

**Organización del código**

- LEVEL, LEVEL2P y SHELL están partidos en módulos (`src/level/walls.c`…; research BE20): los prototipos compartidos
  en `funcs.h`, los datos en `globals.h`, las macros y los `inline` en `inlines.h`, todo por `game.h`; lo de un solo
  módulo se declara en él.
- 40 módulos de LEVEL2P y sus cabeceras son los de LEVEL (`src/level2p/x.c` es `#include "../level/x.c"`), con las
  diferencias en `#ifdef LEVEL2P` (research BE22). Un cambio en uno de esos módulos cambia los dos overlays.
- En LEVEL2P, `PlayerCtl` cambia desde +0xA4 (research Z11): un nombre de campo de LEVEL no se copia por offset a su
  gemela de LEVEL2P sin leerla.
- Los documentos citan a veces las funciones por dirección: el nombre sale de `grep` de la dirección en
  `config/symbols*.txt`.

**splat y los símbolos**

- splat no sobrescribe `src/*.c`: si cambian los límites de las funciones (en `config/*.yaml`), hay que borrar esos
  `.c` y volver a ejecutar `configure.py`.
- En `config/symbols*.txt`, después de `//`, solo atributos `clave:valor` de splat; en las notas, nada de `;` ni de
  `palabra: ` (research BT3). `rename.py` lo comprueba.
- Una función del SLUS no puede llamarse como una interna de gcc (`abs` es `libc_abs`: research AC3).
- Una tabla de datos que splat escribe en `.short` parte sus punteros en dos y no se reubican (`g_PickupKinds`,
  research BX2): su símbolo lleva `type:s32`.
- Un dato que apunta dentro de un grupo de cadenas (el `INCLUDE_RODATA` de una unidad C) sale como `.word 0x80…` crudo
  si el símbolo del grupo no lleva `size:`; con él, `sím + off` (research BV1). Lo que solo debe ver el SLUS (las
  direcciones de la zona de los overlays) va en `config/symbols.slus_009.74.txt`, no en `config/symbols.txt`, que
  leen todos (research BV2).
- El `.rdata` del SDK (`0x8001476C`) es el segmento `main_lib` de `config/slus_009.74.yaml`; `__main` lleva
  `absolute:True`.

**`.rodata` y relleno**

- El `.rodata` va en la unidad C. Una cadena nombrada desde C necesita `force_not_migration:True` en su símbolo y su
  `INCLUDE_RODATA` delante de la función que la usa.
- `SKIP_ASM` (lo que usan el CI, `ninja report` y `try_func.py`) desplaza el `.rodata` si queda asm: para una función
  con tabla de saltos, `try_func.py --asm`. Una tabla seguida de relleno lleva `RODATA_PAD(N)`; `ASM_PAD(N)` es un `nop`
  de relleno tras una función.

**C con `asm`**

- GTE: con las macros de `include/gte.h`, una sentencia cada una; instrucciones sueltas seguidas van en una sola
  sentencia `__asm__` con `GTE_INSNS` (`include/gte.h` explica el porqué; ejemplos en `src/level/sky.c`).
- Un `jal` escrito en `__asm__` dentro de C que gcc optimiza tiene que declarar como pisados los temporales (`$1`–`$15`,
  `$24`, `$25`): con solo `"memory"`, gcc guarda valores en `$t`/`$v1` a través de la llamada (research W2).
- `register … asm("$30")` es sospechoso: gcc 2.8 no reserva `$fp` y mete ahí otra variable (research E15).

**Build**

- `ninja -t clean` borra también `expected/`; después, `ninja report`.
- Splat escribe `Error: Unable to determine a segment…` sin ningún símbolo detrás cada vez que saca el asm: no para el
  build.
- El build modificado tiene poca holgura entre el código y los datos de cada ejecutable: ver «Añadir una función» del
  README y [`docs/motor/memoria.md`](docs/motor/memoria.md).
