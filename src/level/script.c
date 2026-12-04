/* Mensajes y máquina virtual de los guiones (Func_*). */
#include "game.h"

s32 CreateHandlerRegData(void);
void FreeHandlerRegistration(HandlerReg *reg);
s32 UnregisterMessage(s32 id, Obj *obj, Entity *ent, s32 type, Obj *filterObj, Entity *filterTrig, s32 filterArg);
s32 SendMessage(s32 id, Obj *obj, Entity *ent, Obj *other, Entity *ent2);
s32 QueueMessage(HandlerReg *reg, Obj *obj, Entity *ent, Obj *other, s32 msg);
s32 AlignUp(s32 val, s32 align);
/* Registro de manejador de un guion: mensaje y posición de su código. */
typedef struct HandlerRec {
    u16 msg;
    u16 pos; /* desde el principio del guion */
} HandlerRec;

/* Un guion de la tabla de mensajes: sus manejadores; detrás, las banderas (SCRIPT_FLAGS) y el código. */
typedef struct Script {
    u32 numHandlers;
    HandlerRec handlers[1];
} Script;

HandlerRec *GetHandlerRec(s32 idx, s32 code);
void Func_RegisterMsg(EventWho *who, s32 code, s32 script);
void Func_UnregisterMsg(EventWho *who, s32 code);
void Func_SendMsg(EventWho *who);
void Func_SendMsgTo(EventWho *who);
void Func_SetScriptFlags(EventWho *who);
void Func_Spawn(void);
void Func_DeleteObj(void);
void Func_Effect(EventWho *who);
void Func_PlaySound(EventWho *who);
void Func_StopSound(void);
void Func_SetLevelState(void);
void Func_Query(void);
void Func_AddObjective(void);
void Func_RemoveObjective(void);
void Func_CompleteObjective(void);
void Func_IsObjectiveDone(void);
void Func_StepTexAnim(void);
void Func_SetTexAnimFrame(void);
void Func_ShowText(EventWho *who);
void Func_HasTag(void);
void Func_ShareTag(void);
void Func_SetGoal(EventWho *who);
extern s32 g_ScriptSP;
extern MsgTable *g_pMsgTable;
extern HandlerReg **g_pHandlerRegTable;
extern HandlerReg *g_pHandlerRegFreeList;
extern s32 g_EventQueueHead;
extern s32 g_EventQueueTail;
extern ScriptVal g_ScriptStack[];
extern HandlerReg g_HandlerRegPool[];
extern MsgEvent g_EventQueue[];

/* printf de depuración, vacío. */
void DebugPrintf(char *fmt, ...) {
}

/* NULL o con OBJ_DELETED: QueueMessage no encola nada para ellos. */
s32 Obj_IsDying(Obj *obj) {
    if (obj == NULL) {
        return 1;
    }
    return obj->flags & OBJ_DELETED;
}

/* Pone el tipo y el valor de la cima de la pila del guion. */
#define SCRIPT_SET(t, x) g_ScriptStack[g_ScriptSP].type = (t); g_ScriptStack[g_ScriptSP].v.i = (x)

/* Apila el campo n de la definición de una entidad de clase 1. */
void Script_PushVarClass1(EntityDef *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->var0); break;
    case 1: SCRIPT_SET(T_INT, edef->sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->var4); break;
    case 5: SCRIPT_SET(T_INT, edef->var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->script); break;
    case 14: SCRIPT_SET(T_INT, edef->var14); break;
    case 15: SCRIPT_SET(T_INT, edef->var15); break;
    case 16: SCRIPT_SET(T_INT, edef->var16); break;
    case 17: SCRIPT_SET(T_INT, edef->respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->var18); break;
    }
}

/* Apila el campo n de la definición de una entidad de clase 2. */
void Script_PushVarClass2(EntityDefProp *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->hdr.var0); break;
    case 1: SCRIPT_SET(T_INT, edef->hdr.sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->hdr.sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->hdr.sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->hdr.var4); break;
    case 5: SCRIPT_SET(T_INT, edef->hdr.var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->hdr.script); break;
    case 14: SCRIPT_SET(T_INT, edef->hdr.var14); break;
    case 15: SCRIPT_SET(T_INT, edef->hdr.var15); break;
    case 16: SCRIPT_SET(T_INT, edef->hdr.var16); break;
    case 17: SCRIPT_SET(T_INT, edef->hdr.respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->hdr.var18); break;
    case 19: SCRIPT_SET(T_INT, edef->offscreen); break;
    case 20: SCRIPT_SET(T_INT, edef->offscreenFrames); break;
    case 21: SCRIPT_SET(T_INT, edef->x59); break;
    case 23: SCRIPT_SET(T_UINT, edef->script); break;
    case 24: SCRIPT_SET(T_INT, edef->x5A); break;
    case 25: SCRIPT_SET(T_INT, edef->x5B); break;
    case 26: SCRIPT_SET(T_INT, edef->health); break;
    case 27: SCRIPT_SET(T_UINT, edef->dropKind); break;
    case 28: SCRIPT_SET(T_INT, edef->dropAmount); break;
    }
}

/* Apila el campo n de la definición de una entidad de clase 3. */
void Script_PushVarClass3(EntityDefEnemy *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->hdr.var0); break;
    case 1: SCRIPT_SET(T_INT, edef->hdr.sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->hdr.sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->hdr.sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->hdr.var4); break;
    case 5: SCRIPT_SET(T_INT, edef->hdr.var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->hdr.script); break;
    case 14: SCRIPT_SET(T_INT, edef->hdr.var14); break;
    case 15: SCRIPT_SET(T_INT, edef->hdr.var15); break;
    case 16: SCRIPT_SET(T_INT, edef->hdr.var16); break;
    case 17: SCRIPT_SET(T_INT, edef->hdr.respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->hdr.var18); break;
    case 19: SCRIPT_SET(T_INT, edef->offscreen); break;
    case 20: SCRIPT_SET(T_INT, edef->offscreenFrames); break;
    case 21: SCRIPT_SET(T_INT, edef->x59); break;
    case 23: SCRIPT_SET(T_UINT, edef->script); break;
    case 24: SCRIPT_SET(T_INT, edef->x5F); break;
    case 25: SCRIPT_SET(T_INT, edef->x60); break;
    case 26: SCRIPT_SET(T_INT, edef->health); break;
    case 27: SCRIPT_SET(T_UINT, edef->dropKind); break;
    case 28: SCRIPT_SET(T_INT, edef->dropAmount); break;
    case 29: SCRIPT_SET(T_INT, edef->x5A); break;
    case 30: SCRIPT_SET(T_INT, edef->spread); break;
    case 31: SCRIPT_SET(T_INT, edef->aimSkill); break;
    case 32: SCRIPT_SET(T_INT, edef->damage); break;
    case 33: SCRIPT_SET(T_INT, edef->x5C); break;
    case 34: SCRIPT_SET(T_INT, edef->fov); break;
    case 35: SCRIPT_SET(T_INT, edef->x65); break;
    case 36: SCRIPT_SET(T_INT, edef->x66); break;
    case 37: SCRIPT_SET(T_INT, edef->x5D); break;
    case 38: SCRIPT_SET(T_INT, edef->detectRange); break;
    case 39: SCRIPT_SET(T_INT, edef->x6E); break;
    case 40: SCRIPT_SET(T_INT, edef->x5E); break;
    case 41: SCRIPT_SET(T_INT, edef->sightRange); break;
    }
}

/* Apila el campo n de la definición de una entidad de clase 4. */
void Script_PushVarClass4(EntityDefPickup *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->hdr.var0); break;
    case 1: SCRIPT_SET(T_INT, edef->hdr.sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->hdr.sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->hdr.sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->hdr.var4); break;
    case 5: SCRIPT_SET(T_INT, edef->hdr.var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->hdr.script); break;
    case 14: SCRIPT_SET(T_INT, edef->hdr.var14); break;
    case 15: SCRIPT_SET(T_INT, edef->hdr.var15); break;
    case 16: SCRIPT_SET(T_INT, edef->hdr.var16); break;
    case 17: SCRIPT_SET(T_INT, edef->hdr.respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->hdr.var18); break;
    case 19: SCRIPT_SET(T_INT, ((EntityDefProp *) edef)->offscreen); break;
    case 20: SCRIPT_SET(T_INT, edef->offscreenFrames); break;
    case 21: SCRIPT_SET(T_INT, edef->x59); break;
    case 22: SCRIPT_SET(T_UINT, edef->kind); break;
    case 23: SCRIPT_SET(T_UINT, edef->script); break;
    case 24: SCRIPT_SET(T_INT, edef->x5A); break;
    case 25: SCRIPT_SET(T_INT, edef->x5B); break;
    case 26: SCRIPT_SET(T_INT, edef->amount); break;
    }
}

