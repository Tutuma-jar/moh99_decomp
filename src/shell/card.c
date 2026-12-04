/* Tarjeta de memoria: directorio, lectura y escritura, textos en Shift-JIS. */
#include "game.h"

void bzero(void *, s32);
s32 MemCardAccept(s32 chan);
void MemCardClose(void);
s32 MemCardCreateFile(s32 chan, char *name, s32 blocks);
s32 MemCardDeleteFile();
s32 MemCardEnd();
s32 MemCardFormat(s32 chan);
s32 MemCardGetDirentry();
s32 MemCardInit(s32);
s32 MemCardReadFile(s32 chan, char *name, void *buf, s32 offset, s32 len);
void MemCardStart(void);
void MemCardStop(void);
s32 MemCardSync(s32 mode, s32 *cmd, s32 *result);
s32 MemCardWriteFile(s32 chan, char *name, void *buf, s32 offset, s32 len);
void Card_FreeDir(void);
s32 Card_Command(s32 port, s32 op, s32 *out, CardFile *info);
s32 Card_MapResult(s32 res);
s32 Card_ReadDir(s32 port);
void Card_TitleToSjis(u8 *src, u8 *out);
void Card_TitleFromSjis(u8 *sjis, s8 *out);
s32 Sjis_ToAscii(s32 code);
s32 Str_IsAscii(u8 *str);
/* Datos del juego, por orden de dirección (el tipo de cada uno, una sola vez). */
extern u8 ctype_chars[];
extern u16 g_SjisPunct[];
extern u8 g_CardReady;
extern u8 g_CardOpActive[];
/* g_CardOpActive[CARD_READ] y [CARD_WRITE] con su propio nombre (escribirlos como índices cambia el código). */
extern u8 g_CardReadPending;
extern u8 g_CardWritePending;

/* Arranca libmcrd y pone a cero el estado de tarjeta del juego. */
void Card_Init(void) {
    MemCardInit(0);
    MemCardStart();
    memset(g_CardOpActive, 0, 7);
    memset(&g_CardDir, 0, sizeof(g_CardDir));
    memset(&g_CardFile, 0, sizeof(g_CardFile));
    g_CardReady = 0;
}

/* Para libmcrd y libera el directorio leído. */
void Card_Shutdown(void) {
    MemCardStop();
    MemCardEnd();
    DrawSync(0);
    Card_FreeDir();
}

/* Libera las cabeceras leídas y el búfer de datos, y borra el directorio (g_CardDir). */
void Card_FreeDir(void) {
    s32 i;

    for (i = 0; i < g_CardDir.count; i++) {
        Mem_Free(g_CardDir.hdr[i]);
        g_CardDir.hdr[i] = NULL;
    }
    Mem_Free(g_CardDir.data);
    g_CardDir.data = 0;
    memset(&g_CardDir, 0, sizeof(CardDir));
    g_CardReady = 0;
}

/* Como Card_FreeDir y además borra las órdenes en curso. */
void Card_Reset(void) {
    s32 i;

    for (i = 0; i < g_CardDir.count; i++) {
        Mem_Free(g_CardDir.hdr[i]);
        g_CardDir.hdr[i] = NULL;
    }
    Mem_Free(g_CardDir.data);
    g_CardDir.data = 0;
    memset(&g_CardDir, 0, sizeof(CardDir));
    memset(g_CardOpActive, 0, 7);
    g_CardReady = 0;
    g_CardBusy = 0;
}

/* Pregunta a MemCardSync, sin esperar, si la orden en curso ha terminado; si ha terminado (o no hay orden: -1) pone g_CardReady a 1. Devuelve
   lo que dé MemCardSync. */
s32 Card_Poll(void) {
    s32 cmd;
    s32 result;
    s32 done = MemCardSync(1, &cmd, &result);

    if (done != 0) {
        g_CardReady = 1;
    }
    return done;
}

/* Lanza o continúa la orden 0 (MemCardAccept) sobre el puerto (Card_Command); borra g_CardReady y lo pone a 1 solo si
   sale CARD_OK. Devuelve lo que dé Card_Command. */
