/* Paredes: recogida de triángulos y deslizamiento. */
#include "game.h"

extern WallHit g_WallHits[];
extern s32 g_NumWallZones; /* número de zonas activas */
extern Zone *g_WallZones[]; /* zonas activas */
extern Zone *g_pWallZone; /* zona en curso */

/* Hace la lista de zonas del módulo de paredes (g_WallZones): las de los compartimentos, salvo el que se está cargando. */
void Walls_ListZones(void) {
    s32 i;

    g_NumWallZones = 0;
    for (i = 0; i < g_NumCompartments; i++) {
        if (i != g_LoadingCompartment) {
            g_WallZones[g_NumWallZones] = &g_Zones[i];
            g_NumWallZones++;
        }
    }
}

/* Mira si un triángulo de pared queda al alcance de una posición con radio y altura. */
s32 Wall_TriNear(SVECTOR *pos, s32 radius, s32 height, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *normal) {
    Vec2 P;
    Vec2 A;
    Vec2 B;
    Vec2 C;
    s32 cy;
    s32 px;
    s32 nx;
    s32 nz;
    s32 a_x, a_y;

    /* El triángulo y el rectángulo del objeto (2·radio × altura, centrado en cy) se proyectan al plano vertical que
       más se ve de frente (XY o ZY); para cada lado, la esquina del rectángulo que más entra se prueba con NCLIP (el
       signo del producto cruzado 2D): si las tres quedan dentro, se tocan. El orden de los lados según el sentido de
       la normal. */
    height >>= 1;
    cy = pos->vy + height;
    nx = normal->vx;
    nz = normal->vz;
    if (abs(nx) < abs(nz)) {
        s32 b_y_2;
        s32 b_x_2;

        a_x = v0->vx;
        a_y = v0->vy;
        px = pos->vx;
        b_x_2 = v1->vx;
        b_y_2 = v1->vy;
        A.x = a_x;
        A.y = a_y;
        B.x = b_x_2;
        B.y = b_y_2;
        if (nz < 0) {
            s32 r0;

            P.x = (b_y_2 < a_y) ? px + radius : px - radius;
            P.y = (b_x_2 < a_x) ? cy - height : cy + height;
            gte_ldsxy3(&A, &B, &P);
            gte_nclip();
            a_x = v2->vx;
            a_y = v2->vy;
            C.x = a_x;
            C.y = a_y;
            gte_getmac0(r0);
            if (r0 >= 0) {
                s32 r1;

                P.x = (v2->vy < b_y_2) ? px + radius : px - radius;
                P.y = (v2->vx < b_x_2) ? cy - height : cy + height;
                gte_ldsxy3(&B, &C, &P);
                gte_nclip();
                P.x = (v0->vy < v2->vy) ? px + radius : px - radius;
                P.y = (v0->vx < v2->vx) ? cy - height : cy + height;
                gte_getmac0(r1);
                if (r1 >= 0) {
                    s32 r2;

                    gte_ldsxy3(&C, &A, &P);
                    gte_nclip();
                    gte_getmac0(r2);
                    if (r2 >= 0) {
                        return 1;
                    }
                }
            }
        } else {
            s32 r3;

            P.x = (b_y_2 < a_y) ? px - radius : px + radius;
            P.y = (b_x_2 < a_x) ? cy + height : cy - height;
            gte_ldsxy3(&A, &B, &P);
            gte_nclip();
            a_x = v2->vx;
            a_y = v2->vy;
            C.x = a_x;
            C.y = a_y;
            gte_getmac0(r3);
            if (r3 <= 0) {
                s32 r4;

                P.x = (v2->vy < b_y_2) ? px - radius : px + radius;
                P.y = (v2->vx < b_x_2) ? cy + height : cy - height;
                gte_ldsxy3(&B, &C, &P);
                gte_nclip();
                P.x = (v0->vy < v2->vy) ? px - radius : px + radius;
                P.y = (v0->vx < v2->vx) ? cy + height : cy - height;
                gte_getmac0(r4);
                if (r4 <= 0) {
                    s32 r5;

                    gte_ldsxy3(&C, &A, &P);
                    gte_nclip();
                    gte_getmac0(r5);
                    if (r5 <= 0) {
                        return 1;
                    }
                }
            }
        }
    } else {
        s32 b_x;
        s32 b_y;

        a_x = v0->vz;
        a_y = v0->vy;
        px = pos->vz;
        b_x = v1->vz;
        b_y = v1->vy;
        A.x = a_x;
        A.y = a_y;
        B.x = b_x;
        B.y = b_y;
        if (nx > 0) {
            s32 r6;

            P.x = (b_y < a_y) ? px + radius : px - radius;
            P.y = (b_x < a_x) ? cy - height : cy + height;
            gte_ldsxy3(&A, &B, &P);
            gte_nclip();
            a_x = v2->vz;
            a_y = v2->vy;
            C.x = a_x;
            C.y = a_y;
            gte_getmac0(r6);
            if (r6 >= 0) {
                s32 r7;

                P.x = (v2->vy < b_y) ? px + radius : px - radius;
                P.y = (v2->vz < b_x) ? cy - height : cy + height;
                gte_ldsxy3(&B, &C, &P);
                gte_nclip();
                P.x = (v0->vy < v2->vy) ? px + radius : px - radius;
                P.y = (v0->vz < v2->vz) ? cy - height : cy + height;
                gte_getmac0(r7);
                if (r7 >= 0) {
                    s32 r8;

                    gte_ldsxy3(&C, &A, &P);
                    gte_nclip();
                    gte_getmac0(r8);
                    if (r8 >= 0) {
                        return 1;
                    }
                }
            }
        } else {
            s32 r9;

            P.x = (b_y < a_y) ? px - radius : px + radius;
            P.y = (b_x < a_x) ? cy + height : cy - height;
            gte_ldsxy3(&A, &B, &P);
            gte_nclip();
            a_x = v2->vz;
            a_y = v2->vy;
            C.x = a_x;
            C.y = a_y;
            gte_getmac0(r9);
            if (r9 <= 0) {
                s32 r10;

                P.x = (v2->vy < b_y) ? px - radius : px + radius;
                P.y = (v2->vz < b_x) ? cy + height : cy - height;
                gte_ldsxy3(&B, &C, &P);
                gte_nclip();
                P.x = (v0->vy < v2->vy) ? px - radius : px + radius;
                P.y = (v0->vz < v2->vz) ? cy + height : cy - height;
                gte_getmac0(r10);
                if (r10 <= 0) {
                    s32 r11;

                    gte_ldsxy3(&C, &A, &P);
                    gte_nclip();
                    gte_getmac0(r11);
                    if (r11 <= 0) {
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* Prueba de distancia en XZ: (x, z) del vértice menos el centro, y sus cuadrados con el GTE. */
#define WALL_DELTA(v) \
    d.vx = (v)->vx - px; \
    d.vy = (v)->vz - pz;

#define WALL_SQR() \
    gte_ldsv(&d); \
    gte_sqr0();

/* Si el vértice cae dentro del radio, el triángulo toca (salvo un suelo, normal hacia -Y, con `skipFloors`). */
#define WALL_TEST_DIST() \
    gte_mfc2_nop(dx2, 25); \
    gte_mfc2_nop(dz2, 26); \
    distSq = dx2 + dz2; \
    if (distSq < radiusSq) { \
        if (lo) { \
            return 1; \
        } \
        if (skipFloors && n->vy < 0) { \
            return 0; \
        } \
        return 1; \
    }

/* Esquina del cuadrado de lado 2r más metida en la arista a -> b. */
#define WALL_CORNER(a, b, s) \
    pt.vx = (b)->vz < (a)->vz ? px - (s) : px + (s); \
    pt.vy = (b)->vx < (a)->vx ? pz + (s) : pz - (s);

#define WALL_NCLIP(a, b) \
    gte_ldsxy3(&(a), &(b), &pt); \
    gte_nclip();

/* Resultado de nclip (MAC0). */
static inline s32 inl_Mac0(void) {
    s32 x;

    gte_mfc2_nop(x, 24);
    return x;
}

/* El cuadrado de centro (px, pz) y lado 2r queda fuera de la caja del triángulo (los vértices van por X). */
static inline s32 inl_OutsideXZ(s32 px, s32 pz, s32 r, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2) {
    return px + r < v0->vx || px - r > inl_Max(v1->vx, v2->vx)
           || pz + r < inl_Min3(v0->vz, v1->vz, v2->vz) || pz - r > inl_Max3(v0->vz, v1->vz, v2->vz);
}

/* Prueba un triángulo contra el cilindro de radio `r` que baja `h` desde `p` (su parte de arriba: Y crece hacia
 * abajo). Con `skipFloors`, los suelos (normal hacia -Y, no paredes) no cuentan. Las paredes las prueba Wall_TriNear;
 * en el resto mira si el centro está en la proyección XZ del triángulo ensanchada en `r`. */
s32 Wall_TestTri(SVECTOR *p, s32 r, s32 h, s32 skipFloors, SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *n) {
    SVECTOR pt;
    SVECTOR a;
    SVECTOR b;
    SVECTOR c;
    SVECTOR d;
    s32 py;
    s32 top;
    s32 lo; /* Y mínima; luego, si el triángulo es una pared (la normal es más horizontal que vertical) */
    s32 hi; /* Y máxima; luego, la mayor componente horizontal de la normal */
    s32 t;
    s32 ny;
    s32 in0;
    s32 in1;
    s32 in2;
    s32 dx2;
    s32 dz2;
    u32 radiusSq;
    u32 distSq;
    s32 x;
    s32 z;
    s32 x1;
    s32 z1;
    s32 px = p->vx;
    s32 pz = p->vz;

    /* Descartes rápidos: fuera de la caja XZ ensanchada en `r`, o el triángulo entero por encima de `p` o por debajo
       de `p` + `h`. */
    if (inl_OutsideXZ(px, pz, r, v0, v1, v2)) {
        return 0;
    }
    py = p->vy;
    if (v0->vy < v1->vy) {
        lo = v0->vy;
        hi = v1->vy;
    } else {
        lo = v1->vy;
        hi = v0->vy;
    }
    t = v2->vy;
    if (t < lo) {
        lo = t;
    } else if (hi < t) {
        hi = t;
    }
    if (hi < py) {
        return 0;
    }
    top = py + h;
    if (top < lo) {
        return 0;
    }
    /* r² con el GTE; `lo` pasa a decir si es pared. */
    *(s32 *) &d = abs(r);
    gte_ldsv(&d);
    gte_sqr0();
    gte_mfc2_nop(radiusSq, 25);
    ny = abs(n->vy);
    hi = inl_Max(abs(n->vx), abs(n->vz));
    lo = ny < hi;
    /* Vértices a la altura del cilindro: basta con que uno caiga dentro del radio. */
    in0 = v0->vy < top && py < v0->vy;
    in1 = v1->vy < top && py < v1->vy;
    in2 = v2->vy < top && py < v2->vy;
    if (in0 || in1 || in2) {
        in0 += in1 * 2;
        in0 += in2 * 4;
        switch (in0) {
        case 1:
            WALL_DELTA(v0)
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 2:
            WALL_DELTA(v1)
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 3:
            WALL_DELTA(v0)
            WALL_SQR()
            WALL_DELTA(v1)
            WALL_TEST_DIST()
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 4:
            WALL_DELTA(v2)
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 5:
            WALL_DELTA(v0)
            WALL_SQR()
            WALL_DELTA(v2)
            WALL_TEST_DIST()
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 6:
            WALL_DELTA(v1)
            WALL_SQR()
            WALL_DELTA(v2)
            WALL_TEST_DIST()
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        case 7:
            WALL_DELTA(v0)
            WALL_SQR()
            WALL_DELTA(v1)
            WALL_TEST_DIST()
            WALL_SQR()
            WALL_DELTA(v2)
            WALL_TEST_DIST()
            WALL_SQR()
            WALL_TEST_DIST()
            break;
        }
    }
    if (lo) {
        return Wall_TriNear(p, r, h, v0, v1, v2, n);
    }
    if (skipFloors && n->vy < 0) {
        return 0;
    }
    /* La planta (x, z) de cada vértice va en vx/vy de a, b y c: NCLIP la lee como coordenadas de pantalla. */
    x = v0->vx;
    z = v0->vz;
    x1 = v1->vx;
    z1 = v1->vz;
    a.vx = x;
    a.vy = z;
    b.vx = x1;
    b.vy = z1;
    /* Suelo o techo: el centro dentro de los tres lados, cada uno desplazado `r` hacia fuera (el sentido de giro
       depende de hacia dónde mira la normal). */
    if (n->vy < 0) {
        WALL_CORNER(v0, v1, r)
        WALL_NCLIP(a, b)
        x = v2->vx;
        z = v2->vz;
        c.vx = x;
        c.vy = z;
        if (inl_Mac0() <= 0) {
            WALL_CORNER(v1, v2, r)
            WALL_NCLIP(b, c)
            WALL_CORNER(v2, v0, r)
            if (inl_Mac0() <= 0) {
                WALL_NCLIP(c, a)
                if (inl_Mac0() <= 0) {
                    return 1;
                }
            }
        }
    } else {
        WALL_CORNER(v0, v1, -r)
        WALL_NCLIP(a, b)
        x = v2->vx;
        z = v2->vz;
        c.vx = x;
        c.vy = z;
        if (inl_Mac0() >= 0) {
            WALL_CORNER(v1, v2, -r)
            WALL_NCLIP(b, c)
            WALL_CORNER(v2, v0, -r)
            if (inl_Mac0() >= 0) {
                WALL_NCLIP(c, a)
                if (inl_Mac0() >= 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

RODATA_PAD(1);

/* Producto escalar de la primera fila de la matriz del GTE con `v` (MAC1). */
static inline s32 inl_DotRow0(SVECTOR *m, SVECTOR *v) {
    s32 r;

    gte_dotrow0(m, v);
    gte_mfc2_nop(r, 25);
    return r;
}

/* 1 si la columna del objeto (de `pos` hacia abajo `height`, de lado 2·`radius`) cruza el plano: su eje lo cruza o,
   con el eje delante, la columna de la esquina más metida lo cruza o su punto de arriba queda detrás. Con el eje entero
   detrás da 0 aunque la caja llegue al plano. */
s32 Wall_BoxTouchesPlane(SVECTOR *pos, s32 radius, s32 height, SVECTOR *plane) {
    SVECTOR tmp;
    s32 b;
    s32 x;
    s32 z;
    s32 a = (inl_DotRow0(pos, plane) >> 15) + plane->pad;

    /* Si el pie y la cabeza quedan a lados distintos del plano, cruza. Si no, detrás del plano no toca; delante, se
       prueba la esquina de la caja de radio más cercana al plano. */
    if ((a ^ (a + ((height * plane->vy) >> 15))) < 0) {
        return 1;
    }
    if (a < 0) {
        return 0;
    }
    x = pos->vx;
    tmp.vx = plane->vx > 0 ? x - radius : x + radius;
    tmp.vy = pos->vy;
    z = pos->vz;
    if (plane->vz > 0) {
        z -= radius;
    } else {
        z += radius;
    }
    tmp.vz = z;
    b = (inl_DotRow0(&tmp, plane) >> 15) + plane->pad;
    if ((b ^ (b + ((height * plane->vy) >> 15))) < 0 || (b ^ a) < 0) {
        return 1;
    }
    return 0;
}

/* Reúne los triángulos de una lista (la de una hoja de la rejilla) que toca la columna del objeto. Las salidas se
   escriben desde `count`; devuelve cuántos añade. */
s32 Walls_CollectTris(SVECTOR *pos, s32 radius, s32 height, ZoneTri *tris, s16 *indices, s16 numTris, SVECTOR *dir,
                      s32 skipFloors, s16 *outTris, SVECTOR **outNormals, s16 *outDists, s32 max, s32 count, s32 mode) {
    s32 j;
    s32 t;
    s32 i = 0;
    s32 start = count;

    WHILE(i < numTris) {
        SVECTOR *normal;
        SVECTOR *va;
        SVECTOR *vb;
        SVECTOR *vc;
        ZoneTri *tri;

        tri = &tris[indices[i]];
        va = &g_pWallZone->verts[tri->v[0]];
        vb = &g_pWallZone->verts[tri->v[1]];
        vc = &g_pWallZone->verts[tri->v[2]];
        normal = &g_pWallZone->normals[tri->normal];
        normal->pad = tri->d;
        /* Los que toca el cilindro del objeto; con `mode`, solo los que miran contra la dirección de avance. */
        if (Wall_TestTri(pos, radius, height, skipFloors, va, vb, vc, normal) != 0) {
            s32 sign = 1;

            if (mode != 0) {
                gte_ldsvrtrow0(dir);
                gte_ldsv(normal);
                gte_rtir_sf0();
                gte_mfc2(t, 25);
                gte_nop();
                sign = (u32) t >> 31;
            }
            /* Si la columna llega al plano y el triángulo no estaba ya en la lista, se añade (sin `mode`, también sus
               vértices y normal en g_WallHits), hasta `max`. */
            if (sign != 0 && Wall_BoxTouchesPlane(pos, radius, height, normal) != 0) {
                for (j = 0; j < count; j++) {
                    if (outTris[j] == indices[i]) {
                        break;
                    }
                }
                if (j >= count) {
                    if (mode == 0) {
                        g_WallHits[count].v[0] = *va;
                        g_WallHits[count].v[1] = *vb;
                        g_WallHits[count].v[2] = *vc;
                        g_WallHits[count].normal = *normal;
                    }
                    outNormals[count] = normal;
                    outDists[count] = tri->d;
                    outTris[count] = indices[i];
                    count++;
                    if (count >= max) {
                        return count - start;
                    }
                }
            }
        }
        i++;
    }
    return count - start;
}

typedef struct {
    s16 pad0;
    s16 node;
    s16 x0;
    s16 x1;
    s16 z0;
    s16 z1;
    u8 padC[0x10];
} WallNodeSave;

/* Recoge en una zona los triángulos de pared al alcance (hasta `max`, contados desde 0 en esta zona). */
s32 Walls_CollectInZone(SVECTOR *pos, s32 radius, s32 height, SVECTOR *dir, s16 *outTris, SVECTOR **outNormals,
                        s16 *outDists, s32 max, s32 skipFloors, s32 mode) {
    WallNodeSave stk[8];
    WallNodeSave *saved;
    s32 mid;
    s32 sp = 0;
    s32 cnt = 0;
    s32 x = pos->vx;
    s32 z = pos->vz;
    s32 x0 = g_pWallZone->x0;
    s32 x1 = g_pWallZone->x1;
    s32 z0 = g_pWallZone->z0;
    s32 z1 = g_pWallZone->z1;
    FloorNode *tree = g_pWallZone->nodes;
    FloorNode *node = tree;
    ZoneTri *tris = g_pWallZone->tris;

    while (1) {
        /* Hoja: sus triángulos a la lista; luego se sigue con la rama pendiente que se guardó. */
        if (node->lo < 0) {
            s32 n = Walls_CollectTris(pos, radius, height, tris, g_pWallZone->indices + node->hi, ~node->lo, dir, skipFloors,
                                      outTris, outNormals, outDists, max, cnt, mode);

            if (n > 0) {
                cnt += n;
                if (cnt >= max) {
                done:
                    return cnt;
                }
            }
            if (sp <= 0) {
                goto done;
            }
            sp--;
            saved = &stk[sp];
            x0 = saved->x0;
            x1 = saved->x1;
            z0 = saved->z0;
            z1 = saved->z1;
            node = &tree[saved->node];
        /* Nodo en X (o en Z, abajo): si el círculo del objeto cruza la división, la otra mitad se guarda para
           después (8 como mucho; las que no caben se pierden) y se baja por la de su lado. */
        } else if (node->hi >= 0) {
            mid = x0 + node->split;
            if (x - radius < mid) {
                if (mid < x + radius) {
                    if (sp < 8) {
                        saved = &stk[sp];
                        saved->x0 = mid;
                        saved->x1 = x1;
                        saved->z0 = z0;
                        saved->z1 = z1;
                        saved->node = node->hi;
                        sp++;
                    }
                }
                x1 = mid - 1;
                node = &tree[node->lo];
            } else {
                x0 = mid;
                node = &tree[node->hi];
            }
        } else {
            mid = z0 + node->split;
            if (z - radius < mid) {
                if (mid < z + radius) {
                    if (sp < 8) {
                        saved = &stk[sp];
                        saved->x0 = x0;
                        saved->x1 = x1;
                        saved->z0 = mid;
                        saved->z1 = z1;
                        saved->node = ~node->hi;
                        sp++;
                    }
                }
                z1 = mid - 1;
                node = &tree[node->lo];
            } else {
                z0 = mid;
                node = &tree[~node->hi];
            }
        }
    }
    return cnt;
}

/* La zona `i` de la lista de paredes si (x, z) cae dentro de sus límites; si no, NULL. */
Zone *Walls_ZoneAt(s32 x, s32 z, s32 i) {
    Zone *zone = g_WallZones[i];
    s32 lo = zone->x0;
    s32 hi = zone->x1;

    if (x < lo) {
        return NULL;
    }
    if (hi < x) {
        return NULL;
    }
    x = z; /* `x` pasa a guardar la z */
    lo = zone->z0;
    hi = zone->z1;
    if (x < lo) {
        return NULL;
    }
    if (hi < x) {
        return NULL;
    }
    return zone;
}

/* La zona activa `i` si (x, z) está dentro o a menos de `r` de su esquina más cercana; si no, NULL. */
Zone *Walls_ZoneNear(s32 x, s32 z, s32 r, s32 i) {
    Zone *wallZone;
    s32 x0;
    s32 x1;
    s32 z0;
    s32 z1;
    s32 cx;
    s32 cz;
    s32 dx;
    s32 dz;
    Zone *zone = Walls_ZoneAt(x, z, i);

    if (zone != NULL) {
        return zone;
    }
    wallZone = g_WallZones[i];
    x0 = wallZone->x0;
    x1 = wallZone->x1;
    z0 = wallZone->z0;
    z1 = wallZone->z1;
    /* En cada eje, el borde más cercano (aunque el punto esté entre los dos): la prueba es contra esa esquina, no
       contra la caja. */
    if (x0 < x) {
        if (x < x1) {
            cx = x0;
            if (x - cx > x1 - x) {
                cx = x1;
            }
        } else {
            cx = x1;
        }
    } else {
        cx = x0;
    }
    if (z0 < z) {
        if (z < z1) {
            cz = z0;
            if (z - cz > z1 - z) {
                cz = z1;
            }
        } else {
            cz = z1;
        }
    } else {
        cz = z0;
    }
    dz = z - cz;
    dz *= dz;
    dx = x - cx;
    dx *= dx;
    if (dz + dx < r * r) {
        zone = wallZone;
    }
    return zone;
}

/* Distancia con signo de `pos` al plano `plane` (normal x, y, z y distancia en `pad`), menos `off`; si la normal
 * apunta hacia abajo (`vy` >= 0: un techo), desde `height` por encima de `pos` (la cabeza). */
s32 Wall_PlaneDist(SVECTOR *plane, Vec3 *pos, s32 height, s32 off) {
    s32 w;
    s32 k = plane->vx;
    s32 y = pos->x >> 15; /* primero la x; luego la y */
    s32 d = k * y;

    k = plane->vz;
    k *= pos->z >> 15;
    d += k;
    if (plane->vy < 0) {
        y = pos->y >> 15;
    } else {
        y = (pos->y >> 15) - height * 2;
    }
    k = plane->vy;
    k *= y;
    d += k;
    w = plane->pad;
    w <<= 16;
    d += w;
    w = off;
    w <<= 16;
    return d - w;
}

/* Saca `pos` (x, z) del plano `plane`, moviéndolo en la dirección de su normal (relativo a `from`). */
void Wall_PushOut(SVECTOR *plane, Vec3 *pos, Vec3 *from, s32 height, s32 off) {
    Vec3 v;
    s32 d = Wall_PlaneDist(plane, pos, height, off) >> 8;

    v.x = (plane->vx >> 7) * d;
    v.z = (plane->vz >> 7) * d;
    v.x = pos->x - from->x - v.x;
    v.z = pos->z - from->z - v.z;
    pos->x = v.x + from->x;
    pos->z = v.z + from->z;
}

/* De los planos `from`..`to` (repone su distancia de `dist` en `pad`), los que tienen `pos` detrás, el de menor
 * distancia con signo a `prev` (el más cercano si `prev` queda delante de todos); -1 si ninguno. */
s32 Wall_PickPlane(s32 from, s32 to, Vec3 *prev, Vec3 *pos, s32 off, s32 height, SVECTOR **planes, u16 *dist) {
    s32 best = -1;
    s32 bestd = 0x7FFFFFFF;
    s32 i;

    for (i = from; i < to; i++) {
        SVECTOR *n = planes[i];

        if (n != NULL) {
            n->pad = dist[i];
            if (Wall_PlaneDist(n, pos, height, off) < 0) {
                s32 d = Wall_PlaneDist(n, prev, height, 0);

                if (d < bestd) {
                    bestd = d;
                    best = i;
                }
            }
        }
    }
    return best;
}

/* Recorre las zonas activas cerca de `pos` (x, z) y acumula los resultados de Walls_CollectInZone en tres arrays de
 * salida mientras haya menos de `max`. Así en el original: cada zona admite `max` más desde su inicio (la suma puede
 * pasar de `max`), y g_WallHits va por el índice dentro de la zona, que con dos zonas no casa con el de las listas. */
s32 Walls_Collect(SVECTOR *pos, s32 radius, s32 height, SVECTOR *dir, s16 *outTris, SVECTOR **outNormals,
                  s16 *outDists, s32 max, s32 skipFloors, s32 mode) {
    SVECTOR **q2 = outNormals;
    s16 *q1 = outTris;
    s16 *q3 = outDists;
    s32 i = 0;
    s32 n = 0;

    if (g_NumWallZones > 0) {
        do {
            g_pWallZone = Walls_ZoneNear(pos->vx, pos->vz, radius, i);
            if (g_pWallZone != NULL) {
                s32 k = Walls_CollectInZone(pos, radius, height, dir, q1, q2, q3, max, skipFloors, mode);

                if (k != 0) {
                    n += k;
                    q1 = outTris + n;
                    q2 = outNormals + n;
                    q3 = outDists + n;
                }
            }
        } while (n < max && ++i < g_NumWallZones);
    }
    return n;
}

/* Choque del movimiento (`dir`, desde `from`) con las paredes: recoge los planos cercanos de las zonas activas y saca la
   posición de los que atraviesa. Los que bordean paredes (modes & 4) apuntan además en AiBlock.walls la pared más cercana
   de frente y a cada lado, y descartan los planos que no tocan. Devuelve cuántos planos quedan cerca de la posición
   nueva (0 si no atravesaba ninguno); *outHit: 0, no había planos cerca; 1, sigue atravesando alguno; 2, no atraviesa
   ninguno (nunca lo hizo o ya no). La segunda recogida, la de la posición nueva, cuelga la columna de los pies y no de
   pies - hh como la primera (así en el original). */
s32 Obj_SlideOnWalls(Obj *obj, SVECTOR *dir, Vec3 *from, s32 *outHit) {
    SVECTOR pos;
    SVECTOR *list[0x20];
    s16 buf[0x20];
    s16 planeD[0x20];
    SVECTOR dv;
    VECTOR cr;
    SVECTOR facing;
    s32 best0;
    s32 best1;
    s32 best2;
    Vec3 *p;
    AiBlock *ai;
    SVECTOR *e;
    s32 rad;
    s32 height;
    s32 hh;
    s32 n;
    s32 i;
    s32 r;
    s32 d;
    s32 y;
    s32 free;
    s32 cnt;
    s32 hit;
    s32 k;

    p = &obj->pos;
    best0 = 0x7FFFFFFF;
    best1 = 0x7FFFFFFF;
    best2 = 0x7FFFFFFF;
    rad = obj->radius;
    height = obj->height >> 16;
    ai = obj->ai;
    hh = height - 0x10;
    setVector(&pos, p->x >> 16, (p->y >> 16) - hh, p->z >> 16);
    *outHit = 0;
    /* Planos de pared cerca del movimiento; con la IA que bordea paredes, con la sonda de su lado (wallProbe) y
       mirando hacia delante o hacia atrás. */
    Walls_ListZones();
    if (ai != NULL && (ai->status &= ~(AIS_WALL_AHEAD | AIS_WALL_SIDE1 | AIS_WALL_SIDE2), ai->modes & AI_WALLS)) {
        r = ai->wallProbe[ai->wallSide];
        if (ai->wallReverse != 0) {
            setVector(&facing, -obj->m.m[0][2], 0, -obj->m.m[2][2]);
        } else {
            setVector(&facing, obj->m.m[0][2], 0, obj->m.m[2][2]);
        }
        ai->wallProbe[ai->wallSide] = ai->wallProbeBase[ai->wallSide];
        if (r < rad) {
            r = rad;
        }
        n = Walls_Collect(&pos, r, hh - 4, dir, buf, list, planeD, 0x20, 1, 0);
    } else {
        n = Walls_Collect(&pos, rad, height - 0x14, dir, buf, list, planeD, 0x20, 1, 1);
    }
    if (n != 0) {
        if (ai != NULL && (ai->modes & AI_WALLS)) {
            /* La IA apunta la pared más cercana delante (cruce casi nulo) y a cada lado, y se queda solo con los
               planos que de verdad toca y hacia los que va. */
            i = 0;
            WHILE(i < n) {
                if (list[i] != NULL) {
                    e = list[i];
                    e->pad = planeD[i];
                    if (abs(e->vy) < 0x5A80 && (inl_DotRow(&facing, e) >> 12) < 0x2EE0) {
                        gte_ldopv1SV(&facing);
                        gte_ldopv2SV(e);
                        gte_op12();
                        gte_stlvnl(&cr);
                        d = inl_DotRow(&pos, e) + planeD[i] >= 0 ? inl_DotRow(&pos, e) + planeD[i]
                                                               : -(inl_DotRow(&pos, e) + planeD[i]);
                        y = cr.vy;
                        if (abs(y) <= 0x5000) {
                            if (d < best0) {
                                ai->walls.dir = facing;
                                ai->walls.hit[0].plane = *e;
                                ai->walls.hit[0].dist = d;
                                best0 = d;
                                ai->walls.hit[0].cross = cr.vy;
                                ai->status |= AIS_WALL_AHEAD;
                            }
                        } else if (y > 0x5000) {
                            if (d < best1) {
                                ai->walls.dir = facing;
                                ai->walls.hit[1].plane = *e;
                                ai->walls.hit[1].dist = d;
                                best1 = d;
                                ai->walls.hit[1].cross = cr.vy;
                                ai->status |= AIS_WALL_SIDE1;
                            }
                        } else if (y < -0x5000) {
                            if (d < best2) {
                                ai->walls.dir = facing;
                                ai->walls.hit[2].plane = *e;
                                ai->walls.hit[2].dist = d;
                                best2 = d;
                                ai->walls.hit[2].cross = cr.vy;
                                ai->status |= AIS_WALL_SIDE2;
                            }
                        }
                    }
                    if (Wall_TestTri(&pos, rad, hh - 4, 1, &g_WallHits[i].v[0], &g_WallHits[i].v[1],
                                     &g_WallHits[i].v[2], e) != 0) {
                        free = 0;
                        do {
                            if (inl_DotSV(dir, e) < 0 && Wall_BoxTouchesPlane(&pos, rad, hh - 4, e) != 0) {
                                break;
                            }
                            free = 1;
                        } while (0);
                        if (free) {
                            list[i] = NULL;
                        }
                    } else {
                        list[i] = NULL;
                    }
                }
                i++;
            }
        }
        /* Se sale de los planos atravesados, el más cercano primero (Wall_PickPlane); luego se mira si con la posición nueva aún toca
           alguno. */
        cnt = n;
        hit = 0;
        do {
            k = Wall_PickPlane(0, n, from, p, rad, hh, list, planeD);
            if (k < 0) {
                break;
            }
            hit = 1;
            e = list[k];
            e->pad = planeD[k];
            Wall_PushOut(e, p, from, hh, rad + 4);
        } while (--cnt >= 0);
        dv.vx = (p->x >> 16) - (from->x >> 16);
        dv.vy = (p->y >> 16) - (from->y >> 16);
        dv.vz = (p->z >> 16) - (from->z >> 16);
        if (hit == 0) {
            *outHit = 2;
            return 0;
        }
        setVector(&pos, p->x >> 16, p->y >> 16, p->z >> 16);
        n = Walls_Collect(&pos, rad, hh - 4, &dv, buf, list, planeD, 0x20, 1, 1);
        if (n != 0) {
            if (Wall_PickPlane(0, n, from, p, rad, hh, list, planeD) < 0) {
                *outHit = 2;
            } else {
                *outHit = 1;
            }
        } else {
            *outHit = 2;
        }
    }
    return n;
}
