# Enemigos y objetos del escenario

## Qué hace

Los soldados alemanes y el perro aparecen cuando el guion crea su entidad, patrullan y disparan según su programa de
animación, avisan a los compañeros cuando les dan, pierden el casco de un tiro en la cabeza, sangran (o echan polvo,
según la opción de violencia) y sueltan el arma o un botiquín al morir. Alrededor hay objetos del escenario: decorados
con caja de choque que se rompen, armas fijas que el jugador puede manejar, cajas sin modelo, una alarma que suena por
toda la zona, los recogibles y el cohete V2 de la última misión.

En el código, cada uno es un `Obj` con su creadora (`*_Create`), que pone las máscaras de choque, los radios y sus
manejadores (`onUpdate`, `onDraw`, `onDamage`, `onTouch`, `onCollide`, `onDelete`). Los enemigos llevan además un
bloque de IA (`AiBlock`, [`ia.md`](ia.md)) y un programa de animación que decide qué hacen
([`animacion.md`](animacion.md)); el código C de esta parte solo ejecuta lo que ese programa pide a través de las
variables del objeto (`Obj_GetVar`/`Obj_SetVar`) y de los bits de `Obj.request` y `Obj.state`.

Todo esto es de LEVEL; en LEVEL2P solo existen los sólidos (`SolidProp_Create`) y sus propios recogibles (ver
«LEVEL y LEVEL2P»).

## Archivos

| archivo | qué hay |
|---|---|
| [`enemy.c`](../../src/level/enemy.c) | soldado: `Enemy_Create`, `Enemy_Update`, `Enemy_OnDamage` (cascos, tiros en la cabeza, estadísticas), `Enemy_Draw`, `Enemy_OnDelete` |
| [`enemy_attach.c`](../../src/level/enemy_attach.c) | accesorios (arma, casco, granada): colocar, soltar, caer; disparo (`Enemy_Fire`); aviso a los compañeros (`Enemy_AlertOthers`, `Enemy_AlertStep`); `Enemy_OnTouch` |
| [`enemy_pool.c`](../../src/level/enemy_pool.c) | las dos reservas fijas de 5 plazas para el objeto y la malla de soldados y perros |
| [`dog.c`](../../src/level/dog.c) | el perro: `Dog_Create`, `Dog_Update`, `Dog_OnDamage` |
| [`blood.c`](../../src/level/blood.c) | nubes de polvo (`DustPuff_*`, 5 por enemigo) y gotas de sangre (`Blood_*`, 15 por enemigo) |
| [`prop.c`](../../src/level/prop.c) | decorados (`Prop_*`), armas fijas (`FixedGun_*`), `AnimProp_*`, sólidos (`SolidProp_*`), cajas sin modelo (`BoxProp_*`), alarma (`Alarm_*`) |
| [`spin_prop.c`](../../src/level/spin_prop.c) | objeto que gira según sus variables (`AnimSpinProp_*`) |
| [`pickup.c`](../../src/level/pickup.c) | recogibles de LEVEL: tabla `g_PickupKinds`, salud, munición, mensajes y lo que sueltan enemigos y decorados |
| [`v2.c`](../../src/level/v2.c) | el cohete V2: humo, estallido, luz de la tobera y vuelo |
| [`src/level2p/pickup.c`](../../src/level2p/pickup.c), [`src/level2p/prop.c`](../../src/level2p/prop.c) | los de LEVEL2P: potenciadores y sólidos |

## Estructuras principales

Todas en [`src/level/level.h`](../../src/level/level.h).

- **`EnemyCtl`** (0xBF0, `Obj.ctl` de soldados y perros): `fireState` (la orden de disparo del programa, `EFIRE_*`),
  `pauseLeft`, `burstLeft`, `shotWait` (el ritmo de las ráfagas), `parts` (`AttachList`, los tres accesorios),
  `dust[5]`, `blood[15]` y sus contadores `dustLive`/`bloodLive`, y `flash` (el fogonazo, `Flash`).
