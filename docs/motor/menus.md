# Menús y pantallas (SHELL)

## Qué hace

Todo lo que el jugador ve entre partidas es una **pantalla de menú**: el título, la sala de guerra, las misiones, las
opciones, guardar y cargar, la evaluación tras un nivel, las galerías y los vídeos. Cada pantalla es un `Menu` con una
lista de elementos (`MenuItem`): cada uno lleva su rótulo, sus opciones (imágenes), sus modelos 3D o su vídeo. La forma
de cada pantalla no está en el código: la describe un guion `.sst` dentro de `data\global.rsc`, que `Menu_Parse` lee
al arrancar la shell. El código de cada pantalla (`*_menu.c`) pone seis manejadores: entrar, salir, dibujar, leer el
mando, atender la orden y destruir. `Menu_RunFrame` los llama una vez por fotograma. Una pantalla pasa a otra con un
fundido de salida y cambiando `g_pCurMenu`, casi siempre al `link` del elemento elegido.

La base sobre la que corre (memoria, archivos, `.rsc`, gráficos, mandos, modelos, fundidos) está en
[`shell.md`](shell.md). El arranque y el lanzamiento de la partida, en [`arranque.md`](arranque.md). Las pantallas de
vídeo y de tarjeta tienen su documento: [`video.md`](video.md) y [`memory_card.md`](memory_card.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`menu.c`](../../src/shell/menu.c) | crear y liberar nodos (`Menu_New`, `MenuItem_New`…, `Menu_FreeAll`), `Menu_Parse`, `Menu_ResolveLinks`, cargar y dibujar fondo, actores y elementos (`Menu_Load*`, `Menu_Draw*`) |
| [`menu_draw.c`](../../src/shell/menu_draw.c) | los estilos de dibujo de un elemento (`MenuItem_DrawStyle1`…`15`), `MenuImage_Draw`, `MenuModel_Draw`, `ColorPulse_*`, `Menu_SyncSelection`, `Menu_RunFrame` |
| [`screen.c`](../../src/shell/screen.c) | lo común de las pantallas: `Screen_Enter`, `Screen_Leave`, `Screen_Draw`, `Screen_PlaySfx`, los fundidos y `Snd_ApplyOptions` |
| [`inlines.h`](../../src/shell/inlines.h) | listas (`LIST_APPEND`), mando (`PadHit`, `Any`), búsquedas (`FindMenuByName`, `FindItemById`, `FindOptionByTag`), cursor (`Next`, `Prev`, `Left`, `Right`), `Menu_ParseRsc`, `Menu_EnableHandlers`, `PlaySfx` |
| `src/shell/*_menu.c` | las 28 pantallas, una por archivo (tabla de abajo) |
| [`shell.h`](../../src/shell/shell.h) | las estructuras, los registros del guion (`MenuRec*`, `REC_*`) y las órdenes (`CMD_*`) |

## Estructuras principales

Todas en [`shell.h`](../../src/shell/shell.h).

| estructura | para qué | campos clave |
|---|---|---|
| `Menu` (0x84) | una pantalla; están todas en una lista global (`g_pMenuFirst`) | `name[0x1C]`; `cur`/`first`/`last`/`count` (elementos); `pSel`; `firstActor`; `backdrop` (fondo) y `overlay` (primer plano); `table`; `data`; los manejadores `onEnter`, `onLeave`, `onDraw`, `onInput`, `onCommand`, `onDestroy` (y `onUpdate`, que ninguna instala); sus banderas `enterPending`, `leavePending`, `drawOn`, `inputOn`, `commandOn` |
| `MenuItem` (0xBC) | un elemento de la pantalla | `name`, `linkName`/`link` (pantalla a la que lleva), `id` (orden en el guion), `hidden`, `disabled` (el cursor lo salta), `style` (1–15), `label` (rótulo), `option`/`firstOption`/`optionCount` y `pOption`, `curModel`/`pModel`, `firstMovie`/`curMovie` |
| `MenuImage` (0xDC) | una imagen: rótulo u opción | `name`, `tex`, `x`/`y`/`w`/`h`, `hidden`, `disabled`, `prim[2]`, `pulse` (vaivén de color), `depth` (0 a 0x5FF), `index` |
| `MenuModel` (0x140) | un modelo 3D de un elemento | `look[2]`, `variant`, `scale`, `screenX`/`screenY` (0x7FFFFFFF: centro de pantalla), `hidden` |
| `MenuActor` (0x94) | un modelo animado de la escena, con su pista de claves (`ActorTrack`, en [`shell.md`](shell.md)) | `name`, `track`, `otBias` |
| `MenuMovie` (0x60) | un vídeo del fondo | `name`, `lastFrame`, `doubleSpeed` y, desde 0x24, los parámetros de reproducción ([`video.md`](video.md)) |
| `MenuTbl` | tabla de palabras de una pantalla (registro 9); cada pantalla la lee a su manera | `count`, `data` |
| `ScreenData` | cabecera de los datos propios de una pantalla (`Menu.data`) | `sfx` (banco de efectos), `rsc` (el `.rsc` cargado), `menu`, `inputDelay` |

