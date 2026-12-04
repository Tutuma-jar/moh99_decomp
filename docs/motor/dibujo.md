# Dibujo

## Qué hace

Cada fotograma el juego monta una **tabla de ordenación** (OT) de la GPU con todo lo que se ve: el cielo, el escenario
(los compartimentos del TSP), los modelos de los objetos, las partículas, el arma en primera persona y el HUD. La tabla
tiene 0x200 entradas por vista y se recorre de la 0x1FF (lo más lejano) a la 0 (lo más cercano): lo que entra en una
entrada baja tapa a lo de las altas. El dibujo usa doble búfer: mientras la GPU dibuja la tabla del fotograma anterior en
un búfer de la VRAM, la CPU monta la siguiente; al llegar el VSync se muestra el búfer acabado. El juego va a 30 Hz
(dos VSyncs por fotograma, `Frame_Sync`). Las primitivas se escriben en una reserva por búfer (`g_PrimPool`) y el GTE
proyecta los vértices con la matriz de la cámara. El bucle por cara del escenario y la transformación de las mallas con
esqueleto están en el SLUS, en asm escrito a mano.

## Archivos

| archivo | qué hay |
|---|---|
| [`display.c`](../../src/level/display.c) | `DrawCtx` al arrancar (`InitDisplay`, `DrawCtx_SetEnvs`), el fotograma (`DrawFrame`, `Frame_Begin`, `Frame_Flush`, `Frame_Wait`) |
| [`display.c`](../../src/level2p/display.c) (LEVEL2P) | lo mismo con dos vistas: `DrawSplitLine`, `Frame_DrawView2` (callback de `DrawSync`) |
| [`idle.c`](../../src/level/idle.c) | espera al VSync con trabajo de relleno (`Frame_Sync`, `Frame_IdleStep`, `Frame_IdleWork`) y el callback de VSync (`Frame_VSyncCallback`) |
| [`scene.c`](../../src/level/scene.c) | la reserva de primitivas (`Prim_SelectBuffer`, `Prim_Begin`, `Prim_End`) y el `onDraw` del objeto escena (`Scene_Draw`) |
| [`render.c`](../../src/level/render.c) | dibujo de un `RenderObj`: triángulos rígidos, mallas con esqueleto, piezas, tabla propia y su empalme en la del fotograma |
| [`matrix.c`](../../src/level/matrix.c) | matrices del GTE (`Gte_SetObjMatrix`, `Gte_SetPlayerMatrix`, `Gte_SetPosRotScale`), articulaciones a mundo y recorte por la vista (`Box_InView`, `Obj_BoundsInView`) |
| [`sky.c`](../../src/level/sky.c) | estrellas, luna, degradado del cielo con relámpagos y la pantalla de error fatal (`Fatal_ShowCode`) |
| [`screen.c`](../../src/level/screen.c) | imágenes a pantalla completa con fundido (`Screen_ShowImage`, `Screen_FadeOut`) y ganchos vacíos del nivel |
| [`objects.c`](../../src/level/objects.c) | la pasada de objetos (`Obj_DrawAll`), el `onDraw` por defecto (`Obj_DefaultDraw`) y `Obj_DrawModel` |
| [`game_80010000.c`](../../src/main/game_80010000.c) | SLUS: registros como variables globales, la macro `OVL`, las tablas de saltos y `Compartment_CullTreeAsm` |
| [`comp_draw.h`](../../src/main/comp_draw.h) | SLUS: polígonos de los compartimentos (`Compartment_DrawPolys`, `CompTri_*`, `Tri_*`, `Comp_BoxOverlap`) |
| [`skin_asm.h`](../../src/main/skin_asm.h) | SLUS: huesos de las mallas (`Skin_TransformBones`, `Quat_ToMatrix`) y tablas de ordenación (`Ot_Splice`, `Ot_CheckLoop`) |

