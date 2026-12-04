# Sonido y música

## Qué hace

En los niveles suenan **efectos** (disparos, pasos, explosiones, voces de los soldados) y una **pista de música o de
ambiente** que se lee del CD sin parar. Los efectos son muestras ADPCM de hasta 8 **bancos** VAB que se suben a la RAM de
la SPU al cargar el nivel; cada uno suena en una de las 23 **voces** libres (1 a 23) con volumen izquierdo y derecho según
dónde está su objeto respecto a la cámara, y la voz sigue al objeto mientras suena. La música va en la voz 0: el CD llena
un búfer en RAM y de ahí se sube a dos medios búferes de la SPU que se turnan. En la pantalla partida (LEVEL2P) cada
canal es de un jugador y un **locutor** encadena frases. Los menús (SHELL) tienen su propia capa, sobre libsnd, con un
solo banco de efectos.

## Archivos

| archivo | qué hay |
|---|---|
| [`sound.c`](../../src/level/sound.c) | arranque de la SPU, bancos (`Sound_LoadBank`), voces (`Sound_Play`, `Sound_Update`), volumen por distancia (`Sound_CalcVolume`, `Sound_DistVolume`) y, en LEVEL2P, la cola del locutor (`SoundQueue_*`) |
| [`music.c`](../../src/level/music.c) | la música en flujo: `Music_Start`, los callbacks de la SPU (`Music_OnIrq`, `Music_OnTransfer`), `Music_Stop` |
| [`cd.c`](../../src/level/cd.c) | lista de archivos del CD (`FileList_*`), los dos flujos (`CdStream_*`), la carga entera de un archivo (`Cd_LoadFileRetry`, `CdLoadFileBestFit`) y `Level_ReadOptions` (opciones de sonido de la shell) |
| [`delayed_sound.c`](../../src/level/delayed_sound.c) | un objeto que toca el sonido del casquillo unos fotogramas después del disparo |
| [`load_scene.c`](../../src/level/load_scene.c) | `SceneDef_LoadSoundBanks`: los bancos del `.TAF` del nivel |
| [`main_loop.c`](../../src/level/main_loop.c) | `MainLoop` sube el tramo de música pedido y llama a `Sound_Update`; `InitNewLife` para todo y vuelve a arrancar la música |
| [`event.c`](../../src/level/event.c) | `Level_SetState(1, …)`: el guion arranca la música |
| [`src/shell/sound.c`](../../src/shell/sound.c) | sonido de los menús: `Snd_*`, `Sfx_*`, `Vab_*` |
| [`src/shell/screen.c`](../../src/shell/screen.c) | `Snd_ApplyOptions`, `Screen_PlaySfx` y la copia en línea `PlaySfxV` |

## Estructuras principales

En [`src/level/level.h`](../../src/level/level.h):

**`Voice`** (`g_Voices`, 24 de 0x34 bytes): lo que suena en cada voz. `obj` (handle del objeto que suena), `bank`, `snd`,
`flags` (`VOICE_NOT_3D`: sin posición, ni cambia con la distancia ni la oye la IA; `VOICE_SILENT`: no la oyen los
enemigos), `loop`, `range` (curva de distancia, 0–3), `volume` (`baseVolume << 7`, como mucho 0xFF0000), `baseVolume`,
`volRand`, `pitch`, `pitchRand`, `age` (fotogramas sonando), `fadeN`/`fadeI` (entrada suave), `fadeOut` (apagado en
curso) y la posición `x`, `y`, `z`. Al lado, `g_VoiceState` (estado de cada voz según `SpuGetAllKeysStatus`: 0 apagada,
1 sonando, 3 acabada) y `g_KeyOnMask` (voces que arrancan en el próximo `Sound_Update`).

**`SoundBanks`** (`g_SoundBanks`): los 8 bancos. `addr[8]` (dirección de sus muestras en la RAM de la SPU),
`vagSizes[8]` (tabla de tamaños de las muestras, en unidades de 8 bytes; apunta a la copia en `g_SoundVagSizes`),
`loaded[8]`, `id[8]`. El tono de cada muestra se precalcula en `g_SoundTonePitch` (`s16 [256][8]`). Un sonido es
(banco, número de muestra).

**`VabHdr`** y **`VabTone`**: la cabecera de un VAB (la `VabHdr` de libsnd: `form`, `fsize`, `ps` programas, `vs` ondas)
y un tono (la `VagAtr` de libsnd, vista desde su `center`: `center`, `vagLo`/`vagHi`).

