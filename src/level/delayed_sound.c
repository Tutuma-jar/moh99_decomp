/* Sonido con retardo. */
#include "game.h"

extern s32 g_NumDelayedSounds;

/* onUpdate: cuenta atrás; al llegar a 0 toca el sonido de casquillo (SND0_CASING_A o el siguiente, al azar), lo
   descuenta de g_NumDelayedSounds y borra el objeto. */
void DelayedSound_Update(Obj *obj) {
    s32 delayLeft;
    DelayedSoundCtl *ctl;

    ctl = obj->ctl;
    delayLeft = ctl->delay - 1;
    ctl->delay = delayLeft;
    if (delayLeft == 0) {
        Sound_Play(0, (rand() & 1) | SND0_CASING_A, obj, 0xCCCC, 0, ctl->pitch, 0x199B, 0, 0, 0, 0);
        g_NumDelayedSounds -= 1;
        Obj_Delete(obj);
    }
}

/* Objeto sin modelo (pide CREATE_RENDER: reserva un RenderObj, sin ObjDef) que toca el sonido 0x10 o 0x11 al cabo
 * de 8 a 23 fotogramas (tras un disparo, los casquillos), con el tono `pitch` (16.16). Como mucho 5 a la vez. */
Obj *DelayedSound_Create(Obj *obj, Vec3 *vec, s32 pitch) {
    if (g_NumDelayedSounds < 5U) {
        Obj *other = Obj_Create(CREATE_RENDER, sizeof(DelayedSoundCtl), -1, 0, 0, 0, 0, 0);

        if (other != NULL) {
            DelayedSoundCtl *ctl;

            other->type = TYPE_DELAYED_SOUND;
            other->flags = OBJ_FROZEN | OBJ_CULL_DRAW | OBJ_CULL_POSE | 0x4000000;
            other->flags2 = OBJ2_NO_WALLS | OBJ2_NO_TOUCH | OBJ2_NO_FLOOR | OBJ2_NO_AIM;
            other->onUpdate = DelayedSound_Update;
            other->onDamage = NULL;
            other->onDraw = NULL;
            other->onCollide = NULL;
            other->onTouch = NULL;
            other->onDelete = SimpleObjectDeleteHandler;
            other->collideMask = 0;
            other->pos.x = vec->x;
            other->pos.y = vec->y;
            ctl = other->ctl;
            other->pos.z = vec->z;
            ctl->delay = (rand() & 0xF) + 8;
            Handle_Set(&ctl->hOwner, obj);
            ctl->pitch = pitch;
            g_NumDelayedSounds += 1;
            ObjList_InsertAfterCamera(other);
            return other;
        }
    }
    return NULL;
}

ASM_PAD(1);
