/* Pantalla de modo de juego. */
#include "game.h"

void PlayMenu_OnEnter(Menu *menu);
void PlayMenu_OnLeave(Menu *menu);
void PlayMenu_OnDestroy(Menu *menu);
void PlayMenu_OnCommand(Menu *menu, s32 cmd);
void PlayMenu_OnDraw(Menu *menu);
s32 PlayMenu_OnInput(Menu *menu);

extern char s_PlayScript[];
extern char s_PlayId[];

INCLUDE_RODATA("asm/shell/nonmatchings/play_menu", s_PlayScript);
INCLUDE_RODATA("asm/shell/nonmatchings/play_menu", s_PlayId);

/* Crea la pantalla de modo de juego. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 PlayMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_PlayScript);
    menu = FindMenuByName(s_PlayId);
    menu->onEnter = PlayMenu_OnEnter;
    menu->onLeave = PlayMenu_OnLeave;
    menu->onDraw = PlayMenu_OnDraw;
    menu->onCommand = PlayMenu_OnCommand;
    menu->onInput = PlayMenu_OnInput;
    menu->onDestroy = PlayMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x34);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/play_menu", s_PlayRsc);

extern char s_PlayRsc[];

/* Pantalla de modo de juego. Entrada en la pantalla: carga sus recursos, toma las seis imágenes de la animación del fondo
   (desde la 3; `frames`, desde la primera) y oculta las imágenes 9 y 10. */
void PlayMenu_OnEnter(Menu *menu) {
    MenuImage *p;
    MenuImage *option;
    MenuImage *b;
    s32 i;
    PlayData *data = menu->data;

    Screen_Enter(&data->hdr, s_PlayRsc);
    p = FindOption(menu->backdrop, 3);
    data->cur = 0;
    data->timer = 1;
    for (i = 0; i < 6; i++) {
        data->frames[i] = p;
        p = p->next;
    }
    option = FindOption(menu->backdrop, 10);
    b = FindOption(menu->backdrop, 9);
    option->hidden = 1;
    b->hidden = 1;
}

/* Pantalla de modo de juego. Salida de la pantalla. Libera los recursos cargados. */
void PlayMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de modo de juego. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void PlayMenu_OnDestroy(Menu *menu) {
    PlayMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de modo de juego. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT) o salir
   (CMD_LEAVE). Las ramas de CMD_RIGHT y CMD_LEFT no se alcanzan: OnInput no las devuelve. */
void PlayMenu_OnCommand(Menu *menu, s32 cmd) {
    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        /* Acabado el fundido: la primera opción (multijugador) sale de la shell al nivel; las demás, a su pantalla. */
        if (menu->cur->id == 0) {
            g_ShellDone = 1;
            Game_SetLaunch(LAUNCH_MULTI);
            return;
        }
        g_pCurMenu = menu->cur->link;
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    if (cmd == CMD_RIGHT) {
        Right(menu->cur);
    }
    /* Opción anterior: lo mismo que Left, escrito aparte (y no se alcanza: OnInput no devuelve CMD_LEFT). */
    if (cmd == CMD_LEFT) {
        s32 i;
        MenuModel *t;
        MenuItem *item = menu->cur;

        if (item == NULL) {
            return;
        }
        if (item->lastOption != NULL) {
            MenuImage *img = item->option;

            for (i = 0; i < item->optionCount;) {
                img = img->prev;
                if (img == NULL) {
                    img = item->lastOption;
                }
                i++;
                if (img->disabled == 0) {
                    item->option = img;
                    if (item->pOption != NULL) {
                        *item->pOption = img->index;
                    }
                    return;
                }
            }
        }
        if (item->curModel != NULL) {
            t = item->curModel->prev;
            item->curModel = t;
            if (t == NULL) {
                item->curModel = item->lastModel;
            }
        }
        if (item->pModel != NULL) {
            *item->pModel = item->curModel->index;
        }
        if (item->curBox != NULL) {
            t = (void *) item->curBox->prev; /* `t` (MenuModel) hace aquí de MenuBox */
            item->curBox = (MenuBox *) t;
            if (t == NULL) {
                item->curBox = item->lastBox;
            }
        }
    }
}

/* Pantalla de modo de juego. Dibujo de la pantalla en cada fotograma, con la animación del fondo: muestra una de sus seis
   imágenes y pasa a la siguiente cada dos fotogramas. */
void PlayMenu_OnDraw(Menu *menu) {
    s32 i;
    PlayData *data = menu->data;

    if (--data->timer < 0) {
        data->timer = 1;
        if (++data->cur >= 6) {
            data->cur = 0;
        }
    }
    for (i = 0; i < 6; i++) {
        data->frames[i]->hidden = 1;
    }
    data->frames[data->cur]->hidden = 0;
    Screen_Draw(&data->hdr, 0);
}

/* Pantalla de modo de juego. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 PlayMenu_OnInput(Menu *menu) {
    MenuImage *option;
    MenuImage *b;
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Sin los dos mandos conectados, el aviso visible y el multijugador no se acepta. */
    option = FindOption(menu->backdrop, 10);
    b = FindOption(menu->backdrop, 9);
    if (g_PadType[0] == PADTYPE_NONE || g_PadType[1] == PADTYPE_NONE) {
        option->hidden = 0;
        b->hidden = 0;
    } else {
        option->hidden = 1;
        b->hidden = 1;
    }
    if (Any(BTN_START, BTN_CROSS)) {
        if (menu->cur->id == 3) {
            PlaySfx(data, 0x2F);
            return CMD_LEAVE;
        }
        if (menu->cur->id == 0) {
            if (g_PadType[0] == PADTYPE_NONE || g_PadType[1] == PADTYPE_NONE) {
                PlaySfx(data, SFX_DENIED);
                return 0;
            }
            PlaySfx(data, SFX_ACCEPT);
        } else {
            PlaySfx(data, SFX_ACCEPT);
        }
        return CMD_LEAVE;
    }
    /* Triángulo sale por la fila 2 (volver). */
    if (PadHit(BTN_TRIANGLE)) {
        menu->cur = (FindItemById(menu, 2));
        PlaySfx(data, SFX_BACK);
        return CMD_LEAVE;
    }
    if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}

ASM_PAD(1);
