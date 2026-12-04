#include "slus.h"

/* Flujo de texto de depuración (FntOpen). */
typedef struct {
    u8 pad00[0x1C];
    s32 max; /* 0x1C: caracteres que caben */
    u8 pad20[4];
    char *buf; /* 0x24: el texto */
    s32 len; /* 0x28: caracteres escritos */
    u8 pad2C[4];
} FntStream;

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 strlen();

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern FntStream fnt_stream[];
extern s32 fnt_nstreams;
extern s32 fnt_default_id;
extern char *fnt_hexdigits;

#ifndef PORTABLE
/* Cast como lvalue: extensión de gcc 2.x que ningún compilador de hoy acepta; la forma estándar `(*(t *) ((ap += n) - n))`
   (la de PORTABLE) cambia el código (research CE2). */
#define va_arg(ap, t) (*((t *)ap)++)
#else
#define va_arg(ap, t) (*(t *)((ap += sizeof(t)) - sizeof(t)))
#endif

/* libgpu: FntPrint, printf al flujo de texto de depuración `id` (lo dibuja FntFlush). `&ap` deja `ap` en la pila. */
s32 FntPrint(s32 id, ...) {
    char tmp[0x200];
    s8 *fmt;
    FntStream *st;
    int c;
    int n;
    s32 z;
    u32 v;
    char *ap = (char *)&id + 4;

    &ap;
    if (id < 0 || id >= fnt_nstreams) {
        fmt = (s8 *)id;
        id = fnt_default_id;
        if (fnt_stream[id].buf == NULL) {
            return -1;
        }
    } else {
        fmt = *(s8 **)((char *)&id + 4);
        ap = (char *)&id + 8;
    }
    st = &fnt_stream[id];
    if (st->len > st->max) {
        return -1;
    }
    for (c = *fmt; c != 0; c = *++fmt) {
        if (c != '%' || (c = *++fmt) == '%') {
            st->buf[st->len++] = c;
            if (st->len > st->max) {
                return -1;
            }
        } else {
            char *p;
            int width = 0;
            char lead = c == '0'; /* en %x, 1 si se rellena con ceros; en %d, el signo que va delante (o 0) */

            while ((u32)(c - '0') < 10) {
                width = width * 10 - ('0' - c);
                c = *++fmt;
            }
            if (width <= 0) {
                width = 1;
            }
            p = tmp + sizeof(tmp);
            switch (c) {
            case 'd':
                v = va_arg(ap, s32);
                if ((s32)v < 0) {
                    v = -v;
                    lead = '-';
                } else {
                    lead = 0;
                }
                n = 0;
                do {
                    *--p = v % 10 + '0';
                    n++;
                    v /= 10;
                } while (n == 0 || v != 0);
                if (lead != 0) {
                    *--p = lead;
                    n++;
                }
                break;
            case 'x':
            case 'X':
                v = va_arg(ap, u32);
                n = 0;
                do {
                    *--p = fnt_hexdigits[v & 0xF];
                    v >>= 4;
                    n++;
                } while (n == 0 || v != 0);
                MATCH_COPY(z, lead); /* el original lo copia a otro registro */
                if (z != 0) {
                    while (n < width) {
                        *--p = '0';
                        n++;
                    }
                }
                break;
            case 'c':
                *--p = va_arg(ap, s32);
                n = 1;
                break;
            case 's':
                p = va_arg(ap, char *);
                n = strlen(p);
                break;
            }
            for (; n < width; width--) {
                st->buf[st->len++] = ' ';
                if (st->len > st->max) {
                    return -1;
                }
            }
            while (n--) {
                st->buf[st->len++] = *p++;
                if (st->len > st->max) {
                    return -1;
                }
            }
        }
    }
    st->buf[st->len] = 0;
    return st->len;
}

ASM_PAD(3);
