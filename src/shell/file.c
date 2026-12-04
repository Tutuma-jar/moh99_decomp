/* Archivos del disco. */
#include "game.h"

s32 DsRead();
s32 DsReadSync();
u8 *strcat(char *dst, u8 *src);
s32 File_Read(char *nameAddr, s32 *out, u8 *fixedBuf, s32 unused);
char *File_MakePath(char *dst, char *nameAddr, s32 device);
extern s32 g_FileSize;

/* Reserva el búfer fijo de carga de archivos (g_FileBuffer) de N bytes. */
s32 File_AllocBuffer(s32 fileSize) {
    void *buf;

    if (g_FileBuffer != 0) {
        return -8;
    }
    buf = Mem_AllocZero(fileSize);
    if (buf == NULL) {
        return -7;
    }
    g_FileBuffer = buf;
    g_FileSize = fileSize;
    return 0;
    return -7;
}

/* Libera el búfer fijo de carga. */
s32 File_FreeBuffer(void) {
    if (g_FileBuffer != 0) {
        Mem_Free(g_FileBuffer);
        g_FileBuffer = 0;
    }
    return 0;
}

/* Carga un archivo del disco, en el búfer fijo si se pide o en memoria nueva. */
s32 File_Load(char *nameAddr, s32 unused, s32 out, s32 mode) {
    void *fileBuffer;

    mode &= 0xFF;
    if (mode == 0) {
        fileBuffer = NULL;
    } else {
        fileBuffer = g_FileBuffer;
    }
    return File_Read(nameAddr, (s32 *) out, fileBuffer, mode);
}

INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileRead_Msg1);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileRead_Msg2);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileRead_Path);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileRead_Msg3);

extern char s_FileRead_Msg1[];
extern char s_FileRead_Msg2[];
extern char s_FileRead_Path[];
extern char s_FileRead_Msg3[];

/* Busca el archivo en el CD (reintenta si falla), reserva y lo lee entero con DsRead. */
s32 File_Read(char *nameAddr, s32 *out, u8 *fixedBuf, s32 unused) {
    u8 big[0x108];
    char path[0x100];
    u8 loc[8];
    u8 *p;
    s32 n;
    s32 r;
    s32 tries;
    s32 size = 0;

    File_MakePath(path, nameAddr, size);
    tries = size;
    /* Busca el archivo hasta encontrarlo; tras cada fallo, busca otro que siempre está (`\LEVEL.BIN;1`), quizá
       para que la unidad se recoloque. */
    while (1) {
        r = CdSearchFile(big, path);
        tries++;
        if ((u32) (r + 1) >= 2) {
            break;
        }
        printf(s_FileRead_Msg1, path, tries);
        printf(s_FileRead_Msg2, r);
        DsFlush();
        DrawSync(0);
        VSync(2);
        CdSearchFile(big, s_FileRead_Path);
    }
    /* El destino: el búfer fijo si cabe (si no, nada) o memoria nueva, de sectores enteros más un byte. */
    n = (((CdlFILE *) big)->size + 0x7FF) / 2048;
    if (fixedBuf != NULL) {
        s32 sz = (n << 11) + 1;

        if (g_FileSize < sz || sz < 2) {
            printf(s_FileRead_Msg3);
            p = NULL;
        } else {
            p = fixedBuf;
        }
    } else {
        p = malloc((n << 11) | 1);
    }
    if (p != NULL) {
        s32 t2;

        r = 1;
        /* La lectura, repetida hasta que acaba bien. */
        DsIntToPos(((CdlFILE *) big)->pos, loc);
        t2 = 0;
        while (1) {
            if (DsRead(loc, n, p, 0x80) <= 0) {
                DsFlush();
                DrawSync(0);
                VSync(0);
                VSync(0);
                VSync(0);
                printf(s_FileRead_Msg1, path, t2);
                printf(s_FileRead_Msg2, r);
                continue;
            }
            while ((r = DsReadSync(big + 8)) > 0);
            if (r == 0) {
                break;
            }
        }
    } else {
        Mem_Free(0);
    }
    /* El original nunca da valor a `size`: el terminador cae en el primer byte del archivo y `*out` vale 0. */
    if (p != NULL) {
        p[size] = 0;
    }
    if (out != NULL) {
        *out = size;
    }
    return (s32) p;
}

extern char s_FileMakePath_Str1[];
extern char s_FileMakePath_Str2[];
extern char s_FileMakePath_Str3[];

INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileMakePath_Empty);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileMakePath_Str1);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileMakePath_Str2);
INCLUDE_RODATA("asm/shell/nonmatchings/file", s_FileMakePath_Str3);

extern char s_FileMakePath_Empty[];

/* Monta la ruta de CD en mayúsculas: `\` delante si no lo lleva y `;1` detrás, y con `device` distinto de 0 también
 * `cdrom:` al principio (el único que llama, File_Read, pasa 0). */
char *File_MakePath(char *dst, char *nameAddr, s32 device) {
    char *name = nameAddr;
    u8 *d;
    u8 c;

    strcpy(dst, s_FileMakePath_Empty);
    if (device != 0) {
        strcat(dst, s_FileMakePath_Str1);
    }
    if (*name != '\\') {
        strcat(dst, s_FileMakePath_Str2);
    }
    d = dst + strlen(dst);
    for (c = *name; c != 0; c = *++name) {
        if (c >= 'a') {
            *d = c - ('a' - 'A');
        } else {
            *d = c;
        }
        d++;
    }
    *d = 0;
    strcat(dst, s_FileMakePath_Str3);
    return dst;
}

ASM_PAD(1);
