# Frontera de plataforma

Qué depende de la PS1 en el C del juego y qué supone ese C, para que un puerto nativo empiece con un mapa. Es un
inventario, no un puerto. De la auditoría, eje E (research CE1–CE4). Se sacó con guiones del repositorio original
(`platform.py`, `modern.py`, `retval.py` y `formats.py`), que no están aquí; las listas completas, en dos CSV:
`docs/plataforma.csv` (una fila por función: clase, por qué, a qué llamadas del SDK llega) y
`docs/plataforma_avisos.csv` (cada aviso del compilador moderno, con su clase y su función).

## Clases

Cada función del juego (sin el SDK en asm) entra en una o varias clases. El criterio es lo que hace la función misma:
qué llama del SDK, qué macros usa y a qué memoria accede. Las llamadas a otras funciones del juego que ya tienen
clase cuentan en «alcanza».

| clase | qué la pone |
|---|---|
| `asm` | asm transliterado con variables globales de registro (`game_80010000.c`, `comp_draw.h`, `skin_asm.h`, `game_800169FC.c`, el crt0, `_ExitCard`) o una sentencia `__asm__` que no es GTE |
| `hw` | el scratchpad (`0x1F800000`–`0x1F800FFF`, 1 KB de RAM rápida) o un registro de hardware (`0x1F801000`…) |
| `video` | MDEC (libpress, `DecDCT*`) |
| `card` | memory card (libmcrd, las funciones de tarjeta de libapi) |
| `cd` | libcd, libds y la carga de archivos |
| `pad` | libpad |
| `spu` | libspu y libsnd |
| `gpu` | libgpu/libgs, tipos de primitiva (`POLY_*`, `LINE_*`, `SPRT`, `DR_*`), la tabla de ordenación y `g_DrawCtx` |
| `gte` | macros de `include/gte.h` o funciones de libgte que usan el GTE |
| `sistema` | libetc y libapi (VSync, callbacks, sección crítica, `SetSp`), `mtc0`/`rfe`/`syscall` |
| `pura` | nada de lo anterior. Las de libgte sin GTE (`rsin`, `ratan2`, `RotMatrix`…) y la libc cuentan como puras, porque son aritmética que un puerto tiene o escribe en C |

<!-- platform.py: inicio -->
**Clase principal por ejecutable** (cada función una vez; una función con varias clases cuenta en la primera de `asm` > `hw` > `video` > `card` > `cd` > `pad` > `spu` > `gpu` > `gte` > `sistema` > `pura`). Entre paréntesis, las de capa (bibliotecas y dibujo del SLUS):

| clase | LEVEL | LEVEL2P | SHELL | SLUS | total |
|---|---|---|---|---|---|
| `asm` | 0 | 0 | 1 (1) | 30 (30) | 31 |
| `hw` | 24 | 21 | 7 (7) | 46 (46) | 98 |
| `video` | 0 | 0 | 9 (4) | 0 | 9 |
| `card` | 0 | 0 | 48 (41) | 2 (2) | 50 |
| `cd` | 13 | 13 | 8 | 36 (31) | 70 |
| `pad` | 3 | 3 | 1 | 17 (17) | 24 |
| `spu` | 14 | 13 | 13 | 6 (6) | 46 |
| `gpu` | 78 | 69 | 27 | 28 (28) | 202 |
| `gte` | 69 | 66 | 7 | 0 | 142 |
| `sistema` | 1 | 0 | 0 | 3 | 4 |
| `pura` | 595 | 602 | 385 | 11 | 1593 |
| total | 797 | 787 | 506 | 179 | 2269 |

**Cada clase, contando todas las de cada función** (una función con GTE y GPU cuenta en las dos), y **lo que alcanza** por sus llamadas a otras funciones del juego (`pura` en `alcanza`: ni ella ni nada de lo que llama toca la plataforma):

| clase | LEVEL directa / alcanza | LEVEL2P directa / alcanza | SHELL directa / alcanza | SLUS directa / alcanza |
|---|---|---|---|---|
| `asm` | 0 / 0 | 0 / 0 | 1 / 1 | 30 / 34 |
| `hw` | 24 / 153 | 21 / 142 | 7 / 44 | 54 / 78 |
| `video` | 0 / 0 | 0 / 0 | 16 / 47 | 0 / 0 |
| `card` | 0 / 0 | 0 / 0 | 49 / 63 | 2 / 2 |
| `cd` | 13 / 46 | 13 / 44 | 13 / 78 | 45 / 50 |
| `pad` | 3 / 16 | 3 / 16 | 3 / 6 | 29 / 30 |
| `spu` | 18 / 78 | 17 / 83 | 17 / 97 | 17 / 17 |
| `gpu` | 102 / 180 | 90 / 158 | 36 / 123 | 69 / 74 |
| `gte` | 104 / 324 | 95 / 312 | 10 / 53 | 17 / 17 |
| `sistema` | 15 / 248 | 15 / 220 | 19 / 249 | 27 / 46 |
| `pura` | 595 / 336 | 602 / 352 | 385 / 121 | 11 / 5 |

**Por subsistema** (LEVEL2P: solo sus propias y las de bloque; las compartidas son el C de LEVEL): funciones, las puras y cuántas tocan cada clase directamente:

