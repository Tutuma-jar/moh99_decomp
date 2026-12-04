/* Trozos y fuentes de humo. */
#include "game.h"

extern s32 g_NumDebris;
extern u8 g_SmokePuffCount;
extern s16 g_SmokeTexU;

/* OnDraw de los trozos: un cuadrado o triángulo girado por cada uno (a mano con el GTE) y el humo con Sprite_Draw. */
void Debris_Draw(Obj *obj, DrawCtx *ctx) {
    SVECTOR sv[4];
    u8 col[4];
    VECTOR pos;
    u8 *end;
    DebrisCtl *ctl;
    u32 *ot;
    POLY_FT4 *prim;
    DebrisGroup *grp;
    DebrisPart *parts;
    s32 i;
    u16 texX, clutX, clutY;
    s32 flag;
    Scratch190 *sc = (Scratch190 *) SCRATCHPAD(0x190);

    ctl = obj->ctl;
    ot = ctx->ot;
    grp = &ctl->chunks;
    parts = grp->parts;
    prim = Prim_Begin(ctx->bufIdx, &end);
    end -= sizeof(POLY_FT4);
    if (end < (u8 *) prim) {
        return;
    }
    if (ctl->chunksDone == 0) {
        u16 texY;
        u16 texW;
        u16 texH;
        s32 n = 1;
        u16 blend = grp->blend;

        texX = grp->texX;
        texY = grp->texY;
        clutX = grp->clutX;
        clutY = grp->clutY;
        texW = grp->texW;
        texH = grp->texH;
        if (blend != 0) {
            n = blend - 1;
        }
        {
            Vec3 scale;
            Vec3 v = {0, 0, 0};

            setVec3(&v, grp->scale, grp->scale, grp->scale);
            scale = v;
            i = 0;
            WHILE(i < grp->count) {
                if ((parts->flags & DEBRIS_USED) && parts->wait == 0) {
                    s32 w = parts->w;
                    s32 h = parts->h;

                    sv[0].vz = sv[1].vz = sv[2].vz = sv[3].vz = 0;
                    sv[0].vx = sv[2].vx = -w;
                    sv[0].vy = sv[1].vy = -h;
                    sv[1].vx = sv[3].vx = w;
                    sv[2].vy = sv[3].vy = h;
                    setVector(&pos, parts->ang.x << 16, parts->ang.y << 16, parts->ang.z << 16);
                    Gte_SetPosRotScale(&parts->pos, &pos, &scale);
                    gte_ldv3(&sv[0], &sv[1], &sv[2]);
                    gte_rtpt();
                    SetPolyFT4(prim);
                    setUV4(prim, (texX & 0x3F) << 2, texY, ((texX & 0x3F) << 2) + texW, texY,
                           (texX & 0x3F) << 2, texY + texH, ((texX & 0x3F) << 2) + texW, texY + texH);
                    gte_stflg(sc);
                    if (sc->flag >= 0) {
                        gte_stsxy3_at(sc, 0x2C, 0x30, 0x34);
                        gte_stsz(&sc->z);
                        gte_ldv0(&sv[3]);
                        gte_rtps();
                        prim->clut = GetClut(clutX, clutY);
                        if (blend != 0) {
                            SetSemiTrans(prim, 1);
                        }
                        if (sc->z >= 0 && (sc->z >> 4) < 0x200) {
                            prim->tpage = getTPage(0, n, texX, texY);
                            gte_getflg(flag);
                            gte_stsxy(&sc->sxy3);
                            if (parts->tri != 0) {
                                setXY4(prim, SCR_XY(sc, 0).x, SCR_XY(sc, 0).y, SCR_XY(sc, 1).x, SCR_XY(sc, 1).y,
                                       SCR_XY(sc, 2).x, SCR_XY(sc, 2).y, SCR_XY(sc, 2).x, SCR_XY(sc, 2).y);
                            } else {
                                setXY4(prim, SCR_XY(sc, 0).x, SCR_XY(sc, 0).y, SCR_XY(sc, 1).x, SCR_XY(sc, 1).y,
                                       SCR_XY(sc, 2).x, SCR_XY(sc, 2).y, SCR_XY(sc, 3).x, SCR_XY(sc, 3).y);
                            }
                            setRGB0(prim, parts->r, parts->g, parts->b);
                            sc->z -= 0xA0;
                            if (sc->z < 0) {
                                sc->z = 0;
                            }
                            addPrim(&ot[sc->z >> 4], prim);
                            prim++;
                            if (end < (u8 *) prim) {
                                break;
                            }
                        }
                    }
                }
                i++;
                parts++;
            }
        }
    }
    if (!(end < (u8 *) prim)) {
        grp = &ctl->smoke;
        parts = grp->parts;
        if (ctl->smokeDone == 0) {
            SpriteDesc spr;

            spr.x0 = 0;
            spr.texX = grp->texX;
            spr.texY = grp->texY;
            spr.frameStep = grp->frameStep;
            spr.clutX = grp->clutX;
            spr.clutY = grp->clutY;
            spr.texW = grp->texW;
            spr.texH = grp->texH;
            spr.blend = grp->blend;
            spr.numFrames = 1;
            spr.frame = 0;
            spr.frameTimer = 0;
            for (i = 0; i < grp->count; i++, parts++) {
                if ((parts->flags & DEBRIS_USED) && parts->wait == 0) {
                    col[0] = col[1] = col[2] = parts->life << 1;
                    setWH(&spr, parts->w, parts->h);
                    if (Sprite_Draw(&parts->pos, grp->scale >> 4, parts->ang.z, col, &spr, ctx, prim, 4, 0, 0,
                                    1) != 0) {
                        prim++;
                        if (end < (u8 *) prim) {
                            break;
                        }
                    }
                }
            }
        }
    }
    Prim_End(prim);
}

