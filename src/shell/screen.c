/* Fundidos y entrada y salida de pantallas. */
#include "game.h"

s32 SsSetMute();
void Sfx_MuteVoice(s32 voice);
extern s32 g_FadeFrames;
extern s32 g_InputDelay;

/* Aplica las opciones de sonido a libsnd: estéreo, mono o silencio (sfxStatus 2), volumen de efectos en el banco y en
   las voces no silenciadas (las silenciadas, a cero) y el volumen general. */
void Snd_ApplyOptions() {
    s32 i;
    u8 v;
    SfxBank *bank;

    g_Snd.mute = 0;
    /* sfxStatus: 0 estéreo, 1 mono, 2 sin efectos (estéreo y silencio). El volumen va de 0 a 6 (× 21). */
    if (g_GameOpts.sfxStatus == 0) {
        g_Snd.stereo = 1;
    } else {
        g_Snd.stereo = 0;
    }
    i = 0;
    if (g_GameOpts.sfxStatus == 2) {
        g_Snd.stereo = 1;
        g_Snd.mute = 1;
    }
    v = g_GameOpts.sfxVolume * 21;
    bank = g_pSfxBank;
    bank->volR = v;
    bank->volL = v;
    g_Snd.sfxVol = v;
    SsSetMVol(g_Snd.masterVol, g_Snd.masterVol);
    for (; i < 24; i++) {
        if (g_VoiceMuted[i] == 0) {
            SsUtSetVVol(i, g_Snd.sfxVol, g_Snd.sfxVol);
        } else {
            Sfx_MuteVoice(i);
        }
    }
    if (g_Snd.stereo != 0) {
        SsSetStereo();
    } else {
        SsSetMono();
    }
    if (g_Snd.mute != 0) {
        SsSetMute(1);
    } else {
        SsSetMute(0);
    }
}

/* Arranca el fundido de entrada: un rectángulo que resta de 0xFF a 0 (de negro a la imagen) en g_FadeFrames pasos;
   corta la entrada (g_InputEnabled), que Screen_Draw vuelve a dar 9 fotogramas después de acabar. */
void Fade_StartIn() {
    memset(&g_Fade, 0, sizeof(g_Fade));
    g_Fade.fromR = 0xFF;
    g_Fade.fromG = 0xFF;
    g_Fade.fromB = 0xFF;
    g_Fade.dir = FADE_IN;
    g_Fade.toR = 0;
    g_Fade.toG = 0;
    g_Fade.toB = 0;
    g_Fade.frames = g_FadeFrames;
    g_InputEnabled = 0;
}

/* Arranca el fundido de salida: un rectángulo que resta de 0 a 0xFF (de la imagen a negro) en g_FadeFrames pasos;
   corta la entrada (g_InputEnabled). */
void Fade_StartOut() {
    memset(&g_Fade, 0, sizeof(g_Fade));
    g_Fade.fromR = 0;
    g_Fade.toR = 0xFF;
    g_Fade.toG = 0xFF;
    g_Fade.toB = 0xFF;
    g_Fade.dir = FADE_OUT;
    g_Fade.fromG = 0;
    g_Fade.fromB = 0;
    g_Fade.frames = g_FadeFrames;
    g_InputEnabled = 0;
}

/* Avanza el fundido y dibuja su rectángulo semitransparente a pantalla completa. Devuelve 1 al terminar. */
u8 Fade_Draw(FadeState *fade) {
    u8 save;
    u8 before;
    u8 after;
    s32 idx = g_Gfx.bufIdx;
    s32 tp = (u16) GetTPage(0, 2, 0, 0);
    u8 first = 0;

    /* El vaivén avanza aunque esté apagado (g_PulseOff a 0 un momento); el fundido acaba cuando cambia de sentido,
       salvo en su primer paso. */
    if (fade->pos == 0) {
        first = fade->flip == 0;
    }
    save = g_PulseOff;
    g_PulseOff = 0;
    before = fade->flip;
    ColorPulse_Step((ColorPulse *) fade);
    after = fade->flip;
    g_PulseOff = save;
    setDrawTPage(&fade->mode[idx], g_Gfx.cur->draw.dfe, g_Gfx.cur->draw.dtd, tp);
    addPrim(g_Gfx.cur->ot + 1, &fade->mode[idx]);
    setPolyF4(&fade->quad[idx]);
    setSemiTrans(&fade->quad[idx], 1);
    setRGB0(&fade->quad[idx], fade->curR, fade->curG, fade->curB);
    setXY4(&fade->quad[idx], 0, 0, 0x200, 0, 0, 0xF0, 0x200, 0xF0);
    addPrim(g_Gfx.cur->ot, &fade->quad[idx]);
    if (before == after) {
        return 0;
    }
    return first ^ 1;
}

