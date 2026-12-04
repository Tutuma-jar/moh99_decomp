/* Prototipos de las funciones que se usan en más de un módulo, agrupados por el módulo que las define. */

/* SLUS y SDK */
s32 CdSearchFile();
s32 ClearImage(void *, s32, s32, s32);
s32 ClearOTagR();
s32 DrawOTag();
s32 DrawSync(s32);
s32 DsFlush();
s32 DsIntToPos();
s32 DsMix();
s16 GetTPage(s32, s32, s16, s16);
s32 LoadImage(void *, void *);
s32 MemCardCallback(void (*)());
s32 MoveImage(RECT *, s32, s32);
s32 PutDispEnv(void *);
s32 PutDrawEnv();
s32 RotMatrix();
s32 SetDefDispEnv();
void SetGeomOffset(s32, s32);
void SetRotMatrix();
s32 SsSetMVol(s32, s32);
s32 SsSetMono();
s32 SsSetSerialVol(s32, s16, s16);
s32 SsSetStereo();
s32 SsUtSetVVol(s16, s16, s16);
s32 VSync(s32);
s32 atol();
void *malloc(s32);
void *memcpy(void *dst, void *src, s32 n);
void *memset(void *p, s32 c, u32 n);
s32 printf();
s32 rand(void);
s32 sprintf();
char *strcpy(char *dst, const char *src);
u32 strlen(const char *s);
s32 tolower(s32);
s32 toupper(s32);

/* actor_track.c */
ActorTrack *ActorTrack_New(void);
s32 ActorTrack_Free(ActorTrack *track);
ActorKey *ActorTrack_AddKey(ActorTrack *track, s32 blend);
s32 ActorTrack_Prepare(ActorTrack *track);
s32 ActorTrack_Step(ActorTrack *track);
s32 ActorTrack_NextKey(ActorTrack *track);

/* file.c */
s32 File_AllocBuffer(s32 fileSize);
s32 File_FreeBuffer(void);
s32 File_Load(char *nameAddr, s32 unused, s32 out, s32 mode);

/* texture.c */
TexList *TexList_Load(u8 *data, s32 size, s32 abr);
s32 TexList_Free(TexList *list);

/* audio_menu.c */
s32 AudioMenu_Create(void);

/* brief_menu.c */
s32 BriefMenu_Create(void);

/* calib_menu.c */
s32 CalibMenu_Create(void);
void Calib_ResetRange(void);

/* movie_menu.c */
s32 MovieMenu_Create(void);

/* config_menu.c */
s32 ConfigMenu_Create(void);

/* ctrl_menu.c */
s32 CtrlMenu_Create(void);

/* memory.c */
s32 Mem_InitPool(s32 memPoolSize);
s32 Mem_FreePool(void);
void *Mem_AllocZero(s32 size);
void Mem_Free(void *ptr);

/* card.c */
void Card_Init(void);
void Card_Shutdown(void);
void Card_Reset(void);
s32 Card_Poll(void);
s32 Card_Detect(s32 port);
s32 Card_LoadFile(s32 port, u32 idx, u32 *out);
s32 Card_SaveFile(s32 port);
s32 Card_DeleteFile(s32 port, s32 fileIdx, s32 file);
s32 Card_Format(s32 port);
void Card_Close(void);
s32 Card_LoadNextHeader(s32 port);

/* enigma_menu.c */
s32 EnigmaMenu_Create(void);

/* menu.c */
s32 Menu_FreeAll(void);
s32 Menu_Parse(s32 data, s32 size);
void Menu_ResolveLinks(void);
s32 MenuImage_Load(MenuImage *img, Rsc *rsc, Rsc *rsc2);
s32 Menu_LoadActors(Menu *menu, Rsc *rsc, Rsc *rsc2);
s32 Menu_UnloadActors(Menu *menu);
s32 Menu_LoadBackdrop(Menu *menu, Rsc *rsc, Rsc *rsc2);
s32 Menu_UnloadBackdrop(Menu *menu);
s32 Menu_SetMovieParams(Menu *menu, s32 params);
s32 Menu_DrawBackdrop(Menu *menu);
s32 Menu_DrawActors(Menu *menu);
s32 Menu_LoadItems(Menu *menu, Rsc *rsc, Rsc *rsc2);
s32 Menu_UnloadItems(Menu *menu);
s32 Menu_DrawItems(Menu *menu, u32 style);

