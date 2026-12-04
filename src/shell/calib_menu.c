/* Pantalla de calibrado del mando analógico. */
#include "game.h"

void CalibMenu_OnEnter(Menu *menu);
void CalibMenu_OnLeave(Menu *menu);
void CalibMenu_OnDestroy(Menu *menu);
void CalibMenu_OnCommand(Menu *menu, s32 cmd);
void Calib_PlaceMarker(Menu *menu, s32 sel, void *outX, void *outY);
void Calib_ShowHint(Menu *menu, s32 hint);
void Calib_ShowLabels(Menu *menu, s32 show);
void Calib_SetStep(Menu *menu, s32 calibStep);
void CalibMenu_OnDraw(Menu *menu);
s32 CalibMenu_OnInput(Menu *menu);
extern CalibSteps k_CalibSetStep_Tbl;
extern s32 g_CalibStep;
extern u8 *g_CalibRange;
extern u8 g_CalibLeaving;

extern char s_CalibScript[];
extern char s_CalibId[];

INCLUDE_RODATA("asm/shell/nonmatchings/calib_menu", s_CalibScript);
INCLUDE_RODATA("asm/shell/nonmatchings/calib_menu", s_CalibId);

/* Crea la pantalla de calibrado del mando analógico. Lee su guion .sst, instala sus manejadores y reserva sus datos. */
s32 CalibMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_CalibScript);
    menu = FindMenuByName(s_CalibId);
    menu->onEnter = CalibMenu_OnEnter;
    menu->onLeave = CalibMenu_OnLeave;
    menu->onDraw = CalibMenu_OnDraw;
    menu->onCommand = CalibMenu_OnCommand;
    menu->onInput = CalibMenu_OnInput;
    menu->onDestroy = CalibMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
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

INCLUDE_RODATA("asm/shell/nonmatchings/calib_menu", s_CalibRsc);

extern char s_CalibRsc[];

/* Pantalla de calibrado del mando analógico. Entrada en la pantalla: hace semitransparente (abr 0) la imagen 3 del
   fondo, carga sus recursos, oculta las ayudas (Calib_ShowHint 3), va al paso 0 y muestra los rótulos. */
void CalibMenu_OnEnter(Menu *menu) {
    CalibData *data = menu->data;
    MenuImage *opt = FindOption(menu->backdrop, 3);

    opt->semi = 1;
    opt->abr = 0;
    Screen_Enter(&data->hdr, s_CalibRsc);
    Calib_ShowHint(menu, 3);
    Calib_SetStep(menu, 0);
    Calib_ShowLabels(menu, 1);
    data->leaveDelay = 0;
    g_CalibLeaving = 0;
}

/* Pantalla de calibrado del mando analógico. Salida de la pantalla. Libera los recursos cargados. */
void CalibMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de calibrado del mando analógico. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void CalibMenu_OnDestroy(Menu *menu) {
    CalibMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de calibrado del mando analógico. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV,
   CMD_NEXT), aceptar el calibrado (CALIB_ACCEPT), repetirlo (CALIB_RETRY) o salir (CMD_LEAVE). */
