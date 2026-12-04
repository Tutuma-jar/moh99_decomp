# Jugador, mando y armas

## Qué hace

El jugador es un objeto (`Obj` de tipo `TYPE_PLAYER`) cuyo bloque `ctl` es un `PlayerCtl`. Cada fotograma lee el
mando, anda, salta, se agacha, sube escaleras, apunta con una mira que se mueve por la pantalla y dispara el arma que
lleva en la mano (modelo en primera persona). Recibe daño, se sube a ametralladoras fijas y muere con una cámara
animada. El mando pasa por tres capas: `pad.c` lee el hardware (libpad) y guarda los botones, `control.c` traduce
botones y sticks a **acciones** (`CTL_*`) y **ejes** (`AXIS_*`) según el esquema de control elegido en las opciones, y
`player.c` usa esas acciones y ejes. Las armas son una tabla de datos (`g_Weapons`, 13 `WeaponDef`). Los
proyectiles que crea el disparo se cuentan en [`proyectiles.md`](proyectiles.md); el HUD (icono, munición, paneles),
en [`hud.md`](hud.md).

## Archivos

| archivo | qué hay |
|---|---|
| [`player.c`](../../src/level/player.c) | el objeto jugador: creación, `onUpdate` (`Player_Update`, `Player_UpdateMounted`, `Player_UpdateDead`), control y apuntado (`Player_Control`, `Player_UpdateAim`), disparo (`Player_Fire`, `Player_ThrowGrenade`), cambio de arma, daño, muerte, mira y máscara del visor |
| [`control.c`](../../src/level/control.c) | acciones, controles digitales con aceleración, ejes analógicos con calibración y los seis esquemas de botones (`CtlLoadScheme`) |
| [`pad.c`](../../src/level/pad.c) | lectura de los dos mandos (`PadRead`), historial de 10 lecturas, vibración |
| [`projectile.c`](../../src/level/projectile.c) | (parte del jugador) recarga (`Player_Reload`), munición (`Player_AddAmmo`), texto de munición y textos por arma (`Weapons_SetAmmoText`) |
| [`builtin.c`](../../src/level/builtin.c) | `SpawnBuiltin` (tipo 1 → `Player_Create`), escaleras (`Ladder_Create`, `Ladder_Update`) |
| [`particles.c`](../../src/level/particles.c) | el fogonazo del arma (`Flash_Init`, `Flash_Trigger`, `Flash_Draw`) |
| [`main_loop.c`](../../src/level/main_loop.c) | vida nueva (`Player_NewLife`, `Player_Restart`), estadísticas (`ResetLevelStats`, `UpdateLevelStats`) |
| [`src/level2p/player.c`](../../src/level2p/player.c) | el jugador de LEVEL2P, un módulo propio (no incluye el de LEVEL): ver abajo |

## Estructuras principales

**`PlayerCtl`** ([`level.h`](../../src/level/level.h); 0x310 bytes en LEVEL, otra disposición en LEVEL2P). El `ctl` del
jugador. Campos que hay que conocer:

- `flags` (`PL_*`): `PL_CROUCHED`, `PL_AIMING` (apuntando, pies quietos en `aimAnchor`), `PL_SCOPE`/`PL_SCOPE_MASK`
  (visor), `PL_MOUNTED` (en un arma fija), `PL_ON_ENEMY` (enemigo bajo la mira), `PL_CHEAT_JUMP`/`PL_CHEAT_DAMAGE`
  (trucos). `flagsPrev` es la copia del fotograma anterior.
- `slot` (ranura actual) y `weapon` (índice en `g_Weapons`); por ranura, `ammo[4]` (reserva, -1 = ranura vacía),
  `ammoMax[4]` y `clip[5]` (cargador).
- `fireDelay`, `autoFire`, `fireWait`: cadencia del arma, la del último disparo (positiva: se dispara con el botón
  mantenido) y la espera hasta el siguiente. `recoil`/`recoilAdd`: retroceso que sube la mira.
