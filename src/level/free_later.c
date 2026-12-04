/* Liberación diferida de memoria (y dibujo en alambre del compartimento, de depuración). */
#include "game.h"

extern s32 g_FreeLaterCount;
extern DelayedFree g_FreeLater[];

INCLUDE_RODATA("asm/level/nonmatchings/free_later", s_ColorMismatch);

extern char s_ColorMismatch[];

/* Como inl_TriVisible; si algún vértice está cerca de la cámara, devuelve cuáles (bits 1-3) y cuáles muy cerca (4-6). */
static __inline__ s32 inl_StripVisible(Scratch374 *sc, SVECTOR *verts, TspFace *face) {
    s32 flag;
    s32 r;
    s32 near;
    s32 z1, z2, z3;
    s32 mn, mx;
    s32 lim;

    gte_getflg(flag);
    gte_nclip();
    sc->cur = face->tri;
    gte_ldv3(&verts[sc->cur.a], &verts[sc->cur.b], &verts[sc->cur.c]);
    /* Sin error de la GTE y de cara: los cercanos a menos del plano de subdivisión (bits 1-3) y a menos de 200 (bits
       4-6), y la profundidad de orden (3/4 del más lejano y 1/4 del más cercano). */
    if (flag >= 0 || !(flag & sc->mask)) {
        gte_getmac0(r);
        if (r > 0) {
            near = 0;
            gte_stsxy3_at(sc, 0x2C, 0x30, 0x34);
            gte_getsz3(z1, z2, z3);
            if (z1 < z2) {
                mn = inl_Min(z1, z3);
                mx = inl_Max(z2, z3);
            } else {
                mn = inl_Min(z2, z3);
                mx = inl_Max(z1, z3);
            }
            flag = (mx * 3 + mn) >> 4; /* desde aquí `flag` es la profundidad, no el FLAG */
            lim = sc->nearz << 2;
            sc->sz[0] = z1;
            sc->sz[1] = z2;
            sc->sz[2] = z3;
            if (z1 < lim) {
                near |= 1;
                if (z1 < 200) {
                    near |= 8;
                }
            }
            if (z2 < lim) {
                near |= 2;
                if (z2 < 200) {
                    near |= 0x10;
                }
            }
            if (z3 < lim) {
                near |= 4;
                if (z3 < 200) {
                    near |= 0x20;
                }
            }
            /* Dentro de la tabla de orden y en pantalla: 1, o los bits de los cercanos desplazados uno. */
            if (flag >= 16 || inl_TriNear()) {
                if ((u32) flag >> 2 < 0x200) {
                    if (inl_TriOnScreen(sc, flag)) {
                        r = 1;
                        if (near != 0) {
                            r = near << r;
                        }
                        return r;
                    }
                }
            }
        }
    }
    return 0;
}

/* Depuración del TSP: dibuja en alambre los triángulos de los nodos visibles. Con g_TspDebugDraw 1 (el truco
 * CHEAT_WIREFRAME), un color por plaza (`slot` 0 a 3: rojo, verde, azul, amarillo); con 2, por los bits del mask0 del
 * nodo y con otro valor, del mask1 (uno distinto cada 32 pasos de lógica). */
