/* Explosión. */
#include "game.h"

extern u8 g_ExplosionLightAge;

/* La misma con la abs de libc. */
static inline s32 inl_DistAbs(SVECTOR *d) {
    s32 x;
    s32 y;
    s32 z;
    s32 t;

    x = abs(d->vx);
    y = abs(d->vy);
    z = abs(d->vz);
    if (x < y) {
        t = x;
        x = y;
        y = t;
    }
    if (x < z) {
        t = x;
        x = z;
        z = t;
    }
    y += z;
    x += y >> 2;
    return x;
}

/* Descriptor de imagen de un grupo de partículas. */
static __inline__ void inl_SetupSprite(SpriteDesc *d, SprGroup *grp) {
    d->x0 = 0;
    d->texX = grp->texX;
    d->texY = grp->texY;
    d->frameStep = grp->frameStep;
    d->clutX = grp->clutX;
    d->clutY = grp->clutY;
    d->texW = grp->texW;
    d->texH = grp->texH;
    d->blend = grp->blend;
    d->numFrames = 1;
    d->frame = 0;
    d->frameTimer = 0;
}

/* onDraw de la explosión: los sprites del fuego y luego los del humo, mientras quepan en el búfer de primitivas. */
void Explosion_Draw(Obj *obj, DrawCtx *ctx) {
    u8 rgb[4];
    SpriteDesc d;
    u8 *lim;
    ExplosionCtl *ctl;
    SprGroup *grp;
    SprPart *part;
    s32 i;
    POLY_FT4 *prim;
    s32 bright;

    ctl = obj->ctl;
    grp = &ctl->fire;
    part = grp->parts;
    prim = Prim_Begin(ctx->bufIdx, &lim);
    lim -= 0x28;
    if (lim < (u8 *) prim) {
        return;
    }
    /* Fuego: los sprites ya en marcha; al apagarse tiran a rojo (el verde y el azul bajan antes y, al pasar de cero,
       se quedan en 0). */
    if (ctl->fireDone == 0) {
        inl_SetupSprite(&d, grp);
        for (i = 0; i < grp->count; i++, part++) {
            if (part->state == SPR_DONE || part->delay > 0) {
                continue;
            }
            bright = part->bright >> 16;
            if (part->state == SPR_FADES) {
                rgb[0] = bright;
                rgb[1] = bright - 10;
                if (rgb[1] > 0x80) {
                    rgb[1] = 0;
                }
                rgb[2] = bright - 15;
                if (rgb[2] > 0x80) {
                    rgb[2] = 0;
                }
            } else {
                rgb[0] = rgb[1] = rgb[2] = bright;
            }
            setWH(&d, part->w, part->h);
            if (Sprite_Draw(&part->pos, grp->scale >> 4, part->angle, rgb, &d, ctx, prim, 4, 0, 0, 1) != 0) {
                prim++;
                if (lim < (u8 *) prim) {
                    break;
                }
            }
        }
    }
    /* Humo: gris según su brillo. */
    if (lim >= (u8 *) prim) {
        grp = &ctl->smoke;
        part = grp->parts;
        if (ctl->smokeDone == 0) {
            inl_SetupSprite(&d, grp);
            for (i = 0; i < grp->count; i++, part++) {
                if (part->state == SPR_DONE || part->delay > 0) {
                    continue;
                }
                bright = part->bright >> 16;
                rgb[0] = rgb[1] = rgb[2] = bright;
                setWH(&d, part->w, part->h);
                if (Sprite_Draw(&part->pos, grp->scale >> 4, part->angle, rgb, &d, ctx, prim, 4, 0, 0, 1) != 0) {
                    prim++;
                    if (lim < (u8 *) prim) {
                        break;
                    }
                }
            }
        }
    }
    Prim_End(prim);
}

/* Avanza los sprites de un grupo de la explosión (fuego o humo): movimiento y ciclo de brillo de cada uno; deja
   `grp->state` a 2 cuando ya no queda ninguno activo. */
