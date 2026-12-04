/* Pantalla de valoración tras la misión. */
#include "game.h"

void PmEvalMenu_OnEnter(Menu *menu);
void PmEvalMenu_OnDestroy(Menu *menu);
void PmEval_PickMedal(Menu *menu);
void PmEval_ShowResult(Menu *menu);
void PmEval_ShowComplete(Menu *menu);
void PmEval_ShowOverall(Menu *menu);
void PmEval_ShowGunEval(Menu *menu);
void PmEval_ShowMission(Menu *menu);
void PmEval_ShowFavWeapon(Menu *menu);
void PmEval_FormatStats(Menu *menu);
void PmEval_BuildText(Menu *menu);
void PmEval_BuildBuffer(Menu *menu, s32 bufIdx);
void PmEval_BuildNumber(Menu *menu, char *str, POLY_FT4 *prims, s32 posX, s32 posY);
void PmEvalMenu_OnCommand(Menu *menu, s32 cmd);
void PmEvalMenu_OnDraw(Menu *menu);
s32 PmEvalMenu_OnInput(Menu *menu);
extern s32 g_LevelHitsArms;
extern s32 g_LevelHitsLegs;
extern s32 g_PmEvalNumPos[][2];

extern char s_PmEvalScript[];
extern char s_PmEvalId[];
void PmEvalMenu_OnLeave(Menu *menu);

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalScript);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalId);

/* Crea la pantalla de valoración tras la misión. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 PmEvalMenu_Create(void) {
    char *name;
    Menu *menu;
    PmEvalData *data;

    Menu_ParseRsc(s_PmEvalScript);
    menu = NULL;
    name = s_PmEvalId;
    menu = FindMenuByName(name);
    menu->onEnter = PmEvalMenu_OnEnter;
    menu->onLeave = PmEvalMenu_OnLeave;
    menu->onDraw = PmEvalMenu_OnDraw;
    menu->onCommand = PmEvalMenu_OnCommand;
    menu->onInput = PmEvalMenu_OnInput;
    menu->onDestroy = PmEvalMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    data = Mem_AllocZero(sizeof(PmEvalData));
    if (data == NULL) {
        return -1;
    }
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    Menu_EnableHandlers(menu);
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalRsc);

extern char s_PmEvalRsc[];

/* Pantalla de valoración tras la misión. Entrada en la pantalla: reserva el bloque de trabajo y carga sus recursos;
   salvo con LAUNCH_3, borra g_SaveDone y, con el nivel superado, marca g_UnsavedProgress; pasa los números a texto y a
   POLY_FT4, pone las imágenes (arma favorita, misión, zona más acertada, valoración global, objetivos, novedades) y el
   vídeo de medalla (PmEval_PickMedal), y coloca la imagen 3 del fondo tras el texto del quinto número (el % de
   puntería). */
void PmEvalMenu_OnEnter(Menu *menu) {
    PmEvalData *data = menu->data;

    data->work = Mem_AllocZero(sizeof(*data->work));
    Screen_Enter(&data->hdr, s_PmEvalRsc);
    data->toTitle = 0;
    if (g_LaunchMode != LAUNCH_3) {
        g_SaveDone = 0;
        if (g_LevelResult.complete != 0) {
            g_UnsavedProgress = 1;
        }
    }
    PmEval_FormatStats(menu);
    PmEval_BuildText(menu);
    PmEval_ShowFavWeapon(menu);
    PmEval_ShowMission(menu);
    PmEval_ShowGunEval(menu);
    PmEval_ShowOverall(menu);
    PmEval_ShowComplete(menu);
    PmEval_ShowResult(menu);
    PmEval_PickMedal(menu);
    FindOption(menu->backdrop, 3)->x = strlen(data->work->text[4]) * 8 + 0xA7;
}

/* Pantalla de valoración tras la misión. Salida de la pantalla. Libera los recursos cargados y el bloque de trabajo
   (`work`: los números en texto y sus POLY_FT4, que reserva OnEnter). */
void PmEvalMenu_OnLeave(Menu *menu) {
    PmEvalData *data;

    data = menu->data;
    Screen_Leave(&data->hdr);
    if (data->work != NULL) {
        Mem_Free(data->work);
        data->work = NULL;
    }
}

/* Pantalla de valoración tras la misión. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void PmEvalMenu_OnDestroy(Menu *menu) {
    PmEvalMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Con medalla nueva de la campaña, el vídeo que sigue a la valoración (g_MovieReturn: 1 el de Medal of Honor, 2 el de
   DWI, 3 los dos) y la imagen 4 del fondo si hay alguna medalla nueva. */
