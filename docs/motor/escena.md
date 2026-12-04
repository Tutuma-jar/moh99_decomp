# Carga de escena, archivos y compartimentos

## Qué hace

Antes de jugar un nivel, el juego lee del CD sus texturas y sonidos (el `.taf`) y la descripción de la escena (el
`.bsd`): una cabecera `SceneDef`, los modelos (`ObjDef`), las animaciones y esqueletos, las entidades que colocan cosas
en el mapa, los puntos y las rutas de la IA y la tabla de mensajes de los guiones. Todo se lee en un bloque y se usa en
el sitio: cada desplazamiento del archivo se reescribe como puntero. El escenario no está en el `.bsd`: está partido en
**compartimentos**, un archivo `.tsp` por cada uno (árbol de cajas, caras, vértices, colores, texturas animadas y zonas
de colisión). Caben cargados a la vez tantos como plazas tiene la escena (cuatro como mucho). Mientras se juega, al
entrar en una entidad de zona, el juego suelta los que sobran y lee del CD, en segundo plano, los que faltan. Los objetos
del mapa (enemigos, objetos del escenario, recogibles, escaleras) no se crean al cargar. Los crea un guion o un
disparador, a partir de su entidad. Si no se puede todavía, la entidad espera en una cola.

## Archivos

| archivo | qué hay |
|---|---|
| [`load_scene.c`](../../src/level/load_scene.c) | `LoadScene` (todo el orden de carga), subida de TIM a VRAM, bancos de sonido del `.taf`, reubicación de `SceneDef` y `ObjDef`, herencia entre `ObjDef`, conjuntos de propiedades, `FreeLevelData`; en LEVEL2P, `LoadExtraObjDefs` y la elección de personajes y armas |
| [`scene.c`](../../src/level/scene.c) | el objeto escena (`Scene_Create`, `Scene_Draw`, `Scene_OnDelete`), colores animados, la reserva de primitivas (`Prim_*`) y la carga de compartimentos por zona (`Compartments_LoadInitial`, `CompStream_*`) |
| [`spawn.c`](../../src/level/spawn.c) | entidades: reubicación (`Scene_InitEntities`, `Entity_Reloc*`), creación (`SpawnEntity`, `Entity_Spawn`), la cola `SpawnQueue_*`, puntos de salida del jugador, `LoadPaths` |
| [`tsp.c`](../../src/level/tsp.c) | el archivo TSP de un compartimento: `ObjDef_InitFromTSP`, lectura (`Compartment_LoadNow`, `StartCompartmentStream`, `FinishCompartmentLoad`), recorte por el árbol (`Compartment_CullTree`) y máscaras de visibilidad (`VisNode_*`); también las marcas de impacto (`Decals_Draw`) |
| [`level2p/tsp.c`](../../src/level2p/tsp.c) | la versión de LEVEL2P (archivo propio, `tsp2p.cpp` en el original) |
| [`cd.c`](../../src/level/cd.c) | lista de archivos del CD (`FileList_*`), lectura entera con reintentos (`Cd_LoadFileRetry`, `CdLoadFileBestFit`), flujos (`CdStream_*`) y `Level_ReadOptions` |
| [`builtin.c`](../../src/level/builtin.c) | creadoras por tipo (`SpawnBuiltin`, `SpawnByType`) y escaleras (`Ladder_*`, `PendingEntity_*`) |
| [`tex_anim.c`](../../src/level/tex_anim.c) | texturas animadas de los compartimentos (`TexAnim_*`) |
| [`free_later.c`](../../src/level/free_later.c) | liberación diferida (`Mem_FreeLater`, `FreeLater_*`) y el dibujo en alambre de depuración del TSP (`Compartment_DrawWire`) |

Fuera de este grupo, pero en el camino de la carga: `InitLevel`, `InitNewLife` y `MainLoop` en
[`main_loop.c`](../../src/level/main_loop.c), `Frame_IdleStep`/`Frame_IdleWork` en [`idle.c`](../../src/level/idle.c),
`InitRenderObject` y `ObjDef_Get`/`ObjDef_Find` en [`objects.c`](../../src/level/objects.c), `ObjDef_RelocAnims` en
[`anim.c`](../../src/level/anim.c), `Zone_Register` en [`collide.c`](../../src/level/collide.c) y `CdLoadFile` en
[`main_text2.c`](../../src/main/main_text2.c) (SLUS).

## Estructuras principales

Todas en [`src/level/level.h`](../../src/level/level.h).