s32 Explosion_UpdateParts(Obj *unused, SprGroup *grp) {
    s32 i;
    SprPart *part = grp->parts;

    grp->state = 2;
    i = 0;
    WHILE(i < grp->count) {
        /* Un sprite que aún espera para salir; luego avanza con gravedad y frenado en el plano. */
        if (part->delay != 0) {
            part->delay--;
            grp->state = 1;
        } else {
            if (grp->gravity != 0) {
                part->vel.y += grp->gravity;
            }
            part->pos.x += part->vel.x;
            part->pos.y += part->vel.y;
            part->pos.z += part->vel.z;
            BRAKE_TO_0(part->vel.z, grp->drag);
            BRAKE_TO_0(part->vel.x, grp->drag);
            part->angle += part->spin;
            /* Crece en brillo hasta el máximo, se mantiene y se apaga; los de fuego (kind bit 0) dejan de contar en
               `live` y cambian algo de tamaño al empezar a apagarse, y suben mientras se apagan. */
            switch (part->state) {
            case SPR_GROWS:
                part->bright += part->growRate;
                if (part->bright >= part->maxBright) {
                    part->state = SPR_HOLDS;
                    part->bright = part->maxBright;
                }
                grp->state = 1;
                break;
            case SPR_HOLDS:
                if (--part->holdLeft == 0) {
                    part->state = SPR_FADES;
                    if (part->kind & 1) {
                        grp->live--;
                        part->w += ((rand() * 20) >> 15) - 10;
                        part->h += ((rand() * 20) >> 15) - 10;
                    }
                }
                grp->state = 1;
                break;
            case SPR_FADES:
                part->bright -= part->fadeRate;
                if (part->bright <= 0) {
                    part->state = SPR_DONE;
                    part->bright = 0;
                }
                if (part->kind & 1) {
                    part->vel.y -= 0x8000;
                }
                grp->state = 1;
                break;
            }
            /* El fuego se hincha hasta 170 mientras no se apaga. */
            if ((part->kind & 1) && part->state != SPR_DONE && part->state != SPR_FADES) {
                s32 r = inl_Rand(4) + 12;

                if (part->w < 0xAA) {
                    part->w += r;
                }
                if (part->h < 0xAA) {
                    part->h += r;
                }
            }
        }
        i++;
        part++;
    }
    return 1;
}

