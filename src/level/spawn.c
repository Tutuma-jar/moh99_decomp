/* Entidades del nivel: definiciones, cola de creación y colocación. */
#include "game.h"

extern u8 *g_pEntityData;
extern s32 g_SpawnQueueHead;
extern s32 g_SpawnQueueTail;
extern Entity *g_SpawnQueue[];

/* Posición y ángulos del fotograma anterior de un objeto. */
static __inline__ void inl_SetPrevPos(Obj *obj, s32 x, s32 y, s32 z) {
    setVec3(&obj->prevPos, x, y, z);
}

/* Giro del fotograma anterior. */
static __inline__ void inl_SetPrevRot(Obj *obj, s32 x, s32 y, s32 z) {
    setVec3(&obj->prevRot, x, y, z);
}

/* Pone el objeto en la posición y con los ángulos de la definición de su entidad (o en el origen, sin entidad). */
void Obj_PlaceAtEntity(Obj *p, Entity *ent) {
    Entity *e = ent;

    if (e != NULL) {
        EntityDef *edef = e->def;

        setVec3(&p->rot, edef->rot.vx << 16, edef->rot.vy << 16, edef->rot.vz << 16);
        setVec3(&p->pos, edef->pos.vx << 16, edef->pos.vy << 16, edef->pos.vz << 16);
        p->prevPos = p->pos;
        p->safePos = p->pos;
    } else {
        p->pos.z = 0;
        p->pos.y = 0;
        p->pos.x = 0;
        p->rot.z = 0;
        p->rot.y = 0;
        p->rot.x = 0;
        p->safePos = p->pos;
    }
}

/* Crea el objeto de una entidad de la escena (una vez) y lo mete en la lista detrás de la cámara. */
Obj *SpawnEntity(s32 type, Entity *ent) {
    Obj *obj;

    if (ent->flags & ENT_SPAWNED) {
        return NULL;
    }
    obj = SpawnEntityByType(type, ent);
    if (obj != NULL) {
        ObjList_InsertAfterCamera(obj);
        ent->flags |= ENT_SPAWNED;
        obj->entity = ent;
        if (ent->def->klass != 0) {
            Msg_Initialize(obj, 0);
        }
        Obj_PlaceAtEntity(obj, ent);
    }
    return obj;
}

/* Crea el objeto de una entidad a partir del ObjDef `id` y arranca su guion. */
s32 SpawnEntityDef(s32 id, Entity *ent) {
    Obj *obj;
    s32 defIdx = ObjDef_Find(id);

    if (defIdx < 0) {
        Fatal_ShowCode(2, 0x18);
    }
    obj = Entity_SpawnPosed(ObjDef_Get(defIdx), ent);
    if (obj != NULL) {
        ObjList_InsertAfterCamera(obj);
        ent->flags |= ENT_SPAWNED;
        obj->entity = ent;
        Msg_Initialize(obj, 0);
        Obj_PlaceAtEntity(obj, ent);
        return 0;
    }
    return 1;
}

/* Crea el recogible de una entidad (Pickup_CreateForEntity), lo coloca, arranca su animación inicial y su guion; devuelve 1 si no se pudo
   (en LEVEL2P, sin animación y siempre 0: no se encola). */
#ifndef LEVEL2P
s32 SpawnEntityPickup(s32 kind, Entity *entity) {
    Obj *obj = Pickup_CreateForEntity(entity, kind, -1);

    if (obj != NULL) {
        RenderObj *mdl;

        Obj_PlaceAtEntity(obj, entity);
        mdl = obj->render;
        if ((mdl != NULL) && (mdl->def != NULL)) {
            s16 anim;

            Obj_UpdateMatrix(obj);
            anim = obj->render->def->firstAnim;
            if (anim >= 0) {
                Obj_SetAnim(obj, anim, 1, 0);
                Obj_UpdateAnim(obj);
            }
        }
        ObjList_InsertAfterCamera(obj);
        entity->flags |= ENT_SPAWNED;
        obj->entity = entity;
        Msg_Initialize(obj, 0);
        return 0;
    }
    return 1;
}
#else
s32 SpawnEntityPickup(s32 kind, Entity *entity) {
    Obj *obj = Pickup_CreateForEntity(entity, kind, -1);

    if (obj == NULL) {
        return 0;
    }
    Obj_PlaceAtEntity(obj, entity);
    ObjList_InsertAfterCamera(obj);
    entity->flags |= ENT_SPAWNED;
    obj->entity = entity;
    Msg_Initialize(obj, NULL);
    return 0;
}
#endif

