/* Pantalla de contraseñas. */
#include "game.h"

/* Una contraseña: lo que hace al acertarla y su texto. */
typedef struct Code {
    void (*run)(Menu *menu, s32 code); /* 0x0: recibe la pantalla y el índice de la contraseña */
    char text[12]; /* 0x4 */
} Code;

s32 strcmp(const char *a, const char *b);
void EnigmaMenu_OnEnter(Menu *menu);
void EnigmaMenu_OnDestroy(Menu *menu);
void EnigmaMenu_OnCommand(Menu *menu, s32 cmd);
void Enigma_PressKey(Menu *menu);
void Enigma_Submit(Menu *menu);
s32 Enigma_FindCode(Menu *unused, char *code);
void EnigmaMenu_OnDraw(Menu *menu);
s32 EnigmaMenu_OnInput(Menu *menu);
extern s32 g_EnigmaLen;
extern char g_EnigmaText[];
extern u8 g_EnigmaBonus;
extern Code g_Codes[];
extern s32 g_EnigmaBlinkTimer;
extern u8 g_EnigmaBlinkOn;
extern s32 g_EnigmaBlinks;
extern u8 g_EnigmaBad;
extern u8 g_EnigmaOk;
extern u8 g_AllCodesArmed;

extern char s_EnigmaScript[];
void EnigmaMenu_OnLeave(Menu *menu);
extern char s_EnigmaId[];

INCLUDE_RODATA("asm/shell/nonmatchings/enigma_menu", s_EnigmaScript);
INCLUDE_RODATA("asm/shell/nonmatchings/enigma_menu", s_EnigmaId);

/* Crea la pantalla de contraseñas. Lee su guion .sst, instala sus manejadores y reserva sus datos, y desarma la
   contraseña 0x3B (g_AllCodesArmed a 0). */
s32 EnigmaMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_EnigmaScript);
    menu = FindMenuByName(s_EnigmaId);
    menu->onEnter = EnigmaMenu_OnEnter;
    menu->onLeave = EnigmaMenu_OnLeave;
    menu->onDraw = EnigmaMenu_OnDraw;
    menu->onCommand = EnigmaMenu_OnCommand;
    menu->onInput = EnigmaMenu_OnInput;
    menu->onDestroy = EnigmaMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(sizeof(ScreenData));
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    g_AllCodesArmed = 0;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/enigma_menu", s_EnigmaRsc);

extern char s_EnigmaRsc[];

/* Pantalla de contraseñas. Entrada en la pantalla: carga sus recursos, vacía la contraseña tecleada (g_EnigmaText,
   g_EnigmaLen), oculta las seis imágenes de acierto y de error del fondo (0x1D a 0x22) y borra g_EnigmaBad, g_EnigmaOk y
   g_EnigmaBonus. */
void EnigmaMenu_OnEnter(Menu *menu) {
    s32 i;
    u8 *p;

    Screen_Enter(menu->data, s_EnigmaRsc);
    i = 0xA;
    p = g_EnigmaText + i;
    g_EnigmaLen = 0;
    for (; i >= 0; p--) {
        *p = 0;
        i--;
    }
    (FindOption(menu->backdrop, 0x1D))->hidden = 1;
    (FindOption(menu->backdrop, 0x1F))->hidden = 1;
    (FindOption(menu->backdrop, 0x1E))->hidden = 1;
    (FindOption(menu->backdrop, 0x20))->hidden = 1;
    (FindOption(menu->backdrop, 0x22))->hidden = 1;
    (FindOption(menu->backdrop, 0x21))->hidden = 1;
    g_EnigmaBad = 0;
    g_EnigmaOk = 0;
    g_EnigmaBonus = 0;
}

extern char s_EnigmaLeave_Item[];

/* Pantalla de contraseñas. Salida de la pantalla: quita la textura de las letras tecleadas (las imágenes de
   «m_letters_dummy») y libera los recursos cargados. */
void EnigmaMenu_OnLeave(Menu *menu) {
    MenuImage *img;

    for (img = FindItemByName(menu, s_EnigmaLeave_Item)->firstOption; img != NULL; img = img->next) {
        img->tex = NULL;
    }
    Screen_Leave(menu->data);
}

