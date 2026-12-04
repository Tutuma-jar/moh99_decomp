/* Enemigo: actualización, daño, dibujo y creación. */
#include "game.h"

void EnemyUpdate_Stub(Obj *obj);
extern AttachmentDef g_AttachmentDefs[];
extern s32 g_EnemyAltHelmet;
extern s8 g_EnemyDeleteUnused;
extern s32 g_EnemyRangeSet;
extern u8 g_NextEnemyId;
extern s16 g_EnemyNearRange;

/* Cada fotograma avanza los accesorios del enemigo. Los que caen suenan y se quedan girando hasta su ángulo de
 * reposo. Los que siguen puestos se sueltan al morir. El arma se vuelve recogible al posarse. */
void Enemy_UpdateAttachments(Obj *obj) {
    EnemyCtl *ctl;
    AttachList *list;
    Attachment *att;
    AttachmentDef *defs;
    s32 r;
    s32 i = 0;

    ctl = obj->ctl;
    defs = g_AttachmentDefs;
    list = &ctl->parts;
    att = list->part;
    WHILE(i < list->n) {
        AttachmentDef *adef;
        s32 done;

        adef = &defs[i];
        if (att->flags & ATT_FALLING) {
            if (Attachment_Fall(att, obj->pos.y) != 0 && (r = adef->sound) != -1) {
                s32 volShift = att->bounces - 1;
                s32 snd = r;

                if (volShift < 0) {
                    volShift = 0;
                }
                if (snd >= 0) {
                    s32 bank;

                    if (adef->soundRnd != 0) {
                        snd += (rand() * adef->soundRnd) >> 15;
                    }
                    bank = adef->soundBank;
                    if (bank < 0) {
                        bank = obj->render->def->soundBank;
                    }
                    Sound_Play(bank, snd, obj, 0x10000 >> volShift, 0, 0x10000, 0x1800, 0, 0, 0, 0);
                }
            }
        } else if (att->flags & ATT_SHOWN) {
            if (Obj_GetVar(VAR_HEALTH, obj) == -1) {
                s32 model = adef->model;

                if (model != 0 && att->render.def->id != model) {
                    FreeRenderObject(&att->render, NULL, 0);
                    RenderObj_InitByType(&att->render, model, 0x156, NULL);
                }
                Handle_Set(&att->render.hOwner, 0);
                att->render.owner = NULL;
                att->flags |= ATT_SWAP_MODEL;
            }
        }
        done = 1;
        if (att->flags & ATT_ON_GROUND) {
            s32 v = att->rot.x;
            s32 tgt = adef->restRot.x;
            s32 step = 0x2240000;

            if (v < 0) {
                if (v < -0x4000000) {
                    tgt -= 0x8000000;
                }
            } else if (v > 0) {
                if (v > 0x4000000) {
                    tgt += 0x8000000;
                }
            }
            if (att->rot.x != tgt) {
                done = 0;
                if (att->rot.x > tgt) {
                    att->rot.x -= step;
                    if (att->rot.x < tgt) {
                        att->rot.x = tgt;
                    }
                } else {
                    att->rot.x += step;
                    if (att->rot.x > tgt) {
                        att->rot.x = tgt;
                    }
                }
            }
            v = att->rot.z;
            tgt = adef->restRot.z;
            if (v < 0) {
                tgt = -tgt;
            }
            if (att->rot.z != tgt) {
                done = 0;
                if (att->rot.z > tgt) {
                    att->rot.z -= step;
                    if (att->rot.z < tgt) {
                        att->rot.z = tgt;
                    }
                } else {
                    att->rot.z += step;
                    if (att->rot.z > tgt) {
                        att->rot.z = tgt;
                    }
                }
            }
            if (done) {
                att->flags &= ~ATT_ON_GROUND;
                if ((att->flags & ATT_DROP) && (((EntityDefEnemy *) obj->entity->def)->dropKind) != 0) {
                    s32 idx = Obj_GetVar(EVAR_WEAPON, obj) & 0xFF;

                    att->flags = (att->flags & ~ATT_SHOWN) | ATT_USED;
                    Pickup_Drop(obj, &att->pos, &att->rot, g_EnemyWeapons[idx].model, idx);
                }
            }
        }
        i++;
        att++;
    }
}