/* Apila el campo n de la definición de una entidad de clase 5. */
void Script_PushVarClass5(EntityDef5 *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->hdr.var0); break;
    case 1: SCRIPT_SET(T_INT, edef->hdr.sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->hdr.sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->hdr.sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->hdr.var4); break;
    case 5: SCRIPT_SET(T_INT, edef->hdr.var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->hdr.script); break;
    case 14: SCRIPT_SET(T_INT, edef->hdr.var14); break;
    case 15: SCRIPT_SET(T_INT, edef->hdr.var15); break;
    case 16: SCRIPT_SET(T_INT, edef->hdr.var16); break;
    case 17: SCRIPT_SET(T_INT, edef->hdr.respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->hdr.var18); break;
    case 19: SCRIPT_SET(T_UINT, edef->x58); break;
    }
}

/* Apila el campo n de la definición de una entidad de clase 6. */
void Script_PushVarClass6(EntityDefProp *edef, s32 idx) {
    switch (idx) {
    case 0: SCRIPT_SET(T_INT, edef->hdr.var0); break;
    case 1: SCRIPT_SET(T_INT, edef->hdr.sizeX); break;
    case 2: SCRIPT_SET(T_INT, edef->hdr.sizeY); break;
    case 3: SCRIPT_SET(T_INT, edef->hdr.sizeZ); break;
    case 4: SCRIPT_SET(T_INT, edef->hdr.var4); break;
    case 5: SCRIPT_SET(T_INT, edef->hdr.var5); break;
    case 13: SCRIPT_SET(T_UINT, edef->hdr.script); break;
    case 14: SCRIPT_SET(T_INT, edef->hdr.var14); break;
    case 15: SCRIPT_SET(T_INT, edef->hdr.var15); break;
    case 16: SCRIPT_SET(T_INT, edef->hdr.var16); break;
    case 17: SCRIPT_SET(T_INT, edef->hdr.respawns); break;
    case 18: SCRIPT_SET(T_INT, edef->hdr.var18); break;
    case 19: SCRIPT_SET(T_INT, edef->offscreen); break;
    case 20: SCRIPT_SET(T_INT, edef->offscreenFrames); break;
    case 21: SCRIPT_SET(T_INT, edef->x59); break;
    case 23: SCRIPT_SET(T_UINT, edef->script); break;
    case 24: SCRIPT_SET(T_INT, edef->x5A); break;
    case 25: SCRIPT_SET(T_INT, edef->x5B); break;
    case 26: SCRIPT_SET(T_INT, edef->health); break;
    case 27: SCRIPT_SET(T_UINT, edef->dropKind); break;
    case 28: SCRIPT_SET(T_INT, edef->dropAmount); break;
    case 29: SCRIPT_SET(T_UINT, edef->x6C); break;
    }
}

/* Apila la variable n del objeto o del disparador, según su clase. */
void Script_PushVar(Obj *obj, Entity *ent, s32 idx) {
    s32 klass;
    EntityDef *edef;

    if (ent != NULL) {
        edef = ent->def;
    } else if (obj != NULL) {
        edef = obj->entity->def;
    } else {
        return;
    }
    klass = edef->klass;
    switch (klass) {
    case ECLASS_BASE:
        Script_PushVarClass1(edef, idx);
        return;
    case ECLASS_PROP:
        Script_PushVarClass2((void *) edef, idx);
        return;
    case ECLASS_ENEMY:
        Script_PushVarClass3((void *) edef, idx);
        return;
    case ECLASS_PICKUP:
        Script_PushVarClass4((void *) edef, idx);
        return;
    case ECLASS_5:
        Script_PushVarClass5((void *) edef, idx);
        return;
    case ECLASS_PROP2:
        Script_PushVarClass6((void *) edef, idx);
        break;
    }
}

/* Dirección del byte de banderas n del guion del objeto o del disparador. */
u8 *Script_FlagAddr(Obj *obj, Entity *ent, s32 idx) {
    u8 *v;

    if (ent != NULL) {
        v = ent->def->scriptFlags;
    } else if (obj != NULL) {
        v = obj->scriptBytes;
    } else {
        return NULL;
    }
    return v + idx;
}

/* Índice del guion del objeto (según su clase) o del disparador en la tabla del nivel; -1 si no tiene. */
s32 Script_FindIndex(Obj *obj, Entity *ent) {
    s32 script = -1;

    if (ent != NULL) {
        script = ent->def->script;
    } else if (obj != NULL && Handle_IsStale(&obj->handle) == 0) {
        EntityDef *edef = obj->entity->def;

        switch (edef->klass) {
        case ECLASS_ENEMY:
            script = ((EntityDefEnemy *) edef)->script;
            break;
        case ECLASS_PROP:
        case ECLASS_PICKUP:
        case ECLASS_PROP2:
            script = ((EntityDefPickup *) edef)->script;
            break;
        }
    }
    return script;
}

/* Enciende bits de Obj.scriptFlags. */
void Obj_SetScriptFlags(s32 bits, Obj *obj) {
    obj->scriptFlags = (obj->scriptFlags | bits);
}

extern void (*g_ScriptFuncs[22])();

/* Arranque del sistema de mensajes del nivel: tabla de la escena, registros, cola vacía y las instrucciones Func_ del guion. */
s32 MsgSys_Init(void) {
    g_pMsgTable = g_pScene->msgTable;
    if (CreateHandlerRegData() == 0) {
        return 0;
    }
    g_EventQueueTail = 0;
    g_EventQueueHead = 0;
    memset(g_ScriptFuncs, 0, sizeof(g_ScriptFuncs));
    /* La tabla de instrucciones del guion, por número (en LEVEL2P la 11 no existe). */
    g_ScriptFuncs[0] = Func_RegisterMsg;
    g_ScriptFuncs[1] = Func_UnregisterMsg;
    g_ScriptFuncs[2] = Func_SendMsg;
    g_ScriptFuncs[3] = Func_SetScriptFlags;
    g_ScriptFuncs[4] = Func_Spawn;
    g_ScriptFuncs[5] = Func_DeleteObj;
    g_ScriptFuncs[6] = Func_Effect;
    g_ScriptFuncs[13] = Func_SetLevelState;
    g_ScriptFuncs[14] = Func_AddObjective;
    g_ScriptFuncs[15] = Func_RemoveObjective;
    g_ScriptFuncs[16] = Func_CompleteObjective;
    g_ScriptFuncs[17] = Func_IsObjectiveDone;
    g_ScriptFuncs[7] = Func_Query;
    g_ScriptFuncs[8] = Func_ShowText;
    g_ScriptFuncs[9] = Func_HasTag;
    g_ScriptFuncs[10] = Func_ShareTag;
#ifndef LEVEL2P
    g_ScriptFuncs[11] = Func_SetGoal;
#else
    g_ScriptFuncs[11] = (void (*)()) -1;
#endif
    g_ScriptFuncs[12] = Func_SendMsgTo;
    g_ScriptFuncs[18] = Func_StepTexAnim;
    g_ScriptFuncs[21] = Func_SetTexAnimFrame;
    g_ScriptFuncs[19] = Func_PlaySound;
    g_ScriptFuncs[20] = Func_StopSound;
    g_ScriptTextY = 0x78;
    return 1;
}

/* Cierre del sistema de mensajes: olvida la tabla (no la libera), suelta los registros y vacía la cola. */
void MsgSys_Shutdown(void) {
    if (g_pMsgTable != NULL) {
        g_pMsgTable = NULL;
    }
    FreeHandlerRegData();
    g_EventQueueTail = 0;
    g_EventQueueHead = 0;
}

/* SendMessage con el último argumento a 0. */
void Msg_Send(s32 id, Obj *obj, Entity *ent, Obj *other) {
    SendMessage(id, obj, ent, other, 0);
}

/* Eventos pendientes en la cola circular de 128 (g_EventQueue). */
s32 MsgSys_PendingCount(void) {
    s32 count = g_EventQueueTail - g_EventQueueHead;

    if (count < 0) {
        count += 0x80;
    }
    return count;
}

/* Ejecuta el evento de cabeza de la cola; devuelve si la cola quedó vacía. */
s32 MsgSys_ProcessNextMessage(void) {
    if (g_EventQueueHead != g_EventQueueTail) {
        s32 next;
        s32 head;

        if (MsgEvent_HasReceiver(&g_EventQueue[g_EventQueueHead]) != 0) {
            Script_Run(&g_EventQueue[g_EventQueueHead]);
        }
        next = g_EventQueueHead + 1;
        head = 0;
        if (next < 0x80) {
            head = next;
        }
        g_EventQueueHead = head;
    }
    return g_EventQueueHead == g_EventQueueTail;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_ProcessPendingFmt);

