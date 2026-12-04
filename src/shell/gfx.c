/* Modo de vídeo. */
#include "game.h"

s32 InitGeom();
s32 ResetGraph(s32);
s32 SetDefDrawEnv();
s32 SetDispMask(s32);
s32 SetGeomScreen();
s32 SetGraphDebug(s32);

/* Reinicia la GPU, pone a cero el estado gráfico (g_Gfx) y reserva las tablas de ordenación de los dos búferes. */
s32 Gfx_Init(s32 uploadMax, u8 full) {
    ResetGraph(3);
    SetGraphDebug(0);
    memset(&g_Gfx, 0, sizeof(g_Gfx));
    /* Una tabla de ordenación por búfer (0x600 entradas) y, con `full`, otra de fondo; la cola de cargas a VRAM, si
       se pide. */
    if ((g_Gfx.buf[0].ot = malloc(0x1800)) == 0) {
        return -5;
    }
    if ((g_Gfx.buf[1].ot = malloc(0x1800)) == 0) {
        return -5;
    }
    if (full) {
        if ((g_Gfx.buf[0].otBack = malloc(0x1800)) == 0) {
            return -5;
        }
        if ((g_Gfx.buf[1].otBack = malloc(0x1800)) == 0) {
            return -5;
        }
    }
    if (uploadMax > 0) {
        void *mem;
        void *uploads;

        mem = malloc(uploadMax * sizeof(GfxUpload));
        uploads = mem;
        if (mem == NULL) {
            return -4;
        }
        g_Gfx.uploads = uploads;
        g_Gfx.uploadMax = uploadMax;
        g_Gfx.uploadCount = 0;
        g_Gfx.uploadOn = 1;
    }
    SetDispMask(1);
    return 0;
}

/* Fija resolución, entornos de dibujo y de pantalla de los dos búferes, color de fondo y proyección. */
s32 Gfx_SetMode(s32 mode, u8 bg, u8 r, u8 gr, u8 b) {
    s32 y2;
    s32 w = 0x200;
    s32 h = 0xF0;
    s32 x = 0;
    s32 y = x;

    if ((u32) mode >= 4) {
        return -2;
    }
    /* Los dos bucles de una vuelta (`MATCH_BLOCK_BEGIN`/`END`; seguramente macros o funciones en línea del original)
       fijan el orden de gcc: sin ellos la función cambia. */
    MATCH_BLOCK_BEGIN
        s32 d;

        /* Los cuatro modos: 256 o 320 de ancho, o 512 con corrección de aspecto (5/8 a 240 líneas, 2/3 a 256). */
        if (mode == 0) {
            w = 0x100;
            x = 0;
        } else if (mode == 1) {
            w = 0x140;
            x = 0;
        } else if (mode == 2) {
            x = 0;
            g_Gfx.aspectOn = 1;
            g_Gfx.aspectNum = 5;
            g_Gfx.aspectDen = 8;
        } else if (mode == 3) {
            h = 0x100;
            x = 0;
            g_Gfx.aspectOn = 1;
            g_Gfx.aspectNum = 2;
            g_Gfx.aspectDen = 3;
        }
        g_Gfx.mode = mode;
        /* Los dos búferes uno encima del otro en la VRAM (se dibuja en uno mientras se ve el otro) y los límites y
           el centro de pantalla. */
        SetDefDrawEnv(&g_Gfx.buf[0].draw, x, y, w, h);
        SetDefDrawEnv(&g_Gfx.buf[1].draw, x, (s16) (y2 = y + h), w, h);
        SetDefDispEnv(&g_Gfx.buf[0].disp, x, (s16) y2, w, h);
        SetDefDispEnv(&g_Gfx.buf[1].disp, x, y, w, h);
        MATCH_BLOCK_BEGIN
            s32 yEnd;
            s32 xEnd = x + w - 1;

            g_Gfx.xEnd = xEnd;
            yEnd = y2 - 1;
            g_Gfx.yEnd = yEnd;
            g_Gfx.width = w;
            g_Gfx.height = h;
            g_Gfx.x = x;
            g_Gfx.y = y;
            g_Gfx.centerX = (x + xEnd) >> 1;
            g_Gfx.centerY = (y + yEnd) >> 1;
        MATCH_BLOCK_END;
        /* Color de fondo para borrar al dibujar, o sin borrar. */
        if (bg != 0) {
            g_Gfx.buf[0].draw.isbg = 1;
            g_Gfx.buf[1].draw.isbg = 1;
            setRGB0(&g_Gfx.buf[1].draw, r, gr, b);
            setRGB0(&g_Gfx.buf[0].draw, r, gr, b);
        } else {
            g_Gfx.buf[0].draw.isbg = 0;
            g_Gfx.buf[1].draw.isbg = 0;
            g_Gfx.unusedF9 = 0xFF;
            g_Gfx.unusedFA = 0xFF;
            g_Gfx.unusedFB = 0xFF;
        }
        g_Gfx.bgOn = bg;
        g_Gfx.cur = &g_Gfx.buf[0];
        g_Gfx.bufIdx = 1;
        /* Distancia de proyección: ancho · √3 / 2, unos 60° de campo; tabla de orden limpia. */
        d = (f32) w * 1.7320508f * 0.5f;
        g_Gfx.projDist = d;
        InitGeom();
        SetGeomOffset(w >> 1, h >> 1);
        SetGeomScreen(d);
        ClearOTagR(g_Gfx.buf[0].ot, 0x600);
        if (g_Gfx.buf[0].otBack != 0) {
            ClearOTagR(g_Gfx.buf[0].otBack, 0x600);
        }
    MATCH_BLOCK_END;
    return 0;
}

/* Con `clear` borra toda la VRAM (nadie lo pasa: Shell_Exit da 0); si no, DrawSync y VSync(2) y deja a la vista el
   búfer 1. Libera las dos tablas de ordenación, sus `otBack` y la lista de subidas, y pone g_Gfx a cero. */
void Gfx_Shutdown(s32 clear) {
    if (clear & 0xFF) {
        RECT r;

        setWH(&r, 0x400, 0x200);
        r.x = 0;
        r.y = 0;
        ClearImage(&r, 0, 0, 0);
    } else {
        DrawSync(0);
        VSync(2);
        PutDispEnv(&g_Gfx.buf[1].disp);
    }
    if (g_Gfx.uploads != 0) {
        Mem_Free(g_Gfx.uploads);
    }
    Mem_Free(g_Gfx.buf[1].otBack);
    Mem_Free(g_Gfx.buf[0].otBack);
    Mem_Free(g_Gfx.buf[1].ot);
    Mem_Free(g_Gfx.buf[0].ot);
    memset(&g_Gfx, 0, sizeof(g_Gfx));
}

ASM_PAD(1);
