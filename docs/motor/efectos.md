# Efectos visuales

## Qué hace

Explosiones con fuego, humo y luz; trozos que saltan de un impacto; chispas de las balas; fuentes de humo; el fogonazo de
las armas; y los fundidos y destellos de pantalla. Cada efecto es un **objeto** más de la lista (`Obj`), sin modelo
(`Obj_Create` con modelo -1), con su bloque de clase en `Obj.ctl` y sus partículas detrás del bloque. Cada fotograma su
`onUpdate` mueve las partículas y su `onDraw` las proyecta con el GTE y añade primitivas a la tabla de ordenación. Al
acabar las partículas, el objeto se borra solo (`Obj_Delete`). Todos se meten en la lista con
`ObjList_InsertAfterCamera`. El fogonazo del arma es la excepción: no es un objeto, va dentro del bloque de quien
dispara (`Flash`). El indicador de impacto del HUD se explica en [`hud.md`](hud.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`particles.c`](../../src/level/particles.c) | el dibujo de una imagen de cara a la cámara (`Sprite_Draw`, `SpriteDesc_Init`); el fogonazo (`Flash_*`); el emisor de humo genérico (`Smoke_*`); las chispas (`Sparks_*`) y los estallidos de estelas (`Burst_*`) |
| [`explosion.c`](../../src/level/explosion.c) | la explosión (`Explosion_*`): fuego, humo, daño en un radio, temblor de cámara y mando, luz dinámica |
| [`debris.c`](../../src/level/debris.c) | los trozos de un impacto con su humo (`Debris_*`) y los objetos que solo son un emisor de humo (`SmokeObj_*`, `SmokeSource_*`) |
| [`fade.c`](../../src/level/fade.c) | fundidos (`ScreenFade_*`) y destellos (`ScreenFlash_*`) de pantalla completa |

Las partículas del cohete V2 (tipo 0x1774, `SparkEmitter`) están en [`v2.c`](../../src/level/v2.c), con el cohete, y el
humo de los cohetes (del jugador y de los enemigos) lo dibuja `Projectile_DrawSmoke` en [`projectile.c`](../../src/level/projectile.c).

## Estructuras principales

Todas en [`src/level/level.h`](../../src/level/level.h).

**`SpriteDesc`**: descriptor de una imagen para `Sprite_Draw`. `w`, `h` (tamaño en el mundo antes de escalar); `texX`,
`texY` (sitio en la VRAM: los 6 bits bajos de `texX` son la u ×4 y los bits 6–9 la página; el byte bajo de `texY` es la v);
`clutX`, `clutY` (paleta); `texW`, `texH` (tamaño en la textura); `blend` (0 opaca; si no, semitransparente con el modo
`blend − 1`); `numFrames`, `frame`, `frameStep`, `frameTimer` (animación por fotogramas: `texX` avanza `frameStep`).

**`SprGroup`** y **`SprPart`**: un grupo de imágenes y sus partículas. El grupo lleva `state` (1 vivo, 2 acabado),
`count`, `live`, `burstDelay`, `scale`, `drag`, `gravity` y, de +0x18 a +0x26, la imagen (lo que se copia al
`SpriteDesc`). La partícula (0x3C bytes) tiene un ciclo de brillo: `state` (`SPR_GROWS` 3, `SPR_HOLDS` 4, `SPR_FADES` 5,
`SPR_DONE` 6), `bright` (16.16, su parte entera es el color), `growRate`, `maxBright`, `holdLeft`, `fadeRate`; además
`kind` (bit 0: fuego), `delay`, `spin`, `angle`, `w`, `h`, `pos` y `vel`.

**`ExplosionCtl`**: `fireDone`, `smokeDone` y dos `SprGroup`, `fire` y `smoke`; detrás, las `SprPart` de los dos.

