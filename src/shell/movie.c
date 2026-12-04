/* Reproducción de vídeo. */
#include "game.h"

void DecDCTReset(s32 mode);
void DecDCTin(u32 *buf, s32 mode);
s32 DecDCTout(u32 *, s32);
s32 DecDCToutCallback(s32 func);
s32 DecDCTvlc();
s32 DecDCTvlcSize();
s32 DsControl(s32, s32, s32 *);
s32 DsControlB(s32, s32, s32);
s32 DsRead2(s32, s32);
s32 SsGetSerialVol();
s32 StCdInterrupt();
s32 StFreeRing(s32);
s32 StGetNext(s32 *, void **);
s32 StSetRing();
s32 StSetStream();
s32 StUnSetRing();
s16 Movie_Play(MovieParams *params, char *name);
void Movie_Init(MovieParams *src);
void Movie_Shutdown(void);
void Movie_ClearScreen(void);
s32 Movie_StartStream(s32 loc);
s32 Movie_NextFrame(void);
void Movie_DecodeFrame(s32 frame);
void Movie_WaitFrame(void);
s32 Movie_FadeVolume(s16 *vol);
s32 Movie_SliceSize(void);
s32 Movie_DctMode(void);
extern s32 g_MovieError;
extern void *g_MovieBuf;
extern void *g_MovieVlcLent[];
extern MovieState g_Movie;
extern s32 StCdIntrFlag;

/* Olvida los búferes de VLC prestados y el callback, quita el silencio del CD (CdlDemute) y pone su volumen al
 * máximo. */
void Movie_ResetAudio(void) {
    u8 v[4];
    s32 res;

    g_MovieVlcLent[0] = 0;
    g_MovieVlcLent[1] = 0;
    g_MovieFrameCb = NULL;
    v[0] = 0x7F;
    v[1] = 0x7F;
    v[2] = 0x7F;
    v[3] = 0x7F;
    DsControl(0xC, 0, &res);
    DsMix(v);
}