/* menu_draw.c */
void MenuItem_DrawStyle1(MenuItem *item, s32 sel);
void MenuItem_DrawStyle2(MenuItem *item, s32 mode);
void MenuItem_DrawStyle3(MenuItem *item, s32 sel);
void MenuItem_DrawStyle5(MenuItem *item);
void MenuItem_DrawStyle6(MenuItem *item2);
void MenuItem_DrawStyle8(MenuItem *item);
void MenuItem_DrawStyle9(MenuItem *item);
void MenuItem_DrawStyle10(MenuItem *item);
void MenuItem_DrawStyle11(MenuItem *item);
void MenuItem_DrawStyle12(MenuItem *item);
void MenuItem_DrawStyle13(MenuItem *item);
void MenuItem_DrawStyle14(MenuItem *item);
void MenuItem_DrawStyle15(MenuItem *item);
void MenuImage_Draw(MenuImage *img, s32 mode);
void MenuModel_Draw(MenuModel *mm);
void ColorPulse_Step(ColorPulse *pulse);
s32 Menu_SyncSelection(Menu *menu);
s32 Menu_RunFrame(void);

/* screen.c */
void Snd_ApplyOptions();
void Fade_StartOut();
void Screen_Enter(ScreenData *scr, char *rscName);
void Screen_Leave(ScreenData *scr);
void Screen_Draw(ScreenData *scr, s32 style);
void Screen_PlaySfx(s32 idx);

/* gallery_menu.c */
s32 GalleryMenu_Create(void);

/* mission_menu.c */
s32 MissionMenu_Create(void);

/* model.c */
Model *Model_Create(ModelHdr *hdr, s32 xform, s16 flags, CVECTOR *color, s32 otBias);
s32 Model_Free(Model *model);
s32 Model_Draw(Model *const obj, s32 flags);
s32 Model_InitEnvMap(Model *obj);
s32 Model_UpdateEnvMap(Model *model);

/* option_menu.c */
s32 OptionMenu_Create(void);

/* movie.c */
void Movie_ResetAudio(void);
void Movie_SetBuffers(void *buf, void *buf2);
s32 Movie_PlayFile(char *name);

/* play_menu.c */
s32 PlayMenu_Create(void);

/* title_menu.c */
s32 TitleMenu_Create(void);

/* uniform_menu.c */
s32 UniformMenu_Create(void);

/* war_menu.c */
s32 WarMenu_Create(void);

/* pad.c */
void Pad_Update(void);
s32 Pad_Pressed(s32 n);

/* resource.c */
Rsc *Rsc_Load(char *nameAddr, s32 unused, s32 fixedBuf);
s32 Rsc_Free(Rsc *rsc);
void *Rsc_Find(Rsc *rsc, char *name, s32 *outIdx);

/* gfx.c */
s32 Gfx_Init(s32 uploadMax, u8 full);
s32 Gfx_SetMode(s32 mode, u8 bg, u8 r, u8 gr, u8 b);
void Gfx_Shutdown(s32 clear);

/* shell_main.c */
void Opts_NewGame(void);
void Game_SetLaunch(s32 launchMode);

/* progress.c */
void Progress_Update(s32 next);
s32 Progress_MissionCheatEarned(u8 saved);
s32 Progress_MedalMask(u8 saved);

/* sound.c */
SfxBank *Sfx_LoadBank(VabHdr *vab);
s32 Sfx_CloseBank(s16 *bank);
void Snd_FreeBuffers(void);
void Snd_Shutdown(void);
void Snd_SetCdMix(s32 vol, s32 mono);
void Snd_Init(void);
s32 Sfx_AllocVoice();
void Sfx_KeyOn(s32 slot, s32 idx, s32 voice, s32 volL, s32 volR, s32 pitchScale, s32 pitchRandom);

/* view.c */
void View_Set(VECTOR *vec, SVECTOR *vec2);
void Pose_SetLight(ModelXform *x);
void Pose_SetMatrix(ModelXform *x);
void Vec3_Delta(Vec3 *from, Vec3 *to, s32 steps, Vec3 *out);

/* save_menu.c */
s32 SaveMenu_Create(void);

/* video_menu.c */
s32 VideoMenu_Create(void);

/* secret_menu.c */
s32 SecretMenu_Create(void);

/* mult_opt_menu.c */
s32 MultOptMenu_Create(void);

/* medals_menu.c */
s32 MedalsMenu_Create(void);

/* post_mis_menu.c */
s32 PostMisMenu_Create(void);

/* slide_menu.c */
s32 SlideMenu_Create(void);

/* dwi_emp_menu.c */
s32 DwiEmpMenu_Create(void);

/* load_menu.c */
s32 LoadMenu_Create(void);

/* dev_menu.c */
s32 DevMenu_Create(void);

/* eval_menu.c */
s32 EvalMenu_Create(void);

/* commend_menu.c */
s32 CommendMenu_Create(void);

/* pm_eval_menu.c */
s32 PmEvalMenu_Create(void);

/* pname_menu.c */
s32 PNameMenu_Create(void);
