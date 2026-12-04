# Vídeo (SHELL)

## Qué hace

Los vídeos del juego son archivos `.STR` del CD: los logotipos al encender (EA, DreamWorks Interactive, Medal of Honor),
los créditos, la demostración que sale si nadie toca el título, el vídeo que abre cada misión, el que la cierra y los
de las dos medallas mayores. Solo la shell los reproduce. Cada vídeo es una pantalla de menú más (m_movie_*): al entrar
en ella, su `onDraw` reproduce el vídeo entero sin volver al bucle de la shell, y después su `onCommand` elige la
pantalla siguiente. Mientras tanto, el reproductor lee el CD en streaming (libcd), descomprime cada fotograma con el
MDEC (libpress) por franjas verticales de 16 píxeles y lo sube a VRAM con dos búferes de pantalla. Cualquier botón de
acción lo corta.

`grep -rln 'DecDCT\|Movie_' src/level src/level2p src/main` no da nada: LEVEL, LEVEL2P y el SLUS no tienen vídeo.

## Archivos

| archivo | qué hay |
|---|---|
| [`movie_menu.c`](../../src/shell/movie_menu.c) | las pantallas de vídeo: `MovieMenu_Create`, `MovieMenu_OnEnter` (marco), `MovieMenu_OnDraw` (parámetros y reproducción), `MovieMenu_OnCommand` (pantalla siguiente), `Movie_DrawBorder`, `Movie_PollSkip` |
| [`movie.c`](../../src/shell/movie.c) | el reproductor: `Movie_PlayFile`, `Movie_Play`, `Movie_Init`, `Movie_Shutdown`, `Movie_StartStream`, `Movie_NextFrame`, `Movie_DecodeFrame`, `Movie_WaitFrame`, el callback `Movie_OnDecoded` y `Movie_SetBuffers`/`Movie_ResetAudio` |
| [`game_800786F8.c`](../../src/shell/game_800786F8.c) | libpress (PSY-Q): `DecDCTReset`, `DecDCTin`, `DecDCTout`, `DecDCToutCallback` y el acceso al MDEC (`MDEC_reset`, `MDEC_in`, `MDEC_out`, `MDEC_in_sync`, `MDEC_out_sync`, `MDEC_status`, `MDEC_timeout`) |
| [`menu.c`](../../src/shell/menu.c) | `Menu_SetMovieParams` y `Menu_DrawBackdrop`, que lanza el vídeo del fondo de una pantalla |

`DecDCTvlc` y `DecDCTvlcSize` (libpress) están en el SDK de SHELL; `StSetRing`, `StGetNext`, `StFreeRing` y `DsRead2`
(libcd, libds), en el del SLUS. No se decompilan.

## Estructuras principales

Todas en [`shell.h`](../../src/shell/shell.h).

| estructura | para qué | campos clave |
|---|---|---|
| `MenuMovie` (0x60) | un vídeo del fondo de una pantalla, del registro 7 de su guion | `name` (ruta), `lastFrame`, `doubleSpeed`; desde 0x24, una copia de los parámetros (`rgb24`, `screenW`, `x`, `y`, `frameW`, `frameH`, `vlcSize`, `volume`, `pollCb`, `keep`, `keepX`, `keepY`) |
| `MovieParams` (`g_MovieParams`, 0x28) | los parámetros del vídeo que se va a reproducir | `rgb24`, `clear`, `screenW`, `x`/`y`, `frameW`/`frameH`, `lastFrame`, `vlcSize`, `volume`, `pollCb` (si devuelve 2, se corta), `keep`/`keepX`/`keepY` (copiar el último fotograma) |
| `MovieState` (`g_Movie`, 0x74) | el estado del reproductor; el callback del MDEC toca varios campos (`volatile`, research AY4) | `frameW`/`frameH`, `lastFrame`, `frameCount`, `dest[2]` (el rectángulo del vídeo en cada búfer), `slice` (la franja que se sube), `done`, `frameReady`, `dispIdx`, `vlcIdx`, `imgIdx`, `vlcBuf[2]`, `imgBuf[2]`, `disp[2]` |
| `StHEADER` | la cabecera de cada sector de vídeo del `.STR` (formato de libcd) | `frameCount`, `nSectors`, `frameSize`, `width`, `height` |

