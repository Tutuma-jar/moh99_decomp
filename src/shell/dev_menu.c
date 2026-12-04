/* Pantalla de desarrollo. */
#include "game.h"

void DevMenu_OnEnter(Menu *menu);
void DevMenu_OnLeave(Menu *menu);
void DevMenu_OnDestroy(Menu *menu);
void DevMenu_OnCommand(Menu *menu, s32 cmd);
void Dev_SetPage(Menu *menu, s32 page, s32 mission);
void DevMenu_OnDraw(Menu *menu);
extern s32 g_DevSel;
extern s32 g_DevLevel;
extern s32 g_DevPage;
extern s32 g_DevRestoreId;
extern u8 g_DevLeaving;

extern char s_DevScript[];
s32 DevMenu_OnInput(Menu *menu);
extern char s_DevId[];

INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevScript);
INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevId);

/* Crea la pantalla de desarrollo. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 DevMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_DevScript);
    menu = FindMenuByName(s_DevId);
    menu->onEnter = DevMenu_OnEnter;
    menu->onLeave = DevMenu_OnLeave;
    menu->onDraw = DevMenu_OnDraw;
    menu->onCommand = DevMenu_OnCommand;
    menu->onInput = DevMenu_OnInput;
    menu->onDestroy = DevMenu_OnDestroy;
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

s32 Dev_HideList(Menu *menu);
extern char s_DevEnter_Str[];

INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevEnter_Str);

/* Pantalla de desarrollo. Entrada en la pantalla: vuelve a la página 0 con la selección y el nivel a 0 (g_DevSel,
   g_DevLevel, g_DevPage; Dev_SetPage) y carga sus recursos. */
void DevMenu_OnEnter(Menu *menu) {
    ScreenData *res;

    g_DevSel = 0;
    res = menu->data;
    g_DevLevel = 0;
    g_DevPage = 0;
    Dev_HideList(menu);
    Dev_SetPage(menu, g_DevPage, 0);
    Screen_Enter(res, s_DevEnter_Str);
    g_DevLeaving = 0;
}

/* Pantalla de desarrollo. Salida de la pantalla. Libera los recursos cargados. */
void DevMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de desarrollo. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void DevMenu_OnDestroy(Menu *menu) {
    DevMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_DevCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevCmd_TitleId);

/* Pantalla de desarrollo. Atiende la orden que devolvió OnInput: arrancar el nivel elegido (DEV_LAUNCH: al acabar el
   fundido, g_ShellDone), salir al título (DEV_EXIT) o mover el cursor; en la página de niveles apunta el elegido. */
void DevMenu_OnCommand(Menu *menu, s32 cmd) {

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_DevLeaving == 0) {
            g_ShellDone = 1;
            return;
        }
        SetCurMenu(FindMenuByName(s_DevCmd_TitleId));
        return;
    }
    if (cmd == CMD_LEAVE || cmd == DEV_LAUNCH) {
        Fade_StartOut();
        return;
    }
    if (cmd == DEV_EXIT) {
        g_DevLeaving = 1;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    if (g_DevPage == 1) {
        g_DevLevel = menu->cur->id - 8;
    }
}

/* Oculta las imágenes del fondo desde la 3. */
s32 Dev_HideList(Menu *menu) {
    MenuImage *img = FindOption(menu->backdrop, 3);

    while (img != NULL) {
        img->hidden = 1;
        img = img->next;
    }
    return (s32) img;
}

/* Muestra 16 imágenes del fondo desde la 3 (las de la página de misiones). */
void Dev_ShowMissions(Menu *menu) {
    MenuImage *img = FindOption(menu->backdrop, 3);
    s32 i = 0;

    for (; i < 16; img = img->next) {
        i++;
        img->hidden = 0;
    }
}

/* Muestra las 10 imágenes de nivel de la misión pedida. */
void Dev_ShowLevels(Menu *menu, s32 mission) {
    MenuImage *img;
    s32 i;

    Dev_HideList(menu);
    img = FindOption(menu->backdrop, 0x13);
    for (i = 0; i < mission * 10; i++) {
        img = img->next;
    }
    for (i = 0; i < 10; i++) {
        img->hidden = 0;
        img = img->next;
    }
}

extern char s_DevSetPage_Item1[];
extern DevLevels k_DevSetPage_Tbl;
extern char s_DevSetPage_Item2[];

INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevSetPage_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", k_DevSetPage_Tbl);
INCLUDE_RODATA("asm/shell/nonmatchings/dev_menu", s_DevSetPage_Item2);

s32 Dev_HideList(Menu *menu);

/* Cambia entre la página de misiones (0) y la de niveles de `mission` (1) del menú de desarrollo y habilita sus
   elementos. */
void Dev_SetPage(Menu *menu, s32 page, s32 mission) {
    DevLevels t;
    MenuItem *p;
    MenuItem *q;
    s32 i;

    menu->cur = p = FindItemByName(menu, s_DevSetPage_Item1);
    for (i = 0, q = p; i < 12; i++) {
        q->disabled = 1;
        q = q->next;
    }
    Dev_HideList(menu);
    /* Página 0: los 8 elementos de misión; si no, los 4 de nivel que la tabla da por existentes en esa misión. */
    if (page == 0) {
        for (i = 0, q = p; i < 8; i++) {
            q->disabled = 0;
            q = q->next;
        }
        Dev_ShowMissions(menu);
        menu->pSel = &g_DevSel;
        menu->cur = (FindItemById(menu, g_DevRestoreId));
        return;
    }
    t = k_DevSetPage_Tbl;
    for (i = 0, q = p; i < 8; i++) {
        q->disabled = 1;
        q = q->next;
    }
    menu->cur = p = FindItemByName(menu, s_DevSetPage_Item2);
    for (i = 0, q = p; i < 4; i++) {
        q->disabled = t.on[mission][i] == 0;
        q = q->next;
    }
    Dev_ShowLevels(menu, mission);
    menu->pSel = NULL;
}

/* Pantalla de desarrollo. Dibujo de la pantalla en cada fotograma. */
void DevMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de desarrollo. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 DevMenu_OnInput(Menu *menu) {
    ScreenData *data;

    data = menu->data;
    if (g_InputEnabled == 0) {
        return 0;
    }
    /* En la lista de misiones, aceptar abre sus niveles; en ellos, arranca el elegido sin apuntar el resultado
       (LAUNCH_3). */
    if (PadHit(BTN_CROSS)) {
        PlaySfx(data, SFX_ACCEPT);
        if (g_DevPage != 0) {
            GameOpts *opts = &g_GameOpts;
            MisEntry *missions = g_Missions;
            s32 idx = missions[g_DevSel].slot;

            opts->level = g_DevLevel;
            opts->mission = idx;
            Game_SetLaunch(LAUNCH_3);
            return DEV_LAUNCH;
        }
        g_DevPage = 1;
        g_DevRestoreId = g_DevSel;
        Dev_SetPage(menu, 1, g_DevSel);
    }
    /* Triángulo vuelve de los niveles a las misiones, o sale. */
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        if (g_DevPage != 1) {
            return DEV_EXIT;
        }
        g_DevPage = 0;
        Dev_SetPage(menu, 0, 0);
    }
    if (Any(BTN_UP, BTN_STICK_UP)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}