**`SceneDef`** (0x5A4 bytes): la cabecera del `.bsd`. `g_pScene` apunta a ella todo el nivel.
- `numFiles` (0x80), `numStreamed` (0x84), `firstStreamed` (0x88): archivos `.tsp` del nivel, plazas de compartimento
  (`g_NumCompartments`) y número de archivo desde el que se toman los compartimentos iniciales (ver `Scene_Create`).
- `primPoolSize` (0x98): bytes de primitivas por búfer de dibujo.
- `fogDist`, `backR/G/B`, `fogGray`, `noBackColor`: niebla y color de fondo.
- `animColors`, `animColorTab[40]` (`AnimColor`): colores animados.
- `entities`, `points`, `propertySets`, `msgTable`, `paths`: secciones del nivel, desplazamientos hasta `LoadScene`.
- `anims`/`animKeys`/`animData`, `bones`, `skinMeshes`/`skinPolys`/`skinVertSets`/`skinVertGroups`/`skinVerts`, con sus
  cuentas: animaciones y mallas con esqueleto que comparten todos los `ObjDef`.
- `skyR/G/B`, `stars`, `moonY/Z`, `viewDist`: cielo y distancia de visión (los leen el cielo y la cámara).

**`ObjDef`** (0x100): definición de un modelo (`g_pObjDefs`, `g_ObjDefCount`). `id`, `parentId` (hereda del padre lo
que trae a 0), `type` (`TYPE_*`: qué creadora usa `SpawnByType`), geometría (`verts`, `normals`, `tris`, `trisColored`,
`trisFirst`, `colors`), animación (`anim`, `animFile`, `anims`, `firstAnim`), esqueleto (`skinMesh`, `skinVerts`,
`bones`), `scale`, `height`, `parts`. Los cuatro compartimentos son también `ObjDef` (`g_CompartmentDefs`) con `tsp`,
`tspNodes` y `tspColors`.

**`Entity`** (8 bytes): `flags` (`ENT_SPAWNED`, `ENT_DEAD`) y `def`. Una por cada cosa que el `.bsd` coloca; están en
`SceneCtl.entityList`. `Obj.entity` apunta a la suya.

**`EntityDef`**: la definición, con cabecera común hasta 0x58:
- `type` (un hash: `ETYPE_ZONE`, `ETYPE_LADDER`, `ETYPE_START`, `ETYPE_SPAWN`, `ETYPE_LEVEL_END`…);
- `klass` (0–6, `ECLASS_*`): qué viene detrás y cómo se crea su objeto;
- `pos`, `rot`: posición y ángulos (en unidades del mundo, sin 16.16);
- `sizeX/Y/Z`: caja del volumen (o radio y alto de una escalera);
- `onEnterPlayer`…`onAction`, `tags`, `script`: mensajes y guion del disparador.

Detrás, según la clase: `EntityDefProp` (2 y 6: `objDefs[1]` es el id del `ObjDef`), `EntityDefEnemy` (3:
`objDefs[1]`, salud, puntería, alcance de vista…), `EntityDefPickup` (4: `kind`, `amount`), `EntityDef5` (5) y
`EntityDefZone` (la de tipo `ETYPE_ZONE`: `comps[4]`, los cuatro compartimentos que hacen falta en ella).

**`SceneCtl`**: el bloque `ctl` del objeto escena (`g_pSceneObj`): `entityHdr`, `entityList`, `numEntities`,
`entityData`, `pointHdr`, `points`, `numPoints`.

**`TspHeader`** (0x40) y **`TspNode`**: el archivo de un compartimento y su árbol (ver «Datos del disco»).
**`TspFace`** (16 bytes): una cara, con sus índices de vértice, uv, CLUT y página.

**`TexAnimDef`**, **`TexAnim`**, **`TexAnimZone`**: textura animada del TSP (`mode`: `TEXANIM_ONCE`, `TEXANIM_SCATTER`,
`TEXANIM_LOOP`, `TEXANIM_PINGPONG`; `id`, que nombra el guion; `frames`, `numFaces`), su estado (`frame`, `dir`) y las de
una plaza (`anim[32]`, `n`, `active`; `g_TexAnims`, una por plaza).

