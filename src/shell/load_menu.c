/* Pantalla de cargar partida. */
#include "game.h"

void LoadMenu_OnEnter(Menu *menu);
void LoadMenu_OnLeave(Menu *menu);
void LoadMenu_OnDestroy(Menu *menu);
void LoadMenu_OnCommand(Menu *menu, s32 cmd);
void Load_Step(Menu *menu);
void Load_ApplyGame(void);
void Load_BuildList(Menu *menu);
void Load_ShowPrompt(Menu *menu, s32 loadPrompt, s32 showList, s32 unused, s32 count);
void LoadMenu_OnDraw(Menu *menu);
void Load_DrawList(Menu *menu);
void Load_OnCardDone(void);
extern u8 g_LoadListOn;
extern s32 g_LoadStep;
extern s32 g_LoadPrompt;
extern s32 g_LoadDelay;
extern s32 g_LoadStepDelay;
extern s32 g_LoadSlot;
extern u8 g_LoadFailed;
extern u8 g_LoadDone;

extern char s_LoadScript[];
extern char s_LoadId[];
s32 LoadMenu_OnInput(Menu *menu);

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadScript);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadId);

/* Crea la pantalla de cargar partida. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 LoadMenu_Create(void) {
    Menu *menu = NULL;
    LoadData *data = NULL;

    Menu_ParseRsc(s_LoadScript);
    menu = FindMenuByName(s_LoadId);
    menu->onEnter = LoadMenu_OnEnter;
    menu->onLeave = LoadMenu_OnLeave;
    menu->onDraw = LoadMenu_OnDraw;
    menu->onCommand = LoadMenu_OnCommand;
    menu->onInput = LoadMenu_OnInput;
    menu->onDestroy = LoadMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(LoadData));
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadRsc);

extern char s_LoadRsc[];

/* Pantalla de cargar partida. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void LoadMenu_OnEnter(Menu *menu) {
    MenuImage *img;
    s32 r;
    s32 c;
    s32 i;
    s32 n;
    LoadData *data = menu->data;

    data->work = Mem_AllocZero(sizeof(*data->work));
    Screen_Enter(&data->hdr, s_LoadRsc);
    /* Las primitivas de las letras de los títulos (dos búferes, 15 líneas de 16 letras) y las 27 imágenes de letra
       del fondo de las que salen, ocultas. */
    for (i = 0; i < 2; i++) {
        for (r = 0; r < 15; r++) {
            for (c = 0; c < 16; c++) {
                setPolyFT4(&data->work->prim[i][r][c]);
                setSemiTrans(&data->work->prim[i][r][c], 0);
            }
        }
    }
    img = FindOption(menu->backdrop, 3);
    for (i = 0; i < 27; i++) {
        data->work->glyph[i] = img;
        img->hidden = 1;
        img = img->next;
    }
    data->linePos = (s32 (*)[2]) menu->table->data;
    /* Mensaje de comprobar la tarjeta y la máquina de pasos desde el principio (detectar la tarjeta). */
    Load_ShowPrompt(menu, LOAD_CHECKING, 0, 0, 0xF);
    MemCardCallback(Load_OnCardDone);
    g_CardBusy = 0;
    g_LoadFailed = 0;
    Card_Reset();
    g_LoadSlot = 0;
    g_LoadStep = STEP_DETECT;
    g_LoadPrompt = LOAD_NOTHING;
    g_LoadListOn = 0;
    g_LoadDone = 0;
    g_LoadStepDelay = 0;
    g_LoadDelay = 0;
    /* Ocultos los dígitos del número de la partida y sin partida en ninguna línea. */
    img = FindOptionByTag(menu->backdrop, 1000);
    for (n = 0; n < 21; n++) {
        img->hidden = 1;
        img = img->next;
    }
    for (n = 0; n < 15; n++) {
        data->lineNum[n] = -1;
    }
}

/* Pantalla de cargar partida. Salida de la pantalla. Libera los recursos cargados y el bloque de trabajo (`work`)
   y vacía el estado de la tarjeta (Card_Reset). */
void LoadMenu_OnLeave(Menu *menu) {
    void *work;
    LoadData *data2;

    data2 = menu->data;
    Screen_Leave(&data2->hdr);
    work = data2->work;
    if (work != NULL) {
        Mem_Free(work);
        data2->work = NULL;
    }
    Card_Reset();
}

