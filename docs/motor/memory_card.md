# Tarjeta de memoria (SHELL)

## Qué hace

La partida se guarda y se carga desde dos pantallas de la shell, m_save y m_load, a las que se llega desde la sala
de guerra y, para guardar, también desde el fin de misión. Las dos enseñan una lista de hasta 15 líneas, una por
bloque de la tarjeta del puerto 1. Una línea es una partida del juego (nombre del jugador y porcentaje), un archivo de
otro juego («block used») o un bloque libre. Lo que se guarda es una copia de los primeros `0x780` bytes de
`GameOpts`, las opciones y el progreso, detrás de la cabecera de 0x200 bytes con título e icono que pide la BIOS. Todo
cabe en un bloque de 8 KB. LEVEL y LEVEL2P no tocan la tarjeta: solo la shell enlaza libmcrd.

El código tiene tres capas:

1. **libmcrd** (PSY-Q, decompilada aquí porque no se reconoce como SDK; research AB2, BQ2): órdenes asíncronas
   (`MemCardAccept`, `MemCardReadFile`, `MemCardWriteFile`…) que avanza una tarea de VSync.
2. **`Card_*`** ([`card.c`](../../src/shell/card.c)): la capa del juego. Lanza y sigue las órdenes (`Card_Command`),
   lee el directorio y las cabeceras (`CardDir`) y monta el archivo de partida (`CardFile`).
3. **Las pantallas** ([`save_menu.c`](../../src/shell/save_menu.c), [`load_menu.c`](../../src/shell/load_menu.c)): una
   máquina de pasos (`Save_Step`, `Load_Step`) que da un paso por fotograma y pinta los avisos y la lista.

## Archivos

| archivo | qué hay |
|---|---|
| [`card.c`](../../src/shell/card.c) | `Card_Init`/`Card_Shutdown`, `Card_Command`, `Card_Detect`, `Card_ReadDir`, `Card_LoadNextHeader`, `Card_LoadFile`, `Card_SaveFile`, `Card_DeleteFile`, `Card_Format`, `Card_MapResult` y el paso de títulos entre ASCII y Shift-JIS (`Card_TitleToSjis`, `Card_TitleFromSjis`, `Sjis_ToAscii`, `Ascii_ToSjis`) |
| [`save_menu.c`](../../src/shell/save_menu.c) | pantalla de guardar: `SaveMenu_*`, `Save_Step`, `Save_BuildList`, `Save_MakeTitle`, `Save_ShowPrompt`, `Save_DrawList`, `Save_OnCardDone` |
| [`load_menu.c`](../../src/shell/load_menu.c) | pantalla de cargar, gemela de la anterior: `LoadMenu_*`, `Load_Step`, `Load_ApplyGame`, `Load_BuildList`… |
| [`game_800768D0.c`](../../src/shell/game_800768D0.c) | libmcrd: `MemCardStart`/`MemCardStop`, las órdenes y sus tareas por pasos (`_card_accept_back`, `_card_read_file`…), `MemCardGetDirentry`, `MemCardSync`, `MemCardCallback`, `MemCardCreateFile`, `MemCardFormat` y la tarea de VSync `_callback_handler` |
| [`game_80078CD0.c`](../../src/shell/game_80078CD0.c) | libmcrd: los ocho manejadores de evento de tarjeta (`funcEvSp*`, cuatro de la BIOS y cuatro de hardware) y su espera (`_card_start`, `_get_card_event`, `_chk_card_event`) |
| [`game_8007A1A0.c`](../../src/shell/game_8007A1A0.c) | libcard: `_ExitCard`, que copia un parche a la tabla B0 de la BIOS (la llama `StopCARD`, del SDK) |
| [`progress.c`](../../src/shell/progress.c) | `Progress_Update`, que apunta el nivel en la partida antes de guardar tras una misión ([`arranque.md`](arranque.md)) |

`MemCardInit`, `MemCardEnd`, `MemCardDeleteFile` y las funciones de bajo nivel (`_card_format2`, `_card_create2`)
están en el SDK de SHELL (`src/shell/sdk/`) y no se decompilan.

## Estructuras principales

Todas en [`shell.h`](../../src/shell/shell.h).

