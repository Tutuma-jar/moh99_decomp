# La shell: base, arranque y modelos (SHELL)

## Qué hace

`SHELL.BIN` es el overlay de los menús: la imagen legal y la película de EA al encender, el título, el mapa de guerra,
las misiones, las opciones, la tarjeta de memoria y la evaluación al volver de un nivel. Corre a 30 fotogramas por
segundo (`VSync(2)`) en un modo de 512 × 240 con dos búferes de pantalla. Cada fotograma lee los mandos, deja que la
pantalla de menú actual dibuje y responda, y manda a la GPU una tabla de ordenación. Cuando una pantalla lanza el
juego, la shell lo suelta todo y vuelve a `main`, que carga el nivel.

Debajo de los menús hay una base propia, distinta de la de LEVEL:

- un asignador lineal (`Mem_*`) para lo que se crea una vez al arrancar;
- un búfer fijo de carga de archivos (`File_*`) en el que se leen el `.rsc` de cada pantalla y las imágenes de carga;
- los archivos de recursos `.rsc` (`Rsc_*`);
- el modo de vídeo y el doble búfer (`Gfx_*`, `GfxState`);
- una tabla de 34 botones lógicos por mando (`Pad_*`);
- un motor pequeño de modelos 3D para los actores y adornos de los menús (`Model_*`, `TexList_*`, `Pose_*`,
  `ActorTrack_*`).

Este documento cubre esa base. El arranque de la shell, el lanzamiento de una partida y el progreso al volver de un
nivel están en [`arranque.md`](arranque.md) («La shell: arrancar y lanzar», «Al volver de un nivel: el progreso»). Las
pantallas, en [`menus.md`](menus.md). La tarjeta, en [`memory_card.md`](memory_card.md). Los vídeos, en
[`video.md`](video.md). El sonido de los menús, en [`sonido.md`](sonido.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`shell_main.c`](../../src/shell/shell_main.c) | `shell_entry` y el doble búfer en línea (`Gfx_BeginFrame`/`Gfx_EndFrame`), `Shell_Init`, `Shell_Exit`, la imagen fija de carga (`Shell_ShowStill`, `Still_DrawFrame`), `Opts_SetDefaults`, `MisTbl_Init`, `Opts_NewGame`, `Game_SetLaunch` |
| [`progress.c`](../../src/shell/progress.c) | `Progress_*`: el resultado del nivel en la partida, medallas y desbloqueos |
| [`memory.c`](../../src/shell/memory.c) | `Mem_InitPool`, `Mem_FreePool`, `Mem_AllocZero`, `Mem_Free` |
| [`file.c`](../../src/shell/file.c) | `File_AllocBuffer`, `File_FreeBuffer`, `File_Load`, `File_Read`, `File_MakePath` |
| [`resource.c`](../../src/shell/resource.c) | `Rsc_Load`, `Rsc_Free`, `Rsc_Find` |
| [`gfx.c`](../../src/shell/gfx.c) | `Gfx_Init`, `Gfx_SetMode`, `Gfx_Shutdown` |
| [`pad.c`](../../src/shell/pad.c) | `Pad_Update`, `Pad_Pressed`, `Pad_CheckMode` |
| [`model.c`](../../src/shell/model.c) | `Model_Create`/`Model_Load`, animaciones y fotogramas, mezcla de luces, `Model_Draw`, mapa de entorno |
| [`texture.c`](../../src/shell/texture.c) | `TexList_*`, `Tex_Upload`, `Tex_Free`: las TIM de un recurso subidas a VRAM |
| [`view.c`](../../src/shell/view.c) | `View_Set`, `Pose_SetLight`, `Pose_SetMatrix`, `Vec3_Delta` |
| [`actor_track.c`](../../src/shell/actor_track.c) | `ActorTrack_*`: pistas de claves que mueven un modelo |
| [`screen.c`](../../src/shell/screen.c) | lo común de las pantallas; aquí importan los fundidos (`Fade_StartIn`, `Fade_StartOut`, `Fade_Draw`) |
| [`shell.h`](../../src/shell/shell.h) | todas las estructuras de la shell |

Las contraseñas (`Code_*`) están en [`enigma_menu.c`](../../src/shell/enigma_menu.c). Escriben en `g_GameOpts` como
`Progress_*`, pero son una pantalla y van en `menus.md`.

