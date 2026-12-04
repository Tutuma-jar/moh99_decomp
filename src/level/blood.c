/* Nubes de polvo y sangre de los impactos. */
#include "game.h"

/* Añade una de las 5 nubes de polvo de un enemigo (gris, sube y se apaga). Es lo que sale en vez de sangre con
 * goreLevel 0. */
void DustPuff_Add(DustPuff *puff, Vec3 *pos) {
    s32 i;

    for (i = 0; i < 5; i++, puff++) {
        if (!(puff->flags & PUFF_USED)) {
            puff->flags |= PUFF_USED;
            puff->life = 60;
            puff->angle = (rand() << 12) >> 15;
            puff->pos = *pos;
            puff->scale = 0x20000;
            puff->r = puff->g = puff->b = 60;
            puff->spin = ((rand() * 25) >> 15) + 8;
            return;
        }
    }
}

/* Dibuja las 5 nubes de polvo. */
void DustPuffs_Draw(DustPuff *puffs, DrawCtx *ctx) {
    VECTOR pos;
    VECTOR scale;
    MATRIX m;
    u8 *end;
    s32 i;
    s32 flag;
    Scratch190 *sc = (Scratch190 *) SCRATCHPAD(0x190);
    u32 *ot = ctx->ot;
    POLY_FT4 *prim = Prim_Begin(ctx->bufIdx, &end);

    sc->vecC.vz = 0;
    sc->vecB.vz = 0;
    sc->vecA.vz = 0;
    sc->vecA.vy = 0;
    sc->vecA.vx = 0;
    setWH(sc, 0xF, 0xF);
    end -= 0x28;
    if (end < (u8 *) (prim + 5)) {
        return;
    }
    i = 0;
    for (;; i++, puffs++) {
        MATRIX *cam;
        s32 s;
        s32 dx1;
        s32 w;
        s32 h;
        u8 r;
        u8 g;
        u8 b;
        s32 dy1;
        s32 dx2;
        s32 dy2;

        if (i >= 5) {
            break;
        }
        if (!(puffs->flags & PUFF_USED)) {
            continue;
        }
        /* Matriz de la nube: girada en el plano de la pantalla, a su escala y trasladada a su posición vista desde
           la cámara. */
        cam = &g_DrawCtx.cam.m;
        s = puffs->scale;
        m.m[0][0] = 0x1000;
        m.m[0][1] = 0;
        m.m[0][2] = 0;
        m.m[1][0] = 0;
        m.m[1][1] = 0x1000;
        m.m[1][2] = 0;
        m.m[2][0] = 0;
        m.m[2][1] = 0;
        m.m[2][2] = 0x1000;
        scale.vz = 0;
        scale.vx = s >> 4;
        scale.vy = s >> 4;
        RotMatrixZ(puffs->angle, &m);
        ScaleMatrix(&m, &scale);
        setVector(&pos, puffs->pos.x >> 16, puffs->pos.y >> 16, puffs->pos.z >> 16);
        ApplyMatrixLV(cam, &pos, (VECTOR *)m.t);
        m.t[0] += cam->t[0];
        m.t[1] += cam->t[1];
        m.t[2] += cam->t[2];
        gte_SetRotMatrix(&m);
        gte_SetTransMatrix(&m);
        /* Proyecta el centro y dos esquinas de un cuadrado de 15; adelantada 0x320 en la tabla de orden. */
        w = (u16) sc->w;
        h = (u16) sc->h;
        sc->vecC.vx = w;
        sc->vecC.vy = h;
        sc->vecB.vx = w;
        sc->vecB.vy = -h;
        gte_ldv3(&sc->vecA, &sc->vecB, &sc->vecC);
        gte_rtpt();
        gte_getflg_n(flag);
        if (flag < 0) {
            continue;
        }
        gte_stsz(&sc->z);
        gte_stsxy3_at(sc, 0x2C, 0x30, 0x34);
        sc->z -= 0x320;
        if (sc->z < 0) {
            continue;
        }
        if ((sc->z >> 4) >= 0x200) {
            continue;
        }
        r = puffs->r;
        g = puffs->g;
        b = puffs->b;
        /* El doble de ancho que de alto; las otras dos esquinas, simétricas. */
        dx1 = (SCR_XY(sc, 1).x - SCR_XY(sc, 0).x) * 2;
        dx2 = (SCR_XY(sc, 2).x - SCR_XY(sc, 0).x) * 2;
        dy1 = SCR_XY(sc, 1).y - SCR_XY(sc, 0).y;
        dy2 = SCR_XY(sc, 2).y - SCR_XY(sc, 0).y;
        setlen(prim, 9);
        prim->code = 0x2E;
        setUV4(prim, 0xC0, 0, 0xDF, 0, 0xC0, 0x1F, 0xDF, 0x1F);
        prim->tpage = getTPage(0, 1, 0x3C0, 0);
        prim->clut = getClut(0x3F0, 0xFB);
        setRGB0(prim, r, g, b);
        setXY4(prim, SCR_XY(sc, 0).x + dx1, SCR_XY(sc, 0).y + dy1, SCR_XY(sc, 0).x + dx2, SCR_XY(sc, 0).y + dy2,
                SCR_XY(sc, 0).x - dx2, SCR_XY(sc, 0).y - dy2, SCR_XY(sc, 0).x - dx1, SCR_XY(sc, 0).y - dy1);
        addPrim(ot + (sc->z >> 4), prim);
        prim++;
    }
    Prim_End(prim);
}

