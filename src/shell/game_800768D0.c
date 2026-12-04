#include "shell.h"

void *MemCardCallback(void *cb);
s32 UserFuncOpen();
s32 printf();
s32 strcat();
s32 open();
s32 close();
void VSyncCallbacks();
void _make_file_discrpt(s32 n, char *buf);
s32 _card_exist_back(), _card_accept_back(), _card_read_data(), _card_write_data(), _card_read_file(), _card_write_file();
extern void *_mc_savedCallback;
extern u8 s_McErr_EventOpen[], s_McErr_FileOpen[], s_McErr_FileNotOpen[], s_McErr_SizeAlign[], s_McErr_OffsetAlign[], s_McErr_Busy[];
extern CardState g_CardState;
extern CardEvt g_CardEvt;
extern s32 _mc_readData_retry, _mc_writeData_retry, _mc_readFile_unused, _mc_writeFile_unused;
s32 _card_format2(), _card_clear(), lseek(), read(), write();
s32 _rslt_to_code(s32 err);
s32 _card_info(), _card_load();
extern s32 _mc_accept_unused1, _mc_accept_retry, _mc_accept_unused2, _mc_accept_ev, _mc_accept_isNew;
extern u8 s_McErr[];
extern s32 _mc_exist_retry, _mc_exist_ev, _mc_exist_absent;
extern u32 _mc_exist_idle;
s32 firstfile(), nextfile(), MemCardSync();
s32 _clr_card_event(), _chk_card_event(), _get_card_event(), _chk_card_event_x(), _get_card_event_x();

/* libmcrd. Quita el callback de usuario y lo guarda (nadie la llama). */
void PushCallbackFunc(void) {
    _mc_savedCallback = MemCardCallback(0);
}

/* libmcrd. Repone el callback guardado (nadie la llama). */
void PullCallbackFunc(void) {
    MemCardCallback(_mc_savedCallback);
}

/* libmcrd. Devuelve el bloque de estado. */
CardState *McrdGetGlobalStructure(void) {
    return &g_CardState;
}

void UserFuncInit();
void _card_start(void);
void _callback_handler(void);

/* libmcrd. Pone el estado a cero, abre los eventos de tarjeta e instala la tarea de VSync. */
void MemCardStart(void) {
    g_CardState.changed = 0;
    g_CardState.callback = NULL;
    UserFuncInit();
    g_CardState.cmd = 0;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.idle[0] = g_CardState.idle[1] = 0;
    g_CardState.fd = -1;
    g_CardState.absent[0] = g_CardState.absent[1] = 1;
    _card_start();
    VSyncCallbacks(7, _callback_handler);
}

void _card_stop(void);

/* libmcrd. Espera a que acabe la orden en curso, quita la tarea de VSync y cierra los eventos. */
void MemCardStop(void) {
    while (g_CardState.cmd != 0);
    VSyncCallbacks(7, 0);
    _card_stop();
}

/* libmcrd. Lanza la comprobación de presencia de tarjeta en el puerto. */
s32 MemCardExist(s32 chan) {
    if (g_CardState.cmd > 0) {
        printf(s_McErr_EventOpen);
        return 0;
    }
    g_CardState.cmd = 1;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.chan = chan;
    UserFuncOpen(_card_exist_back);
    return 1;
}

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_EventOpen);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr);


