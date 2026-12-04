/* Pantalla de opciones de imagen. */
#include "game.h"

void VideoMenu_OnEnter(Menu *menu);
void VideoMenu_OnLeave(Menu *menu);
void VideoMenu_OnDestroy(Menu *menu);
void VideoMenu_OnCommand(Menu *menu, s32 cmd);
void VideoMenu_OnDraw(Menu *menu);
s32 VideoMenu_OnInput(Menu *menu);
extern s32 g_VideoBlink01;
extern s32 g_VideoBlink00;
extern s32 g_VideoBlink11;
extern s32 g_VideoBlink21;
extern s32 g_VideoBlink20;
extern s32 g_VideoBlinkTimer;
extern s32 *g_VideoTable[][2];
extern s32 *g_VideoSel;
extern s32 g_VideoBlinkIdx;

extern char s_VideoScript[];
extern char s_VideoId1[];
extern char s_VideoShakeItem[];
extern char s_Video_Item1[];
extern char s_Video_Item2[];

INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_VideoScript);
INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_VideoId1);
INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_VideoShakeItem);
INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_Video_Item1);
INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_Video_Item2);

/* Crea la pantalla de opciones de imagen. Lee su guion .sst, instala sus manejadores y reserva sus datos, oculta las
   imágenes de ejemplo del fondo y enlaza cada fila con su parpadeo (salvo la fila 1 con la opción 0) y su opción. */
s32 VideoMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_VideoScript);
    menu = FindMenuByName(s_VideoId1);
    menu->onEnter = VideoMenu_OnEnter;
    menu->onLeave = VideoMenu_OnLeave;
    menu->onDraw = VideoMenu_OnDraw;
    menu->onCommand = VideoMenu_OnCommand;
    menu->onInput = VideoMenu_OnInput;
    menu->onDestroy = VideoMenu_OnDestroy;
    Menu_SetSoundFn(menu, Screen_PlaySfx);
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x18);
    if (data == NULL) {
        return -1;
    }
    data->menu = menu;
    data->sfx = g_pSfxBank;
    menu->data = data;
    {
        MenuImage *img;

        /* Ocultas las imágenes de ejemplo del fondo (ancho < 4: marcas del guion). */
        for (img = menu->backdrop->firstOption; img != NULL; img = img->next) {
            if (((u16) img->w) < 4) {
                img->hidden = 1;
            }
        }
    }
    /* La secuencia de parpadeo que ilustra cada fila y opción (la segunda fila, solo con la segunda opción) y las
       tres opciones enlazadas a GameOpts. */
    g_VideoTable[0][0] = &g_VideoBlink00;
    g_VideoTable[0][1] = &g_VideoBlink01;
    g_VideoTable[1][1] = &g_VideoBlink11;
    g_VideoTable[2][0] = &g_VideoBlink20;
    g_VideoTable[1][0] = 0;
    g_VideoTable[2][1] = &g_VideoBlink21;
    {
        MenuItem *cur = menu->cur;

        if ((u32) cur->id < 4) {
            g_VideoSel = g_VideoTable[cur->id][cur->option->index];
        } else {
            g_VideoSel = 0;
        }
    }
    {
        MenuItem *q;

        g_VideoBlinkIdx = 0;
        q = FindItemByName(menu, s_VideoShakeItem);
        q->pOption = &g_GameOpts.videoShake;
    }
    (FindItemByName(menu, s_Video_Item1))->pOption = &g_GameOpts.videoFlash;
    (FindItemByName(menu, s_Video_Item2))->pOption = &g_GameOpts.videoCamera;
    return 0;
}

INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_VideoRsc);

extern char s_VideoRsc[];

/* Pantalla de opciones de imagen. Entrada en la pantalla: carga sus recursos y elige el parpadeo de ejemplo de la fila
   y la opción marcadas (g_VideoSel, desde su principio). */
