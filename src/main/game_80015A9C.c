#include "slus.h"

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern s32 _spu_RXX;
extern s32 _spu_keystat;

/* libspu. Escribe en la tabla el estado de las 24 voces: 0 apagada, 1 encendida, 2 soltada con la envolvente aún
 * sonando y 3 encendida con la envolvente a 0. */
void SpuGetAllKeysStatus(s8 *status) {
    s32 n = 0x18;
    s32 i = 0;
    s32 one = 1;
    s32 three = 3;
    s32 two = 2;
    s8 *p = status;

    do {
        u16 v = ((SpuVoiceRegs *) (i * 0x10 + _spu_RXX))->adsrVol;

        if (_spu_keystat & (one << i)) {
            if (v != 0) {
                *p = one;
            } else {
                *p = three;
            }
        } else if (v != 0) {
            *p = two;
        } else {
            *p = 0;
        }
        i++;
        p++;
    } while (i < n);
}

ASM_PAD(1);
