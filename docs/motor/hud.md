# HUD y textos en pantalla

## Qué hace

Lo que se dibuja encima de la escena, en coordenadas de pantalla: arriba a la izquierda, el **anillo de salud** con las
**flechas de impacto** y una **aguja** que gira con el rumbo; arriba a la derecha, el **icono del arma** con las balas del
cargador y la munición de reserva; en el centro, la **mira** (o la máscara de la mira telescópica); y los **textos**:
avisos al recoger algo, textos de guion y el **menú de pausa** (panel semitransparente con título, objetivos, enemigos
abatidos y las opciones). Los textos son una lista de hasta 50 entradas (`g_Texts`) que se dibujan cada fotograma con
una fuente de sprites; el resto son primitivas preparadas una vez y enlazadas en la tabla de ordenación en cada
fotograma. Casi todo va a la entrada 0 de la tabla (delante de todo) o a la 1 (la mira); cómo se monta el fotograma está
en [`dibujo.md`](dibujo.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`text.c`](../../src/level/text.c) | la lista de textos: `Text_Add`, `Text_AddFading`, `Text_Remove*`, `Text_Update` y `Text_Draw` (la fuente) |
| [`panel.c`](../../src/level/panel.c) | paneles semitransparentes con bisel (`Panel_Create`, `Panel_DrawAll`…): el fondo del menú de pausa |
| [`hit_indicator.c`](../../src/level/hit_indicator.c) | anillo de salud, flechas de impacto y aguja (`HealthRing_Init`, `HitIndicator_Draw`, `HitIndicator_Show`) |
| [`projectile.c`](../../src/level/projectile.c) | icono del arma y textos de munición (`Player_InitHud`, `Player_SetHudIcon`, `Player_UpdateAmmoText`, `FormatNumber`) |
| [`player.c`](../../src/level/player.c) | `Player_DrawHud`, la mira (`Player_DrawCrosshair`, `Player_DrawAimCross`) y la máscara de la mira telescópica (`Player_DrawScope`) |
| [`main_loop.c`](../../src/level/main_loop.c) | el menú de pausa (`Pause_Update` y sus `ShowMain`/`ShowConfirm`) y `PauseSprites_*` |
| [`builtin.c`](../../src/level/builtin.c) | `Level_InitHud` (llama a `Player_InitHud` por cada jugador) |

El radar de la pantalla partida (`src/level2p/radar.c`) está en [`dos_jugadores.md`](dos_jugadores.md).

## Estructuras principales

**`TextEntry`** ([`level.h`](../../src/level/level.h); `g_Texts`, 50 de 0x20 bytes; `g_TextCount`, cuántas hay):

| campo | para qué |
|---|---|
| `src` | la cadena (no se copia: tiene que seguir viva mientras se muestra) |
| `x`, `y` | posición de la primera letra |
| `r`, `g`, `b` | color |
| `f` | distinto de 0, semitransparente |
| `c` | pasos que le quedan; −1, hasta que lo quiten |
| `fadeTime`, `fadeSteps`, `fadeStep[3]` | fundido de `Text_AddFading`: mientras `fadeTime` > 0 el color sube `fadeStep` por paso durante `fadeSteps` pasos (0x7FFF, sin límite); a 0, baja hacia negro; < 0, sin fundido |
| `mask` | vistas en las que sale (bit 0, la de arriba o la única; bit 1, la de abajo en LEVEL2P) |
| `id` | grupo para quitarlos juntos (`Text_RemoveById`): `TEXT_ID_PAUSE`, `TEXT_ID_AMMO`, `TEXT_ID_NONE`… |

**`Panel`** ([`level.h`](../../src/level/level.h); `g_Panels`, 9): `quad[10][2]` (los `POLY_F4` de cada búfer), `count`
(cuadros de cada parte), `border` (grosor del bisel; 0, sin él), `used`, `abr` (modo de mezcla), `r`/`g`/`b` y `viewMask`
(bit por vista). Con borde, un panel son 5 × `count` cuadros: el interior y cuatro trapecios de bisel, los de arriba e
izquierda 1,5 veces más claros y los de derecha y abajo a la mitad (`Panel_SetSize`, `Panel_SetColor`).

**`PlayerCtl`** (la del jugador, [`level.h`](../../src/level/level.h)): `hudIcon[2]` (el `POLY_FT4` del icono del arma,
uno por `bufIdx`), `clipText[4]` y `ammoText[4]` (las cifras que muestran dos entradas de `g_Texts`), `pad` (el mando: da
la vista de sus textos y paneles), `slot` (elige el icono), `crossX`/`crossY` y `crossDX`/`crossDY` (la mira) y
`scopeDef` (el `ObjDef` de la máscara de la mira telescópica).