void VideoMenu_OnEnter(Menu *menu) {
    LeaveData *data2;
    MenuItem *sel;

    data2 = menu->data;
    Screen_Enter(&data2->hdr, s_VideoRsc);
    data2->leaving = 0;
    sel = menu->cur;
    if (((u32) sel->id) < 4) {
        g_VideoSel = g_VideoTable[(sel->id)][sel->option->index];
    } else {
        g_VideoSel = 0;
    }
    g_VideoBlinkIdx = 0;
}

/* Pantalla de opciones de imagen. Salida de la pantalla. Libera los recursos cargados. */
void VideoMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de opciones de imagen. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void VideoMenu_OnDestroy(Menu *menu) {
    VideoMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

INCLUDE_RODATA("asm/shell/nonmatchings/video_menu", s_VideoCmd_TitleId);

/* C a mano desde el asm. */
extern char s_VideoCmd_TitleId[];

/* Pantalla de opciones de imagen. Atiende la orden que devolvió OnInput: mover el cursor (CMD_PREV, CMD_NEXT),
   aceptar, que cambia la opción de la fila a la anterior (CMD_LEFT), o salir con triángulo (CMD_LEAVE). La rama de
   CMD_RIGHT no se alcanza: OnInput no la devuelve. */
void VideoMenu_OnCommand(Menu *menu, s32 cmd) {
    LeaveData *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data->leaving != 0) {

            SetCurMenu(FindMenuByName(s_VideoCmd_TitleId));
        } else {
            g_pCurMenu = menu->cur->link;
        }
        return;
    }
    if (cmd == CMD_LEAVE) {
        Fade_StartOut();
        return;
    }
    if (cmd == CMD_PREV) {
        Prev(menu);
    }
    if (cmd == CMD_NEXT) {
        Next(menu);
    }
    if (cmd == CMD_RIGHT) {
        Right(menu->cur);
    }
    if (cmd == CMD_LEFT) {
        Left(menu->cur);
    }
    /* Al mover el cursor o cambiar una opción (CMD_PREV..CMD_LEFT), la ilustración vuelve a empezar con la nueva. */
    if ((u32) (cmd - 3) < 4) {
        MenuItem *item = menu->cur;
        u32 t = item->id;

        if (t < 4) {
            g_VideoSel = g_VideoTable[t][item->option->index];
        } else {
            g_VideoSel = 0;
        }
        g_VideoBlinkIdx = 0;
    }
}

/* Pantalla de opciones de imagen. Dibujo de la pantalla en cada fotograma, con el parpadeo de ejemplo de la fila elegida
   (g_VideoSel). */
void VideoMenu_OnDraw(Menu *menu) {
    ScreenData *data;
    MenuImage *img;
    MenuItem *list = menu->backdrop;

    data = menu->data;
    img = NULL;
    /* La lista g_VideoSel (acabada en -1) se ilumina de una en una, cada 4 fotogramas, solo durante el dibujo. */
    if (g_VideoSel != 0) {
        img = FindOption(list, g_VideoSel[g_VideoBlinkIdx]);
        if (img != NULL) {
            img->hidden = 0;
        }
        if (g_VideoBlinkTimer == 0) {
            g_VideoBlinkTimer = 3;
            g_VideoBlinkIdx++;
            if (g_VideoSel[g_VideoBlinkIdx] == -1) {
                g_VideoBlinkIdx = 0;
            }
        } else {
            g_VideoBlinkTimer--;
        }
    } else {
        g_VideoBlinkTimer = 3;
    }
    Screen_Draw(data, 0);
    if (g_VideoSel != 0 && img != NULL) {
        img->hidden = 1;
    }
}

/* Pantalla de opciones de imagen. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 VideoMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled == 0) {
        return 0;
    }
    if (Any(BTN_START, BTN_CROSS)) {
        PlaySfx(data, SFX_ACCEPT);
        return CMD_LEFT;
    }
    if (PadHit(BTN_TRIANGLE)) {
        PlaySfx(data, SFX_BACK);
        return CMD_LEAVE;
    }
    if (Any(BTN_LEFT, BTN_STICK_LEFT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_PREV;
    }
    if (Any(BTN_RIGHT, BTN_STICK_RIGHT)) {
        PlaySfx(data, SFX_MOVE);
        return CMD_NEXT;
    }
    return 0;
}
