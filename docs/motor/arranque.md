# Arranque y bucle principal

## Qué hace

El jugador enciende la consola, ve la imagen legal y la película de EA, juega en los menús, elige una misión, ve la
pantalla de carga con su barra, juega el nivel y vuelve a los menús con la evaluación. Por debajo, el ejecutable
`SLUS_009.74` es un planificador de overlays. `main` carga uno de tres archivos (`SHELL.BIN`, `LEVEL.BIN` o
`LEVEL2P.BIN`) en la misma dirección, `g_OverlayArea`, y llama a su entrada. Cuando la entrada vuelve, `main` deja el
sistema limpio y elige el siguiente: tras la shell va un nivel y tras un nivel, la shell. Lo que pasa de un overlay a
otro vive en datos del SLUS, sobre todo `g_GameOpts` (opciones y partida) y `g_LevelResult` (resultado del nivel). El
nivel corre en un bucle de tres anidamientos (nivel, carga y vidas). Cada fotograma hace un paso de lógica por cada dos
VSync, más los que se hayan perdido (hasta 3 más). Mientras espera al VSync, adelanta trabajo de fondo.

Este documento cubre el arranque, el paso entre overlays y el bucle del nivel. Los menús van en [`menus.md`](menus.md)
y la base de la shell en [`shell.md`](shell.md). Dónde vive cada cosa en la RAM está en [`memoria.md`](memoria.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`game_8001DFD4.c`](../../src/main/game_8001DFD4.c) | crt0: `__start` (borra el `.bss`, pone la pila y el heap, llama a `main`) y `__main` (constructores globales). Asm transliterado (research S16) |
| [`main_text2.c`](../../src/main/main_text2.c) | `main`, la carga de overlays, el heap propio (`InitHeap`, `HeapAlloc`, `free`…) y el acceso al CD (`CdLoadFile`, `CdSearchFile` y su caché de directorios) |
| [`slus.h`](../../src/main/slus.h) | estructuras de las bibliotecas del SLUS (registros de hardware, `GpuTable`, `SioCtx`) |
| [`shell_main.c`](../../src/shell/shell_main.c) | `shell_entry`, arranque y salida de la shell (`Shell_Init`, `Shell_Exit`), imagen fija de carga, opciones por defecto, partida nueva y `Game_SetLaunch` |
| [`progress.c`](../../src/shell/progress.c) | al volver de un nivel: apunta el resultado en la partida, abre el nivel siguiente, medallas y desbloqueos |
| [`level/main_loop.c`](../../src/level/main_loop.c) | `level_entry`, `Level_Run`, `MainLoop`, vida nueva, pausa, `Level_Exit` y la pantalla final |
| [`level2p/main_loop.c`](../../src/level2p/main_loop.c) | lo mismo para la pantalla partida (archivo propio, no incluye el de LEVEL) |
| [`level/idle.c`](../../src/level/idle.c) | espera al VSync con trabajo de fondo (`Frame_Sync`, `Frame_IdleStep`, `Frame_IdleWork`) y el callback de VSync |

## Estructuras principales

**`GameOpts`** ([`shell.h`](../../src/shell/shell.h); vista de LEVEL/LEVEL2P en [`level.h`](../../src/level/level.h)).
Es la global `g_GameOpts` del SLUS (`0x800385CC`). Guarda las opciones y la partida, y es lo que se guarda en la tarjeta
(los primeros `0x780` bytes, de `magic` a `magicEnd`). Campos clave:

- `mission` (0x94) y `level` (0x98): lo que se va a jugar. `Game_SetLaunch` pone en `mission` el `MisEntry.slot` de la
  misión, o `0xB` en multijugador.
- `lives` (0x9C), `difficulty` (0x110), `musicVolume`/`sfxVolume`/`sfxStatus` (0x80–0x88), `ambienceOnly` (0x8C).
- `curMission`/`curLevel` (0xA8/0xAC): dónde va la campaña.
- `cheats`/`cheatsOn` (0xD4/0xD8): trucos conseguidos y encendidos (`CHEAT_*`), `medals` (0xD0, `MEDAL_*`),
  `unlocked` (0x78), `mpStages` (0x7C).
- `mis[10]` (0x18C): un `MisRec` por misión, con cuatro `LevelRec`. Cada `LevelRec` guarda la munición inicial
  (`ammo[13]`), la mejor nota (`rating`), la salud de partida (`health`) y si está abierto (`open`).

`main` solo mira `mission` y `level`, con su propia vista `GameState` (definida en `main_text2.c`). La vista de
`level.h` añade `perfect` (0x112), que la shell no escribe. Cambiar un campo pide cambiar las tres vistas.

