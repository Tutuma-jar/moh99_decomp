/* Volumen de visión y planos. */
#include "game.h"

s32 __builtin_delete(void *);
void Plane_CalcD(Plane *plane);

/* Normaliza un VECTOR: lo desplaza a la derecha hasta que cabe en VectorNormal y devuelve el unitario en 16.16. */
void Vec_Normalize(VECTOR *in, VECTOR *out) {
    VECTOR t;
    VECTOR r;
    s32 n;
    s32 sh;
    u32 bit = 0x40000000;

    for (n = 30; n >= 14; n--, bit >>= 1) {
        if ((abs(in->vx) & bit) || (abs(in->vy) & bit) || (abs(in->vz) & bit)) {
            break;
        }
    }
    sh = n - 0xD;
    if (sh > 0) {
        setVector(&t, in->vx >> sh, in->vy >> sh, in->vz >> sh);
    } else {
        copyVector(&t, in);
    }
    VectorNormal(&t, &r);
    setVector(out, r.vx << 4, r.vy << 4, r.vz << 4);
}

/* Constructor de Plane: d = 0. */
Plane *Plane_Init(Plane *plane) {
    plane->d = 0;
    return plane;
}

/* Destructor de Plane (con el bit 1 del segundo argumento, además lo libera). */
void Plane_Delete(void *self, s32 del) {
    if (del & 1) {
        __builtin_delete(self);
    }
}

/* Plano por el ojo de la vista y dos puntos: el punto es el ojo y la normal, el producto vectorial (unitario) de
   ojo - p1 y p3 - ojo. */
void Plane_FromPoints(Plane *plane, VECTOR *p1, View *view, VECTOR *p3) {
    VECTOR t;
    VECTOR u;
    VECTOR w;

    plane->point = view->eye;
    setVector(&t, view->eye.x - p1->vx, view->eye.y - p1->vy, view->eye.z - p1->vz);
    Vec_Normalize(&t, &u);
    setVector(&t, p3->vx - view->eye.x, p3->vy - view->eye.y, p3->vz - view->eye.z);
    Vec_Normalize(&t, &w);
    t.vx = (u.vy >> 8) * (w.vz >> 8) - (u.vz >> 8) * (w.vy >> 8);
    t.vy = (u.vz >> 8) * (w.vx >> 8) - (u.vx >> 8) * (w.vz >> 8);
    t.vz = (u.vx >> 8) * (w.vy >> 8) - (u.vy >> 8) * (w.vx >> 8);
    Vec_Normalize(&t, (VECTOR *) &plane->normal);
    plane->d = -((plane->normal.x >> 8) * (plane->point.x >> 8) + (plane->normal.y >> 8) * (plane->point.y >> 8) + (plane->normal.z >> 8) * (plane->point.z >> 8));
}

/* Constructor de View (la vista de la cámara): distancias a 0 y sus seis planos. */
View *View_Init(View *view) {
    s32 i;
    Plane *planes;

    planes = view->planes;
    i = 5;
    view->dist = 0;
    view->farDist = 0;
    for (; i != -1; planes++) {
        Plane_Init(planes);
        i -= 1;
    }
    view->numPlanes = 0;
    return view;
}

/* Destructor de View: destruye sus planos y, con el bit 1 de `del`, la libera. */
void View_Delete(View *view, s32 del) {
    Plane *begin = view->planes;

    if (begin != NULL) {
        Plane *p = (Plane *) &view->numPlanes; /* el final de planes[], que se recorre hacia atrás */

        if (begin != p) {
            Plane *q = begin;
            while (q != p) {
                p--;
                Plane_Delete(p, 2);
            }
        }
    }
    if (del & 1) {
        __builtin_delete(view);
    }
}

/* Recalcula el volumen de visión: los ejes de la cámara a partir de ojo, mirada y punto lateral, las cuatro esquinas de la ventana a `dist` del ojo y, con ellas, los cuatro planos laterales; el cercano en el ojo, mirando adelante, y
   (si farDist > 0) el lejano a farDist, mirando atrás. */
