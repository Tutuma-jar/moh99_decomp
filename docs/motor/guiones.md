# Mensajes y guiones del nivel

## Qué hace

Todo lo que en una misión «pasa porque sí» lo deciden los guiones del nivel: abrir una puerta al entrar en una sala,
poner un objetivo en la lista de la pausa, hacer saltar una explosión, encender la música, dar el nivel por ganado. El
jugador no ve los guiones; ve sus efectos. En el código hay tres piezas:

- **Mensajes.** Un mensaje es un número. Un objeto o una entidad de la escena se *registra* para un mensaje con un
  filtro (de quién lo acepta) y un manejador. `SendMessage` recorre los registros de ese número y mete un evento en una
  cola por cada uno que acepta al emisor; la cola se vacía mientras se espera al VSync.
- **Guiones.** Cada manejador es código de una máquina de pila (`Script_Run`) guardado en la tabla de mensajes del
  `.bsd`. Ese código lee variables de las entidades, opera y llama a 22 instrucciones (`g_ScriptFuncs`, las `Func_*`).
- **Disparadores.** Una entidad de la escena tiene un volumen (esfera, cilindro o caja). Cuando el jugador, un
  soldado o un perro entra o sale, o el jugador pulsa la acción dentro, se mandan los mensajes de las listas de su definición
  (`EntityDef.onEnterPlayer`…).

## Archivos

| archivo | qué hay |
|---|---|
| [`script.c`](../../src/level/script.c) | registros (`HandlerReg`), cola de eventos (`MsgEvent`), envío (`SendMessage`, `Msg_SendMessageDirectly`), el intérprete `Script_Run` y las 22 instrucciones `Func_*` |
| [`event.c`](../../src/level/event.c) | lo que hacen las instrucciones: estado del nivel (`Level_SetState`), efectos (`SpawnEffect`), sonido, texto, objetivos, etiquetas, consultas `Query_*` |
| [`trigger.c`](../../src/level/trigger.c) | volúmenes de las entidades: pruebas de forma (`Trigger_In*`), entradas y salidas por objeto (`Obj_FindTriggers`, `Obj_UpdateTriggers`) y envío de las listas |
| [`objects.c`](../../src/level/objects.c) | los handles de objeto (`Handle_Set`, `Handle_IsObject`, `Handle_IsStale`) que guardan registros y eventos |
| [`spawn.c`](../../src/level/spawn.c) | `Scene_InitEntityScripts` (arranque de los guiones de las entidades), `Entity_OnPlayerEnter`/`Entity_OnLeave` (volúmenes sin guion) y la reubicación de las listas (`Entity_RelocBase`) |

En [`plataforma.csv`](../plataforma.csv) `trigger.c` cuenta como subsistema «enemigos»; aquí va con los mensajes porque
lo único que hace es mandarlos.

## Estructuras principales

Todas en [`level.h`](../../src/level/level.h) salvo `Script` y `HandlerRec`, locales de `script.c`.

**`MsgTable`** — la tabla de mensajes del nivel (`SceneDef.msgTable`, global `g_pMsgTable`).
- `count`: número de mensajes. Limita los números de mensaje válidos (`RegisterMessage`, `SendMessage`,
  `UnregisterMessage` imprimen un aviso y no hacen nada con uno igual o mayor) y da el tamaño de `g_pHandlerRegTable`.
- `offsets[]`: desplazamiento de cada guion desde el principio de la tabla; el índice es el número de guion
  (`Script_FindIndex`). Ningún código compara ese índice con `count`.

**`Script`** y **`HandlerRec`** — la cabecera de un guion: `numHandlers` y un `HandlerRec` por manejador (`msg`, número
de mensaje; `pos`, posición de su código desde el principio del guion). Detrás, las banderas del guion
(`SCRIPT_FLAGS(code)`, en `&code[numHandlers * 4 + 4]`) y el código.