**`MusicStream`** (`g_MusicStream`): `addr[2]` (los dos medios búferes de 0x5000 en la SPU), `buf` (el búfer en RAM,
`g_MusicBuf`), `cur` (lo siguiente que se sube), `half` (qué medio se rellena ahora). Con ella, `g_MusicIrq` (la IRQ
pidió un tramo) y `g_MusicLeft` (bytes de la pista por subir).

**`CdStream`** (`g_CdStreams[2]`: el 0 para los compartimentos, el 1 para la música) y **`FileInfo`**: `file` (posición
y tamaño en el disco, de la lista `g_FileList`), `loc` (sector siguiente), `size`, `done`, `buf`, `bufStart`, `active`.

**`DelayedSoundCtl`**: `delay`, `hOwner`, `pitch` (16.16).

**`SoundQueueEntry`** (solo LEVEL2P, `g_SoundQueue`, 8 en cola circular): los argumentos de `Sound_Play` guardados
(`bank`, `snd`, `hOwner`, `volume`, `pitch`…), `used` y `delay` (fotogramas tras el anterior; negativo, sin esperar a que
acabe).

**`ObjDef.soundBank`**: el banco de sonidos de un modelo. Las órdenes de animación, las armas, los enemigos y los
accesorios que piden un sonido con banco -1 (o negativo) usan el del modelo de su objeto (`AnimCmd_PlaySound`,
`Enemy_*`, entre ellas `Enemy_UpdateAttachments` para los accesorios, `Player_*`). `LoadScene` lo hereda del padre cuando el del hijo es 0.

En [`src/shell/shell.h`](../../src/shell/shell.h): **`VabSlots`** (`g_VabSlots`, 16 ranuras: `vbaddr`, `vagSizes`,
`hdr`, `loaded`, `vab`), **`SfxBank`** (un banco abierto: `slot`, `count`, `pitchScale`, `pitchRandom`, `voices`,
`volL`, `volR`) y **`SndState`** (`g_Snd`: `cdMode`, `sfxMode`, `stereo`, `mute`, `sfxVol`, `masterVol`).

## Flujo

**Al arrancar el overlay** (`Level_InitSystems`): `CdStream_Init` (`DsInit` y `CdStream_OnRead` como callback de
lectura) → `Sound_Init`: `SsInit`, volúmenes de la SPU y del CD, bancos vacíos, `g_SpuAllocNext = 0x1010` y
`Music_AllocSpu` (los dos medios búferes, 0xA000 bytes). Las opciones vienen de la shell por `Level_ReadOptions`:
`g_LevelParams.sound = g_GameOpts.sfxVolume * 0x2A`, `g_LevelParams.stereo = (g_GameOpts.sfxStatus == 0)`.

**Al cargar el nivel** (`LoadScene`): `FreeLevelData` → `Sound_Free` (para las voces, vacía los bancos y deja
`g_SpuAllocNext` en 0xB010, tras la música). Luego se lee el `.TAF` del nivel: `Tim_UploadList` sube sus imágenes y
devuelve dónde acaban; detrás va la tabla de bancos, y `SceneDef_LoadSoundBanks(tabla, primero)` llama a
`Sound_LoadBank` por cada uno. Al final, `Sound_StopAll`.

**Tocar un sonido** (`Sound_Play(bank, snd, src, vol, volRand, pitch, pitchRand, fadeN, loop, range, flags)`):

1. `Sound_FindFreeVoice`: la primera de 1 a 23 que no está en bucle y está apagada o acabada; si no hay, devuelve -1 y no
   suena.
2. Rellena la `Voice`. Con objeto (y sin `OBJ_CENTER_SOUND`), `Sound_CalcVolume` da el volumen de cada lado; si no,
   plano: `((volume >> 10) * g_LevelParams.sound) >> 8` y `VOICE_NOT_3D`.
3. `Sound_StartVoice`: volumen, tono (`g_SoundTonePitch` por `pitch`, 16.16, con su azar), dirección de la muestra (suma
   de los tamaños anteriores de `vagSizes`), envolvente fija, y marca la voz en `g_KeyOnMask`. Las muestras de menos de
   13 bloques no suenan.

**Cada fotograma** (`MainLoop` → `Sound_Update`, después de `DrawFrame`):