extern char s_ProcessPendingFmt[];

/* Ejecuta los eventos que había en la cola al entrar; los que se encolen mientras tanto quedan para la siguiente pasada. */
s32 MsgSys_ProcessPendingMessages(void) {
    s32 i;
    s32 t;
    s32 n = MsgSys_PendingCount();

    for (i = 0; i < n; i = t) {
        t = i + 1;
        DebugPrintf(s_ProcessPendingFmt, t, n);
        if (MsgEvent_HasReceiver(&g_EventQueue[g_EventQueueHead]) != 0) {
            Script_Run(&g_EventQueue[g_EventQueueHead]);
        }
        g_EventQueueHead = g_EventQueueHead + 1 < 0x80 ? g_EventQueueHead + 1 : 0;
    }
    return g_EventQueueHead == g_EventQueueTail;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_SendDirectNoObj);

extern char s_SendDirectNoObj[];

/* Busca el manejador del mensaje `msg` del objeto (o del disparador) y lo ejecuta ya, sin pasar por la cola. */
void Msg_SendMessageDirectly(Obj *obj, Entity *ent, s32 msg) {
    u32 i;
    Script *t;
    s32 idx;

    if (obj == NULL && ent == NULL) {
        printf(s_SendDirectNoObj);
        return;
    }
    idx = Script_FindIndex(obj, ent);
    if (idx == -1) {
        return;
    }
    t = OFF_PTR(g_pMsgTable, *(idx + g_pMsgTable->offsets));
    i = 0;
    WHILE(i < t->numHandlers) {
        HandlerRec *r;

        r = GetHandlerRec(i, (s32) t);
        if (r->msg == msg) {
            MsgEvent ev;

            ev.handler = (s32) t + r->pos;
            Handle_Set(&ev.hObj, obj);
            ev.pTrig = ent;
            Handle_Set(&ev.hSender, NULL);
            ev.senderTrig = 0;
            Handle_Set(&ev.hOther, NULL);
            Script_Run(&ev);
            return;
        }
        i++;
    }
}

#ifdef LEVEL2P
INCLUDE_RODATA("asm/level2p/nonmatchings/script", s_MsgInitNoObj);
#endif

extern char s_MsgInitNoObj[];

/* Mensaje 0 enviado directamente a un objeto o a un disparador. */
void Msg_Initialize(Obj *obj, Entity *ent) {
    if ((obj == NULL) && (ent == 0)) {
        printf(s_MsgInitNoObj);
        return;
    }
    Msg_SendMessageDirectly(obj, ent, MSG_INIT);
}

/* 1 si el registro atiende a ese objeto o filtra por él. */
static inline s32 inl_HandlerRefersTo(HandlerReg *reg, Obj **pObj) {
    s32 hit;

    hit = 0;
    if (Handle_IsObject(&reg->hObj, pObj) != 0 || Handle_IsObject(&reg->hFilterObj, pObj) != 0) {
        hit = 1;
    }
    return hit;
}

/* Quita en todos los mensajes los registros que nombran al objeto o al disparador `trig`; antes, si el objeto es de una
   entidad de clase distinta de 0, le envía directamente MSG_REMOVED. `obj` no puede ser NULL (se lee sin mirarlo). */
void UnregisterObjectMessages(Obj *obj, Entity *trig) {
    s32 n;
    u32 i;

    /* Antes de borrarlos, el objeto de una entidad de clase distinta de 0 recibe al momento el mensaje 0x1A (el de que
       desaparece). `obj` se lee aquí sin mirar si es NULL. */
    if (obj->entity != NULL && obj->entity->def->klass != 0) {
        Msg_SendMessageDirectly(obj, 0, MSG_REMOVED);
    }
    n = 0;
    if (g_pMsgTable != NULL) {
        n = g_pMsgTable->count;
    }
    for (i = 0; ; i++) {
        HandlerReg *node;
        HandlerReg *prev = NULL;

        if (i >= n) {
            return;
        }
        node = g_pHandlerRegTable[i];
        WHILE(node != NULL) {
            if ((obj != NULL && inl_HandlerRefersTo(node, &obj)) ||
                (trig != 0 && (trig == node->pTrig || trig == node->pFilterTrig))) {
                HandlerReg *reg = node;

                if (prev == NULL) {
                    g_pHandlerRegTable[i] = node->next;
                } else {
                    prev->next = node->next;
                }
                node = node->next;
                FreeHandlerRegistration(reg);
            } else {
                prev = node;
                node = node->next;
            }
        }
    }
}

#ifndef LEVEL2P
INCLUDE_RODATA("asm/level/nonmatchings/script", s_MsgInitNoObj);
#endif

INCLUDE_RODATA("asm/level/nonmatchings/script", s_HandlerRegNoMemory);

extern char s_HandlerRegNoMemory[];

/* Reserva g_pHandlerRegTable (una lista de registros por mensaje) y encadena los 1024 registros libres. */
s32 CreateHandlerRegData(void) {
    u32 i;
    HandlerReg **mem;
    u32 n = 0;

    if (g_pMsgTable != NULL) {
        n = g_pMsgTable->count;
    }
    FreeHandlerRegData();
    g_pHandlerRegTable = mem = malloc(n * 4);
    if (mem == NULL) {
        printf(s_HandlerRegNoMemory);
        return 0;
    }
    for (i = 0; i < n; i++) {
        mem[i] = NULL;
    }
    g_pHandlerRegFreeList = g_HandlerRegPool;
    for (i = 0; i < 0x3FF; i++) {
        g_HandlerRegPool[i].next = &g_HandlerRegPool[i + 1];
    }
    g_HandlerRegPool[0x3FF].next = NULL;
    return 1;
}

/* Libera g_pHandlerRegTable. */
void FreeHandlerRegData(void) {
    if (g_pHandlerRegTable != NULL) {
        free(g_pHandlerRegTable);
        g_pHandlerRegTable = NULL;
    }
}

extern char s_HandlerRegNoFree;

/* Saca un registro limpio de la lista de libres; NULL y aviso si no queda ninguno. */
HandlerReg *AllocateHandlerRegistration(void) {
    HandlerReg *reg = NULL;

    if (g_pHandlerRegFreeList != NULL) {
        reg = g_pHandlerRegFreeList;
        g_pHandlerRegFreeList = reg->next;
        Handle_Set(&reg->hObj, 0);
        reg->pTrig = 0;
        reg->filterType = 0;
        Handle_Set(&reg->hFilterObj, 0);
        reg->pFilterTrig = 0;
        reg->filterArg = -1;
        reg->handler = 0;
        reg->script = -1;
        reg->next = NULL;
    } else {
        printf(&s_HandlerRegNoFree);
    }
    return reg;
}

/* Devuelve un registro a la lista de libres. */
void FreeHandlerRegistration(HandlerReg *reg) {
    void *handlerRegFreeList = g_pHandlerRegFreeList;

    g_pHandlerRegFreeList = reg;
    reg->next = handlerRegFreeList;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_HandlerRegNoFree);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_RegisterInvalidId);

extern char s_RegisterInvalidId[];

INCLUDE_RODATA("asm/level/nonmatchings/script", s_RegisterBadFilter);

extern char s_RegisterBadFilter[];

INCLUDE_RODATA("asm/level/nonmatchings/script", s_RegisterNoHandler);

extern char s_RegisterNoHandler[];

