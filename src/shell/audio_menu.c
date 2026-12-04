/* Pantalla de sonido. */
#include "game.h"

void AudioMenu_OnEnter(Menu *menu);
void AudioMenu_OnLeave(Menu *menu);
void AudioMenu_OnDestroy(Menu *menu);
void AudioMenu_OnCommand(Menu *menu, s32 cmd);
void AudioMenu_OnDraw(Menu *menu);
s32 AudioMenu_OnInput(Menu *menu);
extern s8 g_AudioUnused;
extern s32 g_AudioDir0;
extern s32 g_AudioDir1;

INCLUDE_RODATA("asm/shell/nonmatchings/audio_menu", s_AudioScript);
INCLUDE_RODATA("asm/shell/nonmatchings/audio_menu", s_AudioId);

extern char s_AudioScript[];
extern char s_AudioId[];

/* Crea la pantalla de sonido. Lee su guion .sst, instala sus manejadores y reserva sus datos, y enlaza sus cuatro filas
   con los volúmenes, el estéreo y el fondo de GameOpts; los dos volúmenes, que aceptar sube y baja
   (g_AudioDir0/1), empiezan subiendo. */
s32 AudioMenu_Create(void) {
    char *name;
    Menu *menu;
    MenuItem *backdrop;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_AudioScript);
    menu = NULL;
    name = s_AudioId;
    menu = FindMenuByName(name);
    menu->onEnter = AudioMenu_OnEnter;
    menu->onLeave = AudioMenu_OnLeave;
    menu->onDraw = AudioMenu_OnDraw;
    menu->onCommand = AudioMenu_OnCommand;
    menu->onInput = AudioMenu_OnInput;
    menu->onDestroy = AudioMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    /* Las cuatro filas enlazadas a los volúmenes de efectos y música, el estéreo y el fondo (música y ambiente, o solo
       ambiente); la del fondo siempre habilitada y ocultas dos imágenes del fondo. */
    (FindItemById(menu, 0))->pOption = &g_GameOpts.sfxVolume;
    (FindItemById(menu, 1))->pOption = &g_GameOpts.musicVolume;
    (FindItemById(menu, 2))->pOption = &g_GameOpts.sfxStatus;
    (FindItemById(menu, 3))->pOption = &g_GameOpts.ambienceOnly;
    g_AudioUnused = 1;
    {
        MenuItem *t = FindItemById(menu, 3);

        backdrop = menu->backdrop;
        t->disabled = 0;
    }
    {
        MenuImage *img = FindOption(backdrop, 3);

        img->hidden = 1;
        img = FindOption(backdrop, 4);
        img->hidden = 1;
    }
    g_AudioDir0 = 1;
    g_AudioDir1 = 1;
    return 0;
}

extern char s_AudioRsc[];

/* Pantalla de sonido. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void AudioMenu_OnEnter(Menu *menu) {
    LeaveData *data2;

    data2 = menu->data;
    Screen_Enter(&data2->hdr, s_AudioRsc);
    data2->leaving = 0;
}

/* Pantalla de sonido. Salida de la pantalla. Libera los recursos cargados. */
void AudioMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de sonido. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void AudioMenu_OnDestroy(Menu *menu) {
    AudioMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Pantalla de sonido. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT), cambiar la opción
   de la fila (AUDIO_CHANGE) o salir (CMD_LEAVE). */
void AudioMenu_OnCommand(Menu *menu, s32 cmd) {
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
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    /* Aceptar en un volumen lo sube y, llegado al máximo, lo baja (y al revés), aplicándolo al momento; en las otras
       filas pasa a la opción siguiente. */
    if (cmd == AUDIO_CHANGE) {
        MenuItem *item = menu->cur;
        s32 v = item->id;

        if (v == 0) {
            if (g_AudioDir0 == 1) {
                if (item->option->next == NULL) {
                    g_AudioDir0 = 0;
                    Left(menu->cur);
                } else {
                    Right(menu->cur);
                }
            } else {
                if (item->option->prev == NULL) {
                    g_AudioDir0 = 1;
                    Right(menu->cur);
                } else {
                    Left(menu->cur);
                }
            }
            Snd_ApplyOptions();
            return;
        }
        if (v == 1) {
            if (g_AudioDir1 == 1) {
                if (item->option->next == NULL) {
                    g_AudioDir1 = 0;
                    Left(menu->cur);
                } else {
                    Right(menu->cur);
                }
            } else {
                if (item->option->prev == NULL) {
                    g_AudioDir1 = 1;
                    Right(menu->cur);
                } else {
                    Left(menu->cur);
                }
            }
            Snd_ApplyOptions();
            return;
        }
        Right(menu->cur);
    }
}

/* Pantalla de sonido. Dibujo de la pantalla en cada fotograma. */
void AudioMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de sonido. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 AudioMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        if (Any(BTN_START, BTN_CROSS)) {
            u32 k = menu->cur->id;

            if (k - 2 < 2) {
                PlaySfx(data, 0xB);
            } else if (k < 2) {
                PlaySfx(data, 0xE);
            }
            return AUDIO_CHANGE;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_LEAVE;
        }
        if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_PREV;
        }
        if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
            PlaySfx(data, SFX_MOVE);
            return CMD_NEXT;
        }
    }
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/audio_menu", s_AudioRsc);