/* libmcrd. Tarea por pasos de MemCardExist. */
s32 _card_exist_back(s32 *step) {
    switch (*step) {
    case 0:
        _mc_exist_ev = 0;
        _mc_exist_retry = 0;
        *step = 10;
        _mc_exist_idle = g_CardState.idle[g_CardState.chan >> 4];
        g_CardState.idle[g_CardState.chan >> 4] = 0;
    case 10:
        _clr_card_event();
        _card_info(g_CardState.chan);
        (*step)++;
        break;
    case 11:
        if (_chk_card_event() == 0) {
            return 0;
        }
        _mc_exist_ev = _get_card_event();
        _mc_exist_absent = g_CardState.absent[g_CardState.chan >> 4];
        switch (_mc_exist_ev) {
        case 4:
            if (_mc_exist_absent == 0 && _mc_exist_idle < 0x80) {
                _clr_card_event();
                _card_clear(g_CardState.chan);
                *step = 21;
                break;
            }
            g_CardState.absent[g_CardState.chan >> 4] = 1;
            g_CardState.result = _rslt_to_code(_mc_exist_ev);
            return 1;
        case 0:
            if (!(g_CardState.changed & (1 << g_CardState.chan))) {
                _mc_exist_ev = 4;
            }
            g_CardState.absent[g_CardState.chan >> 4] = 0;
            g_CardState.result = _rslt_to_code(_mc_exist_ev);
            return 1;
        case 2:
            if (++_mc_exist_retry < 3) {
                *step = 10;
                break;
            }
            g_CardState.absent[g_CardState.chan >> 4] = 1;
            g_CardState.result = _rslt_to_code(2);
            return 1;
        case 1:
            if (++_mc_exist_retry < 0x11) {
                *step = 10;
                break;
            }
            g_CardState.result = _rslt_to_code(1);
            g_CardState.absent[g_CardState.chan >> 4] = 0;
            return 1;
        default:
            g_CardState.result = _rslt_to_code(_mc_exist_ev);
            g_CardState.absent[g_CardState.chan >> 4] = 0;
            return 1;
        }
        break;
    case 21:
        if (_chk_card_event_x() == 0) {
            return 0;
        }
        _get_card_event_x();
        *step = 0;
        break;
    default:
        printf(s_McErr);
        break;
    }
    return 0;
}

/* libmcrd. Lanza la comprobación y aceptación de la tarjeta del puerto. */
__inline__ s32 MemCardAccept(s32 chan) {
    if (g_CardState.cmd > 0) {
        printf(s_McErr_EventOpen);
        return 0;
    }
    g_CardState.cmd = 2;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.chan = chan;
    UserFuncOpen(_card_accept_back);
    return 1;
}


/* libmcrd. Tarea por pasos de MemCardAccept. */
s32 _card_accept_back(s32 *step) {
    s32 r;

    switch (*step) {
    case 0:
        _mc_accept_retry = 0;
        _mc_accept_unused2 = 0;
        _mc_accept_unused1 = 0;
        _mc_accept_isNew = 0;
        _mc_accept_ev = 0;
        (*step)++;
    case 1:
        UserFuncOpen(_card_exist_back);
        *step = 10;
        break;
    case 10:
        switch (g_CardState.result) {
        case 3:
            _mc_accept_isNew = 1;
            g_CardState.changed |= 1 << g_CardState.chan;
            _clr_card_event();
            _card_clear(g_CardState.chan);
            *step = 21;
            break;
        case 0:
            *step = 30;
            break;
        case 1:
            return 1;
        default:
            return 1;
        }
        break;
    case 21:
        if (_chk_card_event_x() == 0) {
            break;
        }
        _get_card_event_x();
        *step = 30;
    case 30:
        _clr_card_event();
        _card_load(g_CardState.chan);
        (*step)++;
        break;
    case 31:
        if (_chk_card_event() == 0) {
            return 0;
        }
        _mc_accept_ev = _get_card_event();
        switch (_mc_accept_ev) {
        case 0:
            r = _mc_accept_isNew ? 3 : 0;
            g_CardState.result = r;
            return 1;
        case 4:
            _clr_card_event();
            _card_info(g_CardState.chan);
            *step = 50;
            break;
        case 2:
            *step = 1;
            break;
        case 1:
            if (++_mc_accept_retry < 0x11) {
                *step = 30;
                break;
            }
        default:
            g_CardState.result = _rslt_to_code(_mc_accept_ev);
            return 1;
        }
        break;
    case 50:
        if (_chk_card_event() == 0) {
            return 0;
        }
        r = _get_card_event();
        _mc_accept_ev = r;
        if (r == 0) {
            g_CardState.result = 4;
            return 1;
        }
        *step = 1;
        break;
    }
    return 0;
}

/* libmcrd. Cierra el archivo abierto. */
void MemCardClose(void) {
    if (g_CardState.fd >= 0) {
        close(g_CardState.fd);
        g_CardState.fd = -1;
    }
}

/* libmcrd. Lanza la lectura de datos del archivo abierto. */
s32 MemCardReadData(s32 buf, s32 offset, s32 len) {
    if (g_CardState.fd < 0) {
        printf(s_McErr_FileNotOpen);
        return 0;
    }
    if (g_CardState.cmd > 0) {
        printf(s_McErr_EventOpen);
        return 0;
    }
    if (len & 0x7F) {
        printf(s_McErr_SizeAlign);
        return 0;
    }
    if (offset & 0x7F) {
        printf(s_McErr_OffsetAlign);
        return 0;
    }
    g_CardState.cmd = 5;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.offset = offset;
    g_CardState.buf = buf;
    g_CardState.len = len;
    UserFuncOpen(_card_read_data);
    return 1;
}

