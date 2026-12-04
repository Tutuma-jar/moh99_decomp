/* Escaleras y creación de objetos por tipo. */
#include "game.h"

Obj *Ladder_Create(Entity *ent, EntityDef *def);

extern Entity *g_pPendingEntity;

/* Player_InitHud del jugador (en LEVEL2P, de los dos). */
void Level_InitHud(void) {
    Player_InitHud((s32) g_pPlayerObj);
#ifdef LEVEL2P
    Player_InitHud((s32) g_pPlayerObj2);
#endif
}

/* Vacía. InitNewLife la llama tras iniciar los guiones de las entidades. */
void NewLife_Stub(void) {
}

/* Vacía. FreeLevelData la llama al soltar el nivel. */
void LevelFree_Stub(void) {
}

/* Crea el jugador o una escalera según el tipo que se pide. */
Obj *SpawnBuiltin(s32 type, Entity *ent) {
    Obj *obj = NULL;
    s32 def = ent != NULL;

    if (def) {
        def = (s32) ent->def;
    } else {
        def = 0;
    }
    switch (type) {
    case 1:
        obj = Player_Create(ent, def);
        break;
    case 0x4C:
        obj = Ladder_Create(ent, (EntityDef *) def);
        break;
    }
    return obj;
}

#ifdef LEVEL2P
/* Si `pl` está dentro del radio de la escalera y a la altura de su tope o por debajo (+Y abajo), le deja en
   PlayerCtl.ladderTop la altura del tope. */
static inline void inl_LadderCheck(Obj *obj, Obj *pl) {
    LadderCtl *ladder = obj->ctl;
    PlayerCtl *ctl = pl->ctl;

    if (ladder->radius >= Obj_DistXZ(obj, pl) && pl->pos.y >= ladder->top) {
        ctl->ladderTop = ladder->top;
    }
}
#endif

/* onUpdate de una escalera: con el jugador dentro de su radio y por debajo de su tope, le deja en PlayerCtl.ladderTop la
   altura del tope (en LEVEL2P, a cada uno de los dos jugadores). */
#ifndef LEVEL2P
void Ladder_Update(Obj *obj) {
    Obj *playerObj = g_pPlayerObj;
    LadderCtl *ladder = obj->ctl;
    PlayerCtl *ctl = playerObj->ctl;

    if (ladder->radius >= Obj_DistXZ(obj, playerObj) && playerObj->pos.y >= ladder->top) {
        ctl->ladderTop = ladder->top;
    }
}
#else
void Ladder_Update(Obj *obj) {
    inl_LadderCheck(obj, g_pPlayerObj);
    inl_LadderCheck(obj, g_pPlayerObj2);
}
#endif

/* Crea una escalera (tipo 0x4C, sin modelo) en el sitio de su entidad; el radio (sizeX) y la altura (sizeY) salen de la definición. */
Obj *Ladder_Create(Entity *ent, EntityDef *def) {
    Obj *obj;

    if (g_pPendingEntity == ent) {
        g_pPendingEntity = 0;
    } else {
        PendingEntity_Drop();
    }
    obj = Obj_Create(0, sizeof(LadderCtl), -1, 0, 0, 0, 0, 0);
    if (obj != NULL) {
        LadderCtl *ladder;

        obj->type = TYPE_LADDER;
        obj->flags2 = OBJ2_NO_WALLS | OBJ2_NO_TOUCH | OBJ2_NO_AIM;
        obj->onUpdate = Ladder_Update;
        obj->onDelete = SimpleObjectDeleteHandler;
        ladder = obj->ctl;
        obj->collideMask = 0;
        obj->onDraw = NULL;
        obj->onDamage = NULL;
        obj->onCollide = NULL;
        obj->flags |= OBJ_FROZEN;
        Obj_PlaceAtEntity(obj, ent);
        ladder->radius = def->sizeX;
        ladder->top = obj->pos.y - (def->sizeY << 0x10);
#ifdef LEVEL2P
        Obj_UpdateMatrix(obj);
        Obj_UpdateBounds(obj);
#endif
    } else if (def != NULL) {
        free(def);
    }
    return obj;
}

/* Crea el objeto que corresponde al tipo de la definición `def` (en LEVEL2P solo TYPE_SOLID_PROP; con los demás,
   NULL). */
#ifndef LEVEL2P
Obj *SpawnByType(Entity *ent, ObjDef *def) {
    Obj *obj = NULL;

    switch ((u32) def->type) {
    case TYPE_SOLDIER:
        obj = Enemy_Create(ent, def);
        break;
    case TYPE_DOG:
        obj = Dog_Create(ent, def, 0);
        break;
    case TYPE_PROP:
    case TYPE_BREAKABLE:
        obj = Prop_Create(ent, def);
        break;
    case TYPE_SPIN_PROP:
        obj = AnimSpinProp_Create(ent, def);
        break;
    case TYPE_FIXED_GUN:
        obj = FixedGun_Create(ent, def);
        break;
    case TYPE_V2:
        obj = V2_Create(ent, def);
        break;
    case TYPE_ANIM_PROP:
        obj = AnimProp_Create(ent, def);
        break;
    case TYPE_SOLID_PROP:
        obj = SolidProp_Create(ent, def);
        break;
    case TYPE_BOX:
    case TYPE_BOX_GHOST:
    case TYPE_BOX2:
        obj = BoxProp_Create(ent, def);
        break;
    }
    return obj;
}
#else
Obj *SpawnByType(Entity *ent, ObjDef *def) {
    Obj *obj = NULL;

    if (def->type == TYPE_SOLID_PROP) {
        obj = SolidProp_Create(ent, def);
    }
    return obj;
}
#endif

/* Borra el objeto de la entidad pendiente, si lo tiene, y la olvida. */
void PendingEntity_Drop(void) {
    Entity *ent = g_pPendingEntity;

    if (ent != NULL) {
        s32 f = ent->flags & ENT_SPAWNED;
        g_pPendingEntity = NULL;
        if (f) {
            Obj *obj;

            for (obj = g_pObjectList; obj != NULL; obj = obj->next) {
                if (obj->entity == ent) {
                    Obj_Delete(obj);
                    break;
                }
            }
        }
    }
}

/* Apunta como pendiente la escalera de la que se acaba de salir (Entity_OnLeave); el objeto de la anterior, si era
   otra, se borra (PendingEntity_Drop). */
void PendingEntity_Set(Entity *ent) {
    if (g_pPendingEntity != ent) {
        if (g_pPendingEntity != NULL) {
            PendingEntity_Drop();
            g_pPendingEntity = NULL;
        }
        g_pPendingEntity = ent;
    }
}

#ifndef LEVEL2P
ASM_PAD(1);
#endif
