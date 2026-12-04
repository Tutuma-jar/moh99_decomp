/* Pantalla de personaje multijugador. */
#include "game.h"

void UniformMenu_OnEnter(Menu *menu);
void Uniform_ShowUnlocked(Menu *unused, MenuItem *item);
void UniformMenu_OnLeave(Menu *menu);
void UniformMenu_OnDestroy(Menu *menu);
void UniformMenu_OnCommand(Menu *menu, s32 cmd);
void UniformMenu_OnDraw(Menu *menu);
s32 UniformMenu_OnInput(Menu *menu);
extern u8 g_UniformLocked1;
extern u8 g_UniformLocked2;
extern void *g_UniformPick1;
extern void *g_UniformPick2;

extern char s_UniformScript[];
extern char s_UniformId[];

INCLUDE_RODATA("asm/shell/nonmatchings/uniform_menu", s_UniformScript);
INCLUDE_RODATA("asm/shell/nonmatchings/uniform_menu", s_UniformId);

/* Crea la pantalla de personaje multijugador. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 UniformMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_UniformScript);
    menu = FindMenuByName(s_UniformId);
    menu->onEnter = UniformMenu_OnEnter;
    menu->onLeave = UniformMenu_OnLeave;
    menu->onDraw = UniformMenu_OnDraw;
    menu->onCommand = UniformMenu_OnCommand;
    menu->onInput = UniformMenu_OnInput;
    menu->onDestroy = UniformMenu_OnDestroy;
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

extern char s_UniformRsc[];

INCLUDE_RODATA("asm/shell/nonmatchings/uniform_menu", s_UniformRsc);

extern char s_UniformEnter_Item1;
extern char s_UniformEnter_Item2;

/* Pantalla de personaje multijugador. Entrada en la pantalla: carga sus recursos; en los elementos de los dos jugadores,
   los dibuja como elegidos (`lit`), da al rótulo un vaivén de color de 10 pasos por tramo, marca el personaje guardado
   (g_MultChar1/2) y deja solo los uniformes abiertos (Uniform_ShowUnlocked); borra las confirmaciones y elecciones
   (g_UniformLocked1/2, g_UniformPick1/2). */
void UniformMenu_OnEnter(Menu *menu) {
    MenuItem *item;

    Screen_Enter(menu->data, s_UniformRsc);
    item = FindItemByName(menu, &s_UniformEnter_Item1);
    item->lit = 1;
    item->label->pulse.period = 10;
    item->option = (FindOption(item, (s32) g_MultChar1));
    Uniform_ShowUnlocked(menu, item);
    item = FindItemByName(menu, &s_UniformEnter_Item2);
    item->lit = 1;
    item->label->pulse.period = 10;
    item->option = (FindOption(item, g_MultChar2));
    Uniform_ShowUnlocked(menu, item);
    g_UniformLocked1 = 0;
    g_UniformLocked2 = 0;
    g_UniformPick1 = NULL;
    g_UniformPick2 = NULL;
}

/* Muestra y habilita solo los uniformes abiertos (bits de GameOpts.unlocked). */
void Uniform_ShowUnlocked(Menu *unused, MenuItem *item) {
    MenuImage *img = item->firstOption;
    s32 i = 0;

    if (img != NULL) {
        GameOpts *opts = &g_GameOpts;
        s32 one = 1;

        for (; img != NULL; i++) {
            if (opts->unlocked & (one << i)) {
                img->disabled = 0;
                img->hidden = 0;
            } else {
                img->disabled = one;
                img->hidden = one;
            }
            img = img->next;
        }
    }
    /* Va del último al primero y se queda con el último que ve: el primer uniforme abierto. */
    if (item->option->disabled == 1) {
        for (img = item->lastOption; img != NULL; img = img->prev) {
            if (img->disabled == 0) {
                item->option = img;
            }
        }
    }
}

