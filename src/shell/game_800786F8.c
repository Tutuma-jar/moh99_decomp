#include "shell.h"

extern s32 *d_mdec_in_madr, *d_mdec_in_bcr, *d_mdec_in_chcr, *d_mdec_out_madr, *d_mdec_out_bcr, *d_mdec_out_chcr;
extern s32 *d_mdec0, *d_mdec1, *d_dpcr;
extern u8 s_MdecBadOption[], s_MdecInSync[], s_MdecOutSync[], s_MdecTimeout[];
extern u8 MDEC_quant[], MDEC_scale[];
s32 printf();
void MDEC_in(u32 *buf, u32 size);
s32 MDEC_timeout(char *msg);

s32 ResetCallback();
INCLUDE_RODATA("asm/shell/nonmatchings/game_800786F8", s_MdecBadOption);

void MDEC_reset(s32 option);

/* libpress. Reinicia el MDEC (modo 0, también sus callbacks). */
void DecDCTReset(s32 mode) {
    if (mode == 0) {
        ResetCallback();
    }
    MDEC_reset(mode);
}


/* libpress. Envía al MDEC un bloque de datos con el modo de color pedido. */
void DecDCTin(u32 *buf, s32 mode) {
    if (mode & 1) {
        *buf &= ~0x08000000;
    } else {
        *buf |= 0x08000000;
    }
    if (mode & 2) {
        *buf |= 0x02000000;
    } else {
        *buf &= ~0x02000000;
    }
    MDEC_in(buf, *(u16 *)buf);
}

void MDEC_out(s32 buf, u32 size);

/* libpress. Pide al MDEC la salida de N palabras. */
void DecDCTout(s32 buf, u32 size) {
    MDEC_out(buf, size);
}

s32 DMACallback(s32, s32);

/* libpress. Instala el callback de fin de salida. */
void DecDCToutCallback(s32 func) {
    DMACallback(1, func);
}


/* libpress. Reinicia el hardware del MDEC y carga las tablas. */
void MDEC_reset(s32 option) {
    switch (option) {
    case 0:
        *d_mdec1 = 0x80000000;
        *d_mdec_in_chcr = 0;
        *d_mdec_out_chcr = 0;
        *d_mdec1 = 0x60000000;
        MDEC_in((u32 *)MDEC_quant, 32);
        MDEC_in((u32 *)MDEC_scale, 32);
        break;
    case 1:
        *d_mdec1 = 0x80000000;
        *d_mdec_in_chcr = 0;
        *d_mdec_out_chcr = 0;
        *(volatile s32 *)d_mdec_out_chcr;
        *d_mdec1 = 0x60000000;
        break;
    default:
        printf(s_MdecBadOption, option);
        break;
    }
}


INCLUDE_RODATA("asm/shell/nonmatchings/game_800786F8", s_MdecInSync);

s32 MDEC_in_sync(void);

/* libpress. Envía datos al MDEC por DMA. */
void MDEC_in(u32 *buf, u32 size) {
    MDEC_in_sync();
    *d_dpcr |= 0x88;
    *d_mdec_in_madr = (s32)(buf + 1);
    *d_mdec_in_bcr = ((size >> 5) << 0x10) | 0x20;
    *d_mdec0 = *buf;
    *d_mdec_in_chcr = 0x01000201;
}

INCLUDE_RODATA("asm/shell/nonmatchings/game_800786F8", s_MdecOutSync);

s32 MDEC_out_sync(void);

/* libpress. Recibe datos del MDEC por DMA. */
void MDEC_out(s32 buf, u32 size) {
    MDEC_out_sync();
    *d_dpcr |= 0x88;
    *d_mdec_out_chcr = 0;
    *d_mdec_out_madr = buf;
    *d_mdec_out_bcr = ((size >> 5) << 0x10) | 0x20;
    *d_mdec_out_chcr = 0x01000200;
}


/* libpress. Espera el fin de la entrada; a las 0x100000 vueltas, MDEC_timeout (aviso y reinicio) y -1. */
s32 MDEC_in_sync(void) {
    volatile s32 cnt = 0x100000;

    while (*(volatile s32 *)d_mdec1 & 0x20000000) {
        if (--cnt == -1) {
            MDEC_timeout(s_MdecInSync);
            return -1;
        }
    }
    return 0;
}


/* libpress. Espera el fin de la salida; a las 0x100000 vueltas, MDEC_timeout (aviso y reinicio) y -1. */
s32 MDEC_out_sync(void) {
    volatile s32 cnt = 0x100000;

    while (*(volatile s32 *)d_mdec_out_chcr & 0x1000000) {
        if (--cnt == -1) {
            MDEC_timeout(s_MdecOutSync);
            return -1;
        }
    }
    return 0;
}


/* libpress. Registro de estado del MDEC. */
s32 MDEC_status(void) {
    return *d_mdec1;
}

INCLUDE_RODATA("asm/shell/nonmatchings/game_800786F8", s_MdecTimeout);


/* libpress. Avisa del tiempo agotado y reinicia el MDEC. */
s32 MDEC_timeout(char *msg) {
    printf(s_MdecTimeout, msg);
    *d_mdec1 = 0x80000000;
    *d_mdec_in_chcr = 0;
    *d_mdec_out_chcr = 0;
    *(volatile s32 *)d_mdec_out_chcr;
    *(volatile s32 *)d_mdec1 = 0x60000000;
    return 0;
}

ASM_PAD(3);
