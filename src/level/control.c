/* Controles del jugador: acciones, ejes y esquemas de botones. */
#include "game.h"

extern s32 g_CtlAxesOn[]; /* por mando: los ejes de CtlAxisValueWith están activos */
extern s32 g_CtlAimMode[];
extern s32 g_CtlDefSpeed; /* velocidad por defecto de los controles y ejes */
extern u8 g_CtlStickCurve[]; /* curva de respuesta de los sticks */
extern u8 g_CtlAxisCalib[][4][8];
extern AxisCfg g_CtlAxes[][4];
/* Controles digitales con aceleración: dos botones (un sentido cada uno) mueven un valor que gana velocidad hasta un máximo. */
extern Ctl g_CtlDigital[][4];
/* Mapa de controles: por mando y acción, los botones que hay que pulsar (g_CtlActMask) y los que no pueden estar pulsados a
 * la vez, o 0 (g_CtlActExcl). */
extern u32 g_CtlActMask[][9];
extern u32 g_CtlActExcl[][9];

/* Fija los botones de la acción `action` del mando `pad` (g_CtlActMask). */
void CtlSetAction(s32 pad, s32 action, u32 mask, u32 excl) {
    g_CtlActMask[pad][action] = mask;
    g_CtlActExcl[pad][action] = excl;
}

/* ¿Está activa la acción `action` del mando `pad`? */
s32 CtlActionHeld(s32 pad, s32 action) {
    u32 mask = g_CtlActMask[pad][action];
    u32 excl = g_CtlActExcl[pad][action];
    u32 cur = g_PadButtons[pad];
    s32 ret = 0;

    if ((cur & mask) == mask && (excl == 0 || (cur & excl) != excl)) {
        ret = 1;
    }
    return ret;
}

/* ¿Se acaba de activar la acción `action` del mando `pad` (pulsada ahora y no en el fotograma
 * anterior)? */
s32 CtlActionPressed(s32 pad, s32 action) {
    s32 ret = 0;
    s32 edge = 0;
    u32 mask = g_CtlActMask[pad][action];
    u32 excl = g_CtlActExcl[pad][action];
    u32 cur = g_PadButtons[pad];

    if ((cur & mask) == mask && (g_PadPrevButtons[pad] & mask) != mask) {
        edge = 1;
    }
    if (edge && (excl == 0 || (cur & excl) != excl)) {
        ret = 1;
    }
    return ret;
}

#ifdef LEVEL2P
/* Solo en LEVEL2P: cambia los botones y el sentido de un control digital. */
void CtlDigitalSetButtons(s32 pad, s32 i, u32 btnNeg, u32 btnPos, s32 invert) {
    Ctl *ctl = &g_CtlDigital[pad][i];

    ctl->btnNeg = btnNeg;
    ctl->btnPos = btnPos;
    ctl->invert = invert;
}
#endif

/* Configura un control digital: sus botones, su valor y, con `accel`, la aceleración. */
void CtlDigitalSetup(s32 pad, s32 i, u32 btnNeg, u32 btnPos, u32 button, s32 held, s32 value, s32 invert, s32 accel) {
    Ctl *ctl = &g_CtlDigital[pad][i];

    ctl->btnPos = btnPos;
    ctl->btnNeg = btnNeg;
    ctl->button = button;
    ctl->buttonHeld = held;
    ctl->invert = invert;
    CtlDigitalSetValue(pad, i, value, SET_BASE);
    if (accel != 0) {
        ctl->accel = 0x200000;
        ctl->speed = 0;
        ctl->flags = CTL_VALUE_RESET;
    }
}

/* Fija el valor de un control: `mode` 0 lo pone y lo guarda como base, 1 solo lo pone, 2 vuelve a la base,
 * 3 la multiplica, 4 y 5 la desplazan. */