**`PauseSprite`** ([`level.h`](../../src/level/level.h); `g_PauseSprites`, 12): `active`, `flags` (8: no se engancha),
`layer` (entrada de la tabla) y `prim[2]`. `PauseSprites_Link` engancha los activos cada fotograma, pero ningún código
los activa (`grep -rn g_PauseSprites src/` solo da su declaración y `PauseSprites_Reset`, que los apaga, y `PauseSprites_Link`), y sus datos
empiezan a cero.

## Flujo

**Al cargar**:

1. `Level_InitSystems` (al entrar en el overlay) → `Text_Clear` y `HealthRing_Init`: los 32 segmentos del anillo
   (`g_HealthRing`), las cuatro flechas (`HitIndicator_InitArrows`, `g_HitArrows`) y la aguja de cada búfer
   (`HitIndicator_InitQuad`, `g_HitQuad`).
2. Al soltar un nivel, `FreeLevelData` vuelve a llamar a `Text_Clear`.
3. `LoadScene`, al final → `Level_InitHud` → `Player_InitHud`: prepara `hudIcon` (415–447 × 15–35, página de x 0x3C0) y
   añade los dos textos fijos de munición (`ammoText` en (453, 18) y `clipText` en (380, 18), gris 100, `TEXT_ID_NONE`,
   sin fin), que quedan en las entradas 0 y 1 de `g_Texts`; antes de añadirlos, `Player_UpdateAmmoText`, y después,
   `Player_SetHudIcon` (que la vuelve a llamar).

**En cada paso de juego** (`MainLoop`, una o más veces por fotograma; no en pausa): `Text_Update` quita los textos cuya
cuenta `c` llega a 0 y avanza los fundidos. Las duraciones cuentan pasos, no VSyncs.

**En cada fotograma** (`DrawFrame`, [`dibujo.md`](dibujo.md)), en este orden de llamada:

1. `PauseSprites_Link` y `Text_Draw(g_DrawCtx.ot, bufIdx, vista)`: un `SPRT` de 10 × 7 por letra, una cada 12 píxeles,
   los espacios se saltan; detrás, un `DR_MODE` con la página de la fuente (x 0x3F8, CLUT (0x3F0, 0xFA)), enlazado al
   final para que se procese antes que las letras. Todo a la entrada 0.
2. `Obj_DrawAll` → `Scene_Draw` → `HitIndicator_Draw` (si no hay pausa): la aguja girada con `PlayerCtl.yaw`
   (`HitIndicator_SetQuad`), un segmento casi negro por cada 4 de salud perdidos y el resto en degradado de verde a rojo,
   las flechas encendidas (opacas y semitransparentes en sus últimos 25 pasos) y la aguja, a la entrada 0.
3. `Obj_DrawAll` → `Player_Draw`: con `PL_SCOPE_MASK`, `Player_DrawScope` (los triángulos de color de `scopeDef` como
   `POLY_G3` en `g_SectorBuf`, a la entrada 1); si no, `Player_DrawCrosshair`: cuatro trazos `LINE_F2` alrededor de
   (`crossX`, `crossY`) a la entrada 1, la del lanzacohetes con `CMODE_AIM_ROCKET`, ninguna con `CMODE_AIM_THROW` o sin
   apuntar (`PL_AIMING`), y con `CMODE_AIM_SINGLE` la cruz proyectada sobre el punto al que apunta el arma
   (`Player_DrawAimCross`, a la entrada 0).
4. `Player_DrawHud` → `Panel_DrawAll(ctx, ctl->pad)` (los paneles de esa vista, cada uno seguido de un `DR_MODE` con su
   `abr`) y el `hudIcon` del búfer, a la entrada 0.

Dentro de la entrada 0, lo último que se enlaza se dibuja primero: el panel de la pausa y el icono quedan debajo de los
textos.

**Por sucesos**:

- **Munición**: `Player_AddAmmo`, `Player_Reload`, `Player_Fire` y `Player_ThrowGrenade` → `Player_UpdateAmmoText`
  (`FormatNumber`: dos cifras para el cargador, tres para la reserva; vacíos con el saludo, `WPN_SALUTE`).
- **Cambio de arma**: `Player_SelectWeapon` → `Player_SetHudIcon` (uv y CLUT del icono según `PlayerCtl.slot`).
- **Golpe recibido**: `obj_collide.c` → `HitIndicator_Show`: el movimiento del atacante, girado al revés que la vista,
  dice el lado; esa flecha se enciende 40 pasos (`g_HitBlinkLeft`/`Right`/`Front`/`Back`).
- **Recoger algo**: `HealthPickup_OnTouch` y `Pickup_OnTouch` (`pickup.c`) quitan el aviso anterior y ponen uno nuevo
  con `Text_AddFading` en (10, 0x46), grupo `TEXT_ID_AMMO`.
