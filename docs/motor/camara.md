# Cámara y vista

## Qué hace

El juego se ve en primera persona: la cámara va a la altura de los ojos del jugador y mira hacia donde él gira. Al
morir el jugador, si el nivel trae el modelo de la cámara, la vista pasa a una cámara animada que cae con él. En dos
jugadores hay una cámara por jugador, y al morir cada una mira el cuerpo visible de su jugador.

En el código la cámara es un objeto más de la lista (`Obj`, tipo `TYPE_CAMERA`) con un bloque `CameraCtl`. El objeto
está en el ojo (`Obj.pos`); el bloque guarda a quién sigue (`hTarget`), el punto al que mira (`look`), un punto lateral
que fija el alabeo (`side`) y el modo (`mode`). Cada fotograma `Camera_Update` mueve ojo y mirada. `Camera_UpdateView`
monta la matriz de vista (`CamXform`) y el volumen de visión (`View`, seis `Plane`) con el que se recortan objetos y
escenario.

## Archivos

| archivo | qué hay |
|---|---|
| [`camera.c`](../../src/level/camera.c) | creación e inicio (`Camera_Create`, `Camera_Init`), `onUpdate` (`Camera_Update` y sus pasos), objetivo (`Camera_SetTarget`), sacudida (`Camera_Shake`), matriz de vista (`Camera_BuildMatrix`, `Camera_UpdateView`) |
| [`view.c`](../../src/level/view.c) | la vista: constructor y destructor (`View_Init`, `View_Delete`, `Plane_*`) y el volumen de visión (`View_BuildFrustum`, `Plane_FromPoints`, `Vec_Normalize`) |

Fuera de ellos usan la cámara: [`objects.c`](../../src/level/objects.c) (`Obj_UpdateAll` llama a `Camera_UpdateView`;
`Obj_DefaultDraw` mira `hHidden`; `Obj_InViewDist`), [`matrix.c`](../../src/level/matrix.c) (`Gte_SetPlayerMatrix` mira
el modo; `Box_InView` y `Obj_BoundsInView` recortan con la `View`), [`display.c`](../../src/level/display.c) (`Frame_Begin` copia `xform` a
`g_DrawCtx.cam`), [`tsp.c`](../../src/level/tsp.c) (`Compartment_CullTree` recorta el escenario con la `View`),
[`sound.c`](../../src/level/sound.c) (`Sound_ToListener` gira los sonidos con `xform.m`), [`player.c`](../../src/level/player.c)
(muerte) y [`prop.c`](../../src/level/prop.c) (`FixedGun_Update`).

## Estructuras principales

Todas en [`level.h`](../../src/level/level.h).

**`CameraCtl`** (0x120 bytes, el `ctl` de la cámara). Las posiciones van en 16.16 y en coordenadas del mundo, con +Y
hacia abajo (por eso `eyeHeight` es negativo).
- `hTarget`: handle del objeto al que sigue (`Camera_SetTarget`). `Camera_UpdateView` lee el `zoom` de su `PlayerCtl`: el
  objetivo tiene que ser un jugador.
- `mode`: `CAM_*` (tabla abajo).
- `look`, `side`: punto de mirada y punto lateral, en el mundo. `animEye`: el ojo en los modos `CAM_ANIM` y `CAM_BODY`.
- Por cada uno de ojo, mirada y lateral, un offset actual y su meta: `eyeOff`/`eyeGoal`, `lookOff`/`lookGoal`,
  `sideOff`/`sideGoal`. `Camera_StepOffsets` acerca el actual a la meta con `>> offShift` (0, de golpe). `eyeBase`/`lookBase`
  son los de base de los modos laterales.
- `eyeHeight` (-0xF0) y `lookHeight` (-0xEE): alturas en primera persona (`Camera_ResetOffsets`).
- `shakeAmp`, `shakeFrames`: la sacudida.
- `viewDist`: distancia de visión (`SceneDef.viewDist`, o 0x1194 si no la da).
- `view`: la `View` (0xF0 bytes, con `__builtin_new`). `xform`: el `CamXform` que se copia al dibujo.
- `hHidden`: objeto que `Obj_DefaultDraw` no dibuja para esta cámara. Solo `Camera_Init` lo escribe, a 0 (grep de
  `hHidden` en `src/`).