| ejecutable | subsistema | funciones | pura | `asm` | `hw` | `video` | `card` | `cd` | `pad` | `spu` | `gpu` | `gte` | `sistema` |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| LEVEL | mensajes y guiones | 74 | 73 |  |  |  |  |  |  | 1 |  | 1 |  |
| LEVEL | objetos e IA | 66 | 49 |  |  |  |  |  |  |  | 6 | 13 |  |
| LEVEL | cámara | 25 | 19 |  |  |  |  |  |  |  | 2 | 4 |  |
| LEVEL | jugador | 76 | 63 |  |  |  |  |  | 3 |  | 8 | 4 |  |
| LEVEL | carga de escena | 115 | 89 |  | 2 |  |  | 6 |  | 5 | 22 | 3 | 6 |
| LEVEL | dibujo | 65 | 28 |  | 7 |  |  |  |  |  | 32 | 17 | 4 |
| LEVEL | animación | 98 | 89 |  | 2 |  |  |  |  | 1 | 1 | 7 |  |
| LEVEL | sonido | 35 | 17 |  |  |  |  | 7 |  | 11 |  | 2 | 1 |
| LEVEL | proyectiles y colisión | 94 | 63 |  | 5 |  |  |  |  |  | 4 | 26 | 3 |
| LEVEL | enemigos | 104 | 86 |  | 3 |  |  |  |  |  | 7 | 14 | 1 |
| LEVEL | efectos | 45 | 19 |  | 5 |  |  |  |  |  | 20 | 13 |  |
| LEVEL2P | mensajes y guiones | 2 | 1 |  |  |  |  |  |  |  |  | 1 |  |
| LEVEL2P | objetos e IA | 19 | 12 |  |  |  |  |  |  |  | 2 | 6 |  |
| LEVEL2P | cámara | 6 | 2 |  |  |  |  |  |  |  | 1 | 3 |  |
| LEVEL2P | jugador | 57 | 48 |  |  |  |  |  | 1 |  | 6 | 4 |  |
| LEVEL2P | carga de escena | 40 | 21 |  | 2 |  |  | 3 |  | 5 | 16 | 3 | 4 |
| LEVEL2P | dibujo | 16 | 2 |  | 1 |  |  |  |  |  | 13 | 6 | 2 |
| LEVEL2P | animación | 6 | 3 |  |  |  |  |  |  |  |  | 3 |  |
| LEVEL2P | sonido | 4 | 2 |  |  |  |  |  |  | 1 |  | 1 |  |
| LEVEL2P | proyectiles y colisión | 15 | 10 |  |  |  |  |  |  |  | 1 | 4 |  |
| LEVEL2P | enemigos | 6 | 6 |  |  |  |  |  |  |  |  |  |  |
| LEVEL2P | efectos | 7 | 4 |  |  |  |  |  |  |  | 3 |  |  |
| LEVEL2P | dos jugadores | 66 | 60 |  |  |  |  |  |  |  | 4 | 3 |  |
| SHELL | menús | 59 | 52 |  |  |  |  |  |  | 2 | 3 | 2 | 1 |
| SHELL | pantallas | 271 | 254 |  |  |  | 2 |  |  | 4 | 13 |  |  |
| SHELL | memory card | 62 | 15 | 1 |  |  | 47 |  |  |  | 1 |  | 8 |
| SHELL | vídeo | 27 | 5 |  | 7 | 16 |  | 8 |  | 5 | 5 |  | 4 |
| SHELL | modelos de la shell | 38 | 28 |  |  |  |  |  |  |  | 5 | 7 |  |
| SHELL | sonido de la shell | 14 | 6 |  |  |  |  | 2 |  | 6 |  |  | 2 |
| SHELL | arranque y opciones | 17 | 12 |  |  |  |  | 2 | 2 |  | 5 |  | 2 |
| SHELL | base de la shell | 18 | 13 |  |  |  |  | 1 | 1 |  | 4 | 1 | 2 |
| SLUS | SLUS bibliotecas | 137 | 0 | 7 | 48 |  | 2 | 40 | 28 | 17 | 43 | 2 | 21 |
| SLUS | SLUS dibujo en asm | 23 | 0 | 23 | 6 |  |  |  |  |  | 23 | 15 |  |
| SLUS | SLUS arranque | 19 | 11 |  |  |  |  | 5 | 1 |  | 3 |  | 6 |


