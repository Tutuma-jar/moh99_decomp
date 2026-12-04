# El modo de dos jugadores (LEVEL2P)

## Qué hace

`LEVEL2P.BIN` es el overlay de la pantalla partida: dos jugadores, cada uno con su mando, su cámara y su mitad de
pantalla (arriba el 1, abajo el 2), en un mapa de la campaña sin enemigos. Gana quien llega antes al límite de bajas o
quien más tiene al acabarse el tiempo. Cada jugador ve al otro como un cuerpo entero animado (el «cuerpo visible»), lleva
un radar con el punto del rival y un anillo de salud, y al morir reaparece en un punto de salida lejos de los dos.
Los recogibles del mapa son munición, salud y **potenciadores** (cadencia, daño, caída lenta, controles al revés del
rival…), que duran un tiempo y se apuntan en cuatro ranuras por jugador. El código es en su mayor parte el de LEVEL,
compilado otra vez con `LEVEL2P` definido; lo propio está en ocho módulos de `src/level2p/`.

## Cómo está construido el overlay

`src/level2p/` tiene 48 módulos. **40** son de una línea útil: `#include "../level/x.c"` tras su `game.h`, que define
`LEVEL2P` antes de incluir el `game.h` de LEVEL ([`game.h`](../../src/level2p/game.h)). Las diferencias van dentro del
fuente de LEVEL en `#ifdef LEVEL2P` / `#ifndef LEVEL2P` (research BE22). Algunos de esos 40 llevan además un `#if 0` con
el `INCLUDE_ASM`/`INCLUDE_RODATA` del asm propio de LEVEL2P que usa el compartido, para que splat lo extraiga
(`ai_sight.c`, `collide.c`, `load_scene.c`, `obj_collide.c`, `projectile.c`, `render.c`, `script.c`).

Los otros **8** son propios (no incluyen nada de `src/level/`; comprobado con `grep -L '#include "../level/'`):

| archivo | qué hay |
|---|---|
| [`powerup.c`](../../src/level2p/powerup.c) | potenciadores: recoger, conceder, expirar, pausar, la lista en pantalla y lo que suelta un jugador al morir (`Player_DropPowerup`) |
| [`radar.c`](../../src/level2p/radar.c) | radar (punto del rival) y anillo de salud de cada jugador |
| [`player.c`](../../src/level2p/player.c) | el jugador entero (3 546 líneas): mando, disparo, cuerpo visible `PlayerBody_*`, muerte, marcador, bajas, burlas |
| [`main_loop.c`](../../src/level2p/main_loop.c) | entrada `level2p_entry`, bucles del nivel, vida nueva, pausa de dos mandos, límites y fin de partida `Match_*` |
| [`display.c`](../../src/level2p/display.c) | pantalla partida: dos vistas por fotograma, línea de separación, envío de la vista 2 desde el callback de `DrawSync` |
| [`tsp.c`](../../src/level2p/tsp.c) | compartimentos (`tsp2p.cpp` en el original, BE20): recorte, dibujo con `Compartment_DrawPolys2P`, marcas, carga |
| [`pickup.c`](../../src/level2p/pickup.c) | `Pickup_FindKind`, `Pickup_Create` (con los campos de `PickupCtl` de LEVEL2P) y `Pickup_CreateForEntity` por juego de armas |
| [`prop.c`](../../src/level2p/prop.c) | solo `SolidProp_Create`/`SolidProp_Update` (el único objeto de escenario que crea LEVEL2P) |

Los seis últimos sustituyen a su homónimo de `src/level/`, que LEVEL2P no compila. Los de LEVEL que LEVEL2P no tiene
(`comm -3` de `ls src/level` y `ls src/level2p`): `blood.c`, `dog.c`, `enemy.c`, `enemy_pool.c`, `hit_indicator.c`,
`spin_prop.c` y `v2.c`.

### Lo que no tiene LEVEL2P

Comprobado en los `#ifndef LEVEL2P` de los compartidos y en `config/symbols.level2p.txt`:

- **Enemigos y perros**: no hay `Enemy_Create` ni `Dog_Create` (ni sus módulos). `SpawnByType` de LEVEL2P
  ([`builtin.c`](../../src/level/builtin.c)) solo crea `TYPE_SOLID_PROP`; el de LEVEL crea soldados, perros, decorados,
  armas fijas, V2, cajas… `Obj_Create` no usa el montón de enemigos (`EnemyObjPool_Alloc` se cambia por `NULL`) y
  ni `FreeLevelData` ni `Level_InitSystems` ni `InitNewLife` llaman a `EnemyPools_Reset` (ni `MainLoop` a
  `EnemyPools_Update`). La IA (`ai_sight.c`, `anim_cmd.c`) se compila, pero research E14 no vio
  ejecutarse sus manejadores en pantalla partida.
- **Escenario**: de `prop.c` solo `SolidProp_*`; no hay `Prop_Create`, `FixedGun_Create`, `AnimProp_Create`,
  `BoxProp_Create` ni la alarma (`AnimCmd_Alarm` es `AnimCmd_Nop73`; `Alarm_Create` no está en los símbolos).
- **Cielo**: sin luna (`Moon_Draw`), estrellas (`Sky_DrawStars`), relámpagos ni `Sky_DrawGradient` (están en `#ifndef LEVEL2P` de
  [`sky.c`](../../src/level/sky.c)); `DrawFrame` no dibuja cielo.
- **Resultado para la shell**: `UpdateLevelStats` está vacía y `Level_ReadOptions` no lee munición ni toca
  `g_LevelResult` ([`cd.c`](../../src/level/cd.c)). La partida a dos no deja progreso.
- **Guion**: la instrucción 11 (`Func_SetGoal`) es solo de LEVEL ([`script.c`](../../src/level/script.c)).

## Estructuras principales

| estructura | `.h` | para qué | campos clave |
|---|---|---|---|
| `PlayerCtl` (rama `#else`) | [`level.h`](../../src/level/level.h) | bloque `ctl` del jugador, 0x994 bytes | `body` (+0xA4, `RenderObj` del cuerpo visible), `bodyAnim`, `bodyFrame`, `bodyWeapon`/`bodyHead` (`Attachment`), `cam` (`CamMount`), `powerFlags`, `powerups[4]`, `numPowerups`, `kills`, `pad`, `zoom`, `respawnTime`, `killsBlockUntil`, `scoreText`, `ctlScheme`/`ctlInvert` |
| `PickupCtl` (rama `#else`) | `level.h` | bloque del recogible | `kind`, `index` (en `g_PickupKinds`), `timer`, `life` (900; -1 sin fin; 0, no se crea), `respawn`, `name`, `announceSnd`, `hPlayer` (dueño), `u.fx.time`/`u.fx.param`, `u.health`, `u.ammo` |
| `PickupKind` (rama `#else`) | `level.h` | una clase de `g_PickupKinds` (0x34 bytes) | `type` (hash que la pide la entidad), `model`, `ctlSize`, `kind` (`POWER_*` o 0–2), `param`, `ammo`, `init`, `onTouch`, `name[0x14]`, `announceSnd` |
| `PowerupSlot` | `level.h` | una de las 4 ranuras de `PlayerCtl.powerups` (12 bytes) | `kind`, `time` (negativa mientras está pausado: `Powerups_Pause`), `name[4]` |
| `DropCtl` | `level.h` | `PickupCtl` de lo que suelta un jugador (`PICKUP_DROP`) | `hPlayer`, `ammo[4]`, `slots[4]` |
| `CamMount` | `level.h` | de dónde sale la cámara que sigue al cuerpo visible | `joint` (0xD, la cabeza), `look`, `side` |
| `BodyAnimDef` | `level.h` | una animación del cuerpo visible (`g_BodyAnims`, índices `BANIM_*`) | `flags` (`BODY_*`), `anim`, `speedKind`, `factorIdx`, `speedScale`, `fixedSpeed` |
| `GameOpts` | `level.h` (copia de `shell.h`) | las opciones del SLUS (`g_GameOpts`) | ver «Opciones que llegan de la shell» |

**`PlayerCtl` cambia de forma desde +0xA4.** En LEVEL2P lleva dentro el cuerpo visible (`RenderObj body` y lo que
cuelga), así que lo que en LEVEL está desde +0xA4 va 0x5D4 más arriba, y desde `pitch` 0x67C (nota de `body` en
`level.h`; research AE3). Un nombre de campo de LEVEL no se copia por offset a LEVEL2P: los dos `PlayerCtl` son
`struct` distintos con los mismos nombres donde significan lo mismo.

