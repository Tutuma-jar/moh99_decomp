/* Disparadores: volúmenes que mandan mensajes al entrar y salir. */
#include "game.h"

/* ¿La distancia entre dos puntos (vectores de s16) es menor que la suma de dos radios?
 * Los cuadrados de las diferencias los calcula el GTE (orden SQR). */
s32 Trigger_InSphere(s16 *a, s32 radiusA, s16 *b, s32 radiusB) {
    s32 x = a[0] - b[0];
    s32 y = a[1] - b[1];
    s32 z = a[2] - b[2];

    gte_sqr_r(x, y, z);
    radiusA += radiusB;
    radiusA *= radiusA;
    gte_stmac(x, y, z);
    return radiusA - (x + y + z) > 0;
}

/* 1 si el punto está dentro de un cilindro (radio y dos alturas). */
s32 Trigger_InCylinder(SVECTOR *pos, SVECTOR *center, s32 sizeX, s32 sizeY, s32 sizeZ) {
    s32 dz;
    s32 tmp;
    int dx;
    s32 maxY;
    s32 dy;
    s32 minY;
    unsigned char uninit = dx;

    /* La altura, entre -sizeY y -sizeZ en el orden que sea; luego la caja en planta y el círculo de radio sizeX. El
       `if` sobre `uninit` (sin iniciar, de m2c) no está en el original: las dos ramas hacen lo mismo y gcc las junta
       sin leerlo, pero escrito sin él cambian los registros (probadas dos formas, CF). */
    if (uninit) {
        minY = -sizeY;
        maxY = -sizeZ;
        tmp = maxY;
    } else {
        minY = -sizeY;
        maxY = -sizeZ;
    }
    if (maxY < minY) {
        tmp = maxY;
        maxY = minY;
        minY = tmp;
    }
    dy = pos->vy - center->vy;

    if (dy < minY || maxY < dy) {
        return 0;
    }
    dx = pos->vx - center->vx;

    dz = pos->vz - center->vz;
    if (sizeX < (-dx) || sizeX < dx || sizeX < (-dz) || sizeX < dz) {
        return 0;
    }
    dx = (dx * dx) + (dz * dz);
    return ((sizeX * sizeX) - dx) > 0;
}

/* Si el punto `pos` está dentro de la caja orientada de `ent` (centro en def->pos, giro en def->rot, lados |sizeX|,
 * |sizeY| y |sizeZ|). */
s32 Trigger_InBox(SVECTOR *pos, Entity *ent) {
    SVECTOR c;
    SVECTOR r;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 hx = ent->def->sizeX;
    s32 hy = ent->def->sizeY;
    s32 hz = ent->def->sizeZ;

    copyVector(&c, &ent->def->pos);
    dx = pos->vx - c.vx;
    dy = pos->vy - c.vy;
    dz = pos->vz - c.vz;
    dx = libc_abs(dx);
    dy = libc_abs(dy);
    dz = libc_abs(dz);
    hx = libc_abs(hx) >> 1;
    hy = libc_abs(hy) >> 1;
    hz = libc_abs(hz) >> 1;
    /* Primero con la caja sin girar; si la entidad tiene giro, el punto se pasa a sus ejes y se vuelve a mirar. La
       primera prueba no es un descarte seguro: un punto dentro de la caja girada pero fuera de la recta no cuenta
       (así en el original). */
    if (hx < dx) {
        return 0;
    }
    if (hy < dy) {
        return 0;
    }
    if (hz < dz) {
        return 0;
    }
    setVector(&r, -ent->def->rot.vx, -ent->def->rot.vy, -ent->def->rot.vz);
    if (r.vx != 0 || r.vy != 0 || r.vz != 0) {
        VECTOR v;
        MATRIX m;

        RotMatrixYXZ(&r, &m);
        gte_SetRotMatrix(&m);
        c.vx -= pos->vx;
        c.vy -= pos->vy;
        c.vz -= pos->vz;
        gte_ldv0(&c);
        gte_rtv0();
        gte_stlvnl(&v);
        dx = libc_abs(v.vx);
        dy = libc_abs(v.vy);
        dz = libc_abs(v.vz);
        if (hx < dx) {
            return 0;
        }
        if (hy < dy) {
            return 0;
        }
        if (hz < dz) {
            return 0;
        }
    }
    return 1;
}

