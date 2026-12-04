# Research: por qué el código es así

Este documento es el **research destilado** del proyecto: lo que sigue siendo cierto y útil de su diario de trabajo,
ordenado por tema. El diario completo (más de 8 000 líneas, por sesiones, con lo que se probó, lo que se corrigió
después y los recuentos de cada momento) se queda en el repositorio original del proyecto, donde se escribió; aquí no
está. Aquí casi no hay historia ni recuentos intermedios (solo donde explican un método, como la muestra en frío de la
sección 11), ni el camino de matching ya cerrado (todas las funciones son idénticas): solo el hallazgo vigente, con los nombres de hoy (`Obj`, no `Player`; `PlayerCtl`, no
`Ctl_7BD68`).

**Cómo leer las citas.** El código, `config/symbols*.txt`, `tools/` y `docs/motor/` citan el diario por código
(«research CA2», «(BC1)», «S22, S24»). Cada sección de este documento lleva como anclas, en su título o en la línea
`Anclas:` de debajo, los códigos que resume; así una cita se resuelve buscando el código aquí. Si un hallazgo antiguo se
corrigió después, su código se ancla en la sección del hallazgo vigente, con la nota «superado por». `tools/anchors.py
check` comprueba que toda cita tiene su ancla (research CM1).

**Herramientas que no están aquí.** Este repositorio lleva el decompilado y lo necesario para compilarlo y cambiarlo.
Las herramientas que se citan abajo y no están en `tools/` (`replay.py` y `tools/redux/` con PCSX-Redux, `retype.py`,
`difftest.py`, `underground.py`, `sdk_match.py`, `status.py`, `gate.sh`, `nonmatching`, los guiones de
`tools/research/`…) son del repositorio original: se citan para decir cómo se llegó a cada hallazgo, no para usarlas
aquí. Lo mismo sus documentos de seguimiento (el estado y el plan de la auditoría) y sus «reglas» («regla 6», «regla
"una vez por truco"»), que son las de aquel repositorio y no coinciden en número con las de
[`CONTRIBUTING.md`](../CONTRIBUTING.md), que son las que valen aquí. Las marcas `retype:` de las cabeceras se reescribieron aquí
como comentarios llanos («Clase de Obj.ctl: la reserva Obj_Create en …», «Tipada leyendo el código…»).

**Lo que no se repite aquí.** El funcionamiento del motor por subsistema está en [`docs/motor/`](motor/README.md) (un
documento por subsistema, el mapa de memoria y la frontera de plataforma); la sección 6 solo recoge lo que el diario
aporta además y enlaza el documento.

**Dos homónimos.** Los códigos R1–R10 existen dos veces: en el diario (la sesión del tipado de SHELL, sección 5.1) y
en los diarios de las *features* 001–005, que ya no están en el repositorio. Las citas «R1» de `tools/cc.sh`/
`tools/gas_compat.py` y «R4» de `include/include_asm.h`/`tools/compare_units.py` son de la feature 001 (sección 2), y
«R2» de `src/level/pad.c` es de la feature 005 (sección 6.7).

Contenido:

1. El ejecutable y el disco
2. Toolchain y build
3. El SDK (PSY-Q)
4. Matching: las formas del C y los trucos
5. Tipos, nombres y confianza
6. El motor: lo que el diario añade a `docs/motor/`
7. Fallos, rarezas y código muerto del original
8. Desplazable (eje D)
9. Portable y plataforma (ejes C y E)
10. Verificación
11. Auditoría
12. Negativas, con la búsqueda que las respalda
13. Lo que queda sin probar

---

## 1. El ejecutable y el disco

- `SYSTEM.CNF` arranca `SLUS_009.74`: `.text` cargado en `0x80010000` (tamaño `0x2A000`), entrada `__start`, `$gp`
  `0x80035D1C` (solo lo usa `main_text2.c`, compilado con `-G8`: sus globales pequeñas van por `%gp_rel`), `.bss` de `0x800CA2A0` a
  `0x800D17E8` (`g_BssEnd`).
- Tres overlays sin cabecera, `SHELL.BIN`, `LEVEL.BIN` y `LEVEL2P.BIN`, cargados en `g_OverlayArea` (`0x80039D90`);
  el SLUS los conoce por la tabla `g_Overlays` (archivo y entrada: `shell_entry`, `level_entry`, `level2p_entry`). La
  lógica del juego está casi entera en ellos; el SLUS es el arranque, las bibliotecas de PSY-Q, el heap, el CD y el
  dibujo en asm a mano.
- El juego es C++ compilado con `cc1plus` (sección 2.1). Nombres de archivo del original que se conocen por cadenas:
  `tsp.cpp`, `tsp2p.cpp`, `objects.cpp`, `cd.cpp`, `cdio.cpp`.
- LEVEL es la campaña (24 niveles) y LEVEL2P la pantalla partida; comparten casi todo el código y lo
  compilan dos veces con diferencias (sección 2.5, `docs/motor/dos_jugadores.md`).
- Mapa de memoria, heap, scratchpad y holguras: [`docs/motor/memoria.md`](motor/memoria.md).

## 2. Toolchain y build

### 2.1 Compiladores: cuál y por qué (BA, AY8, BB8, Y3, G8)

Anclas: BA1, BA2, BA3, BB1, C1, C2, C3, G10, S22, Y2, Y4; superados: G10, C2 y C3 (el r28) por BA2, el «+ 7» de AY8 por BA2, G8 por BC1

- **Overlays: gcc 2.8.1** (`gcc-2.8.1-psx` de decompals/old-gcc), `-O2 -G0`. El demo SLUS_900.72 (sección 10.7), que
  trae LEVEL enlazado en el ejecutable, se compiló con 2.8.1 `-O2 -G8` (Y2); el disco final, con `-G0`.
- **El original se compiló como C++** con `cc1plus` (Y3): el frontal de C++ mete un `NOTE_INSN_DELETED` por sentencia,
  y eso cambia las cuentas de vida en luids que usa `loop.c` (`move_movables`); una llave de más por sentencia lo
  reproduce en `cc1`. Compilar todo con `cc1plus` se descartó (Y4: solo dos funciones salían mejor) y, con el C actual,
  `cc1plus` con y sin `-fexceptions` da lo mismo que `cc1` (BJ9, sección 4.3). El build usa `cc1`.
- **SLUS y las tres unidades de biblioteca de SHELL: `gcc-2.7.2-psx-lib`** (BA2), un gcc 2.7.2 compilado desde la
  fuente por `tools/setup.sh` con el parche `tools/patches/gcc-2.7.2-psx-lib.patch`: los cambios fechados en el
  ChangeLog de 2.8.1 hasta febrero de 1997 (la lista, con fechas, en la cabecera del parche). Las bibliotecas de PSY-Q
  se compilaron con una versión de desarrollo entre 2.7.2 y 2.8 (BA1): 2.5.7, 2.6.x, 2.7.0 y 2.7.1 con la fuente
  natural de las bibliotecas se descartaron, y del ChangeLog se rechazan por el código `reload_cse_regs` (marzo de 1997),
  `get_last_value_validate` (abril), el epílogo con hueco (julio), `force_to_mode` y las direcciones partidas.
  Sustituye a `gcc-2.7.2-psx-r28` (G10, C2, C3: 2.7.2 con dos cambios de 2.8 portados, el robo del destino de `reorg`
  `find_dead_or_set_registers` y el recuento de referencias de `combine`), que sale de `toolchain.json` (BB8). Con 2.8.0
  se rompen ocho funciones de SHELL (BB1).
- **`-mhard-float` en las bibliotecas** (AY8): el umbral de `loop.c` cuenta los registros no fijos
  (`1 + n_non_fixed_regs`), y las bibliotecas no llevaban `-msoft-float` y el juego sí. `cc.sh` pone `-msoft-float`
  delante de los `cflags` de la unidad, así que el `-mhard-float` de `units.json` gana. El «umbral + 7» que se probó en
  AY8 era un error: compensaba la falta del `combine_givs` de uso único (BA2).
- **`main_text2.c`** (las funciones del juego dentro del SLUS: heap, CD, arranque) va con gcc 2.8.1 `-G8`, como el
  demo; `cc.sh` pasa al ensamblador el mismo `-G` que a cc1 (de la feature 004).
- Banco de compiladores (C1): 2.7.0, 2.7.1, 2.7.2.x y PSY-Q 4.0 (2.7.2.SN32) dan lo mismo que 2.7.2; PSY-Q 4.3 es
  2.8.0 y 4.4 es 2.8.1; peores, cygnus 2.7.2 (PSY-Q 4.1), 2.7.2-cdk (parte direcciones), 2.5.7, 2.6.3, 2.91.66 y
  2.95.2. Ningún flag mejora. Formas del C que dependen del compilador (BA3): un `s32` que es `typedef` impide plegar
  `while (n--)` (`fold` compara tipos; con `int` sale `bne n,-1`); un puntero a función que devuelve `int` o `void`
  cambia el reparto.
- **`G8`** (hueco de un salto sin rellenar tras un `sw`, en `PadSetVibration` y `CDCallback1/2`): no era el C ni el
  compilador, sino el ensamblador (sección 2.2, BC1).

### 2.2 GNU as y `gas_compat.py` (R1 de la feature 001, BC1, BA6)

Anclas: G1, L73, L74, L77, AY5, S28, R1; superados por BC1: L74, AY5, la regla pendiente de L77 y las barreras de gas a mano de S28/S29/S41

- El juego se ensambló con **GNU as**, no con ASPSX (R1 de la feature 001): el relleno del hueco de un `jal` con la
  instrucción anterior y el `nop` tras `jr ra` con `lw ra` delante son del `reorder` de gas. Se usan binutils 2.35.2;
  `tools/gas_compat.py` reescribe lo que el as de 1997–1999 hacía distinto:
  - `move` → `addu $a,$b,$0` (el moderno usa `or`);
  - `div`/`divu`/`rem`/`remu` de tres operandos con la división antes de la comprobación de cero;
  - `LabelNop` (G1): una etiqueta entre una carga y su uso iba delante del `nop` de retardo;
  - `DivNop` (L73): `nop` entre el `mflo`/`mfhi` de la expansión de `div` y una instrucción que lo lee;
  - `li.d` a registros enteros, palabra baja delante;
  - **`NoSwap`** (BC1): **el as del juego no rellenaba huecos de retardo**; los rellena siempre cc1 (`reorg`) y donde
    no puede queda un `nop`. El gas moderno mete la instrucción anterior en el hueco. La regla pone una barrera
    `.set noreorder`/`.set reorder` delante de cada salto. Sustituye a dos reglas parciales anteriores, `UnalignedNoSwap`
    (L74) y `VolatileNoSwap` (AY5), y explica G8, L77 (la copia de 3 palabras seguida de `j`/`jr`) y los `.set noreorder`
    vacíos que se escribían a mano (S28, S29, S41): ya no hacen falta.
- `DivNop` y `NoSwap` solo se aplican a las unidades de gcc 2.8.1. **Las bibliotecas de PSY-Q se ensamblaron con otro
  programa** (BA6): en ellas la etiqueta va detrás del `nop` y un `swr` sí va al hueco, que es lo que hace el as
  moderno; `LabelNop` tampoco se les aplica.
- Una regla nueva solo se añade con su evidencia y su test, si una función deja de coincidir por una codificación.

### 2.3 splat, símbolos y `.rodata` (G3, S29, H33, AP2, BV1, BV2)

- `.rodata` va en la unidad C; una cadena nombrada desde C necesita `force_not_migration:True` y su `INCLUDE_RODATA`
  delante de la función. `SKIP_ASM` (el build sin asm, sección 2.4) desplaza el `.rodata`.
- **`RODATA_PAD(N)`** (G3): en el original algunas tablas de saltos llevan una palabra a cero de relleno que gcc no
  emite; sin ella todo el `.rodata` que sigue se desplaza. También al final de un módulo cuyo `.rodata` no acaba en
  múltiplo de 8 (BE20). `ASM_PAD(N)`: `nop` tras una función (los límites de módulo del original).
- **Constantes que parecen direcciones** (S29, H33): `D_80000000` (base de KSEG0 en los OR de direcciones del asm de la
  piel y de `Frame_VSyncCallback`), `D_80002204` y, en SHELL, `D_7FFFFF` (`lui 0x80` + `addiu -1`) llevan `ignore:True`
  en los símbolos: si no, splat las toma por datos y ningún C coincide. `D_80000000` se fija con `.set` en
  `game_80016B60.c`, otro objeto, para que gas conserve la reubicación del asm a mano.
- **Un nombre del SLUS no puede estar en una dirección de un overlay** (AP2): los splat de los overlays leen también
  `config/symbols.txt`. Lo que solo debe ver el SLUS (las entradas `*_entry` y `g_OverlayArea`) va en
  `config/symbols.slus_009.74.txt`; las tres `*_entry` llevan `absolute:True` y su valor lo fija `main_text2.c` con `.set`
  (BV2).
- **Punteros dentro de un grupo de cadenas** (BV1): spimdisasm solo escribe `sím + off` si conoce el tamaño del
  símbolo; un grupo `INCLUDE_RODATA` sin `size:` sale como `.word 0x80…` crudo. Los cinco grupos de cadenas de las
  unidades C llevan `size:`.
- **Tabla en `.short`** (BX2): splat escribe en medias palabras una tabla cuyos accesos son `lhu`, y parte los punteros
  en dos sin reubicación (`g_PickupKinds`): `type:s32` en su símbolo.
- Notas de `config/symbols*.txt`: solo atributos `clave:valor` de splat; una nota con `;`, con `palabra: ` o con `:`
  dentro de un paréntesis rompe splat (Z17, AB6, BT3). Tras cambiar símbolos, `configure.py` (y borrar el sello de
  splat si cambian límites).

### 2.4 El CI sin el juego (R4 de la feature 001, BE23)

- El CI no tiene el disco: compila cada unidad cambiada con `-DSKIP_ASM` (sin `INCLUDE_ASM` ni datos del juego) en
  las dos revisiones y compara los objetos, o compara contra la huella (`config/fingerprints/*.json`) si la función es
  nueva (R4 de la feature 001; `tools/compare_units.py`). `objfile.py` normaliza las reubicaciones (`HI16`/`LO16`, `26`,
  `GPREL16`, `PC16`); si gas emite el `HI16` detrás de su `LO16` (el `lui` en el hueco de un salto), toma el `LO16`
  anterior del mismo símbolo (AQ2). Una tabla de saltos con dirección puede pasar a ser el `switch` del `.c` (BA7).
- El build local verificado (`ninja`: los cuatro `OK … sha1=`) es la barrera real; el CI no enlaza ni compara con el
  original (BT2).

### 2.5 Módulos y un solo fuente para los dos overlays (BE, BE20, BE22)