u8 *Compartment_DrawWire(void *prims, void *limit, RenderObj *mdl, s32 ot, s32 slot) {
    u32 i;
    s32 flag;
    u32 color;
    u32 bits;
    LINE_G4 *end = limit;
    LINE_G4 *prim = prims;
    Scratch374 *sc = (Scratch374 *) SCRATCHPAD(0x374);
    u32 n = g_NumVisNodes;
    TspNode **list = g_VisNodes;
    SVECTOR *verts = mdl->verts;
    u32 *cols = mdl->def->tspColors;
    s32 fogDist = g_pScene->fogDist;

    sc->ot = (u32 *) ot;
    sc->animColorTab = g_pScene->animColorTab;
    sc->mask = 0x7FF98000;
    sc->numDrawn = 0;
    sc->numFaces = 0;
    sc->dynLightObj = g_pDynLightObj;
    setWH(sc, g_DrawCtx.viewW, g_DrawCtx.viewH);
    sc->nearz = g_TspNearZ;
    sc->fogDist = fogDist;
    i = 0;
    WHILE(i < n) {
        TspFace *face;
        s32 numFaces;

        if (prim >= end) {
            break;
        }
        /* Las caras del nodo en tira: cada una reutiliza los vértices de la anterior, con el GTE un paso por
           delante. */
        face = (TspFace *) list[i]->child[0];
        sc->cur = face->tri;
        gte_getflg(flag);
        gte_ldv3(&verts[sc->cur.a], &verts[sc->cur.b], &verts[sc->cur.c]);
        numFaces = list[i]->numFaces;
        sc->numFaces += numFaces;
        gte_rtpt();
        WHILE(numFaces > 0) {
            if (prim >= end) {
                break;
            }
            numFaces--;
            sc->prev = sc->cur;
            if (numFaces > 0) {
                face++;
            }
            if (inl_StripVisible(sc, mdl->verts, face) != 0) {
                LINE_G4 *next;
                u32 col0;
                u32 col1;
                u32 col2;
                s32 xy0;
                s32 xy1;
                s32 xy2;
                u32 *entry;

                sc->numDrawn++;
                col0 = cols[sc->prev.a];
                col1 = cols[sc->prev.b];
                col2 = cols[sc->prev.c];
                sc->col[0] = col0;
                sc->col[1] = col1;
                sc->col[2] = col2;
                xy0 = sc->xy.w[0];
                xy1 = sc->xy.w[1];
                xy2 = sc->xy.w[2];
                PRIM_XY(prim, 0) = xy0;
                PRIM_XY(prim, 3) = xy0;
                PRIM_XY(prim, 1) = xy1;
                PRIM_XY(prim, 2) = xy2;
                /* Color: rojo, verde, azul o amarillo según la plaza (`slot`, con g_TspDebugDraw 1); o el bit de la
                   máscara que toca este rato (el índice del bit en r, el resto repartido en g y b). */
                if (g_TspDebugDraw == 1) {
                    PRIM_RGB(prim, 0) = 0;
                    PRIM_RGB(prim, 1) = 0;
                    PRIM_RGB(prim, 2) = 0;
                    PRIM_RGB(prim, 3) = 0;
                    if (slot == 0) {
                        prim->r0 = 0xFF;
                        prim->r1 = 0xFF;
                        prim->r2 = 0xFF;
                        prim->r3 = 0xFF;
                    } else if (slot == 1) {
                        prim->g0 = 0xFF;
                        prim->g1 = 0xFF;
                        prim->g2 = 0xFF;
                        prim->g3 = 0xFF;
                    } else if (slot == 2) {
                        prim->b0 = 0xFF;
                        prim->b1 = 0xFF;
                        prim->b2 = 0xFF;
                        prim->b3 = 0xFF;
                    } else if (slot == 3) {
                        prim->r0 = 0xFF;
                        prim->r1 = 0xFF;
                        prim->r2 = 0xFF;
                        prim->r3 = 0xFF;
                        prim->g0 = 0xFF;
                        prim->g1 = 0xFF;
                        prim->g2 = 0xFF;
                        prim->g3 = 0xFF;
                    }
                } else {
                    if (g_TspDebugDraw == 2) {
                        bits = list[i]->mask0;
                    } else {
                        bits = list[i]->mask1;
                    }
                    if (bits == 0) {
                        color = 0xFFFFFF00;
                    } else {
                        u32 val, blue, green, sixth;
                        u32 bit = 0;
                        u32 found = 0;
                        u32 last = 0;
                        u32 wanted = (((u32) g_TickCount >> 5) & 0x1F) + 1;

                        while (found < wanted) {
                            if (bits & (1 << bit)) {
                                found++;
                                last = bit;
                            }
                            bit = (bit + 1) & 0x1F;
                        }
                        val = last + 1;
                        green = val / 6;
                        sixth = green;
                        green = val - sixth * 6;
                        green *= 51;
                        blue = sixth * 51;
                        prim->r0 = last;
                        prim->b0 = blue;
                        prim->g0 = green;
                        prim->code = 0;
                        color = PRIM_RGB(prim, 0);
                        if (color != last + (green << 8) + (blue << 16)) {
                            printf(s_ColorMismatch);
                        }
                    }
                    PRIM_RGB(prim, 0) = color;
                    PRIM_RGB(prim, 1) = color;
                    PRIM_RGB(prim, 2) = color;
                    PRIM_RGB(prim, 3) = color;
                }
                /* Línea cerrada de cuatro puntos (LINE_G4) por cara, en la tabla de orden. */
                entry = ELEM(sc->ot, sc->depth >> 2);
                prim->tag = (prim->tag & 0xFF000000) | *entry;
                *entry = (u32) prim & 0xFFFFFF;
                next = prim + 1;
                gte_rtpt();
                setlen(prim, 9);
                prim->code = 0x5C;
                prim->pad = 0x55555555;
                prim->p2 = 0;
                prim->p3 = 0;
                prim = next;
            } else {
                gte_rtpt();
            }
        }
        i++;
    }
    return (u8 *) prim;
}

/* Libera un bloque ya (0) o dentro de n fotogramas. Los tres últimos son el qué, el archivo y la línea de quien la
   llama (de depuración: no se usan). */
void Mem_FreeLater(void *ptr, s32 cnt, char *what, char *file, s32 line) {
    if (cnt == 0) {
        free(ptr);
    } else {
        g_FreeLater[g_FreeLaterCount].ptr = ptr;
        g_FreeLater[g_FreeLaterCount].frames = cnt;
        g_FreeLaterCount++;
    }
}

/* Vacía la lista de bloques por liberar. */
void FreeLater_Reset(void) {
    s32 i;

    for (i = 274; i >= 0; i--) {
        g_FreeLater[i].ptr = 0;
    }
    g_FreeLaterCount = 0;
}

/* Cada fotograma, descuenta y libera los bloques cuya espera ha terminado. */
void FreeLater_Update(void) {
    s32 i;

    for (i = 0; i < g_FreeLaterCount; i++) {
        if (--g_FreeLater[i].frames <= 0) {
            s32 n;

            free(g_FreeLater[i].ptr);
            n = g_FreeLaterCount - 1;
            g_FreeLater[i].ptr = g_FreeLater[n].ptr;
            g_FreeLaterCount = n;
            g_FreeLater[i].frames = g_FreeLater[n].frames;
        }
    }
}

/* Libera todos los bloques pendientes. */
void FreeLater_Flush(void) {
    s32 i;

    for (i = 0; i < g_FreeLaterCount; i++) {
        free(g_FreeLater[i].ptr);
    }
    g_FreeLaterCount = 0;
}

ASM_PAD(1);