| biblioteca | clase | funciones que llama el juego (nº de funciones del juego que la llaman) | distintas | llamantes |
|---|---|---|---|---|
| libpress | `video` | `DecDCTvlc` (1), `DecDCTvlcSize` (1) | 2 | 2 |
| libmcrd | `card` | `MemCardDeleteFile` (1), `MemCardEnd` (1), `MemCardInit` (1) | 3 | 3 |
| libds | `cd` | `DsIntToPos` (14), `DsReadCallback` (14), `DsFlush` (13), `DsRead` (11), `DsClose` (6), `DsReadSync` (6), `DsInit` (4), `DsDataCallback` (3), `DsMix` (3), `DsReadyCallback` (3), `DsReset` (3), `DsSyncCallback` (3), `DsControl` (2), `DsPosToInt` (2), `DsControlB` (1), `DsRead2` (1) | 16 | 40 |
| libcd | `cd` | `CdReadCallback` (1), `StCdInterrupt` (1), `StFreeRing` (1), `StGetNext` (1), `StSetRing` (1), `StSetStream` (1), `StUnSetRing` (1) | 7 | 6 |
| libpad | `pad` | `PadInitDirect` (4), `PadStartCom` (4), `PadStopCom` (4), `PadGetState` (3), `PadInfoMode` (3), `PadSetMainMode` (3), `PadSetAct` (2), `PadSetActAlign` (2) | 8 | 10 |
| libspu | `spu` | `SpuSetVoiceVolume` (14), `SpuSetKey` (9), `SpuSetIRQ` (8), `SpuSetTransferStartAddr` (8), `SpuSetVoicePitch` (8), `SpuSetIRQCallback` (7), `SpuWrite` (6), `SpuGetVoiceVolume` (4), `SpuIsTransferCompleted` (4), `SpuSetIRQAddr` (4), `SpuSetTransferCallback` (4), `SpuSetVoiceADSRAttr` (4), `SpuSetVoiceStartAddr` (4), `SpuGetVoicePitch` (2), `SpuInitHot` (2), `SpuSetCommonCDMix` (2), `SpuSetCommonCDVolume` (2), `SpuSetCommonMasterVolume` (2), `SpuSetTransferMode` (2), `SpuSetVoiceLoopStartAddr` (2), `SpuWrite0` (2), `SpuGetVoiceAttr` (1), `SpuInit` (1), `SpuSetKeyOnWithAttr` (1) | 24 | 37 |
| libsnd | `spu` | `SsSetSerialVol` (7), `SsUtSetVVol` (5), `SsInit` (3), `SsQuit` (3), `SsSetMVol` (2), `SsSetMono` (2), `SsSetStereo` (2), `SsUtReverbOff` (2), `SsUtSetReverbDepth` (2), `SsUtSetReverbType` (2), `SsEnd` (1), `SsGetSerialVol` (1), `SsSetMute` (1), `SsSetSerialAttr` (1), `SsSetTickMode` (1), `SsUtGetVBaddrInSB` (1), `SsUtReverbOn` (1), `SsVabClose` (1), `SsVabOpenHead` (1), `SsVabTransBody` (1), `SsVabTransCompleted` (1) | 21 | 19 |
| libgpu | `gpu` | `GetTPage` (16), `GetClut` (13), `SetSemiTrans` (13), `SetPolyFT4` (9), `SetDefDispEnv` (8), `SetDefDrawEnv` (7), `SetDrawMode` (6), `SetLineF2` (5), `AddPrim` (4), `OpenTIM` (4), `ReadTIM` (4), `SetSprt` (4), `SetDrawTPage` (2), `SetLineG2` (2), `SetPolyF4` (2), `LoadClut` (1), `LoadClut2` (1), `SetTexWindow` (1) | 18 | 41 |
| libgs | `gpu` | `GsGetTimInfo` (1) | 1 | 1 |
| libgte | `gte` | `ApplyMatrixLV` (12), `SquareRoot0` (11), `MulMatrix2` (10), `RotTrans` (10), `SetGeomScreen` (8), `SetGeomOffset` (7), `SquareRoot12` (6), `ApplyMatrixSV` (4), `SetFogNear` (4), `InitGeom` (3), `ApplyRotMatrix` (2), `OuterProduct12` (2), `RotTransPers` (2), `RotTransSV` (2), `SetRotMatrix` (2), `MulMatrix` (1), `MulMatrix0` (1), `SetBackColor` (1), `SetColorMatrix` (1), `SetLightMatrix` (1), `SetTransMatrix` (1) | 21 | 67 |
| libetc | `sistema` | `VSync` (31), `VSyncCallback` (5), `ResetCallback` (3), `StopCallback` (3), `InterruptCallback` (1) | 5 | 33 |
| libapi | `sistema` | `SetSp` (8), `EnterCriticalSection` (3), `ExitCriticalSection` (3), `DisableEvent` (2), `_96_remove` (2), `FlushCache` (1) | 6 | 15 |
| libc2 | `libc` | `printf` (103), `rand` (94), `tolower` (90), `memset` (80), `sprintf` (42), `memcpy` (41), `strcpy` (14), `strlen` (14), `libc_abs` (8), `strcmp` (6), `strcat` (4), `atol` (3), `toupper` (3), `bzero` (1), `srand` (1) | 15 | 414 |
| libgte | `libm` | `ratan2` (31), `TransMatrix` (22), `RotMatrixYXZ` (17), `rsin` (15), `ScaleMatrix` (13), `RotMatrix` (11), `rcos` (10), `RotMatrixY` (7), `RotMatrixZ` (4), `TransposeMatrix` (3), `RotMatrixX` (2) | 11 | 80 |
| libmath | `libc` | `__floatsisf` (11), `__divsf3` (9), `__fixsfsi` (8), `__mulsf3` (7), `__addsf3` (4), `__subsf3` (4), `__fixunssfsi` (2), `__gesf2` (2), `__gtsf2` (2), `__lesf2` (2), `__ltsf2` (2), `__extendsfdf2` (1), `__gtdf2` (1) | 13 | 11 |
| libc | `libc` | `libc_labs` (7), `__eqsf2` (2) | 2 | 9 |
| libsn | `libc` | `__builtin_delete` (4), `__builtin_new` (2) | 2 | 6 |
| juego (bibliotecas en C y dibujo del SLUS) | `capa` | `DrawSync` (45), `ClearImage` (14), `PutDispEnv` (14), `ClearOTagR` (13), `LoadImage` (11), `DrawOTag` (10), `PutDrawEnv` (10), `ResetGraph` (8), `SetGraphDebug` (6), `MoveImage` (5), `SetDispMask` (5), `ClearOTag` (4), `DrawSyncCallback` (4), `Ot_Splice` (3), `Ot_Splice2P` (3), `SpuGetAllKeysStatus` (3), `StopRCnt` (3), `DecDCTout` (2), `DecDCToutCallback` (2), `MemCardCallback` (2), `MemCardSync` (2), `StartRCnt` (2), `VectorNormalS` (2), `Compartment_CullTreeAsm` (1), `Compartment_DrawPolys` (1), `Compartment_DrawPolys2P` (1), `DecDCTReset` (1), `DecDCTin` (1), `MemCardAccept` (1), `MemCardClose` (1), `MemCardCreateFile` (1), `MemCardFormat` (1), `MemCardGetDirentry` (1), `MemCardReadFile` (1), `MemCardStart` (1), `MemCardStop` (1), `MemCardWriteFile` (1), `Skin_TransformBones` (1), `Skin_TransformBones2P` (1), `SsStart2` (1) | 40 | 91 |

215 funciones distintas; 172 sin contar `libc`/`libm` (lo que un puerto tiene de serie).
<!-- platform.py: fin -->

### Lectura

