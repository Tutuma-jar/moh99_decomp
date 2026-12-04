/* IA: línea de visión, cuadrantes, puntos y rutas. */
#include "game.h"

extern s16 g_ProbeFloorY;

/* Clasifica un punto respecto al objeto por la diferencia `d` entre su rumbo y el del punto (4096 = una vuelta; solo
 * se pliega la diferencia positiva, así que |d| llega a 4096): 3 detrás con |d| de 141 a 202 grados, 1 o 2 a los lados
 * (de 53 a 132) según el signo del producto vectorial, y 0 en el resto: delante (menos de 53), de 132 a 141 y de 202
 * en adelante (una diferencia negativa sin plegar, que en realidad es de 360 - |d|, de 158 grados a 0: detrás, a un
 * lado o delante). Deja `d` en `outYaw` (<< 16). El `abs` es el de gcc (abssi2, en `.set noreorder`: deja el hueco del
 * `bgez` con `nop`, como el original). */
s32 Obj_QuadrantOf(Obj *obj, SVECTOR *vec, s32 *outYaw) {
    SVECTOR o;
    SVECTOR b = (SVECTOR) {obj->m.m[0][2], 0, obj->m.m[2][2]};
    SVECTOR a = (SVECTOR) {vec->vx - (obj->pos.x >> 16), 0, vec->vz - (obj->pos.z >> 16)};
    s32 d;
    s32 m;
    s32 ang = ratan2(a.vx, a.vz);
    s32 r = obj->rot.y;

    while (r < -0x8000000) {
        r += 0x10000000;
    }
    while (r > 0x8000000) {
        r -= 0x10000000;
    }
    d = (r >> 16) - ang;
    m = 0x1000 - d;
    if (d < m) {
        m = d;
    }
    d = m;
    *outYaw = m << 16;
    d = abs(d);
    gte_ldopv1SV(&b);
    gte_ldopv2SV(&a);
    gte_op12();
    gte_stsv(&o);
    if (d >= 0x641 && d < 0x641 + 0x2BB) {
        return 3;
    }
    if (d < 0x259 || d >= 0x259 + 0x383) {
        return 0;
    }
    if (o.vy < 0) {
        return 1;
    }
    return 2;
}

/* 1 si el otro está a menos de la distancia dada y la línea entre él y la articulación de la vista está libre (se
   traza desde él hacia el ojo). */
s32 Ai_HasLineOfSight(Obj *obj, Obj *other, s32 lim) {
    Obj *target = other;
    AiBlock *ai = obj->ai;
    SVECTOR normal = {0, 0, 0, 0};
    SVECTOR hitPos;
    SVECTOR toTarget;
    VECTOR eyeFx;
    VECTOR targetFx;
    SVECTOR eye;
    s32 r;

    setVector(&toTarget, (obj->pos.x - target->pos.x) >> 16, (obj->pos.y - target->pos.y) >> 16,
              (obj->pos.z - target->pos.z) >> 16);
    Obj_JointPos(obj, ai->eyeJoint, &eye, 0, 0);
    setVector(&eyeFx, eye.vx << 16, eye.vy << 16, eye.vz << 16);
    setVector(&targetFx, target->pos.x, target->pos.y - target->height, target->pos.z);
    r = 0;
    if (Vec_ApproxLen(&toTarget) < lim) {
        s32 dist;

        r = (u32) World_TraceLine(&eyeFx, &targetFx, &normal, &hitPos, &dist, &obj->trace, 0) >> 31;
    }
    return r;
}

/* Lleva un ángulo a más o menos media vuelta. */
s16 Angle_Wrap(s16 a) {
    while (a < -0x800) {
        a += 0x1000;
    }
    while (a > 0x800) {
        a -= 0x1000;
    }
    return a;
}

/* Valor absoluto. */
s32 Abs(s32 x) {
    return x >= 0 ? x : -x;
}

/* Longitud aproximada de un vector. La mayor componente más un cuarto de las otras dos. */
s32 Vec_ApproxLen(SVECTOR *vec) {
    s32 t;
    s32 a = Abs(vec->vx);
    s32 b = Abs(vec->vy);
    s32 c = Abs(vec->vz);

    if (a < b) {
        t = a;
        a = b;
        b = t;
    }
    if (a < c) {
        t = a;
        a = c;
        c = t;
    }
    b += c;
    return a + (b >> 2);
}