/* Pantalla de contraseñas. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void EnigmaMenu_OnDestroy(Menu *menu) {
    EnigmaMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/enigma_menu", s_EnigmaLeave_Item);
INCLUDE_RODATA("asm/shell/nonmatchings/enigma_menu", s_EnigmaCmd_DwiEmpId);

extern char s_EnigmaCmd_DwiEmpId[];

/* Pantalla de contraseñas. Atiende la orden que devolvió OnInput: mover el cursor por el teclado (CMD_UP, CMD_DOWN,
   CMD_LEFT, CMD_RIGHT), pulsar la tecla (CMD_PRESS) o salir (CMD_LEAVE). */
void EnigmaMenu_OnCommand(Menu *menu, s32 cmd) {
    s32 i;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (g_EnigmaBonus != 0) {
            SetCurMenu(FindMenuByName(s_EnigmaCmd_DwiEmpId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    /* Contraseña buena: el aviso cambia cinco veces (cada 6 fotogramas) hasta quedar oculto y se aplica; mala, lo
       mismo con su aviso y se esconde. */
    if (g_EnigmaOk != 0) {
        if (g_EnigmaBlinkTimer-- <= 0) {
            g_EnigmaBlinkOn = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x1D))->hidden = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x1F))->hidden = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x1E))->hidden = g_EnigmaBlinkOn == 0;
            g_EnigmaBlinks++;
            g_EnigmaBlinkTimer = 5;
        }
        if (g_EnigmaBlinks >= 5) {
            Enigma_Submit(menu);
            Fade_StartOut();
        }
        return;
    }
    if (g_EnigmaBad != 0) {
        if (g_EnigmaBlinkTimer-- <= 0) {
            g_EnigmaBlinkOn = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x20))->hidden = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x22))->hidden = g_EnigmaBlinkOn == 0;
            (FindOption(menu->backdrop, 0x21))->hidden = g_EnigmaBlinkOn == 0;
            g_EnigmaBlinks++;
            g_EnigmaBlinkTimer = 5;
        }
        if (g_EnigmaBlinks >= 5) {
            (FindOption(menu->backdrop, 0x20))->hidden = 1;
            (FindOption(menu->backdrop, 0x22))->hidden = 1;
            (FindOption(menu->backdrop, 0x21))->hidden = 1;
            g_EnigmaBad = 0;
        }
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_RIGHT) {
        Right(menu->cur);
    }
    if (cmd == CMD_LEFT) {
        Left(menu->cur);
    }
    /* El teclado es una cuadrícula de 9 o 10 teclas por fila recorrida como lista: arriba y abajo son 9 o 10 pasos a
       la izquierda o a la derecha según la fila. */
    if (cmd == CMD_DOWN) {
        if (menu->cur->option->next == NULL) {
            i = 0;
            WHILE(i < 9) {
                Right(menu->cur);
                i++;
            }
        } else {
            i = 0;
            WHILE(i < 9) {
                Right(menu->cur);
                i++;
            }
            if (menu->cur->option->index < 9) {
                Right(menu->cur);
            } else if (menu->cur->option->next == NULL) {
                Right(menu->cur);
            }
        }
    }
    if (cmd == CMD_PRESS) {
        Enigma_PressKey(menu);
    }
    if (cmd == CMD_UP) {
        MenuImage *img = menu->cur->option;

        if (img->next == NULL) {
            i = 0;
            WHILE(i < 9) {
                Left(menu->cur);
                i++;
            }
            Left(menu->cur);
        } else {
            if (img->index < 9) {
                Left(menu->cur);
            }
            i = 0;
            WHILE(i < 9) {
                Left(menu->cur);
                i++;
            }
        }
    }
}

