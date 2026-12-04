# Medal of Honor (PS1) en C

Decompilación completa de **Medal of Honor** (PlayStation, USA, 1999): el código del juego de sus cuatro ejecutables,
escrito en C y con nombres, tipos y comentarios, que compilado con la toolchain de la época reproduce el original
**byte a byte**. Las 2 269 funciones del juego son idénticas:

| Ejecutable | Qué es | Funciones del juego en C e idénticas |
|---|---|---|
| `SLUS_009.74` | arranque, heap, CD, dibujo en asm a mano y las bibliotecas PSY-Q | 179 / 179 |
| `SHELL.BIN` | overlay de los menús, la tarjeta de memoria y los vídeos | 506 / 506 |
| `LEVEL.BIN` | overlay de la campaña | 797 / 797 |
| `LEVEL2P.BIN` | overlay de la pantalla partida (2 jugadores) | 787 / 787 |

Sirve como base para leer cómo está hecho el juego, para mods y para empezar un puerto.

Palabras que salen en todo el repositorio:

- **Overlay**: un ejecutable sin cabecera que el SLUS carga en una zona fija de la RAM (`0x80039D90`); `SHELL.BIN`, `LEVEL.BIN`
  y `LEVEL2P.BIN` se turnan en ella.
- **Matching**: escribir el C de forma que el compilador de la época dé exactamente el código del original. Un **truco
  de matching** es una forma de C que solo está para eso (macros `MATCH_*` de `include/common.h`).
- **splat**: la herramienta que parte cada ejecutable original en ensamblador y datos (`asm/`, generado en tu máquina a
  partir de tu disco) y escribe el linker script. Con `INCLUDE_ASM`, una unidad C incluye una función de ese asm (hoy
  solo el SDK); con `-DSKIP_ASM` se compila solo el C, sin nada del juego (lo usa el CI).
- **Huella**: los hashes de cada ejecutable (`config/checksums.*`) y de cada función (`config/fingerprints/`), con los
  que el build y el CI comprueban el resultado sin distribuir el juego.
- **research XN** («research BX1», «(CA1)»): cita de un hallazgo, que se busca por ese código en
  [`docs/research.md`](docs/research.md).

> Este repositorio **no contiene nada del juego**: ni ejecutables, ni datos, ni el ensamblador que se saca de ellos.
> Para compilar hace falta una copia propia del disco.

## Qué hace falta

- **Un disco propio de la versión USA (SLUS-00974)**. Solo vale esa versión: el build comprueba la huella de cada
  ejecutable y se niega a trabajar con otra.

  | Archivo | Tamaño | SHA-1 |
  |---------|--------|-------|
  | `SLUS_009.74` (ejecutable principal) | 174 080 | `34d12aaa116cb1e87a7231dc97698b02a7e4a0a4` |
  | `SHELL.BIN` (overlay) | 351 912 | `f8dc782ec9092bb1c80a2e1e76019e6bc2338bf6` |
  | `LEVEL.BIN` (overlay) | 591 120 | `309bf40d2c423c13734589bf8ba8aae0089972b1` |
  | `LEVEL2P.BIN` (overlay, 2 jugadores) | 509 472 | `5cdd396be3c06ebc9ea1340ce54c85d358ca37a0` |

  SHA-256 y SHA-1 en [`config/checksums.sha256`](config/checksums.sha256) y [`config/checksums.sha1`](config/checksums.sha1).