- `SpuGetAllKeysStatus` → `g_VoiceState`; arranca a la vez todas las voces de `g_KeyOnMask` (`SpuSetKey`).
- Por cada voz sonando: si no está en bucle y lleva 351 fotogramas, se corta; copia la posición de su objeto (si el objeto
  se borra, se suelta el handle); acabada la muestra (estado 3), se apaga; con `fadeOut`, baja el volumen; si no, cada
  cuatro fotogramas (`g_SoundTick` en 3) recalcula el volumen por distancia.
- Una voz en bucle que acaba vuelve a sonar con `Sound_PlayOnVoice`.

**El volumen por distancia** (`Sound_CalcVolume` → `Sound_ToListener` → `Sound_DistVolume`): la fuente pasa a los ejes de
la cámara (`CameraCtl.xform`, desde el objeto al que sigue la cámara, `hTarget`). El volumen es entero hasta 256 de
distancia y baja en línea recta hasta 0 a 256 + 6912 (`range` 0), 7936 (1), 8960 (2) o 9984 (3), por
`g_LevelParams.sound`. El reparto entre canales sale de la X dividida por la profundidad pasados 400; más de 0x400 a un
lado, solo por ese canal. Sin estéreo, la media en los dos.

**La música** (voz 0, búfer `g_MusicBuf` en RAM, 0x14 sectores = 0xA000 bytes):

1. Un guion manda `Level_SetState(1, …)` (si la vida se está iniciando, solo deja `g_MusicWanted` y la arranca
   `InitNewLife`). Se forma la ruta `\data\msn<m>\lvl<l>\m<m>_<l>.vb` o, con la opción de solo ambiente
   (`GameOpts.ambienceOnly`), `…m<m>_<l>a.vb`, y se llama a `Music_Start`.
2. `Music_Start`: `CdStream_Open(nombre, 1, 0x14, buf)` lee los primeros 20 sectores; sube 0x5000 bytes a cada medio
   búfer, marca fin y bucle (3) en el último bloque del segundo (`cur[0x4FF1]`), pide más (`CdStream_Refill`), instala
   `Music_OnIrq` y `Music_OnTransfer`, pone la IRQ en el segundo medio búfer + 0x20 y arranca la voz (`Music_KeyOn`).
3. Cuando la voz entra en un medio búfer salta la IRQ: `Music_OnIrq` apunta la transferencia al otro medio, mueve la
   IRQ y pone `g_MusicIrq`.
4. `MainLoop` ve `g_MusicIrq` y sube 0x5000 bytes con `SpuWrite` (si va al segundo medio, marca antes fin y bucle en su
   último bloque o en el último que queda de la pista).
5. Al acabar la transferencia, `Music_OnTransfer` avanza `cur` dentro del búfer de RAM; gastadas las dos mitades, pide
   20 sectores más con `CdStream_Refill`, o rebobina al principio de la pista con `Music_Rewind` (la música se repite).
6. `Music_Stop` (en `InitNewLife` y al salir) quita los callbacks, calla la voz 0 y vacía el CD.

**Los flujos del CD y los compartimentos.** `CdStream_Read` lanza una lectura `DsRead` sin esperarla. El flujo 0 (el
`.tsp` de un compartimento, abierto por `StartCompartmentStream`) no lee al abrirse: `CdStream_Refill`, después de pedir
el tramo de la música, deja `g_CdResumeStream0` a 1, y cuando esa lectura acaba `CdStream_OnRead` lanza 0x32 sectores
del flujo 0. Con el flujo 0 acabado (`active` a 0), `MainLoop` llama a `FinishCompartmentLoad`. `grep` de
`CdStream_Read(` y de `g_CdResumeStream0` en `src/`: no hay otro sitio que lea el flujo 0. Es decir, la carga de
compartimentos por flujo va encadenada a la música (research Z17); la opción de solo ambiente también lee una pista.

**El sonido retardado**: `Player_Fire` (y en LEVEL `FixedGun_Update`) llama a `DelayedSound_Create`, que crea un objeto
sin dibujo (`TYPE_DELAYED_SOUND`); a los 8–23 fotogramas `DelayedSound_Update` toca `SND0_CASING_A` o `_B` y se borra.
Como mucho 5 a la vez (`g_NumDelayedSounds`).

