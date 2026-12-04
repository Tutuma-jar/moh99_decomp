/* Objeto decorativo que gira (tipo 0x1771). */
#include "game.h"

extern u8 g_SpinPropCount;

/* OnUpdate del tipo 0x1771. Mientras la variable 6 no baje del valor de la variable 2, corre su programa de animación y
   pone su giro extra (`spin`) con las variables 3 a 5 (en 16.16); cuando baja, se borra. */
void AnimSpinProp_Update(Obj *obj) {
    s32 val = Obj_GetVar(2, obj);
    s32 ge = Obj_GetVar(6, obj) >= val;

    if (ge) {
        Obj_UpdateAnim(obj);
        obj->spin.x = Obj_GetVar(3, obj) << 0x10;
        obj->spin.y = Obj_GetVar(4, obj) << 0x10;
        obj->spin.z = (Obj_GetVar(5, obj) << 0x10);
        return;
    }
    Obj_Delete(obj);
}

/* Crea un objeto de tipo 0x1771. Modelo con programa de animación que gira según sus variables. */
Obj *AnimSpinProp_Create(Entity *ent, ObjDef *def) {
    EntityDefProp *edef;
    Obj *obj;
    MATCH_REG(u8, k, "$3"); /* pin: el contador en v1 y su dirección en a0, como el original */

    edef = (EntityDefProp *) ent->def;
    obj = Obj_Create(CREATE_RENDER | CREATE_PARTS, 0, def->id, RENDER_SHARE_GEOM | RENDER_SHARE_NORMALS | RENDER_NO_OT,
                     0, 0, 0, def);
    if (obj != NULL) {
        s32 x;
        s32 offscreenFrames;
        s32 type = def->type;

        obj->flags = OBJ_ACTOR | OBJ_DELETE_OFFSCREEN | OBJ_CULL_DRAW | OBJ_CULL_POSE;
        obj->collideMask = 0;
        obj->flags2 = OBJ2_NO_WALLS | OBJ2_NO_FLOOR | OBJ2_NO_AIM;
        obj->type = type;
        offscreenFrames = edef->offscreenFrames;
        k = g_SpinPropCount;
        obj->offscreenFrames = offscreenFrames;
        obj->offscreenLeft = offscreenFrames;
        x = edef->health;
        g_SpinPropCount = k + 1;
        obj->onUpdate = AnimSpinProp_Update;
        obj->onDraw = Obj_DefaultDraw;
        obj->radius = 0;
        obj->boundRadius = 0;
        obj->instance = k;
        obj->onDamage = NULL;
        obj->onCollide = NULL;
        obj->onDelete = ObjectDeleteHandler;
        x <<= 16;
        obj->maxHealth = x;
        obj->health = x;
        Obj_SetVar(obj, 1, ent->def->var5);
    }
    return obj;
}

ASM_PAD(1);