**`LevelResult`** (`g_LevelResult`, en `g_GameOpts + 0x780`, justo detrás de lo que se guarda). Es el resultado del
nivel. Lo rellena `UpdateLevelStats` al salir de LEVEL y lo lee la shell. Campos: `numObjectives`, `numDone`, `health`
y `complete` (objetivos principales cumplidos), y `weapons[13]` (munición y bajas por arma).

**`MisEntry`** (`shell.h`): una entrada de `g_Missions` (8 entradas, `g_GameOpts + 0x7C4`), que rellena `MisTbl_Init`.
Lleva `slot` (índice en `GameOpts.mis`), `level` (nivel en curso) y `levelCount`.

**`Overlay`** (`main_text2.c`): una entrada de `g_Overlays`. Lleva el nombre, el archivo y la entrada. Hay tres: 0
SHELL, 1 LEVEL y 2 LEVEL2P.

**`LevelParams`** (`level.h`, `g_LevelParams`): lo que el nivel copia de `GameOpts` al entrar (`Level_ReadOptions`).
`mission` y `level` cuentan desde 1. También lleva `mode` (el código de salida), `lives`, `difficulty`, `sound`
(`sfxVolume * 42`), `stereo` y `autoAim`.

**`g_LevelFlags`** (constantes `LVL_*` de `level.h`): las banderas que gobiernan `Level_Run`. `LVL_WON` (ganado),
`LVL_QUIT` (fuera del overlay), `LVL_RESPAWN` (vida nueva), `LVL_EXIT_MENU` (a los menús) y `LVL_RESPAWN_P1/P2` (en
LEVEL2P, qué jugador reaparece). `LVL_EXITS` las junta.

**`DrawCtx`** (`level.h`, `g_DrawCtx`): el contexto de dibujo del nivel. Aquí importan `frame` (qué búfer se monta),
`dispEnv`/`drawEnv` y `ots`. El resto está en [`dibujo.md`](dibujo.md).

## Flujo

### Arranque del SLUS

1. `__start` (entrada de la cabecera PS-X EXE) borra el `.bss` (de `g_CrtSavedRa` a `g_BssEnd`) y pone la pila 8
   bytes por debajo de `_ramsize`. Guarda en `g_CrtHeapAddr`/`g_CrtHeapSize` el hueco entre `g_BssEnd` y la pila
   (`_stacksize`), llama a `InitHeap` y luego a `main`. Si `main` volviera, ejecuta `break`.
2. `main` llama primero a `__main`: gcc pone esa llamada por llamarse `main`. `__main` recorre `g_Ctors`, que está
   vacía. Después llama a `ResetCallback`, `ResetGraph(0)` y `SetGraphDebug(0)`.
3. `main` da vueltas sin fin. Cada vuelta:
   - prepara: `InitHeap` con el heap del crt0, `PadInitDirect`/`PadStartCom` (con `g_PadBufs`), cinco `VSync(0)`,
     `DsInit` y `CdReadCallback(1)`;
   - carga: `LoadOverlayFile(g_Overlays[ov].file, g_OverlayArea)` → `CdLoadFile` y `FlushCache`;
   - suelta lo de la carga: `DsFlush`, `DsReset`, `DsClose`, `ResetHeap` (el overlay empieza con el heap vacío) y
     `PadStopCom`;
   - ejecuta: `g_Overlays[ov].entry()`, es decir `shell_entry`, `level_entry` o `level2p_entry`;
   - limpia: `ResetGraph(3)`, `DrawSync`, sección crítica, para los cuatro contadores (`StopRCnt`), quita los
     callbacks de libds, de dibujo, de VSync y de las 10 interrupciones (`InterruptCallback`), y `StopCallback`;
   - elige el siguiente: tras un nivel (`ov != 0`), SHELL. Tras SHELL, LEVEL si `g_GameOpts.mission < 11`. Si no,
     LEVEL2P, y `main` traduce el escenario `g_MultStage` a `g_GameOpts.level` con un `switch` (0→3, 1→1, 2→2, 3→5,
     4→4, 5→0, 6→6).

El primer overlay es SHELL porque `ov` empieza en 0. Las direcciones de las tres entradas las fija `main_text2.c` con
`.set` (research BV2).

### La shell: arrancar y lanzar

`shell_entry` llama a `Shell_Init` y luego repite `Gfx_BeginFrame` → `Pad_Update` → `Menu_RunFrame` → `Gfx_EndFrame`.
El bucle acaba cuando una pantalla pone `g_ShellDone` (`BriefMenu_OnCommand` al acabar el informe de misión,
`PlayMenu_OnCommand` en multijugador, `DevMenu_OnCommand` en el menú de pruebas) o cuando `Menu_RunFrame` devuelve 1.
Después llama a `Shell_Exit` y vuelve a `main`.