/* Entrada común de una pantalla. Carga su .rsc, fondo, elementos y actores, sincroniza la selección y arranca el fundido de entrada. */
void Screen_Enter(ScreenData *scr, char *rscName) {
    Menu *menu = scr->menu;

    if (rscName != NULL) {
        scr->rsc = Rsc_Load(rscName, 0, 1);
    }
    Menu_LoadBackdrop(menu, scr->rsc, g_pGlobalRsc2);
    Menu_LoadItems(menu, scr->rsc, g_pGlobalRsc2);
    Menu_LoadActors(menu, scr->rsc, g_pGlobalRsc2);
    menu->enterPending = 0;
    menu->leavePending = 0;
    menu->drawOn = 1;
    menu->commandOn = 1;
    menu->inputOn = 1;
    Menu_SyncSelection(menu);
    g_FadeFrames = 6;
    Fade_StartIn();
}

/* Salida común de una pantalla. Corta la entrada (g_InputEnabled), libera actores, elementos y fondo y deja la pantalla
   lista para volver a entrar. */
void Screen_Leave(ScreenData *scr) {
    Menu *menu2 = scr->menu;

    g_InputEnabled = 0;
    Menu_UnloadActors(menu2);
    Menu_UnloadItems(menu2);
    Menu_UnloadBackdrop(menu2);
    menu2->enterPending = 1;
    menu2->leavePending = 0;
}

/* Dibujo común de una pantalla. Fondo, elementos, actores y, mientras dura (y pasada la espera propia de la pantalla,
   `inputDelay`), el fundido; el mando se habilita 9 fotogramas después de acabar el fundido. */
void Screen_Draw(ScreenData *scr, s32 style) {
    Menu *menu = scr->menu;

    Menu_DrawBackdrop(menu);
    Menu_DrawItems(menu, style);
    Menu_DrawActors(menu);
    if (g_Fade.done == 0) {
        g_InputDelay = 8;
        g_InputEnabled = 0;
    } else if (--g_InputDelay < 0) {
        g_InputEnabled = 1;
        g_InputDelay = -1;
    }
    if (scr->inputDelay <= 0) {
        if (g_Fade.done == 0) {
            g_Fade.done = Fade_Draw(&g_Fade);
        }
    }
}

/* `PlaySfx` con el banco y con la voz pedida desde otra función en línea (el bucle vacío fija el orden de gcc). */
static inline s32 PlaySfx_AllocVoice(void) {
    MATCH_NOP(); /* sin él, o llamando a Sfx_AllocVoice sin la función en línea, cambia la función (CD1) */
    return Sfx_AllocVoice();
}

/* Toca el sonido `idx` del banco en una voz libre. */
static inline void PlaySfxV(SfxBank *bank, s32 idx) {
    s32 r;

    if (bank == NULL) {
        g_SndError = -2;
        return;
    }
    g_SfxLastVoice = r = PlaySfx_AllocVoice();
    bank->voices[idx] = r;
    Sfx_KeyOn(bank->slot, idx, r, bank->volL, bank->volR, bank->pitchScale, bank->pitchRandom);
}

/* Toca un sonido del banco de la shell al volumen de efectos (callback de las pistas de los actores). */
void Screen_PlaySfx(s32 idx) {
    if (idx >= 0) {
        SfxBank *bank;
        u8 volL;
        u8 volR;
        u8 v = g_GameOpts.sfxVolume * 21;

        if ((s8) v < 0) {
            v = 0x7F;
        }
        bank = g_pSfxBank;
        volL = bank->volL;
        volR = bank->volR;
        bank->volR = v;
        bank->volL = v;
        PlaySfxV(g_pSfxBank, idx);
        (g_pSfxBank)->volL = volL;
        (g_pSfxBank)->volR = volR;
    }
}

/* Marca una voz como silenciada y pone su volumen a cero. */
void Sfx_MuteVoice(s32 voice) {
    g_VoiceMuted[voice] = 1;
    SsUtSetVVol(voice, 0, 0);
}

ASM_PAD(1);