- **`AttachList`** / **`Attachment`**: `n` y `part[3]` (0 arma, 1 cabeza, 2 granada). Cada accesorio: `flags`
  (`ATT_SHOWN`, `ATT_FALLING`, `ATT_ON_GROUND`, `ATT_LANDED`, `ATT_USED`, `ATT_DROP`, `ATT_SWAP_MODEL`), `joint`
  (articulación del enemigo de la que cuelga), `offset`, su física al caer (`vel`, `spin`, `gravity`, `friction`,
  `bounces`/`maxBounces`, `life`), `mtx` y su modelo `render`.
- **`AttachmentDef`** (0x3C, `g_AttachmentDefs`, una por accesorio): cómo sale despedido (`speed`, `velY`, `spin`,
  `life`, `friction`, `gravity`, `maxBounces`), el modelo al que cambia al soltarse o al morir el enemigo (`model`), el
  sonido al caer (`sound`, `soundRnd`, `soundBank`) y el ángulo en que se queda (`restRot`).
- **`EnemyWeapon`** (0x30, `g_EnemyWeapons`, cuatro): `model` (con él `Enemy_Create` elige el arma), `kind` (cohete o
  bala), `barrelRear`/`barrelTip` (vértices del cañón), el ritmo (`shotWait`, `burst`, `pause` y su parte al azar) y
  el sonido (`snd`, `sndBank`).
- **`EntityDefEnemy`** (la definición de la entidad, clase 3): `health`, `damage` (de sus balas), `spread`, `aimSkill`,
  `fov`, `detectRange`, `sightRange`, `offscreenFrames`, `objDefs` (`[1]` el modelo que se crea, `[2]` y `[3]` las
  claves del arma y del accesorio de la cabeza), `dropKind`/`dropAmount` (lo que suelta al morir).
- **`EnemyObjSlot`** / **`EnemyMeshSlot`** (`g_EnemyObjPool[5]`, `g_EnemyMeshPool[5]`): `data[0x280C]` y
  `data[0x1300]`, `framesLeft` (espera para soltarla; -0x43 recién tomada) e `isFree`.
- **`DustPuff`** y **`BloodDrop`**: una nube de polvo (vida 60, sube y se apaga) y una gota (cae hasta `Obj.floorY` y
  deja una mancha, `quad[4]`).
- **`AlertQueue`** (`g_AlertQueue`): quién dio la voz (`caller`), dónde (`pos`) y hasta 5 compañeros (`others`,
  `count`).
- **`AlarmCtl`** / **`AlarmTone`**: el sonido que se repite (`bank`, `snd`, `interval`, `jitter`, `vol`, `pitch`,
  `voice`), el punto de la escena (`point`) y los fotogramas que lleva sonando (`frames`).
- **`PickupKind`** (`g_PickupKinds`, 20 en LEVEL) / **`PickupCtl`**: por clase, la entidad que la pide (`type`), el
  modelo, el tamaño del bloque, el arma (`weapon`) y sus funciones `init` y `onTouch`; en el objeto, `kind` y
  `amount` (salud en 16.16 o munición).
- **`V2Ctl`**: los dos emisores (`smoke`, `blast`, `SparkEmitter` de 40 partículas), sus parámetros (`smoke*`,
  `blast*`), la luz de la tobera (`lightOn`, `lightHalfW`, `lightCur`, `lightRadius`, `lightFlicker`) y los puntos
  `emitLocal`/`smokePos`/`blastPos`.

## Flujo

**Creación.** Un guion o un volumen manda crear una entidad (`Entity_SpawnOnce` → `Entity_Spawn`, en
[`spawn.c`](../../src/level/spawn.c)); según su clase, `SpawnEntityDef` → `Entity_SpawnPosed` → `SpawnByType`
([`builtin.c`](../../src/level/builtin.c)) elige la creadora por `ObjDef.type`:

| tipo | creadora | qué es |
|---|---|---|
| `TYPE_SOLDIER` | `Enemy_Create` | soldado |
| `TYPE_DOG` | `Dog_Create` | perro |
| `TYPE_PROP`, `TYPE_BREAKABLE` | `Prop_Create` | decorado con caja de seis planos que recibe daño (`Prop_OnTouch`); el `TYPE_BREAKABLE` ni choca ni recibe daño en C (sin `onTouch`, con `OBJ2_NO_TOUCH`; solo esfera de límites) |
| `TYPE_SPIN_PROP` | `AnimSpinProp_Create` | modelo que gira con las variables 3–5 y se borra cuando la 6 queda por debajo de la 2 |
| `TYPE_FIXED_GUN` | `FixedGun_Create` | arma fija |
| `TYPE_V2` | `V2_Create` | el cohete V2 (MSN9 LVL4, research AR1) |
| `TYPE_ANIM_PROP` | `AnimProp_Create` | modelo sin choque que solo corre su animación |
| `TYPE_SOLID_PROP` | `SolidProp_Create` | como el anterior, con caja de choque |
| `TYPE_BOX`, `TYPE_BOX_GHOST`, `TYPE_BOX2` | `BoxProp_Create` | caja sin modelo del tamaño de la entidad; la «fantasma» no choca |

Los recogibles de una entidad van por `SpawnEntityPickup` → `Pickup_CreateForEntity`. Después la creadora deja el
objeto, `Entity_SpawnPosed` arranca su primera animación y `SpawnEntityDef` lo mete en la lista
(`ObjList_InsertAfterCamera`) y arranca su guion (`Msg_Initialize`). Si la creadora devuelve `NULL`, la entidad vuelve
a la cola de creación (`SpawnQueue_Push`, 64 plazas) y se reintenta en los ratos libres del fotograma
(`SpawnQueue_Step`, [`idle.c`](../../src/level/idle.c)).

`Enemy_Create`, en orden: comprueba los límites (abajo), pide el objeto con `Obj_Create` (40 disparadores de
animación, sin planos), busca el arma en `g_EnemyWeapons` por el modelo de `objDefs[2]`, pide el `AiBlock`
(`AiBlock_Alloc`), pone tipo, máscaras (`collideMask` = jugador, objetos del escenario, explosiones, escena, granadas
y blancos), radios (`radius` 0x3C, `boundRadius` 0x96, `wallRadius` 0x3C), salud (`health << 16`), las variables del
programa (arma, salud en %, puntería, alcances) y los manejadores; rellena la vista del `AiBlock` (`eyeJoint` 0xD,
`detectRange`, `sightRange` —menos de 10 vale 0xAF0—, `fovHalf` = `fov` × 11, `aimSpread`) y crea los accesorios
(`Enemy_InitAttachments`; luego los cuelga: arma en la articulación 0x15, cabeza en 0xD, granada en 0x11, que solo lleva
modelo si `objDefs[0] >= 4`) y el fogonazo (`Flash_Init`). Con el apuntado automático (`g_LevelParams.autoAim`) pide `RENDER_WIDE_PARTS`: piezas de
choque más anchas ([`colision.md`](colision.md)).

**Cada fotograma**, desde `Obj_UpdateAll` ([`objects.c`](../../src/level/objects.c)):

1. `Enemy_AlertStep` (una vez por pasada, antes de los objetos): el último compañero apuntado en `g_AlertQueue`, si ve
   al que dio la voz (`Ai_CanSee`), recibe `REQ_ALERTED`.
2. `Enemy_Update` (el `onUpdate` del soldado): si la salud llega a 0 se suelta de lo que lleve pegado;
   `Enemy_SetRangeVars` (alcances en las variables 5–7, más cortos si el jugador está agachado); `Enemy_Fire` con la
   orden de la variable `EVAR_FIRE`; `Enemy_UpdateAttachments` (accesorios que caen, rebotan y se posan; al posarse
   el arma, si la entidad tiene `dropKind`, suelta ese recogible con `Pickup_Drop`); las órdenes de accesorios del programa (`EVAR_ATTACH` →
   `Enemy_SetAttachments`: soltar, ocultar, mostrar, cambiar de articulación, tirar la granada); `Enemy_AlertOthers`;
   `Obj_CheckAnimTriggers` y `Obj_UpdateAnim` (el programa de animación, con el rumbo pasado por `EVAR_YAW`); los
   efectos de impacto (`EVAR_HIT_FX` → `Enemy_SpawnHitFx`); y `DustPuffs_Update`/`Blood_Update`.