Anclas: BE24

- Las tres unidades grandes del principio (`level_text.c`, `level2p_text.c`, `game_8003BE58.c`) son hoy 53, 48 y 45
  módulos reales de splat (BE20), con los límites en los del original (cada `ASM_PAD(1)`, cada `.rodata` que empieza en
  múltiplo de 8). Cabeceras: `game.h` incluye `funcs.h` (prototipos por módulo), `globals.h` e `inlines.h`; lo de un
  solo módulo se declara en él.
- **LEVEL2P comparte el fuente de LEVEL** (BE22, BE24): 40 de sus módulos son `#include "../level/x.c"` con `LEVEL2P`
  definido; las diferencias van en `#ifdef LEVEL2P`. Siguen aparte `display`, `pickup`, `player`, `main_loop`, `prop` y
  `tsp`, y solo existen en LEVEL2P `powerup` y `radar` (en el original, `tsp.cpp` y `tsp2p.cpp`). Una cabecera para los dos (`level.h`, `funcs.h`, `globals.h`,
  `inlines.h`), con `#ifdef LEVEL2P` donde chocan (`PlayerCtl`, `EnemyCtl`, `PickupCtl`, `PickupKind`). splat solo lee
  el `.c` de LEVEL2P: el asm propio que usa el compartido va en el `#if 0` de su stub. `common.unit_text(src)` da el C
  de una unidad con el `#include` y los `#ifdef` resueltos.
- Una función cuyo único efecto de estar en la misma unidad era ver el prototipo solo apareció en `LevelRun_Check`,
  `Match_ShowResults` y `Text_Add` (BE20).

## 3. El SDK (PSY-Q)

### 3.1 Qué es SDK y de dónde salen sus nombres (AC1, AC2, AC3, AB2, BQ2, BR, BR2, CG2, BA8)

Anclas: BQ3, BR1; superado: AC2 por BA8

- El SDK es PSY-Q 4.6, pero **no una versión limpia** (AC1): `DS_init` mide lo de 4.6 y `_padSioRW2` lo de 4.7, y al
  `BIOS.OBJ` de libcard le faltan `_card_open`/`_card_close` (anterior a 4.2, BQ2). Los objetos están **recortados**:
  el enlazador quitó las funciones sin referencia (de `SYS.OBJ` faltan `SetGraphQueue`, `ClearImage2`, `StoreImage`,
  `DrawPrim`…), sus cadenas siguen en el `.rdata`, y por eso la firma del objeto entero no casa. El código del SDK vive
  en `sdk/sdk_*.c` y nunca se decompila.
- Las unidades `game_` del SLUS que son SDK salieron por **cruce difuso** con las firmas de todas las versiones
  (`tools/research/slus_sdk_names.py`, AC1), confirmado por tamaños y orden: libgpu `SYS.OBJ`, libspu `SPU.OBJ`, libds
  `DSSYS_1.OBJ` y `D1_001/002`, libpad `PDRESRES.OBJ`, libcd `BIOS.OBJ`, libapi `COUNTER.OBJ`, libsnd `SSSTART.OBJ`,
  libc2 `PUTCHAR.OBJ` y sueltas. En SHELL (AB2): `game_800768D0.c` es libmcrd, `game_800786F8.c` libpress
  (`DecDCT*`, `MDEC_*`), `game_80078CD0.c` los eventos de tarjeta y `_ExitCard` (antes `_mc_patch_bios`) es libcard
  `END.OBJ` (CG2). `sdk_match` no las reconoce enteras: siguen como unidades `game_` (regla: antes de decompilar algo
  del SLUS o de SHELL, mirar si es SDK).
- **Nombres de las estáticas** (BR2, CG2): las firmas 4.1 en adelante las dan como `text_*`; las de **PSY-Q 4.0**
  (`tools/cache/psyq_signatures/400/`) conservan los nombres (`DS_cw_root`, `DS_vsync_system`, `_card_read_data`…) y
  las de 3.6.1.1 otros (`get_cs`, `_otc`, `_addque2`, `_exeque`). Los datos públicos salen de las bibliotecas 4.7
  convertidas a ELF (pcsx-redux `psyq-converted`): el `.data` de `pdresres.o` es el nuestro byte a byte salvo la
  palabra de versión. Lo que no tiene nombre en ninguna fuente lleva uno descriptivo en `conf=baja` con «nombre
  supuesto» (sección 12).
- Una función que el SDK llama `abs` se llama **`libc_abs`** (AC3): con el nombre real gcc sustituye la llamada por su
  `abs` interna (igual `libc_labs`). Una entrada a mitad de rutina (`VectorNormal` dentro de `VectorNormalS`) va con
  `type:func` en los símbolos de los overlays, no en `symbols.txt`, para que splat no parta la rutina del SLUS.
- **`.rdata` del SDK** (AC2, BA8, superado por BA8): lo que parecía una función `func_800146C4` son `Ot_CheckLoop2P`
  (copia en asm de `Ot_CheckLoop` que nadie llama, `0xA8` bytes) seguida del `.rdata` de las bibliotecas desde
  `0x8001476C` (`g_Ctors`): el segmento `main_lib` de `config/slus_009.74.yaml`, con cadenas con nombre. Las dos
  «funciones en asm» que contaba `status.py` (`Tri_SubdivideJumps`/`2P`) eran tablas de saltos en `.text` (BR1).
- Lo que no cambia (BQ3): `DsControl` y `DsControlB` tienen el cuerpo idéntico; solo los distingue el orden del enlace,
  que no es el de la biblioteca: siguen en conf=baja.

### 3.2 Estructuras de las bibliotecas (BA4, N5)

Anclas: BA5

- Los datos de las bibliotecas son estructuras, no símbolos sueltos (BA4): `DsState g_Ds` (libds, 0x54 bytes, sin
  `volatile`), `CardState`/`CardEvt` (libmcrd, con `volatile` en los campos que tocan los callbacks), `GpuEnv gpu_env` y
  `GpuQueEnt gpu_que[]` (libgpu), `CdAlarm`, `CdIntr`, `CdComParams` (libcd). Con ellas las direcciones relacionadas salen
  solas y sobran los `la` en asm y los alias. `GpuTable` tiene un campo por función estática de `sys.c` (la tabla
  `gpu_driver`).
- Registros de hardware tipados en `src/main/slus.h` (N5): `IrqRegs` (`0x1F801070`), `RCntRegs` (`0x1F801100`),
  `SpuVoiceRegs`/`SpuRegs` (`0x1F801C00`), `SioRegs`/`SioCtx`, `CdVol`.
- Otras formas de la biblioteca (BA5): `P_TAG` como campos de bits (`len:8, addr:24`) en `ClearOTag`; funciones en
  línea (`CD_flush`, `DS_cw_idle`); `switch (*(volatile u8 *) &com)` para releer.

### 3.3 El asm escrito a mano del SLUS (S6, S16, AC4, CC1, BE19, CE4, BV3)

Anclas: S18, S21, S23, AC4; superado: S18 (`HeapAlloc`/`free` como asm a mano) por BE19

- Escrito a mano en el original (S6, S16): el dibujo de compartimentos y de mallas con esqueleto (`game_80010000`),
  el crt0 (`__start`, `__main`), `VectorNormalS` de libgte y `_ExitCard`. Se conserva **transliterado a C**: variables
  globales de registro (`register … asm("$N")`), una sentencia por instrucción, la barrera de gas `.set
  noreorder`/`.set reorder`, `if (r_zero == 0) goto L` para `b L`, el GTE con `GTE_INSNS` y las tablas de saltos como
  `const u32` en `.text` (S16). El epílogo que gcc emite se descarta a una sección aparte (S21); el `goto *` usa la
  tabla del original (S23). Un `mfc0`/`mtc0` en medio de código con huecos rellenos desde el destino es C con `asm`,
  no asm (BE19: `HeapAlloc` y `free` son C con `INTS_OFF`/`INTS_ON`).
- **El dibujo está escrito una vez** (BE19) en `src/main/comp_draw.h` y `skin_asm.h`, incluidos dos veces (LEVEL y
  LEVEL2P: sufijo `2P`, macro `OVL` para los datos de cada overlay). Funciones (AC4, CC1): `Tri_Subdivide`
  (recursiva, parte un triángulo por los puntos medios que diga una máscara de 3 bits), `Tri_SubdivideMulti` (dibuja
  primero el triángulo del centro), `Tri_Emit` (entrada de la OT = (3·max + min) / 64), `Compartment_DrawPolys`,
  `CompTri_Project` (lee LZCR en vez del FLAG: fallo del original), `CompTri_Shade` (**la luz dinámica**, no la
  distancia: con `g_DynLightOn` quema los colores del compartimento), `Comp_BoxOverlap` (el nodo contra la caja de la
  luz), `Skin_TransformBones`, `Quat_ToMatrix` (escribe la matriz en memoria, no en el GTE: CB4), `Ot_Splice`,
  `Compartment_CullTreeAsm` (el `Compartment_CullTree` de LEVEL2P en asm: corre siempre, porque `g_TspCullAsm` vale 1
  y nadie lo escribe) y `Ot_CheckLoop` (nadie la llama). Una frase por función con lo que haría falta en C, en
  `docs/motor/plataforma.md` (CE4).
- Los datos de los overlays que lee este asm siguen como `D_` con una tabla en la cabecera de `game_80010000.c` (AP2):
  la misma dirección es otra variable en LEVEL y en LEVEL2P. Las etiquetas de la tabla de saltos de `Tri_Subdivide`
  son `.LTri_Subdivide_caseN` (BV3).

### 3.4 Lo que gcc 2.7.2 no hace como el original en el SLUS (S22, S24, S25, S26, S28, S29)

Anclas: S27, S41

- **El robo del destino de `reorg`** (S22, S24, S25): el original mete en el hueco de un salto una instrucción del
  destino que escribe el registro que lee el salto (árbol de un `switch`, `beqz v0` con el `li v0,1` del `return 1`);
  el `reorg` de 2.7.2 no. Donde hace falta, la rama va en asm con el hueco lleno a mano (S27), detrás de
  `#ifndef PORTABLE` con su C llano en el `#else` (CD1).
- **El `nop` de carga delante de la etiqueta** (S24): el ensamblador del original deja el `nop` de una carga antes de la
  etiqueta de un salto cruzado (S6); en `DS_vsync_system` hizo falta escribir el `nop` en C (`LOADNOP`) hasta que
  `NoSwap` y el C natural lo dejaron sin truco (hoy no lleva ninguno).
- **El `(use (reg))` de `combine` que agranda el marco** (S26, S28): combine funde el cálculo de una dirección con su
  único uso y deja un `(use (reg N))` de un pseudo sin definición tras una etiqueta; global le da una ranura de pila y
  el marco crece 8 bytes. Se ve con `cc1 -dc -dg` buscando `(use (reg`. En `_spu_FwriteByIO` sale de la guarda que
  `jump` duplica delante del `for`: el bucle como `i = 0; if (n > 0) { do … while (i < n); }` lo quita.
- **Una barrera tras una lectura muda** (S26): el planificador sube una carga por delante de un `(void) *g` volátil;
  `MATCH_BARRIER()` la deja en su sitio. **KSEG0** (S29): en `Frame_VSyncCallback` y `Frame_DrawView2` las direcciones
  en registros fijos con barrera dan el orden del original.

## 4. Matching: las formas del C y los trucos

Todas las funciones son idénticas; esta sección explica por qué el C tiene la forma que tiene y por qué quedan
macros `MATCH_*`. Regla: si un cambio deja una función no idéntica, se deshace.

### 4.1 La palanca es el C natural (AY, AY4, AY6, BC, BC2, BE14, BE16, BE18, BE30)

Anclas: AY1, AY2, AX3, BD5, BE1, BE2, BE4, BE5, BE8, BE11, BE12, BE29, AS1, AS3, AT4, AU3

- Casi todas las NON_MATCHING salieron al **deshacer el C de m2c y del permutador** y escribir lo que escribiría una
  persona (AY1, AX3), no al retorcerlo. Lo neutro en gcc 2.8.1 (no cambia un byte): el tipo de una variable que solo se
  usa como `((T *) v)->campo` (AS1); `((u8 *) v) + K` como `&v->campo` (AS3); `memset` de un local como inicializador
  `= {0}` (BE1); constantes locales `RECT r = {…}` que salen de `.rodata` (BE2); mover cada local al bloque más
  interno (~97 %, BE4); ternas X/Y/Z como `Vec3`/`SVECTOR` y `MATRIX` (BE5); `s32 >> 16` es un `lh` en +2 (BE8); las
  macros de PSY-Q `setRGB0`, `setXY4`, `getTPage`… (BE11); todas las búsquedas por handle son la misma inline
  `inl_ObjFromHandle` (BE12); `if (p != NULL) { do … while (p != NULL); }` como `for`/`while` (BE29); unas 440 formas de
  `goto` (AT4, AU3).
- **`volatile` en los campos, no en el puntero** (AY4): los de `MovieState` que escribe el callback.
- **`WHILE(cond)`** (`while (1) if (!(c)) break; else …`, BE16, BE30): el bucle con la condición solo arriba no se
  invierte en ningún sitio (0 de 203): `expand_end_loop` solo gira el bucle si el salto de salida es lo primero. Con
  paso común sale `for (init;; paso) { if (c) {…} else break; }`. Es una macro de `common.h` neutra en todos sus usos.
- **`ELEM(base, i)`** (BE18): el índice delante de la base (`(T *) (i * size + (s32) base)`) es la forma del original
  en muchos sitios. Con `-DPORTABLE`, `WHILE` y `ELEM` son `while (c)` y `&base[i]`. **`(i + arr)->x`** pone primero el
  índice y `arr[i].x` primero la base (AV5).
- **Notas de bucle** (BC2): un `do { … } while (0)` (en el original, una macro) no emite código pero pesa doble en el
  reparto lo de dentro, pone una barrera en `sched1` y corta la propagación de copias. Es `MATCH_BLOCK_BEGIN/END`.
- **Funciones en línea del original** (BC6): `inl_PushMatrix`/`inl_PopMatrix` (pila de matrices del GTE),
  `inl_QuatToMatrix`, `inl_CopyMatrix`, `inl_Lerp`, `inl_DistXZ`… Macro y función en línea no dan lo mismo: el
  argumento se evalúa antes del cuerpo. En gcc 2.8.1 el código en línea depende del cuerpo, no de dónde se define
  (AB7).
- `Next`/`Prev` de los menús llevan dentro la comprobación de menú vacío (BE14); `sizeof` en `memset`/`memcpy`/`malloc`
  donde es neutro, no en los de las reservas de enemigos (el hueco no es el objeto).
- **Cómo mirar** (AY6): `retype.py check --save` puede tapar una regresión en el que llama; tras cambiar, siempre un
  `ninja` entero.
