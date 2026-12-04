/* Perro. */
#include "game.h"

extern s32 g_NumDogs;
extern u8 g_DogInstances;

/* OnUpdate del perro. */
void Dog_Update(Obj *obj) {
    BloodDrop *drop;
    EnemyCtl *ctl = obj->ctl;
    DustPuff *dust = ctl->dust;

    Enemy_AlertOthers(obj);
    Obj_CheckAnimTriggers(obj);
    Obj_SetVar(obj, DVAR_YAW, obj->rot.y);
    Obj_UpdateAnim(obj);
    drop = ctl->blood;
    obj->rot.y = Obj_GetVar(DVAR_YAW, obj);
    if (Obj_GetVar(DVAR_HIT_FX, obj) != 0) {
        Enemy_SpawnHitFx(obj, &obj->vars[DVAR_HIT_FX], Obj_GetVar(VAR_HIT_PART, obj), dust, drop);
    }
    ctl->dustLive = DustPuffs_Update(dust);
    ctl->bloodLive = Blood_Update(obj, drop);
}

/* OnDraw del perro. */
void Dog_Draw(Obj *obj, DrawCtx *ctx) {
    EnemyCtl *ctl = obj->ctl;
    DustPuff *dust;
    BloodDrop *drop;

    Obj_DefaultDraw(obj, ctx);
    dust = ctl->dust;
    drop = ctl->blood;
    if (obj->drawn != 0 || Obj_GetVar(VAR_HEALTH, obj) == -1) {
        if (ctl->dustLive != 0) {
            DustPuffs_Draw(dust, ctx);
        }
        if (ctl->bloodLive != 0) {
            Blood_Draw(drop, ctx);
        }
    }
}

/* OnDamage del perro: el daño por defecto (Obj_DefaultOnDamage); deja la salud en porcentaje en VAR_HEALTH (si no es
   -1, muerto), el tipo del causante en VAR_HURT_BY y la pieza golpeada en VAR_HIT_PART; un golpe cuerpo a cuerpo del
   jugador (pieza PART_HIT5) deja de golpear (PART_NORMAL) y suena SND0_MELEE. Devuelve 1. */
s32 Dog_OnDamage(Obj *obj, s32 hit, Obj *other, s32 part) {
    s32 type;
    s32 kind = other->parts[part].kind;

    Obj_DefaultOnDamage(obj, hit, other, part);
    if (Obj_GetVar(VAR_HEALTH, obj) != -1) {
        Obj_SetVar(obj, VAR_HEALTH, (obj->health * 0x64) / obj->maxHealth);
    }
    Obj_SetVar(obj, VAR_HURT_BY, other->type);
    Obj_SetVar(obj, VAR_HIT_PART, hit);
    type = other->type;
    if (type == TYPE_PLAYER && kind == PART_HIT5) {
        other->parts[part].kind = type; /* TYPE_PLAYER vale 1: PART_NORMAL, como en Enemy_OnDamage */
        Sound_Play(0, SND0_MELEE, obj, 0x20000, 0, 0x10000, 0x3333, 0, 0, 0, 0);
    }
    return 1;
}

/* OnDelete del perro. */
void Dog_OnDelete(Obj *obj) {
    RenderObj *mdl;
    AiBlock *ai;
    s32 numDogs;
    s32 numEnemies = g_NumEnemies - 1;

    g_NumEnemies = numEnemies;
    if (numEnemies < 0) {
        g_NumEnemies = 0;
    }
    numDogs = g_NumDogs - 1;
    g_NumDogs = numDogs;
    if (numDogs < 0) {
        g_NumDogs = 0;
    }
    Enemy_FreeAttachments(obj);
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
}

/* OnCollide del perro: al aterrizar se para (ST_BUMPED); contra una pared se lo pide a su animación (REQ_HIT_WALL). */
s32 Dog_OnCollide(Obj *obj, s32 hitFlags) {
    if (hitFlags & COLL_FLOOR) {
        obj->speed = 0;
        obj->state = (obj->state | ST_BUMPED);
    } else {
        obj->request = (obj->request | REQ_HIT_WALL);
    }
    return 0;
}