- `twist`: giro sobre el eje de la vista, siempre 0 (research BO5).

**`CamXform`** — lo que la cámara pasa al dibujo: `look[3]` y `eye[3]` (enteros), `twist` (nadie lo lee en el C) y `m`, la
matriz de vista. Sus filas son derecha, arriba × 5/8 y adelante, todas ×2, y su traslación es −R·ojo
(`Camera_BuildMatrix`). El 5/8 corrige los píxeles de 512 × 240, más altos que anchos (comentario de la función).

**`View`** — el volumen de visión: `eye`, `look`, `side` (16.16), `up` (solo se escribe), `ext` (la ventana: 0x200 × 0x180, 0xC0 de
alto en LEVEL2P), `dist` (distancia a la ventana: el zoom del jugador), `farDist` (la de visión), `planes[6]` y
`numPlanes`.

**`Plane`** — `point`, `normal` (unitaria, hacia dentro) y `d` = −(normal · punto) (`Plane_CalcD`). En `View.planes`, 0
es el cercano (en el ojo, mirando adelante), 1 a 4 los laterales (pasan por el ojo y por dos esquinas de la ventana) y 5
el lejano, solo si `farDist > 0`.

**`CamMount`** (solo LEVEL2P, `PlayerCtl.cam`) — de dónde sale la cámara del cuerpo visible: `joint` (0xD,
`PlayerBody_InitCam`), `look` y `side` respecto a esa articulación.

### Modos (`CameraCtl.mode`)

| bit | nombre | ojo (`Camera_Follow`) / mirada (`Camera_UpdateLookAt`) |
|---|---|---|
| 0x80 | `CAM_FIRST_PERSON` | ojo en el objetivo a `eyeHeight`; mirada `lookOff` girado con `PlayerCtl.yaw` |
| 0x400 | `CAM_TWO_PLAYER` | lo mismo en LEVEL2P |
| 0x800 | `CAM_ANIM` | ojo, mirada y lateral salen del modelo de la cámara (`Camera_FromAnim`), girados con su matriz; el ojo no baja de 0x55 sobre el suelo |
| 0x1000 | `CAM_BODY` | LEVEL2P: de la articulación `CamMount.joint` del cuerpo del jugador (`Camera_FromTargetAnim`), girados con `PlayerCtl.bodyMtx` |
| 0x1 | `CAM_FIXED` | el ojo va suavizado a `eyeGoal` |
| 0x2 | `CAM_OFFSET` | el ojo va suavizado al objetivo más `eyeOff` |
| 0x4, 0x200 | `CAM_ORBIT`, `CAM_SIDE_EYE` | el ojo en `eyeOff` girado con `eyeYaw`, que sigue la guiñada del objetivo |
| 0x40 | `CAM_CHASE` | persecución: como el anterior, sobre el suelo bajo el ojo (`Coll_WorldFloorAt`) |
| 0x8 | `CAM_SMOOTH_LOOK` | la mirada avanza `(lookGoal - lookOff) >> smoothLook` por fotograma (ver «Rarezas») |
| 0x10 | `CAM_FOLLOW_LOOK` | la mirada sigue al objetivo más `lookOff` |
| 0x20, 0x100 | `CAM_TURN_LOOK`, `CAM_SIDE_LOOK` | la mirada gira con el objetivo (`lookYaw`) |

En el C solo se ponen cuatro modos (grep de las escrituras de `mode`): `CAM_FIRST_PERSON` o `CAM_TWO_PLAYER` en
`Camera_Init`, `CAM_ANIM` en `Player_Die` y `CAM_BODY` en `Player_StartDeath` (LEVEL2P). Los demás se calculan pero
nadie los pide. Tampoco cambian `smoothEye`, `smoothLook` (3), `snapShift` (2), `yawShift` (0) ni `eyeExtraX/Y/Z` (0):
solo los escribe `Camera_Init`.

## Flujo

**Al cargar** (`LoadScene` → `CreateCameraAndPlayer`, [`load_scene.c`](../../src/level/load_scene.c)):
1. `Camera_Create`: si la escena tiene el `ObjDef` `MODEL_CAMERA` (índice mayor que 0), crea el objeto con modelo, arranca
   su animación inicial y pone `onDraw = Camera_PoseModel`; si no, un objeto sin modelo y sin `onDraw`. En los dos
   casos: `View_Init` de una `View` nueva y `Camera_Init`.