## Estructuras principales

Todas en [`shell.h`](../../src/shell/shell.h). `GameOpts`, `LevelResult` y `MisEntry` están descritas en
[`arranque.md`](arranque.md); la shell las tiene en `mis[10]` y LEVEL en `mis[9]`.

| estructura | para qué | campos clave |
|---|---|---|
| `GfxState` (`g_Gfx`, 0x14C) | modo de vídeo y doble búfer | `buf[2]` (`DrawBuf`), `cur`, `bufIdx`, `mode`, `width`/`height`, `centerX`/`centerY`, `projDist`, `aspectOn`/`aspectNum`/`aspectDen`, `uploads`/`uploadCount` |
| `DrawBuf` (0x78) | un búfer de pantalla | `draw` (`DRAWENV`), `disp` (`DISPENV`), `ot` (0x600 entradas), `otBack` |
| `FadeState` (`g_Fade`) | el fundido de la pantalla de menú | `fromR…`/`toR…`/`curR…` (es un `ColorPulse`), `frames`, `pos`, `flip`, `quad[2]`, `done`, `dir` (`FADE_IN`, `FADE_OUT`) |
| `StillState` (`g_Still`, 0x100) | la imagen fija a pantalla completa | `first`, `step`, `texLeft`/`texRight`, `barW`, `fadeR/G/B`, `poly[2][2]`, `fade[2]` |
| `Rsc` / `RscEntry` | un `.rsc` en memoria | `count` (0x40), `entries` (0x44); por entrada `name[0x44]`, `size`, `offset` |
| `Tex` (0x48) / `TexList` | una TIM subida a VRAM y su lista | `px`/`py`, `pixW`/`pixH`, `pixels`, `clut`, `tpage`, `uv[8]`, `abr`; `first`/`last`/`count` |
| `ModelHdr` | cabecera del archivo de un modelo | `vertCount`, `normCount`, `faceCount`, `animCount` y cinco punteros que rellena `Model_Load` |
| `Model` (0x500) | un modelo animado | `firstAnim`/`curAnim`, `type` (`MODEL_*`), `sharedData`, una tabla de caras por tipo con dos primitivas por cara, `xform`, `lightBlend`, `otBias`, `tick…`, `blendOn`/`blendVerts` |
| `ModelAnim` / `ModelFrame` | animación por vértices | `curFrame`, `frameCount`; por fotograma, `verts` |
| `ModelXform` (0xA0) | transformación y luz de un modelo | `mat`, `pos`, `rot`, `scaled`/`scale`, `light`, `color`, `back` |
| `ActorTrack` (0x70) / `ActorKey` (0x350) | pista de claves de un actor | `first`/`cur`, `model`, `onSound`, `altLight`; por clave `key`/`cur`/`step` (`PoseFx`, 0x10C), `steps`, `blend`, `anim`, `sfxId` |
| `PadBtn` | un botón lógico (`g_PadBtn1`, `g_PadBtn2`) | `down`, `prev`, `changed`, `used` |

Los tipos de malla (`MODEL_TYPE` de las banderas): `MODEL_F3` (0), `MODEL_G3`, `MODEL_FT3`, `MODEL_GT3`, `MODEL_GT4`
(un GT3 con ventana de textura), `MODEL_FT3_SPHERE` y `MODEL_FT3_ENV` (6, con mapa esférico), más `MODEL_SEMITRANS`
(0x40). Los botones lógicos (`BTN_*`, `BTN1_*`, `BTN2_*`): 0–17 de cualquier mando, 18–25 del 1 y 26–33 del 2.

## Flujo

**Arranque** (`shell_entry` → `Shell_Init`; los pasos, en [`arranque.md`](arranque.md)). La base se monta en este orden:

1. `Mem_InitPool(0x57800)`: reserva con `malloc` el bloque del asignador lineal (`g_MemPool`).
2. `File_AllocBuffer(0x96000)`: el búfer fijo de carga (`g_FileBuffer`, capacidad en `g_FileSize`).
3. `Gfx_Init(0, 0)`: dos tablas de ordenación de 0x600 entradas con `malloc`; sin segunda tabla (`otBack`) ni cola
   de cargas a VRAM. `Gfx_SetMode(2, 1, 0, 0, 0)`: 512 × 240, fondo negro, corrección de aspecto 5/8.
