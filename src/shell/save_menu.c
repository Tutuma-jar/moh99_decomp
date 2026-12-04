/* Pantalla de guardar partida. */
#include "game.h"

void SaveMenu_OnEnter(Menu *menu);
void SaveMenu_OnLeave(Menu *menu);
void SaveMenu_OnDestroy(Menu *menu);
void SaveMenu_OnCommand(Menu *menu, s32 cmd);
void Save_Step(Menu *menu);
void Save_BuildList(Menu *menu);
void Save_ShowPrompt(Menu *menu, s32 savePrompt, s32 showList, s32 ask, s32 count);
void Save_MakeTitle(Menu *menu);
void SaveMenu_OnDraw(Menu *menu);
void Save_DrawList(Menu *menu);
s32 SaveMenu_OnInput(Menu *menu);
void Save_OnCardDone(void);
extern u8 g_SaveListOn;
extern s32 g_SaveStep;
extern s32 g_SavePrompt;
extern s32 g_SaveDelay;
extern s32 g_SaveStepDelay;
extern s32 g_SaveSlot;

extern char s_SaveScript[];
extern char s_SaveId[];

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveScript);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveId);

/* Crea la pantalla de guardar partida. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 SaveMenu_Create(void) {
    Menu *menu = NULL;
    SaveData *data = NULL;

    Menu_ParseRsc(s_SaveScript);
    menu = FindMenuByName(s_SaveId);
    menu->onEnter = SaveMenu_OnEnter;
    menu->onLeave = SaveMenu_OnLeave;
    menu->onDraw = SaveMenu_OnDraw;
    menu->onCommand = SaveMenu_OnCommand;
    menu->onInput = SaveMenu_OnInput;
    menu->onDestroy = SaveMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(SaveData));
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveRsc);

extern char s_SaveRsc[];

/* Pantalla de guardar partida. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void SaveMenu_OnEnter(Menu *menu) {
    MenuImage *img;
    MenuImage *icon;
    MenuItem *item;
    s32 r;
    s32 c;
    s32 i;
    s32 n;
    SaveData *data = menu->data;

    data->work = Mem_AllocZero(sizeof(*data->work));
    Screen_Enter(&data->hdr, s_SaveRsc);
    /* Como en la de cargar: primitivas de las letras de los títulos, letras del fondo, mensaje de comprobar y la
       máquina de pasos desde el principio. */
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
    Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
    MemCardCallback(Save_OnCardDone);
    g_CardBusy = 0;
    Card_Reset();
    g_SaveSlot = 0;
    g_SaveStep = STEP_DETECT;
    g_SavePrompt = SAVE_NOTHING;
    g_SaveListOn = 0;
    g_SaveStepDelay = 0;
    g_SaveDelay = 0;
    item = menu->backdrop;
    /* Los tres cuadros del icono de la partida y su paleta, de las imágenes del fondo. */
    icon = FindOptionByTag(item, 999);
    data->icon0 = icon->tex->first->pixels;
    icon = icon->next;
    data->icon1 = icon->tex->first->pixels;
    icon = icon->next;
    data->icon2 = icon->tex->first->pixels;
    data->iconClut = icon->tex->first->clutData;
    img = FindOptionByTag(item, 1000);
    for (n = 0; n < 21; n++) {
        img->hidden = 1;
        img = img->next;
    }
    for (n = 0; n < 15; n++) {
        data->lineNum[n] = -1;
    }
}

/* Pantalla de guardar partida. Salida de la pantalla. Libera los recursos cargados y el bloque de trabajo (`work`)
   y vacía el estado de la tarjeta (Card_Reset). */
void SaveMenu_OnLeave(Menu *menu) {
    void *work;
    SaveData *data2;

    data2 = menu->data;
    Screen_Leave(&data2->hdr);
    work = data2->work;
    if (work != NULL) {
        Mem_Free(work);
        data2->work = NULL;
    }
    Card_Reset();
}

/* Pantalla de guardar partida. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void SaveMenu_OnDestroy(Menu *menu) {
    SaveMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_SaveCmd_PostMis[];

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveCmd_PostMis);

/* Pantalla de guardar partida. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT), cambiar
   la opción (CMD_RIGHT, CMD_LEFT), elegir (CMD_SELECT) o salir (CMD_LEAVE). */
