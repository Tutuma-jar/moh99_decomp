# Colisión

## Qué hace

El jugador anda por el suelo, no atraviesa paredes, se sube a una caja y recibe las balas en la parte del cuerpo donde
le dan. Todo eso sale de dos familias de código:

- **Contra el escenario.** Cada compartimento cargado trae una *zona de colisión* (`Zone`): un rectángulo en planta
  con un árbol binario que lo parte en celdas, y en cada hoja una lista de triángulos. Con ella se busca la altura del
  suelo bajo un punto, los planos de pared que toca la columna de un objeto y el primer triángulo que corta un rayo.
- **Entre objetos.** Cada `Obj` lleva una esfera de límites (`bound`, `boundRadius`), puede llevar piezas de choque
  (`ObjPart`, esferas sobre el esqueleto) y una caja de planos (`BoxPlane`, seis caras). Una pasada por fotograma
  (`Obj_CollideAll`) prueba las parejas y llama a los manejadores `onTouch` y `onDamage` de cada objeto.

Convenciones: Y crece hacia abajo (un suelo «más alto» tiene la Y menor). Las posiciones de `Obj` son 16.16. Los datos
de las zonas son enteros (`SVECTOR`) y las normales, 1.15. Una altura de -0x7FFF quiere decir «no hay suelo».

## Archivos

| archivo | qué hay |
|---|---|
| [`collide.c`](../../src/level/collide.c) | Módulo de colisión (`Coll_*`, zona en curso `g_pCollZone`): suelo con opciones (`Coll_FloorAt`, `Coll_WorldFloorAt`), rayos (`Coll_TraceTree`, `World_TraceLine`), alta de las zonas (`Zone_Init`, `Zone_Register`) |
| [`floor.c`](../../src/level/floor.c) | Módulo del suelo (`Floor_*`, `Zone_*`, zona en curso `g_pFloorZone`): la altura del suelo bajo un objeto (`Obj_FloorHeight`) |
| [`walls.c`](../../src/level/walls.c) | Módulo de paredes (`Wall_*`, `Walls_*`, zona en curso `g_pWallZone`): planos que toca la columna de un objeto y el deslizamiento (`Obj_SlideOnWalls`) |
| [`obj_collide.c`](../../src/level/obj_collide.c) | Entre objetos: caja de planos (`Obj_SetBoxFromPoints`, `Obj_Collide`, `Obj_TraceLine`), esferas y piezas (`Obj_BoundsTouch`, `Obj_PartsTouch`, `Obj_RayParts`), daño (`Obj_DefaultOnDamage`, `Obj_Hurt`), centro de las piezas (`Obj_CalcHitPoints`, `Obj_UpdateBounds`) |
| [`objects.c`](../../src/level/objects.c) | Quien lo usa cada fotograma: `Obj_Move` (escenario) y `Obj_CollideAll` (objetos) |

Los tres módulos del escenario repiten el mismo recorrido del árbol, cada uno con su lista de zonas
(`Zones_Collect`, `Floor_ListZones`, `Walls_ListZones`: todas las de `g_Zones` menos la del compartimento que se está
leyendo, `g_LoadingCompartment`) y su puntero a la zona en curso. `Coll_PointInTri`/`Floor_PointInTri` y
`Coll_HeightAt`/`Floor_HeightAt` son copias exactas sobre zonas distintas (research Z16).

## Estructuras principales

Todas en [`src/level/level.h`](../../src/level/level.h).

- **`Zone`** (0x28 bytes, `g_Zones[]`, una por plaza de compartimento): `x0`, `z0`, `x1`, `z1` (el rectángulo);
  `nodes` (`FloorNode *`, el árbol), `indices` (`s16 *`, las listas de las hojas), `verts`, `normals` (`SVECTOR *`)
  y `tris` (`ZoneTri *`). Los punteros apuntan dentro del archivo cargado: `Zone_Init` no copia nada.
- **`FloorNode`** (8 bytes): `lo`, `hi`, `split`, `data`. Con `lo < 0` es una hoja: `~lo` triángulos desde
  `indices[hi]`, y `data` es la celda que se devuelve (`Obj.cell`, la que usan los volúmenes de entidad). Si no, corta
  en X (`hi >= 0`) o en Z (`hi < 0`, el hijo alto es `~hi`) a `split` del borde de la celda.