- **Lógica pura**: 1593 de 2269 funciones no tocan la plataforma ellas mismas. En LEVEL son 595 de 797 y en SHELL 385
  de 506. Contando lo que llaman, quedan 336 en LEVEL y 121 en SHELL. Casi todo el resto llega a `VSync`, `DrawSync`,
  `printf` del depurador o al dibujo.
- **`hw` en los overlays es el scratchpad**, no registros de hardware. Ninguna función de LEVEL, LEVEL2P ni SHELL lee
  un registro de `0x1F801000` en adelante: lo hacen solo las bibliotecas del SLUS, en asm o en C. Las 24 de LEVEL dejan
  datos temporales en la RAM rápida (el dibujo de mallas y efectos) o mueven la pila ahí con `SetSp` (`Coll_FloorAt`,
  `Coll_TraceTree`, `Obj_FloorHeight` y `Compartment_Draw`). En un puerto basta un búfer estático de 1 KB y una pila
  normal.
- **GTE**: 104 funciones de LEVEL lo usan directamente (69 como clase principal) y 324 lo alcanzan. Las macros de
  `gte.h` son una instrucción por sentencia, así que un puerto puede reimplementar `gte.h` como un GTE en software
  (registros en un `struct`, operaciones de punto fijo) sin tocar el C del juego. Lo difícil es el dibujo del SLUS,
  que vive en asm.
- **GPU**: las primitivas se construyen en C con los `struct` de libgpu (`POLY_FT4`…), se enlazan en la tabla de
  ordenación (`addPrim`, punteros de 24 bits) y se mandan con `DrawOTag`. Un puerto puede conservar la lista y
  traducirla al final (ver «Suposiciones», punteros en `u32`).

## Llamadas al SDK que hay que reimplementar

La lista completa es la última tabla del bloque generado de arriba (`platform.py sdk`); esta la resume por biblioteca, con lo
que cada una pide a un puerto.

Son 215 funciones distintas del SDK que llama el juego (contando como juego la shell, los niveles y el arranque del
SLUS). Sin la libc ni las de libgte que son aritmética, quedan **172**. Entre paréntesis, cuántas funciones del juego
llaman a cada una.

| biblioteca | funciones | distintas | qué haría falta en un puerto |
|---|---|---|---|
| libgte (GTE) | `ApplyMatrixLV` (12), `SquareRoot0` (11), `MulMatrix2` (10), `RotTrans` (10), `SetGeomScreen` (8), `SetGeomOffset` (7), `SquareRoot12` (6), `ApplyMatrixSV` (4), `SetFogNear` (4), `InitGeom` (3), `ApplyRotMatrix`, `OuterProduct12`, `RotTransPers`, `RotTransSV`, `SetRotMatrix` (2), `MulMatrix`, `MulMatrix0`, `SetBackColor`, `SetColorMatrix`, `SetLightMatrix`, `SetTransMatrix` (1) | 21 | el mismo GTE en software que `gte.h`; todas son pocas operaciones de matriz en punto fijo |
| libgte (aritmética) | `ratan2` (31), `TransMatrix` (22), `RotMatrixYXZ` (17), `rsin` (15), `ScaleMatrix` (13), `RotMatrix` (11), `rcos` (10), `RotMatrixY` (7), `RotMatrixZ` (4), `TransposeMatrix` (3), `RotMatrixX` (2) | 11 | C directo; las tablas de seno y arcotangente se copian para dar los mismos valores |
| libgpu | `GetTPage` (16), `GetClut` (13), `SetSemiTrans` (13), `SetPolyFT4` (9), `SetDefDispEnv` (8), `SetDefDrawEnv` (7), `SetDrawMode` (6), `SetLineF2` (5), `AddPrim`, `OpenTIM`, `ReadTIM`, `SetSprt` (4), `SetDrawTPage`, `SetLineG2`, `SetPolyF4` (2), `LoadClut`, `LoadClut2`, `SetTexWindow` (1) | 18 | las que solo rellenan una primitiva son macros de una línea; las de entorno, VRAM y TIM necesitan un rasterizador de la PS1 (o una VRAM emulada de 1024×512 sobre una API gráfica) |
| libgs | `GsGetTimInfo` (1) | 1 | leer la cabecera TIM |
| libspu | `SpuSetVoiceVolume` (14), `SpuSetKey` (9), `SpuSetIRQ`, `SpuSetTransferStartAddr`, `SpuSetVoicePitch` (8), `SpuSetIRQCallback` (7), `SpuWrite` (6) y 17 más | 24 | un mezclador de 24 voces ADPCM con su RAM de 512 KB; las IRQ de la SPU marcan el doble búfer de la música (`g_MusicStream`) |
| libsnd | `SsSetSerialVol` (7), `SsUtSetVVol` (5), `SsInit`, `SsQuit` (3) y 17 más, `SsVabOpenHead`/`SsVabTransBody` | 21 | el secuenciador y los bancos VAB sobre ese mezclador; el juego usa poco del secuenciador |
| libcd | `CdReadCallback`, `StCdInterrupt`, `StFreeRing`, `StGetNext`, `StSetRing`, `StSetStream`, `StUnSetRing` (1) | 7 | el streaming del vídeo (ring de sectores) |
| libds | `DsIntToPos` (14), `DsReadCallback` (14), `DsFlush` (13), `DsRead` (11), `DsClose`, `DsReadSync` (6) y 10 más | 16 | lectura por sectores con callback; en un puerto, lectura de archivo (síncrona o en un hilo) que respete el orden de los callbacks |
| libpad | `PadInitDirect`, `PadStartCom`, `PadStopCom` (4), `PadGetState`, `PadInfoMode`, `PadSetMainMode` (3), `PadSetAct`, `PadSetActAlign` (2) | 8 | rellenar el búfer de estado del mando con el formato de libpad desde el teclado o el mando del anfitrión; vibración opcional |
| libmcrd | `MemCardDeleteFile`, `MemCardEnd`, `MemCardInit` (1) (y las 15 de la capa, abajo) | 3 | archivos en disco con el mismo bloque de 8 KB por partida |
| libpress | `DecDCTvlc`, `DecDCTvlcSize` (1) (y `DecDCTin/out/Reset` de la capa) | 2 | un decodificador de STR (MDEC) o sustituir los vídeos |
| libetc | `VSync` (31), `VSyncCallback` (5), `ResetCallback`, `StopCallback` (3), `InterruptCallback` (1) | 5 | el reloj del fotograma (60 Hz) y los callbacks por vblank |
| libapi | `SetSp` (8), `EnterCriticalSection`, `ExitCriticalSection` (3), `DisableEvent`, `_96_remove` (2), `FlushCache` (1) | 6 | sobra en un puerto (`SetSp` se quita; la sección crítica, un mutex si hay hilos) |
| libc2, libc, libmath, libsn | `printf` (103), `rand` (94), `tolower` (90), `memset` (80), `sprintf` (42), `memcpy` (41)…; flotante en software (`__floatsisf`…); `__builtin_new`/`__builtin_delete` | 32 | la libc del anfitrión; `rand` tiene que ser el de PSY-Q si se quiere el mismo azar |