/* Ai_InSightsOf con el jugador (en LEVEL2P, el más cercano al objeto: NearestPlayer). */
#ifndef LEVEL2P
s32 Ai_InPlayerSights(Obj *obj) {
    return Ai_InSightsOf(obj, g_pPlayerObj);
}
#else
s32 Ai_InPlayerSights(Obj *obj) {
    return Ai_InSightsOf(obj, NearestPlayer(obj));
}
#endif

#if !defined(LEVEL2P) && !defined(PORTABLE)
/* inl_QuatToMatrix de LEVEL (BL6): `qw` y `qz` en s16, `ww` y `zz` calculados de `w1`, y las asignaciones de `qx`, `qw` y `qz`
   en un bucle de una vuelta (`MATCH_BLOCK_BEGIN`/`END`). El mismo código, pero las dos copias `(s16)` que combine no quita (BL2) y el peso de bucle suman
   referencias a `w1`/`qz` y a `qw`, y local-alloc les da a1 y a2 en el orden del original. Truco entero: con
   PORTABLE se usa inl_QuatToMatrix. */
static inline void inl_QuatToMatrixS(Quat *q, MATRIX *m) {
    s32 w0 = ((s32 *) q)[0];
    s32 w1 = ((s32 *) q)[1];
    s32 qx;
    s32 qy;
    s16 qz;
    s16 qw;
    s32 x2;
    s32 y2;
    s32 w2;
    s32 a;
    s32 b;
    s32 c;
    s32 t;
    s32 ww;
    s32 zz;

    qy = w0 >> 16;
    MATCH_BLOCK_BEGIN
        qx = (w0 << 16) >> 16;
        qw = w1 >> 16;
        qz = (w1 << 16) >> 16;
    MATCH_BLOCK_END;
    gte_ctc2_n((qw << 16) | (qx & 0xFFFF), 0);
    gte_ctc2_2((qy << 16) | (qz & 0xFFFF), 1, 3);
    gte_ctc2_n((-qz & 0xFFFF) | (qw << 16), 2);
    gte_ctc2_n(-qx, 4);
    x2 = qx * 2;
    w2 = qw * 2;
    gte_ldv0_xy((qw << 17) | (x2 & 0xFFFF));
    y2 = qy * 2;
    gte_rtv0_n();
    ww = (w1 >> 16) * (w1 >> 16);
    t = y2 & 0xFFFF;
    gte_mfc2(a, 25);
    gte_mfc2(b, 26);
    gte_mfc2(c, 27);
    gte_ldv0_r(t, w2);
    a -= 0x1000;
    gte_rtv0_n();
    y2 = -y2 << 16;
    m->m[0][0] = a;
    m->m[1][0] = b;
    m->m[2][0] = c;
    gte_nop();
    gte_mfc2(c, 25);
    gte_mfc2(b, 26);
    gte_mfc2(w2, 27);
    zz = ((w1 << 16) >> 16) * ((w1 << 16) >> 16);
    gte_ldv0_r(y2, x2);
    b -= 0x1000;
    t = ww >> 12;
    gte_rtv0_n();
    a = (((zz >> 12) + t) << 1) - 0x1000;
    m->m[0][1] = c;
    m->m[1][1] = b;
    m->m[2][1] = w2;
    gte_mfc2(t, 25);
    gte_mfc2(x2, 26);
    m->m[0][2] = t;
    m->m[1][2] = x2;
    m->m[2][2] = a;
}
#endif

/* Bloque falso (BJ8) que lee `cam`: `sx` está muerta ahí (se asigna al final), flow borra la asignación y jump2 el salto,
   así que no deja código; pero flow cuenta la lectura de `cam` en la condición y parte el bloque. Con ellos, `cam` pasa a
   global-alloc con más referencias y su registro va después del de `w2` y antes del de `mdl`, como en el original
   (cinco en LEVEL2P; en LEVEL tres más, `CAM_REF_L`). */