3. `Obj_Move` (con paredes y suelo) → `Enemy_OnCollide`: al aterrizar se para (`ST_BUMPED`); contra una pared pide
   `REQ_HIT_WALL` a su programa. Luego `Ai_Step`.
4. En `Obj_CollideAll`: `Enemy_OnTouch` (choque con la caja de otro: se para o pide `REQ_HIT_WALL` y, con `AI_WALLS`,
   además se pone paralelo a la superficie del choque para rodearlo) y `Enemy_OnDamage`.
5. En el dibujo, `Enemy_Draw`: el modelo, los accesorios puestos (`Enemy_PlaceAttachment`), el polvo, la sangre y el
   fogonazo.

**Disparo** (`Enemy_Fire`, según `EnemyCtl.fireState`): `EFIRE_ONCE`, un tiro al centro del blanco; `EFIRE_BURSTS`,
`EFIRE_AHEAD` (al frente, sin apuntar) y `EFIRE_ANY_ANGLE`, ráfagas de `burst` tiros cada `shotWait` fotogramas con
`pause` entre ellas (con su parte al azar). Un arma de `kind` cohete crea `Rocket_Create`; el resto, `Bullet_Create`
con el daño de la entidad, y `Bullet_PullBack` retrasa la bala tres cuartos de su distancia al tirador. La dispersión
es `AiBlock.aimSpread`; con el jugador agachado, en ráfaga al blanco es fija (±20 en cabeceo, ±90 en rumbo; research
BY3). Al acabar la ráfaga pide `REQ_BURST_END`.

**Daño** (`Enemy_OnDamage`, encima de `Obj_DefaultOnDamage` de [`colision.md`](colision.md)):

- sus propias balas no le dañan; las de otro tirador con `OBJ_ACTOR` y las de otro soldado solo aplican el daño;
- si el golpe le quitó salud: un acierto del jugador para las estadísticas y un contador por pieza (`g_LevelHits*`:
  cabeza, tronco, brazos, piernas);
- **pieza 0, la cabeza**: si lleva algo en ella (accesorio 1, sin caer) la mitad de las veces (`RAND(100) < 50`) sale
  volando (`Attachment_Launch`); si era un casco (`MODEL_HELMET`, `MODEL_HELMET2`) suena a metal (`SND0_HELMET`) y
  sobrevive; si era otra cosa, `SND0_HEADSHOT` y muere. Si no salió volando, muere igual (`Obj_Hurt` con toda su
  salud). El golpe de una explosión en la cabeza cuenta como torso;
- el golpe cuerpo a cuerpo del jugador (`PART_HIT5`) se apaga tras darle (`PART_NORMAL`) y suena `SND0_MELEE`;
- la salud va en % a `VAR_HEALTH`; por debajo del 10 % muere; un proyectil que no es de un actor manda `MSG_HURT` a su
  guion.

**Aviso a los compañeros.** Mientras recibe un golpe (`ST_HIT_FRONT` o `ST_HIT_BACK`), `Enemy_AlertOthers` rehace
`g_AlertQueue` con su posición y hasta 5 soldados o perros con el bit 9 de `Obj.varBits` (`VAR_BITS + 9`); `Enemy_AlertStep` los
atiende de uno en uno, uno por pasada.

