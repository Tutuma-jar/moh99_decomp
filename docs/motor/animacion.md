# Animación y esqueletos

## Qué hace

Cada objeto con modelo corre un **programa de animación**: una lista de órdenes de 32 bits que sale del `.bsd` del nivel
y que el motor interpreta fotograma a fotograma. Las órdenes ponen el fotograma de pose que se ve, mueven el objeto, tocan
sonidos, cambian variables y banderas, saltan, llaman a subrutinas, preguntan por el jugador y encargan comportamientos a
la IA. Buena parte de lo que hace un soldado, un perro o un objeto del escenario está ahí y no en C. Aparte del programa,
este subsistema calcula la **pose** del esqueleto (cuaterniones comprimidos por articulación, interpolados entre fotogramas
clave y mezclados al cambiar de animación) y la entrega a la transformación de vértices por hueso, escrita en asm en el
SLUS (`Skin_TransformBones`). Los modelos de los menús tienen su propio sistema en SHELL (`ModelAnim_*`), que no se trata
aquí.

## Archivos

| archivo | qué hay |
|---|---|
| [`anim.c`](../../src/level/anim.c) | arranque y avance del programa (`Obj_SetAnim`, `Obj_UpdateAnim`), disparadores (`Obj_CheckAnimTriggers`), movimiento por la animación (`Obj_ApplyAnimMotion`), reubicación del archivo de programas (`ObjDef_RelocAnims`); también el paso de IA ([ia.md](ia.md)) |
| [`anim_cmd.c`](../../src/level/anim_cmd.c) | las 74 órdenes (`AnimCmd_*`), el intérprete (`Anim_Exec`, `Anim_EvalArg`), los disparadores que crea el programa (`Anim_SetTrigger`) y las variables del objeto (`Obj_SetVar`, `Obj_GetVar`, `Obj_ClearVars`) |
| [`pose.c`](../../src/level/pose.c) | poses: descompresión (`Pose_Unpack`), interpolación (`RenderObj_UnpackPose`, `inl_SlerpQuarter`/`Half`/`3Quarters`), mezcla (`Obj_PoseSkeleton`, `Obj_UpdatePose`) y vértices por hueso (`RenderObj_SkinVerts`) |
| [`src/main/skin_asm.h`](../../src/main/skin_asm.h) | `Skin_TransformBones` (y `Skin_TransformBones2P` para LEVEL2P): el recorrido del árbol de huesos, en asm a mano del SLUS |
| [`render.c`](../../src/level/render.c) | quien usa la pose al dibujar (`RenderObj_DrawSkinned` → `RenderObj_DrawSkinMesh`) |
| [`load_scene.c`](../../src/level/load_scene.c) | reubicación de animaciones, claves y huesos al cargar (`SceneDef_RelocAnims`, `SceneDef_RelocAnimKeys`, `SceneDef_RelocBones`, `ObjDef_RelocVerts`) |

## Estructuras principales

Todas en `src/level/level.h`.

**`AnimDef`** (16 bytes; `ObjDef.anims`, `numAnims`). Un programa: `classes` (clase por bits, la que comparan las
máscaras del canal), `chance` (umbral acumulado 0–100 para elegir la siguiente al azar), `numCmds` y `cmds`.
`ObjDef.firstAnim` es la que arranca el objeto. Vienen del archivo `AnimFile` (`ObjDef.animFile`).

**`AnimChan`** (0x74; `Obj.chan[2]`). Un canal que corre un programa. El 0 es el principal: nunca se queda parado y sus
disparadores salen del `ObjDef`. El 1 va aparte (`AnimCmd_SetAnim1`).

| campo | para qué |
|---|---|
| `anim`, `animIdx`, `pos` | programa en curso, su número y la orden por la que va |
| `cutMask`, `blendMask`, `lockMask`, `lockMask2` | qué clases de animación pueden cortar la actual, cortarla con mezcla, o no arrancar |
| `wait`, `toFrame` | fotogramas de espera y fotograma de pose hasta el que avanzar antes de seguir |
| `depth`, `calls[5]` (`AnimCall`) | subrutinas abiertas: vuelta, programa y longitud de cada una |
| `trig` | disparadores del canal (`Obj.numTriggers`, reservados por `Obj_Create`) |

