/* Matrices del GTE para dibujar y posiciones de las articulaciones. */
#include "game.h"

/* Matriz del GTE para dibujar el modelo del jugador: la de vista (× 3, y achatada) por la del propio objeto con su giro
 * extra (modelRot), sin traslación; con la cámara animada (CAM_ANIM, CAM_BODY), solo el giro de la vista × 3 con una
 * traslación sin iniciar (el original no copia la de la vista: lo que haya en la pila, × 3). */
s32 Gte_SetPlayerMatrix(Obj *obj) {
    MATRIX m;
    MATRIX m2;
    CameraCtl *cam;
    MATRIX *d = &g_DrawCtx.cam.m;
    MATRIX *r;
    MATRIX *pm2;

#ifndef LEVEL2P
    cam = g_pCameraObj->ctl;
#else
    cam = inl_ObjFromHandle(((PlayerCtl *) obj->ctl)->hCamera)->ctl;
#endif
    /* Sin cámara animada, la matriz del jugador con el giro extra del modelo (modelRot), sin traslación: el modelo
       de las manos va pegado a la cámara. */
    if (!(cam->mode & (CAM_ANIM | CAM_BODY))) {
        VECTOR v;

        v.vx = obj->rot.x;
        v.vx += obj->modelRot.x;
        v.vy = obj->rot.y;
        v.vy += obj->modelRot.y;
        v.vz = obj->rot.z;
        v.vz += obj->modelRot.z;
        v.vx &= 0xFFFFFFF;
        v.vy &= 0xFFFFFFF;
        v.vz &= 0xFFFFFFF;
        Matrix_FromPosRotScale(&obj->pos, (Vec3 *) &v, &obj->scale, &m);
    }
    /* La de vista: solo la 3×3 (MTX_W 0 a 4), con las dos primeras filas por 3 (la tercera, la profundidad, no): el
       modelo se ve tres veces más cerca de lo que está. Su traslación `t` no se copia y queda sin valor (× 3): solo
       se usa con la cámara animada, porque si no MulMatrix2 no la toca y `m.t` es 0. */
    MTX_W(&m2, 0) = MTX_W(d, 0);
    MTX_W(&m2, 1) = MTX_W(d, 1);
    MTX_W(&m2, 2) = MTX_W(d, 2);
    MTX_W(&m2, 3) = MTX_W(d, 3);
    MTX_W(&m2, 4) = MTX_W(d, 4);
    m2.t[0] *= 3;
    m2.t[1] *= 3;
    m2.t[2] *= 3;
    m2.m[0][0] *= 3;
    m2.m[0][1] *= 3;
    m2.m[0][2] *= 3;
    m2.m[1][0] *= 3;
    m2.m[1][1] *= 3;
    m2.m[1][2] *= 3;
    pm2 = &m2;
    if (!(cam->mode & (CAM_ANIM | CAM_BODY))) {
        m.t[0] = 0;
        m.t[1] = 0;
        m.t[2] = 0;
        MulMatrix2(pm2, &m);
        r = &m;
    } else {
        r = pm2;
    }
    gte_SetRotMatrix(r);
    gte_SetTransMatrix(r);
    return (s32)r;
}

/* Carga en el GTE la matriz de vista por la matriz del objeto. */
void Gte_SetObjMatrix(Obj *obj) {
    MATRIX m;
    VECTOR v;
    MATRIX *d = &g_DrawCtx.cam.m;

    memcpy(&m, &obj->m, sizeof(MATRIX));
    ApplyMatrixLV(d, m.t, &v);
    MulMatrix2(d, &m);
    m.t[0] = v.vx + d->t[0];
    m.t[1] = v.vy + d->t[1];
    m.t[2] = v.vz + d->t[2];
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
}

/* Monta una MATRIX a partir de posición, ángulos (YXZ) y escala, los tres en 16.16. */
void Matrix_FromPosRotScale(Vec3 *pos, Vec3 *rot, Vec3 *scl, MATRIX *m) {
    SVECTOR r;
    VECTOR v;

    setVector(&r, rot->x >> 16, rot->y >> 16, rot->z >> 16);
    RotMatrixYXZ(&r, m);
    setVector(&v, pos->x >> 16, pos->y >> 16, pos->z >> 16);
    TransMatrix(m, &v);
    setVector(&v, scl->x >> 4, scl->y >> 4, scl->z >> 4);

    ScaleMatrix(m, &v);
}

