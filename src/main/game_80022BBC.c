#include "slus.h"

typedef struct { u8 b[4]; } CdLoc4;

/* Funciones de la unidad y de otras bibliotecas (un prototipo por función). */
s32 DsReadMode(s32);
void DsIntToPos();
void VSyncCallbacks();
void DS_reset_members(void);
s32 DS_cw_root(s32 com, u8 *param);
void DS_vsync_system(void);
s32 DS_retry(void);
void DS_sync_system(u8 intr, u8 *result);
void DS_sync_for_user(u8 intr, u8 *result);
void DS_sync_for_system(u8 intr, u8 *result);
void DS_sync_for_void(u8, u8 *);
void DS_ready_system(u8 intr, u8 *result);
void DS_scan_result(u8 intr, u8 *result);
void parcpy(u8 *dst, u8 *src);
void rescpy(u8 *dst, u8 *src);
s32 _padInitSioMode(SioCtx *c);
void _padIntStep(void *ctx);
s32 _padSioRW(SioCtx *c, s32 b);
s32 _padSioRW2(SioCtx *c, s32 b);
s32 _padClrIntSio0(void);
void _padWaitRXready(void);
s32 _padGetActSize(SioCtx *c);
s32 _padLoadActInfo(u8 *p, s32 buf);
void _padSendAtLoadAct(SioCtx *c);
s32 _padRecvAtLoadAct(SioCtx *c);
void _padCmdQueryModel(SioCtx *c);
void _padCmdQueryMode(SioCtx *c, u8 param);
void _padCmdQueryAct(SioCtx *c, u8 param);
void _padCmdQueryComb(SioCtx *c, u8 param);
void _padCmd4B(SioCtx *c);
void _padSetRC2wait(s32 wait);
s32 _padChkRC2wait(void);
s32 CD_sync(s32 mode, u8 *result);
s32 CD_ready(s32 mode, u8 *result);
s32 CD_cw();
void CD_flush(void);
s32 CD_initvol();
s32 CD_init();

/* Datos, por orden de dirección (el tipo de cada uno, una sola vez). */
/* Estado de libds. Lo cambian la tarea de VSync y las interrupciones del lector. */
typedef struct {
    s32 active; /* 0x0: 1 activo (DS_init, DS_restart), 0 parado (DS_close, DS_stop): sin él no se llaman los callbacks */
    u8 com; /* 0x4: orden en curso */
    u8 param[4]; /* 0x5: sus parámetros */
    u8 *paramp; /* 0xC: `param`, o NULL si no lleva */
    u8 result[8]; /* 0x10: último resultado */
    u8 stat; /* 0x18: byte de estado del lector del último resultado (bit 4, tapa abierta) */
    s32 issuer; /* 0x1C: quién mandó la orden: 0x1F DS_cw (usuario), 0x20 interna, 0x21 ninguna (0 tras DS_reset_members) */
    s32 sys[3]; /* 0x20: estado del sistema: [0] 1 libre, 2 ocupado, 3 sin disco; [1] la fase, 0xB a 0x11; [2] el paso de la 0xE */
    u8 lastCom; /* 0x2C: última orden mandada */
    u8 mode; /* 0x2D: último modo fijado */
    CdLoc4 pos; /* 0x2E: última posición */
    u8 lastSeek; /* 0x32: última orden de búsqueda (21 o 22) */
    u8 lastRead; /* 0x33: última orden de lectura (3, 6 o 27) */
    u8 playing; /* 0x34: bits del byte de estado */
    u8 seeking;
    u8 reading;
    u8 motor;
    s32 startVsyncs; /* 0x38: VSync esperando al motor en la fase 0xE */
    s32 opens; /* 0x3C: veces que se ha cerrado la tapa */
    s32 wait; /* 0x40: espera tras cambiar de velocidad (fase 0xF) */
    s32 timeout; /* 0x44: VSync que le quedan a la orden en curso; al llegar a 0 DS_retry la repite */
    s32 retries; /* 0x48: veces que se ha repetido la orden en curso */
    s32 readWait; /* 0x4C: VSync que le quedan a una lectura para empezar (fases 0x10 y 0x11) */
    u8 done; /* 0x50: `doneCom` acabó bien */
    u8 doneCom; /* 0x51: última orden mandada que no es 1 */
} DsState;
extern DsState g_Ds;
extern s32 DS_com_secs[];
extern s32 DS_com_reslen[];
extern s32 DS_recoverNext;
extern void (*_padFuncNextPort)();
extern s32 (*_padFuncClrInfo)(void *);
extern s32 (*_padFuncGetTxd)();
extern void (*_padFuncCurrLimit)();
extern s32 (*_padFuncSendAuto)(s32);
extern s32 (*_padFuncChkEng)();
extern void (*_padFuncRecvAuto)();
extern void (*_padFuncClrCmdNo)();
extern s32 (*_padFuncIntGun)();
extern s32 (*_padFuncSetGunPort)();
extern s32 (*_padFuncGetGunPos)();
extern u8 *_padInfoDir;
extern s32 _padIntExec;
extern s32 _padGunExec;
extern s32 _padSioChan;
extern s32 _padSioState;
extern s32 _padTotalCurr;
extern s32 _padModeMtap;
extern s32 _padChanStart;
extern s32 _padChanStop;
extern s32 _padFixResult[];
extern s32 _padCalledIntPad;
extern volatile s32 *_padIrqRegs;
extern volatile SioRegs *_padSioRegs;
extern s32 _padRestBytes;
extern s32 _padSendAutoRes;
extern s32 _padMtapReply;
extern s32 (*_padStepTbl[])(SioCtx *, s32 *);
extern void (*CD_cbsync)();
extern void (*CD_cbready)();
extern s32 DS_active;
extern void (*volatile DS_vsync_func)();
extern void (*volatile DS_sync_func)();
extern void (*volatile DS_ready_func)();
extern void (*volatile DS_start_func)();
extern u8 *_padActDst;
extern s32 _padRC2start;
extern s32 _padRC2wait;
extern s32 _padRC2mode;
extern s32 _padRestPeriod[2];

/* libds. Inicia libcd, instala los manejadores de sus dos interrupciones y la tarea de VSync. */
void DS_init(void) {
    CD_init();
    CD_initvol();
    DS_sync_func = DS_ready_func = NULL;
    DS_vsync_func = NULL;
    DS_reset_members();
    DsReadMode(0);
    CD_cbsync = DS_sync_system;
    CD_cbready = DS_ready_system;
    VSyncCallbacks(0, DS_vsync_system);
    DS_active = 1;
    g_Ds.active = 1;
}