void PmEval_PickMedal(Menu *menu) {
    MenuImage *img;
    s32 b = 0;

    g_MovieReturn = 0;
    if (g_LevelResult.complete != 0) {
        b = Progress_MedalMask(b);
        if ((b & (MEDAL_DWI | MEDAL_MOH)) == (MEDAL_DWI | MEDAL_MOH)) {
            g_MovieReturn = 3;
        } else if (b & MEDAL_DWI) {
            g_MovieReturn = 2;
        } else if (b & MEDAL_MOH) {
            g_MovieReturn = 1;
        }
    }
    img = FindOption(menu->backdrop, 4);
    if (b != 0) {
        img->hidden = 0;
    } else {
        img->hidden = 1;
    }
}

/* Muestra las imágenes 6 y 7 del fondo si no se cumplieron los objetivos. */
void PmEval_ShowResult(Menu *menu) {
    u8 c = g_LevelResult.complete == 0;
    MenuImage *option = FindOption(menu->backdrop, 6);
    MenuImage *b = FindOption(menu->backdrop, 7);

    if (c) {
        option->hidden = 0;
        b->hidden = 0;
    } else {
        option->hidden = 1;
        b->hidden = 1;
    }
}

/* Muestra la imagen 5 del fondo si se gana algo nuevo: la misión entera con la mejor nota (con su truco aún cerrado) o
   la medalla Medal of Honor (MEDAL_MOH), que abre la invencibilidad, si esta aún no está abierta. */
void PmEval_ShowComplete(Menu *menu) {
    u8 a = Progress_MissionCheatEarned(0);
    MenuImage *img = FindOption(menu->backdrop, 5);

    if (!a && (Progress_MedalMask(0) & MEDAL_MOH) && !(g_GameOpts.cheats & CHEAT_INVINCIBLE)) {
        a = 1;
    }
    if (a) {
        img->hidden = 0;
    } else {
        img->hidden = 1;
    }
}

extern LevelKillsGoal k_LevelKillsGoal;
extern char s_PmEval_Overall[];

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", k_LevelKillsGoal);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEval_Overall);

/* Elige la valoración global del nivel (0 sin superar o sin las bajas mínimas de k_LevelKillsGoal, 2 con ellas y más
   del 75 % de salud, si no 1) y muestra su imagen. */
void PmEval_ShowOverall(Menu *menu) {
    MenuItem *item;
    s32 r;
    LevelKillsGoal t = k_LevelKillsGoal;

    if (g_LevelResult.complete != 0) {
        if (g_LevelKills >= t.n[g_LaunchMission][g_LaunchLevel]) {
            /* Nota 2 con más del 75 % de salud (la salud llena es 2^23). */
            if ((f32) g_LevelResult.health * 1.1920929e-07f > 0.75) {
                r = 2;
            } else {
                r = 1;
            }
        } else {
            r = 0;
        }
    } else {
        r = 0;
    }
    item = FindItemByName(menu, s_PmEval_Overall);
    item->option = FindOption(item, r);
    g_OverallRating = r;
}

extern char s_PmEvalShowGunEval_Item[];

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalShowGunEval_Item);

