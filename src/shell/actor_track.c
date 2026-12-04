/* Pistas de animación de los actores de los menús. */
#include "game.h"

s32 ActorKey_Free(ActorKey *key);
void Vec3_StepDelta(Vec3 *from, Vec3 *to, s32 steps, Vec3 *out);
void Int_StepDelta(s32 from, s32 to, s32 steps, s32 *out);
void Model_ApplyPose(Model *model, PoseFx *pose, s32 altLight);
extern s32 g_ActorError;

/* Reserva la pista de animación (ActorTrack, 0x70) de un actor del menú. */
ActorTrack *ActorTrack_New(void) {
    ActorTrack *track;

    track = Mem_AllocZero(sizeof(ActorTrack));
    if (track != NULL) {
        return track;
    }
    g_MenuError = -3;
    track = 0;
    return track;
}

/* Libera una pista con todas sus claves. */
s32 ActorTrack_Free(ActorTrack *track) {
    if (track == NULL) {
        return -2;
    }
    while (track->first != NULL) {
        if (ActorKey_Free(track->first) < 0) {
            return -4;
        }
    }
    Mem_Free(track);
    return 0;
}

/* Añade una clave (ActorKey, 0x350) al final de la pista, con la pose neutra y centrada en pantalla. */
ActorKey *ActorTrack_AddKey(ActorTrack *track, s32 blend) {
    s32 n;
    ActorKey *key;

    if (track == NULL) {
        g_ActorError = -2;
        return NULL;
    }
    /* `blend` se queda en 0 o 1; con 1 (interpolar los vértices), la pista necesita sus búferes de vértices. */
    if (blend < 0) {
        blend = 0;
    }
    if (blend >= 2) {
        blend = 1;
    }
    if (blend == 1) {
        track->needBuffers = blend;
    }
    key = Mem_AllocZero(sizeof(ActorKey));
    if (key == NULL) {
        g_ActorError = -3;
        return NULL;
    }
    setVector(&key->key.light[0].back, 0x800000, 0x800000, 0x800000);
    setVector(&key->cur.light[0].back, 0x800000, 0x800000, 0x800000);
    key->key.screenX = (&g_Gfx)->centerX << 16;
    key->key.screenY = (&g_Gfx)->centerY << 16;
    key->cur.screenX = (&g_Gfx)->centerX << 16;
    key->cur.screenY = g_Gfx.centerY << 16;
    key->key.scale = 0x10000000;
    key->cur.scale = 0x10000000;
    key->blend = blend;
    LIST_APPEND(track->first = track->cur, track->last, key);
    n = track->count;
    track->count = n + 1;
    key->index = n;
    key->track = track;
    return key;
}

/* Saca una clave de su pista y la libera. */
s32 ActorKey_Free(ActorKey *key) {
    ActorTrack *track;

    if (key == NULL) {
        return -2;
    }
    track = key->track;
    LIST_REMOVE(track->first, track->last, key);
    Mem_Free(key);
    track->count--;
    return 0;
}

/* Pone la animación `n` como la actual del modelo. */
static inline void SetAnim(Model *model, s32 n) {
    ModelAnim *f;
    s32 i;

    if (model == NULL) {
        return;
    }
    if (model->animCount - 1 < n) {
        return;
    }
    f = model->firstAnim;
    for (i = 0; i < n; i++) {
        f = f->next;
    }
    model->curAnim = f;
    model->looped = 0;
    model->tick = model->tickStart;
    {
        ModelAnim *curAnim = model->curAnim;
        curAnim->curFrame = curAnim->firstFrame;
    }
}

/* Calcula el incremento por paso de cada clave hacia la siguiente y pone al modelo la animación de la clave actual; si
   alguna clave mezcla vértices, reserva antes los búferes de vértices de la pista. Deja la pista lista (`ready`, que
   piden Step y NextKey). Error sin pista (-2), sin modelo (-5) o con menos de dos claves (-6). */
