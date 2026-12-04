/* Pantalla de la sala de guerra. */
#include "game.h"

void WarMenu_OnEnter(Menu *menu);
void WarMenu_OnLeave(Menu *menu);
void WarMenu_OnDestroy(Menu *menu);
void War_ShowPrompt(Menu *menu, s32 show, s32 markNo);
void WarMenu_OnCommand(Menu *menu, s32 cmd);
void WarMenu_OnDraw(Menu *menu);
s32 WarMenu_OnInput(Menu *menu);
extern s32 g_WarPrompt;
extern u8 g_WarAskNew;

extern char s_WarScript[];
extern char s_WarId[];

INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarScript);
INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarId);

/* Crea la pantalla de la sala de guerra. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 WarMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_WarScript);
    menu = FindMenuByName(s_WarId);
    menu->onEnter = WarMenu_OnEnter;
    menu->onLeave = WarMenu_OnLeave;
    menu->onDraw = WarMenu_OnDraw;
    menu->onCommand = WarMenu_OnCommand;
    menu->onInput = WarMenu_OnInput;
    menu->onDestroy = WarMenu_OnDestroy;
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

extern char s_WarRsc[];

/* Pantalla de la sala de guerra. Entrada en la pantalla: carga sus recursos y deja cerrada la pregunta de partida
   nueva (g_WarAskNew a 0, el no marcado en g_WarPrompt, sus imágenes ocultas con War_ShowPrompt). */
void WarMenu_OnEnter(Menu *menu) {
    LeaveData *data2;

    data2 = menu->data;
    Screen_Enter(&data2->hdr, s_WarRsc);
    data2->leaving = 0;
    g_WarAskNew = 0;
    g_WarPrompt = 4;
    War_ShowPrompt(menu, 0, 1);
}