**Al morir.** `Obj_Hurt` pone `ST_DIED` y `OBJ_DEAD` y, con `OBJ2_COUNTS_KILL`, suma la baja al jugador. El cadáver se
queda hasta que pasa `offscreenFrames` fuera de la vista (`OBJ_DELETE_OFFSCREEN`, [`objetos.md`](objetos.md)). Con
`VAR_HEALTH` a -1, los accesorios aún puestos cambian al modelo de `AttachmentDef.model` y dejan de colgar del
esqueleto. `Enemy_OnDelete` baja `g_NumEnemies`, libera los accesorios, el modelo (su malla vuelve a la reserva
2 fotogramas después) y el `AiBlock`, marca la entidad `ENT_DEAD` si murió y devuelve la plaza del objeto con la
misma espera (`EnemyObjPool_Release(obj, 2)`).

**Efectos de impacto** (`Enemy_SpawnHitFx`, en la pieza `VAR_HIT_PART`): el tipo lo pone el programa en `EVAR_HIT_FX`
(`DVAR_HIT_FX` en el perro): 1 gotas, 2 polvo, 4 chorro, 8 gotas en racimo o chorro largo. La opción de violencia
`g_LevelParams.goreLevel` lo rebaja: con 0, todo es polvo (`DustPuff_Add`); con 1, chorros y racimos pasan a gotas
(`Blood_Add`); con 2, sin cambios. Los tipos 4 y 8 no ponen la variable a 0 y se repiten cada fotograma mientras el
programa no la cambie (research BY3).

**El perro** (`Dog_Create`) es un `EnemyCtl` sin accesorios ni disparo: `radius`/`wallRadius` 0x50, `boundRadius`
125, todos con el mismo número de instancia (`g_DogInstances`), `onTouch` = `Enemy_OnTouch`. `Dog_Update` avisa a los
compañeros, corre su programa y sus efectos de impacto.

**Objetos del escenario.**

- `Prop_OnTouch`: lo dañan los proyectiles que no son de un actor, las explosiones y el golpe cuerpo a cuerpo del
  jugador (`PART_HIT5`, con el objeto delante y a su alcance). Manda `MSG_HURT`; al romperse (`OBJ_DEAD`) lo marca
  `OBJ_BROKEN`, suma `g_LevelPropsBroken` y suelta su recogible (`Pickup_DropFromProp`). Suena según el modelo.
- `Prop_Create` y `Pickup_Create` posan la entidad en el suelo si está a menos de 55 (`Obj_FloorHeight`).
- `FixedGun_Update`: con `GVAR_MANNED` busca al jugador montado (`PL_MOUNTED`, `hMount`), gira con el mando hasta
  ±0x294 del rumbo de la entidad, cabecea con la mirada de la cámara y dispara cada tres fotogramas mientras se pulsa
  fuego; sin jugador, dispara al jugador. Lleva además un `AiBlock` (alcance 3000) para lo que pida su programa de animación.
- La alarma: `Level_SetState(4, punto)` desde el guion ([`event.c`](../../src/level/event.c)) → `Alarm_Start`:
  crea un `TYPE_ALARM` (`Alarm_Create`, sirena 0x2C), pide `REQ_ALARM` a todos los soldados vivos y manda `MSG_ALARM`
  a los objetos de la entidad del punto; si ya sonaba una, en vez de eso la acaba. `Alarm_Update` repite el sonido y borra la alarma a los 0x708 fotogramas o
  cuando muere la entidad del punto. Con el truco `CHEAT_ALARM`, el sonido es uno al azar de 25.
- El V2: el guion lo maneja por sus variables (`V2VAR_SMOKE`, `V2VAR_LIGHT`, `V2VAR_BLAST`: 1 o 2 cada una; ver
  `V2_Update`); el estallido sacude la cámara y hace vibrar el mando, y la luz dinámica de la escena (`g_pV2Light`)
  sigue a la tobera. Cuando el guion le da destino, `Obj_OnGoalSet` → `V2_StartDive` lo pone en alto al otro lado de
  la meta y vuela (`V2VAR_FLYING`).