El texto, los paneles y el HUD están en [`hud.md`](hud.md); el recorte por el árbol del TSP, la carga de compartimentos y
las marcas de impacto, en [`escena.md`](escena.md); las partículas y explosiones, en [`efectos.md`](efectos.md).

## Estructuras principales

**`DrawCtx`** ([`level.h`](../../src/level/level.h); un solo ejemplar, `g_DrawCtx`): el contexto de dibujo. Cada `onDraw`
lo recibe como segundo argumento.

| campo | para qué |
|---|---|
| `width`, `height` | tamaño de la pantalla (`g_ScreenW`, `g_ScreenH` en `InitDisplay`) |
| `projDist` | distancia de proyección (`SetGeomScreen`): el zoom del jugador (`PlayerCtl.zoom`), que `Frame_Begin` copia |
| `drawEnv[2][2]` | `DRAWENV` por [fotograma][vista]; la vista 1 solo en LEVEL2P |
| `dispEnv[2]` | `DISPENV` de cada fotograma |
| `ots[2][0x400]` | las dos tablas de ordenación, una por fotograma; 0x200 entradas por vista |
| `cam` | `CamXform` de la cámara con la que se dibuja: ojo, mirada y matriz de vista (`cam.m`) |
| `frame` | fotograma que se monta (0 o 1): elige la tabla y los entornos |
| `viewW`, `viewH` | área visible (0x21C × 0xF0; 0x78 de alto en LEVEL2P): recorte en pantalla |
| `ot` | tabla de ordenación del fotograma (o de la vista) en curso |
| `bufIdx` | búfer de dibujo, 0 o 1: elige la mitad de `g_PrimPool` y la copia de cada primitiva guardada; en LEVEL2P es la vista |

**`RenderObj`** ([`level.h`](../../src/level/level.h); `Obj.render`): lo que se dibuja de un objeto, montado desde un
`ObjDef` por `InitRenderObject`. Campos que usa el dibujo: `def`, `tris` y `trisFirst` (listas de triángulos `MeshTris`),
`verts`, `colors`, `ownOt[2]` (tabla de ordenación propia de 0x200 entradas por búfer, 0x800 bytes cada una, salvo con
`RENDER_NO_OT`), `hOwner`/`owner` (si es una pieza de otro), `semiTrans`, `alpha` (0x80 opaco), `skel` (distinto de 0:
modelo con esqueleto), `skinMesh`, `skinVerts`, `bones`, `pose`, `jointPos`, `zMin`/`zMax`/`zShift` (el tramo de
profundidad de la última malla) y `flags` (`RENDER_*`: `RENDER_OT_CLEARED`, `RENDER_TWO_PASS`…).

**El scratchpad** (1 KB de RAM rápida en `0x1F800000`, `SCRATCHPAD()` de `level.h`) tiene varias lecturas según quién
dibuja:

| dirección | estructura | quién |
|---|---|---|
| `0x1F800000` | `DrawScratch` (definida en `game_80010000.c`) | el asm de `Compartment_DrawPolys`: triángulos que se parten, su pila (`stack[13]`), la luz dinámica, los registros guardados y `sp` en 0x3FC |
| `0x1F800190` | `Scratch190` | sprites, líneas y partículas (`Projectile_DrawSmoke`, `SmokeObj_DrawPuffs`…) |
| `0x1F800190` | `MeshScratch` | los mismos bytes con otro reparto: `RenderObj_DrawTris` y `RenderObj_DrawPartTris` |
| `0x1F800374` | `Scratch374` | `Compartment_DrawWire` y `Decals_Draw` |
| `0x1F8003FC` | `ZRange` (`SKIN_ZRANGE`) | número de vértices y luego profundidad mínima y máxima de la última malla con esqueleto |

`Compartment_Draw` pone además la pila en `SCRATCHPAD(0x3FC)` (`SetSp`) mientras corre `Compartment_CullTree`.

## Flujo

**Al cargar** (`level_entry`, [`main_loop.c`](../../src/level/main_loop.c)):

