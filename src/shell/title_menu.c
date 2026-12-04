/* Pantalla de título. */
#include "game.h"

void TitleMenu_OnEnter(Menu *menu, s32 unused);
void TitleMenu_OnLeave(Menu *menu);
void TitleMenu_OnDestroy(Menu *menu);
void Title_EnableItems(Menu *menu);
void TitleMenu_OnCommand(Menu *menu, s32 cmd);
void TitleMenu_OnDraw(Menu *menu);
s32 TitleMenu_OnInput(Menu *menu);
extern VECTOR k_TitleEnter_ViewPos;
extern s32 g_TitleVariant;
extern s32 g_TitleItemSet;
extern u8 g_TitleIdleToggle;
extern u8 g_TitleTimedOut;
extern u8 g_TitleToDev;
extern s16 g_TitleSfxTimerA;
extern s16 g_TitleSfxTimerC;
extern s16 g_TitleSfxTimerB;
extern s32 g_TitleMutedVoice;
extern u8 g_TitleVoiceWait;
extern s32 g_TitleVoiceFrames;
extern s32 g_TitleVoiceChan;
extern s32 g_TitleTimeout;

extern char s_TitleScript1[];
extern char s_TitleScript2[];
extern char s_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleScript1);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleScript2);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleId);

/* Crea la pantalla de título: elige una de sus dos variantes (paridad de g_TitleCount), lee su guion del .rsc global,
   instala sus manejadores, reserva sus datos y deja el efecto 4 a media escala de tono en su voz (g_SfxLastVoice), en
   silencio. */
s32 TitleMenu_Create(void) {
    s32 idx;
    Menu *menu;
    s32 *mem;
    s32 r;
    s32 save;
    TitleData *data;

    /* La variante del título, por la paridad de g_TitleCount: cuenta las cargas de la shell y también los flancos de
       los botones, así que en la práctica sale al azar. */
    g_TitleCount++;
    if (g_TitleCount & 1) {
        g_TitleVariant = 1;
    } else {
        g_TitleVariant = 2;
    }
    r = 0;
    if (g_TitleVariant == 1) {
        r = (s32) Rsc_Find(g_pGlobalRsc, s_TitleScript1, &idx);
    } else if (g_TitleVariant == 2) {
        r = (s32) Rsc_Find(g_pGlobalRsc, s_TitleScript2, &idx);
    } else {
        ASSERT_FAIL();
    }
    Menu_Parse(r, g_pGlobalRsc->entries[idx].size);
    menu = FindMenuByName(s_TitleId);
    menu->onEnter = TitleMenu_OnEnter;
    menu->onLeave = TitleMenu_OnLeave;
    menu->onDraw = TitleMenu_OnDraw;
    menu->onCommand = TitleMenu_OnCommand;
    menu->onInput = TitleMenu_OnInput;
    menu->onDestroy = TitleMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    mem = Mem_AllocZero(0x1C);
    if (mem == NULL) {
        return -1;
    }
    data = (TitleData *) mem;
    data->hdr.menu = menu;
    data->hdr.sfx = g_pSfxBank;
    menu->data = data;
    data->chosen = menu->first;
    /* El efecto 4 a media escala de tono (0x8000: una octava por debajo) en su voz (g_SfxLastVoice), que queda en
       silencio hasta que el título la suelte. */
    save = data->hdr.sfx->pitchScale;
    data->hdr.sfx->pitchScale = 0x8000;
    PlaySfx(&data->hdr, 4);
    data->hdr.sfx->pitchScale = save;
    {
        s32 sfxLastVoice = g_SfxLastVoice;

        g_TitleMutedVoice = sfxLastVoice;
        g_VoiceMuted[sfxLastVoice] = 1;
        SsUtSetVVol(sfxLastVoice, 0, 0);
    }
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleRsc1);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleRsc2);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", k_TitleEnter_ViewPos);

extern char s_TitleRsc1[];
extern char s_TitleRsc2[];