/* Carga en el GTE la matriz de vista por la de una posición, unos ángulos y una escala. */
void Gte_SetPosRotScale(void *pos, void *rot, void *scl) {
    MATRIX m;
    VECTOR v;
    MATRIX *d = &g_DrawCtx.cam.m;

    Matrix_FromPosRotScale(pos, rot, scl, &m);
    ApplyMatrixLV(d, m.t, &v);
    MulMatrix2(d, &m);
    m.t[0] = v.vx + d->t[0];
    m.t[1] = v.vy + d->t[1];
    m.t[2] = v.vz + d->t[2];
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
}

#ifdef LEVEL2P
/* Vacía. El dibujo del jugador le pasa el objeto y su PlayerCtl.body cuando el cuerpo visible no tiene esqueleto. */
void PlayerBodyPose_Stub(Obj *obj, u8 *body) {
}
#endif

/* Vacía. Lo que se llama en vez de posar el esqueleto cuando el modelo no lo tiene. */
void DrawNoModel_Stub(void) {
}

/* Vacía. Obj_ApplyLights le pasa las luces del objeto. */
void ObjLights_Stub(Obj *obj, u8 *ambient, SVECTOR *dir, void *color, s32 unused, s32 unused2) {
}

/* Pone RenderObj.semiTrans. */
void RenderObj_SetSemiTrans(RenderObj *mdl, s32 semiTrans) {
    if (mdl != NULL) {
        mdl->semiTrans = semiTrans;
    }
}

/* Transforma un punto por la articulación n del modelo y la matriz del objeto, guardando y reponiendo la matriz del GTE. */
s32 RenderObj_JointToWorld(Obj *obj, RenderObj *mdl, s32 idx, SVECTOR *out, SVECTOR *v, MATRIX *mt) {
    VECTOR vl;

    if (mdl != NULL) {
        /* Con esqueleto: el punto `v` girado con la articulación (o la articulación misma) y luego con la matriz
           dada o la del objeto; el jugador, a la altura del ojo. */
        if (mdl->bones != 0) {
            inl_PushMatrix();
            if (v != NULL) {
                MATRIX m;

                if (mdl->pose != NULL) {
                    inl_QuatToMatrix(&mdl->pose[idx], &m);
                } else if (mdl->prevPose != NULL) {
                    inl_QuatToMatrix(&mdl->prevPose[idx], &m);
                } else {
                    inl_QuatToMatrix(&mdl->poseBuf[idx], &m);
                }
                m.t[0] = mdl->jointPos[idx].vx;
                m.t[1] = mdl->jointPos[idx].vy;
                m.t[2] = mdl->jointPos[idx].vz;
                gte_SetRotMatrix(&m);
                gte_SetTransMatrix(&m);
                gte_ldv0(v);
                gte_rt();
                gte_stsv_mac(out);
            } else {
                copyVector(out, &mdl->jointPos[idx]);
            }
            if (mt != NULL) {
                gte_SetRotMatrix(mt);
                gte_SetTransMatrix(mt);
            } else {
                gte_SetRotMatrix(&obj->m);
                gte_SetTransMatrix(&obj->m);
            }
            gte_ldv0(out);
            gte_rt();
            gte_stsv_mac(out);
            if (obj->type == TYPE_PLAYER) {
#ifndef LEVEL2P
                out->vy += ((CameraCtl *) g_pCameraObj->ctl)->eyeHeight;
#else
                out->vy += ((CameraCtl *) inl_ObjFromHandle(((PlayerCtl *) obj->ctl)->hCamera)->ctl)->eyeHeight;
#endif
            }
            inl_PopMatrix();
        } else {
            s32 flag;

            /* Sin esqueleto, el vértice `idx` del modelo. */
            copyVector(out, &mdl->verts[idx]);
            if (obj->type == TYPE_PLAYER) {
#ifndef LEVEL2P
                out->vy += ((CameraCtl *) g_pCameraObj->ctl)->eyeHeight;
#else
                out->vy += ((CameraCtl *) inl_ObjFromHandle(((PlayerCtl *) obj->ctl)->hCamera)->ctl)->eyeHeight;
#endif
            }
            inl_PushMatrix();
            if (mt != NULL) {
                gte_SetRotMatrix(mt);
                gte_SetTransMatrix(mt);
            } else {
                gte_SetRotMatrix(&obj->m);
                gte_SetTransMatrix(&obj->m);
            }
            RotTrans(out, &vl, &flag);
            inl_PopMatrix();
            copyVector(out, &vl);
        }
    }
    return (s32) out;
}

/* Posición en el mundo de la articulación `joint` del modelo del objeto. */
s32 Obj_JointPos(Obj *obj, s32 joint, SVECTOR *out, SVECTOR *offset, MATRIX *mt) {
    return RenderObj_JointToWorld(obj, obj->render, joint, out, offset, mt);
}