Constantes: `POWER_FIRE_RATE` (3) a `POWER_BLINK` (15) y `POWER_BIT(kind)` (el bit de `powerFlags`); los hashes
`PICKUP_FIRE_RATE`…`PICKUP_DROP` (lo que suelta un jugador); `TEXT_ID_SCORE`, `TEXT_ID_POWERUP`, `TEXT_ID_POWERUPS`
(grupos de texto; `SCORE` y `POWERUPS` llevan sumado el mando); `CAM_TWO_PLAYER` (primera persona) y `CAM_BODY` (cámara del muerto); `BANIM_*`.
Todo en `level.h`.

## Flujo

**Arranque y carga** (`main` del SLUS carga LEVEL2P cuando `GameOpts.mission >= 11` y traduce `g_MultStage` a nivel:
[`main_text2.c`](../../src/main/main_text2.c)):

1. `level2p_entry` → `Level_ReadOptions` (solo `g_LevelParams`) → `Level_InitSystems` (mando, alto de pantalla 0x78,
   CD, sonido, textos, `Radar_InitRing(0)` y `(1)`, `PrintControlConfig`).
2. Bucle hasta `LVL_QUIT`: `InitDisplay` (en LEVEL2P, `DrawCtx_SetViewSize` deja `viewH` a 0x78 y `DrawCtx_SetEnvs`
   prepara dos `DRAWENV` por fotograma, `drawEnv[frame][vista]`, la 2 en y + 0x78) → `Level_Run`.
3. `Level_Run` → `InitLevel` → `LoadScene` (texturas y `.bsd` del mapa y, solo aquí, `LoadExtraObjDefs` con los de los
   dos personajes y del juego de armas; luego `CreateCamerasAndPlayers`) → `Match_ReadLimits` → `AnnounceMatchStart`.
4. `InitNewLife` borra objetos, reinicia guiones y efectos, `Player_NewLife(g_pPlayerObj, 0)` y
   `Player_NewLife(g_pPlayerObj2, 0)` con sus cámaras, y arranca la música del mapa (`g_MapMission`/`g_MapLevel`).

**Por fotograma** (`Level_Run` llama a `Pause_Update`; si no está en pausa, `MainLoop`):

- `MainLoop`: flujos de CD y música, `Obj_UpdateAll` (cada jugador corre `Player_Update`), `Obj_CollideAll`,
  `Text_Update` y, cada 20 VSync (`g_VSyncTicks`), `MSG_TICK` a los guiones; con la partida acabada, SELECT en un mando
  → `Match_End`; con tiempo y `g_TickCount >= g_MatchTimeLimit` → `Match_ShowResults`. Luego `DrawFrame` y
  `Sound_Update`.
- `Player_Update`: reaplica opciones si cambia el tipo de mando (`PlayerApplyOptions`), apuntar, marcador (botón 0x100),
  cambio de arma, acción (burla con `PL_CAN_TAUNT`; con `POWER_BLINK`, `Player_PickSpawnPoint`), `Player_Control`,
  `PlayerBody_Update` y, al final, `Powerups_Update(obj, 0)`.
- `DrawFrame` ([`display.c`](../../src/level2p/display.c)): por cada jugador `Frame_Begin(cámara, vista)` (proyección
  con `PlayerCtl.zoom` del jugador que sigue, su mitad de la tabla de ordenación y su mitad de `g_PrimPool` con
  `Prim_SelectBuffer`) → `DrawSplitLine` → `Radar_Draw` → `PauseSprites_Link` → `Text_Draw` → `Obj_DrawAll` →
  `Player_DrawHud` (paneles de la pausa e icono del arma). La vista 1 sale con `Frame_Flush`; la 2 la manda
  `Frame_DrawView2`, el callback de `DrawSync`, cuando la GPU acaba la 1. La cámara 2 copia `viewDist` de la 1.
- `Obj_DefaultDraw` de LEVEL2P ([`objects.c`](../../src/level/objects.c)): el jugador que mira (`g_pViewPlayer`) se
  dibuja como manos y arma con su proyección; el otro, con su cuerpo entero (`Obj_PoseSkeletonThunk` +
  `Player_PoseBody` sobre `PlayerCtl.body`). `Obj_TickOffscreen` solo descuenta si el objeto no está a la vista de
  ninguna de las dos cámaras.