**`DebrisCtl`**, **`DebrisGroup`**, **`DebrisPart`**: lo mismo para los trozos de un impacto. `DebrisCtl` lleva
`chunksDone`, `smokeDone` y dos grupos, `chunks` y `smoke`. El grupo añade `maxFall` (la gravedad solo suma mientras la
velocidad vertical no pase de él). La partícula (0x34 bytes) lleva `flags` (`DEBRIS_USED`, `DEBRIS_DEAD`), `wait`
(fotogramas antes de moverse y dibujarse), `life` (el doble es su gris), `tri` (triángulo en vez de cuadrado), `ang` y
`spinX/Y/Z`, color `r`, `g`, `b`, `w`, `h`.

**`SmokeEmitter`** y **`SmokePuff`**: el emisor de humo genérico (0xB64 bytes): 20 bocanadas fijas (`puffs[20]`) con dos
`POLY_FT4` cada una (`prim[20][2]`, una por búfer). Campos clave: `flags` (`SMOKE_FINITE`, `SMOKE_PER_PUFF`,
`SMOKE_PER_BURST` dicen qué resta de `remaining`; `SMOKE_DRAG`, `SMOKE_ACCEL`, `SMOKE_MATRIX`, `SMOKE_CENTERED`), `pos`,
`remaining` (0x7FFF, sin fin), `emitDelay`, `burstCount`, `vel`/`velRand`, `spread`, `speed`, `life`, `accel`, `drag`,
`maxSpeed`, `texFrames`/`texFrameTime`. La bocanada lleva `flags` (`PUFF_USED`), `vel`, `pos`, `life` (0x7D00 o más, sin
fin; `life << 4` es su gris) y el fotograma de su textura.

**`SparksCtl`** y **`Spark`**: un grupo de chispas con sitio para 8 (`sparks[8]`; `Sparks_Create` no limita `n`, y su
único llamador pasa 8); cada `Spark` es un trazo de `from` a `to` con un color en cada punta (`col0`, `col1`). `life`, la textura (`texX`, `texY`, `clutX`, `clutY`, `texW`, `texH`, `blend`).

**`BurstCtl`** y **`BurstSprite`**: un estallido de `count` estelas (dos tandas de `n`, cada una con su textura en
`spr[2]`); `life`, `widthShift` (grosor: el largo de la estela `>> widthShift`), `parts` (las `Spark`, detrás del bloque).

**`Flash`** (0x88): el fogonazo de un arma, dentro de `PlayerCtl.flash`, `EnemyCtl.flash` o como todo el `Obj.ctl` del
arma fija. `point` (vértice de la pieza o articulación del dueño), `frames`, `offset`, `hOwner`, `part`, `prim[2]`,
`sprite` (un `SpriteDesc`).

**`ScreenFadeCtl`** y **`ScreenFlashCtl`**: `flags` (`FADE_ON`, `FADE_RAMP` y, en LEVEL2P, `FADE_PLAYER(pad)`),
`delay`, `steps`, `hold`, el color actual `r`, `g`, `b` y su paso `stepR/G/B`, y dos primitivas a pantalla completa, una
por búfer de dibujo: `POLY_FT4 prim[2]` en el fundido; `POLY_F4 prim[2]` y `DR_TPAGE tpage[2]` en el destello.

**`DynLight`** (`g_DynLight`, con su dueño en `g_pDynLightObj`): la luz puntual de la explosión, que también usan el cohete
(`Rocket_Create`) y el V2 (`r`, `g`, `b`, `radius`, `radiusSq`). La lee el asm del dibujo de los compartimentos ([`comp_draw.h`](../../src/main/comp_draw.h)).

Tipos de objeto (`Obj.type`, constantes `TYPE_*`): `TYPE_EXPLOSION` (0x31) para la explosión **y** los trozos;
`TYPE_PARTICLES` (0x23) para chispas y estallidos; `TYPE_SMOKE` (0x1644) para el emisor de humo suelto; `TYPE_FADE` (0x32)
para el fundido. El destello es `TYPE_NONE`.

## Flujo

**Quién crea los efectos.**

