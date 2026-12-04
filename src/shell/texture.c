/* Listas de texturas. */
#include "game.h"

s32 GsGetTimInfo(void *, void *);
s16 LoadClut(u16 *, s16, s16);
s16 LoadClut2(u16 *, s16, s16);
TexList *TexList_Create(u8 *data, s16 abr, s32 size);
Tex *TexList_Add(TexList *texList);
s32 Tex_Upload(Tex *tex, s32 abr, u8 *cur);
s32 Tex_Free(Tex *tex);
extern s32 g_TexError;

/* Sube a VRAM todas las TIM de un bloque de datos y devuelve la lista de texturas. `abr`, como en Tex_Upload: el modo
   de semitransparencia con TEX_SEMITRANS, o 8 sin semitransparencia. */
TexList *TexList_Load(u8 *data, s32 size, s32 abr) {
    if (data == NULL) {
        g_TexError = -2;
        return 0;
    }
    return TexList_Create(data, abr, size);
}

/* Recorre las TIM encadenadas de un bloque y crea una Tex por cada una. */
TexList *TexList_Create(u8 *data, s16 abr, s32 size) {
    s32 r;
    s32 left = size;
    u8 *cur = data;
    TexList *mem = Mem_AllocZero(sizeof(TexList));

    if (mem == NULL) {
        g_TexError = -4;
        return NULL;
    }
    while (1) {
        u8 *end;
        s32 d;
        /* Cada TIM se sube a la VRAM y la siguiente empieza donde acaban sus píxeles, hasta agotar el bloque; con un
           error, se libera todo lo creado. */
        Tex *tex = TexList_Add(mem);

        if (tex == NULL) {
            goto nomem;
        }
        r = Tex_Upload(tex, abr, cur);
        if (r < 0) {
            goto err;
        }
        end = tex->pixels + (tex->pixW * tex->pixH * 2);
        d = end - cur;
        cur = end;
        if (d < left) {
            left -= d;
            continue;
        }
        return mem;
    }
err:
    g_TexError = r;
    goto fr;
nomem:
    g_TexError = -4;
fr:
    while (mem->first != 0) {
        Tex_Free(mem->first);
    }
    Mem_Free(mem);
    return NULL;
}

/* Añade una Tex (0x48) vacía al final de la lista. */
Tex *TexList_Add(TexList *texList) {
    Tex *tex;

    if (texList == NULL) {
        g_TexError = -2;
        return NULL;
    }
    tex = Mem_AllocZero(sizeof(Tex));
    if (tex == NULL) {
        g_TexError = -4;
        return NULL;
    }
    LIST_APPEND(texList->first, texList->last, tex);
    texList->count++;
    tex->list = texList;
    return tex;
}

/* Pone el bit de semitransparencia a los píxeles que no son negro transparente. */
static inline void Tex_SetStp(u16 *p, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        u16 c = p[i];

        if (c != 0) {
            c |= 0x8000;
        }
        p[i] = c;
    }
}

/* Lee la cabecera de una TIM, carga CLUT e imagen en VRAM y guarda tpage, clut y UV. `abr`: el modo de
   semitransparencia (0 a 3) con TEX_SEMITRANS, o sin esa bandera (8) para una textura opaca (Tex.abr = 8). */
s32 Tex_Upload(Tex *tex, s32 abr, u8 *cur) {
    RECT rect;
    s32 mode;
    s32 flags;
    s16 mul;
    u8 u0;
    s16 x;
    s32 y;
    u8 v0;
    u8 u1;
    u8 v1;
    s32 v;

    GsGetTimInfo(cur + 4, tex);
    mul = 1;
    flags = abr;
    mode = tex->pmode & 7;
    tex->mode = mode;
    if (abr & TEX_SEMITRANS) {
        abr &= 3;
        tex->abr = abr;
    } else {
        tex->abr = 8;
        abr = 0;
    }
    if (mode >= 5) {
        return -5;
    }
    if ((u32) mode < 2) {
        tex->hasClut = 1;
    } else {
        tex->hasClut = 0;
        tex->w = tex->pixW;
    }
    if (tex->hasClut) {
        if (mode == 1) {
            mul = 2;
            if (flags & TEX_SEMITRANS) {
                Tex_SetStp(tex->clutData, 0x100);
            }
            tex->clut = LoadClut(tex->clutData, tex->cx, tex->cy);
            tex->w = tex->pixW * 2;
        } else {
            mul = 4;
            if (flags & TEX_SEMITRANS) {
                Tex_SetStp(tex->clutData, 0x10);
            }
            tex->clut = LoadClut2(tex->clutData, tex->cx, tex->cy);
            tex->w = tex->pixW * 4;
        }
    } else if (flags & TEX_SEMITRANS) {
        s32 n = tex->pixW * tex->pixH;
        u16 *p = (u16 *) tex->pixels;
        s32 i;

        for (i = 0; i < n; i++, p++) {
            u16 c = *p;

            if (c != 0) {
                c |= 0x8000;
            }
            *p = c;
        }
    }
    /* Las dos ramas son iguales: sin esta prueba `flags` no vive más allá de LoadClut y gcc no lo guarda en $s2. */
    if (flags & TEX_SEMITRANS) {
        rect.x = tex->px;
    } else {
        rect.x = tex->px;
    }
    rect.y = tex->py;
    setWH(&rect, tex->pixW, tex->pixH);
    LoadImage(&rect, tex->pixels);
    DrawSync(0);
    tex->tpage = GetTPage(mode, abr, tex->px, tex->py);
    tex->h = tex->pixH;
    y = tex->py;
    v0 = y % 256;
    v = v0 + tex->h - 1;
    v1 = v;
    if (v >= 256) {
        v1 = 255;
    }
    x = tex->px % 64;
    u0 = mul * x;
    v = u0 + tex->w - 1;
    u1 = v;
    if (v >= 256) {
        u1 = 255;
    }
    tex->uv[0] = u0;
    tex->uv[1] = v0;
    tex->uv[2] = u1;
    tex->uv[3] = v0;
    tex->uv[4] = u0;
    tex->uv[5] = v1;
    tex->uv[6] = u1;
    tex->uv[7] = v1;
    return 0;
}

/* Libera una lista de texturas con todas sus Tex. */
s32 TexList_Free(TexList *list) {
    if (list == NULL) {
        return -2;
    }
    while (list->first != NULL) {
        if (Tex_Free(list->first) < 0) {
            return -7;
        }
    }
    Mem_Free(list);
    return 0;
}

/* Saca una Tex de su lista y la libera. */
s32 Tex_Free(Tex *tex) {
    TexList *list;

    if (tex == NULL) {
        return -2;
    }
    list = tex->list;
    LIST_REMOVE(list->first, list->last, tex);
    Mem_Free(tex);
    list->count--;
    return 0;
}

ASM_PAD(1);
