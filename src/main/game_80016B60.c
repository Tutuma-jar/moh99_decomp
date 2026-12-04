#include "slus.h"

/* DRAWENV / DR_ENV de libgpu. */
typedef struct {
    s16 x, y, w, h;
} GRect;
typedef struct {
    u32 tag;
    u32 code[15];
} GDrEnv;
typedef struct {
    GRect clip;
    s16 ofs[2];
    GRect tw;
    u16 tpage;
    u8 dtd;
    u8 dfe;
    u8 isbg;
    u8 r0, g0, b0;
    GDrEnv drEnv; /* 0x1C */
} GDrawEnv;
/* DISPENV de libgpu. */
typedef struct {
    GRect disp;
    GRect screen;
    u8 isinter;
    u8 isrgb24;
    u8 pad0; /* 8: modo de vídeo cambiado */
    u8 pad1;
} GDispEnv;
/* Etiqueta de primitiva (P_TAG). */
typedef struct {
    u32 addr : 24;
    u32 len : 8;
} GTag;
typedef struct {
    u16 start;
    u16 end;
} HRange;
/* Estado de la GPU (sys.c). */
typedef struct {
    volatile u8 version; /* 0x0: lo que devuelve _reset */
    u8 inited;
    u8 level; /* 0x2: nivel de depuración */
    u8 reverse; /* 0x3: imagen girada (modo 0x80) */
    s16 w, h; /* 0x4: tamaño de la VRAM */
    volatile s32 pending; /* 0x8: queda trabajo sin dar por terminado */
    void (*drawSyncCb)(void); /* 0xC: DrawSyncCallback */
    u8 draw[0x5C]; /* 0x10: último DRAWENV */
    GDispEnv disp; /* 0x6C: último DISPENV */
} GpuEnv;
/* Orden de la cola. */
typedef struct {
    s32 (*func)(u32 *, s32);
    u32 *arg;
    s32 mode;
    u32 data[21]; /* copia de los argumentos */
} volatile GpuQueEnt;

#define CLAMP(v, low, high) ((v) < (low) ? (low) : (v) > (high) ? (high) : (v))
/* El mismo recorte con las pruebas al revés: el de get_cs, SetDrawEnv y SetDrawEnv2. */
#define CLAMP_GE(v, low, high) ((v) >= (low) ? ((v) > (high) ? (high) : (v)) : (low))
#define RECT_EQ(a, b) (((volatile GRect *) &a)->x == b.x && ((volatile GRect *) &a)->y == b.y && \
                       ((volatile GRect *) &a)->w == b.w && ((volatile GRect *) &a)->h == b.h)

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
void *memcpy(void *, void *, s32);
s32 printf();
s32 VSync(s32);
void checkRECT(char *name, GRect *r);
void SetDrawEnv2(GDrEnv *dr, GDrawEnv *env);
s32 get_mode(s32 dfe, s32 dtd, s32 tp);
u32 get_cs(s32 x, s32 y);
u32 get_ce(s32 x, s32 y);
s32 get_ofs(s32 x, s32 y);
u32 get_tw(GRect *r);
void _cwc(u32 *p);
s32 _param(s32 cmd);
s32 _addque2(s32 (*func)(u32 *, s32), u32 *arg, s32 size, s32 mode);
s32 _exeque(void);
s32 _reset(s32 mode);
void set_alarm(void);
s32 get_alarm(void);
s32 _version(s32 mode);
void GPU_memset(char *p, int c, int n);
s32 ResetCallback();
s32 DMACallback(s32, s32 *);
s32 SetIntrMask(s32);
s32 GPU_cw(s32);
u8 GetVideoMode();

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern char s_ResetGraphEnv[], s_ResetGraph[], s_SetGraphDebug[], s_DrawSyncCallback[], s_SetDispMask[], s_DrawSync[];
extern char s_BadRect[], s_RectCoords[], s_RectName[], s_ClearImage[], s_LoadImage[], s_MoveImage[];
extern char s_ClearOTag[], s_ClearOTagR[], s_DrawOTag[], s_PutDrawEnv[], s_PutDispEnv[], s_GpuTimeout[];
extern u8 gpu_driver[];
extern GpuTable *gpu_ftbl;
extern s32 (*GPU_printf)();
extern GpuEnv gpu_env;
extern u16 gpu_vram_w[];
extern u16 gpu_vram_h[];
extern u32 moveimage_packet[];
extern u32 ot_term_src[];
extern u32 ot_term[];
extern HRange disp_hrange[];
extern u16 disp_hrange_end[];
extern u8 disp_hstep[];
extern volatile u32 *GPU_DATA;
extern volatile u32 *GPU_STATUS;
extern volatile u32 *DMA2_MADR;
extern volatile u32 *DMA2_BCR;
extern volatile u32 *DMA2_CHCR;
extern volatile u32 *DMA6_MADR;
extern volatile u32 *DMA6_BCR;
extern volatile u32 *DMA6_CHCR;
extern volatile u32 *DMA_DPCR;
extern volatile s32 gpu_qin;
extern volatile s32 gpu_qout;
extern s32 addque_imask;
extern s32 exeque_imask;
extern s32 reset_imask;
extern s32 gpu_alarm_time;
extern s32 gpu_alarm_count;
extern u32 clr_packet[];
extern u32 clr_packet2[];
extern GpuQueEnt gpu_que[];

