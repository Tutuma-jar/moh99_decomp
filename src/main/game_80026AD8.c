#include "slus.h"

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 printf();
s32 VSync(s32);
s32 ResetCallback();
s32 InterruptCallback(s32, s32 *);
s32 CheckCallback();
s32 puts(void *);
s32 getintr(void);
s32 CD_sync(s32 mode, u8 *result);
s32 CD_cw(u8 com, u8 *param, u8 *result, s32 async);
void CD_flush(void);
void CD_callback(void);

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
extern void (*CD_cbsync)();
extern void (*CD_cbready)();
extern s32 CD_debug;
extern s32 CD_status;
extern s32 CD_status1;
extern s32 CD_nopen;
extern u8 CD_pos[];
extern s8 CD_mode;
extern u8 CD_com;
extern char *CD_comstr[];
extern char *CD_intstr[];
extern s32 CD_comResultTwice[];
/* Por orden de CD. */
typedef struct {
    s32 ready[64]; /* da datos listos */
    s32 num[64]; /* cuántos parámetros lleva */
} CdComParams;
extern CdComParams CD_comParams;
extern s32 CD_comNoAck[];
extern s32 CD_test_parmnum;
extern volatile u8 *CD_reg0;
extern volatile u8 *CD_reg3;
extern s32 *CD_comdelay;
extern volatile u8 *CD_reg1;
extern volatile u8 *CD_reg2;
extern void *CD_spu;
/* Últimas interrupciones del lector: las pone getintr al atenderlas y las reinician CD_cw, CD_sync, CD_ready y
   CD_flush. */
typedef struct {
    u8 sync; /* fin de orden: 2 hecha, 3 en curso, 5 error */
    u8 ready; /* datos listos: 1, 4 fin de disco, 5 error */
    u8 end; /* fin de disco */
} CdIntr;
extern volatile CdIntr CD_intr;
extern u8 CD_work_ptrs[];
extern u8 CD_result_sync[];
extern u8 CD_result_ready[];
extern u8 CD_result_end[];
/* Plazo de la espera en curso. */
typedef struct {
    s32 time; /* VSync límite */
    s32 count; /* vueltas */
    char *name; /* quien espera, para el mensaje */
} CdAlarm;
extern CdAlarm CD_alarm;
extern char s_CdTimeout[], s_CdTimeoutState[], s_CdDiskError[], s_CdErrorCode[], s_CdUnknownIntr[], s_CdIntrNum[];
extern char s_CdSync[], s_CdReady[], s_CdComName[], s_CdNoParam[], s_CdCw[], s_CdInit[], s_CdInitAddr[];

/* Copia `n` bytes de un resultado del lector, si hay destino. */
static inline void CD_copyResult(void *dst_, void *src_, u32 n) {
    char *dst = dst_;
    char *src = src_;

    if (dst == NULL) {
        return;
    }
    while (n--) {
        *dst++ = *src++;
    }
}

/* Arma el plazo de una espera; `name` es quien espera. */
static inline void CD_setAlarm(char *name) {
    CD_alarm.time = VSync(-1) + 960;
    CD_alarm.count = 0;
    CD_alarm.name = name;
}

/* Devuelve -1, y vacía el lector, si se ha agotado el plazo de la espera. */
static inline s32 CD_getAlarm(void) {
    if (CD_alarm.time < VSync(-1) || CD_alarm.count++ > 0x3C0000) {
        puts(s_CdTimeout);
        printf(s_CdTimeoutState, CD_alarm.name, CD_comstr[CD_com], CD_intstr[CD_intr.sync], CD_intstr[CD_intr.ready]);
        CD_flush();
        return -1;
    }
    return 0;
}

/* Atiende las interrupciones pendientes del lector y llama a sus callbacks. */
static inline void CD_runCallbacks(void) {
    s32 intr;
    u8 old;

    old = *CD_reg0 & 3;
    while (1) {
        intr = getintr();
        if (intr == 0) {
            break;
        }
        if ((intr & 4) && CD_cbready != NULL) {
            CD_cbready(CD_intr.ready, CD_result_ready);
        }
        if ((intr & 2) && CD_cbsync != NULL) {
            CD_cbsync(CD_intr.sync, CD_result_sync);
        }
    }
    *CD_reg0 = old;
}

