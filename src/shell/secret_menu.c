/* Pantalla de trucos. */
#include "game.h"

void SecretMenu_OnEnter(Menu *menu);
void SecretMenu_OnLeave(Menu *menu);
void SecretMenu_OnDestroy(Menu *menu);
void Secret_ShowUnlocked(Menu *menu);
void SecretMenu_OnCommand(Menu *menu, s32 cmd);
void SecretMenu_OnDraw(Menu *menu);
s32 SecretMenu_OnInput(Menu *menu);

extern char s_SecretScript[];
extern char s_SecretId[];

INCLUDE_RODATA("asm/shell/nonmatchings/secret_menu", s_SecretScript);
INCLUDE_RODATA("asm/shell/nonmatchings/secret_menu", s_SecretId);

/* Crea la pantalla de trucos. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 SecretMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_SecretScript);
    menu = FindMenuByName(s_SecretId);
    menu->onEnter = SecretMenu_OnEnter;
    menu->onLeave = SecretMenu_OnLeave;
    menu->onDraw = SecretMenu_OnDraw;
    menu->onCommand = SecretMenu_OnCommand;
    menu->onInput = SecretMenu_OnInput;
    menu->onDestroy = SecretMenu_OnDestroy;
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

extern char s_SecretRsc[];

/* Pantalla de trucos. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void SecretMenu_OnEnter(Menu *menu) {
    LeaveData *data2;

    data2 = menu->data;
    Screen_Enter(&data2->hdr, s_SecretRsc);
    data2->leaving = 0;
    Secret_ShowUnlocked(menu);
}

/* Pantalla de trucos. Salida de la pantalla. Libera los recursos cargados. */
void SecretMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de trucos. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void SecretMenu_OnDestroy(Menu *menu) {
    SecretMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Muestra solo los trucos abiertos (bit en GameOpts.cheats; los demás, ocultos y deshabilitados), cada uno con su
   opción de encendido o apagado según GameOpts.cheatsOn, y pone el cursor en el primero que se puede elegir. */
void Secret_ShowUnlocked(Menu *menu) {
    MenuItem *item = menu->first;

    WHILE(item != NULL) {
        s32 m;

        m = g_GameOpts.cheats;
        m &= 1 << item->id;
        if (m != 0) {
            item->hidden = 0;
            item->disabled = 0;
            m = g_GameOpts.cheatsOn;
            m &= 1 << item->id;
            if (m != 0) {
                item->option = (FindOption(item, 1));
            } else {
                item->option = (FindOption(item, 0));
            }
        } else {
            item->hidden = 1;
            item->disabled = 1;
        }
        item = item->next;
    }
    /* De atrás adelante, para quedarse con el primero que se puede elegir. */
    for (item = menu->last; item != NULL; item = item->prev) {
        if (item->disabled == 0) {
            menu->cur = item;
        }
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/secret_menu", s_SecretRsc);

extern char s_SecretCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/secret_menu", s_SecretCmd_TitleId);

/* Pone el truco del elemento elegido según su opción y suena (sí o no en el truco 1; el de cambio de opción en los
 * demás). */
static inline void Cheat_SetFromOption(Menu *menu, LeaveData *data) {
    MenuItem *item;

    item = menu->cur;
    /* El truco 1 tiene su propio sonido de sí o no; los demás, el de cambio de opción. */
    if (item->id == 1) {
        if (item->option->index == 1) {
            PlaySfx(&data->hdr, 0x12);
        } else {
            PlaySfx(&data->hdr, 0x13);
        }
    } else {
        PlaySfx(&data->hdr, 0xD);
    }
    item = menu->cur;
    if (item->option->index == 1) {
        GameOpts *opts;

        opts = &g_GameOpts;
        opts->cheatsOn |= 1 << item->id;
    } else {
        GameOpts *opts;

        opts = &g_GameOpts;
        opts->cheatsOn &= ~(1 << item->id);
    }
}

/* Pantalla de trucos. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT), cambiar la opción
   de la fila (CMD_RIGHT) o salir (CMD_LEAVE); al acabar el fundido de salida, sigue el enlace de la fila. Las ramas de
   CMD_LEFT y CMD_EXIT no se alcanzan: OnInput no las devuelve, así que `leaving` (la de CMD_EXIT, que llevaría al
   título) nunca vale 1. */
void SecretMenu_OnCommand(Menu *menu, s32 cmd) {
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->leaving != 0) {
            SetCurMenu(FindMenuByName(s_SecretCmd_TitleId));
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
    /* Cambiar un truco abierto lo aplica al momento. */
    if (cmd == CMD_RIGHT && menu->cur->disabled == 0) {
        Right(menu->cur);
        Cheat_SetFromOption(menu, data);
    }
    if (cmd == CMD_LEFT && menu->cur->disabled == 0) {
        Left(menu->cur);
        Cheat_SetFromOption(menu, data);
    }
}

/* Pantalla de trucos. Dibujo de la pantalla en cada fotograma. */
void SecretMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de trucos. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 SecretMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (Any(BTN_START, BTN_CROSS)) {
        return CMD_RIGHT;
    }
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CMD_LEAVE;
    }
    if (Any4(BTN_UP, BTN_STICK_UP, BTN_LEFT, BTN_STICK_LEFT)) {
        if (menu->cur->disabled == 0) {
            PlaySfx(data, SFX_MOVE);
        }
        return CMD_PREV;
    }
    if (Any4(BTN_DOWN, BTN_STICK_DOWN, BTN_RIGHT, BTN_STICK_RIGHT)) {
        if (menu->cur->disabled == 0) {
            PlaySfx(data, SFX_MOVE);
        }
        return CMD_NEXT;
    }
    return 0;
}