/* Apunta el objeto obj (o el disparador ent) al mensaje msg con un filtro; no duplica un registro igual. */
s32 RegisterMessage(s32 msg, Obj *obj, Entity *ent, s32 type, Obj *filterObj, Entity *filterTrig, s32 filterArg,
                    s32 handler, s32 script) {
    HandlerReg *reg;
    s32 bad;

    /* Sin tabla de mensajes, ningún identificador no negativo vale. */
    if (g_pMsgTable != NULL) {
        bad = msg >= g_pMsgTable->count;
    } else {
        bad = msg >= 0;
    }
    if (bad) {
        printf(s_RegisterInvalidId, msg);
        return 0;
    }
    /* Sin filtro, se quitan los registros previos del mismo destinatario; con filtro, uno igual ya registrado basta,
       y uno sin filtro se reutiliza. */
    if (type == 0) {
        UnregisterMessage(msg, obj, ent, 0, 0, 0, 0);
    } else {
        reg = g_pHandlerRegTable[msg];
        WHILE(reg != NULL) {
            if ((obj != NULL && Handle_IsObject(&reg->hObj, &obj) != 0) || (ent != 0 && ent == reg->pTrig)) {
                if (reg->filterType == 0) {
                    goto fill;
                }
                if (reg->filterType == type) {
                    switch (type) {
                    case FILTER_NONE:
                        break;
                    case FILTER_VAR5:
                    case FILTER_TAG:
                        if (reg->filterArg == filterArg) {
                            return 1;
                        }
                        break;
                    case FILTER_WHO:
                    case FILTER_VAR5B:
                        if ((filterObj != 0 && Handle_IsObject(&reg->hFilterObj, &filterObj) != 0) ||
                            (filterTrig != 0 && filterTrig == reg->pFilterTrig)) {
                            return 1;
                        }
                        break;
                    case FILTER_SHARED_TAG:
                        if (reg->filterArg == filterArg &&
                            ((filterObj != 0 && Handle_IsObject(&reg->hFilterObj, &filterObj) != 0) ||
                             (filterTrig != 0 && filterTrig == reg->pFilterTrig))) {
                            return 1;
                        }
                        break;
                    default:
                        printf(s_RegisterBadFilter, type);
                        return 0;
                    }
                }
            }
            reg = reg->next;
        }
    }
    /* Registro nuevo, al principio de la lista del mensaje. */
    reg = AllocateHandlerRegistration();
    if (reg != NULL) {
        Handle_Set(&reg->hObj, obj);
        reg->pTrig = ent;
        reg->filterType = type;
        Handle_Set(&reg->hFilterObj, filterObj);
        reg->pFilterTrig = filterTrig;
        reg->filterArg = filterArg;
        reg->handler = handler;
        reg->script = script;
        reg->next = g_pHandlerRegTable[msg];
        g_pHandlerRegTable[msg] = reg;
        return 1;
    fill:
        reg->filterType = type;
        Handle_Set(&reg->hFilterObj, filterObj);
        reg->pFilterTrig = filterTrig;
        reg->filterArg = filterArg;
        reg->handler = handler;
        reg->script = script;
        return 1;
    }
    printf(s_RegisterNoHandler);
    return 0;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_UnregisterInvalidId);

extern char s_UnregisterInvalidId[];

INCLUDE_RODATA("asm/level/nonmatchings/script", s_UnregisterBadFilter);

extern char s_UnregisterBadFilter[];

/* Quita los registros del mensaje id que casan con el objeto o disparador y con el filtro; devuelve si quitó alguno. */
s32 UnregisterMessage(s32 id, Obj *obj, Entity *ent, s32 type, Obj *filterObj, Entity *filterTrig, s32 filterArg) {
    s32 found;
    HandlerReg *prev;
    HandlerReg *reg;
    s32 bad = id >= (g_pMsgTable != NULL ? g_pMsgTable->count : 0);

    if (bad) {
        printf(s_UnregisterInvalidId, id);
        return 0;
    }
    found = 0;
    prev = NULL;
    reg = g_pHandlerRegTable[id];
    WHILE(reg != NULL) {
        HandlerReg *next;
        s32 m;

        next = reg->next;
        m = 0;
        /* Casa si es del mismo destinatario y, con filtro, del mismo tipo y argumentos (sin filtro, todos los
           suyos). */
        if ((obj != 0 && Handle_IsObject(&reg->hObj, &obj) != 0) || (ent != 0 && ent == reg->pTrig)) {
            if (type == 0) {
                m = 1;
            } else if (reg->filterType == type) {
                switch (type) {
                case FILTER_NONE:
                    break;
                case FILTER_VAR5:
                case FILTER_TAG:
                    if (reg->filterArg == filterArg) {
                        m = 1;
                    }
                    break;
                case FILTER_WHO:
                case FILTER_VAR5B:
                    if ((filterObj != 0 && Handle_IsObject(&reg->hFilterObj, &filterObj) != 0) ||
                        (filterTrig != 0 && filterTrig == reg->pFilterTrig)) {
                        m = 1;
                    }
                    break;
                case FILTER_SHARED_TAG:
                    if (reg->filterArg == filterArg) {
                        if ((filterObj != 0 && Handle_IsObject(&reg->hFilterObj, &filterObj) != 0) ||
                            (filterTrig != 0 && filterTrig == reg->pFilterTrig)) {
                            m = 1;
                        }
                    }
                    break;
                default:
                    printf(s_UnregisterBadFilter, type);
                    return 0;
                }
            }
        }
        /* Se quita; si se dio un objeto o disparador de filtro, solo el primero. */
        if (m) {
            found = 1;
            if (prev == NULL) {
                g_pHandlerRegTable[id] = next;
            } else {
                prev->next = next;
            }
            FreeHandlerRegistration(reg);
            if (filterObj != 0 || filterTrig != 0) {
                return found;
            }
            reg = next;
        } else {
            prev = reg;
            reg = next;
        }
    }
    return found;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_SendInvalidId);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_SendBadFilter);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_SendQueueFmt);

extern char s_SendInvalidId[];
extern char s_SendBadFilter[];
extern char s_SendQueueFmt[];

/* Recorre los registros del mensaje y encola un evento por cada uno cuyo filtro acepta al emisor. */
s32 SendMessage(s32 id, Obj *obj, Entity *ent, Obj *other, Entity *ent2) {
    HandlerReg *reg;
    Entity *v;
    s32 bad;

    if (g_pMsgTable != NULL) {
        bad = id >= g_pMsgTable->count;
    } else {
        bad = id >= 0;
    }
    if (bad) {
        printf(s_SendInvalidId, id);
        return 0;
    }
    reg = g_pHandlerRegTable[id];
    WHILE(reg != NULL) {
        s32 hit;

        hit = 0;
        /* El filtro del registro decide si el emisor le interesa: siempre, por etiqueta, por quién es, por la
           variable 5 de su entidad o por compartir etiqueta con el objeto del filtro. */
        switch (reg->filterType) {
        case FILTER_NONE:
            hit = 1;
            break;
        case FILTER_TAG:
            hit = Entity_HasTag(obj, ent, reg->filterArg) != 0;
            break;
        case FILTER_WHO:
            if ((obj != NULL && Handle_IsObject(&reg->hFilterObj, &obj) != 0) ||
                (ent != 0 && ent == reg->pFilterTrig)) {
                hit = 1;
            }
            break;
        case FILTER_VAR5:
        case FILTER_VAR5B:
            v = ent != 0 ? ent : obj->entity;
            if (v != 0 && reg->filterArg == v->def->var5) {
                hit = 1;
            }
            break;
        case FILTER_SHARED_TAG:
            hit = Entity_ShareTag(obj, ent, inl_ObjFromHandle(reg->hFilterObj), reg->pFilterTrig, reg->filterArg) != 0;
            break;
        default:
            printf(s_SendBadFilter, reg->filterType);
            return 0;
        }
        /* Se encola si acepta y, con destinatario dado, solo para él. */
        if (hit != 0 && (ent2 == 0 || ent2 == reg->pTrig)) {
            DebugPrintf(s_SendQueueFmt, 0);
            QueueMessage(reg, obj, ent, other, id);
        }
        reg = reg->next;
    }
    return 1;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_EventQueueFull);

extern char s_EventQueueFull[];

/* Mete en g_EventQueue el evento de un registro: manejador, objeto, disparador, emisor y mensaje. */
s32 QueueMessage(HandlerReg *reg, Obj *obj, Entity *ent, Obj *other, s32 msg) {
    s32 dying;

    /* Cola circular de 128: llena si la cola alcanzaría la cabeza. */
    if (g_EventQueueTail + 1 < 0x80 ? g_EventQueueHead == g_EventQueueTail + 1 : g_EventQueueHead == 0) {
        printf(s_EventQueueFull);
        return 0;
    }
    /* Al destinatario que muere no se le encola; el emisor y el otro objeto que mueren pasan como ninguno. */
    dying = 0;
    if (inl_ObjFromHandle(reg->hObj) != NULL && Obj_IsDying(inl_ObjFromHandle(reg->hObj))) {
        dying = 1;
    }
    if (dying == 0) {
        if (obj != NULL && Obj_IsDying(obj)) {
            obj = NULL;
        }
        if (other != NULL && Obj_IsDying(other)) {
            other = NULL;
        }
        g_EventQueue[g_EventQueueTail].handler = reg->handler;
        g_EventQueue[g_EventQueueTail].hObj = reg->hObj;
        g_EventQueue[g_EventQueueTail].pTrig = reg->pTrig;
        Handle_Set(&g_EventQueue[g_EventQueueTail].hSender, obj);
        g_EventQueue[g_EventQueueTail].senderTrig = ent;
        Handle_Set(&g_EventQueue[g_EventQueueTail].hOther, other);
        g_EventQueue[g_EventQueueTail].script = reg->script;
        g_EventQueue[g_EventQueueTail].msg = msg;
        g_EventQueueTail = g_EventQueueTail + 1 < 0x80 ? g_EventQueueTail + 1 : 0;
    }
    return 1;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_FmtD);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_InvalidDataType);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_JzTraceFmt);