- **`ZoneTri`** (10 bytes): `v[3]` (índices de vértice), `normal` (índice de normal), `d` (término independiente del
  plano; la altura es `-(nx·x + nz·z + (d << 15)) / ny`, `Floor_HeightAt`).
- **`ZoneFile`** (0x12 bytes): la cabecera de la zona en el archivo (los contadores, en otro orden que en `Zone`).
- **`CollRay`** (0x78 bytes, en el scratchpad): el estado de un rayo de `Coll_TraceTree`: extremos `p0`/`p1`, el mejor
  corte (`limit`, fracción 4.12) y adónde se copian el punto, la normal y el `TraceHit`.
- **`TraceHit`** (0x28): punto, normal y los tres vértices del triángulo cortado. `Obj.trace` guarda el del último
  `World_TraceLine` del objeto.
- **`WallHit`** (`g_WallHits`, 0x20 bytes): copia de los vértices y la normal de un triángulo de pared que se ha
  recogido.
- **`BoxPlane`** (0x1C, `Obj.planes[Obj.numPlanes]`): `flags` (`PLANE_FLOOR` se puede estar encima, `PLANE_WALL`
  empuja, `PLANE_HURTS` daña), normal `nx`/`ny`/`nz` (1.15), distancia `d` y dos parejas de máscaras
  (`insideMask`/`insideVal`, `nearMask`/`nearVal`) que dicen en qué cara de la caja tiene que estar el punto para que
  el plano cuente.
- **`ObjPart`** (0x48, `Obj.parts[Obj.numParts]`, copia de `ObjDef.parts`): `kind` (clase `PART_*`: cuánto daño
  recibe o si golpea), `damage`, `radius`/`radiusSq`, `joint0`/`joint1` (el centro es el punto medio de dos
  articulaciones; 0xFFFF, el punto fijo `offset`; 0xFFFE, fijo a la altura del ojo de la cámara), `pos` (en el mundo),
  `zoneMask` (bits de zona del cuerpo para `Obj_SetPartKinds`) y `touched`.
- **Campos de `Obj`** que usa la colisión: `collideMask` (bits de `flags` de los objetos con los que choca), `radius`
  (columna contra las paredes), `height` (16.16), `wallRadius` (contra las caras `PLANE_WALL` de otro),
  `bound`/`boundLocal`/`boundRadius` (esfera de límites), `planes`/`numPlanes`, `parts`/`numParts`, `cell`,
  `safePos` (última posición válida), `hitNormal`, `trace` y los manejadores `onTouch`, `onDamage`, `onCollide`.
- **`HitEntry`** (`g_pHitList`): la lista de objetos que cruza una bala con `OBJ2_FIRST_HIT` (objeto, distancia, pieza).

## Flujo

**Al cargar un compartimento.** `FinishCompartmentLoad` (o `Compartment_LoadNow`, la carga entera) → `ObjDef_InitFromTSP`
→ (al final) `Zone_Register(fa, slot)`
→ `Zone_Init`, que rellena `g_Zones[slot]` con la cabecera y los punteros. La zona entra en las listas en cuanto
`g_LoadingCompartment` deja de nombrar esa plaza.

**Al crear un objeto.** Su creadora pone los radios y la máscara. `Obj_Create(…, numPlanes, def)` reserva los planos
detrás del objeto y `Obj_SetBoxFromPoints` los rellena con las esquinas del modelo (`ObjDef.corners[0]` y `[7]`) o de
la entidad (`BoxProp_Create`). Las piezas se copian de `ObjDef.parts` en `InitRenderObject`.

**Cada fotograma** (`MainLoop`, [`main_loop.c`](../../src/level/main_loop.c), uno o más pasos por fotograma de
pantalla):

