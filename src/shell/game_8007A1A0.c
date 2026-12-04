#include "shell.h"

/* Asm escrito a mano (guarda `ra` en un global y no arma marco): parchea el manejador de excepciones con
 * las 3 palabras de _card_patch (llamada B0:56 de la BIOS). Transliterado como en S16: cada registro es
 * una global de registro, una sentencia por instrucción y la barrera `B` entre ellas; los accesos a
 * globales van en asm para que gas los expanda con `$at` o con el propio registro. */
register u32 r_v0 asm("$2");
register u32 r_v1 asm("$3");
register u32 r_t1 asm("$9");
register u32 r_t2 asm("$10");
register u32 r_ra asm("$31");
#define B __asm__ __volatile__(".set noreorder\n\t.set reorder")
#define LW(b, o) (*(u32 *)((b) + (o)))
#define SW(b, o) (*(u32 *)((b) + (o)))

/* libcard (END.OBJ: _ExitCard, firma byte a byte). Copia un parche a la tabla de la BIOS (como _patch_card). */
void _ExitCard(void) {
    __asm__ __volatile__("sw $31, _card_patch_ra" : : "r"(r_ra) : "memory");
    B;
    __asm__ __volatile__(".set noreorder\n\tjal EnterCriticalSection\n\tnop\n\t.set reorder" : : : "memory");
    r_t1 = 0x56;
    B;
    r_t2 = 0xB0;
    B;
    __asm__ __volatile__(".set noreorder\n\tjalr $10\n\tnop\n\t.set reorder" : : "r"(r_t1), "r"(r_t2) : "memory");
    r_v0 = LW(r_v0, 0x18);
    B;
    __asm__ __volatile__("la %0, _card_patch" : "=r"(r_t2));
    B;
    __asm__ __volatile__("la %0, _card_patch_end" : "=r"(r_t1));
    B;
    do {
        r_v1 = LW(r_t2, 0);
        B;
        SW(r_v0, 0x70) = r_v1;
        B;
        r_t2 = r_t2 + 4;
        B;
        r_v0 = r_v0 + 4;
    } while (r_t2 != r_t1);
    B;
    __asm__ __volatile__(".set noreorder\n\tjal FlushCache\n\tnop\n\t.set reorder" : : : "memory");
    __asm__ __volatile__(".set noreorder\n\tjal ExitCriticalSection\n\tnop\n\t.set reorder" : : : "memory");
    __asm__ __volatile__("lw $31, _card_patch_ra" : "=r"(r_ra) : : "memory");
    B;
}