/* libds. Borra la orden en curso, sus parámetros y resultados y los contadores (`opens` a 1, `active` a 0), y deja el
   sistema ocupado en la fase de arranque (sys 2, fase 0xE, paso 0x15: DS_vsync_system pide el estado hasta que la tapa
   esté cerrada y luego hasta que gire el motor). */
void DS_reset_members(void) {
    int i;

    g_Ds.active = 0;
    g_Ds.com = 0;
    for (i = 0; i < 4; i++) {
        g_Ds.param[i] = 0;
    }
    g_Ds.paramp = NULL;
    for (i = 0; i < 8; i++) {
        g_Ds.result[i] = 0;
    }
    g_Ds.stat = 0;
    g_Ds.issuer = 0;
    g_Ds.sys[0] = 2;
    g_Ds.sys[1] = 0xE;
    g_Ds.sys[2] = 0x15;
    g_Ds.lastCom = 0;
    g_Ds.mode = 0;
    DsIntToPos(0, &g_Ds.pos);
    g_Ds.lastSeek = 0;
    g_Ds.lastRead = 0;
    g_Ds.playing = 0;
    g_Ds.seeking = 0;
    g_Ds.reading = 0;
    g_Ds.motor = 0;
    g_Ds.startVsyncs = 0;
    g_Ds.opens = 1;
    g_Ds.wait = 0;
    g_Ds.retries = 0;
    g_Ds.timeout = 0;
    g_Ds.readWait = 0;
    g_Ds.done = 0;
    g_Ds.doneCom = 0;
}

/* libds. Desactiva el sistema, vacía el lector, quita los callbacks de CD_sync y CD_ready y la tarea de VSync. */
void DS_close(void) {
    g_Ds.active = 0;
    CD_flush();
    CD_cbsync = NULL;
    CD_cbready = NULL;
    VSyncCallbacks(0, NULL);
}

/* libds. Manda una orden de usuario (quien 0x1F, sys 2, fase 0xB) si el sistema está activo, libre (sys 1) y sin plazo
   en marcha. */
s32 DS_cw(u8 com, u8 *param) {
    if (g_Ds.timeout > 0) {
        return 0;
    }
    if (g_Ds.active == 0) {
        return 0;
    }
    if (g_Ds.sys[0] != 1) {
        return 0;
    }
    g_Ds.issuer = 0x1F;
    g_Ds.sys[0] = 2;
    g_Ds.sys[1] = 0xB;
    return DS_cw_root(com, param);
}

/* libds. Fija el callback de VSync. */
void DS_vsync_callback(void (*func)()) {
    DS_vsync_func = func;
}

/* libds. Fija el callback de fin de orden. */
void DS_sync_callback(void (*func)()) {
    DS_sync_func = func;
}

/* libds. Fija el callback de datos listos. */
void DS_ready_callback(void (*func)()) {
    DS_ready_func = func;
}

/* libds. Fija el callback de arranque. */
void DS_start_callback(void (*func)()) {
    DS_start_func = func;
}

/* libds. Devuelve un elemento del estado del sistema. */
s32 DS_system_status(s32 i) {
    return g_Ds.sys[i];
}

/* libds. Devuelve el último modo fijado. */
u8 DS_lastmode(void) {
    return g_Ds.mode;
}

/* libds. Devuelve la dirección de la última posición. */
CdLoc4 *DS_lastpos(void) {
    return &g_Ds.pos;
}

/* libds. Devuelve la última orden de lectura (DsState.lastRead). */
u8 DS_lastread(void) {
    return g_Ds.lastRead;
}

/* libds. Manda una orden interna. */
__inline__ s32 DS_cw_system(u8 com, u8 *param) {
    if (g_Ds.timeout > 0) {
        return 0;
    }
    g_Ds.issuer = 0x20;
    return DS_cw_root(com, param);
}

/* libds. Copia los parámetros y manda la orden al lector. */
s32 DS_cw_root(s32 com, u8 *param) {
    s32 x;

    CD_flush();
    g_Ds.com = com;
    if (param != NULL) {
        parcpy(g_Ds.param, param);
        g_Ds.paramp = g_Ds.param;
    } else {
        g_Ds.paramp = NULL;
    }
    g_Ds.timeout = DS_com_secs[g_Ds.com] ? DS_com_secs[g_Ds.com] * 60 : 30;
    g_Ds.retries = 0;
    switch (g_Ds.com) {
    case 9:
        if (g_Ds.done && g_Ds.doneCom == 9) {
            g_Ds.com = 1;
        }
        break;
    case 7:
        x = g_Ds.motor;
        if (x == 1) {
            g_Ds.com = x;
        }
        break;
    case 8:
        x = 1;
        if (g_Ds.motor != x) {
            g_Ds.com = x;
        }
        break;
    }
    if (g_Ds.com == 1) {
        s32 v;

        g_Ds.paramp = NULL;
        v = DS_com_secs[*(volatile u8 *) &g_Ds.com];
        *(volatile s32 *) &g_Ds.timeout = v ? v * 60 : 30;
    }
    if (CD_cw(g_Ds.com, g_Ds.paramp, 0, 1) != 0) {
        g_Ds.retries = 0;
        g_Ds.timeout = 0;
        return 0;
    }
    g_Ds.lastCom = g_Ds.com;
    if (g_Ds.com != 1) {
        g_Ds.doneCom = g_Ds.com;
        g_Ds.done = 0;
    }
    return 1;
}

/* Manda una orden sin dueño (quien 0x21: su fin va a DS_sync_for_void) si no hay un plazo en marcha. DS_vsync_system
   la usa para pedir el estado con el sistema libre y el motor parado, o en sys 3. */
static inline s32 DS_cw_idle(u8 com, u8 *param) {
    if (g_Ds.timeout > 0) {
        return 0;
    }
    g_Ds.issuer = 0x21;
    return DS_cw_root(com, param);
}

