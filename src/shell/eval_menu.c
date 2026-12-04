/* Pantalla de estadísticas. */
#include "game.h"

void EvalMenu_OnEnter(Menu *menu);
void EvalMenu_OnDestroy(Menu *menu);
void Eval_ShowGunEval(Menu *menu);
void Eval_ShowFavWeapon(Menu *menu);
void Eval_FormatStats(Menu *menu);
void Eval_BuildText(Menu *menu);
void Eval_BuildBuffer(Menu *menu, s32 bufIdx);
void Eval_BuildNumber(Menu *menu, char *str, POLY_FT4 *prims, s32 posX, s32 posY);
void EvalMenu_OnCommand(Menu *menu, s32 cmd);
void EvalMenu_OnDraw(Menu *menu);
s32 EvalMenu_OnInput(Menu *menu);
extern s32 g_EvalNumPos[][2];

extern char s_EvalScript[];
extern char s_EvalId[];
void EvalMenu_OnLeave(Menu *menu);

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalScript);
INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalId);

/* Crea la pantalla de estadísticas. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 EvalMenu_Create(void) {
    Menu *menu = NULL;
    EvalData *data = NULL;

    Menu_ParseRsc(s_EvalScript);
    menu = FindMenuByName(s_EvalId);
    menu->onEnter = EvalMenu_OnEnter;
    menu->onLeave = EvalMenu_OnLeave;
    menu->onDraw = EvalMenu_OnDraw;
    menu->onCommand = EvalMenu_OnCommand;
    menu->onInput = EvalMenu_OnInput;
    menu->onDestroy = EvalMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(EvalData));
    if (data == NULL) {
        return -1;
    }
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalRsc);

extern char s_EvalRsc[];

/* Pantalla de estadísticas. Entrada en la pantalla: reserva el bloque de trabajo, carga sus recursos, pasa las
   estadísticas a texto y a POLY_FT4, pone las imágenes del arma favorita y de la zona más acertada y coloca la imagen 3
   del fondo tras el texto del tercer número (el % de puntería). */
void EvalMenu_OnEnter(Menu *menu) {
    EvalData *data = menu->data;

    data->work = Mem_AllocZero(sizeof(*data->work));
    Screen_Enter(&data->hdr, s_EvalRsc);
    data->toTitle = 0;
    Eval_FormatStats(menu);
    Eval_BuildText(menu);
    Eval_ShowFavWeapon(menu);
    Eval_ShowGunEval(menu);
    FindOption(menu->backdrop, 3)->x = strlen(data->work->text[2]) * 8 + 0xA7;
}

/* Pantalla de estadísticas. Salida de la pantalla. Libera los recursos cargados y el bloque de trabajo (`work`: los
   números en texto y sus POLY_FT4, que reserva OnEnter). */
void EvalMenu_OnLeave(Menu *menu) {
    EvalData *data;

    data = menu->data;
    Screen_Leave(&data->hdr);
    if (data->work != NULL) {
        Mem_Free(data->work);
        data->work = NULL;
    }
}

/* Pantalla de estadísticas. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void EvalMenu_OnDestroy(Menu *menu) {
    EvalMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_EvalShowGunEval_Item[];

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalShowGunEval_Item);

/* La imagen de m_eval_gun_eval según la parte del cuerpo donde más se ha acertado en la partida (cabeza, torso,
   parte 8, piernas o brazos): una al azar de las de esa parte tras una misión nueva (evalPicNew), y si no la misma
   de antes. Sin aciertos, oculta. */
void Eval_ShowGunEval(Menu *menu) {
    u32 v[5];
    s32 i;
    MenuItem *item;
    s32 best = 0;
    u32 mx = 0;

    v[0] = g_GameOpts.hitsHead;
    v[1] = g_GameOpts.hitsTorso;
    v[2] = g_GameOpts.hitsPart8;
    v[3] = g_GameOpts.hitsLegA + g_GameOpts.hitsLegB;
    v[4] = g_GameOpts.hitsArmA + g_GameOpts.hitsArmB;
    /* La parte más acertada (en empate, la última). */
    for (i = 0; i < 5; i++) {
        if (v[i] >= mx) {
            mx = v[i];
            best = i;
        }
    }
    item = FindItemByName(menu, s_EvalShowGunEval_Item);
    if (mx != 0) {
        s32 r = 0;
        s32 base = 0xD;
        GameOpts *opts = &g_GameOpts;

        if (opts->evalPicNew == 0) {
            item = FindItemByName(menu, s_EvalShowGunEval_Item);
            item->hidden = 0;
            item->option = (FindOption(item, g_GameOpts.evalPic));
            return;
        }
        opts->evalPicNew = 0;
        /* Cada parte tiene su grupo de imágenes: cabeza 13-17, torso 5-8, parte 8 9-12 (la entrepierna: «Jewel
           Thief», «Nutcracker»), piernas 2-4 y brazos 0-1. */
        switch (best) {
        case 0:
            r = rand() % 5;
            base = 0xD;
            break;
        case 1:
            r = rand() % 4;
            base = 5;
            break;
        case 2:
            r = rand() % 4;
            base = 9;
            break;
        case 3:
            r = rand() % 3;
            base = 2;
            break;
        case 4:
            r = rand() % 2;
            base = 0;
            break;
        }
        {
            s32 k = r + base;

            g_GameOpts.evalPic = k;
            item->hidden = 0;
            item->option = (FindOption(item, k));
        }
    } else {
        item->hidden = 1;
    }
}

extern char s_EvalShowFavWeapon_Item[];

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalShowFavWeapon_Item);

