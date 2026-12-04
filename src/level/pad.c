/* Mando: lectura, historial de botones y vibración. LEVEL2P compila este mismo archivo (src/level2p/pad.c lo incluye);
   lo suyo va en `#ifdef LEVEL2P`. */
#include "game.h"

extern u8 g_PadActAlign[]; /* tabla de alineación de actuadores para PadSetActAlign */
extern s32 g_PadActPending[]; /* falta configurar los actuadores */
extern s32 g_PadModeSet[]; /* ya se ha fijado el modo del mando */
extern s32 g_PadButtonsCopy[];
extern u8 g_PadType[]; /* tipo de mando (nibble alto del byte 1 del búfer) */
extern s32 g_PadPrevSticks[]; /* sticks del fotograma anterior */
extern u8 g_PadBios[2][0x24]; /* búferes del BIOS para los dos mandos (0x24 bytes cada uno) */
extern u8 g_PadVib[][2]; /* vibración pedida por mando: motor pequeño y grande */
extern s32 g_PadVibOn[]; /* opción de vibración del jugador (el mando 2 con motores, la del jugador 2; si no, la del 1:
                            así en el original); 0 o 1 al configurar los motores. Nadie la lee */
extern s32 g_PadVibDecay[];
extern s32 g_PadVibTime[];
extern s32 g_PadHistory[][10]; /* historial de botones: las 10 últimas lecturas, [0] la última */

extern char s_StoppingPadHandling[];

/* ¿Están pulsados los botones de `mask` en el mando `pad`? Con `none` a 0, todos; si no,
 * ninguno (ver PadMaskTest). Con `edge`, solo si además no lo estaban en el fotograma
 * anterior (recién pulsados o recién soltados). */
s32 PadButtonsPressed(s32 pad, u32 mask, s32 edge, s32 none) {
    s32 ret;

    if (none != 0) {
        if (edge != 0) {
            ret = 0;
            if ((g_PadButtons[pad] & mask) == 0) {
                /* Con ret = 0 es `!= 0`; escrito así, gcc compara con el registro de ret. */
                ret = ret < (g_PadPrevButtons[pad] & mask);
            }
            return ret;
        }
        return (g_PadButtons[pad] & mask) == 0;
    }
    if (edge != 0) {
        ret = 0;
        if ((g_PadButtons[pad] & mask) == mask) {
            ret = ret < ((g_PadPrevButtons[pad] & mask) ^ mask);
        }
        return ret;
    }
    return (g_PadButtons[pad] & mask) == mask;
}

/* Los botones se guardan ya invertidos (1 = pulsado, PadRead). Con `none` a 0, devuelve
 * si están pulsados todos los de `mask`; si no, si no está pulsado ninguno. */
s32 PadMaskTest(u32 buttons, u32 mask, s32 none) {
    if (none != 0) {
        return (buttons & mask) == 0;
    }
    return (buttons & mask) == mask;
}

/* Lo mismo que PadButtonsPressed pero sobre las `n` últimas lecturas del historial: devuelve 1 si
 * en alguna se cumple (con `edge`, si se cumple en una y no en la anterior). */
s32 PadHistoryPressed(u16 n, s32 pad, u32 mask, s32 edge, s32 none) {
    s32 j;

    if (edge != 0) {
        s32 i;

        for (i = 0; i < n; i++) {
            s32 hit = 0;

            if (PadMaskTest(g_PadHistory[pad][i], mask, none)) {
                hit = !PadMaskTest(g_PadHistory[pad][i + 1], mask, none);
            }
            if (hit) {
                return 1;
            }
        }
        return 0;
    }
    for (j = 0; j < n; j++) {
        if (PadMaskTest(g_PadHistory[pad][j], mask, none)) {
            return 1;
        }
    }
    return 0;
}

/* Mete `buttons` en el historial del mando `pad`. El original desplaza de cuatro en cuatro con
 * temporales y luego el resto uno a uno (desenrollado a mano, research R2). */
