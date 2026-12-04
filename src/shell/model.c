/* Modelos de los menús: animación, luces y dibujo. */
#include "game.h"

s32 RotTransPers(void *, void *, s32 *, s32 *);
void SetTexWindow(void *, void *);
void VectorNormal(VECTOR *, VECTOR *);
Model *Model_Load(ModelHdr *hdr, s32 xform, s16 flags, CVECTOR *color, s32 otBias, u8 sharedData);
ModelFrame *ModelAnim_AddFrame(ModelAnim *anim);
ModelAnim *Model_AddAnim(Model *obj);
void Lights_ToFixed(LightPose *src, LightFixed *dst);
void Lights_FromFixed(LightFixed *src, LightPose *dst);
void LightBlend_Setup(LightBlend *blend, LightPose *from, LightPose *pose);
void Model_Nop(Model *model, u32 *ot);
void Model_DrawBounds(Model *obj, u32 *ot);
extern u8 g_ModelDebugNop;
extern u8 g_ModelShowBounds;
extern u8 g_BoundsColor[];
extern s32 g_ModelError;

/* Crea un modelo sobre los datos del recurso: Model_Load con `sharedData` 1 (Model_Free no libera los vértices
 * animados ni la tabla de normales del archivo, `srcNorms`, que son del recurso). */
Model *Model_Create(ModelHdr *hdr, s32 xform, s16 flags, CVECTOR *color, s32 otBias) {
    return Model_Load(hdr, xform, flags, color, otBias, 1);
}

s32 Model_FreeAnims(Model *model);

