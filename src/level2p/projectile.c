/* Proyectiles y armas: balas, granadas, cohetes, munición del HUD. */
#include "game.h"
#include "../level/projectile.c"

#if 0 /* asm propio de LEVEL2P que usa ese archivo (splat lo extrae por estas líneas) */
INCLUDE_ASM("asm/level2p/nonmatchings/projectile", Vec_AnglesTo);
#endif