**`HandlerReg`** (0x24 bytes) — «este objeto o este disparador atiende este mensaje con este filtro».
- `hObj` (handle del objeto) o `pTrig` (la entidad, si no hay objeto).
- `filterType` y sus datos `hFilterObj`, `pFilterTrig`, `filterArg`: ver la tabla de filtros.
- `handler`: dirección del código del manejador (`code + HandlerRec.pos`). `script`: el guion que lo registró.
- `next`: la lista de cada mensaje es `g_pHandlerRegTable[msg]`; los libres cuelgan de `g_pHandlerRegFreeList`.

**`MsgEvent`** (0x20) — un evento de `g_EventQueue`: `handler`, `hObj`/`pTrig` (quien atiende), `hSender`/`senderTrig`
(quien lo manda), `hOther` (un tercer objeto), `msg`. Sus campos de `hObj` a `senderTrig` se leen también como
**`EventWho`** (`EVENT_WHO`), que es lo que reciben las instrucciones.

**`ScriptVal`** — un valor de la pila del intérprete (`g_ScriptStack`, cima en `g_ScriptSP`): `type` (`T_*`) y una unión
`v` (`i`, `u`, `f`, `s`, `p`, `obj`, `ent`).

**`Entity`** / **`EntityDef`** — una cosa colocada por el `.bsd` (`SceneCtl.entityList`). `EntityDef` lleva en su cabecera:
- `klass`: 0 sin guion; 1 a 6 con guion (`ECLASS_*`: 2 y 6 objeto del escenario, 3 enemigo, 4 recogible).
- `var0` (la forma del volumen: `SHAPE_SPHERE`, `SHAPE_CYLINDER`, `SHAPE_BOX`), `sizeX/Y/Z`, `pos`, `rot`.
- `scriptFlags[8]`: banderas del guion de la entidad.
- `onEnterPlayer`, `onLeavePlayer`, `onEnterOther`, `onLeaveOther`, `onAction`: listas de mensajes.
- `tags`: lista de etiquetas. `script` (+0x54): el guion de la entidad como disparador.
Las clases (`EntityDefProp`, `EntityDefEnemy`, `EntityDefPickup`, `EntityDef5`) añaden campos y, salvo la 5, otro `script`:
el del objeto que crean.

**`PropertySet`** — la lista de volúmenes (números de entidad, ordenados) que toca una celda del suelo (`g_PropertySets`);
`invCount` es 0xFF menos su número.

### Dos guiones por entidad

`Script_FindIndex` busca el guion según quién atiende. Una entidad usada como disparador usa `EntityDef.script`
(+0x54). Su objeto, si lo tiene, usa el de su clase: `EntityDefEnemy.script` (+0x78) en la 3, `EntityDefPickup.script` (+0x64) en las 2, 4 y 6.
En las clases 1 y 5 el objeto no tiene guion (-1).

### Filtros (`HandlerReg.filterType`)

| valor | nombre | acepta al emisor si… (`SendMessage`) | argumentos que saca `Func_RegisterMsg` |
|---|---|---|---|
| 0 | `FILTER_NONE` | siempre | — |
| 1 | `FILTER_VAR5` | `var5` de su entidad es `filterArg` | `filterArg` |
| 2 | `FILTER_TAG` | su entidad tiene la etiqueta `filterArg` (`Entity_HasTag`: byte bajo) | `filterArg` |
| 3 | `FILTER_WHO` | es ese objeto o esa entidad | entidad, objeto |
| 4 | `FILTER_VAR5B` | como 1 al entregar; al registrar y quitar se compara como 3 | entidad, objeto (`filterArg` queda en -1) |
| 5 | `FILTER_SHARED_TAG` | comparte con ese una etiqueta del grupo `filterArg` (`Entity_ShareTag`) | entidad, objeto, `filterArg` |

Registrar sin filtro (`type` 0) quita antes los registros del mismo destinatario para ese mensaje (`RegisterMessage`).

## Flujo