/* Base de KSEG0 que usa el asm escrito a mano de game_80010000 (`%hi/%lo(D_80000000)`). En
 * config/symbols.txt va con `ignore:True` para que splat no la tome por un dato en los overlays
 * (research S29); se define aquí, en otro objeto, para que gas conserve la reubicación allí. */
__asm__(".globl D_80000000\n\t.set D_80000000, 0x80000000");

/* libgpu. Reinicia la GPU. Con 0, 3 y 5 rehace además el estado de la biblioteca: 0 y 5 reinician la GPU entera y 3
 * solo cancela la orden en curso y vacía la cola (0 y 3 lo anuncian por consola); solo con 0 averigua y devuelve el
 * tipo de GPU (con 3 y 5, 0). Con otro modo, como el 1, solo cancela el dibujo y vacía la cola. */
s32 ResetGraph(s32 mode) {
    switch (mode & 7) {
    case 0:
    case 3:
        printf(s_ResetGraphEnv, gpu_driver, &gpu_env);
    case 5:
        GPU_memset(&gpu_env, 0, sizeof(gpu_env));
        ResetCallback();
        GPU_cw((u32) gpu_ftbl & 0xFFFFFF);
        gpu_env.version = _reset(mode);
        gpu_env.inited = 1;
        gpu_env.w = gpu_vram_w[gpu_env.version * 2];
        gpu_env.h = gpu_vram_h[gpu_env.version * 2];
        GPU_memset(gpu_env.draw, -1, sizeof(gpu_env.draw));
        GPU_memset(&gpu_env.disp, -1, sizeof(gpu_env.disp));
        return gpu_env.version;
    default:
        if (gpu_env.level >= 2) {
            GPU_printf(s_ResetGraph, mode);
        }
        return gpu_ftbl->reset(1);
    }
}

/* libgpu. Fija el nivel de depuración y devuelve el anterior. */
u8 SetGraphDebug(s32 level) {
    u8 m;
    u8 *s;
    u8 old;

    s = &gpu_env.level;
    old = s[0];
    s[0] = m = level;
    if (m != 0) {
        s32 (*f)() = GPU_printf; u8 a = *(volatile u8 *)s;
        char *m1; u8 b = s[-2]; u8 c = s[1];
        MATCH_LA_V(m1, s_SetGraphDebug); /* con `s_SetGraphDebug` en la llamada, cambia el orden (CD1) */
        f(m1, a, b, c);
    }
    return old;
}

/* libgpu. Devuelve el nivel de depuración. */
u8 GetGraphDebug(void) {
    return gpu_env.level;
}

/* libgpu. Cambia el callback de fin de dibujo y devuelve el anterior. */
void *DrawSyncCallback(void (*cb)(void)) {
    void *old;

    if (gpu_env.level >= 2) {
        GPU_printf(s_DrawSyncCallback, cb);
    }
    old = gpu_env.drawSyncCb;
    gpu_env.drawSyncCb = cb;
    return old;
}

