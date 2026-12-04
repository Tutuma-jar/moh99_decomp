/* Pantalla de nombre del jugador. */
#include "game.h"

void PNameMenu_OnEnter(Menu *menu);
void PNameMenu_OnDestroy(Menu *menu);
void PNameMenu_OnCommand(Menu *menu, s32 cmd);
void PName_PressKey(Menu *menu);
void PNameMenu_OnDraw(Menu *menu);
s32 PNameMenu_OnInput(Menu *menu);
extern s32 g_PNameLen;
extern u8 g_PNameText[];
extern u8 g_PNameLeaving;

extern char s_PNameScript[];
void PNameMenu_OnLeave(Menu *menu);
extern char s_PNameId[];

INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameScript);
INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameId);

/* Crea la pantalla de nombre del jugador. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 PNameMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_PNameScript);
    menu = FindMenuByName(s_PNameId);
    menu->onEnter = PNameMenu_OnEnter;
    menu->onLeave = PNameMenu_OnLeave;
    menu->onDraw = PNameMenu_OnDraw;
    menu->onCommand = PNameMenu_OnCommand;
    menu->onInput = PNameMenu_OnInput;
    menu->onDestroy = PNameMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(ScreenData));
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameRsc);

extern char s_PNameRsc[];

/* Pantalla de nombre del jugador. Entrada en la pantalla: carga sus recursos y vacía el nombre tecleado (g_PNameText,
   g_PNameLen). */
void PNameMenu_OnEnter(Menu *menu) {
    s32 i;
    u8 *p;

    Screen_Enter(menu->data, s_PNameRsc);
    i = 10;
    p = g_PNameText + i;
    g_PNameLen = 0;
    for (; i >= 0; p--) {
        *p = 0;
        i--;
    }
    g_PNameLeaving = 0;
}

extern char s_PNameLeave_Item[];

/* Pantalla de nombre del jugador. Salida de la pantalla: quita la textura de las letras tecleadas (las imágenes de
   «m_letters_dummy») y libera los recursos cargados. */
void PNameMenu_OnLeave(Menu *menu) {
    MenuImage *img;
    MenuItem *item;

    item = FindItemByName(menu, s_PNameLeave_Item);
    for (img = item->firstOption; img != NULL; img = img->next) {
        img->tex = NULL;
    }
    Screen_Leave(menu->data);
}

/* Pantalla de nombre del jugador. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void PNameMenu_OnDestroy(Menu *menu) {
    PNameMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameLeave_Item);

extern char s_PNameCmd_PostMisId[];
extern char s_PNameCmd_WarId[];

INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameCmd_PostMisId);
INCLUDE_RODATA("asm/shell/nonmatchings/pname_menu", s_PNameCmd_WarId);

/* Pantalla de nombre del jugador. Atiende la orden que devolvió OnInput: mover el cursor por el teclado (CMD_UP,
   CMD_DOWN, CMD_LEFT, CMD_RIGHT), pulsar la tecla (CMD_PRESS) o salir con triángulo (PNAME_ACCEPT). */
