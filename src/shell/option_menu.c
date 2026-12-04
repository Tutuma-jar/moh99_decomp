/* Pantalla de opciones. */
#include "game.h"

void OptionMenu_OnEnter(Menu *menu);
void OptionMenu_OnLeave(Menu *menu);
void OptionMenu_OnDestroy(Menu *menu);
void OptionMenu_OnCommand(Menu *menu, s32 cmd);
void OptionMenu_OnDraw(Menu *menu);
s32 OptionMenu_OnInput(Menu *menu);

extern char s_OptionScript[];
extern char s_OptionId[];

INCLUDE_RODATA("asm/shell/nonmatchings/option_menu", s_OptionScript);
INCLUDE_RODATA("asm/shell/nonmatchings/option_menu", s_OptionId);

/* Crea la pantalla de opciones. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 OptionMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_OptionScript);
    menu = FindMenuByName(s_OptionId);
    menu->onEnter = OptionMenu_OnEnter;
    menu->onLeave = OptionMenu_OnLeave;
    menu->onDraw = OptionMenu_OnDraw;
    menu->onCommand = OptionMenu_OnCommand;
    menu->onInput = OptionMenu_OnInput;
    menu->onDestroy = OptionMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/option_menu", s_OptionRsc);
INCLUDE_RODATA("asm/shell/nonmatchings/option_menu", s_OptionEnter_Item);

extern char s_OptionRsc[];
extern char s_OptionEnter_Item[];

/* Pantalla de opciones. Entrada en la pantalla: carga sus recursos y oculta y deshabilita el elemento «m_option_video». */
void OptionMenu_OnEnter(Menu *menu) {
    LeaveData *data;
    MenuItem *item;

    data = menu->data;
    Screen_Enter(&data->hdr, s_OptionRsc);
    data->leaving = 0;
    item = FindItemByName(menu, s_OptionEnter_Item);
    item->disabled = 1;
    item->hidden = 1;
}

/* Pantalla de opciones. Salida de la pantalla. Libera los recursos cargados. */
void OptionMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de opciones. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void OptionMenu_OnDestroy(Menu *menu) {
    OptionMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_OptionCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/option_menu", s_OptionCmd_TitleId);

/* Pantalla de opciones. Atiende la orden que devolvió OnInput: aceptar (CMD_LEAVE, con el sonido 0x15, 0x1F o 0x14
   según el elemento) sale con el fundido al enlace del elemento; CMD_EXIT, al título; CMD_PREV y CMD_NEXT mueven el
   cursor. */
void OptionMenu_OnCommand(Menu *menu, s32 cmd) {
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->leaving != 0) {
            SetCurMenu(FindMenuByName(s_OptionCmd_TitleId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    if (cmd == CMD_LEAVE) {
        if (menu->cur->id == 0) {
            PlaySfx(&data->hdr, 0x15);
        } else if (menu->cur->id == 1) {
            PlaySfx(&data->hdr, 0x1F);
        } else {
            PlaySfx(&data->hdr, 0x14);
        }
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_EXIT) {
        data->leaving = 1;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
}

/* Pantalla de opciones. Dibujo de la pantalla en cada fotograma. */
void OptionMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de opciones. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 OptionMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (Any(BTN_START, BTN_CROSS)) {
        return CMD_LEAVE;
    }
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CMD_EXIT;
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
