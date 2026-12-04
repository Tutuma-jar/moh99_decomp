#include "slus.h"

/* Rutinas escritas a mano en asm (research S6): convenio de registros propio. El C, transliterado,
 * usa cada registro como variable global de registro (gcc 2.7.2 no los asigna a nada más), una
 * sentencia por instrucción y barreras `B` para que el planificador no las reordene (research S16).
 * Las declaraciones de registro no generan código por sí mismas. */
register u32 r_zero asm("$0");
register u32 r_at asm("$1");
register u32 r_v0 asm("$2");
register u32 r_v1 asm("$3");
register u32 r_a0 asm("$4");
register u32 r_a1 asm("$5");
register u32 r_a2 asm("$6");
register u32 r_a3 asm("$7");
register u32 r_t0 asm("$8");
register u32 r_t1 asm("$9");
register u32 r_t2 asm("$10");
register u32 r_t3 asm("$11");
register u32 r_t4 asm("$12");
register u32 r_t5 asm("$13");
register u32 r_t6 asm("$14");
register u32 r_t7 asm("$15");
register u32 r_s0 asm("$16");
register u32 r_s1 asm("$17");
register u32 r_s2 asm("$18");
register u32 r_s3 asm("$19");
register u32 r_s4 asm("$20");
register u32 r_s5 asm("$21");
register u32 r_s6 asm("$22");
register u32 r_s7 asm("$23");
register u32 r_t8 asm("$24");
register u32 r_t9 asm("$25");
register u32 r_k0 asm("$26");
register u32 r_k1 asm("$27");
register u32 r_sp asm("$29");
register u32 r_fp asm("$30");
register u32 r_ra asm("$31");
#define B __asm__ __volatile__(".set noreorder\n\t.set reorder")
#define NOP __asm__ __volatile__(".set noreorder\n\tnop\n\t.set reorder")
#define LW(b, o) (*(u32 *)((b) + (o)))
#define LH(b, o) (*(s16 *)((b) + (o)))
#define LHU(b, o) (*(u16 *)((b) + (o)))
#define LB(b, o) (*(s8 *)((b) + (o)))
#define LBU(b, o) (*(u8 *)((b) + (o)))
#define SW(b, o) (*(u32 *)((b) + (o)))
#define SH(b, o) (*(u16 *)((b) + (o)))
#define SB(b, o) (*(u8 *)((b) + (o)))

/* crt0: borra el .bss, pone la pila al final de la RAM (_ramsize - 8), deja en g_CrtHeapAddr y g_CrtHeapSize el heap
 * entre el final del .bss y la pila (_stacksize), lo inicia y llama a main. Detrás va __main (constructores globales).
 * Transliterado del asm escrito a mano (research S16). */
