/* Música por CD con dos medios búferes en la SPU. */
#include "game.h"

s32 SpuSetIRQ(s32);
s32 SpuSetIRQAddr(s32);
s32 SpuSetTransferCallback(s32);
s32 SpuSetTransferMode(s32);
s32 SpuSetVoiceLoopStartAddr(s32, s32);
void Music_KeyOn(s32 voice);
extern s32 g_SavedSpuTransferCb;
extern void (*g_SavedSpuIrqCb)(void);
extern u8 g_MusicBuf[];

/* Reserva en la RAM de sonido los dos medios búferes (0x5000 cada uno) de la música. */
void Music_AllocSpu() {

    g_MusicStream.buf = 0;
    g_MusicStream.addr[0] = g_SpuAllocNext;
    g_MusicStream.addr[1] = g_SpuAllocNext + 0x5000;
    g_SpuAllocNext += 0xA000;
}

INCLUDE_RODATA("asm/level/nonmatchings/music", s_ReplayingAudio);

extern char s_ReplayingAudio[];

/* Callback de fin de transferencia a la SPU: una de cada dos (al volver al principio del búfer de RAM) pide 0x14
   sectores más al CD; cerca del final del fichero lo rebobina; y rearma la IRQ. */
void Music_OnTransfer(void) {
    if (g_MusicStream.cur != g_MusicStream.buf) {
        g_MusicStream.cur = g_MusicStream.buf;
        if (g_CdStreams[1].size - g_CdStreams[1].done < 0x14) {
            printf(s_ReplayingAudio, g_FrameCount);
            Music_Rewind();
        } else {
            CdStream_Refill(1, 0x14);
        }
    } else {
        if (g_CdStreams[1].size - g_CdStreams[1].done < 0x14) {
            Music_Rewind();
        }
        g_MusicStream.cur += 0x5000;
    }
    g_MusicLeft -= 0x5000;
    SpuSetIRQ(1);
}

/* IRQ de la SPU (la voz entra en un medio búfer): apunta la transferencia al otro medio búfer, mueve la IRQ y avisa a
 * MainLoop (g_MusicIrq), que sube el tramo siguiente con SpuWrite. */
void Music_OnIrq(void) {
    g_MusicIrq = 1;
    SpuSetIRQ(0);
    SpuSetTransferStartAddr(g_MusicStream.addr[g_MusicStream.half]);
    SpuSetIRQAddr(g_MusicStream.addr[g_MusicStream.half] + 0x20);
    g_MusicStream.half ^= 1;
}

INCLUDE_RODATA("asm/level/nonmatchings/music", s_AudioReadFailed);

extern char s_AudioReadFailed[];

/* Abre el fichero de música como flujo 1, llena los dos medios búferes y arranca la voz 0 en bucle. */
s32 Music_Start(char *name) {
    s32 n;

    SpuSetIRQ(0);
    SpuSetTransferMode(1);
    g_MusicStream.half = 0;
    if (g_MusicStream.buf == NULL) {
        g_MusicStream.buf = g_MusicBuf;
    }
    /* Abre la pista, reintentando sin fin, y espera a que lleguen los primeros sectores. */
    while (CdStream_Open(name, 1, 0x14, g_MusicStream.buf) == 0) {
        printf(s_AudioReadFailed);
        DsClose();
        CdStream_Init();
    }
    n = g_CdStreams[1].file->size;
    g_MusicStream.cur = g_MusicStream.buf;
    g_MusicStream.size = n;
    g_MusicLeft = n;
    Cd_WaitRead();
    SpuSetTransferCallback(0);
    /* Los dos medios búferes de la SPU (20 KB cada uno); el último bloque del segundo se marca para volver al
       principio, así la voz suena en bucle sobre los dos. */
    SpuSetTransferStartAddr(g_MusicStream.addr[0]);
    SpuWrite(g_MusicStream.cur, 0x5000);
    g_MusicStream.cur += 0x5000;
    g_MusicLeft -= 0x5000;
    SpuIsTransferCompleted(1);
    SpuSetTransferStartAddr(g_MusicStream.addr[1]);
    g_MusicStream.cur[0x4FF1] = 3;
    SpuWrite(g_MusicStream.cur, 0x5000);
    g_MusicStream.cur = g_MusicStream.buf;
    g_MusicLeft -= 0x5000;
    SpuIsTransferCompleted(1);
    /* Sigue leyendo del CD; la interrupción de la SPU al pasar por el segundo medio búfer avisa (Music_OnIrq) para
       que MainLoop suba el tramo siguiente. */
    CdStream_Refill(1, 0x14);
    SpuSetTransferMode(0);
    SpuSetIRQCallback(Music_OnIrq);
    SpuSetTransferCallback((s32)Music_OnTransfer);
    SpuSetVoiceLoopStartAddr(0, g_MusicStream.addr[0]);
    SpuSetIRQAddr(g_MusicStream.addr[1] + 0x20);
    SpuSetIRQ(1);
    Music_KeyOn(0);
    return 0;
}

/* Fin del fichero, vuelve a su primer sector (la música se repite). */
void Music_Rewind(void) {
    s32 size = g_CdStreams[1].file->size;

    g_CdStreams[1].done = 0;
    g_MusicStream.size = size;
    g_CdStreams[1].loc = g_CdStreams[1].file->pos;
    g_MusicLeft = size;
    CdStream_Refill(1, 0x14);
}

/* Arranca la voz de la música con el volumen de las opciones. */
void Music_KeyOn(s32 voice) {
    s32 n = g_GameOpts.musicVolume;

    SpuSetVoiceStartAddr(voice, g_MusicStream.addr[g_MusicStream.half]);
    switch (n) {
    case 1: n = 0x800; break;
    case 2: n = 0x1000; break;
    case 3: n = 0x2000; break;
    case 4: n = 0x3000; break;
    case 5: n = 0x3800; break;
    case 6: n = 0x3FFF; break;
    default: n = 0; break;
    }
    SpuSetVoiceVolume(voice, n, n);
    SpuSetVoicePitch(voice, 0x800);
    SpuSetVoiceADSRAttr(voice, 0, 0, 0, 3, 0xF, 1, 1, 3);
    SpuSetKey(1, 1 << voice);
}

/* Para la música: quita los callbacks, calla la voz y vacía el CD. Al final pasa g_SavedSpuTransferCb y g_SavedSpuIrqCb
   como callbacks, pero nadie los escribe: siguen a 0. */
void Music_Stop(void) {
    SpuSetTransferCallback(0);
    SpuSetIRQCallback(0);
    DsReadCallback(0);
    g_CdStreams[1].active = 0;
    g_CdStreams[0].active = 0;
    SpuSetIRQ(0);
    SpuSetKey(0, 1);
    Cd_WaitRead();
    DsFlush();
    VSync(0);
    VSync(0);
    SpuSetTransferCallback(g_SavedSpuTransferCb);
    SpuSetIRQCallback(g_SavedSpuIrqCb);
    g_MusicIrq = 0;
    g_LoadingCompartment = -1;
    g_MusicStream.buf = 0;
}

ASM_PAD(1);
