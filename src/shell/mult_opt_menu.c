/* Pantalla de opciones multijugador. */
#include "game.h"

void MultOptMenu_OnEnter(Menu *menu);
void MultOpt_EnableStages(Menu *menu);
void MultOptMenu_OnLeave(Menu *menu);
void MultOptMenu_OnDestroy(Menu *menu);
void MultOptMenu_OnCommand(Menu *menu, s32 cmd);
void MultOptMenu_OnDraw(Menu *menu);
s32 MultOptMenu_OnInput(Menu *menu);
extern s32 g_MultLimit;
extern s32 g_MultWeapons;

/* 1 si se acaba de pulsar cualquiera de los seis. */
static inline s32 Any6(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    s32 r;

    r = 0;
    if (PadHit(a) || PadHit(b) || PadHit(c) || PadHit(d) || PadHit(e) || PadHit(f)) {
        r = 1;
    }
    return r;
}

extern char s_MultOptScript[];
extern char s_MultOptId[];

INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOptScript);
INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOptId);

extern char s_MultOpt_Item1[];
extern char s_MultOpt_Item2[];
extern char s_MultOpt_Item3[];

/* Crea la pantalla de opciones multijugador. Lee su guion .sst, instala sus manejadores y reserva sus datos, y liga la
   opción de sus tres filas (pOption) a g_MultLimit, g_MultWeapons y g_MultStage. */
s32 MultOptMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_MultOptScript);
    menu = FindMenuByName(s_MultOptId);
    menu->onEnter = MultOptMenu_OnEnter;
    menu->onLeave = MultOptMenu_OnLeave;
    menu->onDraw = MultOptMenu_OnDraw;
    menu->onCommand = MultOptMenu_OnCommand;
    menu->onInput = MultOptMenu_OnInput;
    menu->onDestroy = MultOptMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    (FindItemByName(menu, s_MultOpt_Item1))->pOption = &g_MultLimit;
    (FindItemByName(menu, s_MultOpt_Item2))->pOption = &g_MultWeapons;
    (FindItemByName(menu, s_MultOpt_Item3))->pOption = &g_MultStage;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOpt_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOpt_Item2);
INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOpt_Item3);
INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOptRsc);

extern char s_MultOptRsc[];

/* Pantalla de opciones multijugador. Entrada en la pantalla: carga sus recursos, marca en sus elementos el tipo de
   partida, el escenario y las armas guardados (g_MultLimit, g_MultStage, g_MultWeapons) y habilita los escenarios
   abiertos (MultOpt_EnableStages). */
void MultOptMenu_OnEnter(Menu *menu) {
    MenuItem *item;
    u8 *data = menu->data;

    Screen_Enter((ScreenData *) data, s_MultOptRsc);
    data[0x14] = 0;
    item = FindItemByName(menu, s_MultOpt_Item1);
    item->option = (FindOption(item, g_MultLimit));
    item = FindItemByName(menu, s_MultOpt_Item3);
    item->option = (FindOption(item, g_MultStage));
    item = FindItemByName(menu, s_MultOpt_Item2);
    item->option = (FindOption(item, g_MultWeapons));
    MultOpt_EnableStages(menu);
}

/* Deja elegibles solo los escenarios multijugador abiertos (GameOpts.mpStages) y corrige el que estuviera elegido. */
void MultOpt_EnableStages(Menu *menu) {
    MenuImage *img;
    s32 i = 0;
    MenuItem *item = FindItemByName(menu, s_MultOpt_Item3);

    for (img = item->firstOption; img != NULL; img = img->next) {
        if ((g_GameOpts.mpStages) & (1 << i)) {
            img->disabled = 0;
            img->hidden = 0;
        } else {
            img->disabled = 1;
            img->hidden = 1;
        }
        i++;
    }
    /* Va del último al primero y se queda con el último que ve: el primer escenario abierto. */
    if (item->option->disabled == 1) {
        for (img = item->lastOption; img != NULL; img = img->prev) {
            if (img->disabled == 0) {
                item->option = img;
            }
        }
    }
}

/* Pantalla de opciones multijugador. Salida de la pantalla. Libera los recursos cargados. */
void MultOptMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de opciones multijugador. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void MultOptMenu_OnDestroy(Menu *menu) {
    MultOptMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_MultOptCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/mult_opt_menu", s_MultOptCmd_TitleId);

/* Pantalla de opciones multijugador. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT),
   cambiar la opción de la fila (CMD_RIGHT) o salir (CMD_LEAVE); al acabar el fundido de salida, sigue el enlace de
   la fila. Las ramas de CMD_LEFT y CMD_EXIT no se alcanzan: OnInput no las devuelve, así que `leaving` (la de
   CMD_EXIT, que llevaría al título) nunca vale 1. */
void MultOptMenu_OnCommand(Menu *menu, s32 cmd) {
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->leaving != 0) {

            SetCurMenu(FindMenuByName(s_MultOptCmd_TitleId));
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
    if (cmd == CMD_RIGHT) {
        Right(menu->cur);
    }
    if (cmd == CMD_LEFT) {
        Left(menu->cur);
    }
    /* Al cambiar una opción (CMD_RIGHT, CMD_LEFT), un efecto según la fila y, en la del tipo de partida (la 0),
       según sea por tiempo (opciones 0 a 4) o por victorias (5 a 7). */
    if ((u32) (cmd - 5) < 2) {
        MenuItem *item = menu->cur;

        if (item->id == 1) {
            PlaySfx(&data->hdr, 0x2E);
        } else if (item->id == 2) {
            PlaySfx(&data->hdr, 0x2C);
        } else if (item->option->index < 5) {
            PlaySfx(&data->hdr, 0x2D);
        } else {
            PlaySfx(&data->hdr, 0x2B);
        }
    }
}

/* Pantalla de opciones multijugador. Dibujo de la pantalla en cada fotograma. */
void MultOptMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de opciones multijugador. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 MultOptMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CMD_LEAVE;
    }
    if (Any(BTN1_LEFT, BTN1_STICK_LEFT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN1_RIGHT, BTN1_STICK_RIGHT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    if (Any(BTN1_CROSS, BTN1_START)) {
        return CMD_RIGHT;
    }
    if (Any6(BTN2_CROSS, BTN2_LEFT, BTN2_STICK_LEFT, BTN2_RIGHT, BTN2_STICK_RIGHT, BTN2_START)) {
        PlaySfx(data, SFX_DENIED);
    }
    return 0;
}

ASM_PAD(1);