s32 Card_Detect(s32 port) {
    s32 out;
    s32 err;

    g_CardReady = 0;
    err = Card_Command(port, CARD_ACCEPT, &out, 0);
    if (err == CARD_OK) {
        g_CardReady = 1;
    }
    return err;
}

extern s32 s_CardLoadFile_Fmt;

/* Lee entero el archivo número N del directorio a un búfer nuevo. */
s32 Card_LoadFile(s32 port, u32 idx, u32 *out) {
    s32 res;
    s32 r;
    CardDir *cardDir;

    *out = 0;
    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    if (idx >= 0xF) {
        return CARD_ERR_ARGS;
    }
    cardDir = &g_CardDir;
    if (cardDir->valid == 0) {
        return CARD_ERR_NO_DIR;
    }
    /* Al empezar la lectura: el nombre del archivo y un búfer de su tamaño. Las llamadas siguientes solo siguen la
       orden en curso. */
    if (cardDir->hasHdr[idx] != 0 && g_CardReadPending == 0) {
        void *mem;
        CardFile *file = &g_CardFile;

        memset(file, 0, sizeof(CardFile));
        {
            s32 off = idx * 0x28;
            u8 *nm = (u8 *) cardDir + 4;

            sprintf(file->name, &s_CardLoadFile_Fmt, (nm + off));
        }
        mem = malloc(file->size = cardDir->ent[idx].size);
        if (mem == NULL) {
            return CARD_ERR_NO_MEM;
        }
        cardDir->data = mem;
        file->data = mem;
    }
    r = Card_Command(port, CARD_READ, &res, &g_CardFile);
    /* Acabada: el búfer pasa a quien llamó o, con error, se libera. */
    if (r != CARD_BUSY) {
        if (r == CARD_OK) {
            *out = (u32) g_CardDir.data;
            g_CardDir.data = 0;
        } else {
            CardDir *f;

            f = &g_CardDir;
            Mem_Free(f->data);
            f->data = 0;
            return -0xB;
        }
    }
    return r;
}

INCLUDE_RODATA("asm/shell/nonmatchings/card", s_CardLoadFile_Fmt);
INCLUDE_RODATA("asm/shell/nonmatchings/card", s_CardSaveFile_Fmt);

extern char s_CardSaveFile_Fmt[];

/* malloc desde otra función en línea. */
static inline void *Mem_Alloc(s32 n) {
    return malloc(n);
}

/* Escribe la partida. Monta el nombre del archivo, el título en SJIS y la cabecera con el icono, y lanza la escritura. */
s32 Card_SaveFile(s32 port) {
    char buf[0x18];
    s32 res;
    s32 r;
    CardFile *file = &g_CardFile;

    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    /* Al empezar: crea el archivo (nombre a partir del primer campo) y monta delante de los datos la cabecera de la
       tarjeta: "SC", número de cuadros del icono (0x11-0x13), bloques (1), título en SJIS, paleta e icono. */
    if (g_CardWritePending == 0) {
        u8 *mem;
        u8 *m;
        u8 *titleSjis;
        s32 n;

        if (file == NULL) {
            return CARD_ERR_ARGS;
        }
        if ((file->size) > 0x1E00) {
            return CARD_ERR_ARGS;
        }
        if (file->offset != 0) {
            return CARD_ERR_ARGS;
        }
        titleSjis = file->titleSjis;
        memset(titleSjis, 0, 0x40);
        Card_TitleToSjis(file->title, titleSjis);
        memset(buf, 0, sizeof(buf));
        sprintf(buf, s_CardSaveFile_Fmt, file);
        memcpy(file, buf, 0x18);
        r = Card_Command(port, CARD_CREATE, &res, file);
        if (r < 0) {
            return r;
        }
        n = 0;
        mem = Mem_AllocZero(0x200);
        if (mem == NULL) {
            return CARD_ERR_NO_MEM;
        }
        mem[0] = 0x53;
        mem[1] = 0x43;
        mem[3] = 1;
        memcpy(mem + 4, titleSjis, 0x40);
        if (file->iconClut != 0) {
            memcpy(mem + 0x60, file->iconClut, 0x20);
        }
        if (file->icon0 != 0) {
            memcpy(mem + 0x80, file->icon0, 0x80);
            n = 1;
        }
        if (file->icon1 != 0) {
            memcpy(mem + 0x100, file->icon1, 0x80);
            n++;
        }
        if (file->icon2 != 0) {
            memcpy(mem + 0x180, file->icon2, 0x80);
            n++;
        }
        if (n == 1) {
            mem[2] = 0x11;
        } else if (n == 2) {
            mem[2] = 0x12;
        } else if (n == 3) {
            mem[2] = 0x13;
        } else {
            mem[2] = 0x11;
        }
        m = Mem_Alloc(0x2000);
        if (m == NULL) {
            Mem_Free(mem);
            return CARD_ERR_NO_MEM;
        }
        memcpy(m, mem, 0x200);
        memcpy(m + 0x200, file->data, file->size);
        g_CardDir.data = m;
        Mem_Free(mem);
        file->size = 0x2000;
        file->data = m;
    }
    /* Acabada la escritura, se libera el búfer (8 KB, un bloque). */
    r = Card_Command(port, CARD_WRITE, &res, file);
    if (r != CARD_BUSY) {
        Mem_Free(g_CardDir.data);
        g_CardDir.data = 0;
        if (r != CARD_OK) {
            return CARD_ERR_WRITE;
        }
    }
    return r;
}

