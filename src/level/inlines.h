/* Macros y funciones inline que se usan en más de un módulo. */
#define ABS(x) ((x) >= 0 ? (x) : -(x))

/* Al azar en [0, n) y en [-r, r). Macros donde inl_Rand cambia el orden (gcc evalúa antes el argumento). */
#define RAND_OR0(n) ((n) ? (rand() * (n)) >> 15 : 0)

/* Punto n de los que deja el GTE en pantalla (SXY0…). */
#define SCR_XY(sc, n) (((Vec2 *) &(sc)->sx0)[n])
#define SCR_XYW(sc, n) (*(s32 *) &SCR_XY(sc, n)) /* x e y en una palabra */

/* x e y de un SVECTOR en una palabra. */
#define SV_XY(v) (*(s32 *) (v))

#define RAND_SIGNED(r) ((r) * 2 == 0 ? -(r) : ((rand() * ((r) << 1)) >> 15) - (r))
#define RAND_RANGE(a, n) ((n) == 0 ? (a) : (a) + ((rand() * (n)) >> 15)) /* en [a, a + n) */
#define RAND(r) (rand() * (r) >> 15)

/* Frena x hacia 0 en f (partículas). */
#define BRAKE_TO_0(x, drag) \
    { \
        s32 v = x; \
        s32 f = drag; \
        s32 t; \
        if (abs(v) > f) { \
            if (v > 0) { \
                t = v - f; \
            } else { \
                t = v + f; \
            } \
            x = t; \
        } else { \
            x = 0; \
        } \
    }

/* Ayudantes en línea del original (inl_*), comunes a varias funciones. */
/* Palabra n de una matriz: dos elementos seguidos de la rotación (0 a 4) o la traslación (5 a 7). */
#define MTX_W(m, n) (((s32 *) (m))[n])

/* Dos registros de control seguidos del GTE a la pila de matrices. */
#define GTE_SAVE_PAIR(m, n0, n1)     \
    {                                \
        s32 a;                       \
        s32 b;                       \
                                     \
        gte_cfc2(a, n0);             \
        gte_cfc2(b, n1);             \
        MTX_W(m, n0) = a;       \
        MTX_W(m, n1) = b;       \
    }

/* Guarda en la pila g_GteSaveStack la matriz (rotación y traslación) del GTE. */
static __inline__ void inl_PushMatrix(void) {
    s32 top = g_GteSaveTop;
    u8 *m = g_GteSaveStack;

    m += top;
    GTE_SAVE_PAIR(m, 0, 1);
    GTE_SAVE_PAIR(m, 2, 3);
    GTE_SAVE_PAIR(m, 4, 5);
    GTE_SAVE_PAIR(m, 6, 7);
    g_GteSaveTop = top + 0x20;
}

/* Repone la última que se guardó. */
static __inline__ void inl_PopMatrix(void) {
    u8 *m = g_GteSaveStack;
    s32 top = g_GteSaveTop;
    s32 a;
    s32 b;

    top -= 0x20;
    g_GteSaveTop = top;
    m += top;
    a = MTX_W(m, 0);
    b = MTX_W(m, 1);
    gte_ctc2(a, 0);
    gte_ctc2(b, 1);
    a = MTX_W(m, 2);
    b = MTX_W(m, 3);
    gte_ctc2(a, 2);
    gte_ctc2(b, 3);
    a = MTX_W(m, 4);
    b = MTX_W(m, 5);
    gte_ctc2(a, 4);
    gte_ctc2(b, 5);
    a = MTX_W(m, 6);
    b = MTX_W(m, 7);
    gte_ctc2(a, 6);
    gte_ctc2(b, 7);
}

static inline s32 inl_Abs(s32 x) {
    return x >= 0 ? x : -x;
}

static __inline__ s32 inl_Min(s32 a, s32 b) {
    return a < b ? a : b;
}

static __inline__ s32 inl_Max(s32 a, s32 b) {
    return a < b ? b : a;
}

static __inline__ s32 inl_Min3(s32 a, s32 b, s32 c) {
    return inl_Min(inl_Min(a, b), c);
}

static __inline__ s32 inl_Max3(s32 a, s32 b, s32 c) {
    return inl_Max(inl_Max(a, b), c);
}

/* Entero al azar en [0, n). */
static __inline__ s32 inl_Rand(s32 n) {
    return (rand() * n) >> 15;
}

/* Producto escalar de dos vectores (4096 = 1; fila 0 de la matriz del GTE). */
static inline s32 inl_DotSV(SVECTOR *a, SVECTOR *b) {
    s32 r;

    gte_ldsvrtrow0(a);
    gte_ldsv(b);
    gte_rtir_sf0();
    gte_mfc2_nop(r, 25);
    return r >> 12;
}

/* Producto escalar de dos vectores, sin dividir por 4096 (fila 0 de la matriz del GTE). */
static inline s32 inl_DotRow(SVECTOR *a, SVECTOR *b) {
    s32 r;

    gte_ldsvrtrow0(a);
    gte_ldsv(b);
    gte_rtir_sf0();
    gte_mfc2_nop(r, 25);
    return r;
}