**`FileEnt`**/**`FileInfo`**: la lista de archivos del CD ya localizados (`g_FileList`: posición, tamaño y nombre sin
ruta). **`CdStream`**: un flujo de lectura (`g_CdStreams[0]` compartimentos, `[1]` música).

**`PropertySet`**, **`Path`**/**`PathPoint`**, **`ScenePoint`**/**`PointHdr`**: conjuntos de volúmenes por celda
(`g_PropertySets`), rutas de la IA (`g_Paths`) y puntos de la escena.

## Flujo

### Al entrar en el overlay y al cargar el nivel

1. `level_entry` → `Level_ReadOptions` (copia de `g_GameOpts` a `g_LevelParams` misión, nivel, dificultad…; en LEVEL
   también la munición inicial de `g_Weapons`) → `Level_InitSystems` (`FreeLater_Reset`, `CdStream_Init`, sonido…).
   Cada vuelta del bucle de niveles elige `g_TafVariant` (el truco `CHEAT_TAF`) y llama a `Level_Run`.
2. `Level_Run` → `InitLevel` → **`LoadScene(misión, nivel)`**, en este orden:
   1. `FreeLevelData(0)`: si había un nivel cargado, borra todos los objetos (su `onDelete`), `MsgSys_Shutdown`,
      `FreeLater_Flush`, `ResetHeap` y `Sound_Free`.
   2. **`.taf`** con `CdLoadFile`: `Tim_UploadList` sube a VRAM los TIM seguidos y `SceneDef_LoadSoundBanks` carga los
      bancos de sonido que vienen detrás (desde el banco 0). En LEVEL2P, además, los `.taf` de los dos personajes (bancos
      4 y 5) y el del juego de armas (banco 1).
   3. **`.bsd`** con `CdLoadFileBestFit` → `g_pScene`. Detrás de `SceneDef` hay una palabra y luego las `ObjDef`
      (`g_pObjDefs`); `g_ObjDefCount = part + 1` (el tramo que cupo, ver «Datos del disco»). En LEVEL2P,
      `LoadExtraObjDefs` tres veces: los `.bsd` de los dos personajes y del juego de armas.
   4. Reubicación: `animColorTab[40].colors`, las secciones de animación y piel (`RELOC_FIELD`), `SceneDef_RelocAnims`,
      `…AnimKeys`, `…Bones`, `…SkinMeshes`, `…SkinVertSets`, `…SkinVertGroups`, y `ObjDef_Relocate` para cada `ObjDef`
      (que llama a `ObjDef_RelocVerts` y `ObjDef_RelocAnims`).
   5. Herencia: cada `ObjDef` con `parentId` ≠ −1 copia de su padre lo que trae a 0 (o −1: `type`, `altModels`,
      `throwJoint`). Las de `TYPE_PLAYER` se casan con `g_Weapons[13].defId` y llenan `g_SlotWeapons`/`g_SlotCount`.
   6. `Scene_Create`: el objeto escena (`TYPE_SCENE`), la reserva `g_PrimPool` (2 × `primPoolSize`), el alta en
      `g_FileList` de los `numFiles` archivos `.tsp` y un búfer por plaza (`g_CompartmentBufs`, del tamaño del mayor).
   7. Secciones: `msgTable`; `entities` → `Scene_InitEntities` (reubica la lista y cada `EntityDef` según su clase);
      `propertySets` → `LoadPropertySets`; `points` → `SceneCtl.points`; `paths` → `LoadPaths`.
   8. Niebla y colores del GTE (`gte_SetBackColor`, `gte_SetFarColor`, `SetFogNear`).
   9. `MsgSys_Init`; `CreateCameraAndPlayer` (LEVEL2P: `CreateCamerasAndPlayers`): `Camera_Create` y
      `SpawnEntity(1, FindPlayerStart(n))` → `Player_Create`; `ObjList_InsertAfterCamera(g_pSceneObj)`;
      `Level_InitHud`; `Sound_StopAll`; `g_LevelLoaded = 1`.

   Entre pasos, `LoadScene` pinta la barra de carga (`DRAW_BAR`: 0x5A, 0x78, 0x96, 0xB4 y 0xD2 de ancho).
3. Cada vida, `InitNewLife`: borra los objetos que no son jugador, cámara, escena ni de tipo 8, y luego `SpawnQueue_Reset`,
   `CompStream_Reset`, `MsgSys_Init`, `TexAnim_ResetAll`, `Scene_ClearSpawned` (quita `ENT_SPAWNED` y `ENT_DEAD` a todas
   las entidades), `Scene_InitEntityScripts` y, al final, **`Compartments_LoadInitial`**: lee enteros
   (`Compartment_LoadNow` → `Cd_LoadFileRetry`) los compartimentos iniciales en las plazas 0…, y monta cada uno con
   `ObjDef_InitFromTSP` (que llama a `TexAnim_Register` y `Zone_Register`) e `InitRenderObject`.

### Cómo se crean los objetos de las entidades

- `Scene_InitEntityScripts` manda el mensaje de inicio (`Msg_Initialize(NULL, ent)`, `MSG_INIT`) a cada entidad de
  clase 1–6. El objeto lo pide un guion: la instrucción 4 (`Func_Spawn` → `Entity_SpawnOnce` → `Entity_Spawn`).
- `Entity_Spawn` decide por `klass`: 2, 3 y 6 → `SpawnEntityDef(objDefs[1])` → `ObjDef_Find` → `Entity_SpawnPosed` →
  `SpawnByType`, que llama a la creadora según `ObjDef.type` (`Enemy_Create`, `Dog_Create`, `Prop_Create`,
  `BoxProp_Create`…); 4 → `SpawnEntityPickup(kind)` → `Pickup_CreateForEntity`. El objeto se mete en la lista detrás de
  la cámara, se marca `ENT_SPAWNED`, recibe su `MSG_INIT` y se coloca con `Obj_PlaceAtEntity` (posición `<< 16`).
- Si la creadora devuelve NULL, `Entity_Spawn` encola la entidad (`SpawnQueue_Push`, cola circular de 64). Los ratos
  de espera del VSync la vacían: `Frame_IdleStep` (`SpawnQueue_Step`, una) y `Frame_IdleWork` (`SpawnQueue_Flush`, hasta
  que una vuelve a la cola).
- Las entidades de clase 0 no tienen guion. Las atiende `Trigger_OnEnter`/`Trigger_OnLeave` →
  `Entity_OnPlayerEnter`/`Entity_OnLeave`: `ETYPE_LEVEL_END` gana el nivel, `ETYPE_ZONE` cambia la zona de flujo y
  `ETYPE_LADDER` crea la escalera (`SpawnEntity(0x4C)` → `SpawnBuiltin` → `Ladder_Create`). Al salir de una escalera
  queda pendiente (`PendingEntity_Set`); su objeto se borra cuando otra pasa a pendiente o se crea otra.
- El jugador sale de `SpawnEntity(1, …)` con la entidad `ETYPE_START` cuya variable 5 es su número (`FindPlayerStart`).
  En LEVEL2P, al reaparecer, `Player_PickSpawnPoint` elige al azar una `ETYPE_SPAWN` libre a 2000 unidades o más (en
  planta) de los dos jugadores.

### Por fotograma

- `Scene_Update` (onUpdate de la escena) → `Scene_UpdateAnimColors`.
- `Scene_Draw` (onDraw) → `Compartment_Draw` de cada plaza salvo la que se está leyendo (`g_LoadingCompartment`) →
  `Compartment_CullTree` (apunta en `g_VisNodes` las hojas visibles) → `Compartment_DrawPolys` (asm del SLUS, ver
  [`dibujo.md`](dibujo.md)) o `Compartment_DrawWire` con `g_TspDebugDraw`. Luego `Decals_Draw`.
- `MainLoop`, si `g_CdStreams[0].active` vale 0 y hay plaza en lectura → `FinishCompartmentLoad` (`ObjDef_InitFromTSP`
  e `InitRenderObject`). Después, `FreeLater_Update`.
- `Frame_IdleStep` llama a `CompStream_Step` cada pocas vueltas.

### Compartimentos por zona

1. Un jugador entra en una entidad `ETYPE_ZONE` → `CompStream_SetZone` → `CompStream_Step`.
2. `CompStream_Step`: si hay una lectura en curso que la zona aún quiere, espera. Si no, `CompStream_ListMissing` (los
   `comps[4]` de la zona que no están en ninguna plaza) y `CompStream_ListSpare` (plazas cuyo compartimento la zona no
   pide). Si faltan y el número de plazas sobrantes no es igual al de faltantes, error fatal (`Fatal_ShowCode(5, 0x20)`). Si no,
   `DeleteTSPFile` en la primera plaza sobrante y `StartCompartmentStream` del primero que falta.
3. `StartCompartmentStream` abre el flujo 0 (`CdStream_Open`) sobre `g_CompartmentBufs[plaza]` y pone
   `g_LoadingCompartment`. Colisión, suelo, dibujo y texturas animadas saltan esa plaza.
4. La lectura avanza en el callback de `DsRead`: `CdStream_Refill` (la música) deja `g_CdResumeStream0 = 1`, y cuando
   acaba esa lectura `CdStream_OnRead` lee 0x32 sectores del flujo 0. Fuera de `CdStream_OnRead` no hay ninguna llamada
   que lea el flujo 0 (`grep 'CdStream_Read('` en `src/`). Research Z17.
5. Cuando `CdStream_Read` agota el archivo pone `active = 0`, y `MainLoop` llama a `FinishCompartmentLoad`.

### Al acabar

`Level_Exit` → `FreeLevelData` (arriba) → `ShutdownSystem`. `Scene_OnDelete` (onDelete de la escena) suelta las plazas
(`Compartment_Free` → `DeleteTSPFile`) y la lista de archivos (`FileList_Free`).

## Datos del disco

Los campos que pasan de desplazamiento a puntero, con la estructura y la función que lo hace, están en la tabla de
[«Suposiciones de formato» de `plataforma.md`](plataforma.md#suposiciones-de-formato): little-endian, punteros de 4
bytes y reubicación en el sitio. Aquí solo el orden de cada archivo.

**`.taf`** (`data\msnM\lvlL\M_L` + `g_TafVariant` + `.taf`, o `g_SceneDir` si no está vacío): TIM seguidos (cada uno
empieza por la palabra 0x10; `Tim_UploadList` salta el bloque de CLUT y el de imagen por su longitud). Detrás, la tabla
de bancos: número de bancos y, por banco, su desplazamiento desde la tabla (`SceneDef_LoadSoundBanks` →
`Sound_LoadBank`; el formato del banco, en [`sonido.md`](sonido.md)). `LoadTexture` lee solo TIM (pantallas de fin de
nivel).

**`.bsd`** (`data\msnM\lvlL\M_L.bsd`):
- sector 0: tabla de tramos. Primera palabra, número de entradas; luego el tamaño en bytes de cada tramo.
  `CdLoadFileBestFit` reserva el de mayor índice que cabe (`Mem_AllocFromSizes`) y lee sus sectores desde el sector 1.
  Así el bloque empieza en `SceneDef`, y todos los desplazamientos del `.bsd` son desde ahí.
- `SceneDef` (0x5A4), una palabra y las `ObjDef` (0x100 cada una). `LoadScene` no lee esa palabra: cuenta
  `g_ObjDefCount = part + 1`. En `ExtraDefsFile` (LEVEL2P) la misma palabra es `numDefs`, y esa sí se usa.
- Las secciones a las que apunta `SceneDef`:
  - **entidades** (`EntityHdr`): número en +0, tabla de `Entity` desde +0x10. Detrás de la tabla, las definiciones.
    `Entity.def` es un desplazamiento desde el principio de las definiciones (`g_pEntityData`), y los punteros de cada
    `EntityDef` son desplazamientos desde la propia definición.
  - **puntos** (`PointHdr`): número y `ScenePoint` de 0x34 desde +8.
  - **conjuntos de propiedades**: palabra N (−1, ninguno) y N + 1 conjuntos. Cada uno tiene un byte `0xFF − volúmenes`,
    un byte de relleno y un `s16` por volumen.
  - **rutas**: número de rutas en un `s8` y un byte más. Por ruta: número de puntos (`s8`) y un byte, los puntos (0x14
    bytes) y la clave (`u16`) con 2 bytes más (`LoadPaths`). Las dos cuentas se leen con signo: 127 como mucho.
- En LEVEL2P, los `.bsd` de personaje (`DATA\TwoPlayr\Players\`, sufijos `_p1`/`_p2`) y de armas
  (`DATA\TwoPlayr\Weapons\`) se leen enteros con `CdLoadFile` como `ExtraDefsFile`: el sector de la tabla (0x800), una
  `SceneDef`, `numDefs` y las `ObjDef`.

**`.tsp`** (nombre de la escena + número + `.tsp`, del 1 a `numFiles`, seguidos: `Scene_Create` da de alta cada número con
`FileList_Add`, que reintenta sin fin si el archivo no está). `TspHeader` lleva cuentas y desplazamientos desde el principio del archivo:
- `nodesOff`: el árbol, raíz primero. Un nodo interior (`numFaces` 0) mide 0x24 bytes, con `child[3]` como
  desplazamientos desde el primer nodo (negativo, sin hijo). Una hoja mide 0x1C, y su `child[0]` es el desplazamiento de
  sus caras desde `facesOff`. Cada nodo lleva su caja (`min`, `max`) y dos máscaras de visibilidad (`mask0`, `mask1`).
- `facesOff` (`TspFace`, 16 bytes), `vertsOff`, `normalsOff`, `colorsOff` (4 bytes por vértice).
- `texAnimsOff`/`numTexAnims`: `TexAnimDef` de tamaño variable (`size`), con índices de caras y, por fotograma, cinco
  `u16` por cara.
- `zoneOff`: la zona de colisión (`ZoneFile`, la lee `Zone_Register`).

`ObjDef_InitFromTSP` no reescribe la cabecera. Sí reescribe los hijos de los nodos: recorre los nodos seguidos hasta
pasar el mayor desplazamiento de hijo visto. Los comentarios de `TspHeader` dan valores medidos en los 220 `.tsp` del
disco (research AN3).

## Ganchos para modificar

- **Un tipo de objeto nuevo en el mapa**: un `case` en `SpawnByType` ([`builtin.c`](../../src/level/builtin.c)) para
  su `TYPE_*`, con una creadora `X_Create(Entity *, ObjDef *)`. La entidad, de clase 2, 3 o 6, apunta al `ObjDef` por
  `objDefs[1]`. Para un objeto sin modelo (como la escalera), un `case` en `SpawnBuiltin` y una llamada a
  `SpawnEntity(tipo, ent)`.
- **Una entidad de clase 0 con efecto al entrar**: un `case` por `ETYPE_*` en `Entity_OnPlayerEnter`
  ([`spawn.c`](../../src/level/spawn.c)), como `ETYPE_LEVEL_END` o `ETYPE_ZONE`.
- **Archivos de otro sitio**: `g_SceneDir` cambia la carpeta del `.taf` y del `.bsd` (`s_TafPathDir`, `s_BsdPathDir`).
  La raíz, las mayúsculas y la versión ISO las pone `CdMakePath` (SLUS) para el `.taf` y el `.bsd`, y `CdBuildFileName`
  para los archivos de `g_FileList` (los `.tsp`).
- **Colores animados, niebla, cielo**: son datos de `SceneDef` (`animColorTab`, `fogDist`, `backR/G/B`, `skyR/G/B`…);
  `Level_SetState` (guion) cambia `fogDist` en marcha.
- **Texturas animadas**: el guion las mueve por `id` (`TexAnim_Step`, `TexAnim_SetFrame`). Los modos están en
  `TEXANIM_*`.

Trampas (comprobadas en el código; tamaños por la distancia al símbolo siguiente en `config/symbols.level*.txt`):
- **Cuatro plazas fijas.** `g_SlotCompartment`, `g_CompartmentDefs`, `g_CompartmentRender`, `g_CompartmentBufs` y
  `g_TexAnims` tienen 4 entradas, y `CompStream_IsLoaded`/`CompStream_ListSpare` recorren 4. Pero `Scene_Create` y
  `Compartments_LoadInitial` usan `SceneDef.numStreamed` sin comprobarlo: una escena con más de 4 se sale de las tablas.
- **Sin comprobación de tamaño**: `TexAnim_Register` admite `count` sin límite, y `TexAnimZone.anim` tiene 32;
  `Compartment_CullTree` no limita `g_VisNodes` (1000 punteros) ni su pila (`stack[32]`); `Mem_FreeLater` no limita
  `g_FreeLater` (275 entradas); `LoadExtraObjDefs` copia a `g_ExtraObjDefs` (40 `ObjDef`) sin mirar cuántas lleva. Solo
  la cola de entidades avisa: 64, y llena → `Fatal_ShowCode(4, 0x28)`.
- **`g_TexAnimFrames`** guarda el fotograma de las texturas con `id` < 0x63 (99). Las demás vuelven al fotograma 0 al
  recargar su compartimento.
- **Todo vive en el heap**: el `.bsd` entero, `g_PrimPool`, los búferes de compartimento (tamaño del mayor + 0x7FF, uno
  por plaza) y los `ObjDef` extra. Un `.bsd` mayor elige un tramo menor si no cabe, y entonces carga menos `ObjDef`
  (`CdLoadFileBestFit`). El margen de heap está en [`memoria.md`](memoria.md#el-heap).
- **Punteros en el sitio**: los `struct` del archivo solo valen con punteros de 4 bytes
  ([`plataforma.md`](plataforma.md#suposiciones-de-formato)).
- **La lectura en flujo depende de la música** (paso 4 de «Compartimentos por zona»).
- `Ladder_Create`, si `Obj_Create` falla, hace `free(def)` con la `EntityDef`, que está dentro del bloque del `.bsd`.

## LEVEL y LEVEL2P

Los módulos de LEVEL2P incluyen los de LEVEL (`#include "../level/x.c"`), salvo `tsp.c`, que es propio. Diferencias:
- **Carga**: los `.taf` y `.bsd` de los dos personajes (`g_CharFiles[g_MatchChar1/2]`) y del juego de armas
  (`g_WeaponSetFiles[g_MatchWeaponSet]`), con `LoadExtraObjDefs`. Sus `ObjDef` van a `g_ExtraObjDefs`, que
  `ObjDef_Get`/`ObjDef_Find` cuentan después de las del nivel. `Match_CharacterName` y `Match_WeaponSet` dan la elección.
  `FreeLevelData` no llama a `EnemyPools_Reset`.
- **Objetos**: `SpawnByType` solo crea `TYPE_SOLID_PROP`. Cualquier otro tipo da NULL, y la entidad vuelve a la cola.
  `SpawnEntityPickup` no arranca animación y devuelve siempre 0. Dos cámaras y dos jugadores (`CreateCamerasAndPlayers`),
  `Player_PickSpawnPoint`, y `Ladder_Update` mira a los dos.
- **TSP** ([`level2p/tsp.c`](../../src/level2p/tsp.c)): sin máscaras de visibilidad (no hay `VisNode_*` ni
  `Scene_VisAtCamera`, y `Scene_Draw` no los llama). El recorte usa la cámara que se dibuja (`g_pDrawCamera`). La versión
  que corre es la de asm, `Compartment_CullTreeAsm`, porque `g_TspCullAsm` vale 1 en los datos; el C de
  `Compartment_CullTree` queda sin usar. Dibuja `Compartment_DrawPolys2P`.
- **Opciones**: `Level_ReadOptions` no toca munición ni `g_LevelResult`.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `LoadScene` | [`load_scene.c`](../../src/level/load_scene.c) | carga `.taf` y `.bsd`, reubica, resuelve la herencia y crea escena, cámara y jugador |
| `FreeLevelData` | [`load_scene.c`](../../src/level/load_scene.c) | borra objetos, mensajes y heap del nivel anterior |
| `Tim_UploadList` | [`load_scene.c`](../../src/level/load_scene.c) | sube a VRAM los TIM seguidos y devuelve dónde acaban |
| `SceneDef_LoadSoundBanks` | [`load_scene.c`](../../src/level/load_scene.c) | carga los bancos de sonido de la tabla del `.taf` |
| `ObjDef_Relocate` | [`load_scene.c`](../../src/level/load_scene.c) | desplazamientos de un `ObjDef` a punteros |
| `ObjDef_RelocVerts` | [`load_scene.c`](../../src/level/load_scene.c) | cabecera de vértices, esquinas escaladas y animaciones de vértices |
| `SceneDef_RelocBones` | [`load_scene.c`](../../src/level/load_scene.c) | hijo y hermano de cada hueso (y sus cinco hermanas `SceneDef_Reloc*`) |
| `LoadPropertySets` | [`load_scene.c`](../../src/level/load_scene.c) | tabla `g_PropertySets` de la escena |
| `LoadExtraObjDefs` | [`load_scene.c`](../../src/level/load_scene.c) | LEVEL2P: otro `.bsd`, sus `ObjDef` a `g_ExtraObjDefs` |
| `CreateCameraAndPlayer` | [`load_scene.c`](../../src/level/load_scene.c) | cámara a la cabeza de la lista, jugador en su inicio |
| `Scene_Create` | [`scene.c`](../../src/level/scene.c) | objeto escena, `g_PrimPool`, archivos `.tsp` y búferes de plaza |
| `Scene_Draw` | [`scene.c`](../../src/level/scene.c) | dibuja los compartimentos cargados y las marcas |
| `Scene_UpdateAnimColors` | [`scene.c`](../../src/level/scene.c) | avanza los colores animados |
| `Compartments_LoadInitial` | [`scene.c`](../../src/level/scene.c) | lee enteros los compartimentos iniciales |
| `CompStream_Step` | [`scene.c`](../../src/level/scene.c) | suelta una plaza sobrante y empieza a leer el que falta |
| `Scene_InitEntities` | [`spawn.c`](../../src/level/spawn.c) | reubica la lista de entidades y sus definiciones |
| `Scene_InitEntityScripts` | [`spawn.c`](../../src/level/spawn.c) | `MSG_INIT` a cada entidad de clase 1–6 |
| `SpawnEntity` | [`spawn.c`](../../src/level/spawn.c) | objeto de una entidad por tipo fijo (jugador, escalera) |
| `Entity_Spawn` | [`spawn.c`](../../src/level/spawn.c) | objeto de una entidad según su clase; si no puede, a la cola |
| `SpawnEntityDef` | [`spawn.c`](../../src/level/spawn.c) | objeto del `ObjDef` de una entidad |
| `SpawnQueue_Step` | [`spawn.c`](../../src/level/spawn.c) | crea una entidad de la cola |
| `Entity_OnPlayerEnter` | [`spawn.c`](../../src/level/spawn.c) | entidad de clase 0: fin de nivel, zona o escalera |
| `Obj_PlaceAtEntity` | [`spawn.c`](../../src/level/spawn.c) | posición y ángulos de la entidad al objeto |
| `FindPlayerStart` | [`spawn.c`](../../src/level/spawn.c) | entidad `ETYPE_START` del jugador n |
| `LoadPaths` | [`spawn.c`](../../src/level/spawn.c) | monta `g_Paths` |
| `SpawnByType` | [`builtin.c`](../../src/level/builtin.c) | creadora según `ObjDef.type` |
| `Ladder_Create` | [`builtin.c`](../../src/level/builtin.c) | escalera sin modelo, con radio y tope de su entidad |
| `ObjDef_InitFromTSP` | [`tsp.c`](../../src/level/tsp.c) | geometría de un `.tsp` en el `ObjDef` de la plaza |
| `StartCompartmentStream` | [`tsp.c`](../../src/level/tsp.c) | abre el flujo 0 sobre el búfer de la plaza |
| `FinishCompartmentLoad` | [`tsp.c`](../../src/level/tsp.c) | monta el compartimento leído |
| `Compartment_CullTree` | [`tsp.c`](../../src/level/tsp.c) | hojas del árbol dentro de la vista, a `g_VisNodes` |
| `Scene_VisAtCamera` | [`tsp.c`](../../src/level/tsp.c) | LEVEL: máscaras de visibilidad en el ojo |
| `DeleteTSPFile` | [`tsp.c`](../../src/level/tsp.c) | libera el bloque del `RenderObj` de la plaza |
| `CdLoadFileBestFit` | [`cd.c`](../../src/level/cd.c) | el tramo más largo de un archivo que cabe en memoria |
| `Cd_LoadFileRetry` | [`cd.c`](../../src/level/cd.c) | archivo entero, con reintentos |
| `FileList_Add` | [`cd.c`](../../src/level/cd.c) | localiza un archivo en el CD (reintenta sin fin) y lo apunta |
| `CdStream_Open` | [`cd.c`](../../src/level/cd.c) | abre un flujo; en el 1 (música) lanza la primera lectura |
| `CdStream_OnRead` | [`cd.c`](../../src/level/cd.c) | callback de `DsRead`: sigue leyendo el flujo 0 |
| `Level_ReadOptions` | [`cd.c`](../../src/level/cd.c) | opciones de la shell a `g_LevelParams` |
| `TexAnim_Register` | [`tex_anim.c`](../../src/level/tex_anim.c) | da de alta las texturas animadas de una plaza |
| `TexAnim_Step` | [`tex_anim.c`](../../src/level/tex_anim.c) | avanza un fotograma las de un `id` |
| `Mem_FreeLater` | [`free_later.c`](../../src/level/free_later.c) | libera ya o dentro de n fotogramas |
| `FreeLater_Update` | [`free_later.c`](../../src/level/free_later.c) | cada fotograma, libera lo que ha cumplido |

## Para saber más

- Research: **Z8** (`ObjDef`, herencia, compartimentos como `ObjDef`/`RenderObj`), **Z17** (flujos del CD,
  `CompStream_*`, la cola de entidades), **AJ2** (`TspHeader`, `TspNode`), **AM2** (`TexAnim`, `TspFace`), **AN3**
  (campos de `SceneDef` y `TspHeader` medidos en el disco), **AV1** (campos de bits de `EntityDef`, `EntityDefZone`),
  **BW1** (lectura de la carga de escena: `CdLoadFileBestFit`, `Entity_OnLeave`/`Entity_OnPlayerEnter`, máscaras del
  TSP).
- [`plataforma.md`](plataforma.md): formatos y reubicación, el asm del dibujo del escenario (`Compartment_DrawPolys`,
  `Compartment_CullTreeAsm`), funciones del TSP sin `return` cuyo valor se usa.
- [`memoria.md`](memoria.md): heap y tamaños.
- [`dibujo.md`](dibujo.md): cómo se dibujan las caras de los compartimentos y los `RenderObj`.
- [`sonido.md`](sonido.md): bancos de sonido y el flujo de la música (flujo 1).
