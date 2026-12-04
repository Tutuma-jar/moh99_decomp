#include "slus.h"

/* Dibujo de los compartimentos y de las mallas con huesos, escrito a mano en asm con su propio convenio de registros
 * (research S6). El C usa cada registro como variable global de registro (gcc 2.7.2 no los asigna a nada más), una
 * sentencia por instrucción y barreras `B` para que el planificador no las reordene (research S16): es la transliteración
 * del asm, no C legible. Sin otras funciones C en la unidad, estas declaraciones no generan código.
 * Las rutinas están dos veces, para LEVEL y para LEVEL2P (con `2P` detrás del nombre), y solo se distinguen en la
 * dirección de los datos del overlay que leen: comp_draw.h y skin_asm.h se incluyen una vez por ejecutable. */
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

#define NOP ASM(".set noreorder\n\tnop\n\t.set reorder")
#define LW(b, o) (*(u32 *)((b) + (o)))
#define LH(b, o) (*(s16 *)((b) + (o)))
#define LHU(b, o) (*(u16 *)((b) + (o)))
#define LB(b, o) (*(s8 *)((b) + (o)))
#define LBU(b, o) (*(u8 *)((b) + (o)))
#define SW(b, o) (*(u32 *)((b) + (o)))
#define SH(b, o) (*(u16 *)((b) + (o)))
#define SB(b, o) (*(u8 *)((b) + (o)))