INCLUDE_RODATA("asm/level/nonmatchings/script", s_InvalidOpcode);

/* Una instrucción Func_ tal como la llama el intérprete (cada una declara solo los argumentos que usa). */
typedef s32 (*ScriptFunc)(EventWho *who, u8 *code, s32 script);
extern char s_FmtD[];
extern char s_InvalidDataType[];
extern char s_JzTraceFmt[];
extern char s_InvalidOpcode[];

/* Los tipos de los dos operandos de una operación en un u16: el de la cima (byte alto) y el de debajo. */
#define SCRIPT_TYPES(top, under) ((top) << 8 | (under))

/* Elemento n de la pila contando desde la cima. */
static __inline__ ScriptVal *inl_ScriptPeek(s32 n) {
    return &g_ScriptStack[g_ScriptSP - n];
}

/* Objeto de una variable de guion según su ámbito: 0 el que atiende, 1 el emisor, 2 el tercero; con 3 y 4 no hay. */
static __inline__ Obj *inl_ScopeObj(EventWho *who, s32 scope) {
    Obj *obj = NULL;

    switch (scope) {
    case 0:
        obj = inl_ObjFromHandle(who->hObj);
        break;
    case 1:
        obj = inl_ObjFromHandle(who->hSender);
        break;
    case 2:
        obj = inl_ObjFromHandle(who->hOther);
        break;
    case 3:
    case 4:
        break;
    }
    return obj;
}

/* Disparador de una variable de guion: ámbito 3, el que atiende; 4, el emisor. */
static __inline__ Entity *inl_ScopeEntity(EventWho *who, s32 scope) {
    Entity *ent = NULL;

    switch (scope) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        ent = who->pTrig;
        break;
    case 4:
        ent = who->senderTrig;
        break;
    }
    return ent;
}

/* Compara la cima con el de debajo y deja en su lugar el resultado (1 o 0). */
#define SCRIPT_COMPARE(op)                                                                          \
    types[0] = inl_ScriptPeek(1)->type;                                                             \
    types[1] = inl_ScriptPeek(0)->type;                                                             \
    r = 0;                                                                                          \
    switch (*pair) {                                                                                \
    case SCRIPT_TYPES(T_INT, T_INT):                                                                \
    case SCRIPT_TYPES(T_INT, T_UINT):                                                               \
    case SCRIPT_TYPES(T_UINT, T_INT):                                                               \
        r = inl_ScriptPeek(0)->v.i op inl_ScriptPeek(1)->v.i;                                       \
        break;                                                                                      \
    case SCRIPT_TYPES(T_INT, T_FLOAT):                                                              \
        r = (float) inl_ScriptPeek(0)->v.i op inl_ScriptPeek(1)->v.f;                               \
        break;                                                                                      \
    case SCRIPT_TYPES(T_UINT, T_UINT):                                                              \
        r = inl_ScriptPeek(0)->v.u op inl_ScriptPeek(1)->v.u;                                       \
        break;                                                                                      \
    case SCRIPT_TYPES(T_UINT, T_FLOAT):                                                             \
        if ((float) inl_ScriptPeek(0)->v.u op inl_ScriptPeek(1)->v.f) {                             \
            r = 1;                                                                                  \
        }                                                                                           \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_INT):                                                              \
        r = inl_ScriptPeek(0)->v.f op (float) inl_ScriptPeek(1)->v.i;                               \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_UINT):                                                             \
        if (inl_ScriptPeek(0)->v.f op (float) inl_ScriptPeek(1)->v.u) {                             \
            r = 1;                                                                                  \
        }                                                                                           \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_FLOAT):                                                            \
        r = inl_ScriptPeek(0)->v.f op inl_ScriptPeek(1)->v.f;                                       \
        break;                                                                                      \
    }                                                                                               \
    g_ScriptSP--;                                                                                   \
    inl_ScriptPeek(0)->type = T_UINT;                                                               \
    inl_ScriptPeek(0)->v.i = r;

/* Opera la cima con el de debajo y deja en su lugar el resultado. */
#define SCRIPT_ARITH(op)                                                                            \
    types[0] = inl_ScriptPeek(1)->type;                                                             \
    types[1] = inl_ScriptPeek(0)->type;                                                             \
    switch (*pair) {                                                                                \
    case SCRIPT_TYPES(T_INT, T_INT):                                                                \
    case SCRIPT_TYPES(T_INT, T_UINT):                                                               \
    case SCRIPT_TYPES(T_UINT, T_INT):                                                               \
        res.type = T_INT;                                                                           \
        res.v.i = inl_ScriptPeek(0)->v.i op inl_ScriptPeek(1)->v.i;                                 \
        break;                                                                                      \
    case SCRIPT_TYPES(T_INT, T_FLOAT):                                                              \
        res.type = T_FLOAT;                                                                         \
        res.v.f = (float) inl_ScriptPeek(0)->v.i op inl_ScriptPeek(1)->v.f;                         \
        break;                                                                                      \
    case SCRIPT_TYPES(T_UINT, T_UINT):                                                              \
        res.type = T_UINT;                                                                          \
        res.v.u = inl_ScriptPeek(0)->v.u op inl_ScriptPeek(1)->v.u;                                 \
        break;                                                                                      \
    case SCRIPT_TYPES(T_UINT, T_FLOAT):                                                             \
        res.type = T_FLOAT;                                                                         \
        f = inl_ScriptPeek(0)->v.u;                                                                 \
        res.v.f = f op inl_ScriptPeek(1)->v.f;                                                      \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_INT):                                                              \
        res.type = T_FLOAT;                                                                         \
        res.v.f = inl_ScriptPeek(0)->v.f op (float) inl_ScriptPeek(1)->v.i;                         \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_UINT):                                                             \
        res.type = T_FLOAT;                                                                         \
        res.v.f = inl_ScriptPeek(0)->v.f op (float) inl_ScriptPeek(1)->v.u;                         \
        break;                                                                                      \
    case SCRIPT_TYPES(T_FLOAT, T_FLOAT):                                                            \
        res.type = T_FLOAT;                                                                         \
        res.v.f = inl_ScriptPeek(0)->v.f op inl_ScriptPeek(1)->v.f;                                 \
        break;                                                                                      \
    }                                                                                               \
    g_ScriptSP--;                                                                                   \
    *inl_ScriptPeek(0) = res;

/* Ámbitos de un operando del guion (SCOPE_*16: el índice que sigue es de 16 bits). Las banderas son del objeto o del
   disparador que ejecuta el guion, o del propio guion. TRIG y OBJ son tres cada uno: quien recibe el mensaje, quien lo envía y el otro. */
#define SCOPE_FLAG          0xF0
#define SCOPE_FLAG16        0xF1
#define SCOPE_SCRIPT_FLAG   0xF2
#define SCOPE_SCRIPT_FLAG16 0xF3
#define SCOPE_TRIG          0xF4
#define SCOPE_TRIG16        0xF7
#define SCOPE_OBJ           0xFA
#define SCOPE_OBJ16         0xFD
#define IN_RANGE(x, lo, n)  ((u32) ((x) - (lo)) < (n))

/* El EventWho que lleva dentro un evento. */
#define EVENT_WHO(event) ((EventWho *) &(event)->hObj)

/* Banderas de un guion: detrás de su número de manejadores y de los registros (4 bytes cada uno). */
#define SCRIPT_FLAGS(code) (&(code)[*(s32 *) (code) * 4 + 4])

/* Intérprete de guiones: máquina de pila que ejecuta el manejador del evento (código en la tabla del nivel) hasta su fin;
   las llamadas a instrucciones van por g_ScriptFuncs. Los índices de 16 bits de variables y banderas (operación 2) y de
   banderas (3) leen mal el suyo (`code[pc]` como puntero), y el literal de 4 bytes de la traza (23) lee solo un byte. */