/* Avanza los trozos o el humo. Caen, frenan y giran. */
s32 Debris_UpdateParts(Obj *unused, DebrisGroup *debris) {
    s32 i;
    DebrisPart *parts = debris->parts;

    debris->state = 2;
    for (i = 0; i < debris->count; i++, parts++) {
        if (!(parts->flags & DEBRIS_DEAD)) {
            if (parts->life != 0) {
                parts->life--;
            } else {
                parts->flags = DEBRIS_DEAD;
            }
            if (parts->wait != 0) {
                parts->wait--;
                debris->state = 1;
            } else {
                if (abs(parts->vel.y) < abs(debris->maxFall) && debris->gravity != 0) {
                    parts->vel.y += debris->gravity;
                }
                parts->pos.x += parts->vel.x;
                parts->pos.y += parts->vel.y;
                parts->pos.z += parts->vel.z;
                BRAKE_TO_0(parts->vel.z, debris->drag);
                BRAKE_TO_0(parts->vel.x, debris->drag);
                parts->ang.x += parts->spinX;
                parts->ang.y += parts->spinY;
                parts->ang.z += parts->spinZ;
                debris->state = 1;
            }
        }
    }
    return 1;
}

/* OnUpdate de los trozos. */
void Debris_Update(Obj *obj) {
    s32 val;
    s32 state;
    Obj *self; /* el mismo objeto, copiado antes de cada llamada */
    DebrisGroup *debris;
    DebrisCtl *ctl;

    ctl = obj->ctl;
    val = 2;
    state = ctl->chunks.state;
    debris = &ctl->chunks;
    /* Cada grupo (trozos y humo) se avanza hasta que acaba (estado 2); con los dos acabados, el objeto se borra. */
    if (state == 2) {
        val = 1;
        ctl->chunksDone = 1;
    } else {
        self = obj;
        Debris_UpdateParts(self, debris);
    }
    state = ctl->smoke.state;
    val = 2;
    debris = &ctl->smoke;
    if (state == 2) {
        val = 1;
        ctl->smokeDone = 1;
    } else {
        self = obj;
        Debris_UpdateParts(self, debris);
    }
    val = ctl->smokeDone;
    if (val != 0) {
        val = ctl->chunksDone;
        if (val != 0) {
            self = obj;
            Obj_Delete(self);
        }
    }
}

#ifdef LEVEL2P
/* OnDelete de los trozos. Descuenta uno y borra el objeto. */
void Debris_OnDelete(Obj *obj) {
    g_NumDebris -= 1;
    SimpleObjectDeleteHandler(obj);
}
#endif

/* Crea el efecto de un impacto en at: `count` trozos grises (col + azar de colRnd) que salen de ±spread con velocidad
 * de -speed a -speed + 2 · speedRnd en cada eje y, si smoke, numSmoke nubes de humo que suben. */
