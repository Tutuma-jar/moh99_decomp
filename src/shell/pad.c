/* Mando. */
#include "game.h"

s32 PadGetState(s32);
s32 PadInfoMode(s32, s32, s32);
s32 PadSetMainMode(s32, s32, s32);
void Pad_CheckMode(s32 port);
extern s32 g_PadEquiv1[];
extern s32 g_PadEquiv2[];
extern u8 g_PadRecheck[];
extern u8 g_PadWasGone[];
extern u8 g_PadModePending[];
extern u32 g_PadBits1;
extern u32 g_PadBits2;
extern s32 g_PadType2;

/* Un botón son cuatro bytes (`PadBtn`): pulsado, pulsado en el fotograma anterior, `changed` (se invierte en cada
 * flanco: 1 tras pulsar, 0 tras soltar, que además borra `used`) y `used` (Pad_Pressed ya lo consumió). Cada flanco
 * suma uno a g_TitleCount, que siembra rand() en Shell_Init. */
#define PADBTN_TOGGLE(b, o) \
    g_TitleCount++; \
    if ((b[o].changed = b[o].changed == 0) == 0) { \
        b[o].used = 0; \
    }

/* Botón de un solo mando: el bit BIT de sus botones. */
#define PADBTN_BIT(b, o, pad, bit) { \
    u8 old = b[o].down; \
    s16 v = ((pad) & (bit)) != 0; \
    MATCH_BLOCK_BEGIN /* bucle de una vuelta: sin él cambia Pad_Update (CD1) */ \
        u8 edge = old ^ v; \
        b[o].prev = old; \
        b[o].down = v; \
        if (edge) { \
            PADBTN_TOGGLE(b, o) \
        } \
    MATCH_BLOCK_END; }

#define PADBTN_SET(b, o, expr) { \
    u8 v; \
    b[o].prev = b[o].down; \
    if (expr) { \
        v = 1; \
    } else { \
        v = 0; \
        MATCH_BARRIER(); /* sin ella gcc convierte el if en un store-flag (BO2) */ \
    } \
    b[o].down = v; \
    if (v != b[o].prev) { \
        PADBTN_TOGGLE(b, o) \
    } }

#define PADBTN_STICK(b, o, on, c) { \
    u8 v; \
    b[o].prev = b[o].down; \
    if (on && (c) >= 0xF7) { \
        MATCH_BARRIER(); /* como en PADBTN_SET */ \
        v = 1; \
    } else { \
        v = 0; \
    } \
    b[o].down = v; \
    if (v != b[o].prev) { \
        PADBTN_TOGGLE(b, o) \
    } }

/* Botón lógico común: cualquiera de los dos mandos. */
#define PADBTN_MASK(b, o, m) { \
    s32 v; \
    b[o].prev = b[o].down; \
    b[o].down = (g_PadBits1 & (m)) || (g_PadBits2 & (m)); \
    v = b[o].down; \
    if (b[o].prev != v) { \
        PADBTN_TOGGLE(b, o) \
    } }

#define PAD_ANALOG(pad, m) (pad != 0 && (u32) (m - 1) < 2)

