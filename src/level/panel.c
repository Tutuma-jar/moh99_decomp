/* Paneles semitransparentes del menú de pausa. */
#include "game.h"

void Panel_SetPos(s32 id, s32 x, s32 y);
void Panel_SetSize(s32 id, s32 w, s32 h);
void Panel_SetColor(s32 id, s32 r, s32 g, s32 b);
extern Panel g_Panels[];

/* Crea un panel semitransparente con borde (menú de pausa): posición, tamaño, borde, color y máscara de vistas; devuelve su índice en g_Panels. */
s32 Panel_Create(s32 x, s32 y, s32 w, s32 h, s32 border, s32 r, s32 g, s32 b, s32 count, u8 abr, s32 viewMask) {
    s32 id;
    s32 i;
    s32 j;

    for (id = 0; g_Panels[id].used != 0; id++) {
    }
    g_Panels[id].count = count;
    g_Panels[id].border = border;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 2; j++) {
            setlen(&g_Panels[id].quad[i][j], 5);
            setcode(&g_Panels[id].quad[i][j], 0x2A);
        }
    }
    Panel_SetPos(id, x, y);
    Panel_SetSize(id, w, h);
    Panel_SetColor(id, r, g, b);
    g_Panels[id].abr = abr;
    g_Panels[id].viewMask = viewMask;
    g_Panels[id].used = 1;
    return id;
}

/* Dibuja los paneles activos que salen en la vista `view`. */
void Panel_DrawAll(DrawCtx *ctx, s32 view) {
    s32 buf = ctx->bufIdx;
    u32 end;
    s32 i;
    s32 k;
    DR_MODE *prim = Prim_Begin(buf, &end);

    end -= sizeof(DR_MODE);
    for (k = 0; k < 9; k++) {
        s32 bit;

        if (g_Panels[k].used != 0 && (bit = 1 << view, g_Panels[k].viewMask & bit)) {
            if (end < (u32) prim) {
                Prim_End((void *) end);
                break;
            }
            /* Los paneles con borde tienen cinco cuadros por elemento; detrás de cada panel, un DR_MODE con su modo
               de mezcla. */
            if (g_Panels[k].border != 0) {
                for (i = 0; i < g_Panels[k].count * 5; i++) {
                    addPrim(ctx->ot, &g_Panels[k].quad[i][buf]);
                }
            } else {
                for (i = 0; i < g_Panels[k].count; i++) {
                    addPrim(ctx->ot, &g_Panels[k].quad[i][buf]);
                }
            }
            SetDrawMode(prim, 1, 0, (u16) GetTPage(0, g_Panels[k].abr, 0, 0), 0);
            addPrim(ctx->ot, prim);
            prim++;
        }
    }
    Prim_End(prim);
}

/* Suelta el panel `id`. */
void Panel_Free(s32 id) {
    g_Panels[id].used = 0;
}

/* Coloca las primitivas del panel en (x, y). */
void Panel_SetPos(s32 id, s32 x, s32 y) {
    s32 i;
    s32 k;

    for (k = 0; k < 2; k++) {
        s32 dx = x - g_Panels[id].quad[0][k].x0;
        s32 dy = y - g_Panels[id].quad[0][k].y0;

        if (g_Panels[id].border != 0) {
            for (i = 0; i < g_Panels[id].count * 5; i++) {
                setXY4(&g_Panels[id].quad[i][k], g_Panels[id].quad[i][k].x0 + dx, g_Panels[id].quad[i][k].y0 + dy,
                       g_Panels[id].quad[i][k].x1 + dx, g_Panels[id].quad[i][k].y1 + dy,
                       g_Panels[id].quad[i][k].x2 + dx, g_Panels[id].quad[i][k].y2 + dy,
                       g_Panels[id].quad[i][k].x3 + dx, g_Panels[id].quad[i][k].y3 + dy);
            }
        } else {
            for (i = 0; i < g_Panels[id].count; i++) {
                setXY4(&g_Panels[id].quad[i][k], g_Panels[id].quad[i][k].x0 + dx, g_Panels[id].quad[i][k].y0 + dy,
                       g_Panels[id].quad[i][k].x1 + dx, g_Panels[id].quad[i][k].y1 + dy,
                       g_Panels[id].quad[i][k].x2 + dx, g_Panels[id].quad[i][k].y2 + dy,
                       g_Panels[id].quad[i][k].x3 + dx, g_Panels[id].quad[i][k].y3 + dy);
            }
        }
    }
}

