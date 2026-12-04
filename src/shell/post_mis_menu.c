/* Pantalla de fin de misión. */
#include "game.h"

void PostMisMenu_OnEnter(Menu *menu);
void PostMisMenu_OnLeave(Menu *menu);
void PostMisMenu_OnDestroy(Menu *menu);
void PostMisMenu_OnCommand(Menu *menu, s32 cmd);
void PostMisMenu_OnDraw(Menu *menu);
s32 PostMisMenu_OnInput(Menu *menu);
extern s32 g_PostMisCmd;
extern u8 g_PostMisLast;

extern char s_PostMisScript[];
extern char s_PostMisId[];

INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisScript);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisId);

/* Crea la pantalla de fin de misión. Lee su guion .sst, instala sus manejadores y reserva sus datos; g_SaveFromMission
   a 0. */
s32 PostMisMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_PostMisScript);
    menu = FindMenuByName(s_PostMisId);
    menu->onEnter = PostMisMenu_OnEnter;
    menu->onLeave = PostMisMenu_OnLeave;
    menu->onDraw = PostMisMenu_OnDraw;
    menu->onCommand = PostMisMenu_OnCommand;
    menu->onInput = PostMisMenu_OnInput;
    menu->onDestroy = PostMisMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    g_SaveFromMission = 0;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

void PostMis_Setup(Menu *menu, u8 asking, s32 prompt);
extern char s_PostMisRsc[];

INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisRsc);

/* Pantalla de fin de misión. Entrada en la pantalla: carga sus recursos, borra g_SaveFromMission, apunta en
   g_PostMisLast si el nivel jugado era el último de su misión y elige las opciones sin pregunta abierta (PostMis_Setup). */
void PostMisMenu_OnEnter(Menu *menu) {
    LeaveData *data;

    data = menu->data;
    Screen_Enter(&data->hdr, s_PostMisRsc);
    data->leaving = 0;
    g_SaveFromMission = 0;
    g_PostMisLast = (g_LaunchLevel + 1) >= g_Missions[g_LaunchMission].levelCount;
    PostMis_Setup(menu, 0, 0);
}

/* Pantalla de fin de misión. Salida de la pantalla. Libera los recursos cargados. */
void PostMisMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de fin de misión. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void PostMisMenu_OnDestroy(Menu *menu) {
    PostMisMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Habilita y muestra, o deshabilita y oculta, un elemento. */
void PostMis_EnableItem(Menu *unused, MenuItem *item, s32 enable) {
    s8 off = (enable & 0xFF) == 0;

    item->disabled = off;
    item->hidden = off;
}

extern char s_PostMis_Save[];
extern char s_PostMis_Continue[];
extern char s_PostMis_Replay[];
extern char s_PostMis_WarRoom[];
extern char s_PostMis_ContYesNo[];
extern char s_PostMis_ExitYesNo[];

INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_Save);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_Continue);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_Replay);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_WarRoom);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_ContYesNo);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMis_ExitYesNo);