2. La cámara queda a la cabeza de `g_pObjectList` (`g_pCameraObj`). Lo que se crea después se mete detrás de ella
   (`ObjList_InsertAfterCamera`) o al final de la lista (`ObjList_Append`): nunca delante.
3. `Camera_SetTarget(g_pCameraObj, g_pPlayerObj, NULL)`: handle del jugador en la cámara y de la cámara en
   `PlayerCtl.hCamera`.

En cada vida nueva, `InitNewLife` vuelve a llamar a `Camera_Init`.

**Por fotograma** (`Obj_UpdateAll`, primera de la lista):
1. `Camera_Update` (`onUpdate`), si hay objetivo:
   - `CAM_ANIM`: avanza la animación del modelo (`Obj_CheckAnimTriggers`, `Obj_UpdateAnim`, salvo en pausa) y
     `Camera_FromAnim` pone las metas. Sin modelo, vuelve a primera persona. En LEVEL2P, `CAM_BODY` →
     `Camera_FromTargetAnim`.
   - `Camera_StepOffsets` → `Camera_UpdateLookAt` (`look`, `side`) → `Camera_Follow` (ojo: `Obj.pos`, `Obj.move` o `animEye`).
   - Sacudida: mientras quedan `shakeFrames`, suma `shakeAmp` a la y del ojo, de `look` y de `side`, y luego
     `shakeAmp` cambia de signo y se parte por 2.
2. Tras el `onUpdate` y el movimiento, `Obj_UpdateAll` llama a `Camera_UpdateView` para todo objeto `TYPE_CAMERA`:
   llena `xform` (ojo: `animEye` en `CAM_ANIM`/`CAM_BODY`, si no `Obj.pos`), `Camera_BuildMatrix`, copia ojo, mirada,
   lateral, `viewDist` y el zoom del jugador a la `View`, y `View_BuildFrustum`.
3. Al dibujar: `DrawFrame` → `Frame_Begin(g_pCameraObj)`, que pone `SetGeomScreen` con el zoom del jugador y copia
   `xform` a `g_DrawCtx.cam`. Con ella se dibujan objetos y escenario; `Obj_BoundsInView`/`Box_InView` y
   `Compartment_CullTree` recortan con la `View`. `Obj_TickOffscreen` usa `Obj_InViewDist` (con `viewDist`) para la
   cuenta de fotogramas fuera de vista.

**Quién más la mueve**
- `Camera_Shake(cam, amplitud, fotogramas)`: explosiones cercanas (`explosion.c`), el V2 (`v2.c`, que también escribe
  `shakeAmp` a mano), el daño al jugador (`Player_OnDamage`, 0x14 y 0xA) y el disparo del arma fija (`prop.c`, 5 y 3).
- `FixedGun_Update`: al montar, pone a la altura del arma `eyeHeight`, `eyeOff.y`, `eyeGoal.y`, `lookHeight`, `lookOff.y` y
  `lookGoal.y`; luego el mando sube y baja `lookGoal.y` entre dos límites. Al bajarse, `Player_UpdateMounted` llama a
  `Camera_ResetOffsets`.
- `Player_Die` (LEVEL): si la cámara tiene esqueleto, `CAM_ANIM`, `offShift` 3, la cámara copia posición, giro, caja y
  suelo del jugador, se vuelve un objeto con gravedad y choques (`onTouch = Obj_Touches`, `onCollide = Obj_StopOnHit`) y
  elige su animación de muerte en `vars[2]`. Sin esqueleto, solo un fundido a negro.

**Al acabar**: `Camera_OnDelete` destruye y libera su `View` (`View_Delete(view, 3)`) y llama a `ObjectDeleteHandler`.

## Datos del disco