/* Pantalla de personaje multijugador. Salida de la pantalla. Libera los recursos cargados. */
void UniformMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de personaje multijugador. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void UniformMenu_OnDestroy(Menu *menu) {
    UniformMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de personaje multijugador. Atiende la orden que devolvió OnInput: volver (CMD_LEAVE), cambiar de
   personaje cada jugador (UNIFORM_RIGHT1/LEFT1, UNIFORM_RIGHT2/LEFT2), fijarlo (UNIFORM_PICK1/2) o soltarlo (UNIFORM_UNDO1/2).
   Con los dos fijados, sale. */
void UniformMenu_OnCommand(Menu *menu, s32 cmd) {
    MenuItem *item;
    ScreenData *data = menu->data;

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
    /* Cada jugador cambia de personaje mientras no lo haya fijado. */
    if (cmd == UNIFORM_RIGHT1 && g_UniformLocked1 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item1);
        Right(item);
        PlaySfx(data, 0x29);
    }
    if (cmd == UNIFORM_LEFT1 && g_UniformLocked1 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item1);
        Left(item);
        PlaySfx(data, 0x29);
    }
    if (cmd == UNIFORM_RIGHT2 && g_UniformLocked2 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item2);
        Right(item);
        PlaySfx(data, 0x29);
    }
    if (cmd == UNIFORM_LEFT2 && g_UniformLocked2 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item2);
        Left(item);
        PlaySfx(data, 0x29);
    }
    /* Fijar el personaje: no el que ya fijó el otro; la etiqueta deja de parpadear. */
    if (cmd == UNIFORM_PICK1 && g_UniformLocked1 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item1);
        if (g_UniformLocked2 != 0 && item->option->index == ((MenuImage *) g_UniformPick2)->index) {
            PlaySfx(data, SFX_DENIED);
            return;
        }
        PlaySfx(data, 0x2A);
        item->lit = 0;
        g_UniformLocked1 = 1;
        item->label->pulse.period = -1;
        g_UniformPick1 = item->option;
    }
    if (cmd == UNIFORM_PICK2 && g_UniformLocked2 == 0) {
        item = FindItemByName(menu, &s_UniformEnter_Item2);
        if (g_UniformLocked1 != 0 && item->option->index == ((MenuImage *) g_UniformPick1)->index) {
            PlaySfx(data, SFX_DENIED);
            return;
        }
        PlaySfx(data, 0x2A);
        item->lit = 0;
        g_UniformLocked2 = 1;
        item->label->pulse.period = -1;
        g_UniformPick2 = item->option;
    }
    /* Soltarlo: vuelve a parpadear. */
    if (cmd == UNIFORM_UNDO1) {
        item = FindItemByName(menu, &s_UniformEnter_Item1);
        item->lit = 1;
        g_UniformLocked1 = 0;
        item->label->pulse.period = 0xA;
        g_UniformPick1 = NULL;
        PlaySfx(data, SFX_BACK);
    }
    if (cmd == UNIFORM_UNDO2) {
        item = FindItemByName(menu, &s_UniformEnter_Item2);
        item->lit = 1;
        g_UniformLocked2 = 0;
        item->label->pulse.period = 0xA;
        g_UniformPick2 = NULL;
        PlaySfx(data, SFX_BACK);
    }
    /* Con los dos fijados, se apuntan para el nivel y se sale. */
    if (g_UniformLocked1 != 0 && g_UniformLocked2 != 0) {
        g_MultChar1 = (void *) ((MenuImage *) g_UniformPick1)->index;
        g_MultChar2 = ((MenuImage *) g_UniformPick2)->index;
        Fade_StartOut();
    }
}

/* Pantalla de personaje multijugador. Dibujo de la pantalla en cada fotograma. */
void UniformMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de personaje multijugador. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 UniformMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Triángulo suelta el personaje propio; si ninguno de los dos lo tiene fijado, sale. */
    if (PadHit(BTN1_TRIANGLE)) {
        if (g_UniformLocked1 != 0) {
            return UNIFORM_UNDO1;
        }
        if (g_UniformLocked2 == 0) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
    }
    if (PadHit(BTN2_TRIANGLE)) {
        if (g_UniformLocked2 != 0) {
            return UNIFORM_UNDO2;
        }
        if (g_UniformLocked1 == 0) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
    }
    if (PadHit(BTN1_CROSS)) {
        return UNIFORM_PICK1;
    }
    if (PadHit(BTN2_CROSS)) {
        return UNIFORM_PICK2;
    }
    if (Any(BTN1_LEFT, BTN1_STICK_LEFT)) {
        if (g_UniformLocked1 == 0) {
            return UNIFORM_LEFT1;
        }
    }
    if (Any(BTN1_RIGHT, BTN1_STICK_RIGHT)) {
        if (g_UniformLocked1 == 0) {
            return UNIFORM_RIGHT1;
        }
    }
    if (Any(BTN2_LEFT, BTN2_STICK_LEFT)) {
        if (g_UniformLocked2 == 0) {
            return UNIFORM_LEFT2;
        }
    }
    if (Any(BTN2_RIGHT, BTN2_STICK_RIGHT)) {
        if (g_UniformLocked2 == 0) {
            return UNIFORM_RIGHT2;
        }
    }
    return 0;
}

ASM_PAD(1);

INCLUDE_RODATA("asm/shell/nonmatchings/uniform_menu", s_UniformEnter_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/uniform_menu", s_UniformEnter_Item2);