**La capa del juego** (bibliotecas en C del SLUS y SHELL y el dibujo del SLUS) añade 40 funciones que el juego llama y que
también hay que reimplementar o portar: `DrawSync` (45), `ClearImage` (14), `PutDispEnv` (14), `ClearOTagR` (13),
`LoadImage` (11), `DrawOTag` (10), `PutDrawEnv` (10), `ResetGraph` (8), `SetGraphDebug` (6), `MoveImage`, `SetDispMask`
(5), `ClearOTag`, `DrawSyncCallback` (4), `SpuGetAllKeysStatus`, `StopRCnt` (3), los `DecDCT*`, `MemCard*` y
`StartRCnt`, y el dibujo en asm (`Compartment_DrawPolys`, `Skin_TransformBones`, `Ot_Splice`, `VectorNormalS`,
`Compartment_CullTreeAsm`).

## Compilador moderno

El C de los cuatro ejecutables (sin el SDK en asm y sin los cuatro archivos de asm transliterado) compilado con el gcc
15.2 del sistema: `-DPORTABLE -std=gnu89 -ffreestanding -nostdinc`, los `-I` del proyecto, `-Wall -Wextra
-Wpointer-to-int-cast -Wint-to-pointer-cast -Wreturn-type -Wuninitialized -Wshadow`, en `-m32` y en `-m64`. Una pasada
`-fsyntax-only` y otra de flujo (`-O2 -S -o /dev/null`) con cada `__asm__` cambiado por uno vacío que lee y escribe
sus operandos: sin esa segunda pasada gcc no ve los `return` que faltan ni las variables sin iniciar. No hay clang en
la máquina; el plan de la auditoría pedía clang `-target mipsel` y se hizo con gcc `-m32`/`-m64` (mismo propósito: un
anfitrión de 32 bits y otro de 64).

**Errores de compilación: ninguno**, tras cinco arreglos (CE2): dos casts como lvalue (`((s32) p) *= 4`, extensión de
gcc 2.x; uno en forma idéntica y los otros tres detrás de `#ifndef PORTABLE`, porque la forma estándar cambia el código:
`FntPrint`, `StrEqual`, `DirCacheAdd`), una cadena partida en varias líneas dentro de un `__asm__`, y la llamada
implícita a `QueueMessage` en `script.c`. Las formas de `PORTABLE` se probaron contra el original con una prueba diferencial en un
emulador de MIPS (200 semillas cada una, sin diferencias; la herramienta está en el repositorio original).

<!-- modern.py resumen, 2026-12-02 -->
| clase | sitios (archivo, línea, bandera) | funciones | LEVEL | LEVEL2P | SHELL | SLUS |
|---|---|---|---|---|---|---|
| real | 140 | 183 | 79 | 68 | 36 | 0 |
| plataforma | 511 | 248 | 98 | 95 | 29 | 26 |
| forma | 377 | 314 | 107 | 130 | 55 | 22 |

(Una función compartida por LEVEL y LEVEL2P cuenta en los dos; los sitios no se repiten.)

- **Reales** (un error del C que un compilador moderno puede romper):
  - `return-type` y `return-mismatch`: funciones con valor que acaban sin `return`, o con `return;` (CE2: 113 y 22 sitios;
    tras CG3, ninguno).
    En la PS1 el valor que queda en `v0` es el de la última llamada; con `-O2` moderno es basura o el camino
    desaparece. La sección «Funciones sin `return`» dice cuáles importan.
  - `PmEval_ShowFavWeapon` (SHELL) recorre 14 armas de una tabla de 13: la última vuelta lee el `s16` de detrás de
    `g_LevelResult`. Es un fallo del original (BT4); gcc moderno puede quitar el bucle (`aggressive-loop-optimizations`).
  - `Trigger_InCylinder` (LEVEL) decide con una variable sin iniciar. Viene de m2c y las dos ramas hacen casi lo
    mismo: la forma es la del matching y se deja como está.
  - `Pickup_Create` (los dos niveles) y el índice de `Rsc_Find` (SHELL, en `inlines.h`): variables que quien llama no
    inicia y que la llamada no escribe si no encuentra; en el original es igual.