**Recogibles de LEVEL.** `Pickup_Create` busca la clase en `g_PickupKinds` por el tipo de la entidad
(`Pickup_FindKind`) y pone `onTouch` e `init` de la tabla; solo choca con el jugador. Las clases 0–2 dan salud
(`HealthPickup_Init`: cantimplora 0xD0000, botiquín 0x200000, de cirujano 0x400000; `HealthPickup_OnTouch` no se
recoge con la salud llena, 128); las de munición (`Pickup_OnTouch`) suman `amount` al arma `weapon` si no está llena;
las 15–19 mandan un mensaje (`MsgPickup_OnTouch`). Lo que suelta un enemigo (`Pickup_Drop`) o un decorado
(`Pickup_DropFromProp`) se crea con una definición en la pila y 150 fotogramas fuera de vista.

## Límites de las reservas

| qué | límite | dónde |
|---|---|---|
| enemigos a la vez (soldados y perros) | `g_MaxEnemies`: 5 (valor inicial del `.data` del overlay; ningún C lo escribe, `grep -rn g_MaxEnemies src/`) contra `g_NumEnemies` | `Enemy_Create`, `Dog_Create` |
| reservas fijas | `g_EnemyObjPool` y `g_EnemyMeshPool`, 5 plazas cada una (`EnemyPools_Reset`, `EnemyPools_Update`); `Enemy_Create` no crea con `g_EnemyPoolsUsed >= 4` (el perro no lo mira) | [`enemy_pool.c`](../../src/level/enemy_pool.c) |
| objeto de un enemigo | 0x280C bytes por plaza (`Obj` + `EnemyCtl` + piezas + disparadores) | `EnemyObjPool_Alloc` |
| malla de un enemigo | 0x1300 bytes por plaza | `EnemyMeshPool_Alloc` |
| accesorios | 3 por enemigo (`Enemy_InitAttachments`) | `AttachList.part[3]` |
| polvo, sangre | 5 nubes y 15 gotas por enemigo | `EnemyCtl.dust`, `EnemyCtl.blood` |
| aviso | 5 compañeros | `Enemy_AlertOthers` |
| clases de recogible | 20 (`Pickup_FindKind`, `i >= 0x14`) | `g_PickupKinds` |

Con los enemigos casi al máximo y entidades esperando en la cola, un objeto con `OBJ2_YIELDS_SLOT` lejos (3501 o más)
y a la espalda del jugador cuenta como fuera de vista para que se borre y deje sitio (`Obj_InViewDist`).

## Datos del disco

- Las entidades y sus definiciones (`EntityDefEnemy`, `EntityDefProp`, `EntityDefPickup`) vienen del `.bsd` de la
  escena ([`escena.md`](escena.md)); `objDefs` se reubica en el sitio (`Entity_RelocClass3`,
  [`plataforma.md`](plataforma.md), «Suposiciones de formato»).
- Los modelos, sus piezas de choque y sus programas de animación son `ObjDef` del mismo `.bsd`.
- `g_EnemyWeapons`, `g_AttachmentDefs` y `g_PickupKinds` son datos inicializados del overlay (su segmento `data` de `config/level.yaml`), no C:
  splat los saca del disco a `asm/level/data/level_data.data.s`, que no está en el repositorio.

## Ganchos para modificar

- **Armas de los enemigos**: `g_EnemyWeapons` (ritmo de ráfaga, sonido, cohete o bala). El arma de cada soldado sale
  de su entidad (`objDefs[2]` debe coincidir con un `model` de la tabla); el daño de sus balas, de
  `EntityDefEnemy.damage`.
- **Cascos y accesorios**: `g_AttachmentDefs` (cómo salen despedidos y su modelo de recambio); la probabilidad del
  casco (`RAND(100) < 50`) y los dos modelos de casco están en `Enemy_OnDamage`.
- **Dureza**: salud, alcances, campo de visión y puntería vienen de la entidad; los radios, de `Enemy_Create`.
- **Daño por zona**: la clase de cada pieza (`ObjPart.kind`) en el modelo, y `inl_ScaleDamage`
  ([`colision.md`](colision.md)).
