/* Progreso de la campaña: misiones, armas y medallas. */
#include "game.h"

void Progress_NextLevel(void);
void Progress_SaveWeapons();
void Progress_AddStats(void);
void Progress_AwardMedals(void);
void Progress_CompleteMission();

/* Al volver de un nivel, apunta el resultado en la partida. Nivel superado, armas, estadísticas, medallas y misión completa. */
void Progress_Update(s32 next) {
    s32 f = next;

    if (g_LevelExitReason != REASON_TITLE) {
        s32 *pj;
        s32 five = REASON_DONE;

        if (g_LaunchMode != LAUNCH_3 && g_LevelExitReason != five &&
            ((pj = &g_LaunchLevel, g_LevelExitReason == REASON_ENDED) || g_LevelExitReason == REASON_WON)) {
            s16 st;
            MisEntry *tbl = g_Missions;
            MisEntry *e = &tbl[*&g_LaunchMission];

            /* Nivel superado (no saltado desde el menú de pruebas): si era el último, la misión se marca jugada;
               luego munición, estadísticas, medallas y misión completa. */
            if (*pj + 1 >= e->levelCount) {
                g_GameOpts.mis[e->slot].played = 1;
            }
            Progress_SaveWeapons();
            Progress_AddStats();
            Progress_AwardMedals();
            Progress_CompleteMission();
            st = 5;
            /* Se abre el nivel siguiente: el de Progress_NextLevel o, a mano, el que sigue (tras el último, el
               primero de la misión siguiente; tras la 6.ª, la 8.ª). */
            if (f & 0xFF) {
                Progress_NextLevel();
            } else {
                s32 i = *&g_LaunchMission;
                s32 j = *pj + 1;

                if (j >= tbl[i].levelCount) {
                    j = 0;
                    if (i == five) {
                        i = 7;
                    } else {
                        i++;
                    }
                }
                if (i < 8) {
                    s32 slot = g_Missions[i].slot;

                    g_GameOpts.mis[slot].lv[j].open = 1;
                }
            }
            g_LevelExitReason = st;
        }
    }
}

/* Avanza al siguiente nivel o, si era el último, al primero de la siguiente misión (saltando la de índice 6; tras la
   última se queda en su último nivel), lo apunta en GameOpts.curLevel y lo abre (LevelRec.open). Pasada la última
   misión no abre el nivel en que se queda sino `lv[levelCount]`, uno más allá de los suyos: `n` no se rehace. */
void Progress_NextLevel(void) {
    GameOpts *opts;
    s32 curMission;
    s32 n;

    g_Missions[g_GameOpts.curMission].level++;
    curMission = g_GameOpts.curMission;
    n = g_Missions[curMission].level;
    if (n >= g_Missions[curMission].levelCount) {
        g_GameOpts.curMission = curMission + 1;
        /* La campaña se salta la misión de índice 6; tras la última se queda en su último nivel. */
        if (curMission + 1 == 6) {
            g_GameOpts.curMission = curMission + 2;
        }
        if (g_GameOpts.curMission >= 8) {
            g_GameOpts.curMission = 7;
            g_Missions[g_GameOpts.curMission].level = g_Missions[g_GameOpts.curMission].levelCount - 1;
        } else {
            g_Missions[g_GameOpts.curMission].level = 0;
            n = 0;
        }
    }
    opts = &g_GameOpts;
    opts->curLevel = g_Missions[opts->curMission].level;
    opts->mis[g_Missions[opts->curMission].slot].lv[n].open = 1;
}

/* Copia la munición de las 13 armas y la salud con que se acaba el nivel al registro del nivel siguiente de la misión. */
void Progress_SaveWeapons() {
    s32 n = g_LaunchLevel + 1;
    s32 idx = g_Missions[g_LaunchMission].slot;

    if (n < g_Missions[g_LaunchMission].levelCount) {
        s32 i;

        for (i = 0; i < 13; i++) {
            g_GameOpts.mis[idx].lv[n].ammo[i] = g_LevelResult.weapons[i].ammo;
        }
        g_GameOpts.mis[idx].lv[n].health = g_LevelResult.health;
    }
}

/* Suma las estadísticas del nivel jugado a los totales de la partida (disparos, aciertos, impactos recibidos, objetos
   del escenario rotos, bajas, zonas de impacto agrupadas
   y bajas por arma), guarda la valoración global del nivel en su registro si es mejor (LevelRec.rating) y marca
   GameOpts.evalPicNew. */
