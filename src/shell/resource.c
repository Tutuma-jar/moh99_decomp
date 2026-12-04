/* Archivos de recursos (RSC). */
#include "game.h"

extern s32 g_RscError;

/* Carga un archivo .rsc (índice de entradas de 0x50 bytes más datos) y deja apuntado su índice. */
Rsc *Rsc_Load(char *nameAddr, s32 unused, s32 fixedBuf) {
    s32 size;
    Rsc *rsc;

    if (fixedBuf & 0xFF) {
        rsc = (Rsc *) File_Load(nameAddr, unused, (s32) &size, 1);
    } else {
        rsc = (Rsc *) File_Load(nameAddr, unused, (s32) &size, 0);
    }
    if (rsc == NULL) {
        g_RscError = -3;
        return 0;
    }
    rsc->entries = (RscEntry *) (rsc + 1);
    return rsc;
}

/* Libera un .rsc cargado. */
s32 Rsc_Free(Rsc *rsc) {
    if (rsc == 0) {
        return -2;
    }
    Mem_Free(rsc);
    return 0;
    return -2;
}

/* Busca una entrada por nombre en un .rsc. Devuelve sus datos y, por el tercer argumento, su índice. */
void *Rsc_Find(Rsc *rsc, char *name, s32 *outIdx) {
    s32 i;
    RscEntry *entries;
    void *res = NULL;

    if (rsc == NULL || name == NULL) {
        g_RscError = -2;
        return NULL;
    }
    i = 0;
    entries = rsc->entries;
    WHILE(i < rsc->count) {
        if (StrCmpNoCase(entries->name, name) == 0) {
            res = ((u8 *) rsc) + entries->offset;
            *outIdx = i;
            return res;
        }
        i++;
        entries++;
    }
    if (res == NULL) {
        g_RscError = 1;
        return NULL;
    }
    return res;
}

ASM_PAD(1);