/* Como Eval_ShowGunEval, con los datos del nivel recién jugado. */
void PmEval_ShowGunEval(Menu *menu) {
    u32 st[5];
    s32 i;
    MenuItem *item;
    s32 bi = 0;
    u32 best = 0;

    /* Los aciertos del nivel por parte (el torso del SLUS incluye la parte 8, que se resta); la imagen al azar del
       grupo de la más acertada, sin guardarla. */
    st[0] = g_LevelHitsHead;
    st[1] = g_LevelHitsTorso - g_LevelHitsPart8;
    st[2] = g_LevelHitsPart8;
    st[3] = g_LevelHitsLegs;
    st[4] = g_LevelHitsArms;
    for (i = 0; i < 5; i++) {
        if (st[i] >= best) {
            best = st[i];
            bi = i;
        }
    }
    item = FindItemByName(menu, s_PmEvalShowGunEval_Item);
    if (best != 0) {
        s32 n = 0;
        s32 base = 0xD;

        switch (bi) {
        case 0:
            n = rand() % 5;
            base = 0xD;
            break;
        case 1:
            n = rand() % 4;
            base = 5;
            break;
        case 2:
            n = rand() % 4;
            base = 9;
            break;
        case 3:
            n = rand() % 3;
            base = 2;
            break;
        case 4:
            n = rand() % 2;
            base = 0;
            break;
        }
        item->hidden = 0;
        item->option = (FindOption(item, n + base));
    } else {
        item->hidden = 1;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalShowMission_Item);

extern char s_PmEvalShowMission_Item[];

/* Muestra el rótulo de la misión y el nivel recién jugados. */
void PmEval_ShowMission(Menu *menu) {
    MenuImage *img;
    s32 a = g_LaunchMission + 1;
    s32 b = g_LaunchLevel + 1;

    for (img = ((FindItemByName(menu, s_PmEvalShowMission_Item))->firstOption); img != NULL; img = img->next) {
        if (img->w != a || img->h != b) {
            img->hidden = 1;
        } else {
            img->hidden = 0;
        }
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEval_FavWeapon);

extern char s_PmEval_FavWeapon[];

/* Muestra la imagen del arma favorita (m_pmeval_fav_weapon): la de más bajas en el nivel recién jugado. */
void PmEval_ShowFavWeapon(Menu *menu) {
    s32 i;
    MenuItem *item;
    s16 best = 0;
    s32 bi = 0;

    /* 14 vueltas para 13 armas (así en el original): la última lee el s16 de detrás de g_LevelResult, el segundo de
       g_Missions. */
    for (i = 0; i < 14; i++) {
        if (best < g_LevelResult.weapons[i].kills) {
            best = g_LevelResult.weapons[i].kills;
            bi = i;
        }
    }
    item = FindItemByName(menu, s_PmEval_FavWeapon);
    if (best > 0) {
        item->hidden = 0;
        item->option = FindOption(item, bi);
    } else {
        item->hidden = 1;
    }
}

extern char s_PmEvalFormatNumber_Str[];
extern char s_PmEvalFormatNumber_Fmt[];

/* Escribe un número sin signo en decimal, con tope en 999999. */
void PmEval_FormatNumber(Menu *unused, s32 val, char *out) {
    if (val > 0xF423F) {
        strcpy(out, s_PmEvalFormatNumber_Str);
        return;
    }
    sprintf(out, s_PmEvalFormatNumber_Fmt, val);
}

#undef OUT

#define OUT(v) PmEval_FormatNumber(menu, (v), o->work->text[n++]);

/* Pasa a texto las estadísticas del nivel (15 números). */
void PmEval_FormatStats(Menu *menu) {
    s32 n;
    s32 pct;
    PmEvalData *o = menu->data;

    PmEval_FormatNumber(menu, g_LevelResult.numDone, o->work->text[0]);
    PmEval_FormatNumber(menu, g_LevelResult.numObjectives, o->work->text[1]);
    PmEval_FormatNumber(menu, g_LevelShots, o->work->text[2]);
    PmEval_FormatNumber(menu, g_LevelHits, o->work->text[3]);
    n = 4;
    /* La precisión hasta 100; el torso sin la parte 8 (que va aparte) y cada grupo de extremidades sumando sus
       partes. */
    if (g_LevelShots != 0) {
        pct = (f32) g_LevelHits / (f32) g_LevelShots * 100.0f;
    } else {
        pct = 0;
    }
    if (pct > 100) {
        pct = 100;
    }
    OUT(pct);
    OUT(g_LevelHitsTaken);
    OUT(g_LevelPropsBroken);
    OUT(g_LevelKills);
    OUT(g_LevelHitsHead);
    OUT(g_LevelHitsTorso - g_LevelHitsPart8);
    OUT(g_LevelHitsPart8);
    OUT(g_LevelHitsPart10 + g_LevelHitsPart12 + g_LevelHitsPart14 + g_LevelHitsPart16);
    OUT(g_LevelHitsPart9 + g_LevelHitsPart11 + g_LevelHitsPart13 + g_LevelHitsPart15);
    OUT(g_LevelHitsPart6 + g_LevelHitsPart2);
    OUT(g_LevelHitsPart5 + g_LevelHitsPart1);
}

/* Monta los POLY_FT4 de los números para los dos búferes. */
void PmEval_BuildText(Menu *menu) {
    s32 k;
    PmEvalData *data = menu->data;
    s32 i = 0;

    WHILE(i < 2) {
        s32 j;

        j = 0;
        WHILE(j < 0xF) {
            for (k = 0; k < 6; k++) {
                /* &work->prim[i][j][k], con la suma en el orden del original */
                setPolyFT4(PRIM_AT(data->work, i * 0xE10, j, k));
                PRIM_AT(data->work, i * 0xE10, j, k)->code &= 0xFD; /* sin semitransparencia */
            }
            j++;
        }
        i++;
    }
    PmEval_BuildBuffer(menu, 0);
    PmEval_BuildBuffer(menu, 1);
}

/* Monta los POLY_FT4 de los 15 números de un búfer. */
void PmEval_BuildBuffer(Menu *menu, s32 bufIdx) {
    s32 i;
    PmEvalData *data = menu->data;

    for (i = 0; i < 15; i++) {
        PmEval_BuildNumber(menu, data->work->text[i], data->work->prim[bufIdx][i], g_PmEvalNumPos[i][0],
                           g_PmEvalNumPos[i][1]);
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalFormatNumber_Str);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalFormatNumber_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalBuildNumber_Item);

extern char s_PmEvalBuildNumber_Item[];

/* Monta los POLY_FT4 de un número con la fuente m_pmeval_dummy_numbers. */
void PmEval_BuildNumber(Menu *menu, char *str, POLY_FT4 *prims, s32 posX, s32 posY) {
    MenuItem *font = FindItemByName(menu, s_PmEvalBuildNumber_Item);
    s32 x = posX;
    s32 y = posY;
    s32 i = 0;

    WHILE(str[i] != 0) {
        POLY_FT4 *prim;
        MenuImage *img;
        Tex *tex;

        prim = &prims[i];
        img = FindOption(font, str[i] - '0');
        tex = img->tex->first;
        setUV4(prim, tex->uv[0], tex->uv[1], tex->uv[2], tex->uv[3], tex->uv[4], tex->uv[5], tex->uv[6], tex->uv[7]);
        prim->tpage = tex->tpage;
        prim->clut = tex->clut;
        setXY4(prim, x, y, x + tex->w - 1, y, x, y + tex->h - 1, x + tex->w - 1, y + tex->h - 1);
        setRGB0(prim, img->pulse.from.r, img->pulse.from.g, img->pulse.from.b);
        x += tex->w;
        i++;
    }
}

extern char s_PmEvalCmd_TitleId[];
extern char s_PmEvalCmd_Item1[];
extern char s_PmEvalCmd_Item2[];

INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalCmd_TitleId);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalCmd_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/pm_eval_menu", s_PmEvalCmd_Item2);

/* Pantalla de valoración tras la misión. Atiende la orden que devolvió OnInput: aceptar o volver, los dos CMD_LEAVE,
   salen con el fundido; las ramas de CMD_EXIT, CMD_PREV y CMD_NEXT no se alcanzan (OnInput no las devuelve). */
void PmEvalMenu_OnCommand(Menu *menu, s32 cmd) {
    PmEvalData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        /* Acabado el fundido: al título (si se pidió o se jugó desde el menú de pruebas), a la pantalla enlazada o,
           con medalla nueva, a su vídeo (m_movie_mov_medal para la de DWI; m_movie_moh_medal con la de Medal of Honor,
           y con las dos, que encadena luego el de DWI). */
        if (data->toTitle != 0) {
            SetCurMenu(FindMenuByName(s_PmEvalCmd_TitleId));
        } else if (g_LaunchMode == LAUNCH_3) {
            SetCurMenu(FindMenuByName(s_PmEvalCmd_TitleId));
        } else if (g_MovieReturn == 0) {
            g_pCurMenu = menu->cur->link;
        } else {
            if (g_MovieReturn == 2) {
                SetCurMenu(FindMenuByName(s_PmEvalCmd_Item1));
            } else {
                SetCurMenu(FindMenuByName(s_PmEvalCmd_Item2));
            }
            g_MovieFromGallery = 0;
            return;
        }
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_EXIT) {
        data->toTitle = 1;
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

void PmEval_DrawText(Menu *menu);

/* Pantalla de valoración tras la misión. Dibujo de la pantalla en cada fotograma. */
void PmEvalMenu_OnDraw(Menu *menu) {
    PmEvalData *data = menu->data;

    PmEval_DrawText(menu);
    Screen_Draw(&data->hdr, 0);
}

/* Añade a la tabla de ordenación los POLY_FT4 de los números del búfer actual. */
void PmEval_DrawText(Menu *menu) {
    s32 j;
    PmEvalData *data = menu->data;
    s32 buf = g_Gfx.bufIdx;
    s32 i = 0;

    WHILE(i < 15) {
        for (j = 0; data->work->text[i][j] != 0; j++) {
            addPrim(g_Gfx.cur->ot + 0x3FC, &data->work->prim[buf][i][j]);
        }
        i++;
    }
}

/* Pantalla de valoración tras la misión. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 PmEvalMenu_OnInput(Menu *menu) {
    ScreenData *data;

    data = &((PmEvalData *) menu->data)->hdr;
    if (g_InputEnabled != 0) {
        s32 ok = 0;

        if (PadHit(BTN_START) || PadHit(BTN_CROSS)) {
            ok = 1;
        }
        if (ok) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_LEAVE;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
    }
    return 0;
}

ASM_PAD(1);