/* Pantalla de título. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void TitleMenu_OnEnter(Menu *menu, s32 unused) {
    ScreenData *scr;
    VECTOR viewPos;
    SVECTOR viewRot;
    s32 titleMutedVoice;
    s32 w;

    /* La cuenta de 32 s sin tocar nada (TITLE_TIMEOUT); el cursor en el elemento 1 si no se viene de un nivel y en el 0
       si se viene. */
    g_SaveFromMission = 0;
    g_TitleTimeout = 0x3C0;
    g_TitleTimedOut = 0;
    scr = menu->data;
    if (g_LevelExitReason == REASON_TITLE) {
        g_TitleItemSet = 1;
        menu->cur = (FindItemById(menu, 1));
    } else {
        g_TitleItemSet = 0;
        menu->cur = (FindItemById(menu, 0));
    }
    Title_EnableItems(menu);
    if (g_TitleVariant == 1) {
        Screen_Enter(scr, s_TitleRsc1);
    } else if (g_TitleVariant == 2) {
        Screen_Enter(scr, s_TitleRsc2);
    } else {
        ASSERT_FAIL();
    }
    g_TitleToDev = 0;
    viewPos = k_TitleEnter_ViewPos;
    memset(&viewRot, 0, sizeof(viewRot));
    View_Set(&viewPos, &viewRot);
    /* La voz del fondo, con el volumen de efectos, y los tres sonidos de ambiente al azar entre 5 y 15 s. */
    titleMutedVoice = g_TitleMutedVoice;
    g_VoiceMuted[titleMutedVoice] = 0;
    SsUtSetVVol(titleMutedVoice, g_GameOpts.sfxVolume * 21, g_GameOpts.sfxVolume * 21);
    g_TitleSfxTimerA = (rand() % 300) + 150;
    g_TitleSfxTimerB = (rand() % 300) + 150;
    w = rand();
    g_ShellUnused1 = 0;
    g_TitleVoiceWait = 0;
    g_TitleSfxTimerC = (w % 300) + 150;
}

/* Pantalla de título. Salida de la pantalla. Libera los recursos cargados. */
void TitleMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de título. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void TitleMenu_OnDestroy(Menu *menu) {
    TitleMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

/* Activa los elementos del título según la fila actual de la tabla del menú. */
void Title_EnableItems(Menu *menu) {
    MenuItem *item = menu->first;
    s32 *enabled = (s32 *) (menu->table->data + g_TitleItemSet * 0x1C);

    for (; item != NULL; enabled++) {
        item->disabled = *enabled == 0;
        item = item->next;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_Item);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_DevId);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_BriefId);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_OptionId);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_GalleryId);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_WarId);
INCLUDE_RODATA("asm/shell/nonmatchings/title_menu", s_TitleCmd_PlayId);

extern char s_TitleCmd_Item[];
extern char s_TitleCmd_DevId[];
extern char s_TitleCmd_Fmt[];
extern char s_TitleCmd_BriefId[];
extern char s_TitleCmd_OptionId[];
extern char s_TitleCmd_GalleryId[];
extern char s_TitleCmd_WarId[];
extern char s_TitleCmd_PlayId[];

/* Pantalla de título. Atiende la orden que devolvió OnInput (aceptar, mover el cursor y la espera agotada,
   TITLE_TIMEOUT); TITLE_TO_DEV no lo devuelve nadie. */