/* Avanza las 5 nubes de polvo. 1 si queda alguna. */
s32 DustPuffs_Update(DustPuff *puff) {
    s32 any = 0;
    s32 i;

    for (i = 0; i < 5; i++, puff++) {
        if (puff->flags & PUFF_USED) {
            any = 1;
            if (--puff->life <= 0) {
                puff->flags = 0;
                puff->life = 0;
            } else {
                puff->pos.y += 0xFFFF0000;
                puff->angle += puff->spin;
                puff->r -= puff->r >> 3;
                puff->g -= puff->g >> 3;
                puff->b -= puff->b >> 3;
            }
        }
    }
    return any;
}

/* Añade `count` gotas de sangre a las 15 del enemigo (rojo oscuro). La opción de violencia ya la ha aplicado
 * Enemy_SpawnHitFx (con goreLevel 0 no se llega aquí). */
void Blood_Add(BloodDrop *drop, VECTOR *pos, s32 count, s32 life, s32 rx, s32 ry, s32 size, s32 gravity, s32 flags) {
    s32 i;

    for (i = 0; i < 15; i++, drop++) {
        /* En las gotas libres: desde el punto, con velocidad al azar (en horizontal ± rx; en vertical de -ry, hacia
           arriba, a +4) y el tamaño dado más 15. */
        if (!(drop->flags & BLOOD_USED)) {
            drop->flags |= 0x30 | BLOOD_USED | flags;
            drop->life = life;
            drop->angle = (rand() << 12) >> 15;
            drop->startPos = *(Vec3 *) pos;
            drop->pos = drop->startPos;
            drop->prevPos = drop->pos;
            drop->unused10 = 0x10000;
            drop->unused4C = 0x3C;
            drop->unused4E = 0;
            drop->unused4D = 0;
            drop->spin = 0;
            drop->vel.x = (rx * 2 == 0 ? -rx : -rx + inl_Rand(rx << 1)) << 16;
            drop->vel.y = (ry + 5 == 0 ? -ry : -ry + inl_Rand(ry + 5)) << 16;
            drop->vel.z = (rx * 2 == 0 ? -rx : -rx + inl_Rand(rx << 1)) << 16;
            drop->friction = 0x10000;
            drop->h = drop->w = size + 15;
            drop->gravity = gravity;
            if (--count <= 0) {
                break;
            }
        }
    }
}

/* Campos fijos del cuadrado de una gota. */
#define SETUP_BLOOD_FT4(p)   \
    {                        \
        setPolyFT4(p);    \
        (p)->r0 = 0x40;      \
        (p)->clut = getClut(0x3E0, 0xFB);  \
        (p)->g0 = 0;         \
        (p)->b0 = 0;         \
        (p)->u0 = 0x80;      \
        (p)->v0 = 0;         \
        (p)->u1 = 0x9F;      \
        (p)->v1 = 0;         \
        (p)->u2 = 0x80;      \
        (p)->v2 = 0x1F;      \
        (p)->u3 = 0x9F;      \
        (p)->v3 = 0x1F;      \
        (p)->tpage = getTPage(0, 0, 0x3C0, 0);    \
    }

