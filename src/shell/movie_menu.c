/* Pantalla de vídeo. */
#include "game.h"

void MovieMenu_OnEnter(Menu *menu);
void MovieMenu_OnLeave(Menu *menu);
void MovieMenu_OnDestroy(Menu *menu);
void MovieMenu_OnCommand(Menu *menu);
s32 Movie_HasBriefItem(Menu *menu);
s32 Movie_HasGalleryItem(Menu *menu);
void MovieMenu_OnDraw(void *menu);
void Movie_DrawBorder(s16 *pos);
s32 Movie_PollSkip(void);
extern u8 g_MovieSkipped;

extern char s_MovieScript[];
extern char s_Movie_Fmt[];
extern char s_MovieId[];

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieScript);

/* Crea las pantallas de vídeo: lee su guion .sst y a cada pantalla cuyo nombre empieza por el prefijo de vídeo le
   instala los manejadores de vídeo (sin lectura del mando) y le reserva un bloque con el banco de sonido; como las de
   informe, créditos y diapositivas, sin sonido en las pistas de sus actores (Menu_SetSoundFn). */
s32 MovieMenu_Create(void) {
    char buf[0x40];
    Menu *menu;
    s32 cmp;

    Menu_ParseRsc(s_MovieScript);
    menu = g_pMenuFirst;
    WHILE(menu != NULL) {
        /* Las pantallas cuyo nombre empieza por el prefijo de vídeo reciben los manejadores de vídeo (sin lectura
           del mando) y un bloque con el banco de sonido. */
        memset(buf, 0, sizeof(buf));
        sprintf(buf, s_Movie_Fmt, menu);
        buf[7] = 0;
        {
            /* StrCmpNoCase(buf, s_MovieId) a mano: con la llamada, la dirección de buf pasa por un registro más */
            char *name = s_MovieId;
            u8 *s;
            s32 r;
            s32 i;
            u8 ca;
            u8 cb;

            r = 0;
            i = r;
            if (name == NULL) {
                cmp = 1;
            } else {
                if (buf[0] != 0) {
                    for (s = buf; *s != 0; i++) {
                        ca = tolower(*s);
                        cb = tolower(name[i]);
                        if (ca > cb) {
                            r = 1;
                            break;
                        }
                        if (cb > ca) {
                            r = -1;
                            break;
                        }
                        r = 0;
                        s++;
                    }
                }
                if (name[i] != 0) {
                    r = -1;
                }
                cmp = r;
            }
        }
        if (cmp == 0) {
            s32 *mem;

            menu->onEnter = MovieMenu_OnEnter;
            menu->onLeave = MovieMenu_OnLeave;
            menu->onDraw = MovieMenu_OnDraw;
            menu->onCommand = MovieMenu_OnCommand;
            menu->onInput = NULL;
            menu->onDestroy = MovieMenu_OnDestroy;
            Menu_EnableHandlers(menu);
            mem = Mem_AllocZero(sizeof(s32));
            if (mem == NULL) {
                return -1;
            }
            mem[0] = (s32) g_pSfxBank;
            menu->data = mem;
        }
        menu = menu->next;
    }
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_Movie_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieId);

extern char s_Movie_MedalMoh[];
extern char s_MovieEnter_Item1[];
extern char s_MovieEnter_Item2[];
extern MovieBorderNames s_MovieEnter_Str1;
extern char s_MovieEnter_Str2[];

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_Movie_MedalMoh);