void __start(void) {
    __asm__ __volatile__(GTE_INSNS("lui $v0, %%hi(g_CrtSavedRa)\n\taddiu $v0, $v0, %%lo(g_CrtSavedRa)\n\tlui $v1, %%hi(g_BssEnd)\n\taddiu $v1, $v1, %%lo(g_BssEnd)") : "=r"(r_v0), "=r"(r_v1) : );
    B;
L8001DFE4:
    B;
    SW(r_v0, 0) = r_zero;
    B;
    r_v0 = r_v0 + 4;
    B;
    r_at = r_v0 < r_v1;
    B;
    if (r_at != 0) goto L8001DFE4;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $v0, %%hi(_ramsize)\n\tlw $v0, %%lo(_ramsize)($v0)") : "=r"(r_v0) : );
    B;
    NOP;
    B;
    /* D_80000004 no es un dato: es KSEG0 (0x80000000) y el +4 del InitHeap de abajo; la huella del CI espera la
     * reubicación, así que se queda como símbolo. */
    __asm__ __volatile__(GTE_INSNS("addi $v0, $v0, -0x8\n\tlui $t0, %%hi(D_80000004)") : "=r"(r_t0), "=r"(r_v0) : );
    B;
    r_sp = r_v0 | r_t0;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $a0, %%hi(g_BssEnd)\n\taddiu $a0, $a0, %%lo(g_BssEnd)") : "=r"(r_a0) : );
    B;
    r_a0 = r_a0 << 3;
    B;
    r_a0 = r_a0 >> 3;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $v1, %%hi(_stacksize)\n\tlw $v1, %%lo(_stacksize)($v1)") : "=r"(r_v1) : );
    B;
    NOP;
    B;
    r_a1 = r_v0 - r_v1;
    B;
    r_a1 = r_a1 - r_a0;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $at, %%hi(g_CrtHeapSize)\n\tsw $a1, %%lo(g_CrtHeapSize)($at)") : "=r"(r_at) : "r"(r_a1) : "memory");
    B;
    r_a0 = r_a0 | r_t0;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $at, %%hi(g_CrtHeapAddr)\n\tsw $a0, %%lo(g_CrtHeapAddr)($at)\n\tlui $at, %%hi(g_CrtSavedRa)\n\tsw $ra, %%lo(g_CrtSavedRa)($at)\n\tlui $gp, %%hi(_gp)\n\taddiu $gp, $gp, %%lo(_gp)") : "=r"(r_at) : "r"(r_a0), "r"(r_ra) : "memory");
    B;
    r_fp = r_sp + r_zero;
    B;
    __asm__ __volatile__(GTE_INSNS("jal InitHeap\n\taddi $a0, $a0, %%lo(D_80000004)") : "=r"(r_a0), "=r"(r_ra) :  : "memory");
    B;
    __asm__ __volatile__(GTE_INSNS("lui $ra, %%hi(g_CrtSavedRa)\n\tlw $ra, %%lo(g_CrtSavedRa)($ra)") : "=r"(r_ra) : );
    B;
    NOP;
    B;
    __asm__ __volatile__(GTE_INSNS("jal main\n\tnop") : "=r"(r_ra) :  : "memory");
    B;
    __asm__ __volatile__(GTE_INSNS("break 0, 1"));
    B;
    __asm__ __volatile__(".globl __main\n\t.type __main, @function\n__main:\n\t.aent __main");
    B;
    __asm__ __volatile__(GTE_INSNS("lui $t0, %%hi(g_CtorsDone)\n\tlw $t0, %%lo(g_CtorsDone)($t0)\n\taddiu $sp, $sp, %%lo(D_7FFFFFF0)") : "=r"(r_sp), "=r"(r_t0) : );
    B;
    SW(r_sp, 4) = r_s0;
    B;
    SW(r_sp, 8) = r_s1;
    B;
    SW(r_sp, 12) = r_ra;
    B;
    __asm__ __volatile__(GTE_INSNS("bnez $t0, .L8001E0D4\n\tori $t0, $zero, 0x1") : "=r"(r_t0) :  : "memory");
    B;
    __asm__ __volatile__(GTE_INSNS("lui $at, %%hi(g_CtorsDone)\n\tsw $t0, %%lo(g_CtorsDone)($at)\n\tlui $s0, %%hi(g_Ctors)\n\taddiu $s0, $s0, %%lo(g_Ctors)") : "=r"(r_at), "=r"(r_s0) : "r"(r_t0) : "memory");
    B;
    __asm__ __volatile__(GTE_INSNS("lui $s1, 0x0\n\taddiu $s1, $s1, 0x0") : "=r"(r_s1) : );
    B;
    __asm__ __volatile__(GTE_INSNS("beqz $s1, .L8001E0D4\n\tnop") :  : "r"(r_s1) : "memory");
    B;
L8001E0BC:
    B;
    r_t0 = LW(r_s0, 0);
    B;
    r_s0 = r_s0 + 4;
    B;
    __asm__ __volatile__(GTE_INSNS("jalr $t0\n\taddiu $s1, $s1, -0x1") : "=r"(r_ra), "=r"(r_s1) :  : "memory");
    B;
    if (r_s1 != 0) goto L8001E0BC;
    B;
L8001E0D4:
    __asm__ __volatile__(".L8001E0D4:");
    B;
    r_ra = LW(r_sp, 12);
    B;
    r_s1 = LW(r_sp, 8);
    B;
    r_s0 = LW(r_sp, 4);
    B;
    r_sp = r_sp + 16;
    B;
    __asm__ __volatile__(".set noreorder\n\t.set reorder");
    ;
}