void SaveMenu_OnCommand(Menu *menu, s32 cmd) {
    SaveData *data;

    data = menu->data;
    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_SaveFromMission != 0) {
            g_SaveFromMission = 0;
            SetCurMenu(FindMenuByName(s_SaveCmd_PostMis));
        } else {
            SetCurMenu(menu->cur->link);
        }
        return;
    }
    /* ¿Formatear? La última opción (no) vuelve a comprobar la tarjeta; la otra la formatea. */
    if (g_SavePrompt == SAVE_ASK_FORMAT && cmd == CMD_SELECT) {
        if (menu->cur->option == menu->cur->lastOption) {
            g_SaveStep = STEP_DETECT;
            g_SavePrompt = SAVE_NOTHING;
            g_SaveStepDelay = 7;
            g_SaveDelay = 7;
            Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
        } else {
            g_SaveStep = STEP_FORMAT;
            g_SaveStepDelay = 0xF;
            g_SaveDelay = 0xF;
            Save_ShowPrompt(menu, SAVE_FORMATTING, 0, 0, 0xF);
        }
        return;
    }
    /* Elegir una línea: ocupada, pregunta si sustituirla; libre, monta el título y guarda. */
    if (g_SaveStep == STEP_LIST && cmd == CMD_SELECT) {
        g_SaveSlot = menu->cur->id;
        if (data->lineName[g_SaveSlot][0] != 0) {
            g_SaveStep = STEP_ASK;
            Save_ShowPrompt(menu, SAVE_ASK_REPLACE, 0, 1, 0xF);
            g_SaveListOn = 0;
        } else {
            g_SaveStep = STEP_TRANSFER;
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            Save_ShowPrompt(menu, SAVE_SAVING, 0, 0, 0xF);
            g_SaveListOn = 0;
            Save_MakeTitle(menu);
        }
        return;
    }
    /* ¿Sustituir? No, vuelve a comprobar; sí, borra la vieja (el paso siguiente guarda). */
    if (g_SavePrompt == SAVE_ASK_REPLACE && cmd == CMD_SELECT) {
        if (menu->cur->option == menu->cur->lastOption) {
            g_SaveStep = STEP_DETECT;
            g_SavePrompt = SAVE_NOTHING;
            g_SaveStepDelay = 7;
            g_SaveDelay = 7;
            Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
        } else {
            g_SaveStep = STEP_DELETE;
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            Save_ShowPrompt(menu, SAVE_SAVING, 0, 0, 0xF);
            g_SaveListOn = 0;
        }
        return;
    }
    if (g_SaveStepDelay > 0) {
        g_SaveStepDelay--;
    } else {
        Save_Step(menu);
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
    /* Guardada tras una misión, se sale sola a la pantalla de después de la misión. */
    if (g_SaveDone != 0 && g_SaveFromMission != 0 && g_SaveStepDelay < 7) {
        Fade_StartOut();
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg1);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg2);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg3);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg4);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg5);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg6);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg7);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg8);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg9);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg10);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg11);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveStep_Msg12);

extern char s_SaveStep_Msg1[];
extern char s_SaveStep_Msg2[];
extern char s_SaveStep_Msg3[];
extern char s_SaveStep_Msg4[];
extern char s_SaveStep_Msg6[];
extern char s_SaveStep_Msg7[];
extern char s_SaveStep_Msg9[];
extern char s_SaveStep_Msg5[];
extern char s_SaveStep_Msg8[];
extern char s_SaveStep_Msg10[];
extern char s_SaveStep_Msg11[];
extern char s_SaveStep_Msg12[];

/* Máquina de pasos de la pantalla de guardar (g_SaveStep), un paso por fotograma mientras no haya una orden de
 * tarjeta en curso: 0 detecta la tarjeta, 1 lee las cabeceras de los archivos (una por llamada) y monta la lista,
 * 8 y 9 esperan la elección vigilando que la tarjeta siga puesta, 3 formatea la tarjeta si sigue sin formato, 4
 * escribe la partida y 5 borra el archivo elegido y pasa a 4. Los pasos 2, 6 y 7 (esperar la orden, cerrar el archivo
 * y reiniciar la tarjeta) tienen su caso, pero nadie los pone. */