s32 ActorTrack_Prepare(ActorTrack *track) {
    ActorKey *p;

    if (track == NULL) {
        return -2;
    }
    if (track->model == NULL) {
        return -5;
    }
    if (track->first == track->last) {
        return -6;
    }
    /* Si alguna clave mezcla y faltan, los búferes de vértices: los mezclados en s16 (Model.blendVerts), los actuales
       en 16.16 y el incremento. */
    if (track->needBuffers != 0) {
        u8 *mem;

        mem = malloc(track->model->trackVertCount * 8 + track->model->trackVertCount * 0x10 + track->model->trackVertCount * 0x10);
        track->vertBuf = (void *) mem;
        mem += track->model->trackVertCount * 8;
        track->vertCur = (void *) mem;
        track->vertDelta = (void *) (mem + track->model->trackVertCount * 0x10);
        track->needBuffers = 0;
    }
    /* En cada clave, el paso por fotograma hacia la siguiente (la última, hacia la primera): los 16 vectores de
       pose, el punto de pantalla y la escala. */
    for (p = track->first; p != NULL; p = p->next) {
        s32 i;
        VECTOR *key;
        VECTOR *b;
        VECTOR *step;
        ActorKey *q = p->next;

        if (q == NULL) {
            q = track->first;
        }
        i = 0;
        step = (VECTOR *) &p->step;
        b = (VECTOR *) &q->key;
        key = (VECTOR *) &p->key;
        for (; i < 16; i++) {
            Vec3_StepDelta((Vec3 *) key, (Vec3 *) b, p->steps, (Vec3 *) step);
            step++;
            b++;
            key++;
        }
        Int_StepDelta(p->key.screenX, q->key.screenX, p->steps, &p->step.screenX);
        Int_StepDelta(p->key.screenY, q->key.screenY, p->steps, &p->step.screenY);
        Int_StepDelta(p->key.scale, q->key.scale, p->steps, &p->step.scale);
    }
    track->ready = 1;
    SetAnim(track->model, (track->cur)->anim);
    return 0;
}

/* Incremento por paso entre dos vectores, (b - a) / pasos, en coma flotante (por software). Escrita con `float`
 * (como Int_StepDelta) cambia la asignación de registros (99,3 %): se quedan las llamadas de libgcc. */
void Vec3_StepDelta(Vec3 *from, Vec3 *to, s32 steps, Vec3 *out) {
    f32 fx = from->x;
    f32 fy = from->y;
    f32 fz = from->z;
    f32 tx = to->x;
    f32 ty = to->y;
    f32 tz = to->z;

    if (steps <= 0) {
        setVec3(out, 0, 0, 0);
        return;
    }
    setVec3(out, (tx - fx) / steps, (ty - fy) / steps, (tz - fz) / steps);
}

/* Incremento por paso entre dos enteros, (b - a) / pasos. */
void Int_StepDelta(s32 from, s32 to, s32 steps, s32 *out) {
    if (steps <= 0) {
        *out = 0;
        return;
    }
    *out = (float) (to - from) / (float) steps;
}

/* La animación `idx` de un modelo, por su índice. */
static inline ModelAnim *FindAnim(Model *model, s32 idx) {
    ModelAnim *anim;

    for (anim = model->firstAnim; anim != NULL; anim = anim->next) {
        if (anim->index == idx) {
            return anim;
        }
    }
    return anim;
}

/* Vértices de partida (16.16) y lo que avanza cada uno por paso para llegar de `src` a `dst`. */
static inline void VertsDelta(SVECTOR *src, SVECTOR *dst, VECTOR *cur, VECTOR *delta, s32 n, s32 sh) {
    VECTOR v;
    s32 i;

    for (i = 0; i < n; i++, src++, dst++, cur++, delta++) {
        setVector(cur, src->vx << 16, src->vy << 16, src->vz << 16);
        setVector(&v, dst->vx << 16, dst->vy << 16, dst->vz << 16);
        setVector(delta, (v.vx - cur->vx) >> sh, (v.vy - cur->vy) >> sh, (v.vz - cur->vz) >> sh);
    }
}

/* Suma a la vista de una pose (centro de proyección y escala) lo que avanza en un paso. */
static inline void PoseFx_AddView(PoseFx *a, PoseFx *d) {
    a->screenX += d->screenX;
    a->screenY += d->screenY;
    a->scale += d->scale;
}

/* Avanza un paso la pista y dibuja el modelo. Aplica la pose interpolada y, al agotar la clave, pasa a la siguiente (con
 * su sonido y la mezcla de vértices). */
