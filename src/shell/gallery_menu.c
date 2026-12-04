/* Pantalla de galería. */
#include "game.h"

void GalleryMenu_OnEnter(Menu *menu);
void GalleryMenu_OnLeave(Menu *menu);
void GalleryMenu_OnDestroy(Menu *menu);
void GalleryMenu_OnCommand(Menu *menu, s32 cmd);
void GalleryMenu_OnDraw(Menu *menu);
s32 GalleryMenu_OnInput(Menu *menu);

extern char s_GalleryScript[];
extern char s_GalleryId[];

INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryScript);
INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryId);

/* Crea la pantalla de galería. Lee su guion .sst, instala sus manejadores y reserva sus datos (sin juego de imágenes
   elegido: `set` a -1). */
s32 GalleryMenu_Create(void) {
    Menu *menu = NULL;
    GalleryData *data = NULL;

    Menu_ParseRsc(s_GalleryScript);
    menu = FindMenuByName(s_GalleryId);
    menu->onEnter = GalleryMenu_OnEnter;
    menu->onLeave = GalleryMenu_OnLeave;
    menu->onDraw = GalleryMenu_OnDraw;
    menu->onCommand = GalleryMenu_OnCommand;
    menu->onInput = GalleryMenu_OnInput;
    menu->onDestroy = GalleryMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(GalleryData));
    if (data == NULL) {
        return -1;
    }
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    data->set = -1;
    return 0;
}

/* C a mano desde el asm. */
extern char s_GalleryRsc[];
extern char s_GalleryEnter_Item[];

/* Si el conjunto elegido de la galería sigue cerrado. */
static inline u8 Gallery_IsSetLocked(GalleryData *data) {
    u8 r;

    r = 1;
    if ((u32) data->set < 10) {
        if (data->set == 9 && (g_GameOpts.medals & MEDAL_DWI)) {
            r = 0;
        } else if (data->set == 8 && (g_GameOpts.medals & MEDAL_MOH)) {
            r = 0;
        } else if (data->set == 6 && (g_GameOpts.mis[g_Missions[7].slot].lv[2].open != 0 ||
                                      g_GameOpts.mis[6].done != 0)) {
            r = 0;
        } else if (g_GameOpts.mis[g_Missions[data->set].slot].done != 0) {
            r = 0;
        }
    }
    return r;
}

INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryRsc);

/* Pantalla de galería. Entrada en la pantalla: carga sus recursos, pone el cursor en «m_gallery_i_mission» y, si la
   serie elegida (`set`) está cerrada, elige la primera abierta: la de la misión más baja que lo esté (0 a 7) o, si no
   hay, la de la Medal of Honor (8) o la de DWI (9); -1 si no hay ninguna. */
void GalleryMenu_OnEnter(Menu *menu) {
    s32 k;
    GalleryData *data = menu->data;

    Screen_Enter(&data->hdr, s_GalleryRsc);
    data->exitPending = 0;
    menu->cur = FindItemByName(menu, s_GalleryEnter_Item);
    if (Gallery_IsSetLocked(data)) {
        s32 i;

        data->set = -1;
        if (g_GameOpts.medals & MEDAL_DWI) {
            data->set = 9;
        }
        if (g_GameOpts.medals & MEDAL_MOH) {
            data->set = 8;
        }
        for (i = 7; i >= 0; i--) {
            if (i == 6) {
                k = g_Missions[7].slot;
                if (g_GameOpts.mis[k].lv[2].open != 0 || g_GameOpts.mis[6].done != 0) {
                    data->set = i;
                }
            } else {
                k = g_Missions[i].slot;
                if (g_GameOpts.mis[k].done != 0) {
                    data->set = i;
                }
            }
        }
    }
}

/* Pantalla de galería. Salida de la pantalla. Libera los recursos cargados. */
void GalleryMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de galería. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void GalleryMenu_OnDestroy(Menu *menu) {
    GalleryMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryEnter_Item);

extern char s_GalleryCmd_Title[];
extern char s_GalleryCmd_MovieFmt[];
extern char s_GalleryCmd_MedalMoh[];
extern char s_GalleryCmd_MedalMov[];
extern char s_GalleryCmd_History[];

/* Si el conjunto `n` de la galería está abierto: 0-7, con su misión completa, y 8 y 9, con su medalla (MOH y DWI). El 6
   se abre también con el tercer nivel de la misión del conjunto 7 abierto, y mira `mis[6]` sin pasar por g_Missions. */
static inline s32 Gallery_IsOpen(s32 n) {
    if (n < 8) {
        if (n == 6) {
            s32 slot = g_Missions[7].slot;
            s32 open = g_GameOpts.mis[slot].lv[2].open;

            if (open != 0) {
                return open;
            }
            return g_GameOpts.mis[6].done;
        }
        return g_GameOpts.mis[g_Missions[n].slot].done;
    }
    if (n == 8) {
        return g_GameOpts.medals & MEDAL_MOH;
    }
    return g_GameOpts.medals & MEDAL_DWI;
}

INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryCmd_Title);
INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryCmd_MovieFmt);
INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryCmd_MedalMoh);
INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryCmd_MedalMov);
INCLUDE_RODATA("asm/shell/nonmatchings/gallery_menu", s_GalleryCmd_History);

/* Pantalla de galería. Atiende la orden que devolvió OnInput: entrar o volver, y las flechas, que cambian de grupo
   (GALLERY_PREV_SET, GALLERY_NEXT_SET) o pasan de una entrada del grupo a la otra, vídeo o diapositivas (GALLERY_TOGGLE). */
