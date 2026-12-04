/* Recogibles. */
#include "game.h"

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
        if (i >= 0x2B) {
            return;
        }
    }
}

/* Crea un objeto que se recoge. La clase sale de la tabla g_PickupKinds (su modelo, si `modelHash` es -1); se posa a 6
   del suelo o, sin suelo debajo, se queda donde está y Powerup_UpdateFalling busca suelo cada 32 tics y lo posa a 6 de
   él. NULL si falla Obj_Create o si el init de la clase deja su vida a 0. */
Obj *Pickup_Create(EntityDefPickup *edef, s32 hash, s32 modelHash, Obj *obj) {
    s32 k;
    s32 m;
    Obj *o;

    /* Si la clase no está en la tabla, Pickup_FindKind no escribe `k` ni `m` y se usan sin iniciar (así en el original). */
    Pickup_FindKind(hash, &k, &m);
    if (modelHash == -1) {
        modelHash = m;
    }
    o = Obj_Create(CREATE_RENDER | CREATE_PARTS, g_PickupKinds[k].ctlSize, modelHash, RENDER_SHARED, 0, 0, 0, 0);
    if (o != NULL) {
        SVECTOR *corners;
        SVECTOR *b;
        ObjDef *msh;
        PickupCtl *ctl;
        s16 h;
        SVECTOR d;

        /* Su máscara de choque es la del jugador y la del objeto escena, pero con OBJ_FROZEN no se mueve (Obj_Move no
           corre) ni cae; no se borra fuera de pantalla salvo que la entidad lo pida. */
        o->type = TYPE_PICKUP;
        o->flags2 = OBJ2_NO_WALLS | OBJ2_NO_FLOOR | OBJ2_NO_AIM;
        o->onUpdate = Powerup_Update;
        o->flags = OBJ_PICKUP | OBJ_FROZEN | OBJ_CULL_DRAW | OBJ_CULL_POSE | OBJ_CENTER_SOUND | 0x4000000;
        setVec3(&o->spin, 0, 0, 0);
        o->onDamage = NULL;
        o->onDraw = Obj_DefaultDraw;
        o->onCollide = NULL;
        o->onTouch = g_PickupKinds[k].onTouch;
        o->onDelete = ObjectDeleteHandler;
        o->collideMask = OBJ_PLAYER | OBJ_SCENE;
        setVec3(&o->pos, edef->hdr.pos.vx << 16, (edef->hdr.pos.vy - 10) << 16, edef->hdr.pos.vz << 16);
        o->radius = 0;
        o->numParts = 0;
        msh = o->render->def;
        corners = msh->corners;
        b = &msh->corners[7];
        setVector(&d, abs(b->vx - corners->vx), abs(b->vy - corners->vy), abs(b->vz - corners->vz));
        o->boundRadius = (inl_Max3(d.vx, d.vy, d.vz) + 0x1E) >> 1;
        setVector(&o->boundLocal, corners->vx + (d.vx >> 1), corners->vy + (d.vy >> 1), corners->vz + (d.vz >> 1));
        /* Se posa a 6 del suelo o, si no lo hay debajo, se queda donde está y Powerup_UpdateFalling lo posa al
           encontrarlo. */
        h = Obj_FloorHeight(o, 0);
        if (h == -0x7FFF) {
            o->onUpdate = Powerup_UpdateFalling;
        } else {
            o->pos.y = (h - 6) << 16;
        }
        if (edef->offscreen) {
            o->flags |= OBJ_DELETE_OFFSCREEN;
            o->offscreenLeft = o->offscreenFrames = edef->offscreenFrames;
        }
        /* El bloque: clase, vida en pantalla (900) y reaparición; la clase puede anular la vida (0) y entonces no se
           crea. */
        ctl = o->ctl;
        ctl->kind = g_PickupKinds[k].kind;
        ctl->index = k;
        ctl->model = modelHash;
        ctl->life = 0x384;
        if (ENTITYDEF_RESPAWNS(&edef->hdr)) {
            ctl->respawn = edef->hdr.var18;
        } else {
            ctl->respawn = -1;
        }
        ctl->name = g_PickupKinds[k].name;
        ctl->announceSnd = g_PickupKinds[k].announceSnd;
        g_PickupKinds[k].init(edef, ctl);
        ctl->timer = ctl->life;
        if (ctl->life != 0) {
            Obj_UpdateMatrix(o);
            Obj_UpdateBounds(o);
            return o;
        }
        Obj_Delete(o);
    }
    return NULL;
}

/* Crea el objeto que se recoge de una entidad, si es del juego de armas elegido (var5 = su índice + 1) o de todos (100). */
Obj *Pickup_CreateForEntity(Entity *entity, s32 hash, s32 modelHash) {
    s32 n = Match_WeaponSet();
    s16 var5 = entity->def->var5;

    if (var5 == 100 || n + 1 == var5) {
        return Pickup_Create((EntityDefPickup *) entity->def, hash, modelHash, 0);
    }
    return NULL;
}

ASM_PAD(1);
