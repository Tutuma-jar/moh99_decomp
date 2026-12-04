# Objetos y entidades

## Qué hace

Todo lo que se mueve o se dibuja en un nivel es un `Obj`: el jugador, la cámara, los soldados y perros, los proyectiles,
los objetos del escenario, los efectos, la alarma y hasta la escena misma. El código de `objects.c` (`objects.cpp` en el
original) reserva cada objeto con sus bloques propios, lo da de alta en la tabla de handles, lo enlaza en una lista y la
recorre una vez por fotograma para actualizar (manejador `onUpdate`, movimiento, IA, matriz) y otra para dibujar
(`onDraw`). Cada clase de objeto se distingue por su `type` (`TYPE_*`), sus banderas, su bloque `ctl` y los punteros a
función que le pone su creadora. Las entidades de la escena (el `.bsd`) son las que piden crear la mayoría de los objetos:
de eso se ocupa [`spawn.c`](../../src/level/spawn.c), descrito en [escena.md](escena.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`objects.c`](../../src/level/objects.c) | creación (`Obj_Create`, `Obj_InitDefaults`, `InitRenderObject`), lista (`ObjList_*`), pasada de actualización (`Obj_UpdateAll`), movimiento (`Obj_Move`), choques entre objetos (`Obj_CollideAll`), dibujo (`Obj_DrawAll`, `Obj_DefaultDraw`, `Obj_DrawModel`), borrado (`Obj_Delete`, manejadores `*DeleteHandler`) y handles (`Handle_*`) |
| [`builtin.c`](../../src/level/builtin.c) | el reparto por tipo: `SpawnBuiltin` (jugador, escalera) y `SpawnByType` (las clases que vienen de un `ObjDef`); la escalera (`Ladder_*`) |
| [`enemy_pool.c`](../../src/level/enemy_pool.c) | reservas fijas de soldados y perros (`EnemyObjPool_*`, `EnemyMeshPool_*`; solo LEVEL las usa) |
| [`free_later.c`](../../src/level/free_later.c) | liberación diferida (`Mem_FreeLater`, `FreeLater_Update`) que usan los `onDelete` |
| [`prop.c`](../../src/level/prop.c) | ejemplos sencillos de creadora: `AnimProp_Create`, `SolidProp_Create`, `Prop_Create`, `BoxProp_Create` |
| `src/level/level.h` | `Obj`, `ObjDef`, `RenderObj`, `ObjPart`, las clases `*Ctl` y las constantes `TYPE_*`, `OBJ_*`, `OBJ2_*`, `ST_*`, `REQ_*`, `RENDER_*` |

## Estructuras principales

Todas en `src/level/level.h`.

**`Obj`** (0x3CC bytes en LEVEL; en LEVEL2P lleva además `boundsStamp` y todo lo que sigue se corre 4). El objeto genérico.

| campo | para qué |
|---|---|
| `handle`, `next` | su handle (índice en `g_ObjectTable` y generación) y el siguiente de `g_pObjectList` |
| `type`, `flags`, `flags2`, `collideMask` | tipo (`TYPE_*`), banderas `OBJ_*` y `OBJ2_*`, y los bits de `flags` de los objetos con los que choca |
| `state`, `request`, `scriptFlags` | bits que miran los disparadores de animación: `ST_*` (choques, golpes, IA), `REQ_*` (peticiones) y los del guion |
| `vars[40]`, `varBits[1]` | las variables del objeto (`Obj_SetVar`/`Obj_GetVar`, ver [animacion.md](animacion.md)) |
| `render`, `chan[2]`, `numTriggers` | objeto de dibujo y los dos canales del programa de animación |
| `pos`, `rot`, `scale`, `vel`, `speed`, `accel`, `maxSpeed`, `spin`, `move` | posición y ángulos (16.16), velocidad en ejes del objeto, giro por fotograma y desplazamiento pendiente (los aplica `Obj_Move`) |
| `hParent`, `rideFlags`, `hAttach`, `attachJoint` | montado sobre otro objeto, o pegado a una articulación de otro |
| `onUpdate`, `onDraw`, `onDamage`, `onCollide`, `onTouch`, `onDelete` | los manejadores de la clase (abajo) |
| `ctl`, `ai`, `entity` | bloque propio de la clase, bloque de IA (`AiBlock`, [ia.md](ia.md)) y entidad de la escena de la que salió |
| `parts`, `numParts`, `planes`, `numPlanes` | piezas de choque (`ObjPart`) y caras de su caja de choque (`BoxPlane`) |

