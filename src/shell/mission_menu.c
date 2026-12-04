/* Pantalla de elección de misión. */
#include "game.h"

void MissionMenu_OnEnter(Menu *menu);
void MissionMenu_OnLeave(Menu *menu);
void MissionMenu_OnDestroy(Menu *menu);
void MissionMenu_OnCommand(Menu *menu, s32 cmd);
void Mission_Refresh(Menu *menu, s32 mode, s32 mission);
void MissionMenu_OnDraw(Menu *menu);
s32 MissionMenu_OnInput(Menu *menu);
extern MissionCounts k_MissionLevelCount;
extern LevelStarPos k_LevelStarPos;
extern MissionMedalPos k_MissionMedalPosLevels;
extern MissionMedalPos k_MissionMedalPos;
extern u8 g_MissionLeaving;
extern u8 g_MissionOnList;
extern s32 g_MissionLevel;
extern s32 g_MissionPick;

/* Como FindOption, con los topes por separado: la forma que usa Mission_ShowLevels. */
static inline MenuImage *FindOptionU(MenuItem *list, s32 id) {
    MenuImage *img;

    if (list == NULL) {
        return NULL;
    }
    if (id < 0) {
        return NULL;
    }
    if (list->optionCount - 1 < id) {
        return NULL;
    }
    for (img = list->firstOption; img != NULL; img = img->next) {
        if (img->index == id) {
            return img;
        }
    }
    return NULL;
}

extern char s_MissionScript[];
extern char s_MissionId[];

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionScript);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionId);

/* Crea la pantalla de elección de misión. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 MissionMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_MissionScript);
    menu = FindMenuByName(s_MissionId);
    menu->onEnter = MissionMenu_OnEnter;
    menu->onLeave = MissionMenu_OnLeave;
    menu->onDraw = MissionMenu_OnDraw;
    menu->onCommand = MissionMenu_OnCommand;
    menu->onInput = MissionMenu_OnInput;
    menu->onDestroy = MissionMenu_OnDestroy;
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

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionRsc);

extern char s_MissionEnter_Item[];
extern char s_MissionRsc[];

/* Pantalla de elección de misión. Entrada en la pantalla: muestra la lista de misiones (Mission_Refresh, modo 1),
   carga sus recursos, marca que se está en la lista (g_MissionOnList) y, si la misión marcada en «m_mission_mission_boxes»
   está deshabilitada, vuelve a la primera. */
void MissionMenu_OnEnter(Menu *menu) {
    ScreenData *scr;
    MenuItem *item;

    scr = menu->data;
    Mission_Refresh(menu, 1, 0);
    Screen_Enter(scr, s_MissionRsc);
    g_MissionLeaving = 0;
    g_MissionOnList = 1;
    item = FindItemByName(menu, s_MissionEnter_Item);
    if (item->option->disabled == 1) {
        item->option = item->firstOption;
    }
    g_ShellUnused1 = 0;
}

/* Pantalla de elección de misión. Salida de la pantalla. Libera los recursos cargados. */
void MissionMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de elección de misión. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void MissionMenu_OnDestroy(Menu *menu) {
    MissionMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionEnter_Item);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionCmd_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionCmd_BriefId);

extern char s_MissionCmd_Fmt[];
extern char s_MissionCmd_Item;
extern char s_MissionCmd_BriefId[];

/* Pantalla de elección de misión. Atiende la orden que devolvió OnInput: otra misión o nivel (CMD_PREV, CMD_NEXT),
   elegir la misión (MISSION_CHOOSE), lanzarla (MISSION_LAUNCH), volver (MISSION_BACK) o salir (CMD_LEAVE). */
void MissionMenu_OnCommand(Menu *menu, s32 cmd) {
    char buf[0x40];

    if (g_Fade.done == 0) {
        return;
    }
    /* Acabado el fundido de salida: con un nivel elegido, al vídeo de la misión (primer nivel) o a la sesión
       informativa, y se apunta la misión (la 7.ª del menú es la 8.ª del juego) y su nivel para lanzarla; si no, a la
       pantalla anterior. */
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_MissionLeaving != 0) {
            if (g_MissionLevel == 0) {
                sprintf(buf, s_MissionCmd_Fmt, g_MissionPick + 1);
                SetCurMenu(FindMenuByName(buf));
                g_MovieFromTitle = 0;
            } else {
                SetCurMenu(FindMenuByName(s_MissionCmd_BriefId));
            }
            {
                g_GameOpts.curMission = g_MissionPick;
                if (g_MissionPick == 6) {
                    g_GameOpts.curMission = 7;
                }
                g_Missions[g_GameOpts.curMission].level = g_MissionLevel;
            }
            Game_SetLaunch(LAUNCH_MISSION);
            return;
        }
        g_pCurMenu = menu->cur->link;
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    /* Lanzar: misión y nivel de las opciones actuales, y fundido de salida. */
    if (cmd == MISSION_LAUNCH) {
        MenuImage *img;
        MenuItem *item = FindItemByName(menu, s_MissionEnter_Item);

        g_MissionPick = item->option->index;
        item = FindItemByName(menu, &s_MissionCmd_Item);
        img = item->option;
        g_MissionLeaving = 1;
        g_MissionLevel = img->index;
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Left(menu->cur);
    }
    if (cmd == CMD_NEXT) {
        Right(menu->cur);
    }
    /* Volver de los niveles a las misiones, o entrar en los niveles de la misión elegida. */
    if (cmd == MISSION_BACK) {
        Mission_Refresh(menu, 1, 0);
    }
    if (cmd == MISSION_CHOOSE) {
        Mission_Refresh(menu, 2, menu->cur->option->index + 1);
    }
}