/* Reserva un Model (0x500) y lo monta leyendo los datos del recurso (animaciones y fotogramas, mallas, primitivas por búfer). */
Model *Model_Load(ModelHdr *hdr, s32 xform, s16 flags, CVECTOR *color, s32 otBias, u8 sharedData) {
    ModelHdr *h;
    ModelFileFace *face;
    u8 *s;
    SVECTOR *animVerts;
    s32 i;
    s32 j;
    s32 num;
    s32 k;
    Model *model = Mem_AllocZero(sizeof(Model));

    if (model == NULL) {
        g_ModelError = -3;
        return NULL;
    }
    /* Cabecera: tipo de primitiva, color (o gris), y las secciones del archivo una detrás de otra: fotogramas por
       animación, vértices, normales, caras y vértices animados. */
    h = hdr;
    model->type = flags & MODEL_TYPE;
    model->unused20 = 5;
    model->sharedData = sharedData;
    model->trackVertCount = h->vertCount;
    model->otBias = otBias;
    if (color != NULL) {
        model->col = *color;
    } else {
        model->col.r = model->col.g = model->col.b = 0x80;
    }
    if (model->type == MODEL_G3 || model->type == MODEL_GT3) {
        model->gouraud = 1;
    }
    s = (u8 *) (h + 1);
    h->animFrameCounts = (s32 *) s;
    s += h->animCount * 4;
    model->drawnVerts = (SVECTOR *) s;
    h->verts = (SVECTOR *) s;
    s += h->vertCount * 8;
    h->norms = (SVECTOR *) s;
    s += h->normCount * 8;
    h->faces = (ModelFileFace *) s;
    s += h->faceCount * 0x24;
    h->animVerts = (SVECTOR *) s;
    /* Luz y color: los que se pasan o una luz blanca de frente. */
    if (xform != 0) {
        model->xform = *(ModelXform *) xform;
    } else {
        model->xform.light.m[0][2] = -0x1000;
        model->xform.color.m[0][0] = 0x1000;
        model->xform.color.m[1][0] = 0x1000;
        model->xform.color.m[2][0] = 0x1000;
        model->xform.light.m[0][0] = 0;
        model->xform.light.m[0][1] = 0;
        model->xform.back.r = 0x80;
        model->xform.back.g = 0x80;
        model->xform.back.b = 0x80;
    }
    /* Una tabla de caras del tipo del modelo, con dos primitivas por cara (doble búfer) ya preparadas: color de la
       cara o el fijo, textura, semitransparencia. */
    face = h->faces;
    if (model->type == MODEL_F3) {
        s32 j;
        FaceF3 *f = malloc(h->faceCount * sizeof(FaceF3));

        if (f == NULL) {
            g_ModelError = -3;
            goto free_m;
        }
        i = 0;
        model->flatFaces = f;
        model->flatCount = h->faceCount;
        WHILE(i < h->faceCount) {
            memcpy(f->vert, face->vert, sizeof(face->vert) + sizeof(face->norm));
            for (j = 0; j < 2; j++) {
                setPolyF3(&f->prim[j]);
                if (flags & MODEL_SEMITRANS) {
                    setSemiTrans(&f->prim[j], 1);
                }
                if (color != NULL) {
                    setRGB0(&f->prim[j], color->r, color->g, color->b);
                } else {
                    setRGB0(&f->prim[j], face->col[0].r, face->col[0].g, face->col[0].b);
                }
            }
            i++;
            face++;
            f++;
        }
    } else if (model->type == MODEL_G3) {
        s32 j;
        FaceG3 *f = malloc(h->faceCount * sizeof(FaceG3));

        if (f == NULL) {
            g_ModelError = -3;
            goto free_m;
        }
        i = 0;
        model->gouraudFaces = f;
        model->gouraudCount = h->faceCount;
        WHILE(i < h->faceCount) {
            memcpy(f->vert, face->vert, sizeof(face->vert) + sizeof(face->norm));
            for (j = 0; j < 2; j++) {
                setPolyG3(&f->prim[j]);
                if (flags & MODEL_SEMITRANS) {
                    setSemiTrans(&f->prim[j], 1);
                }
                if (color != NULL) {
                    setRGB0(&f->prim[j], color->r, color->g, color->b);
                    setRGB1(&f->prim[j], color->r, color->g, color->b);
                    setRGB2(&f->prim[j], color->r, color->g, color->b);
                } else {
                    setRGB0(&f->prim[j], face->col[0].r, face->col[0].g, face->col[0].b);
                    setRGB1(&f->prim[j], face->col[1].r, face->col[1].g, face->col[1].b);
                    setRGB2(&f->prim[j], face->col[2].r, face->col[2].g, face->col[2].b);
                }
            }
            i++;
            face++;
            f++;
        }
    } else if (model->type == MODEL_FT3 || model->type == MODEL_FT3_SPHERE || model->type == MODEL_FT3_ENV) {
        FaceFT3 *f;
        s32 j;
        FaceFT3 *mem;

        num = h->faceCount * sizeof(FaceFT3);
        mem = malloc(num);
        f = mem;
        if (mem == NULL) {
            g_ModelError = -3;
            goto free_m;
        }
        if (model->type == MODEL_FT3_ENV) {
            if ((model->envPrims = malloc(num)) == NULL) {
                g_ModelError = -3;
                goto free_m;
            }
        }
        i = 0;
        model->texFaces = mem;
        model->texCount = h->faceCount;
        WHILE(i < h->faceCount) {
            memcpy(f->vert, face->vert, sizeof(face->vert) + sizeof(face->norm));
            for (j = 0; j < 2; j++) {
                setPolyFT3(&f->prim[j]);
                if (flags & MODEL_SEMITRANS) {
                    setSemiTrans(&f->prim[j], 1);
                }
                setUV3(&f->prim[j], face->uv[0][0], face->uv[0][1], face->uv[1][0], face->uv[1][1], face->uv[2][0],
                       face->uv[2][1]);
                f->prim[j].tpage = face->tpage;
                f->prim[j].clut = face->clut;
                if (color != NULL) {
                    setRGB0(&f->prim[j], color->r, color->g, color->b);
                } else {
                    setRGB0(&f->prim[j], 0x80, 0x80, 0x80);
                }
            }
            i++;
            face++;
            f++;
        }
    } else if (model->type == MODEL_GT3) {
        s32 j;
        FaceGT3 *f = malloc(h->faceCount * sizeof(FaceGT3));

        if (f == NULL) {
            g_ModelError = -3;
            goto free_m;
        }
        i = 0;
        model->gtFaces = f;
        model->gtCount = h->faceCount;
        WHILE(i < h->faceCount) {
            memcpy(f->vert, face->vert, sizeof(face->vert) + sizeof(face->norm));
            for (j = 0; j < 2; j++) {
                setPolyGT3(&f->prim[j]);
                if (flags & MODEL_SEMITRANS) {
                    setSemiTrans(&f->prim[j], 1);
                }
                setUV3(&f->prim[j], face->uv[0][0], face->uv[0][1], face->uv[1][0], face->uv[1][1], face->uv[2][0],
                       face->uv[2][1]);
                f->prim[j].tpage = face->tpage;
                f->prim[j].clut = face->clut;
                if (color != NULL) {
                    setRGB0(&f->prim[j], color->r, color->g, color->b);
                    setRGB1(&f->prim[j], color->r, color->g, color->b);
                    setRGB2(&f->prim[j], color->r, color->g, color->b);
                } else {
                    setRGB0(&f->prim[j], face->col[0].r, face->col[0].g, face->col[0].b);
                    setRGB1(&f->prim[j], face->col[1].r, face->col[1].g, face->col[1].b);
                    setRGB2(&f->prim[j], face->col[2].r, face->col[2].g, face->col[2].b);
                }
            }
            i++;
            face++;
            f++;
        }
    } else if (model->type == MODEL_GT4) {
        s32 j;
        s32 k;
        FaceGT4 *f = malloc(h->faceCount * sizeof(FaceGT4));

        if (f == NULL) {
            g_ModelError = -3;
            goto free_m;
        }
        i = 0;
        model->gt4Faces = f;
        model->gt4Count = h->faceCount;
        WHILE(i < h->faceCount) {
            memcpy(f->f.vert, face->vert, sizeof(face->vert) + sizeof(face->norm));
            for (j = 0; j < 2; j++) {
                setPolyGT3(&f->f.prim[j]);
                if (flags & MODEL_SEMITRANS) {
                    setSemiTrans(&f->f.prim[j], 1);
                }
                for (k = 0; k < 3; k++) {
                    f->u[k] = face->uv[k][0];
                    f->v[k] = face->uv[k][1];
                }
                f->f.prim[j].tpage = face->tpage;
                f->f.prim[j].clut = face->clut;
                if (color != NULL) {
                    setRGB0(&f->f.prim[j], color->r, color->g, color->b);
                    setRGB1(&f->f.prim[j], color->r, color->g, color->b);
                    setRGB2(&f->f.prim[j], color->r, color->g, color->b);
                } else {
                    setRGB0(&f->f.prim[j], face->col[0].r, face->col[0].g, face->col[0].b);
                    setRGB1(&f->f.prim[j], face->col[1].r, face->col[1].g, face->col[1].b);
                    setRGB2(&f->f.prim[j], face->col[2].r, face->col[2].g, face->col[2].b);
                }
            }
            i++;
            face++;
            f++;
        }
    }
    /* Animaciones y fotogramas en listas; cada fotograma apunta a su juego de vértices. */
    model->animVerts = h->animVerts;
    model->vertCount = h->vertCount;
    model->srcNorms = h->norms;
    animVerts = model->animVerts;
    for (k = 0; k < h->animCount; k++) {
        ModelAnim *anim = Model_AddAnim(model);

        if (anim == NULL) {
            goto no_anim;
        }
        anim->index = k;
        for (j = 0; j < h->animFrameCounts[k]; j++) {
            ModelFrame *frame = ModelAnim_AddFrame(anim);

            if (frame == NULL) {
                goto no_frame;
            }
            frame->index = j;
            frame->verts = animVerts;
            animVerts += model->vertCount;
        }
    }
    /* Caja envolvente de todos los fotogramas de la primera animación (sus 8 esquinas). */
    {
        SVECTOR mn;
        SVECTOR mx;
        ModelAnim *anim;
        ModelFrame *frame;
        SVECTOR *verts;
        s32 k;

        model->curAnim = model->firstAnim;
        frame = model->firstAnim->firstFrame;
        verts = frame->verts;
        mx = *verts;
        mn = mx;
        for (frame = (anim = model->firstAnim)->firstFrame; frame != NULL; frame = frame->next) {
            verts = frame->verts;
            for (k = 0; k < model->vertCount; k++, verts++) {
                if (verts->vx < mn.vx) {
                    mn.vx = verts->vx;
                }
                if (verts->vy < mn.vy) {
                    mn.vy = verts->vy;
                }
                if (verts->vz < mn.vz) {
                    mn.vz = verts->vz;
                }
                if (verts->vx > mx.vx) {
                    mx.vx = verts->vx;
                }
                if (verts->vy > mx.vy) {
                    mx.vy = verts->vy;
                }
                if (verts->vz > mx.vz) {
                    mx.vz = verts->vz;
                }
            }
        }
        copyVector(&model->box[0], &mn);
        setVector(&model->box[1], mx.vx, mn.vy, mn.vz);
        setVector(&model->box[2], mx.vx, mn.vy, mx.vz);
        setVector(&model->box[3], mn.vx, mn.vy, mx.vz);
        setVector(&model->box[4], mn.vx, mx.vy, mn.vz);
        setVector(&model->box[5], mx.vx, mx.vy, mn.vz);
        copyVector(&model->box[6], &mx);
        setVector(&model->box[7], mn.vx, mx.vy, mx.vz);
    }
    model->tickMax = 1;
    model->tickStart = 0;
    model->tick = 0;
    model->tickStep = 2;
    /* Con mapa de entorno: normal por vértice, media de las de las caras que lo usan (como mucho 64), y cada cara
       apunta a la de sus vértices. */
    if (model->type == MODEL_FT3_SPHERE || model->type == MODEL_FT3_ENV) {
        VECTOR sum;
        FaceFT3 *plist[64];
        s16 vidx[64];
        s16 nidx[64];
        VECTOR out;
        s32 pidx[64];
        void *uv;
        s32 n;
        s32 i;
        s32 j;
        SVECTOR *norms = malloc(h->vertCount * 4);

        if (norms == NULL) {
            g_ModelError = -3;
            goto free_rest;
        }
        uv = norms;
        norms = malloc(h->vertCount * sizeof(SVECTOR));
        if (norms == NULL) {
            g_ModelError = -3;
            goto free_74;
        }
        model->norms = norms;
        model->normCount = h->vertCount;
        model->envUV = uv;
        for (i = n = 0; i < h->vertCount; i++, n++) {
            FaceFT3 *f;
            s32 k;

            num = 0;
            for (j = 0, f = model->texFaces; j < model->texCount; j++, f++) {
                for (k = 0; k < 3; k++) {
                    if (f->vert[k] == i) {
                        plist[num] = f;
                        nidx[num] = f->norm[0];
                        vidx[num] = k;
                        pidx[num] = j;
                        num++;
                    }
                }
            }
            if (num > 64) {
                g_ModelError = -10;
                Mem_Free(model->norms);
                goto free_74;
            }
            sum.vx = sum.vy = sum.vz = 0;
            for (k = 0; k < num; k++) {
                sum.vx += (model->srcNorms)[nidx[k]].vx;
                sum.vy += (model->srcNorms)[nidx[k]].vy;
                sum.vz += (model->srcNorms)[nidx[k]].vz;
            }
            sum.vx /= k;
            sum.vy /= k;
            sum.vz /= k;
            VectorNormal(&sum, &out);
            copyVector(&model->norms[n], &out);
            for (k = 0; k < num; k++) {
                plist[k]->env[vidx[k]] = n;
            }
        }
    }
    return model;
no_anim:
    g_ModelError = -7;
    Model_FreeAnims(model);
    goto free_rest;
no_frame:
    g_ModelError = -6;
    Model_FreeAnims(model);
    goto free_rest;
free_74:
    Mem_Free(model->envUV);
free_rest:
    Mem_Free(model->envPrims);
    Mem_Free(model->flatFaces);
    Mem_Free(model->gouraudFaces);
    Mem_Free(model->texFaces);
    Mem_Free(model->gtFaces);
free_m:
    Mem_Free(model);
    return NULL;
}