/* Decide qué opciones ofrece la pantalla de fin de misión (guardar, continuar, repetir, sala de guerra) y coloca el cursor. */
void PostMis_Setup(Menu *menu, u8 asking, s32 prompt) {
    MenuImage *img;
    MenuItem *p;
    MenuItem *c;
    MenuItem *q;
    s32 hideAsk;
    s32 i = 3;

    /* Los rótulos de las opciones (dos imágenes por opción), ocultos mientras se pregunta: guardar solo con progreso
       sin guardar, continuar solo con el nivel superado y si no es el último, repetir salvo superado y ya guardado. */
    WHILE(i < 11) {
        img = FindOption(menu->backdrop, i);
        img->hidden = asking;
        if (i == 3 || i == 7) {
            if (g_UnsavedProgress == 0) {
                img->hidden = 1;
            }
        } else if (i == 4 || i == 8) {
            if (g_LevelResult.complete == 0 || g_PostMisLast != 0) {
                img->hidden = 1;
            }
        } else if (i == 5 || i == 9) {
            if (g_LevelResult.complete != 0 && g_SaveDone != 0) {
                img->hidden = 1;
            }
        }
        i++;
    }
    /* Las imágenes de las preguntas, solo mientras se pregunta. */
    i = 11;
    hideAsk = asking == 0;
    WHILE(i < 14) {
        img = FindOption(menu->backdrop, i);
        img->hidden = hideAsk;
        i++;
    }
    /* Las cuatro opciones, habilitadas con las mismas condiciones que sus rótulos. */
    p = FindItemByName(menu, s_PostMis_Save);
    PostMis_EnableItem(menu, p, asking == 0);
    if (g_UnsavedProgress == 0) {
        PostMis_EnableItem(menu, p, 0);
    }
    p = FindItemByName(menu, s_PostMis_Continue);
    PostMis_EnableItem(menu, p, asking == 0);
    if (g_LevelResult.complete == 0 || g_PostMisLast != 0) {
        PostMis_EnableItem(menu, p, 0);
    }
    p = FindItemByName(menu, s_PostMis_Replay);
    PostMis_EnableItem(menu, p, asking == 0);
    if (g_LevelResult.complete != 0 && g_SaveDone != 0) {
        PostMis_EnableItem(menu, p, 0);
    }
    p = FindItemByName(menu, s_PostMis_WarRoom);
    PostMis_EnableItem(menu, p, asking == 0);
    c = FindItemByName(menu, s_PostMis_ContYesNo);
    q = FindItemByName(menu, s_PostMis_ExitYesNo);
    /* Sin pregunta, el cursor vuelve a la opción que la abrió o a la primera habilitada; con ella, solo su fila
       sí/no (la de salir, con el «no» marcado). */
    if (prompt == 0) {
        PostMis_EnableItem(menu, c, 0);
        PostMis_EnableItem(menu, q, 0);
        if (menu->cur->id == 4) {
            menu->cur = (FindItemByName(menu, s_PostMis_Continue));
        } else if (menu->cur->id == 5) {
            menu->cur = (FindItemByName(menu, s_PostMis_WarRoom));
        } else {
            /* `img` recorre aquí los MenuItem. */
            for (img = (MenuImage *) menu->last; img != NULL; img = (MenuImage *) ((MenuItem *) img)->prev) {
                if (((MenuItem *) img)->disabled == 0) {
                    menu->cur = (MenuItem *) img;
                }
            }
        }
    } else if (prompt == 2) {
        PostMis_EnableItem(menu, c, 1);
        PostMis_EnableItem(menu, q, 0);
        menu->cur = c;
    } else {
        PostMis_EnableItem(menu, c, 0);
        PostMis_EnableItem(menu, q, 1);
        menu->cur = q;
        menu->cur->option = (FindOption(q, 1));
    }
}

extern char s_PostMisCmd_Fmt[];
extern char s_PostMisCmd_BriefId[];
extern char s_PostMisCmd_TitleId[];
extern char s_PostMisCmd_PNameId[];

INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisCmd_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisCmd_BriefId);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisCmd_TitleId);
INCLUDE_RODATA("asm/shell/nonmatchings/post_mis_menu", s_PostMisCmd_PNameId);

/* Pantalla de fin de misión. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT), cambiar la
   opción de la fila (POSTMIS_LEFT, POSTMIS_RIGHT), continuar, repetir, volver o abandonar (POSTMIS_CONTINUE,
   POSTMIS_REPLAY, POSTMIS_BACK, POSTMIS_QUIT), la pregunta de salir (POSTMIS_ASK_EXIT) o guardar (CMD_LEAVE, la fila
   0: a la pantalla de guardar, antes a la del nombre si no lo hay). La rama
   de POSTMIS_ASK_CONT no se alcanza: OnInput no la devuelve. */