/* OnUpdate de la explosión. Sacude la cámara y el mando según la distancia y avanza sus imágenes. */
void Explosion_Update(Obj *obj) {
    u8 c1[8];
    u8 c2[8];
    ExplosionCtl *ctl;
    SprGroup *grp;

    ctl = obj->ctl;
    grp = &ctl->fire;
    /* En el primer fotograma: chispas (Burst_Spawn) y temblor de cámara y mando según lo cerca que esté el jugador
       (los dos en LEVEL2P). */
    if (grp->burstDelay != 0 && --grp->burstDelay <= 0) {
        s32 a;
        s32 k;
        Obj *camera;
        SVECTOR d;
        s32 dist;

        d = (SVECTOR) {(g_pPlayerObj->pos.x - obj->pos.x) >> 16, 0, (g_pPlayerObj->pos.z - obj->pos.z) >> 16};
        c1[0] = c1[1] = c1[2] = 0x40;
        c2[0] = c2[1] = c2[2] = 0x20;
        Burst_Spawn((s32 *) &obj->pos, &obj->hitNormal, Obj_GetVar(0, obj), 5, 3, 2, c1, c2);
        grp->burstDelay = 0;
#ifndef LEVEL2P
        dist = inl_DistAbs(&d);
        if (dist < 3000) {
            s32 k = (3000 - dist) >> 4;

            Camera_Shake(g_pCameraObj, k, 10);
#else
        a = inl_DistAbs(&d);
        if (a < 3000) {
            camera = inl_ObjFromHandle(((PlayerCtl *) g_pPlayerObj->ctl)->hCamera);
            k = 3000;
            k -= a;
            k >>= 4;
            Camera_Shake(camera, k, 10);
#endif
            PadSetVibration(0, 0, k, 10, 1);
        }
#ifndef LEVEL2P
    }
    if (grp->live <= 0) {
        /* Acabada, deja de chocar: sin radio ni piezas. Quitar OBJ2_NO_TOUCH no hace nada: Explosion_Create no lo pone. */
        obj->boundRadius = 0;
        obj->numParts = 0;
        obj->flags2 &= ~OBJ2_NO_TOUCH;
#else
        if (g_pPlayerObj2 != NULL) {
            setVector(&d, (g_pPlayerObj2->pos.x - obj->pos.x) >> 16, 0, (g_pPlayerObj2->pos.z - obj->pos.z) >> 16);
            a = inl_DistAbs(&d);
            if (a < 3000) {
                camera = inl_ObjFromHandle(((PlayerCtl *) g_pPlayerObj2->ctl)->hCamera);
                k = 3000;
                k -= a;
                k >>= 4;
                Camera_Shake(camera, k, 10);
                PadSetVibration(1, 0, k, 10, 1);
            }
        }
    }
    if (obj->parts->damage > 0) {
        obj->parts->damage = inl_Max(0x8000, obj->parts->damage - 0x109555);
#endif
    }
    /* Avanzan fuego y humo; acabados los dos, se borra. En LEVEL2P el daño baja cada fotograma y se apaga con el
       fuego; en LEVEL deja de dañar cuando no queda fuego vivo. */
    if (grp->state != 2) {
        Explosion_UpdateParts(obj, grp);
        if (grp->state == 2) {
            ctl->fireDone = 1;
#ifdef LEVEL2P
            obj->parts->damage = 0;
            obj->boundRadius = 0;
            obj->numParts = 0;
            obj->flags2 &= ~OBJ2_NO_TOUCH;
#endif
        }
    }
    grp = &ctl->smoke;
    if (grp->state == 2) {
        ctl->smokeDone = 1;
    } else {
        Explosion_UpdateParts(obj, grp);
    }
    if (ctl->smokeDone != 0 && ctl->fireDone != 0) {
        Obj_Delete(obj);
    }
    /* La luz dinámica crece 8 fotogramas y luego se apaga poco a poco. */
    if (g_pDynLightObj == obj) {
        s16 h;

        if (g_ExplosionLightAge < 8) {
            g_ExplosionLightAge++;
            {
                h = g_DynLight.radius + 0xAF;
                g_DynLight.r += 8;
                g_DynLight.g += 3;
                g_DynLight.b += 1;
                g_DynLight.radius = h;
                g_DynLight.radiusSq = h * h;
            }
        } else {
            g_DynLight.r -= 4;
            g_DynLight.g -= 3;
            if (g_DynLight.b != 0) {
                g_DynLight.b--;
            }
            h = g_DynLight.radius - 0x4B;
            g_DynLight.radius = h;
            g_DynLight.radiusSq = h * h;
            if (ctl->fireDone != 0) {
                g_pDynLightObj = NULL;
                g_ExplosionLightAge = 0;
            }
        }
    }
}

/* OnDelete de la explosión. */
void Explosion_OnDelete(Obj *obj) {
    RenderObj *ownRender;
    RenderObj *mdl = obj->render;

    if (mdl != 0) {
        FreeRenderObject(mdl, obj, 2);
        ownRender = obj->parts->ownRender;
        if (ownRender != 0) {
            free(ownRender);
        }
    } else {
        RenderObj *mdl2;

        mdl2 = obj->parts->ownRender;
        if (mdl2 != 0) {
            FreeRenderObject(mdl2, NULL, 2);
            ownRender = obj->parts->ownRender;
            free(ownRender);
        }
    }
    SimpleObjectDeleteHandler(obj);
}

/* Normal de impacto de una explosión: hacia ang, con 0x28 de largo. */
static inline void inl_SetHitNormal(Obj *obj, s32 ang) {
    s32 x = (rsin(ang) << 16) / 4096 * 0x28;
    s32 z = (rcos(ang) << 16) / 4096 * 0x28;

    setVector(&obj->hitNormal, x >> 16, 0, z >> 16);
}

/* Crea una explosión (tipo 0x31) donde está src o, sin él, donde dice def: numFire imágenes de fuego y numSmoke de humo
 * que salen de ±spread, daño en un radio de spread · radiusMul y la luz dinámica. */
Obj *Explosion_Create(Obj *src, s32 numFire, s32 numSmoke, s32 spread, s32 scale, s32 var0, s32 damage, s32 radiusMul,
                      EntityDef *def) {
    Obj *obj;
    s32 i;
    s32 smokeSpread;
    s32 acc = 0;

    smokeSpread = spread;
    obj = Obj_Create(0, (numFire + numSmoke + 1) * sizeof(SprPart) + sizeof(ExplosionCtl), -1, 0, 1, 0, 0, 0);
    if (obj != NULL) {
        ExplosionCtl *ctl;
        SprGroup *grp;
        SprPart *part;

        /* Objeto quieto en el sitio del que estalla (o de la entidad) con su normal de choque. La cuenta de 0xB4
           fotogramas fuera de pantalla no llega a correr (Explosion_Draw no marca Obj.seen): se borra al acabar el
           fuego y el humo (Explosion_Update). */
        obj->type = TYPE_EXPLOSION;
        obj->offscreenFrames = 0xB4;
        obj->offscreenLeft = 0xB4;
        obj->onUpdate = Explosion_Update;
        obj->onDraw = Explosion_Draw;
        obj->onDamage = Obj_DefaultOnDamage;
        ctl = obj->ctl;
        obj->state = 0;
        obj->flags = OBJ_DELETE_OFFSCREEN | OBJ_FROZEN | OBJ_EXPLOSION | OBJ_CULL_DRAW;
        obj->collideMask = OBJ_PLAYER | OBJ_ENEMY | OBJ_DOG | OBJ_PROP | OBJ_SCENE | OBJ_GRENADE | OBJ_TARGET;
        obj->onCollide = NULL;
        obj->onDelete = Explosion_OnDelete;
        obj->onGround = 0;
        obj->flags2 |= OBJ2_NO_WALLS | OBJ2_NO_AIM;
        if (src != NULL) {
            obj->pos = src->pos;
            obj->shotWeapon = src->shotWeapon;
            obj->flags2 |= src->flags2 & OBJ2_HIT_COUNTED;
            if (src->hitNormal.vx == 0 && src->hitNormal.vy == 0 && src->hitNormal.vz == 0) {
                inl_SetHitNormal(obj, (src->rot.y >> 16) + 0x800);
            } else {
                obj->hitNormal = src->hitNormal;
            }
        } else {
            if (def == NULL) {
                goto fail;
            }
            setVec3(&obj->pos, def->pos.vx << 16, def->pos.vy << 16, def->pos.vz << 16);
            obj->shotWeapon = -1;
            inl_SetHitNormal(obj, def->rot.vy + 0x800);
        }
        obj->prevPos = obj->pos;
        Obj_SetVar(obj, 0, var0);
        /* Fuego: numFire imágenes repartidas en ±spread. El retardo quería crecer al azar, pero rand() >> 15 es
           siempre 0: salen todas a la vez (así en el original). */
        grp = &ctl->fire;
        ctl->fireDone = 0;
        ctl->smokeDone = 0;
        grp->count = numFire;
        grp->live = numFire;
        grp->parts = (SprPart *) (ctl + 1);
        part = (SprPart *) (ctl + 1);
        grp->state = 1;
        grp->scale = scale;
        grp->drag = 0xF0000;
        grp->gravity = -0x200;
        grp->burstDelay = 1;
        grp->texX = 0x3E0;
        grp->texY = 0x20;
        grp->clutX = 0x3E0;
        grp->clutY = 0xFF;
        grp->texW = 0x3F;
        grp->texH = 0x3F;
        grp->frameStep = 0x10;
        grp->blend = 2;
        for (i = 0; i < numFire; i++, part++) {
            part->state = 3;
            part->bright = 0x50000;
            part->pos.x = obj->pos.x + (RAND_RANGE(-spread, spread << 1) << 16);
            part->pos.y = obj->pos.y + (RAND_RANGE(-spread, spread << 1) << 16);
            part->pos.z = obj->pos.z + (RAND_RANGE(-spread, spread << 1) << 16);
            setVec3(&part->vel, 0, 0, 0);
            part->spin = ((rand() * 0x32) >> 15) - 0x19;
            part->angle = (u32) rand() >> 3;
            part->growRate = 0x140000;
            part->maxBright = 0x400000;
            part->x14 = 0x400000;
            part->holdLeft = 5;
            part->holdTime = 5;
            part->fadeRate = (inl_Rand(2) + 3) << 16;
            setWH(part, (((rand() * 0x64) >> 15) + 0x23) * 2, (((rand() * 0x64) >> 15) + 0x23) * 2);
            part->delay = acc;
            acc += rand() >> 15;
            part->reps = 0;
            part->kind = 1;
        }
        /* Humo: numSmoke imágenes a doble escala y de ciclo más lento (el brillo sube más despacio y se mantiene 45
           fotogramas), que empiezan tras 8 a 27 fotogramas. */
        grp = &ctl->smoke;
        grp->count = numSmoke;
        grp->live = numSmoke;
        grp->parts = part;
        grp->state = 1;
        grp->scale = scale * 2;
        grp->drag = 0x1E0000;
        grp->gravity = -0x2000;
        grp->texX = 0x3E8;
        grp->texY = 0;
        grp->clutX = 0x3E0;
        grp->clutY = 0xFA;
        grp->texW = 0x1F;
        grp->texH = 0x1F;
        grp->frameStep = 8;
        grp->blend = 2;
        for (i = 0; i < numSmoke; i++, part++) {
            part->state = 3;
            part->bright = 0;
            part->pos.x = obj->pos.x + (RAND_RANGE(-smokeSpread, smokeSpread << 1) << 16);
            part->pos.y = obj->pos.y + (RAND_RANGE(-smokeSpread, smokeSpread << 1) << 16);
            part->pos.z = obj->pos.z + (RAND_RANGE(-smokeSpread, smokeSpread << 1) << 16);
            setVec3(&part->vel, 0, 0, 0);
            part->spin = (u32) (rand() * 3) >> 13;
            part->angle = (u32) rand() >> 3;
            part->growRate = 0x50000;
            part->x14 = part->maxBright = (((rand() * 0xA) >> 15) + 0x14) << 16;
            part->holdTime = part->holdLeft = 0x2D;
            part->fadeRate = 0x50000;
            setWH(part, 0x78, 0x78);
            part->delay = ((rand() * 0x14) >> 15) + 8;
            part->reps = 0;
            part->kind = 2;
        }
        /* Una sola pieza de daño (clase 5) de radio spread · radiusMul; en LEVEL2P el daño es siempre 100. */
        obj->boundRadius = spread * 5;
        obj->numParts = 1;
        obj->parts->touched = 0;
        obj->parts->render = 0;
        obj->parts->kind = PART_HIT5;
        obj->parts->baseKind = 5;
#ifndef LEVEL2P
        obj->parts->damage = damage;
        obj->damage = damage;
#else
        obj->parts->damage = 0x640000;
        obj->damage = 0x640000;
#endif
        setVector(&obj->parts->pos, obj->pos.x >> 16, obj->pos.y >> 16, obj->pos.z >> 16);
        obj->parts->radius = spread * radiusMul;
        obj->parts->baseRadius = obj->parts->radius;
        obj->parts->radiusSq = obj->parts->radius * obj->parts->radius;
        if (ObjDef_Find(MODEL_PARTS_OWN) >= 0) {
            if ((obj->parts->ownRender = malloc(sizeof(*obj->parts->ownRender))) != NULL &&
                RenderObj_InitByType(obj->parts->ownRender, MODEL_PARTS_OWN, 0x16, NULL) == 0) {
                /* Así en el original: borra parts[i] (i = numSmoke) en vez de parts[0], que se queda con el bloque
                   liberado. */
                free(obj->parts->ownRender);
                obj->parts[i].ownRender = NULL;
            }
        }
        Obj_CalcPartsBox(obj);
        ObjList_InsertAfterCamera(obj);
        /* Luz dinámica naranja en la explosión; en LEVEL2P la explosión es del jugador que la causó. */
        g_DynLight.r = 0x50;
        g_DynLight.g = 0x28;
        g_DynLight.b = 0xA;
        g_DynLight.radius = 0x96;
        g_DynLight.radiusSq = 0x57E4;
        g_pDynLightObj = obj;
        g_ExplosionLightAge = 0;
        g_DynLightOn = 1;
#ifdef LEVEL2P
        if (src != NULL) {
            if (src->flags2 & OBJ2_PLAYER1) {
                obj->flags2 |= OBJ2_PLAYER1;
            } else if (src->flags2 & OBJ2_PLAYER2) {
                obj->flags2 |= OBJ2_PLAYER2;
            }
        }
        Obj_UpdateMatrix(obj);
        Obj_UpdateBounds(obj);
#endif
        goto end;
    fail:
        free(obj);
    }
    obj = NULL;
end:
    return obj;
}
