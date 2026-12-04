# IA

## Qué hace

La IA mueve y orienta a soldados y perros y les da percepción: si ven u oyen al jugador, si este les apunta, dónde hay
un sitio de cobertura. El arma fija también lleva AiBlock (para las consultas de su programa; `Ai_Step` corre para ella
como para todo objeto con IA). No hay un «cerebro» en C: las decisiones las toma el **programa de animación** de cada objeto ([animacion.md](animacion.md)), que pregunta con
órdenes (`AnimCmd_Query`, `AnimCmd_FindScenePoint`, `AnimCmd_GetScenePoint`…) y encarga comportamientos de movimiento con
`AnimCmd_SetBehaviour`. Esos comportamientos (perseguir, seguir una ruta, ir a un punto, bordear paredes) los corre
`Ai_Step` cada fotograma: giran al objeto (`rot.y`) y ajustan su escala de velocidad; el avance lo pone la propia
animación (`Obj_ApplyAnimMotion`). El comportamiento concreto de cada enemigo está en [enemigos.md](enemigos.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`ai_sight.c`](../../src/level/ai_sight.c) | cuadrante de un punto (`Obj_QuadrantOf`), línea de visión (`Ai_HasLineOfSight`), «estoy en la recta del arma del jugador» (`Ai_InSightsOf`), punto de aproximación a un punto de la escena (`Ai_SetScenePoint`), el más cercano de un tipo (`Obj_FindNearestOfType`, `Obj_FindNearest`), sonda de paso (`Obj_ProbeMove`), rutas (`Path_FindByKey`, `Path_NearestPoint`) |
| [`anim.c`](../../src/level/anim.c) | el paso de IA (`Ai_Step`) y sus comportamientos (`Ai_Chase`, `Ai_GoToPoint`, `Ai_GoToScenePoint`, `Ai_FollowPath`, `Ai_AvoidWalls`, `Ai_TurnToward`) y la búsqueda de punto de la escena (`Ai_FindScenePoint`) |
| [`anim_cmd.c`](../../src/level/anim_cmd.c) | percepción (`Ai_CanSee`), las órdenes de IA (`AnimCmd_SetBehaviour`, `AnimCmd_Query`, `AnimCmd_*ScenePoint`, `AnimCmd_GetQuadrant`, `AnimCmd_ProbeMove`, `AnimCmd_Alarm`) y `Ai_ReleaseScenePoint`, `Ai_ResetSize`, `Ai_ClearMoveFlags` |
| [`objects.c`](../../src/level/objects.c) | `AiBlock_Alloc` y la llamada a `Ai_Step` desde `Obj_UpdateAll` |

## Estructuras principales

Todas en `src/level/level.h`.

**`AiBlock`** (0x124 bytes, `Obj.ai`). Lo reservan a cero `AiBlock_Alloc` y solo tres creadoras de LEVEL
(`Enemy_Create`, `Dog_Create`, `FixedGun_Create`); en el resto, `Obj.ai` es `NULL`.

| campo | para qué |
|---|---|
| `modes` | comportamientos que corre `Ai_Step` (`AI_*`, abajo) |
| `status` | resultado del paso (`AIS_*`): lado del giro, paredes delante y a los lados |
| `targetObj` | objeto al que persigue o del que huye |
| `turnRate`, `slowDist`, `cruiseSpeed`, `speed` | giro máximo al perseguir, distancia a la que frena, velocidades |
| `pointIdx`, `target`, `approach`, `approachX/Z`, `heldPoint`, `arriveDist`, `pointDistVar` | ir a un punto de la escena: el punto, su destino, el punto de aproximación previo, el que tiene ocupado |
| `goalPoint`, `goalDistVar` | ir a un punto cualquiera (`SVECTOR *` guardado en `s32`) |
| `path`, `pathMode`, `waypoint`, `pathStep` | ruta de `g_Paths` y cómo se recorre (`PATH_FORWARD`, `PATH_BACKWARD`, `PATH_PINGPONG`) |
| `eyeJoint`, `detectRange`, `sightRange`, `fovHalf`, `aimSpread` | percepción: el ojo (articulación 0xD, fija) y los alcances, el medio campo (`fov` × 11) y la dispersión de la definición del enemigo (`EntityDefEnemy`); el arma fija pone valores fijos |
| `radius`, `boundRadius`, `wallRadius` | radios del objeto al crearlo, para devolverlos (`Ai_ResetSize`) |
| `wallSide`, `wallReverse`, `wallProbe[2]`, `wallProbeBase[2]`, `walls` (`AiWalls`) | bordear paredes: lado, sentido, alcance de la sonda y las paredes que vio `Obj_SlideOnWalls` |
| `savedPos` | posición guardada (variable `VAR_SYSTEM + SYS_SAVED_POS`) |