- Lo que las vistas `FIELD`, los `goto` y los temporales de m2c sostenían: los temporales **sostienen el reparto de
  registros** (AB7: plegar `v = a->x; b->x = v;` cambia el código casi siempre); no hay limpieza en bloque, solo función
  a función con el gate.

### 4.2 Formas que no son neutras (F4, AJ3, BN2, BO2, AG2, AG3)

Anclas: F4, AI2, AJ3, AL3, AV4, BA3, BE6, BE15, BE21, BP4, P6, AE1

- **`MEM_IN_STRUCT_P`** (F4, P6): en gcc 2.x `p->campo` no es lo mismo que `*(T *) (p + off)`: el primero es miembro
  de una estructura y el segundo un escalar independiente, y el planificador los ordena distinto. Por eso un acceso por
  campo puede cambiar el código y hay accesos que se quedan como estaban, con nota (`retype_keep.txt`). El tipo
  devuelto de una función en línea tampoco es neutro (AB7).
- Medidas en funciones idénticas (AI2, AJ3, AL3): un alias tipado de un parámetro que se usa en otro sitio; una
  variable aparte en vez de reutilizar la del original; algunos bucles sin `goto`; un puntero a la mitad de un bloque
  (`s = c + 8`) es una **estructura anidada** (`AlarmTone` dentro de `AlarmCtl`, `CamMount`, `AiWalls`: el original
  tenía ese puntero, AE1, AE3, AF3).
- **Índice en una variable antes del corchete** (BN2, BO2): `slot = g_Missions[i].slot; g_GameOpts.mis[slot]…`; con el
  índice dentro del corchete gcc suma la base en otro orden. Lo que importa es que el desplazamiento entero se sume a
  la base de una vez y la constante quede en el acceso.
- **Campos de bits** (AV1, BE6): gcc 2.8 en C no pliega `x:1` a `lw; andi` (hace `srl; andi`); el tipo declarado del
  campo de bits dice el ancho de la carga. `EntityDef +0x30` son bits de verdad; `ENTITYDEF_RESPAWNS` deja el bit en su
  sitio (`& 8`).
- Macros que no pasan a función en línea (AV4): la pila de matrices del GTE, la matriz identidad, `RAND_OR0`, `WRAP_ANGLE`…
  `inl_Rand` sí con `n` constante (con `n` variable gcc evalúa el argumento antes de `rand()`).
- Asignar en cada rama en vez de un temporal (BE21: cross-jump junta los `sw`); formas que no salen (BE15:
  `&base[i]` en `Obj_UpdateTriggers`, `TexAnim_ApplyFrame`…); `cc1` 2.8.1 no comparte huecos de pila entre bloques
  hermanos (BP4: `Camera_UpdateLookAt`, `Player_UpdateAim` usan uniones de pila y `V2_DrawParticles` una estructura
  local).
- SHELL (AG2, AG3): las primitivas de los modelos (`FaceGT3` con dos pares `DR_TWIN`) y los recorridos que avanzan un
  `VabSlots *` de 4 en 4 bytes se quedan en la forma del original, con nota.

### 4.3 El reparto de registros, leído en los volcados de gcc (BJ5, BJ7, BJ8, BK1, BL1, BL2, BL3, BL4, BL5, BL6, BL7)

Anclas: BC3, BD3, BJ6, BJ9, BM2; superados: BJ8 en `Vec_AnglesTo` por BK1, BL4 por BL6

Las últimas funciones al 99 % salieron leyendo los volcados de gcc 2.8.1 en vez de barrer a ciegas. Lo que decide:

- **local-alloc** (BL1, BJ6) solo toma los pseudos que mueren una vez en un bloque; ordena por
  `QTY_CMP_PRI = floor_log2(refs)·refs/vida` y da el registro libre más bajo; ata copias cuyo origen muere en la insn.
  `REG_N_REFS` se cuenta en `flow`, **antes de `combine`** (y × profundidad de bucle); la vida va en insns tras `sched1`
  (los `__asm__` del GTE son barreras). `tools/research/localalloc/la.py` lo emula (0 diferencias con el volcado).
- **global-alloc** (BK1): `find_reg` ordena por prioridad (`floor_log2(refs)·refs/vida`); en la primera pasada solo
  registros ya usados; después la preferencia de copia (`set_preference` cuenta `dest = op(src, …)` por el primer
  operando). Volcado: `tools/research/rtl_dump.sh` (`cc1 -dl -dg`).
- **El planificador** (BL7, BC3, BD3): `sched` 2.8.1 programa hacia atrás; una variable de un solo valor sube su
  prioridad en `sched1` (`birthing_insn_p`) y se pega a su uso; con varios valores, no. Traza: `cc1 -dS -dR`.
- **Bloques falsos** (BJ8): `if (c) { v = 0; }` con `v` muerta ahí parte el bloque básico para flow, local-alloc y
  global-alloc y no deja código (`flow` borra la asignación y `jump2` el salto); las variables que lo cruzan pasan a
  global-alloc. Si la condición lee la variable, suma una referencia (BL3). Es `MATCH_FAKE`.
- **Asignación muerta dentro de un bucle** (BJ7): `loop` cuenta la instrucción para el umbral de `move_movables` y
  `flow` la quita después: deja dentro del bucle un invariante que gcc sacaría (`Shell_ShowStill`).
- **Orden de sentencias independientes** (BJ5): `Player_Init` sale con las asignaciones en otro orden (una de 120
  permutaciones).
- Casos resueltos: `Vec_AnglesTo` (BJ8, BK1: tres bloques falsos y `y` en cuatro pasos), `Obj_CalcHitPoints` (BL2:
  copia propia `inl_QuatToMatrixW` con `s16 qw`), `Ai_InSightsOf` (BL3, BL4, BL6: bloques falsos que leen `cam`,
  `CAM_REF`/`CAM_REF_L`, copia `inl_QuatToMatrixS`), `RenderObj_DrawPartTris` (BL7, antes `…DrawTrisLit`: una
  barrera vacía tras las lecturas). Reglas (BL5, BJ9): volcar, emular y buscar qué referencias o vidas pide el original
  antes de barrer; repetir los barridos sobre el mejor intermedio (una palanca sola no ve la que necesita otra puesta).
- Lo que se quedó con truco y comentario, con su diff sin él (BM2, BP3, sección 4.4): pins, el contador de instancias de
  las creadoras de props, `Obj_ProbeMove`, `Projectile_Create`.

### 4.4 Las macros `MATCH_*` (CA, CA1, CA2, CD, CD1, BP3, S31, L117)

Anclas: BO1, BO2, BP3, BQ3, BC6

- Cada truco de matching va detrás de una macro de `include/common.h` con su comentario, o en `#ifndef PORTABLE`
  (CA1, CD1); con `-DPORTABLE` son C llano y `ninja portable` compila sin ellos (sección 9):
  - `MATCH_REG(t, v, "$N")`: un pin de registro;
  - `MATCH_BARRIER()`: `__asm__ volatile("")`, barrera del planificador;
  - `MATCH_OPAQUE(v)`/`2`/`3`/`_DEP`: `"=r"`/`"0"`, que cse no pliegue un valor; `MATCH_OPAQUE_V(v)` la versión volátil;
  - `MATCH_COPY(dst, src)` y `MATCH_LA(v, sym)`/`MATCH_LA_V` (CD1): una copia de registro o un `la` que gcc no hace;
  - `MATCH_FAKE(c, v)`: el bloque falso (sección 4.3), solo con la variable muerta en ese punto;
  - `MATCH_NOP()` y `MATCH_BLOCK_BEGIN/END`: el `do { } while (0)` vacío o de una vuelta, sin `break` ni `continue`
    dentro.
- No son trucos (CA1): los registros globales del asm transliterado y sus barreras de gas, los `__asm__` del GTE, el
  idioma `#define … do { … } while (0)`, el `volatile` de lo que cambia una interrupción, `INCLUDE_ASM`/`ASM_PAD`/
  `RODATA_PAD`, y las formas de C llano que dejan el reparto (orden de sentencias, copias, llaves de más, `Text_Add` en
  K&R).
- **Regla 6, una vez por truco** (CA2, CD1): lo ya probado no se repite; lo nuevo se prueba una vez. Así salieron con C
  normal: los alias de `g_WaitingVSync`/`g_DispSwapped` y `g_ScriptFuncs` (CA2), los pins de `_padIntStep`, el `la`
  de `data_ready_callback`, los `__asm__("nop")` de `_spu_init`… (CD1: 7 de los 12 `la %0` en asm sobraban); la barrera
  de gas de `Flash_Draw` era de gcc (`MATCH_BARRIER`). Antes (BO1): `return` al final de la rama en `CDCallback1/2`
  quita su barrera de gas; `d = abs(d)` en `Obj_QuadrantOf` (el `abssi2` de gcc lleva su `noreorder`). `libc_labs(x)`
  en `PlayerPitchCenter` quita un pin (BP3: el `li a1,2` era el hueco del salto anterior, no un argumento).
- Se quedan, con la razón en su comentario (BP3, BQ3, BM2): el contador de instancias de `AnimSpinProp_Create`,
  `SolidProp_Create`, `AnimProp_Create`, `FixedGun_Create` (2 904 formas probadas; por local-alloc, el valor va detrás de
  la dirección `%hi` y el original pide lo contrario); `Obj_ProbeMove` (el original da `flags` a `s3`, lo que global-alloc
  solo hace si cruza una llamada); los pins `lifeCopy` de los dos `Projectile_Create` (12 y 18 líneas sin ellos); las
  copias del cuaternión; la lectura de `snd` sin valor de `HealthPickup_OnTouch`.
- Formas propias del original que no son macro (S31, L117): `addu` con los operandos en el orden de la fuente si la
  suma va a una local nueva (`expand_binop` pone primero el destino si es operando); `x += k; r = x;` en vez de
  `r = x + k; x = r;`; `inf = G; inf &= 0x40; … inf = inf != 0;` para un booleano en dos pasos; el `nop` en el hueco del
  `j` tras la copia de un `Vec3` en `Player_OnDamage` (al montar en el arma fija), que hoy pone `NoSwap` (sección 2.2).

### 4.5 Trampas del C con `asm` (W2, E15)

- **`CALLED`** (W2): un `jal` escrito en `__asm__` dentro de C que gcc optimiza necesita marcar como pisados los
  temporales (`$1`–`$15`, `$24`, `$25`); con solo `"memory"` gcc guarda valores en `$t`/`$v1` a través de la llamada.
  Así colgaba `Screen_ShowImage` al pasar de nivel en el disco todo C. Hoy no queda ningún `jal` en `__asm__` de C
  optimizado (la regla sigue para el que se escriba).
- **`register … asm("$30")` es sospechoso** (E15): gcc 2.8 no reserva `$fp` y mete ahí otra variable o una constante.
  En `Script_Run` dejaba la constante 14 en `$fp` y el par de tipos de toda operación binaria se leía de la dirección
  14. Mirar `li s8,` / `move s8,` en el C compilado.
- Una macro sin definir (`ABS(x)` en LEVEL) compila como llamada implícita (`jal ABS`) y el objeto sigue «puntuando»
  en la comparación por función (L127): los avisos de declaración implícita no se ignoran. Una función del juego no
  puede llamarse como una interna de gcc (AC3).

## 5. Tipos, nombres y confianza

### 5.1 Tipar leyendo: `retype.py` y sus reglas (F1–F6, J1–J5, K1, K2, K6, N2, P1–P6, Q1–Q7, R1–R7)

Anclas: F1, F2, F3, F5, F6, J1, J2, J3, J4, J5, K1, K2, K6, N1, N2, P1, P2, P3, P4, P5, Q1, Q2, Q3, Q4, Q5, Q6, Q7, R1, R2, R3, R4, R5, R6, R7, R8, Z6, Z18, AF6, AO2, AB3, AB7

Ya no queda ningún `FIELD` (BN2, BP1). Las herramientas y reglas que llevaron ahí siguen siendo las de tipar algo nuevo:

- **Una base solo se tipa si es demostrable** (F1): por su origen (lo que devuelve la creadora, un parámetro que todas
  las llamadas pasan con ese tipo, un global anclado) o por su clase observada en ejecución; la declaración no basta (un
  `Player *` resultó ser `DrawCtx + 0x2218`). LEVEL2P tiene 4 bytes más en el hueco +0x3A0…+0x3BC (F2). Modos de sustitución, con
  las medias palabras altas, y su verificación (F3, F5, F6); hoy las medias palabras son campos o `>> 16` (BE8).
- **Propagación por tipo de campo** (J1): un campo tipado propaga su tipo a lo que se lee de él (`Obj.entity` como
  `Entity *` resolvió los accesos anidados). **Ranuras de callbacks** (J2): `Obj +0x36C…+0x384` son seis callbacks que
  reciben el objeto (`onUpdate`, `onDraw`, `onDamage` +0x374, `onTouch` +0x37C…). **El `ctl` es polimórfico** (J3):
  el segundo argumento de `Obj_Create` es el tamaño del bloque de control y **la clase la da la creadora**; por eso
  `Obj.ctl` es `void *` y cada clase tiene nombre (`PlayerCtl`, `CameraCtl`, `EnemyCtl`, `SmokeEmitter`…). J4: si
  ninguna función cambia de código, no hace falta la batería dinámica. J5: lo que queda por clase.
- **SHELL** (K1, K2, K6, N1, N2, R1–R8): las estructuras salen de sus creadoras (`Menu` 0x84, `MenuItem` 0xBC…, K6); las
  21 + 21 copias de `Next`/`Prev` son un método del original (N2); `Menu_RunFrame` llama a los seis manejadores con la
  pantalla (N2); el archivo de menús son registros por etiqueta (hoy `MenuRecMenu`…`MenuRecTable`,
  `REC_*`; R1, R2); los bloques globales se anclan
  a su símbolo (`retype: at`) y conservan `volatile` (`CardState`, R3); inducción sobre las listas globales (R4); un
  puntero leído como `s32` (R5); llamadas dentro de macros (R6); local en un bloque interior (R7).
- **Clase por ejecución** (P3, Q1–Q3): `tools/redux/classes.lua` vigila qué clase de bloque recibe cada función en
  estados reales; criterio: una sola clase en todos los estados y **al menos 3 estados** (Q1) o «SIN RESPALDO»;
  la evidencia de ejecución no prueba, detecta (regla 5). Resultado en `config/retype_exec.txt`. Las reservas de tamaño
  único se tipan solas (`retype: alloc`, P5); las llamadas a través de alias cuentan (P4); `P1`, `P2`: el `RenderObj`
  (0xB0) va tras el `ctl` en el mismo `calloc`, y el `AiBlock` (`calloc(0x124)`, `AiBlock_Alloc`) solo lo pide la IA de
  LEVEL.