Globales sueltas: `g_MovieVlcLent[2]` (búferes prestados por `Movie_SetBuffers`), `g_MovieBuf` (el anillo de
streaming), `g_MovieFrameCb` (se llama tras cada fotograma: el marco), `g_MovieVolume`, `g_MovieDoubleSpeed`,
`g_MovieCdVol` (volumen del CD antes del vídeo), `g_MovieSkipped`, `g_MovieError`. Y las que dicen de dónde se vino,
para elegir la pantalla siguiente: `g_MovieFromTitle`, `g_MovieAfterMission`, `g_MovieFromGallery`, `g_MovieReturn`.

## Flujo

**Al crear las pantallas.** `MovieMenu_Create` es la primera creadora de `Shell_Init`: lee `mcinema.sst` y da a cada
pantalla cuyo nombre empieza por `"m_movie"` (`s_MovieId`, los 7 primeros caracteres) los manejadores de vídeo, sin
`onInput`, y un bloque de datos de una palabra (`g_pSfxBank`). Como es la primera, solo encuentra las de su guion.

**Un vídeo, dentro de un solo fotograma de la shell** (`Menu_RunFrame`):

1. `MovieMenu_OnEnter`: si la pantalla es m_movie_moh_medal, m_movie_mov_medal o empieza por `"m_movie_b"`, carga
   `data\scr3\mframe.rsc` y sus cuatro TIM del marco (`MenuImage_Load`). Así quedan en la VRAM, en la posición que trae
   cada TIM, y la textura se suelta enseguida. Con marco, `g_MovieFrameCb = Movie_DrawBorder`; sin él, NULL. Siempre
   `Movie_SetBuffers(g_FileBuffer, g_FileBuffer + 0x40000)`: los dos búferes de VLC son el búfer fijo de archivos.
2. `MovieMenu_OnDraw`: 320 × 240, 16 bits, `vlcSize` 0x20400, `pollCb = Movie_PollSkip`. Pasa esos parámetros a los
   vídeos del fondo (`Menu_SetMovieParams`), mezcla el audio del CD en mono o estéreo según `sfxStatus`
   (`Snd_SetCdMix`, [`sonido.md`](sonido.md)), pone `g_MovieVolume = 0x7F` y llama a `Menu_DrawBackdrop`.
3. `Menu_DrawBackdrop` ve un `curMovie` en el fondo: copia sus parámetros a `g_MovieParams`, pone `lastFrame` (el del
   guion) y `g_MovieDoubleSpeed` (`doubleSpeed` del guion) y llama a `Movie_PlayFile(name)`, que forma `"\\%s;1"` en
   mayúsculas y llama a `Movie_Play`. Al volver, libera los búferes propios (no los prestados).
4. `MovieMenu_OnCommand` (en el mismo `Menu_RunFrame`, porque `commandOn` sigue a 1): restaura el volumen del CD
   (`g_MovieCdVol`), elige la pantalla siguiente (abajo) y pone `leavePending`.
5. `MovieMenu_OnLeave`: `Gfx_SetMode(2, 1, 0, 0, 0)` devuelve el modo de los menús (512 × 240).

**`Movie_Play(params, nombre)`**:

1. `CdSearchFile`. Si falla, vuelve a buscar `\LEVEL.BIN;1`, pone `g_MovieError = -3` y devuelve 3.
2. `Movie_Init`: borra la VRAM de pantalla (0x200 × 0x1E0) y prepara dos `DISPENV` de `screenW` × 240 (en y 0xF0 y en
   y 0). Toma los búferes de VLC prestados o hace `malloc(vlcSize)`, y reserva dos de franja (`frameH * 32` bytes, o
   `* 48` en 24 bits). `DecDCTReset(0)`, `DecDCToutCallback(Movie_OnDecoded)`, `g_MovieBuf = malloc(0x10000)` y
   `StSetRing(g_MovieBuf, 0x20)`. Guarda el volumen del CD y pone `g_MovieVolume`.
3. `Movie_StartStream`: coloca el lector (`DsControl(0x15)`) y arranca `DsRead2` en modo 0x1C0 (doble velocidad) o
   0x140, hasta 5 intentos de cada cosa.
