/* Dibujo de los elementos de un menú y su bucle. */
#include "game.h"

void ColorPulse_Setup(ColorPulse *pulse, CVECTOR *from, CVECTOR *to);

/* Estilos 1, 4 y 7. Rótulo, opción actual y los dos modelos, siempre. */
void MenuItem_DrawStyle1(MenuItem *item, s32 sel) {
    if (item != NULL) {
        MenuImage *img2;
        MenuModel *mm2;
        MenuModel *curModel;
        MenuImage *img = item->label;

        if (img != 0) {
            MenuImage_Draw(img, sel);
        }
        img2 = item->option;
        if (img2 != 0) {
            MenuImage_Draw(img2, sel);
        }
        mm2 = item->model;
        if (mm2 != NULL) {
            MenuModel_Draw(mm2);
        }
        curModel = item->curModel;
        if (curModel != 0) {
            MenuModel_Draw(curModel);
        }
    }
}

/* Estilo 2. Rótulo y modelo fijo siempre, opción y modelo actual solo en el elemento elegido. */
void MenuItem_DrawStyle2(MenuItem *item, s32 mode) {
    if (item != NULL) {
        u8 sel = item->menu->cur == item;

        if (item->label != NULL) {
            MenuImage_Draw(item->label, mode);
        }
        if (sel) {
            if (item->option != NULL) {
                MenuImage_Draw(item->option, mode);
            }
        }
        if (item->model != NULL) {
            MenuModel_Draw(item->model);
        }
        if (sel) {
            if (item->curModel != NULL) {
                MenuModel_Draw(item->curModel);
            }
        }
    }
}

/* Estilo 3. Rótulo y modelo fijo si no es el elegido, opción y modelo actual si lo es. */
void MenuItem_DrawStyle3(MenuItem *item, s32 sel) {
    Menu *menu;
    u8 on;

    if (item == NULL) {
        return;
    }
    menu = item->menu;
    on = menu->cur == item;
    if ((menu->cur) != item && item->label != NULL) {
        MenuImage_Draw(item->label, sel);
    }
    if (on && item->option != NULL) {
        MenuImage_Draw(item->option, sel);
    }
    if ((menu->cur) != item && item->model != NULL) {
        MenuModel_Draw(item->model);
    }
    if (on && item->curModel != NULL) {
        MenuModel_Draw(item->curModel);
    }
}

/* Estilo 5. Rótulo (resaltado si es el elegido), modelo fijo, todas las opciones con la actual resaltada y todos los
   modelos de la lista. */
void MenuItem_DrawStyle5(MenuItem *item) {
    MenuImage *img;
    MenuModel *mm;

    if (item == NULL) {
        return;
    }
    if (item->menu->cur == item) {
        if (item->label != NULL) {
            MenuImage_Draw(item->label, 1);
        }
    } else if (item->label != NULL) {
        MenuImage_Draw(item->label, 0);
    }
    if (item->model != NULL) {
        MenuModel_Draw(item->model);
    }
    for (img = item->firstOption; img != NULL; img = img->next) {
        if (img == item->option) {
            MenuImage_Draw(img, 1);
        } else {
            MenuImage_Draw(img, 0);
        }
    }
    for (mm = item->firstModel; mm != NULL; mm = mm->next) {
        MenuModel_Draw(mm);
    }
}

/* Estilo 6. Todas las opciones, resaltada la actual del elemento elegido. */
void MenuItem_DrawStyle6(MenuItem *item2) {
    s32 hi;

    if (item2 != NULL) {
        MenuModel *mm;
        MenuImage *opt = item2->firstOption;
        Menu *menu = item2->menu;

        for (; opt != NULL; opt = opt->next) {
            MenuItem *cur = (MenuItem *) item2->option; /* `cur`: la opción actual y luego el elemento del cursor (un solo registro en el original) */
            MenuImage *img = opt;

            if ((MenuItem *) opt == cur) {
                if (opt) {
                    cur = menu->cur;
                    hi = 0;
                } else {
                    cur = menu->cur;
                    hi = 0;
                }
                if (cur == item2) {
                    img = opt;
                    hi = 1;
                }
            } else {
                hi = 0;
            }
            MenuImage_Draw(img, hi);
        }
        for (mm = item2->firstModel; mm != NULL; mm = mm->next) {
            MenuModel_Draw(mm);
        }
    }
}

