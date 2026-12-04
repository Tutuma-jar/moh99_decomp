#include "shell.h"

extern volatile s32 _mc_sw_ioe;

/* libmcrd. Manejador de evento. Fin de E/S (BIOS). */
s32 funcEvSpIOE(void) {
    _mc_sw_ioe = 1;
    return 0;
}

extern volatile s32 _mc_sw_error;

/* libmcrd. Manejador de evento. Error (BIOS). */
s32 funcEvSpError(void) {
    _mc_sw_error = 1;
    return 0;
}

extern volatile s32 _mc_sw_timeout;

/* libmcrd. Manejador de evento. Tiempo agotado (BIOS). */
s32 funcEvSpTimeout(void) {
    _mc_sw_timeout = 1;
    return 0;
}

extern volatile s32 _mc_sw_new;

/* libmcrd. Manejador de evento. Tarjeta nueva (BIOS). */
s32 funcEvSpNewcard(void) {
    _mc_sw_new = 1;
    return 0;
}

extern volatile s32 _mc_hw_ioe;

/* libmcrd. Manejador de evento. Fin de E/S (hardware). */
s32 funcEvSpIOEx(void) {
    _mc_hw_ioe = 1;
    return 0;
}

extern volatile s32 _mc_hw_error;

/* libmcrd. Manejador de evento. Error (hardware). */
s32 funcEvSpErrorx(void) {
    _mc_hw_error = 1;
    return 0;
}

extern volatile s32 _mc_hw_timeout;

/* libmcrd. Manejador de evento. Tiempo agotado (hardware). */
s32 funcEvSpTimeoutx(void) {
    _mc_hw_timeout = 1;
    return 0;
}

extern volatile s32 _mc_hw_new;

/* libmcrd. Manejador de evento. Tarjeta nueva (hardware). */
s32 funcEvSpNewcardx(void) {
    _mc_hw_new = 1;
    return 0;
}

s32 EnableEvent(s32);
s32 EnterCriticalSection();
s32 ExitCriticalSection();
s32 OpenEvent(s32, s32, s32, s32 (*)());
void _clr_card_event(void);
s32 TestEvent(s32);
extern s32 _mc_ev_sw_ioe_fd;
extern s32 _mc_ev_sw_error_fd;
extern s32 _mc_ev_sw_timeout_fd;
extern s32 _mc_ev_sw_new_fd;
extern s32 _mc_ev_hw_ioe_fd;
extern s32 _mc_ev_hw_error_fd;
extern s32 _mc_ev_hw_timeout_fd;
extern s32 _mc_ev_hw_new_fd;

/* libmcrd. Abre y habilita los ocho eventos de tarjeta. */
void _card_start(void) {
    s32 wasOn = EnterCriticalSection();

    _mc_ev_sw_ioe_fd = OpenEvent(0xF4000001, 4, 0x1000, funcEvSpIOE);
    _mc_ev_sw_error_fd = OpenEvent(0xF4000001, 0x8000, 0x1000, funcEvSpError);
    _mc_ev_sw_timeout_fd = OpenEvent(0xF4000001, 0x100, 0x1000, funcEvSpTimeout);
    _mc_ev_sw_new_fd = OpenEvent(0xF4000001, 0x2000, 0x1000, funcEvSpNewcard);
    _mc_ev_hw_ioe_fd = OpenEvent(0xF0000011, 4, 0x1000, funcEvSpIOEx);
    _mc_ev_hw_error_fd = OpenEvent(0xF0000011, 0x8000, 0x1000, funcEvSpErrorx);
    _mc_ev_hw_timeout_fd = OpenEvent(0xF0000011, 0x100, 0x1000, funcEvSpTimeoutx);
    _mc_ev_hw_new_fd = OpenEvent(0xF0000011, 0x2000, 0x1000, funcEvSpNewcardx);
    EnableEvent(_mc_ev_sw_ioe_fd);
    EnableEvent(_mc_ev_sw_error_fd);
    EnableEvent(_mc_ev_sw_timeout_fd);
    EnableEvent(_mc_ev_sw_new_fd);
    EnableEvent(_mc_ev_hw_ioe_fd);
    EnableEvent(_mc_ev_hw_error_fd);
    EnableEvent(_mc_ev_hw_timeout_fd);
    EnableEvent(_mc_ev_hw_new_fd);
    _clr_card_event();
    if (wasOn == 1) {
        ExitCriticalSection();
    }
}

