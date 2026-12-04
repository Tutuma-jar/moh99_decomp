/* Reservas fijas de enemigos. */
#include "game.h"

extern s32 g_EnemyObjPoolUsed;
extern s32 g_EnemyMeshPoolUsed;
extern EnemyObjSlot g_EnemyObjPool[];
extern EnemyMeshSlot g_EnemyMeshPool[];

/* Deja libres las 5 plazas de cada reserva fija de enemigos. */
void EnemyPools_Reset(void) {
    s32 slot = 0;

    g_EnemyPoolsUsed = 0;
    g_EnemyObjPoolUsed = 0;
    g_EnemyMeshPoolUsed = 0;
    for (; slot < 5; slot += 1) {
        EnemyObjPool_FreeSlot(slot);
        EnemyMeshPool_FreeSlot(slot);
    }
}

/* Cada fotograma, descuenta la espera de las plazas soltadas y las libera. */
void EnemyPools_Update(void) {
    s32 v;
    s32 i = 0;

    WHILE(i < 5) {
        /* Cada plaza ocupada de las dos reservas (objetos y modelos) espera sus fotogramas y se libera;
           g_EnemyPoolsUsed es el mayor de los dos contadores. */
        if (g_EnemyObjPool[i].isFree == 0) {
            if (g_EnemyObjPool[i].framesLeft > 0) {
                g_EnemyObjPool[i].framesLeft--;
            }
            if (g_EnemyObjPool[i].framesLeft == 0) {
                g_EnemyPoolsUsed--;
                v = g_EnemyObjPoolUsed < g_EnemyMeshPoolUsed ? g_EnemyMeshPoolUsed : g_EnemyObjPoolUsed;
                g_EnemyPoolsUsed = v;
                EnemyObjPool_FreeSlot(i);
            }
        }
        if (g_EnemyMeshPool[i].isFree == 0) {
            if (g_EnemyMeshPool[i].framesLeft > 0) {
                g_EnemyMeshPool[i].framesLeft--;
            }
            if (g_EnemyMeshPool[i].framesLeft == 0) {
                v = --g_EnemyMeshPoolUsed;
                if (g_EnemyObjPoolUsed >= v) {
                    v = g_EnemyObjPoolUsed;
                }
                g_EnemyPoolsUsed = v;
                EnemyMeshPool_FreeSlot(i);
            }
        }
        i++;
    }
}

/* Marca libre una plaza de búfer de malla. */
s32 EnemyMeshPool_FreeSlot(s32 slot) {
    EnemyMeshSlot *base = g_EnemyMeshPool; EnemyMeshSlot *p = base + slot;

    p->framesLeft = 0;
    p->isFree = 1;
    return (s32) p;
}

/* Libera la plaza de búfer de malla que empieza en ese puntero. */
void EnemyMeshPool_FreePtr(void *buf) {
    s32 i = 0;
    EnemyMeshSlot *enemyMeshPool = g_EnemyMeshPool;

    WHILE(i < 5) {
        if (buf == enemyMeshPool) {
            EnemyMeshPool_FreeSlot(i);
            return;
        }
        enemyMeshPool++;
        i++;
    }
}

/* Suelta la plaza de un búfer de malla: en el acto (0) o pasados `frames` fotogramas. */
void EnemyMeshPool_Release(u8 *buf, s32 frames) {
    s32 i;
    EnemyMeshSlot *slot;

    if (frames == 0) {
        frames = --g_EnemyMeshPoolUsed; /* desde aquí, las plazas ocupadas */
        g_EnemyPoolsUsed = g_EnemyObjPoolUsed < frames ? frames : g_EnemyObjPoolUsed;
        EnemyMeshPool_FreePtr(buf);
        return;
    found:
        slot->framesLeft = frames;
        return;
    }
    i = 0;
    slot = g_EnemyMeshPool;
    WHILE(i < 5) {
        i++;
        if (buf == (u8 *) slot) {
            goto found;
        }
        slot++;
    }
}

/* Toma una plaza libre de búfer de malla (0x1300 bytes) y la pone a cero. No mira el tamaño que pide quien llama
   (InitRenderObject le pasa el suyo): un búfer mayor se saldría de la plaza. */
s32 *EnemyMeshPool_Alloc(void) {
    s32 used;
    s32 i = 0;

    while (1) {
        if (i >= 5) {
            return NULL;
        }
        if (g_EnemyMeshPool[i].isFree != 0) {
            g_EnemyMeshPool[i].framesLeft = -0x43;
            g_EnemyMeshPool[i].isFree = 0;
            memset(&g_EnemyMeshPool[i], 0, 0x1300);
            g_EnemyMeshPoolUsed++;
            g_EnemyPoolsUsed = used = inl_Max(g_EnemyObjPoolUsed, g_EnemyMeshPoolUsed);
            return (s32 *) &g_EnemyMeshPool[i];
        }
        i++;
    }
}

/* Marca libre una plaza de objeto. */
void EnemyObjPool_FreeSlot(s32 i) {
    g_EnemyObjPool[i].framesLeft = 0;
    g_EnemyObjPool[i].isFree = 1;
}

/* Libera la plaza de objeto que empieza en ese puntero. */
void EnemyObjPool_FreePtr(Obj *obj) {
    s32 i = 0;
    EnemyObjSlot *enemyObjPool = g_EnemyObjPool;

    WHILE(i < 5) {
        if (obj == (Obj *) enemyObjPool) {
            EnemyObjPool_FreeSlot(i);
            return;
        }
        enemyObjPool++;
        i++;
    }
}

/* Suelta un objeto enemigo ya (0) o tras n fotogramas. */
void EnemyObjPool_Release(Obj *obj, s32 frames) {
    EnemyObjSlot *enemyObjPool;
    s32 i;

    if (frames == 0) {
        g_EnemyObjPoolUsed--;
        g_EnemyPoolsUsed = g_EnemyObjPoolUsed < g_EnemyMeshPoolUsed ? g_EnemyMeshPoolUsed : g_EnemyObjPoolUsed;
        EnemyObjPool_FreePtr(obj);
        return;
    found:
        enemyObjPool->framesLeft = frames;
        return;
    }
    i = 0;
    enemyObjPool = g_EnemyObjPool;
    WHILE(i < 5) {
        i++;
        if (obj == (Obj *) enemyObjPool) {
            goto found;
        }
        enemyObjPool++;
    }
}

/* Toma una plaza libre de objeto enemigo (0x280C bytes) y la pone a cero. No mira el tamaño que pide quien llama
   (Obj_Create le pasa el suyo): un objeto mayor se saldría de la plaza. */
Obj *EnemyObjPool_Alloc(void) {
    s32 i = 0;

    while (1) {
        if (i >= 5) {
            return NULL;
        }
        if (g_EnemyObjPool[i].isFree != 0) {
            s32 v;

            g_EnemyObjPool[i].framesLeft = -0x43;
            g_EnemyObjPool[i].isFree = 0;
            memset(&g_EnemyObjPool[i], 0, 0x280C);
            /* El original sube aquí g_EnemyPoolsUsed y no g_EnemyObjPoolUsed (que EnemyObjPool_Release sí baja); el
               valor se pisa en la línea siguiente. */
            g_EnemyPoolsUsed++;
            v = g_EnemyObjPoolUsed < g_EnemyMeshPoolUsed ? g_EnemyMeshPoolUsed : g_EnemyObjPoolUsed;
            g_EnemyPoolsUsed = v;
            return (Obj *) &g_EnemyObjPool[i];
        }
        i++;
    }
}
