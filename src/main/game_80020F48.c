#include "slus.h"

typedef char *va_list;

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 printf();
void _spu_FwriteByIO(u16 *src, u32 size);
s32 _spu_t(s32 mode, ...);
void _spu_FsetDelayW(void);
void _spu_FsetDelayR(void);
void _spu_Fw1ts(void);
s32 DeliverEvent(u32, s32);

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern char s_SpuTimeout[], s_SpuWaitReset[], s_SpuWaitWrdy[], s_SpuWaitDmaf[];
extern u8 *_spu_RXX;
extern s32 *_spu_madr;
extern s32 *_spu_bcr;
extern s32 *_spu_chcr;
extern s32 *_spu_dpcr;
extern s32 *_spu_delay;
extern u16 _spu_tsa;
extern s32 _spu_transMode;
extern s32 _spu_addrMode;
extern s32 _spu_mem_mode;
extern s32 _spu_mem_mode_plus;
extern u32 _spu_mem_mode_unit;
extern s32 _spu_mem_mode_unitM;
extern s32 _spu_inTransfer;
extern void (*volatile _spu_transferCallback)(void);
extern s32 _spu_IRQCallback;
extern u16 _spu_dummy[];
extern s32 _spu_dmaDir;
extern s32 _spu_dmaAddr;
extern u32 _spu_dmaBlocks;
extern u16 _spu_RQ[];

/* Los registros como campos de una estructura volátil: con `SPU_REG` gcc ordena las cargas de otra forma (research AY). */
#define SPU ((volatile SpuRegs *)_spu_RXX)
#define SPU_REG(off) (*(volatile u16 *)(_spu_RXX + (off)))

/* libspu. Reinicia la SPU y sus registros. */
s32 _spu_init(s32 mode) {
    u32 k;
    s32 i;

    *_spu_dpcr |= 0xB0000;
    _spu_transMode = 0;
    _spu_addrMode = 0;
    _spu_tsa = 0;
    SPU_REG(0x180) = 0;
    SPU_REG(0x182) = 0;
    SPU_REG(0x1AA) = 0;
    _spu_Fw1ts();
    SPU_REG(0x180) = 0;
    SPU_REG(0x182) = 0;
    k = 0;
    while (SPU_REG(0x1AE) & 0x7FF) {
        if (++k >= 0xF01) {
            printf(s_SpuTimeout, s_SpuWaitReset);
            break;
        }
    }
    _spu_mem_mode = 2;
    _spu_mem_mode_plus = 3;
    _spu_mem_mode_unit = 8;
    _spu_mem_mode_unitM = 7;
    SPU_REG(0x1AC) = 4;
    SPU_REG(0x184) = 0;
    SPU_REG(0x186) = 0;
    SPU_REG(0x18C) = 0xFFFF;
    SPU_REG(0x18E) = 0xFFFF;
    SPU_REG(0x198) = 0;
    SPU_REG(0x19A) = 0;
    for (i = 0; i < 10; i++) {
        ((volatile u16 *)_spu_RQ)[i] = 0;
    }
    if (mode == 0) {
        volatile u16 *v;
        s32 c1;
        s32 c2;

        _spu_tsa = 0x200;
        SPU_REG(0x190) = 0;
        SPU_REG(0x192) = 0;
        SPU_REG(0x194) = 0;
        SPU_REG(0x196) = 0;
        SPU_REG(0x1B0) = 0;
        SPU_REG(0x1B2) = 0;
        SPU_REG(0x1B4) = 0;
        SPU_REG(0x1B6) = 0;
        _spu_FwriteByIO(_spu_dummy, 0x10);
        i = 0;
        c1 = 0x3FFF;
        c2 = 0x200;
        v = (volatile u16 *)_spu_RXX;
        for (; i < 24; i++) {
            v[0] = 0;
            v[1] = 0;
            v[2] = c1;
            v[3] = c2;
            v[4] = 0;
            v[5] = 0;
            v += 8;
        }
        SPU_REG(0x188) = 0xFFFF;
        SPU_REG(0x18A) = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        SPU_REG(0x18C) = 0xFFFF;
        SPU_REG(0x18E) = 0xFF;
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
        _spu_Fw1ts();
    }
    _spu_inTransfer = 1;
    SPU_REG(0x1AA) = 0xC000;
    _spu_transferCallback = 0;
    _spu_IRQCallback = 0;
    return 0;
}