void Script_Run(MsgEvent *event) {
    ScriptVal res;
    u8 types[2];
    u8 *code;
    s32 pc;
    float f;
    s32 arg;
    s32 r;
    u16 *pair = (u16 *) types;
    s32 script = Script_FindIndex(inl_ObjFromHandle(event->hObj), event->pTrig);

    if (script == -1) {
        return;
    }
    g_ScriptSP = -1;
    code = OFF_PTR(g_pMsgTable, *(script + g_pMsgTable->offsets));
    pc = (u8 *) event->handler - code;
    while (1) {
        s32 op = code[pc++];

        switch (op) {
        case 0: /* nada */
            break;
        case 1: /* saca la cima */
            if (g_ScriptSP >= 0) {
                g_ScriptSP--;
            }
            break;
        case 4: /* == */
            types[0] = inl_ScriptPeek(1)->type;
            types[1] = inl_ScriptPeek(0)->type;
            r = 0;
            switch (*pair) {
            case SCRIPT_TYPES(T_INT, T_INT):
            case SCRIPT_TYPES(T_INT, T_UINT):
            case SCRIPT_TYPES(T_UINT, T_INT):
                r = inl_ScriptPeek(0)->v.i == inl_ScriptPeek(1)->v.i;
                break;
            case SCRIPT_TYPES(T_INT, T_FLOAT):
                r = (float) inl_ScriptPeek(0)->v.i == inl_ScriptPeek(1)->v.f;
                break;
            case SCRIPT_TYPES(T_UINT, T_FLOAT):
                if ((float) inl_ScriptPeek(0)->v.u == inl_ScriptPeek(1)->v.f) {
                    r = 1;
                }
                break;
            case SCRIPT_TYPES(T_FLOAT, T_INT):
                r = inl_ScriptPeek(0)->v.f == (float) inl_ScriptPeek(1)->v.i;
                break;
            case SCRIPT_TYPES(T_FLOAT, T_UINT):
                if (inl_ScriptPeek(0)->v.f == (float) inl_ScriptPeek(1)->v.u) {
                    r = 1;
                }
                break;
            case SCRIPT_TYPES(T_FLOAT, T_FLOAT):
                r = inl_ScriptPeek(0)->v.f == inl_ScriptPeek(1)->v.f;
                break;
            case SCRIPT_TYPES(T_STRING, T_STRING):
                r = strcmp(inl_ScriptPeek(0)->v.s, inl_ScriptPeek(1)->v.s) == 0;
                break;
            case SCRIPT_TYPES(T_PTR, T_PTR):
                r = inl_ScriptPeek(0)->v.p == inl_ScriptPeek(1)->v.p;
                break;
            case SCRIPT_TYPES(T_UINT, T_UINT):
                r = inl_ScriptPeek(0)->v.u == inl_ScriptPeek(1)->v.u;
                break;
            }
            g_ScriptSP--;
            inl_ScriptPeek(0)->type = T_UINT;
            inl_ScriptPeek(0)->v.i = r;
            break;
        case 5: /* && */
            g_ScriptSP--;
            inl_ScriptPeek(0)->type = T_UINT;
            inl_ScriptPeek(0)->v.i = inl_ScriptPeek(0)->v.i && inl_ScriptPeek(-1)->v.i;
            break;
        case 6: /* || */
            g_ScriptSP--;
            inl_ScriptPeek(0)->type = T_UINT;
            inl_ScriptPeek(0)->v.i = inl_ScriptPeek(0)->v.i || inl_ScriptPeek(-1)->v.i;
            break;
        case 7: /* ! */
            inl_ScriptPeek(0)->type = T_UINT;
            inl_ScriptPeek(0)->v.i = !inl_ScriptPeek(0)->v.i;
            break;
        case 8:
            SCRIPT_COMPARE(<);
            break;
        case 9:
            SCRIPT_COMPARE(>);
            break;
        case 10:
            SCRIPT_COMPARE(<=);
            break;
        case 11:
            SCRIPT_COMPARE(>=);
            break;
        case 12:
            SCRIPT_ARITH(+);
            break;
        case 13:
            SCRIPT_ARITH(-);
            break;
        case 14:
            SCRIPT_ARITH(*);
            break;
        case 15:
            SCRIPT_ARITH(/);
            break;
        case 2: /* mete una variable (0xF4–0xFF), una bandera (0xF0–0xF3) o un literal */
            {
                s32 scope;

                g_ScriptSP++;
                arg = code[pc++];
                if (IN_RANGE(arg, SCOPE_TRIG, 12)) {
                    Obj *obj;
                    Entity *ent;
                    s32 idx;

                    scope = arg;
                    arg = code[pc++];
                    ent = NULL;
                    /* El camino de 16 bits se elige por el segundo byte (arg contra SCOPE_TRIG16/SCOPE_OBJ16), no por
                       el ámbito del primero, y arg se compara después con T_PTR; en ese camino al ámbito se le resta
                       SCOPE_OBJ16/SCOPE_TRIG16 (con un primer byte de 8 bits, el índice sale negativo). */
                    if (IN_RANGE(arg, SCOPE_TRIG16, 3) || IN_RANGE(arg, SCOPE_OBJ16, 3)) {
                        pc = AlignUp(pc, 2);
                        pair = (u16 *) (s32) code[pc];
                        idx = *pair;
                        pc += 2;
                        if (IN_RANGE(scope, SCOPE_OBJ, 6)) {
                            obj = inl_ScopeObj(EVENT_WHO(event), scope - SCOPE_OBJ16);
                            if (scope != SCOPE_OBJ16 + 2) {
                                ent = inl_ScopeEntity(EVENT_WHO(event), scope - SCOPE_OBJ16 + 3);
                            }
                        } else {
                            obj = inl_ScopeObj(EVENT_WHO(event), scope - SCOPE_TRIG16);
                            if (scope != SCOPE_TRIG16 + 2) {
                                ent = inl_ScopeEntity(EVENT_WHO(event), scope - SCOPE_TRIG16 + 3);
                            }
                        }
                    } else {
                        idx = code[pc++];
                        if (IN_RANGE(scope, SCOPE_OBJ, 6)) {
                            obj = inl_ScopeObj(EVENT_WHO(event), scope - SCOPE_OBJ);
                            if (scope != SCOPE_OBJ + 2) {
                                ent = inl_ScopeEntity(EVENT_WHO(event), scope - SCOPE_OBJ + 3);
                            }
                        } else {
                            obj = inl_ScopeObj(EVENT_WHO(event), scope - SCOPE_TRIG);
                            if (scope != SCOPE_TRIG + 2) {
                                ent = inl_ScopeEntity(EVENT_WHO(event), scope - SCOPE_TRIG + 3);
                            }
                        }
                    }
                    if (arg == T_PTR) { /* el propio objeto o disparador */
                        inl_ScriptPeek(0)->type = arg;
                        if (!IN_RANGE(scope, SCOPE_OBJ, 6)) {
                            inl_ScriptPeek(0)->v.p = (u8 *) ent;
                        } else {
                            inl_ScriptPeek(0)->v.p = (u8 *) obj;
                        }
                    } else {
                        Script_PushVar(obj, ent, idx);
                    }
                } else if (IN_RANGE(arg, SCOPE_FLAG, 4)) {
                    Obj *obj;
                    Entity *ent;
                    s32 idx;
                    u8 *addr;

                    scope = arg;
                    arg = code[pc++];
                    obj = inl_ObjFromHandle(event->hObj);
                    ent = event->pTrig;
                    if (scope == SCOPE_FLAG16 || scope == SCOPE_SCRIPT_FLAG16) {
                        pc = AlignUp(pc, 2);
                        pair = (u16 *) (s32) code[pc];
                        idx = *pair;
                        pc += 2;
                    } else {
                        idx = code[pc++];
                    }
                    if (IN_RANGE(scope, SCOPE_FLAG, 2)) {
                        addr = Script_FlagAddr(obj, ent, idx);
                    } else {
                        addr = SCRIPT_FLAGS(code) + idx;
                    }
                    if (arg != 0) { /* 1–8, un bit; 9, el byte */
                        if (arg >= 9) {
                            if (arg == 9) {
                                inl_ScriptPeek(0)->type = T_UINT;
                                inl_ScriptPeek(0)->v.i = *addr;
                            }
                        } else {
                            inl_ScriptPeek(0)->type = T_UINT;
                            inl_ScriptPeek(0)->v.i = (*addr >> (arg - 1)) & 1;
                        }
                    }
                } else {
                    switch (arg) {
                case T_BYTE: {
                            u8 *q = &code[pc];

                            DebugPrintf(s_FmtD, *q);
                            inl_ScriptPeek(0)->type = T_UINT;
                            pc++;
                            inl_ScriptPeek(0)->v.i = *q;
                            break;
                        }
                case T_INT:
                        inl_ScriptPeek(0)->type = T_INT;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.i = *(s32 *) &code[pc];
                        pc += 4;
                        break;
                case T_UINT:
                        inl_ScriptPeek(0)->type = T_UINT;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.u = *(u32 *) &code[pc];
                        pc += 4;
                        break;
                case T_INT_C:
                        inl_ScriptPeek(0)->type = T_INT_C;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.i = *(s32 *) &code[pc];
                        pc += 4;
                        break;
                case T_INT_D:
                        inl_ScriptPeek(0)->type = T_INT_D;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.i = *(s32 *) &code[pc];
                        pc += 4;
                        break;
                case T_FLOAT:
                        inl_ScriptPeek(0)->type = T_FLOAT;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.f = *(float *) &code[pc];
                        pc += 4;
                        break;
                case T_PTR:
                        inl_ScriptPeek(0)->type = T_PTR;
                        pc = AlignUp(pc, 4);
                        inl_ScriptPeek(0)->v.p = &code[pc];
                        pc += 4;
                        break;
                case T_STRING: {
                            u8 *q = &code[pc++];
                            s32 len;

                            inl_ScriptPeek(0)->type = T_STRING;
                            len = *q;
                            inl_ScriptPeek(0)->v.p = &code[pc];
                            pc += len + 1;
                            break;
                        }
                default:
                        return;
                    }
                }
                break;
            }
        case 3: /* saca la cima y la guarda en una bandera */
            {
                s32 scope = code[pc++];

                if (IN_RANGE(scope, SCOPE_FLAG, 4)) {
                    Obj *obj;
                    Entity *ent;
                    s32 idx;
                    u8 *addr;

                    arg = code[pc++];
                    obj = inl_ObjFromHandle(event->hObj);
                    ent = event->pTrig;
                    if (scope == SCOPE_FLAG16 || scope == SCOPE_SCRIPT_FLAG16) {
                        pc = AlignUp(pc, 2);
                        pair = (u16 *) (s32) code[pc];
                        idx = *pair;
                        pc += 2;
                    } else {
                        idx = code[pc++];
                    }
                    if (IN_RANGE(scope, SCOPE_FLAG, 2)) {
                        addr = Script_FlagAddr(obj, ent, idx);
                    } else {
                        addr = SCRIPT_FLAGS(code) + idx;
                    }
                    if (arg != 0) {
                        if (arg >= 9) {
                            if (arg == 9) {
                                switch (inl_ScriptPeek(0)->type) {
                            case T_INT:
                            case T_UINT:
                                    *addr = inl_ScriptPeek(0)->v.i;
                                    break;
                            case T_FLOAT:
                                    *addr = inl_ScriptPeek(0)->v.f;
                                    break;
                                }
                            }
                        } else if (inl_ScriptPeek(0)->v.i != 0) {
                            *addr |= 1 << (arg - 1);
                        } else {
                            *addr &= ~(1 << (arg - 1));
                        }
                    }
                }
                g_ScriptSP--;
                break;
            }
        case 23: /* traza de un literal */
            {
                s32 x;

                arg = code[pc++];
                switch (arg) {
            case T_BYTE:
                    x = code[pc++];
                    break;
            case T_INT:
            case T_UINT:
                    pc = AlignUp(pc, 4);
                    x = code[pc];
                    pc += 4;
                    break;
            default:
                    printf(s_InvalidDataType, arg);
                    return;
                }
                DebugPrintf(s_FmtD, x);
                break;
            }
        case 18: /* llamada (índice de 8 bits) */
            ((ScriptFunc) g_ScriptFuncs[code[pc++]])(EVENT_WHO(event), code, script);
            break;
        case 19: /* llamada (índice de 16 bits) */
            pc = AlignUp(pc, 2);
            ((ScriptFunc) g_ScriptFuncs[*(u16 *) &code[pc]])(EVENT_WHO(event), code, script);
            pc += 2;
            break;
        case 16: /* salta si la cima es 0 */
            {
                u8 *q;

                pc = AlignUp(pc, 2);
                q = &code[pc];
                DebugPrintf(s_JzTraceFmt, *(u16 *) q, inl_ScriptPeek(0)->v.i);
                g_ScriptSP--;
                if (inl_ScriptPeek(-1)->v.i == 0) {
                    pc = *(u16 *) q;
                } else {
                    pc += 2;
                }
                break;
            }
        case 17: /* salta */
            {
                u8 *q = &code[AlignUp(pc, 2)];

                DebugPrintf(s_FmtD, *(u16 *) q);
                pc = *(u16 *) q;
                break;
            }
        case 20: /* fin */
            return;
        case 21: /* mete 1 si la primera bandera del guion está a 0 */
            g_ScriptSP++;
            inl_ScriptPeek(0)->type = T_UINT;
            inl_ScriptPeek(0)->v.i = SCRIPT_FLAGS(code)[0] == 0;
            break;
        case 22: /* y la pone a 1 */
            SCRIPT_FLAGS(code)[0] = 1;
            break;
        default:
            printf(s_InvalidOpcode, op);
            return;
        }
    }
}