/* Estilo 8. Solo el elemento elegido, con rótulo, opción actual y modelo actual. */
void MenuItem_DrawStyle8(MenuItem *item) {
    if ((item != NULL) && (item == ((item->menu)->cur))) {
        MenuImage *image;
        MenuModel *mmodel;
        MenuImage *img = item->label;

        if (img != NULL) {
            MenuImage_Draw(img, 1);
        }
        for (image = item->firstOption; image != NULL; image = image->next) {
            if (image == item->option) {
                MenuImage_Draw(image, 1);
            }
        }
        for (mmodel = item->firstModel; mmodel != NULL; mmodel = mmodel->next) {
            if (mmodel == item->curModel) {
                MenuModel_Draw(mmodel);
            }
        }
    }
}

/* Estilo 9. Rótulo y opción actual, con el color alterno en el elemento elegido. */
void MenuItem_DrawStyle9(MenuItem *item) {
    if (item != NULL) {
        MenuImage *img;
        MenuModel *mm;
        Menu *menu = item->menu;

        if (item->label != NULL) {
            if (item == menu->cur) {
                MenuImage_Draw(item->label, 2);
            } else {
                MenuImage_Draw(item->label, 0);
            }
        }
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img == item->option) {
                if (item == menu->cur) {
                    MenuImage_Draw(img, 2);
                } else {
                    MenuImage_Draw(img, 0);
                }
            }
        }
        for (mm = item->firstModel; mm != NULL; mm = mm->next) {
            if (mm == item->curModel) {
                MenuModel_Draw(mm);
            }
        }
    }
}

/* Estilo 10. Todo resaltado (rótulo, modelo y todas las opciones y modelos). */
void MenuItem_DrawStyle10(MenuItem *item) {
    if (item != NULL) {
        void *mm2;
        MenuImage *img2;
        MenuImage *image;
        MenuModel *mmodel;
        MenuImage *img = item->label;

        if (img != NULL) {
            MenuImage_Draw(img, 1);
        }
        mm2 = item->model;
        if (mm2 != NULL) {
            MenuModel_Draw(mm2);
        }
        image = item->firstOption;
        for (img2 = image; image != NULL; img2 = image) {
            MenuImage_Draw(img2, 1);
            image = image->next;
        }
        for (mmodel = item->firstModel; mmodel != NULL; mmodel = mmodel->next) {
            MenuModel_Draw(mmodel);
        }
    }
}

/* Estilo 11. Opción actual siempre (si está en su lista de opciones), rótulo solo en el elemento elegido. */
void MenuItem_DrawStyle11(MenuItem *item) {
    if (item != NULL) {
        MenuImage *image;

        if (item == ((item->menu)->cur)) {
            MenuImage *img = item->label;

            if (img != NULL) {
                MenuImage_Draw(img, 1);
            }
        }
        for (image = item->firstOption; image != NULL; image = image->next) {
            if (image == item->option) {
                MenuImage_Draw(image, 1);
            }
        }
    }
}

/* Estilo 12. Solo el elemento elegido, con rótulo y todas las opciones. */
void MenuItem_DrawStyle12(MenuItem *item) {
    if ((item != NULL) && (item == ((item->menu)->cur))) {
        MenuImage *img2;
        MenuImage *image;
        MenuImage *img = item->label;

        if (img != NULL) {
            MenuImage_Draw(img, 1);
        }
        image = item->firstOption;
        for (img2 = image; image != NULL; img2 = image) {
            MenuImage_Draw(img2, 1);
            image = image->next;
        }
    }
}

/* Estilo 13. Opción actual siempre (item->option tal cual, esté o no en su lista), rótulo solo en el elemento elegido. */
void MenuItem_DrawStyle13(MenuItem *item) {
    if (item != NULL) {
        if (item == ((item->menu)->cur)) {
            MenuImage *img = item->label;

            if (img != 0) {
                MenuImage_Draw(img, 1);
            }
        }
        MenuImage_Draw(item->option, 1);
    }
}