- **Guion**: `ShowScriptText` (`event.c`) pone `g_ScriptTexts[n]` en x 0x14, bajando 12 cada vez que cambia el texto
  (de 0x78 a 0x9C y vuelta a 0x78), 100 pasos, en las dos vistas.
- **Pausa** (`Level_Run` → `Pause_Update`, antes de `MainLoop`): START o desconectar el mando 1 → `ShowMain`: aparta los
  textos por encima de los dos fijos (`SaveLayers`, a `g_PauseSavedTexts`), silencia las 24 voces y crea el panel
  (`Panel_Create(0, 0, 0x200, 0xF0, 1, 0x6D, 0x77, 0x52, 2, 0, 1)`) y los textos `TEXT_ID_PAUSE` (título, objetivos
  con `g_ObjectiveTexts`, `g_LevelKills`, aviso de mando y continuar/salir). Cada cambio de opción rehace el menú
  (`Panel_Free`, `Text_RemoveById(TEXT_ID_PAUSE)`, `ShowMain` o `ShowConfirm`). Al continuar, devuelve voces y textos
  apartados. En pausa no se mueve nada, pero `DrawFrame` sigue: el HUD se dibuja, salvo el anillo, la aguja y las
  flechas (`HitIndicator_Draw` mira `g_Paused`).

## Datos del disco

Ninguno propio. Las cadenas fijas (menú de pausa, nombres de munición de `Weapons_SetAmmoText`) están en el `.rodata`
del overlay; los textos de guion, en `g_ScriptTexts`. Las imágenes (fuente, iconos, aguja) se leen de posiciones fijas
de la VRAM: páginas de x 0x3C0 (icono, aguja) y 0x3F8 (fuente), CLUT en x 0x3E0 y 0x3F0, filas 0xF7–0xFF. Las pone ahí
la carga de texturas del nivel (`Tim_UploadList`, en el rectángulo que trae cada TIM); qué archivo trae cada una no lo
dice el código.

## Ganchos para modificar

- **Posiciones y colores del HUD**: constantes en `Player_InitHud` (icono y textos de munición), `HealthRing_Init` y
  `HitIndicator_InitArrows` (centro del anillo en (0x3C, 0x2C), radios 14 y 20; la X se dobla por la proporción de la
  pantalla), `HitIndicator_SetQuad` (la aguja, desplazada (−197, −76)) y `Player_DrawCrosshair` (trazos de la mira).
- **El icono de cada arma**: el `switch` de `Player_SetHudIcon` (uv y CLUT por ranura).
- **Cifras**: `FormatNumber` (modo 2, dos cifras; modo 3, tres).
- **Menú de pausa**: `ShowMain` y `ShowConfirm` (posiciones y colores de cada `Text_Add`, y el `Panel_Create`);
  la lógica, en `Pause_Update`.
- **Un texto nuevo**: `Text_Add(cadena, x, y, r, g, b, semi, pasos, id, máscara, out)`; con `id` 0xFE se elige uno
  libre al azar entre 0x78 y 0xF7 y se escribe en `*out`. `Text_RemoveById` los quita por grupo.

Trampas:

- **50 textos**: `Text_Add` devuelve −1 sin añadir cuando la lista está llena (`ShowScriptText` lo mira antes); el
  menú de pausa añade 7 u 8, más 2 o 3 por objetivo
  (la casilla es el carácter `$` de la fuente y la marca de cumplido, `#` encima; `ShowMain`).