- **Bloques fijos** (Q4–Q7): `DrawCtx` (`g_DrawCtx`, 0x2220 bytes fijos en los datos de LEVEL; en LEVEL2P en otra
  dirección) y el
  scratchpad (`Scratch190` en `0x1F800190`, con otra lectura `MeshScratch`; `Scratch374`); `retype: at` ancla una
  estructura a una dirección. Q6: el valor devuelto no aporta clase. Q7: lo que no se pudo demostrar quedó medido, y
  luego se resolvió leyendo (regla 4).
- **El flujo** (Z6, Z18, AB3): `retype.py mark STRUCT EXE FUNC:VAR` → commit → `gen --cast` (crea los campos que
  falten) → `bisect --cast` (deshace lo que cambie código) → `unmark`. La estructura tiene que llevar
  `/* retype: cast */`. `retype.py` no lee estructuras anónimas dentro de otra (tipo con nombre siempre, AB7). Una base
  por expresión se escribe a mano (AO2).
- **Trampas** (AF6, Z18, AB4): un `rename.py` de un dato hace que `retype.py check` dé cientos de «por debajo» (la línea
  base tiene el nombre viejo): los renombres de datos, al final. Tras renombrar, `ninja report` antes de `bisect` o
  `check`. `bisect` parte de HEAD: un `unmark` sin commit se pierde. Un alias interior de un bloque tipado
  (`g_GfxBufIdx`) da los mismos bytes enlazados con otra reubicación: se nombra, no se sustituye (AB7).

### 5.2 Nombres: cómo se ponen y con qué confianza (Z4, Z7, AR1, BS1, BT3, CG2)

Anclas: Z4, Z7, AR1, AR3, AC5, AC6, AB7, BE13, BE19, BE26, BJ2

- Desde 2026-11-26 el objetivo es el código legible y verdadero (Z4): nombres por subsistema con `tools/rename.py`
  (símbolo en `config/symbols.EXE.txt` con `origen=` y `conf=`, mismo nombre en las gemelas, en `src/` y en
  `config/retype_*.txt`) y campos con `rename.py field` (gcc dice dónde está cada uso). `Player` pasó a `Obj` (Z7): el
  objeto genérico; research anterior dice `Player`.
- **Confianza** (`CONTRIBUTING.md`): `alta` con una fuente externa exacta (firma byte a byte, cadena de depuración, nombre del
  SDK); `media` con una fuente por orden o semejanza o una lectura sin ambigüedad; `baja` una suposición. Los 587
  nombres en baja de entonces se releyeron uno a uno (AR1, AR3): 520 subieron y 133 cambiaron, y de esa lectura salieron
  los cambios grandes (el perro, la sangre, el V2: sección 6). Hoy solo quedan en baja estáticas de PSY-Q sin nombre en
  ninguna fuente (CG2, sección 12).
- Sin nombre: nada. Las 2 269 funciones del juego tienen nombre y comentario; las vacías o de una línea llevan el sitio
  desde el que se llaman y `_Stub` (AC5). Los datos del SLUS con nombre (AC6) y las cadenas `s_*`/constantes `k_*` por
  su papel, no por lo que dicen (AB7): la cadena sigue en `INCLUDE_RODATA`.
- **Constantes con nombre** (BE13, BE19, BE26): bits y tipos (`OBJ_*`, `ST_*`, `PL_*`, `CAM_*`, `PROJ_*`, `ATT_*`,
  `RENDER_*`…), variables de los programas de animación (`VAR_*`…), `GTE_FLAG_*`, `CHEAT_*` y los de SHELL (`REC_*`,
  `CARD_*`, `SAVE_*`…).
- Trampas de `rename.py` (Z16, Z18, AB5): acepta una dirección de LEVEL2P sin función (el ROM deja de ser idéntico:
  mirar los `OK … sha1=`); cambia `func_X` también en comentarios; rechaza un nombre que ya está en `src/` aunque sea en
  un comentario; no entra en `src/main/sdk/`. Una gemela de LEVEL2P se busca por orden y tamaño, no por nombre (Z10), y
  `PlayerCtl` cambia de LEVEL a LEVEL2P desde +0xA4: un nombre no se copia por offset.
- **Por qué las auditorías antiguas salían limpias** (BS1): eran detectores de tipos, y los errores graves que aparecían
  (giro y posición cruzados, `OBJ_ANIM_MOTION` invertido, `Explosion_PlaySound`/`Projectile_Sparks` cruzados, `Dog_*`,
  `COLL_FLOOR`) eran de nombres, campos, constantes y comentarios, y salieron por casualidad. De ahí la auditoría por
  lectura y la muestra en frío (sección 11). Recuentos de `status.py` contrastados con uno independiente (BT3).

## 6. El motor: lo que el diario añade a `docs/motor/`

Cada subsección enlaza su documento de `docs/motor/`, que es la descripción vigente; aquí van los hallazgos del diario que
la sostienen, las correcciones (lo que se creyó antes y no era) y los datos del disco que se midieron. Las rarezas y
fallos del original están juntos en la sección 7.

### 6.1 Arranque, overlays y bucle del nivel (E10, AP1, Z17, AN2)

Anclas: AC6, AP1, AN2, BV4, AH3

- Documento: [`arranque.md`](motor/arranque.md), [`memoria.md`](motor/memoria.md).
- crt0 (AP1): `_ramsize` y `_stacksize` son los del crt0 de PSY-Q (la pila empieza 8 bytes por debajo de `_ramsize`;
  el heap va de `g_BssEnd` a la pila), `g_CrtSavedRa` es el primer dato del `.bss` (guarda `$ra` mientras se llama a
  `InitHeap`) y `g_CtorsDone` marca que `__main` ya llamó a los constructores.
- Lo que comparten la shell y los niveles (AC6): `g_GameOpts` (`0x800385CC`, la `GameOpts`, con los mismos nombres de
  campo en los cuatro), `g_LevelResult` (lo que `UpdateLevelStats` deja al salir del nivel), `g_Missions`,
  `g_LevelExitReason` (lo fija `Level_Exit` con 0–3; el 4, `REASON_TITLE`, lo pone la shell: no se viene de
  ningún nivel), `g_LaunchMission`/
  `g_LaunchLevel`/`g_LaunchMode` (`Game_SetLaunch`), las opciones de multijugador `g_Mult*` y las estadísticas del nivel
  en `0x80039CA8…0x80039D10` (disparos, aciertos, impactos por zona y por pieza del enemigo, que la evaluación suma).
- `LevelParams` (`g_LevelParams`, AN2): lo que `Level_ReadOptions` copia de `GameOpts` y vuelca con `printf` («MODE»,
  «MISSION», «LEVEL», «MUSIC», «SOUND», «STEREO», «DIFF», «LIFE», «GAME», «PERFECT»); `goreLevel` vale siempre 0. Las
  opciones FAST AIM y ZOOM AIM son `p1FastAim`/`p1ZoomAim`/`p2FastAim`/`p2ZoomAim` (AN2 creyó que la shell solo las ponía a
  0; `PL_SLOW_AIM`).
- Fin de nivel (E10): `g_LevelFlags` (`LVL_*`) decide salir, ganar, vida nueva o volver a la shell; una entidad de tipo
  `ETYPE_LEVEL_END` (hash `0xD1BA7D1E`) da la salida al entrar el jugador, la muerte recarga, `QUIT` sale; `g_bPrimaryObjectivesComplete` (nombre de la cadena
  de `UpdateLevelStats`) decide entre victoria y «MISSION FAILED». `Level_Run` (Z17) alterna carga, vida nueva,
  `MainLoop` y `Pause_Update`.

### 6.2 Escena, entidades y carga (Z1, Z3, Z8, Z14, AD1, AV1, BW1)

Anclas: Z1, Z2, Z3, Z8, Z12, Z14, AD1, AK1, AK2, AV1, AM2, AN3, AW1, BW1, CG1

- Documento: [`escena.md`](motor/escena.md).
- **`SceneDef`** (Z1, Z3, Z14) es la cabecera del `.bsd`, anclada al valor del puntero global que la carga escribe una
  sola vez; los `ObjDef` (0x100 bytes) empiezan en +0x5A8 con su cuenta en +0x5A4. En Underground mide 0x5B4 (X3). La
  segunda cargadora de LEVEL2P (`LoadExtraObjDefs`) lee otra `SceneDef` desde `buf + 0x800`.
- **Herencia de `ObjDef`** por `parentId` (Z8): la hija hereda tipo, archivo de animación y caja (`corners`, AK2).
  Los compartimentos son un `ObjDef` más su `RenderObj`.
- **Entidades** (AD1, AV1): `Obj.entity` apunta a una `Entity` (8 bytes: banderas y `def`) de la lista del objeto
  escena; `EntityDef` es la cabecera común hasta +0x58 (tipo por hash, clase en +0xC, `pos`/`rot`, banderas del guion,
  variables 0–5 y 13–18, siete offsets reubicados, las listas de mensajes del disparador `onEnterPlayer` +0x38…
  `onLeaveOther` +0x44, AK1) y cuatro clases detrás (`EntityDefProp`, `EntityDefEnemy`, `EntityDefPickup`,
  `EntityDef5`; `EntityDefZone` es la variante de zona). LEVEL y LEVEL2P las leen igual: vienen del `.bsd`. `+0x30` son
  campos de bits de verdad (`var14`, `var15`, `var16`, `respawns`) y `+0x58` `offscreen`.
- **Carga** (BW1): `CdLoadFileBestFit` (antes `CdLoadFileSized`): el primer sector es una tabla de tramos, reserva el
  mayor que cabe y deja el índice. `Trigger_OnLeave`/`OnEnter` llaman a `Entity_OnLeave`/`Entity_OnPlayerEnter` para las
  entidades de clase 0 (ganar el nivel, cambiar la zona del flujo, crear la escalera): parecían sin llamadas en una
  primera búsqueda (lección: un «nadie la llama» se contrasta con `config/retype_exec.txt` y con las tablas).
- **Árbol del TSP** (BW1, AM2, AN3, CG1): `VisNode_Find`, `VisTree_FindAt` y `Compartment_VisAtCamera` devolvían su
  valor sin `return` en el C y `Scene_VisAtCamera` lo usa (hoy lo devuelven con `return`, CE3). `TspHeader` se midió en los 220
  archivos `.TSP` del disco (`tools/research/tsp_header.py`): `numColors`/`colorsOff` cuadran en todos, `numNodes` y
  `maxFaces` también; `numEmpty`/`emptyOff` son 0 y `texAnimsOff` en los 220. Las texturas animadas (`TexAnim_*`) van
  por plaza de compartimento, no por zona.
- Puntos de la escena (`ScenePoint`, 0x34, Z14, CG1): en los 381 puntos de los 94 `.bsd`, `scriptVar` 0 y
  `scriptParam` 100 en 283.

### 6.3 Objetos, handles y mensajes (Z5, Z6, Z9, Z10, AE2, AF2, BU2)

Anclas: Z5, Z6, Z9, Z10, Z11, AE2, AF2, AF3, AJ1, AJ2, BE12, BE16, BO4, BU2, BU3, BE33

- Documentos: [`objetos.md`](motor/objetos.md), [`guiones.md`](motor/guiones.md).
- **Handles** (Z5): índice en `g_ObjectTable` (256 huecos) en la mitad baja y generación (`g_ObjectGen`) en la alta;
  `0xDEDEDEDE` marca memoria liberada; el borrado es diferido (`flags & 0x80000`, `Handle_DeleteMarked` no libera: lo
  hace el `onDelete` con `Mem_FreeLater`, BU3).
- **El primer objeto es la cámara** (Z9, corrige una lectura anterior que lo tomaba por el jugador): `g_pCameraObj`,
  y el jugador `g_pPlayerObj`; en LEVEL2P, dos de cada (los del jugador 1 llevan esos nombres).
- **`Obj`** (Z6, AE2, AF2): cabecera de 0x3CC bytes en LEVEL y 0x3D0 en LEVEL2P (4 bytes más en +0x3A0…+0x3BC: `boundsStamp`, F2), seguida
  del `ctl` y del `RenderObj` en el mismo `calloc`. `vars[40]` en +0x4C (lo que `Obj_SetVar` escribe), `chan[2]` en
  +0x104 (sección 6.4), `knock` (+0x24C, nadie lo lee: el empujón que cuenta es `PlayerCtl.knock`), `trace` (+0x318,
  punto y normal del último `World_TraceLine`), `onUnused` (+0x380, solo se pone a 0). Bits de `Obj.flags` (BO4):
  0x10000 `OBJ_FIXED_GUN`; 0x4000 `OBJ_TARGET` (solo lo ponen los programas de animación); 0x4000000 sin nombre: lo
  ponen recogibles, granadas, cohetes y `DelayedSound`, y nadie lo lee (ni en Underground).
- **Bloques de control con nombre de clase** (AJ1): `ProjectileCtl`, `ScreenFadeCtl`, `ScreenFlashCtl`, `AlarmCtl`,
  `BurstCtl`, `ExplosionCtl`, `SparksCtl`, `SceneCtl`, `PickupCtl`, `EnemyCtl` (0xBF0), `SmokeEmitter` (0xB64)…; las
  constantes `RENDER_*` del segundo argumento de `InitRenderObject` salen de `Obj_Create` (BE16).
- **Mensajes y guiones** (Z4, Z5, BU2, BE33): `Script_Run` es una máquina de pila (`ScriptVal`: tipos 0xA entero,
  0xB sin signo, 0xE `float` de verdad, 0x10 objeto) que ejecuta el manejador de un `MsgEvent` (cola circular de 128,
  `g_EventQueue`); las 22 funciones `Func_*` de `g_ScriptFuncs` (en LEVEL2P la 11 vale -1). `HandlerReg.script` y
  `MsgEvent.script` son el índice del guion (`Script_FindIndex`), no un contexto (BU2). `MSG_ALARM` lo emiten los
  objetos del punto, no lo reciben; `Entity_HasTag` compara el byte bajo (el grupo va en los 16 altos; `Entity_ShareTag`,
  la palabra). Ámbitos de operandos `SCOPE_*` y cabecera `Script`/`HandlerRec` (BE33).

### 6.4 Animación (Z15, AF1, AM4, AR2, BJ3)

Anclas: Z15, AF1, AM4, AR2, BJ3, CL3

- Documento: [`animacion.md`](motor/animacion.md).
- Cada `Obj` tiene dos canales (`AnimChan`, 0x74). Una animación es un programa de órdenes de 4 bytes (`AnimDef`,
  16 bytes: clase, `chance`, número de órdenes, órdenes) que `Anim_Exec` ejecuta por `g_AnimCmds` (74 órdenes: función,
  número y longitud). Todas son `AnimOp *f(Obj *, AnimOp *, s32)` (BE17, AM4).
