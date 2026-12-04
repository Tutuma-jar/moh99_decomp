/* Texturas animadas. */
#include "game.h"

extern TexAnimZone g_TexAnims[];
extern u8 g_TexAnimFrames[];

/* Copia a las caras del compartimento las coordenadas de textura, página y paleta del fotograma. */
void TexAnim_ApplyFrame(TexAnim *texAnim, u32 idx) {
    TexAnimDef *t0 = texAnim->def;
    s32 off = texAnim->frame * t0->numFaces * 10;
    s32 i = 0;
    ObjDef *def = idx + g_CompartmentDefs;

    WHILE(i < t0->numFaces) {
        u16 *src;
        TspHeader *tsp;
        TspFace *d;
        s32 k;

        k = texAnim->faces[i];
        src = OFF_PTR(texAnim->uvs, off);
        tsp = def->tsp;
        d = ELEM((TspFace *) OFF_PTR(tsp, tsp->facesOff), k);
        d->uv0 = src[0];
        d->uv1 = src[2];
        d->uv2 = src[4];
        d->tpage = src[3];
        d->clut = src[1];
        i++;
        off += 10;
    }
}

/* Vacía las texturas animadas de una de las 4 plazas de compartimento. */
void TexAnim_ResetSlot(s32 i) {
    g_TexAnims[i].active = 0;
    g_TexAnims[i].n = 0;
}

/* Vacía las texturas animadas de las 4 plazas y olvida los fotogramas guardados (g_TexAnimFrames a 0xFF). */
void TexAnim_ResetAll(void) {
    s32 i;
    u8 *p;
    s32 c;

    for (i = 0; i < 4; i++) {
        TexAnim_ResetSlot(i);
    }
    c = 0xFF;
    i = 0x62;
    for (p = g_TexAnimFrames + i; i >= 0; p--) {
        *p = c;
        i--;
    }
}

/* Da de alta las `count` texturas animadas del TSP cargado en la plaza `slot`. */
void TexAnim_Register(void *defs, s32 count, s32 slot) {
    TexAnimDef *def = defs;
    u8 *texAnimFrames;

    if (count == 0) {
        TexAnim_ResetSlot(slot);
    } else {
        u32 i;

        if ((u32) slot >= 4) {
            Fatal_ShowCode(5, 0x20);
        }
        g_TexAnims[slot].n = count;
        g_TexAnims[slot].active = 1;
        /* Cada definición (de tamaño variable) con sus tablas de UV y caras; las de identificador < 99 retoman el
           fotograma guardado en g_TexAnimFrames (0xFF, ninguno), para que un compartimento recargado siga igual. */
        for (i = 0; i < count; i++) {
            g_TexAnims[slot].anim[i].def = def;
            g_TexAnims[slot].anim[i].uvs = OFF_PTR(def, def->uvsOff);
            g_TexAnims[slot].anim[i].faces = OFF_PTR(def, def->facesOff);
            g_TexAnims[slot].anim[i].dir = 1;
            if (def->id < 0x63) {
                texAnimFrames = &g_TexAnimFrames[def->id];
                if (*texAnimFrames == 0xFF) {
                    *texAnimFrames = 0;
                    g_TexAnims[slot].anim[i].frame = 0;
                } else {
                    g_TexAnims[slot].anim[i].frame = *texAnimFrames;
                    TexAnim_ApplyFrame(&g_TexAnims[slot].anim[i], slot);
                }
            } else {
                g_TexAnims[slot].anim[i].frame = 0;
            }
            def = OFF_PTR(def, def->size);
        }
    }
}

/* Avanza un cuadro las texturas animadas con id `id` de todas las plazas menos la que se está cargando
   (g_LoadingCompartment). Lo pide el guion (ScriptTexAnim_Step). */
void TexAnim_Step(u32 id) {
    u32 i = 0;

    WHILE(i < g_NumCompartments) {
        if (i != g_LoadingCompartment) {
            TexAnimZone *z = &g_TexAnims[i];

            if (z->active != 0) {
                u32 j = 0;

                WHILE(j < z->n) {
                    TexAnim *anim;
                    TexAnimDef *def;

                    anim = &z->anim[j];
                    def = anim->def;
                    if (def->id == id) {
                        /* Una vez (y se queda en el último), salteada (avanza 23 cuadros), en bucle o de ida y
                           vuelta. */
                        switch (def->mode) {
                        case TEXANIM_ONCE:
                            anim->frame += anim->dir;
                            if (anim->frame >= def->frames) {
                                anim->frame = def->frames - 1;
                                anim->dir = 0;
                            }
                            break;
                        case TEXANIM_SCATTER:
                            anim->frame += 0x17;
                            anim->frame %= def->frames;
                            break;
                        case TEXANIM_LOOP:
                            anim->frame++;
                            if (anim->frame >= def->frames) {
                                anim->frame = 0;
                            }
                            break;
                        case TEXANIM_PINGPONG:
                            anim->frame += anim->dir;
                            if (anim->frame < 0) {
                                anim->frame = 1;
                                anim->dir = 1;
                            } else if (anim->frame >= def->frames) {
                                anim->frame = def->frames - 2;
                                anim->dir = -1;
                            }
                            break;
                        }
                        /* El cuadro queda además en g_TexAnimFrames, para cuando se recargue el compartimento
                           (TexAnim_Register). */
                        if (def->id < 0x63) {
                            g_TexAnimFrames[def->id] = anim->frame;
                        }
                        TexAnim_ApplyFrame(anim, i);
                    }
                    j++;
                }
            }
        }
        i++;
    }
}

/* Pone el fotograma de una animación de textura. Lo pide la instrucción de guion. */
void TexAnim_SetFrame(s32 id, s32 frame) {
    u32 comp = 0;

    /* En todos los compartimentos cargados (no en el que se está cargando), las animaciones con ese identificador;
       el fotograma se guarda para cuando se recargue. */
    WHILE(comp < g_NumCompartments) {
        if (comp != g_LoadingCompartment) {
            TexAnimZone *z = &g_TexAnims[comp];

            if (z->active != 0) {
                u32 i = 0;

                WHILE(i < z->n) {
                    TexAnim *a;
                    TexAnimDef *def;

                    a = &z->anim[i];
                    def = a->def;
                    if (def->id == id) {
                        a->frame = frame;
                        if (def->id < 0x63) {
                            g_TexAnimFrames[def->id] = a->frame;
                        }
                        TexAnim_ApplyFrame(a, comp);
                    }
                    i++;
                }
            }
        }
        comp++;
    }
}

ASM_PAD(1);