/* Algo sale del volumen de una entidad sin guion (clase 0; Trigger_OnLeave): si es una escalera (ETYPE_LADDER) la
   deja pendiente (PendingEntity_Set), y su objeto se borra cuando otra pasa a pendiente o se crea el de otra
   (Ladder_Create). */
void Entity_OnLeave(Entity *ent) {
    u32 type = ent->def->type;

    if (type == ETYPE_START) {
        return;
    }
    if (type > ETYPE_START) {
        return;
    }
    if (type != ETYPE_LADDER) {
        return;
    }
    PendingEntity_Set(ent);
    return;
}

/* Un jugador entra en el volumen de una entidad sin guion (clase 0; Trigger_OnEnter): según el tipo de su
   definición gana el nivel, cambia la zona de flujo o crea el objeto de la escalera (SpawnEntity). */
void Entity_OnPlayerEnter(Entity *ent) {
    EntityDef *edef = ent->def;

    /* Una entidad de fin de nivel lo gana en cuanto el jugador entra en ella; la de zona elige qué compartimentos
       cargar. */
    switch (edef->type) {
    case ETYPE_LEVEL_END:
        g_LevelFlags |= LVL_WON | LVL_QUIT;
        break;
    case 0xFFFFFFFF:
        break;
    case ETYPE_ZONE:
        CompStream_SetZone(edef);
        break;
    case ETYPE_NOTHING:
        break;
    case ETYPE_LADDER:
        SpawnEntity(0x4C, ent);
        break;
    }
}

/* Vacía la cola de entidades por crear. */
void SpawnQueue_Reset(void) {
    s32 i;

    g_SpawnQueueHead = 0;
    g_SpawnQueueTail = 0;
    g_SpawnQueueCount = 0;
    for (i = 63; i >= 0; i--) {
        g_SpawnQueue[i] = 0;
    }
}

/* Encola una entidad por crear (cola circular de 64; llena, error fatal). */
void SpawnQueue_Push(Entity *ent) {
    u32 i;

    /* Fatal_ShowCode no vuelve: lo que sigue para descartar la más antigua no se ejecuta. */
    if (g_SpawnQueueCount >= 0x40U) {
        Fatal_ShowCode(4, 0x28);
        g_SpawnQueue[g_SpawnQueueHead] = 0;
        g_SpawnQueueHead += 1;
        g_SpawnQueueCount -= 1;
    }
    g_SpawnQueueCount += 1;
    g_SpawnQueue[i = g_SpawnQueueTail] = ent;
    g_SpawnQueueTail = i + 1;
    if (i + 1 >= 0x40U) {
        g_SpawnQueueTail = i - 0x3F;
    }
}

/* Saca una entidad de la cola e intenta crearla; devuelve 0 con la cola vacía o si la entidad no se pudo crear y
   Entity_Spawn la volvió a encolar (así SpawnQueue_Flush no da vueltas sin fin). */