s32 _chk_card_event(void);
s32 _chk_card_event_x(void);
s32 _get_card_event_x(void);

/* libmcrd. Tarea por pasos de MemCardReadData. */
s32 _card_read_data(s32 *step) {
    s32 r;

    switch (*step) {
    case 0:
        _mc_readData_retry = 0;
        *step = 10;
        UserFuncOpen(_card_exist_back);
        return 0;
    case 10:
        if (g_CardState.result != 0) {
            return 1;
        }
        while (lseek(g_CardState.fd, g_CardState.offset, 0) != g_CardState.offset);
        _clr_card_event();
        while (read(g_CardState.fd, g_CardState.buf, g_CardState.len) != 0);
        *step = 30;
        break;
    case 30:
        if (_chk_card_event() == 0) {
            return 0;
        }
        r = _get_card_event();
        if (r != 0) {
            if (++_mc_readData_retry < 4) {
                *step = 10;
                break;
            }
            if (r == 4) {
                _clr_card_event();
                _card_clear(g_CardState.chan);
                *step = 32;
                break;
            }
        }
        g_CardState.result = _rslt_to_code(r);
        return 1;
    case 32:
        if (_chk_card_event_x() == 0) {
            return 0;
        }
        _get_card_event_x();
        *step = 0;
        break;
    }
    return 0;
}

/* libmcrd. Lanza la escritura de datos en el archivo abierto. */
s32 MemCardWriteData(s32 buf, s32 offset, s32 len) {
    if (g_CardState.fd < 0) {
        printf(s_McErr_FileNotOpen);
        return 0;
    }
    if (g_CardState.cmd > 0) {
        printf(s_McErr_EventOpen);
        return 0;
    }
    if (len & 0x7F) {
        printf(s_McErr_SizeAlign);
        return 0;
    }
    if (offset & 0x7F) {
        printf(s_McErr_OffsetAlign);
        return 0;
    }
    g_CardState.cmd = 6;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.offset = offset;
    g_CardState.buf = buf;
    g_CardState.len = len;
    UserFuncOpen(_card_write_data);
    return 1;
}

s32 _chk_card_event(void);
s32 _chk_card_event_x(void);
s32 _get_card_event_x(void);

/* libmcrd. Tarea por pasos de MemCardWriteData. */
s32 _card_write_data(s32 *step) {
    s32 r;

    switch (*step) {
    case 0:
        _mc_writeData_retry = 0;
        UserFuncOpen(_card_exist_back);
        *step = 10;
        break;
    case 10:
        if (g_CardState.result != 0) {
            return 1;
        }
        while (lseek(g_CardState.fd, g_CardState.offset, 0) != g_CardState.offset);
        _clr_card_event();
        while (write(g_CardState.fd, g_CardState.buf, g_CardState.len) != 0);
        *step = 30;
        break;
    case 30:
        if (_chk_card_event() == 0) {
            return 0;
        }
        r = _get_card_event();
        if (r != 0) {
            if (++_mc_writeData_retry < 4) {
                *step = 10;
                break;
            }
            if (r == 4) {
                _clr_card_event();
                _card_clear(g_CardState.chan);
                *step = 32;
                break;
            }
        }
        g_CardState.result = _rslt_to_code(r);
        return 1;
    case 32:
        if (_chk_card_event_x() == 0) {
            return 0;
        }
        _get_card_event_x();
        *step = 0;
        break;
    }
    return 0;
}

/* libmcrd. Abre un archivo por nombre y lanza su lectura. */
s32 MemCardReadFile(s32 chan, s32 name, s32 buf, s32 offset, s32 len) {
    if (g_CardState.cmd > 0) {
        printf(s_McErr_Busy);
        return 0;
    }
    if (g_CardState.fd >= 0) {
        printf(s_McErr_FileOpen);
        return 0;
    }
    if (len & 0x7F) {
        printf(s_McErr_SizeAlign);
        return 0;
    }
    if (offset & 0x7F) {
        printf(s_McErr_OffsetAlign);
        return 0;
    }
    _make_file_discrpt(chan, g_CardState.path);
    strcat(g_CardState.path, name);
    g_CardState.cmd = 3;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.offset = offset;
    g_CardState.buf = buf;
    g_CardState.len = len;
    g_CardState.chan = chan;
    UserFuncOpen(_card_read_file);
    return 1;
}