/* Si un punto está dentro del volumen de una entidad según su forma. */
s32 Trigger_Contains(s16 *pos, s32 radius, Entity *ent) {
    EntityDef *edef = ent->def;

    switch (edef->var0) {
    case SHAPE_SPHERE:
        if (Trigger_InSphere(pos, radius, (s16 *) &edef->pos, edef->sizeX)) {
            return 1;
        }
        break;
    case SHAPE_CYLINDER:
        if (Trigger_InCylinder((SVECTOR *) pos, &edef->pos, edef->sizeX, edef->sizeY, edef->sizeZ)) {
            return 1;
        }
        break;
    case SHAPE_BOX:
        if (Trigger_InBox((SVECTOR *) pos, ent)) {
            return 1;
        }
        break;
    }
    return 0;
}

/* Manda los mensajes de la lista onEnterPlayer de la entidad. Entra el jugador. */
void Trigger_SendEnterPlayer(Obj *obj, Entity *ent) {
    s32 *onEnterPlayer = ((s32 *) ent->def->onEnterPlayer);

    if (onEnterPlayer != NULL) {
        s32 n = onEnterPlayer[0];
        s32 *p = onEnterPlayer + 1;

        while (n != 0) {
            n--;
            Msg_Send(*p++, NULL, ent, obj);
        }
    }
}

/* Manda los mensajes de la lista onEnterOther. Entra otro objeto. */
void Trigger_SendEnterOther(Obj *obj, Entity *ent) {
    s32 *onEnterOther = ((s32 *) ent->def->onEnterOther);

    if (onEnterOther != NULL) {
        s32 n = onEnterOther[0];
        s32 *p = onEnterOther + 1;

        while (n != 0) {
            n--;
            Msg_Send(*p++, NULL, ent, obj);
        }
    }
}

/* Un objeto entra en el volumen de una entidad: el jugador, en una sin guion (clase 0), Entity_OnPlayerEnter, y en las
   demás, su lista onEnterPlayer; un enemigo o un perro, la lista onEnterOther; el resto, nada. */
void Trigger_OnEnter(Obj *obj, Entity *ent) {
    s32 flags = obj->flags;

    if (flags & OBJ_PLAYER) {
        if (ent->def->klass == 0) {
            Entity_OnPlayerEnter(ent);
            return;
        }
        Trigger_SendEnterPlayer(obj, ent);
        return;
    }
    if (flags & (OBJ_ENEMY | OBJ_DOG)) {
        Trigger_SendEnterOther(obj, ent);
    }
}

/* Manda los mensajes de la lista onLeavePlayer. Sale el jugador. */
void Trigger_SendLeavePlayer(Obj *obj, Entity *ent) {
    s32 *list = ((s32 *) ent->def->onLeavePlayer);

    if (list != NULL) {
        s32 n = list[0];
        s32 *p = list + 1;

        while (n != 0) {
            n--;
            Msg_Send(*p++, NULL, ent, obj);
        }
    }
}

/* Manda los mensajes de la lista onLeaveOther. Sale otro objeto. */
void Trigger_SendLeaveOther(Obj *obj, Entity *ent) {
    s32 *list = ((s32 *) ent->def->onLeaveOther);

    if (list != NULL) {
        s32 n = list[0];
        s32 *p = list + 1;

        while (n != 0) {
            n--;
            Msg_Send(*p++, NULL, ent, obj);
        }
    }
}

/* Un objeto sale del volumen de una entidad: de una sin guion (clase 0), cualquiera, Entity_OnLeave; de las demás, el
   jugador manda su lista onLeavePlayer y un enemigo o un perro la onLeaveOther; el resto, nada. */
void Trigger_OnLeave(Obj *obj, Entity *ent) {
    s32 flags;

    if (ent->def->klass == 0) {
        Entity_OnLeave(ent);
        return;
    }
    flags = obj->flags;
    if (flags & OBJ_PLAYER) {
        Trigger_SendLeavePlayer(obj, ent);
        return;
    }
    if (flags & (OBJ_ENEMY | OBJ_DOG)) {
        Trigger_SendLeaveOther(obj, ent);
    }
}