/* Estilo 14. Rótulo siempre, todas las opciones solo en el elemento elegido. */
void MenuItem_DrawStyle14(MenuItem *item) {
    if (item != NULL) {
        MenuImage *img = item->label;
        Menu *menu2 = item->menu;

        if (img != NULL) {
            MenuImage_Draw(img, 1);
        }
        if (item == menu2->cur) {
            MenuImage *image = item->firstOption;

            for (; image != NULL; image = image) {
                MenuImage_Draw(image, 1);
                image = image->next;
            }
        }
    }
}

/* Estilo 15. Rótulo resaltado y opción actual, resaltada solo en el elemento elegido. */
void MenuItem_DrawStyle15(MenuItem *item) {
    Menu *menu;
    MenuImage *img;
    s32 on;

    if (item == NULL) {
        return;
    }
    img = item->label;
    menu = item->menu;
    if (img != NULL) {
        MenuImage_Draw(img, 1);
    }
    img = item->option;
    if (img == NULL) {
        return;
    }
    on = 1;
    if (item == menu->cur) {
        MenuImage_Draw(img, on);
        return;
    }
    on = 0;
    MenuImage_Draw(img, on);
}

/* Dibuja una imagen como POLY_FT4 en la tabla de ordenación. Modo 0 color normal, 1 color pulsante y 2 color alterno. */
void MenuImage_Draw(MenuImage *img, s32 mode) {
    Tex *tex;
    u8 idx = g_Gfx.bufIdx;

    if (img == NULL || img->hidden != 0 || img->tex == NULL) {
        return;
    }
    tex = img->tex->first;
    /* Girada, las coordenadas de textura se rotan un cuarto y el ancho y el alto se cambian; el tamaño es el propio
       o el de la textura. */
    if (img->rotated != 0) {
        setUV4(&img->prim[idx], tex->uv[4], tex->uv[5], tex->uv[0], tex->uv[1], tex->uv[6], tex->uv[7], tex->uv[2],
               tex->uv[3]);
        if (img->sized != 0) {
            setXY4(&img->prim[idx], img->x, img->y, img->x + img->w - 1, img->y, img->x, img->y + img->h - 1,
                   img->x + img->w - 1, img->y + img->h - 1);
        } else {
            setXY4(&img->prim[idx], img->x, img->y, img->x + tex->h - 1, img->y, img->x, img->y + tex->w - 1,
                   img->x + tex->h - 1, img->y + tex->w - 1);
        }
    } else {
        setUV4(&img->prim[idx], tex->uv[0], tex->uv[1], tex->uv[2], tex->uv[3], tex->uv[4], tex->uv[5], tex->uv[6],
               tex->uv[7]);
        if (img->sized != 0) {
            setXY4(&img->prim[idx], img->x, img->y, img->x + img->w - 1, img->y, img->x, img->y + img->h - 1,
                   img->x + img->w - 1, img->y + img->h - 1);
        } else {
            setXY4(&img->prim[idx], img->x, img->y, img->x + tex->w - 1, img->y, img->x, img->y + tex->h - 1,
                   img->x + tex->w - 1, img->y + tex->h - 1);
        }
    }
    setPolyFT4(&img->prim[idx]);
    setSemiTrans(&img->prim[idx], img->semi);
    /* El color: el del pulso que avanza (seleccionada), el de partida o el de llegada. */
    if (mode == 1) {
        ColorPulse_Step(&img->pulse);
        setRGB0(&img->prim[idx], img->pulse.cur.r, img->pulse.cur.g, img->pulse.cur.b);
    } else if (mode == 0) {
        setRGB0(&img->prim[idx], img->pulse.from.r, img->pulse.from.g, img->pulse.from.b);
    } else {
        setRGB0(&img->prim[idx], img->pulse.to.r, img->pulse.to.g, img->pulse.to.b);
    }
    img->prim[idx].tpage = tex->tpage;
    img->prim[idx].clut = tex->clut;
    /* La profundidad se recorta a la tabla de orden (0..0x5FF). La función no devuelve nada. */
    if (img->depth < 0) {
        img->depth = 0;
    }
    if (img->depth >= 0x600) {
        img->depth = 0x5FF;
    }
    addPrim(&g_Gfx.cur->ot[img->depth], &img->prim[idx]);
}