/* libds. Tarea de VSync del sistema: plazos, reintentos y orden siguiente. */
void DS_vsync_system(void) {
    if (g_Ds.timeout > 0) {
        g_Ds.timeout--;
        if (g_Ds.timeout == 0) {
            DS_retry();
            return;
        }
    }
    if (g_Ds.wait > 0) {
        g_Ds.wait--;
    }
    if (g_Ds.readWait > 0) {
        g_Ds.readWait--;
    }
    if (g_Ds.sys[0] == 1) {
    } else if (g_Ds.sys[0] == 2) {
        if (g_Ds.sys[1] == 0xB) {
        } else if (g_Ds.sys[1] == 0xC) {
            if (DS_recoverNext != 0) {
                u8 arg = 0;

                DS_cw_system(0xE, &arg);
                DS_recoverNext = 0;
            } else {
                DS_cw_system(1, NULL);
                DS_recoverNext = 1;
            }
        } else if (g_Ds.sys[1] == 0xD) {
            DS_recoverNext = 0;
            DS_cw_system(1, NULL);
        } else if (g_Ds.sys[1] == 0xE) {
            if (g_Ds.sys[2] == 0x15) {
                DS_cw_system(1, NULL);
            } else if (g_Ds.sys[2] == 0x16) {
                g_Ds.startVsyncs++;
                DS_cw_system(1, NULL);
            } else if (g_Ds.sys[2] == 0x17) {
                DS_cw_system(0x13, NULL);
            } else if (g_Ds.sys[2] == 0x18) {
                DS_cw_system(1, NULL);
            }
        } else if (g_Ds.sys[1] == 0xF) {
            if (g_Ds.wait == 0) {
                g_Ds.sys[0] = 1;
                g_Ds.sys[1] = 0xB;
            }
        } else if (g_Ds.sys[1] == 0x10) {
            if (g_Ds.playing) {
                g_Ds.sys[0] = 1;
                g_Ds.sys[1] = 0xB;
            } else {
                DS_cw_system(1, NULL);
            }
        } else if (g_Ds.sys[1] == 0x11) {
            if (g_Ds.reading) {
                g_Ds.sys[0] = 1;
                g_Ds.sys[1] = 0xB;
            } else {
                DS_cw_system(1, NULL);
            }
        }
    }
    if (DS_vsync_func != NULL && g_Ds.active != 0) {
        DS_vsync_func();
    }
    if ((g_Ds.sys[0] == 1 && g_Ds.motor == 0) || g_Ds.sys[0] == 3) {
        DS_cw_idle(1, NULL);
    }
}

/* libds. Repite la orden en curso. */
s32 DS_retry(void) {
    CD_flush();
    g_Ds.retries++;
    g_Ds.timeout = DS_com_secs[g_Ds.com] ? DS_com_secs[g_Ds.com] * 60 : 30;
    CD_cw(g_Ds.com, g_Ds.paramp, 0, 1);
    return 0;
}

/* libds. Fin de orden: guarda el resultado y reparte según quién la mandó. */
void DS_sync_system(u8 intr, u8 *result) {
    s32 one;

    DS_scan_result(intr, result);
    g_Ds.timeout = g_Ds.retries = 0;
    if (intr == 2 && g_Ds.com != (one = 1) && (g_Ds.com != 9 || !(*(s32 *) &g_Ds.playing & 0xFF00FF))) {
        g_Ds.done = one;
    }
    if (g_Ds.stat & 0x10) {
        intr = 5;
    }
    switch (g_Ds.issuer) {
    case 0x1F:
        DS_sync_for_user(intr, result);
        break;
    case 0x20:
        DS_sync_for_system(intr, result);
        break;
    default:
        DS_sync_for_void(intr, result);
        break;
    }
    if (g_Ds.timeout == 0) {
        g_Ds.issuer = 0x21;
    }
}

/* libds. Fin de una orden de usuario. */
void DS_sync_for_user(u8 intr, u8 *result) {
    if (intr == 2) {
        if (g_Ds.com == 0xE) {
            if ((g_Ds.mode ^ g_Ds.param[0]) & 0x80) {
                g_Ds.sys[1] = 0xF;
                g_Ds.sys[0] = 2;
                g_Ds.wait = 3;
            } else {
                g_Ds.sys[0] = 1;
                g_Ds.sys[1] = 0xB;
            }
            g_Ds.mode = g_Ds.param[0];
        } else if (g_Ds.com == 3) {
            g_Ds.sys[1] = 0x10;
            g_Ds.sys[0] = 2;
            g_Ds.lastRead = g_Ds.com;
            g_Ds.readWait = 1200;
        } else if (g_Ds.com == 6 || g_Ds.com == 0x1B) {
            g_Ds.sys[1] = 0x11;
            g_Ds.sys[0] = 2;
            g_Ds.lastRead = g_Ds.com;
            g_Ds.readWait = 1200;
        } else {
            switch (*(volatile u8 *) &g_Ds.com) {
            case 2:
                g_Ds.pos = *(CdLoc4 *) g_Ds.param;
                break;
            case 21:
            case 22:
                g_Ds.lastSeek = g_Ds.com;
                break;
            case 3:
            case 6:
            case 27:
                g_Ds.lastRead = g_Ds.com;
                break;
            }
            g_Ds.sys[0] = 1;
            g_Ds.sys[1] = 0xB;
        }
    } else if (g_Ds.stat & 0x10) {
        g_Ds.sys[0] = 2;
        g_Ds.sys[1] = 0xC;
    } else {
        g_Ds.sys[0] = 1;
        g_Ds.sys[1] = 0xB;
    }
    if (DS_sync_func != NULL && g_Ds.active != 0) {
        DS_sync_func(intr, result);
    }
}

/* libds. Fin de una orden interna. */
void DS_sync_for_system(u8 intr, u8 *result) {
    if (g_Ds.sys[1] == 0xC) {
        g_Ds.sys[1] = 0xD;
    }
    if (intr == 2) {
        if (g_Ds.sys[1] == 0xD) {
            if (!(g_Ds.stat & 0x10)) {
                g_Ds.sys[1] = 0xE;
                g_Ds.sys[0] = 2;
                g_Ds.sys[2] = 0x15;
                g_Ds.opens++;
            }
        } else if (g_Ds.sys[1] == 0xE) {
            if (g_Ds.sys[2] == 0x15) {
                if (!(g_Ds.stat & 0x10)) {
                    g_Ds.sys[0] = 2;
                    g_Ds.sys[1] = 0xE;
                    g_Ds.sys[2] = 0x16;
                    g_Ds.startVsyncs = 0;
                }
            } else if (g_Ds.sys[2] == 0x16) {
                if (g_Ds.stat & 2) {
                    g_Ds.sys[0] = 2;
                    g_Ds.sys[1] = 0xE;
                    g_Ds.sys[2] = 0x17;
                } else if (g_Ds.startVsyncs > 300) {
                    g_Ds.sys[0] = 3;
                    if (DS_start_func != NULL) {
                        DS_start_func(5, result);
                    }
                }
            } else if (g_Ds.sys[2] == 0x17) {
                g_Ds.sys[0] = 2;
                g_Ds.sys[1] = 0xE;
                g_Ds.sys[2] = 0x18;
            } else if (g_Ds.sys[2] == 0x18) {
                if (g_Ds.stat == 2) {
                    g_Ds.sys[0] = 1;
                    g_Ds.sys[1] = 0xB;
                    g_Ds.sys[2] = 0;
                    if (DS_start_func != NULL) {
                        DS_start_func(2, result);
                    }
                }
            }
        } else if (g_Ds.sys[1] == 0x10 || g_Ds.sys[1] == 0x11) {
            if (g_Ds.readWait == 0 && !(g_Ds.stat & 2)) {
                g_Ds.sys[0] = 1;
                g_Ds.sys[1] = 0xB;
                if (DS_ready_func != NULL && g_Ds.active != 0) {
                    DS_ready_func(5, result);
                }
                if (DS_sync_func != NULL && g_Ds.active != 0) {
                    DS_sync_func(5, result);
                }
            }
        }
    } else if (g_Ds.stat & 0x10) {
        g_Ds.sys[0] = 2;
        g_Ds.sys[1] = 0xC;
    } else if (g_Ds.sys[1] == 0x10 || g_Ds.sys[1] == 0x11) {
        g_Ds.sys[0] = 1;
        g_Ds.sys[1] = 0xB;
    }
}