1. `level_entry` → `VSyncCallback(Frame_VSyncCallback)` y, por cada nivel, `InitDisplay(&g_DrawCtx, g_ScreenW, g_ScreenH,
   0x190)`: `InitGeom`, centro de proyección en la mitad de la pantalla, `SetGeomScreen(0x190)` y `DrawCtx_SetEnvs`.
   Con 480 líneas (0x1E0) el segundo búfer va al lado del primero si cabe (ancho hasta 0x140) o en el mismo sitio; si no,
   uno encima del otro (y = 0xF0).
2. `InitLevel` → `LoadScene`; luego pone `isbg` y `dtd` en los cuatro `DRAWENV` y `SetBackColor` (el color de fondo de la
   escena, salvo `SceneDef.noBackColor`).
3. `Scene_Create` reserva `g_PrimPool` con `malloc(g_pScene->primPoolSize * 2)`: una mitad por búfer.
4. `InitNewLife` → `InitMoon` (luna y 255 estrellas con `Stars_Init`) y `Sky_InitGradient` (8 bandas `POLY_G4` por búfer).

**Por fotograma** (`Level_Run` → `MainLoop` → `DrawFrame`, después de mover los objetos):

1. **Limpiar la tabla**: `Frame_Begin(g_pCameraObj, 0)` pone `SetGeomScreen` con el zoom del jugador, copia
   `CameraCtl.xform` a `g_DrawCtx.cam`, elige `ots[frame]` y la limpia con `ClearOTagR(ot, 0x200)`, cambia `bufIdx` y
   llama a `Prim_SelectBuffer` (apunta `g_PrimNext`/`g_PrimLimit` a su mitad de `g_PrimPool`). Guarda el máximo de bytes
   de primitivas usados en `g_PrimMaxUsed`.
2. **Cielo**: `Sky_DrawStars` si `SceneDef.stars` (estrellas en la entrada 0x1FF y la luna en la 0x1FE, `Moon_Draw`) y
   `Sky_DrawGradient` si hay color de cielo (8 bandas en la 0x1FF; con relámpagos, `Sky_FillGradientAlt`, en la misión 2,
   nivel 3).
3. `PauseSprites_Link` y `Text_Draw` (textos, en la entrada 0; [`hud.md`](hud.md)).
4. **Objetos**: `Obj_DrawAll` recorre `g_pObjectList` y llama al `onDraw` de cada uno; luego borra
   `RENDER_OT_CLEARED` de su `RenderObj` (salvo con `RENDER_NO_OT`) y borra los `OBJ_DELETE_OFFSCREEN` que llevan sus
   fotogramas fuera de vista. En la lista están:
   - **el objeto escena** (`Scene_Draw`, puesto detrás de la cámara por `ObjList_InsertAfterCamera`): en LEVEL primero
     `HitIndicator_Draw` (el anillo de salud) y `Scene_VisAtCamera`; luego `Compartment_Draw` de cada compartimento
     cargado (`Compartment_CullTree` → `Compartment_DrawPolys` del SLUS, o `Compartment_DrawWire` con `g_TspDebugDraw`,
     que activa el truco `CHEAT_WIREFRAME`) y `Decals_Draw`;
   - **los objetos con modelo**: `Obj_DefaultDraw` (o el `onDraw` propio de su clase) → `Obj_UpdatePose` → `Obj_DrawModel`
     → `Gte_SetObjMatrix` y `RenderObj_Draw`;
   - **las partículas y efectos**, que son objetos con su `onDraw` (`Sparks_Draw`, `Burst_Draw`, `Explosion_Draw`,
     `SmokeObj_Draw`, `Projectile_Draw`…);
   - **el jugador** (`Player_Draw`): el arma en primera persona con su fogonazo (`Flash_Draw`), y la máscara de la mira
     telescópica (`Player_DrawScope`) o la mira (`Player_DrawCrosshair`).
