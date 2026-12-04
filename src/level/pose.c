/* Poses: huesos, interpolación y vértices de las mallas. */
#include "game.h"

#ifdef LEVEL2P
#define Skin_TransformBones Skin_TransformBones2P /* en el SLUS cada overlay tiene su copia */
#endif
s32 Skin_TransformBones();
s32 SquareRoot12(s32);
void Pose_SlerpQuarter(Quat *pb, Quat *pa, Quat *pd, s32 count);
extern s32 k_SlerpLinear;
extern s32 k_SlerpEps;
extern s32 g_SkinNumJoints;
extern s32 g_SkinNumLists;
extern void *g_pSkinScratch;
extern Quat g_PoseQuat[];
extern u8 g_SkinScratch[];

/* Transforma los vértices de la malla con la pose de cada hueso y deja en `lists` sus punteros por hueso. */
s32 RenderObj_SkinVerts(RenderObj *mdl, Bone *bones, PoseFrame *pose, SVECTOR **lists) {
    MATRIX m;
    SVECTOR *rootPos;
    SkinVertSet *verts = mdl->skinVerts;

    *(s32 *) &m.m[0][0] = 0x1000;
    *(s32 *) &m.m[0][2] = 0;
    *(s32 *) &m.m[1][1] = 0x1000;
    *(s32 *) &m.m[2][0] = 0;
    m.m[2][2] = 0x1000;
    rootPos = &mdl->rootPos;
    m.t[0] = rootPos->vx;
    m.t[1] = rootPos->vy;
    m.t[2] = rootPos->vz;
    g_SkinNumJoints = pose->numJoints;
    *(s32 *) SKIN_ZRANGE = 0;
    g_SkinNumLists = verts->numGroups;
    g_pSkinScratch = g_SkinScratch;
    m.t[0] <<= 19;
    m.t[1] <<= 19;
    m.t[2] <<= 19;
    return Skin_TransformBones(bones, &m, lists, mdl);
}

#ifdef LEVEL2P
/* Pose_SlerpQuarter con la cuenta en un byte. */
void Pose_Blend(Quat *pb, Quat *pa, Quat *pd, s32 count) {
    Pose_SlerpQuarter(pb, pa, pd, count & 0xFF);
}
#endif

/* Descomprime los cuaterniones de una pose (12 bits por componente, dos cada tres palabras) y devuelve el final de la
 * salida. */
Quat *Pose_Unpack(s32 *src, Quat *dst, s32 n) {
    s32 i;
    s32 a, b;
    s32 w, x, y, z;
    s32 t;
    s32 *s = src;

    for (i = n >> 1; i > 0; s += 3, i--) {
        s32 c;

        n -= 2;
        w = s[0];
        b = s[1];
        c = s[2];
        a = w;
        w >>= 20;
        x = a << 16;
        x >>= 16;
        x >>= 4;
        y = b << 20;
        y >>= 16;
        y >>= 4;
        z = b >> 12;
        z <<= 28;
        z >>= 20;
        t = (u32) a >> 12;
        t &= 0xF0;
        z |= t;
        t = a & 0xF;
        z |= t;
        w <<= 1;
        dst->w = w;
        w = c << 16;
        w >>= 20;
        x <<= 1;
        dst->x = x;
        x = b >> 20;
        y <<= 1;
        dst->y = y;
        y = c << 4;
        y >>= 20;
        z <<= 1;
        dst->z = z;
        z = c >> 28;
        z <<= 8;
        t = c & 0xF;
        t <<= 4;
        z |= t;
        t = (u32) b >> 16;
        t &= 0xF;
        z |= t;
        dst++;
        w <<= 1;
        x <<= 1;
        y <<= 1;
        z <<= 1;
        dst->w = w;
        dst->x = x;
        dst->y = y;
        dst->z = z;
        dst++;
    }
    if (n & 1) {
        w = s[0];
        b = s[1];
        a = w;
        w >>= 20;
        x = a << 16;
        x >>= 16;
        x >>= 4;
        y = b << 20;
        y >>= 16;
        y >>= 4;
        z = b >> 12;
        z <<= 28;
        z >>= 20;
        t = (u32) a >> 12;
        t &= 0xF0;
        z |= t;
        t = a & 0xF;
        z |= t;
        w <<= 1;
        x <<= 1;
        y <<= 1;
        z <<= 1;
        dst->w = w;
        dst->x = x;
        dst->y = y;
        dst->z = z;
        dst++;
    }
    return dst;
}