/* libds. Interrupción sin orden en curso. */
void DS_sync_for_void(u8 intr, u8 *result) {
    if (intr == 2) {
        if (g_Ds.com == 0xE) {
            if ((g_Ds.mode ^ g_Ds.param[0]) & 0x80) {
                g_Ds.sys[1] = 0xF;
                g_Ds.sys[0] = 2;
                g_Ds.wait = 3;
            }
            g_Ds.mode = g_Ds.param[0];
        }
    }
    if (intr == 5) {
        if (g_Ds.stat & 0x10) {
            g_Ds.sys[0] = 2;
            g_Ds.sys[1] = 0xC;
            if (DS_sync_func != NULL && g_Ds.active != 0) {
                DS_sync_func(5, result);
            }
        } else {
            g_Ds.sys[0] = 1;
            g_Ds.sys[1] = 0xB;
        }
    }
}

/* libds. Datos listos: guarda el resultado y llama al callback. */
void DS_ready_system(u8 intr, u8 *result) {
    DS_scan_result(intr, result);
    if (g_Ds.stat & 0x10) {
        g_Ds.sys[0] = 2;
        g_Ds.sys[1] = 0xC;
    }
    if (DS_ready_func != NULL && g_Ds.active != 0) {
        DS_ready_func(intr, result);
    }
}

/* libds. Guarda el byte de estado, sus bits y el resultado. */
void DS_scan_result(u8 intr, u8 *result) {
    s32 n;
    u8 stat;

    if (intr != 5) {
        n = DS_com_reslen[g_Ds.com] - 1;
        if (n < 0) {
            return;
        }
    } else {
        n = 0;
    }
    stat = result[n];
    g_Ds.playing = stat >> 7;
    g_Ds.seeking = (stat >> 6) & 1;
    g_Ds.reading = (stat >> 5) & 1;
    g_Ds.motor = (stat >> 1) & 1;
    g_Ds.stat = stat;
    rescpy(g_Ds.result, result);
}

/* libds. Para el sistema: inactivo, lector vaciado, sin reintentos ni plazo; si estaba en una orden (sys 2, fase 0xB,
   0x10 u 0x11), vuelve a libre (sys 1, 0xB). */
void DS_stop(void) {
    g_Ds.active = 0;
    CD_flush();
    g_Ds.retries = 0;
    g_Ds.timeout = 0;
    if (g_Ds.sys[0] == 2) {
        s32 phase = g_Ds.sys[1];

        if (phase == 0xB) {
            goto idle;
        }
        if (phase == 0x11) {
            goto idle;
        }
        if (phase == 0x10) {
        idle:
            g_Ds.sys[0] = 1;
            g_Ds.sys[1] = 0xB;
        }
    }
}

/* libds. Vuelve a activar el sistema. */
void DS_restart(void) {
    g_Ds.active = 1;
}

/* libds. Dice si el sistema está activo. */
s32 DS_system_active(void) {
    return g_Ds.active;
}

/* libds. Copia los parámetros de una orden. */
void parcpy(u8 *dst, u8 *src) {
    if (src != NULL) {
        if (dst != NULL) {
            int i;

            for (i = 0; i < 4; i++) {
                *dst++ = *src++;
            }
        }
    } else if (dst != NULL) {
        *dst = 0;
    }
}

/* libds. Copia el resultado de una orden. */
void rescpy(u8 *dst, u8 *src) {
    if (src != NULL) {
        if (dst != NULL) {
            int i;

            for (i = 0; i < 8; i++) {
                *dst++ = *src++;
            }
        }
    } else if (dst != NULL) {
        *dst = 0;
    }
}

ASM_PAD(1);

/* libds. CD_sync. */
void DS_sync(u8 *result) {
    CD_sync(1, result);
}

ASM_PAD(3);

/* libds. CD_ready. */
void DS_ready(u8 *result) {
    CD_ready(1, result);
}

ASM_PAD(3);

/* libpad. Prueba del nodo de interrupción de VSync: 1 si la de VBlank está habilitada y pendiente (y llama antes a
   _padFuncIntGun, la de la pistola, si la hay), para que corra _padIntPad; 0 si no. */
s32 _padIsVsync(void) {
    s32 r = 0;

    if (!(((IrqRegs *) _padIrqRegs)->mask & 1)) {
        return r;
    }
    r = 0;
    if (!(((IrqRegs *) _padIrqRegs)->stat & 1)) {
        return r;
    }
    if (_padFuncIntGun == NULL) {
        r = 1;
        return r;
    }
    _padFuncIntGun();
    r = 1;
    return r;
}

/* libpad. Interrupción del puerto serie de los mandos. */
s32 _padIntPad(void) {
    MATCH_REG(s32 *, p, "$4"); /* pin: sin él cambia la función (CD1) */

    if (((SioRegs *) _padSioRegs)->ctrl & 2) {
        ((SioRegs *) _padSioRegs)->ctrl = 0;
    } else {
        _padCalledIntPad = 1;
        if (_padChanStart != 0) {
            p = &_padRestPeriod[0];
            if (*p < 0x96) {
                *p = *p + 1;
            }
        }
        if (_padChanStop == 0) {
            p = &_padRestPeriod[1];
            if (*p < 0x96) {
                *p = *p + 1;
            }
        }
        if (_padIntExec != 0 && _padChanStart <= _padChanStop) {
            s32 n = _padChanStart;

            _padSioState = 0;
            _padSioChan = n;
            if (_padInitSioMode(_padInfoDir + n * 0xF0) == 0) {
                _padFuncNextPort(0xFFFF);
            }
            _padTotalCurr = 0;
            while (_padChanStop >= _padSioChan) {
                _padIntStep(_padInfoDir + _padSioChan * 0xF0);
            }
            ((SioRegs *) _padSioRegs)->baud = 0x88;
        }
    }
    return 0;
}