s32 Debris_Create(Vec3 *at, s32 spread, s32 count, s32 speed, s32 speedRnd, u8 col, u8 colRnd, s16 texX, s16 texY,
        s16 clutX, s16 clutY, s16 texSize, s32 scale, s32 smoke, s32 numSmoke) {
    Obj *obj;
#ifndef LEVEL2P
    s32 size = count * sizeof(DebrisPart) + sizeof(DebrisCtl);

#else
    s32 size;

    if (g_NumDebris >= 5) {
        return 0;
    }
    size = count * sizeof(DebrisPart) + sizeof(DebrisCtl);
#endif
    /* Bloque: la cabecera, los trozos y, detrás, las nubes de humo. En LEVEL2P, como mucho 5 impactos a la vez. */
    if (smoke) {
        size += numSmoke * sizeof(DebrisPart);
    }
    obj = Obj_Create(0, size, -1, 0, 0, 0, 0, 0);
    if (obj != NULL) {
        DebrisCtl *ctl;
        DebrisPart *q;
        DebrisGroup *d;
        s32 i;

        obj->type = TYPE_EXPLOSION;
        obj->offscreenFrames = 0xB4;
        obj->offscreenLeft = 0xB4;
        obj->onUpdate = Debris_Update;
        obj->onDraw = Debris_Draw;
        ctl = obj->ctl;
        obj->state = 0;
        obj->flags = OBJ_DELETE_OFFSCREEN | OBJ_FROZEN | OBJ_CULL_DRAW;
        obj->onDamage = NULL;
        obj->onCollide = NULL;
#ifndef LEVEL2P
        obj->onDelete = SimpleObjectDeleteHandler;
#else
        obj->onDelete = Debris_OnDelete;
#endif
        obj->onGround = 0;
        obj->flags2 |= OBJ2_NO_WALLS | OBJ2_NO_TOUCH | OBJ2_NO_AIM;
        obj->pos = *at;
        obj->prevPos = obj->pos;
        /* Trozos: caen con gravedad y rozamiento, viven de 25 a 34 fotogramas, giran, y casi la mitad son
           triángulos. */
        d = &ctl->chunks;
        ctl->chunksDone = 0;
        ctl->smokeDone = 0;
        d->count = count;
        d->parts = (DebrisPart *) (ctl + 1);
        d->state = 1;
        q = (DebrisPart *) (ctl + 1);
        d->scale = scale;
        d->drag = 0x20000;
        d->gravity = 0x20000;
        d->maxFall = 0x4B0000;
        d->texX = texX;
        d->texY = texY;
        d->clutX = clutX;
        d->clutY = clutY;
        d->texW = texSize;
        d->texH = texSize;
        d->frameStep = 8;
        d->blend = 0;
        for (i = 0; i < count; i++, q++) {
            u8 v;

            q->flags = 1;
            q->wait = 0;
            q->life = ((rand() * 10) >> 15) + 0x19;
            q->pos.x = obj->pos.x + (RAND_RANGE(-spread, spread << 1) << 16);
            q->pos.y = obj->pos.y + (RAND_RANGE(-spread, spread << 1) << 16);
            q->pos.z = obj->pos.z + (RAND_RANGE(-spread, spread << 1) << 16);
            q->vel.x = RAND_RANGE(-speed, speedRnd << 1) << 16;
            q->vel.y = RAND_RANGE(-speed, speedRnd << 1) << 16;
            q->vel.z = RAND_RANGE(-speed, speedRnd << 1) << 16;
            setVec3(&q->ang, (u32) rand() >> 3, (u32) rand() >> 3, (u32) rand() >> 3);
            q->spinX = 0x96;
            q->spinY = 0x64;
            q->spinZ = 0xC8;
            v = col + RAND_OR0(colRnd);
            q->b = v;
            q->g = v;
            q->r = v;
            q->tri = ((rand() * 100) >> 15) >= 0x33;
            setWH(q, ((rand() * 7) >> 15) + 5, ((rand() * 7) >> 15) + 5);
        }
        if (smoke) {
            s32 j;

            /* Humo: nubes que salen una por fotograma desde el centro y suben despacio. */
            d = &ctl->smoke;
            j = 0;
            d->count = numSmoke;
            d->parts = q;
            d->state = 1;
            d->scale = scale;
            d->drag = 2;
            d->gravity = -4;
            d->maxFall = 0x960000;
            d->texX = 0x3E8;
            d->texY = 0;
            d->clutX = 0x3E0;
            d->clutY = 0xFA;
            d->texW = 0x1F;
            d->texH = 0x1F;
            d->frameStep = 8;
            d->blend = 2;
            for (i = 0; i < numSmoke; i++, q++) {
                q->flags = 1;
                q->wait = j++;
                q->life = inl_Rand(2) + 0x14;
                copyVec3(&q->pos, &obj->pos);
                setVec3(&q->vel, 0, ((-(rand() * 2) >> 15) - 2) << 16, 0);
                setVec3(&q->ang, 0, 0, 0);
                q->spinX = 0;
                q->spinY = 0;
                q->spinZ = 0;
                setWH(q, 5, 6);
            }
        } else {
            d = &ctl->smoke;
            d->count = 0;
            d->parts = NULL;
            d->state = 2;
        }
        ObjList_InsertAfterCamera(obj);
#ifdef LEVEL2P
        g_NumDebris++;
#endif
    }
    return (s32) obj;
}