/* Tamaño del panel y de las primitivas de su borde. */
void Panel_SetSize(s32 id, s32 w, s32 h) {
    s32 k;
    s32 j;
    s32 border = g_Panels[id].border;

    /* Con borde, cada capa del panel tiene cinco cuadros: el centro y cuatro trapecios de bisel (arriba, izquierda,
       derecha y abajo), el doble de anchos en X que en Y. */
    if (border != 0) {
        s32 x = g_Panels[id].quad[0][0].x0;
        s32 y = g_Panels[id].quad[0][0].y0;
        s32 xl = x - border * 2;
        s32 yt = y - border;
        s32 xr = x + w;
        s32 xrr = xr + border * 2;
        s32 yb = y + h;
        s32 ybb = yb + border;

        for (k = 0; k < 2; k++) {
            for (j = 0; j < g_Panels[id].count; j++) {
                setXY4(&g_Panels[id].quad[j][k], x, y, xr, y, x, yb, xr, yb);
            }
            for (; j < g_Panels[id].count * 2; j++) {
                setXY4(&g_Panels[id].quad[j][k], xl, yt, xrr, yt, x, y, xr, y);
            }
            for (; j < g_Panels[id].count * 3; j++) {
                setXY4(&g_Panels[id].quad[j][k], xl, yt, x, y, xl, ybb, x, yb);
            }
            for (; j < g_Panels[id].count * 4; j++) {
                setXY4(&g_Panels[id].quad[j][k], xr, y, xrr, yt, xr, yb, xrr, ybb);
            }
            for (; j < g_Panels[id].count * 5; j++) {
                setXY4(&g_Panels[id].quad[j][k], x, yb, xr, yb, xl, ybb, xrr, ybb);
            }
        }
    } else {
        for (k = 0; k < 2; k++) {
            for (j = 0; j < g_Panels[id].count; j++) {
                setXY4(&g_Panels[id].quad[j][k], g_Panels[id].quad[0][k].x0, g_Panels[id].quad[0][k].y0,
                       g_Panels[id].quad[0][k].x0 + w, g_Panels[id].quad[0][k].y0, g_Panels[id].quad[0][k].x0,
                       g_Panels[id].quad[0][k].y0 + h, g_Panels[id].quad[0][k].x0 + w, g_Panels[id].quad[0][k].y0 + h);
            }
        }
    }
}

/* Color del panel (y de sus primitivas en los dos búferes). */
void Panel_SetColor(s32 id, s32 r, s32 g, s32 b) {
    s32 j;
    s32 i;

    g_Panels[id].r = r;
    g_Panels[id].g = g;
    g_Panels[id].b = b;
    /* El centro del color dado, los biseles de arriba y de la izquierda uno y medio más claros y los de la derecha y
       abajo a la mitad. */
    if (g_Panels[id].border != 0) {
        s32 r2;
        s32 g2;
        s32 b2;

        for (i = 0; i < g_Panels[id].count; i++) {
            for (j = 0; j < 2; j++) {
                setRGB0(&g_Panels[id].quad[i][j], r, g, b);
            }
        }
        r2 = r + (r >> 1);
        g2 = g + (g >> 1);
        b2 = b + (b >> 1);
        for (; i < g_Panels[id].count * 3; i++) {
            for (j = 0; j < 2; j++) {
                setRGB0(&g_Panels[id].quad[i][j], r2, g2, b2);
            }
        }
        r2 = r >> 1;
        g2 = g >> 1;
        b2 = b >> 1;
        for (; i < g_Panels[id].count * 5; i++) {
            for (j = 0; j < 2; j++) {
                setRGB0(&g_Panels[id].quad[i][j], r2, g2, b2);
            }
        }
    } else {
        for (i = 0; i < g_Panels[id].count; i++) {
            for (j = 0; j < 2; j++) {
                setRGB0(&g_Panels[id].quad[i][j], r, g, b);
            }
        }
    }
}

ASM_PAD(1);