- `throwCharge`, `throwDelay`, `throwTimer`, `fireHeld`: el lanzamiento de granada.
- `ctlMode` (`CMODE_*`, de `Player_GetCtlMode`): cómo mueve el stick la vista y la mira según el arma y si apunta.
- `pitch`/`yaw` (mirada), `aimPitch`/`aimYaw` (desvío de la mira), `crossX`/`crossY` (mira en pantalla, centro
  `0x100`, `0x83`), `crossRangeX`/`crossRangeY` (recorrido: `0xD0`/`0x56` con ZOOM AIM, `0x40`/`0x1E` sin ella).
- `aim` y `aimFrom`: punto del mundo al que apunta la mira y origen del disparo (`Player_UpdateAim`).
- `zoom`/`zoomGoal`/`zoomStep`: distancia de proyección (400 normal, `0x98F` visor, `0x1DB` zum suave).
- `ladderTop`: altura del tope de la escalera en la que está (la pone `Ladder_Update`).
- `hMount`, `mountSavedPos`, `dismountStamp`: arma fija. `knock`/`knockFrames`: empujón al recibir daño.
- `pad` (mando 0 o 1) y `padType` (tipo de mando con que se aplicaron las opciones).
- `flash`: el fogonazo (`Flash`). `hudIcon[2]`, `clipText`, `ammoText`: HUD ([`hud.md`](hud.md)).

**`WeaponDef`** ([`level.h`](../../src/level/level.h); `g_Weapons`, 13 de 0x44 bytes). Un arma del jugador, indexada por
las constantes `WPN_*` (`WPN_PISTOL` 0, `WPN_SMG` 1, `WPN_BAZOOKA` 2, `WPN_GRENADE` 3, `WPN_SHOTGUN` 4, `WPN_SNIPER` 5,
`WPN_THOMPSON` 6, `WPN_SALUTE` 7, `WPN_COLT45` 8, `WPN_SILENCER` 9, `WPN_GERMAN_GRENADE` 10, `WPN_BAR` 11,
`WPN_GARAND` 12). Campos:

| campo | uso |
|---|---|
| `defId` | id del `ObjDef` del modelo en primera persona; `LoadScene` lo busca en la escena |
| `fireDelay` | fotogramas entre disparos; positivo = automática |
| `ammo`, `ammoMax`, `clipSize` | munición inicial, máximo de reserva, cargador |
| `rearJoint`, `tipJoint` | articulaciones de atrás y de la boca del cañón (si el modelo no trae esqueleto) |
| `fireSnd`/`fireBank`, `drawSnd`/`drawBank`, `holsterSnd`/`holsterBank`, `reloadSnd`/`reloadBank` | sonidos (banco negativo: el del modelo) |
| `aimZoom` | distinto de 0: con ZOOM AIM, apuntar acerca la vista |
| `flags` | `WEAPON_NO_CLIP` (sin cargador), `WEAPON_PULL_BACK` (el proyectil nace más atrás), `WEAPON_LAST_RESORT`, `WEAPON_QUIET` |
| `damage` | daño por bala (16.16) |
| `kills` | bajas con el arma en el nivel |
| `flashJoint`, `flashPos` | de dónde sale el fogonazo |
| `ammoText`, `def` | texto al recogerla y su `ObjDef` (los rellena el código) |

**`Ctl`** y **`AxisCfg`** ([`level.h`](../../src/level/level.h)): un control digital (dos botones que mueven un valor
con aceleración hasta `max`) y un eje analógico (qué byte del stick lee, calibración `min`/`max`/`center`, `scale`,
`invert`). Cuatro de cada por mando (`g_CtlDigital`, `g_CtlAxes`), uno por `AXIS_WALK`, `AXIS_STRAFE`, `AXIS_PITCH`,
`AXIS_YAW`. **`Flash`** (0x88): el fogonazo, también usado por enemigos y armas fijas.

## Cómo llega un botón a una acción