/* libgpu. Enciende o apaga la salida de vídeo. */
void SetDispMask(s32 on) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_SetDispMask, on);
    }
    if (on == 0) {
        GPU_memset(&gpu_env.disp, -1, sizeof(gpu_env.disp));
    }
    gpu_ftbl->ctl(on ? 0x03000000 : 0x03000001);
}

/* libgpu. Espera a que la cola de la GPU se vacíe o, con modo distinto de 0, devuelve lo que queda. */
s32 DrawSync(s32 mode) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_DrawSync, mode);
    }
    return gpu_ftbl->sync(mode);
}

/* libgpu. Con depuración 1, avisa de un rectángulo vacío o que se sale de la VRAM; con 2, imprime todos. */
void checkRECT(char *name, GRect *r) {
    switch (gpu_env.level) {
    case 1:
        if (r->w > gpu_env.w || r->w + r->x > gpu_env.w || r->y > gpu_env.h || r->y + r->h > gpu_env.h || r->w <= 0 || r->x < 0 || r->y < 0 || r->h <= 0) {
            GPU_printf(s_BadRect, name);
            GPU_printf(s_RectCoords, r->x, r->y, r->w, r->h);
        }
        break;
    case 2:
        GPU_printf(s_RectName, name);
        GPU_printf(s_RectCoords, r->x, r->y, r->w, r->h);
        break;
    }
}

/* libgpu. Rellena un rectángulo de la VRAM con un color. */
s32 ClearImage(rect, r, g, b)
GRect *rect;
u8 r, g, b;
{
    checkRECT(s_ClearImage, rect);
    return gpu_ftbl->addque2(gpu_ftbl->clr, rect, sizeof(*rect), (b << 16) | (g << 8) | r);
}

/* libgpu. Copia un rectángulo de memoria a la VRAM. */
void LoadImage(GRect *rect, u32 *p) {
    checkRECT(s_LoadImage, rect);
    gpu_ftbl->addque2(gpu_ftbl->dws, rect, sizeof(*rect), p);
}

/* libgpu. Copia un rectángulo dentro de la VRAM. */
s32 MoveImage(GRect *rect, s32 x, s32 y) {
    checkRECT(s_MoveImage, rect);
    if (rect->w == 0 || rect->h == 0) {
        return -1;
    }
    moveimage_packet[2] = *(u32 *) &rect->x;
    moveimage_packet[3] = (y << 16) | (x & 0xFFFF);
    moveimage_packet[4] = *(u32 *) &rect->w;
    return gpu_ftbl->addque2(gpu_ftbl->cwc, moveimage_packet, sizeof(u32[5]), 0);
}

/* libgpu. Inicia una tabla de ordenación enlazada hacia delante. */
u32 *ClearOTag(u32 *ot, s32 n) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_ClearOTag, ot, n);
    }
    while (--n) {
        ((GTag *) ot)->len = 0;
        ((GTag *) ot)->addr = (u32) &ot[1];
        ot++;
    }
    ot_term[0] = ((u32) ot_term_src & 0xFFFFFF) | 0x04000000;
    *ot = (u32) ot_term & 0xFFFFFF;
    return ot;
}

/* libgpu. Inicia una tabla de ordenación enlazada hacia atrás. */
u32 *ClearOTagR(u32 *ot, s32 n) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_ClearOTagR, ot, n);
    }
    gpu_ftbl->otc(ot, n);
    ot_term[0] = ((u32) ot_term_src & 0xFFFFFF) | 0x04000000;
    *ot = (u32) ot_term & 0xFFFFFF;
    return ot;
}

/* libgpu. Manda a dibujar una tabla de ordenación. */
void DrawOTag(u32 *ot) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_DrawOTag, ot);
    }
    gpu_ftbl->addque2(gpu_ftbl->cwc, ot, 0, 0);
}