/* Interpola un cuarto del camino entre dos poses de cuaterniones (lineal si casi coinciden). */
static inline void inl_SlerpQuarter(Quat *pa, Quat *pb, Quat *pd, s32 count) {
    Quat *end;
    s32 a0, a1, a2, a3, b0, b1, b2, b3;
    s32 d, s, ang, h, ka, kb;
    s32 neg;

    end = pd + count;
    WHILE(pd != end) {
        a0 = pa->x;
        a1 = pa->y;
        a2 = pa->z;
        a3 = pa->w;
        b0 = pb->x;
        b1 = pb->y;
        b2 = pb->z;
        b3 = pb->w;
        /* Coseno del ángulo entre los dos (producto escalar en 4.12). Iguales: se copia el primero. Si no, por el
           camino corto (con el signo del segundo cambiado si el coseno es negativo): lineal cuando están muy cerca
           y, si no, slerp con los pesos sen((1-t)·θ)/sen θ y sen(t·θ)/sen θ. */
        d = a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3;
        d += 0x800;
        d >>= 12;
        if (d < 0x1000 - k_SlerpEps || d > 0x1000 + k_SlerpEps) {
            neg = d < 0;
            if (neg) {
                d = -d;
            }
            if (0x1000 - d < k_SlerpLinear) {
                if (neg) {
                    pd->x = a0 + ((-b0 - a0 + 2) >> 2);
                    pd->y = a1 + ((-b1 - a1 + 2) >> 2);
                    pd->z = a2 + ((-b2 - a2 + 2) >> 2);
                    pd->w = a3 + ((-b3 - a3 + 2) >> 2);
                } else {
                    pd->x = a0 + ((b0 - a0 + 2) >> 2);
                    pd->y = a1 + ((b1 - a1 + 2) >> 2);
                    pd->z = a2 + ((b2 - a2 + 2) >> 2);
                    pd->w = a3 + ((b3 - a3 + 2) >> 2);
                }
            } else {
                s = SquareRoot12((0x1000800 - d * d) >> 12);
                ang = ratan2(s, d);
                h = (ang + 2) >> 2;
                ka = (rsin(ang - h) << 17) / s;
                kb = (rsin(h) << 17) / s;
                if (neg) {
                    kb = -kb;
                }
                pd->x = (ka * a0 + kb * b0 + 0x10000) >> 17;
                pd->y = (ka * a1 + kb * b1 + 0x10000) >> 17;
                pd->z = (ka * a2 + kb * b2 + 0x10000) >> 17;
                pd->w = (ka * a3 + kb * b3 + 0x10000) >> 17;
            }
        } else {
            pd->x = a0;
            pd->y = a1;
            pd->z = a2;
            pd->w = a3;
        }
        pa++;
        pb++;
        pd++;
    }
}

/* Interpola la mitad del camino entre dos poses. */
static inline void inl_SlerpHalf(Quat *pa, Quat *pb, Quat *pd, s32 count) {
    Quat *end;
    s32 a0, a1, a2, a3, b0, b1, b2, b3;
    s32 d, s, ang, h, ka, kb;
    s32 neg;

    end = pd + count;
    WHILE(pd != end) {
        a0 = pa->x;
        a1 = pa->y;
        a2 = pa->z;
        a3 = pa->w;
        b0 = pb->x;
        b1 = pb->y;
        b2 = pb->z;
        b3 = pb->w;
        /* Como inl_SlerpQuarter, con t = 1/2. */
        d = a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3;
        d += 0x800;
        d >>= 12;
        if (d < 0x1000 - k_SlerpEps || d > 0x1000 + k_SlerpEps) {
            neg = d < 0;
            if (neg) {
                d = -d;
            }
            if (0x1000 - d < k_SlerpLinear) {
                if (neg) {
                    pd->x = (a0 - b0 + 1) >> 1;
                    pd->y = (a1 - b1 + 1) >> 1;
                    pd->z = (a2 - b2 + 1) >> 1;
                    pd->w = (a3 - b3 + 1) >> 1;
                } else {
                    pd->x = (a0 + b0 + 1) >> 1;
                    pd->y = (a1 + b1 + 1) >> 1;
                    pd->z = (a2 + b2 + 1) >> 1;
                    pd->w = (a3 + b3 + 1) >> 1;
                }
            } else {
                s = SquareRoot12((0x1000800 - d * d) >> 12);
                ang = ratan2(s, d);
                h = (ang + 1) >> 1;
                ka = (rsin(ang - h) << 17) / s;
                kb = (rsin(h) << 17) / s;
                if (neg) {
                    kb = -kb;
                }
                pd->x = (ka * a0 + kb * b0 + 0x10000) >> 17;
                pd->y = (ka * a1 + kb * b1 + 0x10000) >> 17;
                pd->z = (ka * a2 + kb * b2 + 0x10000) >> 17;
                pd->w = (ka * a3 + kb * b3 + 0x10000) >> 17;
            }
        } else {
            pd->x = b0;
            pd->y = b1;
            pd->z = b2;
            pd->w = b3;
        }
        pa++;
        pb++;
        pd++;
    }
}