- Correcciones (AF1, AR2): `Obj +0x11C` era `chan[0].toFrame` (no «fotogramas de espera») y `+0x11E` `chan[0].animIdx`
  (no «subrutinas abiertas»); las órdenes 24–27 ponen **luces** (`Obj.ambient`, `Obj.lights[3]`, que
  `Obj_ApplyLights` pasa a una función vacía: un efecto que ya no existe), la 65 pone `RenderObj.alpha`, las 54 y 68
  colocan el objeto.
- Las órdenes 9, 11 y (LEVEL2P) 73 devuelven la misma orden y la 49 devuelve NULL (BJ3): ver sección 7.
- **`OBJ_BROKEN` en el jugador muerto** (CL3, `tools/research/audit/animbroken.py`): las 105 `ObjDef` de tipo 1 del
  disco (los modelos de arma, que son el modelo del jugador) llevan en el programa 2 (`PANIM_DRAW`) un disparador con
  `ST_DIED` que salta al programa 6, y este pone `OBJ_BROKEN`. Con la cámara con esqueleto no salta (`Player_Die` quita
  antes `ST_DIED`).

### 6.5 Cámara y dibujo (Z13, Q4, Q5, BO5, BW2, BU4)

Anclas: Q4, Q5, Z13, BO5, BU4, BW2, AQ2, AP1, AJ2, S6

- Documentos: [`camara.md`](motor/camara.md), [`dibujo.md`](motor/dibujo.md).
- `DrawCtx` (Z13, Q4): `drawEnv[fotograma][vista]` (la segunda vista solo en LEVEL2P), `dispEnv[2]`, las dos tablas de
  ordenación de 0x400, `cam` (`CamXform`), `viewW`/`viewH`. Etiquetas interiores que eran campos (AQ2): `D_8009A628` es
  `g_DrawCtx.projDist`, `D_8009C804` `cam.m`… Se escriben como campo; dentro del asm del SLUS siguen como etiqueta.
- `CamXform` (BO5) es `look`, `eye` y un entero, el orden de `GsRVIEW2` (`vp`, `vr`, `rz`): el entero es el giro sobre
  el eje de vista, siempre 0 (el alabeo real sale de `CameraCtl.side`). `View.ext` es la ventana entera (512 × 384;
  512 × 192 en LEVEL2P, BU4).
- Scratchpad (Q5, Z13): `0x1F800190` tiene dos lecturas (`Scratch190` para imágenes y partículas, `MeshScratch` para
  los triángulos de un `RenderObj`); `0x1F800374` es `Scratch374` (cielo y compartimentos). `SetSp` mueve la pila al
  scratchpad en cuatro funciones (CE1).
- Correcciones (BW2): `RenderObj_DrawTrisLit` → `RenderObj_DrawPartTris` (dibuja una pieza rígida colgada de un modelo
  con esqueleto, no «con luz»); `RenderObj_JointWorldPos` → `Attachment_VertWorldPos`; `RenderObj.zShift` solo se
  escribe. Sin niebla ni colores animados, `RenderObj_DrawPartTris` deja en el GT3 lo que hubiera en el búfer (así en el
  original). La luz dinámica (`g_DynLight`, `g_DynLightOn`, AP1) la enciende `Explosion_Create`, la apagan `Scene_Draw` y `V2_Update`, y
  la mira `CompTri_Shade` (sección 3.3).

### 6.6 Jugador (Z11, Z14, AE3, BH1, BU5, BF8, BF9, E12)

Anclas: Z11, Z14, AE3, AK1, AN3, AQ3, BF8, BF9, BG2, BH1, BU5, E12

- Documento: [`jugador.md`](motor/jugador.md).
- Armas (Z11, AQ3): `g_Weapons` (13 `WeaponDef` de 0x44); `WeaponDef.saved` era `ammoText` (apunta a «PISTOL
  ROUNDS»…). `WeaponDef.muzzleX/Y` son articulaciones (`rearJoint`/`tipJoint`), no posiciones (BU5); `flags & 2` es
  agachado, no muerto (Z11).
- `PlayerCtl` mide 0x310 en LEVEL y 0x994 en LEVEL2P; desde +0xA4 son distintos (AE3: cuerpo visible `body`,
  `bodyWeapon`, `bodyHead`, `cam` de tipo `CamMount`, `powerups[4]`, `flash`). `aimFrom` es el origen del rayo de la
  mira (AK1).
- `ctlMode` (BH1): `CMODE_AIM_SINGLE/AUTO/SNIPER/ROCKET/THROW` (apuntando, según el arma), `CMODE_SINGLE/AUTO/HEAVY` y
  `CMODE_3`/`CMODE_4`, que `Player_GetCtlMode` no da. `PARTS_*_BASE`: el -1 de `Obj_SetPartKinds` devuelve la clase, el
  radio o el daño iniciales.
- Correcciones de la lectura (BU5): el bloque de `CTL_CROUCH` no es «apuntar»; el truco de fuego rápido **alarga** la
  espera ×4 con poca memoria libre; `Player_Die` vuelve a poner la gravedad; montado, el jugador va **detrás** del arma;
  `Player_OnDamage` cuenta como 1 un `hit` 0; el inline que rebaja el giro es de la mira móvil (`PlayerScaleAim`).
  La constante `OBJ_ANIM_MOTION` se llamaba al revés, `OBJ_NO_ANIM_MOTION` (BG2: `Obj_ApplyAnimMotion` sale si
  **no** está).
- Cuerpo visible de LEVEL2P (BF8): los 43 valores de `PlayerCtl.bodyAnim` son `BANIM_*`, sacados de dónde se ponen;
  avance +z y lado +x en los ejes del jugador; `PlayerBody_PickHurtAnim` tenía los parámetros cruzados. `PANIM_*` (BF9):
  las animaciones del modelo en primera persona (sacar 2, recargar 9…).
- Mando (E12; feature 005 R2): el analógico es el ID 0x73 (`g_PadAnalog` vale 1 con los mandos de tipo 2 y 7, `CtlAxisRead`); `PadHistoryPush` está
  desenrollado a mano en el original (cuatro temporales: R2 de la feature 005). `PadSetVibration` lleva el `nop` en el
  hueco del `jr` por `NoSwap` (G8, sección 2.2).

### 6.7 IA y enemigos (Z12, AD3, AE1, AF4, AR1, BY3, CK3)

Anclas: Z12, AD3, AE1, AE4, AF3, AF4, AF5, AR1, BY3, CK3, V2

- Documentos: [`ia.md`](motor/ia.md), [`enemigos.md`](motor/enemigos.md).
- `AiBlock` (Z12, AD3, AF3): de la definición del enemigo salen `eyeJoint`, `detectRange` (un cuarto menos con el
  jugador agachado), `sightRange`, `fovHalf` (la definición da grados y `Enemy_Create` multiplica por 11) y
  `aimSpread`; `walls` (`AiWalls`) es estructura porque `Ai_AvoidWalls` la lee por un puntero propio.
- **`EnemyCtl`** (0xBF0, AE1) sale entero de los tamaños de sus partes: estado del arma, `parts` (tres accesorios:
  arma en la articulación 0x15, casco en la 0xD, granada en la 0x11), `puffs[5]`, `bits[15]`, `flash`
  (0x3E8 + 5·0x24 = 0x49C, + 15·0x74 = 0xB68, + 0x88 = 0xBF0). `Attachment` es el accesorio genérico, también el arma y
  la cabeza del cuerpo visible de LEVEL2P; `Flash` es el mismo fogonazo en jugador, enemigo y arma fija.
- **Lo que los nombres decían mal** (AR1): `EnemyAlt_*` (tipo 0x1405) es el **perro** (`Dog_*`: un solo `ObjDef` en todo
  el juego, en MSN1 LVL3, con cola de 5 huesos, mandíbula y cuatro patas); `HitBits_*` es la **sangre** (`Blood_*`:
  `goreLevel` 0 la cambiaría por polvo) y `HitPuffs_*` el polvo (`DustPuffs_*`); `FallingProp_*` (0x1774) es el cohete
  **V2** de MSN9 LVL4 (`V2_*`); `HitBox_*` son cajas sin modelo (`BoxProp_*`); `TimedProp_*` es `AnimSpinProp_*`;
  el antiguo `Enemy_Die` corre cada fotograma y mueve los accesorios (`Enemy_UpdateAttachments`); el antiguo
  `Enemy_StepBackFrom` es `Bullet_PullBack`. Tablas (AF4): `g_EnemyWeapons` y `g_AttachmentDefs` (`AttachmentDef`, 0x3C
  por accesorio; antes `g_EnemyPartDefs`).
- Lectura (BY3): en `Enemy_OnDamage` lo que pasa con `OBJ_ACTOR` es un proyectil de otro enemigo; `Pickup_FindKind`
  devuelve el modelo; `Trigger_InBox` prueba primero la caja sin girar (no es un descarte seguro).
- **El arma fija no mira** (CK3, `tools/research/audit/animqueries.py`): el tipo 0x1772 está en 8 `.BSD` y sus programas
  solo consultan 0x08 y 0x0D: ninguna consulta de vista ni de oído; la vista que pone `FixedGun_Create` no la lee nadie.
  Los soldados (0x1402) hacen 499 consultas.
- Underground desplaza `Obj` y `PlayerCtl`: un `contra` de la huella de offsets no es un error de atribución si la
  gemela es la misma función con los campos redistribuidos (AE4). `-Wshadow` (V2) no dio errores.

### 6.8 Proyectiles y colisión (Z16, BO3, BW5, BY1, BY2, AK1, AL1)

Anclas: Z16, Z17, BE18, BO3, BW5, BY1, BY2, AK1, AL1, AJ2; superada: la duda de BW5 por BY2

- Documentos: [`proyectiles.md`](motor/proyectiles.md), [`colision.md`](motor/colision.md).
- **Nombres cruzados** (BO3): `Projectile_PlayHitSound` suena tras cada `Explosion_Create` y sus muestras son de
  explosión (`Explosion_PlaySound`); `Projectile_Explode` es el chispazo de una bala sin `PROJ_EXPLODES`
  (`Projectile_Sparks`). Banco 0: `SND0_RICOCHET`, `SND0_EXPLOSION_A/B`, `SND0_CASING_A/B` (el sonido diferido tras un
  disparo), `SND0_HELMET`/`SND0_HEADSHOT`. el antiguo `Bullet_CreateB` es el perdigón (`Pellet_Create`; 350–749 es la velocidad,
  no el alcance, BW5).
- **El cañón va de `rear` a `tip`** (BW5): en `Projectile_AimAngles` solo los nombres de los parámetros estaban
  cruzados; `Vec_AnglesTo` sube el punto de destino (al centro del blanco).
- **Rodar** (BY2, resuelve la duda de BW5): al aterrizar, `Obj_Move` deja `pos.y = floorY` y `move.y = 0`, así que la
  condición de `Projectile_OnCollide` es `vel.y + accelY > 0`: «si toca el suelo bajando poco, rueda» era correcto.
  Los `onDamage` de proyectil y granada son `(obj, hit, other, part)` como el resto; `part` puede ser −1.
- **Colisión** (BY1): `World_TraceLine(end, start, …)` y `Coll_TraceZone` trazan del **segundo** punto al primero; los
  que llaman ponen el final primero, y la vista del enemigo traza **del blanco al ojo**. Un triángulo solo choca por
  delante: el sentido importa para un puerto. `Wall_SphereVsPlane` → `Wall_BoxTouchesPlane` (columna, no esfera). La
  pendiente máxima de `Coll_FloorAt` es de unos 30° (29,7° de cara a un eje, 39° en diagonal), no 60°.
  `Obj_SetBoxFromPoints`: la cara de arriba es `PLANE_FLOOR`. `Obj_TraceFromPrev(obj, other)` tenía los parámetros al
  revés. Fallos del original documentados en la sección 7.
- Tipos (AK1, AL1, AJ2): `ZoneTri` (10 bytes), `ZoneFile`, `Zone`, `BoxPlane` (normal 1.15, distancia y dos parejas de
  máscaras), `TspNode` (interno de 0x24, hoja de 0x1C), `DynLight`.

### 6.9 Efectos (AD2, AJ2, AN3, AR1, BY4)

Anclas: AD2, AF5, AN3, BO7, BP1, BY4, AJ3

- Documento: [`efectos.md`](motor/efectos.md).
- Partículas (AD2): `SprGroup`/`SprPart` (fuego y humo de la explosión), `DebrisPart` (antes `ImpactPart`),
  `SparkEmitter`, `SpriteDesc`.
  `SmokeEmitter` (0xB64) es el control del objeto de humo y también lo que apunta el control de un proyectil; sus
  copias `*Init` no las lee nadie (AN3). El V2 (`AF5`): dos `SparkEmitter` (`blast`, `smoke`) y una luz que parpadea.
- Lectura (BY4): en LEVEL el fundido no se ve (`ScreenFade_Update` cambia el color pero solo lo copia a las
  primitivas al acabar, y con `hold` 0 se borra en la misma pasada; LEVEL2P sí, en `ScreenFade_Draw`); la cuenta fuera
  de pantalla de la explosión no corre (`Explosion_Draw` no marca `Obj.seen`); `rand() >> 15` es siempre 0 (los
  retardos al azar del fuego); `Sparks_Create` no usa el segundo color; la rama `SMOKE_MATRIX` de `Smoke_Update` no la
  usa nadie. `Sparks_Create` y `Burst_Create` están en ANSI con copias `u8` de los colores; `Text_Add` sigue en K&R
  (BP1). LEVEL2P no tiene indicadores de impacto: el anillo del radar los sustituye (BO7).

### 6.10 Sonido, CD y música (Z16, Z17, AG3, AL1, AM2, AO1, BW4)

Anclas: AO1, AL1, AM2, AB5, AB7, AG3, BF4, BW4, Z17

- Documento: [`sonido.md`](motor/sonido.md).
- 24 voces (`g_Voices`, `Voice` de 0x34) y 8 bancos (`g_SoundBanks`); flujos de CD `g_CdStreams` (0: compartimentos, 1:
  música) y la música en dos medios búferes de 0x5000 en la SPU (`MusicStream`, `Music_OnIrq`, `Music_OnTransfer`;
  Z17, AL1, AO1).
- Correcciones (BW4): `DelayedSoundCtl.vol` es el tono (`pitch`: 0x14000 y 0xCCCC son 1,25 y 0,8);
  `Sound_StartVoice(bank, snd, …)`; el `flag` de `Sound_PlayOnVoice` es el alcance; `CdStream_Refill` lee siempre al
  flujo 1. el antiguo `SoundBank_ToneVolume` daba la frecuencia (`SoundBank_TonePitch`, gemela de `Vab_TonePitch` de SHELL),
  `Sound_FadeOutObj` y `Sound_KillVoice` (AR2).
