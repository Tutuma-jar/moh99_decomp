/* Cohete V2. */
#include "game.h"

extern Obj *g_pV2Light;
extern u8 g_V2Count;

/* Dibuja las partículas del V2. */
void V2_DrawParticles(Obj *obj, DrawCtx *ctx) {
    u8 col[4];
    struct { s16 h[10]; u8 c[4]; } u;
    SVECTOR sv[4];
    POLY_FT4 *end;
    V2Ctl *d;
    SparkEmitter *grp;
    SprPart *ent;
    POLY_FT4 *prim;
    Scratch190 *sc;
    s32 i;
    s32 c;
    s32 h;

    d = obj->ctl;
    grp = &d->blast;
    ent = d->blast.parts;
    prim = Prim_Begin(ctx->bufIdx, &end);
    end--;
    if (end < prim) {
        return;
    }
    /* Estallido: una imagen por partícula viva; las que se apagan (estado 5) pierden más verde y
       azul que rojo (c, c - 10, c - 15) y se enrojecen. */
    if (d->blastDone == 0) {
        u.h[0] = 0;
        u.h[3] = grp->texX;
        u.h[4] = grp->texY;
        u.h[5] = grp->frameStep;
        u.h[6] = grp->clutX;
        u.h[7] = grp->clutY;
        u.h[8] = grp->texW;
        u.h[9] = grp->texH;
        u.c[0] = grp->blend;
        u.c[1] = 1;
        u.c[2] = 0;
        u.c[3] = 0;
        for (i = 0; i < grp->count; i++, ent++) {
            if (ent->state != 6 && ent->delay <= 0) {
                c = ent->bright >> 16;
                if (ent->state == 5) {
                    col[1] = c - 10;
                    col[0] = c;
                    if (col[1] > 0x80) {
                        col[1] = 0;
                    }
                    col[2] = c - 15;
                    if (col[2] > 0x80) {
                        col[2] = 0;
                    }
                } else {
                    col[0] = col[1] = col[2] = c;
                }
                u.h[1] = ent->w;
                u.h[2] = ent->h;
                if (Sprite_Draw(&ent->pos, grp->scale >> 4, ent->angle, col, (SpriteDesc *) &u, ctx, prim, 4, 0, 0,
                                1) != 0) {
                    prim++;
                    if (end < prim) {
                        break;
                    }
                }
            }
        }
    }
    if (!(end < prim)) {
        /* Humo: imágenes grises con su brillo. */
        grp = &d->smoke;
        ent = d->smoke.parts;
        if (d->smokeDone == 0) {
            u.h[0] = 0;
            u.h[3] = grp->texX;
            u.h[4] = grp->texY;
            u.h[5] = grp->frameStep;
            u.h[6] = grp->clutX;
            u.h[7] = grp->clutY;
            u.h[8] = grp->texW;
            u.h[9] = grp->texH;
            u.c[0] = grp->blend;
            u.c[1] = 1;
            u.c[2] = 0;
            u.c[3] = 0;
            for (i = 0; i < grp->count; i++, ent++) {
                if (ent->state != 6 && ent->delay <= 0) {
                    c = ent->bright >> 16;
                    col[0] = col[1] = col[2] = c;
                    u.h[1] = ent->w;
                    u.h[2] = ent->h;
                    if (Sprite_Draw(&ent->pos, grp->scale >> 4, ent->angle, col, (SpriteDesc *) &u, ctx, prim, 4, 0, 0,
                                    1) != 0) {
                        prim++;
                        if (end < prim) {
                            break;
                        }
                    }
                }
            }
        }
    }
    /* Luz de la tobera: un cuadrilátero vertical de 2·lightHalfW por lightCur bajo emitLocal, semitransparente en modo resta
       (abr 2, oscurece lo de detrás). */
    if (d->lightOn != 0 && !(end < prim)) {
        u32 *ot;
        s32 w = d->lightHalfW;

        h = d->lightCur;
        ot = ctx->ot;
        Gte_SetPosRotScale(&obj->pos, &obj->rot, &obj->scale);
        {
            u16 *ps = (u16 *) &d->emitLocal;
            s32 coord = ps[0];

            sv[3].vx = coord;
            sv[2].vx = coord;
            sv[1].vx = coord;
            sv[0].vx = coord;
            sc = (Scratch190 *) SCRATCHPAD(0x190);
            coord = ps[1];
            sv[1].vy = coord;
            sv[0].vy = coord;
            coord = ps[2] - w;
            sv[2].vz = coord;
            sv[0].vz = coord;
            coord = ps[2] + w;
            sv[3].vz = coord;
            sv[1].vz = coord;
            coord = ps[1] + h;
            sv[3].vy = coord;
            sv[2].vy = coord;
        }
        gte_ldv3(&sv[0], &sv[1], &sv[2]);
        gte_rtpt();
        SetPolyFT4(prim);
        setUV4(prim, 0xC0, 0xC0, 0xDF, 0xC0, 0xC0, 0xDF, 0xDF, 0xDF);
        gte_stflg(sc);
        if (!(sc->flag & GTE_FLAG_ANY)) {
            gte_stsxy3_at(sc, 0x2C, 0x30, 0x34);
            gte_stsz(SCRATCHPAD(0x198));
            gte_ldv0(&sv[3]);
            gte_rtps();
            prim->clut = GetClut(0x3F0, 0xF8);
            SetSemiTrans(prim, 1);
            if (sc->z >= 0) {
                if ((sc->z >> 4) >= 0x200) {
                    sc->z = 0x1FD0;
                }
                prim->tpage = getTPage(0, 2, 0x3C0, 0);
                { s32 z; gte_getflg(z); }
                gte_stsxy(SCRATCHPAD(0x1C8));
                setXY4(prim, sc->sx0, sc->sy0, sc->sxy1, SCR_XY(sc, 1).y,
                        sc->sxy2, SCR_XY(sc, 2).y, sc->sxy3, SCR_XY(sc, 3).y);
                setRGB0(prim, 0x80, 0x80, 0x80);
                if (sc->z < 0) {
                    sc->z = 0;
                }
                addPrim(&ot[sc->z >> 4], prim);
                prim++;
            }
        }
    }
    Prim_End(prim);
}