1. `PadRead` ([`pad.c`](../../src/level/pad.c)), cada fotograma desde `PadUpdate`: copia los botones a
   `g_PadPrevButtons`, lee el búfer de libpad (`g_PadBios`), detecta el tipo (0 sin mando, 4 digital, 2 y 7 con
   cuatro bytes más, el neGcon y el analógico; `g_PadAnalog` a 1 en esos dos) y guarda `g_PadButtons` **invertidos** (1 = pulsado) con los bits de
   [`include/pad.h`](../../include/pad.h) (`PAD_L2` 0x1 … `PAD_LEFT` 0x8000) y `g_PadSticks` (un byte por eje, 0x80 al
   centro). `PadUpdate` mete además los botones en `g_PadHistory` (10 lecturas; `PadHistoryPressed` las consulta: lo
   usa el menú de pausa).
2. El esquema (`CtlLoadScheme(pad, esquema, invert, …)`) rellena, por mando, `g_CtlActMask`/`g_CtlActExcl` para las 9
   acciones con `CtlSetAction`, los 4 ejes con `CtlAxisSetup` y los 4 controles digitales con `CtlDigitalSetup`.
   Esquemas 0–4: los de las opciones con mando analógico; 5: el del mando digital. Ejemplo, esquema 5: disparo
   `PAD_CROSS`, salto `PAD_TRIANGLE`, cambiar arma `PAD_CIRCLE`, agacharse `PAD_L2`, acción `PAD_SQUARE`, apuntar
   `PAD_R2`; andar con arriba/abajo (con R2 mantenido, arriba/abajo cabecean), paso lateral con L1/R1, girar con
   izquierda/derecha.
3. `CtlActionHeld(pad, acción)`: todos los botones de la máscara pulsados y no todos los de exclusión.
   `CtlActionPressed`: lo mismo y además no lo estaban el fotograma anterior.
4. Los ejes: `CtlDigitalUpdate` (botones, con aceleración) y, si da 0 y el mando es analógico, `CtlAxisValue` →
   `CtlAxisRead` (stick con calibración, curva `g_CtlStickCurve` y escala; del lado positivo solo cuenta desde `0xA6`).
   El patrón está en la función en línea `PlayerAxis` de `player.c`.
5. `Player_Update`/`Player_Control` deciden: `CTL_AIM` mantenido apunta, `CTL_FIRE` dispara, `CTL_JUMP` salta,
   `CTL_CROUCH` alterna agachado, `CTL_HOLSTER` cambia de arma, `CTL_ACTION` usa (disparadores, arma fija) y recarga.
   `CTL_FREE_AIM`: con la mira móvil (`CMODE_AIM_SINGLE`/`AUTO`), mantenido, centra la mira; en los demás modos depende
   del modo de apuntado (`CtlGetAimMode`: 2 en el esquema 5, 1 en los demás): con 1, mantenido, devuelve el cabeceo al
   centro; con 2, cada pulsación bloquea o suelta el cabeceo (`PL_PITCH_LOCK`).

`PlayerApplyOptions` carga el esquema de `g_GameOpts` (`p1Config`/`p2Config`, inversión del eje Y, ZOOM AIM, FAST AIM)
al empezar y cada vez que cambia el tipo de mando (`padType` distinto de `g_PadAnalog`). Con L1+L2+R1+R2 y
triángulo+arriba o equis+abajo mantenidos en ese momento enciende `PL_CHEAT_JUMP` (gravedad y salto reducidos en
`Obj_Move` y `Player_Update`) o `PL_CHEAT_DAMAGE` (daño por cuatro).

## Flujo

**Al cargar el nivel** (`LoadScene`, [`load_scene.c`](../../src/level/load_scene.c)):

1. Por cada `ObjDef` de tipo `TYPE_PLAYER` de la escena cuyo id esté en `g_Weapons[].defId`, una ranura:
   `g_SlotWeapons[n] = arma`, `g_Weapons[arma].def = def`; `g_SlotCount` = ranuras. **Las armas del nivel son los
   modelos de primera persona que trae la escena**, en su orden.