#define ASM __asm__ __volatile__
#define B ASM(".set noreorder\n\t.set reorder")
/* b l */
#define JUMP(l) if (r_zero == 0) goto l
#define SCRATCHPAD 0x1F800000
/* move y li en la forma que usa el asm */
#define MOVE(d, s) d = s + r_zero
#define LI(d, n) d = r_zero | (n)
/* la r, sym / lw r, sym: sin planificar */
#define LOAD_ADDR(r, sym) \
    ASM(GTE_INSNS("lui $" #r ", %%hi(" sym ")\n\taddiu $" #r ", $" #r ", %%lo(" sym ")") : "=r"(r_##r) :)
#define LOAD_WORD(r, sym) \
    ASM(GTE_INSNS("lui $" #r ", %%hi(" sym ")\n\tlw $" #r ", %%lo(" sym ")($" #r ")") : "=r"(r_##r) :)
/* jal f; nop */
#define CALL(f) ASM(GTE_INSNS("jal " NAME(f) "\n\tnop") : "=r"(r_ra) : : "memory")
/* Nombre de una rutina del fichero incluido, en C y dentro de un asm, y etiqueta de ensamblador suya */
#define CAT(a, b) a##b
#define CAT_(a, b) CAT(a, b)
#define FN(f) CAT_(f, SUFFIX)
#define STR(s) #s
#define STR_(s) STR(s)
#define NAME(f) STR_(FN(f))
#define LBL(f, n) ".L" NAME(f) "_" #n
#define IN_TEXT __attribute__((section(".text")))
/* Las etiquetas `caseN` que comp_draw.h pone en Tri_Subdivide y Tri_SubdivideMulti, vistas desde C para su tabla. */
#define SUBDIVIDE_CASE(n) extern const char FN(CAT_(Tri_SubdivideCase, n))[] __asm__(LBL(Tri_Subdivide, case##n))
#define SUBDIVIDE_CASES \
    SUBDIVIDE_CASE(1); SUBDIVIDE_CASE(2); SUBDIVIDE_CASE(4); SUBDIVIDE_CASE(5); SUBDIVIDE_CASE(6); SUBDIVIDE_CASE(7)

/* Color y código de una primitiva, y coordenadas de textura con su CLUT (vértice 0) o su página (vértice 1). */
typedef union PrimRgb {
    u32 w;
    struct {
        u8 r, g, b, code;
    } b;
} PrimRgb;
typedef union PrimTex {
    u32 w;
    struct {
        u16 uv;
        u16 attr;
    } h;
} PrimTex;
/* La primitiva que se escribe (POLY_GT3, 40 bytes). */
typedef struct CompPrim {
    u32 tag; /* 0x0 */
    struct {
        PrimRgb rgb;
        u32 xy;
        PrimTex tex;
    } v[3]; /* 0x4 */
} CompPrim;
/* Un triángulo de un nodo del compartimento (16 bytes). */
typedef struct CompPoly {
    u32 v01; /* 0x0: índices de los vértices 0 y 1 */
    u16 v2; /* 0x4 */
    u16 clut; /* 0x6 */
    u32 uv01; /* 0x8 */
    u32 tpageUv2; /* 0xC: página (12 bits), 0x4000 semitransparente y uv del vértice 2 */
} CompPoly;
/* Un triángulo de Tri_Subdivide (60 bytes). */
typedef struct SubTri {
    struct {
        s16 x, y, z;
        u16 sz; /* profundidad ya proyectada */
    } v[3]; /* 0x0 */
    u32 sxy[3]; /* 0x18: posición en pantalla */
    PrimTex tex[3]; /* 0x24 */
    PrimRgb rgb[3]; /* 0x30 */
} SubTri;
/* La memoria rápida de la consola mientras se dibuja un compartimento. */
typedef struct DrawScratch {
    SubTri *next; /* 0x0: hueco libre de `stack` */
    u32 *ot; /* 0x4 */
    u32 pad8; /* 0x8: ni el asm ni el C lo usan */
    u32 numPrims; /* 0xC: los de Tri_Emit */
    u32 nearZ; /* 0x10: se parten los triángulos con algún vértice de SZ menor que nearZ × 4 (g_TspNearZ) */
    SubTri tri; /* 0x14: el triángulo que se va a partir */
    SubTri stack[13]; /* 0x50: triángulos de los niveles de Tri_Subdivide y, encima, su pila */
    u8 pad35C[0x390 - 0x35C];
    struct {
        s16 x, y, z;
    } lightPos, lightMin, lightMax; /* 0x390: la luz dinámica y su caja */
    u16 pad3A2;
    u32 tspNearZ; /* 0x3A4: g_TspNearZ */
    u32 otz; /* 0x3A8: profundidad del triángulo */
    u32 saveA1, saveA2, saveA3; /* 0x3AC */
    u16 polysDrawn; /* 0x3B8: triángulos que pasan CompTri_Project */
    u16 polysTotal; /* 0x3BA: triángulos de los nodos recorridos */
    u32 pad3BC; /* 0x3BC: ni el asm ni el C lo usan */
    u16 nextV[3]; /* 0x3C0: vértices del triángulo siguiente */
    u16 curV[3]; /* 0x3C6: y los del que se dibuja */
    u16 screenW, screenH; /* 0x3CC */
    u32 saved[11]; /* 0x3D0: registros de quien llama */
    u32 sp; /* 0x3FC */
} DrawScratch;
#define SCR(r) ((DrawScratch *) (r))
#define SUB(r) ((SubTri *) (r))
#define PRIM(r) ((CompPrim *) (r))
#define POLY(r) ((CompPoly *) (r))
/* Campos de los datos de los overlays */
#define SCENE_FOG_DIST    204  /* Scene.fogDist */
#define SCENE_ANIM_COLORS 216  /* Scene.animColors, con animColorTab detrás */
#define CTX_SCREEN_W      8712 /* DrawCtx */
#define CTX_SCREEN_H      8716
/* Órdenes del GTE */
#define GTE_RTPS    "cop2 0x0180001"
#define GTE_RTPT    "cop2 0x0280030"
#define GTE_NCLIP   "cop2 0x1400006"
#define GTE_DPCS    "cop2 0x0780010"
#define GTE_SQR0    "cop2 0x0A00428"
#define GTE_RTV0    "cop2 0x0486012" /* MVMVA: rotación por V0 */
#define GTE_RTV0TR  "cop2 0x0480012" /* y más la traslación */
#define GTE_RTIR    "cop2 0x049E012" /* rotación por IR */
#define GTE_RTIR_SF0 "cop2 0x041E012"

/* Datos de los overlays. En config/symbols.txt no pueden llevar nombre: también lo leen LEVEL y LEVEL2P, y un nombre del
 * SLUS en una dirección de un overlay saldría en el otro (AP2). Aquí se dan como cadena, para el asm. */

#define g_DrawCtx        OVL("D_8009A620", "D_8009696C")
#define g_DynLight       OVL("D_800AA188", "D_800A94CC")
#define g_DynLightOn     OVL("D_800AA160", "D_800A94A8")
#define g_VisNodes       OVL("D_800AA1A0", "D_800A94E4")
#define g_TspNearZ       OVL("D_800AA168", "D_800A94B0")
#define g_SkinNumJoints  OVL("D_8009EAB4", "D_8009B4F4")
#define g_pSkinScratch   OVL("D_8009EABC", "D_8009B4FC")
#define g_pScene         OVL("D_8009CC64", "D_80098FB0")
#define g_pDynLightObj   OVL("D_8009D650", "D_80099438")
#define g_NumVisNodes    OVL("D_800AA19C", "D_800A94E0")
#define g_TspSubdiv      OVL("D_800AA164", "D_800A94AC")
#define g_SkinNumLists   OVL("D_8009EAB8", "D_8009B4F8")
#define g_TspUnused2     OVL("D_800AB140", "D_800AA484")
#define g_pDrawCamera    "D_80099428" /* solo LEVEL2P */
/* Cadenas de Ot_CheckLoop, en los overlays */
#define STR_LOOP1        OVL("D_8009E880", "D_8009AB90")
#define STR_LOOP2        OVL("D_8009E8B0", "D_8009ABC0")
/* Datos de las propias rutinas, en .text */
#define s_BoxOverlap     OVL("Comp_BoxOverlapResult", "Comp_BoxOverlapResult2P")
#define s_SubdivideJumps OVL("jtbl_80011B28", "jtbl_80013670")

/* LEVEL */
#define SUFFIX
#define OVL(level, level2p) level
#include "comp_draw.h"

/* Resultado de Comp_BoxOverlap con la luz del nodo que se dibuja */
const u32 Comp_BoxOverlapResult[] IN_TEXT = { 0 };
/* Entrada 0 de la tabla de saltos de Tri_Subdivide (el índice 0 no se usa); las 1–7 siguen. */
const u32 jtbl_80011B28[] IN_TEXT = { 0 };

/* Tabla de saltos de Tri_Subdivide metida en `.text` (research S6, S16): cada caso por su etiqueta de comp_draw.h, no por
 * su dirección (research BV3). El 3 es la entrada de Tri_SubdivideMulti. */
SUBDIVIDE_CASES;
const u32 Tri_SubdivideJumps[] IN_TEXT = {
    (u32) Tri_SubdivideCase1, (u32) Tri_SubdivideCase2, (u32) Tri_SubdivideMulti, (u32) Tri_SubdivideCase4,
    (u32) Tri_SubdivideCase5, (u32) Tri_SubdivideCase6, (u32) Tri_SubdivideCase7,
};

/* LEVEL2P */
#undef SUFFIX
#undef OVL
#define SUFFIX 2P
#define OVL(level, level2p) level2p
#include "comp_draw.h"

const u32 Comp_BoxOverlapResult2P[] IN_TEXT = { 0 };
/* Entrada 0 (sin uso) de la tabla de saltos de Tri_Subdivide2P. */
const u32 jtbl_80013670[] IN_TEXT = { 0 };

/* Tabla de saltos de Tri_Subdivide2P metida en `.text`, seguida de `jr ra; nop` (research S6, S16). */
SUBDIVIDE_CASES;
const u32 Tri_SubdivideJumps2P[] IN_TEXT = {
    (u32) Tri_SubdivideCase12P, (u32) Tri_SubdivideCase22P, (u32) Tri_SubdivideMulti2P, (u32) Tri_SubdivideCase42P,
    (u32) Tri_SubdivideCase52P, (u32) Tri_SubdivideCase62P, (u32) Tri_SubdivideCase72P,
    0x03E00008, 0x00000000,
};

/* Versión en asm de Compartment_CullTree de LEVEL2P (`a0`, la raíz): recorre el árbol con su pila, prueba la caja de cada
 * nodo contra los planos de la vista de g_pDrawCamera proyectando con RTPS la esquina de la caja que cada plano elige (con
 * la distancia de proyección a 400 mientras tanto) y apunta las hojas en g_VisNodes; sin máscaras de visibilidad, como el
 * C de LEVEL2P. Es la que corre siempre: g_TspCullAsm vale 1 en los datos y nadie lo cambia. */
void Compartment_CullTreeAsm(void) {
    r_sp = r_sp - 400; B;
    LOAD_WORD(v0, g_pDrawCamera); B;
    SW(r_sp, 340) = r_s0; B;
    SW(r_sp, 344) = r_s1; B;
    SW(r_sp, 348) = r_s2; B;
    SW(r_sp, 352) = r_s3; B;
    r_v0 = LW(r_v0, 904); B;
    SW(r_sp, 356) = r_s4; B;
    SW(r_sp, 360) = r_s5; B;
    SW(r_sp, 364) = r_s6; B;
    SW(r_sp, 368) = r_s7; B;
    r_v0 = LW(r_v0, 200); B;
    SW(r_sp, 372) = r_ra; B;
    SW(r_sp, 380) = r_fp; B;
    SW(r_sp, 4) = r_a0; B;
    r_a0 = r_sp + 4; B;
    r_v1 = r_v0 + 68; B;
    r_s0 = LW(r_v1, 96); B;
    r_s1 = LW(r_v1, 100); B;
    r_s2 = LW(r_v1, 104); B;
    r_s3 = LW(r_v1, 68); B;
    r_s4 = LW(r_v1, 72); B;
    r_s5 = LW(r_v1, 76); B;
    r_t0 = LW(r_v1, 40); B;
    r_t1 = LW(r_v1, 44); B;
    r_t2 = LW(r_v1, 48); B;
    r_t3 = LW(r_v1, 152); B;
    r_t4 = LW(r_v1, 156); B;
    r_t5 = LW(r_v1, 160); B;
    r_s6 = LW(r_v1, 124); B;
    r_s7 = LW(r_v1, 128); B;
    r_fp = LW(r_v1, 132); B;
    SW(r_sp, 300) = r_s6; B;
    SW(r_sp, 304) = r_s7; B;
    SW(r_sp, 308) = r_fp; B;
    r_s6 = LW(r_v1, 12); B;
    r_s7 = LW(r_v1, 16); B;
    r_fp = LW(r_v1, 20); B;
    SW(r_sp, 312) = r_s6; B;
    SW(r_sp, 316) = r_s7; B;
    SW(r_sp, 320) = r_fp; B;
    LOAD_ADDR(v1, g_DrawCtx); B;
    r_t8 = LW(r_v0, 64); B;
    r_t6 = LW(r_v1, 8716); B;
    r_t7 = LW(r_v1, 8712); B;
    r_t8 = (s32)r_t8 >> 2; B;
    SW(r_sp, 200) = r_t6; B;
    SW(r_sp, 204) = r_t7; B;
    SW(r_sp, 208) = r_t8; B;
    r_t8 = r_zero + 400; B;
    ASM(GTE_INSNS("ctc2 $t8, $26\n\tlui $a2, %%hi(" g_VisNodes ")\n\taddiu $a2, $a2, %%lo(" g_VisNodes ")") : "=r"(r_a2) : "r"(r_t8)); B;
    r_a1 = r_zero; B;
L1:
    ASM(LBL(Compartment_CullTreeAsm, 1) ":"); B;
    if ((s32)r_a1 < 0) goto L31; B;
    r_v0 = LW(r_a0, 0); B;
    r_a1 = r_a1 - 1; B;
    r_t6 = LH(r_v0, 0); B;
    r_t7 = LH(r_v0, 2); B;
    r_a0 = r_a0 - 4; B;
    r_t8 = LH(r_v0, 4); B;
    r_s6 = LH(r_v0, 6); B;
    r_s7 = LH(r_v0, 8); B;
    r_fp = LH(r_v0, 10); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_s2 < 0) goto L2; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L2: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_s1 < 0) goto L3; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L3: B;
    ASM(GTE_INSNS("bltz $s0, " LBL(Compartment_CullTreeAsm, 4) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_s0) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 5) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L4:
    ASM(LBL(Compartment_CullTreeAsm, 4) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L5:
    ASM(LBL(Compartment_CullTreeAsm, 5) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0") : : "r"(r_t9)); B;
    NOP; B;
    NOP; B;
    ASM(GTE_INSNS(GTE_RTPS)); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_s5 < 0) goto L6; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L6: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_s4 < 0) goto L7; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L7: B;
    ASM(GTE_INSNS("bltz $s3, " LBL(Compartment_CullTreeAsm, 8) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_s3) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 9) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L8:
    ASM(LBL(Compartment_CullTreeAsm, 8) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L9:
    ASM(LBL(Compartment_CullTreeAsm, 9) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0") : : "r"(r_t9)); B;
    SW(r_sp, 220) = r_s0; B;
    SW(r_sp, 224) = r_s1; B;
    SW(r_sp, 228) = r_s2; B;
    ASM(GTE_INSNS("mfc2 $a3, $14\n\tcop2 0x0180001") : "=r"(r_a3) :); B;
    r_a3 = (s32)r_a3 >> 16; B;
    ASM(GTE_INSNS("bltz $a3, " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : : "r"(r_a3) : "memory"); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_t2 < 0) goto L10; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L10: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_t1 < 0) goto L11; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L11: B;
    ASM(GTE_INSNS("bltz $t0, " LBL(Compartment_CullTreeAsm, 12) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_t0) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 13) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L12:
    ASM(LBL(Compartment_CullTreeAsm, 12) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L13:
    ASM(LBL(Compartment_CullTreeAsm, 13) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0") : : "r"(r_t9)); B;
    r_ra = LW(r_sp, 204); B;
    ASM(GTE_INSNS("mfc2 $a3, $14\n\tcop2 0x0180001") : "=r"(r_a3) :); B;
    r_a3 = r_a3 << 16; B;
    r_a3 = (s32)r_a3 >> 16; B;
    ASM(GTE_INSNS("sub $a3, $a3, $ra") : "=r"(r_a3) : "r"(r_ra)); B;
    ASM(GTE_INSNS("bgtz $a3, " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : : "r"(r_a3) : "memory"); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_t5 < 0) goto L14; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L14: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_t4 < 0) goto L15; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L15: B;
    ASM(GTE_INSNS("bltz $t3, " LBL(Compartment_CullTreeAsm, 16) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_t3) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 17) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L16:
    ASM(LBL(Compartment_CullTreeAsm, 16) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L17:
    ASM(LBL(Compartment_CullTreeAsm, 17) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0") : : "r"(r_t9)); B;
    NOP; B;
    ASM(GTE_INSNS("mfc2 $a3, $14\n\tcop2 0x0180001") : "=r"(r_a3) :); B;
    r_a3 = r_a3 << 16; B;
    ASM(GTE_INSNS("bltz $a3, " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : : "r"(r_a3) : "memory"); B;
    r_s2 = LW(r_sp, 308); B;
    r_s1 = LW(r_sp, 304); B;
    r_s0 = LW(r_sp, 300); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_s2 < 0) goto L18; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L18: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_s1 < 0) goto L19; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L19: B;
    ASM(GTE_INSNS("bltz $s0, " LBL(Compartment_CullTreeAsm, 20) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_s0) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 21) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L20:
    ASM(LBL(Compartment_CullTreeAsm, 20) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L21:
    ASM(LBL(Compartment_CullTreeAsm, 21) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0\n\tcfc2 $a3, $31\n\tmfc2 $ra, $27\n\tcop2 0x0180001") : "=r"(r_a3), "=r"(r_ra) : "r"(r_t9)); B;
    r_s0 = 0x400000; B;
    r_a3 = r_a3 & r_s0; B;
    ASM(GTE_INSNS("bnez $a3, " LBL(Compartment_CullTreeAsm, 26) "\n\tlw $s2, 0x140($sp)") : "=r"(r_s2) : "r"(r_a3), "r"(r_sp) : "memory"); B;
    r_a3 = LW(r_sp, 208); B;
    r_ra = r_ra << 16; B;
    r_ra = (s32)r_ra >> 2; B;
    ASM(GTE_INSNS("sub $a3, $ra, $a3") : "=r"(r_a3) : "r"(r_ra)); B;
    ASM(GTE_INSNS("bgtz $a3, " LBL(Compartment_CullTreeAsm, 26) "\n\tlw $s1, 0x13C($sp)") : "=r"(r_s1) : "r"(r_a3), "r"(r_sp) : "memory"); B;
    r_s0 = LW(r_sp, 312); B;
    MOVE(r_k1, r_t8);
    if ((s32)r_s2 < 0) goto L22; B;
    ASM(GTE_INSNS("j 1f\n\taddu $k1, $fp, $zero\n\t1:") : "=r"(r_k1) : "r"(r_fp) : "memory"); B;
L22: B;
    r_t9 = r_t7 << 16;
    if ((s32)r_s1 < 0) goto L23; B;
    ASM(GTE_INSNS("j 1f\n\tsll $t9, $s7, 16\n\t1:") : "=r"(r_t9) : "r"(r_s7) : "memory"); B;
L23: B;
    ASM(GTE_INSNS("bltz $s0, " LBL(Compartment_CullTreeAsm, 24) "\n\tmtc2 $k1, $1") : : "r"(r_k1), "r"(r_s0) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 25) "\n\tadd $t9, $t9, $s6") : "=r"(r_t9) : "r"(r_s6) : "memory"); B;
L24:
    ASM(LBL(Compartment_CullTreeAsm, 24) ":"); B;
    ASM(GTE_INSNS("add $t9, $t9, $t6") : "=r"(r_t9) : "r"(r_t6)); B;
L25:
    ASM(LBL(Compartment_CullTreeAsm, 25) ":"); B;
    ASM(GTE_INSNS("mtc2 $t9, $0\n\tmfc2 $a3, $14") : "=r"(r_a3) : "r"(r_t9)); B;
    r_s0 = LW(r_sp, 220); B;
    ASM(GTE_INSNS(GTE_RTPS)); B;
    r_ra = LW(r_sp, 200); B;
    r_a3 = (s32)r_a3 >> 16; B;
    ASM(GTE_INSNS("sub $a3, $a3, $ra") : "=r"(r_a3) : "r"(r_ra)); B;
    ASM(GTE_INSNS("bgtz $a3, " LBL(Compartment_CullTreeAsm, 26) "\n\tnop") : : "r"(r_a3) : "memory"); B;
    r_s1 = LW(r_sp, 224); B;
    r_s2 = LW(r_sp, 228); B;
    r_ra = 0x40000; B;
    ASM(GTE_INSNS("cfc2 $a3, $31") : "=r"(r_a3) :); B;
    NOP; B;
    r_a3 = r_a3 & r_ra; B;
    ASM(GTE_INSNS("bnez $a3, " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : : "r"(r_a3) : "memory"); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 27) "\n\tnop") : :  : "memory"); B;
L26:
    ASM(LBL(Compartment_CullTreeAsm, 26) ":"); B;
    r_s0 = LW(r_sp, 220); B;
    r_s1 = LW(r_sp, 224); B;
    r_s2 = LW(r_sp, 228); B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : :  : "memory"); B;
L27:
    ASM(LBL(Compartment_CullTreeAsm, 27) ":"); B;
    r_a3 = LW(r_v0, 12); B;
    NOP; B;
    if ((s32)r_a3 <= 0) goto L28; B;
    SW(r_a2, 0) = r_v0; B;
    r_a2 = r_a2 + 4; B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : :  : "memory"); B;
L28: B;
    r_t8 = LW(r_v0, 24); B;
    NOP; B;
    if (r_t8 == 0) goto L29; B;
    r_a1 = r_a1 + 1; B;
    r_a0 = r_a0 + 4; B;
    SW(r_a0, 0) = r_t8; B;
L29: B;
    r_t8 = LW(r_v0, 32); B;
    NOP; B;
    if (r_t8 == 0) goto L30; B;
    r_a1 = r_a1 + 1; B;
    r_a0 = r_a0 + 4; B;
    SW(r_a0, 0) = r_t8; B;
L30: B;
    r_t8 = LW(r_v0, 28); B;
    NOP; B;
    ASM(GTE_INSNS("beqz $t8, " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : : "r"(r_t8) : "memory"); B;
    r_a1 = r_a1 + 1; B;
    r_a0 = r_a0 + 4; B;
    SW(r_a0, 0) = r_t8; B;
    ASM(GTE_INSNS("j " LBL(Compartment_CullTreeAsm, 1) "\n\tnop") : :  : "memory"); B;
L31: B;
    LOAD_ADDR(v0, g_DrawCtx); B;
    r_t8 = LW(r_v0, 8); B;
    NOP; B;
    ASM(GTE_INSNS("ctc2 $t8, $26\n\tlui $a1, %%hi(" g_VisNodes ")\n\taddiu $a1, $a1, %%lo(" g_VisNodes ")\n\tsub $a2, $a2, $a1") : "=r"(r_a1), "=r"(r_a2) : "r"(r_t8)); B;
    r_a2 = r_a2 >> 2; B;
    LOAD_ADDR(a1, g_NumVisNodes); B;
    SW(r_a1, 0) = r_a2; B;
    LOAD_ADDR(a1, g_TspUnused2); B;
    SW(r_a1, 0) = r_zero; B;
    r_s0 = LW(r_sp, 340); B;
    r_s1 = LW(r_sp, 344); B;
    r_s2 = LW(r_sp, 348); B;
    r_s3 = LW(r_sp, 352); B;
    r_s4 = LW(r_sp, 356); B;
    r_s5 = LW(r_sp, 360); B;
    r_s6 = LW(r_sp, 364); B;
    r_s7 = LW(r_sp, 368); B;
    r_ra = LW(r_sp, 372); B;
    r_fp = LW(r_sp, 380); B;
    r_a0 = LW(r_sp, 4); B;
    r_sp = r_sp + 400;
}

/* LEVEL */
#undef SUFFIX
#undef OVL
#define SUFFIX
#define OVL(level, level2p) level
#include "skin_asm.h"

/* LEVEL2P */
#undef SUFFIX
#undef OVL
#define SUFFIX 2P
#define OVL(level, level2p) level2p
#include "skin_asm.h"