/* libpad. Prepara el puerto serie del mando y recoge los resultados pendientes de _padFixResult; con una interrupción
   del SIO pendiente (bit 9 de stat), manda 0x01 0x42 0x01 y devuelve 0. 1 si se puede empezar el intercambio. */
s32 _padInitSioMode(SioCtx *c) {
    int r;
    _padSioRegs->ctrl = 0x40;
    _padSioRegs->ctrl = 0;
    _padSioRegs->mode = 0xD;
    _padSioRegs->baud = 0x88;
    _padSetRC2wait(c->kind == 8 ? 0x50 : 0x91);
    _padSioRegs->ctrl = _padSioChan != 0 ? 0x3003 : 0x1003;
    if (_padFixResult[_padSioChan] >= 0) {
        while (_padFixResult[_padSioChan] > 0) {
            _padFixResult[_padSioChan]--;
            _padFuncRecvAuto(*(u8 **)((u8 *)c + 0xC) + _padFixResult[_padSioChan] * 0xF0);
        }
        if (_padFixResult[_padSioChan] == 0) {
            _padFixResult[_padSioChan] = -1;
            _padFuncRecvAuto(c);
            _padFuncClrCmdNo(c);
        }
    }
    if (_padSioRegs->stat & 0x200) {
        _padSioRegs->ctrl |= 0x10;
        if (_padSioRegs->stat & 0x200) {
            while (_padChkRC2wait() == 0) {
            }
            _padSioRegs->data = 1;
            _padSetRC2wait(0x7D0);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            _padSioRegs->data;
            _padSetRC2wait(0x1AE);
            while (!(*_padIrqRegs & 0x80)) {
                if (_padChkRC2wait() != 0) {
                    return 0;
                }
            }
            _padSioRegs->data = 0x42;
            _padSetRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            _padSioRegs->data;
            _padSetRC2wait(0x1AE);
            while (!(*_padIrqRegs & 0x80)) {
                if (_padChkRC2wait() != 0) {
                    return 0;
                }
            }
            _padSioRegs->data = 1;
            _padSetRC2wait(0x3C);
            if (_padClrIntSio0() == 0) {
                return 0;
            }
            _padWaitRXready();
            _padSioRegs->data;
            return 0;
        } else {
            *_padIrqRegs = -0x81;
        }
    }
    if (((u8 *)c)[0x50] && ((u8 *)c)[0x37]) {
        return 0;
    }
    return 1;
}

/* libpad. Ejecuta el paso siguiente del intercambio. */
void _padIntStep(void *ctx) {
    SioCtx *c = ctx;

    s32 *st;
    s32 r;
    s32 n;
    s32 (*f)(SioCtx *, s32 *);

    st = &_padSioState;
    n = *st;
    f = _padStepTbl[n];
    *st = n + 1;
    r = f(c, st);
    if (r >= 0) {
        n = _padSioState;
        if (n != 0) {
            if (n != 3 || *c->rx != 0x80) {
                _padSetRC2wait(0x3C);
                if (_padClrIntSio0() == 0) {
                    _padFuncNextPort(-3);
                }
            }
            n = _padSioState;
        }
        if (n >= 5) {
            _padSioState = n - 1;
        }
    } else {
        _padFuncNextPort(r);
    }
}

/* libpad. Manda un byte y espera la respuesta. */
s32 _padSioRW(SioCtx *c, s32 b) {
    s32 r;

    if (b < 0) {
        r = _padSioRegs->data & 0xFF;
        c->n = 0xFF;
        c->cnt = 1;
        *c->tx = ~b;
        if (!(_padSioRegs->stat & 1)) {
            do {
            } while (!(_padSioRegs->stat & 1));
        }
        while (_padChkRC2wait() == 0) {
        }
        _padSioRegs->data = ~b;
    } else {
        s32 v;
        s32 baud = 0x88;

    if (((v = *c->rx) >> 4) == 8 && c->n >= 9) {
        baud = 0x22;
    }
    _padRC2wait = 0x1AE;
    _padRC2start = *(volatile u16 *)0x1F801120;
    _padRC2mode = *(volatile u16 *)0x1F801124;
    if (!(_padSioRegs->stat & 2)) {
        do {
        } while (!(_padSioRegs->stat & 2));
    }
    r = _padSioRegs->data & 0xFF;
    _padSioRegs->baud = baud;
    while (!(*_padIrqRegs & 0x80)) {
        if (_padChkRC2wait() != 0) {
            return -0x14;
        }
    }
    _padSioRegs->data = b;
    if (baud == 0x22) {
        volatile s32 *q = _padIrqRegs;
        volatile SioRegs *p = _padSioRegs;
        *q = -0x81;
        p->ctrl |= 0x10;
    }
    c->cnt++;
    c->rx[c->n] = r;
    c->n++;
    }
    return r;
}

/* libpad. Manda un byte y recibe otro, con plazo. */
s32 _padSioRW2(SioCtx *c, s32 b) {
    MATCH_REG(s16, baud, "$17"); /* pin: sin él cambia la función (CD1) */
    s32 r;
    s32 v;

    baud = 0x88;
    if (((v = *c->rx) >> 4) == 8 && c->n >= 9) {
        baud = 0x22;
    }
    {
        volatile SioRegs *p = _padSioRegs;

        while (!(p->stat & 2)) {
        }
    }
    _padSetRC2wait(0x190);
    r = _padSioRegs->data & 0xFF;
    if (c->n != 0 || (r >> 4) != 8) {
        _padSioRegs->baud = baud;
    } else {
        _padSioRegs->baud = 0x22;
    }
    while (!(*_padIrqRegs & 0x80)) {
        s32 m = *(volatile u16 *)0x1F801124;
        s32 t = *(volatile u16 *)0x1F801120;

        if (t < _padRC2start) {
            if (*(volatile u16 *)0x1F801128 != 0) {
                t += *(volatile u16 *)0x1F801128;
            } else {
                t += 0x10000;
            }
        }
        if (*(volatile u16 *)0x1F801124 & 0x200) {
            if (t - _padRC2start >= _padRC2wait) {
                return -2;
            }
        } else if (((t - _padRC2start) >> 3) >= _padRC2wait) {
            return -2;
        }
    }
    if (c->kind != 8 && _padSioState == 2) {
        _padSetRC2wait(0x3C);
        while (_padChkRC2wait() == 0) {
        }
    }
    _padSioRegs->data = b;
    if (_padSioState == 3 && r == 0x80) {
        volatile s32 *q = _padIrqRegs;
        volatile SioRegs *p = _padSioRegs;
        *q = -0x81;
        p->ctrl |= 0x10;
    }
    c->cnt++;
    if (c->n != 0xFF) {
#ifndef PORTABLE
        /* `c->rx[c->n] = r` con la suma en un `__asm__` (gcc la haría en otro orden) y los registros del original */
        { MATCH_REG(u32, n, "$3"); MATCH_REG(u8 *, x, "$2"); n = ((volatile SioCtx *)c)->n; x = ((volatile SioCtx *)c)->rx; __asm__("addu %0, %0, %2" : "=r"(x) : "0"(x), "r"(n)); *x = r; }
#else
        c->rx[c->n] = r;
#endif
    }
    c->n++;
    return r;
}