4. El primer fotograma (`Movie_NextFrame`, hasta 5 intentos) y su VLC (`Movie_DecodeFrame`).
5. Bucle, hasta `done` o un error:
   - `DecDCTin(vlcBuf, Movie_DctMode())` y `DecDCTout(imgBuf, Movie_SliceSize())`: el MDEC empieza la primera franja;
   - `Movie_NextFrame` y `Movie_DecodeFrame`: mientras, el VLC del fotograma siguiente al otro búfer (`DecDCTvlc`) y
     el sector se suelta del anillo (`StFreeRing`);
   - `pollCb()`; si devuelve 2, silencia el CD y sale;
   - `Movie_WaitFrame`: espera `frameReady` y cambia de búfer;
   - `g_MovieFrameCb` con el rectángulo del búfer recién acabado, `DrawSync`, `VSync(0)` y `PutDispEnv` de ese
     búfer.
6. `Movie_Shutdown` (`StUnSetRing`, para el CD, quita el callback y restaura el volumen) y, con `keep`, la copia del
   último fotograma. Devuelve 1 si acabó solo.

**Por interrupción** (fin de DMA del MDEC), `Movie_OnDecoded`: `LoadImage` de la franja (16 píxeles de ancho, alto
del vídeo) en el búfer que no se ve, cambia `imgIdx` y pide la franja siguiente con `DecDCTout`; tras la última, pone
`frameReady`.

**Cuándo acaba.** `Movie_NextFrame` pone `done` si el fotograma pasa de `lastFrame`, si su número es menor que el
esperado (el `.STR` volvió al principio) o si su ancho o alto no son `frameW`/`frameH`. También acaba si 5 lecturas
seguidas no dan fotograma (cada espera son hasta 0x800000 vueltas) o si `pollCb` devuelve 2. `Movie_PollSkip`
devuelve 2 con Start (y pone `g_MovieSkipped`) o con triángulo, X, cuadrado o círculo (sin ponerlo).

**La pantalla siguiente** (`MovieMenu_OnCommand`), en este orden:

1. Saltado con Start uno de los tres del encendido (m_movie_ea, m_movie_dwi, m_movie_moh): m_title.
2. Un vídeo de misión (elemento m_i_bN, `Movie_HasBriefItem`) lanzado desde la opción 3 del título
   (`g_MovieFromTitle`): m_title.
3. Uno de final (elemento m_i_gN, `Movie_HasGalleryItem`) tras una misión (`g_MovieAfterMission`, que pone
   `Shell_Init`): m_pmeval.
4. `g_MovieReturn` 1 o 2 (la medalla de la valoración) sin venir de la galería: m_postmis. Con 3 (las dos medallas):
   m_movie_mov_medal, y `g_MovieReturn` pasa a 2.
5. Si no, el `link` de su elemento, que pone `mcinema.sst`.

## Datos del disco

- **Las pantallas**: `global\script\mcinema.sst` (en `data\global.rsc`) define las 24 m_movie_*, cada una con un
  elemento y, en su fondo, un registro 7 (`MenuRecMovie`: ruta de hasta 0x1C bytes, `lastFrame` y `doubleSpeed`).
- **El marco**: `data\scr3\mframe.rsc`, cuatro TIM (`mframe\l.tim`, `r`, `t`, `b`). `Movie_DrawBorder` copia con
  `MoveImage` desde x 0x200 de la VRAM: arriba 0x140 × 0x27, abajo 0x140 × 0x20 en la línea 0xD0, izquierda 0x31 ×
  0xA9 y derecha 0x2D × 0xA9 en la columna 0x113 del vídeo.
- **Los `.STR`**: sectores de vídeo con una `StHEADER` cada uno, que lee libcd en el anillo, y el audio, que el CD
  reproduce por su cuenta (`DsRead2` con `CdlModeRT`, comentario de `Movie_StartStream`). Las rutas salen del guion.