**`ObjDef`** (0x100 bytes, `g_pObjDefs`; `ObjDef_Find`/`ObjDef_Get`). La definición de un modelo leída del `.bsd`: `id`
(hash del nombre), geometría (`tris`, `verts`, `normals`, `colors`), esqueleto (`anim`, `bones`, `skinMesh`, `skinVerts`),
programas de animación (`anims`, `numAnims`, `firstAnim`), disparadores iniciales (`triggers`, `numTriggers`), plantillas
de piezas (`parts`, `numParts`), `height`, `scale` y **`type`** (+0xFC): el `TYPE_*` del objeto que se crea con ella.

**`RenderObj`** (0xB0, detrás del `Obj` en el mismo bloque). Lo monta `InitRenderObject` desde un `ObjDef`: el bloque `buf`
con las copias propias (vértices, colores, normales, tabla de ordenación de 0x1000 bytes, poses), lo que comparte con el
`ObjDef` según `flags` (`RENDER_SHARE_*`, `RENDER_NO_OT`, `RENDER_NO_PREV`), la pose que se muestra (`sel[0]`), la mezcla
(`blend`, `prevPose`) y el esqueleto (`skel`, `poseAnims`, `pose`, `jointPos`). Lo libera `FreeRenderObject`.

**`ObjPart`** (0x48). Una pieza de choque: esfera (`radius`) en el medio de dos articulaciones (`joint0`, `joint1`) o en un
punto fijo (`offset`), su clase (`kind`: `PART_*`, cuánto daño recibe o si golpea) y su daño. Se copian de `ObjDef.parts`.

**Bloques `ctl`**. Cada clase tiene el suyo, reservado por `Obj_Create` detrás del objeto (`ctlSize`) y apuntado por
`Obj.ctl` (`void *`): `CameraCtl`, `PlayerCtl`, `EnemyCtl`, `ProjectileCtl`, `PickupCtl`, `SceneCtl`, `AlarmCtl`,
`LadderCtl`, `ExplosionCtl`, `DebrisCtl`, `SparksCtl`, `BurstCtl`, `V2Ctl`, `ScreenFadeCtl`, `ScreenFlashCtl`,
`DelayedSoundCtl`, `SmokeEmitter`… En el `.h`, casi todos llevan delante la nota `Clase de Obj.ctl: la reserva Obj_Create en
X_Create` (con su tamaño y «visto también en ejecución» en `CameraCtl`, `PlayerCtl` y `DelayedSoundCtl`), que dice qué
creadora lo usa; `EnemyCtl` y
`LadderCtl` no la llevan. `PlayerCtl`, `PickupCtl` y `EnemyCtl` tienen una versión distinta en LEVEL2P.

**Manejadores** (los pone la creadora; `Obj_InitDefaults` los deja a `NULL`):

| campo | quién lo llama | firma |
|---|---|---|
| `onUpdate` | `Obj_UpdateAll`, una vez por paso | `(obj)` |
| `onDraw` | `Obj_DrawAll` | `(obj, ctx)`; lo normal es `Obj_DefaultDraw` |
| `onTouch` | `Obj_CollideAll`, al tocarse las esferas de límites | `(self, otro)` |
| `onDamage` | `Obj_CollideAll`, al tocarse dos piezas | `(self, pieza, causante, pieza del causante)`; el genérico es `Obj_DefaultOnDamage` ([`obj_collide.c`](../../src/level/obj_collide.c)) |
| `onCollide` | `Obj_UpdateAll`, si `Obj_Move` choca con el escenario; `Obj_CollideAll`, con 0, en la bala con `OBJ2_HIT_PENDING` | `(obj, COLL_*)` |
| `onDelete` | `Obj_Delete` | `(obj)`; `ObjectDeleteHandler` o `SimpleObjectDeleteHandler` |