Detrás de `ScreenData` va lo propio de cada pantalla: `LeaveData` (una bandera `leaving`), `TitleData`, `PlayData`,
`GalleryData`, `CalibData`, `ConfigData`, `EvalData`/`PmEvalData`, `SlideData`, `SaveData`/`LoadData`.

Las órdenes que devuelve `onInput` son `CMD_*`: `CMD_LEAVE` (2, aceptar), `CMD_PREV` (3), `CMD_NEXT` (4),
`CMD_RIGHT` (5), `CMD_LEFT` (6), `CMD_EXIT`/`CMD_UP`/`CMD_SELECT` (los tres valen 7), `CMD_DOWN` (8) y `CMD_PRESS`
(10). Algunas pantallas tienen las suyas (`TITLE_TIMEOUT`, `BRIEF_PREV`, `WAR_ASK_NEW`…). Los sonidos comunes son
`SFX_MOVE` (5), `SFX_ACCEPT` (6), `SFX_BACK` (7) y `SFX_DENIED` (0x17).

## Flujo

**Al arrancar la shell** (`Shell_Init`, [`shell_main.c`](../../src/shell/shell_main.c)):

1. `g_pGlobalRsc = Rsc_Load("data\\global.rsc", 0, 1)`: los guiones `.sst` quedan en el búfer fijo.
2. Con `g_MemPoolOn = 1`, las 28 creadoras en este orden: `MovieMenu_Create`, `TitleMenu_Create`, `DevMenu_Create`,
   `GalleryMenu_Create`, `WarMenu_Create`, `PlayMenu_Create`, `UniformMenu_Create`, `OptionMenu_Create`,
   `BriefMenu_Create`, `EnigmaMenu_Create`, `CtrlMenu_Create`, `ConfigMenu_Create`, `MissionMenu_Create`,
   `CalibMenu_Create`, `AudioMenu_Create`, `VideoMenu_Create`, `SecretMenu_Create`, `MultOptMenu_Create`,
   `PNameMenu_Create`, `SaveMenu_Create`, `MedalsMenu_Create`, `EvalMenu_Create`, `CommendMenu_Create`,
   `LoadMenu_Create`, `PmEvalMenu_Create`, `PostMisMenu_Create`, `SlideMenu_Create`, `DwiEmpMenu_Create`. Todo lo que
   reservan sale del bloque lineal de `0x57800` bytes ([`shell.md`](shell.md)).
3. `Menu_ResolveLinks`: cada `linkName` pasa a puntero (`link`). `"_no_link"` deja `link` a NULL.
4. La pantalla de entrada (m_movie_ea, la película de la misión, m_pmeval, m_play o m_title; detalle en
   [`arranque.md`](arranque.md)). Luego `g_pGlobalRsc = 0`: los guiones ya no hacen falta.

Una creadora tiene siempre la misma forma (modelo: `OptionMenu_Create`):

1. `Menu_ParseRsc(guion)`: `Rsc_Find` en `g_pGlobalRsc` y `Menu_Parse`.
2. `FindMenuByName(nombre)` y los seis manejadores.
3. `Menu_SetSoundFn(menu, Screen_PlaySfx)` (el sonido de las claves de sus actores) y `Menu_EnableHandlers`.
4. `Mem_AllocZero` del bloque de datos, con `menu` y `sfx = g_pSfxBank`, a `menu->data`.

`TitleMenu_Create` elige el guion entre `mtitle1.sst` y `mtitle2.sst` por la paridad de `g_TitleCount`
(`g_TitleVariant`). `MovieMenu_Create` da los manejadores de vídeo a todas las pantallas cuyo nombre empieza por
m_movie ([`video.md`](video.md)).