`Shell_Init`:

1. Si es el primer arranque (`g_ShowLegal`, 1 en los datos del SLUS), borra la VRAM y enseña la imagen legal
   (`Shell_ShowStill(0)`). Si se vuelve de un nivel, copia a los dos búferes la última imagen que dejó el nivel.
2. Prepara la memoria de la shell (`Mem_InitPool(0x57800)`, `File_AllocBuffer(0x96000)`), los gráficos, la tarjeta,
   los mandos y el CD. Arranca el sonido, carga los recursos globales (`Rsc_Load`) y el banco de efectos.
3. En el primer arranque, `Opts_SetDefaults`. Crea las 28 pantallas (`*Menu_Create`) y `Menu_ResolveLinks`.
4. Elige la pantalla de entrada con `g_LaunchMode` y `g_LevelExitReason`. En el primer arranque, la película de EA. Tras
   una misión ganada o acabada, la película de la misión si era su último nivel y `g_LevelResult.complete` (también
   tras el segundo nivel de la de índice 7), o si no la evaluación (también al volver de `LAUNCH_3`). Tras
   multijugador, la de jugar. Si no, el título.
5. Cambia el búfer de archivos a `0x83400`. En el primer arranque, `Opts_NewGame` y `g_ShowLegal = 0`. Por último,
   `Shell_ShowStill(1)` (fundido de salida de la imagen).

Lanzar una partida es llamar a `Game_SetLaunch(modo)`, que fija `g_LaunchMode`:

- `LAUNCH_MISSION` (título, mapa de guerra, misiones, fin de misión): `g_LaunchMission`/`g_LaunchLevel` desde
  `curMission` y `g_Missions`, y `mission = slot`, `level`. El índice de menú 6 pasa a 7 (la campaña se salta la
  misión de índice 6). En el tercer nivel de la de índice 7 se arranca el cuarto, con el progreso del tercero copiado.
  Si el nivel no tiene nota, se apagan los trucos menos `CHEAT_DROPS` y `CHEAT_TAF`.
- `LAUNCH_MULTI` (`PlayMenu_OnCommand`): `mission = 0xB`, `level = g_MultStage`. Guarda `g_LevelExitReason` en
  `g_MultExitReason`.
- `LAUNCH_3` (menú de pruebas, `DevMenu_OnInput`): misión y nivel los pone el menú. No se apunta el resultado.

En todos los casos deja `g_LevelResult` en blanco (munición de cada arma a -1, lo demás a 0).

`Shell_Exit` elige el color de la barra de carga (`g_LoadColorR/G/B` de la shell, copiado a `g_LoadBarR/G/B` del SLUS, que LEVEL usa después para alargarla). Luego enseña
la imagen fija de carga (`Shell_ShowStill(0)`: «misión nueva» si `level == 0` o en multijugador, si no «fase
siguiente»), libera pantallas, sonido, mandos, tarjeta, gráficos y memoria, y vuelca las opciones con `printf`.

### Al volver de un nivel: el progreso

El nivel deja `g_LevelExitReason` (`Level_Exit`: `REASON_WON`, `REASON_MENU`, `REASON_RESTART` o `REASON_ENDED`) y
`g_LevelResult`. La shell apunta el resultado con `Progress_Update(next)`. La llaman `PostMisMenu_OnCommand` (repetir,
continuar, salir) y `Save_Step` al guardar desde el fin de misión. Solo actúa con `REASON_WON` o `REASON_ENDED` fuera de
`LAUNCH_3`, y una sola vez: deja `REASON_DONE`. Pasos:

1. Si era el último nivel, marca la misión `played`.
2. `Progress_SaveWeapons`: munición y salud al `LevelRec` del nivel siguiente.
3. `Progress_AddStats`: suma las estadísticas `g_Level*` del SLUS a la partida y guarda la mejor nota
   (`g_OverallRating`).
4. `Progress_AwardMedals`: las medallas que da `Progress_MedalMask`. `MEDAL_MOH` da invencibilidad y `MEDAL_DWI`, uniformes.
5. `Progress_CompleteMission`: el truco de la misión si todos sus niveles tienen nota 2
   (`Progress_MissionCheatEarned`) y, en el último nivel, `done` y lo que desbloquea cada misión (`unlocked`, `mpStages`).
6. Abre el nivel siguiente: con `next`, `Progress_NextLevel` (avanza también `curMission`/`curLevel`). Sin él, solo
   lo marca `open`.

### El nivel: `level_entry` y `Level_Run`