/* Lee los dos mandos y actualiza la tabla de botones lógicos (estado, anterior y flanco), con los sticks analógicos como direcciones. */
void Pad_Update(void) {
    /* Cada mando: los botones (negados: el hardware da 0 al pulsar), su tipo y los cuatro ejes; sin mando, nada
       pulsado. */
    if (g_PadBuf0[0] == 0) {
        g_PadBits1 = ~((g_PadBuf0[2] << 8) | g_PadBuf0[3]);
        Pad_CheckMode(0);
        g_Pad1LeftX = g_PadBuf0[6];
        g_Pad1LeftY = g_PadBuf0[7];
        g_Pad1RightX = g_PadBuf0[4];
        g_Pad1RightY = g_PadBuf0[5];
    } else {
        g_PadBits1 = 0;
        g_PadType[0] = PADTYPE_NONE;
    }
    if (g_PadBuf1[0] == 0) {
        g_PadBits2 = ~((g_PadBuf1[2] << 8) | g_PadBuf1[3]);
        Pad_CheckMode(1);
        g_Pad2LeftX = g_PadBuf1[6];
        g_Pad2LeftY = g_PadBuf1[7];
        g_Pad2RightX = g_PadBuf1[4];
        g_Pad2RightY = g_PadBuf1[5];
    } else {
        g_PadBits2 = 0;
        g_PadType2 = PADTYPE_NONE;
    }
    /* Los botones propios de cada jugador (izquierda y derecha de la cruceta y del stick izquierdo, aspa, triángulo,
       start y select). */
    PADBTN_BIT(g_PadBtn1, BTN1_LEFT, g_PadBits1, PAD_LEFT)
    PADBTN_BIT(g_PadBtn1, BTN1_RIGHT, g_PadBits1, PAD_RIGHT)
    PADBTN_SET(g_PadBtn1, BTN1_STICK_LEFT, PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftX < 9)
    PADBTN_STICK(g_PadBtn1, BTN1_STICK_RIGHT, PAD_ANALOG(g_PadBits1, g_PadType[0]), g_Pad1LeftX)
    PADBTN_BIT(g_PadBtn1, BTN1_CROSS, g_PadBits1, PAD_CROSS)
    PADBTN_BIT(g_PadBtn1, BTN1_TRIANGLE, g_PadBits1, PAD_TRIANGLE)
    PADBTN_BIT(g_PadBtn1, BTN1_START, g_PadBits1, PAD_START)
    PADBTN_BIT(g_PadBtn1, BTN1_SELECT, g_PadBits1, PAD_SELECT)
    PADBTN_BIT(g_PadBtn2, BTN2_LEFT, g_PadBits2, PAD_LEFT)
    PADBTN_BIT(g_PadBtn2, BTN2_RIGHT, g_PadBits2, PAD_RIGHT)
    PADBTN_SET(g_PadBtn2, BTN2_STICK_LEFT, PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftX < 9)
    PADBTN_STICK(g_PadBtn2, BTN2_STICK_RIGHT, PAD_ANALOG(g_PadBits2, g_PadType2), g_Pad2LeftX)
    PADBTN_BIT(g_PadBtn2, BTN2_CROSS, g_PadBits2, PAD_CROSS)
    PADBTN_BIT(g_PadBtn2, BTN2_TRIANGLE, g_PadBits2, PAD_TRIANGLE)
    PADBTN_BIT(g_PadBtn2, BTN2_START, g_PadBits2, PAD_START)
    PADBTN_BIT(g_PadBtn2, BTN2_SELECT, g_PadBits2, PAD_SELECT)
    /* Los comunes, de cualquiera de los dos mandos; el stick cuenta como dirección cerca de sus extremos (< 9 o >=
       247) y solo en modo analógico. */
    PADBTN_MASK(g_PadBtn1, BTN_UP, PAD_UP) PADBTN_MASK(g_PadBtn2, BTN_UP, PAD_UP)
    PADBTN_MASK(g_PadBtn1, BTN_DOWN, PAD_DOWN) PADBTN_MASK(g_PadBtn2, BTN_DOWN, PAD_DOWN)
    PADBTN_MASK(g_PadBtn1, BTN_LEFT, PAD_LEFT) PADBTN_MASK(g_PadBtn2, BTN_LEFT, PAD_LEFT)
    PADBTN_MASK(g_PadBtn1, BTN_RIGHT, PAD_RIGHT) PADBTN_MASK(g_PadBtn2, BTN_RIGHT, PAD_RIGHT)
    PADBTN_MASK(g_PadBtn1, BTN_L1, PAD_L1) PADBTN_MASK(g_PadBtn2, BTN_L1, PAD_L1)
    PADBTN_MASK(g_PadBtn1, BTN_L2, PAD_L2) PADBTN_MASK(g_PadBtn2, BTN_L2, PAD_L2)
    PADBTN_MASK(g_PadBtn1, BTN_TRIANGLE, PAD_TRIANGLE) PADBTN_MASK(g_PadBtn2, BTN_TRIANGLE, PAD_TRIANGLE)
    PADBTN_MASK(g_PadBtn1, BTN_CROSS, PAD_CROSS) PADBTN_MASK(g_PadBtn2, BTN_CROSS, PAD_CROSS)
    PADBTN_MASK(g_PadBtn1, BTN_SQUARE, PAD_SQUARE) PADBTN_MASK(g_PadBtn2, BTN_SQUARE, PAD_SQUARE)
    PADBTN_MASK(g_PadBtn1, BTN_CIRCLE, PAD_CIRCLE) PADBTN_MASK(g_PadBtn2, BTN_CIRCLE, PAD_CIRCLE)
    PADBTN_MASK(g_PadBtn1, BTN_R1, PAD_R1) PADBTN_MASK(g_PadBtn2, BTN_R1, PAD_R1)
    PADBTN_MASK(g_PadBtn1, BTN_R2, PAD_R2) PADBTN_MASK(g_PadBtn2, BTN_R2, PAD_R2)
    PADBTN_MASK(g_PadBtn1, BTN_START, PAD_START) PADBTN_MASK(g_PadBtn2, BTN_START, PAD_START)
    PADBTN_MASK(g_PadBtn1, BTN_SELECT, PAD_SELECT) PADBTN_MASK(g_PadBtn2, BTN_SELECT, PAD_SELECT)
    PADBTN_SET(g_PadBtn1, BTN_STICK_LEFT, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftX < 9) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftX < 9))
    PADBTN_SET(g_PadBtn2, BTN_STICK_LEFT, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftX < 9) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftX < 9))
    PADBTN_SET(g_PadBtn1, BTN_STICK_RIGHT, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftX >= 0xF7) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftX >= 0xF7))
    PADBTN_SET(g_PadBtn2, BTN_STICK_RIGHT, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftX >= 0xF7) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftX >= 0xF7))
    PADBTN_SET(g_PadBtn1, BTN_STICK_UP, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftY < 9) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftY < 9))
    PADBTN_SET(g_PadBtn2, BTN_STICK_UP, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftY < 9) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftY < 9))
    PADBTN_SET(g_PadBtn1, BTN_STICK_DOWN, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftY >= 0xF7) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftY >= 0xF7))
    PADBTN_SET(g_PadBtn2, BTN_STICK_DOWN, (PAD_ANALOG(g_PadBits1, g_PadType[0]) && g_Pad1LeftY >= 0xF7) ||
               (PAD_ANALOG(g_PadBits2, g_PadType2) && g_Pad2LeftY >= 0xF7))
}