/* libmcrd. Tarea por pasos de MemCardReadFile. */
s32 _card_read_file(s32 *step) {
    switch (*step) {
    case 0:
        _mc_readFile_unused = 0;
        UserFuncOpen(_card_exist_back);
        *step = 10;
        break;
    case 10:
        if (g_CardState.result != 0) {
            return 1;
        }
        g_CardState.fd = open(g_CardState.path, 0x8001);
        if (g_CardState.fd < 0) {
            g_CardState.result = 5;
            return 1;
        }
    case 11:
        *step = 20;
        UserFuncOpen(_card_read_data);
        break;
    case 20:
        close(g_CardState.fd);
        g_CardState.fd = -1;
        return 1;
    }
    return 0;
}

/* libmcrd. Abre un archivo por nombre y lanza su escritura. */
s32 MemCardWriteFile(s32 chan, s32 name, s32 buf, s32 offset, s32 len) {
    if (g_CardState.cmd > 0) {
        printf(s_McErr_Busy);
        return 0;
    }
    if (g_CardState.fd >= 0) {
        printf(s_McErr_FileOpen);
        return 0;
    }
    if (len & 0x7F) {
        printf(s_McErr_SizeAlign);
        return 0;
    }
    if (offset & 0x7F) {
        printf(s_McErr_OffsetAlign);
        return 0;
    }
    _make_file_discrpt(chan, g_CardState.path);
    strcat(g_CardState.path, name);
    g_CardState.cmd = 4;
    g_CardState.result = 0;
    g_CardState.done = 0;
    g_CardState.offset = offset;
    g_CardState.buf = buf;
    g_CardState.len = len;
    g_CardState.chan = chan;
    UserFuncOpen(_card_write_file);
    return 1;
}


/* libmcrd. Tarea por pasos de MemCardWriteFile. */
s32 _card_write_file(s32 *step) {
    switch (*step) {
    case 0:
        _mc_writeFile_unused = 0;
        UserFuncOpen(_card_exist_back);
        *step = 10;
        break;
    case 10:
        if (g_CardState.result != 0) {
            return 1;
        }
        g_CardState.fd = open(g_CardState.path, 0x8001);
        if (g_CardState.fd < 0) {
            g_CardState.result = 5;
            return 1;
        }
    case 11:
        *step = 20;
        UserFuncOpen(_card_write_data);
        break;
    case 20:
        close(g_CardState.fd);
        g_CardState.fd = -1;
        return 1;
    }
    return 0;
}

typedef struct DirEnt { char name[20]; s32 attr; s32 size; struct DirEnt *next; s32 head; char system[4]; } DirEnt;

/* libmcrd. Lee las entradas de directorio que casan con el patrón. */
s32 MemCardGetDirentry(s32 port, s32 name, DirEnt *out, s32 *count, s32 skip, s32 max) {
    char path[32];
    DirEnt d;
    s32 err;
    s32 retry, i, n;
    s32 r;

    if (g_CardState.cmd != 0) {
        printf(s_McErr_Busy);
        return -1;
    }
    _make_file_discrpt(port, path);
    strcat(path, name);
    n = 0;
    err = 0;
    retry = 0;
    g_CardState.changed |= 1 << port;
    for (i = 0; i < skip + max; i++) {
        if (i == 0) {
            while (1) {
                _clr_card_event();
                r = firstfile(path, &d);
                if (r != 0) {
                    break;
                }
                err = _rslt_to_code(_get_card_event_x());
                if (err == 0) {
                    break;
                }
                if (++retry >= 4) {
                    _mc_savedCallback = MemCardCallback(0);
                    MemCardAccept(port);
                    MemCardSync(0, 0, &err);
                    MemCardCallback(_mc_savedCallback);
                    return err;
                }
            }
        } else {
            r = nextfile(&d);
        }
        if (r == 0) {
            break;
        }
        if (i >= skip && out != NULL) {
            out[n++] = d;
        }
    }
    if (count != NULL) {
        *count = n;
    }
    return 0;
}