La cámara no tiene archivo propio. Del `.bsd` lee:
- `SceneDef.viewDist` (+0x590): distancia de visión (0 o menos, 0x1194).
- El `ObjDef` `MODEL_CAMERA`, si existe: su esqueleto y animaciones, y `ObjDef.throwJoint` (la articulación del ojo) con
  `throwPoint[0]` (mirada) y `throwPoint[1]` (lateral) (`Camera_FromAnim`). El formato de los `ObjDef` y su reubicación,
  en [`plataforma.md`, «Suposiciones de formato»](plataforma.md#suposiciones-de-formato).

## Ganchos para modificar

- **Altura del ojo en primera persona**: `Camera_ResetOffsets` (`eyeHeight` -0xF0, `lookHeight` -0xEE, mirada a 200 por
  delante y punto lateral a 200 de lado). Otros módulos usan `eyeHeight` para situar el ojo respecto a los pies del
  jugador (`matrix.c`, `obj_collide.c`, `particles.c`): cambiarlo los mueve con él.
- **Otra cámara (tercera persona, fija…)**: los modos `CAM_CHASE`, `CAM_OFFSET`, `CAM_FIXED` y los de mirada están
  escritos y nadie los usa. Basta con poner `mode` y los offsets (`eyeOff`/`eyeBase`, `lookOff`/`lookBase`) tras
  `Camera_Init`. Ojo: `Camera_UpdateView` toma el zoom del `PlayerCtl` del objetivo y `Frame_Begin` el de `g_pPlayerObj` (en
  LEVEL2P, el del objetivo de cada cámara), y
  `Gte_SetPlayerMatrix` dibuja el modelo del jugador con la matriz de vista sin traslación (pegado a la cámara) salvo en
  `CAM_ANIM`/`CAM_BODY`. `Obj_DefaultDraw` no dibuja el objeto de `hHidden`, que hoy nadie pone.
- **Distancia de visión**: `SceneDef.viewDist` por nivel, o el 0x1194 de `Camera_Init`. Es el plano lejano y el recorte
  por distancia de los objetos.
- **Campo de visión**: `View.ext` (en `Camera_Init`) junto con la distancia de proyección (`PlayerCtl.zoom`, que
  `Frame_Begin` pasa a `SetGeomScreen`). Si se cambia uno sin el otro, el recorte deja de coincidir con lo que se ve.
- **Sacudidas**: `Camera_Shake` con amplitud y fotogramas; +Y es abajo.
- **Plataforma**: `Camera_BuildMatrix`, `Camera_Follow`, `Camera_UpdateLookAt` y `Camera_FromAnim` usan el GTE; el
  inventario está en [`plataforma.md`](plataforma.md).

## LEVEL y LEVEL2P

`camera.c` y `view.c` de LEVEL2P son los de LEVEL (`#include "../level/camera.c"`), con estas diferencias:
- Dos cámaras: `CreateCamerasAndPlayers` crea `g_pCameraObj` y `g_pCameraObj2`, las dos a la cabeza de la lista, una por
  jugador. Cada `PlayerCtl.hCamera` apunta a la suya.
- Modo inicial `CAM_TWO_PLAYER`; ventana de media altura (`View.ext.y` 0xC0); `Camera_Create` llama además a
  `Obj_UpdateBounds`.
- Al morir: `CAM_BODY` (`Player_StartDeath`, [`src/level2p/player.c`](../../src/level2p/player.c)). `Camera_FromTargetAnim`
  toma ojo, mirada y lateral de la articulación `PlayerCtl.cam.joint` (`CamMount`) del cuerpo, y `Camera_UpdateLookAt`/
  `Camera_Follow` giran con `PlayerCtl.bodyMtx`. Hay código para `CAM_ANIM`, pero ese modo nunca se pone.
- `Obj_Touches` y `Obj_StopOnHit` solo existen en LEVEL.
- Dibujo ([`src/level2p/display.c`](../../src/level2p/display.c)): `DrawFrame` hace `Frame_Begin` con cada cámara (vista
  0 arriba, 1 abajo); la segunda copia antes el `viewDist` de la primera. `Frame_Begin` deja la cámara en `g_pDrawCamera`,
  que leen `Box_InView` y `Obj_DefaultDraw`. `Obj_TickOffscreen` prueba `Obj_InViewDist` contra las dos cámaras.

Más del modo de dos jugadores en [`dos_jugadores.md`](dos_jugadores.md).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Camera_Create` | [`camera.c`](../../src/level/camera.c) | objeto cámara, con modelo si el nivel lo trae, y su `View` |
| `Camera_Init` | [`camera.c`](../../src/level/camera.c) | valores iniciales: modo, offsets, `viewDist`, ventana |
| `Camera_ResetOffsets` | [`camera.c`](../../src/level/camera.c) | offsets por defecto de primera persona |
| `Camera_SetTarget` | [`camera.c`](../../src/level/camera.c) | a quién sigue (y `PlayerCtl.hCamera`) |
| `Camera_Update` | [`camera.c`](../../src/level/camera.c) | `onUpdate`: animación, metas, mirada, ojo, sacudida |
| `Camera_StepOffsets` | [`camera.c`](../../src/level/camera.c) | acerca los offsets a sus metas |
| `Camera_UpdateLookAt` | [`camera.c`](../../src/level/camera.c) | punto de mirada y lateral según el modo |
| `Camera_Follow` | [`camera.c`](../../src/level/camera.c) | posición del ojo según el modo |
| `Camera_FromAnim` | [`camera.c`](../../src/level/camera.c) | metas desde la articulación del modelo de la cámara |
| `Camera_FromTargetAnim` | [`camera.c`](../../src/level/camera.c) | LEVEL2P: metas desde el cuerpo del jugador |
| `Camera_PoseModel` | [`camera.c`](../../src/level/camera.c) | `onDraw` con modelo: solo calcula pose y vértices |
| `Camera_Shake` | [`camera.c`](../../src/level/camera.c) | pide una sacudida |
| `Camera_SetEyeExtra` | [`camera.c`](../../src/level/camera.c) | offset extra del ojo en persecución (solo lo llama `Camera_Init`) |
| `Camera_BuildMatrix` | [`camera.c`](../../src/level/camera.c) | matriz de vista desde ojo, mirada y lateral |
| `Camera_UpdateView` | [`camera.c`](../../src/level/camera.c) | `xform`, matriz y `View` del fotograma |
| `Camera_OnDelete` | [`camera.c`](../../src/level/camera.c) | `onDelete`: suelta la `View` |
| `Obj_Touches`, `Obj_StopOnHit` | [`camera.c`](../../src/level/camera.c) | LEVEL: choque de la cámara que cae al morir |
| `View_Init`, `View_Delete` | [`view.c`](../../src/level/view.c) | constructor y destructor de la vista |
| `View_BuildFrustum` | [`view.c`](../../src/level/view.c) | ejes, esquinas de la ventana y los planos |
| `Plane_FromPoints` | [`view.c`](../../src/level/view.c) | plano por el ojo y dos puntos |
| `Plane_CalcD` | [`view.c`](../../src/level/view.c) | término independiente del plano |
| `Vec_Normalize` | [`view.c`](../../src/level/view.c) | normaliza un `VECTOR` grande (16.16) |
| `Box_InView`, `Obj_BoundsInView` | [`matrix.c`](../../src/level/matrix.c) | recorte de cajas y objetos con la `View` |
| `Obj_InViewDist` | [`objects.c`](../../src/level/objects.c) | ¿dentro de la distancia de visión? (`Obj_TickOffscreen`) |
| `Frame_Begin` | [`display.c`](../../src/level/display.c) | copia `xform` al dibujo y pone la proyección |

## Rarezas del original

Las anota el código:
- `CAM_FOLLOW_LOOK`: el punto lateral se acerca restando `look`, no `side`.
- `CAM_SMOOTH_LOOK`: avanza `(lookGoal - lookOff) >> smoothLook` por fotograma, a ritmo fijo; no se acerca a `lookGoal`.
- `Camera_Create` solo usa el modelo `MODEL_CAMERA` si su índice es mayor que 0 (`defIdx > 0`).

## Para saber más

- research Z9 (la cámara es el primer objeto de la lista), Z10 (`CameraCtl`, `Camera_Update`), Z13 (`CamXform`,
  `View`, `DrawCtx.cam`), BO5 (`twist`).
- [`dibujo.md`](dibujo.md) (el fotograma y el recorte), [`jugador.md`](jugador.md) (muerte, zoom, arma fija),
  [`dos_jugadores.md`](dos_jugadores.md), [`objetos.md`](objetos.md), [`plataforma.md`](plataforma.md),
  [`guiones.md`](guiones.md).