**`AnimOp`**. Una orden tal como la recibe su función: la palabra de cabecera (`h`) y hasta 7 argumentos de 32 bits.
En la cabecera, de menor a mayor byte: `a` y `b` (argumentos cortos), `varMask` (qué argumentos son número de variable:
bit `i − 1` para el argumento `i`) y `op` (número de la orden). `h.w` son los dos bytes bajos como `u16`; `h.flags`, la
palabra entera. `ANIM_NEXT(op, n)` es la orden que sigue a una con `n` argumentos.

**`AnimTrigger`** (0x3C). Un disparador: condiciones (`flags` `TRIG_*`: botones del mando, flanco de soltar, bits de
`Obj.state`, `Obj.request` y `Obj.scriptFlags` que tienen que estar todos o ninguno) y, desde +0x28, una orden de
animación entera que se ejecuta al cumplirse.

**Variables del objeto** (`Obj.vars[40]`, `Obj.varBits[1]`). El número que dan las órdenes se reparte así
(`Obj_GetVar`, `Obj_SetVar`):

| índice | qué es |
|---|---|
| 0–0x27 | `vars[i]`; algunas tienen uso fijo por clase (`VAR_*`, `EVAR_*`, `DVAR_*`, `PVAR_*`, `GVAR_*`, `V2VAR_*`) |
| 0x40 + n | bit `n` de `Obj.flags` (`VAR_FLAGS`) |
| 0x60–0x7F | `VAR_SYSTEM + SYS_*`: consultas calculadas (jugador detrás, arma del jugador, soldados cerca, misión, nivel…); al escribir, solo `SYS_SAVED_POS` hace algo |
| 0x80 + n | bit `n` de `Obj.flags2` (`VAR_FLAGS2`) |
| 0x100 + n | bit `n` de `Obj.varBits` (`VAR_BITS`) |

**Pose**. `SkelAnim` (`ObjDef.anim`, `RenderObj.skel`) es la tabla de `PoseAnim` por número; cada `PoseAnim` tiene
`numFrames`, `numJoints`, `altModel` (otra malla con piel, de `ObjDef.altModels`) y sus `PoseFrame` (0x14 bytes:
`motion` y `root` empaquetados en `PoseVec`, `rot` de la raíz, `blend` con la distancia a las claves anterior y siguiente,
y `quats`, los cuaterniones comprimidos; `NULL` si el fotograma se interpola). `Quat` es un cuaternión 1.12. `Bone`
(`ObjDef.bones`) es el árbol de huesos (`joint`, posición respecto al padre, `child`, `sibling`); `SkinVertSet` y
`SkinVertGroup`, los vértices de cada hueso. En el `RenderObj`: `sel[0]` (`PoseSel`: animación y fotograma que se
muestran), `pose`, `prevPose`, `poseBuf`, `jointPos`, `rootPos`, `prevRootPos`, `blend` y `blendFrameFix`.

**Animación de vértices** (`VertAnim`, `VertFrame`; `ObjDef.vertAnims`): para modelos sin esqueleto. Según la nota de
`VertFile`, ningún `ObjDef` de los 94 `.BSD` del disco la trae: el formato sale solo del código.

## Flujo

**Al cargar**: `ObjDef_Relocate` → `ObjDef_RelocAnims` pasa a punteros los `cmds` de cada `AnimDef` y apaga los
disparadores iniciales; `SceneDef_RelocAnims`, `SceneDef_RelocAnimKeys`, `SceneDef_RelocBones` y las de piel montan las
poses y el árbol. Al crear el objeto, `InitRenderObject` reserva `poseBuf`, `prevPose` y `jointPos` y copia la pose del
fotograma 0 de la primera animación; `Entity_SpawnPosed` o `SpawnEntityByType` arrancan `firstAnim` con `Obj_SetAnim`.