void CtlDigitalSetValue(s32 pad, s32 i, s32 value, u32 mode) {
    Ctl *ctl = &g_CtlDigital[pad][i];

    switch (mode) {
    case SET_RESET:
        value = ctl->base;
        break;
    case SET_MUL:
        value = value * ctl->base;
        break;
    case SET_SHL:
        value = ctl->base << value;
        break;
    case SET_SHR:
        value = ctl->base >> value;
        break;
    }
    /* Los valores de cada sentido, cambiados si el control está invertido; el máximo, el valor (y la base, con
       SET_BASE). */
    if (ctl->invert != 0) {
        ctl->valueNeg = value;
        ctl->valuePos = -value;
    } else {
        ctl->valueNeg = -value;
        ctl->valuePos = value;
    }
    if (mode == SET_BASE) {
        ctl->base = value;
    }
    ctl->max = value;
}

/* Pone la aceleración de un control digital y lo para. */
void CtlDigitalSetAccel(s32 pad, s32 i, s32 accel) {
    Ctl *ctl = &g_CtlDigital[pad][i];

    ctl->value = 0;
    ctl->accel = accel;
    ctl->speed = 0;
}

/* Valor máximo de un control digital. */
s32 CtlDigitalGetMax(s32 pad, s32 i) {
    Ctl *ctl = &g_CtlDigital[pad][i];

    return ctl->max;
}

/* Avanza un control digital un fotograma y devuelve su valor. */
s32 CtlDigitalUpdate(s32 pad, s32 i, s32 useButton) {
    Ctl *ctl = &g_CtlDigital[pad][i];
    s32 dir = 0;

    /* Dirección pedida: los botones de un lado o del otro (al revés si está invertido), solo mientras el botón que lo
       habilita esté pulsado (buttonHeld 1) o suelto (buttonHeld 0), si lo tiene. */
    if (useButton == 0 || ctl->button == 0 || PadButtonsPressed(pad, ctl->button, 0, ctl->buttonHeld == 0)) {
        s32 btnNeg = ctl->btnNeg;
        s32 padButtons = g_PadButtons[pad];

        if ((padButtons & btnNeg) == btnNeg) {
            dir = ctl->invert ? 1 : -1;
        } else if ((padButtons & ctl->btnPos) == ctl->btnPos) {
            dir = ctl->invert ? -1 : 1;
        }
    }
    /* Sin dirección: el valor se queda o vuelve a 0 y la velocidad se para o frena (cuatro veces la aceleración).
       Con dirección, la velocidad crece hasta `max` y el valor avanza, limitado a ±max. */
    switch (dir) {
    case 0:
        switch (ctl->flags & CTL_VALUE_MASK) {
        case 0:
            break;
        case CTL_VALUE_RESET:
            ctl->value = 0;
            break;
        }
        switch (ctl->flags & CTL_SPEED_MASK) {
        case 0:
            ctl->speed = 0;
            break;
        case CTL_SPEED_BRAKE:
            ctl->speed = inl_Max(0, ctl->speed - ctl->accel * 4);
            break;
        }
        break;
    case -1:
        ctl->speed = inl_Min(ctl->max, ctl->speed + ctl->accel);
        ctl->value = inl_Max(-ctl->max, ctl->value - ctl->speed);
        break;
    case 1:
        ctl->speed = inl_Min(ctl->max, ctl->speed + ctl->accel);
        ctl->value = inl_Min(ctl->max, ctl->value + ctl->speed);
        break;
    }
    return ctl->value;
}

#ifdef LEVEL2P
/* Solo en LEVEL2P: cambia el stick y el sentido de un eje analógico. */
void CtlAxisSetStick(s32 pad, s32 i, s32 stick, s32 invert) {
    AxisCfg *axis = &g_CtlAxes[pad][i];

    axis->stick = stick;
    axis->invert = invert;
}
#endif