void Progress_AddStats(void) {
    s32 i;
    s32 level = g_Missions[g_LaunchMission].level;
    s32 slot = g_Missions[g_LaunchMission].slot;

    g_GameOpts.shots += g_LevelShots;
    g_GameOpts.hits += g_LevelHits;
    g_GameOpts.hitsTaken += g_LevelHitsTaken;
    g_GameOpts.propsBroken += g_LevelPropsBroken;
    g_GameOpts.kills += g_LevelKills;
    g_GameOpts.hitsHead += g_LevelHitsHead;
    g_GameOpts.hitsTorso += g_LevelHitsTorso - g_LevelHitsPart8;
    g_GameOpts.hitsPart8 += g_LevelHitsPart8;
    g_GameOpts.hitsLegA += g_LevelHitsPart10 + g_LevelHitsPart12 + g_LevelHitsPart14 + g_LevelHitsPart16;
    g_GameOpts.hitsArmA += g_LevelHitsPart6 + g_LevelHitsPart2;
    g_GameOpts.hitsLegB += g_LevelHitsPart9 + g_LevelHitsPart11 + g_LevelHitsPart13 + g_LevelHitsPart15;
    g_GameOpts.hitsArmB += g_LevelHitsPart5 + g_LevelHitsPart1;
    if (g_OverallRating > g_GameOpts.mis[slot].lv[level].rating) {
        g_GameOpts.mis[slot].lv[level].rating = g_OverallRating;
    }
    for (i = 0; i < 13; i++) {
        g_GameOpts.weaponKills[i] += g_LevelResult.weapons[i].kills;
    }
    g_GameOpts.evalPicNew = 1;
}

/* Añade las medallas ganadas y abre lo que cada una desbloquea. */
void Progress_AwardMedals(void) {
    u32 f = Progress_MedalMask(1);

    if (f != 0) {
        g_GameOpts.medals |= f;
        if (f & MEDAL_MOH) {
            g_GameOpts.cheats |= CHEAT_INVINCIBLE;
        }
        /* Abre los uniformes 21 a 27 del multijugador (bits de `unlocked`, como en Uniform_ShowUnlocked). */
        if (f & MEDAL_DWI) {
            g_GameOpts.unlocked |= 0x200000;
            g_GameOpts.unlocked |= 0x400000;
            g_GameOpts.unlocked |= 0x800000;
            g_GameOpts.unlocked |= 0x1000000;
            g_GameOpts.unlocked |= 0x2000000;
            g_GameOpts.unlocked |= 0x4000000;
            g_GameOpts.unlocked |= 0x8000000;
        }
    }
}

/* Abre el truco de la misión si todos sus niveles tienen la mejor nota (Progress_MissionCheatEarned) y, si el nivel
 * jugado era el último, la marca completa y abre lo que desbloquea. */
void Progress_CompleteMission() {
    s32 n = g_LaunchLevel + 1;
    s32 launchMission = g_LaunchMission;
    s32 idx = g_Missions[launchMission].slot;

    /* Un bit de `cheats` por misión según Progress_MissionCheatEarned (desde la 8.ª, el de la anterior: la 7.ª no
       existe). */
    if ((u8) Progress_MissionCheatEarned(1)) {
        if (launchMission >= 7) {
            g_GameOpts.cheats |= 1 << (launchMission - 1);
        } else {
            GameOpts *gameOpts = &g_GameOpts;
            gameOpts->cheats |= 1 << launchMission;
        }
    }
    /* Último nivel: misión completa y lo que abre en `unlocked` (y escenarios de multijugador tras la 4.ª y la 8.ª). */
    if (n >= g_Missions[launchMission].levelCount) {
        g_GameOpts.mis[idx].done = 1;
        switch (launchMission) {
        case 0:
            break;
        case 1:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0x180;
            }
            break;
        case 2:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0x1E00;
            }
            break;
        case 3:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0x2000;
                b->mpStages |= 0x20;
            }
            break;
        case 4:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0xC000;
            }
            break;
        case 5:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0x10000;
                b->unlocked |= 0x20000;
                b->unlocked |= 0x40000;
                b->unlocked |= 0x80000;
            }
            break;
        case 7:
            {
                GameOpts *b = &g_GameOpts;
                b->unlocked |= 0x100000;
                b->mpStages |= 0x40;
            }
            break;
        }
    }
}