/* Interpola tres cuartos del camino entre dos poses. */
static inline void inl_Slerp3Quarters(Quat *pa, Quat *pb, Quat *pd, s32 count) {
    Quat *end;
    s32 a0, a1, a2, a3, b0, b1, b2, b3;
    s32 d, s, ang, h, ka, kb;
    s32 neg;

    end = pd + count;
    WHILE(pd != end) {
        a0 = pa->x;
        a1 = pa->y;
        a2 = pa->z;
        a3 = pa->w;
        b0 = pb->x;
        b1 = pb->y;
        b2 = pb->z;
        b3 = pb->w;
        /* Como inl_SlerpQuarter, con t = 3/4. */
        d = a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3;
        d += 0x800;
        d >>= 12;
        if (d < 0x1000 - k_SlerpEps || d > 0x1000 + k_SlerpEps) {
            neg = d < 0;
            if (neg) {
                d = -d;
            }
            if (0x1000 - d < k_SlerpLinear) {
                if (neg) {
                    pd->x = -b0 + ((a0 + b0 + 2) >> 2);
                    pd->y = ((a1 + b1 + 2) >> 2) - b1;
                    pd->z = ((a2 + b2 + 2) >> 2) - b2;
                    pd->w = ((a3 + b3 + 2) >> 2) - b3;
                } else {
                    pd->x = b0 + ((a0 - b0 + 2) >> 2);
                    pd->y = b1 + ((a1 - b1 + 2) >> 2);
                    pd->z = b2 + ((a2 - b2 + 2) >> 2);
                    pd->w = b3 + ((a3 - b3 + 2) >> 2);
                }
            } else {
                s = SquareRoot12((0x1000800 - d * d) >> 12);
                ang = ratan2(s, d);
                h = (ang + 2) >> 2;
                ka = (rsin(ang - h) << 17) / s;
                kb = (rsin(h) << 17) / s;
                if (neg) {
                    kb = -kb;
                }
                pd->x = (kb * a0 + ka * b0 + 0x10000) >> 17;
                pd->y = (kb * a1 + ka * b1 + 0x10000) >> 17;
                pd->z = (kb * a2 + ka * b2 + 0x10000) >> 17;
                pd->w = (kb * a3 + ka * b3 + 0x10000) >> 17;
            }
        } else {
            pd->x = b0;
            pd->y = b1;
            pd->z = b2;
            pd->w = b3;
        }
        pa++;
        pb++;
        pd++;
    }
}

/* Descomprime la pose de un fotograma de una animación y, si no es fotograma clave, la interpola entre el anterior y el siguiente. */
Quat *RenderObj_UnpackPose(RenderObj *mdl, s32 anim, s32 frame, Quat *dst) {
    s32 k;
    PoseAnim *poseAnim = mdl->poseAnims[anim];
    PoseFrame *frames = &poseAnim->frames[frame];
    u8 blend = frames->blend;
    s32 n = frames->numJoints;
    s32 prev = frame - (blend & 0xF);
    s32 next = frame + (blend >> 4);

    /* `blend` da cuántos fotogramas atrás (4 bits bajos) y adelante (altos) están las claves; el fotograma está a
       1/4, 1/2 o 3/4 entre ellas. Las dos claves se descomprimen en el scratchpad y se mezclan. */
    if (frames->quats != NULL) {
        k = 0;
    } else if (ABS(next - prev) == 2) {
        k = 2;
    } else {
        k = ABS(frame - prev);
    }
    if (k != 0) {
        Quat *buf = (Quat *) SCRATCHPAD(0x0);
        PoseFrame *f = &poseAnim->frames[prev];
        PoseFrame *g = &poseAnim->frames[next];
        Quat *pb = Pose_Unpack(f->quats, buf, n);

        Pose_Unpack(g->quats, pb, n);
        switch (k) {
        case 1:
            inl_SlerpQuarter(buf, pb, dst, n);
            break;
        case 2:
            inl_SlerpHalf(buf, pb, dst, n);
            break;
        case 3:
            inl_Slerp3Quarters(buf, pb, dst, n);
            break;
        }
        return dst;
    }
    Pose_Unpack(frames->quats, dst, n);
    return dst;
}

