/* Vértices de las mallas con huesos y tablas de ordenación, en asm escrito a mano (research S6). game_80010000.c lo
 * incluye dos veces, como a comp_draw.h. */

/* Recorre los huesos de una malla y transforma sus vértices: `a0`, el Bone; `a1`, la MATRIX del padre (traslación en
 * fijo << 19); `a2`, las listas de vértices por articulación que se rellenan; `a3`, el RenderObj. Si la articulación
 * (Bone.joint) pasa de g_SkinNumJoints o el RenderObj no tiene pose, vuelve sin hacer nada (tampoco con sus hermanos ni
 * sus hijos). La rotación del hueso es la de su cuaternión (Quat_ToMatrix, sin componer con la del padre); su posición, la
 * del padre más la rotación del padre por Bone.x/y/z (en dos mitades, para no perder bits en el GTE). Si la articulación
 * pasa de g_SkinNumLists, para ahí; si no, transforma su grupo de RenderObj.skinVerts a g_pSkinScratch (que avanza), lo
 * apunta en `a2`, suma su número de vértices a la palabra 0x1F8003FC (SKIN_ZRANGE), sigue con el hermano (matriz del
 * padre) y el hijo (la suya) y deja la posición redondeada en RenderObj.jointPos. La llama RenderObj_SkinVerts de LEVEL. */
void FN(Skin_TransformBones)(void) {
    r_sp = r_sp - 64; B;
    SW(r_sp, 0) = r_ra; B;
    SW(r_sp, 4) = r_s0; B;
    SW(r_sp, 8) = r_s1; B;
    SW(r_sp, 12) = r_s2; B;
    SW(r_sp, 16) = r_s3; B;
    SW(r_sp, 20) = r_s4; B;
    SW(r_sp, 24) = r_s5; B;
    SW(r_sp, 28) = r_s6; B;
    r_s1 = LHU(r_a0, 0); B;
    MOVE(r_s0, r_a0); B;
    LOAD_WORD(v0, g_SkinNumJoints); B;
    NOP; B;
    r_v0 = r_v0 < r_s1; B;
    ASM(GTE_INSNS("bnez $v0, " LBL(Skin_TransformBones, 17) "\n\tlw $t2, 0x88($a3)") : "=r"(r_t2) : "r"(r_a3), "r"(r_v0) : "memory"); B;
    r_s2 = SCRATCHPAD; B;
    MOVE(r_s3, r_a1); B;
    r_a1 = r_sp + 32; B;
    ASM(GTE_INSNS("beqz $t2, " LBL(Skin_TransformBones, 17) "\n\tsll $t3, $s1, 3") : "=r"(r_t3) : "r"(r_s1), "r"(r_t2) : "memory"); B;
    ASM(GTE_INSNS("jal " NAME(Quat_ToMatrix) "\n\taddu $a0, $t3, $t2") : "=r"(r_a0), "=r"(r_ra) : "r"(r_t2), "r"(r_t3) : "memory"); B;
    r_t0 = LH(r_s0, 2); B;
    NOP; B;
    r_t0 = r_t0 << 19; B;
    ASM(GTE_INSNS("bgez $t0, " LBL(Skin_TransformBones, 1) "\n\tlh $t1, 0x4($s0)") : "=r"(r_t1) : "r"(r_s0), "r"(r_t0) : "memory"); B;
    r_t0 = -r_t0; B;
    r_t8 = (s32)r_t0 >> 15; B;
    r_t8 = -r_t8; B;
    r_t0 = r_t0 & 0x7FFF; B;
    r_t0 = -r_t0;
    JUMP(L2); B;
L1:
    ASM(LBL(Skin_TransformBones, 1) ":"); B;
    r_t8 = (s32)r_t0 >> 15; B;
    r_t0 = r_t0 & 0x7FFF; B;
L2: B;
    r_t1 = r_t1 << 19; B;
    ASM(GTE_INSNS("bgez $t1, " LBL(Skin_TransformBones, 3) "\n\tlh $t2, 0x6($s0)") : "=r"(r_t2) : "r"(r_s0), "r"(r_t1) : "memory"); B;
    r_t1 = -r_t1; B;
    r_t9 = (s32)r_t1 >> 15; B;
    r_t9 = -r_t9; B;
    r_t1 = r_t1 & 0x7FFF; B;
    r_t1 = -r_t1;
    JUMP(L4); B;
L3:
    ASM(LBL(Skin_TransformBones, 3) ":"); B;
    r_t9 = (s32)r_t1 >> 15; B;
    r_t1 = r_t1 & 0x7FFF; B;
L4: B;
    r_t2 = r_t2 << 19; B;
    ASM(GTE_INSNS("bgez $t2, " LBL(Skin_TransformBones, 5) "\n\tlw $t3, 0x0($s3)") : "=r"(r_t3) : "r"(r_s3), "r"(r_t2) : "memory"); B;
    r_t2 = -r_t2; B;
    r_v0 = (s32)r_t2 >> 15; B;
    r_v0 = -r_v0; B;
    r_t2 = r_t2 & 0x7FFF; B;
    r_t2 = -r_t2;
    JUMP(L6); B;
L5:
    ASM(LBL(Skin_TransformBones, 5) ":"); B;
    r_v0 = (s32)r_t2 >> 15; B;
    r_t2 = r_t2 & 0x7FFF; B;
L6: B;
    r_t4 = LW(r_s3, 4); B;
    ASM(GTE_INSNS("mtc2 $t8, $9\n\tmtc2 $t9, $10\n\tmtc2 $v0, $11") : : "r"(r_t8), "r"(r_t9), "r"(r_v0)); B;
    r_t5 = LW(r_s3, 8); B;
    ASM(GTE_INSNS("ctc2 $t3, $0\n\tctc2 $t4, $1") : : "r"(r_t3), "r"(r_t4)); B;
    r_t6 = LW(r_s3, 12); B;
    ASM(GTE_INSNS("ctc2 $t5, $2") : : "r"(r_t5)); B;
    r_t7 = LW(r_s3, 16); B;
    ASM(GTE_INSNS("ctc2 $t6, $3\n\tctc2 $t7, $4") : : "r"(r_t6), "r"(r_t7)); B;
    NOP; B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTIR_SF0)); B;
    NOP; B;
    ASM(GTE_INSNS("mfc2 $t3, $25\n\tmfc2 $t4, $26\n\tmfc2 $t5, $27\n\tmtc2 $t0, $9\n\tmtc2 $t1, $10\n\tmtc2 $t2, $11") : "=r"(r_t3), "=r"(r_t4), "=r"(r_t5) : "r"(r_t0), "r"(r_t1), "r"(r_t2)); B;
    NOP; B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTIR)); B;
    ASM(GTE_INSNS("bgez $t3, " LBL(Skin_TransformBones, 7) "\n\tlw $t6, 0x14($s3)") : "=r"(r_t6) : "r"(r_s3), "r"(r_t3) : "memory"); B;
    r_t3 = -r_t3; B;
    r_t3 = r_t3 << 3; B;
    r_t3 = -r_t3;
    JUMP(L8); B;