- **Violencia**: `Enemy_SpawnHitFx` y `g_LevelParams.goreLevel`.
- **Comportamiento**: está en el programa de animación de cada modelo, no en C ([`animacion.md`](animacion.md),
  [`ia.md`](ia.md)); el C solo atiende las variables `EVAR_*` y los bits `REQ_*`.
- **Un tipo nuevo de objeto**: una entrada en `SpawnByType` y su creadora.

Trampas:

- **Más enemigos**: subir `g_MaxEnemies` no basta. Las reservas tienen 5 plazas y `Enemy_Create` se niega con 4 en
  uso; `EnemyObjPool_Alloc` y `EnemyMeshPool_Alloc` reciben el tamaño de `Obj_Create`/`InitRenderObject` pero no lo
  miran (están declaradas sin parámetros): un `EnemyCtl` mayor, más piezas o más disparadores desbordan la plaza sin
  aviso. Memoria: [`memoria.md`](memoria.md).
- Las cuentas de las reservas son raras en el original (research BI2): `EnemyObjPool_Alloc` sube `g_EnemyPoolsUsed`
  y no `g_EnemyObjPoolUsed`, así que el límite de 4 lo marca en la práctica la reserva de mallas.
- `Enemy_Create` no detecta un `AiBlock` que falte (research BY3); `Pickup_Create` usa índice y modelo sin iniciar si
  la clase no está en la tabla.
- `FreeRenderObject` decide si devuelve la malla a la reserva mirando `obj->type`, y para las piezas lo llaman con
  `obj` a `NULL` (lo comenta el código, [`objects.c`](../../src/level/objects.c)): en un puerto, una lectura de `NULL`.

## LEVEL y LEVEL2P

LEVEL2P no tiene soldados, perros, sangre, reservas, V2 ni alarma: `enemy.c`, `dog.c`, `blood.c`, `enemy_pool.c`,
`spin_prop.c` y `v2.c` no están en `src/level2p/`, y su `SpawnByType` solo crea `TYPE_SOLID_PROP`.

- `enemy_attach.c` se incluye, pero casi todo va en `#ifndef LEVEL2P`: quedan `Obj_DistXZ`, `Attachment_Place` (la
  usa `Player_Draw` para el arma del cuerpo del jugador), `Bullet_PullBack` y `Enemy_Fire`, que nadie llama en LEVEL2P
  (`grep -rn 'Enemy_Fire\|Bullet_PullBack' src/level2p`).
- [`src/level2p/prop.c`](../../src/level2p/prop.c) es propio y solo tiene `SolidProp_*`: además llama a
  `Obj_UpdateMatrix` y `Obj_UpdateBounds` al crearlo.
- [`src/level2p/pickup.c`](../../src/level2p/pickup.c) crea potenciadores: `g_PickupKinds` tiene 43 clases (0x2B),
  el objeto no se mueve (`OBJ_FROZEN`; sin suelo debajo se queda en el aire hasta que `Powerup_UpdateFalling` lo posa), dura 900 fotogramas y puede
  reaparecer; `Pickup_CreateForEntity` solo lo crea si la entidad es del juego de armas elegido (`Match_WeaponSet`) o
  de todos (`var5` = 100). El resto está en [`dos_jugadores.md`](dos_jugadores.md).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `SpawnByType` | [`builtin.c`](../../src/level/builtin.c) | elige la creadora por el tipo del `ObjDef` |