/* libpad. Limpia la interrupción del puerto serie. */
__inline__ s32 _padClrIntSio0(void) {
    ((volatile IrqRegs *) _padIrqRegs)->stat = -0x81;
    while (_padSioRegs->stat & 0x80) {
        if (_padChkRC2wait() != 0) {
            return 0;
        }
    }
    _padSioRegs->ctrl |= 0x10;
    return 1;
}

/* libpad. Espera a que haya un byte recibido. */
__inline__ void _padWaitRXready(void) {
    volatile SioRegs *p = _padSioRegs;

    while (!(p->stat & 2)) {
    }
}

/* libpad. Fija la orden y sus parámetros para el intercambio siguiente. */
void _padSetCmd(SioCtx *c, s8 cmd, void *args, s8 argLen) {
    c->cmd = cmd;
    c->cmdArgs = args;
    c->cmdArgLen = argLen;
}

/* libpad. Elige la orden siguiente de la consulta de un mando. */
void _padSendAtLoadInfo(SioCtx *c) {
    u8 temp_v1 = c->infoStep;

    switch (temp_v1) {                              /* irregular */
    case 2:
        _padCmdQueryModel(c);
        return;
    case 3:
        _padCmdQueryMode(c, c->modeIdx);
        return;
    case 4:
        _padCmdQueryComb(c, c->infoIdx);
        return;
    }
}

/* libpad. Recoge la respuesta de la consulta de un mando. */
s32 _padRecvAtLoadInfo(u8 *c) {
    s32 w;

    switch ((s32)c[0x46]) {
    case 2:
        if ((*(u8 **)(c + 0x3C))[7] != 0) {
            return 0;
        }
        if (c[0xE3] == (*(u8 **)(c + 0x3C))[3] && c[0xE4] == (*(u8 **)(c + 0x3C))[4] && c[0xE9] == (*(u8 **)(c + 0x3C))[5] && c[0xEA] == (*(u8 **)(c + 0x3C))[6]) {
            *(u16 *)(c + 0xEE) = 0;
        } else {
            *(u16 *)(c + 0xEE) = 0xFFFF;
        }
        c[0xE3] = (*(u8 **)(c + 0x3C))[3];
        c[0xE4] = (*(u8 **)(c + 0x3C))[4];
        *(u16 *)(c + 0xE6) = 0;
        c[0xE9] = (*(u8 **)(c + 0x3C))[5];
        c[0xEA] = (*(u8 **)(c + 0x3C))[6];
        *(u16 *)(c + 0xEC) = 0;
        if (*(u16 *)(c + 0xEE) != 0) {
            return 0;
        }
        c[0xEB] = 0;
        break;
    case 3:
        if ((*(u8 **)(c + 0x3C))[2] != 0 || (*(u8 **)(c + 0x3C))[3] != 0) {
            return 0;
        }
        w = (*(u8 **)(c + 0x3C))[5] + ((*(u8 **)(c + 0x3C))[4] << 8);
        *(u16 *)(c + 0xE6) = w;
        if (*(u16 *)(c + 0xEE) != (u16)w) {
            *(u16 *)(c + 0xEE) = w;
            return 0;
        }
        *(u16 *)(c + 0xEE) = 0xFFFF;
        c[0xEB] = 0;
        c[0x47] = 0;
        break;
    case 4:
        if ((*(u8 **)(c + 0x3C))[2] != 0 || (*(u8 **)(c + 0x3C))[3] != 0) {
            return 0;
        }
        { u16 e = *(u16 *)(c + 0xEC); e += 8; e += ((*(u8 **)(c + 0x3C))[4] + 3) & 0x1FC; *(u16 *)(c + 0xEC) = e; }
        c[0x47]++;
        if (c[0x47] < c[0xEA]) {
            return 0;
        }
        if (_padGetActSize(c) > 0x80) {
            MATCH_BLOCK_BEGIN /* bucle de una vuelta: sin él cambia la función (CD1) */
                _padFuncClrInfo(c);
                c[0x46] = 0xFE;
                c[0x49] = 2;
            MATCH_BLOCK_END;
            return 0;
        }
        if (*(u16 *)(c + 0xEE) != *(u16 *)(c + 0xEC)) {
            *(u16 *)(c + 0xEE) = *(u16 *)(c + 0xEC);
            c[0x47] = 0;
            *(u16 *)(c + 0xEC) = 0;
            return 0;
        }
        MATCH_BLOCK_BEGIN /* ídem */
            *(u16 *)(c + 0xEE) = 0;
            c[0xEB] = 0;
            c[0x46] = 0xFF;
            _padLoadActInfo(c, c + 0x63);
            c[0x46] = 2;
        MATCH_BLOCK_END;
        return 0;
    }
    return 1;
}

/* libpad. Devuelve el tamaño de la información de actuadores. */
s32 _padGetActSize(SioCtx *c) {
    s32 a = ((c->modeCount + 1) >> 1) * 4;
    s32 b = (((c->actCount * 5) + 3) & 0xFFC) + 4;
    return a + b + c->combSize;
}