## Flujo

**Al crear** (desde una entidad: [escena.md](escena.md)):

1. `Entity_Spawn` → `SpawnEntityDef(objDefs[1])` → `ObjDef_Find` → `Entity_SpawnPosed` → `SpawnByType`, que elige la
   creadora por `ObjDef.type`. El jugador y la escalera van por `SpawnEntity` → `SpawnEntityByType` → `SpawnBuiltin`
   (tipos 1 y 0x4C).
2. La creadora (`X_Create(Entity *, ObjDef *)`) llama a
   `Obj_Create(createFlags, ctlSize, model, renderFlags, numParts, numTriggers, numPlanes, objDef)`:
   - un solo bloque de `sizeof(Obj) + ctlSize [+ sizeof(RenderObj)] + piezas + planos + 2 × disparadores`, con `calloc`
     (soldados y perros, de `EnemyObjPool_Alloc`);
   - `Handle_Register` (alta en `g_ObjectTable`), reparto del bloque, `Obj_InitDefaults` y, si hay modelo,
     `InitRenderObject`. Si falla el modelo se libera todo y devuelve `NULL`.
3. La creadora pone `type`, banderas, `collideMask`, manejadores y su `ctl`.
4. Antes de volver, `Entity_SpawnPosed`/`SpawnEntityByType` arrancan la animación inicial (`Obj_SetAnim(firstAnim)` +
   `Obj_UpdateAnim`). Quien la llamó enlaza el objeto en la lista: `ObjList_InsertAfterCamera` (lo normal) u
   `ObjList_Append` (proyectiles). `Obj_Create` no lo hace. Luego (`SpawnEntity`, `SpawnEntityDef`) `ENT_SPAWNED`,
   `Obj.entity`, `Msg_Initialize` y `Obj_PlaceAtEntity`.

**Por fotograma** (`MainLoop`, [`main_loop.c`](../../src/level/main_loop.c); si el juego va retrasado, el paso de objetos se repite una
vez más por fotograma de retraso, hasta 3: 4 pasos como mucho):

1. `Obj_UpdateAll(g_pObjectList)`: `g_ObjUpdateStamp++`; en LEVEL, `Enemy_AlertStep`. Para cada objeto aún no
   actualizado: primero su padre (`hParent`, con una pila de 16); `Obj_ClearPartsTouched`; arrastre por el padre si va
   montado (`RIDE_ON`); si tiene `onUpdate` (sin él, nada de lo que sigue hasta la matriz): `onUpdate`; borra `state`,
   `request` y `scriptFlags`; posición pegada a la articulación de `hAttach`
   o, si no y sin `OBJ_FROZEN`, `Obj_Move` (y `Obj_CheckTriggers` si es jugador o actor; `onCollide` si chocó); `Ai_Step`
   si tiene `ai`; `Obj_UpdateMatrix`; `Player_UseWeapon` en el jugador; `Obj_UpdateBounds` (LEVEL2P: `Obj_TrackBounds`).
   La cámara llama a `Camera_UpdateView` cada vez que pasa.
2. `Obj_CollideAll(g_pObjectList)`: choques entre objetos (`onTouch`, `onDamage`; las balas trazan su recorrido).
3. `DrawFrame` → `Obj_DrawAll(&g_DrawCtx, g_pObjectList)` (en LEVEL2P una vez por pantalla): el `onDraw` de cada uno y el
   borrado de los `OBJ_DELETE_OFFSCREEN` vistos alguna vez que agotaron `offscreenLeft` (avisan a su entidad con
   `MSG_OFFSCREEN`).

