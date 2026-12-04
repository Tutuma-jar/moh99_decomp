/* Pantalla de informe de misión. */
#include "game.h"

void BriefMenu_OnEnter(Menu *menu);
void BriefMenu_OnLeave(Menu *menu);
void BriefMenu_OnDestroy(Menu *menu);
void Brief_SetImages(Menu *menu);
void BriefMenu_OnCommand(Menu *menu, s32 cmd);
void BriefMenu_OnDraw(Menu *menu);
s32 BriefMenu_OnInput(Menu *menu);
extern u8 g_BriefLeaving;

INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_BriefScript);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_BriefId);

extern char s_BriefScript[];
extern char s_BriefId[];

/* Crea la pantalla de informe de misión. Lee su guion .sst, instala sus manejadores y reserva sus datos.
   A diferencia de casi todas, no pone sonido en las pistas de sus actores (sin Menu_SetSoundFn). */
s32 BriefMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_BriefScript);
    menu = FindMenuByName(s_BriefId);
    menu->onEnter = BriefMenu_OnEnter;
    menu->onLeave = BriefMenu_OnLeave;
    menu->onDraw = BriefMenu_OnDraw;
    menu->onCommand = BriefMenu_OnCommand;
    menu->onInput = BriefMenu_OnInput;
    menu->onDestroy = BriefMenu_OnDestroy;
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

INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_BriefEnter_Fmt);

extern char s_BriefEnter_Fmt[];

/* Pantalla de informe de misión. Entrada en la pantalla: pasa la misión 6, que no está en la campaña, a la 7
   (GameOpts.curMission), pone las imágenes de la misión (Brief_SetImages), carga el .rsc de la misión y su nivel
   («data\scr2\mbrief\m%d\%d.rsc», los dos desde 1) y pone el cursor en el elemento 0. */
void BriefMenu_OnEnter(Menu *menu) {
    char buf[0x40];
    ScreenData *data;

    data = menu->data;
    if (g_GameOpts.curMission == 6) {
        g_GameOpts.curMission = 7;
    }
    sprintf(buf, s_BriefEnter_Fmt, g_GameOpts.curMission + 1, g_Missions[g_GameOpts.curMission].level + 1);
    Brief_SetImages(menu);
    Screen_Enter(data, buf);
    g_BriefLeaving = 0;
    menu->cur = (FindItemById(menu, 0));
}

/* Pantalla de informe de misión. Salida de la pantalla. Libera los recursos cargados. */
void BriefMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de informe de misión. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void BriefMenu_OnDestroy(Menu *menu) {
    BriefMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt1);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt2);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt3);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt4);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt5);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt6);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt7);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt8);
INCLUDE_RODATA("asm/shell/nonmatchings/brief_menu", s_Brief_ImageFmt9);

extern char s_Brief_ImageFmt1[];
extern char s_Brief_ImageFmt2[];
extern char s_Brief_ImageFmt3[];
extern char s_Brief_ImageFmt4[];
extern char s_Brief_ImageFmt5[];
extern char s_Brief_ImageFmt6[];
extern char s_Brief_ImageFmt7[];
extern char s_Brief_ImageFmt8[];
extern char s_Brief_ImageFmt9[];

#define SET_BRIEF_NAME(fmt) \
    sprintf(buf, fmt, g_GameOpts.curMission + 1, g_Missions[g_GameOpts.curMission].level + 1); \
    strcpy(it->name, buf)

/* Pone a las imágenes del informe los nombres de textura de la misión y el nivel actuales. */
void Brief_SetImages(Menu *menu) {
    char buf[0x40];
    MenuItem *row = FindItemById(menu, 0);
    MenuImage *it = FindOption(row, 0);

    SET_BRIEF_NAME(s_Brief_ImageFmt1);
    it = FindOption(row, 2);
    SET_BRIEF_NAME(s_Brief_ImageFmt2);
    it = FindOption(row, 1);
    SET_BRIEF_NAME(s_Brief_ImageFmt3);
    row = FindItemById(menu, 1);
    it = FindOption(row, 0);
    SET_BRIEF_NAME(s_Brief_ImageFmt4);
    it = FindOption(row, 2);
    SET_BRIEF_NAME(s_Brief_ImageFmt5);
    it = FindOption(row, 1);
    SET_BRIEF_NAME(s_Brief_ImageFmt6);
    row = FindItemById(menu, 2);
    it = FindOption(row, 0);
    SET_BRIEF_NAME(s_Brief_ImageFmt7);
    it = FindOption(row, 2);
    SET_BRIEF_NAME(s_Brief_ImageFmt8);
    it = FindOption(row, 1);
    SET_BRIEF_NAME(s_Brief_ImageFmt9);
}

/* Pantalla de informe de misión. Atiende la orden que devolvió OnInput (aceptar, volver, mover el cursor). */
void BriefMenu_OnCommand(Menu *menu, s32 cmd) {
    ScreenData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    /* Acabado el fundido: a la página enlazada o, al salir (o sin enlace), se acaba la shell y arranca el nivel. */
    if (g_Fade.dir == FADE_OUT) {
        s32 one = 1;

        menu->leavePending = one;
        if (g_BriefLeaving == 0) {
            Menu *link = menu->cur->link;

            if (link != 0) {
                g_pCurMenu = link;
                return;
            }
        }
        g_ShellDone = one;
        return;
    }
    if (cmd == BRIEF_EXIT) {
        Fade_StartOut();
        return;
    }
    /* CMD_PREV avanza de página (y en la última sale al nivel); CMD_NEXT y BRIEF_PREV pasan página adelante y atrás
       con sonido (con triángulo suena también el de OnInput). */
    if (cmd == CMD_PREV) {
        if (menu->cur->next == NULL) {
            g_BriefLeaving = 1;
            Fade_StartOut();
            return;
        }
        if (menu != NULL && menu->first != NULL) {
            Next(menu);
        }
    }
    if (cmd == CMD_LEAVE) {
        g_BriefLeaving = 1;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_NEXT && menu->cur->next != NULL) {
        PlaySfx(data, SFX_MOVE);
        if (menu != NULL && menu->first != NULL) {
            Next(menu);
        }
    }
    if (cmd == BRIEF_PREV && menu->cur->prev != NULL) {
        PlaySfx(data, SFX_MOVE);
        if (menu != NULL && menu->last != NULL) {
            Prev(menu);
        }
    }
}

/* Pantalla de informe de misión. Dibujo de la pantalla en cada fotograma. */
void BriefMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de informe de misión. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 BriefMenu_OnInput(Menu *menu) {
    s32 f;
    ScreenData *data = menu->data;
    ScreenData *o2 = data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (PadHit(BTN_TRIANGLE)) {
        if (menu->cur->prev != NULL) {
            PlaySfx(data, SFX_MOVE);
            return BRIEF_PREV;
        }
        PlaySfx(data, SFX_BACK);
        return BRIEF_EXIT;
    }
    if (PadHit(BTN_START)) {
        PlaySfx(data, SFX_ACCEPT);
        return CMD_LEAVE;
    }
    if (PadHit(BTN_CROSS)) {
        PlaySfx(o2, SFX_MOVE);
        return CMD_PREV;
    }
    f = 0;
    if (PadHit(BTN_LEFT) || PadHit(BTN_STICK_LEFT)) {
        f = 1;
    }
    if (f != 0) {
        return BRIEF_PREV;
    }
    if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
        return CMD_NEXT;
    }
    return 0;
}