| estructura | para qué | campos clave |
|---|---|---|
| `CardState` (`g_CardState`) | estado de libmcrd; los primeros campos los cambia la tarea de VSync (`volatile`) | `cmd` (orden en curso, 0 ninguna), `result`, `done`, `changed` (un bit por puerto), `chan`, `fd`, `path` (`buXY:nombre`), `callback`, `idle[2]` |
| `CardEvt` (`g_CardEvt`) | el par (orden, resultado) que deja la tarea al acabar, para `MemCardSync` | `cmd`, `result` |
| `CardDir` (`g_CardDir`, 0x12B8) | el directorio leído de la tarjeta | `ent[15]` (`CardEnt`: `name[0x14]`, `size`), `count`, `valid`, `hdr[15]` (cabecera de 0x200 de cada archivo), `hasHdr[15]`, `title[15][0x20]` (en ASCII), `freeBlocks`/`usedBlocks`, `hdrIdx`/`hdrDone`, `data` (búfer del archivo que se mueve) |
| `CardFile` (`g_CardFile`) | el archivo de partida que se escribe o se lee | `name[0x18]`, `data`, `size` (hasta 0x1E00 al entrar en `Card_SaveFile`, que lo pone a 0x2000), `offset` (tiene que ser 0), `title[0x20]`, `titleSjis[0x40]`, `iconClut`, `icon0`…`icon2` |
| `SaveData` (0x15C) / `LoadData` (0x150) | datos de las dos pantallas, tras `ScreenData` | `work` (`ListWork`: un `POLY_FT4` por letra, 2 búferes × 15 líneas × 16 letras, y las 27 letras), `lineName[15][16]`, `lineNum[15]` (porcentaje; -1 ninguno), `lineCount`, `linePos` (de la tabla del guion); en guardar, `iconClut`/`icon0..2`; en cargar, `fileBuf` |
| `GameOpts` (`g_GameOpts`) | lo que se guarda: sus primeros `0x780` bytes, de `magic` a `magicEnd` | descrita en [`arranque.md`](arranque.md) |

Constantes: los resultados de la capa del juego (`CARD_OK` 0, `CARD_BUSY` 1, `CARD_NEW` 2 y los `CARD_ERR_*`
negativos), las órdenes de `Card_Command` (`CARD_ACCEPT` 0, `CARD_READ` 1, `CARD_WRITE` 2, `CARD_FORMAT` 3,
`CARD_CREATE` 4, `CARD_DELETE` 5, `CARD_CLOSE` 6), los pasos de las pantallas (`STEP_*`) y sus avisos (`SAVE_*`,
`LOAD_*`).

## Flujo

**Arranque y salida.** `Shell_Init` llama a `Card_Init`: `MemCardInit(0)`, `MemCardStart` (abre los ocho eventos con
`_card_start` e instala `_callback_handler` con `VSyncCallbacks(7, …)`) y borra `g_CardDir`, `g_CardFile` y
`g_CardOpActive`. `Shell_Exit` llama a `Card_Shutdown` (`MemCardStop`, `MemCardEnd`, `Card_FreeDir`).

**Una orden de libmcrd.** `MemCardAccept`, `MemCardReadFile` o `MemCardWriteFile` apuntan la orden en `g_CardState` y
su tarea por pasos. En cada VSync, `_callback_handler` da un paso (`UserFuncExecute`). Al acabar copia orden y
resultado a `g_CardEvt`, pone `done`, deja `cmd` a 0 y llama al `callback`. `MemCardCreateFile` y `MemCardFormat`, en
cambio, acaban dentro de la llamada.

**`Card_Command(puerto, orden, &res, archivo)`**: solo los puertos 0 y 0x10.

1. Si la orden no estaba en marcha (`g_CardOpActive[orden]`), la lanza. Aceptar, leer y escribir ponen `g_CardBusy = 1`
   y siguen en segundo plano. Formatear, crear (un bloque) y borrar vuelven ya con su resultado (`Card_MapResult`).
2. Pregunta a `MemCardSync(1, …)`. Si la orden sigue, devuelve `CARD_BUSY`; el llamante la vuelve a llamar en otro
   fotograma.
3. Acabada: aceptar lee el directorio (`Card_ReadDir`) si la tarjeta es nueva o no había uno válido; escribir bien
   invalida el directorio (`Card_FreeDir`).