- **La fuente solo tiene 60 letras**, de 0x21 a 0x5C (`!` … `\`: cifras, mayúsculas y algunos signos): `g_FontU` y
  `g_FontV` miden 60 bytes cada una (sus direcciones en `config/symbols.level.txt` distan 0x3C, y detrás va `g_Texts`).
  `Text_Draw` indexa con `carácter − 0x21` sin comprobar, así que una minúscula lee bytes de la tabla siguiente.
- **Sin sitio en la reserva de primitivas**, `Text_Draw` sale con −1 sin enlazar su `DR_MODE`: las letras ya enlazadas
  se dibujan con la página que hubiera.
- **9 paneles**: `Panel_DrawAll` mira los 9 de `g_Panels`, pero `Panel_Create` busca el primero libre sin límite; con
  borde, `count` no puede pasar de 2 (`quad[10]`).
- **Dos textos fijos**: `SaveLayers` da por hecho que las dos primeras entradas de `g_Texts` son las de munición y no las
  aparta.

## LEVEL y LEVEL2P

`text.c`, `panel.c` y `projectile.c` son el C de LEVEL incluido (en `text.c` solo cambia la forma de `Text_AddFading`,
K&R en LEVEL2P); `player.c` y `main_loop.c` son propios de LEVEL2P, con `Player_DrawHud` igual. Cambia:

- **Dos vistas**: `Text_Draw` se llama una vez por vista con su bit, y `Panel_DrawAll` con el `pad` de cada jugador: un
  texto o panel sale en la vista cuyos bits tiene en `mask`/`viewMask`. `Level_InitHud` llama a `Player_InitHud` para los
  dos jugadores; cada uno usa `hudIcon[bufIdx]`, que en LEVEL2P es su vista.
- **Sin anillo de salud ni flechas**: no hay `hit_indicator.c`; `Level_InitSystems` prepara `Radar_InitRing(0)` y
  `Radar_InitRing(1)`, y `DrawFrame` llama a `Radar_Draw` por vista. Marcador, potenciadores (`TEXT_ID_SCORE`,
  `TEXT_ID_POWERUP`, `TEXT_ID_POWERUPS`) y la pausa de dos jugadores: [`dos_jugadores.md`](dos_jugadores.md).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Text_Clear` | [`text.c`](../../src/level/text.c) | vacía la lista |
| `Text_Add` | [`text.c`](../../src/level/text.c) | añade un texto; −1 si no cabe |
| `Text_AddFading` | [`text.c`](../../src/level/text.c) | `Text_Add` con fundido de color |
| `Text_RemoveAt`, `Text_RemoveById` | [`text.c`](../../src/level/text.c) | quita uno (tapándolo con el último) o un grupo |
| `Text_Update` | [`text.c`](../../src/level/text.c) | caducidad y fundidos, por paso de juego |
| `Text_Draw` | [`text.c`](../../src/level/text.c) | letras de la vista como `SPRT` |
| `Panel_Create` | [`panel.c`](../../src/level/panel.c) | panel con bisel, color y máscara de vistas |
| `Panel_DrawAll` | [`panel.c`](../../src/level/panel.c) | enlaza los paneles de una vista |
| `Panel_SetPos`, `Panel_SetSize`, `Panel_SetColor` | [`panel.c`](../../src/level/panel.c) | geometría y color de los cuadros |
| `Panel_Free` | [`panel.c`](../../src/level/panel.c) | suelta un panel |
| `HealthRing_Init` | [`hit_indicator.c`](../../src/level/hit_indicator.c) | prepara anillo, flechas y aguja |
| `HitIndicator_Draw` | [`hit_indicator.c`](../../src/level/hit_indicator.c) | dibuja el indicador de la esquina |
| `HitIndicator_SetQuad` | [`hit_indicator.c`](../../src/level/hit_indicator.c) | gira la aguja con el rumbo |
| `HitIndicator_Show` | [`hit_indicator.c`](../../src/level/hit_indicator.c) | enciende la flecha del lado del golpe |
| `Player_InitHud` | [`projectile.c`](../../src/level/projectile.c) | icono del arma y textos de munición |
| `Player_SetHudIcon` | [`projectile.c`](../../src/level/projectile.c) | uv y CLUT del icono por ranura |
| `Player_UpdateAmmoText` | [`projectile.c`](../../src/level/projectile.c) | reescribe las cifras de munición |
| `FormatNumber` | [`projectile.c`](../../src/level/projectile.c) | número de dos o tres cifras en un búfer |
| `Player_DrawHud` | [`player.c`](../../src/level/player.c) | paneles e icono del arma |
| `Player_DrawCrosshair` | [`player.c`](../../src/level/player.c) | la mira según el modo de control |
| `Player_DrawAimCross` | [`player.c`](../../src/level/player.c) | cruz proyectada sobre el punto de mira |
| `Player_DrawScope` | [`player.c`](../../src/level/player.c) | máscara de la mira telescópica |
| `Level_InitHud` | [`builtin.c`](../../src/level/builtin.c) | `Player_InitHud` de cada jugador |
| `Pause_Update` | [`main_loop.c`](../../src/level/main_loop.c) | menú de pausa de un jugador |
| `PauseSprites_Link`, `PauseSprites_Reset` | [`main_loop.c`](../../src/level/main_loop.c) | imágenes de la pausa (nadie las activa) |
| `ShowScriptText` | [`event.c`](../../src/level/event.c) | texto de guion en pantalla |

## Para saber más

- research Z11 (`PlayerCtl`: `hudIcon`, mira), Z16 (nombres del indicador de impacto), CF4 (gemelas de LEVEL2P:
  `hudIcon` por vista), BI1 (`TEXT_ID_*`), AJ3 (la forma de `Panel_Create`), BE20 y BP1 (`Text_Add` en K&R).
- [`dibujo.md`](dibujo.md), [`jugador.md`](jugador.md), [`dos_jugadores.md`](dos_jugadores.md),
  [`guiones.md`](guiones.md), [`plataforma.md`](plataforma.md).
