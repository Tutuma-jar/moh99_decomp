/* Choques con la geometría del nivel: suelo, rayos y zonas de choque. */
#include "game.h"
#include "../level/collide.c"

#if 0 /* asm propio de LEVEL2P que usa ese archivo (splat lo extrae por estas líneas) */
INCLUDE_RODATA("asm/level2p/nonmatchings/collide", g_OverlayId);
#endif