/* Configura un eje analógico: lee el eje `stick` del stick (0–3), con su calibración de g_CtlAxisCalib. */
void CtlAxisSetup(s32 pad, s32 i, s32 stick, u32 button, s32 held, s32 scale, s32 invert) {
    AxisCfg *axis = &g_CtlAxes[pad][i];
    u8 *src = g_CtlAxisCalib[pad][stick];

    axis->stick = stick;
    axis->button = button;
    axis->buttonHeld = held;
    axis->min = src[0];
    axis->max = src[1];
    axis->center = src[2];
    axis->unusedF = src[3];
    axis->unused10 = src[4];
    axis->invert = invert;
    CtlAxisSetScale(pad, i, scale, SET_BASE);
}

/* Fija la escala del eje (con la misma operación que CtlDigitalSetValue) y recalcula sus ganancias. */
void CtlAxisSetScale(s32 pad, s32 i, s32 value, u32 mode) {
    AxisCfg *axis = &g_CtlAxes[pad][i];
    u8 d;

    switch (mode) {
    case SET_RESET:
        value = axis->base;
        break;
    case SET_MUL:
        value = value * axis->base;
        break;
    case SET_SHL:
        value = axis->base << value;
        break;
    case SET_SHR:
        value = axis->base >> value;
        break;
    }
    /* Las ganancias llevan cada mitad del recorrido calibrado (centro a mínimo, centro a máximo) a 0x7FFF. */
    d = -axis->min + axis->center;
    if (d == 0) {
        d = 1;
    }
    axis->gainLo = 0x7FFF / d;
    d = axis->max - axis->center;
    if (d == 0) {
        d = 1;
    }
    axis->gainHi = 0x7FFF / d;
    if (mode == SET_BASE) {
        axis->base = value;
    }
    axis->scale = value;
}

/* Valor de un eje del stick (`axis` = byte 0–3 de los sticks del mando), con zona muerta, curva y escala. */
s32 CtlAxisRead(s32 pad, AxisCfg *cfg, s32 axis, s32 useButton) {
    s32 out;
    u8 stick;

    if (useButton != 0 && cfg->button != 0) {
        if (!PadButtonsPressed(pad, cfg->button, 0, cfg->buttonHeld == 0)) {
            return 0;
        }
    }
    stick = g_PadSticks[pad].axis[axis];
    /* Por debajo del centro, negativo y sin zona muerta; por encima, solo desde 0xA6 (la zona muerta es fija y solo
       de ese lado). La curva g_CtlStickCurve y la escala. */
    if (stick < cfg->center) {
        out = ((cfg->center - stick) * cfg->gainLo) >> 8;
        out = -g_CtlStickCurve[out];
        out *= cfg->scale >> 8;
    } else if (stick >= 0xA6) {
        out = ((stick - cfg->center) * cfg->gainHi) >> 8;
        out = g_CtlStickCurve[out];
        out *= cfg->scale >> 8;
    } else {
        out = 0;
    }
    if (cfg->invert != 0) {
        return -out;
    }
    return out;
}

/* Valor del eje `i` del mando `pad` con su propia configuración. */
s32 CtlAxisValue(s32 pad, s32 i, s32 useButton) {
    AxisCfg *axis = &g_CtlAxes[pad][i];

    return CtlAxisRead(pad, axis, axis->stick, useButton);
}

/* El eje de la configuración `src` leído con la configuración `dst`, si están activos. */
s32 CtlAxisValueWith(s32 pad, s32 src, s32 dst, s32 useButton) {
    s32 ret;

    if (g_CtlAxesOn[pad] != 0) {
        AxisCfg *cfg = &g_CtlAxes[pad][src];
        s32 stick = cfg->stick;

        cfg = &g_CtlAxes[pad][dst];
        ret = CtlAxisRead(pad, cfg, stick, useButton);
    } else {
        ret = 0;
    }
    return ret;
}

/* Pone el modo de apuntado del mando. */
void CtlSetAimMode(s32 pad, s32 mode) {
    g_CtlAimMode[pad] = mode;
}

/* Modo de apuntado del mando. */
s32 CtlGetAimMode(s32 pad) {
    return g_CtlAimMode[pad];
}