1. `Obj_UpdateAll` recorre la lista. Por objeto: `Obj_ClearPartsTouched`, `onUpdate`, y si no va pegado a otro ni
   tiene `OBJ_FROZEN`, `Obj_Move`:
   - suma la velocidad y `move` a `pos`;
   - si `collideMask` incluye los bits de la escena (`g_pSceneObj->flags`) y el objeto tiene `OBJ_COLLIDES` (y no
     `OBJ2_NO_WALLS`, salvo el jugador): el jugador y el resto se deslizan desde `safePos` (`Obj_SlideOnWalls` →
     `Walls_Collect` → `Walls_CollectInZone` → `Walls_CollectTris` → `Wall_TestTri`/`Wall_BoxTouchesPlane`, y
     `Wall_PickPlane` + `Wall_PushOut` sacan la posición de los planos atravesados); los de `OBJ2_BULLET` u
     `OBJ2_TRACE_WALLS` trazan un rayo de la posición de antes del paso a la nueva (`World_TraceLine` →
     `Coll_TraceZone` → `Coll_TraceTree` → `Coll_RayTris`);
   - el suelo (salvo con `RIDE_ON` u `OBJ2_NO_FLOOR`): `Obj_FloorHeight` → `Obj_FindFloor` → `World_FloorAt` →
     `Zone_FloorAt` → `Zone_FindFloor` → `Floor_FindPoly`. En el suelo, lo sigue si queda por encima o hasta 0x20 por
     debajo; más abajo sale al aire (con `OBJ2_STOPS_AT_EDGE` y más de 0x39, se para). Sin suelo debajo, el jugador,
     la cámara y los actores vuelven a `safePos` (salvo con `OBJ2_LEAVES_FLOOR`);
   - devuelve `COLL_FLOOR`, `COLL_WALL`, `COLL_EDGE`, que van a `onCollide(obj, banderas)`.
   Después, `Ai_Step` si tiene IA, `Obj_UpdateMatrix` y `Obj_UpdateBounds` (centro de la esfera y de las piezas,
   `Obj_CalcHitPoints`).
2. `Obj_CollideAll` ([`objects.c`](../../src/level/objects.c)):
   - un objeto normal se prueba con los que le siguen en la lista si `collideMask & other->flags`: esferas
     (`Obj_BoundsTouch`) → `onTouch` de los dos; piezas (`Obj_PartsTouch`) → `onDamage` de los dos;
   - un objeto con `OBJ2_BULLET` traza su recorrido del fotograma (de `prevPos` a `pos`) contra todos: esfera
     (`Obj_TraceFromPrev`) → `onTouch`; piezas (`Obj_RayPartsFromPrev`) → `onDamage`. Con `OBJ2_FIRST_HIT` los apunta
     en `g_pHitList` (159 como mucho) y los atiende del más cercano al más lejano hasta que un manejador devuelve
     distinto de 0; con `OBJ2_HIT_PENDING` llama luego a su `onCollide(obj, 0)`.

La caja de planos no la mira `Obj_CollideAll`: la usan los `onTouch` que llaman a `Obj_Collide(obj, other, …)`
(`Enemy_OnTouch`, `FixedGun_OnTouch`, `Player_OnTouch` y `Obj_Touches`, el de la cámara) y los proyectiles
(`Projectile_OnTouch`, con `Obj_TraceMove` y `Obj_Collide`, en [`projectile.c`](../../src/level/projectile.c)). `Obj_Collide` saca a `obj` de las caras de pared de
`other`, lo posa en las de suelo (lo engancha a `other` con `RIDE_ON` y `hParent`) y devuelve `COLL_FLOOR`/`COLL_WALL`.

**Daño.** `onDamage(self, piezaGolpeada, causante, piezaDelCausante)`; la pieza del causante es -1 en un disparo. El
manejador por defecto, `Obj_DefaultOnDamage`, toma el daño del causante (o de su pieza si es de las que golpean:
`PART_HIT5`, `PART_HIT6`, `PART_HIT9`), lo escala por la clase de la pieza golpeada (`PART_DOUBLE` ×2, `PART_FOURFOLD`
×4, `PART_FATAL` mata, `PART_THREE_QUARTER`, `PART_HALF`, `PART_QUARTER`), marca de qué lado vino (`ST_HIT_FRONT`,
`ST_HIT_BACK`, `Obj_FacesAlong`) y llama a `Obj_Hurt`, que resta `health` (con `invulnFrames` no) y a cero pone
`ST_DIED` y `OBJ_DEAD`. En el choque pieza contra pieza, las piezas que golpean del causante quedan gastadas (`PART_SPENT`) si el causante
tiene `OBJ2_DISARMS` (`Obj_DisarmParts`). Los enemigos ponen su propio `onDamage` encima de este ([`enemigos.md`](enemigos.md)).