**La IA oye**: `AnimCmd_Query` recorre las voces 1 a 23 y da por oído un sonido sin bucle, de menos de 0x3C fotogramas,
3D, sin `VOICE_SILENT` y de otro objeto, a menos del alcance de detección (`AiBlock.detectRange`, 3000 sin IA).
`Obj_GetVar` (`SYS_TALKING`) dice si la última voz 3D del programa de animación (`Obj.soundVoice`) sigue sonando.

**En la SHELL** (`Shell_Init`): `Snd_Init` (SPU, libsnd, reverberación de tipo 3, volumen del CD, ranuras vacías) →
`Rsc_Load` de `data\global.rsc` → `Rsc_Find` del banco `global\sound\Shell.VAB` → `Sfx_LoadBank` → `Sfx_OpenBank` →
`Vab_Load` → `Vab_Open` (`SsVabOpenHead`, `SsVabTransBody`, tono de cada onda con `Vab_TonePitch`) → `Snd_ApplyOptions`.
Las pantallas tocan sus sonidos con copias en línea de `PlaySfx` (como `PlaySfxV` en `screen.c`): `Sfx_AllocVoice` busca
una voz entre la 12 y la 23 y `Sfx_KeyOn` la enciende con `SpuSetKeyOnWithAttr`. Al salir (`Shell_Exit`):
`Sfx_CloseBank`, `Snd_FreeBuffers`, `Snd_Shutdown`. El volumen del CD de los vídeos va por `DsMix` (`Snd_SetCdMix`,
`Snd_SetCdVolume`, `Movie_ResetAudio`).

## Datos del disco

- **Bancos de efectos de un nivel**: dentro del `.TAF` del nivel (`data\msn<m>\lvl<l>\<m>_<l><variante>.taf`, o en
  `g_SceneDir` si está puesto). El archivo es una serie de TIM seguidos (cada uno empieza por la palabra 0x10:
  `Tim_UploadList`) y, detrás, una tabla: número de bancos y, por banco, su desplazamiento desde el principio de la tabla.
  Cada banco es un VAB entero (`'pBAV'`): la cabecera VH (`VabHdr`, 0x20 bytes; 128 programas de 0x10; 0x200 bytes de
  tonos por programa; y los últimos 0x200 bytes, la tabla de tamaños de las ondas, `u16` en unidades de 8 bytes, la
  primera a 0), 0xA20 + 0x200 · `ps` bytes en total, y detrás las ondas ADPCM (VB) hasta `fsize`. `Sound_LoadBank` sube
  las ondas y copia la tabla de tamaños.
- **Bancos en LEVEL2P**: el 0 del `.TAF` del mapa, el 1 del juego de armas (`DATA\TwoPlayr\Weapons\<armas>.TAF`) y el 4 y
  el 5 de los dos personajes (`DATA\TwoPlayr\Players\<personaje>_p1.TAF` y el del segundo).
- **Música**: `\data\msn<m>\lvl<l>\m<m>_<l>.vb` (música y ambiente) o `…a.vb` (solo ambiente): ADPCM de la SPU en crudo,
  sin cabecera; se reproduce en bucle a tono 0x800 (`Music_KeyOn`).
- **SHELL**: `global\sound\Shell.VAB`, una entrada de `data\global.rsc` (formato `.rsc`: `Rsc`/`RscEntry`).
- Los VAB son formato del SDK, little-endian (ver «Suposiciones de formato» en [`plataforma.md`](plataforma.md)).

## Ganchos para modificar

- **Sonidos con número fijo**: las constantes `SND0_*` de `level.h` (muestras del banco 0 que el código pide: rebote,
  explosión, trueno, impacto, casquillo, dolor, munición…). El resto de sonidos vienen de los datos (armas, recogibles,
  órdenes de animación, guiones).
- **Distancia a la que se oye**: los cuatro divisores de `Sound_DistVolume` (6912, 7936, 8960, 9984) y el umbral de 256.
- **Duración máxima**: 351 fotogramas en `Sound_Update` para las voces que no están en bucle.
- **Volumen de la música**: la tabla de `Music_KeyOn` (`musicVolume` 1–6 → 0x800…0x3FFF; otro valor, 0).
- **Pista por nivel**: las rutas `s_MusicVbPath`/`s_AmbienceVbPath` (cadenas del juego, `INCLUDE_RODATA`). En LEVEL2P la
  pista sale de `g_MapMission`/`g_MapLevel` del mapa y suena siempre.
- **Banco de un modelo**: `ObjDef.soundBank`.
- **Explosión**: `Explosion_PlaySound` (en `projectile.c`) toca dos o tres veces `SND0_EXPLOSION_A`/`_B`.