/* Presta al reproductor de vídeo sus dos búferes de VLC (g_MovieVlcLent), para que Movie_Init no los reserve. */
void Movie_SetBuffers(void *buf, void *buf2) {
    g_MovieVlcLent[0] = buf;
    g_MovieVlcLent[1] = buf2;
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie", s_MoviePlayFile_Fmt);

extern char s_MoviePlayFile_Fmt[];

/* Monta el nombre de archivo en mayúsculas a partir del nombre del MenuMovie y reproduce el vídeo. */
s32 Movie_PlayFile(char *name) {
    u8 a[0x40];
    u8 b[0x40];
    u8 *p;
    u8 *q;

    g_MovieError = 0;
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    sprintf(a, s_MoviePlayFile_Fmt, name);
    /* El nombre con su formato, en mayúsculas. */
    for (p = a, q = b; *p != 0; q++) {
        *q = toupper(*(p++));
    }

    if (Movie_Play(&g_MovieParams, b) == 3) {
        if (g_MovieError == -3) {
            return -3;
        }
        return -1;
    }
    /* Al acabar, se sueltan los búferes del vídeo; los VLC prestados (g_MovieVlcLent) no se liberan, solo se
       devuelven. */
    DrawSync(0);
    if (g_MovieVlcLent[0] == 0) {
        Mem_Free(g_Movie.vlcBuf[0]);
    } else {
        g_MovieVlcLent[0] = 0;
    }
    if (g_MovieVlcLent[1] == 0) {
        Mem_Free(g_Movie.vlcBuf[1]);
    } else {
        g_MovieVlcLent[1] = 0;
    }
    Mem_Free(g_Movie.imgBuf[0]);
    Mem_Free(g_Movie.imgBuf[1]);
    Mem_Free(g_MovieBuf);
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie", s_MoviePlay_LevelBin);

extern char s_MoviePlay_LevelBin[];

/* Reproduce un vídeo STR entero. Busca el archivo, arranca MDEC y el streaming y decodifica fotograma a fotograma hasta
   el final (devuelve 1), hasta que `pollCb` devuelve 2 (Movie_PollSkip, un botón: 0, o 1 si el vídeo acabó en ese
   mismo fotograma, o 3 si era el quinto sin datos) o hasta cinco fotogramas seguidos sin datos (3, como sin archivo o
   si no arranca la lectura). */
s16 Movie_Play(MovieParams *params, char *name) {
    s32 file[2]; /* posición y tamaño */
    u8 loc[8];
    s32 a;
    s16 i = 0;
    s16 r = 0;
    s16 vol = 0; /* nadie le da otro valor: el fundido de Movie_FadeVolume no se hace nunca */

    MATCH_NOP(); /* una macro vacía, seguramente: sin la nota de bucle gcc adelanta el `&file` */
    if ((u32) CdSearchFile(file, name) < 2) {
        DsFlush();
        DrawSync(0);
        VSync(0);
        VSync(0);
        VSync(0);
        CdSearchFile(file, s_MoviePlay_LevelBin);
        g_MovieError = -3;
        return 3;
    }
    Movie_Init(params);
    DsIntToPos(file[0], loc);
    if ((s16) Movie_StartStream((s32) loc) == 0) {
        Movie_Shutdown();
        return 3;
    }
    while ((a = Movie_NextFrame()) == 0) {
        if (++i == 5) {
            Movie_Shutdown();
            return 3;
        }
    }
    Movie_DecodeFrame(a);
    i = 0;
    WHILE(!(g_Movie.done != 0 || r != 0)) {
        DecDCTin(g_Movie.vlcBuf[(s16) g_Movie.vlcIdx], (u16) Movie_DctMode());
        DecDCTout(g_Movie.imgBuf[(s16) g_Movie.imgIdx], Movie_SliceSize());
        a = Movie_NextFrame();
        if (a == 0) {
            if (++i == 5) {
                r = 3;
            }
        } else {
            i = 0;
        }
        Movie_DecodeFrame(a);
        if (g_MovieParams.pollCb != NULL && g_MovieParams.pollCb() == 2) {
            SsSetSerialVol(0, 0, 0);
            break;
        }
        if (vol != 0) {
            r = Movie_FadeVolume(&vol);
        }
        Movie_WaitFrame();
        if (g_MovieFrameCb != NULL) {
            g_MovieFrameCb(g_Movie.dispIdx == 0 ? &g_Movie.dest[1] : &g_Movie.dest[0]);
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&g_Movie.disp[(s16) g_Movie.dispIdx]);
    }
    Movie_Shutdown();
    if (g_MovieParams.keep != 0) {
        RECT rect;

        setRECT(&rect, g_MovieParams.x, g_MovieParams.y, g_MovieParams.frameW, g_MovieParams.frameH);
        MoveImage(&rect, g_MovieParams.keepX, g_MovieParams.keepY);
        MoveImage(&rect, g_MovieParams.keepX, g_MovieParams.keepY + g_MovieParams.frameH);
        DrawSync(0);
    }
    if (g_Movie.done != 0) {
        r = 1;
    }
    return r;
}

/* Callback de MDEC. Sube la franja decodificada a VRAM y pide la siguiente, o marca el fotograma como listo. */
void Movie_OnDecoded(void) {
    if (g_Movie.rgb24 != 0) {
        if (StCdIntrFlag != 0) {
            StCdInterrupt();
            StCdIntrFlag = 0;
        }
    }
    LoadImage(&g_Movie.slice, g_Movie.imgBuf[(s16) g_Movie.imgIdx]);
    g_Movie.imgIdx ^= 1;
    g_Movie.slice.x += g_Movie.slice.w;
    if (g_Movie.slice.x < g_Movie.dest[(s16) g_Movie.dispIdx].x + g_Movie.dest[(s16) g_Movie.dispIdx].w) {
        DecDCTout(g_Movie.imgBuf[(s16) g_Movie.imgIdx], Movie_SliceSize());
    } else {
        g_Movie.frameReady = 1;
    }
}

s32 Movie_Width(u16 x);

/* Prepara la reproducción. Entornos de dibujo, búferes de fotograma y de VLC, MDEC y el anillo de streaming. */
void Movie_Init(MovieParams *src) {
    RECT rc;
    s32 size;
    s32 n;
    u16 x = src->x;
    u16 y = src->y;
    u16 frameW = src->frameW;
    u16 frameH = src->frameH;
    u16 screenW = src->screenW;

    /* Los parámetros del vídeo; el volumen que trae se pisa enseguida con g_MovieVolume. */
    memset(&g_Movie, 0, sizeof(g_Movie));
    g_Movie.rgb24 = src->rgb24;
    g_Movie.screenW = screenW;
    g_Movie.x = x;
    g_Movie.y = y;
    g_Movie.frameW = frameW;
    g_Movie.frameH = frameH;
    g_MovieBuf = 0;
    g_Movie.lastFrame = src->lastFrame;
    g_Movie.volume = src->volume;
    setWH(&rc, 0x200, 0x1E0);
    rc.x = 0;
    rc.y = 0;
    g_Movie.frameCount = 0;
    g_Movie.done = 0;
    g_Movie.frameReady = 0;
    g_Movie.dispIdx = 0;
    g_Movie.vlcIdx = 0;
    g_Movie.imgIdx = 0;
    g_Movie.volume = g_MovieVolume;
    DrawSync(0);
    ClearImage(&rc, 0, 0, 0);
    DrawSync(0);
    /* Dos pantallas en la VRAM borrada, en 24 bits si el vídeo lo pide, y los rectángulos donde se copia cada cuadro
       (por franjas de 16 píxeles). */
    SetDefDispEnv(&g_Movie.disp[0], 0, 0xF0, (s16) screenW, 0xF0);
    SetDefDispEnv(&g_Movie.disp[1], 0, 0, (s16) screenW, 0xF0);
    setRECT(&g_Movie.disp[0].screen, 0, 0, 0, 0xF0);
    setRECT(&g_Movie.disp[1].screen, 0, 0, 0, 0xF0);
    g_Movie.disp[0].isrgb24 = g_Movie.disp[1].isrgb24 = src->rgb24 == 1;
    if (src->clear != 0 || g_Movie.rgb24 != 0) {
        Movie_ClearScreen();
    }
    VSync(0);
    n = 0x20400;
    PutDispEnv(&g_Movie.disp[(s16) g_Movie.dispIdx]);
    setRECT(&g_Movie.dest[0], Movie_Width(x), y, Movie_Width(frameW), frameH);
    setRECT(&g_Movie.dest[1], Movie_Width(x), y + 0xF0, Movie_Width(frameW), frameH);
    g_Movie.slice = g_Movie.dest[(s16) g_Movie.dispIdx];
    g_Movie.slice.w = Movie_Width(0x10);
    /* Los búferes de VLC (prestados o nuevos), de imagen descomprimida y del anillo de lectura, el MDEC y el volumen
       del CD (guardado para restaurarlo). La función no devuelve nada. */
    if (src->vlcSize != 0) {
        n = src->vlcSize;
    }
    if (g_MovieVlcLent[0] != 0) {
        g_Movie.vlcBuf[0] = g_MovieVlcLent[0];
    } else {
        g_Movie.vlcBuf[0] = malloc(n);
    }
    if (g_MovieVlcLent[1] != 0) {
        g_Movie.vlcBuf[1] = g_MovieVlcLent[1];
    } else {
        g_Movie.vlcBuf[1] = malloc(n);
    }
    if (g_Movie.rgb24 != 0) {
        size = (s16) frameH * 48;
    } else {
        size = (s16) frameH * 32;
    }
    g_Movie.imgBuf[0] = malloc(size);
    g_Movie.imgBuf[1] = malloc(size);
    DecDCTReset(0);
    DecDCTvlcSize(0);
    DecDCToutCallback((s32) Movie_OnDecoded);
    g_MovieBuf = malloc(0x10000);
    StSetRing(g_MovieBuf, 0x20);
    StSetStream((s16) g_Movie.rgb24, 0, -1, 0, 0);
    SsGetSerialVol(0, g_MovieCdVol);
    SsSetSerialVol(0, g_Movie.volume, g_Movie.volume);
}

/* Para el streaming y MDEC y restaura el volumen. */
void Movie_Shutdown(void) {
    StUnSetRing();
    DsControlB(9, 0, 0);
    DecDCToutCallback(0);
    if (g_Movie.rgb24 != 0) {
        Movie_ClearScreen();
    }
    SsSetSerialVol(0, g_MovieCdVol[0], g_MovieCdVol[1]);
}

/* Borra los dos búferes de pantalla. */
void Movie_ClearScreen(void) {
    RECT r;

    setRECT(&r, 0, 0, Movie_Width(g_Movie.screenW), 0xF0);
    ClearImage(&r, 0, 0, 0);
    r.y = 0xF0;
    ClearImage(&r, 0, 0, 0);
}

/* Coloca el lector y arranca la lectura en streaming (con reintentos); a doble velocidad con g_MovieDoubleSpeed. */
s32 Movie_StartStream(s32 loc) {
    s32 r;
    s16 i = 0;
    s16 j = 0;

    /* Hasta 5 intentos de colocar el lector (CdlSeekL) por cada lectura y 5 lecturas; las dos ramas solo difieren en
       el modo de DsRead2: 0x1C0 es CdlModeStream | CdlModeSpeed | CdlModeRT (doble velocidad) y 0x140, sin
       CdlModeSpeed. */
    if (g_MovieDoubleSpeed != 0) {
        do {
            while (DsControl(0x15, loc, 0) == 0) {
                if (++i == 5) {
                    r = 0;
                    return r;
                }
            }
            if (++j == 6) {
                r = 0;
                return r;
            }
            i = 0;
        } while (DsRead2(loc, 0x1C0) == 0);
        r = 1;
    } else {
        do {
            while (DsControl(0x15, loc, 0) == 0) {
                if (++i == 5) {
                    r = 0;
                    return r;
                }
            }
            if (++j == 6) {
                r = 0;
                return r;
            }
            i = 0;
        } while (DsRead2(loc, 0x140) == 0);
        r = 1;
    }
    return r;
}

/* Espera el siguiente fotograma del anillo y devuelve sus datos (0 si no llega en 0x800000 vueltas). */
s32 Movie_NextFrame(void) {
    s32 a;
    StHEADER *b;
    s32 f;
    s32 n = 0x800000;

    /* Espera un fotograma (con un límite de vueltas); pasado el último, uno anterior al esperado o con otro tamaño,
       el vídeo se da por acabado y se silencia el CD. */
    while (StGetNext(&a, (void **) &b) != 0) {
        if (--n == 0) {
            return 0;
        }
    }
    g_Movie.frameCount++;
    if (g_Movie.lastFrame < b->frameCount || b->frameCount < g_Movie.frameCount) {
        SsSetSerialVol(0, 0, 0);
        g_Movie.done = 1;
        return a;
    }
    f = 0;
    if (b->width != g_Movie.frameW || b->height != g_Movie.frameH) {
        f = 1;
    }
    if (f != 0) {
        SsSetSerialVol(0, 0, 0);
        g_Movie.done = 1;
        return a;
    }
    return a;
}

/* Decodifica el VLC del fotograma al búfer alterno y libera el sector del anillo. */
void Movie_DecodeFrame(s32 frame) {
    if (frame != 0) {
        g_Movie.vlcIdx ^= 1;
        DecDCTvlc(frame, g_Movie.vlcBuf[(s16) g_Movie.vlcIdx]);
        StFreeRing(frame);
    }
}

/* Espera a que termine de decodificarse el fotograma (o 0x800000 vueltas) y cambia de búfer. */
void Movie_WaitFrame(void) {
    s32 i = 0x800000;

    while (g_Movie.frameReady == 0) {
        if (--i == 0) {
            break;
        }
    }
    g_Movie.frameReady = 0;
    g_Movie.dispIdx ^= 1;
    g_Movie.slice.x = g_Movie.dest[(s16) g_Movie.dispIdx].x;
    g_Movie.slice.y = g_Movie.dest[(s16) g_Movie.dispIdx].y;
}

/* Baja el volumen del CD un paso y devuelve 2 si ya es cero. No se alcanza: Movie_Play solo la llama con su `vol`
 * distinto de 0, y vale siempre 0. */
s32 Movie_FadeVolume(s16 *vol) {
    *vol -= 8;
    if (*vol < 0) {
        *vol = 0;
    }
    SsSetSerialVol(0, *vol, *vol);
    return (*vol == 0) * 2;
}

/* Palabras de una franja de MDEC para el alto del vídeo (las dos ramas, 24 y 16 bits, dan lo mismo). */
s32 Movie_SliceSize(void) {
    u16 n = g_Movie.frameH;

    if (g_Movie.rgb24 != 0) {
        return ((n - 1) / 16 + 1) << 7;
    }
    return ((n - 1) / 16 + 1) << 7;
}

/* Ancho en píxeles de VRAM; las dos ramas devuelven lo mismo, también con vídeo de 24 bits. */
s32 Movie_Width(u16 x) {
    if (g_Movie.rgb24 != 0) {
        return x;
    }
    return x;
}

/* Modo de DecDCTin para el vídeo: 3 en 24 bits (bit 0; lleva también el bit 1, que en 24 bits no hace nada) y 2 en 16
   (bit 1: el bit STP en cada píxel). */
s32 Movie_DctMode(void) {
    s32 mode = 2;

    if (g_Movie.rgb24 != 0) {
        mode = 3;
    }
    return mode;
}

ASM_PAD(1);