L7:
    ASM(LBL(Skin_TransformBones, 7) ":"); B;
    r_t3 = r_t3 << 3; B;
L8: B;
    ASM(GTE_INSNS("bgez $t4, " LBL(Skin_TransformBones, 9) "\n\tlw $t7, 0x18($s3)") : "=r"(r_t7) : "r"(r_s3), "r"(r_t4) : "memory"); B;
    r_t4 = -r_t4; B;
    r_t4 = r_t4 << 3; B;
    r_t4 = -r_t4;
    JUMP(L10); B;
L9:
    ASM(LBL(Skin_TransformBones, 9) ":"); B;
    r_t4 = r_t4 << 3; B;
L10: B;
    ASM(GTE_INSNS("bgez $t5, " LBL(Skin_TransformBones, 11) "\n\tlw $t8, 0x1C($s3)") : "=r"(r_t8) : "r"(r_s3), "r"(r_t5) : "memory"); B;
    r_t5 = -r_t5; B;
    r_t5 = r_t5 << 3; B;
    r_t5 = -r_t5;
    JUMP(L12); B;
L11:
    ASM(LBL(Skin_TransformBones, 11) ":"); B;
    r_t5 = r_t5 << 3; B;
L12: B;
    r_t9 = LW(r_a1, 0); B;
    ASM(GTE_INSNS("mfc2 $t0, $25\n\tmfc2 $t1, $26\n\tmfc2 $t2, $27") : "=r"(r_t0), "=r"(r_t1), "=r"(r_t2) :); B;
    r_t0 = r_t0 + r_t3; B;
    r_v0 = LW(r_a1, 4); B;
    r_t1 = r_t1 + r_t4; B;
    r_t2 = r_t2 + r_t5; B;
    r_s4 = r_t0 + r_t6; B;
    r_s5 = r_t1 + r_t7; B;
    r_v1 = LW(r_a1, 8); B;
    r_s6 = r_t2 + r_t8; B;
    r_t8 = 0x80000; B;
    r_t0 = r_s4 << 1; B;
    r_t0 = r_t0 + r_t8; B;
    r_t3 = LW(r_a1, 12); B;
    r_t0 = (s32)r_t0 >> 20; B;
    r_t1 = r_s5 << 1; B;
    r_t1 = r_t1 + r_t8; B;
    r_t1 = (s32)r_t1 >> 20; B;
    r_t4 = LW(r_a1, 16); B;
    r_t2 = r_s6 << 1; B;
    r_t2 = r_t2 + r_t8; B;
    r_t2 = (s32)r_t2 >> 20; B;
    ASM(GTE_INSNS("ctc2 $t0, $5\n\tctc2 $t1, $6\n\tctc2 $t2, $7") : : "r"(r_t0), "r"(r_t1), "r"(r_t2)); B;
    r_t5 = LW(r_a3, 128); B;
    ASM(GTE_INSNS("ctc2 $t9, $0\n\tctc2 $v0, $1\n\tctc2 $v1, $2\n\tctc2 $t3, $3") : : "r"(r_t3), "r"(r_t9), "r"(r_v0), "r"(r_v1)); B;
    r_t6 = LW(r_t5, 0); B;
    ASM(GTE_INSNS("ctc2 $t4, $4\n\tlui $v0, %%hi(" g_SkinNumLists ")\n\tlw $v0, %%lo(" g_SkinNumLists ")($v0)") : "=r"(r_v0) : "r"(r_t4)); B;
    NOP; B;
    r_v0 = r_v0 < r_s1; B;
    ASM(GTE_INSNS("bnez $v0, " LBL(Skin_TransformBones, 17) "\n\tsw $s4, 0x14($a1)") : : "r"(r_a1), "r"(r_s4), "r"(r_v0) : "memory"); B;
    SW(r_a1, 24) = r_s5; B;
    SW(r_a1, 28) = r_s6; B;
    r_t3 = r_s1 << 3; B;
    r_t6 = r_t6 + r_t3; B;
    r_t7 = LW(r_t6, 0); B;
    r_t0 = r_zero; B;
    r_t3 = r_s1 << 2; B;
    r_t2 = r_a2 + r_t3; B;
    r_t8 = LW(r_t6, 4); B;
    LOAD_ADDR(t1, g_pSkinScratch); B;
    r_t4 = LW(r_s2, 1020); B;
    r_t3 = LW(r_t1, 0); B;
    r_t4 = r_t4 + r_t8; B;
    SW(r_s2, 1020) = r_t4; B;
    SW(r_t2, 0) = r_t3; B;
    r_t4 = r_t8 << 3; B;
    r_t4 = r_t4 + r_t3; B;
    SW(r_t1, 0) = r_t4; B;
