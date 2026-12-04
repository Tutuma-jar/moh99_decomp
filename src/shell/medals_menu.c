/* Pantalla de medallas. */
#include "game.h"

void MedalsMenu_OnEnter(Menu *menu);
void MedalsMenu_OnLeave(Menu *menu);
void MedalsMenu_OnDestroy(Menu *menu);
void MedalsMenu_OnCommand(Menu *menu, s32 cmd);
void MedalsMenu_OnDraw(Menu *menu);
s32 MedalsMenu_OnInput(Menu *menu);

extern char s_MedalsScript[];
extern char s_MedalsId[];

INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsScript);
INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsId);

/* Crea la pantalla de medallas. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 MedalsMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_MedalsScript);
    menu = FindMenuByName(s_MedalsId);
    menu->onEnter = MedalsMenu_OnEnter;
    menu->onLeave = MedalsMenu_OnLeave;
    menu->onDraw = MedalsMenu_OnDraw;
    menu->onCommand = MedalsMenu_OnCommand;
    menu->onInput = MedalsMenu_OnInput;
    menu->onDestroy = MedalsMenu_OnDestroy;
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

extern char s_MedalsRsc[];
extern char s_MedalsEnter_Item1[];
extern char s_MedalsEnter_Item2[];

INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsRsc);
INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsEnter_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsEnter_Item2);

/* Pantalla de medallas. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void MedalsMenu_OnEnter(Menu *menu) {
    MenuItem *item;
    s32 i;
    s32 bit;
    s32 medals;
    u8 *data = menu->data;

    Screen_Enter((ScreenData *) data, s_MedalsRsc);
    data[0x14] = 0;
    i = 0;
    bit = 1;
    /* Una fila por medalla ganada (11; el bit 6, de la misión que no existe, se salta). */
    WHILE(i < 11) {
        if (i == 6) {
            bit <<= 1;
        }
        item = FindItemById(menu, i);
        if (!(g_GameOpts.medals & bit)) {
            item->disabled = 1;
            item->hidden = 1;
        } else {
            item->disabled = 0;
            item->hidden = 0;
        }
        i++;
        bit <<= 1;
    }
    medals = g_GameOpts.medals;
    /* Bronce, plata y Medal of Honor se sustituyen: con la última se ocultan las otras dos, con la de plata la de
       bronce. El cursor, en la primera visible. */
    if (medals & MEDAL_MOH) {
        item = FindItemByName(menu, s_MedalsEnter_Item1);
        item->disabled = 1;
        item->hidden = 1;
        item = FindItemByName(menu, s_MedalsEnter_Item2);
        item->disabled = 1;
        item->hidden = 1;
    } else if (medals & MEDAL_SILVER) {
        item = FindItemByName(menu, s_MedalsEnter_Item1);
        item->disabled = 1;
        item->hidden = 1;
    }
    for (item = menu->first; item != NULL; item = item->next) {
        if (item->disabled == 0) {
            break;
        }
    }
    if (item == NULL) {
        menu->cur = menu->first;
    } else {
        menu->cur = item;
    }
}

/* Pantalla de medallas. Salida de la pantalla. Libera los recursos cargados. */
void MedalsMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de medallas. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void MedalsMenu_OnDestroy(Menu *menu) {
    MedalsMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_MedalsCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/medals_menu", s_MedalsCmd_TitleId);

/* Pantalla de medallas. Atiende la orden que devolvió OnInput (aceptar o volver, que salen con el fundido, y mover el cursor). */
void MedalsMenu_OnCommand(Menu *menu, s32 cmd) {
    u8 *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data[0x14] != 0) {

            SetCurMenu(FindMenuByName(s_MedalsCmd_TitleId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_EXIT) {
        data[0x14] = 1;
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

/* Pantalla de medallas. Dibujo de la pantalla en cada fotograma. */
void MedalsMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de medallas. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 MedalsMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        if (Any(BTN_START, BTN_CROSS)) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_LEAVE;
        }
        if (PadHit(BTN_TRIANGLE)) {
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
    }
    return 0;
}

ASM_PAD(1);