Lo normal en un `onUpdate` animado es `Obj_CheckAnimTriggers(obj); Obj_UpdateAnim(obj);` (`AnimProp_Update`): el
programa de animación mueve el objeto y la IA; ver [animacion.md](animacion.md).

**Al borrar**: `Obj_Delete` marca `OBJ_DELETED`, apunta en la entidad si muere para siempre (`ENT_DEAD`: clases 2, 3 y 6
sin `respawns` y con `OBJ_DEAD`) y le quita `ENT_SPAWNED`, suelta su sonido (`Sound_DetachObj`), lo saca de la lista,
marca su handle (`Handle_MarkForDelete`) y llama a `onDelete`. La memoria la suelta `onDelete`:
`SimpleObjectDeleteHandler` quita sus registros de mensajes, libera el `AiBlock` y el objeto con `Mem_FreeLater` (dos
fotogramas después); `ObjectDeleteHandler` además `FreeRenderObject`. Los de soldados y perros devuelven su plaza
(`EnemyObjPool_Release`). En los ratos de espera del VSync (`Frame_IdleStep`, [`idle.c`](../../src/level/idle.c)),
`Handle_DeleteMarked` vacía los huecos marcados de `g_ObjectTable` y pone a `NULL` los punteros globales que los
apuntaban (`g_pCameraObj`, `g_pPlayerObj`, `g_pSceneObj`…).

## Handles

Un handle es un `s32`: índice en `g_ObjectTable` en la mitad baja y generación en la alta (`Handle_Make`). Los objetos se
guardan unos a otros así (`hParent`, `hAttach`, `CameraCtl.hTarget`, `ScenePoint.hUser`…), no por puntero.
`inl_ObjFromHandle` (`inlines.h`) y `ObjFromHandle` (`level.h`) dan el puntero (NULL si el handle es 0) sin mirar la generación; `Handle_IsStale` dice si el handle es
nulo o de otra generación, y `Handle_Set` guarda el de un objeto. `Handle_IsStale` también compara la primera palabra
del objeto con `0xDEDEDEDE`; ningún código del juego ni el `free` del SLUS escribe ese valor (`grep -rni dede src/ asm/`).

## Datos del disco

Los objetos no tienen archivo propio: sus modelos son los `ObjDef` de la escena (`.bsd`), que reubica `ObjDef_Relocate`
([`load_scene.c`](../../src/level/load_scene.c)). Los campos que pasan de desplazamiento a puntero están en
[plataforma.md](plataforma.md) («Suposiciones de formato»). Las definiciones de entidad que eligen qué `ObjDef` se crea
están en [escena.md](escena.md).

## Ganchos para modificar

- **Añadir un tipo de objeto**:
  1. Un `TYPE_*` nuevo en `level.h` y, si lleva estado propio, su `XCtl` en `level.h` (con la nota `Clase de Obj.ctl`).
  2. Una creadora `Obj *X_Create(Entity *ent, ObjDef *def)` como `AnimProp_Create`: `Obj_Create(CREATE_RENDER |
     CREATE_PARTS, sizeof(XCtl), def->id, flags de dibujo, 0, disparadores, planos, def)`, y luego `type`, `flags`,
     `flags2`, `collideMask`, `onUpdate`, `onDraw = Obj_DefaultDraw`, `onDelete = ObjectDeleteHandler` (o
     `SimpleObjectDeleteHandler` sin modelo), y si hace falta `onDamage`, `onTouch`, `onCollide`.
  3. Un `case` en `SpawnByType` ([`builtin.c`](../../src/level/builtin.c)) para que lo cree una entidad cuyo `ObjDef`
     tenga ese `type` en +0xFC; o crearlo desde código y enlazarlo con `ObjList_InsertAfterCamera`.
  4. Con IA (solo LEVEL): `obj->ai = AiBlock_Alloc()` y rellenar sus alcances ([ia.md](ia.md)).
- **Cambiar el comportamiento de una clase**: su `onUpdate`/`onDamage`/`onTouch`, o su programa de animación en el
  `.bsd` ([animacion.md](animacion.md)). El daño genérico está en `Obj_DefaultOnDamage` y `Obj_Hurt`.