s32 SpawnQueue_Step(void) {
    Entity *ent;
    u32 n = g_SpawnQueueCount;

    if (n == 0) {
        return 0;
    }
    ent = g_SpawnQueue[g_SpawnQueueHead];
    g_SpawnQueue[g_SpawnQueueHead] = 0;
    g_SpawnQueueHead++;
    if ((u32) g_SpawnQueueHead >= 0x40) {
        g_SpawnQueueHead -= 0x40;
    }
    g_SpawnQueueCount--;
    if (g_SpawnQueueCount == 0) {
        g_SpawnQueueHead = 0;
        g_SpawnQueueTail = 0;
    }
    Entity_Spawn(ent);
    return g_SpawnQueueCount < n;
}

/* Crea las entidades de la cola hasta vaciarla o hasta que una no se puede crear y vuelve a la cola (las de detrás se
   quedan para la siguiente vez). */
void SpawnQueue_Flush(void) {
    while (SpawnQueue_Step() != 0);
}

/* Crea el objeto de una entidad según la clase de su definición; si no se puede todavía, la encola. */
void Entity_Spawn(Entity *ent) {
    EntityDefProp *edef = (EntityDefProp *) ent->def;
    s32 r;

    switch (((EntityDef *) edef)->klass) {
    case ECLASS_PROP:
        r = SpawnEntityDef(edef->objDefs[1], ent);
        break;
    case ECLASS_PROP2:
        r = SpawnEntityDef(edef->objDefs[1], ent);
        break;
    case ECLASS_ENEMY:
        r = SpawnEntityDef(((EntityDefEnemy *) edef)->objDefs[1], ent);
        break;
    case ECLASS_PICKUP:
        r = SpawnEntityPickup((((EntityDefPickup *) edef)->kind), ent);
        break;
    default:
        r = 0;
        break;
    }
    if (r != 0) {
        SpawnQueue_Push(ent);
    }
}

/* Deja de estar en el suelo. */
void Obj_LeaveGround(Obj *obj) {
    obj->onGround = 0;
}

/* Pasa a punteros los offsets comunes a las definiciones de entidad de clase 1 a 6. */
void Entity_RelocBase(EntityDef *edef) {
    RELOC(edef->onEnterPlayer, edef)
    RELOC(edef->onLeavePlayer, edef)
    RELOC(edef->onEnterOther, edef)
    RELOC(edef->onLeaveOther, edef)
    RELOC(edef->tags, edef)
    RELOC(edef->onAction, edef)
    RELOC(edef->ptr50, edef)
}

/* Pasa a puntero `objDefs` de una entidad de clase 2. */
void Entity_RelocClass2(EntityDefProp *edef) {
    RELOC(edef->objDefs, edef)
}

/* Pasa a puntero `objDefs` de una entidad de clase 6. */
void Entity_RelocClass6(EntityDefProp *edef) {
    RELOC(edef->objDefs, edef)
}

/* Pasa a puntero `objDefs` de una entidad de clase 3. */
void Entity_RelocClass3(EntityDefEnemy *edef) {
    RELOC(edef->objDefs, edef)
}

/* Recorre las entidades de la escena y arranca los guiones de las que los tienen. */
void Scene_InitEntityScripts(void) {
    s32 i;
    SceneCtl *scene;
    Entity *entity;

    scene = g_pSceneObj->ctl;
    entity = scene->entityList;
    for (i = 0; i < scene->numEntities; i++, entity++) {
        s32 klass2 = entity->def->klass;

        switch (klass2) {
        case ECLASS_NONE:
            break;
        case ECLASS_BASE:
        case ECLASS_PROP:
        case ECLASS_ENEMY:
        case ECLASS_PICKUP:
        case ECLASS_5:
        case ECLASS_PROP2:
            Msg_Initialize(NULL, entity);
            break;
        }
    }
}

