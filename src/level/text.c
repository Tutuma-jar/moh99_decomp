/* Textos en pantalla. */
#include "game.h"

extern u8 g_FontU[];
extern u8 g_FontV[];
extern TextEntry g_Texts[];

/* Vacía la lista de textos en pantalla. */
void Text_Clear(void) {
    s32 i;

    for (i = 49; i >= 0; i--) {
        g_Texts[i].src = 0;
    }
    g_TextCount = 0;
}

/* Añade un texto a la lista: cadena, posición, color, semitransparencia, duración en fotogramas (-1 = hasta que se quite), identificador y máscara de vistas. Devuelve su índice, o -1 si no cabe. */
/* K&R a propósito: los parámetros estrechos se cargan de la pila al entrar; en ANSI, con copias locales o sin ellas, se leen
   donde se usan (18 líneas). */
s32 Text_Add(src, x, y, r, g, b, f, c, id, mask, out)
    char *src;
    s16 x, y;
    u8 r, g, b, f;
    s32 c;
    u8 id;
    s32 mask;
    u8 *out;
{
    s32 n;
    TextEntry *e;

    if (g_TextCount >= 50) {
        return -1;
    }
    n = g_TextCount;
    {
        TextEntry *l = g_Texts;
        e = l + n;
    }
    e->src = src;
    e->x = x;
    e->y = y;
    e->r = r;
    e->g = g;
    e->b = b;
    e->f = f;
    e->c = c;
    if (id == 0xFE) {
        s32 i = 0;

        id = (rand() & 0x7F) + 0x78;
        while (i < g_TextCount) {
            if (g_Texts[i++].id == id) {
                i = 0;
                id = (rand() & 0x7F) + 0x78;
            }
        }
        *(u8 *)out = id;
        g_Texts[i].id = id;
    } else {
        e->id = id;
    }
    g_Texts[n].fadeTime = -2;
    g_Texts[n].mask = mask;
    g_TextCount++;
    return n;
}

/* Text_Add con un fundido de color: los pasos por componente y el límite al que va. */
#ifndef LEVEL2P
s32 Text_AddFading(char *src, s32 x, s32 y, u8 r, u8 g, u8 b, u8 semi, s32 frames, u8 tag, s32 mask, s32 fadeTime,
                   s32 fadeSteps, u8 stepR, u8 stepG, u8 stepB, u8 *out) {
    s32 id = (u8) Text_Add(src, x, y, r, g, b, semi, frames, tag, mask, out);

    if (id != -1) {
        /* Con fadeSteps negativo (-límite), los pasos hasta que la primera componente llega al límite. */
        if (fadeSteps < 0) {
            s32 n = -fadeSteps;
            s32 nB = (n - b) / stepB;
            s32 nG = (n - g) / stepG;
            s32 nR = (n - r) / stepR;

            if (nG < nB) {
                nB = nG;
            }
            {
                s32 m = nB;

                if (nR < m) {
                    m = nR;
                }
                fadeSteps = m;
            }
        }
        g_Texts[id].fadeTime = fadeTime;
        g_Texts[id].fadeSteps = fadeSteps;
        g_Texts[id].fadeStep[0] = stepR;
        g_Texts[id].fadeStep[1] = stepG;
        g_Texts[id].fadeStep[2] = stepB;
    }
    return id;
}
#else
s32 Text_AddFading(src, textX, textY, r, g, b, semi, frames, tag, mask, fadeTime, fadeSteps, stepR, stepG, stepB, out)
    char *src;
    s32 textX;
    s32 textY;
    u8 r;
    u8 g;
    u8 b;
    u8 semi;
    s32 frames;
    u8 tag;
    s32 mask;
    s32 fadeTime;
    s32 fadeSteps;
    u8 stepR;
    u8 stepG;
    u8 stepB;
    u8 *out;
{
    s32 id;
    s32 n;
    s32 nB;
    s32 nG;
    s32 nR;

    id = (u8) Text_Add(src, textX, textY, r, g, b, semi, frames, tag, mask, out);
    if (id != -1) {
        if (fadeSteps < 0) {
            n = -fadeSteps;
            nB = (n - b) / stepB;
            nG = (n - g) / stepG;
            nR = (n - r) / stepR;
            if (nG < nB) {
                nB = nG;
            }
            {
                s32 m = nB;

                if (nR < m) {
                    m = nR;
                }
                fadeSteps = m;
            }
        }
        g_Texts[id].fadeTime = fadeTime;
        g_Texts[id].fadeSteps = fadeSteps;
        g_Texts[id].fadeStep[0] = stepR;
        g_Texts[id].fadeStep[1] = stepG;
        g_Texts[id].fadeStep[2] = stepB;
    }
    return id;
}
#endif