void PadHistoryPush(s32 pad, s32 buttons) {
    s32 i = 9;

    for (; i >= 4; i -= 4) {
        s32 a = g_PadHistory[pad][i - 1];
        s32 b = g_PadHistory[pad][i - 2];
        s32 c = g_PadHistory[pad][i - 3];
        s32 d = g_PadHistory[pad][i - 4];

        g_PadHistory[pad][i] = a;
        g_PadHistory[pad][i - 1] = b;
        g_PadHistory[pad][i - 2] = c;
        g_PadHistory[pad][i - 3] = d;
    }
    while (i > 0) {
        g_PadHistory[pad][i] = g_PadHistory[pad][i - 1];
        i--;
    }
    g_PadHistory[pad][0] = buttons;
}

/* Programa una vibración en el mando `pad`, con la intensidad del motor grande escalada por
 * LevelParams.vibration (siempre 3: solo lo pone Level_ReadOptions). El original deja `nop` en el hueco del `jr $ra` final: ya no hace falta la barrera de gas de
 * R2/S41, porque el filtro NoSwap de tools/gas_compat.py (BC1) la pone delante de cada salto (research CA2). */
void PadSetVibration(s32 pad, u8 small, s32 big, s32 time, s32 bits) {
    switch (g_LevelParams.vibration) {
    case 0:
        return;
    case 1:
        big >>= 1;
        break;
    case 2:
        big -= big >> 2;
        break;
    case 3:
        break;
    default:
        return;
    }
    g_PadVib[pad][0] = small;
    g_PadVib[pad][1] = big;
    g_PadVibTime[pad] = time;
    g_PadVibDecay[pad] = (1 << bits) - 1;
}

extern char s_IssuedAnalogSwitch[];
extern char s_FailedAnalogSwitch[];

/* Lectura de los dos mandos en cada fotograma: guarda los botones y sticks anteriores, detecta el tipo (0 sin mando,
 * 4 digital; 2 y 7 con cuatro bytes más, guardados como sticks: los del 7, analógico; en el 2, el neGcon según la tabla
 * de identificadores de psx-spx, son giro, I, II y L; con los demás, los botones se quedan como estaban), configura la
 * vibración del DualShock y deja los botones invertidos (1 = pulsado). Al final cuenta la duración de la vibración y la
 * atenúa según su patrón. */