**El guion.** `Menu_Parse(datos, tamaño)` recorre registros. El primer `s32` de cada uno es su tipo (`REC_*`) y de él
sale su tamaño (`MenuRec*`):

| tipo | registro | crea |
|---|---|---|
| 1 `REC_MENU` | `MenuRecMenu` (0x20) | una pantalla nueva; los registros siguientes son suyos |
| 2 `REC_ITEM` | `MenuRecItem` (0x40) | un elemento: nombre, `linkName` y estilo (recortado a 0..0xF) |
| 3 `REC_IMAGE` / 6 `REC_SUB_IMAGE` | `MenuRecImage` (0x48) / `MenuRecSubImage` (0x50) | una imagen del elemento: con `fixed`, su rótulo; si no, una opción más. El 6 recorta un rectángulo de la textura |
| 4 `REC_BOX` | `MenuRecBox` (0x4C) | una caja: se carga, pero nadie la dibuja (research AB1) y ningún `.sst` del disco la trae (comentario de `MenuRecBox`) |
| 5 `REC_BACKDROP` / 0xC `REC_OVERLAY` | solo el tipo (4 bytes) | abren el elemento suelto `Menu.backdrop` o `Menu.overlay`; lo que sigue va a él |
| 7 `REC_MOVIE` | `MenuRecMovie` (0x28) | un vídeo: ruta, `lastFrame`, `doubleSpeed` |
| 8 `REC_MODEL` | `MenuRecModel` (0x118) | un modelo 3D del elemento |
| 9 `REC_TABLE` | `MenuRecTable` (0xC + 4 × n) | la tabla de palabras, copiada a memoria propia |
| 0xA `REC_ACTOR` / 0xB `REC_KEY` | `MenuRecActor` (0x74) / `MenuRecKey` (0x124) | un actor y cada clave de su pista |

Devuelve -3 sin memoria (los `*_New` lo apuntan también en `g_MenuError`), -6 con un tipo desconocido, una segunda
tabla o una clave sin actor, y -8 con un segundo elemento fijo. Nadie mira el valor: `Menu_ParseRsc` y
`TitleMenu_Create` lo descartan, y nadie lee `g_MenuError` (`grep -rn g_MenuError src/shell`).

**Un fotograma** (`Menu_RunFrame`, desde el bucle de `shell_entry`), sobre `g_pCurMenu`:

1. `onEnter` si `enterPending`. Lo normal es `Screen_Enter(datos, "data\\scrN\\x.rsc")`: carga el `.rsc` de la
   pantalla en el búfer fijo, y con él y `g_pGlobalRsc2` las texturas y modelos del fondo (`Menu_LoadBackdrop`), de los
   elementos (`Menu_LoadItems`) y de los actores (`Menu_LoadActors`). Después `Menu_SyncSelection` coloca cursor y
   opciones desde las variables enlazadas, y empieza el fundido de entrada (`g_FadeFrames = 6`, `Fade_StartIn`).
2. `onDraw`, casi siempre `Screen_Draw(datos, 0)`: `Menu_DrawBackdrop`, `Menu_DrawItems`, `Menu_DrawActors` y el
   fundido. El mando se habilita (`g_InputEnabled`) 9 fotogramas después de acabar el fundido (`g_InputDelay` empieza en 8 y
   se habilita cuando la cuenta baja de 0).
3. `onInput`: lee el mando con `PadHit`/`Any` y devuelve una orden (0 si no hay). Suele hacer sonar el efecto.
4. `onCommand(menu, orden)`. Mientras dura un fundido (`!g_Fade.done`) no hace nada. Acabado uno de salida
   (`g_Fade.dir == FADE_OUT`), pone `leavePending = 1` y elige la pantalla siguiente (`g_pCurMenu`). Si no, atiende la
   orden: mover el cursor (`Next`/`Prev`), cambiar la opción (`Left`/`Right`) o salir con `Fade_StartOut`.
5. `onLeave` si `leavePending`. Lo normal es `Screen_Leave`: libera lo cargado y deja `enterPending = 1` para la
   próxima vez. `Menu_RunFrame` borra la VRAM de pantalla y cierra él mismo el fotograma.

Así, cambiar de pantalla lleva varios fotogramas: la orden arranca el fundido de salida, al acabarlo `onCommand`
cambia `g_pCurMenu` y suelta la pantalla vieja, y en el fotograma siguiente entra la nueva. Una pantalla no se destruye
al salir: sus nodos viven hasta `Shell_Exit` (`Menu_FreeAll`). Solo se sueltan sus texturas y modelos.