/* Quita el texto del índice `i` tapándolo con el último de la lista. */
void Text_RemoveAt(s32 i) {
    g_Texts[i] = g_Texts[--g_TextCount];
}

/* Quita todos los textos con ese identificador. */
void Text_RemoveById(s32 id) {
    s32 i;

    for (i = 0; i < g_TextCount;) {
        if (g_Texts[i].id == (id & 0xFF)) {
            Text_RemoveAt(i);
        } else {
            i++;
        }
    }
}

/* Cada fotograma: quita los textos caducados y avanza los fundidos de color. */
void Text_Update(void) {
    s32 i = 0;

    /* Los que tienen duración se borran al acabarla. */
    while (i < g_TextCount) {
        TextEntry *text = &g_Texts[i];

        if (text->c != -1) {
            if (--text->c <= 0) {
                Text_RemoveAt(i);
            } else {
                i++;
            }
        } else {
            i++;
        }
    }
    i = 0;
    /* Fundido: mientras dura (fadeTime) y le quedan pasos (fadeSteps; 0x7FFF, sin límite), el color sube un paso por
       fotograma; acabado, baja hasta negro. */
    WHILE(i < g_TextCount) {
        TextEntry *e;

        e = &g_Texts[i];
        if (e->fadeTime >= 0) {
            if (e->fadeTime > 0) {
                e->fadeTime--;
                if (e->fadeSteps > 0) {
                    if (e->fadeSteps != 0x7FFF) {
                        e->fadeSteps--;
                    }
                    e->r = inl_Min(0xFF, e->r + e->fadeStep[0]);
                    e->g = inl_Min(0xFF, e->g + e->fadeStep[1]);
                    e->b = inl_Min(0xFF, e->b + e->fadeStep[2]);
                }
            } else {
                e->r = inl_Max(0, e->r - e->fadeStep[0]);
                e->g = inl_Max(0, e->g - e->fadeStep[1]);
                e->b = inl_Max(0, e->b - e->fadeStep[2]);
            }
        }
        i++;
    }
}

/* Dibuja los textos de la vista `bit`: un SPRT de 10 × 7 por letra (u, v de g_FontU/g_FontV) y un DR_MODE delante. */
s32 Text_Draw(u32 *ot, s32 db, s32 bit) {
    s32 lim;
    s32 i;
    s32 x;
    u16 clut = GetClut(0x3F0, 0xFA);
    u8 *dm = Prim_Begin(db, &lim);
    SPRT *prim = (SPRT *) (dm + sizeof(DR_MODE));
    s32 cnt = 0;

    lim -= 0x14;
    /* Los textos de esta vista, una letra cada 12 píxeles (los espacios no se dibujan), semitransparentes con `f`;
       sin sitio en el búfer, se deja de dibujar. */
    for (i = 0; i < g_TextCount; i++) {
        s32 mask = 1 << bit;

        if (g_Texts[i].mask & mask) {
            u8 *src = g_Texts[i].src;

            for (x = 0; *src != 0; src++, x += 0xC) {
                if (lim < (u32) prim) {
                    Prim_End((void *) lim);
                    return -1;
                }
                if (*src != ' ') {
                    SetSprt(prim);
                    if (g_Texts[i].f != 0) {
                        prim->code += 2;
                    }
                    setXY0(prim, g_Texts[i].x + x, g_Texts[i].y);
                    setWH(prim, 10, 7);
                    setUV0(prim, g_FontU[*src - 0x21], g_FontV[*src - 0x21]);
                    setRGB0(prim, g_Texts[i].r, g_Texts[i].g, g_Texts[i].b);
                    prim->clut = clut;
                    addPrim(ot, prim);
                    cnt++;
                    prim++;
                }
            }
        }
    }
    /* El DR_MODE con la página de la fuente se añade al final para que se procese antes que las letras. */
    SetDrawMode(dm, 0, 1, (u16) GetTPage(0, 1, 0x3F8, 0), 0);
    addPrim(ot, dm);
    Prim_End(prim);
    return cnt;
}