/* Pantalla de vídeo. Entrada en una pantalla de vídeo. Decide si lleva marco y lo carga. */
void MovieMenu_OnEnter(Menu *menu) {
    char buf[0x40];
    MenuImage img;
    s32 alt;
    u8 ok = 0;

    menu->drawOn = 1;
    menu->commandOn = 1;
    menu->inputOn = 1;
    menu->enterPending = 0;
    menu->leavePending = 0;
    g_MovieSkipped = 0;
    memset(buf, 0, sizeof(buf));
    sprintf(buf, s_Movie_Fmt, menu);
    alt = 0;
    /* Dos vídeos concretos y los que empiezan por el segundo prefijo van con marco. */
    if (StrCmpNoCase(s_Movie_MedalMoh, buf) == 0 || StrCmpNoCase(s_MovieEnter_Item1, buf) == 0) {
        alt = 1;
    }
    if (alt) {
        ok = 1;
    } else {
        buf[9] = 0;
        if (StrCmpNoCase(s_MovieEnter_Item2, buf) == 0) {
            ok = 1;
        }
    }
    /* El marco: sus cuatro imágenes se cargan solo para subirlas a la VRAM (la textura se libera enseguida), y
       Movie_DrawBorder lo dibuja en cada cuadro. */
    if (ok) {
        Rsc *rsc;
        s32 i;
        MovieBorderNames names = s_MovieEnter_Str1;

        g_MovieFrameCb = (void *) Movie_DrawBorder;
        rsc = Rsc_Load(s_MovieEnter_Str2, 0, 1);
        for (i = 0; i < 4; i++) {
            memset(&img, 0, sizeof(img));
            sprintf(img.name, s_Movie_Fmt, names.name[i]);
            img.isSub = 0;
            img.altRsc = 0;
            img.semi = 0;
            MenuImage_Load(&img, rsc, 0);
            TexList_Free(img.tex);
            img.tex = 0;
        }
    } else {
        g_MovieFrameCb = 0;
    }
    Movie_SetBuffers(g_FileBuffer, g_FileBuffer + 0x40000);
}

/* Pantalla de vídeo. Salida de la pantalla: vuelve al modo de dibujo de la shell (Gfx_SetMode), la deja lista para
   volver a entrar y libera g_pMovieFrame, siempre NULL (solo Shell_Init lo escribe, a 0). */
void MovieMenu_OnLeave(Menu *menu) {
    Gfx_SetMode(2, 1, 0, 0, 0);
    menu->enterPending = 1;
    menu->leavePending = 0;
    Mem_Free(g_pMovieFrame);
}

/* Pantalla de vídeo. Destructor de la pantalla: libera sus datos (menu->data). */
void MovieMenu_OnDestroy(Menu *menu) {
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieEnter_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieEnter_Item2);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieEnter_Str1);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieEnter_Str2);

extern char s_MovieCmd_Item1[];
extern char s_MovieCmd_Item2[];
extern char s_MovieCmd_Item3[];
extern char s_MovieCmd_TitleId[];
extern char s_MovieCmd_PmEvalId[];
extern char s_MovieCmd_PostMisId[];

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_Item2);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_Item3);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_TitleId);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_PmEvalId);
INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieCmd_PostMisId);

/* Pantalla de vídeo. Corre una vez, tras el vídeo (no hay OnInput: el mando lo lee Movie_PollSkip): restaura el
   volumen del CD y elige la pantalla siguiente. */
void MovieMenu_OnCommand(Menu *menu) {
    s32 f;

    menu->leavePending = 1;
    menu->commandOn = 0;
    menu->inputOn = 0;
    /* Acabado el vídeo, se restaura el volumen del CD. Saltado, tres vídeos concretos vuelven al título. */
    SsSetSerialVol(0, g_MovieCdVol[0], g_MovieCdVol[1]);
    f = 0;
    if (g_MovieSkipped != 0) {
        if (StrCmpNoCase(menu->name, s_MovieCmd_Item1) == 0 || StrCmpNoCase(menu->name, s_MovieCmd_Item2) == 0 ||
            StrCmpNoCase(menu->name, s_MovieCmd_Item3) == 0) {
            f = 1;
        }
        if (f != 0) {
            SetCurMenu(FindMenuByName(s_MovieCmd_TitleId));
            return;
        }
    }
    /* El destino según de dónde se vino: al título, a la evaluación, al fin de misión o a otro vídeo; si no, al
       enlace de la pantalla. */
    if ((u8) Movie_HasBriefItem(menu) != 0) {
        if (g_MovieFromTitle != 0) {
            SetCurMenu(FindMenuByName(s_MovieCmd_TitleId));
            g_MovieFromTitle = 0;
            return;
        }
    } else if ((u8) Movie_HasGalleryItem(menu) != 0) {
        if (g_MovieAfterMission != 0) {
            SetCurMenu(FindMenuByName(s_MovieCmd_PmEvalId));
            g_MovieAfterMission = 0;
            return;
        }
    } else if (g_MovieReturn == 2) {
        if (g_MovieFromGallery == 0) {
            SetCurMenu(FindMenuByName(s_MovieCmd_PostMisId));
            return;
        }
    } else if (g_MovieReturn == 1) {
        if (g_MovieFromGallery == 0) {
            SetCurMenu(FindMenuByName(s_MovieCmd_PostMisId));
            return;
        }
    } else if (g_MovieReturn == 3) {
        SetCurMenu(FindMenuByName(s_MovieEnter_Item1));
        g_MovieReturn = 2;
        return;
    }
    g_pCurMenu = menu->cur->link;
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieHasBriefItem_Fmt);