/* Atiende la tecla elegida en la máquina Enigma (borrar, letra o aceptar) y actualiza las letras en pantalla. */
void Enigma_PressKey(Menu *menu) {
    MenuImage *p;
    s32 c;
    MenuImage *option;
    MenuImage *v = menu->cur->option;
    ScreenData *data = menu->data;
    s32 index = v->index;

    /* Borrar: quita la última letra (con las 10 llenas, la décima). */
    if (index == 0x12) {
        if (g_EnigmaLen < 9 || g_EnigmaText[g_EnigmaLen] == 0) {
            s32 t = 0;

            if (g_EnigmaLen > 0) {
                t = g_EnigmaLen - 1;
            }
            g_EnigmaLen = t;
        }
        g_EnigmaText[g_EnigmaLen] = 0;
        option = FindOption((FindItemByName(menu, s_EnigmaLeave_Item)), g_EnigmaLen);
        option->tex = 0;
        return;
    }
    /* Aceptar: con un código válido, sus tres imágenes y el sonido de acierto; si no, las de error, y se desarma
       la contraseña 0x3B (g_AllCodesArmed); las dos parpadean. */
    if (index == 0x1B) {
        if (Enigma_FindCode(menu, g_EnigmaText) >= 0) {
            (FindOption(menu->backdrop, 0x1D))->hidden = 0;
            (FindOption(menu->backdrop, 0x1F))->hidden = 0;
            (FindOption(menu->backdrop, 0x1E))->hidden = 0;
            PlaySfx(data, 0x10);
            g_EnigmaOk = 1;
            g_EnigmaBad = 0;
        } else {
            (FindOption(menu->backdrop, 0x20))->hidden = 0;
            (FindOption(menu->backdrop, 0x22))->hidden = 0;
            (FindOption(menu->backdrop, 0x21))->hidden = 0;
            PlaySfx(data, 0x16);
            g_EnigmaOk = 0;
            g_EnigmaBad = 1;
            g_AllCodesArmed = 0;
        }
        g_EnigmaBlinkTimer = 5;
        g_EnigmaBlinkOn = 1;
        g_EnigmaBlinks = 0;
        return;
    }
    {
        MenuItem *item = menu->backdrop;

        /* Una letra: el código de la tecla y, en la pantalla, la imagen de esa letra del fondo; como mucho 10. */
        c = v->w;
        g_EnigmaText[g_EnigmaLen] = c;
        p = item->firstOption;
    }
    WHILE(p != NULL) {
        if (p->h == 0x309 && p->w == c) {
            option = FindOption((FindItemByName(menu, s_EnigmaLeave_Item)), g_EnigmaLen);
            option->tex = p->tex;
            break;
        }
        p = p->next;
    }
    g_EnigmaLen++;
    if (g_EnigmaLen >= 10) {
        g_EnigmaLen = 9;
    }
}

/* Busca la contraseña tecleada y llama a su manejador de la tabla g_Codes. */
void Enigma_Submit(Menu *menu) {
    s32 r = Enigma_FindCode(menu, g_EnigmaText);

    g_Codes[r].run(menu, r);
}

/* Índice de la contraseña en la tabla (-1 si no está). La 0x3C (CAPTAINDYE) solo vale si ningún nivel tiene nota
 * (partida sin jugar) y la 0x3B solo armada por la 0x3A. */
s32 Enigma_FindCode(Menu *unused, char *code) {
    s32 k;
    s32 i = 0;
    MisEntry *missions = g_Missions;
    char *text = g_Codes[0].text;

    WHILE(i < 0x3D) {
        if (strcmp(code, text) == 0) {
            if (i == 0x3C) {
                s32 j = 0;
                GameOpts *opts = &g_GameOpts;
                MisEntry *e = missions;

                WHILE(j < 8) {
                    /* Algún nivel evaluado: no vale. Es `opts->mis[e->slot].lv[k].rating`, con el desplazamiento sumado
                       aparte (con los índices, gcc suma la base en otro orden). */
                    for (k = 0; k < 4; k++) {
                        if (*(s16 *) ((u8 *) &opts->mis[0].lv[0].rating
                                      + (e->slot * sizeof(MisRec) + k * sizeof(LevelRec))) >= 0) {
                            return -1;
                        }
                    }
                    e++;
                    j++;
                }
                return i;
            }
            if (i != 0x3B || g_AllCodesArmed != 0) {
                return i;
            }
        }
        text += sizeof(Code);
        i++;
    }
    return -1;
}