Bits de `AiBlock.modes`: `AI_CHASE` (1, `Ai_Chase`), `AI_PATH` (2, `Ai_FollowPath`), `AI_WALLS` (4, `Ai_AvoidWalls`),
`AI_SCENE_POINT` (0x800, `Ai_GoToScenePoint`), `AI_POINT` (0x1000, `Ai_GoToPoint`), `AI_CHASE2` (0x4000, `Ai_Chase` de
espaldas); `AI_UNUSED400` (0x400) solo se borra. `AI_MOVES` son los que mueven y se excluyen entre sí.

**`ScenePoint`** (0x34, `SceneCtl.points`, `numPoints`). Un sitio del nivel (cobertura, puesto) que solo ocupa un objeto a
la vez: `pos`, `rot` (giro del que lo ocupa), `dir` (hacia dónde mira), `kind` (clases de objeto que lo pueden usar, por
bits), `side` (por qué lado se entra: 1, 2 o 4 directo), `id`, `entity` (índice de su entidad), `hUser` (handle del
ocupante) y dos datos solo para los guiones (`scriptVar`, `scriptParam`).

**`Path`** y **`PathPoint`** (`g_Paths`, `g_PathCount`). Rutas con clave (`key`) y puntos de 0x14 bytes (`x`, `y`, `z`);
las monta `LoadPaths` ([`spawn.c`](../../src/level/spawn.c)) desde `SceneDef.paths`.

Bits de `Obj.state` que pone la IA y que miran los disparadores de animación: `ST_TARGET_GONE` (el perseguido ya no
está), `ST_POINT_REACHED`, `ST_PATH_START`, `ST_PATH_END`.

## Flujo

**Al crear** (LEVEL): la creadora del enemigo pide `AiBlock_Alloc`, pone `eyeJoint` a 0xD, copia de su definición los
alcances y `fovHalf` y guarda los radios del objeto ([enemigos.md](enemigos.md)); `FixedGun_Create` pone alcances fijos
(3000) y `fovHalf` 0x200.

**Por fotograma**: `Obj_UpdateAll` → `onUpdate` del objeto (`Obj_CheckAnimTriggers` + `Obj_UpdateAnim`: aquí el
programa pregunta y cambia `modes`) → `Obj_Move` (que llama a `Obj_SlideOnWalls` y deja las paredes en `AiBlock.walls`)
→ `Ai_Step` si `obj->ai` no es `NULL` y el objeto no está borrado.

`Ai_Step` guarda la posición (`last`), limpia el lado del giro y, según `modes`, en este orden:
1. `AI_CHASE` / `AI_CHASE2` → `Ai_Chase` (hacia `targetObj`, o dándole la espalda);
2. `AI_POINT` → `Ai_GoToPoint` (escribe la distancia que falta en la variable `goalDistVar`);
3. `AI_SCENE_POINT` → `Ai_GoToScenePoint` (primero al punto de aproximación, luego al destino; distancia en
   `pointDistVar`);
4. `AI_WALLS` sin ningún modo que mueva → `Ai_AvoidWalls`;
5. `AI_PATH` → `Ai_FollowPath` (avanza de punto si el actual queda cerca, a menos de 76, o ya pasado).

Todos menos el 4 acaban en `Ai_TurnToward`: gira como mucho `turn` por fotograma hacia el destino (más suave de lejos) y, dentro
de `slowDist`, baja `Obj.velScale` y los radios en proporción a la distancia. Si `AI_WALLS` está encendido,
`Ai_AvoidWalls` puede cambiar la orientación: se pone paralelo a la pared de delante o de un lado.

**Percepción** (desde el programa, con `AnimCmd_Query`):
- `QRY_SEES_NEAR`, `QRY_SEES`, `QRY_SEES_IGNORE_OBJS` → `Ai_CanSee`: el ojo es la articulación `eyeJoint`; ve al blanco a la
  altura de su cabeza (la mitad si lleva `OBJ2_CROUCHED`) si está dentro del alcance (`detectRange` o `sightRange`; con
  `QRY_SEES_NEAR` y `QRY_SEES`, tres cuartos con el jugador agachado: `PL_CROUCHED`) y del medio campo `fovHalf` (también
  con `QRY_SEES_IGNORE_OBJS`), sin un objeto `OBJ2_BLOCKS_SIGHT` en medio
  (salvo con `QRY_SEES_IGNORE_OBJS`) y con un rayo libre contra el escenario (`World_TraceLine`, trazado del blanco al ojo).
- `QRY_HEARS`: alguna voz 3D de menos de 0x3C de edad que no sea suya dentro de `detectRange` (3000 sin IA).
- `QRY_IN_SIGHTS` → `Ai_InPlayerSights` → `Ai_InSightsOf`: la recta del arma del jugador, trazada por su centro, pasa a
  menos de `boundRadius` (delante o detrás).