void Save_Step(Menu *menu) {
    s32 r;
    SaveData *data = menu->data;
    SaveData *o2 = data;

    if (g_CardBusy != 0) {
        return;
    }
    switch (g_SaveStep) {
    case STEP_DETECT:
        r = Card_Detect(0);
        if (r == CARD_BUSY) {
            break;
        }
        if (r == CARD_OK) {
            printf(s_SaveStep_Msg1);
            g_SaveStepDelay = 0x1E;
            g_SaveDelay = 0x1E;
            g_SaveStep = STEP_HEADERS;
        } else if (r == CARD_ERR_NO_CARD) {
            Save_ShowPrompt(menu, SAVE_NO_CARD, 0, 0, 0xF);
            printf(s_SaveStep_Msg2);
        } else if (r == CARD_ERR_UNFORMATTED) {
            Save_ShowPrompt(menu, SAVE_ASK_FORMAT, 0, 1, 0xF);
            printf(s_SaveStep_Msg3);
        } else if (r == CARD_NEW) {
            Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
            printf(s_SaveStep_Msg4);
        } else {
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            g_SaveStep = STEP_DETECT;
            Save_ShowPrompt(menu, SAVE_BAD_CARD, 0, 0, 0xF);
            PlaySfx(&o2->hdr, SFX_BACK);
            printf(s_SaveStep_Msg5);
        }
        break;
    case STEP_HEADERS:
        r = Card_LoadNextHeader(0);
        if (r == CARD_BUSY) {
            break;
        }
        if (r == CARD_OK) {
            if (g_CardDir.hdrDone != 0) {
                Save_ShowPrompt(menu, SAVE_NOTHING, 0, 0, 0xF);
                printf(s_SaveStep_Msg6);
                Save_BuildList(menu);
                {
                    s32 n = data->lineCount;

                    g_SaveStep = STEP_LIST;
                    Save_ShowPrompt(menu, SAVE_CHOOSE, 1, 0, n);
                }
            }
        } else {
            g_SaveStepDelay = 0xF;
            g_SaveDelay = 0xF;
            g_SaveStep = STEP_DETECT;
            Save_ShowPrompt(menu, SAVE_NOTHING, 0, 0, 0xF);
        }
        break;
    case STEP_LIST:
    case STEP_ASK:
        r = Card_Detect(0);
        if (r == CARD_ERR_START || r == CARD_BUSY || r == CARD_OK) {
            break;
        }
        g_SaveStepDelay = 0xF;
        g_SaveDelay = 0xF;
        g_SaveStep = STEP_DETECT;
        Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
        g_SaveListOn = 0;
        break;
    case STEP_POLL:
        if (Card_Poll() != 0) {
            printf(s_SaveStep_Msg7);
        }
        break;
    case STEP_FORMAT:
        r = Card_Detect(0);
        if (r == CARD_ERR_START || r == CARD_BUSY) {
            break;
        }
        if (r == CARD_ERR_UNFORMATTED) {
            if (Card_Format(0) != 0) {
                g_SaveStepDelay = 0x3C;
                g_SaveDelay = 0x3C;
                g_SaveStep = STEP_DETECT;
                Save_ShowPrompt(menu, SAVE_FORMAT_FAILED, 0, 0, 0xF);
                PlaySfx(&o2->hdr, SFX_BACK);
                printf(s_SaveStep_Msg5);
            } else {
                g_SaveStepDelay = 7;
                g_SaveDelay = 7;
                g_SaveStep = STEP_DETECT;
                Save_ShowPrompt(menu, SAVE_CHECKING, 0, 0, 0xF);
                printf(s_SaveStep_Msg8);
            }
        } else {
            printf(s_SaveStep_Msg9);
        }
        break;
    case STEP_TRANSFER:
        if (g_SaveFromMission != 0) {
            Progress_Update(1);
        }
        r = Card_SaveFile(0);
        if (r == CARD_BUSY) {
            break;
        }
        Card_Reset();
        if (r == CARD_OK) {
            g_UnsavedProgress = 0;
            g_SaveDone = 1;
            printf(s_SaveStep_Msg10);
            PlaySfx(&o2->hdr, SFX_ACCEPT);
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            g_SaveStep = STEP_DETECT;
            Save_ShowPrompt(menu, SAVE_SAVED, 0, 0, 0xF);
        } else {
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            g_SaveStep = STEP_DETECT;
            Save_ShowPrompt(menu, SAVE_FAILED, 0, 0, 0xF);
            PlaySfx(&o2->hdr, SFX_BACK);
            printf(s_SaveStep_Msg11);
        }
        break;
    case STEP_DELETE:
        if (Card_DeleteFile(0, g_SaveSlot, 0) == 0) {
            g_SaveStep = STEP_TRANSFER;
            g_SaveStepDelay = 7;
            g_SaveDelay = 7;
            Save_ShowPrompt(menu, SAVE_SAVING, 0, 0, 0xF);
            g_SaveListOn = 0;
            Save_MakeTitle(menu);
            printf(s_SaveStep_Msg12);
        } else {
            g_SaveStepDelay = 0x3C;
            g_SaveDelay = 0x3C;
            g_SaveStep = STEP_DETECT;
            Save_ShowPrompt(menu, SAVE_FAILED, 0, 0, 0xF);
            PlaySfx(&o2->hdr, SFX_BACK);
            Card_Reset();
            printf(s_SaveStep_Msg11);
        }
        break;
    case STEP_CLOSE:
        Card_Close();
        break;
    case STEP_RESET:
        Card_Reset();
        break;
    default:
        ASSERT_FAIL();
        break;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveBuildList_Item);

extern char s_SaveBuildList_Item[];
extern char s_SaveBuildList_Used[];
extern char s_SaveBuildList_Dbg[];

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveBuildList_Used);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveBuildList_Dbg);