/* Variables 5, 6 y 7 del enemigo con sus alcances, más cortos si el jugador está agachado. */
void Enemy_SetRangeVars(Obj *obj) {
    s16 b;
    s16 c;
    s16 sightRange;
    s16 a;

    /* El alcance cercano de pie es un tercio del alcance del primer enemigo que pasa por aquí, y vale para todos los
       demás. */
    if (g_EnemyRangeSet == 0) {
        g_EnemyNearRange = obj->ai->sightRange / 3;
        g_EnemyRangeSet = 1;
    }
    sightRange = obj->ai->sightRange;
    if (((PlayerCtl *) g_pPlayerObj->ctl)->flags & PL_CROUCHED) {
        a = sightRange - (sightRange >> 2);
        b = (sightRange >> 1) - (sightRange >> 3);
        c = sightRange >> 2;
    } else {
        a = sightRange;
        b = sightRange >> 1;
        c = g_EnemyNearRange;
    }
    Obj_SetVar(obj, VAR_RANGE_FAR, a);
    Obj_SetVar(obj, VAR_RANGE_MID, b);
    Obj_SetVar(obj, VAR_RANGE_NEAR, c);
}

/* OnUpdate de un enemigo. */
void Enemy_Update(Obj *obj) {
    EnemyCtl *ctl;
    void *dust;
    void *blood;
    Obj *playerObj = g_pPlayerObj;
    s32 k = Obj_GetVar(EVAR_WEAPON, obj);

    ctl = obj->ctl;
    dust = ctl->dust;
    blood = ctl->blood;
    /* Muerto, suelta lo que llevara pegado. */
    if ((obj->health >> 16) <= 0) {
        Obj *attach;

        obj->health = 0;
        attach = inl_ObjFromHandle(obj->hAttach);
        if (inl_ObjFromHandle(obj->hAttach) != NULL && Handle_IsObject(&attach->hAttach, &obj) != 0) {
            Handle_Set(&attach->hAttach, 0);
        }
    }
    /* Distancias a las variables, disparo, accesorios, alerta a los demás, animación (el rumbo pasa por una variable
       para que el programa lo cambie) y sus efectos de impacto. */
    Enemy_SetRangeVars(obj);
    ctl->fireState = Obj_GetVar(EVAR_FIRE, obj);
    Enemy_Fire(obj, playerObj, k, &ctl->parts.part[0]);
    Obj_SetVar(obj, EVAR_FIRE, ctl->fireState);
    Enemy_UpdateAttachments(obj);
    if (Obj_GetVar(EVAR_ATTACH, obj) != 0) {
        Enemy_SetAttachments(obj, Obj_GetVar(EVAR_ATTACH, obj), g_AttachmentDefs, Obj_GetVar(EVAR_ATTACH_ARG, obj));
    }
    Enemy_AlertOthers(obj);
    Obj_CheckAnimTriggers(obj);
    Obj_SetVar(obj, EVAR_YAW, obj->rot.y);
    Obj_UpdateAnim(obj);
    obj->rot.y = Obj_GetVar(EVAR_YAW, obj);
    if (Obj_GetVar(EVAR_HIT_FX, obj) != 0) {
        Enemy_SpawnHitFx(obj, &obj->vars[EVAR_HIT_FX], Obj_GetVar(VAR_HIT_PART, obj), dust, blood);
    }
    ctl->dustLive = DustPuffs_Update(dust);
    ctl->bloodLive = Blood_Update(obj, blood);
    EnemyUpdate_Stub(obj);
}

/* Deja un modelo sin dueño. */
static inline void inl_ClearOwner(RenderObj *mdl) {
    Handle_Set(&mdl->hOwner, 0);
}

/* OnDamage de un enemigo: aplica el daño por pieza (hit) y cuenta los aciertos del nivel. Un tiro en la cabeza (que
 * quite salud, y no de otro soldado ni de un proyectil con OBJ_ACTOR, que solo dañan) mata, salvo que, la mitad de las
 * veces, salte lo que lleva en ella (accesorio 1) y sea un casco (MODEL_HELMET o MODEL_HELMET2). */