4. Tarjeta, mandos (`PadInitDirect` con `g_PadBuf0`/`g_PadBuf1`, las dos tablas `PadBtn` a cero) y CD (`DsInit`).
5. `g_pGlobalRsc = Rsc_Load(…, 0, 1)` en el búfer fijo, de donde sale el banco de efectos, y `g_pGlobalRsc2 =
   Rsc_Load(…, 0, 0)` en memoria propia, que dura hasta `Shell_Exit`.
6. Con `g_MemPoolOn = 1`, las 28 `*Menu_Create`: todo lo que reservan con `Mem_AllocZero` sale del bloque lineal.
7. `g_pGlobalRsc = 0` y el búfer fijo se cambia por uno de `0x83400`, el que usan las pantallas.

Entre paso y paso, `Shell_ShowStill(4)` alarga la barra de la imagen de carga (salvo en el primer arranque).

**Un fotograma** (bucle de `shell_entry`):

- `Gfx_BeginFrame`: cambia `bufIdx` y `cur` y limpia su tabla de ordenación (`ClearOTagR`, 0x600).
- `Pad_Update`: lee los dos mandos y rellena `g_PadBtn1`/`g_PadBtn2`.
- Si `g_ShellDone`, sale. La ponen `BriefMenu_OnCommand`, `PlayMenu_OnCommand` y `DevMenu_OnCommand`.
- `Menu_RunFrame` ([`menu_draw.c`](../../src/shell/menu_draw.c)): llama a los manejadores de la pantalla actual. Si
  devuelve 1, sale.
- `Gfx_EndFrame`: `DrawSync(0)`, las cargas pendientes a VRAM (ninguna: sin cola), `VSync(2)`, `PutDispEnv`,
  `PutDrawEnv` y `DrawOTag` desde la última entrada de `ot`.

**Una pantalla con modelos.** `Screen_Enter` ([`screen.c`](../../src/shell/screen.c)) carga el `.rsc` de la pantalla
con `Rsc_Load(nombre, 0, 1)`, es decir, en el búfer fijo, y de él y de `g_pGlobalRsc2` saca el fondo, los elementos
(`Menu_LoadItems`) y los actores (`Menu_LoadActors`):

1. `Model_Create(hdr, …)` → `Model_Load(…, sharedData = 1)`. Reserva el `Model` (0x500, `Mem_AllocZero`). Recorre el
   archivo con las cuentas de la cabecera y escribe en ella los punteros (`animFrameCounts`, `verts`, `norms`, `faces`,
   `animVerts`). Copia cada cara a la tabla de su tipo con dos primitivas ya preparadas (una por búfer). Crea las
   animaciones (`Model_AddAnim`) y sus fotogramas (`ModelAnim_AddFrame`), que apuntan a los vértices del recurso.
2. `TexList_Load(datos, tamaño, abr)` → `TexList_Create`: por cada TIM encadenada, `Tex_Upload` lee la cabecera
   (`GsGetTimInfo`), sube la CLUT y la imagen a la posición de VRAM que trae la TIM y calcula `tpage`, `clut` y `uv`.
   La siguiente TIM empieza justo tras los píxeles de la anterior. Con `TEX_SEMITRANS` pone el bit STP en los datos
   del propio recurso.
3. `ActorTrack_Prepare`: el paso por fotograma de cada clave a la siguiente (`Vec3_StepDelta`, `Int_StepDelta`) y,
   si alguna clave mezcla vértices, los búferes `vertBuf`/`vertCur`/`vertDelta`.

Por fotograma, `Menu_DrawActors` llama a `ActorTrack_Step`: avanza la pose de la clave actual (`PoseFx` en 16.16). Al
agotar la clave pasa a la siguiente, en bucle, con su animación y su sonido (`onSound`, que es `Screen_PlaySfx`). La
aplica con `Model_ApplyPose`, carga la luz y la matriz en el GTE (`Pose_SetLight`, `Pose_SetMatrix`) y llama a
`Model_Draw`. Los modelos sueltos de un elemento (`MenuModel_Load` y `MenuModel_Draw`) usan el mismo camino sin pista.

`Model_Draw(obj, flags)`:

1. Proyecta las ocho esquinas de `box` y no dibuja si caen todas fuera de pantalla por un mismo lado (solo
   cuentan las de profundidad menor que 0x4E1 y sin error en `RotTransPers`). `skipBoxTest` lo salta; nadie lo pone.
2. Por cada cara del tipo del modelo: proyecta los tres vértices y descarta las de espaldas, las que caen fuera y las
   de profundidad 0x4E1 o más. Enlaza la primitiva del búfer actual en `ot + profundidad - otBias + 0x100`, sin
   límite: cae dentro de las 0x600 entradas solo con `otBias` entre -0x1F y 0x100.
3. Sin mezcla de la pista (`blendOn`), avanza el reloj (`tick += tickStep`) y, al pasar de `tickMax`, el fotograma.

`Pose_SetMatrix` monta vista × modelo con `g_ViewState` (la vista que fija `View_Set`; el título pone la suya) y,
con `aspectOn`, multiplica la fila Y de la vista por 5/8.

**Fundidos y salida.** Cada pantalla entra con `Fade_StartIn` y sale con `Fade_StartOut`. `Fade_Draw` dibuja un
`POLY_F4` semitransparente en modo resta (`GetTPage(0, 2, …)`) sobre toda la pantalla, de 0xFF a 0 o al revés, en
`g_FadeFrames` fotogramas (6 desde `Screen_Enter`). `Shell_Exit` (detalle en `arranque.md`) lo libera todo: banco de
efectos, `g_pGlobalRsc2`, pantallas (`Menu_FreeAll`), sonido, mandos, tarjeta, CD, `Gfx_Shutdown(0)`, el búfer fijo y
`Mem_FreePool`.

**La imagen fija** (`Shell_ShowStill(paso)`), aparte del bucle de menús, con su propio `Gfx_BeginFrame`/`Gfx_EndFrame`
en `Still_DrawFrame`:

- paso 0: carga en el búfer fijo el `.rsc` que toca y sus dos mitades (`TexList_Load`). Son la legal, «misión nueva»
  (nivel 0 o multijugador), «fase siguiente» o la de cargar partida. Entra con un fundido: el color que se resta
  baja de 0x80 en pasos de 0x15, un fotograma por paso.
- paso 1: sale con fundido, libera las texturas y borra la VRAM.
- pasos 3 y 4: alargan la barra (`barW`, +0x18 o +0x1E, hasta 0xF1) pintándola con `ClearImage` en los dos búferes.

## Datos del disco

- **`.rsc`**: una cabecera de 0x48 bytes con el número de entradas en 0x40, el índice (`RscEntry`, 0x50 bytes:
  nombre de 0x44, tamaño, desplazamiento desde el principio del archivo) y los datos. `Rsc_Find` compara nombres sin
  mayúsculas (`StrCmpNoCase`) y devuelve `base + offset`; no comprueba nada más.
- **Modelo** (una entrada del `.rsc`): `ModelHdr` (0x28) y detrás, en este orden, `animCount` palabras con los
  fotogramas de cada animación, `vertCount` vértices de 8 bytes, `normCount` normales de 8, `faceCount` caras
  (`ModelFileFace`, 0x24) y los vértices de los fotogramas (`vertCount` por fotograma).
- **TIM** encadenadas: formato del SDK, leído por `GsGetTimInfo`. Las imágenes fijas son dos texturas de 256 de ancho,
  una por mitad.