/* libcd. Lee y atiende una interrupción del lector. */
s32 getintr(void) {
    volatile u8 intr;
    volatile u8 buf[8];
    int i, j, v;
    s32 err;

    *CD_reg0 = 1;
    intr = *CD_reg3 & 7;
    err = 0;
    if (intr == 0) {
        return 0;
    }
    while (intr != (*CD_reg3 & 7)) {
        intr = *CD_reg3 & 7;
    }
    for (i = 0; i < 8; i++) {
        if (!(*CD_reg0 & 0x20)) {
            break;
        }
        buf[i] = *CD_reg1;
    }
    for (j = i; j < 8; j++) {
        buf[j] = 0;
    }
    *CD_reg0 = 1;
    *CD_reg3 = 7;
    *CD_reg2 = 7;
    if (intr != 3 || CD_comNoAck[CD_com] != 0) {
        if (!(CD_status & 0x10) && (buf[0] & 0x10)) {
            CD_nopen++;
        }
        CD_status = buf[0];
        err = CD_status & 0x1D;
        CD_status1 = buf[1];
    }
    if (intr == 5 && CD_debug >= 3) {
        printf(s_CdDiskError);
        if (CD_debug >= 3) {
            printf(s_CdErrorCode, CD_comstr[CD_com], CD_status, CD_status1);
        }
    }
    switch (intr) {
    case 3:
        if (err != 0) {
            CD_intr.sync = 5;
            CD_copyResult(CD_result_sync, buf, 8);
            return 2;
        }
        if (CD_comResultTwice[CD_com] != 0) {
            CD_intr.sync = 3;
            CD_copyResult(CD_result_sync, buf, 8);
            return 1;
        }
        CD_intr.sync = 2;
        CD_copyResult(CD_result_sync, buf, 8);
        return 2;
    case 2:
        CD_intr.sync = err ? 5 : 2;
        CD_copyResult(CD_result_sync, buf, 8);
        return 2;
    case 1:
        if (err != 0 && i == 1) {
            err = 0;
        }
        v = err ? 5 : 1;
        CD_intr.ready = v;
        CD_copyResult(CD_result_ready, buf, 8);
        *CD_reg0 = 0;
        *CD_reg3 = 0;
        return 4;
    case 4:
        CD_intr.ready = CD_intr.end = 4;
        CD_copyResult(CD_result_end, buf, 8);
        CD_copyResult(CD_result_ready, buf, 8);
        return 4;
    case 5:
        CD_intr.sync = CD_intr.ready = 5;
        CD_copyResult(CD_result_sync, buf, 8);
        CD_copyResult(CD_result_ready, buf, 8);
        return 6;
    }
    puts(s_CdUnknownIntr);
    printf(s_CdIntrNum, intr);
    return 0;
}

/* libcd. Espera el fin de la orden en curso. */
s32 CD_sync(s32 mode, u8 *result) {
    CD_setAlarm(s_CdSync);
    while (1) {
        s32 sync;

        if (CD_getAlarm()) {
            return -1;
        }
        if (CheckCallback()) {
            CD_runCallbacks();
        }
        sync = CD_intr.sync;
        if (sync == 2 || sync == 5) {
            s32 v = 2;

            CD_intr.sync = v;
            CD_copyResult(result, CD_result_sync, 8);
            return sync;
        }
        if (mode != 0) {
            return 0;
        }
    }
}

/* libcd. Espera a que haya datos listos. */
s32 CD_ready(s32 mode, u8 *result) {
    CD_setAlarm(s_CdReady);
    while (1) {
        s32 c;
        s32 ready;

        if (CD_getAlarm()) {
            return -1;
        }
        if (CheckCallback()) {
            CD_runCallbacks();
        }
        c = CD_intr.end;
        if (c != 0) {
            CD_intr.end = 0;
            CD_copyResult(result, CD_result_end, 8);
            return c;
        }
        ready = CD_intr.ready;
        if (ready != 0) {
            CD_intr.ready = 0;
            CD_copyResult(result, CD_result_ready, 8);
            return ready;
        }
        if (mode != 0) {
            return 0;
        }
    }
}


/* libcd. Manda una orden al lector con sus parámetros (y apunta la posición de la 2, CdlSetloc, y el modo de la 0xE,
 * CdlSetmode); si no es asíncrona, espera su fin y copia el resultado. -2 si faltan los parámetros, -1 si falla o vence
 * el plazo. */