void CalibMenu_OnCommand(Menu *menu, s32 cmd) {
    s32 v;
    CalibData *data = menu->data;
    CalibData *s = data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        g_pCurMenu = menu->cur->link;
        return;
    }
    /* Esperas: la de salida y la que deja ver un aviso. */
    if (data->leaveDelay > 0) {
        data->leaveDelay--;
        return;
    }
    if (data->hdr.inputDelay > 0) {
        Calib_ShowLabels(menu, 0);
        data->hdr.inputDelay--;
        return;
    }
    Calib_ShowHint(menu, 3);
    Calib_ShowLabels(menu, 1);
    /* Tras la última posición se vuelve al paso 0 (elegir palanca); con la izquierda recién hecha, a la derecha. */
    if (data->advance != 0) {
        data->advance = 0;
        Calib_SetStep(menu, 0);
        if (g_CalibStick == 0 && menu != NULL && menu->first != NULL) {
            Next(menu);
        }
    }
    if (g_CalibLeaving != 0) {
        Calib_ShowHint(menu, 3);
        Calib_SetStep(menu, 0);
        Calib_ResetRange();
        Fade_StartOut();
        return;
    }
    /* Si el mando deja de ser analógico, se sale. */
    v = g_PadType[g_CurPlayer];
    if (v != PADTYPE_ANALOG) {
        g_CalibLeaving = 1;
        s->leaveDelay = 0xF;
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    /* Paso 1: el marcador sigue a la palanca y guarda su posición para la casilla actual (g_CalibRange: x e y de
       cada una). */
    if (g_CalibStep == v) {
        u8 *a;
        u8 *b;

        if (cmd == CALIB_RETRY) {
            Calib_ShowHint(menu, 3);
            Calib_SetStep(menu, 1);
            Calib_ResetRange();
            return;
        }
        a = NULL;
        b = a;
        v = menu->cur->id;
        if (v == 2) {
            a = g_CalibRange;
            b = a + 1;
        } else if (v == 3) {
            a = g_CalibRange + 2;
            b = g_CalibRange + 3;
        } else if (v == 4) {
            a = g_CalibRange + 4;
            b = g_CalibRange + 5;
        } else if (v == 5) {
            a = g_CalibRange + 6;
            b = g_CalibRange + 7;
        } else if (v == 6) {
            a = g_CalibRange + 8;
            b = g_CalibRange + 9;
        } else {
            ASSERT_FAIL();
        }
        Calib_PlaceMarker(menu, g_CalibStick, a, b);
    }
    /* Aceptar: en el paso 0 elige palanca; en el 1, da por buena la posición si está en su sitio (2 centro, 3 arriba
       a la izquierda, 4 arriba a la derecha, 5 abajo a la derecha, 6 abajo a la izquierda) y pasa a la siguiente; si
       no, aviso. */
    if (cmd == CALIB_ACCEPT) {
        if (g_CalibStep == 0) {
            v = menu->cur->id;
            if (v == 0) {
                g_CalibStick = 0;
            } else if (v == 1) {
                g_CalibStick = v;
            } else {
                ASSERT_FAIL();
            }
            Calib_SetStep(menu, 1);
            Calib_ResetRange();
        } else {
            v = menu->cur->id;
            if (v == 2) {
                if (g_CalibRange[0] >= 0x6C && g_CalibRange[0] < 0x95 && g_CalibRange[1] >= 0x6C &&
                    g_CalibRange[1] < 0x95) {
                    PlaySfx(&data->hdr, SFX_ACCEPT);
                    if (menu != NULL && menu->first != NULL) {
                        Next(menu);
                    }
                } else {
                    PlaySfx(&data->hdr, SFX_BACK);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 5);
                    data->hdr.inputDelay = 0x3C;
                }
            }
            else if (v == 3) {
                if (g_CalibRange[2] < 0x15 && g_CalibRange[3] < 0x15) {
                    PlaySfx(&data->hdr, SFX_ACCEPT);
                    if (menu != NULL && menu->first != NULL) {
                        Next(menu);
                    }
                } else {
                    PlaySfx(&data->hdr, SFX_BACK);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 5);
                    data->hdr.inputDelay = 0x3C;
                }
            }
            else if (v == 4) {
                if (g_CalibRange[4] >= 0xEB && g_CalibRange[5] < 0x15) {
                    PlaySfx(&data->hdr, SFX_ACCEPT);
                    if (menu != NULL && menu->first != NULL) {
                        Next(menu);
                    }
                } else {
                    PlaySfx(&data->hdr, SFX_BACK);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 5);
                    data->hdr.inputDelay = 0x3C;
                }
            }
            else if (v == 5) {
                if (g_CalibRange[6] >= 0xEB && g_CalibRange[7] >= 0xEB) {
                    PlaySfx(&data->hdr, SFX_ACCEPT);
                    if (menu != NULL && menu->first != NULL) {
                        Next(menu);
                    }
                } else {
                    PlaySfx(&data->hdr, SFX_BACK);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 5);
                    data->hdr.inputDelay = 0x3C;
                }
            }
            else if (v == 6) {
                if (g_CalibRange[8] < 0x15 && g_CalibRange[9] >= 0xEB) {
                    PlaySfx(&data->hdr, SFX_ACCEPT);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 6);
                    data->hdr.inputDelay = 0x3C;
                    s->advance = 1;
                } else {
                    PlaySfx(&data->hdr, SFX_BACK);
                    Calib_ShowHint(menu, 3);
                    Calib_ShowHint(menu, 5);
                    data->hdr.inputDelay = 0x3C;
                }
            }
        }
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
}