/* Longitud aproximada de un vector (como inl_Dist). */
static inline s32 inl_Dist(SVECTOR *d) {
    s32 x;
    s32 y;
    s32 z;

    x = inl_Abs(d->vx);
    y = abs(d->vy);
    z = abs(d->vz);
    if (x < y) {
        s32 t = x;

        x = y;
        y = t;
    }
    if (x < z) {
        s32 t = x;

        x = z;
        z = t;
    }
    y += z;
    x += y >> 2;
    return x;
}

/* Objeto de un handle; NULL si es 0. */
static inline Obj *inl_ObjFromHandle(s32 id) {
    Obj *r;

    if (id == 0) {
        r = NULL;
    } else {
        r = g_ObjectTable[id & 0xFFFF];
    }
    return r;
}

/* Matriz de un cuaternión empaquetado (cuatro s16). */
static inline void inl_QuatToMatrix(Quat *q, MATRIX *m) {
    s32 w0 = ((s32 *) q)[0];
    s32 w1 = ((s32 *) q)[1];
    s32 qx;
    s32 qy;
    s32 qz;
    s32 qw;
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
    qx = (w0 << 16) >> 16;
    qw = w1 >> 16;
    qz = (w1 << 16) >> 16;
    gte_ctc2_n((qw << 16) | (qx & 0xFFFF), 0);
    gte_ctc2_2((qy << 16) | (qz & 0xFFFF), 1, 3);
    gte_ctc2_n((-qz & 0xFFFF) | (qw << 16), 2);
    gte_ctc2_n(-qx, 4);
    x2 = qx * 2;
    w2 = qw * 2;
    gte_ldv0_xy((qw << 17) | (x2 & 0xFFFF));
    y2 = qy * 2;
    gte_rtv0_n();
    ww = qw * qw;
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
    zz = qz * qz;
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

/* out = d * t (4.12). */
static __inline__ void inl_Scale(s32 t, SVECTOR *d, SVECTOR *out) {
    gte_lddp(t);
    gte_ldsv(d);
    gte_gpf12();
    gte_stsv(out);
}

#define WRAP_ANGLE(a)               \
    while ((a) < -0x8000000) {      \
        (a) += 0x10000000;          \
    }                               \
    while ((a) > 0x8000000) {       \
        (a) -= 0x10000000;          \
    }

/* Puntero que está a `off` bytes de `base` (los archivos guardan desplazamientos). */
#define OFF_PTR(base, off) ((void *) ((u8 *) (base) + (s32) (off)))

/* Reubica un puntero que en el archivo es un desplazamiento, o -1 si no hay. */
#define RELOC_OR_NULL(p, base) \
    if ((s32) (p) != -1) { \
        (p) = OFF_PTR(base, p); \
    } else { \
        (p) = NULL; \
    }

/* Lo mismo con la dirección de una sección de la escena. */
#define RELOC_SECTION(p, sect) \
    if ((s32) (p) == -1) { \
        (p) = NULL; \
    } else { \
        (p) = (void *) ((s32) (p) + (s32) (sect)); \
    }

/* Convierte un desplazamiento del archivo en puntero (0, ninguno). */
#define RELOC(p, base) \
    if ((p) != 0) { \
        (p) = OFF_PTR(base, p); \
    }

/* Código de recorte de un punto de la pantalla: 1 y 2, fuera por la izquierda o la derecha; 4 y 8, por arriba o abajo. */
#define OUT_CODE(code, x, y, w, h) \
    if ((x) < 0) { \
        code = 1; \
    } else { \
        code = ((x) >= (w)) << 1; \
    } \
    if ((y) < 0) { \
        code += 4; \
    } else if ((y) >= (h)) { \
        code += 8; \
    }

/* Si el triángulo proyectado no queda entero a un lado del área visible. */
static __inline__ s32 inl_TriOnScreen(Scratch374 *sc, s32 z) {
    s32 x0, y0, x1, y1, x2, y2;
    s32 w, h;
    s32 c0, c1, c2;

    x0 = sc->xy.h[0];
    y0 = sc->xy.h[1];
    x1 = sc->xy.h[2];
    y1 = sc->xy.h[3];
    x2 = sc->xy.h[4];
    y2 = sc->xy.h[5];
    w = sc->w;
    h = sc->h;
    sc->depth = z;
    OUT_CODE(c0, x0, y0, w, h)
    if (c0 == 0) {
        return 1;
    }
    OUT_CODE(c1, x1, y1, w, h)
    if (c1 == 0) {
        return 1;
    }
    OUT_CODE(c2, x2, y2, w, h)
    if (c2 == 0) {
        return 1;
    }
    return (c0 & c1 & c2) == 0;
}

static __inline__ s32 inl_TriNear(void) {
    s32 a, b, c;

    gte_getsz3(a, b, c);
    return inl_Max3(a, b, c) >= 10;
}