**Muerte y reaparición**:

1. `Obj_Hurt` de LEVEL2P ([`obj_collide.c`](../../src/level/obj_collide.c)) escala el daño con los potenciadores del
   causante (`damageUpShift`, `damageDownShift`) y, a 0 de salud, `Player_AddKills`: +1 al otro jugador, −1 al que se
   mata a sí mismo; marca `ST_DIED`.
2. `Player_Update` ve `ST_DIED` → `Player_StartDeath`: cámara en `CAM_BODY`, manejador `Player_UpdateDead`,
   `PlayerBody_StartDeath`, `Player_DropPowerup`, marcador, `Powerups_Pause` del rival y grito. `respawnTime` =
   `g_TickCount + 300`.
3. `Player_UpdateDead`: a los 300 tics, o antes con un botón si la animación del cuerpo acabó, pone `LVL_RESPAWN` y
   `LVL_RESPAWN_P1`/`P2` y dos fundidos en su mitad.
4. `Level_Run` ve `LVL_RESPAWN` → `Level_Respawn` → `Player_Respawn` → `Player_NewLife(obj, 1)` (`Player_Restart` y
   `Player_PickSpawnPoint`) y `Camera_Init` de su cámara.

`Player_PickSpawnPoint` ([`spawn.c`](../../src/level/spawn.c), `#ifdef LEVEL2P`) cuenta las entidades `ETYPE_SPAWN` libres
y elige una al azar entre las que quedan a 2000 o más (en planta) de los dos jugadores; si no hay ninguna lejos, la
primera libre; sin ninguna, `Player_PlaceAtStart`.

**Fin de partida**: `Player_AddKills` llama a `Match_ShowResults` al llegar a `g_MatchKillLimit`; `MainLoop`, al
agotarse `g_MatchTimeLimit`. `Match_ShowResults` (una sola vez) pone los dos marcadores y «pulsa SELECT», llama a
`AnnounceLeader` y pone `g_MatchOver`. Con `g_MatchOver` no se suman bajas y SELECT → `Match_End` (`LVL_EXIT_MENU`) →
`Level_Exit(EXIT_MENU)` → vuelta a la shell.

## Potenciadores

- **Crear**: una entidad de recogible → `SpawnEntityPickup` → `Pickup_CreateForEntity`, que solo crea el objeto si la
  entidad es del juego de armas elegido (`EntityDef.var5` = `Match_WeaponSet() + 1`) o de todos (100). `Pickup_Create`
  busca la clase por hash (`Pickup_FindKind`, recorre 0x2B entradas), reserva `PickupKind.ctlSize`, pone `onTouch` de la
  clase, vida 900 y `respawn` de la entidad, y llama a `PickupKind.init` (`Powerup_Init*`). Con `life` 0 se borra:
  `Powerup_InitAmmo` lo hace si el arma no está en las ranuras (`g_SlotWeapons`) y `Powerup_InitWeaponAmmo` siempre
  (solo cambia `g_Weapons[].ammo`). Sin suelo debajo se queda en el aire (`OBJ_FROZEN`) y `Powerup_UpdateFalling` lo posa cuando lo encuentra.
- **Recoger**: el `onTouch` de la clase (`Powerup_OnTouchHealth`, `…Ammo`, `…Drop`, `…FireRate`…). Los de efecto llaman
  a `Powerup_Grant`, que elige a quién afecta: los buenos (`POWER_FIRE_RATE`, `POWER_ACHILLES`, `POWER_RICOCHET`,
  `POWER_DAMAGE_UP`, `POWER_AIR`, `POWER_BLINK`) al dueño (`PickupCtl.hPlayer`), los malos (`POWER_DAMAGE_DOWN`,
  `POWER_FREEZE`, `POWER_SLOW`, `POWER_REVERSE`, `POWER_RANDOM`, `POWER_FORCE`) a su rival. Lo apunta en una ranura (si
  ya tiene esa clase, la refresca; con las 4 llenas, `NULL` y `Powerup_ShowRefused`). `Powerup_Taken` borra el recogible
  o lo esconde hasta reaparecer (`Powerup_UpdateHidden`).