**Por fotograma**, desde el `onUpdate` de la clase ([objetos.md](objetos.md)):

1. `Obj_CheckAnimTriggers`: mientras duran `touchMuteFrames` e `invulnFrames` borra los bits de toque y de golpe de
   `state`; luego, en cada canal, el primer disparador que se cumple ejecuta su orden (con la 0x26, `AnimCmd_GotoB`, el
   canal salta ahí; la 0x38, `AnimCmd_Call`, no hace nada; cualquier otra pasa por `Anim_Exec`).
2. `Obj_UpdateAnim`, en cada canal con programa:
   - si queda espera (`wait`), la baja;
   - si no ha llegado a `toFrame`, avanza un fotograma de pose (`sel[0].frame++`), baja la mezcla y
     `Obj_ApplyAnimMotion` (con `OBJ_ANIM_MOTION`, suma a `Obj.move` lo que avanza el fotograma, girado y escalado por
     `velScale`);
   - si no, ejecuta órdenes con `Anim_Exec` hasta que una pide parar (`g_AnimYield`: `AnimCmd_Frame`, `AnimCmd_Wait`,
     `AnimCmd_Delete`). Al pasar del final del programa, el canal 1 se queda libre y el 0 elige otra animación al azar
     por `chance` (o la 0). Un canal 0 sin programa arranca la 0.
3. `Obj_Move` suma al objeto el giro de la raíz del fotograma (`PoseFrame.rot`; en el jugador, a `modelRot`).

**Una orden** (`Anim_Exec`): guarda en globales el canal (`g_AnimChan`), su índice (`g_AnimChanIdx`), el programa
(`g_AnimDef`), la pose (`g_AnimExecArg`) y si es en seco (`g_AnimExecDry`), y llama a
`g_AnimCmds[op].fn(obj, op, varMask)`. La función devuelve la orden siguiente. Cada argumento pasa por `Anim_EvalArg`:
si su bit está en `varMask`, se lee la variable de ese número (`Obj_GetVar`).

**Arrancar una animación** (`Obj_SetAnim(obj, n, force, canal)`): con una clase de `blendMask`, arranca guardando la
pose (o los vértices) para mezclar en 4 fotogramas; forzada, con una clase de `cutMask` o con el canal libre y la clase
fuera de `lockMask`/`lockMask2`, sin mezcla; si no, no arranca. Al arrancar, las máscaras vuelven a las de por defecto
(`blendMask` a -1, el resto a 0), `accel` a 0 y, en el canal 0, las piezas vuelven a su clase
(`Obj_SetPartKinds(-1…)`) y se copian los disparadores del `ObjDef`.

**Pose y dibujo**: `Obj_DefaultDraw` → `Obj_UpdatePose` (una vez por fotograma, `Obj.poseStamp`) → `Obj_PoseSkeleton`:
sin mezcla, `RenderObj_UnpackPose` del fotograma (si no es clave, descomprime las dos claves en el scratchpad y toma 1/4,
1/2 o 3/4 del camino); con mezcla (`RenderObj.blend` de 4 a 0), interpola desde `prevPose` hacia la pose de entrada en
cuartos, y la raíz igual. Luego `RenderObj_Draw` → `RenderObj_DrawSkinned` → `RenderObj_DrawSkinMesh` →
`RenderObj_SkinVerts` → `Skin_TransformBones` (SLUS): recorre el árbol desde `ObjDef.bones`, saca la rotación de cada hueso
de su cuaternión (`Quat_ToMatrix`) y la posición de la del padre, transforma su grupo de vértices y deja `jointPos`.

## Las órdenes

`g_AnimCmds` (datos del overlay) tiene 74 entradas: función, número y longitud en palabras; `Anim_Exec` solo usa la
función. `k_AnimOpWords` da las palabras de cada orden para copiarla dentro de un disparador (`Anim_SetTrigger`).

