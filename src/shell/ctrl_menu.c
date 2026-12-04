/* Pantalla de opciones de mando. */
#include "game.h"

void CtrlMenu_OnEnter(Menu *menu);
void CtrlMenu_OnLeave(Menu *menu);
void CtrlMenu_OnDestroy(Menu *menu);
void CtrlMenu_OnCommand(Menu *menu, s32 cmd);
void Ctrl_EnableItems(Menu *menu);
void CtrlMenu_OnDraw(Menu *menu);
s32 CtrlMenu_OnInput(Menu *menu);

extern char s_CtrlScript[];
s32 Ctrl_BindItems(Menu *menu);
extern char s_CtrlId[];

INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlScript);
INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlId);

/* Crea la pantalla de opciones de mando. Lee su guion .sst, instala sus manejadores y reserva sus datos, y enlaza sus
   elementos con las opciones del jugador (Ctrl_BindItems). */
s32 CtrlMenu_Create(void) {
    char *name;
    Menu *menu;
    ScreenData *data;

    Menu_ParseRsc(s_CtrlScript);
    menu = NULL;
    name = s_CtrlId;
    menu = FindMenuByName(name);
    menu->onEnter = CtrlMenu_OnEnter;
    menu->onLeave = CtrlMenu_OnLeave;
    menu->onDraw = CtrlMenu_OnDraw;
    menu->onCommand = CtrlMenu_OnCommand;
    menu->onInput = CtrlMenu_OnInput;
    menu->onDestroy = CtrlMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(ScreenData));
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    Ctrl_BindItems(menu);
    return 0;
}

extern char s_CtrlRsc[];

INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlRsc);

/* Pantalla de opciones de mando. Entrada en la pantalla: enlaza los elementos con las opciones (Ctrl_BindItems), carga
   sus recursos y toma como jugador en edición (g_CurPlayer) el que marca el elemento 0 (0 o 1). */
void CtrlMenu_OnEnter(Menu *menu) {
    Ctrl_BindItems(menu);
    Screen_Enter(menu->data, s_CtrlRsc);
    if (FindItemById(menu, 0)->option->index == 0) {
        g_CurPlayer = 0;
        return;
    }
    g_CurPlayer = 1;
}

/* Pantalla de opciones de mando. Salida de la pantalla. Libera los recursos cargados. */
void CtrlMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de opciones de mando. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void CtrlMenu_OnDestroy(Menu *menu) {
    CtrlMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de opciones de mando. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT),
   cambiar la opción (CMD_RIGHT, CMD_LEFT), volver (CTRL_BACK) o salir (CMD_LEAVE). */
void CtrlMenu_OnCommand(Menu *menu, s32 cmd) {
    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        g_pCurMenu = menu->cur->link;
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    /* Volver al principio y releer los valores del jugador. */
    if (cmd == CTRL_BACK) {
        menu->cur = menu->first;
        Ctrl_BindItems(menu);
    /* Subir se salta la primera fila (la del jugador). Bajar desde la 6 o la 7, o desde la 5 con las dos siguientes
       deshabilitadas, avanza dos filas habilitadas en vez de una (Next ya se salta las deshabilitadas). */
    } else if (cmd == CMD_PREV) {
        if (menu != NULL && menu->last != NULL) {
            Prev(menu);
        }
        if (menu->cur->id == 0 && menu != NULL && menu->last != NULL) {
            Prev(menu);
        }
    } else if (cmd == CMD_NEXT) {
        MenuItem *item = menu->cur;
        s32 id = item->id;

        if ((u32) (id - 6) < 2 || (id == 5 && item->next->disabled != 0 && item->next->next->disabled != 0)) {
            if (menu != NULL && menu->first != NULL) {
                Next(menu);
            }
        }
        if (menu != NULL && menu->first != NULL) {
            Next(menu);
        }
    /* Cambiar de jugador (fila 0) vuelve a enlazar las filas a sus opciones. */
    } else if (cmd == CMD_RIGHT) {
        Right(menu->cur);
        if (menu->cur->id == 0) {
            Ctrl_BindItems(menu);
        }
    } else if (cmd == CMD_LEFT) {
        Left(menu->cur);
        if (menu->cur->id == 0) {
            Ctrl_BindItems(menu);
        }
    }
    Ctrl_EnableItems(menu);
}

INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlBindItems_Item1);

extern char s_CtrlBindItems_Item1[];
extern char s_CtrlBindItems_Item2[];
extern char s_CtrlBindItems_Item3[];

/* Enlaza los elementos de la pantalla de opciones de mando (INVERT Y-AXIS, EASY AIM, ZOOM AIM, FAST AIM, esquema y vibración) con las opciones del jugador elegido y sincroniza la selección. */
s32 Ctrl_BindItems(Menu *menu) {
    MenuItem *item;
    MenuItem *configItem;
    MenuItem *player = FindItemById(menu, 0);

    player->pOption = &g_GameOpts.curPlayer;
    item = FindItemByName(menu, s_CtrlBindItems_Item1);
    configItem = FindItemByName(menu, s_CtrlBindItems_Item2);
    if (player->option->index == 0) {
        item->pOption = &g_GameOpts.p1InvertY;
        item = item->next;
        item->pOption = &g_GameOpts.p1AutoAim;
        item = item->next;
        item->pOption = &g_GameOpts.p1ZoomAim;
        item = item->next;
        item->pOption = &g_GameOpts.p1FastAim;
        item = FindItemByName(menu, s_CtrlBindItems_Item3);
        item->pOption = &g_GameOpts.p1Vibration;
        configItem->pOption = &g_GameOpts.p1Config;
        g_CurPlayer = 0;
    } else {
        item->pOption = &g_GameOpts.p2InvertY;
        item = item->next;
        item->pOption = &g_GameOpts.p2AutoAim;
        item = item->next;
        item->pOption = &g_GameOpts.p2ZoomAim;
        item = item->next;
        item->pOption = &g_GameOpts.p2FastAim;
        item = FindItemByName(menu, s_CtrlBindItems_Item3);
        item->pOption = &g_GameOpts.p2Vibration;
        configItem->pOption = &g_GameOpts.p2Config;
        g_CurPlayer = 1;
    }
    return Menu_SyncSelection(menu);
}

INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlBindItems_Item2);
INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlBindItems_Item3);
INCLUDE_RODATA("asm/shell/nonmatchings/ctrl_menu", s_CtrlEnableItems_Item);

extern char s_CtrlEnableItems_Item[];

/* Habilita los elementos de la pantalla de opciones de mando que tienen sentido con el tipo de mando conectado. */
void Ctrl_EnableItems(Menu *menu) {
    u8 a;
    u8 b;
    MenuItem *item;
    MenuImage *option;
    MenuImage *p5;
    MenuImage *p6;

    /* Qué filas tienen sentido según el mando conectado: el tipo 1 oculta las de vibración y el 2 la otra; con mando
       digital o sin mando conocido, las dos. */
    switch (g_PadType[g_CurPlayer]) {
    case PADTYPE_ANALOG:
        a = 1;
        b = 0;
        break;
    case PADTYPE_DUALSHOCK:
        a = 0;
        b = 1;
        break;
    case PADTYPE_DIGITAL:
    default:
        a = 1;
        b = 1;
        break;
    }
    item = FindItemByName(menu, s_CtrlBindItems_Item2);
    item->label->hidden = 0;
    p6 = FindOption(menu->backdrop, 6);
    item = (MenuItem *) FindOption(menu->backdrop, 7); /* una MenuImage en la variable de los elementos */
    p6->hidden = 1;
    ((MenuImage *) item)->hidden = 1;
    item = FindItemByName(menu, s_CtrlEnableItems_Item);
    item->hidden = b;
    item->disabled = b;
    item = FindItemByName(menu, s_CtrlBindItems_Item3);
    item->hidden = a;
    item->disabled = a;
    FindOption(menu->backdrop, 3)->hidden = (a && b) ? 0 : 1;
    /* La imagen de vibración encendida o apagada, solo con el DualShock. Si el cursor quedó en una fila
       deshabilitada, sube. */
    option = FindOption(menu->backdrop, 4);
    p5 = FindOption(menu->backdrop, 5);
    if (a) {
        option->hidden = 1;
        p5->hidden = 1;
    } else if (g_CurPlayer == 0) {
        if (g_GameOpts.p1Vibration == 1) {
            option->hidden = 0;
            p5->hidden = 1;
        } else {
            option->hidden = 1;
            p5->hidden = 0;
        }
    } else if (g_GameOpts.p2Vibration == 1) {
        option->hidden = 0;
        p5->hidden = 1;
    } else {
        option->hidden = 1;
        p5->hidden = 0;
    }
    if (menu->cur->disabled != 0 && menu != NULL && menu->last != NULL) {
        Prev(menu);
    }
}