- `SpawnEffect` ([`event.c`](../../src/level/event.c)): el efecto que pide un guion, por clase (`kind`): 0 y 5,
  explosión pequeña con trozos (`Explosion_Create` + `Debris_Create`); 1 y 6, 2 a 4 trozos con humo; 2, fuente de humo
  (`SmokeSource_Create`); 3, solo trozos; 4, explosión grande con destello (`ScreenFlash_Create`) que no daña al jugador;
  7 y 8, explosión mínima con 2 a 4 trozos con humo.
- [`projectile.c`](../../src/level/projectile.c): granadas y cohetes crean `Explosion_Create` + `Debris_Create` (y
  `Explosion_PlaySound`); las balas, `Debris_Create`; `Projectile_Sparks` llama a `Sparks_Spawn`; `Rocket_Create` lleva un
  `SmokeEmitter` detrás de su `ProjectileCtl`.
- `Explosion_Update`, en su primer fotograma, lanza las chispas con `Burst_Spawn`.
- Fundidos: `InitNewLife` (al empezar la vida, de pantalla negra a la imagen: color restado 0xFF → 0), `Player_Die` y `Player_UpdateDead`
  (fundido de la muerte y de la reaparición). Destello: solo `SpawnEffect` clase 4.
- Fogonazo: `Flash_Init` al preparar el arma (`player.c`, `enemy.c`, `prop.c` para `FixedGun_Create`), `Flash_Trigger` al
  disparar y `Flash_Draw` dentro del `onDraw` del dueño.

**Por fotograma** (los efectos son objetos: los mueve `Obj_UpdateAll` y los dibuja el dibujo de la lista):

```
Explosion_Update  → (1.er fotograma) Burst_Spawn, Camera_Shake, PadSetVibration
                  → Explosion_UpdateParts(fire), Explosion_UpdateParts(smoke)
                  → luz: g_DynLight crece 8 fotogramas y se apaga; con los dos grupos acabados, Obj_Delete
Explosion_Draw    → Prim_Begin → Sprite_Draw por partícula (fuego, luego humo) → Prim_End
Debris_Update     → Debris_UpdateParts(chunks), Debris_UpdateParts(smoke) → Obj_Delete al acabar los dos
Debris_Draw       → POLY_FT4 girado a mano con el GTE por trozo; Sprite_Draw por nube de humo
SmokeObj_Update   → Smoke_SetPos(pos del objeto) → Smoke_Update (mueve y emite)
SmokeObj_Draw     → SmokeObj_DrawPuffs (las 20 bocanadas, con sus primitivas propias)
Sparks_Update / Burst_Update → cuentan `life` y se borran;  Sparks_Draw (POLY_GT3) / Burst_Draw (POLY_GT4)
ScreenFade_Update → espera `delay`, avanza el color `steps` pasos, lo mantiene `hold` y se borra
ScreenFlash_Update → lo mismo; ScreenFlash_Draw añade la primitiva y su DR_TPAGE (mezcla aditiva)
```

`Explosion_Draw`, `Debris_Draw`, `Sparks_Draw` y `Burst_Draw` toman sus primitivas de la reserva común del fotograma
(`Prim_Begin`/`Prim_End`, `g_PrimPool`, `SceneDef.primPoolSize` bytes por búfer) y dejan de dibujar en cuanto no cabe
otra. `SmokeObj_DrawPuffs`, `Flash_Draw` y los fundidos usan primitivas de su propio bloque.

**El fundido** (`ScreenFade_Create`) dibuja dos `POLY_FT4` semitransparentes con el modo 2, resta: el color oscurece la
imagen (blanco = negro). Por eso el fundido de entrada va de (0xFF, 0xFF, 0xFF) a 0. `ScreenFade_Find` busca uno vivo:
mientras haya uno, `Pause_Update` no deja entrar en pausa, y `Player_UpdateDead` espera a que acabe
(`Obj_FindByType(TYPE_FADE, …)`) para reaparecer.