/* Pone el marcador de la pantalla de calibrado en la posición del stick elegido (escala 0-255 al rectángulo de la tabla del menú). */
void Calib_PlaceMarker(Menu *menu, s32 sel, void *outX, void *outY) {
    u8 x;
    u8 y;
    s32 a;
    s32 b;
    s32 *data = ((s32 *) menu->table->data);
    MenuImage *img = FindOption(menu->backdrop, 4);

    img->hidden = 0;
    if (g_CurPlayer == 0) {
        if (sel == 0) {
            x = g_Pad1LeftX;
            y = g_Pad1LeftY;
        } else {
            x = g_Pad1RightX;
            y = g_Pad1RightY;
        }
    } else if (sel == 0) {
        x = g_Pad2LeftX;
        y = g_Pad2LeftY;
    } else {
        x = g_Pad2RightX;
        y = g_Pad2RightY;
    }
    *(u8 *) outX = x;
    *(u8 *) outY = y;
    a = (s32) ((f32) (x * (data[2] - data[0])) / 255.0f) + data[0];
    b = (s32) ((f32) (y * (data[3] - data[1])) / 255.0f) + data[1];
    img->x = a;
    img->y = b;
}

/* Elige el bloque de calibrado del mando y stick actuales y lo deja en el rango por defecto. */
void Calib_ResetRange(void) {
    u8 *calibRange;

    if (g_CurPlayer == 0) {
        if (g_CalibStick == 0) {
            g_CalibRange = &g_GameOpts.p1Pad1CenterX;
        } else {
            g_CalibRange = &g_GameOpts.p1Pad2CenterX;
        }
    } else if (g_CalibStick == 0) {
        g_CalibRange = &g_GameOpts.p2Pad1CenterX;
    } else {
        g_CalibRange = &g_GameOpts.p2Pad2CenterX;
    }
    /* El centro (128, 128) y las cuatro esquinas desde (0, 0), en el sentido de las agujas del reloj. */
    calibRange = g_CalibRange;
    calibRange[1] = 0x80;
    calibRange[0] = 0x80;
    calibRange[2] = 0;
    calibRange[3] = 0;
    calibRange[4] = 0xFF;
    calibRange[5] = 0;
    calibRange[6] = 0xFF;
    calibRange[7] = 0xFF;
    calibRange[8] = 0;
    calibRange[9] = 0xFF;
}

/* Muestra una de las imágenes de ayuda del fondo, o con 3 oculta todas las de ese tipo. */
void Calib_ShowHint(Menu *menu, s32 hint) {
    MenuImage *image;
    MenuItem *item = menu->backdrop;

    if (hint != 3) {
        image = FindOption(item, hint);
        image->hidden = 0;
    } else {
        for (image = item->firstOption; image != NULL; image = image->next) {
            if (image->w == 0x309) {
                image->hidden = 1;
            }
        }
    }
}

