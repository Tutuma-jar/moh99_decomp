# Proyectiles y marcas de impacto

## Qué hace

Todo lo que se dispara o se lanza es un objeto proyectil: balas (con una estela de luz, el trazador), perdigones de
la escopeta, cohetes del bazuca (con estela de humo y luz) y granadas (que rebotan, ruedan, avisan a los enemigos y
estallan al acabar la espoleta). Los crean el jugador (`Player_Fire`, `Player_ThrowGrenade`: ver
[`jugador.md`](jugador.md)) y los enemigos (`Enemy_Fire`, en [`enemy_attach.c`](../../src/level/enemy_attach.c)). Un
proyectil se mueve con el movimiento genérico de los objetos; sus manejadores deciden qué pasa al chocar con el
escenario (rebote, chispazo, marca en la pared o explosión) y al tocar a otro objeto (daño). Las balas que dan en el
escenario dejan una **marca de impacto** (`decal.c`): un cuadrado con la textura del agujero pegado a la pared, de un
anillo de 100. La explosión, el humo, las chispas y los restos son efectos ([`efectos.md`](efectos.md)); la geometría
del choque, [`colision.md`](colision.md); la munición del HUD, [`hud.md`](hud.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`projectile.c`](../../src/level/projectile.c) | creación (`Projectile_Create` y las creadoras por clase), manejadores `Projectile_*`/`Grenade_*`, puntería (`Projectile_Aim`, `Vec_AnglesTo`), trazador y humo del cohete; también la recarga y el texto de munición del jugador |
| [`decal.c`](../../src/level/decal.c) | marcas de impacto: `Decal_Add`, `Decal_SetQuad` y el encaje en el triángulo (`Decal_FitOnX/Y/Z`) |
| [`tsp.c`](../../src/level/tsp.c) | dibujo de las marcas (`Decals_Draw`, `Decal_InitPrim`) |
| [`enemy_attach.c`](../../src/level/enemy_attach.c) | disparo de los enemigos (`Enemy_Fire`) y `Bullet_PullBack` |
| [`objects.c`](../../src/level/objects.c) | `Obj_Move` (mueve y llama a `onCollide`) y `Obj_CollideAll` (choques entre objetos, balas por trayectoria) |

## Estructuras principales

**`ProjectileCtl`** ([`level.h`](../../src/level/level.h), 0x90 bytes; el `ctl` de todo proyectil). Campos clave:

- `flags` (`PROJ_*`, 16 bits): `PROJ_ACCEL_Y` (gravedad propia), `PROJ_BOUNCES`, `PROJ_RICOCHETS` (sale reflejado),
  `PROJ_ROLLING`, `PROJ_KEEPS_SPEED`, `PROJ_FUSE` (espoleta), `PROJ_EXPLODES`, `PROJ_TRACER`, `PROJ_SMOKE`,
  `PROJ_ALERTS` (avisa a los enemigos), `PROJ_FROM_START` (la estela sale de `startPos` el primer fotograma),
  `PROJ_HIT_NOW` (ha chocado en este fotograma).
- `life` (fotogramas de vida), `fuse` (espoleta), `onFuse` (función al acabar la espoleta; `NULL`: la explosión).
- `hShooter`: handle del tirador; un proyectil nunca le hace daño.
- `accelY`: lo que gana `vel.y` cada fotograma con `PROJ_ACCEL_Y`.
- `noCollide`/`savedMask`: fotogramas en que el disparo del jugador no choca con recogibles ni escenario mientras va
  de la cámara a la mira (`Projectile_AimFromCamera`).
- `tracer[2]`: la `LINE_G2` del trazador, una por búfer; `startPos`: posición al dispararlo.
- `spin`/`spinVel`: giro propio de la granada. `smoke`: el `SmokeEmitter` del cohete, a continuación del bloque.
- `hitFlags`: banderas del choque aplazado de una bala. `voice`: su sonido. `prevSpeed`.

**`Obj`** ([`level.h`](../../src/level/level.h)): del objeto proyectil importan `type` (`TYPE_BULLET` `0x13F6`,
`TYPE_PELLET` `0x13F7`, `TYPE_ROCKET` `0x13F1`, `TYPE_GRENADE` `0x13F3`; `IS_PROJECTILE` reconoce `0x13F0`–`0x13F9`),
`damage` (el daño que hace, 16.16), `shotWeapon` (arma que lo disparó, para las bajas por arma), `flags`
(`OBJ_PROJECTILE`, `OBJ_PLAYER_SHOT`/`OBJ_ENEMY_SHOT`, `OBJ_GRENADE`), `flags2` (`OBJ2_BULLET`: choca por su
trayectoria; `OBJ2_LEAVES_DECAL`; `OBJ2_HIT_PENDING`; `OBJ2_FIRST_HIT`: solo el primer objeto del trayecto),
`collideMask`, `trace` (el `TraceHit` del último choque con el escenario) y `hitNormal`.

