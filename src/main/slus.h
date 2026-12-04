#ifndef SLUS_H
#define SLUS_H

#include "common.h"

/* Acceso a un campo aún sin estructura (salida de m2c): se sustituye al tipar el objeto. */
#define FIELD(ptr, type, off) (*(type *)((u8 *)(ptr) + (off)))
#define FIELDP(ptr, ptype, off) (*(ptype)((u8 *)(ptr) + (off)))  /* ptype: tipo puntero completo (punteros a función) */

/* Estructuras del SLUS (research N5): bloques de registros de hardware y tablas internas de las
 * bibliotecas. Campos sin nombre (M3) salvo los que ya lo tenían (`SioRegs`, `SioCtx`). */

/* 0x1F801070: estado y máscara de interrupciones (`rcnt_irq`, `_padIrqRegs`). */
typedef struct IrqRegs {
    s32 stat; /* 0x0: I_STAT: interrupciones pendientes (se reconocen escribiendo 0 en su bit) */
    s32 mask; /* 0x4: I_MASK: interrupciones habilitadas (bit 0 VBlank, 4–6 contadores, 7 SIO/mando) */
} IrqRegs;

/* 0x1F801100 + n * 0x10: contador raíz n (`rcnt_regs`). */
typedef struct RCntRegs {
    u8 pad0[0x4]; /* 0x0: valor actual */
    s16 mode; /* 0x4: modo (origen del reloj, reinicio al llegar al objetivo, interrupción) */
    u8 pad6[0x2];
    s16 target; /* 0x8: objetivo */
    u8 padA[0x6];
} RCntRegs;

/* 0x1F801C00: SPU (`_spu_RXX`, `CD_spu`); 24 voces de 0x10 y los registros generales. */
typedef struct SpuVoiceRegs {
    u8 pad0[0xC];
    u16 adsrVol; /* 0xC: volumen actual de la envolvente ADSR (0: la voz está callada) */
    u8 padE[0x2];
} SpuVoiceRegs;
typedef struct SpuRegs {
    SpuVoiceRegs voice[24]; /* 0x0 */
    s16 mainVolL; /* 0x180: volumen general izquierdo */
    s16 mainVolR; /* 0x182: volumen general derecho */
    u8 pad184[0x22];
    u16 transferAddr; /* 0x1A6: dirección de la transferencia en la RAM del SPU, en unidades de 8 bytes */
    u8 pad1A8[0x2];
    u16 ctrl; /* 0x1AA: SPUCNT (0xC001: SPU activa, sin silencio, entrada del CD activa) */
    u8 pad1AC[0x4];
    s16 cdVolL; /* 0x1B0: volumen del audio del CD, izquierdo */
    s16 cdVolR; /* 0x1B2: volumen del audio del CD, derecho */
    u8 pad1B4[0x4];
    u16 curVolL; /* 0x1B8: volumen general actual, izquierdo */
    u16 curVolR; /* 0x1BA: volumen general actual, derecho */
} SpuRegs;

/* libgpu, sys.c: la tabla del controlador de GPU (`gpu_driver`), a la que apunta `gpu_ftbl`. Las funciones
 * públicas (LoadImage, DrawOTag, PutDrawEnv...) llaman al controlador por aquí. Los nombres son los de las
 * funciones estáticas de sys.c a las que apunta cada entrada (research AC1). */
typedef struct GpuTable {
    const char *ver; /* 0x0: cadena de versión de sys.c */
    void *addque; /* 0x4: `_addque` */
    s32 (*addque2)(); /* 0x8: `_addque2`: encola una función del controlador con sus argumentos */
    s32 clr; /* 0xC: `_clr` (ClearImage); se pasa como dato a `addque2` */
    s32 (*ctl)(s32); /* 0x10: `_ctl`: escribe una orden de control en GP1 */
    void *cwb; /* 0x14: `_cwb` */
    s32 cwc; /* 0x18: `_cwc` (DrawOTag) */
    void *drs; /* 0x1C: `_drs` (StoreImage) */
    s32 dws; /* 0x20: `_dws` (LoadImage) */
    void *exeque; /* 0x24: `_exeque` */
    void *getctl; /* 0x28: `_getctl` */
    void (*otc)(u32 *, s32); /* 0x2C: `_otc` (ClearOTag por DMA) */
    void *param; /* 0x30: `_param` */
    s32 (*reset)(s32); /* 0x34: `_reset` */
    void *status; /* 0x38: `_status` */
    s32 (*sync)(s32); /* 0x3C: `_sync` (DrawSync) */
} GpuTable;