**Al cargar el nivel y en cada vida nueva**
1. `LoadScene` pasa `SceneDef.msgTable` de desplazamiento a puntero (`RELOC_FIELD(msgTable)`) y las listas de cada
   `EntityDef` (`Scene_InitEntities` → `Entity_RelocBase`). Luego llama a `MsgSys_Init`.
2. `MsgSys_Init` toma `g_pMsgTable`, `CreateHandlerRegData` reserva `g_pHandlerRegTable` (`malloc(count * 4)`) y encadena
   los 1024 registros de `g_HandlerRegPool`, vacía la cola y llena `g_ScriptFuncs`.
3. `InitNewLife` ([`main_loop.c`](../../src/level/main_loop.c)): `MsgSys_Shutdown` → … → `MsgSys_Init` →
   `Msg_Initialize(g_pPlayerObj)` → `Scene_InitEntityScripts`, que manda `MSG_INIT` (0) a cada entidad con clase 1–6.
4. Cada objeto que nace de una entidad recibe `MSG_INIT` (`SpawnEntity`, si la clase no es 0; `SpawnEntityDef`,
   `SpawnEntityPickup` → `Msg_Initialize`). Lo normal es que el manejador del mensaje 0 registre los demás con la instrucción 0.

**Enviar un mensaje**
- Con cola: `Msg_Send(id, obj, ent, other)` → `SendMessage` → por cada registro de `g_pHandlerRegTable[id]` que acepta
  el filtro → `QueueMessage` copia un `MsgEvent` en `g_EventQueue`. No se encola si quien atiende está borrándose
  (`Obj_IsDying`). Un emisor o un tercer objeto que se borra pasa como ninguno.
- Directo: `Msg_SendMessageDirectly(obj, ent, msg)` busca en el guion del destinatario el `HandlerRec` de ese mensaje y
  ejecuta `Script_Run` en el acto, sin mirar registros. Lo usan `Msg_Initialize`, `UnregisterObjectMessages`
  (`MSG_REMOVED`), el daño (`MSG_HURT`: `enemy.c`, `prop.c`), el borrado fuera de pantalla (`MSG_OFFSCREEN`) y la orden
  de animación 72 (`AnimCmd_SendMsg`).

**Vaciar la cola (mientras se espera al VSync)**
- `Frame_Sync` → `Frame_IdleStep` → `MsgSys_ProcessNextMessage` (uno por turno) y `Frame_IdleWork` →
  `MsgSys_ProcessPendingMessages` (todos los que había al entrar). Están en [`idle.c`](../../src/level/idle.c).
- `MsgEvent_HasReceiver` descarta el evento si quien atiende ya no existe o ya no está registrado para el mensaje (el 0
  pasa siempre). Si sigue, `Script_Run(event)`.
- Si un fotograma deja el nivel acabado (`LVL_EXITS`, `LVL_WON`), el bucle de `main_loop.c` llama a
  `MsgSys_ProcessPendingMessages` una vez más.

**Disparadores, por fotograma**
1. `Obj_UpdateAll` ([`objects.c`](../../src/level/objects.c)): tras `Obj_Move` de un objeto con `OBJ_PLAYER` u
   `OBJ_ACTOR`, `Obj_CheckTriggers` → `Obj_FindTriggers` (solo jugador, soldado o perro).
2. `Obj_FindTriggers` recorre los volúmenes de la celda del objeto (`g_PropertySets[obj->cell]`) y prueba cada uno con
   `Trigger_Contains` (forma `EntityDef.var0`). El jugador prueba las entidades de clase 0 y las que tienen alguna lista
   para él; los demás, solo las de clase 1–6 con `onEnterOther` u `onLeaveOther`. El resultado es `Obj.triggerMask`, un
   bit por volumen.