/* Lanza una partícula de humo con velocidad al azar. */
void V2_EmitSmoke(SparkEmitter *emitter, SprPart *part, Obj *obj) {
    V2Ctl *ctl;
    s32 t;

    ctl = obj->ctl;
    /* Desde el punto de humo con dispersión al azar, con velocidad vertical positiva (hacia abajo: +Y baja) que la
       gravedad negativa del emisor frena (en la nube del encendido, de 1 a 2, la vuelve hacia arriba; en la estela, de
       1 a 30, casi todas siguen bajando); tamaño fijo 120 × 120 (solo los estallidos crecen); el
       brillo sube hasta el máximo (20 a 29) y se mantiene 45 fotogramas antes de apagarse, tras una espera de 8 a 27. */
    part->state = 3;
    part->bright = 0;
    part->pos.x = (ctl->smokePos.vx + RAND_SIGNED(ctl->smokeSpread)) << 16;
    t = ctl->smokePos.vy;
    part->pos.y = (ctl->smokeY + t) << 16;
    part->pos.z = (ctl->smokePos.vz + RAND_SIGNED(ctl->smokeSpread)) << 16;
    part->vel.x = RAND_SIGNED(ctl->smokeVel.x) << 16;
    part->vel.y = (ctl->smokeVel.y != 0 ? ((rand() * ctl->smokeVel.y) >> 15) + 1 : 1) << 16;
    part->vel.z = RAND_SIGNED(ctl->smokeVel.z) << 16;
    part->spin = (u32) (rand() * 3) >> 13;
    part->angle = (u32) rand() >> 3;
    part->growRate = 0x50000;
    part->x14 = part->maxBright = (((rand() * 10) >> 15) + 20) << 16;
    part->holdLeft = 45;
    part->holdTime = 45;
    part->fadeRate = 0x50000;
    setWH(part, 120, 120);
    part->delay = ((rand() * 20) >> 15) + 8;
    part->reps = 0xFF;
    part->kind = 2;
}