/* Contraseñas 0x10 a 0x13: van a los créditos (g_EnigmaBonus) con 1, 2, 0 o 3 en g_CreditsBonus. */
void Code_SetBonus(s32 unused, s32 code) {
    g_EnigmaBonus = 1;
    switch (code) {                                 /* irregular */
    case 16:
        g_CreditsBonus = 1;
        return;
    case 17:
        g_CreditsBonus = 2;
        return;
    case 19:
        g_CreditsBonus = 3;
        return;
    default:
        g_CreditsBonus = 0;
        return;
    }
}

/* Contraseñas 0 a 7: encienden su bit de los trucos (GameOpts.cheats). */
void Code_SetCheat(s32 unused, s32 bit) {
    g_GameOpts.cheats |= 1 << bit;
}

/* Contraseñas 8 a 0xF, que marcan una misión como completada (con el índice en `slot`: dentro del corchete, gcc
   suma la base en otro orden). */
void Code_CompleteMission(s32 unused, s32 code) {
    s32 slot;

    code -= 8;
    slot = g_Missions[code].slot;
    g_GameOpts.mis[slot].done = 1;
}

/* Contraseñas 0x14 a 0x1B, que abren el primer nivel de una misión (LevelRec.open); la de índice 6, que no está
   en la campaña, no hace nada. */
void Code_OpenMission(s32 unused, s32 code) {
    s32 i = code - 0x14;

    if (i != 6) {
        s32 k = g_Missions[i].slot;

        g_GameOpts.mis[k].lv[0].open = 1;
    }
}

/* Contraseñas 0x1C a 0x37, que encienden los bits 0 a 27 de GameOpts.unlocked. */
void Code_Unlock(s32 unused, s32 code) {
    code -= 0x1C;
    g_GameOpts.unlocked |= 1 << code;
}

/* Contraseñas 0x38 y 0x39, que encienden los bits 5 y 6 de GameOpts.mpStages (el índice menos 0x33). */
void Code_OpenMpStage(s32 unused, s32 code) {
    code -= 0x33;
    g_GameOpts.mpStages |= 1 << code;
}

/* Contraseñas 0x3A y 0x3B: la 0x3A arma la 0x3B, que ejecuta las 0x3A primeras (la rama de otro índice no se
 * alcanza: la 0x3C es Code_SetMedalCode). */
void Code_All(Menu *menu, s32 code) {
    s32 i;

    if (code == 0x3A) {
        g_AllCodesArmed = 1;
    } else if (code == 0x3B) {
        if (g_AllCodesArmed != 0) {
            for (i = 0; i < 0x3A; i++) {
                g_Codes[i].run(menu, i);
            }
        }
    } else {
        for (i = 0; i < 0x3A; i++) {
            g_Codes[i].run(menu, i);
        }
    }
}

/* Contraseña: pone a 1 GameOpts.medalCode, que en la condición de MEDAL_DWI cuenta como tener todas las misiones con la
   mejor nota (numAll >= 7) y en LEVEL hace que Player_NewLife dé la salud guardada del nivel (LevelRec.health) en vez
   de 128. */
void Code_SetMedalCode(void) {
    g_GameOpts.medalCode = 1;
}

/* Pantalla de contraseñas. Dibujo de la pantalla en cada fotograma. */
void EnigmaMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de contraseñas. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 EnigmaMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
        if (Any(BTN_CROSS, BTN_START)) {
            s32 k = menu->cur->option->index;

            if (k == 0x12) {
                PlaySfx(data, 0x11);
            } else if (k != 0x1B) {
                PlaySfx(data, 0xF);
            }
            return CMD_PRESS;
        }
        if (Any(BTN_UP, BTN_STICK_UP)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_UP;
        }
        if (Any(BTN_DOWN, BTN_STICK_DOWN)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_DOWN;
        }
        if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_LEFT;
        }
        if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_RIGHT;
        }
    }
    return 0;
}