/* Añade un fotograma (nodo de 0x14 bytes) a una animación. Cada fotograma apunta a su juego de vértices. */
ModelFrame *ModelAnim_AddFrame(ModelAnim *anim) {
    ModelFrame *mem = Mem_AllocZero(sizeof(ModelFrame));

    if (mem == NULL) {
        g_ModelError = -3;
        return NULL;
    }
    LIST_APPEND(anim->firstFrame = anim->curFrame, anim->lastFrame, mem);
    anim->frameCount++;
    mem->anim = anim;
    return mem;
}

/* Saca un fotograma de su animación y lo libera. */
s32 ModelFrame_Free(ModelFrame *frame) {
    ModelAnim *anim = frame->anim;

    LIST_REMOVE(anim->firstFrame, anim->lastFrame, frame);
    Mem_Free(frame);
    anim->frameCount--;
    return 0;
}

/* Añade una animación (0x20) a la lista del modelo. */
ModelAnim *Model_AddAnim(Model *obj) {
    ModelAnim *anim = Mem_AllocZero(sizeof(ModelAnim));

    if (anim == NULL) {
        g_ModelError = -3;
        return NULL;
    }
    LIST_APPEND(obj->firstAnim = obj->curAnim, obj->lastAnim, anim);
    obj->animCount++;
    anim->model = obj;
    return anim;
}

s32 ModelAnim_FreeFrames(ModelAnim *anim);