- **Durar**: `Powerups_Update` descuenta `time` cada fotograma; a 0 → `Powerup_Expire` deshace el efecto. A 200 del
  final la lista (`Powerups_ShowList`) empieza a apagar su nombre. Cuando un jugador muere, `Player_StartDeath` pausa
  los del rival (`Powerups_Pause`: tiempos negativos que no cuentan). Al reaparecer, `Player_Reset` (desde
  `Player_Restart`) acaba los suyos activos (`Powerup_Expire`) y reanuda los pausados de los dos (`Powerups_Resume`).
- **Efecto**: cada bit de `powerFlags` lo mira otro módulo: `Player_Fire` (`POWER_FIRE_RATE`, `fireShift`), `Obj_Hurt`
  (`POWER_DAMAGE_UP`/`POWER_DAMAGE_DOWN`), `Obj_DefaultOnDamage` (`POWER_ACHILLES`), `projectile.c` (`POWER_RICOCHET`),
  `Obj_Move` (`POWER_AIR`; `POWER_FORCE` con `g_PushDir`, que pone `SetPushDir`), `Player_Control`
  (`POWER_SLOW`, `POWER_FREEZE`) y `Player_ClimbLadder` (`POWER_SLOW`). `REVERSE` y `RANDOM` recargan el esquema de mando con
  `CtlLoadSchemeAltered` ([`control.c`](../../src/level/control.c)).
- **Lo que suelta un jugador**: `Player_DropPowerup` (desde `Player_StartDeath`, o con la combinación `DROP_COMBO` en
  `PlayerApplyOptions`) crea un `PICKUP_DROP` con la munición que llevaba; con el truco `CHEAT_DROPS`, un potenciador al
  azar (tabla del `switch` de `rand() & 0x1F`). El dueño, `g_pDropOwner`, alterna entre los dos jugadores.

## Opciones que llegan de la shell

La shell escribe en la memoria del SLUS, que sobrevive al cambio de overlay (ver [`shell.md`](shell.md)):

| dato | quién lo lee en LEVEL2P | para qué |
|---|---|---|
| `g_GameOpts.p1Config`/`p2Config`, `p1InvertY`/`p2InvertY`, `p1FastAim`/`p2FastAim`, `p1ZoomAim`/`p2ZoomAim` | `PlayerApplyOptions`, `PrintControlConfig` | esquema de mando (0–4; 5 con mando digital), eje invertido, `PL_SLOW_AIM`, `PL_ZOOM_AIM` y recorrido de la mira |
| `g_GameOpts.cheatsOn` | `level2p_entry`, `Player_Restart`, `Player_ThrowGrenade`, `powerup.c`, `projectile.c` | `CHEAT_WIREFRAME`, `CHEAT_TAF`, `CHEAT_AMMO`, `CHEAT_DROPS`… |
| `g_GameOpts.mission`, `level`, `musicVolume`, `sfxVolume`, `lives`, `p1AutoAim`… | `Level_ReadOptions` | `g_LevelParams` |
| `g_GameOpts.ambienceOnly` | `InitNewLife` | música o solo ambiente |
| `g_MultLimit` | `Match_ReadLimits` | índice de `g_KillLimits` y `g_TimeLimits` |
| `g_MultWeapons`, `g_MultChar1`, `g_MultChar2` | `LoadScene` (los copia a `g_MatchWeaponSet`, `g_MatchChar1`/`2`) | juego de armas y personajes: archivos que se cargan y nombres del marcador (`Match_CharacterName`) |
| `g_MultStage` | `main` del SLUS | el nivel de LEVEL2P |

`p1AutoAim` solo llega a `g_LevelParams.autoAim`; `p2AutoAim`, `p1Vibration`/`p2Vibration` no los lee LEVEL2P fuera
de los módulos compartidos (`grep -rno 'g_GameOpts\.[a-zA-Z0-9]*' src/level2p src/level`; la vibración la lee
[`pad.c`](../../src/level/pad.c), común a los dos).

## Datos del disco

