#include "slus.h"

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 write(s32, s32 *, s32);

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern s8 ctype_chars[];
extern s32 putchar_col;
extern s32 putchar_len;
extern u8 putchar_buf[];

/* libc2. Escribe un carácter en la salida, con el tabulador y el salto de línea aparte. */
void _putchar(s8 c) {
    s32 *p;
    s32 n;

    switch (c) {
    case 0xA:
        _putchar(0xD);
        putchar_col = 0;
        break;
    case 9:
        do {
            _putchar(0x20);
        } while (putchar_col & 7);
        return;
    default:
        if (ctype_chars[(u8)c] & 0x97) {
            putchar_col++;
        }
        break;
    }
    if (putchar_len >= 0x20) {
        write(1, (s32 *)putchar_buf, putchar_len);
        putchar_len = 0;
    }
    p = &putchar_len;
    n = *p;
    putchar_buf[n] = c;
    *p = n + 1;
}

/* libc2. Vuelca el búfer de salida. */
void _putchar_flash(void) {
    if (putchar_len > 0) {
        write(1, putchar_buf, putchar_len);
        putchar_len = 0;
    }
}
