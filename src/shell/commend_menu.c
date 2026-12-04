/* Pantalla de condecoraciones. */
#include "game.h"

void CommendMenu_OnEnter(Menu *menu);
void CommendMenu_OnLeave(Menu *menu);
void CommendMenu_OnDestroy(Menu *menu);
void Commend_ShowPage(Menu *menu);
void Commend_ShowMedals(Menu *unused, MenuItem *group);
void CommendMenu_OnCommand(Menu *menu, s32 cmd);
void CommendMenu_OnDraw(Menu *menu);

extern char s_CommendScript[];
s32 CommendMenu_OnInput(Menu *menu);
extern char s_CommendId[];

INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendScript);
INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendId);

/* Crea la pantalla de condecoraciones. Lee su guion .sst, instala sus manejadores y reserva sus datos; el cursor
   empieza en el segundo elemento. */
s32 CommendMenu_Create(void) {
    char *name;
    Menu *menu;
    ScreenData *data;

    Menu_ParseRsc(s_CommendScript);
    menu = NULL;
    name = s_CommendId;
    menu = FindMenuByName(name);
    menu->onEnter = CommendMenu_OnEnter;
    menu->onLeave = CommendMenu_OnLeave;
    menu->onDraw = CommendMenu_OnDraw;
    menu->onCommand = CommendMenu_OnCommand;
    menu->onInput = CommendMenu_OnInput;
    menu->onDestroy = CommendMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    menu->cur = menu->first->next;
    return 0;
}

extern char s_CommendRsc[];

/* Pantalla de condecoraciones. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void CommendMenu_OnEnter(Menu *menu) {
    LeaveData *data2;

    data2 = menu->data;
    Screen_Enter(&data2->hdr, s_CommendRsc);
    data2->leaving = 0;
    Commend_ShowPage(menu);
}

/* Pantalla de condecoraciones. Salida de la pantalla. Libera los recursos cargados. */
void CommendMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de condecoraciones. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void CommendMenu_OnDestroy(Menu *menu) {
    CommendMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendRsc);
INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendShowPage_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendShowPage_Item2);

extern char s_CommendShowPage_Item1[];
extern char s_CommendShowPage_Item2[];

/* Muestra las medallas de la página elegida (las dos listas de la pantalla de condecoraciones). */
void Commend_ShowPage(Menu *menu) {
    if (menu->cur->id == 0) {
        Commend_ShowMedals(menu, FindItemByName(menu, s_CommendShowPage_Item1));
        return;
    }
    Commend_ShowMedals(menu, FindItemByName(menu, s_CommendShowPage_Item2));
}

/* Muestra de un grupo de 11 medallas las que la partida tiene ganadas. */
void Commend_ShowMedals(Menu *unused, MenuItem *group) {
    s32 i = 0;
    s32 mask = 1;

    WHILE(i < 11) {
        MenuImage *img;

        /* La imagen i usa el bit i de `medals`, salvo desde la 6, que se salta un bit (6 a 10: bits 7 a 11). Las de
           la campaña son grados de una medalla (8 bronce, 9 plata, 10 Medal of Honor): solo se ve la más alta ganada. */
        if (i == 6) {
            mask <<= 1;
        }
        img = FindOption(group, i);
        if (!(g_GameOpts.medals & mask)) {
            img->hidden = 1;
        } else {
            img->hidden = 0;
        }
        i++;
        mask <<= 1;
    }
    if (g_GameOpts.medals & MEDAL_MOH) {
        FindOption(group, 8)->hidden = 1;
        FindOption(group, 9)->hidden = 1;
    } else if (g_GameOpts.medals & MEDAL_SILVER) {
        FindOption(group, 8)->hidden = 1;
    }
}

extern char s_CommendCmd_WarId[];

INCLUDE_RODATA("asm/shell/nonmatchings/commend_menu", s_CommendCmd_WarId);

/* Pantalla de condecoraciones. Atiende la orden que devolvió OnInput (aceptar, volver, mover el cursor). */
void CommendMenu_OnCommand(Menu *menu, s32 cmd) {
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->leaving != 0) {
            SetCurMenu(FindMenuByName(s_CommendCmd_WarId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    /* Aceptar suena distinto en la primera opción; las flechas cambian de condecoración y su página. */
    if (cmd == CMD_LEAVE) {
        if (menu->cur->id == 0) {
            PlaySfx(&data->hdr, SFX_ACCEPT);
        } else {
            PlaySfx(&data->hdr, 0x1F);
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
        if (menu != NULL && menu->last != NULL) {
            Prev(menu);
        }
        Commend_ShowPage(menu);
    }
    if (cmd == CMD_NEXT) {
        if (menu != NULL && menu->first != NULL) {
            Next(menu);
        }
        Commend_ShowPage(menu);
    }
}

/* Pantalla de condecoraciones. Dibujo de la pantalla en cada fotograma. */
void CommendMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de condecoraciones. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 CommendMenu_OnInput(Menu *menu) {
    ScreenData *data;

    data = menu->data;
    if (g_InputEnabled != 0) {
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
    }
    return 0;
}