/* Borra el archivo número N (o el descrito) y vuelve a leer el directorio. */
s32 Card_DeleteFile(s32 port, s32 fileIdx, s32 file) {
    char buf[0x94];
    s32 out;
    s32 r;

    memset(buf, 0, sizeof(buf));
    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    if (g_CardDir.valid == 0) {
        return CARD_ERR_NO_DIR;
    }
    /* Sin descripción, el nombre sale del directorio leído (número válido); con ella, se usa tal cual. */
    if (file == 0) {
        if (fileIdx < 0) {
            return CARD_ERR_ARGS;
        }
        if ((g_CardDir.count - 1) < fileIdx) {
            return CARD_ERR_ARGS;
        }
        sprintf(buf, &s_CardLoadFile_Fmt, g_CardDir.ent[fileIdx].name);
    } else {
        memcpy(buf, file, sizeof(buf));
    }
    r = Card_Command(port, CARD_DELETE, &out, (CardFile *) buf);
    if (r != CARD_OK) {
        return r;
    }
    Card_FreeDir();
    return Card_ReadDir(port);
}

/* Formatea la tarjeta del puerto tras vaciar el directorio (SaveMenu, en el paso STEP_FORMAT, si no está formateada). */
s32 Card_Format(s32 port) {
    s32 out;

    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    Card_FreeDir();
    return Card_Command(port, CARD_FORMAT, &out, 0);
}

/* Cierra el archivo de la tarjeta que hubiera abierto. */
void Card_Close(void) {
    s32 out;

    Card_Command(0, 6, &out, 0);
}

/* Lanza o continúa una orden de tarjeta sobre libmcrd y traduce su resultado: 0 aceptar la tarjeta, 1 leer un archivo,
 * 2 escribirlo, 3 formatear, 4 crear el archivo (un bloque), 5 borrarlo y 6 cerrar. */