**Al acabar.** No hay baja de zonas: la plaza se reutiliza con el siguiente `Zone_Register` del mismo `slot`.

## El scratchpad (`SetSp`)

Tres funciones de la colisión pasan la pila de la CPU a la RAM rápida de 1 KB (`0x1F800000`) mientras trabajan:

- `Coll_TraceTree` deja el `CollRay` en `SCRATCHPAD(0x0)` (0x78 bytes) y llama a `Coll_RayTris` con la pila en
  `SCRATCHPAD(0x3FC)`, que baja hacia el `CollRay`. La pila de tramos pendientes (`CollNode stack[8]`) sigue en la
  pila normal.
- `Coll_FloorAt` mueve la pila a `SCRATCHPAD(0x3FC)` alrededor de `Coll_FindFloorCopy` si `onScratch` no es 0 (todos
  los que llaman a `Coll_WorldFloorAt` pasan 1: `grep -rn 'Coll_WorldFloorAt('`).
- `Obj_FloorHeight` la pone en `SCRATCHPAD(0x3F8)` alrededor de `Obj_FindFloor`.

Ninguna de las tres llama a otra que haga lo mismo. En un puerto basta quitar los `SetSp` y dar a `CollRay` un búfer
estático ([`plataforma.md`](plataforma.md), «Lectura»).

## Datos del disco

La zona de colisión va dentro del archivo TSP de cada compartimento: `TspHeader.zoneOff` apunta a un `ZoneFile`, y
detrás van, seguidos, los nodos (`numNodes` × 8 bytes), los índices (`numIndices` × 2, alineado a 4 después), los
vértices (`numVerts` × 8), las normales (`numNormals` × 8) y los triángulos (`numTris` × 10). Lo lee `Zone_Init`. Los
datos se usan en el sitio, en little-endian ([`plataforma.md`](plataforma.md), «Suposiciones de formato»).
`Walls_CollectTris` escribe en el archivo: copia `ZoneTri.d` en el `pad` de cada normal que mira.

Las piezas de choque son `ObjDef.parts` del `.bsd` de la escena (reubicadas por `ObjDef_Relocate`); la caja sale de
`ObjDef.corners`.

## Ganchos para modificar

- **Radios y alturas por clase de objeto**: los pone su creadora (`Enemy_Create`: `radius` 0x3C, `boundRadius` 0x96,
  `wallRadius` 0x3C; `Dog_Create`: 0x50, 125, 0x50; `FixedGun_Create`: `boundRadius` y `wallRadius` 100).
- **Con qué choca un objeto**: `Obj.collideMask` contra los bits `OBJ_*` de `flags` del otro. `OBJ2_NO_TOUCH` lo saca
  de `Obj_CollideAll`; `OBJ2_NO_WALLS` y `OBJ2_NO_FLOOR`, de las paredes y del suelo de `Obj_Move`.
- **Daño por zona del cuerpo**: la clase de cada pieza viene de `ObjDef.parts`; en marcha la cambia
  `Obj_SetPartKinds` (entre otros, una orden de animación de `anim_cmd.c`, el jugador y los proyectiles). La tabla de multiplicadores es
  `inl_ScaleDamage` en [`obj_collide.c`](../../src/level/obj_collide.c).
- **Pendientes**: `Coll_FloorAt` y `Zone_FloorAt` marcan la normal (`pad` = 1) si `(-ny << 4) / max(|nx|, |nz|)` es
  menor que 0x1C (unos 30°; research BY1). `Coll_FindPoly` con el bit 0 de `flags` solo acepta suelos con
  `ny < -0x5A80`.
- **Escalones**: en `Obj_Move`, la bajada que se sigue pegado al suelo (0x20) y la que para a `OBJ2_STOPS_AT_EDGE`
  (0x39).

Trampas:

- **Tamaños fijos**: `Obj_SlideOnWalls` tiene búferes de 0x20 planos y `Walls_Collect` da a cada zona hasta `max`
  desde 0, así que con varias zonas la suma puede pasar de 0x20 (así en el original, research BY1). La pila de
  `Coll_TraceTree` y la de `Walls_CollectInZone` son de 8: lo que no cabe se pierde. `g_pHitList`, 159.
- **El sentido del rayo importa**: `World_TraceLine(end, start, …)` va del segundo punto al primero y un triángulo
  solo choca por delante (`Coll_RayTris` pide `d0 >= 0` en el punto de salida; research BY1).
- **Fallos del original que el C conserva** (comentados en el código, research BY1): `World_FloorAt` compara la Y en
  16.16 con alturas enteras; `Walls_Collect` indexa `g_WallHits` por el índice dentro de la zona; la segunda recogida de
  `Obj_SlideOnWalls` cuelga la columna de los pies; `Floor_FindPoly` depende del orden de la lista;
  `Obj_UpdateBounds` abre la caja `partsMin`/`partsMax` al máximo antes de `Obj_CalcHitPoints`, que nunca la cierra.
- **Escritura en la dirección 0**: `Obj_FindFloor` escribe la normal en `*outNormal` sin mirar si es `NULL`, y
  LEVEL2P la llama con 0 (`Pickup_Create` de [`src/level2p/pickup.c`](../../src/level2p/pickup.c) y
  [`src/level2p/powerup.c`](../../src/level2p/powerup.c)). En la PS1 cae en memoria baja; un puerto falla ahí.
- **Piezas anchas**: con el apuntado automático (`RENDER_WIDE_PARTS`), `InitRenderObject` dobla `radius` pero solo
  dobla `radiusSq`: los rayos (`Obj_RayParts`, que usa `radiusSq`) ven la pieza √2 veces más ancha, no 2.
- `Zone_FindFloor` no tiene `return` con valor en el build normal y `Zone_FloorAt` usa lo que queda en `v0` (research
  CE3); con `PORTABLE` lleva su `return`.

## LEVEL y LEVEL2P

`collide.c`, `floor.c` y `walls.c` son los mismos (el único `#ifdef` de `collide.c` es la ruta del `.rodata`). En
`obj_collide.c` y en `objects.c` cambia:

- `Obj_Hurt`: en LEVEL2P el daño sube o baja con los potenciadores del jugador que lo causa y las bajas se cuentan
  entre los dos jugadores ([`dos_jugadores.md`](dos_jugadores.md)); no hay truco `PL_CHEAT_DAMAGE`.
- Las piezas del cuerpo visible del jugador (`PlayerCtl.body`): `Obj_UpdateBounds` y `Obj_ClearPartsTouched` las tratan
  además de las del objeto; `Obj_RayParts` y, en un disparo (pieza del causante -1), `Obj_DefaultOnDamage` usan las del
  cuerpo en lugar de las del objeto. `Obj_CalcHitPoints` toma la altura del ojo de la cámara de cada jugador
  (`hCamera`).
- `Obj_UpdateBounds` se hace una vez por fotograma como mucho (`boundsStamp`); `Obj_UpdateAll` llama a
  `Obj_TrackBounds`, que solo la rehace cada 30 fotogramas y entretanto mueve el centro con el objeto.
  `Obj_CollideAll` la llama justo antes de probar piezas.