Lo que traen `mcinema.sst` y el directorio `MOVIE\` del disco (research CI1: los registros, con
los tamaños de `MenuRec*`, leídos de `DATA/GLOBAL.RSC`; los `.STR`, con la `StHEADER` de su primer sector de vídeo, de
`MOVIE/`; los dos con guiones del repositorio original):

| pantallas | archivo | `lastFrame` | doble velocidad | enlace en el guion |
|---|---|---|---|---|
| m_movie_ea → m_movie_dwi → m_movie_moh | `movie\intro\ea_logo.str`, `dwi.str`, `medal.str` | 57, 223, 1117 | sí | la siguiente; la última, m_title |
| m_movie_credit | `movie\intro\credits.str` | 3718 | sí | m_option |
| m_movie_demo | `movie\intro\demo1.str` | 1063 | sí | m_title |
| m_movie_demo2 | `movie\intro\demo2.str` | 537 | sí | m_title |
| m_movie_moh_medal, m_movie_mov_medal | `movie\intro\honor.str`, `valor.str` | 428, 807 | no | m_gallery |
| m_movie_b1 … m_movie_b8 | `movie\ingame\brief\m1b.str` … `m7b.str` (b8 repite `m7b.str`) | 526 a 1137 | no | m_brief |
| m_movie_g1 … m_movie_g8 | `movie\ingame\gal\m1g.str` … `m8g.str` | 478 a 643 | sí | m_gallery |

Todos los `.STR` del disco son de 320 × 240, lo que pide `MovieMenu_OnDraw`. `DEMO2.STR` no está en el disco, y nada
lleva a m_movie_demo2: el título va siempre a m_movie_demo (`TitleMenu_OnCommand`) y `grep -rl demo2 src/shell
asm/shell` no da nada.

## Ganchos para modificar

- **Cambiar un vídeo**: su registro 7 en `mcinema.sst` (ruta, último fotograma, velocidad) o el `.STR` mismo. El
  vídeo nuevo tiene que ser de 320 × 240: con otro tamaño, `Movie_NextFrame` lo da por acabado en el primer fotograma.
  `lastFrame` manda sobre la duración (el de `MovieMenu_OnDraw`, 0x7FFFFFFF, lo pisa `Menu_DrawBackdrop`).
- **Añadir un vídeo**: una pantalla nueva en `mcinema.sst` cuyo nombre empiece por m_movie, con un elemento cuyo
  `linkName` diga adónde ir después, y llegar a ella con un enlace o `SetCurMenu(FindMenuByName(…))`. Si el nombre
  empieza por m_movie_b, lleva marco. Las reglas de `MovieMenu_OnCommand` miran nombres de elemento (m_i_bN,
  m_i_gN) y de pantalla: un vídeo con otros nombres solo sigue su enlace.
- **Un vídeo que falta no rompe nada**: `Movie_Play` devuelve 3, `Menu_DrawBackdrop` -9 y `MovieMenu_OnCommand` pasa a
  la pantalla siguiente igual. Si falla ya pasado `Movie_Init` (la lectura no arranca, o cinco fotogramas seguidos sin
  datos), `Movie_PlayFile` vuelve sin liberar los búferes de `malloc`.
- **Trampa: memoria.** Los dos búferes de VLC son el búfer fijo de archivos (`0x83400` bytes): el primero desde el
  principio y el segundo desde `+0x40000`, de `vlcSize` 0x20400 cada uno ([`shell.md`](shell.md)). Encoger ese búfer o
  subir `vlcSize` por encima de 0x40000 los solapa. Además se reservan con `malloc` el anillo (0x10000) y dos franjas
  (240 × 32 = 7680 bytes cada una); heap en [`memoria.md`](memoria.md).
- **Trampa: 24 bits.** `rgb24` existe en los parámetros, pero `MovieMenu_OnDraw` lo pone a 0 y `Movie_Width` devuelve
  el mismo ancho en las dos ramas (comentario de la función), así que el camino de 24 bits no está acabado.
- **Volumen**: el `volume` de los parámetros no llega al CD. `Movie_Init` lo pisa con `g_MovieVolume` (0x7F). Cambiar
  el volumen de los vídeos es cambiar ese 0x7F en `MovieMenu_OnDraw`.
- **Sin uso**: `Movie_FadeVolume` (bajar el volumen al cortar) no se alcanza, porque el `vol` de `Movie_Play` vale
  siempre 0. `MovieParams.clear` no lo pone nadie en SHELL (comentario del campo), pero tampoco vale 0:
  `MovieMenu_OnDraw` no escribe ese campo de su `MovieParams` en la pila (su asm guarda en todos los demás), y
  `Menu_SetMovieParams` copia lo que haya. `Movie_Init` borra la pantalla (`Movie_ClearScreen`) si no es 0.
- **Plataforma**: libpress y libcd son la frontera. Un puerto sustituye `Movie_Play` por un decodificador de STR o
  vídeos en otro formato ([`plataforma.md`](plataforma.md)).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `MovieMenu_Create` | [`movie_menu.c`](../../src/shell/movie_menu.c) | da los manejadores de vídeo a las pantallas `m_movie*` |
| `MovieMenu_OnEnter` | [`movie_menu.c`](../../src/shell/movie_menu.c) | marco a la VRAM y búferes de VLC prestados |
| `MovieMenu_OnDraw` | [`movie_menu.c`](../../src/shell/movie_menu.c) | parámetros, mezcla del CD y reproducción del vídeo entero |
| `MovieMenu_OnCommand` | [`movie_menu.c`](../../src/shell/movie_menu.c) | restaura el volumen y elige la pantalla siguiente |
| `MovieMenu_OnLeave` | [`movie_menu.c`](../../src/shell/movie_menu.c) | vuelve al modo de vídeo de los menús |
| `Movie_HasBriefItem` | [`movie_menu.c`](../../src/shell/movie_menu.c) | si la pantalla es un vídeo de misión (`m_i_b1`…`m_i_b8`) |
| `Movie_HasGalleryItem` | [`movie_menu.c`](../../src/shell/movie_menu.c) | si es uno de final de misión (`m_i_g1`…`m_i_g8`) |
| `Movie_DrawBorder` | [`movie_menu.c`](../../src/shell/movie_menu.c) | copia las cuatro piezas del marco sobre el fotograma |
| `Movie_PollSkip` | [`movie_menu.c`](../../src/shell/movie_menu.c) | lee el mando; 2 para cortar el vídeo |
| `Menu_SetMovieParams` | [`menu.c`](../../src/shell/menu.c) | parámetros (o los de por defecto) a los vídeos del fondo |
| `Menu_DrawBackdrop` | [`menu.c`](../../src/shell/menu.c) | con vídeo en el fondo, lo reproduce |
| `Movie_PlayFile` | [`movie.c`](../../src/shell/movie.c) | nombre del CD y `Movie_Play`; luego libera búferes |
| `Movie_Play` | [`movie.c`](../../src/shell/movie.c) | el bucle de reproducción entero |
| `Movie_Init` | [`movie.c`](../../src/shell/movie.c) | pantallas, búferes, MDEC, anillo y volumen |
| `Movie_Shutdown` | [`movie.c`](../../src/shell/movie.c) | para streaming y MDEC y restaura el volumen |
| `Movie_StartStream` | [`movie.c`](../../src/shell/movie.c) | coloca el lector y arranca la lectura en streaming |
| `Movie_NextFrame` | [`movie.c`](../../src/shell/movie.c) | espera un fotograma del anillo y mira si se acabó |
| `Movie_DecodeFrame` | [`movie.c`](../../src/shell/movie.c) | VLC del fotograma al búfer alterno |
| `Movie_WaitFrame` | [`movie.c`](../../src/shell/movie.c) | espera el fotograma entero y cambia de búfer |
| `Movie_OnDecoded` | [`movie.c`](../../src/shell/movie.c) | callback del MDEC: sube una franja y pide la siguiente |
| `Movie_SetBuffers` | [`movie.c`](../../src/shell/movie.c) | presta los dos búferes de VLC |
| `Movie_ResetAudio` | [`movie.c`](../../src/shell/movie.c) | olvida lo prestado y deja el CD audible al máximo (`Shell_Init`) |
| `DecDCTin` | [`game_800786F8.c`](../../src/shell/game_800786F8.c) | manda al MDEC un fotograma con su modo de color |
| `DecDCTout` | [`game_800786F8.c`](../../src/shell/game_800786F8.c) | pide al MDEC una franja |
| `MDEC_reset` | [`game_800786F8.c`](../../src/shell/game_800786F8.c) | reinicia el MDEC y carga sus tablas |

## Para saber más

- research AB2 (libpress, unidad `game_`), AB5 (`MovieState`), AB6 (parámetros de `MenuMovie`), AY4 (`volatile` en
  `MovieState`), BB6 (los vídeos de la galería).
- [`menus.md`](menus.md) (cómo corre una pantalla), [`shell.md`](shell.md) (búfer fijo y modo de vídeo),
  [`sonido.md`](sonido.md) (volumen y mezcla del CD), [`arranque.md`](arranque.md) (la pantalla de entrada tras un
  nivel), [`plataforma.md`](plataforma.md).