void GalleryMenu_OnCommand(Menu *menu, s32 cmd) {
    char buf[0x40];
    GalleryData *data = menu->data;
    ScreenData *snd = &data->hdr;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->exitPending != 0) {
            SetCurMenu(FindMenuByName(s_GalleryCmd_Title));
        } else if (menu->cur->id == 1) {
            if (data->set < 8) {
                memset(buf, 0, sizeof(buf));
                sprintf(buf, s_GalleryCmd_MovieFmt, data->set + 1);
                SetCurMenu(FindMenuByName(buf));
            } else {
                if (data->set == 8) {
                    g_MovieReturn = 1;
                    SetCurMenu(FindMenuByName(s_GalleryCmd_MedalMoh));
                } else {
                    g_MovieReturn = 2;
                    SetCurMenu(FindMenuByName(s_GalleryCmd_MedalMov));
                }
                g_MovieFromGallery = 1;
            }
        } else {
            SetCurMenu(menu->cur->link);
        }
        return;
    }
    if (cmd == CMD_EXIT) {
        data->exitPending = 1;
        Fade_StartOut();
        return;
    }
    if (cmd == GALLERY_BACK) {
        menu->cur = (FindItemByName(menu, s_GalleryEnter_Item));
    }
    if (cmd == GALLERY_ENTER) {
        menu->cur = (FindItemByName(menu, s_GalleryCmd_History));
    }
    if (cmd == GALLERY_TOGGLE) {
        if (menu->cur->id == 1) {
            if (menu != NULL && menu->first != NULL) {
                Next(menu);
            }
        } else if (menu != NULL && menu->last != NULL) {
            Prev(menu);
        }
    }
    if (cmd == CMD_LEAVE) {
        if (menu->cur->id != 0) {
            if (menu->cur->id == 2 && (u32) (data->set - 7) < 3) { /* la opción 2 no vale en los conjuntos 7 a 9 */
                PlaySfx(snd, SFX_DENIED);
                return;
            }
            PlaySfx(snd, 0x1A);
            Fade_StartOut();
            return;
        }
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    if (cmd == GALLERY_NEXT_SET) {
        s32 i = 0;

        WHILE(i < 10) {
            data->set++;
            if (data->set >= 10) {
                data->set = 0;
            }
            g_SlideSet = data->set + 1;
            g_SlideIndex = 1;
            if (Gallery_IsOpen(data->set) != 0) {
                return;
            }
            i++;
        }
    }
    if (cmd == GALLERY_PREV_SET) {
        s32 i = 0;

        WHILE(i < 10) {
            data->set--;
            if (data->set < 0) {
                data->set = 9;
            }
            g_SlideSet = data->set + 1;
            g_SlideIndex = 1;
            if (Gallery_IsOpen(data->set) != 0) {
                return;
            }
            i++;
        }
    }
}

/* Pantalla de galería. Dibujo de la pantalla en cada fotograma: de las diez imágenes del fondo desde la 3, solo la de la
   serie elegida (`set` + 3); las imágenes 13 y 14, con vaivén de color (10) solo si el cursor está en el elemento 0 y
   hay serie elegida. */
void GalleryMenu_OnDraw(Menu *menu) {
    GalleryData *data;
    MenuImage *img;
    s32 i;
    MenuItem *list = menu->backdrop;

    data = menu->data;
    img = FindOption(list, 3);
    for (i = 0; i < 10;) {
        if ((data->set != -1) && (img->index == data->set + 3)) {
            img->hidden = 0;
        } else {
            img->hidden = 1;
        }
        i++;
        img = img->next;
    }
    img = FindOption(list, 13);
    if ((menu->cur->id == 0) && (data->set != -1)) {
        img->next->pulse.period = img->pulse.period = 10;
    } else {
        img->next->pulse.period = img->pulse.period = -1;
    }
    Screen_Draw(&data->hdr, 0);
}

/* Pantalla de galería. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 GalleryMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;
    GalleryData *s = (GalleryData *) data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Triángulo: en la fila de grupos sale; en las imágenes, vuelve a los grupos. */
    if (PadHit(BTN_TRIANGLE)) {
        if (menu->cur->id == 0) {
            PlaySfx(data, SFX_BACK);
            return CMD_EXIT;
        }
        PlaySfx(data, SFX_MOVE);
        return GALLERY_BACK;
    }
    /* Con un grupo abierto: aceptar entra en él o, dentro, sale a la imagen; las flechas cambian de grupo o
       pasan de una entrada del grupo a la otra (vídeo o diapositivas). */
    if (Any(BTN_START, BTN_CROSS)) {
        if (s->set != -1) {
            if (menu->cur->id == 0) {
                PlaySfx(data, SFX_MOVE);
                return GALLERY_ENTER;
            }
            return CMD_LEAVE;
        }
    }
    if (Any4(BTN_DOWN, BTN_STICK_DOWN, BTN_RIGHT, BTN_STICK_RIGHT)) {
        if (s->set != -1) {
            PlaySfx(data, SFX_MOVE);
            if (menu->cur->id == 0) {
                return GALLERY_PREV_SET;
            }
            return GALLERY_TOGGLE;
        }
    }
    if (Any4(BTN_UP, BTN_STICK_UP, BTN_LEFT, BTN_STICK_LEFT)) {
        if (s->set != -1) {
            PlaySfx(data, SFX_MOVE);
            if (menu->cur->id == 0) {
                return GALLERY_NEXT_SET;
            }
            return GALLERY_TOGGLE;
        }
        return 0;
    }
    return 0;
}