**La explosión hace daño**: `Explosion_Create` le da una pieza de choque (`PART_HIT5`) de radio `spread · radiusMul` y
`collideMask` con jugador, enemigos, perros, objetos, escena, granadas y dianas. En LEVEL deja de chocar cuando no queda
fuego vivo (`SprGroup.live` a 0: `boundRadius` y `numParts` a 0).

## Datos del disco

Los efectos no leen archivos. Sus texturas son **coordenadas fijas de la VRAM** escritas en las creadoras: casi todas con
`texX` 0x3E0–0x3FF y paletas en x 0x3E0 o 0x3F0 e y 0xF9–0xFF (fuego `0x3E0,0x20`, humo `0x3E8,0`, fogonazo `0x3F0,0x80`,
estelas `0x3F0,0x20` y `0x3F0,0x40`, chispas `0x3FF,0`; los trozos, lo que pasa quien llama a `Debris_Create`:
`0x3FF,0x3F` o `0x3F4,0xE0`). El fundido usa un trozo de 4 × 4 en la página 0x3C0 con la paleta `0x3E0,0xFD`, y la fuente
de humo (`SmokeObj_Create`) `0x360,0x1C0` con la paleta `0x370,0x1FD`. Ninguno de estos archivos sube esas imágenes a la VRAM (`grep LoadImage` en los cuatro: nada): dan
por hecho que ya están ahí. El humo del cohete usa otra zona (`Smoke_SetTexture(…, 0x278, 0x1EC, …)` en `Rocket_Create`).

## Ganchos para modificar

- **Los efectos de los guiones**: el `switch` de `SpawnEffect` es la tabla. Cada caso es una llamada con números
  literales: cuántas imágenes de fuego y humo, dispersión, escala, daño y radio (`Explosion_Create(src, numFire, numSmoke,
  spread, scale, var0, damage, radiusMul, def)`), y trozos (`Debris_Create(at, spread, count, speed, speedRnd, col,
  colRnd, texX, texY, clutX, clutY, texSize, scale, smoke, numSmoke)`). Las de granadas y cohetes están en
  `projectile.c`.
- **Aspecto de la explosión**: en `Explosion_Create`, la textura del fuego y del humo (`grp->texX`…), el freno, la
  gravedad, el tamaño (`setWH`) y el ciclo de brillo (`growRate`, `maxBright`, `holdLeft`, `fadeRate`). La luz: color y
  radio iniciales al final de `Explosion_Create` (0x50, 0x28, 0xA, radio 0x96) y su curva en `Explosion_Update`.
- **Temblor**: `Explosion_Update` sacude cámara y mando si el jugador está a menos de 3000, con fuerza `(3000 − dist) >> 4`
  durante 10 fotogramas.
- **Fundidos**: `ScreenFade_Create(flags, delay, steps, hold, r0, g0, b0, r1, g1, b1, rect)`; `rect` NULL es la pantalla
  entera. El modo de mezcla sale de la variable `semi` (3).
- **El fogonazo**: la posición viene del arma (`WeaponDef.flashJoint`/`flashPos` en `Player_*`; en el enemigo,
  `EnemyWeapon.barrelTip`); la imagen y su tamaño (31 × 31), de `SpriteDesc_Init` en `Flash_Init`, con la escala fija
  0x800 de `Flash_Draw`.

Trampas:

- **Tamaños fijos**: `SparksCtl` tiene sitio para 8 chispas y `Sparks_Create` no comprueba `n` (todos los que llaman pasan
  8: `Sparks_Spawn`). `SmokeEmitter` tiene 20 bocanadas; si no hay hueco, la tanda se corta. El resto de bloques se
  reservan a medida (`count * sizeof(...)` detrás del bloque).
- **Memoria**: cada efecto es un `calloc` del heap, del tamaño de su bloque más las partículas (un `SmokeEmitter` son
  0xB64 bytes). El margen del heap en los niveles es de decenas de KB ([`memoria.md`](memoria.md)).
