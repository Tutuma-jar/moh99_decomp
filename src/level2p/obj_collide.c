/* Choques entre objetos: piezas, cajas, rayos y daño. */
#include "game.h"
#include "../level/obj_collide.c"

#if 0 /* asm propio de LEVEL2P que usa ese archivo (splat lo extrae por estas líneas) */
INCLUDE_ASM("asm/level2p/nonmatchings/obj_collide", Obj_CalcHitPoints);
#endif