/* Pantalla de opciones de mando. Dibujo de la pantalla en cada fotograma. */
void CtrlMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de opciones de mando. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 CtrlMenu_OnInput(Menu *menu) {
    MenuItem *item;
    ScreenData *data = menu->data;
    s32 b = 0;

    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Opción 0, elegir jugador: X en el mando de ese jugador (conectado) pasa a sus opciones; izquierda y derecha
       cambian de jugador. */
    if (menu->cur->id == 0) {
        s32 f = 0;
        s32 a = PadHit(BTN2_CROSS);

        if (a != 0 || (b = PadHit(BTN1_CROSS)) != 0) {
            f = 1;
        }
        if (f != 0) {
            if (menu->cur->option->index == 0 && g_PadBuf0[0] == 0 && b != 0) {
                PlaySfx(data, 0xD);
                return CMD_NEXT;
            }
            if (menu->cur->option->index == 1 && g_PadBuf1[0] == 0 && a != 0) {
                PlaySfx(data, 0xD);
                return CMD_NEXT;
            }
            PlaySfx(data, SFX_DENIED);
            return 0;
        }
        if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
            PlaySfx(data, 0xD);
            return CMD_LEFT;
        }
        if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
            PlaySfx(data, 0xD);
            return CMD_RIGHT;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
        return 0;
    }
    /* El resto, con el mando del jugador elegido: moverse, volver, aceptar en las opciones 1 y 6 (la 6, calibrar,
       solo con mando analógico) y cambiar el valor de las demás con X. */
    if (g_CurPlayer == 0) {
        if (Any(BTN1_LEFT, BTN1_STICK_LEFT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_PREV;
        }
        if (Any(BTN1_RIGHT, BTN1_STICK_RIGHT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_NEXT;
        }
        if (PadHit(BTN1_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CTRL_BACK;
        }
        item = menu->cur;
        if (item->id == 1 || item->id == 6) {
            if (!PadHit(BTN1_CROSS)) {
                return 0;
            }
            if (menu->cur->id == 6) {
                if (g_PadType[g_CurPlayer] != PADTYPE_ANALOG) {
                    PlaySfx(data, SFX_BACK);
                    return 0;
                }
                PlaySfx(data, SFX_ACCEPT);
                return CMD_LEAVE;
            }
            PlaySfx(data, 0xD);
            return CMD_LEAVE;
        }
        if (PadHit(BTN1_CROSS)) {
            PlaySfx(data, 0xB);
            return CMD_RIGHT;
        }
        return 0;
    }
    if (Any(BTN2_LEFT, BTN2_STICK_LEFT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN2_RIGHT, BTN2_STICK_RIGHT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    if (PadHit(BTN2_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CTRL_BACK;
    }
    item = menu->cur;
    if (item->id == 1 || item->id == 6) {
        if (!PadHit(BTN2_CROSS)) {
            return 0;
        }
        if (menu->cur->id == 6 && g_PadType[g_CurPlayer] != PADTYPE_ANALOG) {
            PlaySfx(data, SFX_BACK);
            return 0;
        }
        PlaySfx(data, SFX_ACCEPT);
        return CMD_LEAVE;
    }
    if (PadHit(BTN2_CROSS)) {
        PlaySfx(data, 0xB);
        return CMD_RIGHT;
    }
    return 0;
}

ASM_PAD(1);