- **Puntero nulo**: `Obj_Create` con modelo -1 y sin `ObjDef` lee `def->type` con `def` NULL
  ([`objects.c`](../../src/level/objects.c)); en la PS1 lee la memoria baja, en un anfitrión moderno falla. Todos los
  efectos se crean así. Igual `Flash_Init`, que copia `*(SVECTOR *) offset` aunque enemigos y armas fijas pasen NULL (lo
  dice su comentario). Ver [`plataforma.md`](plataforma.md).
- **GTE y scratchpad**: `Sprite_Draw`, `Debris_Draw`, `Sparks_Draw` y `Burst_Draw` usan el scratchpad (`Scratch190` en
  `0x1F800190`) y el GTE; son de clase `hw`/`gte` en [`plataforma.md`](plataforma.md).
- **Comportamientos del original que parecen fallos** (research BY4): en LEVEL el fundido no se ve pasar de color (las
  primitivas solo reciben el color al acabar los pasos y, con `hold` 0, el objeto se borra en esa misma pasada); el
  retardo del fuego (`rand() >> 15`) es siempre 0; `Sparks_Create` no usa el segundo color; las estelas de `Burst_*` salen
  en cualquier dirección (la normal solo da el largo); la cuenta de 0xB4 fotogramas fuera de pantalla de la explosión no
  corre. `Explosion_Create` borra `parts[i].ownRender` en vez de `parts[0]` (comentario en el código).

## LEVEL y LEVEL2P

Los cuatro módulos de LEVEL2P son `#include "../level/x.c"`. Cambia esto (`#ifdef LEVEL2P`):

- **Fundido por jugador**: `FADE_PLAYER(pad)` elige la pantalla; sin jugador dado, es de las dos. `ScreenFade_Draw` solo
  dibuja si coincide con el jugador de la vista que se dibuja (`g_pViewPlayer`) y copia el color en cada dibujo: en
  LEVEL2P el fundido sí se ve avanzar.
- **Trozos**: como mucho 5 efectos a la vez (`g_NumDebris`; `Debris_OnDelete` lo descuenta).
- **Explosión**: sacude la cámara de cada jugador (por `PlayerCtl.hCamera`) y su mando; el daño es siempre 0x640000
  (100), baja 0x109555 por fotograma hasta 0x8000 y se apaga con el fuego; la explosión hereda `OBJ2_PLAYER1`/`2` de quien
  la causó y llama a `Obj_UpdateMatrix` y `Obj_UpdateBounds`.