```
level_entry
  Level_ReadOptions            GameOpts -> g_LevelParams; munición inicial; g_LevelResult en blanco
  Level_InitSystems            FreeLater, reservas de enemigos, mando, GPU, CD, sonido, textos, anillo de salud
  VSyncCallback(Frame_VSyncCallback)
  mientras !LVL_QUIT:
    InitDisplay                entornos de dibujo, InitGeom, g_LastVSync
    Level_Run
      mientras !LVL_EXITS:                          (nivel)
        mientras !(LVL_EXITS|LVL_RELOAD):          (carga)
          InitLevel -> LoadScene                   (escena.md)
          mientras !(LVL_EXITS|LVL_WON):           (vidas)
            LVL_RESPAWN ? Level_Respawn : InitNewLife
            mientras !(LVL_EXITS|LVL_RESPAWN|LVL_WON):
              Pause_Update() == 0 ? MainLoop() : Sound_Update()
        LVL_RELOAD -> Level_Exit(EXIT_ENDED);  LVL_WON -> Level_Exit(EXIT_WON)
      LVL_EXIT_RESTART / LVL_EXIT_WON / LVL_EXIT_MENU(2) -> Level_Exit(...)
  VSyncCallback(NULL); return a main
```

Antes de todo eso, `level_entry` enciende `g_TspDebugDraw` con el truco `CHEAT_WIREFRAME`, llama a
`_96_remove` (libapi), `ResetCallback` y arranca los cuatro contadores (`StartRCnt`). Cada vuelta de `level_entry`, antes
de `Level_Run`, pone `g_TafVariant` según `CHEAT_TAF`.

Durante la carga, los `ClearImage` de 6 de alto en (142, 207) alargan la barra de la pantalla de carga que dejó la
shell (anchos 60, 180 y 241), con el color `g_LoadBarR/G/B`.

**Quién pone las banderas.** Se ha mirado con `grep g_LevelFlags` en `src/`:

- **Ganar.** `LVL_WON | LVL_QUIT` lo ponen la orden 3 de `Level_SetState`, que los guiones llaman con la instrucción
  13 ([`guiones.md`](guiones.md)), y `Entity_OnPlayerEnter` con una entidad `ETYPE_LEVEL_END`.
- **Morir.** `Player_UpdateDead` pone `LVL_RESPAWN` cuando acaba la animación y el fundido de la muerte.
- **Salir desde la pausa.** `Pause_Update` pone `LVL_QUIT | LVL_EXIT_MENU`.
- **Dos jugadores.** En LEVEL2P, `Match_End` pone `LVL_EXIT_MENU`.
- **Nunca se encienden.** `LVL_RELOAD`, `LVL_EXIT_RESTART`, `LVL_EXIT_WON` y `LVL_EXIT_MENU2` solo se leen en
  `Level_Run`.

**Vidas.** No se acaban. `Level_ReadOptions` copia `GameOpts.lives` a `g_LevelParams.lives`, y `Player_Init` la copia a
`PlayerCtl.lives`, que nadie lee (nota en `level.h`; `grep lives` en `src/level`). Al morir, `Level_Respawn` →
`InitNewLife`, que no vuelve a leer el nivel del CD. Hace esto:

1. Calla las voces.
2. Borra los objetos menos el jugador, la cámara, la escena y los del tipo 8.
3. Reinicia mensajes, enemigos, jugador, cámara, cola de entidades, guiones, texturas animadas, alarmas, luna, cielo y
   marcas.
4. Vuelve a cargar los compartimentos iniciales y arranca la música si los guiones la pidieron.

`Player_NewLife` → `Player_Restart` pone también a cero las estadísticas del nivel (`ResetLevelStats`). La salud de
partida es 128 (`0x800000` en 16.16), o la guardada en `LevelRec.health` si hay `medalCode`.

**Pausa** (`Pause_Update`). Entra con START del mando 1 o al desconectarse (`g_PadModeReset`). Silencia las 24 voces
guardando volumen y tono, aparta los textos de `g_Texts` por encima de los dos fijos y abre el panel. El panel tiene los
objetivos y las bajas, y las opciones continuar/salir. Salir pide confirmación. Al continuar, todo se repone. Mientras
dura la pausa, `MainLoop` sigue llamándose pero no mueve objetos (abajo).

**Salida.** `Level_Exit(modo)` hace esto:

1. Guarda `mode` en `g_LevelParams` y fija `g_LevelExitReason`.
2. Con `EXIT_WON`/`EXIT_ENDED`, llama a `UpdateLevelStats`: munición, bajas, objetivos y salud a `g_LevelResult`, y
   decide `g_bPrimaryObjectivesComplete`.
3. Para la música (`Music_Stop`).
4. Llama a `FreeLevelData`. Esta borra los objetos (`onDelete` de cada uno), vacía mensajes y la lista de liberación
   diferida, reinicia el heap (`ResetHeap`), enseña la pantalla final (`Level_ShowEndScreen`) y libera el sonido.
