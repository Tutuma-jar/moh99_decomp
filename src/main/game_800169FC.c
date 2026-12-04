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

/* libgte. Normaliza un vector. Asm a mano: VectorNormal (+0x14) y VectorNormalSS (+0x44) son entradas de esta misma
 * rutina. */
/* Transliterado del asm escrito a mano (research S16). */
void VectorNormalS(void) {
    r_t0 = LW(r_a0, 0);
    B;
    r_t1 = LW(r_a0, 4);
    B;
    r_t2 = LW(r_a0, 8);
    B;
    if (r_zero == 0) goto L80016A4C;
    B;
    r_t0 = LW(r_a0, 0);
    B;
    r_t1 = LW(r_a0, 4);
    B;
    r_t2 = LW(r_a0, 8);
    B;
    r_a3 = r_ra + r_zero;
    B;
    __asm__ __volatile__(GTE_INSNS("jal VectorNormal_Core\n\tnop") : "=r"(r_ra) :  : "memory");
    B;
    SW(r_a1, 0) = r_t0;
    B;
    SW(r_a1, 4) = r_t1;
    B;
    SW(r_a1, 8) = r_t2;
    B;
    r_ra = r_a3 + r_zero;
    B;
    __asm__ __volatile__(GTE_INSNS("jr $ra\n\tnop") :  : "r"(r_ra) : "memory");
    B;
    r_t0 = LH(r_a0, 0);
    B;
    r_t1 = LH(r_a0, 2);
    B;
    r_t2 = LH(r_a0, 4);
    B;
L80016A4C:
    B;
    r_a3 = r_ra + r_zero;
    B;
    __asm__ __volatile__(GTE_INSNS("jal VectorNormal_Core\n\tnop") : "=r"(r_ra) :  : "memory");
    B;
    SH(r_a1, 0) = r_t0;
    B;
    SH(r_a1, 2) = r_t1;
    B;
    SH(r_a1, 4) = r_t2;
    B;
    r_ra = r_a3 + r_zero;
    B;
    __asm__ __volatile__(".set noreorder\n\t.set reorder");
    ;
}

/* libgte. Parte común de las tres VectorNormal: normaliza el vector de $t0-$t2 y lo deja en los mismos registros.
 * Transliterado del asm escrito a mano (research S16). */
void VectorNormal_Core(void) {
    __asm__ __volatile__(GTE_INSNS("mtc2 $t0, $9\n\tmtc2 $t1, $10\n\tmtc2 $t2, $11") :  : "r"(r_t0), "r"(r_t1), "r"(r_t2));
    B;
    NOP;
    B;
    __asm__ __volatile__(GTE_INSNS("cop2 0x0A00428\n\tmfc2 $t3, $25\n\tmfc2 $t4, $26\n\tmfc2 $t5, $27\n\tadd $t3, $t3, $t4\n\tadd $v0, $t3, $t5\n\tmtc2 $v0, $30") : "=r"(r_t3), "=r"(r_t4), "=r"(r_t5), "=r"(r_v0) : );
    B;
    NOP;
    B;
    NOP;
    B;
    __asm__ __volatile__(GTE_INSNS("mfc2 $v1, $31") : "=r"(r_v1) : );
    B;
    r_at = r_zero - 2;
    B;
    r_v1 = r_v1 & r_at;
    B;
    r_t6 = r_zero + 31;
    B;
    __asm__ __volatile__(GTE_INSNS("sub $t6, $t6, $v1") : "=r"(r_t6) : "r"(r_v1));
    B;
    r_t6 = (s32)r_t6 >> 1;
    B;
    __asm__ __volatile__(GTE_INSNS("addi $t3, $v1, -0x18") : "=r"(r_t3) : "r"(r_v1));
    B;
    if ((s32)r_t3 < 0) goto L80016AD0;
    B;
    r_t4 = r_v0 << r_t3;
    if (r_zero == 0) goto L80016ADC;
    B;
L80016AD0:
    B;
    r_t3 = r_zero + 24;
    B;
    __asm__ __volatile__(GTE_INSNS("sub $t3, $t3, $v1") : "=r"(r_t3) : "r"(r_v1));
    B;
    r_t4 = (s32)r_v0 >> r_t3;
    B;
L80016ADC:
    B;
    __asm__ __volatile__(GTE_INSNS("addi $t4, $t4, -0x40") : "=r"(r_t4) : );
    B;
    r_t4 = r_t4 << 1;
    B;
    __asm__ __volatile__(GTE_INSNS("lui $t5, %%hi(rsqrt_table)") : "=r"(r_t5) : );
    B;
    r_t5 = r_t5 + r_t4;
    B;
    __asm__ __volatile__(GTE_INSNS("lh $t5, %%lo(rsqrt_table)($t5)") : "=r"(r_t5) : );
    B;
    NOP;
    B;
    __asm__ __volatile__(GTE_INSNS("mtc2 $t5, $8\n\tmtc2 $t0, $9\n\tmtc2 $t1, $10\n\tmtc2 $t2, $11") :  : "r"(r_t0), "r"(r_t1), "r"(r_t2), "r"(r_t5));
    B;
    NOP;
    B;
    NOP;
    B;
    __asm__ __volatile__(GTE_INSNS("cop2 0x190003D\n\tmfc2 $t0, $25\n\tmfc2 $t1, $26\n\tmfc2 $t2, $27") : "=r"(r_t0), "=r"(r_t1), "=r"(r_t2) : );
    B;
    r_t0 = (s32)r_t0 >> r_t6;
    B;
    r_t1 = (s32)r_t1 >> r_t6;
    B;
    r_t2 = (s32)r_t2 >> r_t6;
    B;
    __asm__ __volatile__(".set noreorder\n\t.set reorder");
    ;
}