/* Libera una animación con sus fotogramas. */
s32 ModelAnim_Free(ModelAnim *anim) {
    Model *model = anim->model;

    ModelAnim_FreeFrames(anim);
    LIST_REMOVE(model->firstAnim, model->lastAnim, anim);
    Mem_Free(anim);
    model->animCount--;
    return 0;
}

/* Libera todos los fotogramas de una animación. */
s32 ModelAnim_FreeFrames(ModelAnim *anim) {
    while (anim->firstFrame != NULL) {
        if (ModelFrame_Free(anim->firstFrame) < 0) {
            return -4;
        }
    }
    return 0;
}

/* Libera todas las animaciones del modelo. */
s32 Model_FreeAnims(Model *model) {
    while (model->firstAnim != NULL) {
        if (ModelAnim_Free(model->firstAnim) < 0) {
            return -4;
        }
    }
    return 0;
}

s32 Model_FreeAnims(Model *model);

/* Libera un modelo con sus animaciones y búferes. */
s32 Model_Free(Model *model) {
    s32 r = -4;

    if (Model_FreeAnims(model) < 0) {
        return r;
    }
    Mem_Free(model->flatFaces);
    Mem_Free(model->gouraudFaces);
    Mem_Free(model->texFaces);
    Mem_Free(model->gtFaces);
    Mem_Free(model->gt4Faces);
    Mem_Free(model->envPrims);
    Mem_Free(model->envUV);
    Mem_Free(model->norms);
    if (model->sharedData != 0) {
        Mem_Free(model);
        r = 0;
        return r;
    }
    Mem_Free(model->animVerts);
    Mem_Free(model->srcNorms);
    Mem_Free(model);
    r = 0;
    return r;
}

/* Avanza la mezcla temporizada entre dos juegos de luces del modelo. Model_Draw la llama en cada dibujo, pero nadie
 * prepara `lightBlend` (Model_Load lo deja a cero): sale enseguida con -8. */
s32 Model_StepLightBlend(Model *model) {
    LightBlend *lightBlend;
    ModelXform *xform;
    void *q;

    if (model == NULL) {
        return -2;
    }
    lightBlend = &model->lightBlend;
    xform = &model->xform;
    if (lightBlend->steps <= 0) {
        return -8;
    }
    if (model->lightBlend.on == 0) {
        return 2;
    }
    if (lightBlend->mode == 0) {
        return 3;
    }
    if (lightBlend->step < 0) {
        return -8;
    }
    /* Al empezar un ciclo, en modo 2 (ida y vuelta) se prepara el paso hacia el otro juego de luces y se alterna el
       sentido; en modo 1, una sola vez. */
    if (lightBlend->step == 0) {
        if (lightBlend->mode != 2) {
            return 0;
        }
        if (lightBlend->flip == 0) {
            LightBlend_Setup(lightBlend, &model->lightBlend.a, &model->lightBlend.b);
            q = &model->lightBlend.a;
        } else {
            LightBlend_Setup(lightBlend, &model->lightBlend.b, &model->lightBlend.a);
            q = &model->lightBlend.b;
        }
        Lights_ToFixed(q, &model->lightBlend.fix);
        lightBlend->flip = lightBlend->flip == 0;
    }
    q = &lightBlend->fix;
    /* Las luces actuales al modelo y se avanza un paso todos sus valores (direcciones, colores, fondo y color del
       modelo). */
    Lights_FromFixed(q, &lightBlend->cur);
    xform->light = lightBlend->cur.light;
    xform->color = lightBlend->cur.color;
    xform->back = *(CVECTOR *) lightBlend->cur.back;
    model->col = *(CVECTOR *) lightBlend->cur.col;
    if (++lightBlend->step == lightBlend->steps) {
        lightBlend->step = 0;
    }
    {
        Vec3 *d1[3];
        Vec3 *v1[3];
        Vec3 *d2[3];
        Vec3 *v2[3];
        s32 i;

        d1[0] = q;
        d1[1] = (Vec3 *) &lightBlend->fix.light[1];
        d1[2] = (Vec3 *) &lightBlend->fix.light[2];
        v1[0] = (Vec3 *) &lightBlend->delta.light[0];
        v1[1] = (Vec3 *) &lightBlend->delta.light[1];
        v1[2] = (Vec3 *) &lightBlend->delta.light[2];
        d2[0] = (Vec3 *) &lightBlend->fix.color[0];
        d2[1] = (Vec3 *) &lightBlend->fix.color[1];
        d2[2] = (Vec3 *) &lightBlend->fix.color[2];
        v2[0] = (Vec3 *) &lightBlend->delta.color[0];
        v2[1] = (Vec3 *) &lightBlend->delta.color[1];
        v2[2] = (Vec3 *) &lightBlend->delta.color[2];
        for (i = 0; i < 3; i++) {
            d1[i]->x += v1[i]->x;
            d1[i]->y += v1[i]->y;
            d1[i]->z += v1[i]->z;
            d2[i]->x += v2[i]->x;
            d2[i]->y += v2[i]->y;
            d2[i]->z += v2[i]->z;
        }
    }
    {
        Vec3 *d3[2];
        Vec3 *v3[2];
        s32 j;

        d3[0] = (Vec3 *) &lightBlend->fix.back;
        d3[1] = (Vec3 *) &lightBlend->fix.col;
        v3[0] = (Vec3 *) &lightBlend->delta.back;
        v3[1] = (Vec3 *) &lightBlend->delta.col;
        for (j = 0; j < 2; j++) {
            d3[j]->x += v3[j]->x;
            d3[j]->y += v3[j]->y;
            d3[j]->z += v3[j]->z;
        }
    }
    return 0;
}

/* Pasa a coma fija las direcciones, los colores y el fondo de un juego de luces; en `col` copia otra vez el fondo, no
 * el color de `src` (así en el original). */