/* Dice si el botón lógico N se acaba de pulsar, y consume la pulsación (también la de su botón equivalente). */
s32 Pad_Pressed(s32 n) {
    s32 m;

    /* Los botones lógicos 0–17 son de cualquier mando, 18–25 solo del primero y 26–33 solo del segundo. Al consumir
       uno se consume también su equivalente (el común o, desde el de un mando, el que dan g_PadEquiv1/g_PadEquiv2). */
    if (g_PadBtn2[n].changed != 0 && !(n >= 0x12 && n < 0x1A) && g_PadBtn2[n].used == 0) {
        g_PadBtn2[n].used = 1;
        if (n < 0x12) {
            g_PadBtn1[n].used = 1;
        } else if (n >= 0x1A) {
            m = g_PadEquiv2[n - 0x1A];
            if (m != -1) {
                g_PadBtn1[m].used = 1;
                g_PadBtn2[m].used = 1;
            }
        }
        return 1;
    }
    if (g_PadBtn1[n].changed != 0 && !(n >= 0x1A && n < 0x22) && g_PadBtn1[n].used == 0) {
        g_PadBtn1[n].used = 1;
        if (n < 0x12) {
            g_PadBtn2[n].used = 1;
        } else if (n < 0x1A) {
            m = g_PadEquiv1[n - 0x12];
            if (m != -1) {
                g_PadBtn1[m].used = 1;
                g_PadBtn2[m].used = 1;
            }
        }
        return 1;
    }
    return 0;
}

/* Vigila el estado del mando de un puerto y lo pasa a modo analógico cuando se conecta uno compatible. */
void Pad_CheckMode(s32 port) {
    u8 *buf;
    s32 sioPort;
    u32 type;
    s32 changed = 0;

    /* Al conectarse un mando (o si se pide), se intenta pasarlo a modo analógico y se reintenta mientras no esté
       listo. */
    if ((g_PadWasGone[port] != 0 && g_PadType[port] != PADTYPE_NONE) || g_PadRecheck[port] != 0) {
        changed = 1;
    }
    g_PadRecheck[port] = 0;
    if (g_PadType[port] == PADTYPE_NONE) {
        g_PadWasGone[port] = 1;
    } else {
        g_PadWasGone[port] = 0;
    }
    g_PadType[port] = PADTYPE_DIGITAL;
    if (port == 0) {
        buf = g_PadBuf0;
        sioPort = 0;
    } else {
        buf = g_PadBuf1;
        sioPort = 0x10;
    }
    type = buf[1] >> 4;
    if ((changed & 0xFF) || g_PadModePending[port] != 0) {
        s32 state = PadGetState(port);

        if (state != 2 && state != 6) {
            g_PadModePending[port] = 1;
        } else {
            g_PadModePending[port] = 0;
            PadSetMainMode(port * 0x10, 1, 0);
        }
    }
    /* En modo analógico: DualShock si tiene modo extendido, si no analógico sencillo. */
    if (type == 7) {
        if (PadInfoMode(sioPort, 2, 0) != 0) {
            g_PadType[port] = PADTYPE_DUALSHOCK;
        } else {
            g_PadType[port] = PADTYPE_ANALOG;
        }
    }
}