Trampas:

- **RAM de la SPU (512 KB)**: en LEVEL, de 0x1010 a 0xB00F la música y desde 0xB010 los bancos, uno tras otro. Si un banco
  no cabe (`g_SpuAllocNext + size > 0x7FFFF`), `Sound_LoadBank` llama a `Fatal_ShowCode(5, 0x10)`.
- **8 bancos y 23 voces**: `Sound_Play` rechaza `bank >= 8`; sin voz libre, el sonido no suena (no se roba ninguna).
- **La voz 0 es la música**: `Sound_StopVoice` y `Sound_FindFreeVoice` no la tocan. `PlaySfx0` (solo LEVEL) toca en ella
  (`SND0_M9L4_START` en `InitNewLife`, misión 9 nivel 4, antes de que arranque la música).
- **Música y compartimentos**: quitar la música de un nivel deja sin lecturas el flujo 0 (ver «Flujo»).
- **Callbacks**: `Music_Stop` repone `g_SavedSpuTransferCb` y `g_SavedSpuIrqCb`, que nadie escribe (valen 0): deja la SPU
  sin callbacks.
- **Cola del locutor**: `SoundQueue_Push` no mira si la cola de 8 está llena.
- **SHELL**: `Vab_Load` reserva 0xA20 bytes para la cabecera y `Vab_Open` copia 0xA20 + 0x200 · `ps` (se sale del bloque
  con algún programa: comentario en el código). `Sfx_OpenBank` no marca ocupada la ranura (`g_BankSlotFree`): todo banco
  toma la 0, que basta porque la shell abre uno.
- **Puerto**: la SPU (libspu, libsnd) y el CD (libds) son clases `spu` y `cd` de [`plataforma.md`](plataforma.md); la
  música depende de la IRQ de la SPU y del callback de fin de transferencia, y los flujos del orden de los callbacks de
  `DsRead`.

## LEVEL y LEVEL2P

Los cuatro módulos (`sound.c`, `music.c`, `cd.c`, `delayed_sound.c`) son los de LEVEL. Cambia:

- **`Sound_CalcVolume`**: cada canal es de un jugador: el izquierdo según la distancia al jugador 1 (`g_pCameraObj`), el
  derecho al 2 (`g_pCameraObj2`), a mitad de volumen y sin reparto por la X; sin estéreo, el mayor en los dos.
- **Cola del locutor** (`SoundQueue_Push`, `SoundQueue_Update`; `MainLoop` llama a `SoundQueue_Update` en cada paso):
  toca el sonido siguiente cuando acaba el anterior (`g_SoundQueueVoice`) y pasa su retardo. La usan
  `AnnounceMatchStart`, `AnnounceLeader` y `Player_Taunt` (`src/level2p/player.c`).
- **Música**: `Level_SetState(1)` no hace nada; `InitNewLife` arranca siempre la pista de la misión y nivel de un jugador
  que corresponden al mapa.
- **Bancos**: además del `.TAF` del mapa, los de armas y personajes (ver «Datos del disco»).
- `PlaySfx0` no existe en LEVEL2P.

## Funciones