void Lights_ToFixed(LightPose *src, LightFixed *dst) {
    VECTOR *light[3];
    VECTOR *color[3];
    s32 i;

    light[0] = &dst->light[0];
    light[1] = &dst->light[1];
    light[2] = &dst->light[2];
    color[0] = &dst->color[0];
    color[1] = &dst->color[1];
    color[2] = &dst->color[2];
    for (i = 0; i < 3; i++) {
        setVector(light[i], src->light.m[i][0] << 4, src->light.m[i][1] << 4, src->light.m[i][2] << 4);
        setVector(color[i], src->color.m[0][i] << 4, src->color.m[1][i] << 4, src->color.m[2][i] << 4);
    }
    setVector(&dst->back, src->back[0] << 16, src->back[1] << 16, src->back[2] << 16);
    dst->col.vx = src->back[0] << 16; /* el original copia otra vez el fondo, no src->col */
    dst->col.vy = src->back[1] << 16;
    dst->col.vz = src->back[2] << 16;
}

/* Inversa de Lights_ToFixed. */
void Lights_FromFixed(LightFixed *src, LightPose *dst) {
    VECTOR *light[3];
    VECTOR *color[3];
    s32 i;

    light[0] = &src->light[0];
    light[1] = &src->light[1];
    light[2] = &src->light[2];
    color[0] = &src->color[0];
    color[1] = &src->color[1];
    color[2] = &src->color[2];
    for (i = 0; i < 3; i++) {
        dst->light.m[i][0] = light[i]->vx >> 4;
        dst->light.m[i][1] = light[i]->vy >> 4;
        dst->light.m[i][2] = light[i]->vz >> 4;
        dst->color.m[0][i] = color[i]->vx >> 4;
        dst->color.m[1][i] = color[i]->vy >> 4;
        dst->color.m[2][i] = color[i]->vz >> 4;
    }
    dst->back[0] = src->back.vx >> 16;
    dst->back[1] = src->back.vy >> 16;
    dst->back[2] = src->back.vz >> 16;
    dst->col[0] = src->back.vx >> 16; /* también aquí se repite el fondo */
    dst->col[1] = src->back.vy >> 16;
    dst->col[2] = src->back.vz >> 16;
}

/* Calcula los incrementos por paso entre dos juegos de luces para Model_StepLightBlend. */
void LightBlend_Setup(LightBlend *blend, LightPose *from, LightPose *pose) {
    VECTOR va;
    VECTOR vb;
    VECTOR out;
    VECTOR *d1[4];
    VECTOR *d2[4];
    VECTOR *d3[2];
    s32 steps;
    s32 i = 0;

    d1[0] = &blend->delta.light[0];
    d1[1] = &blend->delta.light[1];
    d1[2] = &blend->delta.light[2];
    d2[0] = &blend->delta.color[0];
    d2[1] = &blend->delta.color[1];
    d2[2] = &blend->delta.color[2];
    d3[0] = &blend->delta.back;
    d3[1] = &blend->delta.col;
    steps = blend->steps;
    /* Las tres filas de direcciones de luz y las tres columnas de colores, con 4 bits más de precisión; y el color
       de fondo, dos veces (back y col salen del mismo `back`). */
    for (; i < 3; i++) {
        setVector(&va, from->light.m[i][0] << 4, from->light.m[i][1] << 4, from->light.m[i][2] << 4);
        setVector(&vb, pose->light.m[i][0] << 4, pose->light.m[i][1] << 4, pose->light.m[i][2] << 4);
        Vec3_Delta((Vec3 *) &va, (Vec3 *) &vb, steps, (Vec3 *) &out);
        *d1[i] = out;
        setVector(&va, from->color.m[0][i] << 4, from->color.m[1][i] << 4, from->color.m[2][i] << 4);
        setVector(&vb, pose->color.m[0][i] << 4, pose->color.m[1][i] << 4, pose->color.m[2][i] << 4);
        Vec3_Delta((Vec3 *) &va, (Vec3 *) &vb, steps, (Vec3 *) &out);
        *d2[i] = out;
    }
    for (i = 0; i < 2; i++) {
        setVector(&va, from->back[0] << 16, from->back[1] << 16, from->back[2] << 16);
        setVector(&vb, pose->back[0] << 16, pose->back[1] << 16, pose->back[2] << 16);
        Vec3_Delta((Vec3 *) &va, (Vec3 *) &vb, steps, (Vec3 *) &out);
        *d3[i] = out;
    }
}

/* Copia los índices de los tres vértices (o normales) de una cara. */
#define COPY_IDX3(dst, src) { \
        s16 *d_ = (dst), *s_; \
        s32 n_ = 2; \
        s_ = src; \
        do { \
            *d_++ = *s_++; \
            n_--; \
        } while (n_ != -1); \
    }

/* Proyecta los tres vértices en las xy de la primitiva y deja bandera, orientación, profundidad y z media. */
#define MODEL_RTPT(a, b, c, p) \
    gte_ldv3(a, b, c); \
    gte_rtpt(); \
    gte_stflg(&flg); \
    gte_nclip(); \
    gte_stopz(&opz); \
    gte_stsxy3(&(p)->x0, &(p)->x1, &(p)->x2); \
    gte_stdp(&dp); \
    gte_avsz3(); \
    gte_stotz(&otz);

/* La cara está demasiado lejos, la proyección dio error o da la espalda. */
#define MODEL_CULLED (otz >= 0x4E1 || flg < 0 || opz <= 0)

#define ALL_NEG(x, y, z) (a = (x), b = (y), c = (z), a < 0 && b < 0 && c < 0)
#define ALL_POS(x, y, z) (a = (x), b = (y), c = (z), a > 0 && b > 0 && c > 0)

/* Cuenta la cara si sus tres vértices quedan fuera de la pantalla (512 x 240) por un mismo lado; si no, el bloque
 * que sigue la dibuja. */