/* Redondea `val` hacia arriba al múltiplo de `align` (potencia de 2): los operandos del guion van alineados. */
s32 AlignUp(s32 val, s32 align) {
    s32 rem;

    if (align >= 2) {
        rem = val & (align - 1);
    } else {
        rem = 0;
    }
    if (rem != 0) {
        val += align - rem;
    }
    return val;
}

INCLUDE_RODATA("asm/level/nonmatchings/script", s_HandlerRecNotFound);

extern char s_HandlerRecNotFound[];

/* Registro del manejador de mensajes `idx` en la tabla de un guion (`code`: el principio del guion, su Script). */
HandlerRec *GetHandlerRec(s32 idx, s32 code) {
    Script *t = (Script *) code;

    if (idx < t->numHandlers) {
        HandlerRec *rec = t->handlers;

        return &rec[idx];
    }
    printf(s_HandlerRecNotFound, idx);
    return NULL;
}

extern char s_FuncRegisterBadFilter[];

INCLUDE_RODATA("asm/level/nonmatchings/script", s_FuncRegisterBadFilter);

/* Instrucción 0 del guion: apunta al que atiende el evento al mensaje de su manejador n, con un filtro. Script_Run la
   llama con el principio del guion (`code`, su Script con los HandlerRec y el código) y su índice (`script`). Con el
   filtro 4 saca objeto y disparador, no `filterArg`, que se queda en -1. */
void Func_RegisterMsg(EventWho *who, s32 code, s32 script) {
    HandlerRec *p;
    s32 handler = g_ScriptStack[g_ScriptSP--].v.i;
    s32 type = g_ScriptStack[g_ScriptSP--].v.i;
    Obj *filterObj = NULL;
    Entity *filterTrig = NULL;
    s32 filterArg = -1;

    switch (type) {
    case FILTER_NONE:
        break;
    case FILTER_VAR5:
    case FILTER_TAG:
        filterArg = g_ScriptStack[g_ScriptSP--].v.i;
        break;
    case FILTER_WHO:
    case FILTER_VAR5B:
        filterTrig = g_ScriptStack[g_ScriptSP--].v.ent;
        filterObj = g_ScriptStack[g_ScriptSP--].v.obj;
        break;
    case FILTER_SHARED_TAG:
        filterTrig = g_ScriptStack[g_ScriptSP--].v.ent;
        filterObj = g_ScriptStack[g_ScriptSP--].v.obj;
        filterArg = g_ScriptStack[g_ScriptSP--].v.i;
        break;
    default:
        printf(s_FuncRegisterBadFilter, type);
        return;
    }
    p = GetHandlerRec(handler, code);
    if (p != NULL) {
        RegisterMessage(p->msg, inl_ObjFromHandle(who->hObj), who->pTrig, type, filterObj, filterTrig, filterArg,
                        code + p->pos, script);
    }
}

extern char s_FuncUnregisterBadFilter[];

INCLUDE_RODATA("asm/level/nonmatchings/script", s_FuncUnregisterBadFilter);

/* Instrucción 1 del guion: deja de recibir el mensaje del manejador n (con el mismo filtro). */
void Func_UnregisterMsg(EventWho *who, s32 code) {
    HandlerRec *p;
    s32 handler = g_ScriptStack[g_ScriptSP--].v.i;
    s32 type = g_ScriptStack[g_ScriptSP--].v.i;
    Obj *filterObj = NULL;
    Entity *filterTrig = NULL;
    s32 filterArg = -1;

    switch (type) {
    case FILTER_NONE:
        break;
    case FILTER_VAR5:
    case FILTER_TAG:
        filterArg = g_ScriptStack[g_ScriptSP--].v.i;
        break;
    case FILTER_WHO:
    case FILTER_VAR5B:
        filterTrig = g_ScriptStack[g_ScriptSP--].v.ent;
        filterObj = g_ScriptStack[g_ScriptSP--].v.obj;
        break;
    case FILTER_SHARED_TAG:
        filterTrig = g_ScriptStack[g_ScriptSP--].v.ent;
        filterObj = g_ScriptStack[g_ScriptSP--].v.obj;
        filterArg = g_ScriptStack[g_ScriptSP--].v.i;
        break;
    default:
        printf(s_FuncUnregisterBadFilter, type);
        return;
    }
    p = GetHandlerRec(handler, code);
    if (p != NULL) {
        UnregisterMessage(p->msg, inl_ObjFromHandle(who->hObj), who->pTrig, type, filterObj, filterTrig, filterArg);
    }
}

