/* Recogibles. */
#include "game.h"

extern char *g_CanteenText;
extern char *g_FirstAidText;
extern char *g_SurgeonPackText;
extern PickupKind g_PickupKinds[];

/* Vacía. Manejador onUpdate de los recogibles. */
void Pickup_Update(void) {
}

/* Botiquín o cantimplora, suma salud al que lo toca, pone el texto y el sonido de su clase y se borra. */
s32 HealthPickup_OnTouch(Obj *obj, Obj *other) {
    s32 taken = 0;

    if (!(other->flags & (OBJ_DELETED | OBJ_DEAD | OBJ_BROKEN))) {
        char *msg;
        s32 snd;

        /* Sin efecto: el original lee `snd` sin valor y deja `msg` a 0 en los dos casos. Con `msg = 0` solo cambia el
           reparto (el hueco del `beq` de la salud lleva otro `move`: CA2). */
#ifndef PORTABLE
        if (snd || g_SurgeonPackText) {
            msg = 0;
        } else {
            msg = 0;
        }
#else
        msg = 0;
#endif
        /* Con la salud llena (128) no se recoge. Si no, suma hasta el máximo con el texto y el sonido de su clase y
           desaparece. */
        if (other->health != 0x800000) {
            PlayerCtl *ctl;
            s32 kind;
            s32 health2;
            PickupCtl *pickup;

            ctl = other->ctl;
            pickup = obj->ctl;
            Text_RemoveById(TEXT_ID_AMMO);
            health2 = other->health + pickup->amount;
            snd = -1;
            if (health2 > 0x800000) {
                health2 = 0x800000;
            }
            other->health = health2;
            kind = pickup->kind;
            switch (kind) {                      /* irregular */
            case HEALTH_CANTEEN:
                msg = g_CanteenText;
                snd = 0x1F;
                break;
            case HEALTH_FIRST_AID:
                msg = g_FirstAidText;
                snd = 0x1E;
                break;
            case HEALTH_SURGEON:
                msg = g_SurgeonPackText;
                snd = 0x1E;
                break;
            }
            if (msg != 0) {
                Text_AddFading(msg, 0xA, 0x46, 0, 0, 0, 1, 0x28, TEXT_ID_AMMO, 1 << ctl->pad, 0x28, 0xB, 0xA, 8, 4, 0);
            }
            if (snd != -1) {
                Sound_Play(0, snd, other, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
            }
            Obj_Delete(obj);
            taken = 1;
        }
    }
    MATCH_OPAQUE_V(taken); /* sin él gcc cambia el final de la función (CA2) */
    return taken;
}

/* Salud que da el recogible según su clase (0, 1 o 2). */
void HealthPickup_Init(s32 unused, s32 unused2, s32 unused3, PickupCtl *pickup) {
    s32 kind = pickup->kind;

    switch (kind) {                              /* irregular */
    case HEALTH_CANTEEN:
        pickup->amount = 0xD0000;
        return;
    case HEALTH_FIRST_AID:
        pickup->amount = 0x200000;
        return;
    case HEALTH_SURGEON:
        pickup->amount = 0x400000;
        return;
    }
}

/* La cantidad del recogible sale de `amount` en la definición de la entidad. */
void Pickup_InitAmount(s32 unused, s32 unused2, EntityDefPickup *edef, PickupCtl *pickup) {
    pickup->amount = edef->amount;
}

/* El jugador lo toca: si lleva el arma del recogible y su munición no está llena, la suma con texto y sonido y lo
   borra. Devuelve 1 si lleva el arma, aunque no lo recoja. */
s32 Pickup_OnTouch(Obj *obj, Obj *other) {
    PickupCtl *ctl;
    PlayerCtl *oc;
    s32 weapon;
    s32 i;
    s32 ret = 0;

    if (other->flags & (OBJ_DELETED | OBJ_DEAD | OBJ_BROKEN)) {
        return 0;
    }
    ctl = obj->ctl;
    oc = other->ctl;
    weapon = g_PickupKinds[ctl->kind].weapon;
    /* Busca la plaza del arma del recogible; si la munición no está llena, aviso, sonido, munición y se borra. Sin
       plaza para el arma, error fatal si el nivel tiene 4 plazas o más; con menos, no se recoge (y con la munición
       llena se deja donde está). */
    for (i = 0; i < g_SlotCount; i++) {
        if (g_SlotWeapons[i] == weapon) {
            if (oc->ammo[i] < oc->ammoMax[i]) {
                Text_RemoveById(TEXT_ID_AMMO);
                Text_AddFading(g_Weapons[weapon].ammoText, 10, 0x46, 0, 0, 0, 1, 0x28, TEXT_ID_AMMO, 1 << oc->pad, 0x28,
                0xB, 10, 8, 4, 0);
                Sound_Play(0, SND0_AMMO, other, 0x10000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
                Player_AddAmmo(other, i, ctl->amount);
                Obj_Delete(obj);
            }
            return 1;
        }
    }
    if (i >= 4) {
        Fatal_ShowCode(2, 8);
    }
    return ret;
}

/* init vacío (PickupKind.init) de los cinco recogibles de mensaje, los de MsgPickup_OnTouch en g_PickupKinds:
   Pickup_Create lo llama y no hace nada. */
void MsgPickup_Init(void) {
}

/* Recogible de las clases 15 a 19, manda el mensaje de su clase y se borra. */
s32 MsgPickup_OnTouch(Obj *obj) {
    s32 msg;
    s32 which = ((PickupCtl *) obj->ctl)->kind;

    switch (which) {
    case 15:
        msg = MSG_PICKUP_15;
        Msg_Send(msg, obj, 0, 0);
        break;
    case 16:
        msg = MSG_PICKUP_16;
        Msg_Send(msg, obj, 0, 0);
        break;
    case 17:
        msg = MSG_PICKUP_17;
        Msg_Send(msg, obj, 0, 0);
        break;
    case 18:
        msg = MSG_PICKUP_18;
        Msg_Send(msg, obj, 0, 0);
        break;
    case 19:
        msg = MSG_PICKUP_19;
        Msg_Send(msg, obj, 0, 0);
        break;
    }
    Obj_Delete(obj);
    return 1;
}

RODATA_PAD(1);

/* Busca una clase en la tabla g_PickupKinds: su índice y su modelo (sin tocarlos si no está). */
void Pickup_FindKind(s32 hash, s32 *outIdx, s32 *outModel) {
    s32 i = 0;
    PickupKind *pickupKinds = g_PickupKinds;

    while (1) {
        if (pickupKinds->type == hash) {
            *outIdx = i;
            *outModel = pickupKinds->model;
            return;
        }
        i += 1;
        pickupKinds++;
        if (i >= 0x14) {
            return;
        }
    }
}

/* Crea un objeto que se recoge. La clase sale de la tabla g_PickupKinds. */
Obj *Pickup_Create(EntityDefPickup *edef, s32 hash, s32 modelHash, Obj *obj) {
    s32 floor[2];
    s32 kind;
    s32 id;
    Obj *p;
    PickupCtl *ctl;
    ObjDef *def;
    s16 y;
    SVECTOR *corners;
    SVECTOR *b;
    SVECTOR d;

    /* Si la clase no está en la tabla, Pickup_FindKind no escribe `kind` ni `id` y se usan sin iniciar (así en el original). */
    Pickup_FindKind(hash, &kind, &id);
    if (modelHash == -1) {
        modelHash = id;
    }
    p = Obj_Create(CREATE_RENDER | CREATE_PARTS, g_PickupKinds[kind].ctlSize, modelHash, RENDER_SHARED | RENDER_NO_OT,
                   0, 0, 0, 0);
    if (p == NULL) {
        Fatal_ShowCode(2, 8);
        return NULL;
    }
    /* Solo choca con el jugador; las funciones de tocar y de iniciar son las de su clase. */
    p->type = TYPE_PICKUP;
    p->onUpdate = (void *) Pickup_Update;
    p->flags = OBJ_PICKUP | OBJ_DELETE_OFFSCREEN | OBJ_FROZEN | OBJ_CULL_DRAW | OBJ_CULL_POSE | OBJ_CENTER_SOUND | 0x4000000;
    p->flags2 = OBJ2_NO_WALLS | OBJ2_NO_FLOOR | OBJ2_NO_AIM | OBJ2_YIELDS_SLOT;
    p->onDamage = NULL;
    p->onDraw = Obj_DefaultDraw;
    p->onCollide = NULL;
    p->onTouch = g_PickupKinds[kind].onTouch;
    p->onDelete = ObjectDeleteHandler;
    p->collideMask = OBJ_PLAYER;
    setVec3(&p->pos, edef->hdr.pos.vx << 16, edef->hdr.pos.vy << 16, edef->hdr.pos.vz << 16);
    setVec3(&p->rot, edef->hdr.rot.vx << 16, edef->hdr.rot.vy << 16, edef->hdr.rot.vz << 16);
    /* A menos de 55 del suelo, se posa en él; la esfera (`bound`) sale de la caja del modelo. */
    y = Obj_FloorHeight(p, floor);
    if (ABS(edef->hdr.pos.vy - y) < 55) {
        edef->hdr.pos.vy = y;
        p->pos.y = y << 16;
    }
    p->radius = 0;
    p->numParts = 0;
    def = p->render->def;
    corners = def->corners;
    b = &def->corners[7];
    setVector(&d, abs(b->vx - corners->vx), abs(b->vy - corners->vy), abs(b->vz - corners->vz));
    p->boundRadius = (inl_Max3(d.vx, d.vy, d.vz) + 0x1E) >> 1;
    setVector(&p->boundLocal, corners->vx + (d.vx >> 1), corners->vy + (d.vy >> 1), corners->vz + (d.vz >> 1));
    if (edef->offscreen) {
        p->flags |= OBJ_DELETE_OFFSCREEN;
        p->offscreenLeft = p->offscreenFrames = edef->offscreenFrames;
    }
    /* Lo común del bloque (model, life y respawn no se leen en LEVEL) y lo propio de la clase. */
    ctl = p->ctl;
    ctl->kind = kind;
    ctl->model = modelHash;
    ctl->life = 900;
    if (ENTITYDEF_RESPAWNS(&edef->hdr)) {
        ctl->respawn = edef->hdr.var18;
    } else {
        ctl->respawn = -1;
    }
    g_PickupKinds[kind].init(p, obj, edef, ctl);
    return p;
}

/* Suelta lo que lleva un enemigo al morir en el sitio donde cae. */
s32 Pickup_Drop(Obj *obj, Vec3 *pos, Vec3 *rot, s32 model, s32 var5) {
    PickupDrop s;
    Obj *pickup;
    u32 dropKind = ((EntityDefEnemy *) obj->entity->def)->dropKind;

    s.hdr.var5 = var5;
    s.offscreen = 1;
    s.offscreenFrames = 0x96;
    s.kind = dropKind;
    s.amount = ((EntityDefEnemy *) obj->entity->def)->dropAmount;
    /* Botiquines, cantimplora y los de mensaje caen a los pies del enemigo, sin modelo propio; el resto (armas),
       donde estaba la pieza que se suelta. */
    switch (dropKind) {
    case PICKUP_FIRST_AID:
    case PICKUP_SURGEON:
    case PICKUP_MSG1:
    case PICKUP_MSG2:
    case PICKUP_CANTEEN:
    case PICKUP_MSG3:
        setVector(&s.hdr.pos, obj->pos.x >> 16, obj->pos.y >> 16, obj->pos.z >> 16);
        model = -1;
        setVector(&s.hdr.rot, 0, 0, 0);
        break;
    default:
        setVector(&s.hdr.pos, pos->x >> 16, pos->y >> 16, pos->z >> 16);
        setVector(&s.hdr.rot, rot->x >> 16, rot->y >> 16, rot->z >> 16);
        break;
    }
    pickup = Pickup_Create((EntityDefPickup *) &s, s.kind, model, obj);
    if (pickup != NULL) {
        ObjList_InsertAfterCamera(pickup);
        pickup->entity = NULL;
    }
    return (s32) pickup;
}

/* Suelta lo que guarda un objeto del escenario al romperse. */
Obj *Pickup_DropFromProp(Obj *obj, s32 modelHash) {
    PickupDrop drop;
    Obj *pickup;
    s32 kind = (((EntityDefProp *) obj->entity->def)->dropKind);

    drop.offscreen = 1;
    drop.offscreenFrames = 150;
    drop.kind = kind;
    drop.amount = ((EntityDefProp *) obj->entity->def)->dropAmount;
    setVector(&drop.hdr.pos, obj->pos.x >> 16, obj->pos.y >> 16, obj->pos.z >> 16);
    setVector(&drop.hdr.rot, 0, 0, 0);
    pickup = Pickup_Create((EntityDefPickup *) &drop, kind, modelHash, obj);
    if (pickup != NULL) {
        ObjList_InsertAfterCamera(pickup);
        pickup->entity = NULL;
    }
    return pickup;
}

/* Crea el objeto que se recoge de una entidad. */
Obj *Pickup_CreateForEntity(Entity *entity, s32 hash, s32 modelHash) {
    return Pickup_Create((EntityDefPickup *) entity->def, hash, modelHash, 0);
}

ASM_PAD(1);