s32 Card_Command(s32 port, s32 op, s32 *out, CardFile *info) {
    s32 cmd;
    s32 res;
    s32 r;

    if ((u32) op >= 7) {
        return CARD_ERR_ARGS;
    }
    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    if (out == NULL) {
        return CARD_ERR_ARGS;
    }
    g_CardBusy = 0;
    /* Si la orden no estaba en marcha, se lanza; formatear, crear y borrar acaban en el momento (cerrar sigue y mira
       MemCardSync como las demás). */
    if (g_CardOpActive[op] == 0) {
        g_CardOpActive[op] = 1;
        switch (op) {
        case CARD_ACCEPT:
            g_CardBusy = 1;
            if (MemCardAccept(port) == 0) {
                g_CardBusy = 0;
                g_CardOpActive[op] = 0;
                return CARD_ERR_START;
            }
            break;
        case CARD_READ:
            if (info == 0) {
                return CARD_ERR_ARGS;
            }
            if ((g_CardBusy = 1, MemCardReadFile(port, info->name, info->data, info->offset, info->size)) != 1) {
                g_CardOpActive[op] = 0;
                g_CardBusy = 0;
                return CARD_ERR_START;
            }
            break;
        case CARD_WRITE:
            if (info == 0) {
                return CARD_ERR_ARGS;
            }
            if ((g_CardBusy = 1, MemCardWriteFile(port, info->name, info->data, info->offset, info->size)) != 1) {
                g_CardOpActive[op] = 0;
                g_CardBusy = 0;
                return CARD_ERR_START;
            }
            break;
        case CARD_FORMAT:
            g_CardOpActive[op] = 0;
            return Card_MapResult(MemCardFormat(port));
        case CARD_CREATE:
            g_CardOpActive[op] = 0;
            return Card_MapResult(MemCardCreateFile(port, info->name, 1));
        case CARD_CLOSE:
            g_CardOpActive[op] = 0;
            MemCardClose();
            break;
        case CARD_DELETE:
            g_CardOpActive[op] = 0;
            return Card_MapResult(MemCardDeleteFile(port, info));
        default:
            ASSERT_FAIL();
        }
    }
    /* Si la orden en curso acabó, su resultado: aceptar lee el directorio de la tarjeta (si es nueva o cambió);
       escribir lo invalida. */
    r = MemCardSync(1, &cmd, &res);
    if (r != 1) { /* MemCardSync: 1, acabada */
        return CARD_BUSY;
    }
    g_CardBusy = 0;
    switch (cmd) {
    case McFuncAccept:
        g_CardOpActive[0] = 0;
        *out = res;
        if (res != McErrNone) {
            Card_FreeDir();
        }
        if (res == McErrNone) {
            if (g_CardDir.valid != 0) {
                return CARD_OK;
            }
            Card_FreeDir();
            r = Card_ReadDir(port);
            if (r != CARD_OK) {
                return r;
            }
            return CARD_OK;
        }
        if (res == McErrCardNotExist) {
            return CARD_ERR_NO_CARD;
        }
        if (res == McErrCardInvalid) {
            return CARD_ERR_INVALID;
        }
        if (res == McErrNewCard) {
            Card_FreeDir();
            r = Card_ReadDir(port);
            if (r != CARD_OK && r != CARD_NEW) {
                return r;
            }
            return CARD_NEW;
        }
        if (res == McErrNotFormat) {
            return CARD_ERR_UNFORMATTED;
        }
        return CARD_ERR_OTHER;
    case McFuncReadFile:
        g_CardReadPending = 0;
        *out = res;
        return Card_MapResult(res);
    case McFuncWriteFile:
        g_CardWritePending = 0;
        *out = res;
        r = Card_MapResult(res);
        if (r == CARD_OK) {
            Card_FreeDir();
        }
        return r;
    }
    return CARD_ERR_OTHER;
}

/* Traduce el resultado de libmcrd al código de error del juego. */
s32 Card_MapResult(s32 res) {
    s32 ret;

    if (res == McErrNone) {
        return CARD_OK;
    }
    if (res == McErrCardNotExist) {
        return CARD_ERR_NO_CARD;
    }
    if (res == McErrCardInvalid) {
        return CARD_ERR_INVALID;
    }
    if (res == McErrNewCard) {
        return CARD_NEW;
    }
    if (res == McErrFileNotExist) {
        return CARD_ERR_NO_FILE;
    }
    if (res == McErrAlreadyExist) {
        return CARD_ERR_EXISTS;
    }
    if (res == McErrBlockFull) {
        ret = CARD_ERR_FULL;
        return ret;
    }
    /* Lo que sigue al último return no se ejecuta nunca (está en el original). */
    ret = CARD_ERR_UNFORMATTED;
    if (res == McErrNotFormat) {
        return ret;
    }
    return CARD_ERR_OTHER;
    ret = CARD_ERR_FULL;
    return ret;
}

INCLUDE_RODATA("asm/shell/nonmatchings/card", s_CardReadDir_Str);

extern char s_CardReadDir_Str[];

