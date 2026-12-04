/* Vista y matrices de los modelos. */
#include "game.h"

void ApplyMatrixLV();
void MulMatrix();
void MulMatrix0(void *, MATRIX *, MATRIX *);
void ScaleMatrix();
void SetBackColor(s32, s32, s32);
void SetColorMatrix(void *);
void SetLightMatrix(MATRIX *);
void SetTransMatrix();
void TransMatrix();
extern ViewState g_ViewState;

/* Guarda la posición y el giro de la vista de los modelos en g_ViewState y borra el resto. */
void View_Set(VECTOR *vec, SVECTOR *vec2) {
    VECTOR a;
    SVECTOR b;

    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    memset(&g_ViewState, 0, sizeof(g_ViewState));
    if (vec != NULL) {
        a = *vec;
    }
    if (vec2 != NULL) {
        b = *vec2;
    }
    g_ViewState.pos = a;
    g_ViewState.rot = b;
}

/* Carga en el GTE la matriz de luz, la de color y el color de fondo de una pose. */
void Pose_SetLight(ModelXform *x) {
    MATRIX r;
    MATRIX l;

    RotMatrix(&x->rot, &r);
    MulMatrix0(&x->light, &r, &l);
    SetLightMatrix(&l);
    SetColorMatrix(&x->color);
    SetBackColor(x->back.r, x->back.g, x->back.b);
}

/* Monta la matriz de rotación, escala y traslación de una pose con la de la vista y la carga en el GTE. */
void Pose_SetMatrix(ModelXform *x) {
    VECTOR out;
    VECTOR v;
    VECTOR out2;
    s16 a, b, c;

    if (x->scaled != 0) {
        RotMatrix(&x->rot, &x->mat);
        ScaleMatrix(&x->mat, &x->scale);
    } else {
        RotMatrix(&x->rot, &x->mat);
    }
    RotMatrix(&g_ViewState.rot, &g_ViewState.mat);
    a = g_ViewState.mat.m[1][0];
    b = g_ViewState.mat.m[1][1];
    c = g_ViewState.mat.m[1][2];
    g_ViewState.rowSum[0] = g_ViewState.mat.m[0][0] + g_ViewState.mat.m[0][1] + g_ViewState.mat.m[0][2];
    g_ViewState.rowSum[1] = a + b + c;
    g_ViewState.rowSum[2] = g_ViewState.mat.m[2][0] + g_ViewState.mat.m[2][1] + g_ViewState.mat.m[2][2];
    /* La corrección de aspecto escala la fila Y de la vista; la traslación es la de la cámara más la del objeto, en
       ejes de la vista. */
    if (g_Gfx.aspectOn != 0) {
        s32 k = g_Gfx.aspectNum;
        s32 aspectDen = g_Gfx.aspectDen;

        g_ViewState.mat.m[1][0] = a * k / aspectDen;
        g_ViewState.mat.m[1][1] = b * k / aspectDen;
        g_ViewState.mat.m[1][2] = c * k / aspectDen;
    }
    setVector(&v, -g_ViewState.pos.vx, -g_ViewState.pos.vy, -g_ViewState.pos.vz);
    ApplyMatrixLV(&g_ViewState.mat, &v, &out);
    ApplyMatrixLV(&g_ViewState.mat, &x->pos, &out2);
    g_ViewState.trans.vx = out.vx + out2.vx;
    g_ViewState.trans.vy = out.vy + out2.vy;
    g_ViewState.trans.vz = out.vz + out2.vz;
    MulMatrix(&g_ViewState.mat, &x->mat);
    TransMatrix(&g_ViewState.mat, &g_ViewState.trans);
    SetRotMatrix(&g_ViewState.mat);
    SetTransMatrix(&g_ViewState.mat);
}

/* Incremento por paso entre dos vectores (copia de Vec3_StepDelta). */
void Vec3_Delta(Vec3 *from, Vec3 *to, s32 steps, Vec3 *out) {
    float dx;
    float n;
    float fx = from->x;
    float fy = from->y;
    float fz = from->z;
    float tx = to->x;
    float ty = to->y;
    float tz = to->z;

    if (steps <= 0) {
        setVec3(out, 0, 0, 0);
        return;
    }
    dx = tx - fx;
    n = steps;
    out->x = dx / n;
    out->y = (ty - fy) / n;
    out->z = (tz - fz) / n;
}