- **Plataforma** (suposiciones de la PS1 que un puerto tiene que resolver):
  - Punteros en enteros: 303 `pointer-to-int-cast` y 90 `int-to-pointer-cast`, todos solo con `-m64`, en 186 y 81
    funciones. Ver «Suposiciones».
  - `strict-aliasing` (74 sitios, 34 funciones): el mismo dato leído como `s32` y como dos `s16` o como bytes
    (`SVECTOR` por palabras, colores). Un puerto compila con `-fno-strict-aliasing`.
  - Llamadas por un tipo de función distinto (`call-incompatible`, 10; `cast-function-type`, 12): callbacks y
    manejadores declarados con una firma y llamados con otra (`InitRenderObject`, `ScreenFlash_Create`,
    `Powerup_UpdateFalling`, `Sfx_OpenBank`, `SetDrawEnv`). En MIPS funciona porque los argumentos van en registros;
    en otra ABI puede no hacerlo.
  - `Calib_ResetRange` (SHELL) escribe los 8 bytes de la calibración del mando por un puntero al primero
    (`GameOpts.p2Pad1CenterX`); el `struct` está bien, pero el compilador ve 7 escrituras fuera de un campo de 1 byte.
  - 6 `array-bounds` en las bibliotecas del SLUS: `va_arg` de `FntPrint` y tablas de libsnd/libspu indexadas con -1 o
    más allá de una declaración de tamaño 1.
- **Forma**: parámetros sin usar (117), signo en comparaciones y punteros (51 + 106), sombras (24), `fallthrough` sin
  marcar (12)… Sin efecto en un puerto; se limpiarían con el eje C.

## Funciones sin `return` cuyo valor se usa

`retval.py` toma las funciones sin valor en el C: las `void` y las que tienen avisos `return-type` o
`return-mismatch`. Para cada `jal` del código objeto sigue `v0` desde detrás del hueco de retardo. Si algo lo lee
antes de que se escriba, el valor se usa. Si llega a `jr ra` sin tocarlo, pasa a quien llamó, y se mira allí. Antes
de los arreglos salían **11**, y todas se corrigieron (CE3):

| ejecutable | función | quién usa el valor | arreglo |
|---|---|---|---|
| LEVEL y LEVEL2P | `Zone_Register` | `ObjDef_InitFromTSP` (el 1 de `Zone_Init`) | `return Zone_Init(…)`, idéntica |
| LEVEL y LEVEL2P | `RunQuery` | los guiones (resultado de la consulta) | `return g_ScriptQueries[q](…)`, idéntica |
| LEVEL y LEVEL2P | `ScriptSound_Play` | los guiones | `return Sound_Play(…)`, idéntica |
| LEVEL y LEVEL2P | `Zone_FindFloor` | `Zone_FloorAt` (altura de `Floor_FindPoly`) | `return Floor_FindPoly(…)` en `PORTABLE`: con él gcc vuelve a extender el `s16` y el código cambia |
| LEVEL | `AiBlock_Alloc` | quien crea la IA | `return ai;`, idéntica |
| LEVEL | `VisTree_FindAt`, `Compartment_VisAtCamera` | la cámara (nodo visible) | `VisTree_FindAt` de `void` a `s32` con `return VisNode_Find(…)`, y `return` en la otra; idénticas |

Ahora salen 0 de 1306. Quedaban 178 funciones con tipo de valor y sin `return` en algún camino (77 en LEVEL, 66 en
LEVEL2P y 35 en SHELL) cuyo valor nadie usa; CG las pasó a `void` (research CG3), las 178 con el build idéntico, y con
ellas `Commend_ShowPage`, `Compartment_Free` y `Sound_Init`, que devolvían el valor de una de ellas.

**Llamadas por puntero** (CG3). `retval.py` también sigue cada `jalr` y marca las funciones cuya dirección se toma
(reubicaciones del código y de los datos). En los cuatro hay 21 a 128 `jalr` por ejecutable, y los que usan el valor son
pocos: la tabla de órdenes de animación (`Anim_Exec`), `onTouch`/`onDamage` (`Obj_CollideAll`), las consultas de los guiones
(`RunQuery`), `Menu.onInput`, `MovieParams.pollCb`, los pasos de libpad (`_padIntStep`) y punteros internos del SDK. Las
funciones de esas tablas se miraron a mano. Cuatro no devolvían nada y quien las llama usa el valor: `AnimCmd_SetTrigger` y
`AnimCmd_SetTriggerAlt` (devuelven la orden siguiente, la de `Anim_SetTrigger`) y `_padIfSelect` y `_padIfSendCmd` (el
resultado de `_padSioRW`/`_padSioRW2`, que `_padIntStep` mira). Las cuatro ya lo devuelven, con el build idéntico.
Las consultas de `g_ScriptQueries` se leyeron a mano: la tabla tiene dos entradas no nulas (`Query_IsPlayer`,
`Query_IsDead`), y las dos devuelven valor.

## Suposiciones de formato

**Todo dato de archivo es little-endian, con punteros de 4 bytes y alineación natural de MIPS** (`s16` a 2 y `s32` y
punteros a 4). El juego lee los archivos con `CdLoadFile` en un búfer y los usa en el sitio: cada campo que en el
archivo es un desplazamiento desde una base se reescribe como puntero en el mismo sitio. Un puerto de 64 bits no puede
hacer eso con los mismos `struct` (el campo mide 4 bytes en el archivo y 8 como puntero). Tiene dos salidas: cargar en
`struct` nuevos, o dejar los campos como `u32` relativos a una base. Uno big-endian tiene además que dar la vuelta a
todos los campos.

**Campos que pasan de desplazamiento a puntero en el sitio** (`formats.py`, de las macros `RELOC`, `RELOC_OR_NULL`,
`RELOC_SECTION`, `RELOC_FIELD` y `OFF_PTR` de `src/level/inlines.h` y `load_scene.c`):