/* Dibuja las 15 gotas. En el aire una estela y en el suelo la mancha. */
void Blood_Draw(BloodDrop *drop, DrawCtx *ctx) {
    SVECTOR v0;
    SVECTOR v1;
    Vec2 left;
    Vec2 right;
    u8 *end;
    u32 *ot;
    s32 i;
    s32 flag;
    POLY_FT4 *prim = Prim_Begin(ctx->bufIdx, &end);
    Scratch190 *sc = (Scratch190 *) SCRATCHPAD(0x190);

    end -= 0x28;
    ot = ctx->ot;
    if (end < (u8 *) (prim + 15)) {
        return;
    }
    gte_SetRotMatrix(&ctx->cam.m);
    gte_SetTransMatrix(&ctx->cam.m);
    i = 0;
    for (;; i++, drop++) {
        s32 flags;

        if (i >= 15) {
            break;
        }
        flags = drop->flags;
        if (!(flags & BLOOD_USED)) {
            continue;
        }
        /* En el suelo: el cuadrilátero de la mancha tal cual, adelantado 0x80 en la tabla de orden. */
        if (flags & BLOOD_LANDED) {
            gte_ldv3(&drop->quad[0], &drop->quad[1], &drop->quad[2]);
            gte_rtpt();
            gte_getflg(flag);
            if (flag < 0) {
                continue;
            }
            gte_stsxy3(&SCR_XY(sc, 0), &SCR_XY(sc, 1), &SCR_XY(sc, 2));
            gte_stsz(&sc->z);
            sc->z -= 0x80;
            if (sc->z < 0) {
                continue;
            }
            if ((sc->z >> 4) >= 0x200) {
                continue;
            }
            gte_ldv0(&drop->quad[3]);
            gte_rtps();
            {
                s32 xy0 = SCR_XYW(sc, 0);
                s32 xy1 = SCR_XYW(sc, 1);
                s32 xy2 = SCR_XYW(sc, 2);

                PRIM_XY(prim, 0) = xy0;
                PRIM_XY(prim, 1) = xy1;
                PRIM_XY(prim, 2) = xy2;
            }
            gte_stsxy(&prim->x3);
            SETUP_BLOOD_FT4(prim)
            addPrim(ot + (sc->z >> 4), prim);
            prim++;
        } else {
            s32 dx;
            s32 dy;

            if (!(flags & BLOOD_LINE)) {
                continue;
            }
            /* En el aire (con BLOOD_LINE): de la posición anterior al doble del paso, adelantada 0x320. */
            setVector(&v0, drop->prevPos.x >> 16, drop->prevPos.y >> 16, drop->prevPos.z >> 16);
            v1.vx = (drop->prevPos.x + (drop->pos.x - drop->prevPos.x) * 2) >> 16;
            v1.vy = (drop->prevPos.y + (drop->pos.y - drop->prevPos.y) * 2) >> 16;
            v1.vz = (drop->prevPos.z + (drop->pos.z - drop->prevPos.z) * 2) >> 16;
            gte_ldv3(&v1, &v1, &v0);
            gte_rtpt();
            setWH(drop, 0xC, 0xC);
            gte_getflg(flag);
            SETUP_BLOOD_FT4(prim)
            if (flag < 0) {
                continue;
            }
            gte_stsxy3(&SCR_XY(sc, 0), &SCR_XY(sc, 1), &SCR_XY(sc, 2));
            gte_stsz(&sc->z);
            sc->z -= 0x320;
            if (sc->z < 0) {
                continue;
            }
            if ((sc->z >> 4) >= 0x200) {
                continue;
            }
            /* Rectángulo que envuelve los dos extremos en pantalla, ensanchado por su propia diferencia (la x, a la
               mitad si pasa de 5). */
            left = SCR_XY(sc, 0);
            dx = SCR_XY(sc, 0).x - SCR_XY(sc, 2).x;
            dy = SCR_XY(sc, 0).y - SCR_XY(sc, 2).y;
            if (dx <= 0) {
                left = SCR_XY(sc, 0);
                right = SCR_XY(sc, 2);
            } else {
                left = SCR_XY(sc, 2);
                right = SCR_XY(sc, 0);
            }
            dx = abs(dx);
            dy = abs(dy);
            if (dx >= 6) {
                dx >>= 1;
            }
            SCR_XY(sc, 0).x = left.x - dx;
            SCR_XY(sc, 0).y = left.y - dy;
            SCR_XY(sc, 1).x = right.x + dx;
            SCR_XY(sc, 1).y = right.y - dy;
            SCR_XY(sc, 2).x = left.x - dx;
            SCR_XY(sc, 2).y = left.y + dy;
            SCR_XY(sc, 3).x = right.x + dx;
            SCR_XY(sc, 3).y = right.y + dy;
            {
                s32 xy0 = SCR_XYW(sc, 0);
                s32 xy1 = SCR_XYW(sc, 1);
                s32 xy2 = SCR_XYW(sc, 2);
                s32 xy3 = SCR_XYW(sc, 3);

                PRIM_XY(prim, 0) = xy0;
                PRIM_XY(prim, 1) = xy1;
                PRIM_XY(prim, 2) = xy2;
                PRIM_XY(prim, 3) = xy3;
            }
            addPrim(ot + (sc->z >> 4), prim);
            prim++;
        }
    }
    Prim_End(prim);
}