/* Compara los volúmenes en los que estaba el objeto con los de ahora y avisa de entradas y salidas. */
void Obj_UpdateTriggers(Obj *obj) {
    PropertySet *set;
    PropertySet *prevSet;
    Entity *entities;
    s16 *ents;
    s16 *it;
    s16 *prevEnts;
    s16 *entsEnd;
    s16 *prevEntsEnd;
    u32 m;
    u32 bit;
    u32 prevBit;

    set = g_PropertySets[obj->cell];
    prevSet = g_PropertySets[obj->prevCell];
    entities = ((SceneCtl *) g_pSceneObj->ctl)->entityList;
    ents = set->ents;
    /* Fuera de toda celda: sale de los volúmenes de la anterior. */
    if (obj->cell == 0xFFFF) {
        if (obj->prevCell != obj->cell) {
            s16 *q;
            m = obj->prevTriggerMask;
            q = prevSet->ents;
            if (m != 0) {
                for (it = q; m != 0; it++) {
                    if (m & 1) {
                        Trigger_OnLeave(obj, &entities[*it]);
                    }
                    m >>= 1;
                }
            }
        }
        return;
    }
    /* Antes fuera: entra en los de la actual. */
    if (obj->prevCell == 0xFFFF) {
        m = obj->triggerMask;
        for (it = ents; m != 0; it++) {
            if (m & 1) {
                Trigger_OnEnter(obj, &entities[*it]);
            }
            m >>= 1;
        }
        return;
    }
    /* Misma celda: los bits que cambian, salidas y entradas. */
    if (obj->cell == obj->prevCell) {
        u32 changed = obj->triggerMask ^ (obj->prevTriggerMask);
        u32 entered = obj->triggerMask & changed;
        u32 left = obj->prevTriggerMask & changed;

        if (left != 0) {
            for (it = ents; left != 0; it++) {
                if (left & 1) {
                    Trigger_OnLeave(obj, &entities[*it]);
                }
                left >>= 1;
            }
        }
        if (entered != 0) {
            s16 *q2 = ents;

            for (; entered != 0; q2++) {
                if (entered & 1) {
                    Trigger_OnEnter(obj, &entities[*q2]);
                }
                entered >>= 1;
            }
        }
        return;
    }
    /* Celdas distintas: las dos listas de volúmenes (ordenadas) se recorren a la vez; los que están en las dos
       avisan si cambió el bit. Los que solo están en una no avisan, salvo los que quedan al final de una lista cuando
       la otra se acaba: así en el original. */
    bit = 1;
    prevBit = 1;
    prevEnts = prevSet->ents;
    entsEnd = ents + (0xFF - set->invCount);
    prevEntsEnd = prevEnts + (0xFF - prevSet->invCount);
    while (1) {
        s32 ent = *ents;
        s32 prevEnt = *prevEnts;

        if (ents == entsEnd) {
            break;
        }
        if (prevEnts == prevEntsEnd) {
            break;
        }
        if (ent == prevEnt) {
            s32 isIn = (obj->triggerMask & bit) != 0;
            s32 wasIn = (obj->prevTriggerMask & prevBit) != 0;
            if (isIn != wasIn) {
                if (wasIn) {
                    Trigger_OnLeave(obj, &entities[ent]);
                } else {
                    Trigger_OnEnter(obj, &entities[ent]);
                }
            }
        }
        if (!(prevEnt < (u32) ent)) {
            ents++;
            bit <<= 1;
        }
        if (!(ent < (u32) prevEnt)) {
            prevEnts++;
            prevBit <<= 1;
        }
    }
    for (; prevEnts != prevEntsEnd; prevEnts++, prevBit <<= 1) {
        if ((obj->prevTriggerMask) & prevBit) {
            Trigger_OnLeave(obj, &entities[*prevEnts]);
        }
    }
    for (; ents != entsEnd; ents++, bit <<= 1) {
        if (obj->triggerMask & bit) {
            Trigger_OnEnter(obj, &entities[*ents]);
        }
    }
}