/* Dibuja el modelo de un MenuModel con su desplazamiento de pantalla, color y escala. */
void MenuModel_Draw(MenuModel *mm) {
    if (mm->hidden == 0) {
        SetGeomOffset(mm->screenX == 0x7FFFFFFF ? g_Gfx.centerX : mm->screenX,
                      mm->screenY == 0x7FFFFFFF ? g_Gfx.centerY : mm->screenY);
        if (mm->model != 0) {
            /* Los FT3 toman el color del primer aspecto en gris: su componente r en los tres canales. */
            if (mm->model->type == MODEL_FT3) {
                mm->model->col.r = mm->look[0].r;
                mm->model->col.g = mm->look[0].r;
                mm->model->col.b = mm->look[0].r;
            }
            if (mm->scale.vx != 0x1000 || mm->scale.vy != mm->scale.vx || mm->scale.vz != mm->scale.vy) {
                Model *model = mm->model;

                model->xform.scaled = 1;
                model->xform.scale = mm->scale;
            }
            mm = (MenuModel *) mm->model; /* desde aquí, el modelo (el original reutiliza el registro) */
            if (((Model *) mm)->type == MODEL_FT3_SPHERE || ((Model *) mm)->type == MODEL_FT3_ENV) {
                Model_UpdateEnvMap((Model *) mm);
            }
            if (((Model *) mm)->type == MODEL_G3 || ((Model *) mm)->type == MODEL_GT3 ||
                ((Model *) mm)->type == MODEL_GT4) {
                Pose_SetLight(&((Model *) mm)->xform);
            }
            Pose_SetMatrix(&((Model *) mm)->xform);
            Model_Draw((Model *) mm, 2);
        }
        {
            SetGeomOffset(g_Gfx.centerX, g_Gfx.centerY);
        }
    }
}

/* Avanza un paso el vaivén de color entre los dos extremos. */
void ColorPulse_Step(ColorPulse *pulse) {
    if (g_PulseOff != 0 || pulse->period <= 0) {
        pulse->cur = pulse->from;
        return;
    }
    /* Al empezar cada vuelta, los pasos hacia el otro extremo; el color avanza un paso por fotograma durante
       `period`. */
    if (pulse->pos == 0) {
        CVECTOR *a;
        CVECTOR *b;

        if (pulse->flip == 0) {
            a = &pulse->from;
            b = &pulse->to;
        } else {
            a = &pulse->to;
            b = &pulse->from;
        }
        ColorPulse_Setup(pulse, a, b);
        pulse->flip = pulse->flip == 0;
    }
    pulse->cur.r = pulse->val[0] >> 16;
    pulse->cur.g = pulse->val[1] >> 16;
    pulse->cur.b = pulse->val[2] >> 16;
    pulse->val[0] += pulse->step[0];
    pulse->val[1] += pulse->step[1];
    pulse->val[2] += pulse->step[2];
    if (++pulse->pos == pulse->period) {
        pulse->pos = 0;
    }
}

/* Prepara un tramo del vaivén, con origen, destino e incremento por paso. */
void ColorPulse_Setup(ColorPulse *pulse, CVECTOR *from, CVECTOR *to) {
    VECTOR r;
    Vec3 c;
    s32 k = pulse->period;

    setVector(&r, from->r << 16, from->g << 16, from->b << 16);
    setVec3(&c, to->r << 16, to->g << 16, to->b << 16);
    Vec3_Delta((Vec3 *) &r, &c, k, (Vec3 *) pulse->step);
    *(VECTOR *) pulse->val = r;
}