5. **HUD**: `Player_DrawHud` (paneles e icono del arma; [`hud.md`](hud.md)).
6. **Intercambio**: `Frame_Flush` → `Frame_Wait` (con `g_WaitDrawSync`, espera a la GPU) → `Frame_Sync`: espera a que
   pasen dos VSyncs desde el anterior haciendo trabajo de fondo (`Frame_IdleStep`, `Frame_IdleWork`: mensajes, cola de
   entidades, borrado de objetos y carga de compartimentos), calcula `g_FramesBehind` (los pasos de juego que `MainLoop`
   tendrá que recuperar, hasta 3) y cambia de fotograma: `frame` pasa al otro valor, `PutDispEnv` del nuevo (si no lo
   hizo ya `Frame_VSyncCallback` en la interrupción) y `PutDrawEnv`. Después `Frame_Flush` manda a la GPU la tabla recién
   montada con `DrawOTag(&ots[viejo][0x1FF])`.

El orden de las llamadas no decide qué tapa a qué: lo decide la entrada de la tabla. Lejos van el cielo (0x1FF, 0x1FE);
en medio, el escenario y los modelos por su profundidad; delante, el arma y la mira (entrada 1) y el HUD (entrada 0).
Dentro de una entrada, `addPrim` pone la primitiva delante de la lista: la última que se enlaza es la primera que se
dibuja. Por eso `Text_Draw` enlaza su `DR_MODE` al final, para que se procese antes que las letras.

**Al acabar**: `ShutdownSystem` vuelve a `ResetGraph(3)` y `level_entry` quita el callback de VSync. Las pantallas de
final de nivel (`Level_ShowEndScreen`) apagan la imagen con `Screen_FadeOut`, cargan un TIM con `LoadTexture` y lo
copian a los dos búferes con `MoveImage`.

### Un modelo por dentro

`RenderObj_Draw(mdl, ot, bufIdx, bias)` reparte según el modelo:

- **Rígido**: `RenderObj_DrawTris` dibuja `trisFirst` y luego `tris` como `POLY_GT3` (código 0x34, o 0x36 si
  `semiTrans`): proyecta con `RTPT` mientras copia las uv y carga el siguiente triángulo, descarta caras traseras
  (`NCLIP`) y recortadas, sustituye los colores menores que 40 por los de `SceneDef.animColorTab` (solo en `tris`) y, con
  `SceneDef.fogDist`, mezcla los colores con el del fondo (`DPCT`). Los triángulos van a la tabla propia del objeto
  (`ownOt[bufIdx]`), ordenados por profundidad relativa a su origen (`RenderObj_CalcDepth`). Al acabar, `RenderObj_Draw`
  la empalma por tramos en la del fotograma con `Ot_Splice`, desde `(z − bias) >> 4`; el modelo del jugador, en la
  entrada 1. Sin tabla propia (`ownOt` a 0) los triángulos van directos a la del fotograma.
- **Pieza** (con `hOwner`): va a la tabla propia del modelo raíz; si este tiene esqueleto, con `RenderObj_DrawPartTris`,
  entre su `zMin` y su `zMax` y con la opacidad de la pieza. Las piezas se adelantan 15 entradas para quedar delante del
  dueño.
- **Con esqueleto** (`skel`): `RenderObj_DrawSkinned` → `RenderObj_DrawSkinMesh` (o `RenderObj_DrawSkinMeshAlpha` si
  `alpha` no es 0x80). `RenderObj_SkinVerts` ([`pose.c`](../../src/level/pose.c)) llama a `Skin_TransformBones` del SLUS,
  que deja los vértices de cada hueso girados en `g_SkinScratch`; luego se proyectan todos, se guarda el tramo de
  profundidad en `SKIN_ZRANGE` y cada `SkinPoly` sale como `POLY_GT3`. La tabla propia se empalma repartida entre las
  profundidades que ocupa la malla; la del jugador que mira, entera en la entrada 1. Con `RENDER_TWO_PASS`,
  `RenderObj_DrawSkinnedTwoPass` monta la malla en una pasada (`ZMAX_TWO_PASS`) y la empalma en otra, con los accesorios
  en medio.