**Opciones enlazadas.** Un `MenuItem.pOption` apunta a una variable: `Left`/`Right` escriben en ella el `index` de la
opción nueva, y `Menu_SyncSelection` la lee al entrar. Así una fila de opciones es un campo de `GameOpts` (research
AB1): `AudioMenu_Create` enlaza `sfxVolume`, `musicVolume`, `sfxStatus` y `ambienceOnly`; `Ctrl_BindItems`, las de
mando de cada jugador; `VideoMenu_Create`, `videoShake`, `videoFlash` y `videoCamera`; `MultOptMenu_Create`,
`g_MultLimit`, `g_MultWeapons` y `g_MultStage`. `Menu.pSel` hace lo mismo con el elemento elegido (`ConfigMenu_OnEnter`,
`Dev_SetPage`).

### Las 28 pantallas

Guion: `global\script\<guion>.sst`; recurso de la pantalla: `data\scr1\` o `data\scr2\` (los de `scr3` se cargan por
página). "Enlace" es el `link` del elemento elegido; los enlaces de cada guion están en `GLOBAL.RSC`, no en el código.

| archivo | pantalla (guion) | qué muestra | adónde lleva (código) |
|---|---|---|---|
| [`movie_menu.c`](../../src/shell/movie_menu.c) | las 24 `m_movie_*` (`mcinema`) | un vídeo | ver [`video.md`](video.md) |
| [`title_menu.c`](../../src/shell/title_menu.c) | m_title (`mtitle1` o `mtitle2`) | título con dos actores; `Title_EnableItems` habilita sus 7 elementos con una fila de 7 palabras de la tabla (`g_TitleItemSet`) | elementos 0 y 1: m_movie_bN (nivel 0 de la misión) o m_brief, con `Game_SetLaunch(LAUNCH_MISSION)`; 3: el vídeo de la misión en curso y vuelta; 32 s quieto: m_movie_demo; otros: enlace |
| [`war_menu.c`](../../src/shell/war_menu.c) | m_war (`mwar`) | sala de guerra | partida nueva (elemento 4: `Opts_NewGame`, `LAUNCH_MISSION`, m_movie_bN), guardar sin nombre (elemento 3: m_pname), triángulo m_title, enlace |
| [`mission_menu.c`](../../src/shell/mission_menu.c) | m_mission (`mmission`) | elegir misión y nivel | m_movie_bN o m_brief, con `LAUNCH_MISSION` |
| [`brief_menu.c`](../../src/shell/brief_menu.c) | m_brief (`mbrief`) | informe de misión en 3 páginas, imágenes `mbrief\mN\lM\…` (`Brief_SetImages`) | aceptar: `g_ShellDone` (arranca el nivel); triángulo en la primera página: enlace |
| [`post_mis_menu.c`](../../src/shell/post_mis_menu.c) | m_postmis (`mpostmis`) | fin de misión | repetir (m_movie_bN en el primer nivel, si no m_brief) o continuar (m_brief), con `LAUNCH_MISSION`; abandonar: m_title; guardar (m_pname sin nombre, si no el enlace, con `g_SaveFromMission`) |
| [`pm_eval_menu.c`](../../src/shell/pm_eval_menu.c) | m_pmeval (`mpmeval`) | valoración tras la misión | m_title, el vídeo de la medalla nueva (`g_MovieReturn`) o enlace |
| [`eval_menu.c`](../../src/shell/eval_menu.c) | m_eval (`meval`) | estadísticas de la partida | m_title o enlace |
| [`commend_menu.c`](../../src/shell/commend_menu.c) | m_commend (`mcommend`) | condecoraciones: medallas o estadísticas | m_war o enlace |
| [`medals_menu.c`](../../src/shell/medals_menu.c) | m_medals (`mmedals`) | las 11 medallas (research BN1) | m_title o enlace |
| [`pname_menu.c`](../../src/shell/pname_menu.c) | m_pname (`mpname`) | teclado para el nombre | triángulo: m_postmis o m_war; aceptado: enlace |
| [`save_menu.c`](../../src/shell/save_menu.c) | m_save (`msave`) | guardar ([`memory_card.md`](memory_card.md)) | m_postmis tras una misión, si no enlace |
| [`load_menu.c`](../../src/shell/load_menu.c) | m_load (`mload`) | cargar ([`memory_card.md`](memory_card.md)) | m_title tras cargar, si no enlace |
| [`play_menu.c`](../../src/shell/play_menu.c) | m_play (`mplay`) | dos jugadores | empezar: `g_ShellDone` y `LAUNCH_MULTI`; enlace |
| [`uniform_menu.c`](../../src/shell/uniform_menu.c) | m_uniform (`munif`) | personaje de cada jugador | enlace, al volver o con los dos fijados |
| [`mult_opt_menu.c`](../../src/shell/mult_opt_menu.c) | m_multopt (`mmultopt`) | opciones de dos jugadores | m_title o enlace |
| [`option_menu.c`](../../src/shell/option_menu.c) | m_option (`moption`) | opciones | m_title o enlace |
| [`audio_menu.c`](../../src/shell/audio_menu.c) | m_audio (`maudio`) | sonido | enlace |
| [`video_menu.c`](../../src/shell/video_menu.c) | m_video (`mvideo`) | opciones de imagen | m_title o enlace |
| [`ctrl_menu.c`](../../src/shell/ctrl_menu.c) | m_ctrl (`mctrl`) | opciones de mando | enlace |
| [`config_menu.c`](../../src/shell/config_menu.c) | m_config (`mconfig`) | disposición de botones | enlace |
| [`calib_menu.c`](../../src/shell/calib_menu.c) | m_calib (`mcalib`) | calibrado del analógico | enlace |
| [`secret_menu.c`](../../src/shell/secret_menu.c) | m_secret (`msecret`) | trucos conseguidos | m_title o enlace |
| [`enigma_menu.c`](../../src/shell/enigma_menu.c) | m_enigma (`menigma`) | contraseñas (`Code_*`) | m_dwiemp con `g_EnigmaBonus`, si no enlace |
| [`gallery_menu.c`](../../src/shell/gallery_menu.c) | m_gallery (`mgal`) | galería | elemento 1: m_movie_gN, m_movie_moh_medal o m_movie_mov_medal; m_title; enlace |
| [`slide_menu.c`](../../src/shell/slide_menu.c) | m_slide (`mslide`) | diapositivas, `data\scr3\mslide\mN\M.rsc` | m_gallery |
| [`dwi_emp_menu.c`](../../src/shell/dwi_emp_menu.c) | m_dwiemp (`mdwiemp`) | páginas de créditos, `data\scr3\…\N\M.rsc` | m_title |
| [`dev_menu.c`](../../src/shell/dev_menu.c) | m_dev (`mdev`) | menú de pruebas (misión, nivel, `LAUNCH_3`) | `g_ShellDone` o m_title |

Dos pantallas no se alcanzan:

- m_dev: el título solo va a ella con la orden `TITLE_TO_DEV`, y `TitleMenu_OnInput` no la devuelve (comentario de
  `TitleMenu_OnCommand`; `grep -rn TITLE_TO_DEV src/shell` da solo la constante, esa comparación y un comentario).
- m_video: `OptionMenu_OnEnter` oculta y deshabilita el elemento m_option_video (`s_OptionEnter_Item`), el único
  que lleva a ella según `moption.sst`.

## Datos del disco

- **Guiones** `global\script\*.sst`, dentro de `data\global.rsc`: registros `MenuRec*` seguidos, sin cabecera (tabla de
  arriba). Los nombres de pantalla, elemento, imagen y modelo son cadenas fijas de 0x1C bytes.
- **Recurso de la pantalla** `data\scr1\…` o `data\scr2\…`: un `.rsc` ([`shell.md`](shell.md), «Datos del disco») con
  las TIM y los modelos que nombran los registros. `MenuImage_Load` y `MenuModel_Load` los buscan por nombre en el
  `.rsc` de la pantalla o, con `altRsc`, en `g_pGlobalRsc2` (`data\global2.rsc`). El nombre `"NULL"` no carga nada.
- **Páginas**: el informe (`data\scr2\mbrief\mN\M.rsc`), las diapositivas y los créditos (`data\scr3\…`) cargan un
  `.rsc` por página con `Rsc_Load`.

Cómo se reubican los punteros de un `.rsc` en el sitio, y por qué no vale en 64 bits, está en
[`plataforma.md`](plataforma.md#suposiciones-de-formato), «Suposiciones de formato». En los guiones, el único puntero
es `MenuRecTable.data`, que `Menu_Parse` escribe en el propio registro (`rec->data = rec + 1`).

## Ganchos para modificar

- **Cambiar un menú sin tocar código**: el guion. Reordenar elementos, cambiar un `linkName`, mover una imagen (`x`,
  `y`, `depth`) o cambiar su color (`from`, `to`, `pulsePeriod`) es editar `global.rsc`. Cuidado: el código busca
  muchos elementos por `id`, que es su orden en el guion (`FindItemById`), y otros por nombre (`FindItemByName`).
  Reordenar puede cambiar qué fila es cuál.
- **Añadir una opción a una fila**: un registro 3 o 6 más detrás del elemento. Si la fila está enlazada (`pOption`), el
  valor del campo de `GameOpts` es el `index` de la opción, y `Menu_SyncSelection` lo recorta a `optionCount - 1`.
  El código que lee ese campo tiene que entender el valor nuevo.
- **Añadir una pantalla**: un guion nuevo en `global.rsc`, un `*_menu.c` con su creadora (copia de `OptionMenu_Create`)
  y su llamada en `Shell_Init`, entre `g_MemPoolOn = 1` y `g_MemPoolOn = 0`, para que reserve del bloque lineal. Se
  llega a ella con un `linkName` en otro guion o con `SetCurMenu(FindMenuByName("m_x"))` en un `onCommand`.
- **Añadir una orden**: un valor nuevo que devuelva `onInput` y su rama en `onCommand`. Cuidado: `CMD_EXIT`, `CMD_UP` y
  `CMD_SELECT` valen 7, y cada pantalla define las suyas sobre los mismos números (`shell.h`).
- **Trampa: estilo 0.** Las 27 pantallas que dibujan elementos llaman a `Screen_Draw(…, 0)`: cada elemento con su
  `style` (`grep -n 'Screen_Draw(' src/shell/*_menu.c`). Un elemento de estilo 0 cae en el `default` de
  `Menu_DrawItems`, que devuelve -10 y deja sin dibujar ese elemento y los que le siguen. Solo los vídeos usan estilo
  0, y no pasan por `Menu_DrawItems`.
- **Trampa: enlace roto.** Un `linkName` que no existe deja `link` a NULL (`Menu_ResolveLinks` no avisa), y
  `g_pCurMenu = menu->cur->link` pone una pantalla nula que `Menu_RunFrame` lee sin comprobar. Igual con
  `FindMenuByName` de un nombre que no está. Si dos pantallas se llaman igual, `Menu_ResolveLinks` enlaza la última
  de la lista y `FindMenuByName`, la primera.
- **Trampa: memoria.** El bloque lineal (`0x57800`) solo reparte durante las creadoras. Si se agota, `Mem_AllocZero`
  devuelve NULL, `Menu_Parse` acaba con -3 y la pantalla queda a medias. El `.rsc` de una pantalla tiene que caber en
  el búfer fijo de `0x83400` bytes, y lo que se carga de él dura lo que la pantalla ([`shell.md`](shell.md), «Ganchos
  para modificar»; heap en [`memoria.md`](memoria.md)).
- **Trampa: `Menu_ParseRsc`.** Si el guion no está en `global.rsc`, `Rsc_Find` devuelve NULL y el índice con que se lee
  el tamaño queda sin inicializar.
- **Profundidad**: `MenuImage.depth` va de 0 a 0x5FF (las 0x600 entradas de la tabla de ordenación; `MenuImage_Draw`
  lo recorta).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Menu_Parse` | [`menu.c`](../../src/shell/menu.c) | lee un guion `.sst` y crea la pantalla con todo lo que lleva |
| `Menu_ResolveLinks` | [`menu.c`](../../src/shell/menu.c) | cambia cada `linkName` por su pantalla |
| `Menu_New` | [`menu.c`](../../src/shell/menu.c) | reserva una pantalla y la añade a la lista global |
| `MenuItem_New` | [`menu.c`](../../src/shell/menu.c) | reserva un elemento y lo añade a su pantalla |
| `Menu_FreeAll` | [`menu.c`](../../src/shell/menu.c) | destruye todas las pantallas (desde `Shell_Exit`) |
| `Menu_LoadItems` | [`menu.c`](../../src/shell/menu.c) | carga texturas y modelos de los elementos desde los `.rsc` |
| `Menu_UnloadItems` | [`menu.c`](../../src/shell/menu.c) | los suelta |
| `Menu_LoadBackdrop` | [`menu.c`](../../src/shell/menu.c) | carga el fondo y el primer plano |
| `Menu_LoadActors` | [`menu.c`](../../src/shell/menu.c) | carga los modelos de los actores y prepara sus pistas |
| `MenuImage_Load` | [`menu.c`](../../src/shell/menu.c) | la TIM de una imagen desde el `.rsc` de la pantalla o el global |
| `MenuModel_Load` | [`menu.c`](../../src/shell/menu.c) | el modelo y las texturas de un `MenuModel` |
| `Menu_DrawBackdrop` | [`menu.c`](../../src/shell/menu.c) | dibuja primer plano y fondo, o reproduce el vídeo del fondo |
| `Menu_DrawItems` | [`menu.c`](../../src/shell/menu.c) | dibuja cada elemento visible con su estilo |
| `Menu_DrawActors` | [`menu.c`](../../src/shell/menu.c) | avanza y dibuja los actores |
| `MenuItem_DrawStyle1` | [`menu_draw.c`](../../src/shell/menu_draw.c) | estilos 1, 4 y 7: rótulo, opción actual y modelos (los otros estilos, en el mismo archivo) |
| `MenuImage_Draw` | [`menu_draw.c`](../../src/shell/menu_draw.c) | una imagen como `POLY_FT4` en la tabla de ordenación |
| `MenuModel_Draw` | [`menu_draw.c`](../../src/shell/menu_draw.c) | el modelo de un elemento |
| `ColorPulse_Step` | [`menu_draw.c`](../../src/shell/menu_draw.c) | un paso del vaivén de color |
| `Menu_SyncSelection` | [`menu_draw.c`](../../src/shell/menu_draw.c) | cursor, opción y modelo desde las variables enlazadas |
| `Menu_RunFrame` | [`menu_draw.c`](../../src/shell/menu_draw.c) | un fotograma de la pantalla actual |
| `Screen_Enter` | [`screen.c`](../../src/shell/screen.c) | entrada común: `.rsc`, carga y fundido de entrada |
| `Screen_Leave` | [`screen.c`](../../src/shell/screen.c) | salida común: suelta lo cargado |
| `Screen_Draw` | [`screen.c`](../../src/shell/screen.c) | dibujo común y espera del mando tras el fundido |
| `Screen_PlaySfx` | [`screen.c`](../../src/shell/screen.c) | efecto de sonido de la pantalla (también de las claves de actor) |
| `Fade_StartOut` | [`screen.c`](../../src/shell/screen.c) | empieza el fundido de salida que cierra una pantalla |
| `OptionMenu_Create` | [`option_menu.c`](../../src/shell/option_menu.c) | creadora modelo de una pantalla |
| `OptionMenu_OnCommand` | [`option_menu.c`](../../src/shell/option_menu.c) | `onCommand` modelo: fundido, `leaving`, enlace |
| `TitleMenu_OnCommand` | [`title_menu.c`](../../src/shell/title_menu.c) | órdenes del título, sonidos de fondo y lanzamiento |
| `Title_EnableItems` | [`title_menu.c`](../../src/shell/title_menu.c) | qué elementos del título están habilitados |
| `Brief_SetImages` | [`brief_menu.c`](../../src/shell/brief_menu.c) | nombres de las imágenes del informe por misión y nivel |
| `GalleryMenu_OnCommand` | [`gallery_menu.c`](../../src/shell/gallery_menu.c) | vídeos y diapositivas de la galería |
| `PostMisMenu_OnCommand` | [`post_mis_menu.c`](../../src/shell/post_mis_menu.c) | continuar, repetir, salir o guardar tras la misión |
| `Ctrl_BindItems` | [`ctrl_menu.c`](../../src/shell/ctrl_menu.c) | enlaza las filas de mando con las opciones de un jugador |

## Para saber más

- research AB1 (constructora y ciclo de una pantalla), AB3 (mapa de SHELL), AB6 (`LeaveData` y restos de pantalla),
  BE14 (`Next`/`Prev`), BN1 (medallas), BB6 (la galería), CG1 (campos de los registros sin uso).
- [`shell.md`](shell.md) (base, modelos, fundidos), [`arranque.md`](arranque.md) (pantalla de entrada, lanzamiento y
  progreso), [`video.md`](video.md), [`memory_card.md`](memory_card.md), [`sonido.md`](sonido.md),
  [`plataforma.md`](plataforma.md) y [`memoria.md`](memoria.md).