/* El `for` va como `if (n > 0) do … while`: la guarda que duplica jump, combinada con el `i = 0`,
   deja un `(use (reg))` tras la etiqueta y agranda el marco (S26, S28). Los registros de las lecturas
   del SPU van fijados. */

/* libspu. Escribe en la memoria de sonido por E/S, sin DMA. */
void _spu_FwriteByIO(u16 *src, u32 size) {
    u32 k;
    u16 status;

    {
        MATCH_REG(u32, t, "$5");

        t = SPU_REG(0x1AE);
        MATCH_OPAQUE(t);
        status = t & 0x7FF;
    }
    SPU_REG(0x1A6) = _spu_tsa;
    _spu_Fw1ts();
    while (size != 0) {
        s32 i;
        s32 n = 0x40;

        if (size < 0x41) n = size;
        i = 0;
        if (n > 0) {
            u8 *b = _spu_RXX;

            do {
                *(volatile u16 *)(b + 0x1A8) = *src++;
                i += 2;
            } while (i < n);
        }
        {
            MATCH_REG(u32, t, "$4");

            t = SPU_REG(0x1AA);
            MATCH_OPAQUE(t);
            {
                MATCH_REG(u32, r, "$2") = (t & 0xFFCF) | 0x10;

                SPU_REG(0x1AA) = r;
            }
        }
        _spu_Fw1ts();
        k = 0;
        while (SPU_REG(0x1AE) & 0x400) {
            if (++k >= 0xF01) {
                printf(s_SpuTimeout, s_SpuWaitWrdy);
                break;
            }
        }
        _spu_Fw1ts();
        _spu_Fw1ts();
        size -= n;
    }
    {
        MATCH_REG(u32, t, "$4");

        t = SPU_REG(0x1AA);
        MATCH_OPAQUE(t);
        {
            MATCH_REG(u32, r, "$3") = t & 0xFFCF;

            SPU_REG(0x1AA) = r;
        }
    }
    k = 0;
    while ((SPU_REG(0x1AE) & 0x7FF) != status) {
        if (++k >= 0xF01) {
            printf(s_SpuTimeout, s_SpuWaitDmaf);
            break;
        }
    }
}

/* La vuelta del bucle va en asm: el reorg de gcc 2.7.2 roba el `addiu` del destino pero añade un
   `addiu v1,v1,-1` a la salida (S25); con el `i++` en asm no se pliega con el `i = 0`. Con PORTABLE, el bucle en C
   (CD1). */

/* libspu. Interrupción de fin de DMA de la SPU. */
void _spu_FiDMA(void) {
    u32 i;
    u8 *b;

    if (_spu_dmaDir == 0) {
        _spu_Fw1ts();
    }
    b = _spu_RXX;
    *(volatile u16 *)(b + 0x1AA) &= ~0x30;
#ifndef PORTABLE
    i = 0;
    if (*(volatile u16 *)(b + 0x1AA) & 0x30) {
        __asm__("addiu %0, %0, 1" : "=r"(i) : "0"(i));
    loop:
        if (i < 0xF01) {
            u32 t = *(volatile u16 *)(b + 0x1AA) & 0x30;

            __asm__ __volatile__(".set noreorder\n\tbnez %1, %2\n\taddiu %0, %0, 1\n\t.set reorder"
                                 : "=r"(i) : "r"(t), "i"(&&loop), "0"(i), "r"(b));
        }
    }
#else
    /* Espera a que la SPU acabe la transferencia, como mucho 0xF01 lecturas. */
    for (i = 0; i < 0xF01 && (*(volatile u16 *)(b + 0x1AA) & 0x30); i++) {
    }
#endif
    if (_spu_transferCallback != NULL) {
        _spu_transferCallback();
    } else {
        DeliverEvent(0xF0000009, 0x20);
    }
}

/* libspu. Órdenes de transferencia: dirección, modo y arranque. */
#define va_arg(ap, T) (((T *)((ap) += sizeof(T)))[-1])

