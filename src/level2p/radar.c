/* Radar del modo de dos jugadores. */
#include "game.h"

extern POLY_F4 g_RadarRing[2][2][32];
extern LINE_F2 g_RadarCrosses[2][2][4];

/* Prepara las líneas del radar del jugador `idx`, por bufIdx (en LEVEL2P, la vista): la cruz del centro y las dos del
   punto del rival. */
void Radar_InitFrame(s32 idx) {
    s32 i;
    s32 j;
    u8 x = 0x3C;
    u8 y = 0x2C;

    for (j = 0; j < 2; j++) {
        LINE_F2 *prim = g_RadarCrosses[idx][j];

        /* Las dos primeras, una cruz azul de 3 píxeles en el centro (60, 44); las dos siguientes, rojas, son la cruz
           del rival, que Radar_DrawBlip coloca y colorea al dibujar. */
        for (i = 0; i < 2; prim++, i++) {
            SetLineF2(prim);
            setRGB0(prim, 0x40, 0x40, 0xDC);
            setXY2(prim, x, y, x, y);
            if (i != 0) {
                prim->y0--;
                prim->y1++;
            } else {
                prim->x0--;
                prim->x1++;
            }
        }
        for (; i < 4; prim++, i++) {
            u8 r = 0xFF;
            u8 g = 0x20;
            SetLineF2(prim);
            setRGB0(prim, r, g, g);
        }
    }
}

/* Monta los 32 segmentos del anillo de salud de un jugador. */
void Radar_InitRing(s32 idx) {
    s32 ang;
    s32 flag = 0;
    POLY_F4 *a = g_RadarRing[idx][0];
    POLY_F4 *b = g_RadarRing[idx][1];

    /* Como HealthRing_Init de LEVEL, con radios 12 y 16: cada par lleva un paquete de 11 palabras que incluye el impar
       siguiente (con su `tag` a 0), así que se dibujan los 32 sin huecos. */
    for (ang = 0; ang < 0x1000; flag ^= 1, a++, b++, ang += 0x80) {
        s32 cos = rcos(ang);
        s32 sin0 = rsin(ang);
        s32 c1 = rcos(ang + 0x80);
        s32 sin1 = rsin(ang + 0x80);

        if (flag == 0) {
            setlen(a, 11);
            setlen(b, 11);
        } else {
            a->tag = 0;
            b->tag = 0;
        }
        a->code = 0x28;
        b->code = 0x28;
        a->x0 = b->x0 = ((sin0 * 16 + 0x800) >> 12) * 2 + 0x3C;
        a->y0 = b->y0 = 0x2C - ((cos * 16 + 0x800) >> 12);
        a->x1 = b->x1 = ((sin0 * 12 + 0x800) >> 12) * 2 + 0x3C;
        a->y1 = b->y1 = 0x2C - ((cos * 12 + 0x800) >> 12);
        a->x2 = b->x2 = ((sin1 * 16 + 0x800) >> 12) * 2 + 0x3C;
        a->y2 = b->y2 = 0x2C - ((c1 * 16 + 0x800) >> 12);
        a->x3 = b->x3 = ((sin1 * 12 + 0x800) >> 12) * 2 + 0x3C;
        a->y3 = b->y3 = 0x2C - ((c1 * 12 + 0x800) >> 12);
    }
    Radar_InitFrame(idx);
}

/* El otro jugador. */
static __inline__ Obj *inl_Rival(Obj *obj) {
    if (obj == g_pPlayerObj) {
        return g_pPlayerObj2;
    }
    return g_pPlayerObj;
}

/* Radar del jugador `pad`: dibuja la cruz del centro y una cruz con la posición relativa del rival (color por la
   diferencia de altura). */