/* Dibuja las partículas del objeto de humo. */
void SmokeObj_DrawPuffs(SmokeEmitter *smoke, DrawCtx *ctx, Scratch190 *sc) {
    u8 *ot;
    s32 i;
    s32 flag;
    u16 sizeY;
    SVECTOR *v0;
    SVECTOR *vecB;
    u16 puffSizeX = smoke->puffSizeX;

    ot = (u8 *) ctx->ot;
    /* Esquina de la nube: su tamaño por los ejes x e y de la cámara (la y, por la proporción de la pantalla). */
    sizeY = (smoke->puffSizeY * 0x600) / 960;
    sc->vecA.vx = (puffSizeX * ctx->cam.m.m[0][0]) >> 12;
    sc->vecA.vy = (puffSizeX * ctx->cam.m.m[0][1]) >> 12;
    sc->vecA.vz = (puffSizeX * ctx->cam.m.m[0][2]) >> 12;
    sc->vecA.vx += (sizeY * ctx->cam.m.m[1][0]) >> 12;
    sc->vecA.vy += (sizeY * ctx->cam.m.m[1][1]) >> 12;
    g_SmokePuffCount = 0;
    sc->vecA.vz += (sizeY * ctx->cam.m.m[1][2]) >> 12;
    v0 = &sc->v0;
    i = 0;
    vecB = &sc->vecB;
    for (;; i++) {
        SmokePuff *puff;
        POLY_FT4 *prim;
        s32 dx;
        s32 dy;
        s32 gray;
        s32 x;
        s32 y;
        s32 z;

        if (i >= 20) {
            break;
        }
        puff = &smoke->puffs[i];
        if (!(puff->flags & PUFF_USED)) {
            continue;
        }
        /* Proyecta el centro y la esquina de cada nube viva. */
        x = puff->pos.x >> 16;
        y = puff->pos.y >> 16;
        z = puff->pos.z >> 16;
        setVector(v0, x, y, z);
        g_SmokePuffCount++;
        setVector(&sc->vecB, sc->vecA.vx + x, sc->vecA.vy + y, sc->vecA.vz + z);
        gte_ldv3(v0, vecB, vecB);
        gte_rtpt();
        prim = &smoke->prim[i][ctx->frame];
        /* Textura animada: cambia de imagen cada `texFrameTime` fotogramas. */
        if (smoke->texFrames >= 2) {
            if (puff->frameTime < 2 || g_Paused != 0) {
                g_SmokeTexU = smoke->texU + puff->frame * 8;
                setUV4(prim, ((u8) g_SmokeTexU & 0x3F) * 4, smoke->texV, ((u8) g_SmokeTexU & 0x3F) * 4 + 0x1F,
                       smoke->texV, ((u8) g_SmokeTexU & 0x3F) * 4, smoke->texV + 0x1F,
                       ((u8) g_SmokeTexU & 0x3F) * 4 + 0x1F, smoke->texV + 0x1F);
            }
            if (g_Paused == 0) {
                puff->frameTime++;
                if (puff->frameTime >= smoke->texFrameTime) {
                    puff->frameTime = 0;
                    puff->frame++;
                    if (puff->frame >= smoke->texFrames) {
                        puff->frame = 0;
                    }
                }
            }
        }
        gte_getflg_n(flag);
        if (flag < 0) {
            continue;
        }
        gte_stsz(&sc->z);
        sc->z -= 0x80;
        gte_stsxy3_at(sc, 0x2C, 0x30, 0x34);
        if (sc->z < 0) {
            continue;
        }
        if ((sc->z >> 4) >= 0x200) {
            continue;
        }
        /* Gris de 16 · la vida que le queda, en un byte (con más de 15 da la vuelta); `corners` gira el orden de las
           esquinas (la textura, de 90 en 90°). */
        dx = (u16) SCR_XY(sc, 1).x - sc->sx0;
        dy = (u16) SCR_XY(sc, 1).y - sc->sy0;
        gray = puff->life << 4;
        setRGB0(prim, gray, gray, gray);
        switch (smoke->corners) {
        case 0:
            setXY4(prim, sc->sx0 - dx, sc->sy0 - dy, sc->sx0 + dx, sc->sy0 - dy,
                    sc->sx0 - dx, sc->sy0 + dy, sc->sx0 + dx, sc->sy0 + dy);
            break;
        case 1:
            setXY4(prim, sc->sx0 + dx, sc->sy0 - dy, sc->sx0 + dx, sc->sy0 + dy,
                    sc->sx0 - dx, sc->sy0 - dy, sc->sx0 - dx, sc->sy0 + dy);
            break;
        case 2:
            setXY4(prim, sc->sx0 - dx, sc->sy0 + dy, sc->sx0 - dx, sc->sy0 - dy,
                    sc->sx0 + dx, sc->sy0 + dy, sc->sx0 + dx, sc->sy0 - dy);
            break;
        case 3:
            setXY4(prim, sc->sx0 + dx, sc->sy0 + dy, sc->sx0 - dx, sc->sy0 + dy,
                    sc->sx0 + dx, sc->sy0 - dy, sc->sx0 - dx, sc->sy0 - dy);
            break;
        }
        addPrim(ot + (sc->z >> 4) * 4, prim);
    }
    g_SmokePuffCount += 0; /* sin efecto: solo queda la lectura */
}