extern char s_MovieHasBriefItem_Fmt[];

/* Dice si el menú tiene algún elemento m_i_b1 a m_i_b8. */
s32 Movie_HasBriefItem(Menu *menu) {
    char buf[0x10];
    s32 i = 0;

    WHILE(i < 8) {
        sprintf(buf, s_MovieHasBriefItem_Fmt, i + 1);
        if (FindItemByName(menu, buf) != NULL) {
            return 1;
        }
        i++;
    }
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/movie_menu", s_MovieHasGalleryItem_Fmt);

extern char s_MovieHasGalleryItem_Fmt[];

/* Dice si el menú tiene algún elemento m_i_g1 a m_i_g8. */
s32 Movie_HasGalleryItem(Menu *menu) {
    char buf[0x10];
    s32 i = 0;

    WHILE(i < 8) {
        sprintf(buf, s_MovieHasGalleryItem_Fmt, i + 1);
        if (FindItemByName(menu, buf) != NULL) {
            return 1;
        }
        i++;
    }
    return 0;
}

/* Pantalla de vídeo. Reproduce el vídeo entero de una vez (Menu_DrawBackdrop), con Movie_PollSkip para saltarlo. */
void MovieMenu_OnDraw(void *menu) {
    MovieParams s;
    s32 sfxVolume;

    s.screenW = 0x140;
    s.frameW = 0x140;
    s.frameH = 0xF0;
    s.pollCb = Movie_PollSkip;
    s.rgb24 = 0;
    s.x = 0;
    s.y = 0;
    s.lastFrame = 0x7FFFFFFF; /* lo pisa Menu_DrawBackdrop con el de la pantalla */
    s.vlcSize = 0x20400;
    s.keep = 0;
    s.keepX = 0x200;
    s.keepY = 0;
    /* El volumen del vídeo, el de efectos × 32 (127 como mucho), no llega a usarse: Movie_Init lo pisa con
       g_MovieVolume, que se pone a 127 aquí abajo. En mono, el audio del CD se mezcla en mono. */
    sfxVolume = g_GameOpts.sfxVolume;
    s.volume = sfxVolume << 5;
    if (s.volume >= 0x80) {
        s.volume = 0x7F;
    }
    Menu_SetMovieParams(menu, (s32) &s);
    if (g_GameOpts.sfxStatus == 1) {
        Snd_SetCdMix(0x7F, 1);
    } else {
        Snd_SetCdMix(0x7F, 0);
    }
    g_MovieVolume = 0x7F;
    Menu_DrawBackdrop(menu);
}

/* Copia las cuatro piezas del marco de VRAM alrededor del vídeo. */
void Movie_DrawBorder(s16 *pos) {
    RECT r;

    setRECT(&r, 0x200, 0, 0x140, 0x27);
    MoveImage(&r, pos[0], pos[1]);
    DrawSync(0);
    r.y = 0xD0;
    r.x = 0x200;
    setWH(&r, 0x140, 0x20);
    MoveImage(&r, pos[0], (s16) (pos[1] + 0xD0));
    DrawSync(0);
    setRECT(&r, 0x200, 0x27, 0x31, 0xA9);
    MoveImage(&r, pos[0], (s16) (pos[1] + 0x27));
    DrawSync(0);
    setRECT(&r, 0x313, 0x27, 0x2D, 0xA9);
    MoveImage(&r, (s16) (pos[0] + 0x113), (s16) (pos[1] + 0x27));
}

/* Lee el mando durante el vídeo. Devuelve 2 si se pide saltarlo (START, que además marca g_MovieSkipped, o triángulo,
   cruz, cuadrado o círculo) y 1 si se sigue. */
s32 Movie_PollSkip(void) {
    s32 skip;
    s32 bits;

    Pad_Update();
    if PadHit(BTN_START) {
        g_MovieSkipped = 1;
        return 2;
    }
    /* Los otros botones también lo saltan, pero sin marcar g_MovieSkipped. */
    skip = 0;
    if (PadHit(BTN_TRIANGLE) || PadHit(BTN_CROSS) || PadHit(BTN_SQUARE) || PadHit(BTN_CIRCLE)) {
        skip = 1;
    }
    bits = 2;
    if (skip == 0) {
        bits = 1;
    }
    return bits;
}

ASM_PAD(1);