/* Calibración por defecto de un eje: mínimo 0, máximo 0xFF, centro 0x5B. */
void CtlAxisDefaultCalibration(s32 pad, s32 axis) {
    u8 *c = g_CtlAxisCalib[pad][axis];

    c[1] = 0xFF;
    c[0] = 0;
    c[2] = 0x5B;
    c[3] = 0x5B;
    c[4] = 0x5B;
    CtlAxisApplyCalibration(pad, axis);
}

/* Calibración por defecto de los cuatro ejes. */
void CtlAxisDefaultCalibrationAll(s32 pad) {
    u32 i;

    for (i = 0; i < 4; i++) {
        CtlAxisDefaultCalibration(pad, i);
    }
}

/* Copia la calibración del eje `axis` a todas las configuraciones que lo usan. */
void CtlAxisApplyCalibration(s32 pad, s32 axis) {
    u8 *src = g_CtlAxisCalib[pad][axis];
    u32 i;

    for (i = 0; i < 4; i++) {
        AxisCfg *p = &g_CtlAxes[pad][i];

        if (p->stick == axis) {
            p->min = src[0];
            p->max = src[1];
            p->center = src[2];
            p->unusedF = src[3];
            p->unused10 = src[4];
            CtlAxisSetScale(pad, i, p->scale, SET_ONLY);
        }
    }
}

/* Carga el esquema de control `scheme` (0-5) en el mando `pad`: botones de las 9 acciones, los
 * 4 ejes analógicos y los 4 controles digitales. Con -1 elige el 3 si el mando es analógico y
 * el 2 si no (gcc convierte esa llamada a sí misma en un salto). `invert` invierte el eje
 * vertical de la vista; `unused` no se usa (los llamadores lo pasan). */