#define MODEL_IF_ON_SCREEN(p) \
    if (ALL_NEG((p)->y0, (p)->y1, (p)->y2)) g_ModelFacesCulled++; \
    else if (ALL_POS((p)->y0 - 0xEF, (p)->y1 - 0xEF, (p)->y2 - 0xEF)) g_ModelFacesCulled++; \
    else if (ALL_NEG((p)->x0, (p)->x1, (p)->x2)) g_ModelFacesCulled++; \
    else if (!ALL_POS((p)->x0 - 0x1FF, (p)->x1 - 0x1FF, (p)->x2 - 0x1FF))

/* Mete la primitiva en la entrada de la tabla de ordenación de la z media (menos Model.otBias). */
#define MODEL_LINK(p, off) addPrim(ot + otz - z0 + (off), p)

/* Sale si ninguna esquina de la caja tiene `val` >= 0. */
#define MODEL_BOX_TEST(val) \
    for (i = 0, f = 0; i < 8; i++) { \
        if ((u32) RotTransPers(&obj->box[i], &sxy, &depth, &flag) < 0x4E1 && flag >= 0 && (d[i] = (val)) >= 0) { \
            f = 1; \
            break; \
        } \
    } \
    if (!f) return 1;

/* Transforma y dibuja el fotograma actual de la animación actual en la tabla de ordenación (los siete tipos de
 * malla) y pasa al fotograma siguiente. Los bloques van en `({ })` porque g++ (no gcc) libera la pila de las
 * variables de un bloque al cerrarlo; `obj` es el `this` de la clase: un puntero constante. */
