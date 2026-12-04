#include "slus.h"

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 SetRCnt();
s32 ResetRCnt();
s32 ExitCriticalSection();
s32 EnterCriticalSection();
s32 InterruptCallback();
s32 VSyncCallback();
void _SsStart(s32 noVSync);
void _SsTrapIntrVSync(void);
void _SsSeqCalledTbyT_1per2(void);

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern s32 (*_SsTickFunc)();
extern s32 _SsTickHalf;
extern void (*_SsPrevVSync)(void);

/* El árbol del `switch` y el `if (n < 70)` van con la rama en asm (S22): el original llena sus huecos
   con el `li v0,3` del destino y con el `g = f - 1` de la rama del `then`. Con PORTABLE, la misma función en C llano
   (CD1). Las variables del tic van seguidas desde 0x8002FF5C: el modo (sin nombre), _SsNoTick, _SsTickFunc,
   _SsPrevVSync y los tres bytes de _SsTickFlags; la versión del original las lee por su desplazamiento desde `e`,
   `f` y `h`. */

#ifndef PORTABLE
/* libsnd. Arranca el tic del secuenciador, con un contador raíz o con el VSync. */
void _SsStart(s32 noVSync) {
    s32 i;
    s32 k;
    s32 s2;
    s32 s1;
    register s8 *e asm("$5");
    s8 *h;
    s32 *f;
    register s32 n asm("$4");
    s32 q;
    register u8 *g asm("$5");

    for (i = 999; i >= 0; i--) {
    }
    s2 = 0xF2000002;
    s1 = 0x44E8;
    __asm__("la %0, _SsTickFlags" : "=r"(e));
    e[2] = 6;
    e[0] = 0;
    e[1] = 0;
    *(s32 *)(e - 4) = 0;
    k = *(s32 *)(e - 0x10);
    if (k == 2) {
        goto out;
    }
    {
        s32 c = k < 3;

        __asm__ __volatile__(".set noreorder\n\tbeqz %0, %1\n\tli %0, 3\n\t.set reorder"
                             : "=r"(c) : "i"(&&hi), "0"(c), "r"(k), "r"(noVSync), "r"(s1), "r"(s2));
    }
    if (k == 0) {
        goto c0;
    }
    goto def;
hi:
    {
        register s32 three asm("$2");

        __asm__("" : "=r"(three), "=r"(k), "=r"(noVSync), "=r"(e));
        if (k == three) {
            goto c3;
        }
    }
    if (k == 5) {
        goto c5;
    }
    goto def;
c0:
    e[2] = 0x7F;
    return;
c5:
    e[2] = 0;
    if (noVSync == 0) {
        e[0] = 1;
    } else {
        s2 = 0xF2000003;
        s1 = 1;
    }
    goto out;
c3:
    s1 = 0x89D0;
    goto out;
def:
    __asm__("la %0, _SsNoTick" : "=r"(f));
    if (f[0] != 0) {
        return;
    }
    n = f[-1];
    {
        s32 lt = n < 70;

        __asm__ __volatile__(".set noreorder\n\tbeqz %1, %2\n\taddiu %0, %3, -4\n\t.set reorder"
                             : "=r"(g) : "r"(lt), "i"(&&els), "r"(f), "r"(n), "r"(s2));
    }
    q = 0x204CC0 / n;
    g[0x11]++;
    s1 = q;
    goto out;
els:
    __asm__("" : "=r"(n));
    {
        s32 q2 = 0x409980 / n;

        __asm__("" : "=r"(q2) : "0"(q2));
        s1 = q2;
    }
out:
    __asm__("la %0, _SsTickFlags" : "=r"(h));
    if (h[0] != 0) {
        EnterCriticalSection();
        VSyncCallback(*(s32 *)(h - 8));
    } else {
        EnterCriticalSection();
        ResetRCnt(s2);
        SetRCnt(s2, s1 & 0xFFFF, 0x1000);
        if (h[2] == 0) {
            *(s32 *)(h - 4) = InterruptCallback(0, 0);
            InterruptCallback(h[2], _SsTrapIntrVSync);
        } else {
            InterruptCallback(h[2], h[1] ? (s32)_SsSeqCalledTbyT_1per2 : *(s32 *)(h - 8));
        }
    }
    ExitCriticalSection();
}
#else
extern s8 _SsTickFlags[];
extern s32 _SsNoTick;

/* libsnd. Arranca el tic del secuenciador, con un contador raíz o con el VSync. */
void _SsStart(s32 noVSync) {
    s32 i;
    s32 n;
    s32 rcnt = 0xF2000002; /* contador raíz 2 */
    s32 target = 0x44E8;
    s8 *e = _SsTickFlags;
    s32 *f = &_SsNoTick;

    for (i = 999; i >= 0; i--) {
    }
    e[2] = 6;
    e[0] = 0;
    e[1] = 0;
    _SsPrevVSync = NULL;
    switch (f[-1]) { /* el modo, sin nombre: la palabra de delante de _SsNoTick */
    case 0:
        e[2] = 0x7F;
        return;
    case 2:
        break;
    case 3:
        target = 0x89D0;
        break;
    case 5:
        e[2] = 0;
        if (noVSync == 0) {
            e[0] = 1;
        } else {
            rcnt = 0xF2000003;
            target = 1;
        }
        break;
    default:
        if (f[0] != 0) {
            return;
        }
        n = f[-1];
        if (n < 70) {
            target = 0x204CC0 / n;
            e[1]++; /* el original: el byte 0x11 desde el modo */
        } else {
            target = 0x409980 / n;
        }
        break;
    }
    if (e[0] != 0) {
        EnterCriticalSection();
        VSyncCallback(_SsTickFunc);
    } else {
        EnterCriticalSection();
        ResetRCnt(rcnt);
        SetRCnt(rcnt, target & 0xFFFF, 0x1000);
        if (e[2] == 0) {
            _SsPrevVSync = (void (*)(void))InterruptCallback(0, 0);
            InterruptCallback(e[2], _SsTrapIntrVSync);
        } else {
            InterruptCallback(e[2], e[1] ? (s32)_SsSeqCalledTbyT_1per2 : (s32)_SsTickFunc);
        }
    }
    ExitCriticalSection();
}
#endif

/* libsnd. Arranca el tic del secuenciador (_SsStart con 0). */
void SsStart2(void) {
    _SsStart(0);
}

/* libsnd. Interrupción de VSync del tic (modo 5 con contador raíz 3): llama a la de VSync que había antes y al tic. */
void _SsTrapIntrVSync(void) {
    /* s[-1] es _SsTickFunc (con los dos por su nombre cambia la función; CD1) */
    void (**s)(void) = &_SsPrevVSync;

    if (s[0] != NULL) {
        s[0]();
    }
    s[-1]();
}

/* libsnd. Llama al tic una de cada dos interrupciones del contador raíz 2: por debajo de 70 tics por segundo, _SsStart
   lo pone al doble para que el plazo (4233600 / tics) quepa en 16 bits. */
void _SsSeqCalledTbyT_1per2(void) {
    if (_SsTickHalf == 0) {
        _SsTickHalf = 1;
        return;
    }
    _SsTickHalf = 0;
    _SsTickFunc();
}

ASM_PAD(3);