/* Crea un perro de la entidad `ent`, si cabe otro enemigo. */
Obj *Dog_Create(Entity *ent, ObjDef *def, s32 unused) {
    s32 renderFlags;
    s32 r;
    s16 frames;
    u16 sightRange;
    s32 health;
    EntityDefEnemy *edef;
    Obj *obj;
    AiBlock *ai;

    edef = (EntityDefEnemy *) ent->def;
    if ((g_MaxEnemies == 0) || (edef == NULL) || (g_NumEnemies >= g_MaxEnemies)) {
        return NULL;
    }
    /* Con la ayuda al apuntar, las piezas de choque más anchas (RENDER_WIDE_PARTS; lo mismo en los soldados). */
    renderFlags = RENDER_SHARE_NORMALS | RENDER_SHARE_GEOM;
    if (g_LevelParams.autoAim != 0) {
        renderFlags = RENDER_WIDE_PARTS | RENDER_SHARE_NORMALS | RENDER_SHARE_GEOM;
    }
    obj = Obj_Create(CREATE_RENDER | CREATE_PARTS, sizeof(EnemyCtl), def->id, renderFlags, 0, 0x14, 0, def);
    if (obj != NULL) {
        g_pDogObj = obj;
        ai = AiBlock_Alloc();
        obj->ai = ai;
        Obj_PlaceAtEntity(obj, ent);
        Obj_UpdateMatrix(obj);
        /* Perro: choca con el jugador y el escenario, avanza con la animación y se borra fuera de pantalla. El
           número de instancia no se incrementa: todos tienen el mismo. */
        obj->type = TYPE_DOG;
        obj->collideMask = OBJ_PLAYER | OBJ_PROP | OBJ_EXPLOSION | OBJ_SCENE | OBJ_GRENADE | OBJ_TARGET;
        obj->flags = OBJ_ACTOR | OBJ_COLLIDES | OBJ_GRAVITY | OBJ_DOG | OBJ_ANIM_MOTION | OBJ_DELETE_OFFSCREEN | OBJ_CULL_DRAW | OBJ_CULL_POSE | OBJ_HIT_COUNTED;
        obj->flags2 = OBJ2_COUNTS_KILL | OBJ2_YIELDS_SLOT | OBJ2_DISARMS;
        frames = edef->offscreenFrames;
        obj->offscreenFrames = frames;
        obj->offscreenLeft = frames;
        health = edef->health;
        obj->radius = 0x50U;
        obj->boundLocal.vy = -0x32;
        obj->maxHealth = obj->health = health << 0x10;
        obj->wallRadius = 0x50U;
        obj->instance = g_DogInstances;
        r = (obj->health * 100) / obj->maxHealth;
        obj->boundRadius = 125;
        obj->onUpdate = Dog_Update;
        obj->onDraw = Dog_Draw;
        obj->onDamage = Dog_OnDamage;
        obj->onCollide = Dog_OnCollide;
        obj->onDelete = Dog_OnDelete;
        obj->onTouch = Enemy_OnTouch;
        copyVector(&obj->goal, &edef->hdr.pos);
        obj->vars[0x1F] = edef->hdr.var5;
        /* Variables de la entidad para sus guiones y los alcances de vista (lejos, a la mitad y a un tercio; 2800 si
           la entidad da menos de 10). */
        Obj_SetVar(obj, VAR_HEALTH, r);
        Obj_SetVar(obj, 0x1C, edef->x6E);
        Obj_SetVar(obj, 0x1D, edef->x5E);
        ai->eyeJoint = 0xD;
        ai->detectRange = edef->detectRange;
        sightRange = edef->sightRange;
        ai->sightRange = sightRange;
        if ((s16) sightRange < 0xA) {
            ai->sightRange = 0xAF0U;
        }
        Obj_SetVar(obj, VAR_RANGE_FAR, ai->sightRange);
        Obj_SetVar(obj, VAR_RANGE_MID, (((u16) ai->sightRange) << 0x10) >> 0x11);
        Obj_SetVar(obj, VAR_RANGE_NEAR, (ai->sightRange / 3));
        Obj_SetVar(obj, 0x1F, edef->hdr.var5);
        ai->fovHalf = (edef->fov * 0xB);
        ai->wallSide = 0;
        ai->slowDist = 0;
        ai->wallReverse = 0;
        g_NumEnemies += 1;
        ai->radius = obj->radius;
        g_NumDogs += 1;
        ai->boundRadius = obj->boundRadius;
        ai->wallRadius = obj->wallRadius;
        ai->cruiseSpeed = 0x10000;
        ai->wallProbe[0] = ai->wallProbe[1] = ai->wallProbeBase[0] = ai->wallProbeBase[1] = 100;
    }
    return obj;
}

ASM_PAD(1);