2. `CreateCameraAndPlayer`: `SpawnEntity(1, …)` → `SpawnBuiltin` → `Player_Create` (objeto con el modelo del arma de
   la ranura 0, `Player_SetHandlers`) y después `Player_Init` (salud `0x800000` = 128, altura 240, `Player_Reset`,
   `PlayerApplyOptions`, `Weapons_SetAmmoText`, `Player_PlaceAtStart`, modelo del visor `0x3C8662`).
3. `Level_InitHud` → `Player_InitHud`. La munición inicial de cada arma la pone antes `Level_ReadOptions`
   ([`cd.c`](../../src/level/cd.c)) desde `g_GameOpts.mis[misión].lv[nivel].ammo[]`.

**En cada vida** (`InitNewLife` → `Player_NewLife` → `Player_Restart`, [`main_loop.c`](../../src/level/main_loop.c)):
`Player_Restart` (salud al máximo, `Player_Reset`, munición de `g_Weapons` en cada ranura, llena con `CHEAT_AMMO`, primera
ranura con arma, `Player_SetHandlers`, `Player_SelectWeapon`); luego `Player_NewLife` deja la salud en 128, o en la
guardada para el nivel si hay código de medallas (`g_GameOpts.medalCode`), y pone al jugador en su punto de salida.

**Por fotograma** (`MainLoop`):

1. `PadUpdate` → `PadRead`, `PadHistoryPush`.
2. `Obj_UpdateAll` → `obj->onUpdate` = **`Player_Update`**:
   opciones si cambió el mando → muerte si `ST_DIED` (`Player_Die`) → apuntar (`CTL_AIM`, solo en el suelo; con el
   fusil de precisión, visor) → `Player_GetCtlMode` → `CTL_HOLSTER` → `Player_HolsterWeapon` → cambio pedido por la
   animación (`PVAR_NEXT_WEAPON`) → `Player_NextSlot` + `Player_SelectWeapon` → `CTL_ACTION` → `Obj_NotifyTriggers` y
   `Player_Reload` → retroceso → disparo: pone `REQ_FIRE` en `obj->request` (granadas: mantener carga `throwCharge`
   hasta 30, soltar lo pide) → salto (`vel.y = -0x1A0000`) → agacharse y altura del ojo → **`Player_Control`** → recarga
   automática con el cargador vacío → empujón → zum → animación.
3. `Player_Control`: andar y paso lateral (o `Player_ClimbLadder` con `ladderTop`); con `CMODE_AIM_SINGLE`/`AUTO` el
   stick mueve la mira por la pantalla y la vista solo gira al llegar al borde (`Player_CenterCrosshair` con
   `CTL_FREE_AIM`), y `Player_UpdateAim` gira el arma hacia el punto de la mira; en los demás modos el stick gira la
   vista. `Player_AimCamera` sitúa el punto al que mira la cámara.
4. La animación del arma recibe `REQ_FIRE` y, en el fotograma de disparo, su programa pone `PVAR_FIRE` (orden 19,
   `AnimCmd_SetVar`). Tras `Obj_Move` (choques: `Player_OnCollide`) y `Obj_UpdateMatrix`, `Obj_UpdateAll` llama a
   **`Player_UseWeapon`** (sin `ST_DIED`): granadas → `Player_ThrowGrenade`; saludo → solo la espera; el resto, si el arma
   de la ranura no lleva `WEAPON_NO_CLIP` → **`Player_Fire`**. Después pone `PVAR_FIRE` a 0.
5. `Player_Fire`: proyectil según el arma (`Bullet_Create`, `Pellet_Create` ×6 la escopeta, `Rocket_Create`; ver
   [`proyectiles.md`](proyectiles.md)), vibración, `Flash_Trigger`, sonido, casquillo (`DelayedSound_Create`, la mitad
   de las veces), una bala menos y `autoFire`/`fireWait` (con `CHEAT_RAPID_FIRE`, según `g_HeapFree`).
6. `Obj_CollideAll` → `Player_OnTouch` (empuja contra soldados y perros) y `Player_OnDamage`.
7. Dibujo: `Player_Draw` (arma y fogonazo, luego visor `Player_DrawScope` o mira `Player_DrawCrosshair`) y
   `Player_DrawHud` desde `display.c`.