/* Lanza una partícula del estallido. */
void V2_EmitBlast(SparkEmitter *emitter, SprPart *part, Obj *obj, s32 k) {
    V2Ctl *ctl;

    ctl = obj->ctl;
    part->state = 3;
    part->bright = 0x50000;
    part->pos.x = (ctl->blastPos.vx + RAND_SIGNED((s16) ctl->blastSpread)) << 16;
    {
        s32 y = ctl->blastPos.vy;
        s32 dy = ctl->blastY;

        part->pos.y = (dy + y) << 16; /* en este orden: con `y + dy`, los registros al revés */
    }
    part->pos.z = (ctl->blastPos.vz + RAND_SIGNED((s16) ctl->blastSpread)) << 16;
    part->vel.x = RAND_SIGNED(ctl->blastVel.x) << 16;
    part->vel.y = ctl->blastVel.y != 0 ? ((rand() * ctl->blastVel.y) >> 15) << 16 : 0;
    part->vel.z = RAND_SIGNED(ctl->blastVel.z) << 16;
    part->spin = ((rand() * 50) >> 15) - 25;
    part->angle = (u32) rand() >> 3;
    part->growRate = 0x140000;
    part->maxBright = 0x400000;
    part->x14 = 0x400000;
    part->holdLeft = 5;
    part->holdTime = 5;
    part->fadeRate = (inl_Rand(2) + 3) << 16;
    setWH(part, (((rand() * 100) >> 15) + 35) * 2, (((rand() * 100) >> 15) + 35) * 2);
    part->delay = k;
    { u8 t = ctl->blastReps; part->kind = 1; part->reps = t; }
}

/* Mueve las partículas de un emisor del V2 y las vuelve a lanzar. */
s32 V2_UpdateEmitter(Obj *obj, SparkEmitter *set) {
    s32 i;
    SprPart *part = set->parts;

    set->active = 2;
    i = 0;
    WHILE(i < set->count) {
        /* El mismo ciclo que Explosion_UpdateParts: espera, movimiento con frenado y brillo que crece, se mantiene y
           se apaga. */
        if (part->delay != 0) {
            part->delay--;
            set->active = 1;
        } else {
            if (set->gravity != 0) {
                part->vel.y += set->gravity;
            }
            part->pos.x += part->vel.x;
            part->pos.y += part->vel.y;
            part->pos.z += part->vel.z;
            if (set->drag < abs(part->vel.z)) {
                part->vel.z = part->vel.z > 0 ? part->vel.z - set->drag : part->vel.z + set->drag;
            } else {
                part->vel.z = 0;
            }
            if (set->drag < abs(part->vel.x)) {
                part->vel.x = part->vel.x > 0 ? part->vel.x - set->drag : part->vel.x + set->drag;
            } else {
                part->vel.x = 0;
            }
            part->angle += part->spin;
            switch (part->state) {
            case SPR_GROWS:
                part->bright += part->growRate;
                if (part->bright >= part->maxBright) {
                    part->state = SPR_HOLDS;
                    part->bright = part->maxBright;
                }
                set->active = 1;
                break;
            case SPR_HOLDS:
                if (--part->holdLeft == 0) {
                    part->state = SPR_FADES;
                    if (part->kind & 1) {
                        part->w += ((rand() * 20) >> 15) - 10;
                        part->h += ((rand() * 20) >> 15) - 10;
                    }
                }
                set->active = 1;
                break;
            case SPR_FADES:
                part->bright -= part->fadeRate;
                if (part->bright <= 0) {
                    part->state = SPR_DONE;
                    part->bright = 0;
                    /* Al apagarse, si le quedan repeticiones (0xFF, sin fin), se vuelve a lanzar como llamarada o
                       como humo. */
                    if (part->reps != 0) {
                        u8 reps;

                        if (part->reps != 0xFF) {
                            part->reps--;
                        }
                        reps = part->reps;
                        if (part->kind & 1) {
                            V2_EmitBlast(set, part, obj, 0);
                        } else {
                            V2_EmitSmoke(set, part, obj);
                        }
                        part->reps = reps;
                    }
                }
                if (part->kind & 1) {
                    part->vel.y -= 0x8000;
                }
                set->active = 1;
                break;
            }
            if ((part->kind & 1) && part->state != SPR_DONE && part->state != SPR_FADES) {
                s32 r = inl_Rand(4) + 12;

                if (part->w < 170) {
                    part->w += r;
                }
                if (part->h < 170) {
                    part->h += r;
                }
            }
        }
        i++;
        part++;
    }
    return 1;
}