L13: B;
    r_t1 = r_t0 << 3;
    if (r_t0 == r_t8) goto L14; B;
    r_t1 = r_t1 + r_t7; B;
    ASM(GTE_INSNS("lwc2 $0, 0x0($t1)\n\tlwc2 $1, 0x4($t1)") : : "r"(r_t1)); B;
    NOP; B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTV0TR)); B;
    NOP; B;
    r_t9 = r_t0 << 3; B;
    r_t9 = r_t9 + r_t3; B;
    r_t0 = r_t0 + 1; B;
    ASM(GTE_INSNS("mfc2 $t4, $25\n\tmfc2 $t5, $26\n\tmfc2 $t6, $27") : "=r"(r_t4), "=r"(r_t5), "=r"(r_t6) :); B;
    SH(r_t9, 0) = r_t4; B;
    SH(r_t9, 2) = r_t5; B;
    SH(r_t9, 4) = r_t6;
    JUMP(L13); B;
L14: B;
    r_t0 = LW(r_s0, 16); B;
    NOP; B;
    MOVE(r_a0, r_t0);
    if (r_t0 == 0) goto L15; B;
    ASM(GTE_INSNS("jal " NAME(Skin_TransformBones) "\n\taddu $a1, $s3, $zero") : "=r"(r_a1), "=r"(r_ra) : "r"(r_s3) : "memory"); B;