5. Llama a `ShutdownSystem`, que para el contador raíz 2, reinicia la GPU (`ResetGraph(3)`), quita los callbacks, cierra
   el CD, los mandos y el sonido (`SsQuit`) y espera dos VSync.

`Level_ShowEndScreen` carga una imagen TIM según el modo, con su color de fondo en `g_ScreenColorR/G/B`:

- `EXIT_WON` con los objetivos principales cumplidos: «victoria» en la misión 9, nivel 4, y «éxito» en las demás.
- `EXIT_WON` sin ellos: «fracaso».
- `EXIT_MENU`: «volver».
- `EXIT_RESTART`: no enseña nada.

Copia la imagen a los dos búferes de pantalla. La shell la recoge al volver (`Shell_Init` toma `g_ScreenColorR/G/B`).

### Un fotograma del nivel

`MainLoop` (una llamada por fotograma, desde `Level_Run`):

1. `g_FrameCount++`.
2. Flujos del CD (si no están en pausa, `g_PauseStreams`):
   - `FinishCompartmentLoad` cuando acaba la lectura de un compartimento;
   - si la SPU pidió música (`g_MusicIrq`), sube el medio búfer siguiente con `SpuWrite`
     ([`sonido.md`](sonido.md), [`escena.md`](escena.md)).
3. `FreeLater_Update`, `EnemyPools_Update` (solo LEVEL) y `PadUpdate`.
4. En pausa: solo `PadUpdate`, una vez más por cada fotograma de retraso.
5. Si no, `g_FramesBehind + 1` pasos de lógica (`g_FramesBehind` se recorta a 3). Cada paso:
   - `g_TickCount++`;
   - `Obj_UpdateAll(g_pObjectList)`: el `onUpdate` de cada objeto ([`objetos.md`](objetos.md),
     [`jugador.md`](jugador.md), [`camara.md`](camara.md));
   - `Obj_CollideAll`;
   - `Text_Update`;
   - `PadUpdate` si quedan pasos;
   - y, cuando `g_VSyncTicks` llega a 10, `MSG_TICK` a los guiones (`Msg_Send`), restando 20: uno cada 20 VSync.
6. `DrawFrame`, que monta y manda el fotograma ([`dibujo.md`](dibujo.md)):
   - `Frame_Begin` con la cámara;
   - el cielo (`Sky_DrawStars`, `Sky_DrawGradient`);
   - `PauseSprites_Link` y `Text_Draw`;
   - `Obj_DrawAll` (el `onDraw` de cada objeto);
   - `Player_DrawHud`;
   - `Frame_Flush` → `Frame_Wait` → `Frame_Sync`, y `DrawOTag` de la tabla recién montada.
7. `Sound_Update` y `FrameEnd_Stub` (vacía).

**Espera al VSync** (`idle.c`). El juego va a 30 Hz. `Frame_Sync` espera a que pasen dos VSync desde el fotograma
anterior (`g_LastVSync`, `VSync(-1)`). Mientras espera, hace trabajo de fondo por turnos:

- `Frame_IdleWork`: todos los mensajes pendientes, todas las entidades de la cola que se puedan crear, o un
  `Frame_IdleStep`.
- `Frame_IdleStep`: un mensaje y, según el turno, una entidad de la cola, borrar los objetos marcados
  (`Handle_DeleteMarked`) o un paso de la carga de compartimentos (`CompStream_Step`).

Luego calcula cuántos pasos de lógica tocan (los VSync pasados entre dos, alternando el redondeo con `g_VSyncHalf`).
Los que sobran de uno quedan en `g_FramesBehind`. Por último cambia de búfer (`PutDispEnv`, `PutDrawEnv`).

`Frame_VSyncCallback` corre en la interrupción. Suma `g_VSyncTicks` y, si `Frame_Sync` está esperando
(`g_WaitingVSync`) y no ha cambiado aún de búfer (`g_DispSwapped`), cambia él el búfer de pantalla.

Como el trabajo de fondo depende de cuánto tarda el fotograma, un código que tarde otra cosa reparte los mensajes en
otros fotogramas. Es la causa de que el build sin trucos se separe del original jugando con mono (research CA3).

## Datos del disco

- **Los overlays** `SHELL.BIN`, `LEVEL.BIN` y `LEVEL2P.BIN`: código y datos enlazados para cargarse en `0x80039D90`.
  Su primera palabra es `g_OverlayId`. No tienen cabecera ni reubicación: se copian tal cual y se salta a la entrada
  fija de `g_Overlays`. Los tamaños y el hueco que deja cada uno están en [`memoria.md`](memoria.md).
