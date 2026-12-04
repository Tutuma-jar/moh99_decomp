/* Fundidos y destellos de pantalla. */
#include "game.h"

void SetDrawTPage(void *, s32, s32, s32);
void SetPolyF4(void *);
void ScreenFade_Draw(Obj *obj, DrawCtx *ctx);

/* OnUpdate del fundido. Espera, avanza el color, lo mantiene `hold` fotogramas y se borra. En LEVEL las primitivas no
 * reciben el color hasta el final de los pasos (ScreenFade_Draw no lo copia, como sí hace en LEVEL2P): se ve el color
 * inicial y luego, de golpe, el final, que con `hold` 0 ni llega a dibujarse porque se borra en la misma pasada (así
 * en el original). */
void ScreenFade_Update(Obj *obj) {
    ScreenFadeCtl *ctl;
    s32 t;

    ctl = obj->ctl;
    t = ctl->delay;
    /* Primero la espera (al acabar, si encendía, empieza a dibujarse); luego un paso de color por fotograma; y al
       final el color queda fijo en las dos primitivas durante `hold` fotogramas y el objeto se borra. */
    if (t > 0) {
        t--;
        ctl->delay = t;
        if (t == 0 && (ctl->flags & FADE_ON)) {
            obj->onDraw = ScreenFade_Draw;
        }
    } else {
        if (ctl->steps > 0) {
            if (ctl->flags & FADE_ON) {
                ctl->r += ctl->stepR;
                ctl->g += ctl->stepG;
                ctl->b += ctl->stepB;
            }
            if (ctl->flags & FADE_RAMP) {
                t = ctl->ramp -= ctl->rampStep;
                if (t < 0) {
                    t = 0;
                }
                ctl->ramp = t;
            }
            ctl->steps--;
            return;
        }
        setRGB0(g_DrawCtx.bufIdx + ctl->prim, ctl->r, ctl->g, ctl->b);
        setRGB0((1 - g_DrawCtx.bufIdx) + ctl->prim, ctl->r, ctl->g, ctl->b);
        t = ctl->hold;
        if (t <= 0) {
            Obj_Delete(obj);
            return;
        }
        ctl->hold = t - 1;
    }
}

/* OnDraw del fundido: enlaza el polígono del búfer actual (hay uno por búfer), semitransparente, en el rectángulo
 * dado al crearlo o en toda la pantalla. En LEVEL2P, solo en la vista de cada jugador marcado (FADE_PLAYER) y con su color
 * puesto de nuevo en cada dibujo. */