/* Pantalla de cargar partida. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void LoadMenu_OnDestroy(Menu *menu) {
    LoadMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_LoadCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadCmd_TitleId);

/* Pantalla de cargar partida. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT), elegir
   (CMD_SELECT) o salir (CMD_LEAVE). Las ramas de CMD_RIGHT y CMD_LEFT no se alcanzan: OnInput no las devuelve. */
void LoadMenu_OnCommand(Menu *menu, s32 cmd) {
    LoadData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_LoadDone != 0) {

            SetCurMenu(FindMenuByName(s_LoadCmd_TitleId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    /* Elegir una línea de la lista: si tiene partida, empieza a leerla. */
    if (g_LoadStep == STEP_LIST && cmd == CMD_SELECT) {
        s32 id = menu->cur->id;

        g_LoadSlot = id;
        if (data->lineNum[id] < 0) {
            PlaySfx(&data->hdr, SFX_DENIED);
            return;
        }
        PlaySfx(&data->hdr, SFX_ACCEPT);
        g_LoadStep = STEP_TRANSFER;
        g_LoadStepDelay = 0x3C;
        g_LoadDelay = 0x3C;
        Load_ShowPrompt(menu, LOAD_LOADING, 0, 0, 0xF);
        g_LoadListOn = 0;
        return;
    }
    /* Tras la espera, un paso de la máquina de la tarjeta; cargada la partida, se sale al título. */
    if (g_LoadStepDelay > 0) {
        g_LoadStepDelay--;
    } else {
        if (g_LoadFailed != 0) {
            Load_ShowPrompt(menu, LOAD_CHECKING, 0, 0, 0xF);
            g_LoadFailed = 0;
        }
        if (g_LoadDone != 0) {
            Fade_StartOut();
            return;
        }
        Load_Step(menu);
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

extern char s_Load_CardOk[];
extern char s_Load_NoCard[];
extern char s_Load_NotFormatted[];
extern char s_Load_NewCard[];
extern char s_Load_BadCard[];
extern char s_Load_IconsDone[];
extern char s_Load_StillActive[];
extern char s_Load_Magic[];
extern char s_Load_Ok[];
extern char s_Load_Error[];
extern char s_Load_Idle[];

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_CardOk);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_NoCard);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_NotFormatted);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_NewCard);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_BadCard);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_IconsDone);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_StillActive);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_Magic);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_Ok);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_Error);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_Load_Idle);

/* Máquina de pasos de la pantalla de cargar (g_LoadStep), gemela de Save_Step: 0 detecta la tarjeta, 1 lee las
 * cabeceras y monta la lista, 8 espera la elección vigilando la tarjeta, 4 lee el archivo elegido, comprueba su firma
 * y lo copia a las opciones del juego (GameOpts) y 10 espera antes de salir. Los pasos 2, 6 y 7, como en Save_Step,
 * no los pone nadie. */
