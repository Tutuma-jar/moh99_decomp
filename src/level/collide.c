/* Choques con la geometría del nivel: suelo, rayos y zonas de choque. */
#include "game.h"

#ifndef LEVEL2P
INCLUDE_RODATA("asm/level/nonmatchings/collide", g_OverlayId);
#else
INCLUDE_RODATA("asm/level2p/nonmatchings/collide", g_OverlayId);
#endif

extern s32 g_CollTriCount;
extern SVECTOR g_FloorQueryPos;
extern s32 g_FloorTri;
extern VECTOR *g_pFloorQuery;
extern Zone *g_pCollZone;
extern s32 g_NumCollZones;
extern Zone *g_CollZones[];

/* Como Floor_PointInTri sobre la zona del módulo de colisión. */
s32 Coll_PointInTri(SVECTOR *pos, ZoneTri *tri) {
    SVECTOR *v0 = &g_pCollZone->verts[tri->v[0]];
    SVECTOR *v1 = &g_pCollZone->verts[tri->v[1]];
    SVECTOR *v2 = &g_pCollZone->verts[tri->v[2]];
    s32 x = pos->vx;
    s32 z = pos->vz;
    s32 out = 0;
    SVECTOR *n = &g_pCollZone->normals[tri->normal];

    /* Descarte rápido: un triángulo que mira hacia abajo (n.vy > 0) o un punto fuera de su caja en X-Z (para el
       mínimo en X solo mira v0: los datos lo ponen el primero). */
    if (n->vy > 0 || x < v0->vx || inl_Max(v1->vx, v2->vx) < x
        || z < inl_Min3(v0->vz, v1->vz, v2->vz) || inl_Max3(v0->vz, v1->vz, v2->vz) < z) {
        out = 1;
    }
    if (!out) {
        s32 r0;
        s32 x0;
        s32 z0;
        s32 x1;
        s32 z1;
        Vec2 pt;
        Vec2 a;
        Vec2 b;
        Vec2 c;

        pt.x = x;
        pt.y = z;
        x0 = v0->vx;
        z0 = v0->vz;
        x1 = v1->vx;
        z1 = v1->vz;
        a.x = x0;
        a.y = z0;
        b.x = x1;
        b.y = z1;
        /* Dentro si el punto queda del mismo lado de las tres aristas (signo de NCLIP en el plano X-Z). */
        gte_ldsxy3(&a, &b, &pt);
        gte_nclip();
        x0 = v2->vx;
        z0 = v2->vz;
        c.x = x0;
        c.y = z0;
        gte_getmac0(r0);
        if (r0 <= 0) {
            s32 r1;

            gte_ldsxy3(&b, &c, &pt);
            gte_nclip();
            gte_getmac0(r1);
            if (r1 <= 0) {
                s32 r2;

                gte_ldsxy3(&c, &a, &pt);
                gte_nclip();
                gte_getmac0(r2);
                if (r2 <= 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Como Floor_HeightAt sobre la zona del módulo de colisión. */
s32 Coll_HeightAt(ZoneTri *tri, SVECTOR *pos) {
    s16 r;
    SVECTOR *v = &g_pCollZone->verts[tri->v[0]];
    SVECTOR *n = &g_pCollZone->normals[tri->normal];
    s32 ny = n->vy;

    if ((ny < 0 ? -ny : ny) > 0x100) {
        r = -(n->vx * pos->vx + n->vz * pos->vz + (tri->d << 15)) / ny;
    } else {
        r = v->vy;
    }
    return r;
}

/* Polígono del suelo bajo un punto entre los de una lista. Con opción de mirar solo por debajo. */
s32 Coll_FindPoly(SVECTOR *pos, ZoneTri *tris, s16 *list, s16 count, s32 *out, s32 chk, s32 below) {
    s32 dist;
    s32 height = -0x7FFF;
    s32 best = 0x7FFF;
    s32 idx = -1;
    s32 i = 0;

    WHILE(i < count) {
        /* Entre los que contienen el punto en planta (con chk, solo los de menos de 45°), el de altura más cercana a 16
           por encima del punto (Y crece hacia abajo); con `below`, solo los que están a su altura o debajo. */
        if (chk == 0 || g_pCollZone->normals[tris[list[i]].normal].vy < -0x5A80) {
            if (Coll_PointInTri(pos, &tris[list[i]]) != 0) {
                s32 t;
                s32 y = (s16) Coll_HeightAt(&tris[list[i]], pos);

                t = y + 16; dist = abs(t - pos->vy);
                if (dist < best && (below == 0 || !(y < pos->vy))) {
                    best = dist;
                    height = y;
                    idx = list[i];
                }
            }
        }
        i++;
    }
    *out = idx;
    return height;
}

/* Busca el suelo bajo un punto en la rejilla de la zona actual: altura (-0x7FFF, ninguno), la celda de la hoja en
   *outCell y el triángulo en *outTri. Bit 0 de `flags`: solo suelos de menos de 45°; bit 1: solo a su altura o debajo. */
s32 Coll_FindFloor(SVECTOR *pos, s32 *outCell, s32 *outTri, s32 flags) {
    s16 x;
    s16 z;
    s32 x0;
    s32 z0;
    s32 t;
    FloorNode *base;
    FloorNode *n;
    s32 chk;
    s32 below;
    ZoneTri *tris;

    chk = flags & 1;
    below = flags & 2;
    x = pos->vx;
    z = pos->vz;
    x0 = g_pCollZone->x0;
    z0 = g_pCollZone->z0;
    base = g_pCollZone->nodes;
    tris = g_pCollZone->tris;
    n = base;
    /* Baja por el árbol de la rejilla: cada nodo parte en X (hi >= 0) o en Z (hi negado) a `split` del borde de su
       celda; en una hoja (lo negativo) busca el polígono entre los suyos. */
    while (1) {
        if (n->lo < 0) {
            *outCell = n->data;
            return Coll_FindPoly(pos, tris, g_pCollZone->indices + n->hi,
                                 ~n->lo, outTri, chk, below);
        }
        if (n->hi >= 0) {
            t = x0 + n->split;
            if (x < t) {
                n = base + n->lo;
            } else {
                x0 = t;
                n = base + n->hi;
            }
        } else {
            t = z0 + n->split;
            if (z < t) {
                n = base + n->lo;
            } else {
                z0 = t;
                n = base + ~n->hi;
            }
        }
    }
}

/* Coll_FindFloor sobre una copia del punto. */
s32 Coll_FindFloorCopy(SVECTOR *pt, s32 *outCell, s32 *outTri, s32 flags) {
    SVECTOR at;

    at.vx = pt->vx;
    at.vy = pt->vy;
    at.vz = pt->vz;
    return Coll_FindFloor(&at, outCell, outTri, flags);
}

/* o = a - b. */
static __inline__ void inl_SubSV(SVECTOR *a, SVECTOR *b, SVECTOR *o) {
    s16 x = a->vx;
    s16 y = a->vy;
    s16 z = a->vz;
    s16 t;

    t = b->vx;
    x -= t;
    t = b->vy;
    y -= t;
    z -= b->vz;
    o->vx = x;
    o->vz = z;
    o->vy = y;
}

/* Altura mínima y máxima de tres puntos. */
static __inline__ void inl_MinMaxY(SVECTOR *a, SVECTOR *b, SVECTOR *c, s32 *lo, s32 *hi) {
    s32 mn;
    s32 mx;
    s32 y;

    if (a->vy < b->vy) {
        mn = a->vy;
        mx = b->vy;
    } else {
        mn = b->vy;
        mx = a->vy;
    }
    y = c->vy;
    if (y < mn) {
        mn = y;
    } else if (mx < y) {
        mx = y;
    }
    *lo = mn;
    *hi = mx;
}

/* El producto escalar de los extremos del tramo (las filas 0 y 2 de la matriz del GTE) por la normal de un triángulo. */
static __inline__ void inl_RayDots(SVECTOR *a, SVECTOR *b, SVECTOR *n, s32 *da, s32 *db) {

    gte_ldsvrtrow0(a);
    gte_ldsvrtrow2(b);
    gte_ldsv(n);
    gte_rtir_sf0();
    gte_mfc2_nop(*da, 25);
    gte_mfc2_nop(*db, 27);
}

/* Producto vectorial del corte y del borde va-vb del triángulo: por la normal, < 0 si el corte cae fuera. */
#define CROSS_EDGE(ray, va, vb) \
    inl_SubSV(&(ray)->hit, va, &(ray)->e1); \
    inl_SubSV(vb, va, &(ray)->e2); \
    gte_ldopv1SV(&(ray)->e1); \
    gte_ldopv2SV(&(ray)->e2); \
    gte_op12(); \
    gte_stsv(&(ray)->cross)

/* Corta un segmento con los triángulos de un nodo del árbol de colisión. */
s32 Coll_RayTris(CollRay *ray) {
    s32 lo, hi;
    s32 d0, d1;
    s32 i;

    if (ray->p0.vy < ray->p1.vy) {
        ray->minY = ray->p0.vy;
        ray->maxY = ray->p1.vy;
    } else {
        ray->minY = ray->p1.vy;
        ray->maxY = ray->p0.vy;
    }
    i = 0;
    inl_SubSV(&ray->p1, &ray->p0, &ray->dir);
    ray->found = -1;
    ray->best = ray->limit;
    /* Para cada triángulo de la lista: descarta los que no cruzan la franja de alturas del segmento y los que no
       tienen los dos extremos a distinto lado de su plano (entrando por delante). */
    for (;; i++) {
        ZoneTri *tri;
        Zone *zone;
        s32 t;
        s32 a;
        s32 b;

        if (i >= ray->count) {
            break;
        }
        tri = &ray->tris[ray->list[i]];
        zone = g_pCollZone;
        ray->nrm = &zone->normals[tri->normal];
        ray->v0 = &zone->verts[tri->v[0]];
        ray->v1 = &zone->verts[tri->v[1]];
        ray->v2 = &zone->verts[tri->v[2]];
        inl_MinMaxY(ray->v0, ray->v1, ray->v2, &lo, &hi);
        if (ray->minY > hi || ray->maxY < lo) {
            continue;
        }
        inl_RayDots(&ray->p0, &ray->p1, ray->nrm, &d0, &d1);
        d0 = (d0 >> 15) + tri->d;
        d1 = (d1 >> 15) + tri->d;
        if (d0 < 0 || (d0 ^ d1) >= 0) {
            continue;
        }
        a = abs(d0);
        b = abs(d1);
        /* Fracción del segmento en el corte (4.12); solo si es más cercano que el mejor y el punto queda dentro de
           las tres aristas. */
        t = (a << 12) / (a + b);
        if (t >= ray->best) {
            continue;
        }
        inl_Scale(t, &ray->dir, &ray->hit);
        ray->hit.vx += ray->p0.vx;
        ray->hit.vy += ray->p0.vy;
        ray->hit.vz += ray->p0.vz;
        CROSS_EDGE(ray, ray->v0, ray->v1);
        if (inl_DotSV(ray->nrm, &ray->cross) < 0) {
            continue;
        }
        CROSS_EDGE(ray, ray->v1, ray->v2);
        if (inl_DotSV(ray->nrm, &ray->cross) < 0) {
            continue;
        }
        CROSS_EDGE(ray, ray->v2, ray->v0);
        if (inl_DotSV(ray->nrm, &ray->cross) < 0) {
            continue;
        }
        /* El nuevo más cercano: punto, normal (con la distancia del plano) y vértices a la salida. */
        ray->best = t;
        ray->limit = t;
        ray->found = ray->list[i];
        ray->outInfo->point = *ray->outHit = ray->hit;
        ray->outInfo->normal = *ray->outNrm = *ray->nrm;
        ray->outNrm->pad = tri->d;
        ray->outInfo->v0 = *ray->v0;
        ray->outInfo->v1 = *ray->v1;
        ray->outInfo->v2 = *ray->v2;
    }
    return ray->found;
}

/* a + (b - a) * k (16.16). */
static __inline__ s32 inl_Lerp(s32 a, s32 b, s32 k) {
    return a + ((b - a) * k >> 16);
}

/* Nodo n de la pila. */
#define STACK_NODE(n) (&stack[n])

/* Recorre el árbol de colisión de la zona actual con un segmento. Pila de 8 nodos. */
s32 Coll_TraceTree(SVECTOR *p0, SVECTOR *p1, SVECTOR *outNrm, SVECTOR *outHit, s32 *dist, TraceHit *outInfo, s32 mask) {
    CollNode stack[8];
    FloorNode *nodes;
    FloorNode *node;
    s32 x0, x1, z0, z1;
    s32 sx, ex, sz, ez;
    Zone *zone;
    CollNode *e;
    s32 k;
    s32 depth = 0;
    s32 found = -1;
    CollRay *ray = (CollRay *) SCRATCHPAD(0x0);

    /* El rayo va al bloc de notas (con el resto de su estado); la caja de la zona, entera al empezar. */
    ray->p0 = *p0;
    ray->p1 = *p1;
    zone = g_pCollZone;
    sx = ray->p0.vx;
    ex = ray->p1.vx;
    sz = ray->p0.vz;
    ez = ray->p1.vz;
    ray->tris = zone->tris;
    ray->outNrm = outNrm;
    ray->outHit = outHit;
    ray->outInfo = outInfo;
    ray->mask = mask;
    x0 = zone->x0;
    x1 = zone->x1;
    z0 = zone->z0;
    z1 = zone->z1;
    nodes = zone->nodes;
    ray->limit = 0x7FFF;
    node = nodes;
    while (1) {
        /* Hoja (lo < 0): sus triángulos (~lo, desde indices[hi]) contra el rayo, con la pila en el bloc de notas.
           Sin choque, se sigue por el último tramo apilado; si no queda, fin. */
        if (node->lo < 0) {
            s32 hit;
            s32 sp;
            s32 left = g_CollTriCount - 1;

            g_CollTriCount = left - node->lo;
            ray->list = &g_pCollZone->indices[node->hi];
            ray->count = ~node->lo;
            sp = SetSp(SCRATCHPAD(0x3FC));
            hit = Coll_RayTris(ray);
            SetSp(sp);
            if (hit >= 0) {
                found = hit;
            }
            if (found < 0 && depth > 0) {
                depth--;
                e = STACK_NODE(depth);
                x0 = e->x0;
                x1 = e->x1;
                z0 = e->z0;
                z1 = e->z1;
                sx = e->sx;
                ex = e->ex;
                sz = e->sz;
                ez = e->ez;
                node = &nodes[e->node];
            } else {
                *dist = ray->limit;
                return found;
            }
        } else if (node->hi >= 0) {
            /* Corte en X (hi >= 0) en x0 + split: primero el hijo en el que empieza el rayo; si el rayo cruza el corte,
               el resto (desde el punto de corte) se apila para después. */
            s32 mid = x0 + node->split;

            if (sx < mid) {
                if (mid < ex && depth < 8) {
                    k = ex - sx;
                    if (k != 0) {
                        k = ((mid - sx) << 16) / k;
                    }
                    e = STACK_NODE(depth);
                    depth++;
                    e->x0 = mid;
                    e->x1 = x1;
                    e->z0 = z0;
                    e->z1 = z1;
                    e->node = node->hi;
                    x1 = mid - 1;
                    e->ex = ex;
                    ex = mid;
                    e->sx = ex;
                    e->ez = ez;
                    ez = e->sz = inl_Lerp(sz, ez, k);
                } else {
                    x1 = mid - 1;
                }
                node = &nodes[node->lo];
            } else {
                if (ex < mid && depth < 8) {
                    k = ex - sx;
                    if (k != 0) {
                        k = ((mid - sx) << 16) / k;
                    }
                    e = STACK_NODE(depth);
                    depth++;
                    e->x0 = x0;
                    e->x1 = mid - 1;
                    e->z0 = z0;
                    e->z1 = z1;
                    e->node = node->lo;
                    x0 = mid;
                    e->ex = ex;
                    ex = e->sx = x0;
                    e->ez = ez;
                    ez = e->sz = inl_Lerp(sz, ez, k);
                    node = &nodes[node->hi];
                } else {
                    x0 = mid;
                    node = &nodes[node->hi];
                }
            }
        } else {
            /* Corte en Z (hi < 0, el hijo alto es ~hi), igual que en X. */
            s32 mid = z0 + node->split;

            if (sz < mid) {
                if (mid < ez && depth < 8) {
                    k = ez - sz;
                    if (k != 0) {
                        k = ((mid - sz) << 16) / k;
                    }
                    e = STACK_NODE(depth);
                    depth++;
                    e->x0 = x0;
                    e->x1 = x1;
                    e->z0 = mid;
                    e->z1 = z1;
                    e->node = ~node->hi;
                    z1 = mid - 1;
                    e->ez = ez;
                    ez = mid;
                    e->ex = ex;
                    e->sz = ez;
                    ex = e->sx = inl_Lerp(sx, ex, k);
                } else {
                    z1 = mid - 1;
                }
                node = &nodes[node->lo];
            } else {
                if (ez < mid && depth < 8) {
                    k = ez - sz;
                    if (k != 0) {
                        k = ((mid - sz) << 16) / k;
                    }
                    e = STACK_NODE(depth);
                    depth++;
                    e->x0 = x0;
                    e->x1 = x1;
                    e->z0 = z0;
                    e->z1 = mid - 1;
                    e->node = node->lo;
                    z0 = mid;
                    e->ez = ez;
                    e->ex = ex;
                    ez = e->sz = z0;
                    ex = e->sx = inl_Lerp(sx, ex, k);
                    node = &nodes[~node->hi];
                } else {
                    z0 = mid;
                    node = &nodes[~node->hi];
                }
            }
        }
    }
}

/* Altura y normal del suelo de la zona actual bajo un punto (16.16). Marca en la normal si es demasiado inclinado.
   `flatOnly` y `below`, los dos bits de Coll_FindFloor. */
s32 Coll_FloorAt(VECTOR *pos, s32 *outCell, s32 onScratch, SVECTOR *out, s32 flatOnly, s32 below) {
    s32 old = 0;
    s32 fl;
    s32 r;

    g_pFloorQuery = pos;
    setVector(&g_FloorQueryPos, pos->vx >> 16, pos->vy >> 16, pos->vz >> 16);
    fl = flatOnly != 0;
    if (below != 0) {
        fl |= 2;
    }
    /* La búsqueda, con la pila en el scratchpad si se pide. */
    if (onScratch != 0) {
        old = SetSp(SCRATCHPAD(0x3FC));
    }
    r = Coll_FindFloorCopy(&g_FloorQueryPos, outCell, &g_FloorTri, fl);
    if (onScratch != 0) {
        SetSp(old);
    }
    /* La normal del triángulo; `pad` a 1 si la pendiente pasa de unos 30° (|ny| < 28/16 de la mayor componente
       horizontal: 29,7° de cara a un eje, 39° en diagonal). */
    if (out != NULL && r != -0x7FFF) {
        s32 y;

        *out = g_pCollZone->normals[g_pCollZone->tris[g_FloorTri].normal];
        out->pad = 0;
        y = out->vy;
        if (y < 0) {
            s32 m = inl_Max(abs(out->vx), abs(out->vz));

            if ((s16) m > 0 && (-y << 4) / (s16) m < 0x1C) {
                out->pad = 1;
            }
        }
    }
    return r;
}

/* Traza un segmento contra la zona actual. Pasa los puntos a enteros. El segmento va de `start` (el segundo) a `end`
   (el primero): Coll_TraceTree empieza por su p0 y solo corta triángulos que lo tienen delante. */
s32 Coll_TraceZone(VECTOR *end, VECTOR *start, SVECTOR *outNrm, SVECTOR *outHit, s32 *dist, TraceHit *outInfo, s32 mask) {
    SVECTOR sb;
    SVECTOR sa;

    setVector(&sb, start->vx >> 16, start->vy >> 16, start->vz >> 16);
    setVector(&sa, end->vx >> 16, end->vy >> 16, end->vz >> 16);
    return Coll_TraceTree(&sb, &sa, outNrm, outHit, dist, outInfo, mask);
}

/* Rellena una zona de colisión con la cabecera de su fichero. Límites rejilla y tablas. */
s32 Zone_Init(ZoneFile *file, Zone *unused) {
    u8 *a;
    u8 *b;
    u8 *c;
    u8 *d;

    g_pCollZone->x0 = file->x0, g_pCollZone->z0 = file->z0, g_pCollZone->x1 = file->x1, g_pCollZone->z1 = file->z1;
    g_pCollZone->numNodes = file->numNodes;
    g_pCollZone->numIndices = file->numIndices;
    g_pCollZone->numVerts = file->numVerts;
    g_pCollZone->numNormals = file->numNormals;
    g_pCollZone->numTris = file->numTris;
    /* Tras la cabecera van, seguidos, nodos, índices (alineado a 4), vértices, normales y triángulos. */
    a = (u8 *) (file + 1);
    g_pCollZone->nodes = (FloorNode *) a;
    b = a + g_pCollZone->numNodes * 8;
    g_pCollZone->indices = (s16 *) b;
    c = b + g_pCollZone->numIndices * 2;
    if ((s32) c & 3) {
        c += 2;
    }
    g_pCollZone->verts = (SVECTOR *) c;
    d = c + g_pCollZone->numVerts * 8;
    g_pCollZone->normals = (SVECTOR *) d;
    g_pCollZone->tris = (ZoneTri *) (d + g_pCollZone->numNormals * 8);
    return 1;
}

/* Hace la lista de zonas del módulo de colisión (g_CollZones): las de los compartimentos, salvo el que se está cargando. */
void Zones_Collect(void) {
    s32 i;

    g_NumCollZones = 0;
    for (i = 0; i < g_NumCompartments; i++) {
        if (i != g_LoadingCompartment) {
            g_CollZones[g_NumCollZones] = &g_Zones[i];
            g_NumCollZones++;
        }
    }
}

/* La zona `i` de la lista de colisión si (x, z) cae dentro de sus límites; si no, NULL. */
Zone *Zone_Contains(s32 x, s32 z, s32 i) {
    Zone *zone = g_CollZones[i];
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

/* La zona i de la lista si el segmento pasa por sus límites. */
Zone *Zone_TouchesSegment(VECTOR *a, VECTOR *b, s32 i) {
    s32 side10;
    s32 side01;
    s32 side00;
    Zone *zone = g_CollZones[i];
    s32 ax = a->vx >> 16;
    s32 bx = b->vx >> 16;
    s32 az = a->vz >> 16;
    s32 dx = bx - ax;
    s32 bz = b->vz >> 16;
    s32 dz = bz - az;
    s32 zz = zone->z1;
    s32 zx = zone->x1;
    /* De qué lado del segmento queda cada esquina; si dos vecinas quedan a lados distintos, la recta cruza ese
       borde. El tramo solo se comprueba en un sentido (`a` por encima del borde y `b` por debajo, en X o en Z):
       un segmento que va al revés no cuenta. */
    s32 side11 = (zz - az) * dx - (zx - ax) * dz;

    zz = zone->z0;
    side10 = (zz - az) * dx - (zx - ax) * dz;
    if ((side11 ^ side10) <= 0 && zx < ax && bx < zx) {
        return zone;
    }
    zz = zone->z1;
    zx = zone->x0;
    side01 = (zz - az) * dx - (zx - ax) * dz;
    if ((side11 ^ side01) <= 0 && zz < az && bz < zz) {
        return zone;
    }
    zz = zone->z0;
    zx = zone->x0;
    side00 = (zz - az) * dx - (zx - ax) * dz;
    if ((side00 ^ side01) <= 0 && zx < ax && bx < zx) {
        return zone;
    }
    if ((side00 ^ side10) <= 0 && zz < az && bz < zz) {
        return zone;
    }
    return NULL;
}

/* Altura y normal del suelo bajo un punto mirando todas las zonas cargadas; entre zonas gana el más bajo (la Y mayor). */
s16 Coll_WorldFloorAt(VECTOR *pos, s32 *outCell, s32 onScratch, SVECTOR *outNormal, s32 flatOnly, s32 below) {
    s32 best;
    s32 i;
    s32 tmp;
    SVECTOR sv;

    Zones_Collect();
    best = -0x7FFF;
    i = 0;
    while (i < g_NumCollZones) {
        g_pCollZone = Zone_Contains(pos->vx >> 16, pos->vz >> 16, i);
        if (g_pCollZone != NULL) {
            s32 r = (s16) Coll_FloorAt(pos, &tmp, onScratch, &sv, flatOnly, below);

            if (best < r) {
                if (outCell != 0) {
                    *outCell = tmp;
                }
                best = r;
                if (outNormal != 0) {
                    *outNormal = sv;
                }
            }
        }
        i++;
    }
    return best;
}

/* Traza un segmento de `start` (el segundo) a `end` (el primero) contra las zonas que tocan sus extremos o lo cruzan
   (Coll_TraceZone) y copia el choque más cercano a `start`: normal, punto, la fracción del tramo en 4.12 (*outDist)
   y el bloque; sin choque no escribe nada. Devuelve el triángulo (-1, ninguno). Los que llaman ponen el final primero
   (la posición nueva en Obj_Move; el ojo del enemigo en Ai_HasLineOfSight y en los guiones, que trazan así del blanco
   al ojo: como un triángulo solo choca por delante, el sentido importa). */
s32 World_TraceLine(void *end, VECTOR *start, SVECTOR *outNrm, SVECTOR *outHit, s32 *outDist, TraceHit *outInfo,
                    s32 mask) {
    SVECTOR nrm;
    SVECTOR hit;
    TraceHit info;
    Vec3 v;
    s32 dist;
    s32 best;
    s32 minDist;
    s32 i;

    Zones_Collect();
    best = -1;
    minDist = 0x7FFF;
    v = *(Vec3 *) end;
    i = 0;
    while (i < g_NumCollZones) {
        if ((g_pCollZone = Zone_Contains(v.x >> 16, v.z >> 16, i)) != NULL
                || (g_pCollZone = Zone_Contains(start->vx >> 16, start->vz >> 16, i)) != NULL
                || (g_pCollZone = Zone_TouchesSegment((VECTOR *) &v, start, i)) != NULL) {
            s32 r = Coll_TraceZone((VECTOR *) &v, start, &nrm, &hit, &dist, &info, mask);

            if (dist < minDist) {
                minDist = dist;
                *outNrm = nrm;
                *outHit = hit;
                *outDist = dist;
                *outInfo = info;
                best = r;
            }
        }
        i++;
    }
    return best;
}

/* Da de alta la zona de colisión del fichero de un compartimento. Devuelve el 1 de Zone_Init, que mira
   ObjDef_InitFromTSP. */
s32 Zone_Register(ZoneFile *file, s32 slot) {
    g_pCollZone = &g_Zones[slot];
    return Zone_Init(file, g_Zones);
}

ASM_PAD(1);