**`Decal`** ([`level.h`](../../src/level/level.h), 0x80 bytes; `g_Decals[100]`, índice del último `g_DecalIdx`):
`flags` (`DECAL_USED`, `DECAL_DIRTY0`/`DECAL_DIRTY1`: rehacer la primitiva de ese búfer), `corner[4]` (esquinas en el
mundo), la imagen en VRAM (`texX`, `texY`, `texW`, `texH`, `clutX`, `clutY`) y `prim[2]` (un `POLY_FT4` por búfer).

**`TraceHit`** ([`level.h`](../../src/level/level.h), 0x28 bytes): punto, normal y los tres vértices del triángulo
alcanzado; es lo que recibe `Decal_Add` (como `SVECTOR *`: `pos[0]` el punto, `pos[1]` la normal).

## Las creadoras

Todas acaban en `Projectile_Create(tirador, tipo, modelo, velocidad, rear, tip, blanco, …, daño, vida, extra del
bloque, …, alt, flags, flags2, collideMask)`: crea el objeto con dos piezas de choque y `sizeof` 0x90 + extra, pone los
manejadores (`Projectile_Update`, `Projectile_Draw`, `Projectile_OnDamage`, `Projectile_OnCollide`,
`Projectile_OnDelete`), hereda `OBJ_ACTOR` del tirador, multiplica el daño por 4 si el tirador es el jugador con
`PL_CHEAT_DAMAGE` (solo LEVEL), lo coloca con `Projectile_Aim` y lo añade a la lista (`ObjList_Append`). Si el
tirador es el jugador y su arma lleva `WEAPON_PULL_BACK`, lo retrasa tres cuartos de la distancia de la boca al cuerpo.

| creadora | modelo | velocidad (por fotograma) | daño | vida | además |
|---|---|---|---|---|---|
| `Bullet_Create` | ninguno | 600–669 al azar | el que se le pasa | 15 | trazador; `OBJ2_BULLET`, `OBJ2_FIRST_HIT`; dispersión de ±2^`spreadBits` |
| `Pellet_Create` | ninguno | 350–749 al azar | `0x20000` | 15 | trazador, `OBJ2_LEAVES_DECAL`, desvío al azar de hasta ±64 en cabeceo y rumbo |
| `Rocket_Create` | `0x9EED43D5` | 200 | `0x1E0000` (LEVEL2P `0x40000`) | 30 | `PROJ_EXPLODES`, humo (`Smoke_Init`), luz dinámica `g_DynLight` (radio 500) |
| `Grenade_Create` | el que se le pasa | la carga del lanzamiento | `0xA0000` (LEVEL2P `0x4000`) | 150 | gravedad `0x30000`, rebote, espoleta, `PROJ_ALERTS`, giro al azar |

`Bullet_Create`, `Pellet_Create` y `Rocket_Create` del jugador rebotan sin perder velocidad
(`PROJ_FUSE | PROJ_RICOCHETS | PROJ_KEEPS_SPEED`) con el truco `CHEAT_RICOCHET` (en LEVEL2P, el potenciador
`POWER_RICOCHET`). El jugador pasa a `Bullet_Create` `flags2 = 0x20` (`OBJ2_LEAVES_DECAL`): sus balas dejan marca. Los
subfusiles y el BAR crean balas de tipo `TYPE_PELLET` con `spreadBits` 11 (`Player_Fire`).

**Puntería** (`Projectile_Aim`): con `alt` (modos de mira libre del jugador) sale de `PlayerCtl.aimFrom` hacia
`PlayerCtl.aim` (`Projectile_AimFromCamera`) y no choca con recogibles ni escenario hasta llegar a la distancia de la
mira; con el visor, desde la cámara; la granada (de quien sea) y el cohete del jugador, desde el cañón con el giro del tirador; el
resto, del cañón (`Weapon_GetBarrelPoints`) hacia el blanco o en la dirección del cañón (`Projectile_AimAngles`,
`Vec_AnglesTo`).

## Flujo

**Por fotograma**, dentro de `Obj_UpdateAll`:

1. `Projectile_Update` (`onUpdate`): resta vida (a 0, `Obj_Delete`); cuenta `noCollide` y repone `collideMask`;
   granada → `Grenade_HandleRequests`; espoleta (`PROJ_FUSE`): al llegar a 0, `onFuse` o, con `PROJ_EXPLODES`,
   `Explosion_Create` + `Debris_Create` + `Explosion_PlaySound` y borrado; pegado a una articulación (`hAttach`), quieto;
   si rueda, frena hasta pararse y calla su voz; suma `accelY` a `vel.y`; con humo, `Smoke_Update` (al acabarse, borrado).
2. `Obj_Move` mueve el objeto y, si choca con el escenario, llama a **`Projectile_OnCollide`**:
   - una bala (`OBJ2_BULLET`) aplaza el choque (`OBJ2_HIT_PENDING`, guarda `hitFlags`) hasta `Obj_CollideAll` del
     mismo fotograma, que la traza contra los objetos y, si sigue pendiente, la vuelve a llamar; entonces, con
     `OBJ2_LEAVES_DECAL`, `Decal_Add(&obj->trace.point)` y, si no rebota, 2–4 esquirlas (`Debris_Create`);
   - con suelo o pared (o `PROJ_RICOCHETS`), si rebota (`PROJ_BOUNCES` o `PROJ_RICOCHETS`) y no lleva
     `PROJ_KEEPS_SPEED`: pierde un tercio de la velocidad y pasa a rodar si toca el suelo bajando poco; suena el
     rebote; con `PROJ_RICOCHETS` sale reflejado en la normal, y una granada que rueda con `PROJ_ALERTS` avisa una vez
     a soldados y perros a menos de 1200 (`REQ_GRENADE_NEAR`; al más cercano, `REQ_GRENADE_GRAB` si es perro; si no,
     `REQ_GRENADE_DIVE` con tres o más cerca, o `REQ_GRENADE_GRAB` si está a menos de 1000);
   - sin espoleta: explota (`PROJ_EXPLODES`, `Explosion_Create(obj, 0xA, 0xC, 0x82, …)`) o hace un chispazo
     (`Projectile_Sparks`), y se borra.
3. `Obj_CollideAll` → **`Projectile_OnTouch`** (puesto por las creadoras): nunca al tirador ni a otro proyectil; una
   bala traza su recorrido contra el objeto (`Obj_TraceMove`), lo demás choca por volumen (`Obj_Collide`). Contra una
   caja (`TYPE_BOX`) no cuenta. Si da: el que explota estalla ahí; el resto, chispazo y esquirlas contra lo que tapa la
   vista (`OBJ2_BLOCKS_SIGHT`), sonido de carne contra un soldado, y se borra. La bala llama además al `onTouch` del
   objeto tocado. El daño no va por `onTouch`: cuando las piezas se tocan (o el rayo de la bala da en una pieza),
   `Obj_CollideAll` llama al `onDamage` de los dos, y el del blanco lo aplica (`Obj_DefaultOnDamage` → `Obj_Hurt`, en
   [`colision.md`](colision.md)).
4. **`Projectile_OnDamage`** / **`Grenade_OnDamage`**: un golpe que no viene del tirador ni de otro proyectil (ni,
   en `Projectile_OnDamage`, de un objeto de tipo `0x25`; en `Grenade_OnDamage`, de una caja `TYPE_BOX`) hace
   estallar al que explota; el resto se borra (la granada no se borra: solo estalla si explota).
5. Dibujo, `Projectile_Draw`: el cohete dibuja su humo (`Projectile_DrawSmoke`); los de trazador solo la línea
   (`Projectile_DrawTracer`, de la posición anterior a la actual); la granada, con su propio giro (`spin`); el resto,
   su modelo.
6. `Projectile_OnDelete`, una sola vez (`deleted`): si el objeto de `hAttach` aún lo apunta, le borra ese handle; para su
   voz; llama a `SimpleObjectDeleteHandler` (con estela) o a `ObjectDeleteHandler`, y deja de ser la luz dinámica.

**La granada en manos del enemigo** (`Grenade_HandleRequests`, bits de `Obj.request` de la granada):
`REQ_GRENADE_HELD` la pega a la articulación `0x11` del soldado o perro más cercano con 90 de espoleta;
`REQ_GRENADE_THROW` la lanza desde la mano hacia donde mira, más fuerte cuanto más lejos está el jugador;
`REQ_GRENADE_TOSS` la despide sin cogerla; `REQ_GRENADE_DROP` la suelta. En C nadie fuera de `projectile.c` escribe
esos bits (grep de `REQ_GRENADE_HELD`, `REQ_GRENADE_THROW`, `REQ_GRENADE_TOSS` y `REQ_GRENADE_DROP`); llegan por la orden 63 de animación (`AnimCmd_RequestTo`), que enciende bits de
`request` en otro objeto.