s32 CtlLoadScheme(s32 pad, u32 scheme, s32 invert, s32 unused) {
    switch (scheme) {
    case 5:
        CtlSetAction(pad, CTL_FIRE, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_TRIANGLE, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_CIRCLE, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_L2, 2);
        CtlSetAction(pad, CTL_ACTION4, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_L2 | PAD_R2, 0);
        CtlSetAction(pad, CTL_AIM, PAD_R2, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 2, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x680000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 0, 0, 0, 0x280000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_R2, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_L1, PAD_R1, 0, 1, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_R2, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_LEFT, PAD_RIGHT, 0, 1, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 2);
        g_CtlAxesOn[pad] = 0;
        break;
    case 0:
        CtlSetAction(pad, CTL_FIRE, PAD_R2, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_L1, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_L2, 0);
        CtlSetAction(pad, CTL_ACTION4, PAD_R1, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_R1, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_R3, 0);
        CtlSetAction(pad, CTL_AIM, PAD_L3, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 2, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x3C0000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 0, 0, 0, 0x3C0000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_LEFT, PAD_RIGHT, PAD_TRIANGLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_LEFT, PAD_RIGHT, PAD_TRIANGLE, 1, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 1);
        g_CtlAxesOn[pad] = 0;
        break;
    case 1:
        CtlSetAction(pad, CTL_FIRE, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_TRIANGLE, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_CIRCLE, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_L2, 0);
        CtlSetAction(pad, CTL_ACTION4, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_L3, 0);
        CtlSetAction(pad, CTL_AIM, PAD_R2, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 0, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x3C0000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 2, 0, 0, 0x3C0000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_L1, PAD_R1, 0, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_LEFT, PAD_RIGHT, 0, 0, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 1);
        g_CtlAxesOn[pad] = 1;
        break;
    case 2:
        CtlSetAction(pad, CTL_FIRE, PAD_R2, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_L1, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_R3, 0);
        CtlSetAction(pad, CTL_ACTION4, PAD_R1, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_R1, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_AIM, PAD_L2, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 0, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x3C0000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 2, 0, 0, 0x3C0000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_CIRCLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_LEFT, PAD_RIGHT, PAD_CIRCLE, 1, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_CIRCLE, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_LEFT, PAD_RIGHT, PAD_CIRCLE, 0, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 1);
        g_CtlAxesOn[pad] = 1;
        break;
    case 3:
        CtlSetAction(pad, CTL_FIRE, PAD_R2, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_CIRCLE, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_L1, 0);
        CtlSetAction(pad, CTL_ACTION4, PAD_R1, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_R1, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_R3, 0);
        CtlSetAction(pad, CTL_AIM, PAD_L2, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 2, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x3C0000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 0, 0, 0, 0x3C0000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_LEFT, PAD_RIGHT, PAD_TRIANGLE, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_TRIANGLE, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_LEFT, PAD_RIGHT, PAD_TRIANGLE, 1, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 1);
        g_CtlAxesOn[pad] = 1;
        break;
    case 4:
        CtlSetAction(pad, CTL_FIRE, PAD_SQUARE, 0);
        CtlSetAction(pad, CTL_JUMP, PAD_CIRCLE, 0);
        CtlSetAction(pad, CTL_HOLSTER, PAD_TRIANGLE, 0);
        CtlSetAction(pad, CTL_CROUCH, PAD_L2, 0);
        CtlSetAction(pad, CTL_ACTION4, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_ACTION, PAD_CROSS, 0);
        CtlSetAction(pad, CTL_PAUSE, PAD_START, 0);
        CtlSetAction(pad, CTL_FREE_AIM, PAD_R3, 0);
        CtlSetAction(pad, CTL_AIM, PAD_R2, 0);
        CtlAxisSetup(pad, AXIS_WALK, 3, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_STRAFE, 2, 0, 0, g_CtlDefSpeed, 0);
        CtlAxisSetup(pad, AXIS_PITCH, 1, 0, 0, 0x3C0000, invert);
        CtlAxisSetup(pad, AXIS_YAW, 0, 0, 0, 0x3C0000, 0);
        CtlDigitalSetup(pad, AXIS_WALK, PAD_UP, PAD_DOWN, PAD_CROSS, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_STRAFE, PAD_LEFT, PAD_RIGHT, 0, 0, g_CtlDefSpeed, 0, 1);
        CtlDigitalSetup(pad, AXIS_PITCH, PAD_UP, PAD_DOWN, PAD_CROSS, 1, 0x3C0000, invert, 1);
        CtlDigitalSetup(pad, AXIS_YAW, PAD_L1, PAD_R1, 0, 0, 0x3C0000, 0, 1);
        CtlDigitalSetAccel(pad, AXIS_WALK, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_STRAFE, 0x200000);
        CtlDigitalSetAccel(pad, AXIS_PITCH, 0x20000);
        CtlDigitalSetAccel(pad, AXIS_YAW, 0x20000);
        CtlSetAimMode(pad, 1);
        g_CtlAxesOn[pad] = 1;
        break;
    case -1:
        if (g_PadAnalog[pad] != 0) {
            return CtlLoadScheme(pad, 3, 0, unused);
        }
        return CtlLoadScheme(pad, 2, 0, unused);
    }
    return 0;
}