**La pantalla de guardar.** `SaveMenu_OnEnter` carga `data\scr1\msave.rsc` (`Screen_Enter`), toma las 27 letras del
fondo (opción 3 de `backdrop`) y los tres cuadros del icono con su paleta (las imágenes del fondo marcadas con 999 en
`w`, `FindOptionByTag`), instala `Save_OnCardDone` con `MemCardCallback` y arranca en `STEP_DETECT`. Cada fotograma,
`SaveMenu_OnCommand` atiende la elección y, pasado el retardo `g_SaveStepDelay`, llama a `Save_Step`, que no hace nada
mientras `g_CardBusy`:

| paso | qué hace | sigue en |
|---|---|---|
| `STEP_DETECT` | `Card_Detect(0)` (aceptar). Sin tarjeta, sin formato (pregunta si formatear), nueva o mala: su aviso | `STEP_HEADERS` tras 0x1E fotogramas |
| `STEP_HEADERS` | `Card_LoadNextHeader(0)`: una cabecera de 0x200 por llamada y su título a ASCII; al final, los bloques ocupados (byte 3 de cada cabecera) | `Save_BuildList` → `STEP_LIST` |
| `STEP_LIST` / `STEP_ASK` | espera la elección y vigila que la tarjeta siga puesta | `STEP_DETECT` si se quita |
| `STEP_FORMAT` | `Card_Format(0)` si sigue sin formato | `STEP_DETECT` |
| `STEP_DELETE` | `Card_DeleteFile(0, g_SaveSlot, 0)` y `Save_MakeTitle` | `STEP_TRANSFER` |
| `STEP_TRANSFER` | `Progress_Update(1)` si se viene del fin de misión; `Card_SaveFile(0)`; bien: `g_UnsavedProgress = 0`, `g_SaveDone = 1` | `STEP_DETECT` (vuelve a leer la lista) |

`STEP_POLL`, `STEP_CLOSE` y `STEP_RESET` tienen su caso, pero nadie los pone (comentario de `Save_Step`). Elegir una
línea con algo (`lineName` no vacío) pregunta si se sustituye (`STEP_ASK`); el sí pasa a `STEP_DELETE`. Una libre va
directa a `STEP_TRANSFER` con `Save_MakeTitle`. Tras guardar desde el fin de misión (`g_SaveFromMission`), la pantalla
sale sola a m_postmis.

**La pantalla de cargar** es la misma máquina (`Load_Step`). Elegir una línea con partida pasa a `STEP_TRANSFER`:

1. `Card_LoadFile(0, g_LoadSlot, &fileBuf)` lee el archivo entero a un búfer de `malloc` de su tamaño.
2. Salta la cabecera (+0x200) y comprueba que `magic` y `magicEnd` digan `"MOH"` (`s_Load_Magic`) y que `level < 8`.
3. Si vale: `memcpy(&g_GameOpts, …, 0x780)`, `Snd_ApplyOptions` (volúmenes) y `Load_ApplyGame` (`g_LaunchMission` y
   `g_LaunchLevel` desde `curMission`/`curLevel`, `g_PlayerNamed = 1`, `g_UnsavedProgress = 0`). Pasa a `STEP_DONE`
   y, al acabar el retardo, `LoadMenu_OnCommand` sale a m_title (`g_LoadDone`).

## Datos del disco (de la tarjeta)

Un archivo de partida ocupa un bloque (`0x2000` bytes). Lo monta `Card_SaveFile` sobre lo que deja `Save_MakeTitle`:

| desplazamiento | tamaño | contenido |
|---|---|---|
| 0x000 | 2 | `"SC"` |
| 0x002 | 1 | cuadros del icono: 0x11, 0x12 o 0x13 (1, 2 o 3) |
| 0x003 | 1 | bloques: 1 |
| 0x004 | 0x40 | título en Shift-JIS (`Card_TitleToSjis`) |
| 0x060 | 0x20 | paleta del icono |
| 0x080 | 3 × 0x80 | los tres cuadros del icono (4 bits, 16 × 16) |
| 0x200 | 0x780 | `GameOpts` desde `magic` hasta `magicEnd` incluido |

