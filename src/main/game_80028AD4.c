#include "slus.h"

typedef struct {
    u8 b[4];
} Bytes4;

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern void (*StFunc1)();
extern s32 StRingBusy;
extern u8 *StRingAddr;
extern s32 StRingIdx1;
extern s32 StRingIdx2;
extern s32 StLastFrame;
extern Bytes4 StLastLoc;

/* libcd. Datos listos del flujo: anota el sector en el anillo. */
void data_ready_callback(void) {
    u8 *e = StRingAddr + (StRingIdx2 << 5);

    *(s16 *)e = 2;
    StLastLoc = *(Bytes4 *)(e + 0x1C);
    StLastFrame = *(s32 *)(e + 8);
    StRingIdx2 = StRingIdx1;
    if (StFunc1 != NULL) {
        StFunc1();
    }
    StRingBusy = 0;
}