- **El sistema de archivos.** El SLUS no usa `CdSearchFile` de libcd. Tiene el suyo, que lee el ISO 9660 a mano:
  - `CdGetRootDir` lee el descriptor de volumen (sector 16) y saca el directorio raíz del registro en el byte 156.
  - `CdFindInDir` recorre los registros de un directorio (posición en +2, tamaño en +10, nombre desde +33).
  - `CdMakePath` pone la ruta en mayúsculas con el sufijo de versión.
  - `CdSearchFile` resuelve la ruta componente a componente (8 niveles como mucho), con una caché circular de
    128 entradas (`g_DirNames`, 0x800 bytes de nombres de 16; `g_DirLocs`; `g_DirVals`). Dentro de cada directorio,
    las entradas se distinguen por una suma de los nombres de la ruta.
- **La carga.** `CdLoadFile` busca el archivo con hasta 32 intentos. Si no le dan búfer, reserva uno con `malloc`, con
  un byte más. Lee los sectores enteros con `DsRead`, copia el último sector parcial desde `g_SectorBuf` y acaba con
  `buf[size] = 0`. Las tres partes del juego lo usan: la shell y el nivel llaman a la `CdSearchFile` del SLUS, y el
  nivel también a `CdLoadFile`. Los formatos que se leen así están en [`plataforma.md`](plataforma.md), «Suposiciones
  de formato».

## Ganchos para modificar

- **Qué overlay sigue a cuál**: la cola de `main` (`ov`) y la tabla `g_Overlays`. Una entrada nueva necesita su
  dirección con `.set` en `main_text2.c` y en `config/symbols.slus_009.74.txt`. Un overlay más grande que LEVEL
  pisa el `.bss` del SLUS ([`memoria.md`](memoria.md), «Qué hay que mover para crecer»).
- **Escenario de multijugador → nivel de LEVEL2P**: el `switch (g_MultStage)` de `main`.
- **Opciones por defecto**: `Opts_SetDefaults` (5 vidas, volúmenes a 4, vibración y apuntado automático). **Partida
  nueva**: `Opts_NewGame` (`unlocked = 0x7F`, `mpStages = 0x1F`, salud 128 en el primer nivel de cada misión, solo el
  primer nivel de la primera abierto).
- **Misiones y niveles**: `MisTbl_Init` (`slot` y `levelCount` de las 8 entradas). El salto de la misión de índice 6
  está repetido en `Game_SetLaunch`, `Progress_Update`, `Progress_NextLevel`, `Progress_MissionCheatEarned`,
  `Progress_MedalMask` y `Progress_CompleteMission`. `GameOpts.mis` tiene 10 registros y 4 niveles por misión,
  dentro de los `0x780` bytes que se guardan.
- **Desbloqueos y medallas**: el `switch` de `Progress_CompleteMission` y las cuentas de `Progress_MedalMask`.
- **Cuándo se gana o se muere**: `Level_SetState` (orden 3), `Entity_OnPlayerEnter` (`ETYPE_LEVEL_END`) y
  `Player_UpdateDead`, con las banderas `LVL_*`. Para limitar las vidas habría que contar en `Level_Run` o en
  `Player_UpdateDead`: ahora no se cuentan.
- **Ganchos vacíos que dejó el original**: `FrameEnd_Stub` (fin de cada fotograma y durante la carga),
  `NewLife_Stub` (en `InitNewLife`), `LevelEntry_Stub`, `LevelExit3_Stub`/`LevelExit4_Stub` (antes de `Level_Exit`, en las
  ramas de `LVL_EXIT_RESTART`/`LVL_EXIT_WON`, que nadie enciende) y
  `LevelRun_Check` (devuelve 1; con 0, `Level_Run` no corre el nivel y llama a `LevelNoRun_Stub`). Son sitios
  naturales para código de un mod.
- **Ritmo**: los dos VSync de `Frame_Sync` (30 Hz), el tope de 3 pasos de retraso de `MainLoop` y el `10`/`20` de
  `g_VSyncTicks` para `MSG_TICK`. Cambiar el ritmo cambia la velocidad del juego, que cuenta en pasos de lógica.
- **Pantalla final**: imágenes y colores en `Level_ShowEndScreen`. **Pausa**: textos y posiciones en `ShowMain` y
  `ShowConfirm` (en línea dentro de `main_loop.c`).
- **Memoria**: la shell reparte su parte con `Mem_InitPool(0x57800)` y `File_AllocBuffer` (`0x96000` y luego
  `0x83400`) en `Shell_Init`. El nivel usa el heap del SLUS. Los márgenes medidos están en [`memoria.md`](memoria.md)
  (el heap, research BX5). `free` no aborta ante un bloque corrupto: solo avisa por `printf`.

## LEVEL y LEVEL2P

`src/level2p/main_loop.c` es un archivo propio. Repite la estructura de LEVEL con estos cambios:

