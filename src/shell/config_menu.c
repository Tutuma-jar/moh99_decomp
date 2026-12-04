/* Pantalla de esquema de mando. */
#include "game.h"

void ConfigMenu_OnEnter(Menu *menu);
void ConfigMenu_OnLeave(Menu *menu);
void ConfigMenu_OnDestroy(Menu *menu);
void ConfigMenu_OnCommand(Menu *menu, s32 cmd);
void ConfigMenu_OnDraw(Menu *menu);
s32 ConfigMenu_OnInput(Menu *menu);

INCLUDE_RODATA("asm/shell/nonmatchings/config_menu", s_ConfigScript);
INCLUDE_RODATA("asm/shell/nonmatchings/config_menu", s_ConfigId);

extern char s_ConfigScript[];
extern char s_ConfigId[];

/* Crea la pantalla de esquema de mando. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 ConfigMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_ConfigScript);
    menu = FindMenuByName(s_ConfigId);
    menu->onEnter = ConfigMenu_OnEnter;
    menu->onLeave = ConfigMenu_OnLeave;
    menu->onDraw = ConfigMenu_OnDraw;
    menu->onCommand = ConfigMenu_OnCommand;
    menu->onInput = ConfigMenu_OnInput;
    menu->onDestroy = ConfigMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x1C);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/config_menu", s_ConfigRsc);

extern char s_ConfigRsc[];

/* Pantalla de esquema de mando. Entrada en la pantalla: enlaza la selección con la disposición de botones del jugador en
   edición (GameOpts.p1Config o p2Config, por GameOpts.curPlayer), guarda la que había (`config`, para restaurarla) y
   carga sus recursos. */
void ConfigMenu_OnEnter(Menu *menu) {
    GameOpts *opts;
    s32 *q;
    ConfigData *data;

    data = menu->data;
    opts = &g_GameOpts;
    if (opts->curPlayer == 0) {
        q = &opts->p1Config;
        menu->pSel = q;
        data->pConfig = q;
        data->config = opts->p1Config;
    } else {
        q = &opts->p2Config;
        menu->pSel = q;
        data->pConfig = q;
        data->config = opts->p2Config;
    }
    Screen_Enter(&data->hdr, s_ConfigRsc);
}

/* Pantalla de esquema de mando. Salida de la pantalla. Libera los recursos cargados. */
void ConfigMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de esquema de mando. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void ConfigMenu_OnDestroy(Menu *menu) {
    ConfigMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de esquema de mando. Atiende la orden que devolvió OnInput: aceptar (CMD_LEAVE) o volver (CONFIG_KEEP, que
   restaura la disposición de al entrar) salen con el fundido, y al acabar este sigue el enlace del elemento; CMD_PREV y
   CMD_NEXT mueven el cursor. */
void ConfigMenu_OnCommand(Menu *menu, s32 cmd) {
    ConfigData *data = menu->data;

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
    if (cmd == CONFIG_KEEP) {
        *data->pConfig = data->config;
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

/* Pantalla de esquema de mando. Dibujo de la pantalla en cada fotograma. */
void ConfigMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de esquema de mando. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 ConfigMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        /* Solo el mando del jugador que se configura: aceptar guarda, triángulo deja el esquema como estaba y las
           flechas lo cambian. */
        if (g_CurPlayer == 0) {
            if (Any(BTN1_START, BTN1_CROSS)) {
                PlaySfx(data, SFX_ACCEPT);
                return CMD_LEAVE;
            }
            if (PadHit(BTN1_TRIANGLE)) {
                PlaySfx(data, SFX_BACK);
                return CONFIG_KEEP;
            }
            if (Any(BTN1_LEFT, BTN1_STICK_LEFT)) {
                PlaySfx(data, 0x1F);
                return CMD_PREV;
            }
            if (Any(BTN1_RIGHT, BTN1_STICK_RIGHT)) {
                PlaySfx(data, 0x1F);
                return CMD_NEXT;
            }
        } else {
            if (Any(BTN2_START, BTN2_CROSS)) {
                PlaySfx(data, SFX_ACCEPT);
                return CMD_LEAVE;
            }
            if (PadHit(BTN2_TRIANGLE)) {
                PlaySfx(data, SFX_BACK);
                return CONFIG_KEEP;
            }
            if (Any(BTN2_LEFT, BTN2_STICK_LEFT)) {
                PlaySfx(data, 0x1F);
                return CMD_PREV;
            }
            if (Any(BTN2_RIGHT, BTN2_STICK_RIGHT)) {
                PlaySfx(data, 0x1F);
                return CMD_NEXT;
            }
        }
    }
    return 0;
}