s32 ActorTrack_Step(ActorTrack *track) {
    Model *obj;
    VECTOR *delta;
    VECTOR scale;

    s32 (*cb)(s32, s32);
    u8 scaled;
    s32 i;
    s32 n;

    if (track == NULL) {
        return -2;
    }
    {
        Model *model = track->model;
        if (model == NULL) {
            return -5;
        }
        if ((track->ready) == 0) {
            return -7;
        }
        obj = model;
    }
    scaled = obj->xform.scaled;
    scale = obj->xform.scale;
    Model_ApplyPose(obj, &track->cur->cur, track->altLight);
    track->cur->stepNo++;
    /* Clave agotada: la siguiente (en bucle), con su animación y su sonido; si mezcla vértices, el paso de los de
       ahora a los del primer fotograma de la siguiente. */
    if (track->cur->stepNo > track->cur->steps) {
        ActorKey *f;
        ActorKey *nx;
        ModelAnim *node;
        SVECTOR *src;

        track->cur->stepNo = 0;
        track->cur->cur = track->cur->key;
        track->cur = track->cur->next;
        if (track->cur == NULL) {
            track->cur = track->first;
        }
        SetAnim(obj, track->cur->anim);
        cb = track->onSound;
        if (cb != NULL) {
            if (track->cur->sfxId > 0) {
                cb(track->cur->sfxId, track->cur->sfxArg);
            }
        }
        f = track->cur;
        if (f->blend != 1) {
            goto off;
        }
        nx = f->next;
        src = obj->drawnVerts;
        if (nx == NULL) {
            nx = track->first;
        }
        node = FindAnim(track->model, nx->anim);
        VertsDelta(src, node->firstFrame->verts, track->vertCur, track->vertDelta, obj->trackVertCount,
                   track->cur->stepShift);
        memcpy(track->vertBuf, src, obj->trackVertCount * 8);
    } else {
        SVECTOR *dst;
        VECTOR *cur;

        /* Dentro de la clave: la pose avanza un paso y, con mezcla, los vértices también. */
        delta = (VECTOR *) &track->cur->step;
        cur = (VECTOR *) &track->cur->cur;
        for (i = 0; i < 16; i++, cur++, delta++) {
            cur->vx += delta->vx;
            cur->vy += delta->vy;
            cur->vz += delta->vz;
        }
        PoseFx_AddView(&track->cur->cur, &track->cur->step);
        if (track->cur->blend != 1) {
            goto off;
        }
        cur = track->vertCur;
        delta = track->vertDelta;
        dst = track->vertBuf;
        for (i = 0; i < obj->trackVertCount; i++, cur++, delta++, dst++) {
            cur->vx += delta->vx;
            cur->vy += delta->vy;
            cur->vz += delta->vz;
            setVector(dst, cur->vx >> 16, cur->vy >> 16, cur->vz >> 16);
        }
    }
    /* Dibujo del modelo con la pose nueva (y los vértices mezclados si toca). */
    n = track->cur->blend;
    if (n == 1) {
        obj->blendOn = n;
        obj->blendVerts = track->vertBuf;
    } else {
    off:
        obj->blendOn = 0;
    }
    if (obj->type == MODEL_FT3_SPHERE || obj->type == MODEL_FT3_ENV) {
        Model_UpdateEnvMap(obj);
    }
    n = obj->type;
    if (n == MODEL_G3 || n == MODEL_GT3 || n == MODEL_GT4) { /* los iluminados */
        Pose_SetLight(&obj->xform);
    }
    Pose_SetMatrix(&obj->xform);
    Model_Draw(obj, 1);
    SetGeomOffset(g_Gfx.centerX, g_Gfx.centerY);
    obj->xform.scaled = scaled;
    obj->xform.scale = scale;
    return 0;
}

/* Salta a la clave siguiente sin interpolar (TitleMenu la llama en cada actor al salir de la pantalla). */
s32 ActorTrack_NextKey(ActorTrack *track) {
    Model *obj;
    ActorKey *key;

    if (track == NULL) {
        return -2;
    }
    {
        Model *model = track->model;
        if (model == NULL) {
            return -5;
        }
        if ((track->ready) == 0) {
            return -7;
        }
        obj = model;
    }
    track->cur->stepNo = 0;
    track->cur->cur = track->cur->key;
    track->cur = track->cur->next;
    if (track->cur == NULL) {
        track->cur = track->first;
    }
    SetAnim(obj, track->cur->anim);
    key = track->cur;
    if (key->blend == 1) {
        ModelAnim *node;
        ActorKey *nx = key->next;
        SVECTOR *src = obj->drawnVerts;

        if (nx == NULL) {
            nx = track->first;
        }
        node = FindAnim(track->model, nx->anim);
        VertsDelta(src, node->firstFrame->verts, track->vertCur, track->vertDelta, obj->trackVertCount,
                   track->cur->stepShift);
        memcpy(track->vertBuf, src, obj->trackVertCount * 8);
    }
    return 0;
}

/* Pasa al modelo la parte entera de una pose 16.16 (posición, giro, escala), fija el centro de pantalla del GTE y
 * toma la luz del primer juego de la pose o, con altLight, del segundo. */