- **Arranque.** `Level_InitSystems` no reinicia las reservas de enemigos. Pone el alto de pantalla a `0x78` por jugador
  (`Display_SetHeight`) y crea dos radares (`Radar_InitRing`). `Level_ReadOptions` (en `cd.c`, `#ifdef LEVEL2P`) no
  copia munición ni toca `g_LevelResult`. `InitLevel` lee además los límites de la partida (`Match_ReadLimits`:
  `g_KillLimits`/`g_TimeLimits` por `g_MultLimit`).
- **`MainLoop`.** No llama a `EnemyPools_Update` y llama a `SoundQueue_Update` en cada paso. Con la partida acabada
  (`g_MatchOver`), SELECT en cualquier mando sale (`Match_End`). Si se agota el tiempo (`g_TickCount >=
  g_MatchTimeLimit`), enseña el marcador (`Match_ShowResults`). El límite de bajas lo mira `Player_AddKills`
  ([`dos_jugadores.md`](dos_jugadores.md)).
- **Vidas.** Cada jugador reaparece por su cuenta (`Player_Respawn`, con `LVL_RESPAWN_P1/P2`) en un punto de salida
  (`Player_PickSpawnPoint`), sin reiniciar el nivel. `InitNewLife` prepara los dos jugadores y sus cámaras. La música
  suena siempre: la pista del nivel de un jugador al que corresponde el mapa (`g_MapMission`/`g_MapLevel`).
- **Carga y salida.** `Level_Run` no pinta barra de carga y anuncia el comienzo (`AnnounceMatchStart`).
  `UpdateLevelStats` está vacía: la shell no recibe resultado.
- **Pausa.** Dos paneles de media pantalla. Atiende START y la desconexión de los dos mandos (`g_PausePad` dice cuál),
  sin la lista de objetivos ni las bajas.

`idle.c` es el mismo en los dos.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `__start` | [`game_8001DFD4.c`](../../src/main/game_8001DFD4.c) | crt0: `.bss`, pila, heap y llamada a `main` |
| `main` | [`main_text2.c`](../../src/main/main_text2.c) | planificador de overlays: carga, ejecuta, limpia y elige el siguiente |
| `LoadOverlayFile` | [`main_text2.c`](../../src/main/main_text2.c) | `CdLoadFile` en la dirección del overlay y `FlushCache` |
| `CdLoadFile` | [`main_text2.c`](../../src/main/main_text2.c) | carga un archivo del CD en un búfer dado o nuevo |
| `CdSearchFile` | [`main_text2.c`](../../src/main/main_text2.c) | resuelve una ruta ISO 9660 con la caché de directorios |
| `InitHeap` / `ResetHeap` | [`main_text2.c`](../../src/main/main_text2.c) | inicia (o reinicia) el heap: un bloque libre y un centinela |
| `HeapAlloc` / `free` | [`main_text2.c`](../../src/main/main_text2.c) | reserva y libera con interrupciones cortadas; `free` comprueba las cabeceras |
| `shell_entry` | [`shell_main.c`](../../src/shell/shell_main.c) | entrada de SHELL: bucle de menús hasta lanzar el juego |
| `Shell_Init` | [`shell_main.c`](../../src/shell/shell_main.c) | arranque de la shell y elección de la pantalla de entrada |
| `Shell_Exit` | [`shell_main.c`](../../src/shell/shell_main.c) | imagen de carga, liberación y volcado de las opciones |
| `Shell_ShowStill` | [`shell_main.c`](../../src/shell/shell_main.c) | imagen fija de carga por pasos (entrar, salir, barra) |
| `Opts_SetDefaults` | [`shell_main.c`](../../src/shell/shell_main.c) | opciones por defecto |
| `Opts_NewGame` | [`shell_main.c`](../../src/shell/shell_main.c) | partida nueva: misiones, niveles cerrados, contadores |
| `MisTbl_Init` | [`shell_main.c`](../../src/shell/shell_main.c) | rellena `g_Missions` |
| `Game_SetLaunch` | [`shell_main.c`](../../src/shell/shell_main.c) | fija modo, misión y nivel del lanzamiento |
| `Progress_Update` | [`progress.c`](../../src/shell/progress.c) | apunta el resultado del nivel en la partida |
| `Progress_NextLevel` | [`progress.c`](../../src/shell/progress.c) | avanza la campaña y abre el nivel siguiente |
| `Progress_MedalMask` | [`progress.c`](../../src/shell/progress.c) | medallas nuevas según la partida |
| `Progress_CompleteMission` | [`progress.c`](../../src/shell/progress.c) | truco de la misión y desbloqueos al completarla |
| `level_entry` | [`level/main_loop.c`](../../src/level/main_loop.c) | entrada de LEVEL: opciones, sistemas, callback de VSync y niveles |
| `Level_InitSystems` | [`level/main_loop.c`](../../src/level/main_loop.c) | arranque de los subsistemas del overlay |
| `Level_Run` | [`level/main_loop.c`](../../src/level/main_loop.c) | los tres bucles: nivel, carga y vidas |
| `InitLevel` | [`level/main_loop.c`](../../src/level/main_loop.c) | `LoadScene` y entornos de dibujo |
| `InitNewLife` | [`level/main_loop.c`](../../src/level/main_loop.c) | vida nueva: el nivel vuelve a su estado inicial sin recargarlo |
| `Player_NewLife` | [`level/main_loop.c`](../../src/level/main_loop.c) | reinicia al jugador, su salud y su punto de salida |
| `MainLoop` | [`level/main_loop.c`](../../src/level/main_loop.c) | un fotograma: flujos, mandos, pasos de lógica, dibujo y sonido |
| `Pause_Update` | [`level/main_loop.c`](../../src/level/main_loop.c) | menú de pausa; 1 al salir de la partida |
| `UpdateLevelStats` | [`level/main_loop.c`](../../src/level/main_loop.c) | resultado del nivel a `g_LevelResult` |
| `Level_Exit` | [`level/main_loop.c`](../../src/level/main_loop.c) | motivo de salida, liberación y apagado |
| `ShutdownSystem` | [`level/main_loop.c`](../../src/level/main_loop.c) | para el contador raíz 2, reinicia la GPU, quita los callbacks y cierra CD, mandos y sonido |
| `Level_ShowEndScreen` | [`level/main_loop.c`](../../src/level/main_loop.c) | imagen de victoria, éxito, fracaso o vuelta |
| `Level_ReadOptions` | [`cd.c`](../../src/level/cd.c) | copia de `GameOpts` a `g_LevelParams` |
| `FreeLevelData` | [`load_scene.c`](../../src/level/load_scene.c) | borra objetos, reinicia el heap y enseña la pantalla final |
| `DrawFrame` | [`display.c`](../../src/level/display.c) | monta y manda el fotograma |
| `Frame_Sync` | [`idle.c`](../../src/level/idle.c) | espera al VSync con trabajo de fondo y calcula los pasos que tocan |
| `Frame_IdleStep` / `Frame_IdleWork` | [`idle.c`](../../src/level/idle.c) | trabajo de fondo por turnos |
| `Frame_VSyncCallback` | [`idle.c`](../../src/level/idle.c) | interrupción de VSync: cuenta y cambia de búfer |
| `Match_ShowResults` / `Match_End` | [`level2p/main_loop.c`](../../src/level2p/main_loop.c) | marcador final y salida de la partida a dos |