/* Fotograma de una animación del modelo. */
static inline PoseFrame *inl_PoseFrame(RenderObj *mdl, s32 anim, s32 frame) {
    return &mdl->poseAnims[anim]->frames[frame];
}

/* Calcula la pose del modelo: la del fotograma, o la mezcla con la pose anterior mientras dura la transición. */
void Obj_PoseSkeleton(Obj *unused, RenderObj *mdl) {
    s16 tr[3];
    PoseSel *sel;
    s32 anim, frame, alt, blend;
    s16 *pA0;

    sel = &mdl->sel[0];
    frame = sel->frame;
    anim = mdl->sel[0].anim;
    alt = sel->blendFrame;
    blend = mdl->blend;
    /* Sin animación no hay pose; sin mezcla y con el mismo fotograma que ya se calculó, no hay nada que hacer. */
    if (anim < 0) {
        sel->shownAnim = -1;
        sel->shownFrame = -1;
        return;
    }
    if (blend == 0 && anim == sel->shownAnim && frame == sel->shownFrame) {
        return;
    }
    /* Mezcla: la pose guardada al cambiar de animación hacia la del fotograma de entrada (blendFrame, o el fijo), en
       cuartos según los fotogramas de mezcla que quedan, y la raíz igual. Sin pose anterior, se toma la nueva sin
       mezclar. */
    if (blend > 0 && sel->shownAnim != -1) {
        Quat *r;
        s16 *p98;
        s32 n = inl_PoseFrame(mdl, anim, frame)->numJoints;

        if (mdl->pose == NULL) {
            /* Sin mezcla, la pose del fotograma. La función no devuelve nada. */
            mdl->pose = RenderObj_UnpackPose(mdl, anim, frame, mdl->poseBuf);
            return;
        }
        frame = alt;
        if (mdl->blendFrameFix >= 0) {
            frame = mdl->blendFrameFix;
        }
        mdl->blendAnim = anim;
        mdl->blendFrame = frame;
        r = RenderObj_UnpackPose(mdl, anim, frame, g_PoseQuat);
        tr[0] = mdl->poseAnims[anim]->frames[frame].root.x;
        tr[1] = mdl->poseAnims[anim]->frames[frame].root.y;
        tr[2] = mdl->poseAnims[anim]->frames[frame].root.z;
        pA0 = (s16 *)&mdl->prevRootPos;
        p98 = (s16 *)&mdl->rootPos;
        switch (4 - blend) {
        case 1:
            inl_SlerpQuarter(mdl->prevPose, r, mdl->poseBuf, n);
            mdl->pose = mdl->poseBuf;
            p98[0] = pA0[0] + ((tr[0] - pA0[0]) >> 2);
            p98[1] = pA0[1] + ((tr[1] - pA0[1]) >> 2);
            p98[2] = pA0[2] + ((tr[2] - pA0[2]) >> 2);
            break;
        case 2:
            inl_SlerpHalf(mdl->prevPose, r, mdl->poseBuf, n);
            mdl->pose = mdl->poseBuf;
            p98[0] = pA0[0] + ((tr[0] - pA0[0]) >> 1);
            p98[1] = pA0[1] + ((tr[1] - pA0[1]) >> 1);
            p98[2] = pA0[2] + ((tr[2] - pA0[2]) >> 1);
            break;
        case 3:
            inl_Slerp3Quarters(mdl->prevPose, r, mdl->poseBuf, n);
            mdl->pose = mdl->poseBuf;
            p98[0] = tr[0] - ((tr[0] - pA0[0]) >> 2);
            p98[1] = tr[1] - ((tr[1] - pA0[1]) >> 2);
            p98[2] = tr[2] - ((tr[2] - pA0[2]) >> 2);
            break;
        case 0:
            mdl->pose = mdl->prevPose;
            p98[0] = pA0[0];
            p98[1] = pA0[1];
            p98[2] = pA0[2];
            break;
        }
    } else {
        if (blend > 0) {
            mdl->blend = 0;
        }
        mdl->pose = RenderObj_UnpackPose(mdl, anim, frame, mdl->poseBuf);
    }
    sel->shownAnim = anim;
    sel->shownFrame = frame;
}

