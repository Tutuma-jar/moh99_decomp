/* Datos que se usan en más de un módulo. */

extern u8 g_SectorBuf[];

/* Datos que se usan en más de un módulo. */
extern GameOpts g_GameOpts;
extern LevelResult g_LevelResult;
extern s32 g_LevelShots;
extern s32 g_LevelHits;
extern s32 g_LevelHitsTaken;
extern s32 g_LevelMelee;
extern s32 g_LevelKills;
extern s32 g_LevelReloads;
extern s32 g_LevelHitsHead;
extern s32 g_LevelHitsTorso;
extern s32 g_LevelHitsArms;
extern s32 g_LevelHitsLegs;
extern s32 g_LevelHitsPart3;
extern s32 g_LevelHitsPart4;
extern s32 g_LevelHitsPart5;
extern s32 g_LevelHitsPart6;
extern s32 g_LevelHitsPart1;
extern s32 g_LevelHitsPart2;
extern s32 g_LevelHitsPart7;
extern s32 g_LevelHitsPart8;
extern s32 g_LevelHitsPart9;
extern s32 g_LevelHitsPart10;
extern s32 g_LevelHitsPart11;
extern s32 g_LevelHitsPart12;
extern s32 g_LevelHitsPart13;
extern s32 g_LevelHitsPart14;
extern s32 g_LevelHitsPart15;
extern s32 g_LevelHitsPart16;
extern s32 g_LevelPropsBroken;
extern u8 g_LoadBarR;
extern u8 g_LoadBarG;
extern u8 g_LoadBarB;
extern s32 g_HeapFree;
extern Zone g_Zones[];
extern s32 g_KeyOnMask;
extern u8 g_VoiceState[];
extern Voice g_Voices[];
extern WeaponDef g_Weapons[];
extern LevelParams g_LevelParams;
extern CdStream g_CdStreams[];
extern PadSticks g_PadSticks[]; /* sticks analógicos por mando */
extern s8 g_PadAnalog[]; /* 1 si el mando es de tipo 2 o 7 (analógico o neGcon) */
extern s32 g_PadButtons[]; /* botones de este fotograma por mando (1 = pulsado) */
extern s32 g_PadPrevButtons[];
extern s32 g_DecalIdx;
extern Decal g_Decals[];
extern s32 g_LastVSync;
extern s32 g_AlarmPoint;
extern Obj *g_pAlarmObj;
extern s32 g_NumEnemies;
extern s32 g_MaxEnemies;
extern EnemyWeapon g_EnemyWeapons[];
extern AlertQueue g_AlertQueue;
extern s32 g_ObjectiveCount;
extern s32 g_bPrimaryObjectivesComplete;
extern s32 g_ScriptTextY;
extern s32 g_ObjectiveDone[];
extern char *g_ObjectiveTexts[];
extern u8 *g_PrimNext;
extern s32 g_SlotCompartment[];
extern s32 g_NumCompartments; /* plazas de compartimento: los que caben cargados a la vez (SceneDef.numStreamed; un búfer
                                  cada una en g_CompartmentBufs). El total de ficheros TSP es g_NumCompartmentFiles */
extern ObjDef g_CompartmentDefs[];
extern RenderObj g_CompartmentRender[];
extern u8 *g_CompartmentBufs[];
extern s32 g_TextCount;
extern TextEntry g_Texts[];
extern s32 g_HitBlinkRight;
extern s32 g_HitBlinkLeft;
extern s32 g_HitBlinkFront;
extern s32 g_HitBlinkBack;
extern SVECTOR g_HitQuadV0;
extern SVECTOR g_HitQuadV1;
extern SVECTOR g_HitQuadV2;
extern s32 g_VSyncTicks;
extern s32 g_MatchTimeLimit;
extern s32 g_MatchKillLimit;
extern s32 g_MatchOver;
extern s32 g_FramesBehind;
extern s32 g_FrameSteps;
extern s32 g_FrameCount;
extern s32 g_TickCount;
extern s32 g_Paused;
extern s32 g_PadModeReset2[]; /* hay que volver a fijar el modo del mando 2 */
extern s32 g_PadModeReset[]; /* hay que volver a fijar el modo del mando 1 */
extern s32 g_MusicWanted;
extern s32 g_InitingLife;
extern s32 g_TafVariant;
extern DrawCtx g_DrawCtx;
extern s32 g_LevelFlags;
extern SceneDef *g_pScene;
extern s32 g_MusicOn;
extern s32 g_MusicActivated;
extern s32 g_GteSaveTop;
extern u8 g_GteSaveStack[];
extern s32 g_ObjUpdateStamp;
extern Obj *g_pCameraObj; /* la cámara (en LEVEL2P, la del jugador 1) */
extern Obj *g_pCameraObj2; /* la del jugador 2 (solo LEVEL2P) */
extern Obj *g_pDrawCamera;
extern Obj *g_pViewPlayer;
extern Obj *g_pDogObj;
extern Obj *g_pSceneObj;
extern Obj *g_pObjectList;
extern void *g_pDynLightObj;
extern Obj *g_pPlayerObj2; /* el jugador 2 (solo LEVEL2P) */
extern Obj *g_pDropOwner;
extern Obj *g_pPlayerObj; /* el jugador (en LEVEL2P, el 1) */
extern Obj *g_ObjectTable[];
extern s32 g_SpawnQueueCount;
extern s32 g_PathCount;
extern Path *g_Paths;
extern s32 g_SlotCount; /* ranuras de arma del jugador: armas con modelo en la escena (LoadScene; g_SlotWeapons) */
extern u8 g_SlotWeapons[];
extern PickupKind g_PickupKinds[];
extern s32 g_ObjDefCount;
extern ObjDef *g_pObjDefs;
extern s32 g_NumExtraObjDefs;
extern ObjDef g_ExtraObjDefs[];
extern PropertySet **g_PropertySets;
extern s32 g_MusicIrq;
extern s32 g_MusicLeft;
extern s32 g_SpuAllocNext;
extern MusicStream g_MusicStream;
extern s32 g_DynLightOn;
extern s32 g_TspNearZ;
extern s32 g_TspDebugDraw;
extern s32 g_VisMask0;
extern u8 g_VisMask1[];
extern s32 g_LoadingCompartment; /* plaza (índice de g_CompartmentDefs y g_SlotCompartment) cuyo TSP se está leyendo del
                                     CD (-1, ninguna): colisión, suelo,
                                     dibujo y texturas animadas lo saltan */
extern DynLight g_DynLight;
extern u32 g_NumVisNodes;
extern TspNode *g_VisNodes[];
extern s32 g_EnemyPoolsUsed;