3. `Obj_UpdateTriggers` compara con `prevCell`/`prevTriggerMask` y llama a `Trigger_OnEnter`/`Trigger_OnLeave`.
4. `Trigger_OnEnter`: jugador y clase 0 → `Entity_OnPlayerEnter` (fin de nivel, zona de flujo, escalera); jugador →
   `Trigger_SendEnterPlayer`; soldado o perro → `Trigger_SendEnterOther`. `Trigger_OnLeave` igual, con
   `Entity_OnLeave` y las listas de salida. Cada lista se manda con `Msg_Send(msg, NULL, ent, obj)`: el emisor es la
   entidad y el tercer objeto es el que entró.
5. La acción: `Player_Update` (al pulsar la acción) y `Player_OnDamage` (al subirse a un arma fija), en
   [`player.c`](../../src/level/player.c) → `Obj_NotifyTriggers` → `Trigger_SendAction` con la lista `onAction` de cada volumen en el que está.

**Mensajes con número fijo** (`MSG_*` de `level.h`): `MSG_INIT` 0, `MSG_HURT` 1, `MSG_OFFSCREEN` 2, `MSG_REMOVED` 0x1A,
`MSG_ALARM` 0x2B (`Alarm_Start` y `AnimCmd_Alarm`, con cada objeto de la entidad del punto como emisor), `MSG_TICK` 0x59 (cada 20 VSync, desde el bucle principal), y los de los recogibles
de mensaje, `MSG_PICKUP_15`…`19` (`MsgPickup_OnTouch`). El resto los eligen los guiones.

## El intérprete (`Script_Run`)

Máquina de pila. `g_ScriptSP` empieza en -1, `pc` en `event->handler - code` (posición desde el principio del guion), y
ejecuta hasta la operación 20. Los saltos van a posiciones absolutas dentro del guion. Los operandos de 2 y 4 bytes van
alineados (`AlignUp`).

| op | qué hace |
|---|---|
| 0 | nada |
| 1 | saca la cima |
| 2 | mete un valor (abajo) |
| 3 | saca la cima y la guarda en una bandera (mismo ámbito que el 2 con 0xF0–0xF3) |
| 4 | `==` (también cadenas con `strcmp` y punteros) |
| 5, 6, 7 | `&&`, `||`, `!` |
| 8–11 | `<`, `>`, `<=`, `>=`: la cima contra el de debajo (`cima op debajo`) |
| 12–15 | `+`, `-`, `*`, `/`, con el mismo orden; mezcla `T_INT`, `T_UINT` y `T_FLOAT` |
| 16 | salta (`u16`) si la cima, que saca, es 0 |
| 17 | salta (`u16`) |
| 18 | llama a `g_ScriptFuncs[byte]` |
| 19 | llama a `g_ScriptFuncs[u16]` |
| 20 | fin |
| 21 | mete 1 si la primera bandera del guion es 0 |
| 22 | pone a 1 la primera bandera del guion (con la 21, «solo la primera vez») |
| 23 | traza de un literal (`DebugPrintf`, vacía) |

Otro código imprime un aviso (`s_InvalidOpcode`) y acaba.

**Operandos de la operación 2.** Un byte dice qué se mete:
- `T_BYTE` (9): un byte. `T_INT`, `T_UINT`, `T_INT_C`, `T_INT_D`, `T_FLOAT` (0xA–0xE): 4 bytes alineados.
  `T_PTR` (0x10): la *dirección* de los 4 bytes alineados. `T_STRING` (0xF): un byte de longitud y la cadena.
- `SCOPE_FLAG`/`SCOPE_FLAG16` (0xF0, 0xF1): una bandera del objeto que atiende (`Obj.scriptBytes`) o, si atiende
  una entidad, de la suya (`EntityDef.scriptFlags`), por `Script_FlagAddr`. `SCOPE_SCRIPT_FLAG`/`16` (0xF2, 0xF3): una de las banderas del guion.
  Sigue un byte: 1–8, ese bit; 9, el byte entero; y el índice (8 o 16 bits).