- `Obj_CollideAll`: la bala toca a todos los que cruza; `OBJ2_FIRST_HIT` no ordena por distancia (no hay `g_pHitList`).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Zone_Register` | [`collide.c`](../../src/level/collide.c) | da de alta la zona del TSP de una plaza (`Zone_Init`) |
| `Zones_Collect` | [`collide.c`](../../src/level/collide.c) | lista de zonas del módulo de colisión |
| `Coll_WorldFloorAt` | [`collide.c`](../../src/level/collide.c) | suelo bajo un punto en todas las zonas; gana el más bajo |
| `Coll_FloorAt` | [`collide.c`](../../src/level/collide.c) | suelo y normal en la zona en curso, con opción de pila en el scratchpad |
| `Coll_FindFloor` | [`collide.c`](../../src/level/collide.c) | baja por el árbol hasta la hoja y llama a `Coll_FindPoly` |
| `World_TraceLine` | [`collide.c`](../../src/level/collide.c) | rayo contra las zonas que toca; devuelve el triángulo y rellena `TraceHit` |
| `Coll_TraceTree` | [`collide.c`](../../src/level/collide.c) | recorre el árbol con el rayo partiéndolo por los cortes |
| `Coll_RayTris` | [`collide.c`](../../src/level/collide.c) | corta el rayo con los triángulos de una hoja |
| `Obj_FloorHeight` | [`floor.c`](../../src/level/floor.c) | altura del suelo bajo el objeto (pila en el scratchpad); deja `Obj.cell` |
| `World_FloorAt` | [`floor.c`](../../src/level/floor.c) | suelo en todas las zonas del módulo del suelo |
| `Floor_FindPoly` | [`floor.c`](../../src/level/floor.c) | elige el triángulo de la hoja bajo el punto |
| `Obj_SlideOnWalls` | [`walls.c`](../../src/level/walls.c) | choque del movimiento con las paredes; con IA, apunta las paredes de alrededor (`AiBlock.walls`) |
| `Walls_Collect` | [`walls.c`](../../src/level/walls.c) | planos de pared al alcance en las zonas cercanas |
| `Wall_TestTri` | [`walls.c`](../../src/level/walls.c) | triángulo contra el cilindro del objeto |
| `Wall_PushOut` | [`walls.c`](../../src/level/walls.c) | saca la posición de un plano |
| `Obj_Move` | [`objects.c`](../../src/level/objects.c) | movimiento con paredes y suelo |
| `Obj_CollideAll` | [`objects.c`](../../src/level/objects.c) | pasada de choques entre objetos |
| `Obj_SetBoxFromPoints` | [`obj_collide.c`](../../src/level/obj_collide.c) | caja de seis planos y esfera de dos esquinas |
| `Obj_Collide` | [`obj_collide.c`](../../src/level/obj_collide.c) | un objeto contra la caja de otro: encima o empujado |
| `Obj_TraceLine` | [`obj_collide.c`](../../src/level/obj_collide.c) | segmento contra la caja de un objeto |
| `Obj_BoundsTouch` | [`obj_collide.c`](../../src/level/obj_collide.c) | esfera contra esfera |
| `Obj_PartsTouch` | [`obj_collide.c`](../../src/level/obj_collide.c) | primera pareja de piezas que se tocan |
| `Obj_RayParts` | [`obj_collide.c`](../../src/level/obj_collide.c) | rayo contra las piezas (la primera por orden, no la más cercana) |
| `Obj_TraceSphere` | [`obj_collide.c`](../../src/level/obj_collide.c) | recta (delante o detrás) contra la esfera del objeto, con distancia aproximada |
| `Obj_DefaultOnDamage` | [`obj_collide.c`](../../src/level/obj_collide.c) | daño por pieza y lado del golpe |
| `Obj_Hurt` | [`obj_collide.c`](../../src/level/obj_collide.c) | resta salud y marca la muerte |
| `Obj_SetPartKinds` | [`obj_collide.c`](../../src/level/obj_collide.c) | cambia clase, radio y daño de las piezas de una máscara |
| `Obj_CalcHitPoints` | [`obj_collide.c`](../../src/level/obj_collide.c) | centro de cada pieza en el mundo |
| `Obj_UpdateBounds` | [`obj_collide.c`](../../src/level/obj_collide.c) | esfera de límites y piezas del fotograma |

## Para saber más

- research Z16 (los módulos de zonas y suelo), Z17 (`Obj_CollideAll`, paredes), AJ2 (`BoxPlane`, `FloorNode`, `Zone`,
  `ObjPart`), AK1 (`ZoneTri`), BY1 (la pasada de colisión: sentido de los rayos, fallos del original, pendientes),
  CE3 (`Zone_FindFloor` sin `return`).
- [`memoria.md`](memoria.md) (el scratchpad en el mapa), [`plataforma.md`](plataforma.md) (scratchpad, GTE y formato),
  [`enemigos.md`](enemigos.md) (sus `onDamage` y `onTouch`), [`ia.md`](ia.md) (las paredes que ve la IA y la línea de
  visión), [`dos_jugadores.md`](dos_jugadores.md).
