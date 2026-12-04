/* Reserva de memoria de los menús. */
#include "game.h"

void free(void *p);
extern s32 g_MemPoolUsed;
extern s32 g_MemPoolSize;
extern u8 *g_MemPool;
extern s32 g_MemError;

/* Reserva el bloque del asignador lineal (g_MemPool) de N bytes. */
s32 Mem_InitPool(s32 memPoolSize) {
    void *pool;
    s32 ret;

    g_MemPoolUsed = 0;
    g_MemPoolSize = memPoolSize;
    pool = Mem_AllocZero(memPoolSize);
    ret = -1;
    g_MemPool = pool;
    if (pool == NULL) {
        return ret;
    }
    ret = 0;
    return ret;
}

/* Libera el bloque del asignador lineal. */
s32 Mem_FreePool(void) {
    g_MemPoolUsed = 0;
    Mem_Free(g_MemPool);
    return 0;
}

/* Reserva N bytes a cero, del asignador lineal si está activo o con malloc. */
void *Mem_AllocZero(s32 size) {
    s32 *p;

    /* En el asignador lineal, redondeado a 4; si se pasa del tamaño devuelve NULL, pero lo usado ya ha crecido. */
    if (g_MemPoolOn != 0) {
        s32 r;
        u8 *heap = g_MemPool;

        p = (s32 *) (heap + g_MemPoolUsed);
        r = size % 4;
        if (r != 0) {
            s32 n = size + 4;

            g_MemPoolUsed = g_MemPoolUsed + (n - r);
        } else {
            g_MemPoolUsed = g_MemPoolUsed + size;
        }
        if (g_MemPoolUsed >= g_MemPoolSize) {
            return 0;
        }
    } else {
        p = malloc(size);
    }
    if (p != NULL) {
        memset(p, 0, size);
    }
    return p;
}

/* Libera un bloque si no pertenece al asignador lineal. */
void Mem_Free(void *ptr) {
    if (ptr == NULL) {
        g_MemError = -2;
        return;
    }
    if ((g_MemPool == 0) || ((u8 *) ptr < g_MemPool) || ((u8 *) ptr >= g_MemPool + g_MemPoolUsed)) {
        free(ptr);
    }
}