/* libmcrd. Cambia el callback de fin de orden y devuelve el anterior. */
void *MemCardCallback(void *cb) {
    void *old = g_CardState.callback;

    g_CardState.callback = cb;
    return old;
}

/* libmcrd. Espera o consulta el fin de la orden en curso y devuelve orden y resultado. */
s32 MemCardSync(s32 mode, s32 *cmd, s32 *result) {
    s32 curCmd, curResult;

    if (g_CardState.cmd == 0 && g_CardState.done == 0) {
        return -1;
    }
    curCmd = g_CardState.cmd;
    curResult = g_CardState.result;
    if (mode == 0) {
        while (g_CardState.done == 0);
        if (result != NULL) {
            *result = g_CardEvt.result;
        }
        if (cmd != NULL) {
            *cmd = g_CardEvt.cmd;
        }
        g_CardState.done = 0;
        return 1;
    }
    if (g_CardState.done == 0) {
        if (result != NULL) {
            *result = curResult;
        }
        if (cmd != NULL) {
            *cmd = curCmd;
        }
        return 0;
    }
    if (result != NULL) {
        *result = g_CardEvt.result;
    }
    if (cmd != NULL) {
        *cmd = g_CardEvt.cmd;
    }
    g_CardState.done = 0;
    return 1;
}

s32 _card_create2();

/* libmcrd. Crea un archivo de N bloques. */
s32 MemCardCreateFile(s32 chan, s32 name, s32 blocks) {
    char path[32];
    s32 r;

    if (g_CardState.cmd != 0) {
        printf(s_McErr_Busy);
        return -1;
    }
    _make_file_discrpt(chan, path);
    strcat(path, name);
    g_CardState.changed |= 1 << chan;
    while ((r = _card_create2(chan, name, blocks)) != 0) {
        if (r == -1) {
            return 7;
        }
        if (r == -2) {
            return 4;
        }
        if (r == -3) {
            return 6;
        }
        if (r == 4) {
            return 2;
        }
        return _rslt_to_code(r);
    }
    return 0;
}

/* libmcrd. Formatea la tarjeta del puerto `chan` (lo pasa tal cual a _card_format2). */
s32 MemCardFormat(s32 chan) {
    s32 r;

    if (g_CardState.cmd != 0) {
        printf(s_McErr_Busy);
        return -1;
    }
    r = _card_format2(chan);
    switch (r) {
    case 4:
        return 2;
    default:
        return _rslt_to_code(r);
    case 0:
        return 0;
    }
}

/* libmcrd. Traduce el error de bajo nivel al resultado de la biblioteca. */
s32 _rslt_to_code(s32 err) {
    s32 ret = 0;

    switch (err) {
    case 0:
        break;
    case 2:
        ret = 1;
        break;
    case 4:
        ret = 3;
        break;
    case 1:
        ret = 2;
        break;
    default:
        ret = err | 0x8000;
        break;
    }
    return ret;
}

s32 UserFuncComplete();
void UserFuncExecute();

/* libmcrd. Tarea de VSync. Ejecuta un paso de la orden en curso y, al acabar, deja el resultado y llama al callback. */
void _callback_handler(void) {
    if (UserFuncComplete() == 0) {
        UserFuncExecute();
        if (UserFuncComplete() != 0) {
            g_CardState.done = 1;
            g_CardEvt.cmd = g_CardState.cmd;
            g_CardEvt.result = g_CardState.result;
            g_CardState.cmd = 0;
            g_CardState.result = 0;
            if (g_CardState.callback != NULL) {
                g_CardState.callback(g_CardEvt.cmd, g_CardEvt.result);
            }
        }
    }
    g_CardState.idle[0] += 1;
    g_CardState.idle[1] += 1;
}

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_FileOpen);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_FileNotOpen);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_SizeAlign);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_OffsetAlign);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McErr_Busy);

INCLUDE_RODATA("asm/shell/nonmatchings/game_800768D0", s_McDevice);

typedef struct { char c[6]; } Str6;
extern Str6 s_McDevice;

/* libmcrd. Escribe el nombre de dispositivo buXY: del puerto. */
void _make_file_discrpt(s32 n, char *buf) {
    *(Str6 *)buf = s_McDevice;
    buf[2] = n / 16 + '0';
    buf[3] = n % 16 + '0';
}