/* Monta las líneas de la lista de archivos de la tarjeta (el título de cada partida o el texto de bloque ocupado). */
void Save_BuildList(Menu *menu) {
    char buf[0x40];
    char num[0x40];
    s32 i;
    u8 *np;
    SaveData *data = menu->data;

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
        if (StrCmpNoCase(buf, s_SaveBuildList_Item) == 0) {
            memcpy(buf, &g_CardDir.title[i][4], 10);
            buf[0xA] = 0;
            memcpy(np, &g_CardDir.title[i][0x10], 2);
            num[2] = 0;
            data->lineNum[i] = atol(np);
        } else {
            sprintf(buf, s_SaveBuildList_Used);
        }
        memcpy(data->lineName[i], buf, 10);
        printf(s_SaveBuildList_Dbg, data->lineName[i]);
        i++;
    }
    data->lineCount = g_CardDir.count + g_CardDir.freeBlocks;
}

/* Deshabilita todos los elementos y muestra solo el mensaje y las opciones pedidas. */
void Save_ShowPrompt(Menu *menu, s32 savePrompt, s32 showList, s32 ask, s32 count) {
    MenuItem *item;
    MenuImage *img;

    for (item = menu->first; item != NULL; item = item->next) {
        item->disabled = 1;
    }
    item = menu->backdrop;
    for (img = item->firstOption; img != NULL; img = img->next) {
        if (img->w == 0x309 || img->w == 0x378) {
            img->hidden = 1;
        }
    }
    /* Con pregunta, solo la fila del sí/no (id 15), con el «no» marcado; con la lista, sus `count` líneas y sus
       marcas; si no, el cursor al último elemento. */
    if ((u8) ask) {
        item = FindItemById(menu, 0xF);
        if ((menu->cur) != item) {
            item->disabled = 0;
            menu->cur = item;
            item->option = item->lastOption;
        }
    } else if ((u8) showList) {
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
        g_SaveListOn = 1;
    } else {
        menu->cur = menu->last;
    }
    /* El mensaje pedido, contado desde el primero del fondo. La función no devuelve nada. */
    if (savePrompt >= 0) {
        s32 k;

        item = menu->backdrop;
        k = 0;
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->w == 0x309) {
                k = img->index;
                break;
            }
        }
        img = FindOption(item, savePrompt + k);
        img->hidden = 0;
        g_SavePrompt = savePrompt;
    }
}

extern char s_SaveTitle_Blank[];
extern char s_SaveTitle_Fmt[];
extern char s_SaveTitle_Str[];
extern char s_SaveTitle_FileFmt[];

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveTitle_Blank);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveTitle_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveTitle_Str);
INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveTitle_FileFmt);