/* Pantalla de la sala de guerra. Salida de la pantalla. Libera los recursos cargados. */
void WarMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de la sala de guerra. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void WarMenu_OnDestroy(Menu *menu) {
    WarMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Muestra u oculta la pregunta de partida nueva de la sala de guerra (imágenes 3 a 5 del fondo): con `markNo`, la 4
 * (el no marcado); si no, la 5 (el sí). */
void War_ShowPrompt(Menu *menu, s32 show, s32 markNo) {
    MenuImage *option = FindOption(menu->backdrop, 3);
    MenuImage *b = FindOption(menu->backdrop, 4);
    MenuImage *c = FindOption(menu->backdrop, 5);

    if (show & 0xFF) {
        option->hidden = 0;
        if (markNo & 0xFF) {
            b->hidden = 0;
            c->hidden = 1;
        } else {
            b->hidden = 1;
            c->hidden = 0;
        }
    } else {
        option->hidden = 1;
        b->hidden = 1;
        c->hidden = 1;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarRsc);

extern char s_WarCmd_TitleId[];
extern char s_WarCmd_Fmt[];
extern char s_WarCmd_PNameId[];

INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarCmd_TitleId);
INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarCmd_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/war_menu", s_WarCmd_PNameId);

/* Pantalla de la sala de guerra. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT),
   aceptar (CMD_LEAVE), salir con triángulo (CMD_EXIT) y la pregunta de partida nueva (WAR_ASK_NEW la abre,
   WAR_TOGGLE cambia entre sí y no, WAR_CANCEL_NEW y WAR_CONFIRM_NEW la cierran). Las ramas de CMD_RIGHT y CMD_LEFT
   no se alcanzan: OnInput no las devuelve. */
void WarMenu_OnCommand(Menu *menu, s32 cmd) {
    char buf[0x10];
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        /* Acabado el fundido: al título, o a la opción elegida; la 5.ª empieza una partida nueva desde el vídeo de
           la primera misión, y la 4.ª pide antes el nombre si no lo hay. */
        if (data->leaving != 0) {
            SetCurMenu(FindMenuByName(s_WarCmd_TitleId));
        } else {
            MenuItem *item = menu->cur;

            if (item->id == 4) {
                Opts_NewGame();
                Game_SetLaunch(LAUNCH_MISSION);
                sprintf(buf, s_WarCmd_Fmt, g_GameOpts.curMission + 1);
                SetCurMenu(FindMenuByName(buf));
                g_MovieFromTitle = 0;
                return;
            }
            if (item->id == 3 && g_PlayerNamed == 0) {
                SetCurMenu(FindMenuByName(s_WarCmd_PNameId));
            } else {
                g_pCurMenu = item->link;
            }
        }
        return;
    }
    /* La pregunta de partida nueva (hay progreso sin guardar): abrirla, cerrarla, cambiar entre sí (5) y no (4), o
       aceptar el sí, que sale con la opción 5.ª. */
    if (cmd == WAR_ASK_NEW) {
        g_WarPrompt = 4;
        War_ShowPrompt(menu, 1, 1);
    }
    if (cmd == WAR_CANCEL_NEW) {
        g_WarAskNew = 0;
        g_WarPrompt = 4;
        War_ShowPrompt(menu, 0, 1);
    }
    if (cmd == WAR_TOGGLE) {
        if (g_WarPrompt == 4) {
            g_WarPrompt = 5;
            War_ShowPrompt(menu, 1, 0);
        } else {
            g_WarPrompt = 4;
            War_ShowPrompt(menu, 1, 1);
        }
    }
    if (cmd == WAR_CONFIRM_NEW) {
        g_WarPrompt = 4;
        War_ShowPrompt(menu, 0, 1);
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_EXIT) {
        data->leaving = 1;
        Fade_StartOut();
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
    if (cmd == CMD_LEFT) {
        Left(menu->cur);
    }
}

/* Pantalla de la sala de guerra. Dibujo de la pantalla en cada fotograma. */
void WarMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de la sala de guerra. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 WarMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;
    s32 b = 0;

    if (g_InputEnabled != 0) {
        s32 ok;
        s32 a;

        /* Con la pregunta abierta: triángulo es no, las flechas cambian y aceptar empieza la partida nueva solo con
           el sí. */
        if (g_WarAskNew != 0) {
            if (PadHit(BTN_TRIANGLE)) {
                PlaySfx(data, SFX_BACK);
                return WAR_CANCEL_NEW;
            }
            if (Any4(BTN_LEFT, BTN_STICK_LEFT, BTN_RIGHT, BTN_STICK_RIGHT)) {
                PlaySfx(data, SFX_MOVE);
                return WAR_TOGGLE;
            }
            if (Any4(BTN1_CROSS, BTN1_START, BTN2_CROSS, BTN2_START)) {
                if (g_WarPrompt == 5) {
                    PlaySfx(data, SFX_ACCEPT);
                    return WAR_CONFIRM_NEW;
                }
                PlaySfx(data, SFX_BACK);
                return WAR_CANCEL_NEW;
            }
            return 0;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_EXIT;
        }
        ok = 0;
        if ((a = PadHit(BTN1_CROSS)) || (b = PadHit(BTN1_START)) || PadHit(BTN2_CROSS) || PadHit(BTN2_START)) {
            ok = 1;
        }
        /* Aceptar: las cuatro primeras opciones suenan cada una con su efecto (0x1F-0x22); la quinta (partida nueva)
           solo con el mando 1, y si hay progreso sin guardar pregunta antes si se pierde. */
        if (ok) {
            s32 k = menu->cur->id;

            if (k == 0) {
                PlaySfx(data, 0x22);
                return CMD_LEAVE;
            }
            if (k == 1) {
                PlaySfx(data, 0x21);
                return CMD_LEAVE;
            }
            if (k == 2) {
                PlaySfx(data, 0x1F);
                return CMD_LEAVE;
            }
            if (k == 3) {
                PlaySfx(data, 0x20);
                return CMD_LEAVE;
            }
            if (a || b) {
                if (g_UnsavedProgress != 0) {
                    PlaySfx(data, 0x20);
                    g_WarAskNew = 1;
                    return WAR_ASK_NEW;
                }
                PlaySfx(data, SFX_ACCEPT);
                return CMD_LEAVE;
            }
            PlaySfx(data, SFX_DENIED);
            return 0;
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