- `SCOPE_TRIG` (0xF4–0xF6) y `SCOPE_OBJ` (0xFA–0xFC), más sus variantes de 16 bits: el objeto y la entidad de quien atiende, de quien
  envía o del tercero (`inl_ScopeObj`, `inl_ScopeEntity`). Siguen un byte y el índice n: con el byte `T_PTR` mete la
  entidad (`SCOPE_TRIG`) o el objeto (`SCOPE_OBJ`); con otro, la variable n de su definición (`Script_PushVar`). Las variables 0–5 y 13–18
  son de la cabecera (`var0`, `sizeX/Y/Z`, `var4`, `var5`, `script`, los bits de +0x30, `var18`). Las 19 en adelante,
  de la clase (`Script_PushVarClass1`…`6`; cada campo lleva su número en `level.h`).

Dos rarezas del original, tal como las lee el C: la rama de índice de 16 bits la decide el segundo byte, no el ámbito;
y en esa rama el índice se lee de la dirección que vale `code[pc]` (comentario de `Script_Run`). Un guion que funcione
no puede depender de ellas.

## Las instrucciones (`g_ScriptFuncs`)

Las llama la operación 18/19 con `(EventWho *who, code, script)`. Sacan sus argumentos de la pila (en la tabla, en el
orden en que salen, de la cima hacia abajo; el guion los mete al revés). Las que devuelven algo lo meten con
`g_ScriptStack[++g_ScriptSP].v.i = r`, **sin poner el tipo**: el hueco conserva el tipo que tenía.

| n | función | saca | hace |
|---|---|---|---|
| 0 | `Func_RegisterMsg` | manejador, filtro, args del filtro | `RegisterMessage` de quien atiende para el mensaje de su `HandlerRec` n |
| 1 | `Func_UnregisterMsg` | igual | `UnregisterMessage` |
| 2 | `Func_SendMsg` | mensaje | `SendMessage` con quien atiende como emisor |
| 3 | `Func_SetScriptFlags` | bits | `Obj_SetScriptFlags`: enciende `Obj.scriptFlags` (los mira `AnimTrigger`; `Obj_UpdateAll` los borra tras cada `onUpdate`) |
| 4 | `Func_Spawn` | entidad, (sin uso) | `Entity_SpawnOnce` → `Entity_Spawn` |
| 5 | `Func_DeleteObj` | objeto | `Script_DeleteObj` → `Obj_Delete` |
| 6 | `Func_Effect` | clase | `SpawnEffect`: explosiones, restos, humo y destello (clases 0–8) |
| 7 | `Func_Query` | consulta, arg, objeto | mete `RunQuery` → `g_ScriptQueries[consulta](objeto, arg)` |
| 8 | `Func_ShowText` | texto | `ShowScriptText`: `g_ScriptTexts[n]` en pantalla |
| 9 | `Func_HasTag` | etiqueta, entidad, objeto | mete `Entity_HasTag` |
| 10 | `Func_ShareTag` | grupo, entidad, objeto, entidad 2, objeto 2 | mete `Entity_ShareTag` |
| 11 | `Func_SetGoal` | entidad, objeto | `Obj_SetGoal`: destino de quien atiende (solo LEVEL) |
| 12 | `Func_SendMsgTo` | mensaje, (descarta uno), objeto | `SendMessage` solo a los registros cuya entidad es la del objeto |
| 13 | `Func_SetLevelState` | valor, clave | `Level_SetState(clave, valor)` |
| 14 | `Func_AddObjective` | id, texto | `Objective_Add` |
| 15 | `Func_RemoveObjective` | id | `Objective_Remove` |
| 16 | `Func_CompleteObjective` | id | `Objective_Complete` |
| 17 | `Func_IsObjectiveDone` | id | mete `Objective_IsDone` (1 si no existe) |
| 18 | `Func_StepTexAnim` | id | `TexAnim_Step` |
| 19 | `Func_PlaySound` | modo, banco, sonido, tono, tono al azar, volumen, volumen al azar | `ScriptSound_Play` → `Sound_Play` en el objeto; modo 3, en bucle y mete la voz |
| 20 | `Func_StopSound` | voz | `Sound_StopVoice` |
| 21 | `Func_SetTexAnimFrame` | cuadro, id | `TexAnim_SetFrame` |

