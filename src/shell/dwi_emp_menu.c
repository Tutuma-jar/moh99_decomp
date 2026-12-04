/* Pantalla de créditos. */
#include "game.h"

void DwiEmpMenu_OnEnter(Menu *menu);
void DwiEmpMenu_OnLeave(Menu *menu);
void DwiEmpMenu_OnDestroy(Menu *menu);
void DwiEmpMenu_OnCommand(Menu *menu, s32 cmd);
void DwiEmpMenu_OnDraw(Menu *menu);
s32 DwiEmpMenu_OnInput(Menu *menu);
extern s32 g_CreditsPage;

extern char s_DwiEmpScript[];
extern char s_DwiEmpId[];

INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpScript);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpId);

/* Crea la pantalla de créditos. Lee su guion .sst, instala sus manejadores y reserva sus datos; página 1
   (g_CreditsPage) y sin variante de truco (g_CreditsBonus a 0). A diferencia de casi todas, no pone sonido en las pistas
   de sus actores (sin Menu_SetSoundFn). */
s32 DwiEmpMenu_Create(void) {
    Menu *menu = NULL;
    ScreenData *data = NULL;

    Menu_ParseRsc(s_DwiEmpScript);
    menu = FindMenuByName(s_DwiEmpId);
    menu->onEnter = DwiEmpMenu_OnEnter;
    menu->onLeave = DwiEmpMenu_OnLeave;
    menu->onDraw = DwiEmpMenu_OnDraw;
    menu->onCommand = DwiEmpMenu_OnCommand;
    menu->onInput = DwiEmpMenu_OnInput;
    menu->onDestroy = DwiEmpMenu_OnDestroy;
    Menu_EnableHandlers(menu);
    data = Mem_AllocZero(0x1C);
    if (data == NULL) {
        return -1;
    }
    g_CreditsPage = 1;
    data->menu = menu;
    g_CreditsBonus = 0;
    data->sfx = g_pSfxBank;
    menu->data = data;
    return 0;
}

extern char s_DwiEmpEnter_Fmt1[];
extern char s_DwiEmpEnter_Fmt2[];
extern char s_DwiEmpEnter_Fmt3[];
extern char s_DwiEmpEnter_Fmt4[];
extern char s_DwiEmpEnter_Fmt5[];
extern char s_DwiEmpEnter_Fmt6[];

INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt1);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt2);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt3);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt4);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt5);
INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpEnter_Fmt6);

/* Pantalla de créditos. Entrada en la pantalla. Carga sus recursos y prepara los elementos. */
void DwiEmpMenu_OnEnter(Menu *menu) {
    char path[0x40];
    u8 pre[0x10];
    char buf[0x40];
    MenuImage *img;
    s32 a;
    s32 b;
    u8 *data = menu->data;
    s32 k = 3;

    /* El grupo y la página de créditos que tocan: dos páginas fijas de extra, o la actual repartida en grupos de
       diez, con su prefijo. */
    if (g_CreditsBonus == 1) {
        a = 0xF;
        b = 1;
        sprintf(pre, s_DwiEmpEnter_Fmt1);
    } else if (g_CreditsBonus == 2) {
        a = 0xF;
        b = 2;
        sprintf(pre, s_DwiEmpEnter_Fmt1);
    } else if (g_CreditsBonus == k) {
        a = (g_CreditsPage - 1) / 10 + 1;
        b = g_CreditsPage % 10;
        if (b == 0) {
            b = 10;
        }
        sprintf(pre, s_DwiEmpEnter_Fmt2);
    } else {
        a = (g_CreditsPage - 1) / 10 + 1;
        b = g_CreditsPage % 10;
        if (b == 0) {
            b = 10;
        }
        sprintf(pre, s_DwiEmpEnter_Fmt1);
    }
    /* El .rsc de esa página y los nombres de sus tres imágenes del fondo. */
    sprintf(path, s_DwiEmpEnter_Fmt3, pre, a, b);
    img = FindOption(menu->backdrop, 0);
    sprintf(buf, s_DwiEmpEnter_Fmt4, pre, a, b);
    strcpy(img->name, buf);
    img = FindOption(menu->backdrop, 2);
    sprintf(buf, s_DwiEmpEnter_Fmt5, pre, a, b);
    strcpy(img->name, buf);
    img = FindOption(menu->backdrop, 1);
    sprintf(buf, s_DwiEmpEnter_Fmt6, pre, a, b);
    strcpy(img->name, buf);
    Screen_Enter((ScreenData *) data, path);
    data[0x18] = 0;
}

/* Pantalla de créditos. Salida de la pantalla. Libera los recursos cargados. */
void DwiEmpMenu_OnLeave(Menu *menu) {
    Screen_Leave(menu->data);
}

/* Pantalla de créditos. Destructor de la pantalla. Suelta lo cargado y libera sus datos. */
void DwiEmpMenu_OnDestroy(Menu *menu) {
    DwiEmpMenu_OnLeave(menu);
    Mem_Free(menu->data);
}

extern char s_DwiEmpCmd_TitleId[];

INCLUDE_RODATA("asm/shell/nonmatchings/dwi_emp_menu", s_DwiEmpCmd_TitleId);

/* Pantalla de créditos. Atiende la orden que devolvió OnInput: aceptar (CMD_LEAVE), página siguiente, o el título al
   pasar la última (0x12 sin bonus, 0x16 con g_CreditsBonus 3) y siempre con g_CreditsBonus 1 o 2; volver (CMD_PREV),
   sale al título. */
void DwiEmpMenu_OnCommand(Menu *menu, s32 cmd) {
    u8 *data = menu->data;

    if (g_Fade.done == 0) {
        return;
    }
    if (g_Fade.dir == FADE_OUT) {
        menu->leavePending = 1;
        if (data[0x18] != 0 || (g_CreditsBonus == 0 && g_CreditsPage >= 0x12) ||
            (g_CreditsBonus == 3 && g_CreditsPage >= 0x16) || g_CreditsBonus == 1 || g_CreditsBonus == 2) {
            SetCurMenu(FindMenuByName(s_DwiEmpCmd_TitleId));
            g_CreditsPage = 1;
            g_CreditsBonus = 0;
        } else {
            g_pCurMenu = menu->cur->link;
        }
    } else if (cmd == CMD_LEAVE) {
        g_CreditsPage++;
        Fade_StartOut();
    } else if (cmd == CMD_PREV) {
        data[0x18] = 1;
        Fade_StartOut();
    }
}

/* Pantalla de créditos. Dibujo de la pantalla en cada fotograma. */
void DwiEmpMenu_OnDraw(Menu *menu) {
    Screen_Draw(menu->data, 0);
}

/* Pantalla de créditos. Lee el mando y devuelve la orden del fotograma (0 si no hay). */
s32 DwiEmpMenu_OnInput(Menu *menu) {
    ScreenData *data = menu->data;

    if (g_InputEnabled != 0) {
        s32 ok = 0;

        if (PadHit(BTN_START) || PadHit(BTN_CROSS)) {
            ok = 1;
        }
        if (ok) {
            PlaySfx(data, SFX_ACCEPT);
            return CMD_LEAVE;
        }
        if (PadHit(BTN_TRIANGLE)) {
            PlaySfx(data, SFX_BACK);
            return CMD_PREV;
        }
    }
    return 0;
}

ASM_PAD(1);