/* Bit `n` de los trucos de la partida (método en el original). */
static inline s32 GameOpts_HasCheat(GameOpts *opts, s32 n) {
    return opts->cheats & (1 << n);
}

/* Dice si todos los niveles de la misión jugada tienen la mejor nota (2) y su truco aún no está abierto. Con `saved` 0
 * (desde la evaluación, antes de Progress_Update) la nota del nivel recién jugado es g_OverallRating; con 1, la guardada. */
s32 Progress_MissionCheatEarned(u8 saved) {
    s32 i;
    s32 rating;
    u8 ok = 1;
    s32 slot = g_Missions[g_LaunchMission].slot;

    for (i = 0; i < g_Missions[g_LaunchMission].levelCount; i++) {
        if (i == g_LaunchLevel && !saved) {
            rating = g_OverallRating;
        } else {
            rating = g_GameOpts.mis[slot].lv[i].rating;
        }
        if (rating != 2) {
            ok = 0;
        }
    }
    /* Desde la misión 7 el truco que se mira es el de índice uno menos (la 6 no está en la campaña). */
    if (g_LaunchMission >= 7) {
        if (ok && !GameOpts_HasCheat(&g_GameOpts, g_LaunchMission - 1)) {
            return 1;
        }
    } else if (ok && !GameOpts_HasCheat(&g_GameOpts, g_LaunchMission)) {
        return 1;
    }
    return 0;
}

/* Calcula las medallas nuevas (las que aún no están en `GameOpts.medals`) que da el estado de la partida; `saved` como
 * en Progress_MissionCheatEarned. */
s32 Progress_MedalMask(u8 saved) {
    s32 i;
    s32 rating;
    s32 mask = 0;
    s32 numStar = 0;
    s32 numDone = 0;
    s32 numAll = 0;
    s32 m = 0;

    /* Por misión (la 7.ª no existe): niveles con la mejor nota (2), contando la del que se acaba de jugar; acabada,
       y con todos menos uno como mucho en la mejor nota, gana su medalla. */
    WHILE(m < 8) {
        if (m != 6) {
            s32 cnt = 0;
            s32 slot = g_Missions[m].slot;

            for (i = 0; i < g_Missions[m].levelCount; i++) {
                if (m == g_LaunchMission && i == g_LaunchLevel && !saved) {
                    rating = g_OverallRating;
                } else {
                    rating = g_GameOpts.mis[slot].lv[i].rating;
                }
                if (rating == 2) {
                    cnt++;
                }
            }
            if ((m == g_LaunchMission && g_LaunchLevel + 1 >= g_Missions[m].levelCount) ||
                g_GameOpts.mis[g_Missions[m].slot].played != 0) {
                numDone++;
            }
            if (cnt + 1 >= g_Missions[m].levelCount) {
                if ((m == g_LaunchMission && g_LaunchLevel + 1 >= g_Missions[m].levelCount) ||
                    g_GameOpts.mis[g_Missions[m].slot].played != 0) {
                    GameOpts *opts = &g_GameOpts;
                    s32 bit = 1 << m;

                    numStar++;
                    if (!(opts->medals & bit)) {
                        mask |= bit;
                    }
                    if (cnt >= g_Missions[m].levelCount) {
                        numAll++;
                    }
                }
            }
        }
        m++;
    }
    /* Con las siete acabadas (la última, la 8.ª), las medallas de la campaña: la estrella de bronce, la de plata
       (4 misiones con medalla), la Medal of Honor (7) y la de DWI (todas con la mejor nota en todo, o por contraseña).
       Solo se devuelven las nuevas. */
    if (numDone >= 7) {
        if ((g_LaunchLevel == 2 && g_LaunchMission == 7) || g_GameOpts.mis[g_Missions[7].slot].played != 0) {
            if (!(g_GameOpts.medals & MEDAL_BRONZE)) {
                mask |= MEDAL_BRONZE;
            }
            if (numStar >= 4 && !(g_GameOpts.medals & MEDAL_SILVER)) {
                mask |= MEDAL_SILVER;
            }
            if (numStar >= 7 && !(g_GameOpts.medals & MEDAL_MOH)) {
                mask |= MEDAL_MOH;
            }
            if (numAll >= 7 || g_GameOpts.medalCode != 0) {
                if (!(g_GameOpts.medals & MEDAL_DWI)) {
                    mask |= MEDAL_DWI;
                }
            }
        }
    }
    return mask;
}

ASM_PAD(1);