| estructura (archivo) | campos | quién |
|---|---|---|
| `SceneDef` (el `.bsd` de la escena) | `entities` (0x53C), `points` (0x540), `anims` (0x544), `animKeys` (0x54C), `animData` (0x554), `bones` (0x55C), `skinMeshes` (0x564), `skinPolys` (0x56C), `skinVertSets` (0x574), `skinVertGroups` (0x57C), `skinVerts` (0x584), `propertySets` (0x598), `msgTable` (0x59C), `paths` (0x5A0); `animColorTab[40].colors` (+0x4) | `LoadScene`, `LoadExtraObjDefs` (LEVEL2P: los `.bsd` de personajes y armas) |
| `ObjDef` (los modelos del `.bsd`) | `vertFile` (0x4), `anim` (0x8), `animFile` (0xC), `tris`, `trisColored`, `trisFirst` (0x2C–0x34), `skinMesh` (0x38), `skinVerts` (0x84), `verts` (0x88), `normals` (0x90), `bones` (0x9C), `triggers` (0xB4), `parts` (0xC0), `colors` (0xC4) | `ObjDef_Relocate` |
| `PoseAnim`, `PoseFrame` | `frames` (0x4); `quats` (0x10) | `SceneDef_RelocAnims`, `SceneDef_RelocAnimKeys` |
| `Bone` | `child` (0xC), `sibling` (0x10) | `SceneDef_RelocBones` |
| `SkinMesh`, `SkinVertSet`, `SkinVertGroup` | `polys` (0x0); `groups` (0x0); `verts` (0x0) | `SceneDef_RelocSkinMeshes`, `…VertSets`, `…VertGroups` |
| `AnimDef` (archivo de animaciones de un `ObjDef`) | `cmds` (0xC) de cada animación | `ObjDef_RelocAnims` |
| `EntityDef` y sus clases | `onEnterPlayer`…`ptr50` (0x38–0x50: cinco listas de mensajes, la de etiquetas `tags` y `ptr50`); `objDefs` (0x60 en `EntityDefProp`, 0x74 en `EntityDefEnemy`) | `Entity_RelocBase`, `Entity_RelocClass2/3/6` |
| `Entity` | `def` (0x4) | `Scene_InitEntities` |
| `TspNode` (el `.tsp` de cada compartimento) | `child[3]` (0x18): en un nodo interior, tres desplazamientos (negativo, sin hijo); en una hoja (0x1C bytes, más corta), `child[0]` es el desplazamiento de sus caras | `ObjDef_InitFromTSP` |
| cabecera del `.tsp` | `nodesOff`, `facesOff`, `vertsOff`, `normalsOff`, `colorsOff`, `texAnimsOff`, `zoneOff` → punteros de un `ObjDef` (no se reescriben en el archivo) | `ObjDef_InitFromTSP` |
| `SkelAnim.anims` | tabla de `s32` que pasa a punteros (`x[i] += (s32) base`) | `ObjDef_Relocate` |

En SHELL no hay reubicación por desplazamiento. `Rsc_Load` pone el puntero `Rsc.entries` (0x44) a `rsc + 1` y
`Model_Load` rellena los cinco punteros de `ModelHdr` (0x14–0x24) recorriendo el archivo con sus cuentas. Son el mismo
problema: un campo de 4 bytes del archivo que pasa a guardar un puntero. `GameOpts` (los 0x780 bytes que se guardan en la tarjeta, `g_CardFile.size`) no tiene
punteros: se puede guardar y leer tal cual en cualquier anfitrión little-endian. Los
VAB (`SsVabOpenHead`) y los TIM (`GsGetTimInfo`, `OpenTIM`/`ReadTIM`) son formatos del SDK, little-endian, y los lee el
SDK.

**Los desplazamientos de los `struct` con el gcc del anfitrión** (`formats.py --layout`): cada campo con su
desplazamiento en el comentario `/* 0xNN */` se comprueba con `offsetof`, para la vista de cada ejecutable
(`#ifdef LEVEL2P` resuelto).

| vista | campos comprobados | fuera de sitio con `-m32` | se mueven con `-m64` |
|---|---|---|---|
| LEVEL | 1465 (146 estructuras) | 0 (2 son notas con `0x7FFF` que no son desplazamiento) | 500 campos de 56 estructuras |
| LEVEL2P | 1508 (146) | 3: `Obj.safePos`, `wallRadius` y `shotWeapon`, que la nota da en LEVEL y LEVEL2P (`0x3BC (LEVEL2P 0x3C0)`); el `struct` está bien | 537 de 56 |
| SHELL | 776 (85) | 0 | 330 de 39 |
| SLUS | 29 (6) | 0 | 10 de 1 |

Con `-m32` (x86 de 32 bits) los `struct` del juego tienen la misma forma que en la PS1. Con `-m64` cambian todos los
que llevan un puntero: `PlayerCtl` (45 campos se mueven), `ObjDef` (42), `RenderObj` (40), `AiBlock` (34), `SceneDef`
(32)… y en SHELL `Model` (49), `MenuItem` (30). Un puerto de 64 bits a partir de este C tiene que cargar los archivos en
`struct` propios, o compilarse en 32 bits.

**Enteros que guardan punteros** (los `pointer-to-int-cast` de `modern.py`, por familia):

- valores de los guiones: `Anim_EvalArg`, la pila de `g_ScriptStack` (`.v.i`) y los argumentos de `AnimCmd_*`, que
  mezclan números y direcciones en un `s32`;
- la tabla de ordenación: `(u32) prim & 0xFFFFFF` en `addPrim`/`setaddr` y en `Ot_Splice`, punteros de 24 bits. Un
  puerto la cambia por índices o por una lista con punteros completos;
- aritmética del matching: `(s32) obj`, `(s32) proj * 4` (`Projectile_Create`) y comparaciones de dirección. En
  `PORTABLE` casi todas ya son punteros (eje C);
- desplazamientos de archivo, guardados en el campo hasta reubicarlos (la tabla de arriba);
- `| 0x80000000` y `& 0x1FFFFFFF` (KSEG0/KSEG1) en las bibliotecas del SLUS.

La lista por función está en `docs/plataforma_avisos.csv` (bandera `pointer-to-int-cast`).

## Lo que no tiene C legible