/* Muestra la imagen del arma favorita (m_eval_fav_weapon): la de más bajas en la partida (GameOpts.weaponKills). */
void Eval_ShowFavWeapon(Menu *menu) {
    s32 i;
    MenuItem *item;
    u32 best = 0;
    s32 bi = 0;

    /* Con `>=` un empate se lo lleva la última arma (en PmEval_ShowFavWeapon, la primera). */
    for (i = 0; i < 13; i++) {
        if (g_GameOpts.weaponKills[i] >= best) {
            best = g_GameOpts.weaponKills[i];
            bi = i;
        }
    }
    item = FindItemByName(menu, s_EvalShowFavWeapon_Item);
    if (best != 0) {
        item->hidden = 0;
        item->option = FindOption(item, bi);
    } else {
        item->hidden = 1;
    }
}

extern char s_EvalFormatNumber_Str[];
extern char s_EvalFormatNumber_Fmt[];

/* Escribe un número en decimal, con tope en 999999. */
void Eval_FormatNumber(Menu *unused, s32 val, char *out) {
    if (val > 0xF423F) {
        strcpy(out, s_EvalFormatNumber_Str);
        return;
    }
    sprintf(out, s_EvalFormatNumber_Fmt, val);
}

#define OUT(v) Eval_FormatNumber(menu, (v), o->work->text[n++]);

/* Pasa a texto las estadísticas de la partida (13 números de 7 caracteres). */
void Eval_FormatStats(Menu *menu) {
    s32 n;
    s32 pct;
    EvalData *o = menu->data;

    {
        GameOpts *g = &g_GameOpts;

        Eval_FormatNumber(menu, g->shots, o->work->text[0]);
        Eval_FormatNumber(menu, g->hits, o->work->text[1]);
        n = 2;
        /* La precisión, en porcentaje entre 0 y 100. */
        if (g->shots == 0) {
            pct = 0;
        } else {
            pct = (f32) (g->hits) / (f32) g_GameOpts.shots * 100.0f;
        }
    }
    if (pct > 100) {
        pct = 100;
    }
    if (pct < 0) {
        pct = 0;
    }
    OUT(pct);
    {
        GameOpts *g = &g_GameOpts;

        OUT(g->hitsTaken);
        OUT(g->propsBroken);
        OUT(g->kills);
        OUT(g->hitsHead);
        OUT(g->hitsTorso);
        OUT(g->hitsPart8);
        OUT(g->hitsLegA);
        OUT(g->hitsLegB);
        OUT(g->hitsArmA);
        OUT(g->hitsArmB);
    }
}

/* Monta los POLY_FT4 de los números para los dos búferes. */
void Eval_BuildText(Menu *menu) {
    s32 k;
    EvalData *data = menu->data;
    s32 i = 0;

    WHILE(i < 2) {
        s32 j;

        j = 0;
        WHILE(j < 0xD) {
            for (k = 0; k < 6; k++) {
                /* &work->prim[i][j][k], con la suma en el orden del original */
                setPolyFT4(PRIM_AT(data->work, i * 0xC30, j, k));
                PRIM_AT(data->work, i * 0xC30, j, k)->code &= 0xFD; /* sin semitransparencia */
            }
            j++;
        }
        i++;
    }
    Eval_BuildBuffer(menu, 0);
    Eval_BuildBuffer(menu, 1);
}

/* Monta los POLY_FT4 de los 13 números de un búfer en sus posiciones. */
void Eval_BuildBuffer(Menu *menu, s32 bufIdx) {
    s32 i;
    EvalData *data = menu->data;

    for (i = 0; i < 13; i++) {
        Eval_BuildNumber(menu, data->work->text[i], data->work->prim[bufIdx][i], g_EvalNumPos[i][0],
                         g_EvalNumPos[i][1]);
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalFormatNumber_Str);
INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalFormatNumber_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalBuildNumber_Item);

extern char s_EvalBuildNumber_Item[];

/* Monta los POLY_FT4 de un número con la fuente m_eval_dummy_numbers en la posición dada. */
void Eval_BuildNumber(Menu *menu, char *str, POLY_FT4 *prims, s32 posX, s32 posY) {
    MenuItem *font = FindItemByName(menu, s_EvalBuildNumber_Item);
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

extern char s_EvalCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/eval_menu", s_EvalCmd_TitleId);

/* Pantalla de estadísticas. Atiende la orden que devolvió OnInput: aceptar o volver, los dos CMD_LEAVE, salen con el
   fundido; las ramas de CMD_EXIT, CMD_PREV y CMD_NEXT no se alcanzan (OnInput no las devuelve). */
void EvalMenu_OnCommand(Menu *menu, s32 cmd) {
    EvalData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->toTitle != 0) {

            SetCurMenu(FindMenuByName(s_EvalCmd_TitleId));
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

void Eval_DrawText(Menu *menu);

/* Pantalla de estadísticas. Dibujo de la pantalla en cada fotograma. */
void EvalMenu_OnDraw(Menu *menu) {
    EvalData *data = menu->data;

    Eval_DrawText(menu);
    Screen_Draw(&data->hdr, 0);
}

/* Añade a la tabla de ordenación los POLY_FT4 de los números del búfer actual. */
void Eval_DrawText(Menu *menu) {
    s32 j;
    EvalData *data = menu->data;
    s32 buf = g_Gfx.bufIdx;
    s32 i = 0;

    WHILE(i < 13) {
        for (j = 0; data->work->text[i][j] != 0; j++) {
            addPrim(g_Gfx.cur->ot + 0x3FC, &data->work->prim[buf][i][j]);
        }
        i++;
    }
}

/* Pantalla de estadísticas. Lee el mando y devuelve la orden del fotograma (0 si no hay): START, cruz y también
   triángulo dan CMD_LEAVE. */
s32 EvalMenu_OnInput(Menu *menu) {
    ScreenData *data;

    data = &((EvalData *) menu->data)->hdr;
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