**Marcas.** `Decal_Add`: si el punto está a menos de 16 de la marca anterior (`g_LastDecalPos`) o no hay normal, nada;
si no, la siguiente de las 100 (en anillo: la 101 pisa la más vieja), `Decal_SetQuad` (tamaño 5–8 al azar, encajado en
el triángulo por el eje dominante de la normal con `Decal_FitOnX/Y/Z`, girado a la normal con la GTE), la textura del
agujero (`0x3E0`, `0xC0`, 7 × `0x1F`, CLUT `0x3E0`, `0xFC`) y `DECAL_DIRTY0 | DECAL_DIRTY1`. `Decals_Draw` (desde
`Scene_Draw`, [`dibujo.md`](dibujo.md)) proyecta cada marca usada, rehace su primitiva si hace falta y la adelanta un
poco en profundidad para que quede sobre la pared. `Decals_Reset` las vacía en cada vida (`InitNewLife`).

## Datos del disco

Ninguno propio. Los proyectiles sin modelo pasan `-1`; el cohete usa el `ObjDef` de id `0x9EED43D5` y las granadas el
que les pasa su creador (`MODEL_GRENADE`, `MODEL_GERMAN_GRENADE` en `Player_ThrowGrenade`), que deben estar en la
escena (formato en [`plataforma.md`](plataforma.md#suposiciones-de-formato)). La textura de la marca, la del fogonazo y
la del humo son coordenadas fijas de VRAM.

## Ganchos para modificar

- **Velocidad, vida, daño de una clase de proyectil**: los argumentos de `Projectile_Create` en su creadora (tabla de
  arriba). El daño de pistolas, fusil y subfusiles sale de `WeaponDef.damage`; el de perdigones, cohete y granada está
  fijo en la creadora ([`jugador.md`](jugador.md#ganchos-para-modificar)).
- **Comportamiento**: los bits `PROJ_*` que pone cada creadora (p. ej. quitar `PROJ_ALERTS` a la granada, o dar
  `PROJ_RICOCHETS` a las balas). `onFuse` permite otra acción al acabar la espoleta sin tocar `Projectile_Update`.
- **Explosión**: las llamadas a `Explosion_Create` usan tres juegos de argumentos (al chocar con el escenario sin
  espoleta, `0xA, 0xC, 0x82`; al tocar un objeto o recibir daño, `6, 6, 0x4B`, en `Projectile_OnTouch`,
  `Projectile_OnDamage` y `Grenade_OnDamage`; al acabar la espoleta, `8, 0xA, 0x55`), con su número de fuegos, humo,
  tamaño y daño ([`efectos.md`](efectos.md)).
- **Trazador**: colores en `Projectile_SetTracer` (llamada de `Bullet_Create`/`Pellet_Create`: `0xE6, 0xB4, 0x46` la
  punta y `0x28, 0x14, 0xA` la cola).
- **Marcas**: el número (100) está escrito a mano en `Decal_Add`, `Decals_Draw` y `Decals_Reset` (99 hacia atrás) y
  `g_Decals` es una tabla fija del `.data` de LEVEL.BIN: subirlo exige cambiar los tres y mover los datos
  ([`memoria.md`](memoria.md)). La textura, en `Decal_Add`.
- **Plataforma**: el trazador y el humo escriben `LINE_G2` y `POLY_FT4` con la GTE y el scratchpad (`Scratch190` en
  `0x1F800190`); `Projectile_DrawTracer` guarda además un registro de la GTE en `0x1F800198` con `__asm__`
  ([`plataforma.md`](plataforma.md)). `Projectile_OnDamage` calcula un punto medio con `parts[part]` aunque `part`
  sea -1 (lee antes de la tabla y no usa el resultado; research BY2).

## LEVEL y LEVEL2P

`projectile.c` y `decal.c` de LEVEL2P incluyen los de LEVEL; las diferencias van en `#ifdef LEVEL2P`:

- `Projectile_Create` propio: el proyectil hereda `OBJ2_PLAYER1`/`OBJ2_PLAYER2` del tirador, no aplica el ×4 de
  `PL_CHEAT_DAMAGE` y llama a `Obj_UpdateBounds`.
- Daño menor del cohete (`0x40000`) y de la granada (`0x4000`).
- El rebote de balas, perdigones y cohetes del jugador sale del potenciador `POWER_RICOCHET` (`PlayerCtl.powerFlags`),
  no del truco.
- `Projectile_AimFromCamera` quita también `OBJ_PROP` de la máscara mientras el disparo va a la mira; con el visor, el
  disparo sale de la cámara del tirador (`PlayerCtl.hCamera`), no de `g_pCameraObj`.
- El trazador se dibuja un fotograma sí y otro no (`life & 1`).
- `Player_Reload` no cuenta `g_LevelReloads`.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Projectile_Create` | [`projectile.c`](../../src/level/projectile.c) | crea el objeto proyectil, sus manejadores y lo apunta |
| `Bullet_Create` | [`projectile.c`](../../src/level/projectile.c) | bala con trazador y dispersión |
| `Pellet_Create` | [`projectile.c`](../../src/level/projectile.c) | perdigón de la escopeta |
| `Rocket_Create` | [`projectile.c`](../../src/level/projectile.c) | cohete con humo y luz |
| `Grenade_Create` | [`projectile.c`](../../src/level/projectile.c) | granada con gravedad, rebote y espoleta |
| `Projectile_SetTracer` | [`projectile.c`](../../src/level/projectile.c) | colores de la línea del trazador |
| `Projectile_Aim` | [`projectile.c`](../../src/level/projectile.c) | posición y orientación de salida |
| `Projectile_AimFromCamera` | [`projectile.c`](../../src/level/projectile.c) | el disparo del jugador hacia la mira |
| `Projectile_AimAngles` / `Vec_AnglesTo` | [`projectile.c`](../../src/level/projectile.c) | ángulos hacia un punto |
| `Weapon_GetBarrelPoints` | [`projectile.c`](../../src/level/projectile.c) | atrás y boca del cañón en el mundo |
| `Projectile_Update` | [`projectile.c`](../../src/level/projectile.c) | vida, espoleta, rodar, gravedad, humo |
| `Projectile_OnCollide` | [`projectile.c`](../../src/level/projectile.c) | choque con el escenario: marca, rebote, explosión |
| `Projectile_OnTouch` | [`projectile.c`](../../src/level/projectile.c) | choque con un objeto |
| `Projectile_OnDamage` / `Grenade_OnDamage` | [`projectile.c`](../../src/level/projectile.c) | daño al proyectil |
| `Grenade_HandleRequests` | [`projectile.c`](../../src/level/projectile.c) | coger, lanzar o soltar la granada |
| `Projectile_Draw` | [`projectile.c`](../../src/level/projectile.c) | dibujo por clase |
| `Projectile_DrawTracer` / `Projectile_DrawSmoke` | [`projectile.c`](../../src/level/projectile.c) | línea del trazador y humo del cohete |
| `Projectile_OnDelete` | [`projectile.c`](../../src/level/projectile.c) | limpieza al borrarlo |
| `Projectile_Sparks` / `Explosion_PlaySound` | [`projectile.c`](../../src/level/projectile.c) | chispazo y sonido de explosión |
| `Bullet_PullBack` | [`enemy_attach.c`](../../src/level/enemy_attach.c) | retrasa la bala del enemigo y marca `PROJ_FROM_START` |
| `Decal_Add` | [`decal.c`](../../src/level/decal.c) | nueva marca de impacto |
| `Decal_SetQuad` | [`decal.c`](../../src/level/decal.c) | esquinas de la marca sobre la superficie |
| `Decal_FitOnX` / `Decal_FitOnY` / `Decal_FitOnZ` | [`decal.c`](../../src/level/decal.c) | encaja la marca en el triángulo |
| `Decals_Draw` | [`tsp.c`](../../src/level/tsp.c) | dibuja las marcas visibles |
| `Decals_Reset` | [`main_loop.c`](../../src/level/main_loop.c) | vacía las 100 marcas |

## Para saber más

- research Z16 (proyectiles y sus creadoras), Z17 (marcas de impacto), BO3 (`Explosion_PlaySound`,
  `Projectile_Sparks`, sonidos del banco 0), BW5 y BY2 (lectura de `projectile.c` y `decal.c`), BE18.
- [`jugador.md`](jugador.md), [`efectos.md`](efectos.md), [`colision.md`](colision.md), [`objetos.md`](objetos.md),
  [`dibujo.md`](dibujo.md), [`hud.md`](hud.md), [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md),
  [`plataforma.md`](plataforma.md).
