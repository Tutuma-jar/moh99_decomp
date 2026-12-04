#ifndef COMMON_H
#define COMMON_H

#include "include_asm.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
/* 4 bytes sin alinear: su copia compila a lwl/lwr + swl/swr (m2c: M2C_UNALIGNED32). */
typedef struct { u8 b[4]; } Unaligned32;
typedef struct { u8 b[8]; } Unaligned64;
typedef struct { u8 b[12]; } Unaligned96;
typedef struct { u8 b[16]; } Unaligned128;

#ifndef NULL
#define NULL ((void*)0)
#endif

/*
 * Trucos de matching (eje C de la auditoría, research CA1). Formas de C que solo están para que gcc 2.8.1 dé el
 * código del original byte a byte; ninguna cambia lo que hace la función. En el build normal cada macro expande a lo
 * de siempre; con -DPORTABLE (`ninja portable`) desaparece o se vuelve C llano, para leer el C sin ellas y como base de
 * los builds que no tienen que ser idénticos. Cada uso lleva al lado su porqué y lo que se probó para quitarlo.
 * No son trucos (y no van aquí): las macros GTE de gte.h, `volatile` de lo que cambia una interrupción, el asm
 * escrito a mano y transliterado (el dibujo del SLUS, crt0, VectorNormal, _ExitCard) y
 * `INCLUDE_ASM`/`ASM_PAD`/`RODATA_PAD`, que colocan código y datos.
 */
#ifndef PORTABLE

/* &base[i] con el desplazamiento antes que la base, como lo suma a veces el original (con `&base[i]`, gcc los cambia de orden). */
#define ELEM(base, i) ((__typeof__(&(base)[0])) ((i) * sizeof((base)[0]) + (s32) (base)))

/* Bucles con la condición solo arriba, como salen los `for` y `while` del original (cc1plus): el `for` de cc1 la repite abajo. */
#define WHILE(cond) while (1) if (!(cond)) break; else

/* Variable local fija en un registro (pin): el reparto del original, que gcc no da por sí solo. */
#define MATCH_REG(type, var, reg) register type var asm(reg)

/* Barrera para el planificador (sched) sin código: nada se mueve de un lado a otro de ella (research BL7). */
#define MATCH_BARRIER() __asm__ __volatile__("")

/* El valor de las variables pasa por un `__asm__` vacío sin código: gcc deja de saber de dónde viene y no lo une con
   otro, no lo propaga ni lo vuelve a calcular en el sitio. `_DEP`: además tiene que ir después de calcular `dep`. */
#define MATCH_OPAQUE(v) __asm__("" : "=r"(v) : "0"(v))
#define MATCH_OPAQUE2(a, b) __asm__("" : "=r"(a), "=r"(b) : "0"(a), "1"(b))
#define MATCH_OPAQUE3(a, b, c) __asm__("" : "=r"(a), "=r"(b), "=r"(c) : "0"(a), "1"(b), "2"(c))
#define MATCH_OPAQUE_DEP(v, dep) __asm__("" : "=r"(v) : "0"(v), "r"(dep))
/* Lo mismo con `volatile`: tampoco se mueve ni se borra. */
#define MATCH_OPAQUE_V(v) __asm__ __volatile__("" : "+r"(v))
/* `dst = src` por un `__asm__` vacío: la copia queda en otro registro y gcc no la une con `src` (research CD1). */
#define MATCH_COPY(dst, src) __asm__("" : "=r"(dst) : "0"(src))

/* La dirección de un símbolo cargada con `la` de gas en vez de con `&sym`: gcc no la reutiliza ni la sube de sitio
   (research CD1). `_V`: además, no se mueve respecto de lo que la rodea. */
#define MATCH_LA(v, sym) __asm__("la %0, " #sym : "=r"(v))
#define MATCH_LA_V(v, sym) __asm__ __volatile__("la %0, " #sym : "=r"(v))

/* Bloque falso (research BJ8, BK1). Solo vale si `v` está muerta en ese punto (lo tiene que asegurar quien la usa):
   flow borra la asignación y jump2 el salto y no queda código; pero parte el bloque básico y cuenta una lectura de
   `cond`, y eso cambia el reparto de registros. `cond` no puede tener efectos. */
#define MATCH_FAKE(cond, v) if (cond) { v = 0; }

/* Bucle de una vuelta (research BC2, BL6): vacío, o envolviendo unas sentencias. No hace nada, pero parte los bloques
   y dobla el peso de lo de dentro para el reparto de registros (en el original serían macros vacías o de una sentencia:
   suposición de BC2). Sin `break` ni `continue` dentro: con PORTABLE saldrían de otro bucle. */
#define MATCH_NOP() do { } while (0)
#define MATCH_BLOCK_BEGIN do {
#define MATCH_BLOCK_END } while (0)

#else /* PORTABLE: C llano */

#define ELEM(base, i) (&(base)[i])
#define WHILE(cond) while (cond)
#define MATCH_REG(type, var, reg) type var
#define MATCH_BARRIER() ((void) 0)
#define MATCH_OPAQUE(v) ((void) 0)
#define MATCH_OPAQUE2(a, b) ((void) 0)
#define MATCH_OPAQUE3(a, b, c) ((void) 0)
#define MATCH_OPAQUE_DEP(v, dep) ((void) 0)
#define MATCH_OPAQUE_V(v) ((void) 0)
#define MATCH_COPY(dst, src) ((dst) = (src))
#define MATCH_LA(v, sym) ((v) = (void *) &(sym))
#define MATCH_LA_V(v, sym) ((v) = (void *) &(sym))
#define MATCH_FAKE(cond, v) ((void) 0)
#define MATCH_NOP() ((void) 0)
#define MATCH_BLOCK_BEGIN {
#define MATCH_BLOCK_END }

#endif /* PORTABLE */

#include "gte.h"
#include "gpu.h"
#include "pad.h"

#endif /* COMMON_H */