#define CAM_REF() MATCH_FAKE(cam, sx)
#ifndef LEVEL2P
#define CAM_REF_L() CAM_REF()
#else
#define CAM_REF_L()
#endif
#if !defined(LEVEL2P) && !defined(PORTABLE)
#define QUAT_TO_MATRIX inl_QuatToMatrixS
#else
#define QUAT_TO_MATRIX inl_QuatToMatrix
#endif
/* Mira si la recta del arma del otro, trazada por su centro, pasa por el objeto (delante o detrás). */
s32 Ai_InSightsOf(Obj *obj, Obj *other) {
    int radiusSq;
    SVECTOR muzzle;
    SVECTOR tip;
    SVECTOR aimDir;
    SVECTOR toObj;
    PlayerCtl *ctl;
    s32 sx;
    s32 sy;
    s32 sz;
    s32 boundRadius = obj->boundRadius;

    ctl = other->ctl;
    if ((boundRadius == 0) && (obj->ai != NULL)) {
        boundRadius = (u16) obj->ai->boundRadius;
    }
    /* Con esqueleto (el jugador): la boca del arma es el punto de lanzar de su modelo y la dirección, 100 hacia
       delante desde ella, al mundo y a la altura del ojo. En LEVEL2P esa altura es la de la cámara de `obj`, no la
       del que apunta. Sin esqueleto, dos articulaciones del arma. */
    if (other->render->bones != 0) {
        MATRIX m;
        CameraCtl *cam;
        RenderObj *mdl = other->render;
        s32 idx = mdl->def->throwJoint2;

#ifndef LEVEL2P
        cam = g_pCameraObj->ctl;
#else
        cam = inl_ObjFromHandle(((PlayerCtl *) obj->ctl)->hCamera)->ctl;
#endif
        QUAT_TO_MATRIX(&mdl->pose[idx], &m);
        m.t[0] = mdl->jointPos[idx].vx;
        m.t[1] = mdl->jointPos[idx].vy;
        m.t[2] = mdl->jointPos[idx].vz;
        gte_SetRotMatrix(&m);
        gte_SetTransMatrix(&m);
        gte_ldv0(&mdl->def->throwPoint[1]);
        CAM_REF_L();
        gte_rt();
        CAM_REF();
        gte_stsv_mac(&muzzle);
        CAM_REF();
        setVector(&tip, muzzle.vx, muzzle.vy, muzzle.vz + 0x64);
        gte_SetRotMatrix(&other->m);
        gte_SetTransMatrix(&other->m);
        CAM_REF();
        gte_ldv0(&muzzle);
        CAM_REF();
        gte_rt();
        CAM_REF();
        gte_stsv_mac(&muzzle);
        CAM_REF_L();
        muzzle.vy += cam->eyeHeight;
        CAM_REF_L();
        gte_ldv0(&tip);
        gte_rt();
        gte_stsv_mac(&tip);
        tip.vy += cam->eyeHeight;
    } else {
        Obj_JointPos(other, g_Weapons[ctl->weapon].rearJoint, &muzzle, 0, 0);
        Obj_JointPos(other, g_Weapons[ctl->weapon].tipJoint, &tip, 0, 0);
    }
    /* La recta del cañón, trazada por el centro del que apunta: dentro si pasa a menos del radio de límites del objeto
       (o el de su bloque de IA). No mira si el objeto está delante: uno detrás, sobre la recta, también cuenta. */
    setVector(&aimDir, tip.vx - muzzle.vx, tip.vy - muzzle.vy, tip.vz - muzzle.vz);
    VectorNormalSS(&aimDir, &aimDir);
    copyVector(&muzzle, &other->bound); /* desde aquí, `muzzle` y `tip` son los centros del que apunta y del objeto */
    copyVector(&tip, &obj->bound);
    setVector(&toObj, tip.vx - muzzle.vx, tip.vy - muzzle.vy, tip.vz - muzzle.vz);
    gte_ldopv1SV(&toObj);
    gte_ldopv2SV(&aimDir);
    gte_op12();
    gte_stsv(&toObj);
    gte_ldsv(&toObj);
    gte_sqr0();
    radiusSq = boundRadius * boundRadius;
    gte_stmac(sx, sy, sz);
    return radiusSq >= sx + sy + sz;
}
#undef CAM_REF
#undef CAM_REF_L
#undef QUAT_TO_MATRIX