void PadRead(void) {
    u8 *buf[2];
    s32 i;
    u32 type;

    for (i = 0; i < 2; i++) {
        s32 buttons;
        s32 sticks;

        buf[i] = g_PadBios[i];
        buttons = g_PadButtons[i];
        sticks = g_PadSticks[i].all;
        type = 0;
        if (buf[i][0] == 0) {
            type = buf[i][1] >> 4;
        } else {
            type = 0;
        }
        g_PadPrevButtons[i] = buttons;
        g_PadPrevSticks[i] = sticks;
        g_PadType[i] = type;
        g_PadAnalog[i] = 0;
        /* La primera vez, pide el modo analógico. */
        if (g_PadModeSet[i] == 0) {
            g_PadModeSet[i] = 1;
            if (PadSetMainMode(i * 16, 1, 0)) {
                printf(s_IssuedAnalogSwitch, i + 1);
            } else {
                printf(s_FailedAnalogSwitch, i + 1);
            }
        }
        switch (type) {
        /* Sin mando: botones a cero, y al conectarlo se vuelve a pedir el modo analógico (en LEVEL, solo el
           mando 1). */
        case 0:
            if (i == 0) {
                g_PadModeReset[0] = 1;
#ifdef LEVEL2P
            } else {
                g_PadModeReset2[0] = 1;
#endif
            }
            g_PadButtonsCopy[i] = 0;
            g_PadButtons[i] = 0;
            break;
        /* Con sticks: guarda los sticks y, cuando el mando lo deja, activa la vibración si la opción del jugador lo
           pide. */
        case 2:
        case 7:
            g_PadSticks[i].all = *(s32 *)(buf[i] + 4);
            g_PadAnalog[i] = 1;
            g_PadVibOn[i] = PadInfoMode(i * 16, 2, 0);
            if (i != 0 && g_PadVibOn[i] != 0) {
                g_PadVibOn[i] = g_GameOpts.p2Vibration;
            } else {
                g_PadVibOn[i] = g_GameOpts.p1Vibration;
            }
            type = PadGetState(i * 16); /* desde aquí, el estado de libpad del mando (1, 2, 6), no su tipo */
            if (type == 1) {
                g_PadSticks[i].all = 0x80808080;
                g_PadActPending[i] = 1;
            }
            if (g_PadActPending[i] != 0) {
                PadSetAct(i * 16, g_PadVib[i], 2);
                if (type == 2) {
                    g_PadActPending[i] = 0;
                    g_PadVibOn[i] = 0;
                } else if (type == 6) {
                    if (i != 0) {
                        if (g_GameOpts.p2Vibration != 0 && PadSetActAlign(i * 16, g_PadActAlign)) {
                            g_PadActPending[i] = 0;
                            g_PadVibOn[i] = 1;
                        }
                    } else if (g_GameOpts.p1Vibration != 0 && PadSetActAlign(i * 16, g_PadActAlign)) {
                        g_PadActPending[i] = 0;
                        g_PadVibOn[i] = 1;
                    }
                }
            }
            /* fallthrough */
        /* Digital (y los anteriores): pide el modo analógico si estaba pendiente y guarda los botones. */
        case 4:
#ifndef LEVEL2P
            if (i == 0 && g_PadModeReset[0] != 0) {
                g_PadModeReset[0] = 0;
                if (PadSetMainMode(0, 1, 0)) {
                    printf(s_IssuedAnalogSwitch, 1);
#else
            if (i == 0) {
                if (g_PadModeReset[0] != 0) {
                    g_PadModeReset[0] = 0;
                    if (PadSetMainMode(0, 1, 0)) {
                        printf(s_IssuedAnalogSwitch, 1);
                    } else {
                        printf(s_FailedAnalogSwitch, 1);
                    }
                }
            } else if (g_PadModeReset2[0] != 0) {
                g_PadModeReset2[0] = 0;
                if (PadSetMainMode(i * 16, 1, 0)) {
                    printf(s_IssuedAnalogSwitch, i + 1);
#endif
                } else {
                    printf(s_FailedAnalogSwitch, i + 1);
                }
            }
            g_PadButtonsCopy[i] = ~((buf[i][2] << 8) | buf[i][3]);
            g_PadButtons[i] = g_PadButtonsCopy[i];
        }
        /* Vibración: se apaga al acabar su tiempo y la fuerte se reduce a la mitad según su patrón. */
        if (g_PadVibTime[i] == 0) {
            g_PadVib[i][0] = 0;
            g_PadVib[i][1] = 0;
        } else if (--g_PadVibTime[i] & g_PadVibDecay[i]) {
            g_PadVib[i][1] >>= 1;
        }
    }
}

/* Arranca los dos mandos y vacía su historial de botones. */
void PadInit(void) {
    s32 i;

    PadInitDirect(g_PadBios[0], g_PadBios[1]);
    PadStartCom();
    g_PadPrevButtons[0] = 0;
    g_PadPrevButtons[1] = 0;
    for (i = 0; i < 10; i++) {
        g_PadHistory[0][i] = 0;
        g_PadHistory[1][i] = 0;
    }
}

/* Detiene la lectura de los mandos. */
void PadStop(void) {
    printf(s_StoppingPadHandling);
    PadStopCom();
}

/* Cada fotograma: actualiza los mandos y guarda los botones de los dos en el historial. */
void PadUpdate(void) {
    PadRead();
    PadHistoryPush(0, g_PadButtons[0]);
    PadHistoryPush(1, g_PadButtons[1]);
}

#ifndef LEVEL2P
ASM_PAD(1);
#endif

INCLUDE_RODATA("asm/level/nonmatchings/pad", s_IssuedAnalogSwitch);
INCLUDE_RODATA("asm/level/nonmatchings/pad", s_FailedAnalogSwitch);
INCLUDE_RODATA("asm/level/nonmatchings/pad", s_StoppingPadHandling);