- SHELL (AB5, AB7, AG3): `SfxBank` (las 45 copias locales de un `typedef` eran la misma estructura), `SndState` (los
  dos modos arrancan en 0x6E, que no es ningún caso de sus `switch`: en SHELL nadie los cambia), `VabSlots` (0x124).

### 6.11 Dos jugadores (Z17, AE3, BF8, BF9, E13)

Anclas: E13, BE20, BE22, BF9, BY5, CF4, BX2

- Documento: [`dos_jugadores.md`](motor/dos_jugadores.md).
- Recogibles = **potenciadores** (Z17, E13): `g_PickupKinds` (`PickupKind` de 0x34: hashes, clase, parámetro, `init`,
  `onTouch`, nombre, sonido del locutor); `Powerup_Grant` los apunta en cuatro ranuras de `PlayerCtl`; al morir, un jugador
  suelta uno (`Player_DropPowerup`). `g_pDropOwner` (BF9) alterna entre los dos en cada muerte; `PickupCtl.hPlayer` es
  ese dueño: los potenciadores buenos le afectan a él y los malos al otro. Los mandos cambiados son
  `CtlLoadSchemeAltered`.
- Gemelas (CF4): notas de LEVEL que eran falsas en LEVEL2P (`DrawCtx_SetViewSize`, `g_DynLight` sin V2, `g_ScriptFuncs`
  con la 11 a -1, `DrawCtx.bufIdx` que es la vista, `g_NumEnemies` sin enemigos, el cielo que se monta y no se dibuja).
  `Radar_InitFrame`: las dos líneas rojas son una cruz, no un cono (BY5).
- La tabla `g_PickupKinds` va con `type:s32` (BX2, sección 8).

### 6.12 HUD (AJ3, BI1, BP1, CF4)

Anclas: BI1, AJ2

- Documento: [`hud.md`](motor/hud.md).
- `Panel` (0x1EC, `POLY_F4 quad[10][2]`, AJ2): el recuadro de la pausa y del HUD. `MSG_*` (mensajes de guion que manda
  el código con número fijo), `TEXT_ID_*` (grupos de `Text_Add`) y `SND0_*` (muestras del banco 0 por número, BI1).

### 6.13 Shell: menús, pantallas y contraseñas (AB1, AB3, AB6, BN1, BE14, E9, E11, CB1)

Anclas: AB1, AB3, AB5, AB6, AB7, AG1, AH1, AI3, BN1, BB6, CB1, E9, E11, BE14

- Documentos: [`shell.md`](motor/shell.md), [`menus.md`](motor/menus.md).
- Cada pantalla es un guion `.sst` del `.rsc` global (AB1): `Menu_Parse` monta el árbol por registros (`MenuRec*`, `REC_*`);
  28 pantallas con la misma forma (`XMenu_Create` + seis manejadores); `onUpdate` existe y ninguna pantalla lo instala.
  Las cajas (`MenuBox`) se cargan y recorren pero nadie las dibuja ni las lee, y ningún `.sst` de los 29 guiones de
  `GLOBAL.RSC` trae registros de caja (CG1). `tools/research/motor/sst.py` lee los registros de un `.rsc` (CI1).
- Progreso (AB5, AB6): `GameOpts.mis[10]` (`MisRec`, 0x98; `level.h` declara 9) con cuatro `LevelRec` (0x24: munición de
  las 13 armas al empezar, `rating` +0x1A, `health` +0x1C, `open`); `played` (el último nivel superado
  jugando) es lo que cuentan las medallas, no `done` (AB7). Las dos contraseñas de progreso estaban nombradas al revés:
  `Code_CompleteMission` y `Code_OpenMission`.
- **Medallas** (BN1): el guion de la pantalla de medallas lista sus 11 elementos; 0x100 es la de DreamWorks Interactive,
  0x200 la estrella de bronce (`MEDAL_BRONZE`, antes `MEDAL_WAR`: campaña acabada), 0x400 la de plata y 0x800 la Medal of Honor; bronce, plata
  y MoH son grados de una sola y se ve la mayor.
- **Contraseñas** (E9, CB1): OPTIONS → PASSWORD, máquina Enigma (teclado QWERTZ); `g_Codes` tiene sus rangos (0–7
  trucos, 8–0xF misión completa, 0x10–0x13 extras, 0x14–0x1B abrir misión, 0x1C–0x37 desbloqueos, 0x38–0x39 escenarios,
  0x3A–0x3B todo, 0x3C `CAPTAINDYE`, válida solo sin ningún nivel evaluado). **Trucos** (E11): los 8 de SECRET CODES
  van en `GameOpts.cheatsOn`; los experimentales solo en niveles superados. El modo alambre enciende
  `g_TspDebugDraw`, la única vía a `Compartment_DrawWire`.
- Correcciones de CB1: «nadie la llama» era falso en `ActorTrack_NextKey`, `Card_Format`, `Model_StepLightBlend` y
  `Model_DrawBounds` (llamadas por puntero en tablas); `ActorTrack.altLight`, `Model.sharedData`, `MenuMovie.doubleSpeed`,
  `otBias`; la pregunta de la sala de guerra es la de empezar partida nueva con progreso (`g_WarAskNew`); la shell va a
  30 fps (`VSync(2)` en `Gfx_EndFrame`: los 960 fotogramas del título son 32 s).
- Globales con su tipo (AH1, AI3): `g_Fade`, `g_Gfx`, `g_Still`, `g_Snd`, `g_Movie`, `g_CardDir`, `g_CardState`; el
  original direcciona `g_MovieCdVol` y `g_MovieVlcLent` por su símbolo: no son campos de `FadeState` (0x80 bytes).
- Datos de las pantallas de evaluación y título (AG1): por aritmética, reescritos a mano; `EvalData.toTitle` es la
  bandera de la orden 7, que ningún `OnInput` devuelve.

### 6.14 Modelos de la shell (AB4, AB7, AG2)

Anclas: AB4, AB7, AG2; superados por AB7: los «fotogramas y piezas» de AB4 y el giro y la posición de AB3/AB4

- Documento: [`shell.md`](motor/shell.md).
- **Animación por vértices** (AB7, corrige AB4): en `Model_Load` cada nodo de 0x14 bytes es un **fotograma** (un juego
  completo de vértices) y el de 0x20 que los agrupa una **animación**: `ModelAnim` y `ModelFrame`. `Model_Draw` dibuja
  el fotograma actual y pasa al siguiente.
- **Giro y posición estaban cruzados** (AB7, corrige AB3/AB4): `Pose_SetMatrix` hace `RotMatrix(x + 0x40)` y
  `ApplyMatrixLV(m, x + 0x30)`: los tres `s16` de +0x40 son los **ángulos** y los tres `s32` de +0x30 la **posición**,
  en `ModelXform`, `MenuModel` y `MenuRecModel`, y en la vista (`g_ViewState`); en la pose (`PoseFx`, 0x10C: 67 valores
  16.16 de los que `Model_ApplyPose` lee la mitad alta) la posición va en +0xE0 y el giro en +0xF0.
- `LightBlend` (`Model +0x2E8`) la mueve `Model_StepLightBlend`. Caras (`FaceF3`…`FaceGT4`): la primitiva por
  duplicado y detrás los índices; el tipo 4 mete alrededor de cada cara la ventana de textura (`DR_TWIN`, AG2).

### 6.15 Memory card y vídeo (AB2, AB4, BA4, BQ2, CG2, AB5, AB6, AY4, BB6)

Anclas: AB2, AB4, BQ2, AB5, AB6, AY4, BB6; superado: la orden 2 de `Card_Command` de AB2 por AB4

- Documentos: [`memory_card.md`](motor/memory_card.md), [`video.md`](motor/video.md).
- Tarjeta (AB2, AB4): libmcrd (`CardState`: una orden y su tarea, de la que el manejador de VSync da un paso cada vez); la capa
  del juego es `Card_*`. Corrección de AB4: la orden 2 de `Card_Command` es escribir (`MemCardWriteFile`) y la 4 solo
  crea el archivo. La partida son los primeros 0x780 bytes de `GameOpts` (que mide 0x790) tras una cabecera de 0x200 con el título en SJIS y el
  icono. `Card_Command` comparaba con `CARD_BUSY`, que vale 1 por casualidad (BF9).
- Vídeo (AB5, AB6, AY4): `MovieState` (0x74; `volatile` en los campos que escribe el callback de MDEC); los
  parámetros de reproducción son 0x28 bytes (`MovieParams`, de `MenuMovie +0x24`). Todos los `.STR` son de 320 × 240
  (`tools/research/motor/strhdr.py`, CI1). `GalleryMenu_OnCommand` ponía `g_MovieFromGallery = 1` también fuera de su
  rama: error del C, que la comparación por texto de instrucciones no veía (BB6).

## 7. Fallos, rarezas y código muerto del original

Todo esto es del original y el C lo conserva (el build es idéntico); un puerto o un mod puede querer arreglarlo. Cada
caso está también en el comentario de su función.

### 7.1 Código muerto o que no se alcanza (E14, CG5, BW1)

Anclas: E14, L80, L128, AB1, AB7, BJ3, CE3

- **SLUS** (E14): `SetDrawEnv` y `FntPrint` no tienen ningún `jal` ni referencia en datos en los cuatro ejecutables;
  `_drs` es la entrada +0x1C de la tabla de la GPU (leer la VRAM) y el juego no la usa.
- **LEVEL** (E14): `Fatal_ShowCode` (pantalla de error fatal: con datos correctos no corre),
  `RenderObj_DrawSkinMeshAlpha` (solo con `RenderObj.alpha` distinto de 0x80, que pone la orden 65; no sale en 3 000 a
  8 000 fotogramas de mono de ningún nivel, CG5), `Blood_Draw` (el segundo juego de efectos), `V2_UpdateEmitter` y
  `Dog_Create` (un solo perro, en MSN1 LVL3) no salen en la campaña jugada por guion.
- **LEVEL2P**: la IA de enemigos y los guiones que la pantalla partida no usa (no hay enemigos); `Enemy_Fire` no tiene
  llamantes; `Compartment_CullTree` en C no corre nunca (`g_TspCullAsm` vale 1 y nadie lo escribe: siempre recorta la
  versión en asm del SLUS).
- **SHELL**: las cajas de menú (`MenuBox`) se cargan y nadie las dibuja (AB1); `onUpdate` de `Menu` no lo instala
  ninguna pantalla; `LightBlend` (`Model_StepLightBlend`) solo desde una tabla (AB7, CB1); los modos de `SndState`
  arrancan en 0x6E y nadie los cambia.
- Restos: `RenderObj_DrawSkinned` calcula el sesgo y no lo usa (L80, L128); las órdenes de animación 24–27 alimentan
  `Obj_ApplyLights`, que pasa las luces a una función vacía (AR2); `Ot_CheckLoop` y `Ot_CheckLoop2P` no las llama nadie;
  `CdLoadFileBestFit` tiene un `if (i < 0x20)` muerto (BG3); 178 funciones devolvían un valor que nadie usa y son `void`
  (CG3). Las órdenes 9, 11 y (LEVEL2P) 73 devuelven la misma orden: un programa que las usara se quedaría en ellas
  (desde un disparador se ejecutan una vez); la 49 devuelve NULL, que el bucle toma como fin del programa (BJ3).

### 7.2 Fallos y rarezas (BG3, BI2, BY1, BY4, AX2, BB6)

Anclas: BG3, BH2, BI2, AX2, BY1, BY4, BW2, BW1, BU2, BY3, BT4, CB1, CC1; superada: la duda de BI2 sobre `MEDAL_WAR` por BJ3 y BN1

- **Jugador y cámara** (BG3, BH2): `Player_Stand`/`Player_Crouch` deciden de pie o agachado tras poner o quitar la
  marca (la rama es siempre la misma); `PlayerBody_StartDeath` (LEVEL2P) y `Sky_DrawStars` dejan una entrada en
  `g_GteSaveStack`; en LEVEL2P `Sound_CalcVolume` da el canal izquierdo a la cámara del jugador 1 y el derecho a la del 2;
  `CtlAxisRead` no tiene zona muerta por debajo del centro; `Powerup_OnTouchHealth` (LEVEL2P) sube hasta 32, no hasta
  `maxHealth`.
- **Objetos e IA** (BG3, BI2, BU2, BY3): `Obj_UpdateBounds` abre la caja de las partes (±0x7FFF) y
  `Obj_CalcHitPoints` nunca la estrecha; `Ai_TurnToward` restaura `boundRadius` en vez de `wallRadius`;
  `Ai_FindScenePoint` de LEVEL2P mide dos veces al jugador 1; `Obj_QuadrantOf` da 0 entre 132° y 141°;
  `AnimCmd_RandomVar` da -1 con probabilidad (99 − p) %, no p %; `EnemyObjPool_Alloc` suma a `g_EnemyPoolsUsed` y la
  línea siguiente lo pisa; `Enemy_SetRangeVars` toma la distancia corta del primer enemigo para todos; `Grenade_OnDamage`
  no atiende a los proyectiles 0x13F0–0x13F9; `SpawnQueue_Push` descarta la entrada más antigua tras `Fatal_ShowCode`,
  que no vuelve; `Objective_Remove` pierde el último si no lo encuentra; el número de instancia de los perros no sube;
  en `Enemy_SpawnHitFx` los tipos 4 y 8 se repiten cada fotograma; `Enemy_Create` no detecta un `AiBlock` que falte.
- **Lecturas sin comprobar** (BG3, BH2, BI2): `FreeRenderObject` lee `obj->type` con `obj` NULL en las llamadas por
  pieza; `Sound_LoadBank` mira `loaded[k]` antes de `k < 8`; `Obj_NotifyTriggers` lee la tabla de la celda antes de
  mirar si es 0xFFFF; `HealthPickup_OnTouch` y `Trigger_InCylinder` leen una variable sin valor (sin efecto: las dos
  ramas hacen lo mismo); `Menu_SetMovieParams` y `Menu_DrawOverlay` leen de `menu` antes de mirar si es NULL.
- **Colisión** (BY1): `World_FloorAt` compara `pos->vy` en 16.16 con alturas enteras (con y < 0 gana el suelo más alto;
  con y > 0, la última zona); `Walls_Collect` da a cada zona `max` desde 0 (la suma puede pasar de `max`, y los búferes
  son de 0x20) e indexa `g_WallHits` por el índice dentro de la zona; la segunda recogida de `Obj_SlideOnWalls` cuelga la
  columna de los pies; `Walls_ZoneNear` mide contra la esquina más cercana; `Walls_CollectInZone` pierde las ramas que no
  caben en su pila de 8; `Zone_TouchesSegment` solo cuenta el cruce de un borde en un sentido.