extern char s_MissionHideAll_Item1[];
extern char s_MissionHideAll_Item2[];
extern char s_MissionHideAll_Item3[];

/* Oculta las cajas y textos de misión y nivel y las imágenes del fondo desde la 3. */
void Mission_HideAll(Menu *menu) {
    MenuImage *img;
    MenuItem *item = FindItemByName(menu, s_MissionEnter_Item);

    for (img = item->firstOption; img != NULL; img = img->next) {
        img->hidden = 1;
    }
    item = FindItemByName(menu, &s_MissionCmd_Item);
    for (img = item->firstOption; img != NULL; img = img->next) {
        img->hidden = 1;
    }
    item = FindItemByName(menu, s_MissionHideAll_Item1);
    for (img = item->firstOption; img != NULL; img = img->next) {
        img->hidden = 1;
    }
    item = FindItemByName(menu, s_MissionHideAll_Item2);
    for (img = item->firstOption; img != NULL; img = img->next) {
        img->hidden = 1;
    }
    item = FindItemByName(menu, s_MissionHideAll_Item3);
    for (img = item->firstOption; img != NULL; img = img->next) {
        img->hidden = 1;
    }
    item = menu->backdrop;
    for (img = FindOption(item, 3); img != NULL; img = img->next) {
        img->hidden = 1;
    }
}

/* Dice si el nivel N de la misión M está abierto (LevelRec.open de GameOpts). Las dos cuentan desde 1, y la 7.ª de la
   pantalla es la de índice 7 (la 6 no está en la campaña). */
s32 Mission_LevelState(s32 mission, s32 level) {
    s32 k;

    if (mission == 7) {
        mission = 8;
    }
    k = g_Missions[mission - 1].slot;
    return g_GameOpts.mis[k].lv[level - 1].open;
}

/* Nota del nivel N de la misión M, más uno (0: sin evaluar; LevelRec.rating). */
s32 Mission_LevelStars(s32 mission, s32 level) {
    s32 k;

    if (mission == 7) {
        mission = 8;
    }
    k = g_Missions[mission - 1].slot;
    return g_GameOpts.mis[k].lv[level - 1].rating + 1;
}

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionCmd_Item);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionHideAll_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionHideAll_Item2);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", s_MissionHideAll_Item3);

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", k_MissionLevelCount);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", k_LevelStarPos);
INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", k_MissionMedalPosLevels);