/* OnDraw del emisor de humo suelto. */
void SmokeObj_Draw(Obj *obj, DrawCtx *ctx) {
    s16 *pos = (s16 *)SCRATCHPAD(0x1CC);
    SmokeEmitter *smoke = obj->ctl;
    s32 x = obj->pos.x >> 16;
    s32 y = obj->pos.y >> 16;
    s32 z = obj->pos.z >> 16;
    void *m;

    pos[0] = x;
    pos[1] = y;
    pos[2] = z;
    m = &ctx->cam.m;
    gte_SetRotMatrix(m);
    gte_SetTransMatrix(m);
    SmokeObj_DrawPuffs(smoke, ctx, (Scratch190 *) SCRATCHPAD(0x190));
}

/* OnUpdate del emisor de humo suelto. */
void SmokeObj_Update(Obj *obj) {
    SmokeEmitter *smoke;

    smoke = obj->ctl;
    Smoke_SetPos(smoke, obj->pos.x, obj->pos.y, obj->pos.z);
    Smoke_Update(smoke);
}

/* Crea un objeto que solo es un emisor de humo (TYPE_SMOKE): una bocanada por fotograma, repartida en ±spread/2 en x
 * y z, que sube y vive 20 fotogramas. */
Obj *SmokeObj_Create(s16 spread, s32 unused, s32 unused2, s32 unused3) {
    Obj *obj = Obj_Create(0, sizeof(SmokeEmitter), -1, 0, 2, 0, 0, 0);

    if (obj != NULL) {
        SmokeEmitter *smoke;

        obj->type = TYPE_SMOKE;
        obj->onUpdate = SmokeObj_Update;
        obj->onDraw = SmokeObj_Draw;
        obj->onDelete = SimpleObjectDeleteHandler;
        smoke = obj->ctl;
        obj->onDamage = 0;
        obj->onCollide = 0;
        smoke->unusedB48 = 0;
        Smoke_Init(smoke, 0x42, 0x7FFF, 0, 0, 1, 0, -0x32, -0x64, -0x32, 0x64, 0x14, 0x64, spread, 0, spread, 0, 0x70000,
                   0x14, 0, 0, -0x800, 0, 0x18000, 0xF0000, 0, 0, 4, 5, 0x28);
        Smoke_SetTexture(smoke, 0x360, 0x1C0, 0x1F, 0x1F, 0x370, 0x1FD, 2);
        obj->flags2 = (obj->flags2 | OBJ2_NO_AIM);
    }
    return obj;
}

/* SmokeObj_Update sin caducidad. */
void SmokeSource_Update(Obj *obj) {
    ((SmokeEmitter *) obj->ctl)->remaining = 0x7FFF;
    SmokeObj_Update(obj);
}

/* Crea un objeto de humo que no se acaba. */
Obj *SmokeSource_Create(void) {
    Obj *obj = SmokeObj_Create(0xF, 1, 100, 1);

    if (obj != NULL) {
        obj->onUpdate = SmokeSource_Update;
        Obj_SetVar(obj, 0, 0);
        Obj_SetVar(obj, 2, 0);
        Obj_SetVar(obj, 3, 0);
    }
    return obj;
}