#ifdef LEVEL2P
/* CtlLoadScheme alterado por un potenciador. Con 1 invierte los ejes y con 2 baraja los ejes y los botones al azar. */
s32 CtlLoadSchemeAltered(s32 port, u32 scheme, u32 flip, s32 effect) {
    u32 moveAxis = -1;
    u32 strafeAxis = -1;
    u32 lookAxis = -1;
    u32 turnAxis = -1;
    u32 moveNeg = -1;
    u32 movePos = -1;
    u32 strafeNeg = -1;
    u32 strafePos = -1;
    u32 lookNeg = -1;
    u32 lookPos = -1;
    u32 turnNeg = -1;
    u32 turnPos = -1;
    s32 inv = 0;

    /* Barajado: ejes al azar sin repetir; los botones digitales de cada uno, según el eje que le tocó (la cruceta, o
       L1/R1 para el lateral con los ejes 0 y 1). Los del cabeceo no miran su eje: copian los del avance. */
    if (effect == 2) {
        flip = rand() & 1;
        inv = rand() & 1;
        moveAxis = rand() & 3;
        do {
            strafeAxis = rand() & 3;
        } while (strafeAxis == moveAxis);
        do {
            lookAxis = rand() & 3;
        } while (lookAxis == moveAxis || lookAxis == strafeAxis);
        do {
            turnAxis = rand() & 3;
        } while (turnAxis == moveAxis || turnAxis == strafeAxis || turnAxis == lookAxis);
        switch (moveAxis) {
        case 1:
        case 3:
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            break;
        case 0:
        case 2:
            moveNeg = PAD_LEFT;
            movePos = PAD_RIGHT;
            lookNeg = PAD_LEFT;
            lookPos = PAD_RIGHT;
            break;
        }
        switch (strafeAxis) {
        case 3:
            strafeNeg = PAD_UP;
            strafePos = PAD_DOWN;
            break;
        case 0:
        case 1:
            strafeNeg = PAD_L1;
            strafePos = PAD_R1;
            break;
        case 2:
            strafeNeg = PAD_LEFT;
            strafePos = PAD_RIGHT;
            break;
        }
        switch (turnAxis) {
        case 1:
        case 3:
            turnNeg = PAD_UP;
            turnPos = PAD_DOWN;
            break;
        case 0:
        case 2:
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        }
    } else {
        /* Invertido: los esquemas normales con todos los ejes del revés. */
        if (effect == 1) {
            flip = !flip;
            inv = 1;
        }
        switch (scheme) {
        case 5:
            moveAxis = 3;
            strafeAxis = 2;
            lookAxis = 1;
            turnAxis = 0;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_L1;
            strafePos = PAD_R1;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        case 0:
            moveAxis = 3;
            strafeAxis = 2;
            lookAxis = 1;
            turnAxis = 0;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_LEFT;
            strafePos = PAD_RIGHT;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        case 1:
            moveAxis = 3;
            strafeAxis = 0;
            lookAxis = 1;
            turnAxis = 2;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_L1;
            strafePos = PAD_R1;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        case 2:
            moveAxis = 3;
            strafeAxis = 0;
            lookAxis = 1;
            turnAxis = 2;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_LEFT;
            strafePos = PAD_RIGHT;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        case 3:
            moveAxis = 3;
            strafeAxis = 2;
            lookAxis = 1;
            turnAxis = 0;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_LEFT;
            strafePos = PAD_RIGHT;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_LEFT;
            turnPos = PAD_RIGHT;
            break;
        case 4:
            moveAxis = 3;
            strafeAxis = 2;
            lookAxis = 1;
            turnAxis = 0;
            moveNeg = PAD_UP;
            movePos = PAD_DOWN;
            strafeNeg = PAD_LEFT;
            strafePos = PAD_RIGHT;
            lookNeg = PAD_UP;
            lookPos = PAD_DOWN;
            turnNeg = PAD_L1;
            turnPos = PAD_R1;
            break;
        case -1:
            if (g_PadAnalog[port] != 0) {
                return CtlLoadScheme(port, 3, 0, effect);
            }
            return CtlLoadScheme(port, 2, 0, effect);
        }
    }
    /* Andar, paso lateral, cabeceo y giro: un eje analógico y un par de botones cada uno. */
    CtlAxisSetStick(port, 0, moveAxis, inv);
    CtlAxisSetStick(port, 1, strafeAxis, inv);
    CtlAxisSetStick(port, 2, lookAxis, flip);
    CtlAxisSetStick(port, 3, turnAxis, inv);
    CtlDigitalSetButtons(port, AXIS_WALK, moveNeg, movePos, inv);
    CtlDigitalSetButtons(port, AXIS_STRAFE, strafeNeg, strafePos, inv);
    CtlDigitalSetButtons(port, AXIS_PITCH, lookNeg, lookPos, flip);
    CtlDigitalSetButtons(port, AXIS_YAW, turnNeg, turnPos, inv);
    return 0;
}
#endif

ASM_PAD(1);