/* Posición en el mundo del punto n de un accesorio, guardando y reponiendo la matriz del GTE. */
s32 Attachment_VertWorldPos(Attachment *part, s32 point, SVECTOR *out) {
    if (part != NULL) {
        VECTOR v;
        long flag;

        out->vx = (part->render.verts)[point].vx;
        out->vy = (part->render.verts)[point].vy;
        out->vz = (part->render.verts)[point].vz;
        inl_PushMatrix();
        if (part->joint != 0 && (part->flags & ATT_SHOWN)) {
            gte_SetRotMatrix(&part->mtx);
            gte_SetTransMatrix(&part->mtx);
        } else {
            MATRIX m;

            Matrix_FromPosRotScale(&part->pos, &part->rot, &part->scale, &m);
            gte_SetRotMatrix(&m);
            gte_SetTransMatrix(&m);
        }
        RotTrans(out, &v, &flag);
        inl_PopMatrix();
        copyVector(out, &v);
    }
    return (s32) out;
}

/* 1 si la caja (mínimo, máximo) puede verse: por cada plano del volumen de visión proyecta la esquina más adentrada y descarta si queda detrás, fuera de la pantalla por algún lado o más lejos que farDist. */
s32 Box_InView(SVECTOR *min, SVECTOR *max) {
#define PICK_BOX_CORNER(o) \
    nx = view->planes[o].normal.x; \
    ny = view->planes[o].normal.y; \
    nz = view->planes[o].normal.z; \
    if (nx < 0) { \
        v.vx = min->vx; \
    } else { \
        v.vx = max->vx; \
    } \
    if (ny < 0) { \
        v.vy = min->vy; \
    } else { \
        v.vy = max->vy; \
    } \
    if (nz < 0) { \
        v.vz = min->vz; \
    } else { \
        v.vz = max->vz; \
    }
    SVECTOR v;
    s16 sxy[2];
    s32 flag;
    s32 z;
    View *view;
    s32 ret;
    s32 nx;
    s32 ny;
    s32 nz;
    MATRIX *d;

    ret = 0;
#ifndef LEVEL2P
    view = ((CameraCtl *) g_pCameraObj->ctl)->view;
#else
    view = ((CameraCtl *) g_pDrawCamera->ctl)->view;
#endif
    d = &g_DrawCtx.cam.m;
    gte_SetRotMatrix(d);
    gte_SetTransMatrix(d);
    /* Cada prueba proyecta la esquina del plano siguiente mientras mira la anterior: delante de la cámara, dentro de
       los cuatro bordes y antes del plano lejano. */
    PICK_BOX_CORNER(0)
    gte_ldv0(&v);
    gte_rtps();
    PICK_BOX_CORNER(1)
    gte_stflg(&flag);
    if (flag & GTE_FLAG_SZ) {
        return ret;
    }
    gte_ldv0(&v);
    gte_rtps();
    PICK_BOX_CORNER(2)
    gte_stsxy(sxy);
    if (sxy[0] < 0) {
        return ret;
    }
    gte_ldv0(&v);
    gte_rtps();
    PICK_BOX_CORNER(3)
    gte_stsxy(sxy);
    if (g_DrawCtx.viewW < sxy[0]) {
        return ret;
    }
    gte_ldv0(&v);
    gte_rtps();
    PICK_BOX_CORNER(4)
    gte_stsxy(sxy);
    if (sxy[1] < 0) {
        return ret;
    }
    gte_ldv0(&v);
    gte_rtps();
    PICK_BOX_CORNER(5)
    gte_stsxy(sxy);
    if (g_DrawCtx.viewH < sxy[1]) {
        return ret;
    }
    gte_ldv0(&v);
    gte_rtps();
    gte_stsz(&z);
    if (view->farDist >= (z << 16)) {
        ret = 1;
    }
    return ret;
#undef PICK_BOX_CORNER
}

/* 1 si la esfera de límites del objeto (bound, boundRadius) puede verse. */
s32 Obj_BoundsInView(Obj *obj) {
    SVECTOR lo;
    SVECTOR hi;

    setVector(&lo, obj->bound.vx - obj->boundRadius, obj->bound.vy - obj->boundRadius,
              obj->bound.vz - obj->boundRadius);
    setVector(&hi, obj->bound.vx + obj->boundRadius, obj->bound.vy + obj->boundRadius,
              obj->bound.vz + obj->boundRadius);
    return Box_InView(&lo, &hi) != 0;
}