- **Rutas**: `File_MakePath` pasa el nombre a mayúsculas y le pone `\` delante y `;1` detrás. `File_Read` busca con la
  `CdSearchFile` del SLUS (el sistema de archivos está en [`arranque.md`](arranque.md), «Datos del disco»).

La reubicación en el sitio (`Rsc.entries` y los cinco punteros de `ModelHdr`) y por qué rompe un puerto de 64 bits
están en [`plataforma.md`](plataforma.md#suposiciones-de-formato), «Suposiciones de formato».

## Ganchos para modificar

- **Tamaño de un `.rsc` de pantalla**: el búfer fijo tiene `0x83400` bytes. `File_Read` pide sectores enteros más un
  byte, así que cabe hasta `0x83000` (262 sectores). Uno mayor no se carga: imprime un aviso y `Rsc_Load` devuelve
  `NULL`, y la pantalla se queda sin recursos. Los vídeos usan el mismo búfer para sus dos búferes
  (`Movie_SetBuffers(g_FileBuffer, g_FileBuffer + 0x40000)`), así que crecerlo o encogerlo afecta a [`video.md`](video.md).
- **Trampa: lo que sale de un `.rsc` de pantalla dura lo que la pantalla.** El `.rsc` está en el búfer fijo, y el de
  la pantalla siguiente lo pisa. Los modelos (`sharedData = 1`) y sus fotogramas apuntan a sus vértices. Un modelo que
  sobreviva a su pantalla necesita un `.rsc` propio en memoria (`Rsc_Load(…, 0, 0)`, como `g_pGlobalRsc2`).
- **El bloque lineal** (`0x57800`) solo reparte mientras `g_MemPoolOn` vale 1, es decir, durante las `*Menu_Create`.
  Lo que no cabe da `NULL`, pero `g_MemPoolUsed` sube igual. `Mem_Free` no libera nada dentro del bloque. Una pantalla
  nueva con muchos datos fijos puede agotarlo. El resto de la shell usa `malloc` sobre el heap, con unos 71 KB libres
  en el peor caso medido ([`memoria.md`](memoria.md), «El heap»; research BX5).
- **Resolución**: `Gfx_SetMode` admite 256, 320 o 512 de ancho (modos 0–2) y 512 × 256 (3); el 2 lo fijan
  `Shell_Init` y `MovieMenu_OnLeave`. Las coordenadas de los menús, la barra (x 0x8E, y 0xCF) y los fundidos (512 ×
  240) están escritas para el modo 2.
- **Profundidad de los modelos**: `otBias` (quinto argumento de `Model_Create`). `backLayer` mandaría el modelo a
  `otBack`, pero nadie lo pone, la shell no reserva `otBack` y ningún `DrawOTag` la dibuja.
- **Depuración**: `g_ModelShowBounds` dibuja la caja de cada modelo (`Model_DrawBounds`) y `g_ModelDebugNop` llama a
  `Model_Nop`; nadie los pone (`grep -rn "g_ModelShowBounds\s*=" src/` vacío).
- **Mezcla de luces**: `Model_StepLightBlend` corre en cada `Model_Draw`, pero nadie prepara `lightBlend` (sus pasos
  quedan a 0 y devuelve -8). `LightBlend_Setup` solo la llama ella.
- **Botones**: `Pad_Pressed(n)` consume la pulsación y la de su equivalente (`g_PadEquiv1`/`g_PadEquiv2` para los de
  un mando). El stick izquierdo cuenta como dirección por debajo de 9 o desde 0xF7, solo en modo analógico.
- **Plataforma**: `Gfx_*`, `Tex_Upload`, `File_Read` y `Pad_*` son la frontera con libgpu, libds y libpad; su clase por
  función está en [`plataforma.md`](plataforma.md).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `shell_entry` | [`shell_main.c`](../../src/shell/shell_main.c) | entrada del overlay: `Shell_Init`, bucle de menús, `Shell_Exit` |
| `Shell_Init` | [`shell_main.c`](../../src/shell/shell_main.c) | monta la base, crea las pantallas y elige la de entrada |
| `Shell_Exit` | [`shell_main.c`](../../src/shell/shell_main.c) | color de la barra, imagen de carga y liberación de todo |
| `Shell_ShowStill` | [`shell_main.c`](../../src/shell/shell_main.c) | imagen fija por pasos (entrar, salir, barra) |
| `Still_DrawFrame` | [`shell_main.c`](../../src/shell/shell_main.c) | un fotograma de la imagen fija con su fundido |
| `Opts_SetDefaults` | [`shell_main.c`](../../src/shell/shell_main.c) | opciones por defecto (volúmenes 4, 5 vidas, mando) |
| `Opts_NewGame` | [`shell_main.c`](../../src/shell/shell_main.c) | partida nueva: misiones cerradas, contadores a cero |
| `Game_SetLaunch` | [`shell_main.c`](../../src/shell/shell_main.c) | modo, misión y nivel del lanzamiento |
| `Progress_Update` | [`progress.c`](../../src/shell/progress.c) | apunta el resultado del nivel en la partida |
| `Mem_AllocZero` | [`memory.c`](../../src/shell/memory.c) | reserva a cero, del bloque lineal o con `malloc` |
| `Mem_Free` | [`memory.c`](../../src/shell/memory.c) | libera si no es del bloque lineal |
| `File_Load` | [`file.c`](../../src/shell/file.c) | carga un archivo en el búfer fijo (`mode` 1) o en memoria nueva |
| `File_Read` | [`file.c`](../../src/shell/file.c) | busca (reintentando) y lee el archivo entero con `DsRead` |
| `Rsc_Load` | [`resource.c`](../../src/shell/resource.c) | carga un `.rsc` y apunta su índice |
| `Rsc_Find` | [`resource.c`](../../src/shell/resource.c) | busca una entrada por nombre |
| `Gfx_Init` | [`gfx.c`](../../src/shell/gfx.c) | GPU, tablas de ordenación y cola de cargas |
| `Gfx_SetMode` | [`gfx.c`](../../src/shell/gfx.c) | resolución, entornos, fondo y proyección |
| `Pad_Update` | [`pad.c`](../../src/shell/pad.c) | lee los mandos y rellena los botones lógicos |
| `Pad_Pressed` | [`pad.c`](../../src/shell/pad.c) | pulsación nueva de un botón lógico, consumiéndola |
| `Pad_CheckMode` | [`pad.c`](../../src/shell/pad.c) | pasa un mando a modo analógico y detecta el DualShock |
| `Model_Load` | [`model.c`](../../src/shell/model.c) | monta un `Model` sobre los datos del recurso |
| `Model_Draw` | [`model.c`](../../src/shell/model.c) | dibuja el fotograma actual y avanza la animación |
| `Model_Free` | [`model.c`](../../src/shell/model.c) | libera el modelo, sus caras y sus animaciones (los datos del recurso, solo sin `sharedData`) |
| `Model_InitEnvMap` | [`model.c`](../../src/shell/model.c) | tipo 6: copia las caras a las primitivas del reflejo, con la textura del mapa y mezcla aditiva |
| `Model_UpdateEnvMap` | [`model.c`](../../src/shell/model.c) | UV del mapa esférico desde las normales giradas |
| `TexList_Create` | [`texture.c`](../../src/shell/texture.c) | una `Tex` por cada TIM encadenada |
| `Tex_Upload` | [`texture.c`](../../src/shell/texture.c) | sube CLUT e imagen a VRAM y calcula `tpage`, `clut` y `uv` |
| `View_Set` | [`view.c`](../../src/shell/view.c) | posición y giro de la vista de los modelos |
| `Pose_SetMatrix` | [`view.c`](../../src/shell/view.c) | matriz vista × modelo, con corrección de aspecto, al GTE |
| `ActorTrack_AddKey` | [`actor_track.c`](../../src/shell/actor_track.c) | añade una clave a la pista |
| `ActorTrack_Prepare` | [`actor_track.c`](../../src/shell/actor_track.c) | incrementos por paso entre claves |
| `ActorTrack_Step` | [`actor_track.c`](../../src/shell/actor_track.c) | un paso de la pista y el dibujo del modelo |
| `ActorTrack_NextKey` | [`actor_track.c`](../../src/shell/actor_track.c) | salta a la clave siguiente sin interpolar |
| `Model_ApplyPose` | [`actor_track.c`](../../src/shell/actor_track.c) | parte entera de una pose 16.16 al modelo |
| `Fade_Draw` | [`screen.c`](../../src/shell/screen.c) | avanza y dibuja el fundido de la pantalla |

## Para saber más

- research AB3 (mapa de SHELL y nombres), AB4 (modelos, texturas y pose), AB5 (recursos y búferes de dibujo), AB6
  (tabla de misiones y progreso), AB7 (animaciones y fotogramas del modelo), AG2 (primitivas de los modelos), AH1
  (globales de SHELL con tipo), AI3 (fin de `FadeState`), BJ7 (`Shell_ShowStill`), CB1 (lectura de SHELL), BX5
  (heap).
- [`arranque.md`](arranque.md) (paso entre overlays, `GameOpts`, lanzamiento y progreso), [`menus.md`](menus.md),
  [`memory_card.md`](memory_card.md), [`video.md`](video.md), [`sonido.md`](sonido.md), [`memoria.md`](memoria.md),
  [`plataforma.md`](plataforma.md) y [`dos_jugadores.md`](dos_jugadores.md) (qué opciones de la shell lee LEVEL2P).
