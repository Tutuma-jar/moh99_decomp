#include "slus.h"

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern void *rcnt_irq;
extern s32 rcnt_regs;
extern s32 rcnt_irq_mask[];

/* libapi. Programa el objetivo y el modo de un contador raíz. */
s32 SetRCnt(s32 spec, s16 target, s32 mode) {
    s32 i = spec & 0xFFFF;
    s16 m = 0x48;

    if (i >= 3) {
        return 0;
    }
    ((RCntRegs *) (i * 0x10 + rcnt_regs))->mode = 0;
    ((volatile RCntRegs *) (i * 0x10 + rcnt_regs))->target = target;
    if ((u32)i < 2) {
        if (mode & 0x10) {
            m = 0x49;
        }
        if (!(mode & 1)) {
            m |= 0x100;
        }
    } else if (i == 2) {
        if (!(mode & 1)) {
            m = 0x248;
        }
    }
    if (mode & 0x1000) {
        m |= 0x10;
    }
    ((RCntRegs *) (i * 0x10 + rcnt_regs))->mode = m;
    return 1;
}

/* libapi. Habilita la interrupción de un contador raíz. */
s32 StartRCnt(s32 spec) {
    s32 i = spec & 0xFFFF;

    ((IrqRegs *) rcnt_irq)->mask |= rcnt_irq_mask[i];
    return i < 3;
}

/* libapi. Deshabilita la interrupción de un contador raíz. */
s32 StopRCnt(s32 spec) {
    ((IrqRegs *) rcnt_irq)->mask &= ~rcnt_irq_mask[spec & 0xFFFF];
    return 1;
}

/* libapi. Pone a cero un contador raíz. */
s32 ResetRCnt(s32 spec) {
    s32 i = spec & 0xFFFF;

    if (i >= 3) {
        return 0;
    }
    *(u16 *)(rcnt_regs + i * 16) = 0;
    return 1;
}

ASM_PAD(1);