/* Relocaliza la sección de entidades de la escena: la lista, el principio de sus definiciones y los punteros de cada una según su clase. */
s32 Scene_InitEntities(Obj *scene) {
    SceneCtl *ctl;
    EntityHdr *hdr;
    s32 ret;

    ctl = scene->ctl;
    hdr = ctl->entityHdr;
    ret = 0;
    if (hdr != NULL) {
        s32 i;
        Entity *ent;
        u8 *data;
        s32 n = hdr->numEntities;

        ctl->entityList = hdr->entities;
        ctl->numEntities = n;
        /* Las definiciones van tras la tabla de entidades; cada una pasa de desplazamiento a puntero y relocaliza
           sus punteros según su clase. */
        data = (u8 *) hdr + (n * sizeof(Entity) + sizeof(EntityHdr));
        g_pEntityData = data;
        ctl->entityData = data;
        ent = ctl->entityList;
        for (i = 0; i < ctl->numEntities; i++, ent++) {
            ent->def = OFF_PTR(g_pEntityData, ent->def);
            switch ((ent->def)->klass) {
            case ECLASS_PROP:
                Entity_RelocBase(ent->def);
                Entity_RelocClass2((void *) ent->def);
                break;
            case ECLASS_PROP2:
                Entity_RelocBase(ent->def);
                Entity_RelocClass6((void *) ent->def);
                break;
            case ECLASS_ENEMY:
                Entity_RelocBase(ent->def);
                Entity_RelocClass3((void *) ent->def);
                break;
            case ECLASS_NONE:
                break;
            case ECLASS_BASE:
            case ECLASS_PICKUP:
            case ECLASS_5:
                Entity_RelocBase(ent->def);
                break;
            }
        }
    } else {
        ret = -1;
    }
    return ret;
}

/* Monta g_Paths (8 bytes por ruta: clave, número de puntos y puntero a puntos de 0x14 bytes) con las rutas de la escena. */
s32 LoadPaths(s8 *p) {
    s32 i;
    Path *mem;
    s32 ret = 0;

    g_PathCount = p[0];
    g_Paths = mem = malloc(g_PathCount * sizeof(Path));
    if (mem == NULL) {
        g_PathCount = 0;
        return -1;
    }
    p += 2;
    for (i = 0; i < g_PathCount; i++) {
        s32 c = *p;

        p += 2;
        mem[i].points = (PathPoint *) p;
        p += c * 20;
        mem[i].numPoints = c;
        mem[i].key = *(u16 *)p;
        p += 4;
    }
    return ret;
}

/* Busca en la escena la entidad de inicio del jugador con ese índice. */
Entity *FindPlayerStart(s32 id) {
    SceneCtl *scene;
    Entity *ent;
    s32 i;
    s32 n;

    scene = g_pSceneObj->ctl;
    n = scene->numEntities;
    ent = scene->entityList;
    for (i = 0; i < n; i++, ent++) {
        EntityDef *edef = ent->def;

        if (edef->type == ETYPE_START && edef->var5 == id) {
            return ent;
        }
    }
    Fatal_ShowCode(4, 0x38);
    return NULL;
}

/* Coloca al jugador en su entidad de inicio. */
s32 Player_PlaceAtStart(Obj *obj) {
    PlayerCtl *ctl;
    Entity *ent = FindPlayerStart(((PlayerCtl *) obj->ctl)->pad);

    setVec3(&obj->pos, ent->def->pos.vx << 16, ent->def->pos.vy << 16, ent->def->pos.vz << 16);
    setVec3(&obj->rot, ent->def->rot.vx << 16, ent->def->rot.vy << 16, ent->def->rot.vz << 16);
    inl_SetPrevPos(obj, obj->pos.x, obj->pos.y, obj->pos.z);
    inl_SetPrevRot(obj, obj->rot.x, obj->rot.y, obj->rot.z);
    ctl = obj->ctl;
    ctl->pitch = obj->rot.x;
    ctl->yaw = obj->rot.y;
    ctl->pitchOff = obj->rot.x + obj->spin.x - ctl->pitch;
    ctl->yawOff = obj->rot.y + obj->spin.y - ctl->yaw;
    return 1;
}

