# Mapa de memoria

Dónde vive cada cosa en los 2 MB de RAM de la PS1 (KSEG0, `0x80000000`–`0x80200000`) mientras se juega, y cuánto cabe.
Las direcciones son las del original y del build idéntico; cada una va con el símbolo que la fija (en `config/symbols*.txt`
o en el yaml de splat), que es lo que hay que mover para cambiarla. De la auditoría, eje D (research BV).

## De un vistazo

| desde | hasta | tamaño | qué | símbolo o dónde se fija |
|---|---|---|---|---|
| `0x80000000` | `0x80010000` | 64 KB | BIOS y núcleo (vectores, tablas del sistema) | — |
| `0x80010000` | `0x8001476C` | 18 284 | SLUS: dibujo en asm escrito a mano (`game_80010000.c`) | `Tri_Subdivide` (principio del `.text`, `vram` de `config/slus_009.74.yaml`) |
| `0x8001476C` | `0x8001535C` | 3 056 | SLUS: `.rodata` de las bibliotecas (segmento `main_lib`) | `g_Ctors` (vacía, en la misma dirección que la primera cadena) |
| `0x8001535C` | `0x8002D4F8` | 98 716 | SLUS: código de las bibliotecas (PSY-Q, libgcc) y el crt0; el del juego está en `game_80010000.c` y `main_text2.c` | `SetSp` |
| `0x8002D4F8` | `0x800361E0` | 36 072 | SLUS: `.data` (`main_data1`); `$gp` = `0x80035D1C` | `__new_handler` es el dato de `$gp` |
| `0x800361E0` | `0x80037D90` | 7 088 | SLUS: `.rodata` y código de `main_text2.c` (`main`, CD, heap) | `CdMakePath` es la primera función |
| `0x80037D90` | `0x80039D90` | 8 192 | SLUS: `.data` de `main2` (`g_Overlays`, `g_GameOpts`, estadísticas `g_Level*`, variables del heap) | `g_HeapFree` es la última |
| `0x80039D90` | fin del overlay | ver abajo | **el overlay cargado** (SHELL, LEVEL o LEVEL2P) | `g_OverlayArea` (SLUS), `g_OverlayId` (overlay) |
| `0x800CA2A0` | `0x800D17E8` | 30 024 | `.bss` del SLUS: fuera del archivo, el crt0 lo pone a cero al arrancar | `g_CrtSavedRa` … `g_BssEnd` |
| `0x800D17E8` | `0x801FCFF8` | 1 226 768 | heap (`malloc`/`HeapAlloc`) | `g_CrtHeapAddr`, `g_CrtHeapSize` |
| `0x801FCFF8` | `0x801FFFF8` | 12 KB | pila | `_ramsize`, `_stacksize` |
| `0x1F800000` | `0x1F800400` | 1 KB | scratchpad (fuera de la RAM; eje E) | `SCRATCHPAD` |

El archivo `SLUS_009.74` lleva `0x2A000` bytes de código y datos desde `0x80010000` (cabecera PS-X EXE: entrada
`__start`, `0x8001DFD4`); los últimos `0x270`, de `0x80039D90` a `0x8003A000`, son relleno a cero que el primer overlay
pisa (`g_OverlayArea` es ese trozo).

## Los overlays

`main` (`main_text2.c`) carga uno cada vez en `g_OverlayArea` con `LoadOverlayFile` y salta a su entrada; la tabla
`g_Overlays` da, para cada uno, el nombre, el archivo y la entrada (`shell_entry`, `level_entry`, `level2p_entry`). La
carga copia el último sector parcial desde `g_SectorBuf` (`CdLoadFile`), así que no se escribe el relleno del sector,
pero sí **un byte más**: `CdLoadFile` acaba con `buf[size] = 0`. Con LEVEL ese byte cae en `g_CrtSavedRa`, el primero del
`.bss` del SLUS, que solo usa el crt0 antes de `main`: no hace daño, pero el límite real es el tamaño del archivo + 1. Los overlays no tienen `.bss`: lo que empieza a cero va en su `.data`.