**Daño y muerte.** `Player_OnDamage`: una ametralladora fija (`TYPE_FIXED_GUN`) no hace daño, sino que el jugador se
sube con `CTL_ACTION` desde detrás (`Player_UpdateMounted`); sus propios proyectiles no le hacen nada; una explosión a
menos de 300 con fuego vivo pone 1000 de daño; con `CHEAT_INVINCIBLE` no pasa nada; si no, `Obj_DefaultOnDamage` →
`Obj_Hurt` ([`obj_collide.c`](../../src/level/obj_collide.c)) resta `obj->health` (16.16) y, a 0, pone `ST_DIED` y
`OBJ_DEAD`. Si perdió salud: `knock` (8 fotogramas), `Camera_Shake`, quejido, sonido y vibración. Caer por debajo de
y = 5000 (`0x13880000`) es muerte (`Obj_Hurt` con 10000). Con `ST_DIED`, `Player_Die` pasa el `onUpdate` a
`Player_UpdateDead` y, si la cámara tiene esqueleto, la cámara a `CAM_ANIM` con una animación de muerte (30 agachado,
20 por la causa `0x31`, si no 0–2 o 10–12 al azar); sin esqueleto, solo un fundido a negro. `Player_UpdateDead`, al
acabar la animación de la cámara, hace un fundido y pone `LVL_RESPAWN` en `g_LevelFlags`; el bucle del nivel llama
entonces a `Level_Respawn` → `InitNewLife`.

## Datos del disco