/* Los cuatro bytes que `CD_vol` escribe en los registros del CD: el `CdlATV` de libcd (mezcla del audio del CD). */
typedef struct CdVol {
    u8 val0; /* 0x0: CD izquierdo -> SPU izquierdo */
    u8 val1; /* 0x1: CD izquierdo -> SPU derecho */
    u8 val2; /* 0x2: CD derecho -> SPU derecho */
    u8 val3; /* 0x3: CD derecho -> SPU izquierdo */
} CdVol;

/* Registros del SIO (0x1F801040, `_padSioRegs`) y contexto de un puerto de mando de libpad (`_padInfoDir`, 0xF0 bytes):
 * la orden del intercambio siguiente, los búferes de recepción y envío, y lo que se ha averiguado del mando con las
 * consultas 0x45–0x4C (modos, actuadores y combinaciones). */
typedef struct {
    u8 data;
    u8 pad1[3];
    u16 stat;
    u16 pad6;
    u16 mode;
    u16 ctrl;
    u16 padC;
    u16 baud;
} SioRegs;
typedef struct {
    u16 *modes; /* 0x0: identificadores de los modos del mando (modeCount) */
    u8 *acts; /* 0x4: información de los actuadores (actCount, 5 bytes cada uno) */
    u8 *combs; /* 0x8: combinaciones de actuadores (combCount, 8 bytes cada una: nº de actuadores y, en +4, puntero a su lista) */
    s32 subCtx; /* 0xC: los cuatro contextos de los mandos de un multitap (0xF0 cada uno) */
    u8 pad10[0x14];
    s8 cmdParam; /* 0x24: byte de parámetro de la orden, al que apunta cmdArgs */
    u8 pad25[0x7];
    void *cmdArgs; /* 0x2C: bytes que se mandan detrás de la orden (0: ninguno) */
    u8 pad30[0x6];
    s8 cmdArgLen; /* 0x36: nº de bytes de cmdArgs */
    u8 cmd; /* 0x37: orden del intercambio siguiente (0: 0x42, leer el mando; 0x43 configuración, 0x45 modelo, 0x46 actuadores, 0x47 combinaciones, 0x4C modos) */
    u8 pad38[0x4];
    u8 *rx; /* 0x3C: búfer de lo recibido; rx[0] es el byte de tipo; si es 0x8x (multitap), desde el byte 9 _padSioRW y _padSioRW2 usan un divisor de 0x22 en vez de 0x88
                  (_padSioRW2 también en el primer byte si lo recibido es 0x8x) */
    u8 *tx; /* 0x40: búfer de lo que se manda */
    u8 n; /* 0x44: bytes guardados en rx en el intercambio en curso (0xFF al empezar) */
    u8 cnt; /* 0x45: bytes intercambiados en el intercambio en curso */
    u8 infoStep; /* 0x46: consulta de un mando en curso (2 modelo, 3 modos, 4 combinaciones; 1, 0xFE y 0xFF durante la de actuadores) */
    u8 infoIdx; /* 0x47: índice del elemento que se consulta (modo, actuador o combinación) */
    u8 combLeft; /* 0x48: en el paso 4, actuadores de la combinación en curso que faltan por leer (0: se pide la siguiente, 0x47; si no, 0x4B) */
    u8 state; /* 0x49: estado del mando, el que devuelve PadGetState (6: estable, la consulta ha terminado) */
    u8 pad4A[0x99];
    u8 modeCount; /* 0xE3: nº de modos del mando (respuesta de 0x45) */
    u8 modeIdx; /* 0xE4: modo que se consulta con 0x4C */
    u8 padE5[0x3];
    u8 kind; /* 0xE8: con 8, _padInitSioMode y _padSioRW2 esperan menos; ninguna función de C lo escribe */
    u8 actCount; /* 0xE9: nº de actuadores (5 bytes de información cada uno) */
    u8 combCount; /* 0xEA: nº de combinaciones de actuadores */
    u8 unusedEB; /* 0xEB: _padRecvAtLoadAct lo pone a 0 al leer un elemento; nadie lo lee (ni el C ni el asm del SDK) */
    u16 combSize; /* 0xEC: bytes de las combinaciones de actuadores leídas */
    u16 check; /* 0xEE: lo leído en la consulta en curso, que se repite hasta que sale igual (0: coincide) */
} SioCtx;

#endif /* SLUS_H */