L15: B;
    r_t0 = LW(r_s0, 12); B;
    NOP; B;
    MOVE(r_a0, r_t0);
    if (r_t0 == 0) goto L16; B;
    ASM(GTE_INSNS("jal " NAME(Skin_TransformBones) "\n\taddiu $a1, $sp, 0x20") : "=r"(r_a1), "=r"(r_ra) : "r"(r_sp) : "memory"); B;
L16: B;
    r_t0 = LW(r_a3, 148); B;
    r_t1 = r_s1 << 3; B;
    r_t1 = r_t1 + r_t0; B;
    r_t2 = 0x80000; B;
    r_t4 = r_s4 << 1; B;
    r_t4 = r_t4 + r_t2; B;
    r_t4 = (s32)r_t4 >> 20; B;
    SH(r_t1, 0) = r_t4; B;
    r_t5 = r_s5 << 1; B;
    r_t5 = r_t5 + r_t2; B;
    r_t5 = (s32)r_t5 >> 20; B;
    SH(r_t1, 2) = r_t5; B;
    r_t6 = r_s6 << 1; B;
    r_t6 = r_t6 + r_t2; B;
    r_t6 = (s32)r_t6 >> 20; B;
    SH(r_t1, 4) = r_t6; B;
L17:
    ASM(LBL(Skin_TransformBones, 17) ":"); B;
    r_ra = LW(r_sp, 0); B;
    r_s0 = LW(r_sp, 4); B;
    r_s1 = LW(r_sp, 8); B;
    r_s2 = LW(r_sp, 12); B;
    r_s3 = LW(r_sp, 16); B;
    r_s4 = LW(r_sp, 20); B;
    r_s5 = LW(r_sp, 24); B;
    r_s6 = LW(r_sp, 28); B;
    r_sp = r_sp + 64;
}

/* Matriz de rotación de un cuaternión (a0) en el MATRIX de a1, con el GTE para casi todos los productos (deja en él los componentes del
 * cuaternión, no la matriz: quien llama la carga después). Devuelve a1. */