/* Fija como destino el punto de la escena `idx` y calcula el punto de aproximación según el lado por el que se entra. */
s32 Ai_SetScenePoint(Obj *obj, AiBlock *ai, s32 idx) {
    SVECTOR pos;
    SVECTOR d2;
    s32 ox;
    s32 oz;
    s32 points = (s32) ((SceneCtl *) g_pSceneObj->ctl)->points;
    ScenePoint *point = (ScenePoint *) (idx * sizeof(ScenePoint) + points);
    s32 dx = point->dir.vx;
    s32 dz = point->dir.vz;
    s32 side = point->side;
    s32 kind = point->kind;

    pos = point->pos;
    ox = 0;
    oz = 0;
    d2 = (SVECTOR) {pos.vx - (obj->pos.x >> 16), pos.vy - (obj->pos.y >> 16), pos.vz - (obj->pos.z >> 16)};
    ai->approach = 1;
    ai->approachX = 0;
    ai->approachZ = 0;
    /* Por qué lado se entra (side 1 o 2, en el eje dominante de la dirección del punto): un punto de aproximación a
       100 hacia ese lado y el destino corrido 40 al otro. Sin lado, cerca (menos de 250) o con dirección nula, se va
       directo. */
    if (side == 4) {
        ai->approach = 0;
    } else if (abs(dx) > abs(dz)) {
        if (dx < 0) {
            if (side == 1) {
                ai->approachZ = 100;
                oz = -40;
            } else if (side == 2) {
                ai->approachZ = -100;
                oz = 40;
            } else {
                ai->approach = 0;
            }
        } else if (dx > 0) {
            if (side == 1) {
                ai->approachZ = -100;
                oz = 40;
            } else if (side == 2) {
                ai->approachZ = 100;
                oz = -40;
            } else {
                ai->approach = 0;
            }
        } else {
            ai->approach = 0;
        }
    } else {
        if (dz < 0) {
            if (side == 1) {
                ai->approachX = -100;
                ox = 40;
            } else if (side == 2) {
                ai->approachX = 100;
                ox = -40;
            } else {
                ai->approach = 0;
            }
        } else if (dz > 0) {
            if (side == 1) {
                ai->approachX = 100;
                ox = -40;
            } else if (side == 2) {
                ai->approachX = -100;
                ox = 40;
            } else {
                ai->approach = 0;
            }
        } else {
            ai->approach = 0;
        }
    }
    if (Vec_ApproxLen(&d2) < 0xFA) {
        ai->approach = 0;
    }
    /* El destino queda algo por detrás del punto según su dirección; los de clase 8, en el punto mismo, y sin sumar la
       posición del punto a approachX/Z, que se quedan en el desvío de ±100 (uno de los dos; el otro, 0) aunque
       `approach` siga a 1 (así en el original). */
    if (kind != 8) {
        setVector(&ai->target, pos.vx + ox - ((dx * 5) >> 10), pos.vy, pos.vz + oz - ((dz * 5) >> 10));
        ai->approachX += pos.vx + ox - ((dx * 25) >> 12);
        ai->approachZ += pos.vz + oz - ((dz * 25) >> 12);
    } else {
        ai->target = pos;
    }
    ai->heldPoint = idx;
    return ai->approach;
}

/* Objeto vivo más cercano de un tipo (sin contar los que están a 1000 o más de diferencia de altura). */
Obj *Obj_FindNearestOfType(Obj *obj, s32 type) {
    SVECTOR d;
    Obj *o = g_pObjectList;
    Obj *best = NULL;
    u16 bd = 0x7FFF;

    for (; o != NULL; o = o->next) {
        if (o->type == type && o != obj && !(o->flags & (OBJ_DELETED | OBJ_DEAD))) {
            u16 dist;

            d.vx = (obj->pos.x - o->pos.x) >> 16;
            d.vy = (obj->pos.y - o->pos.y) >> 16;
            d.vz = (obj->pos.z - o->pos.z) >> 16;
            dist = Vec_ApproxLen(&d);
            /* El más cercano (distancia aproximada), sin contar los que están a 1000 o más de diferencia de altura. */
            if (dist < bd) {
                s32 y = d.vy;

                if (y < 0) {
                    y = -y;
                }
                if (y < 1000) {
                    best = o;
                    bd = dist;
                }
            }
        }
    }
    return best;
}

/* Objeto vivo más cercano (sin contar los que están a 1000 o más de diferencia de altura) con algún bit de `flagMask` en flags y de
   `flag2Mask` en flags2 (-1 vale todo). */