/* libpad. Empieza a leer la información de actuadores. */
s32 _padLoadActInfo(u8 *p, s32 buf) {
    s32 acts;
    s32 modes;

    if (buf == 0 || *(s32 *) (p + 4) != 0 || _padFuncChkEng() != 0) {
        return 0;
    }
    p[0x49] = 4;
    modes = *(s32 *) p = ((buf + 3) >> 2) << 2;
    p[0x46] = 1;
    *(void **) (p + 0x14) = _padSendAtLoadAct;
    *(void **) (p + 0x18) = _padRecvAtLoadAct;
    acts = modes;
    p[0x47] = 0;
    acts += ((p[0xE3] + 1) >> 1) * 4;
    *(s32 *) (p + 4) = acts;
    *(s32 *) (p + 8) = acts + ((p[0xE9] * 5 + 3) & 0xFFC);
    return 1;
}

/* libpad. Elige la orden siguiente de la consulta de actuadores. */
void _padSendAtLoadAct(SioCtx *c) {
    u8 temp_v1 = c->infoStep;

    switch (temp_v1) {                              /* irregular */
    case 2:
        _padCmdQueryMode(c, c->infoIdx);
        return;
    case 3:
        _padCmdQueryAct(c, c->infoIdx);
        return;
    case 4:
        if (c->combLeft == 0) {
            _padCmdQueryComb(c, c->infoIdx);
            return;
        }
        _padCmd4B(c);
        return;
    }
}

/* v >> 7 de un `s32` (función en línea: con `r[5] >> 7` en el sitio cambia la función; CD1). */
static inline s32 sar7(s32 v) {
    return v >> 7;
}

/* libpad. Recoge la respuesta de la consulta de actuadores. El original hace `sra` sobre el `lbu` de `r[5]` (`sar7`);
   el `volatile` de `r[5]` evita que reutilice esa lectura. */
s32 _padRecvAtLoadAct(SioCtx *c) {
    u8 *r;
    u8 *r2;
    u8 *e;
    u8 *q;
    u8 *src;
    s32 n;

    switch (c->infoStep) {
    case 2:
        r2 = c->rx;
        if (r2[2] != 0) {
            return 0;
        }
        if (r2[3] != 0) {
            return 0;
        }
        c->modes[c->infoIdx] = r2[5] + (r2[4] << 8);
        if (c->check != c->modes[c->infoIdx]) {
            c->check = c->modes[c->infoIdx];
            return 0;
        }
        c->check = 0;
        c->unusedEB = 0;
        if (++c->infoIdx >= c->modeCount) {
            c->infoIdx = 0;
            break;
        }
        return 0;
    case 3:
        r = c->rx;
        if (r[2] != 0) {
            return 0;
        }
        if (r[3] != 0) {
            return 0;
        }
        e = c->acts + c->infoIdx * 5;
        if (e[0] == r[4] && e[1] == (*(volatile u8 *)&r[5] & 0x7F) && e[2] == r[6] && e[3] == r[7] && e[4] == sar7(r[5])) {
            c->check = 0;
        } else {
            c->check = 0xFFFF;
        }
        e[0] = c->rx[4];
        e[1] = c->rx[5] & 0x7F;
        e[2] = c->rx[6];
        e[3] = c->rx[7];
        e[4] = sar7(c->rx[5]);
        if (c->check != 0) {
            return 0;
        }
        c->unusedEB = 0;
        if (++c->infoIdx >= c->actCount) {
            c->infoIdx = 0;
            c->combLeft = 0;
            break;
        }
        return 0;
    case 4:
        r = c->rx;
        if (r[2] != 0) {
            c->combLeft = 0;
            return 0;
        }
        q = c->combs + c->infoIdx * 8;
        if (c->combLeft == 0) {
            q[0] = c->combLeft = r[4];
            src = c->rx + 5;
            n = 3;
            {
                u8 *t;
                if (c->infoIdx == 0) {
                    t = c->combs + c->combCount * 8;
                } else {
                    t = *(u8 **)(q - 4) + ((q[-8] + 3) & 0x1FC);
                }
                _padActDst = *(u8 **)(q + 4) = t;
            }
        } else {
            n = 5;
            src = r + 3;
        }
        while (--n != -1) {
            if (c->combLeft == 0) {
                goto done;
            }
            if (_padActDst >= &c->modeCount) {
                c->infoIdx = 0;
                c->combLeft = 0;
                return 0;
            }
            if (*_padActDst != *src) {
                c->check = 0xFFFF;
            }
            {
                u8 **pd = &_padActDst;
                u8 *d = *pd;
                *d = *src++;
                *pd = d + 1;
            }
            c->combLeft--;
        }
        if (c->combLeft != 0) {
            return 0;
        }
    done:
        if (c->check != 0) {
            c->check = 0;
            c->combLeft = 0;
            return 0;
        }
        if (++c->infoIdx >= c->combCount) {
            c->state = 6;
            c->infoStep = 0xFE;
            c->unusedEB = 0;
            return 0;
        }
        c->combLeft = 0;
        c->unusedEB = 0;
        return 0;
    }
    return 1;
}

/* libpad. Prepara la orden 0x43, entrar o salir del modo de configuración. */
void _padCmdParaMode(SioCtx *c, s8 param) {
    c->cmd = 0x43;
    c->cmdArgs = &c->cmdParam;
    c->cmdParam = param;
    c->cmdArgLen = 1;
}

/* libpad. Prepara la orden 0x45. */
void _padCmdQueryModel(SioCtx *c) {
    c->cmd = 0x45;
    c->cmdArgs = 0;
    c->cmdArgLen = 0;
}

/* libpad. Prepara la orden 0x4C. */
void _padCmdQueryMode(SioCtx *c, u8 param) {
    c->cmd = 0x4C;
    c->cmdArgs = &c->cmdParam;
    c->cmdParam = param;
    c->cmdArgLen = 1;
}

/* libpad. Prepara la orden 0x46. */
void _padCmdQueryAct(SioCtx *c, u8 param) {
    c->cmd = 0x46;
    c->cmdArgs = &c->cmdParam;
    c->cmdParam = param;
    c->cmdArgLen = 1;
}

/* libpad. Prepara la orden 0x47. */
void _padCmdQueryComb(SioCtx *c, u8 param) {
    c->cmd = 0x47;
    c->cmdArgs = &c->cmdParam;
    c->cmdParam = param;
    c->cmdArgLen = 1;
}

/* libpad. Prepara la orden 0x4B. */
void _padCmd4B(SioCtx *c) {
    c->cmd = 0x4B;
    c->cmdArgs = 0;
    c->cmdArgLen = 0;
}

/* libpad. Arma una espera con el contador raíz 2. */
__inline__ void _padSetRC2wait(s32 wait) {
    s32 t = *(volatile u16 *)0x1F801120;
    _padRC2wait = wait;
    _padRC2start = t;
}