El jugador no lee archivos propios. Las armas disponibles salen de los `ObjDef` de tipo `TYPE_PLAYER` del `.bsd` de la
escena (formato en [`plataforma.md`](plataforma.md#suposiciones-de-formato)); el visor es el `ObjDef` de id `0x3C8662`.
La tabla `g_Weapons` está en el `.data` de LEVEL.BIN (`0x80093640`), no en C: splat la extrae del binario.

## Ganchos para modificar

- **Un arma**: su entrada de `g_Weapons` (`.data` de LEVEL.BIN, 13 × 0x44): cadencia, cargador, máximo, sonidos,
  `aimZoom`, `flags`, `damage`. Ojo: `damage` solo lo usan pistolas, fusil de precisión, subfusiles y BAR; el Garand
  dispara con daño fijo `0x28000` y la escopeta, el bazuca y las granadas llevan el suyo dentro de
  `Pellet_Create`/`Rocket_Create`/`Grenade_Create` ([`proyectiles.md`](proyectiles.md)). El tipo de proyectil de cada
  arma está en el `switch` de `Player_Fire`.
- **13 armas fijas en el código**: `LoadScene` (`w < 13`), `Level_ReadOptions`, `ResetLevelStats`, `Player_AddKills`
  (`k < 13`) y `Weapons_SetAmmoText` (13 asignaciones). Añadir una exige tocar todos.
- **Ranuras**: `PlayerCtl` tiene `ammo[4]`, `ammoMax[4]` y `clip[5]`, y `LoadScene` no limita `g_SlotCount`
  (comprobado en `load_scene.c`: el bucle solo cuenta): una escena con más de 4 modelos de arma escribiría fuera de
  `ammo`/`ammoMax`. El icono del HUD va por ranura (0–3), no por arma (`Player_SetHudIcon`).
- **Botones**: los seis esquemas de `CtlLoadScheme`; las acciones son `CTL_*` y se consultan siempre por
  `CtlActionHeld`/`CtlActionPressed`, así que basta cambiar la máscara de `CtlSetAction`.
- **Movimiento**: velocidad máxima `maxSpeed = 0x240000` (`Player_Create`), salto `-0x1A0000` (`Player_Update`),
  alturas del ojo -240/-80 (`Player_Stand`/`Player_Crouch`), escala de ejes de `CtlLoadScheme` (andar y paso lateral,
  `g_CtlDefSpeed` = `0x230000`; cabeceo y giro, `0x3C0000` salvo en el esquema 5).
- **Salud**: `maxHealth` en `Player_Init` (`0x800000`); la reaparición la fija `Player_NewLife`.
- **Trucos**: `g_GameOpts.cheatsOn` (`CHEAT_*`) se mira en `Player_OnDamage`, `Player_Fire`, `Player_ThrowGrenade`,
  `Player_Reload`, `Player_Restart` y en las creadoras de proyectiles.
- **Plataforma**: libpad (`PadInitDirect`, `PadGetState`, `PadSetAct`…) solo se llama desde `pad.c`: un puerto
  reemplaza `PadRead`/`PadInit`/`PadStop` y deja `g_PadButtons`, `g_PadSticks` y `g_PadAnalog` con el mismo formato
  ([`plataforma.md`](plataforma.md)). `Player_Update` llama a `Player_Reload(obj, w)` con un argumento de más (el
  prototipo de `funcs.h` es `s32 Player_Reload();`): inocuo en MIPS, a tener en cuenta con un compilador estricto.

## LEVEL y LEVEL2P

`control.c` y `pad.c` de LEVEL2P incluyen los de LEVEL. Diferencias: `CtlDigitalSetButtons`, `CtlAxisSetStick` y
`CtlLoadSchemeAltered` (solo LEVEL2P: los potenciadores "REV" y "RND" invierten o barajan ejes y botones) y, en
`PadRead`, el segundo mando también vuelve a pedir el modo analógico al reconectarse (`g_PadModeReset2`).

El jugador de LEVEL2P es un módulo propio, [`src/level2p/player.c`](../../src/level2p/player.c), con las mismas
funciones de LEVEL (`Player_Stand`/`Player_Crouch` se llaman allí `Player_SetStanding`/`Player_SetCrouching`) más el
cuerpo visible que ve el otro jugador (`Player_InitBody`, `PlayerBody_*`), los efectos de los potenciadores (su código,
en [`powerup.c`](../../src/level2p/powerup.c)) y el marcador. Su `PlayerCtl` cambia desde +0xA4: lleva dentro el `RenderObj body` del cuerpo, su pose y su arma, así que lo
que en LEVEL va desde +0xA4 está 0x5D4 más arriba y desde `pitch`, 0x67C (research Z11, AE3); **un offset de LEVEL no
vale en LEVEL2P**. Otras diferencias que se ven en el código: `Player_Init` asigna el mando por objeto
(`g_pPlayerObj` → 0, el otro → 1) y da salud `0x200000` (32); la mira tiene la mitad de recorrido vertical
(`crossRangeY` `0x2B`, centro `0x47`); `Player_Die` se llama `Player_StartDeath`; el daño de explosión se divide entre 2
cada 128 de distancia; `Player_Fire` acorta la cadencia con `fireShift` (potenciador "FIR") en vez del truco; la
combinación de L1+L2+R1+R2+triángulo+arriba suelta un recogible (`DROP_COMBO`). El resto, en
[`dos_jugadores.md`](dos_jugadores.md).

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Player_Create` | [`player.c`](../../src/level/player.c) | crea el objeto con el modelo del arma de la ranura 0 |
| `Player_Init` | [`player.c`](../../src/level/player.c) | salud, mira, opciones del mando, visor, punto de salida |
| `Player_Reset` | [`player.c`](../../src/level/player.c) | banderas, de pie, radios de colisión, cabeceo a 0 |
| `Player_SetHandlers` | [`player.c`](../../src/level/player.c) | `onUpdate`, `onDraw`, `onDamage`, `onCollide`, `onTouch`, `onDelete` |
| `PlayerApplyOptions` | [`player.c`](../../src/level/player.c) | esquema de control, inversión, ZOOM AIM, FAST AIM y trucos |
| `Player_Update` | [`player.c`](../../src/level/player.c) | `onUpdate`: acciones, armas, salto, agachado, zum |
| `Player_Control` | [`player.c`](../../src/level/player.c) | movimiento, giro y mira según `ctlMode` |
| `Player_GetCtlMode` | [`player.c`](../../src/level/player.c) | modo de control según arma y si apunta |
| `Player_UpdateAim` | [`player.c`](../../src/level/player.c) | punto del mundo bajo la mira y giro del arma hacia él |
| `Player_CenterCrosshair` | [`player.c`](../../src/level/player.c) | devuelve la mira al centro |
| `Player_AimCamera` | [`player.c`](../../src/level/player.c) | altura a la que mira la cámara según el cabeceo |
| `Player_ClimbLadder` | [`player.c`](../../src/level/player.c) | subir y bajar por la escalera |
| `Player_Stand` / `Player_Crouch` | [`player.c`](../../src/level/player.c) | altura de colisión, ejes y altura del ojo |
| `Player_UseWeapon` | [`player.c`](../../src/level/player.c) | lo llama `Obj_UpdateAll`: dispara o lanza si la animación lo pide |
| `Player_Fire` | [`player.c`](../../src/level/player.c) | crea los proyectiles del arma actual |
| `Player_ThrowGrenade` | [`player.c`](../../src/level/player.c) | animación, espera y `Grenade_Create` |
| `Player_HolsterWeapon` / `Player_SelectWeapon` | [`player.c`](../../src/level/player.c) | guardar el arma y sacar la de la ranura nueva |
| `Player_NextSlot` | [`player.c`](../../src/level/player.c) | siguiente ranura con arma |
| `Player_Reload` | [`projectile.c`](../../src/level/projectile.c) | pasa munición de la reserva al cargador |
| `Player_AddAmmo` | [`projectile.c`](../../src/level/projectile.c) | suma reserva al recoger munición |
| `Player_OnDamage` | [`player.c`](../../src/level/player.c) | daño, empujón, sonidos; subirse a un arma fija |
| `Player_UpdateMounted` | [`player.c`](../../src/level/player.c) | `onUpdate` en un arma fija |
| `Player_Die` / `Player_UpdateDead` | [`player.c`](../../src/level/player.c) | muerte con cámara animada y fundido |
| `Player_Draw` | [`player.c`](../../src/level/player.c) | arma, fogonazo, visor o mira |
| `Player_AddKills` | [`player.c`](../../src/level/player.c) | bajas del jugador y por arma |
| `Player_Restart` / `Player_NewLife` | [`main_loop.c`](../../src/level/main_loop.c) | munición y arma de cada vida |
| `Ladder_Update` | [`builtin.c`](../../src/level/builtin.c) | deja `ladderTop` al jugador dentro de la escalera |
| `Flash_Init` / `Flash_Trigger` / `Flash_Draw` | [`particles.c`](../../src/level/particles.c) | fogonazo del arma |
| `CtlLoadScheme` | [`control.c`](../../src/level/control.c) | esquema de botones y ejes |
| `CtlActionHeld` / `CtlActionPressed` | [`control.c`](../../src/level/control.c) | consulta de una acción |
| `CtlDigitalUpdate` | [`control.c`](../../src/level/control.c) | control digital con aceleración |
| `CtlAxisRead` / `CtlAxisValue` | [`control.c`](../../src/level/control.c) | eje analógico calibrado |
| `PadRead` / `PadUpdate` | [`pad.c`](../../src/level/pad.c) | lectura de los mandos e historial |
| `PadSetVibration` | [`pad.c`](../../src/level/pad.c) | vibración con duración y atenuación |

## Para saber más

- research Z10, Z11 (`PlayerCtl`, tabla de armas, flujo del disparo), Z14 (escaleras), AE3 (`PlayerCtl` de LEVEL2P),
  BG3 (rarezas de `Player_Stand`/`Player_Crouch`), BH1 (`CMODE_*`), BU5 (lectura del jugador), E12 (mando analógico en
  el emulador), G8 (`PadSetVibration`).
- [`proyectiles.md`](proyectiles.md), [`hud.md`](hud.md), [`colision.md`](colision.md),
  [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md), [`plataforma.md`](plataforma.md).