/* OnUpdate del V2. Las variables 3, 4 y 5 piden humo, luz y estallido. Con la 2 vuela hacia su morro con cabeceo. */
void V2_Update(Obj *obj) {
    SVECTOR floorNormal;
    V2Ctl *ctl;
    s16 floorY;
    s32 i;
    s32 frame;
    SparkEmitter *emitter;
    SprPart *part;

    ctl = obj->ctl;
    /* Cerca del suelo marca ST_BUMPED; la boca de la tobera pasa al mundo (smokePos) y avanza la animación. */
    floorY = Obj_FloorHeight(obj, &floorNormal);
    if (floorY != -0x7FFF && (obj->pos.y >> 16) - floorY + 0x226 >= 0) {
        obj->state |= ST_BUMPED;
    }
    gte_SetRotMatrix(&obj->m);
    gte_SetTransMatrix(&obj->m);
    gte_ldv0(&ctl->emitLocal);
    gte_rt();
    gte_stsv_mac(&ctl->smokePos);
    Obj_CheckAnimTriggers(obj);
    Obj_UpdateAnim(obj);
    /* En vuelo: velocidad fija en los ejes del propio objeto (Obj_Move la gira con su matriz), girando sobre sí mismo y
       bamboleándose. */
    if (obj->vars[V2VAR_FLYING] != 0) {
        s32 wobX;
        s32 wobZ;
        s32 ang = obj->vars[V2VAR_WOBBLE] << 8;

        if (ang == 0x1000) {
            obj->vars[V2VAR_WOBBLE] = 0;
            ang = 0;
        }
        wobX = rcos(ang);
        wobZ = rsin(ang);
        obj->vel.y = -0x012C0000;
        obj->rot.x = obj->vars[V2VAR_ROT_X] + (wobX << 0xA);
        obj->rot.z = obj->vars[V2VAR_ROT_Z] + (wobZ << 0xA);
        obj->rot.y += 0xC80000;
        obj->vars[V2VAR_WOBBLE]++;
    }
    emitter = &ctl->smoke;
    part = emitter->parts;
    /* Humo: 1, nube del encendido; 2, estela del vuelo. */
    switch (obj->vars[V2VAR_SMOKE]) {
    case 1:
        ctl->smokeDone = 0;
        setVec3(&ctl->smokeVel, 0x5A, 2, 0x5A);
        ctl->smokeSpread = 0xD2;
        ctl->smokeY = 0x40;
        emitter->count = 0x1E;
        emitter->active = 1;
        emitter->drag = 0xF0000;
        emitter->scale = 0x27FFF;
        emitter->gravity = -0x2000;
        for (i = 0; i < 40; i++, part++) {
            V2_EmitSmoke(emitter, part, obj);
        }
        obj->vars[V2VAR_SMOKE] = 0;
        break;
    case 2:
        ctl->smokeDone = 0;
        setVec3(&ctl->smokeVel, 0xA, 0x1E, 0xA);
        ctl->smokeSpread = 0;
        ctl->smokeY = 0x20;
        emitter->count = 0x1E;
        emitter->active = 1;
        emitter->drag = 0xF0000;
        emitter->scale = 0x27FFF;
        emitter->gravity = -0x2000;
        obj->vars[V2VAR_SMOKE] = 0;
        break;
    }
    if (emitter->active == 2) {
        ctl->smokeDone = 1;
    } else {
        V2_UpdateEmitter(obj, emitter);
    }
    emitter = &ctl->blast;
    part = emitter->parts;
    /* Estallido, de dos clases (1 y 2): las dos sacuden la cámara y hacen vibrar el mando, la 1 con más fuerza; con la 2
       (blastSpread > 400) la luz repite la sacudida. */
    switch (obj->vars[V2VAR_BLAST]) {
    case 1:
        ctl->blastSpread = 0xFA;
        ctl->blastDone = 0;
        setVec3(&ctl->blastVel, 0, 0, 0);
        ctl->blastY = 0x28;
        ctl->blastReps = 6;
        emitter->count = 0x28;
        ctl->unused1E = 0x28;
        emitter->active = 1;
        emitter->scale = 0x8000;
        emitter->drag = 0xF0000;
        emitter->gravity = -0x200;
        for (frame = 0, i = 0; i < 40; i++, part++) {
            V2_EmitBlast(emitter, part, obj, frame);
            frame += inl_Rand(2);
        }
        obj->vars[V2VAR_BLAST] = 0;
        Camera_Shake(g_pCameraObj, 0x7D, 0x1E);
        PadSetVibration(0, 0, 0xFA, 0x1E, 1);
        break;
    case 2:
        ctl->blastSpread = 0x1C2;
        ctl->blastY = 0x50;
        ctl->blastReps = 5;
        ctl->blastDone = 0;
        setVec3(&ctl->blastVel, 0, 0, 0);
        emitter->count = 0x28;
        ctl->unused1E = 0x28;
        emitter->active = 1;
        emitter->drag = 0xF0000;
        emitter->scale = 0x1818E;
        emitter->gravity = -0x200;
        for (frame = 0, i = 0; i < 40; i++, part++) {
            V2_EmitBlast(emitter, part, obj, frame);
            frame += inl_Rand(2);
        }
        obj->vars[V2VAR_BLAST] = 0;
        Camera_Shake(g_pCameraObj, 8, 0xA);
        PadSetVibration(0, 0, 0xDC, 0x1E, 1);
        break;
    }
    if (emitter->active == 2) {
        ctl->blastDone = 1;
    } else {
        V2_UpdateEmitter(obj, emitter);
    }
    /* Luz de la tobera: 1, corta; 2, larga. */
    switch (obj->vars[V2VAR_LIGHT]) {
    case 1:
        ctl->lightOn = 1;
        ctl->lightHalfW = 100;
        ctl->lightCur = 250;
        ctl->lightRadius = 250;
        ctl->lightFlicker = 25;
        obj->vars[V2VAR_LIGHT] = 0;
        break;
    case 2:
        ctl->lightOn = 1;
        ctl->lightHalfW = 100;
        ctl->lightCur = 750;
        ctl->lightRadius = 750;
        ctl->lightFlicker = 50;
        obj->vars[V2VAR_LIGHT] = 0;
        break;
    }
    /* La luz dinámica de la escena sigue a la tobera: mientras dura el estallido, con su radio y temblor; si no,
       parpadeando. */
    if (g_pV2Light != NULL) {
        s32 rnd;

        g_pV2Light->pos.x = ctl->smokePos.vx << 0x10;
        g_pV2Light->pos.y = ctl->smokePos.vy << 0x10;
        g_pV2Light->pos.z = ctl->smokePos.vz << 0x10;
        if (ctl->blastDone == 0) {
            rnd = RAND(20);
            g_DynLight.r = rnd + 70;
            g_DynLight.g = rnd + 30;
            g_DynLight.b = rnd;
            g_DynLight.radius = ctl->blastSpread * 4 + (-50 + RAND(100));
            g_DynLight.radiusSq = g_DynLight.radius * g_DynLight.radius;
            g_pDynLightObj = g_pV2Light;
            g_DynLightOn = 0;
            if ((s16) ctl->blastSpread > 400) {
                CameraCtl *cam;

                cam = g_pCameraObj->ctl;
                if (cam->shakeAmp == 0) {
                    cam->shakeAmp = 8;
                    cam->shakeFrames = 10;
                    PadSetVibration(0, 0, 0xDC, 0x1E, 1);
                }
                if ((s16) ctl->blastSpread > 400) {
                    cam = g_pCameraObj->ctl;
                    if (cam->shakeAmp == 0) {
                        cam->shakeAmp = 8;
                        cam->shakeFrames = 10;
                        PadSetVibration(0, 0, 0xDC, 0x1E, 1);
                    }
                }
            }
        } else if (ctl->lightOn != 0) {
            rnd = RAND(20);
            g_DynLight.r = rnd + 70;
            g_DynLight.g = rnd + 30;
            g_DynLight.b = rnd;
            g_DynLight.radius = RAND(50) + 475;
            g_DynLight.radiusSq = g_DynLight.radius * g_DynLight.radius;
            g_DynLightOn = 0;
            g_pDynLightObj = g_pV2Light;
        }
    }
    if (ctl->lightOn != 0) {
        ctl->lightCur = ctl->lightRadius + RAND_SIGNED(ctl->lightFlicker);
    }
}