/* Muestra las cajas y el texto de los niveles de una misión según su estado. */
void Mission_ShowLevels(Menu *menu, s32 mission, u8 show) {
    s32 i;
    s32 s;
    s32 first;
    s32 b;
    s32 bit;
    GameOpts *opts;
    MissionCounts cnt = k_MissionLevelCount;
    LevelStarPos pos = k_LevelStarPos;
    MissionMedalPos base = k_MissionMedalPosLevels;
    MenuItem *row = FindItemByName(menu, s_MissionHideAll_Item1);
    MenuImage *it = FindOptionU(row, mission * 2 - 2);

    /* El título de la misión (dos imágenes) y, abajo, las de sus niveles: solo los que existen y están abiertos;
       junto a la segunda imagen de cada uno, sus estrellas, tomadas por orden de las del fondo. */
    it->hidden = show == 0;
    it->next->hidden = show == 0;
    row = FindItemByName(menu, s_MissionHideAll_Item2);
    s = 3;
    first = (mission - 1) << 3;
    i = first;
    WHILE(i < first + 8) {
        s32 k;

        it = FindOptionU(row, i);
        k = ((i - first) >> 1) + 1;
        if (cnt.n[mission - 1] >= k && (u8) Mission_LevelState(mission, k)) {
            it->hidden = show == 0;
            if (i & 1) {
                s32 n = Mission_LevelStars(mission, k);
                s32 x = pos.pos[(mission - 1) * 4 + (k - 1)][0];
                s32 y = pos.pos[(mission - 1) * 4 + (k - 1)][1];
                s32 j = 0;

                WHILE(j < n) {
                    MenuImage *e;

                    e = FindOptionU(menu->backdrop, s);
                    s++;
                    e->x = x;
                    x += 0x14;
                    e->y = y;
                    e->hidden = show == 0;
                    j++;
                }
            }
        } else {
            it->hidden = 1;
        }
        i++;
    }
    /* La fila de elección de nivel, con las opciones de los niveles abiertos (la cuarta solo si la misión tiene
       cuatro); con show, el cursor va a ella. */
    row = FindItemByName(menu, &s_MissionCmd_Item);
    row->hidden = show == 0;
    row->disabled = show == 0;
    it = FindOption(row, 0);
    row->option = it;
    i = 0;
    WHILE(i < 4) {
        it = FindOptionU(row, i);
        if ((u8) Mission_LevelState(mission, i + 1) != 0) {
            it->hidden = show == 0;
            it->disabled = show == 0;
        } else {
            it->hidden = 1;
            it->disabled = 1;
        }
        i++;
    }
    it = FindOption(row, 3);
    if (cnt.n[mission - 1] < 4) {
        it->hidden = 1;
        it->disabled = 1;
    }
    if (show) {
        menu->cur = row;
    }
    /* La medalla de la misión, si se ganó (la 7.ª del menú usa el bit de la 8.ª). La función no devuelve nada. */
    it = FindOptionU(menu->backdrop, mission + 0xE);
    b = mission;
    if (mission == 7) {
        b = 8;
    }
    opts = &g_GameOpts;
    bit = 1 << (b - 1);
    if (opts->medals & bit) {
        it->hidden = show == 0;
        it->x = base.pos[mission - 1][0];
        it->y = base.pos[mission - 1][1];
    } else {
        it->hidden = 1;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/mission_menu", k_MissionMedalPos);

/* Muestra las cajas de las misiones según su estado. */
void Mission_ShowMissions(Menu *menu, u8 show) {
    MenuImage *img;
    s32 j;
    GameOpts *opts;
    MissionMedalPos pos = k_MissionMedalPos;
    MenuItem *item = FindItemByName(menu, s_MissionHideAll_Item3);
    s32 i = 0;

    /* Las imágenes de las misiones abiertas (dos por misión) y las opciones de la fila; con show, el cursor va a
       ella. */
    WHILE(i < 14) {
        img = FindOption(item, i);
        if ((u8) Mission_LevelState((i >> 1) + 1, 1)) {
            img->hidden = show == 0;
        } else {
            img->hidden = 1;
        }
        i++;
    }
    item = FindItemByName(menu, s_MissionEnter_Item);
    if (show) {
        menu->cur = item;
    }
    i = 0;
    WHILE(i < 7) {
        img = FindOption(item, i);
        if ((u8) Mission_LevelState(i + 1, 1)) {
            img->hidden = show == 0;
            img->disabled = show == 0;
        } else {
            img->hidden = 1;
            img->disabled = 1;
        }
        i++;
    }
    /* Las medallas ganadas de las misiones abiertas, en su sitio. La función no devuelve nada. */
    j = 15;
    i = 0;
    opts = &g_GameOpts;
    WHILE(i < 7) {
        s32 b;
        s32 bit;

        img = FindOption(menu->backdrop, j);
        b = i + 1;
        if (b == 7) {
            b = i + 2;
        }
        bit = 1 << (b - 1);
        if (opts->medals & bit) {
            if ((u8) Mission_LevelState(i + 1, 1)) {
                img->hidden = show == 0;
                img->x = pos.pos[i][0];
                img->y = pos.pos[i][1];
            }
        } else {
            img->hidden = 1;
        }
        j++;
        i++;
    }
}

void Mission_HideAll(Menu *menu);

/* Oculta todo y muestra la lista de misiones (modo 1) o los niveles de la misión elegida. */
void Mission_Refresh(Menu *menu, s32 mode, s32 mission) {
    Mission_HideAll(menu);
    if (mode == 1) {
        Mission_ShowMissions(menu, 1);
        return;
    }
    Mission_ShowLevels(menu, mission, 1);
}

/* Pantalla de elección de misión. Dibujo de la pantalla en cada fotograma. */
void MissionMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de elección de misión. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 MissionMenu_OnInput(Menu *menu) {
    s32 a;
    s32 f;
    ScreenData *data = menu->data;
    s32 c = 0;

    if (g_InputEnabled == 0) {
        return 0;
    }
    f = 0;
    a = PadHit(BTN1_CROSS);
    if (a != 0 || PadHit(BTN2_CROSS) || (c = PadHit(BTN1_START)) != 0 || PadHit(BTN2_START)) {
        f = 1;
    }
    /* Aceptar: en las misiones, entra en los niveles; en los niveles, lanza, pero solo con el mando 1 (el 2 suena a
       denegado). */
    if (f != 0) {
        if (g_MissionOnList != 0) {
            PlaySfx(data, SFX_ACCEPT);
            g_MissionOnList = 0;
            return MISSION_CHOOSE;
        }
        if (a != 0 || c != 0) {
            PlaySfx(data, SFX_ACCEPT);
            return MISSION_LAUNCH;
        }
        PlaySfx(data, SFX_DENIED);
        return 0;
    }
    /* Triángulo: de los niveles a las misiones, y de las misiones fuera. */
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        if (g_MissionOnList != 0) {
            return CMD_LEAVE;
        }
        g_MissionOnList = 1;
        return MISSION_BACK;
    }
    if (Any4(BTN_UP, BTN_STICK_UP, BTN_LEFT, BTN_STICK_LEFT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any4(BTN_DOWN, BTN_STICK_DOWN, BTN_RIGHT, BTN_STICK_RIGHT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}

ASM_PAD(1);