s32 Model_Draw(Model *const obj, s32 flags) {
    u32 *ot;
    s32 z0;
    u8 k = g_Gfx.bufIdx;
    s32 depth;
    s32 flag;
    s32 flg;
    s32 opz;
    s32 dp;
    u32 otz;
    s32 type;

    if (obj->backLayer != 0) {
        ot = g_Gfx.cur->otBack;
        if (ot == NULL) ot = g_Gfx.cur->ot;
    } else {
        ot = g_Gfx.cur->ot;
    }
    if (obj->flatFaces != NULL) g_ModelFacesTotal += obj->flatCount;
    if (obj->gouraudFaces != NULL) g_ModelFacesTotal += obj->gouraudCount;
    if (obj->texFaces != NULL) g_ModelFacesTotal += obj->texCount;
    if (obj->gtFaces != NULL) g_ModelFacesTotal += obj->gtCount;
    if (obj->gt4Faces != NULL) g_ModelFacesTotal += obj->gt4Count;
    if (obj->skipBoxTest == 0) ({
        s32 i;
        u8 f;
        SVECTOR unused0; /* sin uso */
        SVECTOR sxy;
        SVECTOR unused1; /* sin uso */
        s32 d[8];

        MODEL_BOX_TEST(sxy.vy)
        MODEL_BOX_TEST(0x1FF - sxy.vx)
        MODEL_BOX_TEST(0xEF - sxy.vy)
        MODEL_BOX_TEST(sxy.vx)
    });
    z0 = obj->otBias;
    Model_StepLightBlend(obj);
    type = obj->type;
    if (type == MODEL_F3) ({ /* color plano por cara */
        s16 idx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        POLY_F3 *prim;
        FaceF3 *poly = obj->flatFaces;
        SVECTOR *verts;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        i = 0;
        WHILE(i < obj->flatCount) {
            COPY_IDX3(idx, poly->vert)
            v[0] = &verts[idx[0]];
            v[1] = &verts[idx[1]];
            v[2] = &verts[idx[2]];
            prim = &poly->prim[k];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                MODEL_IF_ON_SCREEN(prim) {
                    MODEL_LINK(prim, 0x100);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
    }); else if (type == MODEL_G3) ({ /* iluminado por vértice con sus normales */
        s16 idx[3];
        s16 nidx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        SVECTOR *n[3];
        CVECTOR c0;
        CVECTOR c1;
        CVECTOR c2;
        POLY_G3 *prim;
        s32 j;
        FaceG3 *poly = obj->gouraudFaces;
        SVECTOR *verts;
        SVECTOR *norms = obj->srcNorms;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        i = 0;
        WHILE(i < obj->gouraudCount) {
            COPY_IDX3(idx, poly->vert)
            COPY_IDX3(nidx, poly->norm)
            for (j = 0; j < 3; j++) {
                v[j] = &verts[idx[j]];
                n[j] = &norms[nidx[j]];
            }
            prim = &poly->prim[k];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                gte_ldv3(n[0], n[1], n[2]);
                gte_ldrgb(&obj->col);
                gte_ncct();
                MODEL_IF_ON_SCREEN(prim) {
                    MODEL_LINK(prim, 0x100);
                    gte_strgb3(&c0, &c1, &c2);
                    setRGB0(&poly->prim[k], c0.r, c0.g, c0.b);
                    setRGB1(&poly->prim[k], c1.r, c1.g, c1.b);
                    setRGB2(&poly->prim[k], c2.r, c2.g, c2.b);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
        if (g_ModelDebugNop != 0) Model_Nop(obj, ot);
    }); else if (type == MODEL_FT3) ({ /* con textura */
        s16 idx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        POLY_FT3 *prim;
        FaceFT3 *poly = obj->texFaces;
        SVECTOR *verts;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        i = 0;
        WHILE(i < obj->texCount) {
            COPY_IDX3(idx, poly->vert)
            v[0] = &verts[idx[0]];
            v[1] = &verts[idx[1]];
            v[2] = &verts[idx[2]];
            prim = &poly->prim[k];
            if (flags & 2) {
                setRGB0(prim, obj->col.r, obj->col.g, obj->col.b);
            }
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                MODEL_IF_ON_SCREEN(prim) {
                    MODEL_LINK(prim, 0x100);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
    }); else if (type == MODEL_FT3_SPHERE) ({ /* la textura se coloca con la normal de cada vértice (envUV) */
        s16 idx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        u8 *uv[3];
        POLY_FT3 *prim;
        FaceFT3 *poly = obj->texFaces;
        SVECTOR *verts;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        i = 0;
        WHILE(i < obj->texCount) {
            COPY_IDX3(idx, poly->vert)
            prim = &poly->prim[k];
            v[0] = &verts[idx[0]];
            v[1] = &verts[idx[1]];
            v[2] = &verts[idx[2]];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                MODEL_IF_ON_SCREEN(prim) {
                    uv[0] = obj->envUV + poly->env[0] * 4;
                    uv[1] = obj->envUV + poly->env[1] * 4;
                    uv[2] = obj->envUV + poly->env[2] * 4;
                    setUV3(&poly->prim[k], uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[2][0], uv[2][1]);
                    MODEL_LINK(prim, 0x100);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
    }); else if (type == MODEL_FT3_ENV) ({ /* con textura y un reflejo encima (envPrims, coordenadas de envUV) */
        s16 idx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        u8 *uv[3];
        POLY_FT3 *prim;
        POLY_FT3 *src;
        POLY_FT3 *dst;
        FaceFT3 *poly = obj->texFaces;
        FaceFT3 *poly2 = obj->envPrims;
        SVECTOR *verts;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        i = 0;
        WHILE(i < obj->texCount) {
            COPY_IDX3(idx, poly->vert)
            prim = &poly->prim[k];
            v[0] = &verts[idx[0]];
            v[1] = &verts[idx[1]];
            v[2] = &verts[idx[2]];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                MODEL_IF_ON_SCREEN(prim) {
                    uv[0] = obj->envUV + poly->env[0] * 4;
                    uv[1] = obj->envUV + poly->env[1] * 4;
                    uv[2] = obj->envUV + poly->env[2] * 4;
                    MODEL_LINK(prim, 0x100);
                    src = &poly->prim[k];
                    dst = &poly2->prim[k];
                    setXY3(dst, src->x0, src->y0, src->x1, src->y1, src->x2, src->y2);
                    setUV3(dst, uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[2][0], uv[2][1]);
                    MODEL_LINK(dst, 0xFF);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
            poly2++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
    }); else if (type == MODEL_GT3) ({ /* con textura e iluminado; con mezcla, de los vértices mezclados */
        s16 idx[3];
        s16 nidx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        SVECTOR *n[3];
        CVECTOR c0;
        CVECTOR c1;
        CVECTOR c2;
        POLY_GT3 *prim;
        s32 j;
        FaceGT3 *poly = obj->gtFaces;
        SVECTOR *verts;
        SVECTOR *norms = obj->srcNorms;

        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        if (obj->blendOn != 0) verts = obj->blendVerts;
        i = 0;
        WHILE(i < obj->gtCount) {
            COPY_IDX3(idx, poly->vert)
            COPY_IDX3(nidx, poly->norm)
            for (j = 0; j < 3; j++) {
                v[j] = &verts[idx[j]];
                n[j] = &norms[nidx[j]];
            }
            prim = &poly->prim[k];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                gte_ldv3(n[0], n[1], n[2]);
                gte_ldrgb(&obj->col);
                gte_ncct();
                MODEL_IF_ON_SCREEN(prim) {
                    MODEL_LINK(prim, 0x100);
                    gte_strgb3(&c0, &c1, &c2);
                    setRGB0(&poly->prim[k], c0.r, c0.g, c0.b);
                    setRGB1(&poly->prim[k], c1.r, c1.g, c1.b);
                    setRGB2(&poly->prim[k], c2.r, c2.g, c2.b);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
        if (g_ModelDebugNop != 0) Model_Nop(obj, ot);
    }); else if (type == MODEL_GT4) ({ /* como GT3 (triángulos), con ventana de textura y desplazamiento de las UV (que nadie activa) */
        s16 idx[3];
        s16 nidx[3];
        SVECTOR *v[3];
        s32 a, b, c;
        s32 i;
        SVECTOR *n[3];
        RECT rect = {0, 0, 0, 0};
        CVECTOR c0;
        CVECTOR c1;
        CVECTOR c2;
        POLY_GT3 *prim;
        s32 j;
        FaceGT4 *poly = obj->gt4Faces;
        SVECTOR *verts;
        SVECTOR *norms;
        u8 du;
        u8 dv;

        du = obj->scrollMaskU & (obj->scrollU >> 16);
        dv = obj->scrollMaskV & (obj->scrollV >> 16);
        obj->scrollU += obj->scrollDU;
        obj->scrollV += obj->scrollDV;
                norms = obj->srcNorms;
        verts = obj->drawnVerts = obj->curAnim->curFrame->verts;
        if (obj->blendOn != 0) verts = obj->blendVerts;
        i = 0;
        WHILE(i < obj->gt4Count) {
            COPY_IDX3(idx, poly->f.vert)
            COPY_IDX3(nidx, poly->f.norm)
            for (j = 0; j < 3; j++) {
                v[j] = &verts[idx[j]];
                n[j] = &norms[nidx[j]];
            }
            prim = &poly->f.prim[k];
            MODEL_RTPT(v[0], v[1], v[2], prim)
            if (MODEL_CULLED) {
                g_ModelFacesCulled++;
            } else {
                gte_ldv3(n[0], n[1], n[2]);
                gte_ldrgb(&obj->col);
                gte_ncct();
                MODEL_IF_ON_SCREEN(prim) {
                    SetTexWindow(&poly->f.twinReset[k], &rect);
                    MODEL_LINK(&poly->f.twinReset[k], 0x100);
                    setUV3(&poly->f.prim[k], poly->u[0] + du, poly->v[0] + dv, poly->u[1] + du, poly->v[1] + dv,
                           poly->u[2] + du, poly->v[2] + dv);
                    MODEL_LINK(prim, 0x100);
                    SetTexWindow(&poly->f.twin[k], &obj->texWin);
                    MODEL_LINK(&poly->f.twin[k], 0x100);
                    gte_strgb3(&c0, &c1, &c2);
                    setRGB0(&poly->f.prim[k], c0.r, c0.g, c0.b);
                    setRGB1(&poly->f.prim[k], c1.r, c1.g, c1.b);
                    setRGB2(&poly->f.prim[k], c2.r, c2.g, c2.b);
                } else {
                    g_ModelFacesCulled++;
                }
            }
            i++;
            poly++;
        }
        if (g_ModelShowBounds != 0) Model_DrawBounds(obj, ot);
        if (g_ModelDebugNop != 0) Model_Nop(obj, ot);
    });
    /* Sin mezcla, avanza el reloj y pasa al fotograma siguiente (al acabar, vuelve al primero y marca looped). */
    if (obj->blendOn == 0) {
        obj->tick += obj->tickStep;
        obj->looped = 0;
        if (obj->tick > obj->tickMax) {
            obj->tick = obj->tickStart;
            obj->curAnim->curFrame = obj->curAnim->curFrame->next;
            if (obj->curAnim->curFrame == NULL) {
                obj->curAnim->curFrame = obj->curAnim->firstFrame;
                obj->looped = 1;
            }
        }
    }
    return 0;
}

/* Vacía. */
void Model_Nop(Model *model, u32 *ot) {
}

INCLUDE_RODATA("asm/shell/nonmatchings/model", k_BoundsEdges);

extern BoundsEdges k_BoundsEdges;

/* Dibuja las 12 aristas de la caja del modelo (depuración: Model_Draw la llama con g_ModelShowBounds, que nadie pone). */
void Model_DrawBounds(Model *obj, u32 *ot) {
    s32 p0;
    s32 f0;
    s32 p1;
    s32 f1;
    s32 k = g_Gfx.bufIdx;

    if (obj != NULL && ot != NULL) {
        BoundsEdges e = k_BoundsEdges;
        s32 i = 0;

        WHILE(i < 12) {
            u32 z0;
            u32 z1;
            LINE_F2 *prim;
            SVECTOR *va;
            SVECTOR *vb;

            prim = &obj->bounds[k][i];
            va = &obj->box[e.edge[i].a];
            vb = &obj->box[e.edge[i].b];
            z0 = RotTransPers(va, &prim->x0, &p0, &f0);
            z1 = RotTransPers(vb, &prim->x1, &p1, &f1);
            /* Solo las aristas con los dos extremos delante y cerca; el color cambia en cada fotograma. */
            if (z0 < 0x4E1 && f0 >= 0 && z1 < 0x4E1 && f1 >= 0) {
                setLineF2(prim);
                setRGB0(prim, g_BoundsColor[0], g_BoundsColor[1], g_BoundsColor[2]);
                addPrim(ot + ((s32) (z0 + z1) >> 1) + 0x100, prim);
            }
            i++;
        }
        g_BoundsColor[0]++;
        g_BoundsColor[1] += 2;
        g_BoundsColor[2] += 3;
    }
}

/* Tipo 6 (MODEL_FT3_ENV): copia las caras a las primitivas del reflejo y les pone la textura del mapa (la primera de
 * `texList`), mezcla aditiva y semitransparencia. */
s32 Model_InitEnvMap(Model *obj) {
    s16 tpage;
    FaceFT3 *src;
    s32 k;
    s32 i;
    u16 clut;
    Tex *tex;
    FaceFT3 *envPrims;

    if (obj == NULL) {
        return -2;
    }
    if ((obj->type & 0x3F) != 6) {
        return -2;
    }
    envPrims = obj->envPrims;
    tex = *(Tex **) obj->texList;
    src = obj->texFaces;
    clut = tex->clut;
    tpage = GetTPage(tex->pmode, 1, tex->px, tex->py);
    memcpy(envPrims, src, obj->texCount * 0x54);
    for (i = 0; i < obj->texCount; i++, envPrims++) {
        for (k = 0; k < 2; k++) {
            envPrims->prim[k].clut = clut;
            envPrims->prim[k].tpage = tpage;
            envPrims->prim[k].code |= 2; /* semitransparente */
        }
    }
    return 0;
}

#define ENVMAP_UV(x, k, m) ((u32) ((((x) + 0x1000) << (k)) & ((m) - (((x) + 0x1000) << 4)) & (m)) >> 17)

#define ENVMAP_LOOP(k, m) \
    for (i = 0; i < model->normCount; i++) { \
        in.vx = model->norms[i].vx << 2; \
        in.vy = model->norms[i].vy << 2; \
        in.vz = model->norms[i].vz << 2; \
        gte_ldv0(&in); \
        gte_rt(); \
        gte_stlvnl(&out); \
        out.vx = (out.vx >> 2) & -16; \
        out.vy = (out.vy >> 2) & -16; \
        out.vz = (out.vz >> 2) & -16; \
        u = ENVMAP_UV(out.vx, k, m); \
        v = ENVMAP_UV(out.vy, k, m); \
        ((u8 (*)[4]) model->envUV)[i][0] = u; \
        ((u8 (*)[4]) model->envUV)[i][1] = v; \
    }

/* Tipos 5 y 6, recalcula las UV del mapa de entorno con las normales rotadas. */
s32 Model_UpdateEnvMap(Model *model) {
    MATRIX mat;
    VECTOR out;
    SVECTOR in;
    s32 i;
    s32 w;
    u32 u;
    u32 v;

    RotMatrix(&model->xform.rot, &mat);
    SetRotMatrix(&mat);
    if (model->texList == NULL) {
        return -9;
    }
    /* El desplazamiento de las UV depende del ancho de la primera textura (32, 64, 128 u otro). */
    w = (*(Tex **) model->texList)->w;
    if (w == 0x20) {
        ENVMAP_LOOP(9, -16)
    } else if (w == 0x40) {
        ENVMAP_LOOP(10, -16)
    } else if (w == 0x80) {
        ENVMAP_LOOP(11, -256)
    } else {
        ENVMAP_LOOP(12, -16)
    }
    return 0;
}

ASM_PAD(1);