| función | archivo | qué hace |
|---|---|---|
| `Sound_Init` | [`sound.c`](../../src/level/sound.c) | arranca la SPU, vacía los bancos y reserva la música |
| `Sound_LoadBank` | [`sound.c`](../../src/level/sound.c) | sube un VAB a la SPU, copia sus tamaños y calcula el tono de cada muestra |
| `SoundBank_TonePitch` | [`sound.c`](../../src/level/sound.c) | tono de una muestra por la nota central del tono que la usa |
| `Sound_Free` / `Sound_FreeBanks` / `Sound_ResetBanks` | [`sound.c`](../../src/level/sound.c) | para las voces y suelta los bancos al soltar el nivel |
| `Sound_Play` | [`sound.c`](../../src/level/sound.c) | toca una muestra desde un objeto en la primera voz libre |
| `Sound_PlayOnVoice` | [`sound.c`](../../src/level/sound.c) | lo mismo en una voz dada (repetición de las voces en bucle) |
| `PlaySfx0` | [`sound.c`](../../src/level/sound.c) | como `Sound_Play`, en la voz 0 y con traza (solo LEVEL) |
| `Sound_StartVoice` | [`sound.c`](../../src/level/sound.c) | programa la voz de la SPU y la marca para arrancar |
| `Sound_Update` | [`sound.c`](../../src/level/sound.c) | cada fotograma: arranque, seguimiento, apagado, volumen |
| `Sound_CalcVolume` | [`sound.c`](../../src/level/sound.c) | volumen izquierdo y derecho de una voz |
| `Sound_DistVolume` / `Sound_ToListener` | [`sound.c`](../../src/level/sound.c) | curva de distancia y paso a los ejes de la cámara |
| `Sound_FadeOutObj` / `Sound_DetachObj` | [`sound.c`](../../src/level/sound.c) | apagar las voces de un objeto; dejarlas en su sitio al borrarlo |
| `Sound_StopVoice` / `Sound_KillVoice` / `Sound_StopAll` | [`sound.c`](../../src/level/sound.c) | parar voces |
| `SoundQueue_Push` / `SoundQueue_Update` | [`sound.c`](../../src/level/sound.c) | la cola del locutor (LEVEL2P) |
| `Music_AllocSpu` | [`music.c`](../../src/level/music.c) | reserva los dos medios búferes |
| `Music_Start` / `Music_Stop` | [`music.c`](../../src/level/music.c) | arrancar y parar la pista |
| `Music_OnIrq` / `Music_OnTransfer` | [`music.c`](../../src/level/music.c) | IRQ de la SPU y fin de transferencia |
| `Music_Rewind` / `Music_KeyOn` | [`music.c`](../../src/level/music.c) | volver al principio; encender la voz 0 con el volumen de las opciones |
| `CdStream_Open` / `CdStream_Read` / `CdStream_Refill` | [`cd.c`](../../src/level/cd.c) | los dos flujos del CD |
| `CdStream_OnRead` / `CdStream_Init` | [`cd.c`](../../src/level/cd.c) | callback de lectura que reanuda el flujo 0 |
| `FileList_Add` / `FileList_Find` | [`cd.c`](../../src/level/cd.c) | lista de archivos ya localizados en el CD |
| `Level_ReadOptions` | [`cd.c`](../../src/level/cd.c) | volumen, estéreo y demás opciones desde `g_GameOpts` |
| `DelayedSound_Create` / `DelayedSound_Update` | [`delayed_sound.c`](../../src/level/delayed_sound.c) | el sonido del casquillo |
| `SceneDef_LoadSoundBanks` | [`load_scene.c`](../../src/level/load_scene.c) | los bancos de un `.TAF` |
| `Level_SetState` | [`event.c`](../../src/level/event.c) | el guion arranca la música (estado 1) |
| `Snd_Init` / `Snd_Shutdown` | [`src/shell/sound.c`](../../src/shell/sound.c) | arranque y cierre de libsnd en la SHELL |
| `Sfx_LoadBank` / `Sfx_OpenBank` / `Sfx_CloseBank` | [`src/shell/sound.c`](../../src/shell/sound.c) | el banco de efectos de la SHELL |
| `Vab_Load` / `Vab_Open` / `Vab_TonePitch` | [`src/shell/sound.c`](../../src/shell/sound.c) | abrir un VAB en una ranura |
| `Sfx_AllocVoice` / `Sfx_KeyOn` | [`src/shell/sound.c`](../../src/shell/sound.c) | voz libre (12–23) y encenderla |
| `Snd_SetCdVolume` / `Snd_SetCdMix` | [`src/shell/sound.c`](../../src/shell/sound.c) | volumen y mezcla del CD |
| `Snd_ApplyOptions` / `Screen_PlaySfx` | [`src/shell/screen.c`](../../src/shell/screen.c) | opciones de sonido; tocar un sonido del banco |

## Para saber más

- Research: Z16 (sonido, nombres), Z17 (flujos de CD y música), Z18 (`Voice`), AL1 (`MusicStream`, `ObjDef.soundBank`),
  AM2 (`SoundBanks`), AO1 (`CdStream`, `SoundQueueEntry`), BW4 (lectura completa de sonido); SHELL: AB3, AB5 (`SfxBank`),
  AB7 (`SndState`), AG3 (`VabSlots`, constantes de `SpuVoiceAttr`).
- [`escena.md`](escena.md) (carga del nivel y compartimentos), [`efectos.md`](efectos.md), [`ia.md`](ia.md) (lo que oye
  la IA), [`dos_jugadores.md`](dos_jugadores.md), [`memoria.md`](memoria.md), [`plataforma.md`](plataforma.md).