/* Muestra u oculta los rótulos de los elementos de la pantalla de calibrado. */
void Calib_ShowLabels(Menu *menu, s32 show) {
    MenuItem *item = menu->first;

    for (; item != NULL; item = item->next) {
        MenuImage *image = item->label;

        if (image->w == 0x309) {
            if (show & 0xFF) {
                image->hidden = 0;
            } else {
                image->hidden = 1;
            }
        }
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/calib_menu", k_CalibSetStep_Tbl);

/* Activa los elementos del paso de calibrado indicado según la tabla y coloca el cursor. */
void Calib_SetStep(Menu *menu, s32 calibStep) {
    CalibSteps t = k_CalibSetStep_Tbl;
    s32 i;
    MenuItem *item = menu->first;

    for (i = 0; i < 7; i++) {
        item->disabled = t.on[calibStep][i] == 0;
        item = item->next;
    }
    g_CalibStep = calibStep;
    if (calibStep == 0) {
        menu->cur = menu->first;
    } else {
        menu->cur = (FindItemById(menu, 2));
    }
}

/* Pantalla de calibrado del mando analógico. Dibujo de la pantalla en cada fotograma; con el cursor en el elemento 2 o
   siguientes, muestra la imagen de la palanca que se calibra (etiqueta 0x378 la izquierda, 0x3E7 la derecha, por
   g_CalibStick); si no, oculta las dos. */
void CalibMenu_OnDraw(Menu *menu) {
    ScreenData *data;
    MenuImage *a;
    MenuImage *b;
    MenuItem *list = menu->backdrop;

    data = menu->data;
    a = FindOptionByTag(list, 0x378);
    b = FindOptionByTag(list, 0x3E7);
    b->hidden = 1;
    a->hidden = 1;
    if (menu->cur->id >= 2) {
        if (g_CalibStick == 0) {
            a->hidden = 0;
            b->hidden = 1;
        } else {
            b->hidden = 0;
        }
    }
    Screen_Draw(data, 0);
}

/* Pantalla de calibrado del mando analógico. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 CalibMenu_OnInput(Menu *menu) {
    s32 calibStick;
    CalibData *data = menu->data;

    if (data->hdr.inputDelay > 0 || data->leaveDelay > 0) {
        return 0;
    }
    if (g_InputEnabled == 0) {
        return 0;
    }
    /* Solo cuenta el mando del jugador que se calibra (el 1 aquí, el 2 abajo, igual). */
    if (g_CurPlayer == 0) {
        if (Any(BTN1_START, BTN1_CROSS)) {
            if (g_CalibStep == 0) {
                PlaySfx(&data->hdr, SFX_ACCEPT);
            }
            return CALIB_ACCEPT;
        }
        /* Triángulo: fuera de la calibración sale; en ella, la anula y vuelve al principio en el mismo stick. */
        if (PadHit(BTN1_TRIANGLE)) {
            PlaySfx(&data->hdr, SFX_BACK);
            if (g_CalibStep == 0) {
                return CMD_LEAVE;
            }
            calibStick = g_CalibStick;
            Calib_ResetRange();
            Calib_ShowHint(menu, 3);
            Calib_SetStep(menu, 0);
            if (calibStick == 1 && menu != NULL && menu->first != NULL) {
                Next(menu);
            }
            return 0;
        }
        /* Select repite el paso de los extremos; en él no se mueve el cursor. */
        if (PadHit(BTN1_SELECT) && g_CalibStep == 1) {
            PlaySfx(&data->hdr, SFX_BACK);
            return CALIB_RETRY;
        }
        if (g_CalibStep != 0) {
            return 0;
        }
        if (Any(BTN1_LEFT, BTN1_STICK_LEFT)) {
            PlaySfx(&data->hdr, SFX_MOVE);
            return CMD_PREV;
        }
        if (Any(BTN1_RIGHT, BTN1_STICK_RIGHT)) {
            PlaySfx(&data->hdr, SFX_MOVE);
            return CMD_NEXT;
        }
        return 0;
    }
    if (Any(BTN2_START, BTN2_CROSS)) {
        if (g_CalibStep == 0) {
            PlaySfx(&data->hdr, SFX_ACCEPT);
        }
        return CALIB_ACCEPT;
    }
    if (PadHit(BTN2_TRIANGLE)) {
        PlaySfx(&data->hdr, SFX_BACK);
        if (g_CalibStep == 0) {
            return CMD_LEAVE;
        }
        calibStick = g_CalibStick;
        Calib_ResetRange();
        Calib_ShowHint(menu, 3);
        Calib_SetStep(menu, 0);
        if (calibStick == 1 && menu != NULL && menu->first != NULL) {
            Next(menu);
        }
        return 0;
    }
    if (PadHit(BTN2_SELECT) && g_CalibStep == 1) {
        PlaySfx(&data->hdr, SFX_BACK);
        return CALIB_RETRY;
    }
    if (g_CalibStep != 0) {
        return 0;
    }
    if (Any(BTN2_LEFT, BTN2_STICK_LEFT)) {
        PlaySfx(&data->hdr, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN2_RIGHT, BTN2_STICK_RIGHT)) {
        PlaySfx(&data->hdr, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}