void Load_Step(Menu *menu) {
    s32 r;
    LoadData *data = menu->data;
    ScreenData *o = (ScreenData *) data;

    if (g_CardBusy != 0) {
        return;
    }
    switch (g_LoadStep) {
    case STEP_DETECT:
        r = Card_Detect(0);
        if (r == CARD_BUSY) {
            break;
        }
        if (r == CARD_OK) {
            printf(s_Load_CardOk);
            g_LoadStepDelay = 0x1E;
            g_LoadDelay = 0x1E;
            g_LoadStep = STEP_HEADERS;
        } else if (r == CARD_ERR_NO_CARD) {
            Load_ShowPrompt(menu, LOAD_NO_CARD, 0, 0, 0xF);
            printf(s_Load_NoCard);
        } else if (r == CARD_ERR_UNFORMATTED) {
            Load_ShowPrompt(menu, LOAD_UNFORMATTED, 0, 1, 0xF);
            printf(s_Load_NotFormatted);
        } else if (r == CARD_NEW) {
            Load_ShowPrompt(menu, LOAD_CHECKING, 0, 0, 0xF);
            printf(s_Load_NewCard);
        } else {
            g_LoadStepDelay = 0x3C;
            g_LoadDelay = 0x3C;
            g_LoadStep = STEP_DETECT;
            Load_ShowPrompt(menu, LOAD_BAD_CARD, 0, 0, 0xF);
            PlaySfx(o, SFX_BACK);
            printf(s_Load_BadCard);
        }
        break;
    case STEP_HEADERS:
        r = Card_LoadNextHeader(0);
        if (r == CARD_BUSY) {
            break;
        }
        if (r == CARD_OK) {
            if (g_CardDir.hdrDone != 0) {
                Load_ShowPrompt(menu, LOAD_NOTHING, 0, 0, 0xF);
                printf(s_Load_IconsDone);
                Load_BuildList(menu);
                g_LoadStep = STEP_LIST;
                Load_ShowPrompt(menu, LOAD_CHOOSE, 1, 0, data->lineCount);
            }
        } else {
            g_LoadStepDelay = 0xF;
            g_LoadDelay = 0xF;
            g_LoadStep = STEP_DETECT;
            Load_ShowPrompt(menu, LOAD_NOTHING, 0, 0, 0xF);
        }
        break;
    case STEP_LIST:
        r = Card_Detect(0);
        if (r == CARD_ERR_START || r == CARD_BUSY || r == CARD_OK) {
            break;
        }
        g_LoadStepDelay = 0xF;
        g_LoadDelay = 0xF;
        g_LoadStep = STEP_DETECT;
        Load_ShowPrompt(menu, LOAD_CHECKING, 0, 0, 0xF);
        g_LoadListOn = 0;
        break;
    case STEP_POLL:
        if (Card_Poll() != 0) {
            printf(s_Load_StillActive);
        }
        break;
    case STEP_TRANSFER:
        r = Card_LoadFile(0, g_LoadSlot, (u32 *) &data->fileBuf);
        if (r == CARD_BUSY) {
            break;
        }
        if (r == CARD_OK) {
            u8 *fileBuf = data->fileBuf;
            s32 valid;
            GameOpts *opts;

            fileBuf += 0x200;
            opts = (GameOpts *) fileBuf;
            valid = 0;
            if (StrCmpNoCase(opts->magic, s_Load_Magic) == 0 && StrCmpNoCase(opts->magicEnd, s_Load_Magic) == 0) {
                valid = 1;
            }
            if (valid != 0 && opts->level < 8) {
                printf(s_Load_Ok);
                memcpy(&g_GameOpts, opts, 0x780);
                Snd_ApplyOptions();
                g_LoadDone = 1;
                Load_ApplyGame();
                g_LevelExitReason = REASON_DONE;
                g_LoadStepDelay = 0x3C;
                g_LoadDelay = 0x3C;
                g_LoadStep = STEP_DONE;
                Load_ShowPrompt(menu, LOAD_LOADED, 0, 0, 0xF);
                PlaySfx(o, SFX_ACCEPT);
                Mem_Free(data->fileBuf);
                break;
            }
            Card_Reset();
            g_LoadStepDelay = 0x3C;
            g_LoadDelay = 0x3C;
            g_LoadStep = STEP_DETECT;
            Load_ShowPrompt(menu, LOAD_FAILED, 0, 0, 0xF);
            g_LoadFailed = 1;
            PlaySfx(o, SFX_BACK);
            printf(s_Load_Error);
            /* Sin Mem_Free: el búfer que reservó Card_LoadFile se pierde (fuga en cada partida guardada no válida). */
            data->fileBuf = NULL;
        } else {
            char *msg;

            Card_Reset();
            g_LoadStepDelay = 0x3C;
            g_LoadDelay = 0x3C;
            g_LoadStep = STEP_DETECT;
            Load_ShowPrompt(menu, LOAD_FAILED, 0, 0, 0xF);
            PlaySfx(o, SFX_BACK);
            msg = s_Load_Error;
            g_LoadFailed = 1;
            printf(msg);
            data->fileBuf = NULL;
        }
        break;
    case STEP_CLOSE:
        Card_Close();
        break;
    case STEP_RESET:
        Card_Reset();
        break;
    case STEP_DONE:
        printf(s_Load_Idle);
        break;
    default:
        ASSERT_FAIL();
        break;
    }
}

/* Tras cargar, deja el arranque del juego en la misión y nivel guardados. */
void Load_ApplyGame(void) {
    g_LevelExitReason = REASON_DONE;
    g_UnsavedProgress = 0;
    g_PlayerNamed = 1;
    g_LaunchMission = g_GameOpts.curMission;
    g_LaunchLevel = g_GameOpts.curLevel;
    g_Missions[g_GameOpts.curMission].level = g_GameOpts.curLevel;
}