s32 CD_cw(u8 com, u8 *param, u8 *result, s32 async) {
    int i, ret, c;

    if (CD_debug > 1) {
        printf(s_CdComName, CD_comstr[com]);
    }
    if (CD_comParams.num[com] != 0 && param == NULL) {
        if (CD_debug > 0) {
            printf(s_CdNoParam, CD_comstr[com]);
        }
        return -2;
    }
    CD_sync(0, NULL);
    if (com == 2) {
        for (i = 0; i < 4; i++) {
            CD_pos[i] = param[i];
        }
    }
    if (com == 0xE) {
        CD_mode = param[0];
    }
    CD_intr.sync = 0;
    if (CD_comParams.ready[com]) {
        CD_intr.ready = 0;
    }
    *CD_reg0 = 0;
    for (i = 0; i < CD_comParams.num[com]; i++) {
        *CD_reg2 = param[i];
    }
    CD_com = com;
    *CD_reg1 = com;
    if (async != 0) {
        return 0;
    }
    CD_setAlarm(s_CdCw);
    while (CD_intr.sync == 0) {
        if (CD_getAlarm()) {
            return -1;
        }
        if (CheckCallback()) {
            CD_runCallbacks();
        }
    }
    CD_copyResult(result, CD_result_sync, 8);
    return CD_intr.sync == 5 ? -1 : 0;
}

/* libcd. Fija la mezcla de audio del CD. */
s32 CD_vol(void *vol) {
    *CD_reg0 = 2;
    *CD_reg2 = ((CdVol *) vol)->val0;
    *CD_reg3 = ((CdVol *) vol)->val1;
    *CD_reg0 = 3;
    *CD_reg1 = ((CdVol *) vol)->val2;
    *CD_reg2 = ((CdVol *) vol)->val3;
    *CD_reg3 = 0x20;
    return 0;
}

/* libcd. Descarta las interrupciones pendientes del lector. */
__inline__ void CD_flush(void) {
    *CD_reg0 = 1;
    while (*CD_reg3 & 7) {
        *CD_reg0 = 1;
        *CD_reg3 = 7;
        *CD_reg2 = 7;
    }
    CD_intr.ready = CD_intr.end = 0;
    CD_intr.sync = 2;
    *CD_reg0 = 0;
    *CD_reg3 = 0;
    *CD_comdelay = 0x1325;
}

/* libcd. Volumen general de la SPU (si estaba a cero), volumen y entrada del CD en la SPU (ctrl 0xC001) y mezcla del
   lector a 0x80, cada canal al suyo. */
s32 CD_initvol(void) {
    u8 v[4];

    if (((SpuRegs *) CD_spu)->curVolL == 0 && ((SpuRegs *) CD_spu)->curVolR == 0) {
        ((SpuRegs *) CD_spu)->mainVolL = 0x3FFF;
        ((SpuRegs *) CD_spu)->mainVolR = 0x3FFF;
    }
    ((SpuRegs *) CD_spu)->cdVolL = 0x3FFF;
    ((SpuRegs *) CD_spu)->cdVolR = 0x3FFF;
    ((SpuRegs *) CD_spu)->ctrl = 0xC001;
    v[2] = 0x80;
    v[0] = 0x80;
    v[3] = 0;
    v[1] = 0;
    *CD_reg0 = 2;
    *CD_reg2 = v[0];
    *CD_reg3 = v[1];
    *CD_reg0 = 3;
    *CD_reg1 = v[2];
    *CD_reg2 = v[3];
    *CD_reg3 = 0x20;
    return 0;
}

/* libcd. Inicia el lector: instala su interrupción, descarta las pendientes, pide el estado (dos veces si la tapa
   se abrió), Init (0xA) y Demute (0xC) y espera su fin; -1 si algo falla. */
s32 CD_init(void) {
    puts(s_CdInit);
    printf(s_CdInitAddr, CD_work_ptrs);
    CD_com = 0;
    CD_mode = 0;
    CD_cbready = 0;
    CD_cbsync = 0;
    CD_status1 = 0;
    CD_status = 0;
    ResetCallback();
    InterruptCallback(2, CD_callback);
    CD_flush();
    CD_cw(1, NULL, NULL, 0);
    if (CD_status & 0x10) {
        CD_cw(1, NULL, NULL, 0);
    }
    if (CD_cw(0xA, NULL, NULL, 0) != 0) {
        return -1;
    }
    if (CD_cw(0xC, NULL, NULL, 0) != 0) {
        return -1;
    }
    if (CD_sync(0, NULL) != 2) {
        return -1;
    }
    return 0;
}

/* libcd. Fija el número de parámetros de la orden de prueba. */
void CD_set_test_parmnum(s32 n) {
    CD_test_parmnum = n;
}

/* libcd. Interrupción del lector: llama a los callbacks de fin de orden y de datos listos. */
void CD_callback(void) {
    CD_runCallbacks();
}

ASM_PAD(1);