void FN(Quat_ToMatrix)(void) {
    r_t0 = LW(r_a0, 0); B;
    r_t2 = LW(r_a0, 4); B;
    r_t1 = (s32)r_t0 >> 16; B;
    r_t0 = r_t0 << 16; B;
    r_t0 = (s32)r_t0 >> 16; B;
    r_t3 = (s32)r_t2 >> 16; B;
    r_t2 = r_t2 << 16; B;
    r_t2 = (s32)r_t2 >> 16; B;
    r_t6 = r_t3 << 16; B;
    r_t5 = r_t0 & 0xFFFF; B;
    r_t4 = r_t6 | r_t5; B;
    ASM(GTE_INSNS("ctc2 $t4, $0") : : "r"(r_t4)); B;
    r_t4 = r_t1 << 16; B;
    r_t5 = r_t2 & 0xFFFF; B;
    r_t4 = r_t4 | r_t5; B;
    ASM(GTE_INSNS("ctc2 $t4, $1\n\tctc2 $t4, $3") : : "r"(r_t4)); B;
    r_t4 = -r_t2; B;
    r_t4 = r_t4 & 0xFFFF; B;
    r_t4 = r_t4 | r_t6; B;
    ASM(GTE_INSNS("ctc2 $t4, $2") : : "r"(r_t4)); B;
    r_t4 = -r_t0; B;
    ASM(GTE_INSNS("ctc2 $t4, $4\n\taddu $t0, $t0, $t0\n\taddu $t6, $t3, $t3") : "=r"(r_t0), "=r"(r_t6) : "r"(r_t3), "r"(r_t4)); B;
    r_t4 = r_t6 << 16; B;
    r_t5 = r_t0 & 0xFFFF; B;
    r_t4 = r_t4 | r_t5; B;
    ASM(GTE_INSNS("mtc2 $t4, $0\n\tmtc2 $zero, $1\n\taddu $t1, $t1, $t1") : "=r"(r_t1) : "r"(r_t4)); B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTV0)); B;
    r_t4 = r_t1 & 0xFFFF; B;
    ASM(GTE_INSNS("mult $t3, $t3") : : "r"(r_t3)); B;
    NOP; B;
    NOP; B;
    NOP; B;
    NOP; B;
    ASM(GTE_INSNS("mfc2 $t9, $25\n\tmfc2 $v0, $26\n\tmfc2 $v1, $27\n\tmtc2 $t4, $0\n\tmtc2 $t6, $1") : "=r"(r_t9), "=r"(r_v0), "=r"(r_v1) : "r"(r_t4), "r"(r_t6)); B;
    r_t9 = r_t9 - 4096; B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTV0)); B;
    r_t1 = -r_t1; B;
    r_t1 = r_t1 << 16; B;
    SH(r_a1, 0) = r_t9; B;
    SH(r_a1, 6) = r_v0; B;
    SH(r_a1, 12) = r_v1; B;
    ASM(GTE_INSNS("mflo $t9") : "=r"(r_t9) :); B;
    NOP; B;
    ASM(GTE_INSNS("mfc2 $t6, $25\n\tmfc2 $t7, $26\n\tmfc2 $t8, $27\n\tmult $t2, $t2\n\tmtc2 $t1, $0\n\tmtc2 $t0, $1") : "=r"(r_t6), "=r"(r_t7), "=r"(r_t8) : "r"(r_t0), "r"(r_t1), "r"(r_t2)); B;
    r_t7 = r_t7 - 4096; B;
    r_t9 = (s32)r_t9 >> 12; B;
    ASM(GTE_INSNS(GTE_RTV0)); B;
    SH(r_a1, 2) = r_t6; B;
    SH(r_a1, 8) = r_t7; B;
    SH(r_a1, 14) = r_t8; B;
    ASM(GTE_INSNS("mflo $v0") : "=r"(r_v0) :); B;
    r_t9 = r_t9 << 1; B;
    r_v0 = (s32)r_v0 >> 12; B;
    r_v0 = r_v0 << 1; B;
    r_t5 = r_v0 + r_t9; B;
    r_t5 = r_t5 - 4096; B;
    ASM(GTE_INSNS("mfc2 $t3, $25\n\tmfc2 $t4, $26") : "=r"(r_t3), "=r"(r_t4) :); B;
    SH(r_a1, 4) = r_t3; B;
    SH(r_a1, 10) = r_t4; B;
    SH(r_a1, 16) = r_t5; B;
    MOVE(r_v0, r_a1);
}
ASM_PAD(1);

/* Enlaza un tramo de una tabla de ordenación en una entrada de otra: desde la entrada `a1` siguiendo la cadena hasta
 * llegar a `a2` (que no entra), los eslabones con 2 palabras o más se cuelgan de la entrada `a0` en orden y el último
 * apunta a lo que `a0` tenía detrás; los de menos de 2 palabras (las entradas vacías) se saltan. Si no hay ninguno, `a0`
 * no cambia. */
