/* Prototipos de las funciones que se usan en más de un módulo, agrupados por el módulo que las define. */

/* SLUS y SDK */
void ApplyMatrixLV(void *, void *, VECTOR *);
s32 ClearImage(s16 *, u8, u8, u8);
s32 ClearOTagR(s32, s32);
s32 DrawOTag(u32 *);
s32 DsFlush();
s32 DsReadCallback();
s16 GetClut(s32, s32);
s16 GetTPage(s32, s32, s32, s32);
void MulMatrix2(void *, MATRIX *);
void PutDispEnv();
s32 PutDrawEnv(void *);
MATRIX *RotMatrix(SVECTOR *, MATRIX *);
void RotMatrixY(s32, MATRIX *);
void RotMatrixYXZ(SVECTOR *, MATRIX *);
void RotMatrixZ(s32, MATRIX *);
long RotTrans(SVECTOR *, VECTOR *, void *);
void ScaleMatrix(MATRIX *, VECTOR *);
void SetDrawMode();
s32 SetFogNear(s16, s32);
s32 SetGeomScreen(s32);
void SetLineF2(void *);
s32 SetPolyFT4(void *);
s32 SetSemiTrans(void *, s32);
s32 SetSp(s32);
void SetSprt();
s32 SpuGetVoiceVolume(s32, s16 *, s16 *);
s32 SpuIsTransferCompleted(s32);
s32 SpuSetIRQCallback(void (*f)(void));
s32 SpuSetKey(s32, s32);
s32 SpuSetTransferStartAddr(s32);
s32 SpuSetVoiceADSRAttr(s32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 SpuSetVoicePitch(s32, s32);
s32 SpuSetVoiceStartAddr();
s32 SpuSetVoiceVolume(s32, s16, s16);
s32 SpuWrite(void *, s32);
s32 SquareRoot0(s32);
s32 SquareRoot12(s32);
void TransMatrix(MATRIX *, VECTOR *);
void TransposeMatrix(MATRIX *, MATRIX *);
s32 VSyncCallback(void (*f)(void));
void VectorNormal(VECTOR *, VECTOR *);
void VectorNormalSS(void *, SVECTOR *);
int abs(int);
s32 free(void *);
void *memcpy(void *, void *, s32);
void *memset(void *, s32, u32);
s32 printf();
s32 rand(void);
s32 ratan2(s32, s32);
s32 rcos(s32);
s32 rsin(s32);
s32 sprintf();
s32 strcmp(const char *, const char *);
char *strcpy(char *, const char *);

/* collide.c */
s16 Coll_WorldFloorAt(VECTOR *pos, s32 *outCell, s32 onScratch, SVECTOR *outNormal, s32 flatOnly, s32 below);
s32 World_TraceLine(void *end, VECTOR *start, SVECTOR *outNrm, SVECTOR *outHit, s32 *outDist, TraceHit *outInfo,
                    s32 mask);
s32 Zone_Register(ZoneFile *file, s32 slot);

/* anim.c */
void Obj_ApplyAnimMotion(Obj *obj);
s32 Obj_SetAnim(Obj *obj, s32 anim, s32 force, s32 slot);
s32 ObjDef_RelocAnims(ObjDef *def);
s16 Obj_AngleTo(Obj *obj, Obj *target);
void Obj_UpdateAnim(Obj *obj);
s32 Obj_CheckAnimTriggers(Obj *obj);
void Ai_Step(Obj *obj);
s32 Ai_FindScenePoint(Obj *obj, s32 maxd, s32 skip, s32 mask, s32 unused);

/* sound.c */
void Sound_Init(void);
void Sound_StopAll(void);
void Sound_Update(void);
s32 Sound_LoadBank(void *vabv, s16 k);
s32 Sound_Play(s16 bank, s32 snd, Obj *src, s32 vol, s32 volRand, s32 pitch, s32 pitchRand, u8 fadeN, u8 loop, s32 range,
               s32 flags);
s32 PlaySfx0(s16 bank, s32 snd, Obj *src, s32 vol, s32 volRand, s32 pitch, s32 pitchRand, u8 fadeN, u8 loop, s32 range,
        s32 flags);
void Sound_FadeOutObj(Obj *obj, s32 frames);
void Sound_DetachObj(Obj *obj);
void Sound_StopVoice(s32 voice);
s32 SoundQueue_Push(s32 delay, s32 bank, s32 snd, s32 obj, s32 volume, s32 volRand, s32 pitch, s32 pitchRand, s32 fadeN,
                    s32 loop, s32 range, s32 flags);
void SoundQueue_Update(void);
void Sound_Free(void);

/* projectile.c */
void Explosion_PlaySound(Obj *obj);
void Player_AddAmmo(Obj *obj, s32 slot, s32 count);
void Vec_AnglesTo(VECTOR *from, VECTOR *to, Vec3 *out, s32 height);
void Weapon_GetBarrelPoints(Obj *obj, Vec3 *out, s32 rear, s32 tip, Attachment *part, SVECTOR *rearOff,
                            SVECTOR *tipOff, SVECTOR *pRear, SVECTOR *pTip);
Obj *Grenade_Create(Obj *obj, s32 modelHash, s32 rear, s32 tip, s32 fuse, s32 speed, SVECTOR *target, SVECTOR *rearOff,
                    SVECTOR *tipOff);
Obj *Bullet_Create(Obj *obj, s32 rear, s32 tip, SVECTOR *target, Attachment *part, SVECTOR *rearOff, SVECTOR *tipOff,
                   s32 damage, s32 spreadBits, s32 alt, s32 type, s32 flags, s32 flags2, s32 collideMask);
Obj *Rocket_Create(Obj *obj, s32 rear, s32 tip, SVECTOR *target, SVECTOR *rearOff, SVECTOR *tipOff, s32 alt, s32 type,
                   s32 flags, s32 flags2, s32 collideMask);
Obj *Pellet_Create(Obj *obj, s32 rear, s32 tip, SVECTOR *target, Attachment *part, SVECTOR *rearOff, SVECTOR *tipOff,
                   s32 alt, s32 type, s32 flags, s32 flags2, s32 collideMask);
s32 Player_Reload();
void Player_SetHudIcon(Obj *obj);
void Player_UpdateAmmoText();
void Player_InitHud(s32 pl);
void Weapons_SetAmmoText(void);

/* spin_prop.c */
Obj *AnimSpinProp_Create(Entity *ent, ObjDef *def);

/* camera.c */
void Camera_Shake(Obj *obj, s16 shakeAmp, s16 shakeFrames);
void Camera_ResetOffsets(CameraCtl *cam);
s32 Obj_Touches(Obj *obj, Obj *other);
s32 Obj_StopOnHit(Obj *obj, s32 hitFlags);
void Camera_Init(Obj *obj);
Obj *Camera_Create(void);
void Camera_SetTarget(Obj *obj, Obj *target, s32 *look);
void Camera_UpdateView(Obj *obj);

/* cd.c */
void CdStream_OnRead(void);
void CdStream_Init(void);
s32 LevelEntry_Stub(void);
void *FileList_Add(char *name);
void FileList_Free(void);
void CdStream_Refill(s32 slot, s32 sectors);
void *CdStream_Open(char *name, s32 slot, s32 sectors, u8 *buf);
void Cd_WaitRead(void);
void *Cd_LoadFileRetry(char *name, s32 *size_out, void *buf);
void *CdLoadFileBestFit(char *name, s32 *part);
#ifndef LEVEL2P
void Level_ReadOptions(void);
#else
void Level_ReadOptions(void);
#endif

/* obj_collide.c */
void Obj_ClearPartsTouched(Obj *obj);
void Obj_SetBoxFromPoints(Obj *obj, SVECTOR *av, SVECTOR *bv, s32 pad);
void Obj_Hurt(Obj *obj, s32 damage, Obj *other, s32 unused);
s32 Obj_TraceLine(SVECTOR *p0, SVECTOR *p1, Obj *obj, s32 *dist, SVECTOR *out, SVECTOR *nrm, s32 *outflags);
s32 Obj_TraceMove(Obj *obj, Obj *other, s32 *dist, SVECTOR *out, SVECTOR *normal, s32 *outFlags);
s32 Obj_Collide(Obj *obj, Obj *other, SVECTOR *outn, s32 force);
s32 Obj_FacesAlong(Obj *obj, SVECTOR *from, SVECTOR *to);
s32 Obj_DefaultOnDamage(Obj *obj, s32 hit, Obj *src, s32 part);
void Obj_SetPartKinds(Obj *obj, s32 zoneMask, s32 kind, s32 newRadius, s32 damage);
s32 Obj_RayParts(VECTOR *pos, SVECTOR *dir, s32 maxSq, Obj *obj, s32 *out);
s32 Obj_RayPartsFromPrev(Obj *obj, SVECTOR *dir, s32 maxSq, Obj *other, s32 *out);
s32 Obj_PartsTouch(Obj *obj, s32 *out1, Obj *other, s32 *out2);
s32 Obj_BoundsTouch(Obj *obj, Obj *other);
s32 Obj_TraceSphere(VECTOR *pos, Obj *obj, SVECTOR *dir, s32 *dist);
s32 Obj_TraceFromPrev(Obj *obj, Obj *other, SVECTOR *dir, s32 *dist);
void Obj_CalcPartsBox(Obj *obj);
#ifndef LEVEL2P
void Obj_UpdateBounds(Obj *obj);
#else
s32 Obj_UpdateBounds(Obj *obj);
#endif
void Obj_TrackBounds(Obj *obj);

/* pad.c */
s32 PadButtonsPressed(s32 pad, u32 mask, s32 edge, s32 none);
s32 PadHistoryPressed(u16 n, s32 pad, u32 mask, s32 edge, s32 none);
void PadSetVibration(s32 pad, u8 small, s32 big, s32 time, s32 bits);
void PadRead(void);
void PadInit(void);
void PadStop(void);
void PadUpdate(void);

/* decal.c */
s32 Decal_Add(SVECTOR *pos);

/* panel.c */
s32 Panel_Create(s32 x, s32 y, s32 w, s32 h, s32 border, s32 r, s32 g, s32 b, s32 count, u8 abr, s32 viewMask);
void Panel_DrawAll(DrawCtx *ctx, s32 view);
void Panel_Free(s32 id);

/* fade.c */
Obj *ScreenFade_Find(void);
Obj *ScreenFade_Create(s32 flags, s32 delay, s32 steps, s32 hold, u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1, RECT *rect);
s32 ScreenFlash_Create(s32 flags, s32 delay, s32 frames, s32 hold, u8 r0, u8 g0, u8 b0, u8 r1, u8 g1, u8 b1);

/* display.c */
void InitDisplay(DrawCtx *ctx, s32 w, s32 h, s32 proj);
void DrawFrame(void);

/* enemy_attach.c */
s32 Obj_DistXZ(Obj *obj, Obj *other);
void Attachment_Place(Obj *obj, RenderObj *mdl, Attachment *att, s32 idx);
void Enemy_FreeAttachments(Obj *obj);
s32 Enemy_InitAttachments(Obj *obj, s32 *list);
void Enemy_PlaceAttachment(Obj *obj, Attachment *att, s32 idx);
s32 Attachment_Fall(Attachment *att, s32 floor);
void Attachment_Launch(Attachment *att, Obj *obj, s32 speed, s32 velY, s32 life, s32 friction, s32 unused, s32 gravity,
                       s32 maxBounces, s32 spinRange, s32 flags);
void Enemy_Fire(Obj *obj, Obj *tgt, u8 weaponIdx, Attachment *part);
void Enemy_SpawnHitFx(Obj *obj, s32 *type, s32 idx, DustPuff *dust, BloodDrop *blood);
void Enemy_SetAttachments(Obj *obj, s32 cmd, AttachmentDef *adefs, s32 joint);
s32 Enemy_OnTouch(Obj *obj, Obj *other);
void Enemy_AlertOthers(Obj *obj);
void Alarm_Reset(void);
void Enemy_AlertStep(void);

/* event.c */
void Entity_SpawnOnce(Entity *ent, s32 unused);
void Script_DeleteObj(Obj *obj);
void Level_SetState(s32 what, s32 val);
void SpawnEffect(Obj *obj, Entity *ent, s32 kind);
s32 ScriptSound_Play(Obj *obj, Entity *unused, s32 mode, s32 bank, s32 snd, s32 pitch, s32 pitchRand, s32 vol,
                     s32 volRand);
void ScriptSound_Stop(s32 voice);
void ShowScriptText(Entity *unused, Obj *obj, s32 textIdx);
s32 Entity_HasTag(Obj *obj, Entity *ent, s32 filterArg);
s32 Entity_ShareTag(Obj *obj, Entity *ent, Obj *other, Entity *ent2, s32 filterArg);
s32 RunQuery(s32 obj, s32 arg, s32 query);
void Objective_Add(s32 id, s32 k);
void Objective_Remove(s32 id);
void Objective_Complete(s32 id);
void ScriptTexAnim_Step(s32 id);
void ScriptTexAnim_SetFrame(s32 id, s32 frame);
s32 Objective_IsDone(s32 id);
void Obj_SetGoal(Obj *obj, Entity *ent, Obj *other);

/* scene.c */
void Prim_SelectBuffer(s32 bufIdx);
void *Prim_Begin(s32 unused, void *limit);
void Prim_End(void *prim);
void Compartments_LoadInitial(void);
Obj *Scene_Create(void);
void CompStream_Reset(void);
void CompStream_SetZone(EntityDef *edef);
void CompStream_Step(void);

/* tex_anim.c */
void TexAnim_ResetAll(void);
void TexAnim_Register(void *defs, s32 count, s32 zone);
void TexAnim_Step(u32 id);
void TexAnim_SetFrame(s32 id, s32 frame);

/* dog.c */
Obj *Dog_Create(Entity *ent, ObjDef *def, s32 unused);

/* enemy.c */
Obj *Enemy_Create(Entity *spawn, ObjDef *def);
void Enemy_OnGoalSet(Obj *obj);

/* ai_sight.c */
s32 Obj_QuadrantOf(Obj *obj, SVECTOR *vec, s32 *outYaw);
s32 Ai_HasLineOfSight(Obj *obj, Obj *other, s32 lim);
s16 Angle_Wrap(s16 a);
s32 Vec_ApproxLen(SVECTOR *vec);
s32 Ai_InPlayerSights(Obj *obj);
s32 Ai_SetScenePoint(Obj *obj, AiBlock *ai, s32 idx);
Obj *Obj_FindNearestOfType(Obj *obj, s32 type);
Obj *Obj_FindNearest(Obj *obj, s32 flagMask, s32 flag2Mask);
s32 Obj_ProbeMove(Obj *obj, s32 dirs, s32 dist);
s32 Path_FindByKey(s32 key);
s32 Path_NearestPoint(Obj *obj, s32 path);

/* anim_cmd.c */
s32 Ai_CanSee(Obj *obj, Obj *target, s32 var, s16 range, s32 others, s32 set);

/* anim_cmd.c */
void Obj_SetVar(Obj *obj, s32 idx, s32 val);
s32 Obj_GetVar(s32 idx, Obj *obj);
void Obj_ClearVars(Obj *obj);
s32 Anim_Exec(AnimOp **pc, Obj *obj, AnimChan *chan, PoseSel *sel, s32 dry, s32 chanIdx);

/* prop.c */
Obj *Prop_Create(Entity *ent, ObjDef *def);
Obj *FixedGun_Create(Entity *ent, ObjDef *def);
Obj *AnimProp_Create(Entity *ent, ObjDef *def);

/* prop.c */
Obj *SolidProp_Create(Entity *ent, ObjDef *def);
Obj *BoxProp_Create(Entity *ent, ObjDef *def);
Obj *Alarm_Create(s32 snd, s8 bank, s32 interval, s32 jitter, s32 vol, s32 volRand, s32 pitch, s32 pitchRand,
                  s32 point);
void Alarm_Start(s32 pointId);

/* text.c */
void Text_Clear(void);
s32 Text_Add(char *src, s32 x, s32 y, s32 r, s32 g, s32 b, s32 f, s32 c, s32 id, s32 mask, u8 *out);
#ifndef LEVEL2P
s32 Text_AddFading(char *src, s32 x, s32 y, u8 r, u8 g, u8 b, u8 semi, s32 frames, u8 tag, s32 mask, s32 fadeTime,
                   s32 fadeSteps, u8 stepR, u8 stepG, u8 stepB, u8 *out);
#else
s32 Text_AddFading();
#endif
void Text_RemoveById(s32 id);
void Text_Update(void);
s32 Text_Draw(u32 *ot, s32 db, s32 bit);

/* floor.c */
s16 Obj_FloorHeight(Obj *obj, void *outNormal);

/* radar.c */
void Radar_InitRing(s32 idx);
void Radar_Draw(Obj *obj);

/* hit_indicator.c */
void HealthRing_Init(s32 unused);
void HitIndicator_Draw(Obj *obj);
void HitIndicator_Show(Obj *obj, Obj *other);

/* builtin.c */
void Level_InitHud(void);
void NewLife_Stub(void);
void LevelFree_Stub(void);
Obj *SpawnBuiltin(s32 type, Entity *ent);
Obj *SpawnByType(Entity *ent, ObjDef *def);
void PendingEntity_Set(Entity *ent);

/* main_loop.c */
void PauseSprites_Link(void);
void Level_ShowEndScreen(s32 mode);
void Match_ShowResults();

/* script.c */
s32 MsgSys_Init(void);
void MsgSys_Shutdown(void);
void Msg_Send(s32 id, Obj *obj, Entity *ent, Obj *other);
s32 MsgSys_ProcessNextMessage(void);
s32 MsgSys_ProcessPendingMessages(void);
void Msg_SendMessageDirectly(Obj *obj, Entity *ent, s32 msg);
void Msg_Initialize(Obj *obj, Entity *ent);
void UnregisterObjectMessages(Obj *obj, Entity *trig);

/* objects.c */
void SimpleObjectDeleteHandler(Obj *obj);
void ObjectDeleteHandler(Obj *obj);
void Obj_TickOffscreen(Obj *obj);
void Obj_DefaultDraw(Obj *obj, DrawCtx *ctx);
void Obj_UpdateMatrix(Obj *obj);
void Player_UpdateBodyMatrix(Obj *obj);
ObjDef *ObjDef_Get(s32 idx);
s32 ObjDef_Find(s32 id);
s32 InitRenderObject(RenderObj *inst, ObjDef *def, s32 flags, Obj *obj);
s32 RenderObj_InitByType(RenderObj *mdl, s32 id, s32 flags, Obj *obj);
void FreeRenderObject(RenderObj *mdl, Obj *obj, s32 frames);
Obj *Obj_Create(s32 createFlags, s32 ctlSize, s32 model, s32 renderFlags, s32 numParts, s32 numTriggers, s32 numPlanes,
                ObjDef *objDef);
void ObjList_InsertAfterCamera(Obj *obj);
void ObjList_Append(Obj *obj);
void FrameEnd_Stub(void);
void Obj_Delete(Obj *obj);
void Obj_UpdateAll(Obj *obj);
#ifndef LEVEL2P
void Obj_CollideAll(Obj *list);
#else
void Obj_CollideAll(Obj *head);
#endif
void Obj_DrawAll(DrawCtx *ctx, Obj *obj);
void Obj_SetPos(Obj *obj, s32 x, s32 y, s32 z);
s32 Attachment_Draw(Attachment *att, DrawCtx *ctx);
void Attachments_Draw(AttachList *list, DrawCtx *ctx);
void Obj_ApplyLights(Obj *obj);
Obj *SpawnEntityByType(s32 type, Entity *ent);
Obj *Obj_FindByType(s32 type, s8 id);
AiBlock *AiBlock_Alloc(void);
s32 Vec_ApproxDistXZ(Vec3 *vec, Vec3 *vec2);
s32 Obj_ApproxDistXZ(Obj *obj, Obj *other);
Obj *Entity_SpawnPosed(ObjDef *def, Entity *ent);
void Obj_OnGoalSet(Obj *obj, Entity *goal);
s32 SetPushDir(s32 dir); /* solo LEVEL2P */
s32 Handle_IsObject(s32 *h, Obj **pObj);
Obj *Handle_Set(s32 *h, Obj *obj);
s32 Handle_IsStale(s32 *h);
void Handle_DeleteMarked();

/* particles.c */
void Flash_Trigger(Flash *flash);
void Flash_Init(Flash *flash, Obj *obj, Attachment *att, s32 point, u8 *offset);
void Flash_Draw(Flash *flash, DrawCtx *ctx);
s32 Sprite_Draw(Vec3 *pos, s32 sx, s32 ang, u8 *col, SpriteDesc *spr, DrawCtx *ctx, POLY_FT4 *prim, u8 delay, s32 zb,
                s32 sy, s32 centered);
void Smoke_Init(SmokeEmitter *op, s32 flags, u16 remaining, s16 emitDelay, s16 emitDelayRand, s16 burstCount,
               u16 burstCountRand, s16 velX, s16 velY, s16 velZ, s16 velRandX, s16 velRandY, s16 velRandZ, s16 spreadX,
               s16 spreadY, s16 spreadZ, s32 speed, s32 speedRand, s16 life, s16 lifeRand, s32 accelX, s32 accelY,
               s32 accelZ, s32 drag, s32 maxSpeed, s32 puffExtra, s32 puffExtraRand, u16 texFrames, u16 texFrameTime,
               u8 unused);
s32 Smoke_Update(SmokeEmitter *smoke);
void Smoke_SetPos(SmokeEmitter *smoke, s32 posX, s32 posY, s32 posZ);
Obj *Sparks_Spawn(s32 *pos, void *normal, s32 scale, s8 *color1, s8 *color2);
void Smoke_SetTexture(SmokeEmitter *smoke, u16 texX, u16 texY, u16 w, u16 h, u16 clutX, u16 clutY, u16 blend);
Obj *Burst_Spawn(s32 *pos, void *normal, s32 scale, s32 count, s32 life, s32 widthShift, s8 *color1, s8 *color2);

/* explosion.c */
Obj *Explosion_Create(Obj *src, s32 numFire, s32 numSmoke, s32 spread, s32 scale, s32 var0, s32 damage, s32 radiusMul,
                      EntityDef *def);

/* blood.c */
void DustPuff_Add(DustPuff *puff, Vec3 *pos);
void DustPuffs_Draw(DustPuff *puffs, DrawCtx *ctx);
s32 DustPuffs_Update(DustPuff *puff);
void Blood_Add(BloodDrop *drop, VECTOR *pos, s32 count, s32 life, s32 rx, s32 ry, s32 size, s32 gravity, s32 flags);
void Blood_Draw(BloodDrop *drop, DrawCtx *ctx);
s32 Blood_Update(Obj *obj, BloodDrop *drops);

/* debris.c */
s32 Debris_Create(Vec3 *at, s32 spread, s32 count, s32 speed, s32 speedRnd, u8 col, u8 colRnd, s16 texX, s16 texY,
                  s16 clutX, s16 clutY, s16 texSize, s32 scale, s32 smoke, s32 numSmoke);
Obj *SmokeSource_Create(void);

/* spawn.c */
void Obj_PlaceAtEntity(Obj *p, Entity *ent);
Obj *SpawnEntity(s32 type, Entity *ent);
void Entity_OnLeave(Entity *ent);
void Entity_OnPlayerEnter(Entity *ent);
void SpawnQueue_Reset(void);
s32 SpawnQueue_Step(void);
void SpawnQueue_Flush(void);
void Entity_Spawn(Entity *ent);
void Obj_LeaveGround(Obj *obj);
void Scene_InitEntityScripts(void);
s32 Scene_InitEntities(Obj *scene);
s32 LoadPaths(s8 *p);
Entity *FindPlayerStart();
s32 Player_PlaceAtStart(Obj *obj);
s32 Player_PickSpawnPoint(Obj *obj);
void Scene_ClearSpawned(void);

/* control.c */
s32 CtlActionHeld(s32 pad, s32 action);
s32 CtlActionPressed(s32 pad, s32 action);
void CtlDigitalSetValue(s32 pad, s32 i, s32 value, u32 mode);
s32 CtlDigitalGetMax(s32 pad, s32 i);
s32 CtlDigitalUpdate(s32 pad, s32 i, s32 useButton);
void CtlAxisSetScale(s32 pad, s32 i, s32 value, u32 mode);
s32 CtlAxisValue(s32 pad, s32 i, s32 useButton);
s32 CtlAxisValueWith(s32 pad, s32 src, s32 dst, s32 useButton);
s32 CtlGetAimMode(s32 pad);
void CtlAxisDefaultCalibrationAll(s32 pad);
s32 CtlLoadScheme();
s32 CtlLoadSchemeAltered(s32 port, u32 scheme, u32 flip, s32 effect);

/* walls.c */
s32 Obj_SlideOnWalls(Obj *obj, SVECTOR *dir, Vec3 *from, s32 *outHit);

/* player.c */
void Player_UseWeapon(Obj *obj);
void PrintControlConfig(void);
void Player_Reset(Obj *obj, s32 full);
void Player_SetHandlers(Obj *obj);
Obj *Player_Create();
void Player_Init(Obj *obj);
void Player_SelectWeapon(Obj *obj);
#ifndef LEVEL2P
void Player_DrawHud(Obj *obj, DrawCtx *ctx);
#else
void Player_DrawHud(Obj *obj, DrawCtx *ctx);
#endif
void Player_PoseBody(Obj *obj, void *body);
Obj *NearestPlayer(Obj *obj);
void Player_HideScore(Obj *unused, PlayerCtl *ctl);
#ifndef LEVEL2P
void Player_AddKills(Obj *obj, s32 count);
#else
void Player_AddKills(Obj *obj, s32 count);
#endif
void Player_CountHitTaken(Obj *obj);
void Player_CountHit(Obj *obj);
#ifndef LEVEL2P
void Player_CountMelee(Obj *obj);
#else
void Player_CountMelee(Obj *obj);
#endif
void Player_HolsterWeapon(Obj *obj, PlayerCtl *ctl);
void AnnounceMatchStart(void);
void AnnounceLeader(void);

/* render.c */
s32 RenderObj_Draw(RenderObj *mdl, void *ot, s32 bufIdx, s32 bias);
s32 RenderObj_DrawSkinnedTwoPass(RenderObj *mdl, s32 ot, s32 bufIdx, s32 bias);

/* powerup.c */
void Powerup_Update(Obj *obj);
void Powerup_UpdateFalling(Obj *obj);
s32 Player_DropPowerup(Obj *obj);
void Powerups_Pause();
void Powerups_Resume(Obj *obj);
void Powerups_Update(Obj *obj, s32 flag);

/* pickup.c */
Obj *Pickup_Create(EntityDefPickup *edef, s32 hash, s32 modelHash, Obj *obj);

/* pickup.c */
s32 Pickup_Drop(Obj *obj, Vec3 *pos, Vec3 *rot, s32 model, s32 var5);
Obj *Pickup_DropFromProp(Obj *obj, s32 modelHash);
Obj *Pickup_CreateForEntity(Entity *entity, s32 hash, s32 modelHash);

/* trigger.c */
void Obj_CheckTriggers(Obj *obj);
void Obj_NotifyTriggers(Obj *obj);

/* pose.c */
s32 RenderObj_SkinVerts(RenderObj *mdl, Bone *bones, PoseFrame *pose, SVECTOR **lists);
void Pose_Blend(Quat *pb, Quat *pa, Quat *pd, s32 count);
Quat *RenderObj_UnpackPose(RenderObj *mdl, s32 anim, s32 frame, Quat *dst);
void Obj_PoseSkeletonThunk(Obj *obj, void *mdl);
void Obj_UpdatePose(Obj *obj);

/* load_scene.c */
s32 LoadTexture(char *name);
void FreeLevelData(s32 mode);
s32 LoadScene(s32 msn, s32 lvl);
s32 Match_CharacterName(s32 player);
s32 Match_WeaponSet(void);

/* delayed_sound.c */
Obj *DelayedSound_Create(Obj *obj, Vec3 *vec, s32 pitch);

/* sky.c */
void Sky_DrawStars(DrawCtx *ctx);

/* sky.c */
void InitMoon(void);
void Sky_InitGradient(void);
void Sky_DrawGradient(DrawCtx *ctx);
void Fatal_ShowCode(u32 code, u32 value);

/* free_later.c */
u8 *Compartment_DrawWire(void *prims, void *limit, RenderObj *mdl, s32 ot, s32 slot);
void Mem_FreeLater(void *ptr, s32 cnt, char *what, char *file, s32 line);
void FreeLater_Reset(void);
void FreeLater_Update(void);
void FreeLater_Flush(void);

/* music.c */
void Music_AllocSpu();
void Music_OnIrq(void);
s32 Music_Start(char *name);
void Music_Stop(void);

/* screen.c */
void Screen_FadeOut(s32 w, s32 h, s32 fadeOut, s32 time, s32 minTime, u8 end);
void LevelExit3_Stub(void);
void LevelExit4_Stub(void);
s32 LevelRun_Check(s32 unused);
void LevelNoRun_Stub(void);

/* tsp.c */
u8 *Compartment_Draw(RenderObj *mdl, s32 ot, s32 bufIdx, s32 slot);
void Decals_Draw(void);
void StartCompartmentStream(char *name, s32 i);
void FinishCompartmentLoad(s32 slot);
void Compartment_LoadNow(char *name, s32 i);
void DeleteTSPFile(s32 slot);
s32 Scene_VisAtCamera(s32 outFlags);

/* view.c */
View *View_Init(View *view);
void View_Delete(View *view, s32 del);
void View_BuildFrustum(View *view);

/* matrix.c */
s32 Gte_SetPlayerMatrix(Obj *obj);
void Gte_SetObjMatrix(Obj *obj);
void Matrix_FromPosRotScale(Vec3 *pos, Vec3 *rot, Vec3 *scl, MATRIX *m);
void Gte_SetPosRotScale(void *pos, void *rot, void *scl);
void PlayerBodyPose_Stub(Obj *obj, u8 *body);
void DrawNoModel_Stub();
void ObjLights_Stub(Obj *obj, u8 *ambient, SVECTOR *dir, void *color, s32 unused, s32 unused2);
void RenderObj_SetSemiTrans(RenderObj *mdl, s32 semiTrans);
s32 RenderObj_JointToWorld(Obj *obj, RenderObj *mdl, s32 idx, SVECTOR *out, SVECTOR *v, MATRIX *mt);
s32 Obj_JointPos(Obj *obj, s32 joint, SVECTOR *out, SVECTOR *offset, MATRIX *mt);
s32 Attachment_VertWorldPos(Attachment *part, s32 point, SVECTOR *out);
s32 Obj_BoundsInView(Obj *obj);

/* enemy_pool.c */
void EnemyPools_Reset(void);
void EnemyPools_Update(void);
void EnemyMeshPool_Release(u8 *buf, s32 frames);
s32 *EnemyMeshPool_Alloc(void);
void EnemyObjPool_Release(Obj *obj, s32 frames);
Obj *EnemyObjPool_Alloc();

/* v2.c */
Obj *V2_Create(Entity *ent, ObjDef *def);
void V2_StartDive(Obj *obj);

/* idle.c */
s32 Frame_Sync(void);
void Frame_VSyncCallback(void);
void Frame_VSyncCallback(void);