- `QRY_DIST`, `QRY_ANGLE`, `QRY_OBJ`…: distancia aproximada (`Vec_ApproxLen`), ángulo (`Obj_AngleTo`), el objeto.
- Variables de sistema de `Obj_GetVar` (`SYS_PLAYER_BEHIND`, `SYS_PLAYER_SEES`, `SYS_SOLDIERS_NEAR`, `SYS_DY_PLAYER`…).

**Puntos de la escena**: `AnimCmd_FindScenePoint` → `Ai_FindScenePoint` elige el más cercano de las clases pedidas que
quede más cerca del objeto que del jugador, a menos de 10000 de este y de cara a él (con `mask` 8, sin esas dos
condiciones), saltando los ocupados. `AnimCmd_SetBehaviour(AI_SCENE_POINT)` → `Ai_SetScenePoint` calcula el destino y el
punto de aproximación (a 100 del lado de entrada; directo si está a menos de 250). `AnimCmd_SnapToScenePoint` lo coloca
y le pone `OBJ2_AT_POINT`; `AnimCmd_GetScenePoint(POINT_COVER)` dice si el punto sirve de cobertura frente al jugador;
`Ai_ReleaseScenePoint` lo suelta.

**Alarma** (LEVEL): `AnimCmd_Alarm` crea la alarma de un punto (`Alarm_Create`), apunta `g_AlarmPoint`, pide `REQ_ALARM` a
los demás soldados vivos y manda `MSG_ALARM` (por la cola, a quien lo tenga registrado) con cada objeto de la entidad del
punto como emisor. Solo si no suena ya una (`g_AlarmPoint` menor que 0).

## Datos del disco

- Puntos de la escena: sección `points` de `SceneDef` (`PointHdr` + `ScenePoint[]`).
- Rutas: sección `paths` de `SceneDef` (`LoadPaths`).
- Alcances, campo de visión y dispersión: la definición de entidad del enemigo (`EntityDefEnemy`), ver
  [escena.md](escena.md) y [enemigos.md](enemigos.md).
- Lo que hace cada enemigo con todo esto: su programa de animación en el `.bsd` ([animacion.md](animacion.md)).

Los punteros de estas secciones que se reubican están en [plataforma.md](plataforma.md) («Suposiciones de formato»).

## Ganchos para modificar

- **Comportamiento de un enemigo**: su programa de animación (órdenes 46, 47, 50–55, 58, 62 y 73), no el C.
- **Percepción**: `Ai_CanSee` (ángulo, alcance, bloqueo), los alcances de la definición del enemigo, el factor de tres
  cuartos con el jugador agachado en `AnimCmd_Query`, el alcance de oído (`hearRange`, 0xBB8 sin IA).
- **Giro y frenado**: `Ai_TurnToward` (reducción del producto vectorial: entre 4 más allá de 2000, entre 2 más cerca);
  giro fijo de 0x100 en `Ai_GoToPoint`/`Ai_GoToScenePoint` y de 0xC0 en `Ai_FollowPath`.
- **Elección de cobertura**: `Ai_FindScenePoint` (10000, producto mayor que 100) y el caso `POINT_COVER` de
  `AnimCmd_GetScenePoint` (3500, o 7000 en los de clase 0x10; 600 de cerca; 90°).
- **Un comportamiento nuevo**: un bit libre de `AiBlock.modes`, su `case` en `AnimCmd_SetBehaviour` y su llamada en
  `Ai_Step`. La variable de cada comportamiento va en `AiBlock +0x50 + 4 × su bit` (`chaseVar`, `pointDistVar`,
  `goalDistVar`; `Ai_Step` las lee como `e[bit + 1]`): los bits libres 0x8–0x200 y 0x10000 caen en rellenos de
  `AiBlock`; 0x2000 y 0x8000 ya son órdenes de `AnimCmd_SetBehaviour` (pausar la ruta, parar todo) y con 0x20000 o más
  la variable pisaría `last`, `target`…

Trampas:
- En `Ai_TurnToward`, fuera de `slowDist` se devuelve `boundRadius` y no `wallRadius`, que se queda reducido (lo dice su
  comentario).
- `AiBlock.speed` y `cruiseSpeed` no mueven nada: solo llegan al parámetro sin usar de `Ai_AvoidWalls`.
- `Ai_HasLineOfSight` y el resto leen `obj->ai` sin mirar si es `NULL`; los que llaman a `Ai_CanSee` leen antes
  `obj->ai->…Range`. Un objeto sin `AiBlock` no debe usar las órdenes de percepción con alcance.
- `goalPoint` y el objeto de `QRY_OBJ` se guardan como `s32`: un puerto de 64 bits los rompe ([plataforma.md](plataforma.md)).

## LEVEL y LEVEL2P