`Obj_DefaultDraw` elige el sesgo: el jugador, 0xC0 y con su propia proyección (`SetGeomScreen(0x85)`); un objeto con
`OBJ2_AT_POINT`, −0x40; el resto, 0x80. La matriz del jugador la pone `Obj_DrawModel` (`Gte_SetPlayerMatrix`, que
multiplica por 3 las dos primeras filas de la vista: las manos y el arma se ven tres veces más cerca; en LEVEL2P, para
`g_pViewPlayer`). Antes recorta con `Obj_BoundsInView` (la caja que encierra la esfera de límites, centro ± radio,
contra los planos de la `View` de la cámara, `Box_InView`) según `OBJ_CULL_DRAW` y `OBJ_CULL_POSE`. Lo que la cámara
oculta (`CameraCtl.hHidden`) no se dibuja.

### El dibujo en asm del SLUS

`Compartment_DrawPolys`, `CompTri_Project`, `CompTri_Shade`, `Comp_BoxOverlap`, `Tri_Subdivide`, `Tri_SubdivideMulti`,
`Tri_Emit`, `Skin_TransformBones`, `Quat_ToMatrix`, `Ot_Splice` y `Ot_CheckLoop` son asm escrito a mano por los autores,
transliterado a C con variables globales de registro (`register u32 r_t0 asm("$8")`, una sentencia por instrucción y la
barrera `B`; research S16). Compila idéntico, pero no es C legible: qué hace cada una y qué haría falta para portarla está
en [«Lo que no tiene C legible»](plataforma.md#lo-que-no-tiene-c-legible) de `plataforma.md`.

Cada rutina está dos veces, una por overlay: `game_80010000.c` incluye `comp_draw.h` y `skin_asm.h` una vez con `SUFFIX`
vacío y `OVL(level, level2p)` que da el primer argumento, y otra con `SUFFIX 2P` y el segundo. `FN(Ot_Splice)` sale
`Ot_Splice` u `Ot_Splice2P`. Las dos copias solo cambian en las direcciones de los datos del overlay que leen: el SLUS no
puede nombrar datos de un overlay, así que la macro los da como cadena con su dirección (`g_DrawCtx` es
`OVL("D_8009A620", "D_8009696C")`; lo mismo `g_pScene`, `g_VisNodes`, `g_DynLight`, `g_TspNearZ`, `g_pSkinScratch`…).
Además leen campos por desplazamiento fijo: `SCENE_FOG_DIST` (204, `SceneDef.fogDist`), `SCENE_ANIM_COLORS` (216,
`SceneDef.animColors`), `CTX_SCREEN_W`/`CTX_SCREEN_H` (8712 y 8716, `DrawCtx.viewW`/`viewH`), y `Skin_TransformBones`
lee `RenderObj` en +0x80, +0x88 y +0x94.

Los overlays las llaman por su nombre: LEVEL a `Compartment_DrawPolys` (`Compartment_Draw`), `Skin_TransformBones`
(`RenderObj_SkinVerts`) y `Ot_Splice` (`render.c`); en LEVEL2P, el mismo C con `#define Ot_Splice Ot_Splice2P` y
`#define Skin_TransformBones Skin_TransformBones2P`, y su `tsp.c` propio llama a `Compartment_DrawPolys2P` y, como
`g_TspCullAsm` vale 1 y nadie lo cambia, a `Compartment_CullTreeAsm` en vez de su `Compartment_CullTree` en C.

## Datos del disco

- **El `.bsd` de la escena** (`SceneDef`, `g_pScene`): `primPoolSize` (bytes de primitivas por búfer), `fogDist` (0, sin
  niebla), `backR/G/B` (fondo y color de la niebla), `noBackColor`, `animColors` y `animColorTab[40]` (colores animados,
  que avanza `Scene_UpdateAnimColors`), `skyR/G/B` (degradado; los tres a 0, sin él), `stars` (con estrellas; × 256 es la
  altura mínima), `moonY`/`moonZ` (con los dos a 0, sin luna). Los modelos (`ObjDef`: triángulos, vértices, colores,
  mallas con esqueleto) vienen del mismo archivo y se reubican al cargar: ver [«Suposiciones de
  formato»](plataforma.md#suposiciones-de-formato).
- **El `.tsp` de cada compartimento**: árbol de nodos, caras, vértices y colores; lo describe [`escena.md`](escena.md).
- **Texturas**: archivos de TIM seguidos que `Tim_UploadList` y `Tim_UploadCount` (`load_scene.c`) suben a la VRAM en el
  rectángulo que trae cada TIM. El código de dibujo usa después páginas y CLUT fijas: la luna, en la página de x 0x3C0
  con CLUT (0x3F0, 0xFE).
- **Pantallas de final** (`Level_ShowEndScreen`): un TIM por motivo (`s_VictoryTim`, `s_SuccessTim`, `s_FailureTim`,
  `s_ReturnTim`) con `LoadTexture`.

## Ganchos para modificar

- **Tamaño de la reserva de primitivas**: `SceneDef.primPoolSize` de cada `.bsd`. Las funciones que dibujan miran el
  límite (`Prim_Begin`) y dejan de emitir cuando no cabe (`RenderObj_DrawTris` corta el bucle; `RenderObj_DrawSkinMesh`
  no dibuja la malla; `Sky_DrawStars` no dibuja ninguna estrella si no caben las 255). `g_PrimMaxUsed` guarda el máximo
  usado por fotograma. Más reserva es más heap: ver [`memoria.md`](memoria.md).
- **Profundidad de la tabla** (0x200 entradas): está en `DrawCtx.ots`, en `ClearOTagR(…, 0x200)`, en los `0x1FF` de
  `Frame_Flush` y `render.c` y en el asm (`CompTri_Project` descarta los triángulos con otz / 4 ≥ 0x200). Cambiar la forma de `DrawCtx` o de `SceneDef` mueve los
  desplazamientos que el asm del SLUS lee como números (`CTX_SCREEN_W`, `SCENE_FOG_DIST`…): hay que cambiarlos a la vez.
- **Un modelo nuevo o distinto**: el `onDraw` del objeto (`Obj.onDraw`); `Obj_DefaultDraw` sirve para casi todos.
  El sesgo de profundidad (0xC0, −0x40, 0x80) decide qué queda delante cuando dos se cruzan, solo en los modelos
  rígidos: `RenderObj_DrawSkinned` y `RenderObj_DrawSkinnedTwoPass` lo calculan y lo descartan (empalman desde la
  profundidad mínima de la malla).
- **Proyección**: `InitDisplay` con 0x190 (400) y `Frame_Begin` con `PlayerCtl.zoom` cada fotograma; las manos, con
  0x85. `View.ext` y `View_BuildFrustum` (cámara) fijan el recorte.
- **Cielo**: `SceneDef.skyR/G/B`, `stars`, `moonY`/`moonZ`. Los relámpagos están atados a la misión 2, nivel 3, en
  `Sky_DrawGradient`; la probabilidad (2 de 256 por fotograma) y la duración, en `Sky_FillGradientAlt`.
- **Niebla**: `SceneDef.fogDist` (y `SetFogNear` en `LoadScene`).
- **Alambre de depuración**: `g_TspDebugDraw` (truco `CHEAT_WIREFRAME` en `level_entry`) dibuja los compartimentos con
  `Compartment_DrawWire`.
- **Error fatal**: `Fatal_ShowCode(código, valor)` pinta un cuadro cuyas esquinas dicen en colores el código (bits 0–2, arriba
  a la izquierda) y el valor (bits 0–8, las otras tres) y no vuelve.

Para un puerto, todo esto es GPU y GTE: la clase de cada función está en `docs/plataforma.csv` y la tabla de ordenación
guarda punteros de 24 bits (`(u32) prim & 0xFFFFFF`), ver [`plataforma.md`](plataforma.md).

## LEVEL y LEVEL2P

`render.c`, `matrix.c`, `sky.c`, `screen.c`, `scene.c`, `objects.c` e `idle.c` son el C de LEVEL con `#ifdef LEVEL2P`;
`display.c` y `tsp.c` son propios. Cambia:

- **Dos vistas**: `DrawCtx_SetViewSize` da 0x78 de alto; `DrawCtx_SetEnvs` monta los cuatro `DRAWENV` (la vista 1 a
  0x78 más abajo) y registra `Frame_DrawView2` con `DrawSyncCallback`. `DrawFrame` monta la vista del jugador 1
  (`Frame_Begin(g_pCameraObj, 0)`) y la manda con `Frame_Flush`, y luego la del 2 (`Frame_Begin(g_pCameraObj2, 1)`, con
  la distancia de visión del 1), que sale con `Frame_DrawView2` cuando la GPU acaba la primera. Sin cielo: ni
  `Sky_DrawStars` ni `Sky_DrawGradient` existen en LEVEL2P, aunque `InitMoon` y `Sky_InitGradient` se siguen llamando.
- **`Frame_Begin(cámara, vista)`** usa la mitad `vista` de `ots[frame]` y de `g_PrimPool`, y apunta `g_pDrawCamera` y
  `g_pViewPlayer` (el jugador que sigue esa cámara). `bufIdx` es la vista, no el búfer: cada vista tiene su copia de
  las primitivas guardadas.
- `DrawSplitLine` dibuja la franja entre las dos vistas (`g_SplitLine`); `Radar_Draw` sustituye al anillo de salud
  ([`dos_jugadores.md`](dos_jugadores.md)).
- `Obj_DefaultDraw` y `Obj_DrawModel`: el otro jugador se dibuja con su cuerpo entero (`PlayerCtl.body`), no con las
  manos; en `Obj_DrawModel` y `RenderObj_DrawSkinned` «el jugador» pasa a ser `g_pViewPlayer` (`RenderObj_Draw`
  sigue comparando con `g_pPlayerObj`).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `InitDisplay` | [`display.c`](../../src/level/display.c) | entornos de dibujo, `InitGeom` y proyección al empezar cada nivel |
| `DrawCtx_SetEnvs` | [`display.c`](../../src/level/display.c) | `DRAWENV`/`DISPENV` de los dos fotogramas |
| `DrawFrame` | [`display.c`](../../src/level/display.c) | monta y manda un fotograma |
| `Frame_Begin` | [`display.c`](../../src/level/display.c) | proyección, cámara, tabla limpia y mitad de `g_PrimPool` |
| `Frame_Flush` | [`display.c`](../../src/level/display.c) | espera y `DrawOTag` de la tabla recién montada |
| `Frame_Sync` | [`idle.c`](../../src/level/idle.c) | espera dos VSyncs con trabajo de fondo y cambia de fotograma |
| `Frame_VSyncCallback` | [`idle.c`](../../src/level/idle.c) | cuenta VSyncs y cambia el búfer de pantalla si hay uno listo |
| `Frame_DrawView2` | [`display.c`](../../src/level2p/display.c) | LEVEL2P: manda la segunda vista al acabar la primera |
| `Prim_SelectBuffer` | [`scene.c`](../../src/level/scene.c) | elige la mitad de `g_PrimPool` |
| `Prim_Begin`, `Prim_End` | [`scene.c`](../../src/level/scene.c) | primera primitiva libre y límite; hasta dónde se usó |
| `Scene_Draw` | [`scene.c`](../../src/level/scene.c) | `onDraw` del objeto escena: compartimentos y marcas |
| `Obj_DrawAll` | [`objects.c`](../../src/level/objects.c) | la pasada de `onDraw` de todos los objetos |
| `Obj_DefaultDraw` | [`objects.c`](../../src/level/objects.c) | pose, recorte y sesgo de un objeto con modelo |
| `Obj_DrawModel` | [`objects.c`](../../src/level/objects.c) | matriz del objeto y `RenderObj_Draw` |
| `RenderObj_Draw` | [`render.c`](../../src/level/render.c) | reparte por tipo de modelo y empalma la tabla propia |
| `RenderObj_DrawTris` | [`render.c`](../../src/level/render.c) | triángulos de un modelo rígido |
| `RenderObj_DrawPartTris` | [`render.c`](../../src/level/render.c) | pieza rígida de un modelo con esqueleto |
| `RenderObj_DrawSkinned` | [`render.c`](../../src/level/render.c) | modelo con esqueleto y su empalme |
| `RenderObj_DrawSkinMesh` | [`render.c`](../../src/level/render.c) | polígonos de la malla con esqueleto |
| `RenderObj_CalcDepth` | [`render.c`](../../src/level/render.c) | profundidad de un modelo en la tabla |
| `Gte_SetObjMatrix` | [`matrix.c`](../../src/level/matrix.c) | vista × matriz del objeto en el GTE |
| `Gte_SetPlayerMatrix` | [`matrix.c`](../../src/level/matrix.c) | matriz de las manos del jugador |
| `Box_InView`, `Obj_BoundsInView` | [`matrix.c`](../../src/level/matrix.c) | recorte por los planos de la vista |
| `RenderObj_JointToWorld` | [`matrix.c`](../../src/level/matrix.c) | punto de una articulación en el mundo |
| `Sky_DrawStars`, `Moon_Draw` | [`sky.c`](../../src/level/sky.c) | estrellas y luna |
| `Sky_DrawGradient`, `Sky_FillGradient` | [`sky.c`](../../src/level/sky.c) | degradado del cielo según el cabeceo |
| `Screen_ShowImage` | [`screen.c`](../../src/level/screen.c) | imagen de la VRAM a pantalla completa con fundidos |
| `Fatal_ShowCode` | [`sky.c`](../../src/level/sky.c) | pantalla de error, no vuelve |
| `Compartment_DrawPolys` | [`comp_draw.h`](../../src/main/comp_draw.h) | SLUS: triángulos de los nodos visibles |
| `Tri_Subdivide`, `Tri_Emit` | [`comp_draw.h`](../../src/main/comp_draw.h) | SLUS: partir los triángulos cercanos y emitirlos |
| `Skin_TransformBones` | [`skin_asm.h`](../../src/main/skin_asm.h) | SLUS: vértices de cada hueso |
| `Ot_Splice` | [`skin_asm.h`](../../src/main/skin_asm.h) | SLUS: empalma un tramo de una tabla en otra |
| `Compartment_CullTreeAsm` | [`game_80010000.c`](../../src/main/game_80010000.c) | SLUS: recorte del árbol del TSP para LEVEL2P |

## Para saber más

- research Z13 (`DrawCtx`, scratchpad y la pasada de objetos), Q4 (`DrawCtx` como bloque fijo), BW2 (lectura del
  dibujo), S6, S16 y AC4 (el asm del SLUS), CC1 (el asm, instrucción a instrucción), S29 (`Frame_VSyncCallback` y
  `Frame_DrawView2`), BV3 (las tablas de saltos), BG3 (`Sky_DrawStars` deja una entrada en `g_GteSaveStack`).
- [`hud.md`](hud.md), [`escena.md`](escena.md), [`objetos.md`](objetos.md), [`efectos.md`](efectos.md),
  [`jugador.md`](jugador.md), [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md),
  [`plataforma.md`](plataforma.md).