/* Monta el nombre del archivo y el título de la partida (nombre del jugador y porcentaje completado). */
void Save_MakeTitle(Menu *menu) {
    char name[0x10];
    char id[8];
    u8 tag[8];
    char buf[0x40];
    SaveData *data;
    s32 cnt;
    s32 i;
    s32 j;
    s32 pct;
    s32 n;
    s32 k;
    s32 next = 0;

    data = menu->data;
    memset(&g_CardFile, 0, sizeof(g_CardFile));
    sprintf(name, s_SaveTitle_Blank);
    /* El nombre del jugador, rellenado con espacios. */
    memcpy(name, g_GameOpts.name, strlen(g_GameOpts.name));
    /* Porcentaje: niveles con nota de los 24 (más el recién acabado si aún no la tenía), como mucho 99. */
    cnt = 0;
    i = 0;
    WHILE(i < 8) {
        k = g_Missions[i].slot;
        for (j = 0; j < 4; j++) {
            if (g_GameOpts.mis[k].lv[j].rating >= 0) {
                cnt++;
            }
        }
        i++;
    }
    k = g_Missions[g_LaunchMission].slot;
    if (g_GameOpts.mis[k].lv[g_LaunchLevel].rating < 0 && g_SaveFromMission != 0) {
        cnt++;
    }
    pct = (f32) cnt * 100.0f / 24.0f;
    if (pct >= 100) {
        pct = 99;
    }
    sprintf(g_CardFile.title, s_SaveTitle_Fmt, name, pct);
    /* Los datos son los primeros 0x780 bytes de GameOpts (hasta magicEnd) y el icono, el de la pantalla. */
    g_CardFile.data = &g_GameOpts;
    g_CardFile.size = 0x780;
    g_CardFile.offset = 0;
    g_CardFile.iconClut = data->iconClut;
    g_CardFile.icon0 = data->icon0;
    g_CardFile.icon1 = data->icon1;
    g_CardFile.icon2 = data->icon2;
    memset(id, 0, 6);
    memcpy(id, name, 6);
    /* El nombre del archivo lleva los 6 primeros caracteres del jugador y un número: uno más que el mayor de los
       archivos del juego con el mismo jugador. */
    n = 0;
    WHILE(n < g_CardDir.count) {
        memset(buf, 0, sizeof(buf));
        sprintf(buf, g_CardDir.ent[n].name);
        buf[0xC] = 0;
        if (StrCmpNoCase(buf, s_SaveBuildList_Item) == 0) {
            memset(tag, 0, 6);
            sprintf(tag, s_SaveTitle_Str, &g_CardDir.ent[n].name[0xC]);
            tag[6] = 0;
            if (StrCmpNoCase(tag, id) == 0) {
                u8 bad = 0;
                s32 d = 0;

                sprintf(buf, s_SaveTitle_Str, &g_CardDir.ent[n].name[0x12]);
                buf[3] = 0;
                for (; d < 3 && buf[d] != 0; d++) {
                    if ((u8) (buf[d] - '0') >= 10) {
                        bad = 1;
                        break;
                    }
                }
                if (bad == 0) {
                    s32 v = atol(buf);

                    if (v >= next) {
                        next = v + 1;
                    }
                }
            }
        }
        n++;
    }
    sprintf(&g_CardFile, s_SaveTitle_FileFmt, id, next);
}

/* Pantalla de guardar partida. Dibujo de la pantalla en cada fotograma. */
void SaveMenu_OnDraw(Menu *menu) {
    s32 i;
    MenuItem *L = menu->backdrop;
    SaveData *data = menu->data;
    MenuImage *a = FindOptionByTag(L, 0x8AE);
    MenuImage *b = FindOptionByTag(L, 0x457);
    MenuImage *c = FindOptionByTag(L, 0x1C);
    MenuImage *q = FindOptionByTag(L, 0x3E8);

    for (i = 0; i < 0x15; i++) {
        q->hidden = 1;
        q = q->next;
    }
    /* Como en la de cargar: títulos, porcentaje de la partida de la línea actual y su icono (a otro sitio de la
       VRAM). */
    if (g_SaveListOn != 0) {
        s32 k;
        s32 n;

        Save_DrawList(menu);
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

            setRECT(&r, 0x300, 0x100, 4, 0x10);
            LoadImage(&r, g_CardDir.hdr[k] + 0x80);
            setRECT(&r, 0x300, 0x118, 0x10, 1);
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

/* Dibuja las líneas de la lista de archivos letra a letra con la fuente de letras del fondo (un POLY_FT4 por letra). */
void Save_DrawList(Menu *menu) {
    SaveData *data;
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

/* Pantalla de guardar partida. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 SaveMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (g_SaveDelay > 0) {
        g_SaveDelay--;
        return 0;
    }
    /* Triángulo sale salvo mientras escribe o borra (STEP_TRANSFER, STEP_DELETE). */
    if ((u32) (g_SaveStep - 4) >= 2 && PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CMD_LEAVE;
    }
    /* En las preguntas (SAVE_ASK_FORMAT, SAVE_ASK_REPLACE), arriba y abajo cambian la opción; en la lista, la línea. */
    if ((u32) (g_SavePrompt - 9) < 2) {
        if (Any(BTN_UP, BTN_STICK_UP)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_LEFT;
        }
        if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_RIGHT;
        }
        if (PadHit(BTN_CROSS)) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_SELECT;
        }
    } else if (g_SaveStep == STEP_LIST) {
        if (Any(BTN_UP, BTN_STICK_UP)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_PREV;
        }
        if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_NEXT;
        }
        if (PadHit(BTN_CROSS)) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_SELECT;
        }
    }
    return 0;
}

extern char s_SaveOnCardDone_Msg[];

/* Callback de libmcrd. Marca la orden como terminada. */
void Save_OnCardDone(void) {
    g_CardBusy = 0;
    printf(s_SaveOnCardDone_Msg);
}

INCLUDE_RODATA("asm/shell/nonmatchings/save_menu", s_SaveOnCardDone_Msg);