/* OnDraw del V2. El modelo y sus partículas. */
void V2_Draw(Obj *obj, DrawCtx *ctx) {
    Obj_DefaultDraw(obj, ctx);
    V2_DrawParticles(obj, ctx);
}

/* OnDelete del V2: si tiene la luz de su humo (g_pV2Light), la libera y apaga la luz dinámica (g_pDynLightObj a
   NULL); luego ObjectDeleteHandler. */
void V2_OnDelete(void *obj) {
    if (g_pV2Light != NULL) {
        free(g_pV2Light);
        g_pDynLightObj = 0;
    }
    ObjectDeleteHandler(obj);
}

/* Crea el cohete V2, tipo 0x1774 (solo en MSN9 LVL4). Echa humo y fuego por la cola, despega y sacude la cámara y el
 * mando. */
Obj *V2_Create(Entity *ent, ObjDef *def) {
    EntityDefProp *edef;
    Obj *obj;

    edef = (EntityDefProp *) ent->def;
    obj = Obj_Create(CREATE_RENDER | CREATE_PARTS, sizeof(V2Ctl), def->id,
                     RENDER_SHARE_GEOM | RENDER_SHARE_NORMALS | RENDER_NO_OT, 0, 5, 6, def);
    if (obj != NULL) {
        V2Ctl *ctl;
        ObjDef *m;
        SparkEmitter *emitter;
        s32 i;
        SprPart *part;
        SVECTOR *sa;
        SVECTOR *sb;
        SVECTOR *verts;

        g_pV2Light = calloc(sizeof(*g_pV2Light), 1);
        Obj_PlaceAtEntity(obj, ent);
        Obj_UpdateMatrix(obj);
        obj->type = def->type;
        obj->collideMask = OBJ_PLAYER | OBJ_ENEMY | OBJ_DOG | OBJ_EXPLOSION | OBJ_SCENE | OBJ_GRENADE | OBJ_FIXED_GUN | OBJ_TARGET;
        obj->flags = OBJ_COLLIDES | OBJ_PROP;
        obj->flags2 = OBJ2_NO_AIM | OBJ2_BLOCKS_SIGHT;
        obj->offscreenLeft = obj->offscreenFrames = edef->offscreenFrames;
        obj->health = obj->maxHealth = edef->health << 16;
        obj->radius = 0;
        obj->instance = g_V2Count++;
        obj->onUpdate = V2_Update;
        obj->onDraw = V2_Draw;
        obj->onDelete = (void *) V2_OnDelete;
        obj->onDamage = NULL;
        obj->onCollide = NULL;
        m = obj->render->def;
        Obj_SetBoxFromPoints(obj, m->corners, &m->corners[7], -1);
        obj->vars[V2VAR_FLYING] = 0;
        verts = obj->render->def->verts;
        ctl = obj->ctl;
        /* Punto de la tobera: mitad de los vértices 16 y 32 del modelo, en el mundo. */
        sa = &verts[16];
        sb = &verts[32];
        setVector(&ctl->emitLocal, (sa->vx + sb->vx) >> 1, (sa->vy + sb->vy) >> 1, (sa->vz + sb->vz) >> 1);
        gte_SetRotMatrix(&obj->m);
        gte_SetTransMatrix(&obj->m);
        gte_ldv0(&ctl->emitLocal);
        gte_rt();
        gte_stsv_mac(&ctl->smokePos);
        /* Humo de la cola: 40 partículas apagadas (estado 6) hasta el despegue. */
        emitter = &ctl->smoke;
        part = emitter->parts;
        ctl->smokeDone = 1;
        emitter->count = 0x28;
        emitter->active = 2;
        emitter->drag = 0xF0000;
        emitter->gravity = -0x2000;
        emitter->texX = 0x3E8;
        emitter->clutX = 0x3E0;
        emitter->clutY = 0xFA;
        emitter->texW = 0x1F;
        emitter->texH = 0x1F;
        emitter->frameStep = 8;
        emitter->scale = 0x27FFF;
        emitter->texY = 0;
        emitter->blend = 2;
        for (i = 0; i < 40; i++, part++) {
            part->state = 6;
        }
        /* El emisor `blast`, en el mismo punto, con otras 40. */
        ctl->blastPos = ctl->smokePos;
        emitter = &ctl->blast;
        ctl->blastDone = 1;
        ctl->blastReps = 5;
        emitter->count = 0x28;
        emitter->active = 2;
        emitter->scale = 0x10000;
        emitter->drag = 0xF0000;
        emitter->gravity = -0x200;
        emitter->texX = 0x3E0;
        emitter->texY = 0x20;
        emitter->clutX = 0x3E0;
        emitter->clutY = 0xFF;
        emitter->texW = 0x3F;
        emitter->texH = 0x3F;
        emitter->frameStep = 0x10;
        emitter->blend = 2;
        part = emitter->parts;
        for (i = 0; i < 40; i++, part++) {
            part->state = 6;
        }
        /* Luz del motor, apagada (la enciende V2_Update y la dibuja V2_DrawParticles). */
        ctl->lightHalfW = 100;
        ctl->lightCur = 400;
        ctl->lightRadius = 400;
        ctl->lightOn = 0;
        ctl->lightFlicker = 25;
    }
    return obj;
}

/* Coloca el objeto en alto al otro lado de su meta, mirando hacia ella. */
void V2_StartDive(Obj *obj) {
    VECTOR a;
    VECTOR b;
    VECTOR c;

    obj->vars[V2VAR_FLYING] = 1;
    setVector(&a, obj->goal.vx << 16, obj->goal.vy << 16, obj->goal.vz << 16);
    setVector(&c, obj->pos.x - a.vx, 0, obj->pos.z - a.vz);
    setVector(&b, a.vx - c.vx, ((obj->goal.vy) - 15000) << 16, a.vz - c.vz);
    Vec_AnglesTo(&b, &a, &obj->rot, 0);
    obj->rot.x += 0xFC000000;
    setVec3(&obj->pos, b.vx, b.vy, b.vz);
    obj->vel.x = 0;
    obj->vel.z = 0;
    obj->vel.y = 0;
    obj->vars[V2VAR_WOBBLE] = 0;
    obj->vars[V2VAR_ROT_X] = obj->rot.x;
    obj->vars[V2VAR_ROT_Z] = obj->rot.z;
    obj->request |= 1;
}