**El dibujo del SLUS** (`src/main/game_80010000.c`, `comp_draw.h`, `skin_asm.h`): asm escrito a mano por los
autores, transliterado a C con variables globales de registro (`register u32 r_t0 asm("$8")`, research S16). Compila
idéntico, pero no se puede leer ni portar como C. Cada función está dos veces, una por overlay (`…2P` para LEVEL2P),
porque cada una lleva escritas las direcciones de los datos de su overlay.

| función | qué hace | qué haría falta en C |
|---|---|---|
| `Compartment_DrawPolys` | manda como `POLY_GT3` los triángulos de los nodos visibles (`g_VisNodes`): `CompTri_Project` proyecta y descarta, `CompTri_Shade` suma la luz dinámica si el nodo la toca (`Comp_BoxOverlap`), aplica la niebla y manda a `Tri_Subdivide` los que tienen vértices demasiado cerca, con la pila en el scratchpad; la llama `Compartment_Draw` | un bucle sobre los nodos y sus caras con esas funciones en C, más el GTE en software; es el bucle por cara del escenario, el más caliente del juego |
| `CompTri_Project` | recoge el `RTPT` de un triángulo y descarta el que no se ve (de espaldas, demasiado cerca o lejos, fuera de pantalla), y deja cargados los vértices del siguiente | con macros de `gte.h` en C; el solape de un triángulo con el siguiente es una optimización del GTE que en C sobra |
| `CompTri_Shade` | luz dinámica (explosiones) en los vértices del triángulo: suma el color de `g_DynLight` según la distancia y, el fotograma en que nace, oscurece para siempre los colores del TSP (la quemadura) | aritmética de enteros (la distancia al cuadrado con el GTE); C directo |
| `Comp_BoxOverlap` | compara la caja de un nodo con la de la luz dinámica | comparaciones de enteros, sin GTE; C directo |
| `Tri_Subdivide`, `Tri_SubdivideMulti` | parten un triángulo que corta el plano cercano por los puntos medios de sus aristas, según qué vértices están cerca (3 bits, un caso por combinación), y se llaman a sí mismas mientras quede profundidad | una función recursiva con interpolación de posición, uv y color, y `RTPS` en software |
| `Tri_Emit` | escribe un triángulo en el búfer de primitivas y lo enlaza en la tabla de ordenación por su profundidad | rellenar la primitiva y `addPrim` en C |
| `Skin_TransformBones` | recorre el árbol de huesos de una malla: la rotación de cada uno sale de su cuaternión (`Quat_ToMatrix`) y la posición de la del padre; transforma su grupo de vértices a `g_pSkinScratch` y sigue con hermanos e hijos; la llama `RenderObj_SkinVerts` | un recorrido recursivo del árbol en C; la rotación ya la da `inl_QuatToMatrix` |
| `Quat_ToMatrix` | matriz de rotación de un cuaternión con los productos en el GTE; deja en el GTE los componentes del cuaternión | `inl_QuatToMatrix` de `src/level/inlines.h` ya es su equivalente en C |
| `Ot_Splice` | enlaza un tramo de una tabla de ordenación en una entrada de otra, saltando las vacías | 15 líneas de C sobre listas enlazadas |
| `Ot_CheckLoop` | comprobación de depuración de una tabla de ordenación (con dos `break`); nadie la llama | no hace falta |
| `Compartment_CullTreeAsm` | versión en asm del `Compartment_CullTree` de LEVEL2P: recorre el árbol del TSP y apunta en `g_VisNodes` las hojas dentro de la vista; es la que corre (`g_TspCullAsm` vale 1) | ya existe en C: `Compartment_CullTree` de `src/level2p/tsp.c` |
| `VectorNormalS`, `VectorNormal_Core` (`game_800169FC.c`) | normaliza un vector con el GTE: es el `VectorNormalS` de libgte, transliterado | C con `sqrt` o la tabla de libgte |
| `__start` (crt0, `game_8001DFD4.c`) | borra el `.bss`, pone la pila al final de la RAM, deja el heap entre el `.bss` y la pila y llama a `main` | sobra en un puerto |
| `_ExitCard` (SHELL, `game_8007A1A0.c`) | copia un parche de libcard (`END.OBJ`) a la tabla de la BIOS (el manejador de excepciones) | sobra en un puerto |

**El SDK en asm** (`src/main/sdk/`, `src/shell/sdk/`: 379 `INCLUDE_ASM` de PSY-Q 4.6) no se decompila. Lo que hace
cada biblioteca y lo que pide a un puerto está en la tabla de «Llamadas al SDK»: el GTE se sustituye por `gte.h` en
software; libgpu, por un rasterizador o una VRAM emulada; libspu y libsnd, por un mezclador ADPCM; libcd y libds, por
lectura de archivos; libpad, por la entrada del anfitrión; libmcrd, por archivos; libpress, por un decodificador MDEC;
libetc y libapi, por el reloj del fotograma o nada. Las bibliotecas que el SLUS lleva en C (`game_*.c`: libgpu, libspu,
libsnd, libds, libpad, libcd, libapi y libc2 recortadas; en SHELL, libmcrd y libpress) son C legible, pero hablan con
los registros del hardware: en un puerto se sustituyen, no se portan.

## Límites

- La clase sale de lo que se ve en el C y en el `.o`. Una llamada por puntero (`jalr`: manejadores, guiones,
  `Obj.onUpdate`) no cuenta para «alcanza».
- La pasada de flujo cambia cada `__asm__` por uno vacío. Los avisos de una función con GTE se refieren al C de
  alrededor, no al GTE.
- `formats.py` busca las macros de reubicación por texto y resuelve el tipo por la declaración de la variable. Un
  desplazamiento que se suma sin esas macros (`base + hdr->off` en una variable local) no sale en la tabla, aunque no
  reescribe el archivo.