## Bibliotecas PSY-Q del SLUS

El SLUS lleva las bibliotecas de PSY-Q 4.6 que usan los tres overlays: libgpu, libgte, libspu, libsnd, libcd, libds,
libpad, libetc, libapi y la libc. Casi todas están en `src/main/sdk/` y no se decompilan (regla de `CONTRIBUTING.md`). Las
que no tienen firma están en C en las unidades `game_` del SLUS: `game_80015A9C.c` a `game_8002AD00.c`, salvo el crt0
(`game_8001DFD4.c`) (research AC1–AC3). Están en el SLUS y no en los overlays, así que
los overlays las llaman por su dirección (`config/symbols.txt`). El dibujo en asm escrito a mano (`game_80010000.c`)
también está en el SLUS. Qué pide cada biblioteca a un puerto, y qué partes no tienen C legible, está en
[`plataforma.md`](plataforma.md).

## Para saber más

- Research: S16 (el crt0 y el asm a mano como C), S29 (`Frame_VSyncCallback`), AC6 (los datos del SLUS que comparten
  la shell y los niveles), AN2 (`LevelParams`), AP1 (nombres del crt0), Z17 (bucle del nivel y `g_LevelFlags`), Z13
  (el fotograma y `Frame_Sync`), BV2 y BV4 (entradas de los overlays, mapa de memoria), BX5 (picos del heap), CA3
  (trabajo de fondo y el build sin trucos), E10 (la campaña recorrida con `g_LevelFlags`).
- Documentos hermanos: [`memoria.md`](memoria.md), [`plataforma.md`](plataforma.md), [`escena.md`](escena.md),
  [`dibujo.md`](dibujo.md), [`objetos.md`](objetos.md), [`guiones.md`](guiones.md), [`jugador.md`](jugador.md),
  [`camara.md`](camara.md), [`sonido.md`](sonido.md), [`dos_jugadores.md`](dos_jugadores.md), [`shell.md`](shell.md),
  [`menus.md`](menus.md).