s32 Enemy_OnDamage(Obj *obj, s32 hit, Obj *other, s32 part) {
    s32 ret = 1;
    s32 kind;
    s32 health = obj->health;
    AttachList *list = &((EnemyCtl *) obj->ctl)->parts;

    /* Sus propios disparos no le dañan; otro soldado o un proyectil de otro tirador con OBJ_ACTOR (soldado, perro o
       arma giratoria), daño sin más. */
    if (IS_PROJECTILE(other) && Handle_IsObject(&((ProjectileCtl *) other->ctl)->hShooter, &obj)) {
        return 0;
    }
    if (other->type == obj->type || (IS_PROJECTILE(other) && (other->flags & OBJ_ACTOR))) {
        Obj_DefaultOnDamage(obj, hit, other, part);
        Obj_SetVar(obj, VAR_HURT_BY, other->type);
        Obj_SetVar(obj, VAR_HIT_PART, hit);
        if ((obj->flags & OBJ_DEAD) || obj->health < 0) {
            Obj_SetVar(obj, VAR_HEALTH, 0);
            obj->health = 0;
        }
        return ret;
    }
    kind = other->parts[part].kind;
    Obj_DefaultOnDamage(obj, hit, other, part);
    Obj_SetVar(obj, VAR_HURT_BY, other->type);
    Obj_SetVar(obj, VAR_HIT_PART, hit);
    if (health != obj->health) {
        s32 n;

        /* Si le quitó salud, un acierto del jugador para las estadísticas (una vez por proyectil) y por zona del
           cuerpo. */
        if (!(other->flags2 & OBJ2_HIT_COUNTED) && !(other->flags & OBJ_PLAYER) && other->shotWeapon != -1) {
            g_LevelHits++;
            other->flags2 |= OBJ2_HIT_COUNTED;
        }
        switch (hit) {
        /* Cabeza: si lleva algo en ella, la mitad de las veces sale volando; si era un casco suena a metal y
           sobrevive, si era otra cosa muere igual. Si no, muere. El golpe de una explosión cuenta como torso. */
        case 0:
            n = 1;
            if ((list->part[n].flags & ATT_SHOWN) &&
                !(list->part[n].flags & (ATT_FALLING | ATT_SWAP_MODEL | ATT_ON_GROUND | ATT_LANDED)) && RAND(100) < 50) {
                s32 snd;

                if (list->part[n].render.def->id != g_AttachmentDefs[n].model && g_AttachmentDefs[n].model != 0) {
                    FreeRenderObject(&list->part[n].render, NULL, 0);
                    RenderObj_InitByType(&list->part[n].render, g_AttachmentDefs[n].model, 0x156, NULL);
                }
                Attachment_Launch(&list->part[n], g_pPlayerObj, g_AttachmentDefs[n].speed, g_AttachmentDefs[n].velY,
                                  g_AttachmentDefs[n].life, g_AttachmentDefs[n].friction,
                                  g_AttachmentDefs[n].launchArg6, g_AttachmentDefs[n].gravity,
                                  g_AttachmentDefs[n].maxBounces, g_AttachmentDefs[n].spin, 0x40000000);
                inl_ClearOwner(&list->part[n].render);
                list->part[n].render.owner = 0;
                list->part[n].joint = 0;
                list->part[n].flags |= ATT_FALLING;
                Attachment_Fall(&list->part[n], obj->pos.y);
                if (list->part[n].render.def->id == MODEL_HELMET || list->part[n].render.def->id == MODEL_HELMET2) {
                    snd = SND0_HELMET;
                } else {
                    snd = SND0_HEADSHOT;
                    Obj_Hurt(obj, obj->health, other, -1);
                }
                if (other->type != TYPE_EXPLOSION) {
                    Sound_Play(0, snd, obj, 0x20000, 0, 0x10000, 0x1800, 0, 0, 0, 0);
                }
            } else {
                Obj_Hurt(obj, obj->health, other, -1);
            }
            if (other->type != TYPE_EXPLOSION) {
                g_LevelHitsHead++;
            } else {
                g_LevelHitsTorso++;
                g_LevelHitsPart7++;
            }
            break;
        case 3:
            g_LevelHitsTorso++;
            g_LevelHitsPart3++;
            break;
        case 4:
            g_LevelHitsTorso++;
            g_LevelHitsPart4++;
            break;
        case 5:
            g_LevelHitsArms++;
            g_LevelHitsPart5++;
            break;
        case 6:
            g_LevelHitsArms++;
            g_LevelHitsPart6++;
            break;
        case 1:
            if (other->type != TYPE_EXPLOSION) {
                g_LevelHitsArms++;
                g_LevelHitsPart1++;
            } else {
                g_LevelHitsTorso++;
                g_LevelHitsPart7++;
            }
            break;
        case 2:
            if (other->type != TYPE_EXPLOSION) {
                g_LevelHitsArms++;
                g_LevelHitsPart2++;
            } else {
                g_LevelHitsTorso++;
                g_LevelHitsPart7++;
            }
            break;
        case 7:
            g_LevelHitsTorso++;
            g_LevelHitsPart7++;
            break;
        case 8:
            g_LevelHitsTorso++;
            g_LevelHitsPart8++;
            break;
        case 9:
            g_LevelHitsLegs++;
            g_LevelHitsPart9++;
            break;
        case 10:
            g_LevelHitsLegs++;
            g_LevelHitsPart10++;
            break;
        case 11:
            g_LevelHitsLegs++;
            g_LevelHitsPart11++;
            break;
        case 12:
            g_LevelHitsLegs++;
            g_LevelHitsPart12++;
            break;
        case 13:
            g_LevelHitsLegs++;
            g_LevelHitsPart13++;
            break;
        case 14:
            g_LevelHitsLegs++;
            g_LevelHitsPart14++;
            break;
        case 15:
            g_LevelHitsLegs++;
            g_LevelHitsPart15++;
            break;
        case 16:
            g_LevelHitsLegs++;
            g_LevelHitsPart16++;
            break;
        }
        if (other->type == TYPE_PLAYER && kind == PART_HIT5) {
            other->parts[part].kind = PART_NORMAL;
            Sound_Play(0, SND0_MELEE, obj, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
        }
    }
    /* Salud en porcentaje para el guion; por debajo del 10 % muere. */
    if (Obj_GetVar(VAR_HEALTH, obj) != -1) {
        if ((obj->flags & OBJ_DEAD) || obj->health <= 0) {
            Obj_SetVar(obj, VAR_HEALTH, 0);
            obj->health = 0;
            obj->flags |= OBJ_DEAD;
        } else {
            Obj_SetVar(obj, VAR_HEALTH, obj->health * 100 / obj->maxHealth);
            if (!(obj->flags & OBJ_DEAD) && Obj_GetVar(VAR_HEALTH, obj) < 10) {
                Obj_Hurt(obj, obj->health, other, -1);
            }
        }
    }
    if (IS_PROJECTILE(other) && !(other->flags & OBJ_ACTOR)) {
        Msg_SendMessageDirectly(obj, 0, MSG_HURT);
    }
    return ret;
}

/* onDraw de un enemigo: modelo, accesorios (arma, casco…), polvo y sangre de los impactos y fogonazo. */
void Enemy_Draw(Obj *obj, DrawCtx *ctx) {
    EnemyCtl *p;
    EnemyCtl *ctl;
    AttachList *list;
    DustPuff *dust;
    BloodDrop *blood;

    p = obj->ctl;
    obj->drawn = 0;
    list = &p->parts;
    dust = p->dust;
    blood = p->blood;
    ctl = p;
    /* Vivo (la variable de salud no es -1): primera pasada de la piel (ZMAX_TWO_PASS: a su tabla propia) y la
       posición de los tres accesorios que aún lleva puestos. */
    if (Obj_GetVar(VAR_HEALTH, obj) != -1) {
        obj->render->zMax |= ZMAX_TWO_PASS;
        Obj_DefaultDraw(obj, ctx);
        if ((list->part[0].flags & (ATT_SHOWN | ATT_FALLING | ATT_USED | ATT_LANDED)) == ATT_SHOWN) {
            Enemy_PlaceAttachment(obj, &ctl->parts.part[0], list->part[0].joint);
        }
        if ((list->part[1].flags & (ATT_SHOWN | ATT_FALLING | ATT_USED | ATT_LANDED)) == ATT_SHOWN) {
            Enemy_PlaceAttachment(obj, &ctl->parts.part[1], list->part[1].joint);
        }
        if ((list->part[2].flags & (ATT_SHOWN | ATT_FALLING | ATT_USED | ATT_LANDED)) == ATT_SHOWN) {
            Enemy_PlaceAttachment(obj, &ctl->parts.part[2], list->part[2].joint);
        }
    }
    /* Si se ve (o ya es un cadáver), los accesorios, la piel en dos pasadas (más cerca en un punto de la escena), el
       polvo y la sangre si quedan, y el fogonazo. */
    if (obj->drawn != 0 || Obj_GetVar(VAR_HEALTH, obj) == -1) {
        Attachments_Draw(&((EnemyCtl *) obj->ctl)->parts, ctx);
        if (obj->drawn != 0) {
            if (obj->flags2 & OBJ2_AT_POINT) {
                RenderObj_DrawSkinnedTwoPass(obj->render, ((s32) ctx->ot), ctx->bufIdx, -0x40);
            } else {
                RenderObj_DrawSkinnedTwoPass(obj->render, ((s32) ctx->ot), ctx->bufIdx, 0);
            }
        }
        if (ctl->dustLive != 0) {
            DustPuffs_Draw(dust, ctx);
        }
        if (ctl->bloodLive != 0) {
            Blood_Draw(blood, ctx);
        }
        Flash_Draw(&ctl->flash, ctx);
    }
}

/* OnCollide de un enemigo: al aterrizar se para (ST_BUMPED); contra una pared se lo pide a su animación (REQ_HIT_WALL). */
s32 Enemy_OnCollide(Obj *obj, s32 hitFlags) {
    if (hitFlags & COLL_FLOOR) {
        obj->speed = 0;
        obj->state = (obj->state | ST_BUMPED);
    } else {
        obj->request = (obj->request | REQ_HIT_WALL);
    }
    return 0;
}

/* OnDelete de un enemigo. Suelta sus modelos y su sitio en la reserva. */
void Enemy_OnDelete(Obj *obj) {
    RenderObj *mdl;
    Obj *other;
    Obj *obj2;
    AiBlock *ai;
    s32 *hAttach2;
    s32 numEnemies = g_NumEnemies - 1;

    g_NumEnemies = numEnemies;
    if (numEnemies < 0) {
        g_NumEnemies = 0;
    }
    obj2 = inl_ObjFromHandle(obj->hAttach);
    other = inl_ObjFromHandle(obj->hAttach);
    hAttach2 = &obj2->hAttach;
    if ((other != NULL) && (Handle_IsObject(hAttach2, &obj) != 0)) {
        Handle_Set(hAttach2, 0);
    }
    Enemy_FreeAttachments(obj);
    if (obj->flags & OBJ_DEAD) {
        obj->entity->flags |= ENT_DEAD;
    }
    mdl = obj->render;
    if (mdl != NULL) {
        FreeRenderObject(mdl, obj, 2);
    }
    UnregisterObjectMessages(obj, 0);
    ai = obj->ai;
    if (ai != 0) {
        free(ai);
    }
    EnemyObjPool_Release(obj, 2);
    g_EnemyDeleteUnused = 0;
}

/* Vacía. Enemy_Update la llama al final con el objeto. */
void EnemyUpdate_Stub(Obj *obj) {
}

/* Crea el enemigo de una entidad con su modelo, su bloque de IA y sus accesorios. */
Obj *Enemy_Create(Entity *spawn, ObjDef *def) {
    EntityDefEnemy *edef = (EntityDefEnemy *) spawn->def;
    Obj *o;
    s32 key[4] = {-1, -1, -1, 0};
    s32 flags;
    u8 slot;

    /* Sin hueco (máximo de enemigos o reservas de mallas agotadas) no se crea; con apuntado automático, piezas de
       choque más anchas. */
    if (g_MaxEnemies > 0) {
        if (edef == NULL || g_NumEnemies >= g_MaxEnemies) {
            return NULL;
        }
    }
    if (g_EnemyPoolsUsed >= 4) {
        return NULL;
    }
    if (g_MaxEnemies == 0) {
        return NULL;
    }
    flags = RENDER_TWO_PASS | RENDER_SHARE_NORMALS | RENDER_SHARE_GEOM;
    if (g_LevelParams.autoAim != 0) {
        flags = RENDER_WIDE_PARTS | RENDER_TWO_PASS | RENDER_SHARE_NORMALS | RENDER_SHARE_GEOM;
    }
    o = Obj_Create(CREATE_RENDER | CREATE_PARTS, sizeof(EnemyCtl), def->id, flags, 0, 0x28, 0, def);
    if (o != NULL) {
        EnemyCtl *ctl;
        AiBlock *ai;
        AiBlock *p;
        AttachList *list;
        u32 *tags;
        s32 mode;

        Obj_SetVar(o, VAR_BITS + 1, 0);
        /* Modelos de la entidad: arma (key[0]), accesorio de la cabeza (key[1]) y, con un cuarto, granada. */
        tags = edef->objDefs;
        if (tags[0] >= 2) {
            key[0] = tags[2];
            tags = edef->objDefs;
            if (tags[0] >= 3 && tags[3] != 0x4CBF0BA5) {
                key[1] = tags[3];
            }
            if (*edef->objDefs >= 4) {
                key[2] = MODEL_GERMAN_GRENADE;
                Obj_SetVar(o, VAR_BITS + 1, 1);
            }
        }
        mode = 0x20;
        if (key[1] != -1) {
            mode = 1;
        }
        for (slot = 0; slot < 4; slot++) {
            if (g_EnemyWeapons[slot].model == key[0]) {
                break;
            }
        }
        ctl = o->ctl;
        ai = AiBlock_Alloc();
        o->ai = ai;
        /* `o` no es NULL aquí: un bloque de IA que falte no se detecta (así en el original). */
        if (ai == NULL && o == NULL) {
            goto fail;
        }

        /* Objeto: clase, máscaras de choque, salud, radios y manejadores. */
        o->type = TYPE_SOLDIER;
        o->collideMask = OBJ_PLAYER | OBJ_PROP | OBJ_EXPLOSION | OBJ_SCENE | OBJ_GRENADE | OBJ_TARGET;
        o->flags = OBJ_ACTOR | OBJ_COLLIDES | OBJ_ENEMY | OBJ_GRAVITY | OBJ_ANIM_MOTION | OBJ_DELETE_OFFSCREEN | OBJ_CULL_DRAW | OBJ_CULL_POSE | OBJ_HIT_COUNTED;
        o->flags2 = OBJ2_COUNTS_KILL | OBJ2_YIELDS_SLOT | OBJ2_DISARMS;

        o->offscreenLeft = o->offscreenFrames = edef->offscreenFrames;
        o->maxHealth = o->health = edef->health << 16;
        o->radius = 0x3C;
        o->boundLocal.vy = -0x78;
        o->boundRadius = 0x96;
        o->wallRadius = 0x3C;
        o->instance = g_NextEnemyId++;
        /* p y ai: el mismo bloque */
        p = ai;
        ctl->parts.n = 0;
        Handle_Set(&o->hAttach, 0);

        o->boundJoint = 0;
        /* Variables del guion de animación sacadas de la entidad (arma, salud, puntería, alcances). */
        Obj_SetVar(o, EVAR_WEAPON, slot);
        Obj_SetVar(o, VAR_HEALTH, o->health * 100 / o->maxHealth);
        Obj_SetVar(o, 0x22, edef->x6E);
        Obj_SetVar(o, 0x23, 0);
        Obj_SetVar(o, 0x10, edef->x5E);
        switch (edef->x5C) {
        case 0:
            Obj_SetVar(o, 0x24, 0xA);
            break;
        case 1:
            Obj_SetVar(o, 0x24, 0x14);
            break;
        case 2:
            Obj_SetVar(o, 0x24, 0x3E8);
            break;
        default:
            Obj_SetVar(o, 0x24, 0x64);
            break;
        }
        switch (edef->aimSkill) {
        case 0:
            Obj_SetVar(o, EVAR_AIM, 0x21);
            break;
        case 2:
            Obj_SetVar(o, EVAR_AIM, 0x64);
            break;
        case 1:
            Obj_SetVar(o, EVAR_AIM, 0x43);
            break;
        default:
            Obj_SetVar(o, EVAR_AIM, 0x43);
            break;
        }
        o->onUpdate = Enemy_Update;
        o->onDraw = Enemy_Draw;
        o->onDamage = Enemy_OnDamage;
        o->onCollide = Enemy_OnCollide;
        o->onDelete = Enemy_OnDelete;
        o->onTouch = Enemy_OnTouch;
        /* Bloque de IA: vista, puntería, campo de visión y sondas de pared. */
        p->eyeJoint = 0xD;
        p->detectRange = edef->detectRange;
        p->sightRange = edef->sightRange;
        if (p->sightRange < 0xA) {
            p->sightRange = 0xAF0;
        }
        Obj_SetVar(o, VAR_RANGE_FAR, p->sightRange);
        Obj_SetVar(o, VAR_RANGE_MID, p->sightRange >> 1);
        Obj_SetVar(o, VAR_RANGE_NEAR, (p->sightRange / 3));
        Obj_SetVar(o, 0x26, edef->x65);
        if (edef->x66 == 0x1E) {
            Obj_SetVar(o, 0xB, 1);
        } else {
            Obj_SetVar(o, 0xB, edef->x66);
        }
        p->aimSpread = edef->spread;
        p->fovHalf = edef->fov * 0xB;
        p->heldPoint = -1;
        p->pathStep = 1;
        p->pathMode = 2;
        p->wallSide = 0;
        p->slowDist = 0;
        p->wallReverse = 0;
        p->radius = o->radius;
        p->boundRadius = o->boundRadius;
        p->wallRadius = o->wallRadius;
        p->cruiseSpeed = 0x10000;
        p->wallProbe[0] = p->wallProbeBase[0] = 100;
        p->wallProbe[1] = p->wallProbeBase[1] = 100;
        list = &ctl->parts;
        /* Accesorios: arma en la mano (articulación 0x15, desplazada según el arma), cabeza (0xD) y granada (0x11);
           fogonazo en la boca. */
        Enemy_InitAttachments(o, key);
        ctl->fireState = EFIRE_NONE;
        ctl->fireStatePrev = 0;
        ctl->shotWait = 0;
        ctl->pauseLeft = 0;
        list->part[0].flags = ATT_SHOWN | ATT_DROP;
        list->part[0].joint = 0x15;
        switch (slot) {
        case 0:
            setVector(&list->part[0].offset, 0xF, 0, 0xF);
            break;
        case 2:
            setVector(&list->part[0].offset, 0, 0, 0x32);
            break;
        case 1:
        case 3:
            setVector(&list->part[0].offset, 5, 0, 0x19);
            break;
        }
        list->part[1].joint = 0xD;
        list->part[1].offset.vx = -7;
        list->part[1].offset.vy = 1;
        list->part[1].flags = mode;
        list->part[1].offset.vz = 0x24;
        if (key[1] == MODEL_HELMET) {
            g_EnemyAltHelmet = MODEL_HELMET2;
        } else {
            g_EnemyAltHelmet = 0;
        }
        list->part[2].joint = 0x11;
        Flash_Init(&ctl->flash, o, &list->part[0], (u16) g_EnemyWeapons[slot].barrelTip, NULL);
        g_NumEnemies++;
    } else {
        fail:
        o = NULL;
    }
    return o;
}

/* Pide por Obj.request 0x8000 que el enemigo atienda su nuevo destino. */
void Enemy_OnGoalSet(Obj *obj) {
    obj->request = (obj->request | 0x8000);
}

RODATA_PAD(1);