#ifdef LEVEL2P
/* Elige el punto de salida entre las entidades que lo son, lejos de los dos jugadores si puede. */
s32 Player_PickSpawnPoint(Obj *obj) {
    VECTOR v;
    SceneCtl *scene;
    Entity *ents;
    s32 n;
    Entity *ent;
    Vec3 *other;
    Obj *o;
    s32 i;
    s32 j;
    s32 far;
    s32 pick;
    s32 found = 0;
    Vec3 *me = &obj->pos;

    scene = g_pSceneObj->ctl;
    ent = scene->entityList;
    ents = ent;
    n = scene->numEntities;
    far = 0;
    if (obj == g_pPlayerObj) {
        o = g_pPlayerObj2;
    } else {
        o = g_pPlayerObj;
    }
    other = &o->pos;
    /* Cuenta los puntos de salida libres y, de ellos, los que quedan a 2000 o más (en planta) de los dos jugadores. */
    for (i = 0; i < n; i++, ent++) {
        if (!(ent->flags & (ENT_SPAWNED | ENT_DEAD)) && ent->def->type == ETYPE_SPAWN) {
            found++;
            setVector(&v, ent->def->pos.vx << 16, ent->def->pos.vy << 16, ent->def->pos.vz << 16);
            if (Vec_ApproxDistXZ((Vec3 *) &v, me) >= 0x07D00000 && Vec_ApproxDistXZ((Vec3 *) &v, other) >= 0x07D00000) {
                far++;
            }
        }
    }
    if (found == 0) {
        return Player_PlaceAtStart(obj);
    }
    /* Uno al azar de los lejanos o, si no hay ninguno, el primero de todos; se posa en el suelo y la mirada toma su
       orientación. */
    pick = inl_Rand(far);
    j = 0;
    ent = ents;
    WHILE(j < n) {
        if (!(ent->flags & (ENT_SPAWNED | ENT_DEAD)) && ent->def->type == ETYPE_SPAWN) {
            setVector(&v, ent->def->pos.vx << 16, ent->def->pos.vy << 16, ent->def->pos.vz << 16);
            if ((Vec_ApproxDistXZ((Vec3 *) &v, me) >= 0x07D00000 || far == 0) &&
                (Vec_ApproxDistXZ((Vec3 *) &v, other) >= 0x07D00000 || far == 0)) {
                if (pick == 0) {
                    PlayerCtl *ctl;
                    s16 y;

                    obj->pos.x = ent->def->pos.vx << 16;
                    obj->pos.y = ent->def->pos.vy << 16;
                    obj->pos.z = ent->def->pos.vz << 16;
                    obj->rot.x = ent->def->rot.vx << 16;
                    obj->rot.y = ent->def->rot.vy << 16;
                    obj->rot.z = ent->def->rot.vz << 16;
                    y = Coll_WorldFloorAt((VECTOR *) &obj->pos, 0, 1, 0, 0, 1);
                    if (y != -0x7FFF) {
                        ent->def->pos.vy = y;
                        obj->pos.y = y << 16;
                    }
                    ctl = obj->ctl;
                    ctl->pitch = obj->rot.x;
                    ctl->yaw = obj->rot.y;
                    ctl->pitchOff = obj->rot.x + obj->spin.x - ctl->pitch;
                    ctl->yawOff = obj->rot.y + obj->spin.y - ctl->yaw;
                    return 1;
                }
                pick--;
            }
        }
        j++;
        ent++;
    }
    return 0;
}
#endif

/* Quita a todas las entidades las marcas de creada (bits 0 y 1). */
void Scene_ClearSpawned(void) {
    SceneCtl *scene;
    Entity *ent;
    s32 n;
    s32 i;

    scene = g_pSceneObj->ctl;
    n = scene->numEntities;
    ent = scene->entityList;
    for (i = 0; i < n; i++, ent++) {
        ent->flags &= ~ENT_SPAWNED;
        ent->flags &= ~ENT_DEAD;
    }
}

#ifdef LEVEL2P
ASM_PAD(1);
#endif

RODATA_PAD(1);