/* Lee el directorio del puerto (hasta 15 archivos), suma los bytes usados y reserva una cabecera de 0x200 por archivo. */
s32 Card_ReadDir(s32 port) {
    s32 i;
    s32 r;

    g_CardDir.port = port;
    r = MemCardGetDirentry(port, s_CardReadDir_Str, g_CardDir.ent, &g_CardDir.count, 0, 15);
    if (g_CardDir.count >= 16) {
        g_CardDir.count = 15;
    }
    r = Card_MapResult(r);
    if (r != CARD_OK) {
        return r;
    }
    g_CardDir.usedBytes = 0;
    for (i = 0; i < g_CardDir.count; i++) {
        g_CardDir.usedBytes += g_CardDir.ent[i].size;
        if ((u32) g_CardDir.ent[i].size >= 0x200) {
            g_CardDir.hasHdr[i] = 1;
        }
        g_CardDir.hdr[i] = Mem_AllocZero(0x200);
    }
    g_CardDir.valid = 1;
    return 0;
}

/* Va leyendo, una por llamada, la cabecera de 0x200 bytes de cada archivo del directorio y su título. */
s32 Card_LoadNextHeader(s32 port) {
    CardFile info;
    s32 out;
    s32 r;
    s32 idx = g_CardDir.hdrIdx;

    memset(&info, 0, sizeof(info));
    if (port != 0 && port != 0x10) {
        return CARD_ERR_ARGS;
    }
    if (g_CardDir.valid == 0) {
        return CARD_ERR_NO_DIR;
    }
    /* Sin archivos, nada que leer y los 15 bloques libres. */
    if (g_CardDir.count == 0) {
        g_CardDir.hdrDone = 1;
        g_CardDir.freeBlocks = 0xF;
        g_CardDir.usedBlocks = 0;
    }
    if (g_CardDir.hdrDone != 0) {
        return 0;
    }
    /* Lee la cabecera del archivo actual; acabada, su título pasa a ASCII y se sigue con el siguiente. */
    if (g_CardDir.hasHdr[idx] != 0) {
        g_CardDir.freeBlocks = 0xF;
        g_CardDir.usedBlocks = 0;
        if (g_CardReadPending == 0) {
            sprintf(&info, &s_CardLoadFile_Fmt, g_CardDir.ent[idx].name);
            info.size = 0x200;
            info.data = g_CardDir.hdr[idx];
        }
    }
    r = Card_Command(port, CARD_READ, &out, &info);
    if (!(r == CARD_BUSY && g_CardDir.hasHdr[idx] != 0)) {
        CardDir *cardDir;
        s32 i;
        s32 n;

        if (r == CARD_OK) {
            if (g_CardDir.hdr[idx] != NULL) {
                Card_TitleFromSjis(g_CardDir.hdr[idx] + 4, g_CardDir.title[idx]);
            }
        }
        cardDir = &g_CardDir;
        if (++cardDir->hdrIdx < cardDir->count) {
            return r;
        }
        /* Leídas todas: se suman los bloques que ocupa cada una (un valor fuera de 1..15 cuenta como 1). */
        i = 0;
        n = i;
        cardDir->hdrDone = 1;
        cardDir->hdrIdx = 0;
        for (; i < g_CardDir.count; i++) {
            if (g_CardDir.hdr[i] != NULL) {
                if ((u32) (g_CardDir.hdr[i][3] - 1) >= 0xF) {
                    g_CardDir.hdr[i][3] = 1;
                }
                n += g_CardDir.hdr[i][3];
            }
        }
        g_CardDir.freeBlocks = 0xF - n;
        g_CardDir.usedBlocks = n;
    }
    return r;
}

/* Pasa un título ASCII a SJIS de dos bytes. Borra 0x40 bytes de `out` pero no corta: un título de más de 32
 * caracteres se sale. */
void Card_TitleToSjis(u8 *src, u8 *out) {
    s32 i;
    u8 *dst = out;

    bzero(dst, 0x40);
    i = 0;
    if ((*src) != 0) {
        u8 *s = src;

        do {
            unsigned int sj;
            u8 c = *(s + (i & 0xFFFF));

            i += 1;
            sj = Ascii_ToSjis(c);
            *dst = (sj >> 8);
            dst += 1;
            *dst = sj;
            dst += 1;
        }
        while ((*(s + (i & 0xFFFF))) != 0);
    }
}