void View_BuildFrustum(View *view) {
    VECTOR pt;
    VECTOR d;
    VECTOR fwd;
    VECTOR lat;
    VECTOR vert;
    VECTOR c;
    VECTOR q[4];
    s32 k;

    /* Ejes: adelante hacia la mirada; el lateral, hacia el punto lateral; el vertical, el producto de los dos
       (adelante × lateral, con el signo cambiado al final); y el lateral rehecho perpendicular (en 8.8 para no
       desbordar). */
    setVector(&d, view->look.x - view->eye.x, view->look.y - view->eye.y, view->look.z - view->eye.z);
    Vec_Normalize(&d, &fwd);
    setVector(&d, view->side.x - view->eye.x, view->side.y - view->eye.y, view->side.z - view->eye.z);
    Vec_Normalize(&d, &lat);
    d.vx = (fwd.vy >> 8) * (lat.vz >> 8) - (fwd.vz >> 8) * (lat.vy >> 8);
    d.vy = (fwd.vz >> 8) * (lat.vx >> 8) - (fwd.vx >> 8) * (lat.vz >> 8);
    d.vz = (fwd.vx >> 8) * (lat.vy >> 8) - (fwd.vy >> 8) * (lat.vx >> 8);
    Vec_Normalize(&d, &vert);
    d.vx = (vert.vy >> 8) * (fwd.vz >> 8) - (vert.vz >> 8) * (fwd.vy >> 8);
    d.vy = (vert.vz >> 8) * (fwd.vx >> 8) - (vert.vx >> 8) * (fwd.vz >> 8);
    d.vz = (vert.vx >> 8) * (fwd.vy >> 8) - (vert.vy >> 8) * (fwd.vx >> 8);
    Vec_Normalize(&d, &lat);
    setVector(&vert, -vert.vx, -vert.vy, -vert.vz);
    /* Las cuatro esquinas del plano de proyección (a `dist` del ojo, con la mitad de ext.x, el ancho, en el lateral y la
       de ext.y, el alto, en el vertical: el `>> 9` da la mitad) y un plano lateral por cada borde, que pasa por el ojo. */
    k = view->ext.x >> 9;
    setVector(&lat, (lat.vx >> 8) * k, (lat.vy >> 8) * k, (lat.vz >> 8) * k);
    k = view->ext.y >> 9;
    setVector(&vert, (vert.vx >> 8) * k, (vert.vy >> 8) * k, (vert.vz >> 8) * k);
    c.vx = view->eye.x + (view->dist >> 8) * (fwd.vx >> 8);
    c.vy = view->eye.y + (view->dist >> 8) * (fwd.vy >> 8);
    c.vz = view->eye.z + (view->dist >> 8) * (fwd.vz >> 8);
    setVector(&q[0], c.vx + vert.vx - lat.vx, c.vy + vert.vy - lat.vy, c.vz + vert.vz - lat.vz);
    setVector(&q[1], c.vx + vert.vx + lat.vx, c.vy + vert.vy + lat.vy, c.vz + vert.vz + lat.vz);
    setVector(&q[2], c.vx - vert.vx - lat.vx, c.vy - vert.vy - lat.vy, c.vz - vert.vz - lat.vz);
    setVector(&q[3], c.vx - vert.vx + lat.vx, c.vy - vert.vy + lat.vy, c.vz - vert.vz + lat.vz);
    Plane_FromPoints(&view->planes[1], &q[0], view, &q[2]);
    Plane_FromPoints(&view->planes[2], &q[3], view, &q[1]);
    Plane_FromPoints(&view->planes[3], &q[1], view, &q[0]);
    Plane_FromPoints(&view->planes[4], &q[2], view, &q[3]);
    /* El plano cercano en el ojo y, si hay distancia de visión, el lejano mirando hacia atrás. */
    setVector(&pt, view->eye.x, view->eye.y, view->eye.z);
    view->planes[0].point = *(Vec3 *) &pt;
    view->planes[0].normal = *(Vec3 *) &fwd;
    Plane_CalcD(&view->planes[0]);
    if (view->farDist > 0) {
        pt.vx = view->eye.x + (view->farDist >> 8) * (fwd.vx >> 8);
        pt.vy = view->eye.y + (view->farDist >> 8) * (fwd.vy >> 8);
        pt.vz = view->eye.z + (view->farDist >> 8) * (fwd.vz >> 8);
        setVector(&d, -fwd.vx, -fwd.vy, -fwd.vz);
        view->planes[5].point = *(Vec3 *) &pt;
        view->planes[5].normal = *(Vec3 *) &d;
        Plane_CalcD(&view->planes[5]);
        view->numPlanes = 6;
    } else {
        view->numPlanes = 5;
    }
}

/* d = -(normal · punto), con los dos en 16.16. */
void Plane_CalcD(Plane *plane) {
    plane->d = -(((plane->normal.x >> 8) * (plane->point.x >> 8)) + ((plane->normal.y >> 8) * (plane->point.y >> 8)) + ((plane->normal.z >> 8) * (plane->point.z >> 8)));
}
