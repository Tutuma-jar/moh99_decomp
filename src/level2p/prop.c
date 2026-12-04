/* Objetos del escenario de LEVEL2P: solo los sólidos (SolidProp_Update y SolidProp_Create); las demás funciones de
   level/prop.c (decorados, armas fijas, cajas, alarma) no están en LEVEL2P. */
#include "game.h"

extern u8 g_SolidPropCount;

/* OnUpdate de TYPE_SOLID_PROP: disparadores y programa de animación. */
void SolidProp_Update(Obj *obj) {
    Obj_CheckAnimTriggers(obj);
    Obj_UpdateAnim(obj);
}

/* Crea un objeto TYPE_SOLID_PROP: como AnimProp_Create (corre su animación) pero con caja de choque. */
Obj *SolidProp_Create(Entity *ent, ObjDef *def) {
    Obj *obj;
    MATCH_REG(u8, k, "$3"); /* pin: el contador en v1 y su dirección en a1, como el original */
    EntityDefProp *edef;

    edef = (EntityDefProp *) ent->def;
    obj = Obj_Create(CREATE_RENDER | CREATE_PARTS, 0, def->id, RENDER_SHARED | RENDER_NO_OT, 0, 10, 6, def);
    if (obj != NULL) {
        ObjDef *m;
        s32 offscreenFrames;
        s32 x;
        s32 type = def->type;

        obj->collideMask = OBJ_PLAYER | OBJ_ENEMY | OBJ_DOG | OBJ_EXPLOSION | OBJ_SCENE | OBJ_GRENADE | OBJ_FIXED_GUN | OBJ_TARGET;
        obj->flags = OBJ_PROP | OBJ_DELETE_OFFSCREEN | OBJ_CULL_DRAW | OBJ_CULL_POSE;
        /* OBJ2_LEAVES_DECAL solo lo mira una bala (Projectile_OnCollide): en un decorado no hace nada. */
        obj->flags2 = OBJ2_NO_FLOOR | OBJ2_BLOCKS_SIGHT | OBJ2_YIELDS_SLOT | OBJ2_LEAVES_DECAL;
        obj->type = type;
        offscreenFrames = edef->offscreenFrames;
        k = g_SolidPropCount;
        obj->offscreenFrames = offscreenFrames;
        obj->offscreenLeft = offscreenFrames;
        x = edef->health;
        g_SolidPropCount = k + 1;
        obj->onUpdate = SolidProp_Update;
        obj->onDraw = Obj_DefaultDraw;
        obj->onDelete = ObjectDeleteHandler;
        obj->radius = 0;
        obj->instance = k;
        obj->onDamage = NULL;
        obj->onCollide = NULL;
        x <<= 16;
        obj->maxHealth = x;
        obj->health = x;
        m = obj->render->def;
        Obj_SetBoxFromPoints(obj, m->corners, &m->corners[7], -1);
        obj->numParts = 0;
        Obj_UpdateMatrix(obj);
        Obj_UpdateBounds(obj);
    }
    return obj;
}

ASM_PAD(1);