/* Pasa el título SJIS de una cabecera a ASCII (o lo copia si ya lo es). */
void Card_TitleFromSjis(u8 *sjis, s8 *out) {
    MATCH_REG(s32, i, "$17"); /* pin: sin él, `i` y `out` cambian de registro (s0/s1); probado sin él en BO2 */

    if (Str_IsAscii(sjis) == 0) {
        i = 0;
        WHILE(i < 0x40) {
            u8 *p;
            s32 c;

            p = sjis + i;
            c = p[0];
            if (c == 0) {
                *out = 0;
            } else {
                c <<= 8;
                c |= p[1];
                *out = Sjis_ToAscii((u16) c);
            }
            i += 2;
            out++;
        }
    } else {
        memcpy(out, sjis, strlen(sjis) + 1);
    }
}

/* Carácter SJIS de dos bytes a ASCII. Signos (0x81xx): su orden en g_SjisPunct da ' '…'/', ':'…'@', '['…'`' y
 * '{'…'}' (el bucle mira 32 de los 33: la '~' da 0). Cifras y letras (0x82xx): restan 0x1F (cifras y mayúsculas) o
 * 0x20 (minúsculas). */
s32 Sjis_ToAscii(s32 code) {
    s32 i;
    u32 lo;
    u32 c = code & 0xFFFF;

    if ((c >> 8) == 0x81) {
        u16 *sjisPunct;
        u32 k;

        i = 0;
        k = c;
        for (sjisPunct = g_SjisPunct; i < 0x20; sjisPunct++) {
            if (k == *sjisPunct) {
                if (i < 0x10) {
                    return i + 0x20;
                }
                if (i < 0x17) {
                    return i + 0x2A;
                }
                if (i < 0x1D) {
                    goto punct2;
                }
                return i + 0x5E;
            }
            i += 1;
        }
        return 0;
    }
    /* Cifras, mayúsculas y minúsculas; tras el último `return`, los de los signos que gcc dejó al final. */
    lo = code & 0xFF;
    if (lo < 0x60U) {
        return lo - 0x1F;
    }
    if (lo < 0x81U) {
        return lo - 0x1F;
    }
    return lo - 0x20;

    return i + 0x20;
    return i + 0x2A;
punct2:
    return i + 0x44;
}

extern SjisRange g_SjisRanges[];

/* Carácter ASCII a SJIS de dos bytes. */
s32 Ascii_ToSjis(u8 ch) {
    u8 k = 0;
    u8 base = 0;

    /* Cifras y letras salen de tres tramos seguidos de SJIS (g_SjisRanges); los cuatro grupos de signos van a la vez
       a una sola tabla (g_SjisPunct, con `base` puesto para que queden contiguos). */
    if ((u8) (ch - 0x20) < 16) {
        base = 1;
    } else if ((u8) (ch - 0x30) < 10) {
    } else if ((u8) (ch - 0x3A) < 7) {
        base = 0xB;
    } else if ((u8) (ch - 0x41) < 26) {
        k = 1;
    } else if ((u8) (ch - 0x5B) < 6) {
        base = 0x25;
    } else if ((u8) (ch - 0x61) < 26) {
        k = 2;
    } else if ((u8) (ch - 0x7B) < 4) {
        base = 0x3F;
    } else {
        return 0;
    }
    if (base == 0) {
        return g_SjisRanges[k].sjis + ch - g_SjisRanges[k].ascii;
    }
    {
        u8 off = 0x1F;
        return g_SjisPunct[ch - (base + off)];
    }
}

/* Dice si la cadena es texto ASCII corriente (al menos 4 letras o cifras). */
s32 Str_IsAscii(u8 *str) {
    u8 *p;
    s32 cnt = 0;
    s32 n = strlen(str);

    if (n > 64) {
        n = 64;
    }
    for (p = str; p < str + n; p++) {
        if (!(ctype_chars[*p] & 0x97)) {
            return 0;
        }
        if ((u32) (*p - 'A') < 26 || (u32) (*p - 'a') < 26 || (u32) (*p - '0') < 10) {
            cnt++;
        }
        /* Resta el 0x60 ('`'). El 0x82, primer byte de las letras SJIS, no llega aquí: su clase en ctype_chars es 0 y ya ha
           devuelto 0 arriba. */
        if (*p == 0x82 || *p == 0x60) {
            cnt--;
        }
    }
    return cnt >= 4;
}