/* libpad. Comprueba la espera del contador raíz 2. */
s32 _padChkRC2wait(void) {
    u16 c = *(volatile u16 *)0x1F801120;
    s32 t = c;

    if (t < _padRC2start) {
        if (*(volatile u16 *)0x1F801128 != 0) {
            t += *(volatile u16 *)0x1F801128;
        } else {
            t += 0x10000;
        }
    }
    if (*(volatile u16 *)0x1F801124 & 0x200) {
        return t - _padRC2start >= _padRC2wait;
    }
    return (t - _padRC2start) >> 3 >= _padRC2wait;
}

/* libpad. Paso 0 del intercambio: selecciona el mando. */
s32 _padIfSelect(u8 *ctx) {
    s32 r = _padFuncSendAuto((s32)ctx);
    u8 *p = *(u8 **)(ctx + 0x3C);

    _padSendAutoRes = r;
    *p = 0;
    return _padSioRW(ctx, -2);
}

/* libpad. Paso que manda la orden. */
s32 _padIfSendCmd(SioCtx *c) {
    s32 r;

    if ((_padSioChan == _padChanStart) && (_padGunExec != 0)) {
        _padFuncGetGunPos();
        _padFuncSetGunPort();
    }
    if (_padSendAutoRes != 0) {
        _padFuncSendAuto(c->subCtx);
        _padFuncSendAuto(c->subCtx + 0xF0);
    }
    if (((volatile SioCtx *) c)->cmd == 0) {
        r = _padSioRW2(c, 0x42);
    } else {
        r = _padSioRW2(c, c->cmd);
    }
    return r;
}

/* libpad. Paso que lee el identificador y la longitud de la respuesta. */
s32 _padIfRecvId(SioCtx *c) {
    s32 len;
    s32 txd;
    s32 r;

    if (_padSendAutoRes == 0) {
        goto block_2;
    }
    _padFuncSendAuto(c->subCtx + 0x1E0);
    _padFuncSendAuto(c->subCtx + 0x2D0);
block_2:
    txd = 0;
    if (c->cmd != 0) {
        goto block_4;
    }
    txd = _padModeMtap;
block_4:
    r = _padSioRW2(c, txd);
    if (r < 0) {
        return r;
    }
    len = (r & 0xF) * 2;
    _padRestBytes = len;
    r = 0;
    if (len != 0) {
        return r;
    }
    _padRestBytes = 0x20;
    r = 0;
    return r;
}

/* La cola va en asm: el original roba el `move v0,v1` del destino para el hueco del `beq`, que escribe
   el registro que lee el salto; el reorg de gcc 2.7.2 no lo hace (S22, S24). Con PORTABLE, en C (CD1). */

/* libpad. Paso que espera el 0x5A. */
s32 _padIfRecv5A(SioCtx *c) {
    s32 v;
    MATCH_REG(s32, r, "$3");
    s32 mtap = 0;

    if ((_padModeMtap != 0) && ((v = *c->rx) >> 4 == 8)) {
        mtap = c->cmd == 0;
    }
    _padMtapReply = mtap;
    if (mtap == 0) {
        _padFuncCurrLimit(c);
    }
    r = _padSioRW2(c, _padFuncGetTxd(c, _padMtapReply) & 0xFF);
#ifndef PORTABLE
    {
        register s32 ret asm("$2");

        __asm__(".set noreorder\n\t"
                "li $2, 0x5A\n\t"
                "beq $3, $2, 1f\n\t"
                "move $2, $3\n\t"
                "beqz $3, 1f\n\t"
                "nop\n\t"
                "bgez $3, 1f\n\t"
                "li $2, -4\n\t"
                "move $2, $3\n"
                "1:\n\t"
                ".set reorder"
                : "=r"(ret) : "r"(r));
        return ret;
    }
#else
    /* 0x5A, 0 o un error (negativo) se devuelven tal cual; otra respuesta, -4. */
    if (r > 0 && r != 0x5A) {
        r = -4;
    }
    return r;
#endif
}

/* libpad. Recibe la respuesta del mando, la del multitap con sus cuatro puertos si lo hay. Negativo si falla el puerto serie. */
s32 _padIfRecvData(SioCtx *c) {
    int ret;
    int mode;
    int sel;
    u8 *p;

    if (_padMtapReply != 0) {
        _padFuncCurrLimit();
    }
    mode = _padMtapReply;
    if (mode != 0) {
        int i;

        for (i = -1; i < 4; i++) {
            if (--_padRestBytes <= 0) {
                break;
            }
            if (i >= 0) {
                _padFuncCurrLimit(*(u8 **)((u8 *)c + 0xC) + i * 0xF0);
            }
            ret = _padSioRW2(c, (u8)_padFuncGetTxd(c, 1));
            if (ret < 0) {
                return ret;
            }
            _padSetRC2wait(0x3C);
            if (!_padClrIntSio0()) {
                return -3;
            }
        }
    }
    p = NULL;
    sel = _padSioChan == 0;
    while (_padRestBytes >= 2) {
        if (_padFixResult[sel] < 0) {
            break;
        }
        if (_padFixResult[sel] > 0) {
            p = *(u8 **)(_padInfoDir + sel * 0xF0 + 0xC) + _padFixResult[sel] * 0xF0 - 0xF0;
            _padFuncRecvAuto(p);
        }
        switch (_padFixResult[sel]) {
        case 4:
            _padFixResult[sel] = 3;
            break;
        case 3:
            _padFuncRecvAuto(p - 0xF0);
            _padFixResult[sel] = 1;
            break;
        case 0:
        case 1:
            p = _padInfoDir + sel * 0xF0;
            _padFuncRecvAuto(p);
            _padFuncClrCmdNo(p);
            _padFixResult[sel] = -1;
            break;
        }
        ret = _padSioRW(c, (u8)_padFuncGetTxd(c, mode));
        if (ret < 0) {
            return ret;
        }
        _padSetRC2wait(0x3C);
        if (!_padClrIntSio0()) {
            return -3;
        }
        _padRestBytes--;
    }
    while (--_padRestBytes > 0) {
        ret = _padSioRW(c, (u8)_padFuncGetTxd(c, mode));
        if (ret < 0) {
            return ret;
        }
        if (_padSioRegs->baud != 0x22) {
            _padSetRC2wait(0x3C);
            if (!_padClrIntSio0()) {
                return -3;
            }
        }
    }
    _padWaitRXready();
    c->rx[c->n++] = _padSioRegs->data;
    _padFuncNextPort(0);
    return 0;
}

ASM_PAD(2);