extern char s_LoadBuildList_Item[];
extern char s_LoadBuildList_Used[];
extern char s_LoadBuildList_Dbg[];

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadBuildList_Item);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadBuildList_Used);
INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadBuildList_Dbg);

/* Monta las líneas de la lista de archivos de la tarjeta (copia de Save_BuildList). */
void Load_BuildList(Menu *menu) {
    char buf[0x40];
    char num[0x40];
    s32 i;
    u8 *np;
    LoadData *data = menu->data;

    for (i = 0; i < 15; i++) {
        memset(data->lineName[i], 0, sizeof(data->lineName[i]));
        data->lineNum[i] = -1;
    }
    i = 0;
    np = num;
    WHILE(i < g_CardDir.count) {
        memset(buf, 0, sizeof(buf));
        memset(num, 0, sizeof(num));
        sprintf(buf, g_CardDir.ent[i].name);
        buf[0xC] = 0;
        /* Las partidas del juego muestran 10 caracteres de su título y su número (dos cifras más adelante); los
           archivos de otros juegos, el texto de ocupado. Las líneas que faltan hasta count + freeBlocks son los
           bloques libres. */
        if (StrCmpNoCase(buf, s_LoadBuildList_Item) == 0) {
            memcpy(buf, &g_CardDir.title[i][4], 10);
            buf[0xA] = 0;
            memcpy(np, &g_CardDir.title[i][0x10], 2);
            num[2] = 0;
            data->lineNum[i] = atol(np);
        } else {
            sprintf(buf, s_LoadBuildList_Used);
        }
        memcpy(data->lineName[i], buf, 10);
        printf(s_LoadBuildList_Dbg, data->lineName[i]);
        i++;
    }
    data->lineCount = g_CardDir.count + g_CardDir.freeBlocks;
}

/* Deshabilita todos los elementos y muestra solo el mensaje y las opciones pedidas (copia de Save_ShowPrompt). */
void Load_ShowPrompt(Menu *menu, s32 loadPrompt, s32 showList, s32 unused, s32 count) {
    MenuItem *item;
    MenuImage *img;

    /* Todo deshabilitado y ocultos los mensajes (ancho 0x309) y las marcas de las líneas (0x378). */
    for (item = menu->first; item != NULL; item = item->next) {
        item->disabled = 1;
    }
    item = menu->backdrop;
    for (img = item->firstOption; img != NULL; img = img->next) {
        if (img->w == 0x309 || img->w == 0x378) {
            img->hidden = 1;
        }
    }
    /* Con la lista, se habilitan sus `count` líneas y sus marcas; si no, el cursor va al último elemento. */
    if ((u8) showList) {
        s32 i;

        item = menu->first;
        for (i = 0; i < count; i++) {
            item->disabled = 0;
            item = item->next;
        }
        menu->cur = menu->first;
        item = menu->backdrop;
        i = 0;
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->w == 0x378) {
                i++;
                img->hidden = 0;
                if (i >= count) {
                    break;
                }
            }
        }
        g_LoadListOn = 1;
    } else {
        menu->cur = menu->last;
    }
    /* El mensaje pedido, contado desde el primero del fondo. La función no devuelve nada. */
    if (loadPrompt >= 0) {
        s32 k;

        item = menu->backdrop;
        k = 0;
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->w == 0x309) {
                k = img->index;
                break;
            }
        }
        img = FindOption(item, loadPrompt + k);
        img->hidden = 0;
        g_LoadPrompt = loadPrompt;
    }
}