Se escribe el bloque entero (`size = 0x2000`), pero el búfer sale de `malloc` y solo se rellenan cabecera y datos:
de 0x980 a 0x2000 va lo que hubiera en esa memoria.

- **Nombre del archivo**: `"BASLUS-00974"` (`s_CardSaveFile_Fmt`) + los 6 primeros caracteres del nombre del
  jugador (rellenado con espacios) + un número, uno más que el mayor de los archivos del juego con el mismo jugador
  (`Save_MakeTitle`, que lo lee de `name[0x12]` en adelante).
- **Título**: `"MOH-%s (%d%%)"` (`s_SaveTitle_Fmt`) con el nombre del jugador en 10 caracteres y el porcentaje: los
  niveles con nota (`rating >= 0`) de las 8 misiones de `g_Missions`, más el recién acabado si aún no la tenía, × 100
  / 24, como mucho 99. Las listas leen de vuelta el nombre de `title[4]` (10 caracteres) y el porcentaje de
  `title[0x10]` (2 cifras).
- **Sin suma de control**: la carga solo mira las dos firmas `"MOH"` y `level < 8`. No hay número de versión.

`GameOpts` no tiene punteros, así que el bloque se puede leer en cualquier plataforma si se respetan los tamaños de
los campos ([`plataforma.md`](plataforma.md#suposiciones-de-formato), «Suposiciones de formato»).

## Ganchos para modificar

- **Guardar más datos**: `Card_SaveFile` rechaza más de `0x1E00` bytes (`CARD_ERR_ARGS`). Los `0x780` de ahora dejan
  sitio. Hay que cambiar el `size = 0x780` de `Save_MakeTitle` y el `memcpy(…, 0x780)` de `Load_Step` a la vez.
  Más de un bloque pide cambiar `CARD_CREATE` (siempre 1 bloque en `Card_Command`), el búfer fijo de 0x2000 y el byte
  3 de la cabecera.
- **Un campo nuevo en la partida**: los huecos de `GameOpts` (`pad90`, `padBC`, `pad111`, `pad13D`) están dentro de lo
  que se guarda. Lo que va detrás de `magicEnd` (`g_LevelResult`, `g_Missions`) no se guarda. Cambiar `GameOpts`
  pide cambiar también sus otras dos vistas ([`arranque.md`](arranque.md)). Mover un campo o `magicEnd` hace que las
  partidas guardadas antes se lean mal o no se acepten: la carga solo mira las firmas.
- **Código de producto**: `"BASLUS-00974"` está en tres cadenas (`s_CardSaveFile_Fmt`, `s_SaveBuildList_Item`,
  `s_LoadBuildList_Item`). Las listas reconocen las partidas por esos 12 caracteres.
- **Título**: `Card_TitleToSjis` borra 0x40 bytes de salida pero no corta. Un título de más de 32 caracteres se sale
  de `titleSjis` (comentario de la función). Con el formato de ahora salen 20 como mucho.
- **Icono**: las imágenes del fondo de `msave.rsc` marcadas con 999 en `w` (el primer cuadro y los dos siguientes; la
  paleta, del tercero). Son píxeles de una TIM ya cargada: deben ser de 4 bits y 16 × 16.
- **Trampa: una línea «block used» se puede sustituir.** Elegirla pregunta si se sustituye, como con una partida, y el
  sí borra ese archivo de otro juego (`STEP_DELETE` → `Card_DeleteFile`).
- **Trampa: solo el puerto 1.** Las pantallas pasan siempre el puerto 0. `Card_*` acepta 0x10, el otro puerto, pero
  `Card_Detect`, la lista y los mensajes («no card in slot 1») son del primero.
- **Trampa: una partida mal firmada no se libera.** `Load_Step` deja `fileBuf` a NULL sin `Mem_Free` cuando la firma
  falla (sí lo libera si vale).
- **Plataforma**: libmcrd habla con la BIOS (eventos, tabla B0). Un puerto sustituye las tres capas de abajo por
  archivos y conserva el bloque de 8 KB por partida ([`plataforma.md`](plataforma.md)).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Card_Init` | [`card.c`](../../src/shell/card.c) | arranca libmcrd y borra el estado de tarjeta |
| `Card_Shutdown` | [`card.c`](../../src/shell/card.c) | para libmcrd y suelta el directorio |
| `Card_Command` | [`card.c`](../../src/shell/card.c) | lanza o sigue una orden 0–6 y traduce su resultado |
| `Card_Detect` | [`card.c`](../../src/shell/card.c) | orden de aceptar la tarjeta (lee el directorio si es nueva) |
| `Card_ReadDir` | [`card.c`](../../src/shell/card.c) | lee hasta 15 entradas y reserva una cabecera por archivo |
| `Card_LoadNextHeader` | [`card.c`](../../src/shell/card.c) | lee una cabecera por llamada y, al final, cuenta los bloques |
| `Card_LoadFile` | [`card.c`](../../src/shell/card.c) | lee un archivo entero a un búfer nuevo |
| `Card_SaveFile` | [`card.c`](../../src/shell/card.c) | crea el archivo, monta la cabecera y escribe el bloque |
| `Card_DeleteFile` | [`card.c`](../../src/shell/card.c) | borra un archivo y vuelve a leer el directorio |
| `Card_Format` | [`card.c`](../../src/shell/card.c) | formatea la tarjeta |
| `Card_MapResult` | [`card.c`](../../src/shell/card.c) | resultado de libmcrd a `CARD_*` |
| `Card_TitleToSjis` | [`card.c`](../../src/shell/card.c) | título ASCII a Shift-JIS para la cabecera |
| `Card_TitleFromSjis` | [`card.c`](../../src/shell/card.c) | título de una cabecera a ASCII |
| `Save_Step` | [`save_menu.c`](../../src/shell/save_menu.c) | un paso de la máquina de guardar |
| `SaveMenu_OnCommand` | [`save_menu.c`](../../src/shell/save_menu.c) | elección de línea, preguntas y salida |
| `Save_MakeTitle` | [`save_menu.c`](../../src/shell/save_menu.c) | nombre, título, datos e icono del archivo |
| `Save_BuildList` | [`save_menu.c`](../../src/shell/save_menu.c) | las líneas de la lista desde el directorio |
| `Save_ShowPrompt` | [`save_menu.c`](../../src/shell/save_menu.c) | enseña un aviso y, si toca, la lista o el sí/no |
| `SaveMenu_OnDraw` | [`save_menu.c`](../../src/shell/save_menu.c) | dibuja la lista, el porcentaje y sube a VRAM el icono de la línea actual |
| `Load_Step` | [`load_menu.c`](../../src/shell/load_menu.c) | un paso de la máquina de cargar: lee, comprueba y copia |
| `Load_ApplyGame` | [`load_menu.c`](../../src/shell/load_menu.c) | deja la misión y el nivel guardados listos para lanzar |
| `MemCardStart` | [`game_800768D0.c`](../../src/shell/game_800768D0.c) | eventos de tarjeta y tarea de VSync |
| `MemCardSync` | [`game_800768D0.c`](../../src/shell/game_800768D0.c) | espera o consulta el fin de la orden en curso |
| `MemCardGetDirentry` | [`game_800768D0.c`](../../src/shell/game_800768D0.c) | entradas de directorio que casan con un patrón |
| `MemCardWriteFile` | [`game_800768D0.c`](../../src/shell/game_800768D0.c) | abre un archivo y lanza su escritura |
| `_callback_handler` | [`game_800768D0.c`](../../src/shell/game_800768D0.c) | tarea de VSync: un paso y, al acabar, resultado y callback |
| `_card_start` | [`game_80078CD0.c`](../../src/shell/game_80078CD0.c) | abre y habilita los ocho eventos de tarjeta |
| `_ExitCard` | [`game_8007A1A0.c`](../../src/shell/game_8007A1A0.c) | parche de la tabla B0 de la BIOS (libcard) |

## Para saber más

- research AB2 (libmcrd y la capa `Card_*`), AB4 (tarjeta en las pantallas de guardar y cargar), BA4 (`CardState` y
  `CardEvt`), BQ2 (los nombres de libmcrd de PSY-Q), CG2 (las estáticas de libmcrd y libcard que siguen en conf=baja).
- [`arranque.md`](arranque.md) (`GameOpts` y el progreso), [`menus.md`](menus.md) (cómo corre una pantalla),
  [`shell.md`](shell.md), [`plataforma.md`](plataforma.md).