s32 _spu_t(s32 mode, ...) {
    u32 i;
    u32 arg; /* argumento leído: dirección de la SPU (modo 2), dirección en RAM y tamaño (modo 3) */
    u16 m;
    u32 tsa;
    u32 ch;
    va_list ap = (char *)&mode + 4;

    switch (mode) {
    case 2:
        arg = va_arg(ap, u32);
        _spu_tsa = arg >> _spu_mem_mode_plus;
        SPU->transferAddr = _spu_tsa;
        break;
    case 1:
        tsa = _spu_tsa;
        _spu_dmaDir = 0;
        i = 0;
        while (SPU->transferAddr != tsa) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        SPU->ctrl = (SPU->ctrl & ~0x30) | 0x20;
        break;
    case 0:
        tsa = _spu_tsa;
        _spu_dmaDir = 1;
        i = 0;
        while (SPU->transferAddr != tsa) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        SPU->ctrl |= 0x30;
        break;
    case 3:
        if (_spu_dmaDir == 1) {
            m = 0x30;
        } else {
            m = 0x20;
        }
        i = 0;
        while ((SPU->ctrl & 0x30) != m) {
            if (++i > 0xF00) {
                return -2;
            }
        }
        if (_spu_dmaDir == 1) {
            _spu_FsetDelayR();
        } else {
            _spu_FsetDelayW();
        }
        arg = va_arg(ap, u32);
        _spu_dmaAddr = arg;
        arg = va_arg(ap, u32);
        _spu_dmaBlocks = arg / 0x40;
        _spu_dmaBlocks += (arg % 0x40) ? 1 : 0;
        *_spu_madr = _spu_dmaAddr;
        *_spu_bcr = (_spu_dmaBlocks << 16) | 0x10;
        if (_spu_dmaDir == 1) {
            ch = 0x01000200;
        } else {
            ch = 0x01000201;
        }
        *_spu_chcr = ch;
        break;
    }
    return 0;
}

/* libspu. Escribe un bloque en la memoria de sonido. */
s32 _spu_Fw(s32 addr, s32 size) {
    if (_spu_transMode != 0) {
        _spu_FwriteByIO(addr, size);
        return size;
    }
    _spu_t(2, _spu_tsa << _spu_mem_mode_plus);
    _spu_t(1);
    _spu_t(3, addr, size);
    return size;
}

/* libspu. Escribe un registro de dirección. */
void _spu_FsetRXX(s32 reg, u32 val, s32 shift) {
    if (shift == 0) {
        ((u16 *)_spu_RXX)[reg] = val;
    } else {
        ((u16 *)_spu_RXX)[reg] = val >> _spu_mem_mode_plus;
    }
}

/* libspu. Escribe un registro de dirección ajustado al modo de memoria. */
u32 _spu_FsetRXXa(s32 reg, u32 addr) {
    u32 v;
    MATCH_REG(u32, r, "$3"); /* pin: sin él cambia la función (CD1) */

    if (_spu_mem_mode != 0 && addr % _spu_mem_mode_unit != 0) {
        addr += _spu_mem_mode_unit;
        addr &= ~_spu_mem_mode_unitM;
    }
    v = addr >> _spu_mem_mode_plus;
    r = v;
    switch (reg) {
    case -1:
        return r & 0xFFFF;
    case -2:
        return addr;
    }
    ((u16 *)_spu_RXX)[reg] = v;
    return addr;
}

/* libspu. Ajusta el control de DMA de la SPU. */
void _spu_FsetPCR(s32 on) {
    *_spu_dpcr &= 0xFFF8FFFF;
    if (on != 0) {
        *_spu_dpcr |= 0x30000;
    } else {
        *_spu_dpcr |= 0x50000;
    }
}

/* libspu. Retardo del bus para escribir. */
void _spu_FsetDelayW(void) {
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x20000000;
}

/* libspu. Retardo del bus para leer. */
void _spu_FsetDelayR(void) {
    *_spu_delay = (*_spu_delay & 0xF0FFFFFF) | 0x22000000;
}

/* libspu. Espera corta. */
void _spu_Fw1ts(void) {
    volatile s32 i;
    volatile s32 x = 13;

    for (i = 0; i < 60; i += 1) {
        x *= 13;
    }
}

ASM_PAD(3);