- **Dibujo y efectos** (BG3, BH2, BW2, BY4, CC1): `Decals_Draw` pone profundidad 35, no 0; `BoxProp_Create` pisa
  `offscreenFrames` con 5; `Sky_InitGradient` lleva `skyB` al verde y `skyG` al azul (o el orden supuesto de los campos
  está mal); `CompTri_Project` lee LZCR en vez del FLAG; el fundido de pantalla de LEVEL no se ve y `rand() >> 15` es
  siempre 0 (sección 6.9); `Stars_Init` da a casi todas las estrellas el color de la posición que va escribiendo (BT4);
  `Frame_IdleStep`: el turno 2 sigue en el 3 y el 3 no llega a darse solo.
- **Sonido** (BG3): `AnimCmd_PlaySound` escala por `g_LevelParams.sound` con una tabla de 0–3 que ya no corresponde.
- **SHELL** (BG3, BI2, CB1, BT4): `File_Read` nunca da valor a `size`; `MenuItem_Free` enlaza los vecinos dos veces;
  `PostMisMenu_OnInput` nunca abre la pregunta de continuar; en la elección de misión solo el mando 1 lanza el nivel;
  `Movie_Init` pisa el volumen pedido con `g_MovieVolume`; `Movie_PollSkip` salta con cualquier botón pero solo Start
  marca `g_MovieSkipped`; `Eval_ShowFavWeapon` desempata por la última arma y `PmEval_ShowFavWeapon` por la primera y
  recorre 14 armas de 13 (lee el `s16` de detrás de `g_LevelResult`); `MultOpt_EnableStages`/`Uniform_ShowUnlocked`
  caen en la primera opción abierta; la campaña se salta la misión de índice 6 (`Progress_NextLevel`);
  `Mem_AllocZero` devuelve NULL con lo usado ya sumado; `Vab_Load` y la ranura del banco de efectos.
- **Errores del C que tapaba una NON_MATCHING** (AX2, BB6): `Pause_Update` sumaba `g_PauseStartDelay` aparte de
  compararlo; `FixedGun_Update` leía `g_PadAnalog[pad]` donde el original lee `[0]` en el primero de sus dos usos;
  `GalleryMenu_OnCommand` ponía `g_MovieFromGallery = 1` fuera de su rama. Lección: una NON_MATCHING compila pero puede
  no hacer lo mismo; hoy no queda ninguna.

## 8. Desplazable (eje D) (BV, BV1, BV2, BV3, BV4, BX, BX1, BX2, BX3, BX4, BX5)

Anclas: BV, BX

Que el decompilado se pueda reenlazar con el código o los datos en otro sitio, sin direcciones fijas que se queden
atrás. Documento: [`memoria.md`](motor/memoria.md).

- **Inventario** (BV1): de 727 `.word 0x80…` en los datos de splat, 721 eran punteros dentro de un grupo de cadenas
  sin `size:` (sección 2.3), 3 a otro ejecutable (`g_Overlays`), 1 dentro de una función y 2 números. Quedan 3 crudos,
  con su porqué: `0x80000000` en `moveimage_packet` y `ot_term` es la orden GP0(80h) de la GPU, no una dirección; y
  `__new_handler` (`0x80035D1C`, libgcc `new.cc`) apunta a una función pegada a `ChangeClearRCnt` dentro de un
  `INCLUDE_ASM` del SDK (spimdisasm no pone sumandos sobre funciones y partirla pide tocar el SDK). `ninja shifted` lo
  reubica en `fix`.
- **Lo que el SLUS cita de los overlays** (BV2, BX4): las entradas `*_entry` (con `absolute:True`) y
  `g_OverlayArea` van en `config/symbols.slus_009.74.txt` (sección 2.3). Las 14 direcciones de la tabla de saltos de
  `Tri_Subdivide` son etiquetas con nombre (BV3). `D_80000000` se queda (base de KSEG0).
- **Mapa** (BV4): el overlay se carga en `g_OverlayArea` y puede llegar hasta el `.bss` del SLUS (`g_CrtSavedRa`,
  `0x800CA2A0`), que el original enlazó justo detrás de LEVEL: **hueco 0 en LEVEL**, 81 648 bytes en LEVEL2P y 239 208
  en SHELL. Ningún overlay tiene `.bss` propio. `CdLoadFile` acaba con `buf[size] = 0`: con LEVEL escribe un byte en
  `g_CrtSavedRa` (sin daño). Heap de `g_BssEnd` (`0x800D17E8`) a la pila (`_ramsize` − 8 − `_stacksize` 0x3000):
  1 226 768 bytes, reiniciado antes de cada overlay. Las referencias entre ejecutables son números de
  `config/symbols*.txt`, no enlace.
- **`ninja shifted`** (BX1, `tools/shifted.py`): los mismos objetos con otro linker script: relleno de `0x80` bytes
  delante de las secciones del SLUS y de cada overlay, la base de los overlays `+0x180` y el `.bss` del SLUS detrás
  del overlay más grande desplazado. El desplazamiento se calcula, no se lee de un primer enlace (sin ciclo SLUS ↔
  overlays); los símbolos de otro ejecutable o del `.bss` se reescriben en `build/shifted/EXE.syms.ld` (una asignación
  del linker script manda sobre la definición del objeto: los que define el propio ejecutable se quitan); `fix`
  comprueba cada símbolo de nombre único y escribe el ejecutable. Los tamaños se eligieron para que el disco desplazado
  no cambie ningún LBA. `SHIFT_OVL_PAD=0` deja los overlays sin relleno interno (se mueven enteros con
  `g_OverlayArea`): es la variante que se juega.
- **Direcciones fijas en estático** (BX2, `tools/research/audit/shiftscan.py`): tras `ninja shifted`, cada palabra del
  original que apunta a algo que se mueve; salieron 42 punteros fijos en `g_PickupKinds` (la tabla en `.short`,
  sección 2.3). En el código, `tools/research/audit/rawlui.py` busca `lui` sin reubicación: 17, todas máscaras. Los 30
  datos de LEVEL/LEVEL2P que lee el dibujo del SLUS se mueven igual en los dos overlays.
- **Jugado contra el original** (BX3, `tools/research/audit/shiftcheck.sh`): con `SHIFT_OVL_PAD=0`, las 53 partidas de
  la campaña sin una excepción y **679 de 687 capturas iguales byte a byte**; las 8 distintas tampoco se repiten en el
  original jugado dos veces (W4). Con relleno dentro de los overlays la partida diverge desde el nivel 2 por **tiempo de
  carga** (cada overlay mide `0x100` más y algunas esperas acaban en otro fotograma; un disco de control con los archivos
  originales más 256 bytes a cero da lo mismo): no es una dirección fija.
- **Heap** (BX5, `tools/research/audit/heappeak.sh`): peor caso el nivel 5 con mono, mínimo libre 24 176 bytes; el más
  holgado, el 4; SHELL deja 72 752 y la pantalla partida 202 576 (cotas por abajo, en `memoria.md`).
- **Qué vigilar**: un dato nuevo en `.short`, un `INCLUDE_ASM` con una dirección u otro `absolute:True` pueden dejar un
  número fijo; tras ellos, `ninja shifted` + `shiftscan.py`, y para jugar, `shiftcheck.sh` (~70 min por disco).

## 9. Portable y plataforma (ejes C y E)

### 9.1 `ninja portable`: los cuatro sin trucos (CA, CA3, CD, CD2, CD3, CG5)

Anclas: CA3, CD2, CD3, CG5, CI2, CJ1

- `ninja portable` compila los cuatro con `-DPORTABLE` (las macros `MATCH_*` como C llano, sección 4.4) en
  `build/portable/` y los enlaza con `tools/shifted.py` (`SHIFT_MODE=portable`): el código queda donde lo deje el C sin
  trucos (otro tamaño) y cada zona de datos en su dirección original más un relleno (0x100 en los overlays, 0x80 delante
  de las dos del SLUS); los overlays toman sus números del SLUS ya enlazado y el SLUS las entradas de los overlays (cada
  overlay se enlaza dos veces). Sin trucos cambia el código de 90 funciones de LEVEL, 73 de LEVEL2P, 39 de SHELL y 14 del
  SLUS.
- **Probado por función** (CA3, CD3): `replay.py record --funcs` graba estados de esas funciones y
  `COPY_DEFINES=-DPORTABLE replay.py run EXE … --copy` ejecuta su C sin trucos contra el original desde cada estado; donde
  el replay no llega, `difftest.py --copy` (unicorn, 200 semillas). **Ninguna diferencia en ninguna función**: los trucos
  no cambian lo que hace el código. La «dudosa» de `Player_UpdateAim` era del arnés (`VectorNormal` sin símbolo en el ELF
  del SLUS; ahora `entry_aliases`).
- **El disco portable** carga y se juega; el arranque y los menús son iguales byte a byte, pero con mono las capturas se
  separan: el juego hace trabajo de fondo mientras espera al VSync (`Frame_IdleWork`/`Frame_IdleStep`: mensajes, cola
  de entidades, borrado, carga de compartimentos), tantos pasos como quepan, y el código sin trucos tarda otra cosa. La
  traza muestra `g_TickCount` igual y `g_IdleStepTurn` distinto desde el primer fotograma. Las capturas del disco no
  sirven para probar un build que cambia el tiempo de CPU; para eso está el replay por función.
- **Holgura para crecer** (CI2, CJ1): el código de PORTABLE mide 0xC4 bytes más en LEVEL y 0x7C en LEVEL2P, así que de
  los 0x100 de `PORTABLE_PAD` quedan 60 bytes en LEVEL, 132 en LEVEL2P y 380 en SHELL; en el SLUS, 168 y 120. **El build
  normal no se puede hacer crecer**: una función nueva de 12 bytes en LEVEL mueve su `.data`, que el dibujo del SLUS lee
  por dirección fija, y pisa el `.bss` del SLUS; el juego no llega a la misión 1. Con el cambio dentro de
  `#ifdef PORTABLE` y `ninja portable`, sí. Recetas probadas en el README («Cómo modificar»): cambiar un valor del mismo
  tamaño (`verify.py` dice el primer byte distinto), una función nueva en portable, un dato del `.data.s` de splat (se
  pierde si splat vuelve a correr), un nombre y el disco (`mkdisc.py`, sin recalcular EDC/ECC).
- Sin probar en el juego (CG5): 14 funciones de portable que nada de lo jugado alcanza (sección 13).

### 9.2 Frontera de plataforma y compilador moderno (CE, CE1, CE2, CE3, CE4, CG3)

Anclas: CE, CG3, BT2

- Documento: [`plataforma.md`](motor/plataforma.md) (con las tablas).
- **Frontera** (CE1, `tools/research/audit/platform.py`): cada función en sus clases (SDK por biblioteca, GTE,
  primitivas, scratchpad, registros, asm). 1 593 de 2 269 son puras. Ninguna función de LEVEL, LEVEL2P o SHELL lee un
  registro de hardware: su `hw` es solo el scratchpad. El juego llama a 215 funciones distintas del SDK. Trampa de
  objdump: en un `jal` con reubicación externa, el `<nombre>` que imprime es el del primer símbolo de la sección; el
  destino es el de la línea `R_MIPS_26`.
- **gcc 15** (CE2, `modern.py`): `-DPORTABLE -std=gnu89 -ffreestanding -nostdinc`, `-m32` y `-m64`, en dos pasadas
  (`-fsyntax-only` no ve los `return` que faltan ni las variables sin iniciar; la de flujo necesita el `__asm__` vaciado
  con `"memory"`). Cinco errores corregidos; el **cast como lvalue** (extensión de gcc 2.x) se escribe en forma estándar
  donde no cambia el código (`Projectile_Create`) y va en `#ifndef PORTABLE` donde sí (`FntPrint`, `StrEqual`,
  `DirCacheAdd`).
- **Valores de vuelta** (CE3, CG3): `retval.py` sigue `v0` tras cada `jal` y `jalr`; 11 funciones sin `return` tenían el
  valor usado y lo tienen ahora (`Zone_Register`, `RunQuery`, `AiBlock_Alloc`…; `Zone_FindFloor` en `PORTABLE`, porque
  el `return` hace que gcc vuelva a extender el `s16`); `AnimCmd_SetTrigger`/`AnimCmd_SetTriggerAlt` y `_padIfSelect`/
  `_padIfSendCmd` estaban en tablas cuyo valor se usa; las 178 con valor que nadie usa son `void`
  (`tools/research/audit/voidify.py`, función a función con `objdump -dr`). Con gcc 15, 0 avisos `return-type`.
- **Formatos** (CE3): `formats.py` lista los campos que pasan de desplazamiento a puntero en el sitio (`RELOC*`,
  `OFF_PTR`: 15 estructuras); `--layout` compila un `offsetof` por cada `/* 0xNN */` de las cabeceras: en `-m32` todo
  cae en su sitio, en `-m64` se mueven ~1 400 campos. **Un puerto de 64 bits necesita `struct` propios para los
  archivos, o compilar en 32 bits.**
- Lo que queda para un puerto (CI4): `-fno-strict-aliasing`, los punteros en enteros con `-m64`, y las trampas que
  `docs/motor/` marca (`Obj_Create` lee `def->type` con `def` nulo en los objetos sin modelo; el fin del programa de
  animación por el signo de una dirección de KSEG0).

## 10. Verificación

La barrera es una: el build idéntico (`ninja`, los cuatro `OK … sha1=`). Lo de esta sección son fuentes independientes y detectores que
sirven para probar lo que el build idéntico no ve: un truco o un cambio que deja otro código (`ninja portable`), un C
que no coincide, o un nombre que no dice lo que hace la función.

### 10.1 Estados reales en PCSX-Redux: `replay.py` (E1–E15, V6)

Anclas: E1, E2, E3, E4, E5, E6, E7, E8, E14, E15, V6, A2

- **El emulador** (E1): PCSX-Redux sin interfaz (`tools/redux/fetch.sh`, build fijada; `-no-ui -interpreter -8mb`),
  guiado por Lua; es determinista con la carpeta de ejecución limpia (W4); `spu.Speed=0` para ir a ~150 fps.
- **Secuencias de mando** (E2): `tools/redux/inputs/*.txt` (arranque al menú, a la misión 1, pantalla partida,
  opciones, contraseñas: `enigma.py` E9, `mp.py` E13) y un «mono» aleatorio (`monkey.py`).
- **Grabar** (E3): breakpoints en las funciones elegidas, captura de RAM, scratchpad y registros a la entrada
  (`replay.py record`, `--funcs`, `--missing`). Un retardo de carga en el hueco del `jal` hay que tenerlo en cuenta.