/* Pantalla de cargar partida. Dibujo de la pantalla en cada fotograma. */
void LoadMenu_OnDraw(Menu *menu) {
    s32 i;
    MenuItem *L = menu->backdrop;
    LoadData *data = menu->data;
    MenuImage *a = FindOptionByTag(L, 0x8AE);
    MenuImage *b = FindOptionByTag(L, 0x457);
    MenuImage *c = FindOptionByTag(L, 0x1C);
    MenuImage *q = FindOptionByTag(L, 0x3E8);

    for (i = 0; i < 0x15; i++) {
        q->hidden = 1;
        q = q->next;
    }
    /* Con la lista: los títulos, el porcentaje de la partida de la línea actual (unidades y decenas con los dígitos
       del fondo) y su icono, que se sube a la VRAM desde su cabecera. */
    if (g_LoadListOn != 0) {
        s32 k;
        s32 n;

        Load_DrawList(menu);
        k = g_pCurMenu->cur->id;
        n = data->lineNum[k];
        if (n >= 0) {
            s32 ones = n % 10;
            s32 tens = n / 10;

            q = FindOptionByTag(L, 0x3E8);
            for (i = 0; i < ones;) {
                i++;
                q = q->next;
            }
            q->hidden = 0;
            q = FindOptionByTag(L, 0x3E8);
            if (tens > 0) {
                for (i = 9; i >= 0;) {
                    i--;
                    q = q->next;
                }
                for (i = 0; i < tens;) {
                    i++;
                    q = q->next;
                }
                q->hidden = 0;
            }
            a->hidden = 0;
            b->hidden = 0;
        } else {
            a->hidden = 1;
        }
        if (g_CardDir.hdr[k] != NULL) {
            RECT r;

            setRECT(&r, 0x200, 0x100, 4, 0x10);
            LoadImage(&r, g_CardDir.hdr[k] + 0x80);
            setRECT(&r, 0x200, 0x118, 0x10, 1);
            LoadImage(&r, g_CardDir.hdr[k] + 0x60);
            DrawSync(0);
            c->hidden = 0;
        } else {
            c->hidden = 1;
        }
    } else {
        a->hidden = 1;
        c->hidden = 1;
    }
    Screen_Draw(&data->hdr, 0);
}

/* Dibuja las líneas de la lista de archivos (copia de Save_DrawList). */
void Load_DrawList(Menu *menu) {
    LoadData *data;
    u8 buf;
    s32 ln;
    s32 ch;
    s32 c; /* letra y luego su imagen: 0 a 25, 26 el comodín */

    data = menu->data;
    buf = g_Gfx.bufIdx;
    for (ln = 0; ln < data->lineCount; ln++) {
        s32 x;
        s32 y;

        if (data->lineName[ln] == NULL) {
            continue;
        }
        x = data->linePos[ln][0];
        y = data->linePos[ln][1];
        for (ch = 0; data->lineName[ln][ch] != 0; x += 0xE, ch++) {
            c = data->lineName[ln][ch];
            if ((u32) (c - 'A') < 26 || (u32) (c - 'a') < 26 || c == 0xFF) {
                MenuImage *img;
                Tex *tex;

                if ((c & 0xFF) != 0xFF) {
                    c = toupper(data->lineName[ln][ch]) - 'A';
                } else {
                    c = 26;
                }
                img = data->work->glyph[c & 0xFF];
                tex = img->tex->first;
                setUV4(&data->work->prim[buf][ln][ch], tex->uv[0], tex->uv[1], tex->uv[2], tex->uv[3], tex->uv[4],
                       tex->uv[5], tex->uv[6], tex->uv[7]);
                data->work->prim[buf][ln][ch].tpage = tex->tpage;
                data->work->prim[buf][ln][ch].clut = tex->clut;
                setXY4(&data->work->prim[buf][ln][ch], x, y, tex->w + x - 1, y, x, tex->h + y - 1, tex->w + x - 1,
                       tex->h + y - 1);
                setRGB0(&data->work->prim[buf][ln][ch], img->pulse.from.r, img->pulse.from.g, img->pulse.from.b);
                addPrim(g_Gfx.cur->ot + img->depth, &data->work->prim[buf][ln][ch]);
            }
        }
    }
}

/* Pantalla de cargar partida. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 LoadMenu_OnInput(Menu *menu) {
    ScreenData *data;

    data = menu->data;
    if (g_InputEnabled != 0) {
        if (g_LoadDelay > 0) {
            g_LoadDelay--;
            return 0;
        }
        if (g_LoadStep != STEP_TRANSFER) {
            if (PadHit(BTN_TRIANGLE)) {
                PlaySfx(data, SFX_BACK);
                return CMD_LEAVE;
            }
        }
        if (g_LoadStep != STEP_LIST) {
            return 0;
        }
        if (Any(BTN_UP, BTN_STICK_UP)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_PREV;
        }
        if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_NEXT;
        }
        if (PadHit(BTN_CROSS)) {
            return CMD_SELECT;
        }
    }
    return 0;
}

extern char s_LoadOnCardDone_Msg[];

/* Callback de libmcrd. Marca la orden como terminada. */
void Load_OnCardDone(void) {
    g_CardBusy = 0;
    printf(s_LoadOnCardDone_Msg);
}

INCLUDE_RODATA("asm/shell/nonmatchings/load_menu", s_LoadOnCardDone_Msg);