void TitleMenu_OnCommand(Menu *menu, s32 cmd) {
    ScreenData *data;
    MenuActor *actor;
    MenuItem *sel;
    s32 t;
    s32 t2;
    s32 n;
    s32 save;
    char buf[0x40];

    data = menu->data;
    actor = (MenuActor *) data; /* `actor` hace de `data` hasta que recorre los actores */
    /* Tras la voz de la opción 3, el fundido de salida empieza cuando calla (o a los 41 fotogramas). */
    if (g_TitleVoiceWait != 0) {
        if (g_VoiceStatus[g_TitleVoiceChan] != 1 || g_TitleVoiceFrames >= 0x29) {
            g_TitleVoiceWait = 0;
            Fade_StartOut();
        }
        g_TitleVoiceFrames++;
    }
    if (g_Fade.done == 0) {
        return;
    }
    /* Acabado el fundido de salida, a la pantalla que toca: la película de espera (sin tocar nada), la de
       desarrollo, la película de la misión en curso (opción 3; la 7 en vez de la 6), la de la misión o la sesión
       informativa (opciones 0 y 1) o la del enlace. */
    if (g_Fade.dir == FADE_OUT) {
        {
            s32 k = g_TitleMutedVoice;

            g_VoiceMuted[k] = 1;
            SsUtSetVVol(k, 0, 0);
        }
        ((TitleData *) actor)->chosen = menu->cur;
        menu->leavePending = 1;
        for (actor = menu->firstActor; actor != NULL; actor = actor->next) {
            ActorTrack_NextKey(actor->track);
        }
        if (g_TitleTimedOut != 0) {
            /* Las dos ramas van a la misma película (m_movie_demo). */
            if (g_TitleIdleToggle != 0) {
                SetCurMenu(FindMenuByName(s_TitleCmd_Item));
            } else {
                SetCurMenu(FindMenuByName(s_TitleCmd_Item));
            }
            g_TitleIdleToggle = g_TitleIdleToggle == 0;
            return;
        }
        if (g_TitleToDev != 0) {
            SetCurMenu(FindMenuByName(s_TitleCmd_DevId));
            return;
        }
        memset(buf, 0, 0x40);
        sel = menu->cur;
        t2 = sel->id;
        if (t2 == 3) {
            if (g_GameOpts.curMission == 6) {
                g_GameOpts.curMission = 7;
            }
            sprintf(buf, s_TitleCmd_Fmt, g_GameOpts.curMission + 1);
            SetCurMenu(FindMenuByName(buf));
            g_MovieFromTitle = 1;
            return;
        }
        if ((u32) t2 < 2) {
            if (g_Missions[g_GameOpts.curMission].level == 0) {
                if (g_GameOpts.curMission == 6) {
                    g_GameOpts.curMission = 7;
                }
                sprintf(buf, s_TitleCmd_Fmt, g_GameOpts.curMission + 1);
                SetCurMenu(FindMenuByName(buf));
                g_MovieFromTitle = 0;
            } else {
                SetCurMenu(FindMenuByName(s_TitleCmd_BriefId));
            }
            Game_SetLaunch(LAUNCH_MISSION);
            return;
        }
        g_pCurMenu = sel->link;
        return;
    }
    /* Sonidos de fondo con tres relojes al azar (5 a 15 s). */
    if (g_TitleSfxTimerA <= 0) {
        n = rand() % 2 + 1;
        PlaySfx(data, n);
        g_TitleSfxTimerA = rand() % 300 + 0x96;
    } else if (g_TitleSfxTimerB <= 0) {
        n = rand() % 2 + 8;
        save = data->sfx->pitchScale;
        data->sfx->pitchScale = rand() % 0xC000 + 0xC000;
        PlaySfx(data, n);
        t = rand();
        data->sfx->pitchScale = save;
        g_TitleSfxTimerB = t % 300 + 0x96;
    } else if (g_TitleSfxTimerC <= 0) {
        PlaySfx(data, 0);
        g_TitleSfxTimerC = rand() % 300 + 0x96;
    }
    g_TitleSfxTimerA--;
    g_TitleSfxTimerB--;
    g_TitleSfxTimerC--;
    /* Órdenes: cada salida con su sonido; la opción 3 dice una de tres voces y espera a que acabe. */
    if (cmd == TITLE_TO_DEV) {
        g_TitleToDev = 1;
        Fade_StartOut();
    }
    if (cmd == TITLE_TIMEOUT) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_LEAVE) {
        if (StrCmpNoCase(menu->cur->link->name, s_TitleCmd_OptionId) == 0) {
            Fade_StartOut();
            PlaySfx(data, 10);
        } else if (StrCmpNoCase(menu->cur->link->name, s_TitleCmd_GalleryId) == 0) {
            Fade_StartOut();
            PlaySfx(data, 0x19);
        } else if (StrCmpNoCase(menu->cur->link->name, s_TitleCmd_WarId) == 0) {
            Fade_StartOut();
            PlaySfx(data, 0x1E);
        } else if (StrCmpNoCase(menu->cur->link->name, s_TitleCmd_PlayId) == 0) {
            Fade_StartOut();
            PlaySfx(data, 0x28);
        } else if (menu->cur->id == 3) {
            s32 k = rand() % 3;
            g_TitleVoiceWait = 1;
            g_TitleVoiceFrames = 0;
            PlaySfx(data, k + 0x32);
            g_TitleVoiceChan = g_SfxLastVoice;
        } else {
            Fade_StartOut();
            PlaySfx(data, SFX_ACCEPT);
        }
    }
    if (cmd == CMD_PREV && menu != NULL && menu->last != NULL) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT && menu != NULL && menu->first != NULL) {
        Next(menu);
    }
}