`src/level2p/ai_sight.c`, `anim.c` y `anim_cmd.c` incluyen los de LEVEL. En LEVEL2P no hay `AiBlock_Alloc` y ningún
objeto tiene `AiBlock`: el código de IA está pero no se ejecuta (nota de `AiBlock` en `level.h`). Diferencias de código:
`Ai_InPlayerSights` usa el jugador más cercano (`NearestPlayer`); en `Ai_InSightsOf` la altura del ojo es la de la cámara
de `obj`; `Ai_FindScenePoint` mide dos veces al jugador 1 (el mínimo es el mismo); `POINT_COVER` toma la distancia del
jugador más cercano y el ángulo del 2; la orden 73 no hace nada ni avanza (`AnimCmd_Nop73`); `SYS_ALARM_POINT` y `SYS_ALERT_POS`
devuelven `g_ScriptVar9` y `g_ScriptVar14`.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Ai_Step` | [`anim.c`](../../src/level/anim.c) | paso de IA: corre los comportamientos de `modes` |
| `Ai_Chase` | [`anim.c`](../../src/level/anim.c) | gira hacia `targetObj` o le da la espalda |
| `Ai_GoToPoint` | [`anim.c`](../../src/level/anim.c) | va a un punto y marca la llegada |
| `Ai_GoToScenePoint` | [`anim.c`](../../src/level/anim.c) | va a un punto de la escena por su aproximación |
| `Ai_FollowPath` | [`anim.c`](../../src/level/anim.c) | sigue una ruta |
| `Ai_AvoidWalls` | [`anim.c`](../../src/level/anim.c) | se pone paralelo a la pared |
| `Ai_TurnToward` | [`anim.c`](../../src/level/anim.c) | giro limitado y frenado |
| `Ai_FindScenePoint` | [`anim.c`](../../src/level/anim.c) | busca un punto libre de la escena |
| `Obj_AngleTo` | [`anim.c`](../../src/level/anim.c) | ángulo hacia otro objeto |
| `Ai_CanSee` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | ¿ve al blanco? |
| `AnimCmd_Query` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | orden 46: consultas de percepción |
| `AnimCmd_SetBehaviour` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | orden 47: arranca o para un comportamiento |
| `Ai_ReleaseScenePoint`, `Ai_ResetSize`, `Ai_ClearMoveFlags` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | soltar el punto, devolver radios, quitar los modos que mueven |
| `AnimCmd_GetScenePoint`, `AnimCmd_SetScenePoint`, `AnimCmd_SnapToScenePoint`, `AnimCmd_AimScenePoint` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | órdenes 52–54 y 58: puntos de la escena |
| `AnimCmd_Alarm` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | orden 73: alarma (LEVEL) |
| `Obj_QuadrantOf` | [`ai_sight.c`](../../src/level/ai_sight.c) | delante, detrás o a qué lado queda un punto |
| `Ai_HasLineOfSight` | [`ai_sight.c`](../../src/level/ai_sight.c) | línea libre desde el ojo, con alcance |
| `Ai_InSightsOf`, `Ai_InPlayerSights` | [`ai_sight.c`](../../src/level/ai_sight.c) | ¿pasa por él la recta del arma del otro (delante o detrás)? |
| `Ai_SetScenePoint` | [`ai_sight.c`](../../src/level/ai_sight.c) | destino y aproximación de un punto |
| `Obj_FindNearestOfType`, `Obj_FindNearest` | [`ai_sight.c`](../../src/level/ai_sight.c) | el más cercano por tipo o por banderas |
| `Obj_ProbeMove` | [`ai_sight.c`](../../src/level/ai_sight.c) | ¿hay paso y suelo en esa dirección? |
| `Vec_ApproxLen` | [`ai_sight.c`](../../src/level/ai_sight.c) | longitud aproximada |
| `Path_FindByKey`, `Path_NearestPoint` | [`ai_sight.c`](../../src/level/ai_sight.c) | rutas |
| `AiBlock_Alloc` | [`objects.c`](../../src/level/objects.c) | reserva el bloque de IA |
| `LoadPaths` | [`spawn.c`](../../src/level/spawn.c) | monta `g_Paths` |
| `Obj_SlideOnWalls` | [`walls.c`](../../src/level/walls.c) | sonda de paredes que lee `Ai_AvoidWalls` |

## Para saber más

- research Z10 (`AiBlock`), Z12 (comportamientos y rutas), Z17 (percepción y `AnimCmd_Query`), AD3 (alcances desde la
  definición del enemigo), AE2 y AF3 (bordear paredes, `savedPos`, `walls`), AK1 (`ScenePoint.rot`).
- [animacion.md](animacion.md) (el programa que manda), [enemigos.md](enemigos.md), [objetos.md](objetos.md),
  [escena.md](escena.md).