- **Gravedad**: en `Obj_Move`, `vel.y += 0x20000` hasta `0x4B0000` (con `PL_CHEAT_JUMP` en LEVEL o `POWER_AIR` en LEVEL2P,
  `0x2000` hasta `0x4B000`), con `OBJ_GRAVITY` y sin suelo.
- **Distancia de borrado fuera de vista**: `Obj_InViewDist` (con `CameraCtl.viewDist`) y `offscreenFrames`.

Trampas:
- `g_ObjectTable` tiene 0x100 huecos (`Handle_Register`). Llena, el objeto nuevo se queda con el handle que tenía (0,
  de `calloc`), que equivale a «ninguno».
- La pila de padres de `Obj_UpdateAll` es `Obj *stack[16]` sin comprobación: una cadena de `hParent` de más de 16 la
  desborda.
- Un objeto o un `ObjDef` de `TYPE_SOLDIER` o `TYPE_DOG` va a las reservas fijas (5 plazas de 0x280C bytes para el
  objeto y 5 de 0x1300 para el búfer del modelo), sin mirar el tamaño pedido; en LEVEL2P esas reservas no se usan y
  `Obj_Create`/`InitRenderObject` dan `NULL`. Una clase nueva no debe reutilizar esos dos tipos.
- `Obj_Create` con `model` da por mala la definición de índice 0 (`defIdx <= 0`).
- `Obj_Create` sin modelo ni `objDef` (`model == -1`, como `Ladder_Create`) lee `def->type` de `NULL` (+0xFC); igual
  `FreeRenderObject` con `obj == NULL` lee `obj->type` (lo dice su comentario). En la PS1 es memoria baja y no falla; en
  un puerto, sí ([plataforma.md](plataforma.md)).
- Memoria: cada objeto sale del heap salvo soldados y perros ([memoria.md](memoria.md): el margen de heap en los
  niveles es de decenas de KB).

## LEVEL y LEVEL2P

`src/level2p/objects.c` incluye `src/level/objects.c`. Cambia en LEVEL2P:
- Dos cámaras (`g_pCameraObj2`) y dos jugadores (`g_pPlayerObj2`): `ObjList_InsertAfterCamera` enlaza detrás de la
  segunda; `Obj_TickOffscreen` solo cuenta fuera de vista si ninguna cámara lo ve; `Handle_DeleteMarked` limpia
  también los punteros del segundo jugador y la segunda cámara.
- `Obj_DefaultDraw` dibuja del otro jugador su cuerpo entero (`PlayerCtl.body`, `Player_PoseBody`) y no las manos;
  `Obj_DrawModel` usa `g_pViewPlayer`. `Player_UpdateBodyMatrix` existe solo aquí.
- Sin soldados ni perros: `SpawnByType` solo crea `TYPE_SOLID_PROP`; sin `AiBlock_Alloc`, `Obj_OnGoalSet` ni
  `Enemy_AlertStep`.