/* Pantalla de título. Dibujo de la pantalla en cada fotograma. */
void TitleMenu_OnDraw(Menu *menu) {
    MenuActor *actor;
    s32 f;
    MenuItem *item = menu->backdrop;
    ScreenData *data = menu->data;
    MenuImage *img = FindOption(item, 3);

    /* Cada elemento elegido cambia una imagen del fondo por su alternativa (las dos variantes del título tienen las
       suyas). */
    if (menu->cur->id == 6) {
        img->hidden = 1;
        img->next->hidden = 0;
    } else {
        img->hidden = 0;
        img->next->hidden = 1;
    }
    if (g_TitleVariant == 1) {
        img = FindOption(item, 6);
        if (menu->cur->id == 2) {
            img->hidden = 0;
        } else {
            img->hidden = 1;
        }
    } else if (g_TitleVariant == 2) {
        img = FindOption(item, 5);
        if (menu->cur->id == 5) {
            img->hidden = 1;
            img->next->hidden = 0;
        } else {
            img->hidden = 0;
            img->next->hidden = 1;
        }
    } else {
        ASSERT_FAIL();
    }
    /* Con el cursor en las dos primeras opciones, los actores toman el segundo juego de luz de sus poses. */
    f = (u32) menu->cur->id < 2;
    for (actor = menu->firstActor; actor != NULL; actor = actor->next) {
        actor->track->altLight = f;
    }
    Screen_Draw(data, 0);
}

/* Toca el sonido `idx` del banco en una voz libre. */
static inline void PlaySfxP_A430(SfxBank *bank, s32 idx) {
    s32 r;

    if (bank == NULL) {
        g_SndError = -2;
        return;
    }
    r = Sfx_AllocVoice();
    g_SfxLastVoice = r;
    bank->voices[idx] = r;
    Sfx_KeyOn(bank->slot, idx, r, bank->volL, bank->volR, bank->pitchScale, bank->pitchRandom);
}

/* Pantalla de título. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 TitleMenu_OnInput(Menu *menu) {
    s32 a;
    s32 f;
    ScreenData *data = menu->data;
    s32 c = 0;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (g_TitleVoiceWait != 0) {
        return 0;
    }
    /* Sin tocar nada durante 960 fotogramas (32 s: la shell va a 30 por segundo, VSync(2)), se sale solo
       (TITLE_TIMEOUT); X, start, izquierda y derecha reinician la cuenta. */
    if (g_TitleTimeout <= 0) {
        g_TitleTimedOut = 1;
        return TITLE_TIMEOUT;
    }
    g_TitleTimeout--;
    f = 0;
    a = PadHit(BTN1_CROSS);
    if (a != 0 || (c = PadHit(BTN1_START)) != 0 || PadHit(BTN2_CROSS) || PadHit(BTN2_START)) {
        f = 1;
    }
    /* El mando 1 acepta siempre; el 2 solo en las opciones a partir de la tercera. */
    if (f != 0) {
        g_TitleTimeout = 0x3C0;
        if (a != 0) {
            return CMD_LEAVE;
        }
        if (c != 0) {
            return CMD_LEAVE;
        }
        if (((u32) menu->cur->id) >= 2) {
            return CMD_LEAVE;
        }
        PlaySfx(data, SFX_DENIED);
        return 0;
    }
    if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
        SfxBank *bank = data->sfx;

        g_TitleTimeout = 0x3C0;
        PlaySfxP_A430(bank, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
        SfxBank *bank = data->sfx;

        g_TitleTimeout = 0x3C0;
        PlaySfxP_A430(bank, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}

ASM_PAD(1);