void PostMisMenu_OnCommand(Menu *menu, s32 cmd) {
    char buf[0x40];

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        /* Acabado el fundido: repetir (con el vídeo de la misión si es su primer nivel), continuar al siguiente o
           salir al título, apuntando antes el resultado si no se guardó; guardar pasa por pedir el nombre si aún no
           lo tiene. */
        switch (g_PostMisCmd) {
        case POSTMIS_REPLAY:
            if (g_LevelResult.complete != 0) {
                Progress_Update(0);
            }
            if (g_LaunchLevel == 0) {
                sprintf(buf, s_PostMisCmd_Fmt, g_LaunchMission + 1);
                SetCurMenu(FindMenuByName(buf));
                g_MovieFromTitle = 0;
            } else {
                SetCurMenu(FindMenuByName(s_PostMisCmd_BriefId));
            }
            Game_SetLaunch(LAUNCH_MISSION);
            return;
        case POSTMIS_CONTINUE:
            if (g_SaveDone == 0) {
                Progress_Update(1);
            }
            Game_SetLaunch(LAUNCH_MISSION);
            SetCurMenu(FindMenuByName(s_PostMisCmd_BriefId));
            break;
        case POSTMIS_QUIT:
            if (g_SaveDone == 0 && g_LevelResult.complete != 0) {
                Progress_Update(1);
            }
            SetCurMenu(FindMenuByName(s_PostMisCmd_TitleId));
            break;
        case CMD_LEAVE:
            g_SaveFromMission = 1;
            if (g_PlayerNamed == 0) {
                SetCurMenu(FindMenuByName(s_PostMisCmd_PNameId));
            } else {
                g_pCurMenu = menu->cur->link;
            }
            break;
        default:
            return;
        }
        return;
    }
    /* Las órdenes que salen se apuntan y abren el fundido; las preguntas rehacen la pantalla. */
    if (cmd == CMD_LEAVE) {
        g_PostMisCmd = cmd;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    if (cmd == POSTMIS_ASK_CONT) {
        PostMis_Setup(menu, 1, 2);
    }
    if (cmd == POSTMIS_ASK_EXIT) {
        PostMis_Setup(menu, 1, 1);
    }
    if (cmd == POSTMIS_REPLAY || cmd == POSTMIS_CONTINUE) {
        g_PostMisCmd = cmd;
        Fade_StartOut();
        return;
    }
    if (cmd == POSTMIS_BACK) {
        PostMis_Setup(menu, 0, 0);
    }
    if (cmd == POSTMIS_QUIT) {
        g_PostMisCmd = cmd;
        Fade_StartOut();
        return;
    }
    if (cmd == POSTMIS_RIGHT) {
        Right(menu->cur);
    }
    if (cmd == POSTMIS_LEFT) {
        Left(menu->cur);
    }
}

/* Pantalla de fin de misión. Dibujo de la pantalla en cada fotograma. */
void PostMisMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de fin de misión. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 PostMisMenu_OnInput(Menu *menu) {
    s32 v;
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Aceptar según la fila: guardar, continuar, repetir, salir (preguntando si hay algo sin guardar) o las
       respuestas de las dos preguntas. */
    if (Any(BTN_START, BTN_CROSS)) {
        MenuItem *sel = menu->cur;

        v = sel->id;
        if (v == 0) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_LEAVE;
        }
        if (v == 1) {
            PlaySfx(data, SFX_ACCEPT);
            return POSTMIS_CONTINUE;
        }
        if (v == 2) {
            PlaySfx(data, SFX_ACCEPT);
            return POSTMIS_REPLAY;
        }
        if (v == 3) {
            PlaySfx(data, SFX_ACCEPT);
            if (g_UnsavedProgress != 0) {
                return POSTMIS_ASK_EXIT;
            }
            return POSTMIS_QUIT;
        }
        if (v == 4) {
            if (sel->option->index == 0) {
                PlaySfx(data, SFX_ACCEPT);
                return POSTMIS_CONTINUE;
            }
            PlaySfx(data, SFX_BACK);
            return POSTMIS_BACK;
        }
        if (sel->option->index != 0) {
            PlaySfx(data, SFX_BACK);
            return POSTMIS_BACK;
        }
        PlaySfx(data, SFX_ACCEPT);
        return POSTMIS_QUIT;
    }
    /* Triángulo solo sirve en las preguntas (filas 4 y 5), donde las flechas cambian la respuesta. Nunca devuelve POSTMIS_ASK_CONT: la pregunta de continuar no se abre. */
    if (PadHit(BTN_TRIANGLE)) {
        v = menu->cur->id;
        if (v == 4) {
            PlaySfx(data, SFX_BACK);
            return POSTMIS_BACK;
        }
        if (v == 5) {
            PlaySfx(data, SFX_BACK);
            return POSTMIS_BACK;
        }
    }
    if (Any4(BTN_LEFT, BTN_STICK_LEFT, BTN_UP, BTN_STICK_UP)) {
        PlaySfx(data, SFX_MOVE);
        if ((u32) (menu->cur->id - 4) < 2) {
            return POSTMIS_LEFT;
        }
        return CMD_PREV;
    }
    if (Any4(BTN_RIGHT, BTN_STICK_RIGHT, BTN_DOWN, BTN_STICK_DOWN)) {
        PlaySfx(data, SFX_MOVE);
        if ((u32) (menu->cur->id - 4) < 2) {
            return POSTMIS_RIGHT;
        }
        return CMD_NEXT;
    }
    return 0;
}