- **Fogonazo del jugador**: con la cámara del dueño, no con `g_pCameraObj`.
- No hay V2 (nota de `g_DynLight` en `config/symbols.level2p.txt`) ni indicadores de impacto (research BO7).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Sprite_Draw` | [`particles.c`](../../src/level/particles.c) | una imagen de cara a la cámara en un punto: `POLY_FT4` con tamaño por distancia, giro y animación |
| `SpriteDesc_Init` | [`particles.c`](../../src/level/particles.c) | rellena un `SpriteDesc` |
| `Flash_Init` / `Flash_Trigger` / `Flash_Draw` | [`particles.c`](../../src/level/particles.c) | fogonazo: prepararlo, encenderlo un fotograma, dibujarlo |
| `Smoke_Init` | [`particles.c`](../../src/level/particles.c) | configura un emisor de humo (el emisor y 29 parámetros más) |
| `Smoke_SetTexture` | [`particles.c`](../../src/level/particles.c) | textura y tamaño de las 20 bocanadas |
| `Smoke_Update` | [`particles.c`](../../src/level/particles.c) | mueve las bocanadas y emite las nuevas; devuelve si queda alguna |
| `Smoke_SetPos` | [`particles.c`](../../src/level/particles.c) | posición del emisor |
| `Sparks_Spawn` / `Sparks_Create` | [`particles.c`](../../src/level/particles.c) | 8 chispas de 4 fotogramas hacia una normal |
| `Sparks_Update` / `Sparks_Draw` | [`particles.c`](../../src/level/particles.c) | vida (los 3 últimos fotogramas el color baja a la mitad) y dibujo con `POLY_GT3` |
| `Burst_Spawn` / `Burst_Create` | [`particles.c`](../../src/level/particles.c) | estallido de 2 · n estelas de dos texturas |
| `Burst_Update` / `Burst_Draw` | [`particles.c`](../../src/level/particles.c) | vida y dibujo con `POLY_GT4` |
| `Explosion_Create` | [`explosion.c`](../../src/level/explosion.c) | explosión: fuego, humo, pieza de daño, luz dinámica |
| `Explosion_Update` | [`explosion.c`](../../src/level/explosion.c) | chispas y temblor al empezar, partículas, luz, borrado |
| `Explosion_UpdateParts` | [`explosion.c`](../../src/level/explosion.c) | movimiento y ciclo de brillo de un grupo |
| `Explosion_Draw` | [`explosion.c`](../../src/level/explosion.c) | los sprites del fuego y del humo |
| `Explosion_OnDelete` | [`explosion.c`](../../src/level/explosion.c) | suelta el `RenderObj` propio de la pieza |
| `Debris_Create` | [`debris.c`](../../src/level/debris.c) | trozos grises de un impacto y, si se pide, humo |
| `Debris_Update` / `Debris_UpdateParts` | [`debris.c`](../../src/level/debris.c) | caen, frenan y giran; borrado al acabar |
| `Debris_Draw` | [`debris.c`](../../src/level/debris.c) | cuadrados y triángulos girados con el GTE, y el humo |
| `SmokeObj_Create` / `SmokeSource_Create` | [`debris.c`](../../src/level/debris.c) | objeto emisor de humo (`TYPE_SMOKE`); la fuente no se acaba |
| `SmokeObj_DrawPuffs` | [`debris.c`](../../src/level/debris.c) | dibuja las bocanadas de un `SmokeEmitter` |
| `ScreenFade_Create` / `ScreenFade_Update` / `ScreenFade_Draw` | [`fade.c`](../../src/level/fade.c) | fundido de pantalla |
| `ScreenFade_Find` | [`fade.c`](../../src/level/fade.c) | el fundido vivo, si hay |
| `ScreenFlash_Create` / `ScreenFlash_Update` / `ScreenFlash_Draw` | [`fade.c`](../../src/level/fade.c) | destello aditivo |
| `SpawnEffect` | [`event.c`](../../src/level/event.c) | el efecto de un guion, por clase |
| `Explosion_PlaySound` | [`projectile.c`](../../src/level/projectile.c) | el sonido de la explosión (ver [`sonido.md`](sonido.md)) |

## Para saber más

- Research: Z16 (nombres), Z18 (`SmokeEmitter`), AD2 (grupos, partículas, `SpriteDesc`), AJ1 y AJ2 (bloques de clase,
  `SmokePuff`, primitivas de fundido y destello), AN3 (campos de `SmokeEmitter`, `hold`/`ramp`), AR2 (`Debris_*`, antes
  `Impact_*`), BO7, BY4 (lectura completa y comportamientos del original).
- [`objetos.md`](objetos.md) (`Obj`, `Obj_Create`, la lista), [`dibujo.md`](dibujo.md) (tabla de ordenación, reserva de
  primitivas, luz dinámica), [`proyectiles.md`](proyectiles.md) (balas, granadas y cohetes que crean los efectos),
  [`guiones.md`](guiones.md) (`SpawnEffect`), [`dos_jugadores.md`](dos_jugadores.md), [`hud.md`](hud.md),
  [`memoria.md`](memoria.md) (heap), [`plataforma.md`](plataforma.md) (GTE, scratchpad, primitivas),
  [`sonido.md`](sonido.md) (los sonidos de explosiones e impactos).