**Consultas** (`g_ScriptQueries`, 171 palabras en los datos de LEVEL, solo dos no nulas): 0 `Query_IsPlayer`
(`OBJ_PLAYER`), 1 `Query_IsDead` (`OBJ_DEAD`). Las dos leen solo el objeto.

**`Level_SetState`** (`event.c`): 0, niebla (`SceneDef.fogDist`, `SetFogNear`); 1, empieza la música (`Music_Start` con
la ruta del `.vb` de la misión, o el de ambiente con `GameOpts.ambienceOnly`; durante el arranque de una vida solo la
pide); 2, `g_bPrimaryObjectivesComplete`; 3, fin de nivel ganado (`LVL_WON | LVL_QUIT`); 4, `Alarm_Start(valor)`.

**Objetivos**: tres tablas paralelas, `g_ObjectiveIds`, `g_ObjectiveTexts` (un puntero a `g_ScriptTexts[texto]`) y
`g_ObjectiveDone`, con `g_ObjectiveCount`. `InitNewLife` pone la cuenta a 0. La pausa las pinta (`main_loop.c`).

## Datos del disco

Todo viene del `.bsd` de la misión; el formato general y la reubicación están en
[`plataforma.md`, «Suposiciones de formato»](plataforma.md#suposiciones-de-formato).

- **Tabla de mensajes** (`SceneDef.msgTable`, +0x59C): `MsgTable` (`count`, una palabra sin uso, `offsets[]`) y, desde
  cada desplazamiento, un guion: `Script` (`numHandlers`, `HandlerRec[]`), banderas y código.
- **Listas de mensajes** de cada `EntityDef` (`onEnterPlayer` +0x38, `onLeavePlayer` +0x3C, `onEnterOther` +0x40,
  `onLeaveOther` +0x44, `onAction` +0x4C): desplazamientos desde la propia definición (0, ninguna) que `Entity_RelocBase`
  pasa a puntero. Formato: `s32` número y un `s32` por mensaje.
- **Etiquetas** (`EntityDef.tags`, +0x48): `s32` número y una palabra por etiqueta, ordenadas, con el grupo en los 16
  bits altos.
- **Volúmenes por celda** (`SceneDef.propertySets` → `LoadPropertySets` → `g_PropertySets`): `PropertySet`.

Los **textos** de los guiones (`g_ScriptTexts`, 294 cadenas en LEVEL y en LEVEL2P) no están en el `.bsd`: están en el
`.rodata` del overlay (el grupo `s_InShadow` de `event.c`).

## Ganchos para modificar

- **Una instrucción nueva**: `g_ScriptFuncs` tiene 22 huecos, todos ocupados (en LEVEL2P el 11 vale -1). Para añadir una
  hay que agrandar la tabla y llenarla en `MsgSys_Init`. La operación 19 admite índices de 16 bits. La función recibe
  `EventWho *` y saca lo suyo de `g_ScriptStack`.
- **Una consulta nueva**: `g_ScriptQueries` tiene sitio (solo 0 y 1 están llenas). `RunQuery` no comprueba el índice.
- **Un efecto nuevo**: un `case` en `SpawnEffect`. **Una clave de estado**: un `else if` en `Level_SetState` (dos versiones:
  LEVEL y LEVEL2P).
- **Mandar un mensaje desde código**: `Msg_Send(id, emisor, entidad, otro)` (por la cola, a los registrados) o
  `Msg_SendMessageDirectly(obj, ent, id)` (en el acto, al guion de ese destinatario).
- **Límites fijos** (ninguno se comprueba en `Script_Run`, `Objective_Add` ni `Obj_FindTriggers`):
  - registros: 1024 en `g_HandlerRegPool`; sin libres, `AllocateHandlerRegistration` avisa y devuelve NULL.
  - cola: 128 eventos (`g_EventQueue`); llena, `QueueMessage` avisa y lo pierde.
  - pila del intérprete: `g_ScriptStack` ocupa 0x200 bytes antes de `g_HandlerRegPool` en los símbolos de LEVEL y
    LEVEL2P, 64 `ScriptVal`.
  - objetivos: 10 entradas en `g_ObjectiveDone` y `g_ObjectiveTexts` (por las direcciones de los datos).
  - volúmenes por celda: `Obj.triggerMask` es de 32 bits y `Obj_FindTriggers` pone el bit con `1 << n`; más de 31 en
    una celda no caben.
  - textos en pantalla: `ShowScriptText` no añade si ya hay 50 (`g_TextCount`).
  Mover o agrandar estas reservas cambia el mapa de memoria: [`memoria.md`](memoria.md).
- **Plataforma**: la pila guarda punteros en `s32` (`.v.i`) y `HandlerReg.handler` es una dirección en un `s32`; ver
  [`plataforma.md`](plataforma.md).

## LEVEL y LEVEL2P

Los tres módulos de LEVEL2P son los de LEVEL (`#include "../level/script.c"`, `event.c`, `trigger.c`). Cambia:
- `Func_SetGoal` y `Obj_SetGoal` no existen; `g_ScriptFuncs[11]` vale -1 (un guion que la llame salta a esa dirección).
- `Level_SetState` es otra: 1 (música) y 4 (alarma) no hacen nada.
- El bucle propio de LEVEL2P ([`src/level2p/main_loop.c`](../../src/level2p/main_loop.c)) manda `MSG_TICK` igual y, al
  empezar una vida, `Msg_Initialize` a los dos jugadores.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `MsgSys_Init` | [`script.c`](../../src/level/script.c) | toma la tabla de la escena, crea los registros, vacía la cola, llena `g_ScriptFuncs` |
| `MsgSys_Shutdown` | [`script.c`](../../src/level/script.c) | olvida la tabla (no la libera) y suelta `g_pHandlerRegTable` |
| `CreateHandlerRegData` | [`script.c`](../../src/level/script.c) | reserva la tabla por mensaje y encadena los 1024 registros |
| `RegisterMessage` | [`script.c`](../../src/level/script.c) | registra objeto o entidad para un mensaje con filtro |
| `UnregisterMessage` | [`script.c`](../../src/level/script.c) | quita registros que casan con destinatario y filtro |
| `UnregisterObjectMessages` | [`script.c`](../../src/level/script.c) | manda `MSG_REMOVED` y quita todos los registros de un objeto (lo llama su `onDelete`) |
| `SendMessage` | [`script.c`](../../src/level/script.c) | aplica los filtros y encola un evento por registro |
| `Msg_Send` | [`script.c`](../../src/level/script.c) | `SendMessage` sin destinatario fijo |
| `QueueMessage` | [`script.c`](../../src/level/script.c) | copia el evento en la cola circular |
| `Msg_SendMessageDirectly` | [`script.c`](../../src/level/script.c) | ejecuta ya el manejador de un mensaje en el guion del destinatario |
| `Msg_Initialize` | [`script.c`](../../src/level/script.c) | `MSG_INIT` directo |
| `MsgSys_ProcessNextMessage` | [`script.c`](../../src/level/script.c) | ejecuta el evento de cabeza |
| `MsgSys_ProcessPendingMessages` | [`script.c`](../../src/level/script.c) | ejecuta los que había al entrar |
| `MsgEvent_HasReceiver` | [`script.c`](../../src/level/script.c) | el destinatario sigue vivo y registrado |
| `Script_FindIndex` | [`script.c`](../../src/level/script.c) | número de guion de un objeto o entidad |
| `Script_Run` | [`script.c`](../../src/level/script.c) | el intérprete |
| `Script_PushVar` | [`script.c`](../../src/level/script.c) | mete la variable n de una definición, según su clase |
| `Script_FlagAddr` | [`script.c`](../../src/level/script.c) | dirección de una bandera del objeto o de la entidad |
| `GetHandlerRec` | [`script.c`](../../src/level/script.c) | el `HandlerRec` n de un guion |
| `Func_RegisterMsg` | [`script.c`](../../src/level/script.c) | instrucción 0 (las demás, en la tabla de arriba) |
| `Level_SetState` | [`event.c`](../../src/level/event.c) | niebla, música, objetivos principales, fin de nivel, alarma |
| `SpawnEffect` | [`event.c`](../../src/level/event.c) | efectos de guion por clase |
| `ShowScriptText` | [`event.c`](../../src/level/event.c) | texto de guion en pantalla |
| `Entity_HasTag`, `Entity_ShareTag` | [`event.c`](../../src/level/event.c) | etiquetas de las entidades |
| `Objective_Add`, `Objective_Remove`, `Objective_Complete`, `Objective_IsDone` | [`event.c`](../../src/level/event.c) | lista de objetivos |
| `RunQuery` | [`event.c`](../../src/level/event.c) | consulta n de `g_ScriptQueries` |
| `Obj_SetGoal` | [`event.c`](../../src/level/event.c) | destino de un objeto desde una entidad (solo LEVEL) |
| `Obj_CheckTriggers`, `Obj_FindTriggers` | [`trigger.c`](../../src/level/trigger.c) | en qué volúmenes está el objeto |
| `Obj_UpdateTriggers` | [`trigger.c`](../../src/level/trigger.c) | entradas y salidas respecto al fotograma anterior |
| `Trigger_Contains` | [`trigger.c`](../../src/level/trigger.c) | prueba de forma (`Trigger_InSphere`, `Trigger_InCylinder`, `Trigger_InBox`) |
| `Trigger_OnEnter`, `Trigger_OnLeave` | [`trigger.c`](../../src/level/trigger.c) | reparto por clase de entidad y de objeto |
| `Obj_NotifyTriggers`, `Trigger_SendAction` | [`trigger.c`](../../src/level/trigger.c) | la lista `onAction` al pulsar la acción |
| `Scene_InitEntityScripts` | [`spawn.c`](../../src/level/spawn.c) | `MSG_INIT` a cada entidad con guion |
| `Entity_OnPlayerEnter` | [`spawn.c`](../../src/level/spawn.c) | volúmenes sin guion: fin de nivel, zona, escalera |

## Rarezas del original

Las anota el código:
- `Objective_Remove` pierde el último objetivo si no encuentra el id.
- `Obj_SetGoal` con un objeto escribe dos veces `goal` (la segunda con la mitad del giro).
- `Obj_UpdateTriggers`, con celdas distintas, solo avisa de los volúmenes que están en las dos listas o al final de una.
- `Trigger_InBox` descarta con la caja sin girar antes de mirar la girada.
- `Obj_NotifyTriggers` lee `g_PropertySets[0xFFFF]` antes de mirar si hay celda (no lo usa).

## Para saber más

- research Z4 (modelo del sistema de mensajes), Z5 (intérprete y handles), Z10–Z11 (instrucciones y consultas con
  nombre), Z14 (etiquetas), Z16 (volúmenes), AK1–AK2 (listas de `EntityDef`), BE33 (ámbitos `SCOPE_*`, `Script`),
  BU2 (relectura: `script`, filtros, `Level_SetState`, objetivos).
- [`objetos.md`](objetos.md) (entidades, handles, `Obj_UpdateAll`), [`escena.md`](escena.md) (el `.bsd` y su carga),
  [`jugador.md`](jugador.md) (la acción), [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md),
  [`plataforma.md`](plataforma.md), [`camara.md`](camara.md).