s32 CloseEvent(s32);

/* libmcrd. Cierra los ocho eventos de tarjeta. */
void _card_stop(void) {
    s32 wasOn = EnterCriticalSection();

    CloseEvent(_mc_ev_sw_ioe_fd);
    CloseEvent(_mc_ev_sw_error_fd);
    CloseEvent(_mc_ev_sw_timeout_fd);
    CloseEvent(_mc_ev_sw_new_fd);
    CloseEvent(_mc_ev_hw_ioe_fd);
    CloseEvent(_mc_ev_hw_error_fd);
    CloseEvent(_mc_ev_hw_timeout_fd);
    CloseEvent(_mc_ev_hw_new_fd);
    if (wasOn == 1) {
        ExitCriticalSection();
    }
}


/* libmcrd. Consume los eventos pendientes y pone a cero sus banderas. */
void _clr_card_event(void) {
    TestEvent(_mc_ev_sw_ioe_fd);
    TestEvent(_mc_ev_sw_error_fd);
    TestEvent(_mc_ev_sw_timeout_fd);
    TestEvent(_mc_ev_sw_new_fd);
    TestEvent(_mc_ev_hw_ioe_fd);
    TestEvent(_mc_ev_hw_error_fd);
    TestEvent(_mc_ev_hw_timeout_fd);
    TestEvent(_mc_ev_hw_new_fd);
    _mc_sw_ioe = _mc_sw_error = _mc_sw_timeout = _mc_sw_new = 0;
    _mc_hw_ioe = _mc_hw_error = _mc_hw_timeout = _mc_hw_new = 0;
}

/* libmcrd. Espera un evento del primer grupo y devuelve sus banderas >> 1 (0 fin de E/S, 1 error, 2 tiempo agotado,
   4 tarjeta nueva); pone a cero las suyas y hace TestEvent de los cuatro eventos del segundo grupo (sus
   banderas quedan). */
s32 _get_card_event(void) {
    s32 r;

    do {
        r = _mc_sw_ioe + _mc_sw_error * 2 + _mc_sw_timeout * 4 + _mc_sw_new * 8;
    } while (r == 0);
    TestEvent(_mc_ev_hw_ioe_fd);
    TestEvent(_mc_ev_hw_error_fd);
    TestEvent(_mc_ev_hw_timeout_fd);
    TestEvent(_mc_ev_hw_new_fd);
    _mc_sw_ioe = _mc_sw_error = _mc_sw_timeout = _mc_sw_new = 0;
    return r >> 1;
}

/* libmcrd. Espera un evento del segundo grupo y devuelve sus banderas >> 1 (0 fin de E/S, 1 error, 2 tiempo agotado,
   4 tarjeta nueva); pone a cero las suyas y hace TestEvent de los cuatro eventos del primer grupo (sus
   banderas quedan). */
s32 _get_card_event_x(void) {
    s32 r;

    do {
        r = _mc_hw_ioe + _mc_hw_error * 2 + _mc_hw_timeout * 4 + _mc_hw_new * 8;
    } while (r == 0);
    TestEvent(_mc_ev_sw_ioe_fd);
    TestEvent(_mc_ev_sw_error_fd);
    TestEvent(_mc_ev_sw_timeout_fd);
    TestEvent(_mc_ev_sw_new_fd);
    _mc_hw_ioe = _mc_hw_error = _mc_hw_timeout = _mc_hw_new = 0;
    return r >> 1;
}

/* libmcrd. Banderas del primer grupo de eventos, sin esperar. */
s32 _chk_card_event(void) {
    return _mc_sw_ioe + (_mc_sw_error * 2) + (_mc_sw_timeout * 4) + (_mc_sw_new * 8);
}

/* libmcrd. Banderas del segundo grupo de eventos, sin esperar. */
s32 _chk_card_event_x(void) {
    return _mc_hw_ioe + (_mc_hw_error * 2) + (_mc_hw_timeout * 4) + (_mc_hw_new * 8);
}