- **Reproducir** (E4): por captura se ponen RAM y registros y `PCSX.callGuest{isolate='full'}` ejecuta cada versión
  hasta un `ra` centinela; las llamadas se ejecutan de verdad (desviadas a un stub que las anota, código de prueba en
  `0x80400000+`). Stubs: `VSync` suma 1 a su contador; `Enter/ExitCriticalSection` no hacen nada. Lo que espera a una
  interrupción (CD, tarjeta) agota los ciclos: «inconcluso», solo se comparan las llamadas.
- **Vía copia** (E5, A2): el C de una función fuera de su sitio (`0x80500000`), para probar un C que no cabe o que no es
  el del build (`--copy`, con `COPY_DEFINES`).
- **Qué se compara** (E6, E7, E8): `v0`, los argumentos de cada llamada según el prototipo, la memoria tocada; las
  funciones de libgcc de coma flotante (`__mulsf3`…) se llaman sin prototipo, una palabra por argumento `float`
  (E14, E15: sin eso, falsos positivos con `a2`/`a3` sobrantes). `--self` valida el arnés contra sí mismo.
- **Captura dirigida** (V6): grabar copias en el estado de una llamada concreta, `--calls` para ver las llamadas.
- Errores reales que encontró (E15) en C que `difftest.py` daba por igual: comparaciones invertidas (`>= 101` por
  `< 101`), el `$fp` pisado de `Script_Run` (sección 4.5), un `u8 *v` que tapaba a un `s32 v` (`-Wshadow`).

### 10.2 Prueba diferencial en unicorn: `difftest.py` (D1, A2, A3)

Anclas: A1, D2

- `tools/difftest.py` (D1) ejecuta la función con el código original y con el del C en unicorn, con la misma memoria al
  azar, y compara `v0`, las llamadas (no se ejecutan: devuelven basura determinista) y la memoria final. Unicorn:
  KSEG0 en la dirección física, `0x1F80xxxx` necesita `Status.ERL`, **el GTE no se emula** (las funciones con GTE solo
  van por replay).
- Vía copia (A2): el C enlazado en otra zona; calidad del arnés por mutaciones de una instrucción del original (A3:
  detecta ~2/3; escapan los caminos que el azar no recorre).
- `callcheck.py` (A1): argumentos, `v0`, anchura y prototipo de cada llamada contra el asm.

### 10.3 Estáticos: `audit.py`, `symcheck.py` (T1–T4, V1–V4, H30, H31)

Anclas: T1, T2, T3, T4, V1, V2, V3, V4, H30, H31

- `tools/audit.py` (T1–T4, V1–V4): `access` (cada acceso a memoria del C contra el asm: base, offset, anchura),
  `twins` (las gemelas LEVEL/LEVEL2P), `cond` (cada salto condicional: sentido y signo; V3 encontró en la carga de partida
  una comparación que faltaba, la de la firma «MOH» de `Load_Step`), `regs` (V1). Falsos positivos conocidos (T4, V4).
- `tools/symcheck.py` (H30, H31): el multiconjunto de símbolos reubicados del C contra el del asm; un símbolo que falta
  del todo es un fallo real (C copiado de una gemela con otro tamaño de reserva o sin unas escrituras). El porcentaje
  apenas lo nota: hay que mirar los inmediatos (`addiu a0,zero,N` antes de la reserva).

### 10.4 Clase de objeto por ejecución (P3, Q1, Z2)

- `retype.py exec level|level2p` (P3, Q1): la clase de cada bloque por los estados reales (`tools/redux/classes.lua`),
  con al menos 3 estados; `config/retype_exec.txt`. `cross_und_exec.py` (Z2) cruza la huella de offsets de Underground
  con esa clase. Detectores, no permisos (regla 5).

### 10.5 El disco todo C (W1, W2, W3, W4)

Anclas: W1, W3, W4

- `tools/research/allc/` (W1): `mkdisc.py` escribe los ejecutables del build en los mismos sectores del disco (Mode 2
  Form 1, datos en +24 de cada sector de 2352; el emulador no comprueba el EDC), `play.sh`/`campaign.sh` juegan las
  secuencias y `cmp.py` compara las capturas; `culprit.py` bisecta. W2 (`CALLED`) salió así (sección 4.5). Hoy los
  cuatro ejecutables son el C: el disco del build es el original.
- **Trampas del emulador** (W4): con la carpeta de ejecución reutilizada la misma secuencia no se repite (borrarla antes
  de cada ejecución); aun así, arranque en frío + pantalla partida con mono no es repetible ni con el disco original
  (`culprit.py repeat N none` antes de culpar al C). Las secuencias con mando 2 no se desplazan con `awk`.

### 10.6 MOH Underground (X1–X5)

Anclas: X1, X2, X3, X4, X5

- *Medal of Honor: Underground* (SLUS-01270, 2000) es el mismo motor (X1): overlays en `0x8003B600`, mismo compilador y
  orden de enlace, y los mismos archivos (`tsp.cpp`, `tsp2p.cpp`, `objects.cpp`, `cd.cpp`, `cdio.cpp`).
  `tools/underground.py` extrae el disco a `disc/alt/underground` (no se sube) y empareja funciones.
- No sirve para igualar código (X2: la fuente cambió), sí para leer (`show EXE FUNC mc|cu|mu`) y para nombres (X3:
  `MainLoop`, `InitLevel`, `InitNewLife`, `MsgSys_*`, el vocabulario *game object* / *render object*, `SCENE_DEF` mide
  0x5A4 aquí y 0x5B4 allí). La huella de offsets (X4) desplaza `Obj` (+0x100 → +0x114, +0x388 → +0x39C) y `PlayerCtl`.
  X5: no comparar el build `nonmatching` con el de `skipasm`.
- Datos que MOH solo escribe (BR3): ninguno se lee en Underground; sin cambio de nombre.

### 10.7 El demo SLUS_900.72 (Y1–Y5)

Anclas: Y1, Y2, Y3, Y4, Y5

- El disco de demo *Sled Storm & MOH* (máster 1999-10-18, posterior al disco final del 1999-10-03) trae
  `/MEDAL/PSX.EXE` = SLUS + LEVEL en un ejecutable (carga `0x80018000`), solo la misión 1-1, con las mismas bibliotecas
  (Y1). Compilado con gcc 2.8.1 `-O2 -G8` (Y2: tres clases de global, `$gp` ≤ 8 bytes, `lui $at`, `%hi/%lo`), y es la
  pista de que el original es `cc1plus` (Y3, sección 2.1). Se usa para leer, no se decompila ni se sube.

## 11. Auditoría

Anclas: CM, CM1, BS1, BS2, BT, BT1, BT2, BT3, BT4, BU1, BY6, BZ1, BZ2, BZ3, CB1, CB2, CB3, CB4, CC2, CF, CF1, CF2, CF3, CF5, CF8, CH1, CH2, CH5, CI, CI1, CI4, CI5, CJ1, CJ2, CJ3, CJ4, CK, CK1, CK3, CL, CL1, CL2, CL3, CL5, CG1, CG2

El plan y el estado de la auditoría están en el repositorio original (BS2). Al final se destiló el diario en este
documento, con sus códigos como anclas, y `tools/anchors.py check` comprueba que toda cita del código y de los
documentos tiene su ancla aquí (CM1). Lo que se aprendió:

- **Cinco ejes** (BS2): idéntico (A), verdadero (B), limpio (C), desplazable (D) y portable (E), cada uno con su línea
  base (BT1, `tools/research/audit/baseline.py`) y su criterio de hecho. A: un clon limpio siguiendo el README da los
  cuatro sha1 (BT2). C, D y E: secciones 4.4, 8 y 9. B: el código dice lo que hace.
- **Por qué hace falta leer** (BS1): los detectores de tipos no ven un nombre falso; la tasa de errores la da una
  **muestra en frío** de 50 funciones al azar (`tools/research/audit/sample.py SEMILLA`) leída por un agente nuevo que
  no conoce la sesión, con la tasa apuntada antes de verificar. Progresión: 8/50 (BT4) y 8/50 (BY6) tras leer por
  funciones; 3/50 (BZ3) tras leer las cabeceras campo a campo (`structs.py`); 2/50 (CB4) con SHELL y SLUS; 6/3/6/4 (CC) y
  entre 5 y 7 % (CF8, CH5, CJ4, CK5); la tasa se estancó y el criterio pasó de «dos muestras seguidas ≤ 1/50» a «dos
  seguidas ≤ 3/50 tras una pasada completa»: 1 y 1 de 50 (CL5), **B hecho**.
- **Qué fallaba** (CF8, CH5): no los nombres de parámetros y locales (CF1, CF2: los nombres contra sus usos), sino las
  **notas de datos** (qué valor significa qué, quién lo escribe: se leen con sus escritores y lectores juntos,
  `globals.py`, CH1) y los **comentarios que dicen más de lo que hace el código**, de cuatro formas: «lo hace» cuando
  solo lo prepara o lo lanza; el sentido de y; una condición o una lista dicha a medias; una magnitud con otro nombre.
  Lo arreglaron la lectura de cada comentario frente a la línea que describe (CJ2), la de cada cabecera contra el cuerpo
  entero (CK1) y una pasada mecánica de escrituras, llamadas y salidas por función (CL1, `headers.py`).
- **Gemelas** (CF4, CL2): una nota de LEVEL copiada a LEVEL2P puede ser falsa allí; las ramas `#ifdef LEVEL2P` que hacen
  otra cosa lo dicen en su cabecera.
- **Lo que se midió en el disco para decidir** (CG1, CK3, CL3): los 98 campos `unk` se resolvieron por lo que se escribe
  (`unusedXX` si nadie lo lee, `padXX` si nadie lo toca), con datos del disco donde hacía falta (`.TSP`, `.bsd`); el arma
  fija y `OBJ_BROKEN` (sección 6). Guiones en `tools/research/audit/` del repositorio original.
- **`docs/motor/`** (CI1, CI5): un documento por subsistema, cada uno releído en frío contra el código (84 correcciones
  de ~2 000 afirmaciones, casi todas de detalle); los 61 comentarios sospechosos que apuntaron los escritores se
  resolvieron leyendo (CJ1).
- **Confianza** (CF8, CG2): `conf=alta` pide una fuente externa exacta; 747 nombres con `origen=guess conf=alta` bajaron a
  media.

## 12. Negativas, con la búsqueda que las respalda

Anclas: AY9, AX7, BB7, BC9, BJ10, BP5

Un «no se puede» o «sin fuente» solo vale con la búsqueda que lo respalda (regla 6). Las que siguen vigentes:

- **Nombres de las estáticas de PSY-Q que quedan en conf=baja** (CG2): 16 funciones del SLUS (`DS_retry`, 13 de libpad
  como `_padIntStep`, `_padCmdQuery*`, `_padIf*`, y `DsControl`/`DsControlB`), 11 datos (`CD_comResult*`, `StLastLoc`,
  `_padActDst`…) y en SHELL 33 de libmcrd/libcard (`_mc_*`, `_card_patch*`). Buscado en: firmas de PSY-Q 4.0 a 4.7
  (`tools/cache/psyq_signatures/`; las de libpad 4.2–4.5 `PADIF.OBJ` y 4.6/4.7 `PDRESRES` no nombran las estáticas),
  los `.a` de 4.7 convertidos (solo símbolos públicos), los `.til` de IDA (solo cabeceras públicas), el mapa de Resident
  Evil 2, búsqueda web y `gh search code` (otras decompilaciones ponen nombres de suposición o dejan `func_`).
  `DsControl`/`DsControlB` tienen el cuerpo idéntico y el orden de enlace no es el de la biblioteca. Duda sin cambio:
  `sys.o` de 4.7 llama `GEnv`, `_qin`, `_qout` a lo que aquí es `gpu_env`, `gpu_qin`, `gpu_qout` (un solo ancla).
- **`__new_handler` sigue como número** (BV1): escribirlo como símbolo pide partir un `INCLUDE_ASM` del SDK, que no se
  toca, y spimdisasm no deja que un dato cite una etiqueta. `ninja shifted` lo reubica en `fix`.
- **Trucos que se quedan** (sección 4.4: BP3, BQ3, BM2, CA2, CD1): cada uno con su diff sin el truco y las formas
  probadas en su comentario. No se repiten: regla «una vez por truco».
- **`cc1plus`** (Y4, BJ9): compilar con `cc1plus` (con y sin `-fexceptions`) no mejora ninguna función con el C actual.
- **Otros compiladores** (C1, BA1): banco completo en la sección 2.1.
- **gcc 2.8.1 instrumentado** (BL5): construirlo desde la fuente no se llegó a hacer;
  los volcados de `cc1` bastaron.
- Barridos sin ganancia (BJ10, BL4, BP5): bloques falsos o `__asm__` en cada línea × variable, permutador de horas;
  están en el diario con sus cifras. Lo que no salió en el camino de matching (AY9, AX7, BB7, BC9) se resolvió después
  por otra vía: no queda ninguna NON_MATCHING.
- **`unk` y datos solo escritos** (CG1, CG2, BR3): no quedan `unk`; los datos que solo se escriben llevan `*Unused*` o el
  nombre de lo que hacen, y ninguno se lee en Underground.
- **Bits sin nombre** (BO4): `Obj.flags` 0x4000000 lo ponen varios y no lo lee nadie, ni con `lui 0x400` en los `.o` ni
  en Underground.

## 13. Lo que queda sin probar

- **Funciones del build portable sin estado** (CG5): 12 de LEVEL2P más `Ai_FollowPath` (IA, `Obj_ProbeMove`,
  `Obj_TraceLine` sobre un objeto con planos, `SolidProp_Create`, `TexAnim_Step`/`TexAnim_SetFrame` desde guiones) no se ejecutan
  en ninguna de las 13 partidas de pantalla partida grabadas; todas son el C de su módulo de LEVEL, probado en LEVEL,
  salvo `Compartment_CullTree` (no se llama nunca) y `SolidProp_Create` (solo un pin). En LEVEL,
  `RenderObj_DrawSkinMeshAlpha` (GTE): ningún modelo semitransparente en lo jugado. Falta un estado con un modelo
  semitransparente (LEVEL) o con IA, `TYPE_SOLID_PROP` o guion de texturas en pantalla partida (LEVEL2P), si existe.
- **Funciones con GTE fuera del replay**: unicorn no emula el GTE (D1); solo se prueban con estados reales.
- **Lo que no corre en la campaña por guion** (sección 7.1): `Fatal_ShowCode`, los efectos del segundo juego, el perro
  y el V2 con sus variables; haría falta jugar de verdad esos niveles.
- **Repetibilidad**: arranque en frío + pantalla partida con mono no es repetible (W4); el nivel 17 da dos finales en el
  original.
- **Un puerto**: lo que `plataforma.md` y la sección 9.2 dejan para él (64 bits, aliasing, las trampas marcadas).