/* libgpu. Fija el entorno de dibujo. */
GDrawEnv *PutDrawEnv(GDrawEnv *env) {
    if (gpu_env.level >= 2) {
        GPU_printf(s_PutDrawEnv, env);
    }
    SetDrawEnv2(&env->drEnv, env);
    env->drEnv.tag |= 0xFFFFFF;
    gpu_ftbl->addque2(gpu_ftbl->cwc, &env->drEnv, sizeof(env->drEnv), 0);
    memcpy(gpu_env.draw, env, sizeof(gpu_env.draw));
    return env;
}


/* libgpu. Fija el entorno de pantalla. */
GDispEnv *PutDispEnv(GDispEnv *env) {
    int mode = 0x08000000;

    if (gpu_env.level >= 2) {
        GPU_printf(s_PutDispEnv, env);
    }
    gpu_ftbl->ctl(0x05000000 | ((env->disp.y & 0x3FF) << 10) | (env->disp.x & 0x3FF));
    if (*(int *) &gpu_env.disp.isinter != *(int *) &env->isinter || !RECT_EQ(gpu_env.disp.disp, env->disp)) {
        int h;

        env->pad0 = GetVideoMode();
        if (env->pad0 == 1) {
            mode |= 8;
        }
        if (env->isrgb24) {
            mode |= 0x10;
        }
        if (env->isinter) {
            mode |= 0x20;
        }
        if (gpu_env.reverse) {
            mode |= 0x80;
        }
        if (env->disp.w > 280) {
            if (env->disp.w <= 352) {
                mode |= 1;
            } else if (env->disp.w <= 400) {
                mode |= 0x40;
            } else if (env->disp.w <= 560) {
                mode |= 2;
            } else {
                mode |= 3;
            }
        }
        h = env->disp.h;
        if (env->pad0 == 0) {
            if (h > 256) {
                mode |= 0x24;
            }
        } else {
            if (h > 288) {
                mode |= 0x24;
            }
        }
        gpu_ftbl->ctl(mode);
        env->pad0 = 8;
    }
    if (!RECT_EQ(gpu_env.disp.screen, env->screen) || env->pad0 == 8) {
        int hs;
        int he;
        int vs;
        int ve;
        int i;
        int range;

        env->pad0 = GetVideoMode();
        vs = env->screen.y + (env->pad0 ? 19 : 16);
        ve = vs + (env->screen.h ? env->screen.h : 240);
        i = env->disp.w <= 280 ? 0 : env->disp.w <= 352 ? 1 : env->disp.w <= 400 ? 2 : env->disp.w <= 560 ? 3 : 4;
        hs = disp_hrange[env->pad0 * 5 + i].start + env->screen.x * disp_hstep[i];
        range = disp_hrange_end[(env->pad0 * 5 + i) * 2] - disp_hrange[env->pad0 * 5 + i].start;
        he = hs + (env->screen.w ? (range * env->screen.w) >> 8 : range);
        if (env->pad0) {
            hs = CLAMP(hs, 540, 3220);
            he = CLAMP(he, hs + disp_hstep[i] * 4, 3260);
            vs = CLAMP(vs, 19, 303);
            ve = CLAMP(ve, vs + 2, 305);
        } else {
            hs = CLAMP(hs, 500, 3250);
            he = CLAMP(he, hs + disp_hstep[i] * 4, 3290);
            vs = CLAMP(vs, 16, 257);
            ve = CLAMP(ve, vs + 2, 258);
        }
        gpu_ftbl->ctl(0x06000000 | ((he & 0xFFF) << 12) | (hs & 0xFFF));
        gpu_ftbl->ctl(0x07000000 | ((ve & 0x3FF) << 10) | (vs & 0x3FF));
    }
    memcpy(&gpu_env.disp, env, 0x14);
    return env;
}