/* Coloca el cursor, la opción y el modelo actuales de cada elemento según los valores a los que están enlazados. */
s32 Menu_SyncSelection(Menu *menu) {
    s32 *ip;
    s32 n;
    MenuItem *item;
    void *b;

    if (menu == NULL) {
        return -2;
    }
    /* El elemento actual, por el valor enlazado a la pantalla (recortado a los que hay). */
    ip = menu->pSel;
    if (ip != NULL) {
        n = *ip;
        if (n < 0) {
            n = 0;
        }
        if (menu->count - 1 < n) {
            n = menu->count - 1;
        }
        /* En cada elemento, la opción y el modelo que muestran, por sus valores enlazados. */
        for (item = menu->first; item != NULL; item = item->next) {
            if (item->id == n) {
                menu->cur = item;
                break;
            }
        }
    }
    for (item = menu->first; item != NULL; item = item->next) {
        ip = item->pOption;
        if (ip != NULL) {
            n = *ip;
            if (n < 0) {
                n = 0;
            }
            if (item->optionCount - 1 < n) {
                n = item->optionCount - 1;
            }
            for (b = item->firstOption; b != NULL; b = (((MenuImage *) b)->next)) {
                if (((MenuImage *) b)->index == n) {
                    item->option = b;
                    break;
                }
            }
        }
        ip = item->pModel;
        if (ip != NULL) {
            n = *ip;
            if (n < 0) {
                n = 0;
            }
            if (item->modelCount - 1 < n) {
                n = item->modelCount - 1;
            }
            for (b = item->firstModel; b != NULL; b = (((MenuModel *) b)->next)) {
                if (((MenuModel *) b)->index == n) {
                    item->curModel = b;
                    break;
                }
            }
        }
    }
    return 0;
}

/* Un fotograma de la pantalla actual. Llama a onEnter, onUpdate, onDraw, onInput, onCommand y onLeave según sus
 * banderas; al salir acaba él mismo el fotograma. Devuelve 1 si onInput devolvió 1 (shell_entry corta entonces el bucle),
 * pero ningún onInput devuelve 1 (sus órdenes son CMD_* y las propias de cada pantalla, ninguna 1): la shell acaba por
 * g_ShellDone. */
s32 Menu_RunFrame(void) {
    Menu *menu = g_pCurMenu;
    s32 res = 0;

    if (menu->enterPending != 0 && menu->onEnter != NULL) {
        menu->onEnter(menu);
    }
    if (menu->updateOn != 0 && menu->onUpdate != NULL) {
        menu->onUpdate(menu);
    }
    if (menu->drawOn != 0 && menu->onDraw != NULL) {
        menu->onDraw(menu);
    }
    if (menu->inputOn != 0 && menu->onInput != NULL) {
        res = menu->onInput(menu);
    }
    if (menu->commandOn != 0 && menu->onCommand != NULL) {
        menu->onCommand(menu, res);
    }
    /* Al salir: tras onLeave se borra la VRAM de pantalla y se acaba el fotograma como Gfx_EndFrame (cargas
       pendientes y la tabla de orden del búfer actual); luego se limpian las tablas de los dos búferes, así que el
       Gfx_EndFrame del bucle ya no dibuja nada. */
    if (menu->leavePending != 0 && menu->onLeave != NULL) {
        RECT r;
        GfxState *gfx;
        DrawBuf *buf;
        s32 i;

        DrawSync(0);
        menu->onLeave(menu);
        setWH(&r, 0x200, 0x1E0);
        r.x = 0;
        r.y = 0;
        DrawSync(0);
        ClearImage(&r, 0, 0, 0);
        DrawSync(0);
        buf = g_Gfx.cur;
        g_Gfx.drawSync = DrawSync(0);
        if (g_Gfx.uploadOn != 0) {
            GfxUpload *uploads = g_Gfx.uploads;

            for (i = 0; i < g_Gfx.uploadCount; uploads++) {
                LoadImage(&uploads->rect, uploads->data);
                i++;
            }
            g_Gfx.uploadCount = 0;
        }
        i = VSync(2);
        menu = (Menu *) &buf->disp; /* la misma variable, ya como el DISPENV del búfer */
        gfx = &g_Gfx;
        gfx->vsync = i;
        PutDispEnv(menu);
        PutDrawEnv(buf);
        DrawOTag(buf->ot + 0x5FF);
        ClearOTagR(gfx->buf[0].ot, 0x600);
        ClearOTagR(gfx->buf[1].ot, 0x600);
        if (gfx->hasOtBack != 0) {
            ClearOTagR(gfx->buf[0].otBack, 0x600);
            ClearOTagR(gfx->buf[1].otBack, 0x600);
        }
    }
    if (res == 1) {
        return res;
    }
    return 0;
}

ASM_PAD(1);
