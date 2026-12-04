/* Árbol de un menú: elementos, análisis del guion y carga. */
#include "game.h"

s32 Menu_Free(Menu *menu);
s32 MenuItem_Free(MenuItem *item);
s32 MenuActor_Free(MenuActor *actor);
s32 MenuBox_Free(MenuBox *box);
s32 MenuImage_Free(MenuImage *image);
s32 MenuModel_Free(MenuModel *mmodel);
s32 MenuMovie_Free(MenuMovie *movie);
s32 Menu_DrawOverlay(Menu *menu);
extern struct Menu *g_pMenuLast;
extern s32 g_MenuCount;

/* Reserva una pantalla (Menu, 0x84) y la añade al final de la lista global. */
Menu *Menu_New(void) {
    Menu *menu = Mem_AllocZero(sizeof(Menu));

    if (menu == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    if (g_pMenuLast == NULL) {
        g_pMenuFirst = menu;
        g_pMenuLast = menu;
    } else {
        g_pMenuLast->next = menu;
        menu->prev = g_pMenuLast;
        g_pMenuLast = menu;
    }
    g_MenuCount += 1;
    return menu;
}

/* Reserva un elemento (MenuItem, 0xBC) y lo añade a su pantalla con el índice siguiente. */
MenuItem *MenuItem_New(Menu *menu) {
    s32 n;
    MenuItem *item;

    if (menu == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    item = Mem_AllocZero(sizeof(MenuItem));
    if (item == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(menu->first = menu->cur, menu->last, item);
    n = menu->count;
    menu->count = n + 1;
    item->id = n;
    item->menu = menu;
    return item;
}

/* Reserva un actor (MenuActor, 0x94) y lo añade a su pantalla. */
MenuActor *MenuActor_New(Menu *menu) {
    s32 n;
    MenuActor *actor;

    if (menu == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    actor = Mem_AllocZero(sizeof(MenuActor));
    if (actor == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(menu->firstActor = menu->curActor, menu->lastActor, actor);
    n = menu->actorCount;
    menu->actorCount = n + 1;
    actor->index = n;
    actor->menu = menu;
    return actor;
}

/* Reserva una caja (MenuBox, 0x8C) y la añade a su elemento. */
MenuBox *MenuBox_New(MenuItem *item) {
    MenuBox *mem;

    if (item == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    mem = Mem_AllocZero(sizeof(MenuBox));
    if (mem == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(item->firstBox = item->curBox, item->lastBox, mem);
    mem->item = item;
    mem->index = item->boxCount;
    item->boxCount++;
    return mem;
}

/* Reserva una imagen (MenuImage, 0xDC) y la añade a las opciones de su elemento. */
MenuImage *MenuImage_New(MenuItem *item) {
    s32 n;
    MenuImage *img;

    if (item == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    img = Mem_AllocZero(sizeof(MenuImage));
    if (img == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(item->firstOption = item->option, item->lastOption, img);
    n = item->optionCount;
    img->item = item;
    img->index = n;
    item->optionCount++;
    return img;
}

/* Reserva un modelo (MenuModel, 0x140) y lo añade a su elemento. */
MenuModel *MenuModel_New(MenuItem *item) {
    s32 n;
    MenuModel *mem;

    if (item == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    mem = Mem_AllocZero(sizeof(MenuModel));
    if (mem == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(item->firstModel = item->curModel, item->lastModel, mem);
    n = item->modelCount;
    mem->item = item;
    mem->index = n;
    item->modelCount++;
    return mem;
}

/* Reserva un vídeo (MenuMovie, 0x60) y lo añade a su elemento. */
MenuMovie *MenuMovie_New(MenuItem *item) {
    s32 n;
    MenuMovie *movie;

    if (item == NULL) {
        g_MenuError = -2;
        return NULL;
    }
    movie = Mem_AllocZero(sizeof(MenuMovie));
    if (movie == NULL) {
        g_MenuError = -3;
        return NULL;
    }
    LIST_APPEND(item->firstMovie = item->curMovie, item->lastMovie, movie);
    n = item->movieCount;
    movie->item = item;
    movie->index = n;
    item->movieCount++;
    return movie;
}

/* Destruye todas las pantallas de la lista global. */
s32 Menu_FreeAll(void) {
    while (g_pMenuFirst != 0) {
        if (Menu_Free(g_pMenuFirst) < 0) {
            return -4;
        }
    }
    return 0;
}

/* Libera un grupo suelto de la pantalla (`backdrop` u `overlay`) con todo lo que cuelga de él. */
#define FREE_GROUP(m)                                                        \
    if (menu->m != NULL) {                                    \
        while (menu->m->firstBox != NULL) {              \
            if (MenuBox_Free(menu->m->firstBox) < 0) { \
                return -4;                                                   \
            }                                                                \
        }                                                                    \
        while (menu->m->firstOption != NULL) {        \
            if (MenuImage_Free(menu->m->firstOption) < 0) { \
                return -4;                                                   \
            }                                                                \
        }                                                                    \
        while (menu->m->firstMovie != NULL) {        \
            if (MenuMovie_Free(menu->m->firstMovie) < 0) { \
                return -4;                                                   \
            }                                                                \
        }                                                                    \
        while (menu->m->firstModel != NULL) {        \
            if (MenuModel_Free(menu->m->firstModel) < 0) { \
                return -4;                                                   \
            }                                                                \
        }                                                                    \
        Mem_Free(menu->m);                         \
    }

/* Destruye una pantalla. Llama a su onDestroy, descarga los elementos (Menu_UnloadItems), libera elementos, actores,
   los dos grupos sueltos y la tabla, y la saca de la lista. */
s32 Menu_Free(Menu *menu) {
    void (*cb)(Menu *);

    if (menu == NULL) {
        return -2;
    }
    cb = menu->onDestroy;
    if (cb != NULL) {
        cb(menu);
    }
    if (Menu_UnloadItems(menu) < 0) {
        return -4;
    }
    while (menu->first != NULL) {
        if (MenuItem_Free(menu->first) < 0) {
            return -4;
        }
    }
    while (menu->firstActor != NULL) {
        if (MenuActor_Free(menu->firstActor) < 0) {
            return -4;
        }
    }
    FREE_GROUP(backdrop)
    FREE_GROUP(overlay)
    if (menu->table != NULL) {
        Mem_Free(menu->table);
    }
    LIST_REMOVE(g_pMenuFirst, g_pMenuLast, menu);
    Mem_Free(menu);
    g_MenuCount--;
    return 0;
}

typedef void (*Fn_6A0)(MenuItem *);

/* Destruye un elemento con sus cajas, imágenes, modelos, su rótulo y su modelo propio, y lo saca de su pantalla. Sus
   vídeos no los libera (solo los de los grupos sueltos, en Menu_Free). */
s32 MenuItem_Free(MenuItem *item) {
    Menu *list;

    if (item == NULL) {
        return -2;
    }
    list = item->menu;
    /* Su manejador de destrucción y, una a una, las cajas, imágenes y modelos que cuelgan de él; si alguna falla, se
       deja a medias. */
    if (item->onDestroy != NULL) {
        ((Fn_6A0) item->onDestroy)(item);
    }
    while (item->firstBox != NULL) {
        if (MenuBox_Free(item->firstBox) < 0) {
            return -4;
        }
    }
    while (item->firstOption != NULL) {
        if (MenuImage_Free(item->firstOption) < 0) {
            return -4;
        }
    }
    while (item->firstModel != NULL) {
        if (MenuModel_Free(item->firstModel) < 0) {
            return -4;
        }
    }
    if (item->label != NULL) {
        if (item->label->tex != NULL) {
            TexList_Free(item->label->tex);
        }
        Mem_Free(item->label);
        item->label = NULL;
    }
    if (item->model != NULL) {
        if (item->model->model != 0) {
            Model_Free(item->model->model);
        }
        if (item->model->tex != 0) {
            TexList_Free(item->model->tex);
        }
        if (item->model->tex2 != 0) {
            TexList_Free(item->model->tex2);
        }
        Mem_Free(item->model);
        item->model = NULL;
    }
    /* Fuera de la lista de su pantalla: el original enlaza los vecinos dos veces (una por cada lado), sin efecto. */
    if (item->next != NULL) {
        (item->next)->prev = item->prev;
        if (item->prev != NULL) {
            (item->prev)->next = item->next;
        }
    }
    if (item->prev != NULL) {
        (item->prev)->next = item->next;
        if (item->next != NULL) {
            (item->next)->prev = item->prev;
        }
    }
    if (item == list->first) {
        list->first = item->next;
    }
    if (item == list->last) {
        list->last = item->prev;
    }
    Mem_Free(item);
    list->count--;
    return 0;
}

/* Destruye un actor con sus texturas, su modelo y su pista. */
s32 MenuActor_Free(MenuActor *actor) {
    Menu *menu;

    if (actor == NULL) {
        return -2;
    }
    menu = actor->menu;
    if (actor->tex != 0) {
        if (TexList_Free(actor->tex) < 0) {
            return -4;
        }
        actor->tex = 0;
    }
    if (actor->tex2 != 0) {
        if (TexList_Free(actor->tex2) < 0) {
            return -4;
        }
        actor->tex2 = 0;
    }
    if (actor->model != NULL) {
        if (Model_Free(actor->model) < 0) {
            return -4;
        }
        actor->model = NULL;
    }
    if (actor->track != NULL) {
        if (ActorTrack_Free(actor->track) < 0) {
            return -4;
        }
        actor->track = NULL;
    }
    LIST_REMOVE(menu->firstActor, menu->lastActor, actor);
    Mem_Free(actor);
    menu->actorCount--;
    return 0;
}

/* Saca una caja de su elemento y la libera. */
s32 MenuBox_Free(MenuBox *box) {
    MenuItem *item;

    if (box == NULL) {
        return -2;
    }
    item = box->item;
    LIST_REMOVE(item->firstBox, item->lastBox, box);
    Mem_Free(box);
    item->boxCount--;
    return 0;
}

/* Libera la textura de una imagen, la saca de su elemento y la libera. */
s32 MenuImage_Free(MenuImage *image) {
    MenuItem *item;

    if (image == NULL) {
        return -2;
    }
    item = image->item;
    if (image->tex != NULL) {
        TexList_Free(image->tex);
    }
    LIST_REMOVE(item->firstOption, item->lastOption, image);
    Mem_Free(image);
    item->optionCount--;
    return 0;
}

/* Libera el modelo y las texturas de un MenuModel y lo saca de su elemento. */
s32 MenuModel_Free(MenuModel *mmodel) {
    MenuItem *item;

    if (mmodel == NULL) {
        return -2;
    }
    item = mmodel->item;
    if (mmodel->model != 0) {
        Model_Free(mmodel->model);
        mmodel->model = 0;
    }
    if (mmodel->tex != 0) {
        TexList_Free(mmodel->tex);
        mmodel->tex = 0;
    }
    if (mmodel->tex2 != 0) {
        TexList_Free(mmodel->tex2);
        mmodel->tex2 = 0;
    }
    LIST_REMOVE(item->firstModel, item->lastModel, mmodel);
    Mem_Free(mmodel);
    item->modelCount--;
    return 0;
}

/* Saca un vídeo de su elemento y lo libera. */
s32 MenuMovie_Free(MenuMovie *movie) {
    MenuItem *item;

    if (movie == NULL) {
        return -2;
    }
    item = movie->item;
    LIST_REMOVE(item->firstMovie, item->lastMovie, movie);
    Mem_Free(movie);
    item->movieCount--;
    return 0;
}

extern s32 s_MenuParse_Fmt;

/* Constructora. Recorre los registros de un guion .sst y crea la pantalla con sus elementos, imágenes, modelos, vídeos, tabla y actores. */
s32 Menu_Parse(s32 data, s32 size) {
    u8 *end = (u8 *) (data + size);
    Menu *menu = NULL;
    MenuItem *item = NULL;
    MenuActor *actor = NULL;
    u8 *p = (u8 *) data;

    do {
        s32 type = *(s32 *) p;

        if (type == REC_MENU) {
            MenuRecMenu *rec = (MenuRecMenu *) p;

            menu = Menu_New();
            if (menu == NULL) {
                return -3;
            }
            strcpy(menu->name, rec->name);
            p = (u8 *) (rec + 1);
            item = NULL;
        } else if (type == REC_ITEM) {
            MenuRecItem *rec = (MenuRecItem *) p;

            item = MenuItem_New(menu);
            if (item == NULL) {
                return -3;
            }
            strcpy(item->name, rec->name);
            strcpy(item->linkName, rec->linkName);
            item->style = rec->style;
            if (item->style < 0) {
                item->style = 0;
            }
            if (item->style >= 0x10) {
                item->style = 0xF;
            }
            p = (u8 *) (rec + 1);
        } else if (type == REC_ACTOR) {
            MenuRecActor *rec = (MenuRecActor *) p;
            ActorTrack *track;

            actor = MenuActor_New(menu);
            if (actor == NULL) {
                return -3;
            }
            sprintf(actor->name, &s_MenuParse_Fmt, rec->name);
            sprintf(actor->texName, &s_MenuParse_Fmt, rec->texName);
            sprintf(actor->tex2Name, &s_MenuParse_Fmt, rec->tex2Name);
            actor->flags = rec->flags;
            actor->altRsc = rec->altRsc;
            actor->hasShadow = rec->hasShadow;
            actor->shadowScale = rec->shadowScale;
            actor->otBias = rec->otBias;
            track = ActorTrack_New();
            if (track == NULL) {
                return -3;
            }
            actor->track = track;
            p = (u8 *) (rec + 1);
        } else if (type == REC_KEY) {
            MenuRecKey *rec = (MenuRecKey *) p;
            ActorKey *key;

            if (actor == NULL) {
                return -6;
            }
            key = ActorTrack_AddKey(actor->track, rec->blend);
            if (key == NULL) {
                return -3;
            }
            memcpy(&key->key, &rec->pose, sizeof(PoseFx));
            memcpy(&key->cur, &rec->pose, sizeof(PoseFx));
            key->steps = rec->steps;
            key->anim = rec->anim;
            key->sfxId = rec->sfxId;
            key->sfxArg = rec->sfxArg;
            p = (u8 *) (rec + 1);
        } else if (type == REC_BACKDROP) {
            item = Mem_AllocZero(sizeof(MenuItem));
            if (item == NULL) {
                return -3;
            }
            menu->backdrop = item;
            p += 4;
        } else if (type == REC_OVERLAY) {
            item = Mem_AllocZero(sizeof(MenuItem));
            if (item == NULL) {
                return -3;
            }
            menu->overlay = item;
            p += 4;
        } else if (type == REC_IMAGE) {
            MenuRecImage *rec = (MenuRecImage *) p;
            MenuImage *img;

            if (rec->fixed != 0) {
                if (item->label != NULL) {
                    return -8;
                }
                img = Mem_AllocZero(sizeof(MenuImage));
                if (img == NULL) {
                    return -3;
                }
                item->label = img;
            } else {
                img = MenuImage_New(item);
                if (img == NULL) {
                    return -3;
                }
            }
            strcpy(img->name, rec->name);
            setRECT(img, rec->x, rec->y, rec->w, rec->h);
            img->rotated = rec->rotated;
            img->sized = rec->sized;
            img->altRsc = rec->altRsc;
            img->subW = -1;
            img->subH = -1;
            img->isSub = 0;
            img->depth = rec->depth;
            img->pulse.from = rec->from;
            img->pulse.to = rec->to;
            img->pulse.period = rec->pulsePeriod;
            img->pulse.cur = rec->from;
            p = (u8 *) (rec + 1);
        } else if (type == REC_SUB_IMAGE) {
            MenuRecSubImage *rec = (MenuRecSubImage *) p;
            MenuImage *img;

            if (rec->fixed != 0) {
                if (item->label != NULL) {
                    return -8;
                }
                img = Mem_AllocZero(sizeof(MenuImage));
                if (img == NULL) {
                    return -3;
                }
                item->label = img;
            } else {
                img = MenuImage_New(item);
                if (img == NULL) {
                    return -3;
                }
            }
            strcpy(img->name, rec->name);
            setRECT(img, rec->x, rec->y, rec->w, rec->h);
            img->sized = rec->sized;
            img->subX = rec->subX;
            img->subY = rec->subY;
            img->subW = rec->subW;
            img->subH = rec->subH;
            img->altRsc = rec->altRsc;
            img->isSub = 1;
            img->depth = rec->depth;
            img->pulse.from = rec->color;
            img->pulse.to = rec->color;
            img->pulse.cur = rec->color;
            img->pulse.period = -1;
            p = (u8 *) (rec + 1);
        } else if (type == REC_BOX) {
            MenuRecBox *rec = (MenuRecBox *) p;
            MenuBox *box;

            if (rec->fixed != 0) {
                if (item->box != NULL) {
                    return -8;
                }
                box = Mem_AllocZero(sizeof(MenuBox));
                if (box == NULL) {
                    return -3;
                }
                item->box = (u8 *) box;
            } else {
                box = MenuBox_New(item);
                if (box == NULL) {
                    return -3;
                }
            }
            strcpy(box->name, rec->name);
            box->unused28 = rec->unused24;
            box->unused2C = rec->unused28;
            box->unused30 = rec->unused2C;
            box->unused34 = rec->unused30;
            box->unused20 = rec->unused34;
            box->unused24 = rec->unused38;
            box->unused38 = rec->unused3C;
            box->unused3C = rec->unused40;
            box->unused3D = rec->unused41;
            box->depth = rec->depth;
            box->pulse.from = rec->color;
            box->pulse.to = rec->color;
            box->pulse.cur = rec->color;
            box->pulse.period = -1;
            p = (u8 *) (rec + 1);
        } else if (type == REC_MODEL) {
            MenuRecModel *rec = (MenuRecModel *) p;
            MenuModel *model;

            if (rec->fixed != 0) {
                if (item->model != NULL) {
                    return -8;
                }
                model = Mem_AllocZero(sizeof(MenuModel));
                if (model == NULL) {
                    return -3;
                }
                item->model = model;
            } else {
                model = MenuModel_New(item);
                if (model == NULL) {
                    return -3;
                }
            }
            sprintf(model->name, &s_MenuParse_Fmt, rec->name);
            sprintf(model->texName, &s_MenuParse_Fmt, rec->texName);
            sprintf(model->tex2Name, &s_MenuParse_Fmt, rec->tex2Name);
            model->fixed = rec->fixed;
            model->altRsc = rec->altRsc;
            model->texAltRsc = rec->texAltRsc;
            model->flags = rec->flags;
            model->screenX = rec->screenX;
            model->screenY = rec->screenY;
            copyVec3(&model->pos, &rec->pos);
            model->rot.y = rec->rot.y;
            model->rot.x = rec->rot.x;
            model->rot.z = rec->rot.z;
            model->look[0] = rec->look[0];
            model->look[1] = rec->look[1];
            model->variant = rec->variant;
            model->unusedCC = rec->unusedC0;
            model->semi = rec->semi;
            model->otBias = rec->otBias;
            model->unusedD8 = rec->unusedCC;
            model->unusedDC = rec->unusedD0;
            model->unusedE0 = rec->unusedD4;
            /* La copia de una matriz que es miembro de la estructura, como la expande el compilador de C++. */
            {
                s32 *d = model->unusedE4;
                s32 j = 2;
                s32 *s = rec->unusedD8;

                do {
                    *d++ = *s++;
                } while (--j != -1);
            }
            {
                u16 *d = model->unusedF4;
                s32 j = 2;
                u16 *s = rec->unusedE4;

                do {
                    *d++ = *s++;
                } while (--j != -1);
            }
            model->unusedFC = rec->unusedEC;
            setVector(&model->scale, rec->scale.x, rec->scale.y, rec->scale.z);
            p = (u8 *) (rec + 1);
        } else if (type == REC_MOVIE) {
            MenuRecMovie *rec = (MenuRecMovie *) p;
            MenuMovie *movie = MenuMovie_New(item);

            if (movie == NULL) {
                return -3;
            }
            sprintf(movie->name, &s_MenuParse_Fmt, rec->name);
            movie->lastFrame = rec->lastFrame;
            movie->doubleSpeed = rec->doubleSpeed;
            p = (u8 *) (rec + 1);
        } else if (type == REC_TABLE) {
            MenuRecTable *rec = (MenuRecTable *) p;
            MenuTbl *tbl;
            s32 n;

            if (menu->table != NULL) {
                return -6;
            }
            n = rec->count * 4;
            tbl = Mem_AllocZero(n + 8);
            if (tbl == NULL) {
                goto nomem;
            }
            tbl->count = rec->count;
            tbl->data = (u8 *) (tbl + 1);
            rec->data = (u8 *) (rec + 1);
            menu->table = tbl;
            memcpy(tbl->data, rec->data, tbl->count * 4);
            p += n + 0xC;
        } else {
            return -6;
        }
    } while (p < end);
    return 0;
nomem:
    return -3;
}

INCLUDE_RODATA("asm/shell/nonmatchings/menu", s_MenuParse_Fmt);

extern char s_MenuNoLink[];

INCLUDE_RODATA("asm/shell/nonmatchings/menu", s_MenuNoLink);

/* Enlaza cada elemento con la pantalla que nombra su linkName (o con ninguna). */
void Menu_ResolveLinks(void) {
    char buf[0x20];
    Menu *a = g_pMenuFirst;

    WHILE(a != NULL) {
        MenuItem *item;

        item = a->first;
        WHILE(item != NULL) {
            sprintf(buf, &s_MenuParse_Fmt, item->linkName);
            if (StrCmpNoCase(buf, s_MenuNoLink) != 0) {
                Menu *c = g_pMenuFirst;

                WHILE(c != NULL) {
                    if (StrCmpNoCase(buf, c->name) == 0) {
                        item->link = c;
                    }
                    c = c->next;
                }
            }
            item = item->next;
        }
        a = a->next;
    }
}

/* Monta la pose inicial (posición, rotación, luz y color) de un MenuModel a partir de su variante actual. */
void MenuModel_GetPose(MenuModel *mm, ModelXform *xf, CVECTOR *color) {
    s32 n;

    memset(xf, 0, sizeof(ModelXform));
    setVector(&xf->pos, mm->pos.x, mm->pos.y, mm->pos.z);
    setVector(&xf->rot, mm->rot.x, mm->rot.y, mm->rot.z);
    n = mm->variant;
    color->r = mm->look[n].r;
    color->g = mm->look[n].g;
    color->b = mm->look[n].b;
    xf->light.m[0][0] = -mm->look[n].light[0];
    xf->light.m[0][1] = -mm->look[n].light[1];
    xf->light.m[0][2] = -mm->look[n].light[2];
    xf->light.m[1][0] = -mm->look[n].light[3];
    xf->light.m[1][1] = -mm->look[n].light[4];
    xf->light.m[1][2] = -mm->look[n].light[5];
    xf->light.m[2][0] = -mm->look[n].light[6];
    xf->light.m[2][1] = -mm->look[n].light[7];
    xf->light.m[2][2] = -mm->look[n].light[8];
    xf->color.m[0][0] = mm->look[n].color[0];
    xf->color.m[1][0] = mm->look[n].color[1];
    xf->color.m[2][0] = mm->look[n].color[2];
    xf->color.m[0][1] = mm->look[n].color[3];
    xf->color.m[1][1] = mm->look[n].color[4];
    xf->color.m[2][1] = mm->look[n].color[5];
    xf->color.m[0][2] = mm->look[n].color[6];
    xf->color.m[1][2] = mm->look[n].color[7];
    xf->color.m[2][2] = mm->look[n].color[8];
    xf->back.r = mm->look[n].backR;
    xf->back.g = mm->look[n].backG;
    xf->back.b = mm->look[n].backB;
}

extern char s_MenuModelLoad_Item[];

/* Carga las dos texturas y el modelo de un MenuModel desde el .rsc. */
s32 MenuModel_Load(MenuModel *mm, Rsc *rscA, Rsc *rscB) {
    Rsc *rsc;

    /* Cada recurso solo si su nombre no es `NULL`, del archivo principal o del alternativo: textura (con
       TEX_SEMITRANS si el modelo es semitransparente, si no opaca: modo 8), textura del reflejo y modelo. */
    if (StrCmpNoCase(mm->texName, s_MenuModelLoad_Item) != 0) {
        s32 idx;
        void *p;

        rsc = mm->texAltRsc ? rscB : rscA;
        p = Rsc_Find(rsc, mm->texName, &idx);
        if (p == NULL) {
            return -7;
        }
        if (mm->semi) {
            mm->tex = TexList_Load(p, rsc->entries[idx].size, 4);
        } else {
            mm->tex = TexList_Load(p, rsc->entries[idx].size, 8);
        }
        if (mm->tex == 0) {
            return -7;
        }
    }
    if (StrCmpNoCase(mm->tex2Name, s_MenuModelLoad_Item) != 0) {
        s32 idx;
        void *p;

        rsc = mm->texAltRsc ? rscB : rscA;
        p = Rsc_Find(rsc, mm->tex2Name, &idx);
        if (p == NULL) {
            return -7;
        }
        mm->tex2 = TexList_Load(p, rsc->entries[idx].size, 4);
        if (mm->tex2 == 0) {
            return -7;
        }
    }
    if (StrCmpNoCase(mm->name, s_MenuModelLoad_Item) != 0) {
        s32 idx;
        void *p;
        ModelXform xf;
        CVECTOR col;

        rsc = mm->altRsc ? rscB : rscA;
        p = Rsc_Find(rsc, mm->name, &idx);
        if (p == NULL) {
            return -7;
        }
        MenuModel_GetPose(mm, &xf, &col);
        if (mm->semi) {
            mm->flags |= MODEL_SEMITRANS;
        }
        mm->model = Model_Create(p, (s32) &xf, mm->flags, &col, mm->otBias);
        if (mm->model == 0) {
            return -7;
        }
        /* El modelo se queda con la textura que le toca según su tipo; el de reflejo prepara su mapa. */
        if ((mm->flags & MODEL_TYPE) == MODEL_FT3_SPHERE) {
            (mm->model)->texList = mm->tex;
        }
        if ((mm->flags & MODEL_TYPE) == MODEL_FT3_ENV) {
            (mm->model)->texList = mm->tex2;
            Model_InitEnvMap(mm->model);
        }
    }
    return 0;
}

/* Carga la textura de una imagen desde el .rsc (el nombre `NULL`: sin textura); con `semi`, semitransparente
   en su modo `abr`; con `altRsc`, del segundo .rsc. */
s32 MenuImage_Load(MenuImage *img, Rsc *rsc, Rsc *rsc2) {
    Rsc *src;
    void *r;
    s32 idx;

    if (StrCmpNoCase(img->name, s_MenuModelLoad_Item) == 0) {
        img->tex = NULL;
        return 0;
    }
    src = rsc;
    if (img->altRsc != 0) {
        src = rsc2;
    }
    r = Rsc_Find(src, img->name, &idx);
    if (r == NULL) {
        return -7;
    }
    if (img->semi != 0) {
        img->tex = TexList_Load(r, src->entries[idx].size, (s16) (img->abr | 4));
    } else {
        img->tex = TexList_Load(r, src->entries[idx].size, 8);
    }
    if (img->tex == NULL) {
        return -7;
    }
    return 0;
}

/* Carga texturas y modelo de cada actor de la pantalla (y su copia de sombra) y prepara su pista. */
s32 Menu_LoadActors(Menu *menu, Rsc *rsc, Rsc *rsc2) {
    MenuActor *actor;
    Rsc *lib;

    if (menu == NULL || (rsc == 0 && rsc2 == 0)) {
        return -2;
    }
    if (menu->firstActor == NULL) {
        return 2;
    }
    if (rsc == 0 || rsc2 == 0) {
        if (rsc == 0) {
            rsc = rsc2;
        } else {
            rsc2 = rsc;
        }
    }
    actor = menu->firstActor;
    WHILE(actor != NULL) {
        if (StrCmpNoCase(actor->texName, s_MenuModelLoad_Item) != 0) {
            s32 idx;
            void *t;

            lib = actor->altRsc ? rsc2 : rsc;
            t = Rsc_Find(lib, actor->texName, &idx);
            if (t == NULL) {
                return -7;
            }
            if ((actor->flags & MODEL_SEMITRANS) || actor->hasShadow != 0) {
                actor->tex = TexList_Load(t, lib->entries[idx].size, 4);
            } else {
                actor->tex = TexList_Load(t, lib->entries[idx].size, 8);
            }
            if (actor->tex == 0) {
                return -7;
            }
        }
        if (StrCmpNoCase(actor->tex2Name, s_MenuModelLoad_Item) != 0) {
            s32 idx;
            void *t;

            lib = actor->altRsc ? rsc2 : rsc;
            t = Rsc_Find(lib, actor->tex2Name, &idx);
            if (t == NULL) {
                return -7;
            }
            actor->tex2 = TexList_Load(t, lib->entries[idx].size, 4);
            if (actor->tex2 == 0) {
                return -7;
            }
        }
        if (StrCmpNoCase(actor->name, s_MenuModelLoad_Item) != 0) {
            s32 idx;
            void *t;

            lib = actor->altRsc ? rsc2 : rsc;
            t = Rsc_Find(lib, actor->name, &idx);
            if (t == NULL) {
                return -7;
            }
            actor->model = Model_Create(t, 0, actor->flags, 0, 0);
            if (actor->model == NULL) {
                return -7;
            }
            if ((actor->flags & MODEL_TYPE) == MODEL_FT3_SPHERE) {
                actor->model->texList = actor->tex;
            }
            if ((actor->flags & MODEL_TYPE) == MODEL_FT3_ENV) {
                actor->model->texList = actor->tex2;
                Model_InitEnvMap(actor->model);
            }
            actor->model->otBias = actor->otBias;
            if (actor->hasShadow != 0) {
                actor->shadow = Model_Create(t, 0, actor->flags | MODEL_SEMITRANS, 0, 0);
                if (actor->shadow == NULL) {
                    return -7;
                }
                actor->shadow->xform.scale = actor->shadowScale;
                actor->shadow->xform.scaled = 1;
                actor->shadow->otBias = actor->otBias;
                if ((actor->flags & MODEL_TYPE) == MODEL_FT3_SPHERE) {
                    actor->shadow->texList = actor->tex;
                }
                if ((actor->flags & MODEL_TYPE) == MODEL_FT3_ENV) {
                    actor->shadow->texList = actor->tex2;
                    Model_InitEnvMap(actor->shadow);
                }
            }
        }
        actor->track->model = actor->model;
        ActorTrack_Prepare(actor->track);
        actor = actor->next;
    }
    return 0;
}

/* Libera texturas y modelos de los actores (y su copia de sombra). Devuelve 0; -2 sin pantalla, 2 sin actores y -4 si
   falla una liberación, que corta. */
s32 Menu_UnloadActors(Menu *menu) {
    s32 r;
    MenuActor *first;
    MenuActor *actor;

    if (menu == NULL) {
        return -2;
    }
    first = menu->firstActor;
    if (first != NULL) {
        actor = first;
    } else {
        return 2;
    }
    for (; actor != NULL; r = 0) {
        TexList *tex2;
        Model *model;
        Model *model2;
        TexList *tex = actor->tex;

        if (tex != 0) {
            r = -4;
            if (TexList_Free(tex) < 0) {
                return r;
            }
            actor->tex = 0;
        }
        tex2 = actor->tex2;
        if (tex2 != 0) {
            r = -4;
            if (TexList_Free(tex2) < 0) {
                return r;
            }
            actor->tex2 = 0;
        }
        model = actor->model;
        if (model != 0) {
            r = -4;
            if (Model_Free(model) < 0) {
                return r;
            }
            actor->model = NULL;
        }
        model2 = actor->shadow;
        if (model2 != 0) {
            r = -4;
            if (Model_Free(model2) < 0) {
                return r;
            }
            actor->shadow = NULL;
        }
        actor = actor->next;

    }
    return r;
}

/* Carga las imágenes y modelos de los dos grupos sueltos (fondo y primer plano). */
s32 Menu_LoadBackdrop(Menu *menu, Rsc *rsc, Rsc *rsc2) {
    MenuImage *image;
    MenuModel *mmodel;
    s32 ret;

    if (menu == NULL || (rsc == 0 && rsc2 == 0)) {
        return -2;
    }
    /* Con un solo .rsc, sirve para los dos. */
    if (rsc == 0) {
        rsc = rsc2;
    } else if (rsc2 == 0) {
        rsc2 = rsc;
    }
    /* Primero las imágenes del fondo y del primer plano, luego sus modelos; el primer error se devuelve. */
    if (menu->backdrop != NULL) {
        for (image = menu->backdrop->firstOption; image != NULL; image = image->next) {
            ret = MenuImage_Load(image, rsc, rsc2);
            if (ret < 0) {
                return ret;
            }
        }
    }
    if (menu->overlay != NULL) {
        for (image = menu->overlay->firstOption; image != NULL; image = image->next) {
            ret = MenuImage_Load(image, rsc, rsc2);
            if (ret < 0) {
                return ret;
            }
        }
    }
    if (menu->backdrop != NULL) {
        for (mmodel = menu->backdrop->firstModel; mmodel != NULL; mmodel = mmodel->next) {
            ret = MenuModel_Load(mmodel, rsc, rsc2);
            if (ret < 0) {
                return ret;
            }
        }
    }
    if (menu->overlay != NULL) {
        for (mmodel = menu->overlay->firstModel; mmodel != NULL; mmodel = mmodel->next) {
            ret = MenuModel_Load(mmodel, rsc, rsc2);
            if (ret < 0) {
                return ret;
            }
        }
    }
    return 0;
}

/* Libera las imágenes y modelos de los dos grupos sueltos. */
s32 Menu_UnloadBackdrop(Menu *menu) {
    MenuItem *item;
    MenuImage *img;
    MenuModel *mm;

    if (menu == NULL) {
        return -2;
    }
    /* Las texturas de las imágenes de los dos grupos (un error corta) y luego modelo y texturas de sus modelos (aquí
       los errores se ignoran). */
    item = menu->backdrop;
    if (item != NULL) {
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->tex != NULL) {
                if (TexList_Free(img->tex) < 0) {
                    return -4;
                }
                img->tex = NULL;
            }
        }
    }
    item = menu->overlay;
    if (item != NULL) {
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->tex != NULL) {
                if (TexList_Free(img->tex) < 0) {
                    return -4;
                }
                img->tex = NULL;
            }
        }
    }
    item = menu->backdrop;
    if (item != NULL) {
        for (mm = item->firstModel; mm != NULL; mm = mm->next) {
            if (mm->model != 0) {
                Model_Free(mm->model);
                mm->model = 0;
            }
            if (mm->tex != 0) {
                TexList_Free(mm->tex);
                mm->tex = 0;
            }
            if (mm->tex2 != 0) {
                TexList_Free(mm->tex2);
                mm->tex2 = 0;
            }
        }
    }
    item = menu->overlay;
    if (item != NULL) {
        for (mm = item->firstModel; mm != NULL; mm = mm->next) {
            if (mm->model != 0) {
                Model_Free(mm->model);
                mm->model = 0;
            }
            if (mm->tex != 0) {
                TexList_Free(mm->tex);
                mm->tex = 0;
            }
            if (mm->tex2 != 0) {
                TexList_Free(mm->tex2);
                mm->tex2 = 0;
            }
        }
    }
    return 0;
}

/* Copia los parámetros de reproducción a los vídeos del fondo (o pone los de por defecto, 320x240). */
s32 Menu_SetMovieParams(Menu *menu, s32 params) {
    MenuMovie *movie;
    MenuItem *item = menu->backdrop;

    /* El original lee `menu->backdrop` antes de mirar si es NULL. */
    if (menu == NULL) {
        return -2;
    }
    if (item == NULL) {
        return 1;
    }
    for (movie = item->firstMovie; movie != NULL; movie = movie->next) {
        if (params != 0) {
            memcpy(&movie->rgb24, params, 0x28);
        } else {
            movie->rgb24 = 0;
            movie->screenW = 0x140;
            movie->x = 0;
            movie->y = 0;
            movie->frameW = 0x140;
            movie->frameH = 0xF0;
            movie->paramLastFrame = 0x7FFFFFFF;
            movie->vlcSize = 0;
            movie->volume = 0x7F;
            movie->pollCb = 0;
            movie->keep = 0;
            movie->keepX = 0;
            movie->keepY = 0;
        }
    }
    return 0;
}

/* Dibuja el primer plano y el fondo. Si el fondo tiene un vídeo, lo reproduce entero (Movie_PlayFile) en lugar de
   dibujar sus imágenes y modelos. */
s32 Menu_DrawBackdrop(Menu *menu) {
    MenuImage *img;
    MenuImage *image;
    MenuModel *mmodel;
    MenuItem *item = menu->backdrop;
    s32 r = -2;

    if (menu == NULL) {
        return r;
    }
    if (menu->overlay != NULL) {
        Menu_DrawOverlay(menu);
    }
    r = 1;
    if (item == NULL) {
        return r;
    }
    if (item->curMovie != NULL) {
        memset(&g_MovieParams, 0, sizeof(g_MovieParams));
        memcpy(&g_MovieParams, &item->curMovie->rgb24, sizeof(g_MovieParams));
        g_MovieParams.lastFrame = item->curMovie->lastFrame;
        /* item->curMovie: escrito como campo cambia el código */
        if ((*&item->curMovie)->doubleSpeed != 0) {
            g_MovieDoubleSpeed = 1;
        } else {
            g_MovieDoubleSpeed = 0;
        }
        r = -9;
        if (Movie_PlayFile(item->curMovie->name) < 0) {
            return r;
        }
        return 0;
    }
    image = item->firstOption;
    for (img = image; image != NULL; img = image) {
        MenuImage_Draw(img, 1);
        image = image->next;
    }
    for (mmodel = item->firstModel; mmodel != NULL; mmodel = mmodel->next) {
        MenuModel_Draw(mmodel);
    }
    return 0;
}

/* Dibuja las imágenes y modelos del grupo de primer plano. */
s32 Menu_DrawOverlay(Menu *menu) {
    MenuImage *image;
    MenuModel *mmodel;
    MenuItem *item = menu->overlay;

    /* `menu->overlay` ya se ha leído antes de comprobar que `menu` no es NULL. */
    if (menu == NULL) {
        return -2;
    }
    if (item == NULL) {
        return 1;
    }
    for (image = item->firstOption; image != NULL; image = image->next) {
        MenuImage_Draw(image, 1);
    }
    for (mmodel = item->firstModel; mmodel != NULL; mmodel = mmodel->next) {
        MenuModel_Draw(mmodel);
    }
    return 0;
}

/* Avanza la pista de cada actor visible y dibuja su copia de sombra. */
s32 Menu_DrawActors(Menu *menu) {
    MenuActor *actor;
    s32 i;

    if (menu == 0) {
        return -2;
    }
    if (menu->firstActor == NULL) {
        return 2;
    }
    actor = menu->firstActor;
    WHILE(actor != NULL) {
        if (actor->hidden == 0 && actor->track != NULL) {
            ActorTrack_Step(actor->track);
            /* La sombra copia la pose y la mezcla del modelo con su propia escala; al empezar un paso de la pista
               arranca la misma animación que él. */
            if (actor->shadow != NULL && actor->hasShadow != 0) {
                Model *shadow;
                ActorKey *key;
                s32 k;
                ModelXform tmp = actor->model->xform;

                actor->shadow->xform = tmp;
                actor->shadow->xform.scaled = 1;
                actor->shadow->xform.scale = actor->shadowScale;
                actor->shadow->blendOn = actor->model->blendOn;
                actor->shadow->blendVerts = actor->model->blendVerts;
                key = actor->track->cur;
                if (key->stepNo == 0) {
                    Model *a2 = actor->shadow;
                    s32 n = key->anim;

                    if (a2 != NULL && a2->animCount - 1 >= n) {
                        ModelAnim *q = a2->firstAnim;
                        ModelAnim *curAnim;

                        for (i = 0; i < n; i++) {
                            q = q->next;
                        }
                        a2->curAnim = q;
                        a2->looped = 0;
                        a2->tick = a2->tickStart;
                        curAnim = a2->curAnim;
                        curAnim->curFrame = curAnim->firstFrame;
                    }
                }
                /* Se dibuja centrada en el punto de pantalla del paso, con luz si su tipo la usa, y se restaura el
                   centro. */
                SetGeomOffset(actor->track->cur->cur.screenX >> 16,
                              actor->track->cur->cur.screenY >> 16);
                shadow = actor->shadow;
                if (shadow->type == MODEL_FT3_SPHERE || shadow->type == MODEL_FT3_ENV) {
                    Model_UpdateEnvMap(shadow);
                }
                k = shadow->type;
                if (k == 1 || k == 3 || k == 4) {
                    Pose_SetLight(&shadow->xform);
                }
                Pose_SetMatrix(&shadow->xform);
                Model_Draw(shadow, 1);
                SetGeomOffset(g_Gfx.centerX, g_Gfx.centerY);
            }
        }
        actor = actor->next;
    }
    return 0;
}

/* Carga las imágenes y modelos de todos los elementos de la pantalla. */
s32 Menu_LoadItems(Menu *menu, Rsc *rsc, Rsc *rsc2) {
    MenuItem *item;
    MenuImage *image;
    MenuModel *model;
    s32 ret;

    if (menu == NULL) {
        return -2;
    }
    item = menu->first;
    while (1) {
        if (item == NULL) {
            return 0;
        }
        if (item->model != NULL && (ret = MenuModel_Load(item->model, rsc, rsc2)) < 0) {
            return ret;
        }
        if (item->label != NULL && (ret = MenuImage_Load(item->label, rsc, rsc2)) < 0) {
            return ret;
        }
        for (image = item->firstOption; image != NULL; image = image->next) {
            if ((ret = MenuImage_Load(image, rsc, rsc2)) < 0) {
                return ret;
            }
        }
        for (model = item->firstModel; model != NULL; model = model->next) {
            if ((ret = MenuModel_Load(model, rsc, rsc2)) < 0) {
                return ret;
            }
        }
        item = item->next;
    }
}

/* Libera las imágenes y modelos de todos los elementos. */
s32 Menu_UnloadItems(Menu *menu) {
    MenuItem *item;
    MenuModel *mm;

    if (menu == NULL) {
        return -2;
    }
    item = menu->first;
    while (1) {
        MenuImage *img;

        if (item == NULL) {
            return 0;
        }
        /* De cada elemento: textura de la etiqueta, modelo propio con sus dos texturas, imágenes de las opciones y
           modelos sueltos. El primer error corta. */
        img = item->label;
        if (img != NULL && img->tex != 0) {
            if (TexList_Free(img->tex) < 0) {
                return -4;
            }
            img->tex = 0;
        }
        if (item->model != NULL) {
            mm = item->model;
            if (mm->model != 0) {
                if (Model_Free(mm->model) < 0) {
                    return -4;
                }
                item->model->model = 0;
            }
            if (item->model->tex != 0) {
                if (TexList_Free(item->model->tex) < 0) {
                    return -4;
                }
                item->model->tex = 0;
            }
            if (item->model->tex2 != 0) {
                if (TexList_Free(item->model->tex2) < 0) {
                    return -4;
                }
                item->model->tex2 = 0;
            }
        }
        for (img = item->firstOption; img != NULL; img = img->next) {
            if (img->tex != 0) {
                if (TexList_Free(img->tex) < 0) {
                    return -4;
                }
                img->tex = 0;
            }
        }
        for (mm = item->firstModel; mm != NULL; mm = mm->next) {
            if (mm->model != 0) {
                if (Model_Free(mm->model) < 0) {
                    return -4;
                }
                mm->model = 0;
            }
            if (mm->tex != 0) {
                if (TexList_Free(mm->tex) < 0) {
                    return -4;
                }
                mm->tex = 0;
            }
            if (mm->tex2 != 0) {
                if (TexList_Free(mm->tex2) < 0) {
                    return -4;
                }
                mm->tex2 = 0;
            }
        }
        item = item->next;
    }
}

INCLUDE_RODATA("asm/shell/nonmatchings/menu", s_MenuModelLoad_Item);

/* Dibuja cada elemento visible con su estilo (1 a 15), o todos con el estilo forzado, salvo el 4, que dibuja solo el
 * elegido. */
s32 Menu_DrawItems(Menu *menu, u32 style) {
    MenuItem *item;
    s32 sel;

    if (menu == NULL) {
        return -2;
    }
    if (style >= 16) {
        return -2;
    }
    /* Estilo 4 forzado: solo el elemento elegido. Si no, cada elemento con el suyo (el número viene del guion del
       menú); el 7, siempre resaltado. */
    if (style == 4) {
        if (menu->cur->hidden == 0) {
            MenuItem_DrawStyle1(menu->cur, 1);
        }
        return 0;
    }
    item = menu->first;
    WHILE(item != NULL) {
        u32 t;

        if (item == menu->cur || item->lit != 0) {
            sel = 1;
        } else {
            sel = 0;
        }
        t = style;
        if (t == 0) {
            t = item->style;
        }
        if (item->hidden == 0) {
            switch (t) {
            case 1:
            case 4:
                MenuItem_DrawStyle1(item, sel);
                break;
            case 2:
                MenuItem_DrawStyle2(item, sel);
                break;
            case 3:
                MenuItem_DrawStyle3(item, sel);
                break;
            case 5:
                MenuItem_DrawStyle5(item);
                break;
            case 6:
                MenuItem_DrawStyle6(item);
                break;
            case 8:
                MenuItem_DrawStyle8(item);
                break;
            case 7:
                MenuItem_DrawStyle1(item, 1);
                break;
            case 9:
                MenuItem_DrawStyle9(item);
                break;
            case 10:
                MenuItem_DrawStyle10(item);
                break;
            case 11:
                MenuItem_DrawStyle11(item);
                break;
            case 12:
                MenuItem_DrawStyle12(item);
                break;
            case 13:
                MenuItem_DrawStyle13(item);
                break;
            case 14:
                MenuItem_DrawStyle14(item);
                break;
            case 15:
                MenuItem_DrawStyle15(item);
                break;
            default:
                return -10;
            }
        }
        item = item->next;
    }
    return 0;
}

RODATA_PAD(1);