/* Prepara el cuadrado plano con giro al azar de la mancha que deja una gota en el suelo. */
void Blood_Land(BloodDrop *drop) {
    s32 a = drop->w;
    s32 b = drop->h;
    SVECTOR rot = (SVECTOR) {0x400, (u32) rand() >> 3, 0};
    VECTOR t;
    MATRIX m;

    /* Un cuadrado de su tamaño tumbado (giro de 90° en X) con un rumbo al azar, llevado a la posición de la gota. */
    drop->quad[0].vz = drop->quad[1].vz = drop->quad[2].vz = drop->quad[3].vz = 0;
    drop->quad[0].vx = drop->quad[2].vx = -a;
    drop->quad[0].vy = drop->quad[1].vy = -b;
    drop->quad[1].vx = drop->quad[3].vx = a;
    drop->quad[2].vy = drop->quad[3].vy = b;
    setVector(&t, drop->pos.x >> 16, drop->pos.y >> 16, drop->pos.z >> 16);
    RotMatrixYXZ(&rot, &m);
    TransMatrix(&m, &t);
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    gte_ldv0(&drop->quad[0]);
    gte_rt();
    gte_stsv(&drop->quad[0]);
    gte_ldv0(&drop->quad[1]);
    gte_rt();
    gte_stsv(&drop->quad[1]);
    gte_ldv0(&drop->quad[2]);
    gte_rt();
    gte_stsv(&drop->quad[2]);
    gte_ldv0(&drop->quad[3]);
    gte_rt();
    gte_stsv(&drop->quad[3]);
}

/* Mueve las 15 gotas: caída, rozamiento en x/z y, al llegar al suelo, la mancha. Devuelve si quedaba alguna
   al empezar (cuenta también la que se apaga en este fotograma). */
s32 Blood_Update(Obj *obj, BloodDrop *drops) {
    s32 i;
    s32 any = 0;

    for (i = 0; i < 15; i++, drops++) {
        if (!(drops->flags & BLOOD_USED)) {
            continue;
        }
        any = 1;
        /* Se apaga al acabar su vida. */
        if (--drops->life <= 0) {
            drops->flags = 0;
            drops->life = 0;
            continue;
        }
        drops->prevPos = drops->pos;
        drops->pos.y += drops->vel.y;
        /* Al pasar del suelo del objeto: se posa una vez y deja la mancha. */
        if (obj->floorY < drops->pos.y) {
            if (!(drops->flags & BLOOD_LANDED)) {
                drops->pos.y = obj->floorY;
                drops->vel.z = 0;
                drops->vel.y = 0;
                drops->vel.x = 0;
                Blood_Land(drops);
                drops->flags = (drops->flags & ~(BLOOD_LINE | 0x2)) | BLOOD_LANDED;
            }
        /* En el aire: avanza, el rozamiento frena el avance horizontal hasta cero y la gravedad acelera la caída
           hasta el doble de sí misma. El ángulo suma `spin`, que Blood_Add pone a 0 (y Blood_Draw no lo usa). */
        } else if (!(drops->flags & BLOOD_LANDED)) {
            drops->pos.x += drops->vel.x;
            drops->pos.z += drops->vel.z;
            if (drops->vel.x > 0) {
                drops->vel.x -= drops->friction;
                if (drops->vel.x < 0) {
                    drops->vel.x = 0;
                }
            } else if (drops->vel.x < 0) {
                drops->vel.x += drops->friction;
                if (drops->vel.x > 0) {
                    drops->vel.x = 0;
                }
            }
            if (drops->vel.z > 0) {
                drops->vel.z -= drops->friction;
                if (drops->vel.z < 0) {
                    drops->vel.z = 0;
                }
            } else if (drops->vel.z < 0) {
                drops->vel.z += drops->friction;
                if (drops->vel.z > 0) {
                    drops->vel.z = 0;
                }
            }
            drops->vel.y += drops->gravity;
            if (drops->vel.y > drops->gravity * 2) {
                drops->vel.y = drops->gravity * 2;
            }
            drops->angle += drops->spin;
        }
    }
    return any;
}
