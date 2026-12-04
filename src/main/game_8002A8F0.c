#include "slus.h"

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern s32 _spu_mem_mode_plus;
extern u32 *_spu_memList;

/* libspu. 1 si la dirección queda antes del final de algún bloque reservado de la memoria de sonido (dentro de él o
 * antes de su comienzo); 0 si no hay lista o ningún bloque cumple. */
s32 _SpuIsInAllocateArea_(u32 addr) {
    u32 *p;
    u32 *q;
    u32 m1, m2, m3;

    addr <<= _spu_mem_mode_plus;
    if ((q = _spu_memList) == NULL) {
        return 0;
    }
    m1 = 0x80000000;
    m2 = 0x40000000;
    m3 = 0x0FFFFFFF;
    for (p = q;; p += 2) {
        u32 v;

        if (p[0] & m1) {
            continue;
        }
        if (p[0] & m2) {
            break;
        }
        v = p[0] & m3;
        if (v >= addr) {
            return 1;
        }
        if (addr < v + p[1]) {
            return 1;
        }
    }
    return 0;
}

ASM_PAD(1);