void Model_ApplyPose(Model *model, PoseFx *pose, s32 altLight) {
    /* Posición, giro, centro de pantalla y escala (de 16.16 a enteros). */
    setVector(&model->xform.pos, pose->pos.vx >> 16, pose->pos.vy >> 16, pose->pos.vz >> 16);
    setVector(&model->xform.rot, pose->rot.vx >> 16, pose->rot.vy >> 16, pose->rot.vz >> 16);
    SetGeomOffset(pose->screenX >> 16, pose->screenY >> 16);
    model->xform.scaled = 1;
    model->xform.scale.vx = model->xform.scale.vy = model->xform.scale.vz = pose->scale >> 16;
    /* La luz (fondo, direcciones negadas y colores) del primer juego de la pose o, con altLight, del segundo. */
    if (altLight == 0) {
        model->xform.back.r = pose->light[0].back.vx >> 16;
        model->xform.back.g = pose->light[0].back.vy >> 16;
        model->xform.back.b = pose->light[0].back.vz >> 16;
        model->xform.light.m[0][0] = -(pose->light[0].dir[0].vx >> 16);
        model->xform.light.m[0][1] = -(pose->light[0].dir[0].vy >> 16);
        model->xform.light.m[0][2] = -(pose->light[0].dir[0].vz >> 16);
        model->xform.light.m[1][0] = -(pose->light[0].dir[1].vx >> 16);
        model->xform.light.m[1][1] = -(pose->light[0].dir[1].vy >> 16);
        model->xform.light.m[1][2] = -(pose->light[0].dir[1].vz >> 16);
        model->xform.light.m[2][0] = -(pose->light[0].dir[2].vx >> 16);
        model->xform.light.m[2][1] = -(pose->light[0].dir[2].vy >> 16);
        model->xform.light.m[2][2] = -(pose->light[0].dir[2].vz >> 16);
        model->xform.color.m[0][0] = pose->light[0].color[0].vx >> 16;
        model->xform.color.m[1][0] = pose->light[0].color[0].vy >> 16;
        model->xform.color.m[2][0] = pose->light[0].color[0].vz >> 16;
        model->xform.color.m[0][1] = pose->light[0].color[1].vx >> 16;
        model->xform.color.m[1][1] = pose->light[0].color[1].vy >> 16;
        model->xform.color.m[2][1] = pose->light[0].color[1].vz >> 16;
        model->xform.color.m[0][2] = pose->light[0].color[2].vx >> 16;
        model->xform.color.m[1][2] = pose->light[0].color[2].vy >> 16;
        model->xform.color.m[2][2] = pose->light[0].color[2].vz >> 16;
        return;
    }
    model->xform.back.r = pose->light[1].back.vx >> 16;
    model->xform.back.g = pose->light[1].back.vy >> 16;
    model->xform.back.b = pose->light[1].back.vz >> 16;
    model->xform.light.m[0][0] = -(pose->light[1].dir[0].vx >> 16);
    model->xform.light.m[0][1] = -(pose->light[1].dir[0].vy >> 16);
    model->xform.light.m[0][2] = -(pose->light[1].dir[0].vz >> 16);
    model->xform.light.m[1][0] = -(pose->light[1].dir[1].vx >> 16);
    model->xform.light.m[1][1] = -(pose->light[1].dir[1].vy >> 16);
    model->xform.light.m[1][2] = -(pose->light[1].dir[1].vz >> 16);
    model->xform.light.m[2][0] = -(pose->light[1].dir[2].vx >> 16);
    model->xform.light.m[2][1] = -(pose->light[1].dir[2].vy >> 16);
    model->xform.light.m[2][2] = -(pose->light[1].dir[2].vz >> 16);
    model->xform.color.m[0][0] = pose->light[1].color[0].vx >> 16;
    model->xform.color.m[1][0] = pose->light[1].color[0].vy >> 16;
    model->xform.color.m[2][0] = pose->light[1].color[0].vz >> 16;
    model->xform.color.m[0][1] = pose->light[1].color[1].vx >> 16;
    model->xform.color.m[1][1] = pose->light[1].color[1].vy >> 16;
    model->xform.color.m[2][1] = pose->light[1].color[1].vz >> 16;
    model->xform.color.m[0][2] = pose->light[1].color[2].vx >> 16;
    model->xform.color.m[1][2] = pose->light[1].color[2].vy >> 16;
    model->xform.color.m[2][2] = pose->light[1].color[2].vz >> 16;
}

ASM_PAD(1);

INCLUDE_RODATA("asm/shell/nonmatchings/actor_track", g_OverlayId);