| familia | órdenes | qué hacen |
|---|---|---|
| pose | 0 `AnimCmd_Frame`, 69 `AnimCmd_HasAnim` | fotograma de pose, hasta dónde avanza y modo de mezcla (1 mezcla, 2 corta); acaba el fotograma. La 69 deja en una variable si el modelo tiene una animación de pose |
| control | 7 `AnimCmd_Goto`, 38 `AnimCmd_GotoB`, 39 `AnimCmd_If`, 22 `AnimCmd_Wait`, 56 `AnimCmd_Call`, 57 `AnimCmd_Return`, 49 `AnimCmd_Null49` | saltos (contados desde el principio del programa o de la subrutina), comparación `CMP_*` con dos destinos, espera, subrutinas (cinco niveles), fin |
| animaciones | 1 `AnimCmd_SetMasks`, 8 `AnimCmd_SetAnim`, 29 `AnimCmd_ForceAnim`, 20 `AnimCmd_SetAnimChance`, 59 `AnimCmd_SetAnim1`, 60 `AnimCmd_StopAnim1`, 61 `AnimCmd_GetAnim1` | máscaras del canal (`MASK_*`), arrancar otra (con o sin máscaras), probabilidad, canal 1 |
| disparadores | 13 `AnimCmd_SetTrigger`, 14 `Anim_SetTrigger`, 66 `AnimCmd_SetTriggerAlt`, 71 `AnimCmd_ClearTriggers` | rellenar uno (la 14 en el canal 0 y no en el que corre; en la primera animación del modelo, todas en `ObjDef.triggers`; la orden 0xF dentro lo borra) o apagarlos todos |
| movimiento | 3 `AnimCmd_SetAccel`, 4 `AnimCmd_SetSpeed`, 5 `AnimCmd_AddSpeed`, 6 `AnimCmd_Move`, 10 `AnimCmd_TurnBack`, 18 `AnimCmd_LeaveGround`, 34–37 `AnimCmd_SetSpin`, `AnimCmd_AddSpin`, `AnimCmd_SetRot`, `AnimCmd_AddRot`, 68 `AnimCmd_SnapToGoal`, 70 `AnimCmd_FaceObj` | velocidad (`SPEED_*`), posición, giros, saltar, ir al destino del guion, encararse con otro |
| variables | 19 `AnimCmd_SetVar`, 40–42 `AnimCmd_XorVar`, `AnimCmd_OrVar`, `AnimCmd_AndVar`, 44 `AnimCmd_AddVar`, 45 `AnimCmd_SubVar`, 48 `AnimCmd_MulVar`, 30 `AnimCmd_RandomVar`, 33 `AnimCmd_RandomVarRare` | aritmética y azar sobre las variables del objeto |
| objeto | 12 `AnimCmd_SetPartKinds`, 16 `AnimCmd_SetFlags`, 17 `AnimCmd_ClearFlags`, 23 `AnimCmd_Delete`, 28 `AnimCmd_SetSemiTrans`, 65 `AnimCmd_SetAlpha`, 31 `AnimCmd_SetOnObj`, 63 `AnimCmd_RequestTo`, 64 `AnimCmd_StateTo`, 21 `AnimCmd_Spawn` | piezas de choque (`PARTS_*`), banderas, borrar, transparencia, campos de otro objeto (`QRY_*`), bits a otro objeto, crear |
| sonido y mensajes | 2 `AnimCmd_PlaySound`, 67 `AnimCmd_SendMsgSelf`, 72 `AnimCmd_SendMsg` | sonido 3D o plano; mensajes a los guiones ([guiones.md](guiones.md)) |
| IA | 46 `AnimCmd_Query`, 47 `AnimCmd_SetBehaviour`, 50 `AnimCmd_FindNearest`, 51 `AnimCmd_FindScenePoint`, 52 `AnimCmd_GetScenePoint`, 53 `AnimCmd_SetScenePoint`, 54 `AnimCmd_SnapToScenePoint`, 55 `AnimCmd_GetQuadrant`, 58 `AnimCmd_AimScenePoint`, 62 `AnimCmd_ProbeMove`, 73 `AnimCmd_Alarm` | percepción, comportamientos y puntos de la escena ([ia.md](ia.md)) |
| luces | 24 `AnimCmd_SetLightColor`, 25 `AnimCmd_SetLightDir`, 26 `AnimCmd_SetAmbient`, 27 `AnimCmd_ApplyLights` | escriben `Obj.lights`/`ambient`; la función que las usaría (`ObjLights_Stub`) está vacía |
| sin efecto | 9 `AnimCmd_Nop9`, 11 `AnimCmd_Nop11`, 15 `AnimCmd_Nop15`, 43 `AnimCmd_Nop43`, 32 `PadClearPrevious` | la 9 y la 11 no avanzan; la 15 y la 43 se saltan; la 32 borra los botones anteriores de los dos mandos |