/* libgpu. Construye la primitiva DR_ENV de un entorno de dibujo. */
void SetDrawEnv(GDrEnv *dr, GDrawEnv *env) {
    u32 *pk = (u32 *) dr;
    s32 len;

    pk[1] = get_cs(env->clip.x, env->clip.y);
    pk[2] = ((u32 (*)(s16, s16)) get_ce)(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    pk[3] = get_ofs(env->ofs[0], env->ofs[1]);
    pk[4] = get_mode(env->dfe, env->dtd, env->tpage);
    pk[5] = get_tw(&env->tw);
    pk[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        GRect r;

        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = CLAMP_GE(r.w, 0, gpu_env.w - 1);
        r.h = CLAMP_GE(r.h, 0, gpu_env.h - 1);
        r.x -= env->ofs[0];
        r.y -= env->ofs[1];
        pk[len++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
        pk[len++] = *(u32 *)&r.x;
        pk[len++] = *(u32 *)&r.w;
    }
    ((u8 *)pk)[3] = len - 1;
}

/* libgpu. Versión estática de SetDrawEnv, la que usa PutDrawEnv: con x y w del fondo múltiplos de 64 lo borra con la
 * orden de relleno 0x02 en vez del rectángulo 0x60. */
void SetDrawEnv2(GDrEnv *dr, GDrawEnv *env) {
    u32 *pk = (u32 *) dr;
    s32 len;

    pk[1] = get_cs(env->clip.x, env->clip.y);
    pk[2] = ((u32 (*)(s16, s16)) get_ce)(env->clip.w + env->clip.x - 1, env->clip.y + env->clip.h - 1);
    pk[3] = get_ofs(env->ofs[0], env->ofs[1]);
    pk[4] = get_mode(env->dfe, env->dtd, env->tpage);
    pk[5] = get_tw(&env->tw);
    pk[6] = 0xE6000000;
    len = 7;
    if (env->isbg) {
        GRect r;

        r.x = env->clip.x;
        r.y = env->clip.y;
        r.w = env->clip.w;
        r.h = env->clip.h;
        r.w = CLAMP_GE(r.w, 0, gpu_env.w - 1);
        r.h = CLAMP_GE(r.h, 0, gpu_env.h - 1);
        if ((r.x & 0x3F) || (r.w & 0x3F)) {
            r.x -= env->ofs[0];
            r.y -= env->ofs[1];
            pk[len++] = 0x60000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            pk[len++] = *(u32 *)&r.x;
            pk[len++] = *(u32 *)&r.w;
        } else {
            pk[len++] = 0x02000000 | (env->b0 << 16) | (env->g0 << 8) | env->r0;
            pk[len++] = *(u32 *)&r.x;
            pk[len++] = *(u32 *)&r.w;
        }
    }
    ((u8 *)pk)[3] = len - 1;
}

/* libgpu. Palabra de la orden de modo de dibujo (0xE1). */
s32 get_mode(s32 dfe, s32 dtd, s32 tp) {
    return (dtd ? 0xE1000200 : 0xE1000000) | (dfe ? 0x400 : 0) | (tp & 0x9FF);
}

/* El ancho se lee con `lh` para comparar y con `lhu` (alias `u16`) para el valor. */
/* libgpu. Palabra de la orden de esquina superior izquierda del área de dibujo (0xE3). */
u32 get_cs(s32 x, s32 y) {
    s32 c;
    s32 t = (x << 16) >> 16;

    { MATCH_REG(s32, cx, "$2"); cx = (t < 0) ? 0 : (c = gpu_env.w - 1 < t, t = (*(u16 *) &gpu_env.w), c) ? t - 1 : x; x = cx; }
    t = (y << 16) >> 16;
    y = (t < 0) ? 0 : (c = gpu_env.h - 1 < t, t = (*(u16 *) &gpu_env.h), c) ? t - 1 : y;
    return 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

/* libgpu. Palabra de la orden de esquina inferior derecha del área de dibujo (0xE4). */
u32 get_ce(s32 x, s32 y) {
    s32 c;
    s32 t = (x << 16) >> 16;

    { MATCH_REG(s32, cx, "$2"); cx = (t < 0) ? 0 : (c = gpu_env.w - 1 < t, t = (*(u16 *) &gpu_env.w), c) ? t - 1 : x; x = cx; }
    t = (y << 16) >> 16;
    y = (t < 0) ? 0 : (c = gpu_env.h - 1 < t, t = (*(u16 *) &gpu_env.h), c) ? t - 1 : y;
    return 0xE4000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
}

/* libgpu. Palabra de la orden de desplazamiento de dibujo (0xE5). */
s32 get_ofs(s32 x, s32 y) {
    return 0xE5000000 | ((y & 0x7FF) << 11) | (x & 0x7FF);
}

/* libgpu. Palabra de la orden de ventana de textura (0xE2). */
u32 get_tw(GRect *r) {
    s32 v[4];

    if (r) {
        v[0] = (r->x & 0xFF) >> 3;
        v[2] = (-r->w & 0xFF) >> 3;
        v[1] = (r->y & 0xFF) >> 3;
        v[3] = (-r->h & 0xFF) >> 3;
        return 0xE2000000 | (v[1] << 15) | (v[0] << 10) | (v[3] << 5) | v[2];
    }
    return 0;
}

/* libgpu. Lee el registro de estado de la GPU. */
s32 _status(void) {
    return *GPU_STATUS;
}

/* libgpu. Limpia una tabla de ordenación por DMA. */
s32 _otc(u32 *ot, s32 n) {
    *DMA_DPCR |= 0x08000000;
    *DMA6_CHCR = 0;
    *DMA6_MADR = (u32) &ot[n - 1];
    *DMA6_BCR = n;
    *DMA6_CHCR = 0x11000002;
    set_alarm();
    while (*DMA6_CHCR & 0x01000000) {
        if (get_alarm()) {
            return -1;
        }
    }
    return n;
}

/* libgpu. Rellena un rectángulo: lo que hay detrás de ClearImage. */
s32 _clr(GRect *r, u32 color) {
    r->w = CLAMP(r->w, 0, gpu_env.w - 1);
    r->h = CLAMP(r->h, 0, gpu_env.h - 1);
    if ((r->x & 0x3F) || (r->w & 0x3F)) {
        clr_packet[0] = ((u32) clr_packet2 & 0xFFFFFF) | 0x08000000;
        clr_packet[1] = 0xE3000000;
        clr_packet[2] = 0xE4FFFFFF;
        clr_packet[3] = 0xE5000000;
        clr_packet[4] = 0xE6000000;
        clr_packet[5] = 0xE1000000 | (*GPU_STATUS & 0x7FF) | ((color >> 31) << 10);
        clr_packet[6] = (color & 0xFFFFFF) | 0x60000000;
        clr_packet[7] = *(u32 *) &r->x;
        clr_packet[8] = *(u32 *) &r->w;
        clr_packet2[0] = 0x03FFFFFF;
        clr_packet2[1] = _param(3) | 0xE3000000;
        clr_packet2[2] = _param(4) | 0xE4000000;
        clr_packet2[3] = _param(5) | 0xE5000000;
    } else {
        clr_packet[0] = 0x05FFFFFF;
        clr_packet[1] = 0xE6000000;
        clr_packet[2] = 0xE1000000 | (*GPU_STATUS & 0x7FF) | ((color >> 31) << 10);
        clr_packet[3] = (color & 0xFFFFFF) | 0x02000000;
        clr_packet[4] = *(u32 *) &r->x;
        clr_packet[5] = *(u32 *) &r->w;
    }
    _cwc(clr_packet);
    return 0;
}

/* libgpu. Escribe un rectángulo en la VRAM: lo que hay detrás de LoadImage. */
s32 _dws(GRect *r, u32 *p) {
    s32 size;
    int n;
    s32 blocks;
    s32 store = 0;

    set_alarm();
    r->w = CLAMP(r->w, 0, gpu_env.w);
    r->h = CLAMP(r->h, 0, gpu_env.h);
    size = (r->w * r->h + 1) / 2;
    if (size <= 0) {
        return -1;
    }
    n = size % 16;
    blocks = size / 16;
    while (!(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    *GPU_STATUS = 0x04000000;
    *GPU_DATA = 0x01000000;
    *GPU_DATA = store ? 0xB0000000 : 0xA0000000;
    *GPU_DATA = *(s32 *) &r->x;
    *GPU_DATA = *(s32 *) &r->w;
    while (n--) {
        *GPU_DATA = *p++;
    }
    if (blocks) {
        *GPU_STATUS = 0x04000002;
        *DMA2_MADR = (u32) p;
        *DMA2_BCR = (blocks << 16) | 0x10;
        *DMA2_CHCR = 0x01000201;
    }
    return 0;
}

/* libgpu. Lee un rectángulo de la VRAM: lo que hay detrás de StoreImage. */
s32 _drs(GRect *r, u32 *p) {
    s32 size;
    int n;
    s32 blocks;

    set_alarm();
    r->w = CLAMP(r->w, 0, gpu_env.w);
    r->h = CLAMP(r->h, 0, gpu_env.h);
    size = (r->w * r->h + 1) / 2;
    if (size <= 0) {
        return -1;
    }
    n = size % 16;
    blocks = size / 16;
    while (!(*GPU_STATUS & 0x04000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    *GPU_STATUS = 0x04000000;
    *GPU_DATA = 0x01000000;
    *GPU_DATA = 0xC0000000;
    *GPU_DATA = *(s32 *) &r->x;
    *GPU_DATA = *(s32 *) &r->w;
    while (!(*GPU_STATUS & 0x08000000)) {
        if (get_alarm()) {
            return -1;
        }
    }
    while (n--) {
        *p++ = *GPU_DATA;
    }
    if (blocks) {
        *GPU_STATUS = 0x04000003;
        *DMA2_MADR = (u32) p;
        *DMA2_BCR = (blocks << 16) | 0x10;
        *DMA2_CHCR = 0x01000200;
    }
    return 0;
}

/* libgpu. Escribe una orden en el registro de control (no la guarda: _getctl está vacía en esta versión). */
void _ctl(u32 cmd) {
    *GPU_STATUS = cmd;
}

/* libgpu. Vacía en esta versión. */
void _getctl(void) {
}

/* libgpu. Manda un bloque de palabras por el puerto de datos. */
s32 _cwb(u32 *p, int n) {
    *GPU_STATUS = 0x04000000;
    while (n--) {
        *GPU_DATA = *p++;
    }
    return 0;
}

/* libgpu. Manda una cadena de primitivas por DMA. */
void _cwc(u32 *p) {
    *GPU_STATUS = 0x04000002;
    *DMA2_MADR = (u32) p;
    *DMA2_BCR = 0;
    *DMA2_CHCR = 0x01000401;
}

/* libgpu. Pide un dato a la GPU (orden 0x10) y lo devuelve. */
s32 _param(s32 cmd) {
    *GPU_STATUS = cmd | 0x10000000;
    return *GPU_DATA & 0xFFFFFF;
}

/* libgpu. Encola una orden sin copiar sus argumentos. */
s32 _addque(s32 (*func)(u32 *, s32), u32 *arg, s32 mode) {
    return _addque2(func, arg, 0, mode);
}

/* libgpu. Ejecuta una orden o, si la GPU está ocupada, la mete en la cola. */
s32 _addque2(s32 (*func)(u32 *, s32), u32 *arg, s32 size, s32 mode) {
    set_alarm();
    while (((gpu_qin + 1) & 0x3F) == gpu_qout) {
        if (get_alarm()) {
            return -1;
        }
        _exeque();
    }
    addque_imask = SetIntrMask(0);
    gpu_env.pending = 1;
    if (!gpu_env.inited || (gpu_qin == gpu_qout && !(*DMA2_CHCR & 0x01000000) && gpu_env.drawSyncCb == NULL)) {
        while (!(*GPU_STATUS & 0x04000000)) {
        }
        func(arg, mode);
        SetIntrMask(addque_imask);
        return 0;
    }
    DMACallback(2, _exeque);
    if (size) {
        s32 i;

        for (i = 0; i < size / 4; i++) {
            gpu_que[gpu_qin].data[i] = arg[i];
        }
        gpu_que[gpu_qin].arg = gpu_que[gpu_qin].data;
    } else {
        gpu_que[gpu_qin].arg = arg;
    }
    gpu_que[gpu_qin].mode = mode;
    gpu_que[gpu_qin].func = func;
    gpu_qin = (gpu_qin + 1) & 0x3F;
    SetIntrMask(addque_imask);
    _exeque();
    return (gpu_qin - gpu_qout) & 0x3F;
}

/* libgpu. Ejecuta lo que haya en la cola. */
s32 _exeque(void) {
    if (*DMA2_CHCR & 0x01000000) {
        return 1;
    }
    exeque_imask = SetIntrMask(0);
    while (gpu_qin != gpu_qout && !(*DMA2_CHCR & 0x01000000)) {
        if (((gpu_qout + 1) & 0x3F) == gpu_qin && gpu_env.drawSyncCb == 0) {
            DMACallback(2, 0);
        }
        while (!(*GPU_STATUS & 0x04000000)) {
        }
        gpu_que[gpu_qout].func(gpu_que[gpu_qout].arg, gpu_que[gpu_qout].mode);
        gpu_qout = (gpu_qout + 1) & 0x3F;
    }
    SetIntrMask(exeque_imask);
    if (gpu_qin == gpu_qout && !(*DMA2_CHCR & 0x01000000) && gpu_env.pending && gpu_env.drawSyncCb) {
        gpu_env.pending = 0;
        gpu_env.drawSyncCb();
    }
    return (gpu_qin - gpu_qout) & 0x3F;
}

/* libgpu. Reinicia la GPU y la cola y devuelve el tipo de GPU. */
s32 _reset(s32 mode) {
    reset_imask = SetIntrMask(0);
    gpu_qin = gpu_qout = 0;
    switch (mode & 7) {
    case 0:
    case 5:
        *DMA2_CHCR = 0x401;
        *DMA_DPCR |= 0x800;
        *GPU_STATUS = 0;
        GPU_memset(gpu_que, 0, 0x1800);
        break;
    case 1:
    case 3:
        *DMA2_CHCR = 0x401;
        *DMA_DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        break;
    }
    SetIntrMask(reset_imask);
    if (mode & 7) {
        return 0;
    }
    return _version(mode);
}

/* libgpu. Espera a que la cola se vacíe o devuelve su longitud. */
s32 _sync(s32 mode) {
    s32 n;

    if (mode == 0) {
        set_alarm();
        while (gpu_qin != gpu_qout) {
            _exeque();
            if (get_alarm()) {
                return -1;
            }
        }
        while ((*DMA2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
            if (get_alarm()) {
                return -1;
            }
        }
        return 0;
    }
    n = (gpu_qin - gpu_qout) & 0x3F;
    if (n != 0) {
        _exeque();
    }
    if ((*DMA2_CHCR & 0x01000000) || !(*GPU_STATUS & 0x04000000)) {
        return n ? n : 1;
    }
    return n;
}

/* libgpu. Arma el plazo de espera. */
void set_alarm(void) {
    gpu_alarm_time = VSync(-1) + 0xF0;
    gpu_alarm_count = 0;
}

/* libgpu. Comprueba el plazo y, si venció, avisa y reinicia la GPU. */
s32 get_alarm(void) {
    if (gpu_alarm_time < VSync(-1) || gpu_alarm_count++ > 0xF0000) {
        *GPU_STATUS;
        printf(s_GpuTimeout, (gpu_qin - gpu_qout) & 0x3F, *GPU_STATUS, *DMA2_CHCR, *DMA2_MADR);
        reset_imask = SetIntrMask(0);
        gpu_qin = gpu_qout = 0;
        *DMA2_CHCR = 0x401;
        *DMA_DPCR |= 0x800;
        *GPU_STATUS = 0x02000000;
        *GPU_STATUS = 0x01000000;
        SetIntrMask(reset_imask);
        return -1;
    }
    return 0;
}

/* libgpu. Averigua el tipo de GPU. */
s32 _version(s32 mode) {
    *GPU_STATUS = 0x10000007;
    if ((*GPU_DATA & 0xFFFFFF) != 2) {
        *GPU_DATA = (*GPU_STATUS & 0x3FFF) | 0xE1001000;
        *GPU_DATA;
        return 0;
    }
    if (!(mode & 8)) {
        return 1;
    }
    *GPU_STATUS = 0x09000001;
    return 2;
}

/* libgpu. Reinstala el callback de DMA de la cola. */
void _GPU_ResetCallback(void) {
    DMACallback(2, _exeque);
}

/* libgpu. El memset propio de sys.c. */
void GPU_memset(char *p, int c, int n) {
    while (n--) {
        *p++ = c;
    }
}

ASM_PAD(1);