- El mapa: el `.TAF` y el `.BSD` del nivel, como en LEVEL (`LoadScene`).
- Además, por partida: los `.TAF` y `.BSD` de los dos personajes (`g_CharFiles[g_MatchChar1/2]`, carpeta
  `s_PlayersDir`) y del juego de armas (`g_WeaponSetFiles[g_MatchWeaponSet]`, carpeta `s_WeaponsDir`). Los `.TAF` van a
  los bancos de sonido 4, 5 y 1 (`SceneDef_LoadSoundBanks`). Cada `.BSD` extra lo lee `LoadExtraObjDefs`: un
  `ExtraDefsFile` (un `SceneDef` y sus `ObjDef`) que se reubica como el del nivel y cuyas `ObjDef` se copian a
  `g_ExtraObjDefs`; `ObjDef_Get` y `ObjDef_Find` miran ahí pasado `g_ObjDefCount`. La reubicación en el sitio está en
  [`plataforma.md`](plataforma.md#suposiciones-de-formato).
- Los modelos del cuerpo visible son las `ObjDef` de id `0xB94537A4` y `0x96FE167F` (`Player_InitBody` alterna entre
  las dos con `g_BodyInitCount`; `InitRenderObject` las trata aparte).

## Ganchos para modificar

- **Límites de la partida**: `g_KillLimits[]` y `g_TimeLimits[]` (en tics de `g_TickCount`, -1 sin límite), indexadas
  por `g_MultLimit` en `Match_ReadLimits`.
- **Potenciadores**: la tabla `g_PickupKinds` (clase, tamaño del bloque, parámetro, munición, `init`, `onTouch`, nombre,
  sonido). Las duraciones no están en la tabla: son constantes de cada `Powerup_Init*` (0x4B0, 0x708 o 0x258
  fotogramas). La vida en el suelo (900) está en `Pickup_Create`. Trampa: `g_PickupKinds` lleva punteros a función;
  su símbolo necesita `type:s32` para que splat no parta los punteros en `.short` (research BX2; ver «Trampas
  conocidas» de `CONTRIBUTING.md`).
- **Cuántos potenciadores a la vez**: 4, fijo (`PowerupSlot powerups[4]` en `PlayerCtl` y el `if (i >= 4)` de
  `Powerup_Grant`); cambiarlo mueve todo `PlayerCtl` desde +0x760.
- **Lo que suelta un jugador**: el `switch` de `Player_DropPowerup` (probabilidad de cada clase con `CHEAT_DROPS`).
- **Reaparición**: 300 tics en `Player_StartDeath`; la distancia mínima (0x07D00000, 2000 en planta) en
  `Player_PickSpawnPoint`.
- **Salud**: el máximo (0x200000, 32) está en `Player_Init` y, aparte, como tope fijo en `Powerup_OnTouchHealth`.
- **Animaciones del cuerpo**: `g_BodyAnims` (`BodyAnimDef`) y `g_BodyWeapons` (modelo, articulación y posición del
  arma en el cuerpo, 16 bytes por arma).
- **Radar**: posición fija (0x3C, 0x2C) en `Radar_InitFrame`, `Radar_InitRing` y `Radar_DrawBlip`; escala (5120 de
  alcance) en `Radar_DrawBlip`; colores del anillo en `Radar_Draw` y de las cruces en `Radar_InitFrame` y `Radar_DrawBlip`.
- **Memoria**: en pantalla partida quedan ~198 KB de heap (research BX5; [`memoria.md`](memoria.md)); los `.BSD` y
  `.TAF` extra salen de ahí. LEVEL2P acaba en `0x800B63B0`, con 81 648 bytes hasta el `.bss` del SLUS.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `level2p_entry` | [`main_loop.c`](../../src/level2p/main_loop.c) | entrada del overlay: opciones, sistemas, `InitDisplay` y `Level_Run` hasta `LVL_QUIT` |
| `Level_Run` | [`main_loop.c`](../../src/level2p/main_loop.c) | los bucles de nivel, vida y fotograma |
| `MainLoop` | [`main_loop.c`](../../src/level2p/main_loop.c) | un fotograma: objetos, choques, textos, fin de partida, dibujo |
| `InitNewLife` | [`main_loop.c`](../../src/level2p/main_loop.c) | vida nueva de los dos jugadores y música |
| `Player_NewLife` | [`main_loop.c`](../../src/level2p/main_loop.c) | `Player_Restart` y punto de inicio o de salida |
| `Match_ReadLimits` | [`main_loop.c`](../../src/level2p/main_loop.c) | límites de bajas y tiempo según `g_MultLimit` |
| `Match_ShowResults` | [`main_loop.c`](../../src/level2p/main_loop.c) | marcador final y `g_MatchOver` |
| `Match_End` | [`main_loop.c`](../../src/level2p/main_loop.c) | pide volver a los menús |
| `Pause_Update` | [`main_loop.c`](../../src/level2p/main_loop.c) | pausa con START o al desconectarse un mando |
| `DrawFrame` | [`display.c`](../../src/level2p/display.c) | monta las dos vistas |
| `Frame_Begin` | [`display.c`](../../src/level2p/display.c) | prepara una vista con la cámara y el zoom de su jugador |
| `Frame_DrawView2` | [`display.c`](../../src/level2p/display.c) | callback de `DrawSync`: manda la vista 2 |
| `Radar_Draw` | [`radar.c`](../../src/level2p/radar.c) | radar y anillo de salud |
| `Player_Init` | [`player.c`](../../src/level2p/player.c) | salud 32, mira, opciones y punto de inicio |
| `Player_Update` | [`player.c`](../../src/level2p/player.c) | `onUpdate` del jugador vivo |
| `PlayerApplyOptions` | [`player.c`](../../src/level2p/player.c) | opciones del mando de cada jugador |
| `Player_StartDeath` | [`player.c`](../../src/level2p/player.c) | pasa al jugador a muerto |
| `Player_UpdateDead` | [`player.c`](../../src/level2p/player.c) | `onUpdate` del muerto y petición de reaparecer |
| `PlayerBody_Update` | [`player.c`](../../src/level2p/player.c) | elige y avanza la animación del cuerpo visible |
| `Player_InitBody` | [`player.c`](../../src/level2p/player.c) | crea el cuerpo visible, su arma y su cámara |
| `Player_AddKills` | [`player.c`](../../src/level2p/player.c) | suma o resta bajas y mira el límite |
| `Player_ShowScore` | [`player.c`](../../src/level2p/player.c) | marcador de bajas y tiempo |
| `Player_PickSpawnPoint` | [`spawn.c`](../../src/level/spawn.c) | punto de salida lejos de los dos jugadores |
| `CreateCamerasAndPlayers` | [`load_scene.c`](../../src/level/load_scene.c) | dos cámaras y dos jugadores |
| `LoadExtraObjDefs` | [`load_scene.c`](../../src/level/load_scene.c) | añade las `ObjDef` de personajes y armas |
| `Pickup_Create` | [`pickup.c`](../../src/level2p/pickup.c) | crea un recogible de `g_PickupKinds` |
| `Powerup_Grant` | [`powerup.c`](../../src/level2p/powerup.c) | apunta un potenciador en una ranura |
| `Powerup_Expire` | [`powerup.c`](../../src/level2p/powerup.c) | deshace el efecto de uno |
| `Powerups_Update` | [`powerup.c`](../../src/level2p/powerup.c) | descuenta duraciones |
| `Player_DropPowerup` | [`powerup.c`](../../src/level2p/powerup.c) | lo que suelta el jugador al morir |
| `Obj_Hurt` | [`obj_collide.c`](../../src/level/obj_collide.c) | daño con potenciadores y bajas |
| `CtlLoadSchemeAltered` | [`control.c`](../../src/level/control.c) | mandos al revés o al azar |
| `Camera_FromTargetAnim` | [`camera.c`](../../src/level/camera.c) | cámara desde el `CamMount` del cuerpo visible |

## Para saber más

- research BE20 (módulos y `tsp2p.cpp`), BE22 (un solo fuente para los dos overlays), Z17 (dos jugadores), AE3
  (`PlayerCtl` de LEVEL2P), BF8 y BF9 (`BANIM_*`, `g_pDropOwner`), E13 y E14 (pantalla partida en el emulador, lo que no
  se alcanza), BX2 (`g_PickupKinds` con `type:s32`), BX5 (heap).
- [`arranque.md`](arranque.md) (`main`, `Level_Run` y `g_LevelFlags`), [`jugador.md`](jugador.md),
  [`camara.md`](camara.md), [`dibujo.md`](dibujo.md), [`escena.md`](escena.md), [`objetos.md`](objetos.md),
  [`colision.md`](colision.md), [`proyectiles.md`](proyectiles.md), [`hud.md`](hud.md) y el índice
  [`README.md`](README.md) para los subsistemas de LEVEL que LEVEL2P comparte; [`memoria.md`](memoria.md),
  [`plataforma.md`](plataforma.md) y [`shell.md`](shell.md) (de dónde salen las opciones).