void Radar_DrawBlip(Obj *obj, s32 pad, u32 *ot, s32 bufIdx) {
    VECTOR tr = {0, 0, 0, 0};
    MATRIX m;
    SVECTOR in;
    VECTOR out;
    LINE_F2 *prim;
    s32 i;
    Obj *q;
    s32 dist;
    s16 x;
    s16 y;
    s16 h;
    s16 v;

    inl_PushMatrix();
    /* La cruz del centro (el propio jugador). */
    prim = g_RadarCrosses[pad][bufIdx];
    for (i = 0; i < 2; i++) {
        addPrim(ot, prim);
        prim++;
    }
    q = inl_Rival(obj);
    /* El rival en planta, en los ejes del jugador; pasados 5120 se queda en el borde (a 5 · 1024 en la dirección del
       rival). */
    dist = Obj_ApproxDistXZ(obj, q) >> 16;
    if (dist > 0x1400) {
        in.vx = (((q->pos.x - obj->pos.x) >> 16) * 5 << 10) / dist;
        in.vy = 0;
        in.vz = (((q->pos.z - obj->pos.z) >> 16) * 5 << 10) / dist;
    } else {
        setVector(&in, (q->pos.x - obj->pos.x) >> 16, 0, (q->pos.z - obj->pos.z) >> 16);
    }
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
    m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
    RotMatrixY(-obj->rot.y >> 16, &m);
    TransMatrix(&m, &tr);
    gte_SetRotMatrix(&m);
    gte_SetTransMatrix(&m);
    gte_ldv0(&in);
    gte_rtv0();
    gte_stlvnl(&out);
    x = out.vx >> 8;
    y = -out.vz >> 9;
    /* El color dice la altura: más rojo si el rival está por encima, más verde si está por debajo. */
    v = (obj->pos.y - q->pos.y) >> 18;
    h = v;
    if (v > 100) {
        h = 100;
    } else if (v < -100) {
        h = -100;
    }
    h = 100 - h;
    /* El punto: una cruz de dos líneas de 3 píxeles en (60 + x, 44 + y), la posición del rival desde el centro del
       radar. */
    for (; i < 4; i++) {
        setXY2(prim, x + 0x3C, y + 0x2C, x + 0x3C, y + 0x2C);
        if (i & 1) {
            prim->y0 -= 1;
            prim->y1 += 1;
        } else {
            prim->x0 -= 1;
            prim->x1 += 1;
        }
        prim->r0 = ~h;
        prim->g0 = h + 0x20;
        addPrim(ot, prim);
        prim++;
    }
    inl_PopMatrix();
}

/* Radar y anillo de salud del jugador: 32 segmentos, los perdidos casi negros (1, 1, 1) y el resto en degradado de
 * verde a rojo; solo se encadenan los pares. */
void Radar_Draw(Obj *obj) {
    s32 pad = ((PlayerCtl *) obj->ctl)->pad;

    if (g_Paused == 0) {
        POLY_F4 *p;
        s8 g;
        s8 r;
        s8 b;
        s32 i;
        s32 *ot = g_DrawCtx.ot;
        s32 bufIdx = g_DrawCtx.bufIdx;
        s32 health = obj->health >> 16;

        /* El anillo de salud, como el de LEVEL (HitIndicator_Draw): un segmento por punto de salud perdido casi
           negro y el resto de verde a rojo; solo se encadenan los pares, cuyo paquete lleva también el impar. */
        Radar_DrawBlip(obj, pad, ot, bufIdx);
        p = (POLY_F4 *) g_RadarRing[pad][bufIdx];
        g = 0x40;
        r = 0;
        b = 0;
        for (i = 0; i < 0x20 - health; p++, i++) {
            setRGB0(p, 1, 1, 1);
            if (i < 0x10) {
                g += 1;
                r += 5;
            } else {
                g -= 5;
                r -= 1;
            }
            if (!(i & 1)) {
                addPrim(ot, p);
            }
        }
        for (; i < 0x20; p++, i++) {
            setRGB0(p, r, g, b);
            if (i < 0x10) {
                g += 1;
                r += 5;
            } else {
                g -= 5;
                r -= 1;
            }
            if (!(i & 1)) {
                addPrim(ot, p);
            }
        }
    }
}