- `Obj_Move` aplica el empuje del potenciador de fuerza (`g_PushDir`, `SetPushDir`); `ObjDef_Get`/`ObjDef_Find` miran
  también las definiciones añadidas (`g_ExtraObjDefs`, `LoadExtraObjDefs`); `Obj.boundsStamp` y `Obj_TrackBounds`.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Obj_Create` | [`objects.c`](../../src/level/objects.c) | reserva el objeto con sus bloques y lo da de alta |
| `Obj_InitDefaults` | [`objects.c`](../../src/level/objects.c) | valores iniciales: sin manejadores, salud 100, escala 1 |
| `InitRenderObject` | [`objects.c`](../../src/level/objects.c) | monta el `RenderObj` desde un `ObjDef` |
| `RenderObj_InitByType` | [`objects.c`](../../src/level/objects.c) | `InitRenderObject` por id de modelo |
| `FreeRenderObject` | [`objects.c`](../../src/level/objects.c) | libera el modelo y el de sus piezas |
| `ObjDef_Find`, `ObjDef_Get` | [`objects.c`](../../src/level/objects.c) | definición de modelo por id y por índice |
| `ObjList_InsertAfterCamera`, `ObjList_Append`, `ObjList_Remove` | [`objects.c`](../../src/level/objects.c) | la lista de objetos |
| `Obj_UpdateAll` | [`objects.c`](../../src/level/objects.c) | la pasada de actualización |
| `Obj_Move` | [`objects.c`](../../src/level/objects.c) | movimiento del fotograma con choques contra el escenario y el suelo |
| `Obj_CollideAll` | [`objects.c`](../../src/level/objects.c) | choques entre objetos |
| `Obj_DrawAll` | [`objects.c`](../../src/level/objects.c) | la pasada de dibujo y el borrado fuera de vista |
| `Obj_DefaultDraw`, `Obj_DrawModel` | [`objects.c`](../../src/level/objects.c) | `onDraw` genérico: pose, recorte y `RenderObj_Draw` |
| `Obj_InViewDist`, `Obj_TickOffscreen` | [`objects.c`](../../src/level/objects.c) | distancia de vista y cuenta fuera de pantalla |
| `Obj_UpdateMatrix`, `Obj_RotMatrix` | [`objects.c`](../../src/level/objects.c) | matriz del objeto |
| `Obj_Delete` | [`objects.c`](../../src/level/objects.c) | borrado diferido |
| `SimpleObjectDeleteHandler`, `ObjectDeleteHandler` | [`objects.c`](../../src/level/objects.c) | los `onDelete` genéricos |
| `Obj_FindByType` | [`objects.c`](../../src/level/objects.c) | objeto vivo por tipo e instancia |
| `SpawnEntityByType`, `Entity_SpawnPosed` | [`objects.c`](../../src/level/objects.c) | crean y arrancan la animación inicial |
| `AiBlock_Alloc` | [`objects.c`](../../src/level/objects.c) | bloque de IA (LEVEL) |
| `Obj_OnGoalSet` | [`objects.c`](../../src/level/objects.c) | aviso de destino nuevo al V2 y al soldado (LEVEL) |
| `Handle_Register`, `Handle_Set`, `Handle_IsStale`, `Handle_IsObject` | [`objects.c`](../../src/level/objects.c) | handles |
| `Handle_MarkForDelete`, `Handle_DeleteMarked` | [`objects.c`](../../src/level/objects.c) | barrido de los borrados |
| `SpawnBuiltin`, `SpawnByType` | [`builtin.c`](../../src/level/builtin.c) | la creadora de cada tipo |
| `AnimProp_Create`, `SolidProp_Create` | [`prop.c`](../../src/level/prop.c) | creadoras mínimas, buen modelo para una nueva |
| `EnemyObjPool_Alloc`, `EnemyMeshPool_Alloc` | [`enemy_pool.c`](../../src/level/enemy_pool.c) | reservas fijas de enemigos |
| `Mem_FreeLater`, `FreeLater_Update` | [`free_later.c`](../../src/level/free_later.c) | liberación diferida |
| `Obj_PlaceAtEntity` | [`spawn.c`](../../src/level/spawn.c) | coloca el objeto en su entidad |

## Para saber más

- research Z6 (núcleo de objetos), Z7 (`Player` → `Obj`), Z8 (`ObjDef`, `RenderObj`, `ObjPart`), Z10 (`CameraCtl`,
  `PlayerCtl`, `AiBlock`), Z16 y Z17 (reparto por tipo, reservas de enemigos, `Obj_CollideAll`), AE2, AF2, AJ2 y AN3
  (campos de `Obj`, `ObjPart`, `RenderObj`, `ObjDef`). Research anterior a Z7 dice `Player` por `Obj`.
- [escena.md](escena.md) (entidades y su creación), [enemigos.md](enemigos.md), [ia.md](ia.md),
  [animacion.md](animacion.md), [memoria.md](memoria.md), [plataforma.md](plataforma.md).