| `Enemy_Create` | [`enemy.c`](../../src/level/enemy.c) | crea un soldado con IA, accesorios y fogonazo |
| `Enemy_Update` | [`enemy.c`](../../src/level/enemy.c) | `onUpdate`: alcances, disparo, accesorios, aviso, animación, efectos |
| `Enemy_OnDamage` | [`enemy.c`](../../src/level/enemy.c) | daño, casco y tiro en la cabeza, estadísticas |
| `Enemy_Draw` | [`enemy.c`](../../src/level/enemy.c) | modelo, accesorios, polvo, sangre y fogonazo |
| `Enemy_OnDelete` | [`enemy.c`](../../src/level/enemy.c) | suelta modelos, IA y plaza |
| `Enemy_SetRangeVars` | [`enemy.c`](../../src/level/enemy.c) | alcances en las variables 5–7 |
| `Enemy_UpdateAttachments` | [`enemy.c`](../../src/level/enemy.c) | accesorios que caen, se posan o cambian al morir |
| `Enemy_InitAttachments` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | crea hasta 3 accesorios |
| `Enemy_SetAttachments` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | órdenes del programa sobre los accesorios (soltar, granada…) |
| `Attachment_Launch` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | lanza un accesorio suelto |
| `Attachment_Fall` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | avanza un accesorio que cae y bota |
| `Attachment_Place` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | coloca un accesorio en una articulación |
| `Enemy_Fire` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | tiro único o ráfagas |
| `Enemy_SpawnHitFx` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | polvo o sangre según `goreLevel` |
| `Enemy_OnTouch` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | choque con otro objeto; rodearlo |
| `Enemy_AlertOthers` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | da la voz a hasta 5 compañeros |
| `Enemy_AlertStep` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | atiende un aviso por pasada |
| `EnemyPools_Update` | [`enemy_pool.c`](../../src/level/enemy_pool.c) | descuenta la espera y libera plazas |
| `EnemyObjPool_Alloc` | [`enemy_pool.c`](../../src/level/enemy_pool.c) | plaza de objeto enemigo |
| `Dog_Create` | [`dog.c`](../../src/level/dog.c) | crea el perro |
| `Blood_Add` | [`blood.c`](../../src/level/blood.c) | gotas de sangre |
| `Blood_Update` | [`blood.c`](../../src/level/blood.c) | caída y mancha en el suelo |
| `DustPuff_Add` | [`blood.c`](../../src/level/blood.c) | nube de polvo |
| `Prop_Create` | [`prop.c`](../../src/level/prop.c) | decorado con caja o que se rompe |
| `Prop_OnTouch` | [`prop.c`](../../src/level/prop.c) | daño, rotura y recogible de un decorado |
| `FixedGun_Update` | [`prop.c`](../../src/level/prop.c) | arma fija manejada por el jugador o sola |
| `BoxProp_Create` | [`prop.c`](../../src/level/prop.c) | caja sin modelo |
| `Alarm_Start` | [`prop.c`](../../src/level/prop.c) | arranca la alarma de un punto |
| `Alarm_Update` | [`prop.c`](../../src/level/prop.c) | repite el sonido y la acaba |
| `AnimSpinProp_Update` | [`spin_prop.c`](../../src/level/spin_prop.c) | gira con sus variables |
| `Pickup_Create` | [`pickup.c`](../../src/level/pickup.c) | recogible por su clase |
| `Pickup_Drop` | [`pickup.c`](../../src/level/pickup.c) | lo que suelta un enemigo |
| `V2_Update` | [`v2.c`](../../src/level/v2.c) | humo, estallido, luz y vuelo del V2 |
| `V2_StartDive` | [`v2.c`](../../src/level/v2.c) | lo coloca para volar hacia su meta |

## Para saber más

- research Z16 (enemigos y objetos del escenario), Z17 (reservas fijas, aviso a los compañeros), AF4 (las tablas
  `g_EnemyWeapons` y de accesorios), AF5 (`V2Ctl`), AR1 (perro, sangre, polvo, V2, cajas), BI2 (las cuentas de las
  reservas), BO4 (`OBJ_FIXED_GUN`), BX2 (`g_PickupKinds` en el build desplazado), BY3 (la pasada de enemigos).
- [`colision.md`](colision.md) (piezas, cajas y daño), [`ia.md`](ia.md), [`animacion.md`](animacion.md),
  [`objetos.md`](objetos.md), [`proyectiles.md`](proyectiles.md), [`escena.md`](escena.md),
  [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md), [`plataforma.md`](plataforma.md).