void FN(Ot_Splice)(void) {
    r_sp = r_sp - 8; B;
    SW(r_sp, 0) = r_a1; B;
    r_t3 = LW(r_a1, 0); B;
    r_t0 = 0xFF0000; B;
    r_t1 = 0xFF000000; B;
    ASM(GTE_INSNS("lui $t4, %%hi(D_80000000)") : "=r"(r_t4) :); B;
    r_t0 = r_t0 | 0xFFFF; B;
    r_t7 = r_a2 & r_t0; B;
L1: B;
    r_t8 = r_t3 & r_t0; B;
    r_v0 = r_t3 >> 24; B;
    r_v1 = r_v0 < 0x2U; B;
    if (r_v1 == 0) goto L3; B;
    r_a1 = r_t8 | r_t4;
    if (r_t8 == r_t7) goto L2; B;
    ASM(GTE_INSNS("lw $t3, %%lo(D_80000000)($a1)") : "=r"(r_t3) : "r"(r_a1)); B;
    NOP; B;
    NOP; B;
    NOP; B;
    JUMP(L1); B;
L2: B;
    r_a1 = LW(r_sp, 0); B;
    ASM(GTE_INSNS("jr $ra\n\taddiu $sp, $sp, 0x8") : "=r"(r_sp) : "r"(r_ra) : "memory"); B;
L3: B;
    r_t2 = LW(r_a0, 0); B;
    r_t9 = r_a1 & r_t0; B;
    NOP; B;
    NOP; B;
    NOP; B;
    NOP; B;
    SW(r_a0, 0) = r_t9; B;
L4: B;
    if (r_t8 == r_t7) goto L5; B;
    r_t6 = r_t8 | r_t4; B;
    ASM(GTE_INSNS("lw $t5, %%lo(D_80000000)($t6)") : "=r"(r_t5) : "r"(r_t6)); B;
    NOP; B;
    NOP; B;
    NOP; B;
    NOP; B;
    r_t8 = r_t5 & r_t0; B;
    r_v0 = r_t5 >> 24; B;
    r_v1 = r_v0 < 0x2U; B;
    if (r_v1 != 0) goto L4; B;
    r_t3 = r_t3 & r_t1; B;
    r_v0 = r_t6 & r_t0; B;
    r_t3 = r_t3 | r_v0; B;
    ASM(GTE_INSNS("sw $t3, %%lo(D_80000000)($a1)") : : "r"(r_a1), "r"(r_t3) : "memory"); B;
    MOVE(r_t3, r_t5); B;
    MOVE(r_a1, r_t6);
    JUMP(L4); B;
L5: B;
    r_t3 = r_t3 & r_t1; B;
    r_t2 = r_t2 & r_t0; B;
    r_t3 = r_t3 | r_t2; B;
    SW(r_a1, 0) = r_t3; B;
    r_a1 = LW(r_sp, 0); B;
    r_sp = r_sp + 8;
}

/* Comprobación de depuración de una tabla de ordenación, sin prólogo: recorre la cadena desde `a0` hasta `s0` (máscara
 * 0xFFFFFF en t0 y 0x80000000 en t4, que pone quien la llama, como en Ot_Splice) y para con `break` tras un printf si no hay
 * ningún eslabón («ERROR: No Primitive found in OT!») o si alguno vuelve a uno anterior («FATAL ERROR: 1st Prim was %X!!»,
 * sin argumento). Nadie la llama (ni por tabla). */
void FN(Ot_CheckLoop)(void) {
    r_t5 = r_s0 & r_t0; B;
    NOP; B;
    NOP; B;
    NOP; B;
    r_t3 = LW(r_a0, 0); B;
    NOP; B;
    NOP; B;
    NOP; B;
    r_t3 = r_t3 & r_t0; B;
    if (r_t3 == r_t5) goto L3; B;
L1: B;
    r_t6 = r_t3 | r_t4; B;
L2: B;
    r_t2 = LW(r_t6, 0); B;
    NOP; B;
    NOP; B;
    NOP; B;
    r_t2 = r_t2 & r_t0; B;
    if (r_t2 == r_t3) goto L4; B;
    r_t6 = r_t2 | r_t4;
    if (r_t2 != r_t5) goto L2; B;
    r_t6 = r_t3 | r_t4; B;
    r_t3 = LW(r_t6, 0); B;
    NOP; B;
    NOP; B;
    NOP; B;
    r_t3 = r_t3 & r_t0; B;
    if (r_t3 != r_t5) goto L1; B;
    r_s0 = LW(r_sp, 0); B;
    ASM(GTE_INSNS("jr $ra\n\taddiu $sp, $sp, 0x8") : "=r"(r_sp) : "r"(r_ra) : "memory"); B;
L3: B;
    LOAD_ADDR(a0, STR_LOOP1); B;
    ASM(GTE_INSNS("jal printf\n\tnop") : "=r"(r_ra) : : "memory"); B;
    ASM(GTE_INSNS("break 0")); B;
L4: B;
    LOAD_ADDR(a0, STR_LOOP2); B;
    ASM(GTE_INSNS("jal printf\n\tnop") : "=r"(r_ra) : : "memory"); B;
    ASM(GTE_INSNS("break 0"));
    /* El original no acaba en el epílogo de gcc: va a una sección que el enlazador descarta. */
    ASM(LBL(Ot_CheckLoop, end) ":\n\t.pushsection .gcc_epilogue, \"ax\"");
}
__asm__(".popsection\n\t.size " NAME(Ot_CheckLoop) ", " LBL(Ot_CheckLoop, end) " - " NAME(Ot_CheckLoop));