## Datos del disco

Todo viene del `.bsd` de la escena ([escena.md](escena.md)): el archivo de programas de cada modelo (`AnimFile`:
número, animación inicial y `AnimDef[]` con `cmds` como desplazamiento desde el principio del archivo), los disparadores
iniciales (`ObjDef.triggers`), las secciones `anims`, `animKeys` y `animData` de `SceneDef` (poses) y `bones`,
`skinMeshes`, `skinVertSets`, `skinVertGroups`, `skinVerts` (piel). Los campos que se reubican están en
[plataforma.md](plataforma.md) («Suposiciones de formato»).

## Ganchos para modificar

- **Comportamiento de un objeto animado**: su programa en el `.bsd`. Las órdenes de arriba bastan para lógica de estados
  con variables, disparadores y saltos.
- **Una orden nueva**: una función `AnimOp *AnimCmd_X(Obj *obj, AnimOp *op, s32 mask)` que lee sus argumentos con
  `Anim_EvalArg` y devuelve `ANIM_NEXT(op, n)`, una entrada en `g_AnimCmds` y su longitud en `k_AnimOpWords`. Las dos
  tablas son datos del overlay (`asm/level/data`, sin C): añadir una entrada mueve lo que va detrás
  ([memoria.md](memoria.md)).
- **Duración de la mezcla**: el 4 de `Obj_SetAnim` y de `AnimCmd_Frame` (los casos de `Obj_PoseSkeleton` cuentan en
  cuartos, así que solo vale 4).
- **Variables de sistema nuevas**: un `case` en `Obj_GetVar` dentro de 0x60–0x7F (del 21 al 31 no tienen `case` y devuelven 0).

Trampas:
- Las órdenes 9 y 11 (y la 73 en LEVEL2P) devuelven la misma orden y no piden parar: en un programa, `Obj_UpdateAnim`
  se queda en un bucle sin fin. Solo sirven dentro de un disparador.
- `Obj_SetVar`/`Obj_GetVar` no comprueban el índice: más allá de 0x27 en `vars`, o de 0x11F en `varBits`, se pisan los
  campos siguientes de `Obj` (`varBits`, `maxHealth`, `health`…).
- Más de cinco `AnimCmd_Call` anidadas paran el juego (`Fatal_ShowCode(5, 0x140)`); una animación de vértices sin
  fotogramas o una pose que no existe, también (`Fatal_ShowCode(1, 0x100)`).
- Las variables guardan punteros como `s32` (`QRY_OBJ`, `QRY_SELF`, `SYS_GOAL`, `SYS_ALERT_POS`) y el fin de programa de
  `AnimCmd_Null49` (puntero 0) solo se detecta porque `(s32) t - start` es grande cuando `start` está en KSEG0
  (`0x80…`, negativo como `s32`). Un puerto de 64 bits o fuera de KSEG0 tiene que cambiar las dos cosas
  ([plataforma.md](plataforma.md)).
- Los disparadores que el programa rellena en su primera animación (`AnimCmd_SetTrigger` con `animIdx == firstAnim`) se
  escriben en `ObjDef.triggers`, que comparten todos los objetos de ese modelo.

