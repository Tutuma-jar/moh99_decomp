/* Carga de la escena: texturas, modelos, propiedades y sonidos. */
#include "game.h"
#include "../level/load_scene.c"

#if 0 /* asm propio de LEVEL2P que usa ese archivo (splat lo extrae por estas líneas) */
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_CharFileWermA);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_CharTafPath1);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_PlayersDir);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_CharTafPath2);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_WeaponsTafPath);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_WeaponsDir);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_CharBsdPath1);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_CharBsdPath2);
INCLUDE_RODATA("asm/level2p/nonmatchings/load_scene", s_WeaponsBsdPath);
#endif