Obj *Obj_FindNearest(Obj *obj, s32 flagMask, s32 flag2Mask) {
    Obj *o;
    s32 m2;
    Obj *best = NULL;
    u16 bd = 0x7FFF;

    for (o = g_pObjectList; o != NULL; o = o->next) {
        s32 m1 = 1;

        if (flagMask != -1) {
            m1 = o->flags & flagMask;
        }
        if (flag2Mask != -1) {
            m2 = o->flags2 & flag2Mask;
        } else {
            m2 = 1;
        }
        if (m1 != 0 && m2 != 0 && o != obj && !(o->flags & (OBJ_DELETED | OBJ_DEAD))) {
            SVECTOR d;
            u16 k;

            d.vx = (obj->pos.x - o->pos.x) >> 16;
            d.vy = (obj->pos.y - o->pos.y) >> 16;
            d.vz = (obj->pos.z - o->pos.z) >> 16;
            k = Vec_ApproxLen(&d);
            /* El más cercano (distancia aproximada), sin contar los que están a 1000 o más de diferencia de altura. */
            if (k < bd) {
                s32 y = d.vy;

                if (y < 0) {
                    y = -y;
                }
                if (y < 1000) {
                    best = o;
                    bd = k;
                }
            }
        }
    }
    return best;
}

/* Mira si hay paso libre y suelo a una distancia en una de cuatro direcciones (bits 1, 2, 4 y 8 de `dirs`: ±x y ±z) girada
 * con la matriz del objeto. */
s32 Obj_ProbeMove(Obj *obj, s32 dirs, s32 dist) {
    VECTOR a;
    VECTOR b;
    SVECTOR sv = {0, 0, 0, 0};
    SVECTOR c;
    SVECTOR d;
    s32 flag;
    s32 h;
    MATCH_REG(s32, flags, "$19"); /* pin: el original la tiene en s3 (sin él va a v1 y guarda un registro menos) */
    s32 hitDist = 0;

    flags = dirs;
    dirs &= 0xF;
    switch (dirs) {
    case 1:
        sv.vx = -dist;
        break;

    case 2:
        sv.vx = dist;
        break;

    case 4:
        sv.vz = dist;
        break;

    case 8:
        sv.vz = -dist;
        break;

    default:
        return 0;
    }

    /* El punto a esa distancia en los ejes del objeto, a media altura (o a la altura entera con el bit 0x10). */
    gte_SetRotMatrix(&obj->m);
    gte_SetTransMatrix(&obj->m);
    gte_ldv0(&sv);
    gte_rt();
    gte_stsv_mac(&sv);
    gte_stflg(&flag);
    {
        MATCH_REG(s32, m, "$2") = flags & 0x10; /* pin: sin él, `andi s3,s3` en el sitio */
        if (m) {
            h = obj->height;
        } else {
            h = obj->height >> 1;
        }
    }
    setVector(&a, obj->pos.x, obj->pos.y - h, obj->pos.z);
    setVector(&b, sv.vx << 16, a.vy, sv.vz << 16);
    /* Una pared en medio lo impide; con OBJ2_STOPS_AT_EDGE, también un desnivel de más de 400 hacia abajo (el suelo
       queda en g_ProbeFloorY). */
    if (World_TraceLine(&b, &a, &c, &d, &hitDist, &obj->trace, 0) >= 0) {
        return 0;
    }
    if (obj->flags2 & OBJ2_STOPS_AT_EDGE) {
        s16 y = Coll_WorldFloorAt(&b, 0, 1, 0, 0, 1);

        g_ProbeFloorY = y;
        if (((obj->pos.y >> 16) - y) < (-400)) {
            return 0;
        }
    }
    return dist + 1;
}

/* Índice de la ruta con esa clave, o -1 con error fatal. */
s32 Path_FindByKey(s32 key) {
    s32 i;
    s32 n = g_PathCount;
    Path *paths = g_Paths;

    for (i = 0; i < n; i++) {
        if ((s16) paths[i].key == (s16) key) {
            return i;
        }
    }
    Fatal_ShowCode(4, 0x40);
    return -1;
}

/* Índice del punto de la ruta `path` más cercano al objeto. */
s32 Path_NearestPoint(Obj *obj, s32 path) {
    SVECTOR d;
    s32 i;
    s32 best;
    u16 bd;
    Path *g;
    s32 n;
    PathPoint *pt;

    if (g_PathCount < path || path < 0) {
        Fatal_ShowCode(4, 0x40);
    }
    best = -1;
    bd = 0x7FFF;
    g = ELEM(g_Paths, path);
    n = g->numPoints;
    pt = g->points;
    for (i = 0; i < n; i++) {
        u16 dist;

        d.vx = (obj->pos.x >> 16) - pt[i].x;
        d.vy = (obj->pos.y >> 16) - pt[i].y;
        d.vz = (obj->pos.z >> 16) - pt[i].z;
        dist = Vec_ApproxLen(&d);
        if (dist < bd) {
            best = i;
            bd = dist;
        }
    }
    return best;
}