## LEVEL y LEVEL2P

`src/level2p/anim.c`, `anim_cmd.c` y `pose.c` incluyen los de LEVEL. En LEVEL2P la orden 73 es `AnimCmd_Nop73` (no hay
alarma); `SYS_ALARM_POINT` y `SYS_ALERT_POS` devuelven `g_ScriptVar9` y `g_ScriptVar14`; `POINT_COVER` usa también al
jugador 2; `pose.c` añade `Pose_SlerpQuarter` y `Pose_Blend` (la interpolación como función, para el cuerpo visible del
jugador: `Player_PoseBody`, [dos_jugadores.md](dos_jugadores.md)) y `Obj_PoseSkeletonThunk`, y usa
`Skin_TransformBones2P`.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Obj_SetAnim` | [`anim.c`](../../src/level/anim.c) | arranca una animación en un canal según sus máscaras |
| `Obj_UpdateAnim` | [`anim.c`](../../src/level/anim.c) | avanza los dos canales |
| `Obj_CheckAnimTriggers` | [`anim.c`](../../src/level/anim.c) | aplica el primer disparador que se cumple |
| `Obj_ApplyAnimMotion` | [`anim.c`](../../src/level/anim.c) | movimiento del fotograma de animación |
| `ObjDef_RelocAnims` | [`anim.c`](../../src/level/anim.c) | reubica el archivo de programas |
| `Anim_Exec` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | ejecuta una orden por `g_AnimCmds` |
| `Anim_EvalArg` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | valor literal o variable de un argumento |
| `Anim_SetTrigger` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | rellena un disparador desde el programa |
| `AnimCmd_Frame` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | orden 0: fotograma de pose y mezcla |
| `AnimCmd_Call`, `AnimCmd_Return` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | subrutinas |
| `AnimCmd_If` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | salto condicional |
| `AnimCmd_PlaySound` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | sonido del programa |
| `Obj_SetVar`, `Obj_GetVar` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | variables del objeto |
| `Obj_ClearVars`, `Obj_VarPtr` | [`anim_cmd.c`](../../src/level/anim_cmd.c) | borrar las variables; dirección de una |
| `Pose_Unpack` | [`pose.c`](../../src/level/pose.c) | descomprime cuaterniones (12 bits por componente) |
| `RenderObj_UnpackPose` | [`pose.c`](../../src/level/pose.c) | pose de un fotograma, interpolada entre claves |
| `Obj_PoseSkeleton`, `Obj_UpdatePose` | [`pose.c`](../../src/level/pose.c) | pose del modelo con mezcla, una vez por fotograma |
| `RenderObj_SkinVerts` | [`pose.c`](../../src/level/pose.c) | prepara y llama a `Skin_TransformBones` |
| `Skin_TransformBones` | [`skin_asm.h`](../../src/main/skin_asm.h) | huesos y vértices de la malla (asm del SLUS) |
| `RenderObj_DrawSkinned` | [`render.c`](../../src/level/render.c) | dibuja un modelo con esqueleto |
| `Obj_SetPartKinds` | [`obj_collide.c`](../../src/level/obj_collide.c) | clase, radio y daño de las piezas (orden 12) |
| `Obj_JointPos`, `RenderObj_JointToWorld` | [`matrix.c`](../../src/level/matrix.c) | posición de una articulación en el mundo |

## Para saber más

- research Z15 (el programa por canal), Z17 (66 de 74 órdenes con nombre y percepción), AF1 (`AnimChan`, `AnimDef`,
  `AnimCall`, `AnimTrigger`), AE2 (`Obj.vars[40]`), AM4 (`AnimOp` en las órdenes), BL6 (`inl_QuatToMatrixS`).
- [objetos.md](objetos.md), [ia.md](ia.md), [enemigos.md](enemigos.md), [dibujo.md](dibujo.md),
  [escena.md](escena.md), [plataforma.md](plataforma.md) («Lo que no tiene C legible»: `Skin_TransformBones`).