| overlay | `.rodata` | `.text` | `.data` | fin | tamaño | hueco hasta el `.bss` del SLUS |
|---|---|---|---|---|---|---|
| SHELL | `0x80039D90` | `0x8003BE58` | `0x8007A210` | `0x8008FC38` | 351 912 | 239 208 |
| LEVEL2P | `0x80039D90` | `0x8003D9A8` | `0x8008D0B4` | `0x800B63B0` | 509 472 | 81 648 |
| LEVEL | `0x80039D90` | `0x8003D698` | `0x80090DE4` | `0x800CA2A0` | 591 120 | **0** (y el byte de `buf[size] = 0` pisa `g_CrtSavedRa`) |

Los límites salen de `config/{shell,level,level2p}.yaml` (`vram` y subsegmentos). LEVEL acaba justo donde empieza el
`.bss` del SLUS: el original se enlazó poniendo el `.bss` detrás del overlay más grande.

## El heap

Lo prepara el crt0 (`__start`): de `g_BssEnd` hasta la pila, que empieza 8 bytes por debajo de `_ramsize` (2 MB) y mide
`_stacksize` (`0x3000`); tamaño `0x1FFFF8 − 0x3000 − 0xD17E8`. Guarda la base y el tamaño en `g_CrtHeapAddr` y
`g_CrtHeapSize` (su propio `InitHeap` va con la base + 4, en el hueco de retardo del `jal`); `main` vuelve a
llamar a `InitHeap` con ellos antes de cargar cada overlay y `ResetHeap` justo antes de saltar a él, así que cada overlay
empieza con el heap entero: 1 226 768 bytes, de `0x800D17E8` hasta pegar con la pila, para todo lo que piden `malloc`,
`calloc` y `__builtin_new` (algo menos de libre: `InitHeap` alinea la base a 16 y cada bloque lleva una cabecera de 16).
`g_HeapPeak` y `g_HeapMinFree` guardan el máximo usado y el mínimo libre desde el último `InitHeap`, en bloques de 16
bytes (sus sumas dan siempre los 76 671 bloques del heap vacío). Medidos al final de cada partida por guion de la
campaña (con un guion del repositorio original, research BX5: 24 niveles con 2400 fotogramas de mono, la misión 1, menús y
pantalla partida): el pico es 75 160 bloques (1 202 560 bytes) en el nivel 5 con mono, y el mínimo libre, 1 511 bloques
(**24 176 bytes**); en el resto de niveles quedan entre 29 y 136 KB libres, en SHELL 71 KB y en la pantalla partida 198 KB.
Es una cota por abajo (el mono no recorre el nivel entero), pero dice que el margen de los niveles es de decenas de KB: un
mod que alargue el `.bss` del SLUS o un overlay más que eso, o que pida memoria en el nivel, puede quedarse sin heap. El
build desplazado `SHIFT_OVL_PAD=0` da los mismos picos con 512 bytes menos de heap (32 bloques menos de mínimo libre).

## Qué hay que mover para crecer

- **Un overlay más grande que LEVEL** (o igual: ver el byte de `buf[size] = 0`) pisa el `.bss` del SLUS. Para hacer sitio hay que subir el `.bss` (sus 29 símbolos
  de `config/symbols.txt` entre `g_CrtSavedRa` y `g_BssEnd`, más los `D_800C…`/`D_800D…` que splat pone en
  `build/undefined_syms_auto.txt`), y el heap se encoge lo mismo. Los overlays ven esas direcciones como absolutas
  (`build/*.undefined_syms_auto.txt`): se vuelven a enlazar con las nuevas.
- **Un SLUS más grande** choca con `g_OverlayArea`: hay que subir el punto de carga (el `vram` de los tres yaml,
  `g_OverlayArea` en `config/symbols.slus_009.74.txt` y `g_OverlayId` en `config/symbols.{shell,level,level2p}.txt`), y con
  él los overlays enteros.