void PNameMenu_OnCommand(Menu *menu, s32 cmd) {
    s32 i;

    if (g_Fade.done == 0) {
        return;
    }
    /* Salido con triángulo (g_PNameLeaving), se vuelve sin nombre al fin de misión o a la sala de guerra; aceptado el
       nombre con su tecla, a la pantalla enlazada. */
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_PNameLeaving != 0) {
            if (g_SaveFromMission != 0) {
                SetCurMenu(FindMenuByName(s_PNameCmd_PostMisId));
                g_SaveFromMission = 0;
                return;
            }
            SetCurMenu(FindMenuByName(s_PNameCmd_WarId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    if (cmd == PNAME_ACCEPT) {
        g_PNameLeaving = 1;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_RIGHT) {
        Right(menu->cur);
    }
    if (cmd == CMD_LEFT) {
        Left(menu->cur);
    }
    /* El teclado es una rejilla de 9 por fila en una lista de opciones: bajar y subir avanzan o retroceden 9 (10
       donde la fila de abajo tiene una tecla más). */
    if (cmd == CMD_DOWN) {
        if (menu->cur->option->next == NULL) {
            i = 0;
            WHILE(i < 9) {
                Right(menu->cur);
                i++;
            }
        } else {
            i = 0;
            WHILE(i < 9) {
                Right(menu->cur);
                i++;
            }
            if (menu->cur->option->index < 9) {
                Right(menu->cur);
            } else if (menu->cur->option->next == NULL) {
                Right(menu->cur);
            }
        }
    }
    if (cmd == CMD_PRESS) {
        PName_PressKey(menu);
    }
    if (cmd == CMD_UP) {
        if (menu->cur->option->next == NULL) {
            i = 0;
            WHILE(i < 9) {
                Left(menu->cur);
                i++;
            }
            Left(menu->cur);
        } else {
            if (menu->cur->option->index < 9) {
                Left(menu->cur);
            }
            i = 0;
            WHILE(i < 9) {
                Left(menu->cur);
                i++;
            }
        }
    }
}

/* Atiende la tecla elegida al escribir el nombre del jugador (borrar, letra o aceptar). Aceptar con al menos una letra
   cierra la pantalla: el fundido de salida lleva a PNameMenu_OnCommand a la pantalla enlazada. */
void PName_PressKey(Menu *menu) {
    MenuImage *s;
    s32 c;
    MenuImage *option;
    MenuImage *cur = menu->cur->option;
    s32 index = cur->index;

    /* Como en Enigma_PressKey: borrar, aceptar (con al menos una letra, el nombre pasa a GameOpts, g_PlayerNamed a 1
       y fundido de salida, Fade_StartOut) o escribir una letra (como mucho 10). */
    if (index == 0x12) {
        if (g_PNameLen < 9 || g_PNameText[g_PNameLen] == 0) {
            s32 t = 0;

            if (g_PNameLen > 0) {
                t = g_PNameLen - 1;
            }
            g_PNameLen = t;
        }
        g_PNameText[g_PNameLen] = 0;
        option = FindOption((FindItemByName(menu, s_PNameLeave_Item)), g_PNameLen);
        option->tex = 0;
        return;
    }
    if (index == 0x1B) {
        if (g_PNameText[0] != 0) {
            g_PlayerNamed = 1;
            strcpy(g_GameOpts.name, g_PNameText);
            Fade_StartOut();
        }
        return;
    }
    {
        MenuItem *item = menu->backdrop;

        c = cur->w;
        g_PNameText[g_PNameLen] = c;
        s = item->firstOption;
    }
    WHILE(s != NULL) {
        if (s->h == 0x309 && s->w == c) {
            option = FindOption((FindItemByName(menu, s_PNameLeave_Item)), g_PNameLen);
            option->tex = s->tex;
            break;
        }
        s = s->next;
    }
    g_PNameLen++;
    if (g_PNameLen >= 10) {
        g_PNameLen = 9;
    }
}

/* Pantalla de nombre del jugador. Dibujo de la pantalla en cada fotograma. */
void PNameMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de nombre del jugador. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 PNameMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        if (PadHit(BTN_CROSS)) {
            s32 k = menu->cur->option->index;

            if (k == 0x12) {
                PlaySfx(data, 0x11);
            } else if (k == 0x1B) {
                PlaySfx(data, 0x18);
            } else {
                PlaySfx(data, 0xF);
            }
            return CMD_PRESS;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_ACCEPT);
            return PNAME_ACCEPT;
        }
        if (Any(BTN_UP, BTN_STICK_UP)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_UP;
        }
        if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_DOWN;
        }
        if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_LEFT;
        }
        if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_RIGHT;
        }
    }
    return 0;
}
