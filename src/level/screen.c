/* Imágenes a pantalla completa y ganchos vacíos del nivel. */
#include "game.h"

void ClearOTag(void *, s32);
void AddPrim(void *, void *);
/* Muestra una imagen que ya está en la VRAM, en trozos de 128 x 256: sube (o baja, con `start` >= 0x80) hasta el brillo
 * normal de `fadeIn` en `fadeIn`, sigue hasta que el total de fotogramas, contando desde el fundido de entrada, pase de
 * `time` (o un botón de `padMask` pasados `minTime`; `time` < 0, solo el botón) y pasa al brillo `end` de `fadeOut` en
 * `fadeOut`; con `time` 0 acaba sin fundido de salida. Devuelve los botones pulsados. */
s32 Screen_ShowImage(s32 vx, s32 vy, u32 w, u32 h, u8 fadeIn, u8 fadeOut, s32 time, s32 minTime, u8 start, u8 end,
                     s32 padMask) {
    DRAWENV draw[2];
    DISPENV disp[2];
    SPRT sprites[2][5][10];
    DR_MODE modes[2][5][5];
    s32 ret;
    s32 cols;
    s32 rows;
    u32 state;
    s32 buf;
    s32 t;
    s32 hold;
    u8 level;
    s32 i;
    s32 k;
    s32 i2;

    ret = 0;
    state = 0;
    t = 0;
    hold = 0;
    level = start;
    buf = g_DrawCtx.bufIdx;
    cols = (w >> 7) + 1;
    rows = (h >> 8) + 1;
    /* Dos entornos de dibujo y de pantalla propios y, en cada uno, la imagen cubierta de sprites de 128 × 256. */
    DrawSync(0);
    SetDefDrawEnv(&draw[0], 0, 0, w, h);
    SetDefDrawEnv(&draw[1], 0, h == 0xF0 ? 0xF0 : 0, w, h);
    draw[0].dtd = 0;
    draw[1].dtd = 0;
    draw[0].dfe = 0;
    draw[1].dfe = 0;
    draw[0].isbg = 0;
    draw[1].isbg = 0;
    SetDefDispEnv(&disp[0], 0, h == 0xF0 ? 0xF0 : 0, w, h);
    SetDefDispEnv(&disp[1], 0, 0, w, h);
    if (h > 0x100) {
        disp[0].isinter = 1;
        disp[1].isinter = 1;
    } else {
        disp[0].isinter = 0;
        disp[1].isinter = 0;
    }
    PutDrawEnv(&draw[buf]);
    PutDispEnv(&disp[buf]);
    k = 0;
    WHILE(k < 2) {
        s32 j2;

        j2 = 0;
        WHILE(j2 < rows) {
            for (i2 = 0; i2 < cols; i2++) {
                SetSprt(&sprites[k][j2][i2]);
                sprites[k][j2][i2].x0 = i2 << 7;
                sprites[k][j2][i2].y0 = j2 << 8;
                sprites[k][j2][i2].u0 = 0;
                sprites[k][j2][i2].v0 = 0;
                sprites[k][j2][i2].w = i2 == cols - 1 ? w & 0x7F : 0x80;
                sprites[k][j2][i2].h = j2 == rows - 1 ? h & 0xFF : 0x100;
                sprites[k][j2][i2].clut = 0;
            }
            j2++;
        }
        k++;
    }
    SetDispMask(1);
    if (fadeIn == 0) {
        state = 1;
    }
    /* Fotograma a fotograma: 0, fundido de entrada; 1, espera; 2, fundido de salida; 3, fin. La imagen se pinta
       desde su sitio en la VRAM y, al salir, desde (0, 0), el primer búfer. */
    WHILE(state != 3) {
        s32 pad;

        PadRead();
        pad = g_PadButtons[0];
        switch (state) {
        case 0:
            if ((s8) start >= 0) {
                if (level + fadeIn < 0x80) {
                    level += fadeIn;
                } else {
                    level = 0x80;
                    if (++hold >= 3) {
                        state = 1;
                    }
                }
            } else {
                if (level - fadeIn > 0x80) {
                    level -= fadeIn;
                } else {
                    level = 0x80;
                    if (++hold >= 3) {
                        state = 1;
                    }
                }
            }
            break;
        case 1:
            if (time == 0) {
                state = 3;
            } else if ((minTime < t && (pad & padMask)) || (time < t && time > 0)) {
                ret = pad & padMask;
                state = 2;
            }
            break;
        case 2:
            if ((s8) end >= 0) {
                if (level - fadeOut > end) {
                    level -= fadeOut;
                } else {
                    level = end;
                    state = 3;
                }
            } else {
                if (level + fadeOut < end) {
                    level += fadeOut;
                } else {
                    level = end;
                    state = 3;
                }
            }
            break;
        }
        ClearOTag(g_DrawCtx.ots[buf], 0x200);
        if (state != 1) {
            s32 j = 0;

            WHILE(j < rows) {
                for (i = 0; i < cols; i++) {
                    if (state == 2 || state == 3) {
                        SetDrawMode(&modes[buf][j][i], 0, 1, (u16) GetTPage(2, 1, i << 7, j << 8), 0);
                    } else {
                        SetDrawMode(&modes[buf][j][i], 0, 1, (u16) GetTPage(2, 1, vx + (i << 7), vy + (j << 8)), 0);
                    }
                    setRGB0(sprites[buf][j] + i, level, level, level);
                    AddPrim(g_DrawCtx.ots[buf], &sprites[buf][j][i]);
                    AddPrim(g_DrawCtx.ots[buf], &modes[buf][j][i]);
                }
                j++;
            }
        }
        DrawSync(0);
        VSync(0);
        buf = buf == 0;
        PutDrawEnv(&draw[buf]);
        PutDispEnv(&disp[buf]);
        DrawOTag(buf == 0 ? g_DrawCtx.ots[1] : g_DrawCtx.ots[0]);
        t++;
    }
    DrawSync(0);
    VSync(0);
    ClearOTag(g_DrawCtx.ots[buf], 0x200);
    ClearOTag(g_DrawCtx.ots[1 - buf], 0x200);
    return ret;
}

/* Apaga poco a poco la imagen que hay en pantalla (Screen_ShowImage con valores fijos). */
void Screen_FadeOut(s32 w, s32 h, s32 fadeOut, s32 time, s32 minTime, u8 end) {
    Screen_ShowImage(0, 0, w, h, 0, fadeOut & 0xFF, time, minTime, 0x80, end & 0xFF, 0x800);
}

/* Vacía. Level_Run la llama antes de Level_Exit con 3. */
void LevelExit3_Stub(void) {
}

/* Vacía. Level_Run la llama antes de Level_Exit con 4. */
void LevelExit4_Stub(void) {
}

/* Devuelve 1. Level_Run le pasa 0x1E y solo corre el nivel si no da 0. */
s32 LevelRun_Check(s32 unused) {
    return 1;
}

/* Vacía. Lo que llama Level_Run si LevelRun_Check da 0. */
void LevelNoRun_Stub(void) {

}

ASM_PAD(1);
