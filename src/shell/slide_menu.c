/* Pantalla de diapositivas. */
#include "game.h"

void SlideMenu_OnEnter(Menu *menu);
void SlideMenu_OnLeave(Menu *menu);
void SlideMenu_OnDestroy(Menu *menu);
void SlideMenu_OnCommand(Menu *menu, s32 cmd);
void SlideMenu_OnDraw(Menu *menu);
s32 SlideMenu_OnInput(Menu *menu);

extern char s_SlideScript[];
extern char s_SlideId[];

INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideScript);
INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideId);

/* Crea la pantalla de diapositivas. Lee su guion .sst, instala sus manejadores y reserva sus datos; serie y diapositiva
   1 (g_SlideSet, g_SlideIndex). A diferencia de casi todas, no pone sonido en las pistas de sus actores (sin
   Menu_SetSoundFn). */
s32 SlideMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_SlideScript);
    menu = FindMenuByName(s_SlideId);
    menu->onEnter = SlideMenu_OnEnter;
    menu->onLeave = SlideMenu_OnLeave;
    menu->onDraw = SlideMenu_OnDraw;
    menu->onCommand = SlideMenu_OnCommand;
    menu->onInput = SlideMenu_OnInput;
    menu->onDestroy = SlideMenu_OnDestroy;
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x1C);
    if (data == NULL) {
        return -1;
    }
    g_SlideSet = 1;
    data->menu = menu;
    g_SlideIndex = 1;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideEnter_Fmt1);
INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideEnter_Fmt2);
INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideEnter_Fmt3);
INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideEnter_Fmt4);

extern char s_SlideEnter_Fmt1[];
extern char s_SlideEnter_Fmt2[];
extern char s_SlideEnter_Fmt3[];
extern char s_SlideEnter_Fmt4[];

/* Pantalla de diapositivas. Entrada en la pantalla: pone a las imágenes 0, 2 y 1 del fondo las TIM l, r y s de la
   diapositiva elegida («mslide\m%d\%d\…», g_SlideSet y g_SlideIndex) y carga su .rsc («data\scr3\mslide\m%d\%d.rsc»). */
void SlideMenu_OnEnter(Menu *menu) {
    char buf[0x40];
    char nm[0x40];
    MenuImage *img;
    SlideData *data = menu->data;

    sprintf(buf, s_SlideEnter_Fmt1, g_SlideSet, g_SlideIndex);
    img = (FindOption(menu->backdrop, 0));
    sprintf(nm, s_SlideEnter_Fmt2, g_SlideSet, g_SlideIndex);
    strcpy(img->name, nm);
    img = (FindOption(menu->backdrop, 2));
    sprintf(nm, s_SlideEnter_Fmt3, g_SlideSet, g_SlideIndex);
    strcpy(img->name, nm);
    img = (FindOption(menu->backdrop, 1));
    sprintf(nm, s_SlideEnter_Fmt4, g_SlideSet, g_SlideIndex);
    strcpy(img->name, nm);
    Screen_Enter(&data->hdr, buf);
    data->leaving = 0;
}

/* Pantalla de diapositivas. Salida de la pantalla. Libera los recursos cargados. */
void SlideMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de diapositivas. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void SlideMenu_OnDestroy(Menu *menu) {
    SlideMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/slide_menu", s_SlideCmd_GalleryId);

extern char s_SlideCmd_GalleryId[];

/* Pantalla de diapositivas. Atiende la orden que devolvió OnInput: aceptar (CMD_LEAVE), diapositiva siguiente; volver (CMD_PREV), sale a la galería. */
void SlideMenu_OnCommand(Menu *menu, s32 cmd) {
    SlideData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        /* Pasada la décima diapositiva (o al salir), vuelta a la galería desde la primera. */
        if (data->leaving != 0 || g_SlideIndex >= 0xB) {

            SetCurMenu(FindMenuByName(s_SlideCmd_GalleryId));
            g_SlideIndex = 1;
            return;
        }
        g_pCurMenu = menu->cur->link;
        return;
    }
    if (cmd == CMD_LEAVE) {
        g_SlideIndex++;
    } else if (cmd == CMD_PREV) {
        data->leaving = 1;
    } else {
        return;
    }
    Fade_StartOut();
}

/* Pantalla de diapositivas. Dibujo de la pantalla en cada fotograma. */
void SlideMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de diapositivas. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 SlideMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        s32 ok = 0;

        if (PadHit(BTN_START) || PadHit(BTN_CROSS)) {
            ok = 1;
        }
        if (ok) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_LEAVE;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_PREV;
        }
    }
    return 0;
}