/* Instrucción 2 del guion: SendMessage del mensaje en la cima de la pila, con el objeto y el disparador del evento como emisores. */
void Func_SendMsg(EventWho *who) {
    s32 v = g_ScriptStack[g_ScriptSP--].v.i;

    SendMessage(v, inl_ObjFromHandle(who->hObj), who->pTrig, 0, 0);
}

/* Instrucción 12 del guion: como Func_SendMsg, pero solo a los registros cuyo disparador es la entidad del objeto que
   saca de la pila (el disparador apilado con él se descarta; con el objeto a NULL, a todos). Los registros de un objeto
   llevan pTrig a NULL: le llega al disparador de esa entidad. */
void Func_SendMsgTo(EventWho *who) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    Obj *obj;
    Entity *ent;

    g_ScriptSP--;
    obj = (Obj *) g_ScriptStack[g_ScriptSP--].v.i;
    if (obj != NULL) {
        ent = obj->entity;
    } else {
        ent = 0;
    }
    SendMessage(a, inl_ObjFromHandle(who->hObj), who->pTrig, 0, ent);
}

/* Instrucción 3 del guion: enciende en el objeto del evento los bits de la cima de la pila. */
void Func_SetScriptFlags(EventWho *who) {
    s32 v = g_ScriptStack[g_ScriptSP--].v.i;

    Obj_SetScriptFlags(v, inl_ObjFromHandle(who->hObj));
}

/* Instrucción 4 del guion: crea el objeto de una entidad de la escena que aún no existe. */
void Func_Spawn(void) {
    Entity *ent = g_ScriptStack[g_ScriptSP--].v.ent;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;

    Entity_SpawnOnce(ent, b);
}

/* Instrucción 5 del guion: borra un objeto. */
void Func_DeleteObj(void) {
    Obj *obj = g_ScriptStack[g_ScriptSP--].v.obj;

    if (obj != 0) {
        Script_DeleteObj(obj);
    }
}

/* Instrucción 6 del guion: efecto (SpawnEffect) en el objeto o, si no hay, en el punto del disparador. */
void Func_Effect(EventWho *who) {
    s32 v = g_ScriptStack[g_ScriptSP--].v.i;

    SpawnEffect(inl_ObjFromHandle(who->hObj), who->pTrig, v);
}

/* Instrucción 19 del guion: efecto de sonido en el objeto; con modo 3 el sonido se repite (loop de Sound_Play) y
   apila la voz, para callarla luego con la instrucción 20. */
void Func_PlaySound(EventWho *who) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;
    s32 c = g_ScriptStack[g_ScriptSP--].v.i;
    s32 d = g_ScriptStack[g_ScriptSP--].v.i;
    s32 e = g_ScriptStack[g_ScriptSP--].v.i;
    s32 f = g_ScriptStack[g_ScriptSP--].v.i;
    s32 g = g_ScriptStack[g_ScriptSP--].v.i;
    s32 r;

    r = ScriptSound_Play(inl_ObjFromHandle(who->hObj), who->pTrig, a, b, c, d, e, f, g);
    if (a == 3) {
        g_ScriptStack[++g_ScriptSP].v.i = r;
    }
}

/* Instrucción 20 del guion: calla una voz. */
void Func_StopSound(void) {
    ScriptSound_Stop(g_ScriptStack[g_ScriptSP--].v.i);
}

/* Instrucción 13 del guion: Level_SetState(clave, valor): niebla, música, objetivos cumplidos, fin de nivel o alarma
   (música y alarma, solo en LEVEL). */
void Func_SetLevelState(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;

    Level_SetState(b, a);
}

/* Instrucción 7 del guion: llama a la consulta n de g_ScriptQueries y apila el resultado. */
void Func_Query(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;
    s32 c = g_ScriptStack[g_ScriptSP--].v.i;
    s32 r = RunQuery(c, b, a);

    g_ScriptStack[++g_ScriptSP].v.i = r;
}

/* Instrucción 14 del guion: añade un objetivo. */
void Func_AddObjective(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;

    Objective_Add(a, b);
}

/* Instrucción 15 del guion: quita un objetivo. */
void Func_RemoveObjective(void) {
    Objective_Remove(g_ScriptStack[g_ScriptSP--].v.i);
}

/* Instrucción 16 del guion: da un objetivo por cumplido. */
void Func_CompleteObjective(void) {
    Objective_Complete(g_ScriptStack[g_ScriptSP--].v.i);
}

/* Instrucción 17 del guion: ¿objetivo cumplido? */
void Func_IsObjectiveDone(void) {
    s32 v = Objective_IsDone(g_ScriptStack[g_ScriptSP--].v.i);

    g_ScriptStack[++g_ScriptSP].v.i = v;
}

/* Instrucción 18 del guion: avanza un cuadro las animaciones de textura con ese id. */
void Func_StepTexAnim(void) {
    ScriptTexAnim_Step(g_ScriptStack[g_ScriptSP--].v.i);
}

/* Instrucción 21 del guion: pone el cuadro de las animaciones de textura con ese id. */
void Func_SetTexAnimFrame(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    s32 b = g_ScriptStack[g_ScriptSP--].v.i;

    ScriptTexAnim_SetFrame(b, a);
}

/* Instrucción 8 del guion: texto en pantalla. */
void Func_ShowText(EventWho *who) {
    s32 v = g_ScriptStack[g_ScriptSP--].v.i;

    ShowScriptText(who->pTrig, inl_ObjFromHandle(who->hObj), v);
}

/* Instrucción 9 del guion: apila si la lista de etiquetas de la entidad del objeto (si se da) o de la entidad tiene una
   entrada con ese byte bajo (Entity_HasTag). */
void Func_HasTag(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    Entity *ent = g_ScriptStack[g_ScriptSP--].v.ent;
    Obj *obj = g_ScriptStack[g_ScriptSP--].v.obj;
    s32 r = Entity_HasTag(obj, ent, a);

    g_ScriptStack[++g_ScriptSP].v.i = r;
}

/* Instrucción 10 del guion: apila si las listas de dos entidades comparten una entrada del grupo. */
void Func_ShareTag(void) {
    s32 a = g_ScriptStack[g_ScriptSP--].v.i;
    Entity *ent = g_ScriptStack[g_ScriptSP--].v.ent;
    Obj *c = g_ScriptStack[g_ScriptSP--].v.obj;
    Entity *d = g_ScriptStack[g_ScriptSP--].v.ent;
    Obj *e = g_ScriptStack[g_ScriptSP--].v.obj;
    s32 r = Entity_ShareTag(c, ent, e, d, a);

    g_ScriptStack[++g_ScriptSP].v.i = r;
}

#ifndef LEVEL2P
/* Instrucción 11 del guion (solo LEVEL): copia al destino del objeto la posición y el giro de una entidad (con un objeto,
   el original deja la mitad de su giro: Obj_SetGoal). */
void Func_SetGoal(EventWho *who) {
    s32 handle = who->hObj;
    Entity *ent = g_ScriptStack[g_ScriptSP--].v.ent;
    Obj *obj = g_ScriptStack[g_ScriptSP--].v.obj;

    Obj_SetGoal(inl_ObjFromHandle(handle), ent, obj);
}
#endif

/* Objeto de un handle (NULL con 0), sin mirar si ha caducado. */
static inline Obj *inl_HandleValid(s32 id) {
    Obj *obj;

    if (id == 0) {
        obj = 0;
    } else {
        obj = g_ObjectTable[id & 0xFFFF];
    }
    return obj;
}

/* El destinatario del evento sigue vivo y sigue registrado para ese mensaje (MSG_INIT no lo exige). */
s32 MsgEvent_HasReceiver(MsgEvent *event) {
    Obj *obj;
    Entity *key;
    s32 idx;
    HandlerReg *reg;

    if (Handle_IsStale(&event->hObj) != 0) {
        obj = 0;
    } else {
        obj = inl_HandleValid(event->hObj);
    }
    key = obj ? 0 : event->pTrig;
    if (obj == 0 && key == 0) {
        return 0;
    }
    idx = event->msg;
    reg = g_pHandlerRegTable[idx];
    if (idx != 0) {
        if (obj != 0) {
            WHILE(reg != NULL) {
                if (Handle_IsObject(&reg->hObj, &obj) != 0) {
                    return 1;
                }
                reg = reg->next;
            }
            return 0;
        }
        for (; reg != NULL; reg = reg->next) {
            if (key == reg->pTrig) {
                return 1;
            }
        }
        return 0;
    } else {
        return 1;
    }
}

#ifndef LEVEL2P
ASM_PAD(1);
#endif