#ifdef LEVEL2P
/* Llama a Obj_PoseSkeleton con el modelo `mdl` (Obj_DefaultDraw: el cuerpo del jugador, PlayerCtl.body). */
void Obj_PoseSkeletonThunk(Obj *obj, void *mdl) {
    Obj_PoseSkeleton(obj, mdl);
}
#endif

void Obj_PoseSkeleton(Obj *unused, RenderObj *mdl);

/* Recalcula la pose del esqueleto del objeto si aún no se hizo en este fotograma (Obj.poseStamp). */
void Obj_UpdatePose(Obj *obj) {
    if (obj->poseStamp != g_FrameCount) {
        obj->poseStamp = g_FrameCount;
        Obj_PoseSkeleton(obj, obj->render);
    }
}

#ifdef LEVEL2P
/* Interpola un cuarto del camino entre dos poses de cuaterniones (lineal si casi coinciden). */
void Pose_SlerpQuarter(Quat *pb, Quat *pa, Quat *pd, s32 count) {
    Quat *end = pd + (count & 0xFF);

    WHILE(pd != end) {
        s32 a0;
        s32 a1;
        s32 a2;
        s32 a3;
        s32 b0;
        s32 b1;
        s32 b2;
        s32 b3;
        s32 d;

        b0 = pb->x;
        b1 = pb->y;
        b2 = pb->z;
        b3 = pb->w;
        a0 = pa->x;
        a1 = pa->y;
        a2 = pa->z;
        a3 = pa->w;
        /* Como inl_SlerpQuarter con los argumentos al revés: un cuarto desde `pa` hacia `pb`. En el caso lineal con
           coseno negativo da el cuaternión con el signo cambiado, que es el mismo giro. */
        d = b0 * a0 + b1 * a1 + b2 * a2 + b3 * a3;
        d += 0x800;
        d >>= 12;
        if (d < 0x1000 - k_SlerpEps || d > 0x1000 + k_SlerpEps) {
            u32 neg = d < 0;

            if (neg) {
                d = -d;
            }
            if (0x1000 - d < k_SlerpLinear) {
                if (neg) {
                    pd->x = ((b0 + a0 + 2) >> 2) - a0;
                    pd->y = ((b1 + a1 + 2) >> 2) - a1;
                    pd->z = ((b2 + a2 + 2) >> 2) - a2;
                    pd->w = ((b3 + a3 + 2) >> 2) - a3;
                } else {
                    pd->x = a0 + ((b0 - a0 + 2) >> 2);
                    pd->y = a1 + ((b1 - a1 + 2) >> 2);
                    pd->z = a2 + ((b2 - a2 + 2) >> 2);
                    pd->w = a3 + ((b3 - a3 + 2) >> 2);
                }
            } else {
                s32 len = SquareRoot12((0x1000800 - d * d) >> 12);
                s32 ang = ratan2(len, d);
                s32 h = (ang + 2) >> 2;
                s32 ka = (rsin(ang - h) << 17) / len;
                s32 kb = (rsin(h) << 17) / len;

                if (neg) {
                    kb = -kb;
                }
                pd->x = (kb * b0 + ka * a0 + 0x10000) >> 17;
                pd->y = (kb * b1 + ka * a1 + 0x10000) >> 17;
                pd->z = (kb * b2 + ka * a2 + 0x10000) >> 17;
                pd->w = (kb * b3 + ka * a3 + 0x10000) >> 17;
            }
        } else {
            pd->x = a0;
            pd->y = a1;
            pd->z = a2;
            pd->w = a3;
        }
        pb++;
        pa++;
        pd++;
    }
}
#endif