/* Marca `bit` en `m` si el punto está en el disparador (los do/while pesan en el reparto de registros: research BC). */
#define TRIGGER_TEST(m, bit, pos, k, e) \
    do { \
        MATCH_BLOCK_BEGIN \
            if (Trigger_Contains(pos, k, e) != 0) { \
                MATCH_BLOCK_BEGIN \
                    m |= bit; \
                MATCH_BLOCK_END; \
            } \
        MATCH_BLOCK_END; \
    } while (0)

/* Mira en qué volúmenes de su celda está el objeto y avisa de entradas y salidas (Obj_UpdateTriggers). */
void Obj_FindTriggers(Obj *obj) {
    SVECTOR sv;
    Entity *base;
    s32 k;
    EntityDef *edef;
    u32 m = 0;
    s32 idx = obj->cell;
    s32 flag = obj->flags & OBJ_PLAYER;

    setVector(&sv, obj->pos.x >> 16, obj->pos.y >> 16, obj->pos.z >> 16);
    base = ((SceneCtl *) g_pSceneObj->ctl)->entityList;
    k = 0;
    /* Los volúmenes de la celda del objeto: el jugador mira los que tienen algo para él y el resto los que avisan a
       otros objetos; un bit por volumen dentro, el del volumen i en el bit i (se pone en el bit n y baja uno por
       vuelta). */
    if (idx != 0xFFFF) {
        PropertySet *set;
        s16 *ents;
        s16 *end;
        s32 n;

        set = g_PropertySets[idx];
        n = 0xFF - set->invCount;
        ents = set->ents;
        end = ents + n;
        if (ents != end) {
            u32 bit = 1 << n;

            for (; ents != end; ents++, m >>= 1) {
                Entity *ent = &base[*ents];

                if (flag) {
                    edef = ent->def;
                    if (edef->klass != 0 && edef->onEnterPlayer == 0 && edef->onLeavePlayer == 0 && edef->onAction == 0) {
                        continue;
                    }
                } else {
                    edef = ent->def;
                    if (edef->klass == 0) {
                        continue;
                    }
                    if (edef->onEnterOther == 0 && edef->onLeaveOther == 0) {
                        continue;
                    }
                }
                TRIGGER_TEST(m, bit, &sv.vx, k, ent);
            }
        }
    }
    /* Entradas y salidas respecto al fotograma anterior. La función no devuelve nada. */
    obj->triggerMask = m;
    Obj_UpdateTriggers(obj);
    obj->prevCell = obj->cell;
    obj->prevTriggerMask = obj->triggerMask;
}

/* Obj_FindTriggers para el jugador, los soldados y los perros. */
void Obj_CheckTriggers(Obj *obj) {
    if (obj->flags & (OBJ_PLAYER | OBJ_ENEMY | OBJ_DOG)) {
        Obj_FindTriggers(obj);
    }
}

/* Manda los mensajes de la lista onAction de una entidad con guion (EntityDef.onAction). */
void Trigger_SendAction(Obj *obj, Entity *ent) {
    EntityDef *edef = ent->def;

    if (edef->klass != 0) {
        s32 *list = ((s32 *) edef->onAction);

        if (list != NULL) {
            s32 n = list[0];
            s32 *p = list + 1;

            while (n != 0) {
                n--;
                Msg_Send(*p++, NULL, ent, obj);
            }
        }
    }
}

/* Trigger_SendAction para cada volumen en el que está el objeto. */
void Obj_NotifyTriggers(Obj *obj) {
    Entity *base;
    u32 mask = obj->triggerMask;
    s32 idx = obj->cell;
    s16 *ids = g_PropertySets[idx]->ents;

    /* `ids` ya se leyó antes de mirar si el objeto está en una celda (0xFFFF): con 0xFFFF lee fuera de la tabla,
       pero no lo usa. */
    base = ((SceneCtl *) g_pSceneObj->ctl)->entityList;
    if (idx != 0xFFFF) {
        s16 *p;

        for (p = ids; mask != 0; mask >>= 1, p++) {
            if (mask & 1) {
                Trigger_SendAction(obj, &base[*p]);
            }
        }
    }
}