- **Las referencias cruzadas** se resuelven por número, no por enlace: los overlays llaman al SLUS y leen sus datos por
  las direcciones de `config/symbols.txt`, y el SLUS cita las entradas de los overlays por las de
  `config/symbols.slus_009.74.txt`, cuyo valor fija `main_text2.c` (`ninja shifted` y `ninja portable` comprueban
  que cuadran con cada overlay al enlazar, `tools/shifted.py`). Mover el SLUS o un overlay pide regenerar esos números desde el `.map` del otro.
- **Dentro de cada ejecutable** ya no queda ningún puntero crudo en los datos salvo tres con su porqué (research BV1):
  dos órdenes de la GPU (`0x80000000`, en `moveimage_packet` y `ot_term`) y `__new_handler`, que apunta a una función
  pegada a `ChangeClearRCnt` dentro de un `INCLUDE_ASM` del SDK. La cabecera del SLUS (`asm/main/header.s`, de splat)
  lleva la entrada y la dirección de carga como números. Una tabla que splat escribe en medias palabras (`.short`) parte
  sus punteros en dos y tampoco se reubica: era `g_PickupKinds`, ahora con `type:s32` (research BX2).
- **El SLUS lee datos de los overlays** por número: el dibujo en asm (`game_80010000.c`, macro `OVL`) cita 30 datos de
  LEVEL y LEVEL2P (`g_DrawCtx`, las luces, los nodos visibles…) como `D_8009…`/`D_800A…` (la dirección va en el nombre;
  splat los escribe en `build/undefined_syms_auto.txt` y el enlazador los toma de ahí). Si un overlay cambia, en el build
  normal hay que reescribir esas macros y las tres copias de las entradas a mano; el build desplazado los recalcula.

## El build desplazado

`ninja shifted` (`tools/shifted.py`, research BX1) enlaza los mismos objetos con todo movido; jugado, es la prueba de que lo
de arriba basta. Es lo mismo que haría un mod que añade código o datos al principio de cada sección. Relleno de `0x80` bytes
delante del código del SLUS y de sus dos zonas de datos (`main_TEXT_START`, `main_lib_DATA_START`, `main2_DATA_START`) y
delante del `.text` y del `.data` de cada overlay; los overlays se cargan `0x180` más arriba (`g_OverlayArea` en
`0x80039F10`) y el `.bss` del SLUS sube `0x300` (`g_CrtSavedRa` en `0x800CA5A0`, `0x80` detrás del final del LEVEL
desplazado, `0x800CA520`), así que el heap mide `0x300` bytes menos. El tamaño está elegido para que cada archivo quepa
en sus sectores del disco: el SLUS crece dentro de los `0x270` bytes a cero de su final (sigue midiendo `0x2A800`) y
cada overlay `0x100` bytes dentro de la holgura de su último sector, de modo que el disco desplazado
(los ejecutables de `build/shifted/` puestos en sus sectores de la imagen) no cambia ningún LBA. El tiempo de carga sí cambia un poco:
`CdLoadFile` copia el último sector parcial con `memcpy` y en cada overlay son `0x100` bytes más, lo que basta para
que el juego llegue un fotograma antes o después a algunos sitios y las capturas por fotograma dejen de compararse. Para
jugarlo contra el original se usa la variante `SHIFT_OVL_PAD=0` (variable de entorno de `tools/shifted.py`, research
BX3): sin relleno dentro de los overlays, cada uno se mueve entero con `g_OverlayArea` y sus archivos miden lo mismo
que los originales.

| | original | `ninja shifted` | `SHIFT_OVL_PAD=0` |
|---|---|---|---|
| entrada del SLUS (`__start`) | `0x8001DFD4` | `0x8001E054` | `0x8001E054` |
| `g_OverlayArea` | `0x80039D90` | `0x80039F10` | `0x80039F10` |
| `shell_entry` / `level_entry` / `level2p_entry` | `0x8005FC28` / `0x80064374` / `0x8005F280` | `+0x200` cada una | `+0x180` |
| fin de LEVEL | `0x800CA2A0` | `0x800CA520` | `0x800CA420` |
| `.bss` del SLUS | `0x800CA2A0`–`0x800D17E8` | `0x800CA5A0`–`0x800D1AE8` (`+0x300`) | `0x800CA4A0`–`0x800D19E8` (`+0x200`) |