- **Linux** (probado en WSL2/Ubuntu) con `build-essential`, `git`, `curl`, `python3` y [`uv`](https://docs.astral.sh/uv/),
  y conexión a internet la primera vez. Unos 650 MB de disco.

## Preparar el disco

1. Vuelca el disco a `.bin/.cue` y extrae su sistema de archivos (por ejemplo con `dumpsxiso`, de
   [mkpsxiso](https://github.com/Lameguy64/mkpsxiso)).
2. Ponlo en `disc/` (ignorado por git; puede ser un enlace simbólico):

   ```text
   disc/
   ├── Medal of Honor (USA).bin      (solo para montar un disco modificado)
   ├── Medal of Honor (USA).cue
   └── extracted/
       ├── SYSTEM.CNF
       ├── SLUS_009.74
       ├── SHELL.BIN, LEVEL.BIN, LEVEL2P.BIN
       └── DATA/, MOVIE/, ...
   ```

3. Comprueba que es la versión correcta, desde la raíz del repositorio ya clonado:

   ```sh
   sha256sum -c config/checksums.sha256          # los cuatro ejecutables: OK
   ```

Para compilar solo hacen falta los cuatro ejecutables de `disc/extracted/`.

## Cómo compilar

```sh
git clone <url> moh && cd moh                 # basta un clon normal: setup.sh trae el submódulo tools/maspsx
ln -s /ruta/a/tu/disc disc                    # o copia el directorio (ver «Preparar el disco»)
sha256sum -c config/checksums.sha256          # los cuatro ejecutables: OK
tools/setup.sh                                # toolchain y hook de git (≈2 min la primera vez)
python3 tools/configure.py                    # comprueba la huella, saca el asm con splat y escribe build.ninja
.venv/bin/ninja -j 2                          # compila, enlaza y verifica
```

`tools/setup.sh` crea `.venv` (Python 3.12, con `uv`), inicializa el submódulo [`maspsx`](https://github.com/mkst/maspsx),
descarga lo fijado en [`config/toolchain.json`](config/toolchain.json) (gcc 2.8.1 para PSX, objdiff-cli; verificado por
sha256) y compila desde su fuente binutils 2.35.2 y el gcc 2.7.2 parcheado de las bibliotecas. También activa el hook de
`pre-commit` (`.githooks/`), que rechaza archivos del juego; `--no-hooks` lo omite. `-j 2` limita la memoria; sin `-j`,
ninja usa todos los núcleos.

Resultado esperado, cuatro líneas con los SHA-1 de la tabla:

```text
OK build/SLUS_009.74 sha1=34d12aaa116cb1e87a7231dc97698b02a7e4a0a4
OK build/SHELL.BIN sha1=f8dc782ec9092bb1c80a2e1e76019e6bc2338bf6
OK build/LEVEL.BIN sha1=309bf40d2c423c13734589bf8ba8aae0089972b1
OK build/LEVEL2P.BIN sha1=5cdd396be3c06ebc9ea1340ce54c85d358ca37a0
```

El compilador avisa de ~230 cosas (sobre todo `conflicting types for built-in function memcpy` y, en el asm
transliterado a C del SLUS y de SHELL, `call-clobbered register used for global register variable`): son esperables y
no afectan al resultado. Splat escribe `Error: Unable to determine a segment…` sin ningún símbolo detrás cada vez que
saca el asm (en el primer build, dos veces por ejecutable): tampoco para el build.

Los objetivos de ninja:

| Objetivo | Qué hace |
|---|---|
| `ninja` | el build verificado: los cuatro ejecutables en `build/`, cada uno comparado con su SHA-1 |
| `ninja portable` | los cuatro sin los trucos de matching (`-DPORTABLE`), con los datos recolocados, en `build/portable/` |
| `ninja shifted` | los mismos objetos del build verificado enlazados con todo desplazado, en `build/shifted/` |
| `ninja report` | los objetos de comparación de objdiff (`expected/` y `build/skipasm/`); los usa `tools/try_func.py` |

```sh
.venv/bin/python -m pytest -q tools/tests     # tests de las herramientas
python3 tools/anchors.py check                # toda cita de research tiene su ancla en docs/research.md
```

`ninja -t clean` borra también `expected/` (después, `ninja report`).

## Cómo modificar

Cómo está hecho el motor, por subsistemas: [`docs/motor/`](docs/motor/README.md) (y, antes de crecer nada,
[`memoria.md`](docs/motor/memoria.md)). Por qué el código es así (compiladores, trucos de matching, nombres, fallos del
original, cómo se probó): [`docs/research.md`](docs/research.md). Las recetas de abajo se probaron una vez cada una
jugando hasta la primera misión en un emulador (research CI2).

**El build normal es una comprobación, no un taller.** `ninja` exige los cuatro SHA-1: con cualquier cambio falla a
propósito y dice dónde está el primer byte distinto (`dirección 0x80061DB4 (Player_NewLife+0xAC)`), pero deja el
ejecutable cambiado en `build/`. Sirve para un cambio **del mismo tamaño**. Si el código de un overlay crece o mengua,
su `.data` se mueve, y el dibujo en asm del SLUS lee datos de los overlays por dirección fija; además LEVEL acaba
justo donde empieza el `.bss` del SLUS ([`memoria.md`](docs/motor/memoria.md)). Probado: con una función más en LEVEL
(12 bytes) el juego no llega a la misión 1. Para cambios de otro tamaño está `ninja portable`.

### Cambiar una función (mismo tamaño)

Cambiar una constante o una condición que no añada instrucciones, en `src/`:

```sh
# p. ej. en Player_NewLife (src/level/main_loop.c): obj->health = 0x800000;  ->  0x400000;
.venv/bin/ninja -j 2                     # falla en build/level.ok y dice la dirección: es lo esperado
ls build/SLUS_009.74 build/*.BIN         # los cuatro, con el cambio
```

Resultado: con `health = 0x400000` el jugador empieza la misión 1 con salud 64 en vez de 128. Ojo: la de LEVEL2P
puede estar en otro archivo (aquí, `src/level2p/main_loop.c`); los 40 módulos compartidos (`#include "../level/x.c"`)
cambian los dos overlays. Como ninja se para en el primer ejecutable que no verifica, con un cambio en un módulo
compartido usa `ninja -j 2 -k 0` para que se regeneren los dos.

Para ver qué código da otra versión de una función sin tocar el fuente: escríbela entera en un archivo aparte y
`tools/try_func.py` la compila en su unidad y la compara con el original (hace falta `ninja report` antes):

```sh
.venv/bin/ninja -j 2 report
.venv/bin/python tools/try_func.py src/level/main_loop.c Player_NewLife mi_version.c   # % idéntico y primeras diferencias
```

### Añadir una función (o cambiar el tamaño de una)

`ninja portable` compila los cuatro con `-DPORTABLE` (sin los trucos de matching de `include/common.h`) y los enlaza
con el código libre y cada zona de datos un poco más arriba, recalculando las direcciones que cruzan de un ejecutable
a otro (`tools/shifted.py`). Toma como original el build normal (`build/*.elf`): ese tiene que seguir idéntico, así
que el cambio va dentro de `#ifdef PORTABLE`:

```c
#ifdef PORTABLE
s32 Player_StartHealth(void) {           /* función nueva */
    return 0x400000;
}
#endif
...
#ifdef PORTABLE
        obj->health = Player_StartHealth();
#else
        obj->health = 0x800000;
#endif
```

```sh
.venv/bin/ninja -j 2 && .venv/bin/ninja -j 2 portable    # el normal, idéntico; el modificado, en build/portable/
```

Cuánto puede crecer el código: lo que queda entre el final del código y el principio de los datos de cada ejecutable
en `build/portable/` (hoy LEVEL 60 bytes, LEVEL2P 132, SHELL 380; en el SLUS, 168 delante de sus datos de bibliotecas
y 120 delante de `main2`). Pasarse da `cannot move location counter backwards` al enlazar. Para más, se sube
`PORTABLE_PAD` en `tools/shifted.py` (sin probar): cada archivo tiene que seguir cabiendo en sus sectores del disco
(holgura del último sector de LEVEL, 752 bytes, de los que el relleno ya usa 256), y el heap encoge lo mismo
([`memoria.md`](docs/motor/memoria.md): unos 24 KB de margen en el peor nivel medido).

`ninja shifted` hace lo mismo con el build verificado (todo desplazado unos bytes, sin cambiar el código): sirve para
comprobar que no queda ninguna dirección fija entre ejecutables (research BX1).

### Cambiar datos

Los datos de los ejecutables (tablas, valores iniciales) no están en C: los saca splat del original a
`asm/*/data/*.data.s`, con la dirección en el comentario de cada línea. Se cambia ahí, con el mismo tamaño, y se
compila como arriba:

```sh
# g_Weapons (13 WeaponDef de 0x44 bytes en 0x80093640; WeaponDef en src/level/level.h): clipSize (+0xA) del arma 12
grep -n '8009397A' asm/level/data/level_data.data.s      # .short 0x0008  ->  .short 0x0010
.venv/bin/ninja -j 2
```

Resultado: en la misión 1 el arma 12 lleva 16 balas en el cargador en vez de 8 (y 16 de reserva en vez de 24). El
cambio se pierde cuando splat vuelve a sacar el asm (`configure.py` tras tocar `config/*.yaml` o `config/symbols*.txt`):
guarda una copia del `.s` antes de cambiarlo y el `diff -u` entre los dos fuera del repositorio (se vuelve a aplicar
con `patch -p0`), o escribe el valor desde C al cargar el nivel. `asm/` no se sube nunca (sale del juego).

### Cambiar un nombre

Un nombre de función o de dato vive en `config/symbols*.txt`; `tools/rename.py` lo cambia allí y en `src/` (en
LEVEL y LEVEL2P a la vez si los dos lo usan), y el build sigue idéntico:

```sh
.venv/bin/python tools/rename.py level 0x80061D08 Player_BeginLife guess media "nota"
python3 tools/configure.py && .venv/bin/ninja -j 2     # cuatro OK
```

Campos de una estructura: `tools/rename.py field EXE STRUCT 0xOFF=nombre` (con `build.ninja` ya generado). Normas de
nombres y de confianza, en [`CONTRIBUTING.md`](CONTRIBUTING.md).

### Probarlo en un emulador

Este repositorio no trae herramienta para montar un disco con los ejecutables cambiados. Lo que hay que saber para
hacerlo:

- El juego busca sus archivos por el directorio ISO 9660 del disco (tiene su propio `CdSearchFile`,
  [`arranque.md`](docs/motor/arranque.md)), no por sectores fijos.
- La vía probada en el proyecto fue escribir cada ejecutable de `build/` (o `build/portable/`) en los mismos sectores
  que el original dentro de la imagen `.bin` (Mode 2 Form 1, 2 048 bytes de datos por sector), sin mover ningún archivo:
  cada ejecutable tiene que caber en sus sectores, y si su tamaño cambia hay que escribirlo también en su entrada del
  directorio raíz (los dos campos de tamaño, el little endian y el big endian). Sin recalcular el EDC/ECC de los sectores cambiados, PCSX-Redux lo carga; otros emuladores pueden
  rechazarlo.
- Reconstruir la imagen entera desde `disc/extracted/` con una herramienta externa (p. ej. `mkpsxiso`) es otra vía; no
  se ha probado en este proyecto.

## Dónde mirar

- [`docs/motor/`](docs/motor/README.md): **cómo funciona** el juego, un documento por subsistema (arranque, escena,
  objetos, IA, jugador, dibujo, sonido, menús…), el mapa de memoria y la frontera de plataforma para un puerto.
- [`docs/research.md`](docs/research.md): **por qué el código es así**: compiladores y build, el SDK, los trucos de
  matching, cómo se pusieron los nombres, fallos del original, verificación. El código cita sus hallazgos por código
  («research BX1»); `docs/research.md` los lleva como anclas.
- `src/`: el C, un directorio por ejecutable (`main/` es el SLUS); `include/`, las cabeceras comunes; `config/`, la
  receta de compilación (`units.json`), la configuración de splat (`*.yaml`) y los nombres (`symbols*.txt`).
- [`CONTRIBUTING.md`](CONTRIBUTING.md): las reglas para cambiar algo y las trampas conocidas.

## Estado y límites conocidos

- Las 2 269 funciones del juego están en C e idénticas al original; ninguna queda en asm ni como `NON_MATCHING` (C que
  hace lo mismo con otro código).
  Todas tienen nombre y comentario, y las estructuras están tipadas (ningún acceso por offset).
- **El SDK de Sony (PSY-Q 4.6) no se decompila**: sus funciones (348 en el SLUS y 31 en SHELL) siguen como
  `INCLUDE_ASM` del original en `src/*/sdk/`, identificadas por las firmas de PSY-Q. Las partes de las bibliotecas
  sin firma sí están en C, en unidades `game_*` del SLUS y de SHELL.
- Una parte del SLUS (el dibujo, escrito a mano en asm en el original) está transliterada a C instrucción a
  instrucción: es C, pero no C legible ([`dibujo.md`](docs/motor/dibujo.md), [`plataforma.md`](docs/motor/plataforma.md)).
- Los nombres son una lectura del código, con su confianza en `config/symbols*.txt` (`conf=alta|media|baja`). Quedan
  60 en `conf=baja`, todos de las bibliotecas PSY-Q (funciones estáticas y datos sin nombre en ninguna fuente).
- El build modificado (`ninja portable`) tiene poca holgura (ver «Añadir una función») y no hay herramienta incluida
  para montar el disco.
- El código se compila solo con la toolchain de la época; compilarlo con un gcc moderno (para un puerto) está
  inventariado en [`plataforma.md`](docs/motor/plataforma.md), no hecho.

## Aviso sobre el uso de IA

Buena parte del trabajo (decompilación, nombres, tipos y comentarios) lo propuso una IA (Claude). **Los nombres y
comentarios pueden estar mal**: son una lectura de qué hace el código, revisada varias veces contra él. La única
autoridad es el **código máquina original**: el build idéntico (los cuatro SHA-1) lo comprueban las herramientas.

## Aviso legal

Proyecto sin ánimo de lucro y sin relación con Electronic Arts, DreamWorks Interactive ni Sony. *Medal of Honor* y
el juego son de sus respectivos propietarios; el SDK PSY-Q es de Sony. Este repositorio no distribuye ningún archivo
del juego ni del SDK: el código de las bibliotecas sale, al compilar, del ejecutable del disco de cada usuario.

Licencia: lo que es trabajo de este proyecto (el C escrito, los nombres, los comentarios, la documentación y las
herramientas) se cede al dominio público con [CC0 1.0](LICENSE). No cubre el juego ni el SDK, que siguen siendo de
sus propietarios.