void ScreenFade_Draw(Obj *obj, DrawCtx *ctx) {
    ScreenFadeCtl *fade = obj->ctl;
    s32 flags = fade->flags;

#ifndef LEVEL2P
    if (fade->flags & FADE_ON) {
#else
    if ((flags & FADE_PLAYER(((PlayerCtl *) g_pViewPlayer->ctl)->pad)) && (flags & FADE_ON)) {
        setRGB0(g_DrawCtx.bufIdx + fade->prim, fade->r, fade->g, fade->b);
#endif
        addPrim(ctx->ot, ctx->bufIdx + fade->prim);
    }
}

/* El fundido de pantalla que hay en la lista de objetos. */
Obj *ScreenFade_Find(void) {
    Obj *p = g_pObjectList;
    Obj *r = NULL;

    while (p != NULL) {
        if (p->type == TYPE_FADE) {
            r = p;
            break;
        }
        p = p->next;
    }
    return r;
}

/* Fundido de pantalla: dos POLY_FT4 semitransparentes del color (r0, g0, b0) al (r1, g1, b1) en n pasos.
 * `semi` es una variable (no la constante): reload la rematerializa como `li t1,3` tras cada llamada. */
Obj *ScreenFade_Create(s32 flags, s32 delay, s32 steps, s32 hold, u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1,
                       RECT *rect) {
    s32 semi = 3;
    Obj *obj = Obj_Create(0, sizeof(ScreenFadeCtl), -1, 0, 0, 0, 0, 0);

    if (obj != NULL) {
        ScreenFadeCtl *ctl;
        s32 flagsOn;
        s32 dr;
        s32 dg;
        s32 db;
        s32 prim;
        s32 prim2;

        obj->type = TYPE_FADE;
        obj->flags = OBJ_FROZEN;
        obj->flags2 = OBJ2_NO_WALLS | OBJ2_NO_TOUCH | OBJ2_NO_AIM;
        obj->collideMask = 0;
        obj->onUpdate = ScreenFade_Update;
        ctl = obj->ctl;
        if (delay != 0) {
            obj->onDraw = NULL;
        } else if (flags & FADE_ON) {
            obj->onDraw = ScreenFade_Draw;
        }
#ifdef LEVEL2P
        obj->onDelete = SimpleObjectDeleteHandler;
        obj->onDamage = 0;
        obj->onCollide = 0;
        flagsOn = flags;
        if (!(flags & (FADE_PLAYER(0) | FADE_PLAYER(1)))) {
            flagsOn = flags | FADE_PLAYER(0) | FADE_PLAYER(1);
        }
#endif
        /* Paso de color por fotograma; en LEVEL2P, sin jugador dado, el fundido es de las dos pantallas. */
        dr = (r1 - r0) / (s16) steps;
        dg = (g1 - g0) / (s16) steps;
        db = (b1 - b0) / (s16) steps;
#ifndef LEVEL2P
        obj->onDelete = SimpleObjectDeleteHandler;
        obj->onDamage = 0;
        obj->onCollide = 0;
#else
        flags = flagsOn;
#endif
        ctl->flags = flags;
        ctl->delay = delay;
        ctl->steps = steps;
        ctl->hold = hold;
        ctl->r = r0;
        ctl->g = g0;
        ctl->b = b0;
        ctl->stepR = dr;
        ctl->stepG = dg;
        ctl->stepB = db;
        if (flags & FADE_RAMP) {
            ctl->ramp = 0x300000;
            ctl->rampStep = 0x300000U / steps;
        } else {
            ctl->ramp = 0;
            ctl->rampStep = 0;
        }
        /* Dos primitivas (una por búfer) con un trozo de 4 × 4 de la página de textura 0x3C0; semitransparencia
           `((semi - 1) & semi)` = 2, resta: el color oscurece la imagen. */
        prim = (s32) ctl->prim;
        SetPolyFT4((void *) prim);
        prim2 = (s32) &ctl->prim[1];
        SetPolyFT4((void *) prim2);
        setRGB0(&ctl->prim[0], r0, g0, b0);
        setRGB0(&ctl->prim[1], r0, g0, b0);
        setUV4(&ctl->prim[0], 0xFC, 0, 0xFF, 0, 0xFC, 3, 0xFF, 3);
        setUV4(&ctl->prim[1], 0xFC, 0, 0xFF, 0, 0xFC, 3, 0xFF, 3);
        ctl->prim[0].tpage = GetTPage(0, 1, 0x3C0, 0);
        ctl->prim[1].tpage = GetTPage(0, 1, 0x3C0, 0);
        if (semi != 0) {
            SetSemiTrans((void *) prim, 1);
            SetSemiTrans((void *) prim2, 1);
            ctl->prim[0].tpage = (ctl->prim[0].tpage & 0xFF9F) | (((semi - 1) & semi) << 5);
            ctl->prim[1].tpage = (ctl->prim[1].tpage & 0xFF9F) | (((semi - 1) & semi) << 5);
        } else {
            SetSemiTrans((void *) prim, 0);
            SetSemiTrans((void *) prim2, 0);
        }
        ctl->prim[0].clut = GetClut(0x3E0, 0xFD);
        ctl->prim[1].clut = GetClut(0x3E0, 0xFD);
        /* El rectángulo dado o la pantalla entera (512 × 240). */
        if (rect != NULL) {
            setXY4(&ctl->prim[0], rect->x, rect->y, ((rect->x) + rect->w), rect->y,
                    rect->x, ((rect->y) + rect->h), ((rect->x) + rect->w), ((rect->y) + rect->h));
            setXY4(&ctl->prim[1], rect->x, rect->y, ((rect->x) + rect->w), rect->y,
                    rect->x, ((rect->y) + rect->h), ((rect->x) + rect->w), ((rect->y) + rect->h));
        } else {
            setXY4(&ctl->prim[0], 0, 0, 0, 0xF0, 0x200, 0, 0x200, 0xF0);
            setXY4(&ctl->prim[1], 0, 0, 0, 0xF0, 0x200, 0, 0x200, 0xF0);
        }
        ObjList_InsertAfterCamera(obj);
    }
    return obj;
}

/* OnUpdate del destello. */
void ScreenFlash_Update(Obj *obj) {
    ScreenFlashCtl *ctl = obj->ctl;

    if (ctl->delay > 0) {
        ctl->delay--;
        return;
    }
    if (ctl->steps > 0) {
        if (ctl->flags & FADE_ON) {
            ctl->r += ctl->stepR;
            ctl->g += ctl->stepG;
            ctl->b += ctl->stepB;
            setRGB0(g_DrawCtx.bufIdx + ctl->prim, ctl->r, ctl->g, ctl->b);
        }
        ctl->steps--;
        return;
    }
    setRGB0(g_DrawCtx.bufIdx + ctl->prim, ctl->r, ctl->g, ctl->b);
    if (ctl->hold <= 0) {
        Obj_Delete(obj);
        return;
    }
    ctl->hold--;
}

/* OnDraw del destello. */
void ScreenFlash_Draw(Obj *obj, DrawCtx *ctx) {
    ScreenFlashCtl *ctl = obj->ctl;

    if (ctl->delay == 0) {
        addPrim(ctx->ot, ctx->bufIdx + ctl->prim);
        addPrim(ctx->ot, ctx->bufIdx + ctl->tpage);
    }
}

/* Crea un destello de pantalla. De un color a otro en n pasos. */
s32 ScreenFlash_Create(s32 flags, s32 delay, s32 frames, s32 hold, u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1) {
    Obj *obj;
    ScreenFlashCtl *ctl;
    s32 dr, dg, db;
    DrawCtx *ctx;

    obj = Obj_Create(0, sizeof(ScreenFlashCtl), -1, 0, 0, 0, 0, 0);
    if (obj != NULL) {
        /* Paso de color por fotograma y dos rectángulos semitransparentes que cubren la pantalla, uno por búfer, con
           su página de mezcla aditiva. */
        dr = (r1 - r0) / (s16)frames;
        dg = (g1 - g0) / (s16)frames;
        ctl = obj->ctl;
        db = (b1 - b0) / (s16)frames;
        obj->type = TYPE_NONE;
        obj->collideMask = 0;
        obj->onDamage = 0;
        obj->onCollide = 0;
        obj->flags = OBJ_FROZEN;
        obj->flags2 = OBJ2_NO_WALLS | OBJ2_NO_TOUCH | OBJ2_NO_AIM;
        obj->onUpdate = ScreenFlash_Update;
        obj->onDraw = ScreenFlash_Draw;
        obj->onDelete = SimpleObjectDeleteHandler;
        ctl->flags = flags;
        ctl->delay = delay;
        ctl->steps = frames;
        ctl->hold = hold;
        ctl->r = r0;
        ctl->g = g0;
        ctl->b = b0;
        ctl->stepR = dr;
        ctl->stepG = dg;
        ctl->stepB = db;
        SetPolyF4(&ctl->prim[0]);
        SetPolyF4(&ctl->prim[1]);
        SetSemiTrans(&ctl->prim[0], 1);
        SetSemiTrans(&ctl->prim[1], 1);
        ctx = &g_DrawCtx;
        setRGB0(&ctl->prim[0], r0, g0, b0);
        setRGB0(&ctl->prim[1], r0, g0, b0);
        setXY4(&ctl->prim[0], 0, 0, ctx->viewW - 1, 0, 0, ctx->viewH - 1, ctx->viewW - 1, ctx->viewH - 1);
        setXY4(&ctl->prim[1], 0, 0, ctx->viewW - 1, 0, 0, ctx->viewH - 1, ctx->viewW - 1, ctx->viewH - 1);
        SetDrawTPage(&ctl->tpage[0], ((u8) ctx->drawEnv[0][0].dfe), ctx->drawEnv[0][0].dtd,
                     ((u16 (*)(s32, s32, s32, s32)) GetTPage)(2, 1, 0, 0));
        SetDrawTPage(&ctl->tpage[1], ((u8) ctx->drawEnv[0][0].dfe), ctx->drawEnv[0][0].dtd,
                     ((u16 (*)(s32, s32, s32, s32)) GetTPage)(2, 1, 0, 0));
        ObjList_InsertAfterCamera(obj);
    }
    return (s32)obj;
}

#ifndef LEVEL2P
ASM_PAD(1);
#endif
