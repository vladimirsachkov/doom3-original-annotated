/*
===========================================================================

Doom 3 GPL Source Code
Copyright (C) 1999-2011 id Software LLC, a ZeniMax Media company.

This file is part of the Doom 3 GPL Source Code (?Doom 3 Source Code?).

Doom 3 Source Code is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Doom 3 Source Code is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Doom 3 Source Code.  If not, see <http://www.gnu.org/licenses/>.

In addition, the Doom 3 Source Code is also subject to certain additional terms. You should have received a copy of these additional terms immediately following the terms and conditions of the GNU General Public License which accompanied the Doom 3 Source Code.  If not, please request a copy in writing from id Software at the address below.

If you have questions concerning this license or the applicable additional terms, you may contact in writing id Software LLC, c/o ZeniMax Media Inc., Suite 120, Rockville, Maryland 20850 USA.

===========================================================================
*/
/*
=============================================================================
[EN] File overview (Anim.h): skeletal animation types and interfaces for the game.
     Declares animation channel constants (ALL/TORSO/LEGS/HEAD/EYELIDS), frame
     blending/command data, joint hierarchy descriptors and joint modifiers,
     frame command opcodes (script calls, sounds, melee/attack/missile, IK/clip/
     gravity toggles, etc.), anim flags, the model exporter interface, idMD5Anim
     (loaded .md5anim data with reference counting and frame sampling), idAnim
     (model animation entry with synced anims and frame commands), idDeclModelDef
     (model/skeleton declaration with joints, anims and skin), idAnimBlend (one
     playing animation slot with blending, rate, cycling and frame commands),
     idAnimator (per-entity animation state: channels, joint transforms, frame
     commands, AF ragdoll pose blending, save/restore) and idAnimManager (global
     cache of MD5 animations and joint names). Drives how every character,
     monster, weapon viewmodel and prop moves and animates in the game.
[RU] Обзор файла (Anim.h): типы и интерфейсы скелетной анимации игры. Объявляет
     константы каналов (ALL/TORSO/LEGS/HEAD/EYELIDS), данные смешивания кадров и
     команд кадров, описания иерархии суставов и модификаторы суставов, опкоды
     команд кадров (вызовы скриптов, звуки, melee/атака/ракеты, переключатели IK/
     клипа/гравитации и т.д.), флаги анимаций, интерфейс экспортёра моделей,
     idMD5Anim (загруженный .md5anim с подсчётом ссылок и выборкой кадров), idAnim
     (запись анимации модели с синхронными анимациями и командами кадров),
     idDeclModelDef (декларация модели/скелета с суставами, анимациями и скином),
     idAnimBlend (слот проигрываемой анимации со смешиванием, скоростью, циклами и
     командами кадров), idAnimator (состояние анимации сущности: каналы, трансформации
     суставов, команды кадров, смешивание AF-позы ragdoll, сохранение/загрузка) и
     idAnimManager (глобальный кэш MD5-анимаций и имён суставов). Управляет тем, как
     двигаются и анимируются персонажи, монстры, оружие и объекты в игре.
=============================================================================
*/
// [EN] Include guard for the animation header. / [RU] Страж включения заголовка анимации.
#ifndef __ANIM_H__
#define __ANIM_H__

//
// animation channels
// these can be changed by modmakers and licensees to be whatever they need.
// [EN] Number of independent animation channels per animator (5: ALL, TORSO, LEGS, HEAD, EYELIDS). / [RU] Число независимых каналов анимации у аниматора (5: ALL, TORSO, LEGS, HEAD, EYELIDS).
const int ANIM_NumAnimChannels		= 5;
// [EN] Maximum simultaneous animation blends kept per channel (3: current + fading-out ones). / [RU] Максимум одновременных смешиваемых анимаций на канал (3: текущая + затухающие).
const int ANIM_MaxAnimsPerChannel	= 3;
// [EN] Maximum synced MD5 animations that one idAnim can combine (3, e.g. torso/legs variants). / [RU] Максимум синхронных MD5-анимаций в одном idAnim (3, например варианты торса/ног).
const int ANIM_MaxSyncedAnims		= 3;

//
// animation channels.  make sure to change script/doom_defs.script if you add any channels, or change their order
//
// [EN] ANIMCHANNEL_ALL (0): whole-body animation channel, plays on all joints not driven by other channels. / [RU] ANIMCHANNEL_ALL (0): канал всего тела, управляет суставами, не занятыми другими каналами.
const int ANIMCHANNEL_ALL			= 0;
// [EN] ANIMCHANNEL_TORSO (1): upper-body/torso channel (aiming, weapon holds, torso overlays). / [RU] ANIMCHANNEL_TORSO (1): канал верхней части тела (прицеливание, оружие, наклоны торса).
const int ANIMCHANNEL_TORSO			= 1;
// [EN] ANIMCHANNEL_LEGS (2): lower-body/legs channel (walking/running while torso animates separately). / [RU] ANIMCHANNEL_LEGS (2): канал ног (ходьба/бег при отдельной анимации торса).
const int ANIMCHANNEL_LEGS			= 2;
// [EN] ANIMCHANNEL_HEAD (3): head channel (look-at, head turns, jaw/face animations). / [RU] ANIMCHANNEL_HEAD (3): канал головы (повороты, взгляд, анимации челюсти/лица).
const int ANIMCHANNEL_HEAD			= 3;
// [EN] ANIMCHANNEL_EYELIDS (4): eyelid channel (blinking/eye focus animations). / [RU] ANIMCHANNEL_EYELIDS (4): канал век (моргание/фокус глаз).
const int ANIMCHANNEL_EYELIDS		= 4;

// [EN] Original comment kept below: helper for converting MD5 24 frames-per-second frame numbers to milliseconds. / [RU] Оригинальный комментарий ниже: перевод номеров кадров MD5 (24 кадра/с) в миллисекунды.
// for converting from 24 frames per second to milliseconds
/* [EN] FRAME2MS: converts a 24-fps frame number to milliseconds (framenum * 1000 / 24); used for animation length/frame timing of MD5 anims. [RU] FRAME2MS: переводит номер кадра 24 кадр/с в миллисекунды (framenum * 1000 / 24); для длины анимации и тайминга кадров MD5. @param framenum [EN] Frame number / [RU] Номер кадра @return [EN] Time in ms / [RU] Время в мс */
ID_INLINE int FRAME2MS( int framenum ) {
	return ( framenum * 1000 ) / 24;
}

// [EN] Forward declarations of engine classes referenced by pointers in this header. / [RU] Предварительные объявления классов движка, на которые ссылаются указатели в заголовке.
class idRenderModel;
// [EN] Forward declaration: idAnimator holds per-entity animation state. / [RU] Предварительное объявление: idAnimator хранит состояние анимации сущности.
class idAnimator;
// [EN] Forward declaration: idAnimBlend is one playing animation slot. / [RU] Предварительное объявление: idAnimBlend — слот проигрываемой анимации.
class idAnimBlend;
// [EN] Forward declaration: script function descriptor used by frame commands. / [RU] Предварительное объявление: описание скриптовой функции для команд кадров.
class function_t;
// [EN] Forward declaration: idEntity owns an animator and receives frame commands. / [RU] Предварительное объявление: idEntity владеет аниматором и получает команды кадров.
class idEntity;
// [EN] Forward declaration: savegame writer used by Save methods. / [RU] Предварительное объявление: запись сохранения для методов Save.
class idSaveGame;
// [EN] Forward declaration: savegame reader used by Restore methods. / [RU] Предварительное объявление: чтение сохранения для методов Restore.
class idRestoreGame;

/*
====================
frameBlend_t
[EN] Describes which two MD5 animation frames are blended at a given time:
     cycleCount (completed wrap-arounds; 0 for clamped anims), frame1/frame2
     indexes and frontlerp/backlerp weights (sum to 1). Produced by
     idMD5Anim::ConvertTimeToFrame/GetFrameBlend and consumed by frame sampling.
[RU] Описывает, какие два кадра MD5-анимации смешиваются в данный момент:
     cycleCount (сколько раз анимация завершила цикл; 0 для зажима), индексы
     frame1/frame2 и веса frontlerp/backlerp (в сумме 1). Создаётся
     ConvertTimeToFrame/GetFrameBlend и используется выборкой кадров.
====================
*/
typedef struct {
	// [EN] Number of completed animation cycles (0 for clamped/non-looping anims). / [RU] Число завершённых циклов (0 для нециклических анимаций).
	int		cycleCount;	// how many times the anim has wrapped to the begining (0 for clamped anims)
	// [EN] Index of the first frame being blended from (0-based internal index). / [RU] Индекс первого смешиваемого кадра (внутренний 0-based).
	int		frame1;
	// [EN] Index of the second frame being blended to (wraps to 0 at loop end). / [RU] Индекс второго смешиваемого кадра (на петле переходит в 0).
	int		frame2;
	// [EN] Interpolation weight of frame1 (1 - backlerp). / [RU] Вес интерполяции frame1 (1 - backlerp).
	float	frontlerp;
	// [EN] Interpolation weight of frame2 (fractional time between frames). / [RU] Вес интерполяции frame2 (дробная доля времени между кадрами).
	float	backlerp;
} frameBlend_t;

/*
====================
jointAnimInfo_t
[EN] Per-joint animation metadata decoded from an MD5 anim: joint name index
     (into idAnimManager joint names), parent joint number, bit mask of animated
     components (ANIM_TX..ANIM_QZ) and start offset of this joint's components
     in frame data. Tells the sampler which values to overwrite per frame.
[RU] Метаданные анимации сустава из MD5: индекс имени сустава (в таблице
     idAnimManager), номер родительского сустава, битовая маска анимируемых
     компонентов (ANIM_TX..ANIM_QZ) и смещение компонентов сустава в данных кадра.
     Определяет, какие значения подменять при выборке кадра.
====================
*/
typedef struct {
	// [EN] Index of the joint's name in idAnimManager::jointnames (shared name table). / [RU] Индекс имени сустава в общей таблице idAnimManager::jointnames.
	int						nameIndex;
	// [EN] Index of the parent joint in the skeleton hierarchy (-1 for root). / [RU] Индекс родительского сустава в иерархии (-1 для корня).
	int						parentNum;
	// [EN] Bit mask of animated components for this joint (ANIM_TX/TY/TZ/QX/QY/QZ). / [RU] Битовая маска анимируемых компонентов сустава (ANIM_TX/TY/TZ/QX/QY/QZ).
	int						animBits;
	// [EN] First index of this joint's values inside idMD5Anim::componentFrames. / [RU] Первый индекс значений сустава в idMD5Anim::componentFrames.
	int						firstComponent;
} jointAnimInfo_t;

/*
====================
jointInfo_t
[EN] Per-joint model/appearance info: joint handle number (index into model
     joints), parent joint handle and animation channel that owns the joint
     (ANIMCHANNEL_*). Used to route channel animations to the right joints and
     to find parents for IK/AF pose.
[RU] Информация о суставе модели: номер-хэндл сустава (индекс в суставах модели),
     хэндл родителя и канал анимации, которому принадлежит сустав (ANIMCHANNEL_*).
     Используется для распределения анимаций по суставам и поиска родителей для IK/AF.
====================
*/
typedef struct {
	// [EN] Joint handle number (index in the model's joint list). / [RU] Номер-хэндл сустава (индекс в списке суставов модели).
	jointHandle_t			num;
	// [EN] Parent joint handle (kInvalidJoint for the root). / [RU] Хэндл родительского сустава (kInvalidJoint для корня).
	jointHandle_t			parentNum;
	// [EN] Animation channel index (ANIMCHANNEL_*) controlling this joint. / [RU] Индекс канала анимации (ANIMCHANNEL_*), управляющего суставом.
	int						channel;
} jointInfo_t;

//
// joint modifier modes.  make sure to change script/doom_defs.script if you add any, or change their order.
//
/* [EN] jointModTransform_t: how a manual joint modification is applied — JOINTMOD_NONE (off), JOINTMOD_LOCAL (adjust in joint local space), JOINTMOD_LOCAL_OVERRIDE (set in local space), JOINTMOD_WORLD (adjust in model space), JOINTMOD_WORLD_OVERRIDE (set in model space). Used by SetJointPos/SetJointAxis and ragdoll/AF pose code. [RU] jointModTransform_t: способ ручной модификации сустава — JOINTMOD_NONE (выкл), JOINTMOD_LOCAL (изменить в локальном пространстве), JOINTMOD_LOCAL_OVERRIDE (задать локально), JOINTMOD_WORLD (изменить в пространстве модели), JOINTMOD_WORLD_OVERRIDE (задать в пространстве модели). Для SetJointPos/SetJointAxis и AF-позы. */
typedef enum {
	JOINTMOD_NONE,				// no modification
	JOINTMOD_LOCAL,				// modifies the joint's position or orientation in joint local space
	JOINTMOD_LOCAL_OVERRIDE,	// sets the joint's position or orientation in joint local space
	JOINTMOD_WORLD,				// modifies joint's position or orientation in model space
	JOINTMOD_WORLD_OVERRIDE		// sets the joint's position or orientation in model space
} jointModTransform_t;

/*
====================
jointMod_t
[EN] One manual joint override stored by idAnimator: target joint handle,
     desired rotation matrix and position, and separate transform modes for
     position and axis. Applied after animation sampling so scripts, ragdolls,
     weapon aiming or IK can pose individual joints (e.g. head look-at, hands).
[RU] Одна ручная модификация сустава в idAnimator: хэндл сустава, желаемые
     матрица поворота и позиция, отдельные режимы для позиции и оси. Применяется
     после выборки анимации, позволяя скриптам, ragdoll, прицеливанию или IK
     задавать позы отдельных суставов (поворот головы, руки и т.п.).
====================
*/
typedef struct {
	// [EN] Handle of the joint being modified. / [RU] Хэндл модифицируемого сустава.
	jointHandle_t			jointnum;
	// [EN] Desired rotation matrix (orientation) for the joint. / [RU] Желаемая матрица поворота сустава.
	idMat3					mat;
	// [EN] Desired position (offset) for the joint. / [RU] Желаемая позиция (смещение) сустава.
	idVec3					pos;
	// [EN] How pos is applied (local/world adjust or override). / [RU] Как применяется pos (локально/в мире, изменить или задать).
	jointModTransform_t		transform_pos;
	// [EN] How mat is applied (local/world adjust or override). / [RU] Как применяется mat (локально/в мире, изменить или задать).
	jointModTransform_t		transform_axis;
} jointMod_t;

// [EN] ANIM_TX/TY/TZ bit flags: which translation components are animated by an MD5 anim joint. / [RU] Биты ANIM_TX/TY/TZ: какие компоненты смещения анимируются у сустава MD5.
#define	ANIM_TX				BIT( 0 )
#define	ANIM_TY				BIT( 1 )
#define	ANIM_TZ				BIT( 2 )
// [EN] ANIM_QX/QY/QZ bit flags: which quaternion components are animated by an MD5 anim joint. / [RU] Биты ANIM_QX/QY/QZ: какие компоненты кватерниона анимируются у сустава MD5.
#define	ANIM_QX				BIT( 3 )
#define	ANIM_QY				BIT( 4 )
#define	ANIM_QZ				BIT( 5 )

/*
====================
frameCommandType_t
[EN] Opcodes of animation frame commands (events triggered when an animation
     passes a frame marked by 'frameCommand' in the model definition). Grouped
     list: FC_SCRIPTFUNCTION / FC_SCRIPTFUNCTIONOBJECT call script functions;
     FC_EVENTFUNCTION calls an entity event; FC_SOUND, FC_SOUND_VOICE, FC_SOUND_VOICE2,
     FC_SOUND_BODY, FC_SOUND_BODY2, FC_SOUND_BODY3, FC_SOUND_WEAPON, FC_SOUND_ITEM,
     FC_SOUND_GLOBAL, FC_SOUND_CHATTER play sounds on different channels; FC_SKIN
     switches the model skin; FC_TRIGGER triggers named entities;
     FC_TRIGGER_SMOKE_PARTICLE spawns smoke at a joint; FC_MELEE performs melee
     attack; FC_DIRECTDAMAGE applies direct damage; FC_BEGINATTACK/FC_ENDATTACK
     bracket attack swing; FC_MUZZLEFLASH shows muzzle flash; FC_CREATEMISSILE /
     FC_LAUNCHMISSILE / FC_FIREMISSILEATTARGET create/launch/fire projectiles;
     FC_FOOTSTEP / FC_LEFTFOOT / FC_RIGHTFOOT mark foot contacts and sounds;
     FC_ENABLE_EYE_FOCUS / FC_DISABLE_EYE_FOCUS toggle eye tracking; FC_FX spawns
     an effect entity; FC_DISABLE_GRAVITY / FC_ENABLE_GRAVITY toggle gravity;
     FC_JUMP triggers jump; FC_ENABLE_CLIP / FC_DISABLE_CLIP toggle clipping;
     FC_ENABLE_WALK_IK / FC_DISABLE_WALK_IK and FC_ENABLE_LEG_IK /
     FC_DISABLE_LEG_IK toggle procedural IK; FC_RECORDDEMO starts demo recording;
     FC_AVIGAME triggers an aviGame/cinematic hook. These events synchronize
     attacks, sounds, damage, IK switches and effects with animation frames.
[RU] Опкоды команд кадров анимации (события при проходе кадра с 'frameCommand'
     в описании модели). Список: FC_SCRIPTFUNCTION / FC_SCRIPTFUNCTIONOBJECT вызывают
     скриптовые функции; FC_EVENTFUNCTION — событие сущности; FC_SOUND, FC_SOUND_VOICE,
     FC_SOUND_VOICE2, FC_SOUND_BODY, FC_SOUND_BODY2, FC_SOUND_BODY3, FC_SOUND_WEAPON,
     FC_SOUND_ITEM, FC_SOUND_GLOBAL, FC_SOUND_CHATTER проигрывают звуки по каналам;
     FC_SKIN меняет скин модели; FC_TRIGGER активирует именованные сущности;
     FC_TRIGGER_SMOKE_PARTICLE создаёт дым на суставе; FC_MELEE — удар вблизи;
     FC_DIRECTDAMAGE наносит прямой урон; FC_BEGINATTACK/FC_ENDATTACK ограничивают
     замах атаки; FC_MUZZLEFLASH показывает вспышку ствола; FC_CREATEMISSILE /
     FC_LAUNCHMISSILE / FC_FIREMISSILEATTARGET создают/запускают/наводят снаряды;
     FC_FOOTSTEP / FC_LEFTFOOT / FC_RIGHTFOOT отмечают шаги и звуки ног;
     FC_ENABLE_EYE_FOCUS / FC_DISABLE_EYE_FOCUS включают/выключают слежение глаз;
     FC_FX создаёт эффект; FC_DISABLE_GRAVITY / FC_ENABLE_GRAVITY переключают
     гравитацию; FC_JUMP запускает прыжок; FC_ENABLE_CLIP / FC_DISABLE_CLIP
     переключают клиппинг; FC_ENABLE_WALK_IK / FC_DISABLE_WALK_IK и FC_ENABLE_LEG_IK /
     FC_DISABLE_LEG_IK переключают процедурный IK; FC_RECORDDEMO запускает запись
     демо; FC_AVIGAME вызывает aviGame/кинематику. Эти события синхронизируют
     атаки, звуки, урон, IK и эффекты с кадрами анимации.
====================
*/
typedef enum {
	FC_SCRIPTFUNCTION,
	FC_SCRIPTFUNCTIONOBJECT,
	FC_EVENTFUNCTION,
	FC_SOUND,
	FC_SOUND_VOICE,
	FC_SOUND_VOICE2,
	FC_SOUND_BODY,
	FC_SOUND_BODY2,
	FC_SOUND_BODY3,
	FC_SOUND_WEAPON,
	FC_SOUND_ITEM,
	FC_SOUND_GLOBAL,
	FC_SOUND_CHATTER,
	FC_SKIN,
	FC_TRIGGER,
	FC_TRIGGER_SMOKE_PARTICLE,
	FC_MELEE,
	FC_DIRECTDAMAGE,
	FC_BEGINATTACK,
	FC_ENDATTACK,
	FC_MUZZLEFLASH,
	FC_CREATEMISSILE,
	FC_LAUNCHMISSILE,
	FC_FIREMISSILEATTARGET,
	FC_FOOTSTEP,
	FC_LEFTFOOT,
	FC_RIGHTFOOT,
	FC_ENABLE_EYE_FOCUS,
	FC_DISABLE_EYE_FOCUS,
	FC_FX,
	FC_DISABLE_GRAVITY,
	FC_ENABLE_GRAVITY,
	FC_JUMP,
	FC_ENABLE_CLIP,
	FC_DISABLE_CLIP,
	FC_ENABLE_WALK_IK,
	FC_DISABLE_WALK_IK,
	FC_ENABLE_LEG_IK,
	FC_DISABLE_LEG_IK,
	FC_RECORDDEMO,
	FC_AVIGAME
} frameCommandType_t;

/* [EN] frameLookup_t: maps one animation frame number to the first frameCommand_t index for that frame; commands for a frame occupy consecutive entries. Used by idAnim when firing frame commands. [RU] frameLookup_t: связывает номер кадра анимации с первым индексом frameCommand_t для этого кадра; команды кадра лежат подряд. Используется idAnim при срабатывании команд кадров. */
typedef struct {
	// [EN] Zero-based frame number this lookup entry refers to. / [RU] Номер кадра (с нуля), к которому относится запись.
	int						num;
	// [EN] Index of the first command for that frame in idAnim::frameCommands. / [RU] Индекс первой команды кадра в idAnim::frameCommands.
	int						firstCommand;
} frameLookup_t;

/* [EN] frameCommand_t: one parsed animation frame command: its opcode type, an optional dynamic string argument (idStr* owned by idAnim), and a union payload (soundShader/function/skin declaration pointer or integer index depending on type). Executed by idAnim/idAnimBlend CallFrameCommands during playback. [RU] frameCommand_t: одна разобранная команда кадра: тип-опкод, необязательный строковый аргумент (idStr*, принадлежит idAnim) и union-полезная нагрузка (указатель на soundShader/function/skin или индекс). Выполняется в CallFrameCommands при воспроизведении. */
typedef struct {
	// [EN] Command opcode type (FC_* enum). / [RU] Тип команды (opcode из FC_*).
	frameCommandType_t		type;
	// [EN] Optional string argument allocated for this command (e.g. sound name, entity name, function name); may be NULL. / [RU] Необязательный строковый аргумент (имя звука/сущности/функции); может быть NULL.
	idStr					*string;

	// [EN] Union of resolved payloads: only the member matching type is valid. / [RU] Union-полезная нагрузка: действителен только член, соответствующий type.
	union {
		// [EN] Sound shader for FC_SOUND* commands. / [RU] Звуковой шейдер для команд FC_SOUND*.
		const idSoundShader	*soundShader;
		// [EN] Script function pointer for script/event commands. / [RU] Указатель на скриптовую функцию для скриптовых/событийных команд.
		const function_t	*function;
		// [EN] Skin declaration for FC_SKIN commands. / [RU] Декларация скина для FC_SKIN.
		const idDeclSkin	*skin;
		// [EN] Generic integer payload/index for other commands. / [RU] Целочисленный индекс для прочих команд.
		int					index;
	};
} frameCommand_t;

/* [EN] animFlags_t: per-animation behavior bitfield — prevent_idle_override (idle anim won't replace it), random_cycle_start (start looping at random phase to desync characters), ai_no_turn (AI must not turn during anim), anim_turn (animation itself turns the entity). Affects monster movement and idle variety. [RU] animFlags_t: битовые флаги поведения анимации — prevent_idle_override (idle-анимация её не заменит), random_cycle_start (случайная фаза старта цикла для рассинхронизации персонажей), ai_no_turn (AI не поворачивается во время анимации), anim_turn (анимация сама поворачивает сущность). Влияет на движение монстров и разнообразие idle. */
typedef struct {
	// [EN] Bit: idle animations will not override this animation. / [RU] Бит: idle-анимация не перекроет эту анимацию.
	bool					prevent_idle_override		: 1;
	// [EN] Bit: looping animation starts at a random cycle phase. / [RU] Бит: циклическая анимация стартует со случайной фазы.
	bool					random_cycle_start			: 1;
	// [EN] Bit: AI should not turn the entity toward movement/target during this anim. / [RU] Бит: AI не поворачивает сущность к движению/цели во время анимации.
	bool					ai_no_turn					: 1;
	// [EN] Bit: the animation itself rotates the entity (turn anim). / [RU] Бит: анимация сама поворачивает сущность (turn-анимация).
	bool					anim_turn					: 1;
} animFlags_t;


/*
==============================================================================================

	idModelExport

==============================================================================================
*/

/*
====================
idModelExport
[EN] Developer tool interface for converting Maya source assets into MD5
     models/anims/cameras using the external MayaImport DLL. An exporter object
     holds one export job (commandLine/src/dest/force) and parses .def export
     sections; implemented in Anim_Import.cpp. Used by exportmodels/reexportmodels
     console commands and testmodel commands; affects which assets exist, not
     runtime gameplay logic.
[RU] Интерфейс инструмента разработчика для конвертации исходников Maya в
     MD5-модели/анимации/камеры через внешнюю DLL MayaImport. Объект экспортёра
     хранит одну задачу (commandLine/src/dest/force) и разбирает секции export в
     .def; реализация в Anim_Import.cpp. Используется консольными командами
     exportmodels/reexportmodels и testmodel; влияет на набор ассетов, не на
     игровую логику во время игры.
====================
*/
class idModelExport {
private:
	// [EN] Reset exporter fields (force, commandLine, src, dest) before a new export. / [RU] Сбрасывает поля экспортёра (force, commandLine, src, dest) перед новым экспортом.
	void					Reset( void );
	/* [EN] ParseOptions: parses one export entry's filename/options from a memory lexer (-sourcedir/-destdir/-dest, other flags forwarded). [RU] ParseOptions: разбирает имя файла/опции записи экспорта из lexer в памяти. @param lex [EN] Entry lexer / [RU] Lexer записи @return [EN] True on success / [RU] true при успехе */
	bool					ParseOptions( idLexer &lex );
	/* [EN] ParseExportSection: parses an 'export' section body (options/addoptions/mesh/anim/camera), runs conversions and returns success count. [RU] ParseExportSection: разбирает тело секции 'export' (options/addoptions/mesh/anim/camera), запускает конвертации и возвращает число успехов. @param parser [EN] Def parser / [RU] Парсер def @return [EN] Converted count / [RU] Число сконвертированных */
	int						ParseExportSection( idParser &parser );

	/* [EN] CheckMayaInstall: static check whether Maya registry key exists (Windows only; false elsewhere). [RU] CheckMayaInstall: статическая проверка наличия ключа Maya в реестре (только Windows; иначе false). @return [EN] True if Maya present / [RU] true если Maya есть */
	static bool				CheckMayaInstall( void );
	// [EN] LoadMayaDll: finds/loads MayaImport DLL, resolves entry points and initializes it. / [RU] LoadMayaDll: ищет/загружает DLL MayaImport, получает функции и инициализирует её.
	static void				LoadMayaDll( void );

	// [EN] ConvertMayaToMD5: checks timestamps/version/command line and runs the DLL conversion when needed. / [RU] ConvertMayaToMD5: проверяет время/версию/командную строку и запускает конвертацию DLL при необходимости.
	bool					ConvertMayaToMD5( void );
	// [EN] Static initialized flag: true after first Maya check/DLL load attempt. / [RU] Статический флаг initialized: true после первой попытки проверки Maya/загрузки DLL.
	static bool				initialized;

public:
	// [EN] Command-line string passed to Maya_ConvertModel (e.g. 'mesh src -dest dst -game game ...'). / [RU] Командная строка для Maya_ConvertModel (например, 'mesh src -dest dst -game game ...').
	idStr					commandLine;
	// [EN] Source Maya file path for the current export. / [RU] Путь исходного файла Maya текущего экспорта.
	idStr					src;
	// [EN] Destination MD5 file path for the current export. / [RU] Путь целевого MD5-файла текущего экспорта.
	idStr					dest;
	// [EN] Force re-export even if destination looks up to date. / [RU] Принудительно переэкспортировать даже при актуальном результате.
	bool					force;

	// [EN] Constructor: calls Reset to initialize an empty export job. / [RU] Конструктор: вызывает Reset для пустой задачи экспорта.
							idModelExport();

	// [EN] Static Shutdown: calls DLL cleanup, unloads DLL and clears cached pointers/error. / [RU] Статический Shutdown: очистка DLL, выгрузка DLL и сброс указателей/ошибки.
	static void				Shutdown( void );

	/* [EN] ExportDefFile: scans one .def file for export sections and converts their entries; returns converted count. [RU] ExportDefFile: сканирует .def-файл на секции export и конвертирует их; возвращает число ассетов. @param filename [EN] Def file / [RU] Файл def @return [EN] Converted count / [RU] Число ассетов */
	int						ExportDefFile( const char *filename );
	/* [EN] ExportModel: exports one Maya mesh to .md5mesh via the DLL; true on success. [RU] ExportModel: экспортирует меш Maya в .md5mesh через DLL; true при успехе. @param model [EN] Model file / [RU] Файл модели @return [EN] True on success / [RU] true при успехе */
	bool					ExportModel( const char *model );
	/* [EN] ExportAnim: exports one Maya animation to .md5anim via the DLL; true on success. [RU] ExportAnim: экспортирует анимацию Maya в .md5anim через DLL; true при успехе. @param anim [EN] Anim file / [RU] Файл анимации @return [EN] True on success / [RU] true при успехе */
	bool					ExportAnim( const char *anim );
	/* [EN] ExportModels: lists def files in pathname with extension and exports all of them; returns total converted count. [RU] ExportModels: перечисляет def-файлы в pathname с расширением и экспортирует их; возвращает общее число. @param pathname [EN] Directory / [RU] Каталог @param extension [EN] File extension / [RU] Расширение @return [EN] Converted count / [RU] Число ассетов */
	int						ExportModels( const char *pathname, const char *extension );
};

/*
==============================================================================================

	idMD5Anim

==============================================================================================
*/

/*
====================
idMD5Anim
[EN] Loaded MD5 animation asset (.md5anim): stores frame count/rate/length,
     joint hierarchy animation info, per-frame bounds, base joint pose, flat
     component tracks, name, total root motion delta and ref_count. Provides
     reference counting, reload, memory size, frame blending/sampling
     (interpolated/single frame) and origin/rotation/bounds queries per time and
     cycle count. This is the raw animation data driving all skeletal motion.
[RU] Загруженный ассет MD5-анимации (.md5anim): хранит число кадров/частоту/длину,
     инфо суставов, границы по кадрам, базовую позу, плоские дорожки компонентов,
     имя, суммарное смещение корня и ref_count. Поддерживает подсчёт ссылок,
     перезагрузку, размер памяти, смешивание/выборку кадров, а также запросы
     смещения/поворота/границ по времени и числу циклов. Это сырые данные, ведущие
     всё скелетное движение.
====================
*/
class idMD5Anim {
private:
	// [EN] Number of frames in the animation timeline. / [RU] Число кадров в анимации.
	int						numFrames;
	// [EN] Frame rate in frames per second (usually 24, MD5 standard). / [RU] Частота кадров в секунду (обычно 24, стандарт MD5).
	int						frameRate;
	// [EN] Animation length in milliseconds (FRAME2MS of last frame). / [RU] Длина анимации в миллисекундах (FRAME2MS последнего кадра).
	int						animLength;
	// [EN] Number of joints (skeleton bones) in the animation. / [RU] Число суставов (костей) в анимации.
	int						numJoints;
	// [EN] Total number of animated scalar components across all joints. / [RU] Общее число анимируемых скалярных компонентов по всем суставам.
	int						numAnimatedComponents;
	// [EN] Bounding box for each animation frame (for visibility/culling/bounds). / [RU] Габаритный бокс каждого кадра (для видимости/отсечения/границ).
	idList<idBounds>		bounds;
	// [EN] Per-joint animation metadata (name index, parent, animated bits, component offset). / [RU] Метаданные анимации каждого сустава (индекс имени, родитель, биты, смещение).
	idList<jointAnimInfo_t>	jointInfo;
	// [EN] Base/default pose (local joint quaternions + translations) from the anim header. / [RU] Базовая поза (локальные кватернионы и смещения суставов) из заголовка анимации.
	idList<idJointQuat>		baseFrame;
	// [EN] Flat array of animated component values for all frames (frame-major storage). / [RU] Плоский массив значений анимируемых компонентов по всем кадрам.
	idList<float>			componentFrames;
	// [EN] Animation resource name/filename used for reload and hashing. / [RU] Имя/файл анимации для перезагрузки и хэширования.
	idStr					name;
	// [EN] Total root movement delta vector of the animation (for movement prediction). / [RU] Суммарное смещение корня анимации (для предсказания движения).
	idVec3					totaldelta;
	// [EN] Reference count of idAnim owners using this animation; freed when unused. / [RU] Счётчик ссылок из idAnim; освобождается, когда не используется.
	mutable int				ref_count;

public:
	/* [EN] Constructor: sets zero frames/joints, 24 fps frame rate, zero delta and ref_count=0. [RU] Конструктор: обнуляет кадры/суставы, ставит 24 к/с, нулевое смещение и ref_count=0. */
							idMD5Anim();
	// [EN] Destructor: calls Free to release animation arrays. / [RU] Деструктор: вызывает Free для освобождения массивов.
							~idMD5Anim();

	// [EN] Free: clears frame/joint counts, name, delta and data arrays (resets to empty state). / [RU] Free: очищает счётчики, имя, смещение и массивы данных (пустое состояние).
	void					Free( void );
	// [EN] Reload: reloads the animation from disk using its stored name (for animated reload command). / [RU] Reload: перезагружает анимацию с диска по сохранённому имени (команда перезагрузки).
	bool					Reload( void );
	// [EN] Allocated: returns memory used by dynamic arrays/strings for diagnostics. / [RU] Allocated: возвращает память динамических массивов/строк для диагностики.
	size_t					Allocated( void ) const;
	// [EN] Size: returns sizeof(*this) plus Allocated() as total estimated memory. / [RU] Size: возвращает sizeof(*this) плюс Allocated() как общую оценку памяти.
	size_t					Size( void ) const { return sizeof( *this ) + Allocated(); };
	/* [EN] LoadAnim: parses an .md5anim file (version check, frame rate, joints, bounds, baseframe, frames); false on load error. [RU] LoadAnim: разбирает .md5anim (проверка версии, частота, суставы, границы, baseframe, кадры); false при ошибке. @param filename [EN] Animation file / [RU] Файл анимации @return [EN] True on success / [RU] true при успехе */
	bool					LoadAnim( const char *filename );

	// [EN] IncreaseRefs: increments reference count (called by idAnim when it references this anim). / [RU] IncreaseRefs: увеличивает счётчик ссылок (вызывается idAnim).
	void					IncreaseRefs( void ) const;
	// [EN] DecreaseRefs: decrements reference count (when idAnim releases it). / [RU] DecreaseRefs: уменьшает счётчик ссылок (когда idAnim отпускает анимацию).
	void					DecreaseRefs( void ) const;
	// [EN] NumRefs: returns current reference count (used by FlushUnusedAnims). / [RU] NumRefs: возвращает текущий счётчик ссылок (для FlushUnusedAnims).
	int						NumRefs( void ) const;

	/* [EN] CheckModelHierarchy: verifies the render model's joint hierarchy matches this animation's joint names/parents (debug warnings). [RU] CheckModelHierarchy: проверяет соответствие иерархии суставов модели и анимации (предупреждения). @param model [EN] Render model / [RU] Модель рендера */
	void					CheckModelHierarchy( const idRenderModel *model ) const;
	/* [EN] GetInterpolatedFrame: samples and blends frame.frame1/frame2 into output joint quats using index mapping and front/back lerp; core animation sampling. [RU] GetInterpolatedFrame: смешивает кадры frame1/frame2 в массив поз суставов по индексам и lerp-весам; основная выборка анимации. @param frame [EN] Frame blend / [RU] Смешивание кадров @param joints [EN] Output joints / [RU] Выходные позы @param index [EN] Joint mapping / [RU] Карта суставов @param numIndexes [EN] Count / [RU] Число */
	void					GetInterpolatedFrame( frameBlend_t &frame, idJointQuat *joints, const int *index, int numIndexes ) const;
	/* [EN] GetSingleFrame: fills output joint quats from one 0-based frame (no interpolation), e.g. for AF pose base frame. [RU] GetSingleFrame: заполняет позы суставов одним кадром (0-based, без интерполяции), например для AF-позы. @param framenum [EN] Frame index / [RU] Номер кадра @param joints [EN] Output joints / [RU] Выходные позы @param index [EN] Joint mapping / [RU] Карта @param numIndexes [EN] Count / [RU] Число */
	void					GetSingleFrame( int framenum, idJointQuat *joints, const int *index, int numIndexes ) const;
	// [EN] Length: returns animation duration in milliseconds. / [RU] Length: возвращает длительность анимации в миллисекундах.
	int						Length( void ) const;
	// [EN] NumFrames: returns number of frames. / [RU] NumFrames: возвращает число кадров.
	int						NumFrames( void ) const;
	// [EN] NumJoints: returns number of joints. / [RU] NumJoints: возвращает число суставов.
	int						NumJoints( void ) const;
	// [EN] TotalMovementDelta: returns total root displacement vector of the animation. / [RU] TotalMovementDelta: возвращает суммарное смещение корня анимации.
	const idVec3			&TotalMovementDelta( void ) const;
	// [EN] Name: returns animation resource name/filename. / [RU] Name: возвращает имя/файл анимации.
	const char				*Name( void ) const;

	/* [EN] GetFrameBlend: sets frameBlend_t for a specific 1-based frame number (clamped); no interpolation between frames. [RU] GetFrameBlend: заполняет frameBlend_t для заданного 1-based номера кадра (с зажимом), без интерполяции. @param framenum [EN] 1-based frame / [RU] Кадр с 1 @param frame [EN] Output blend / [RU] Выходное смешивание */
	void					GetFrameBlend( int framenum, frameBlend_t &frame ) const;	// frame 1 is first frame
	/* [EN] ConvertTimeToFrame: converts time (ms) and optional cycle count into frame1/frame2 + lerp weights + cycleCount; handles clamping at cyclecount. [RU] ConvertTimeToFrame: переводит время (мс) и число циклов в frame1/frame2 + веса + cycleCount; зажимает на cyclecount. @param time [EN] Time ms / [RU] Время мс @param cyclecount [EN] Limit cycles (0=loop) / [RU] Лимит циклов @param frame [EN] Output blend / [RU] Смешивание */
	void					ConvertTimeToFrame( int time, int cyclecount, frameBlend_t &frame ) const;

	/* [EN] GetOrigin: interpolates root movement offset at currentTime/cyclecount for movement tracking. [RU] GetOrigin: интерполирует смещение корня на currentTime/cyclecount для отслеживания движения. @param offset [EN] Output offset / [RU] Смещение @param currentTime [EN] Time ms / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы */
	void					GetOrigin( idVec3 &offset, int currentTime, int cyclecount ) const;
	/* [EN] GetOriginRotation: interpolates root rotation quaternion at time/cyclecount (e.g. turning attacks). [RU] GetOriginRotation: интерполирует кватернион поворота корня на time/cyclecount. @param rotation [EN] Output quat / [RU] Кватернион @param time [EN] Time ms / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы */
	void					GetOriginRotation( idQuat &rotation, int time, int cyclecount ) const;
	/* [EN] GetBounds: interpolates animation bounding box at currentTime/cyclecount. [RU] GetBounds: интерполирует габариты анимации на currentTime/cyclecount. @param bounds [EN] Output bounds / [RU] Границы @param currentTime [EN] Time ms / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы */
	void					GetBounds( idBounds &bounds, int currentTime, int cyclecount ) const;
};

/*
==============================================================================================

	idAnim

==============================================================================================
*/

/*
====================
idAnim
[EN] One named animation of a model definition: combines up to
     ANIM_MaxSyncedAnims MD5 animations (synchronized variants), keeps display
     name/real full name, frame command lookup and commands, and anim flags. It
     is the unit scripts/AI refer to by name (e.g. 'walk', 'attack_melee');
     dispatches origin/bounds/frame commands for all synced anims.
[RU] Одна именованная анимация модели: объединяет до ANIM_MaxSyncedAnims
     MD5-анимаций (синхронные варианты), хранит имя/полное имя, таблицу и команды
     кадров, флаги. Это единица, на которую ссылаются скрипты/AI по имени
     (например, 'walk', 'attack_melee'); обрабатывает смещение/границы/команды для
     всех синхронных анимаций.
====================
*/
class idAnim {
private:
	// [EN] Owning model definition declaration (skeleton/model this anim belongs to). / [RU] Декларация модели-владельца (скелет/модель, к которой относится анимация).
	const class idDeclModelDef	*modelDef;
	// [EN] Array of up to 3 synchronized MD5 animations (first is primary). / [RU] Массив до 3 синхронных MD5-анимаций (первая — основная).
	const idMD5Anim				*anims[ ANIM_MaxSyncedAnims ];
	// [EN] Number of valid entries in anims[] (1..ANIM_MaxSyncedAnims). / [RU] Число действительных записей в anims[] (1..ANIM_MaxSyncedAnims).
	int							numAnims;
	// [EN] Short animation name used for lookups (e.g. 'walk'). / [RU] Короткое имя анимации для поиска (например, 'walk').
	idStr						name;
	// [EN] Real/full source name (e.g. 'walk_1' or file-derived name) uniquely identifying it. / [RU] Полное исходное имя (например, 'walk_1'), однозначно идентифицирующее анимацию.
	idStr						realname;
	// [EN] Sorted map of frames that have commands to their first command index. / [RU] Таблица кадров с командами к индексу первой команды.
	idList<frameLookup_t>		frameLookup;
	// [EN] Flat list of all frame commands of this animation (owned strings). / [RU] Плоский список всех команд кадров анимации (строки принадлежат ей).
	idList<frameCommand_t>		frameCommands;
	// [EN] Behavior flags (idle override, random cycle start, AI turn control). / [RU] Флаги поведения (перекрытие idle, случайный старт, поворот AI).
	animFlags_t					flags;

public:
	// [EN] Constructor: creates an empty animation entry. / [RU] Конструктор: пустая запись анимации.
								idAnim();
	/* [EN] Copy constructor: duplicates another idAnim for another model def, sharing MD5 anims with increased refs. [RU] Копирующий конструктор: копирует idAnim для другой модели, разделяя MD5-анимации с увеличением ссылок. @param modelDef [EN] Owning model def / [RU] Модель @param anim [EN] Source anim / [RU] Исходная анимация */
								idAnim( const idDeclModelDef *modelDef, const idAnim *anim );
	// [EN] Destructor: releases MD5 anim references and deletes command strings. / [RU] Деструктор: освобождает ссылки на MD5-анимации и удаляет строки команд.
								~idAnim();

	/* [EN] SetAnim: assigns model def, names, synced md5 anims (adjusting refcounts) and clears old commands/flags. [RU] SetAnim: задаёт модель, имена, синхронные md5-анимации (со счётчиками ссылок) и сбрасывает старые команды/флаги. @param modelDef [EN] Model / [RU] Модель @param sourcename [EN] Full name / [RU] Полное имя @param animname [EN] Short name / [RU] Короткое имя @param num [EN] Anim count / [RU] Число @param md5anims [EN] MD5 anims / [RU] MD5-анимации */
	void						SetAnim( const idDeclModelDef *modelDef, const char *sourcename, const char *animname, int num, const idMD5Anim *md5anims[ ANIM_MaxSyncedAnims ] );
	// [EN] Name: returns short animation name. / [RU] Name: возвращает короткое имя анимации.
	const char					*Name( void ) const;
	// [EN] FullName: returns full/real animation name. / [RU] FullName: возвращает полное/реальное имя анимации.
	const char					*FullName( void ) const;
	/* [EN] MD5Anim: returns the num-th synchronized MD5 animation pointer (or NULL if out of range). [RU] MD5Anim: возвращает указатель на num-ю синхронную MD5-анимацию (или NULL). @param num [EN] Index / [RU] Индекс @return [EN] MD5 anim pointer / [RU] Указатель анимации */
	const idMD5Anim				*MD5Anim( int num ) const;
	// [EN] ModelDef: returns owning model definition declaration. / [RU] ModelDef: возвращает декларацию модели-владельца.
	const idDeclModelDef		*ModelDef( void ) const;
	// [EN] Length: returns animation length in ms (from first MD5 anim). / [RU] Length: длина анимации в мс (по первой MD5-анимации).
	int							Length( void ) const;
	// [EN] NumFrames: returns number of frames (from first MD5 anim). / [RU] NumFrames: число кадров (по первой MD5-анимации).
	int							NumFrames( void ) const;
	// [EN] NumAnims: returns number of synchronized MD5 animations in this entry. / [RU] NumAnims: число синхронных MD5-анимаций в записи.
	int							NumAnims( void ) const;
	// [EN] TotalMovementDelta: returns total root delta of first MD5 anim. / [RU] TotalMovementDelta: суммарное смещение корня первой MD5-анимации.
	const idVec3				&TotalMovementDelta( void ) const;
	/* [EN] GetOrigin: gets root movement offset for synced animation animNum at time/cyclecount; false if invalid. [RU] GetOrigin: смещение корня для синхронной анимации animNum на time/cyclecount; false если нет. @param offset [EN] Output / [RU] Выход @param animNum [EN] Sync index / [RU] Индекс @param time [EN] Time / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы @return [EN] True if valid / [RU] true если есть */
	bool						GetOrigin( idVec3 &offset, int animNum, int time, int cyclecount ) const;
	/* [EN] GetOriginRotation: gets root rotation quat for animation animNum at currentTime/cyclecount; false if no rotation track. [RU] GetOriginRotation: поворот корня анимации animNum на currentTime/cyclecount; false если нет. @param rotation [EN] Output / [RU] Выход @param animNum [EN] Sync index / [RU] Индекс @param currentTime [EN] Time / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы @return [EN] True if valid / [RU] true если есть */
	bool						GetOriginRotation( idQuat &rotation, int animNum, int currentTime, int cyclecount ) const;
	/* [EN] GetBounds: accumulates bounds of all synced anims at time/cyclecount; false if none. [RU] GetBounds: суммирует границы всех синхронных анимаций на time/cyclecount; false если нет. @param bounds [EN] Output / [RU] Выход @param animNum [EN] Unused/primary index / [RU] Индекс @param time [EN] Time / [RU] Время @param cyclecount [EN] Cycles / [RU] Циклы @return [EN] True if got bounds / [RU] true если есть */
	bool						GetBounds( idBounds &bounds, int animNum, int time, int cyclecount ) const;
	/* [EN] AddFrameCommand: parses one frameCommand line from src (at framenum) using def/dict args, stores it in frameLookup/frameCommands; returns error string or NULL on success. [RU] AddFrameCommand: разбирает строку frameCommand из src (кадр framenum) с def, сохраняет в frameLookup/frameCommands; возвращает текст ошибки или NULL. @param modelDef [EN] Model def / [RU] Модель @param framenum [EN] Frame / [RU] Кадр @param src [EN] Lexer / [RU] Lexer @param def [EN] Entity def for lookups / [RU] Def сущности @return [EN] Error or NULL / [RU] Ошибка или NULL */
	const char					*AddFrameCommand( const class idDeclModelDef *modelDef, int framenum, idLexer &src, const idDict *def );
	/* [EN] CallFrameCommands: triggers all frame commands between from and to time (handling loop wraps) on entity ent (sounds, attacks, scripts, IK toggles). [RU] CallFrameCommands: запускает все команды кадров между временем from и to (с учётом петли) на сущности ent (звуки, атаки, скрипты, IK). @param ent [EN] Target entity / [RU] Сущность @param from [EN] From time / [RU] С @param to [EN] To time / [RU] По */
	void						CallFrameCommands( idEntity *ent, int from, int to ) const;
	// [EN] HasFrameCommands: returns true if this animation has at least one frame command. / [RU] HasFrameCommands: true, если у анимации есть хотя бы одна команда кадра.
	bool						HasFrameCommands( void ) const;

	// [EN] Original comment below: finds first zero-based frame containing framecommand; returns -1 if not found and outputs pointer to command. / [RU] Оригинальный комментарий ниже: ищет первый кадр (с нуля) с командой framecommand; возвращает -1 и выходной указатель на команду.
								// returns first frame (zero based) that command occurs.  returns -1 if not found.
	/* [EN] FindFrameForFrameCommand: searches for the first frame with a given command opcode (e.g. to sync AI with attack frame); returns frame index or -1. [RU] FindFrameForFrameCommand: ищет первый кадр с данным опкодом (например, синхронизация AI с кадром атаки); возвращает кадр или -1. @param framecommand [EN] Command type / [RU] Тип команды @param command [EN] Optional output command / [RU] Выходная команда @return [EN] Frame or -1 / [RU] Кадр или -1 */
	int							FindFrameForFrameCommand( frameCommandType_t framecommand, const frameCommand_t **command ) const;
	/* [EN] SetAnimFlags: stores behavior flags (idle override, random cycle start, turn control). [RU] SetAnimFlags: задаёт флаги поведения (перекрытие idle, случайный старт, поворот). @param animflags [EN] Flags / [RU] Флаги */
	void						SetAnimFlags( const animFlags_t &animflags );
	// [EN] GetAnimFlags: returns animation behavior flags. / [RU] GetAnimFlags: возвращает флаги поведения анимации. / @return [EN] Flags / [RU] Флаги
	const animFlags_t			&GetAnimFlags( void ) const;
};

/*
==============================================================================================

	idDeclModelDef

==============================================================================================
*/

/*
====================
idDeclModelDef
[EN] Model definition declaration (DECL_MODELDEF, .def 'model' block): parses
     the render model name, default skin, skeleton joints (with parents and
     animation channel assignment) and animation list (names, synced MD5 anims,
     frame commands). Provides joint lookup, channel joint lists, default
     pose/skin, model handle, setup of joint transforms and animation lookup
     (specific or random variant). Every animated entity/monster/weapon uses its
     idDeclModelDef through idAnimator to render and animate.
[RU] Декларация описания модели (DECL_MODELDEF, блок 'model' в .def): разбирает
     имя модели рендера, скин по умолчанию, суставы скелета (родителей и каналы
     анимации) и список анимаций (имена, синхронные MD5, команды кадров). Даёт
     поиск суставов, списки суставов канала, базовую позу/скин, хэндл модели,
     настройку матриц суставов и поиск анимаций (конкретную или случайный вариант).
     Каждая анимируемая сущность/монстр/оружие использует свою idDeclModelDef через
     idAnimator для отрисовки и анимации.
====================
*/
class idDeclModelDef : public idDecl {
public:
	// [EN] Constructor: initializes model def fields (offset, lists, modelHandle, skin). / [RU] Конструктор: инициализирует поля описания модели (offset, списки, modelHandle, skin).
								idDeclModelDef();
	// [EN] Destructor: releases anims, joints, model handle and data. / [RU] Деструктор: освобождает анимации, суставы, хэндл модели и данные.
								~idDeclModelDef();

	// [EN] Size: virtual memory estimate for this declaration (base + allocated data). / [RU] Size: виртуальная оценка памяти декларации (база + данные).
	virtual size_t				Size( void ) const;
	// [EN] DefaultDefinition: returns default text for a missing model def declaration. / [RU] DefaultDefinition: текст по умолчанию для отсутствующей декларации модели.
	virtual const char *		DefaultDefinition( void ) const;
	/* [EN] Parse: parses the model definition text (model, skin, anim blocks, joints, offset); rebuilds skeleton data. [RU] Parse: разбирает текст описания модели (model, skin, anim, суставы, offset); пересобирает данные скелета. @param text [EN] Text / [RU] Текст @param textLength [EN] Length / [RU] Длина @return [EN] True on success / [RU] true при успехе */
	virtual bool				Parse( const char *text, const int textLength );
	// [EN] FreeData: frees parsed joints/anims/skin/model handle data before reload/destruction. / [RU] FreeData: освобождает разобранные суставы/анимации/скин/модель перед перезагрузкой/уничтожением.
	virtual void				FreeData( void );

	// [EN] Touch: forces the render model declaration to be loaded/touched (keeps it alive in decl manager). / [RU] Touch: заставляет загрузить/отметить модель рендера (удерживает её в менеджере деклараций).
	void						Touch( void ) const;

	// [EN] GetDefaultSkin: returns the model's default skin declaration (or NULL). / [RU] GetDefaultSkin: возвращает скин модели по умолчанию (или NULL).
	const idDeclSkin *			GetDefaultSkin( void ) const;
	// [EN] GetDefaultPose: returns default pose joint quats array (from base model). / [RU] GetDefaultPose: возвращает массив базовых поз суставов.
	const idJointQuat *			GetDefaultPose( void ) const;
	/* [EN] SetupJoints: allocates joint matrices from model, applies default pose and current animation frame, computes frameBounds; optionally removes root origin offset. [RU] SetupJoints: выделяет матрицы суставов, применяет базовую позу и кадр анимации, считает frameBounds; может убрать смещение корня. @param numJoints [EN] Output count / [RU] Число @param jointList [EN] Output joints / [RU] Матрицы @param frameBounds [EN] Output bounds / [RU] Границы @param removeOriginOffset [EN] Remove root offset / [RU] Убрать смещение корня */
	void						SetupJoints( int *numJoints, idJointMat **jointList, idBounds &frameBounds, bool removeOriginOffset ) const;
	// [EN] ModelHandle: returns cached render model handle (loads model on demand). / [RU] ModelHandle: возвращает хэндл модели рендера (загружает по необходимости).
	idRenderModel *				ModelHandle( void ) const;
	/* [EN] GetJointList: resolves comma/space separated joint name patterns (wildcards, ranges) into joint handles; used for IK/head tracking. [RU] GetJointList: переводит список имён/шаблонов суставов (маски, диапазоны) в хэндлы; для IK/слежения головы. @param jointnames [EN] Pattern string / [RU] Строка имён @param jointList [EN] Output handles / [RU] Выходные хэндлы */
	void						GetJointList( const char *jointnames, idList<jointHandle_t> &jointList ) const;
	/* [EN] FindJoint: finds a joint by name and returns its jointInfo_t pointer (or NULL). [RU] FindJoint: ищет сустав по имени и возвращает указатель jointInfo_t (или NULL). @param name [EN] Joint name / [RU] Имя сустава @return [EN] Info pointer or NULL / [RU] Указатель или NULL */
	const jointInfo_t *			FindJoint( const char *name ) const;

	// [EN] NumAnims: returns number of animations defined on this model. / [RU] NumAnims: число анимаций, определённых для модели.
	int							NumAnims( void ) const;
	/* [EN] GetAnim(index): returns 1-based animation entry by index, or NULL out of range. [RU] GetAnim(index): возвращает анимацию по 1-based индексу, или NULL. @param index [EN] 1-based index / [RU] Индекс с 1 @return [EN] Anim pointer or NULL / [RU] Анимация или NULL */
	const idAnim *				GetAnim( int index ) const;
	/* [EN] GetSpecificAnim: finds anim by exact full name (strcmp); returns 1-based index or 0. [RU] GetSpecificAnim: ищет анимацию по точному полному имени; возвращает 1-based индекс или 0. @param name [EN] Full anim name / [RU] Полное имя @return [EN] Index or 0 / [RU] Индекс или 0 */
	int							GetSpecificAnim( const char *name ) const;
	/* [EN] GetAnim(name): finds anim by short name; if name ends with a digit uses specific variant, else picks randomly among same-named variants (cycle avoiding repeats). Returns 1-based index or 0. [RU] GetAnim(name): ищет анимацию по короткому имени; с цифрой на конце — конкретная, иначе случайный вариант среди одноимённых. Возвращает 1-based индекс или 0. @param name [EN] Short anim name / [RU] Имя @return [EN] Index or 0 / [RU] Индекс или 0 */
	int							GetAnim( const char *name ) const;
	/* [EN] HasAnim: returns true if the model has an animation matching name. [RU] HasAnim: true, если у модели есть анимация с таким именем. @param name [EN] Anim name / [RU] Имя анимации @return [EN] True if found / [RU] true если есть */
	bool						HasAnim( const char *name ) const;
	// [EN] GetSkin: returns current skin declaration for the model (default or assigned). / [RU] GetSkin: возвращает текущий скин модели (обычный или назначенный).
	const idDeclSkin *			GetSkin( void ) const;
	// [EN] GetModelName: returns the render model path/name string. / [RU] GetModelName: возвращает путь/имя модели рендера.
	const char *				GetModelName( void ) const;
	// [EN] Joints: returns list of jointInfo_t (handle, parent, channel) for all joints. / [RU] Joints: возвращает список jointInfo_t (хэндл, родитель, канал) всех суставов.
	const idList<jointInfo_t> &	Joints( void ) const;
	// [EN] JointParents: returns pointer to parent index array for joints. / [RU] JointParents: возвращает указатель на массив индексов родителей суставов.
	const int *					JointParents( void ) const;
	// [EN] NumJoints: returns total joint count. / [RU] NumJoints: общее число суставов.
	int							NumJoints( void ) const;
	/* [EN] GetJoint: returns jointInfo_t pointer for joint handle (or NULL if invalid). [RU] GetJoint: возвращает jointInfo_t по хэндлу сустава (или NULL). @param jointHandle [EN] Handle / [RU] Хэндл @return [EN] Info or NULL / [RU] Инфо или NULL */
	const jointInfo_t *			GetJoint( int jointHandle ) const;
	/* [EN] GetJointName: returns joint's name string by handle via global joint name table. [RU] GetJointName: возвращает имя сустава по хэндлу через глобальную таблицу имён. @param jointHandle [EN] Handle / [RU] Хэндл @return [EN] Name / [RU] Имя */
	const char *				GetJointName( int jointHandle ) const;
	/* [EN] NumJointsOnChannel: returns count of joints assigned to an animation channel; errors on invalid channel. [RU] NumJointsOnChannel: число суставов, назначенных каналу анимации; ошибка при неверном канале. @param channel [EN] Channel / [RU] Канал @return [EN] Joint count / [RU] Число суставов */
	int							NumJointsOnChannel( int channel ) const;
	/* [EN] GetChannelJoints: returns array of joint handles belonging to a channel (used when sampling an MD5 anim for that channel). [RU] GetChannelJoints: массив хэндлов суставов канала (для выборки MD5-анимации канала). @param channel [EN] Channel / [RU] Канал @return [EN] Handles array / [RU] Массив хэндлов */
	const int *					GetChannelJoints( int channel ) const;

	// [EN] GetVisualOffset: returns visual offset vector applied to the model (e.g. viewmodel/attachment offset). / [RU] GetVisualOffset: возвращает вектор визуального смещения модели (например, оружия/присоединения).
	const idVec3 &				GetVisualOffset( void ) const;

private:
	/* [EN] CopyDecl: copies another model def's data (used for default/override definitions). [RU] CopyDecl: копирует данные другого описания модели (для значений по умолчанию/переопределений). @param decl [EN] Source model def / [RU] Исходное описание */
	void						CopyDecl( const idDeclModelDef *decl );
	/* [EN] ParseAnim: parses one anim block (name, md5 anims, rate, options, frame commands) for the model. [RU] ParseAnim: разбирает блок anim (имя, md5-анимации, частоту, опции, команды кадров) модели. @param src [EN] Lexer / [RU] Lexer @param numDefaultAnims [EN] Existing anim count / [RU] Число анимаций @return [EN] True on success / [RU] true при успехе */
	bool						ParseAnim( idLexer &src, int numDefaultAnims );

private:
	// [EN] Visual offset of the model relative to the entity origin (also used for viewmodels). / [RU] Визуальное смещение модели относительно origin сущности (для оружия и т.п.).
	idVec3						offset;
	// [EN] List of joint appearance info (handle, parent, channel) for all skeleton joints. / [RU] Список информации о суставах (хэндл, родитель, канал) скелета.
	idList<jointInfo_t>			joints;
	// [EN] List of parent joint indices (parallel to joints) for hierarchy calculations. / [RU] Список индексов родительских суставов (параллельно joints) для иерархии.
	idList<int>					jointParents;
	// [EN] Per animation channel array of joint handles controlled by that channel (indexed ANIMCHANNEL_*). / [RU] Массив хэндлов суставов для каждого канала анимации (индекс ANIMCHANNEL_*).
	idList<int>					channelJoints[ ANIM_NumAnimChannels ];
	// [EN] Cached render model handle (idRenderModel); NULL until loaded. / [RU] Кэшированный хэндл модели рендера; NULL до загрузки.
	idRenderModel *				modelHandle;
	// [EN] Owned list of animation entries (idAnim*) defined on this model. / [RU] Список анимаций (idAnim*) модели.
	idList<idAnim *>			anims;
	// [EN] Default skin declaration applied to the model unless overridden per entity. / [RU] Скин модели по умолчанию (если не переопределён сущностью).
	const idDeclSkin *			skin;
};

/*
==============================================================================================

	idAnimBlend

==============================================================================================
*/

/*
====================
idAnimBlend
[EN] One animation slot inside an idAnimator channel: tracks model def, start/
     end times, time offset and playback rate, weight blending over time
     (blendStart/End values/duration), synced-animation weights, loop cycle limit,
     current frame and anim index, and allowMove/allowFrameCommands controls.
     Handles frame commands firing, sampling frame into joints, origin/delta
     blending for movement, adds bounds and supports save/restore. This is what
     makes walk/attack/idle transitions smooth and controls animation-driven
     sound/damage/movement events.
[RU] Один слот анимации в канале idAnimator: хранит описание модели, время начала/
     конца, смещение и скорость воспроизведения, плавное изменение веса
     (blendStart/End, длительность), веса синхронных анимаций, лимит циклов,
     текущий кадр и индекс анимации, флаги allowMove/allowFrameCommands.
     Запускает команды кадров, выбирает кадр в позы суставов, смешивает смещение/
     поворот для движения, добавляет границы и поддерживает сохранение/загрузку.
     Обеспечивает плавные переходы walk/attack/idle и события звука/урона/движения.
====================
*/
class idAnimBlend {
private:
	// [EN] Owning model definition whose animation list is referenced by animNum. / [RU] Описание модели-владельца, чей список анимаций используется.
	const class idDeclModelDef	*modelDef;
	// [EN] Game time (ms) when the animation slot started (affected by timeOffset). / [RU] Игровое время (мс) начала слота анимации (с учётом timeOffset).
	int							starttime;
	// [EN] Game time (ms) when the animation ends (0 = looping, -1 = never/stopped). / [RU] Игровое время окончания (0 — цикл, -1 — бесконечно/остановлено).
	int							endtime;
	// [EN] Time offset (ms) into the animation at start (used for random/synced phase). / [RU] Смещение времени (мс) внутрь анимации на старте (фаза синхронизации/случайности).
	int							timeOffset;
	// [EN] Playback speed multiplier (1.0 = normal, negative/other values vary by code). / [RU] Множитель скорости воспроизведения (1.0 — норма).
	float						rate;

	// [EN] Game time (ms) when the current weight blend started. / [RU] Игровое время (мс) начала текущего смешивания веса.
	int							blendStartTime;
	// [EN] Weight blend duration in milliseconds (0 = immediate weight change). / [RU] Длительность смешивания веса в мс (0 — мгновенно).
	int							blendDuration;
	// [EN] Weight value at blend start (0..1). / [RU] Значение веса в начале смешивания (0..1).
	float						blendStartValue;
	// [EN] Target weight value at blend end (0..1). / [RU] Целевой вес в конце смешивания (0..1).
	float						blendEndValue;

	// [EN] Weight of each synchronized animation variant (ANIM_MaxSyncedAnims); primary uses weight 1. / [RU] Вес каждого синхронного варианта анимации (ANIM_MaxSyncedAnims); основной — 1.
	float						animWeights[ ANIM_MaxSyncedAnims ];
	// [EN] Cycle count limit for the animation (short; 0/1 = play once/loop per play routines, -1 handled specially). / [RU] Лимит циклов анимации (short; 0/1 — один раз/цикл, -1 особым образом).
	short						cycle;
	// [EN] Current frame number at last update (short). / [RU] Текущий номер кадра при последнем обновлении (short).
	short						frame;
	// [EN] Index of the animation in modelDef->anims (short). / [RU] Индекс анимации в modelDef->anims (short).
	short						animNum;
	// [EN] If true, root motion/origin offset is allowed to move the entity. / [RU] Если true, смещение корня может двигать сущность.
	bool						allowMove;
	// [EN] If true, frame commands are invoked while playing (disabled for synced copies to avoid double triggers). / [RU] Если true, команды кадров выполняются (отключено у синхронных копий против дублей).
	bool						allowFrameCommands;

	// [EN] idAnimator is a friend and directly controls animator channel slots. / [RU] idAnimator — дружественный класс, управляет слотами каналов напрямую.
	friend class				idAnimator;

	/* [EN] Reset: resets the slot to an empty stopped state for a given model def (frame=0, animNum=0, weights/cycle). [RU] Reset: сбрасывает слот в пустое состояние для указанной модели (frame=0, animNum=0, веса/цикл). @param _modelDef [EN] Model def / [RU] Описание модели */
	void						Reset( const idDeclModelDef *_modelDef );
	/* [EN] CallFrameCommands: triggers commands occurring between fromtime and totime (handles loops) on entity ent. [RU] CallFrameCommands: выполняет команды кадров между fromtime и totime (с учётом циклов) на сущности ent. @param ent [EN] Entity / [RU] Сущность @param fromtime [EN] From / [RU] С @param totime [EN] To / [RU] По */
	void						CallFrameCommands( idEntity *ent, int fromtime, int totime ) const;
	/* [EN] SetFrame: sets the animation to a specific frame (paused pose) with optional blend; used for static poses. [RU] SetFrame: устанавливает анимацию на конкретный кадр (пауза) с необязательным смешиванием. @param modelDef [EN] Model / [RU] Модель @param animnum [EN] Anim index / [RU] Анимация @param frame [EN] Frame / [RU] Кадр @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание */
	void						SetFrame( const idDeclModelDef *modelDef, int animnum, int frame, int currenttime, int blendtime );
	/* [EN] CycleAnim: plays the animation looping for a given current time and blend; used for idle/walk cycles. [RU] CycleAnim: запускает анимацию циклом на заданное время и смешивание; для idle/ходьбы. @param modelDef [EN] Model / [RU] Модель @param animnum [EN] Anim index / [RU] Анимация @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание */
	void						CycleAnim( const idDeclModelDef *modelDef, int animnum, int currenttime, int blendtime );
	/* [EN] PlayAnim: plays the animation once (non-looping) with blend; used for attacks/pain/death. [RU] PlayAnim: проигрывает анимацию один раз (без цикла) со смешиванием; для атак/боли/смерти. @param modelDef [EN] Model / [RU] Модель @param animnum [EN] Anim index / [RU] Анимация @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание */
	void						PlayAnim( const idDeclModelDef *modelDef, int animnum, int currenttime, int blendtime );
	/* [EN] BlendAnim: samples and accumulates this slot's animation frame into blendFrame joints for a channel; returns true if it contributed and outputs combined blendWeight. [RU] BlendAnim: смешивает кадр анимации слота в позы blendFrame для канала; true если вклад есть и возвращает суммарный вес. @param currentTime [EN] Now / [RU] Сейчас @param channel [EN] Channel / [RU] Канал @param numJoints [EN] Joints / [RU] Суставы @param blendFrame [EN] Inout pose / [RU] Позы @param blendWeight [EN] Inout weight / [RU] Вес @param removeOrigin [EN] Remove root offset / [RU] Убрать корень @param overrideBlend [EN] Override / [RU] Перезапись @param printInfo [EN] Debug / [RU] Отладка @return [EN] True if blended / [RU] true если вложено */
	bool						BlendAnim( int currentTime, int channel, int numJoints, idJointQuat *blendFrame, float &blendWeight, bool removeOrigin, bool overrideBlend, bool printInfo ) const;
	/* [EN] BlendOrigin: accumulates root origin offset of the animation into blendPos with weight (movement of walking/running). [RU] BlendOrigin: добавляет смещение корня анимации в blendPos с весом (движение ходьбы/бега). @param currentTime [EN] Now / [RU] Сейчас @param blendPos [EN] Inout position / [RU] Позиция @param blendWeight [EN] Inout weight / [RU] Вес @param removeOriginOffset [EN] Remove root offset / [RU] Убрать смещение */
	void						BlendOrigin( int currentTime, idVec3 &blendPos, float &blendWeight, bool removeOriginOffset ) const;
	/* [EN] BlendDelta: accumulates root movement delta between fromtime and totime into blendDelta with weight. [RU] BlendDelta: добавляет дельту движения корня между fromtime и totime в blendDelta с весом. @param fromtime [EN] From / [RU] С @param totime [EN] To / [RU] По @param blendDelta [EN] Inout delta / [RU] Дельта @param blendWeight [EN] Weight / [RU] Вес */
	void						BlendDelta( int fromtime, int totime, idVec3 &blendDelta, float &blendWeight ) const;
	/* [EN] BlendDeltaRotation: accumulates root rotation delta between times into blendDelta quaternion (turning anims). [RU] BlendDeltaRotation: добавляет дельту поворота корня между временами в кватернион blendDelta (turn-анимации). @param fromtime [EN] From / [RU] С @param totime [EN] To / [RU] По @param blendDelta [EN] Inout quat / [RU] Кватернион @param blendWeight [EN] Weight / [RU] Вес */
	void						BlendDeltaRotation( int fromtime, int totime, idQuat &blendDelta, float &blendWeight ) const;
	/* [EN] AddBounds: expands bounds with this animation's frame bounds at currentTime; true if contributed. [RU] AddBounds: расширяет bounds границами кадра анимации на currentTime; true если добавлено. @param currentTime [EN] Now / [RU] Сейчас @param bounds [EN] Inout bounds / [RU] Границы @param removeOriginOffset [EN] Remove root / [RU] Убрать корень @return [EN] True if added / [RU] true если добавлено */
	bool						AddBounds( int currentTime, idBounds &bounds, bool removeOriginOffset ) const;

public:
	// [EN] Constructor: initializes an empty animation slot. / [RU] Конструктор: пустой слот анимации.
								idAnimBlend();
	/* [EN] Save: archives slot state (times, rates, weights, cycle, frame, animNum, flags) to savegame. [RU] Save: сохраняет состояние слота (времена, скорость, веса, цикл, кадр, флаги) в сохранение. @param savefile [EN] Save file / [RU] Файл сохранения */
	void						Save( idSaveGame *savefile ) const;
	/* [EN] Restore: restores slot state from savegame and relinks modelDef (or resets if anim invalid). [RU] Restore: восстанавливает слот из сохранения и привязывает modelDef. @param savefile [EN] Save file / [RU] Файл сохранения @param modelDef [EN] Model def / [RU] Описание модели */
	void						Restore( idRestoreGame *savefile, const idDeclModelDef *modelDef );
	// [EN] AnimName: returns short name of the playing animation (or empty string if none). / [RU] AnimName: короткое имя проигрываемой анимации (или пустая строка).
	const char					*AnimName( void ) const;
	// [EN] AnimFullName: returns full name of the playing animation (or empty). / [RU] AnimFullName: полное имя проигрываемой анимации (или пустое).
	const char					*AnimFullName( void ) const;
	/* [EN] GetWeight: returns current interpolated weight at currentTime (blend from start to end value). [RU] GetWeight: текущий интерполированный вес на currentTime (переход от начального к конечному). @param currenttime [EN] Time / [RU] Время @return [EN] Weight 0..1 / [RU] Вес 0..1 */
	float						GetWeight( int currenttime ) const;
	// [EN] GetFinalWeight: returns target weight of the current blend. / [RU] GetFinalWeight: целевой вес текущего смешивания.
	float						GetFinalWeight( void ) const;
	/* [EN] SetWeight: starts a weight blend from current weight to newweight over blendTime; if newweight is 0 sets endtime so the slot can finish. [RU] SetWeight: запускает переход веса от текущего к newweight за blendTime; при newweight=0 задаёт endtime для завершения слота. @param newweight [EN] Target weight / [RU] Целевой вес @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание мс */
	void						SetWeight( float newweight, int currenttime, int blendtime );
	// [EN] NumSyncedAnims: returns number of synchronized MD5 animations in the current idAnim (0 if none). / [RU] NumSyncedAnims: число синхронных MD5-анимаций текущего idAnim (0 если нет).
	int							NumSyncedAnims( void ) const;
	/* [EN] SetSyncedAnimWeight: sets weight for synchronized anim number num (clamped 0..1); false if num invalid. [RU] SetSyncedAnimWeight: задаёт вес синхронной анимации num (0..1); false при неверном num. @param num [EN] Sync anim index / [RU] Индекс @param weight [EN] Weight / [RU] Вес @return [EN] True if set / [RU] true если задано */
	bool						SetSyncedAnimWeight( int num, float weight );
	/* [EN] Clear: stops the animation immediately (clearTime=0 resets slot) or fades its weight to 0 over clearTime ms. [RU] Clear: останавливает анимацию сразу (clearTime=0 сброс слота) или плавно гасит вес до 0 за clearTime мс. @param currentTime [EN] Now / [RU] Сейчас @param clearTime [EN] Fade time ms / [RU] Время затухания */
	void						Clear( int currentTime, int clearTime );
	/* [EN] IsDone: returns true when a non-looping animation reached endtime or the blend weight finished fading to zero. [RU] IsDone: true, когда нециклическая анимация дошла до endtime или вес догас до нуля. @param currentTime [EN] Now / [RU] Сейчас @return [EN] True if finished / [RU] true если завершена */
	bool						IsDone( int currentTime ) const;
	/* [EN] FrameHasChanged: returns true if the animation frame differs from the last one at currentTime (used to skip redundant pose updates). [RU] FrameHasChanged: true, если кадр анимации на currentTime отличается от прошлого (пропуск лишних пересчётов позы). @param currentTime [EN] Now / [RU] Сейчас @return [EN] True if changed / [RU] true если изменился */
	bool						FrameHasChanged( int currentTime ) const;
	// [EN] GetCycleCount: returns the cycle limit/current cycle counter stored in the slot. / [RU] GetCycleCount: возвращает лимит/счётчик циклов слота.
	int							GetCycleCount( void ) const;
	/* [EN] SetCycleCount: sets how many cycles the animation should play. [RU] SetCycleCount: задаёт число циклов воспроизведения анимации. @param count [EN] Cycle count / [RU] Число циклов */
	void						SetCycleCount( int count );
	/* [EN] SetPlaybackRate: changes playback rate from currentTime, recomputing endtime so progress is preserved. [RU] SetPlaybackRate: меняет скорость воспроизведения с currentTime, пересчитывая endtime с сохранением прогресса. @param currentTime [EN] Now / [RU] Сейчас @param newRate [EN] New rate / [RU] Новая скорость */
	void						SetPlaybackRate( int currentTime, float newRate );
	// [EN] GetPlaybackRate: returns current playback speed multiplier. / [RU] GetPlaybackRate: возвращает текущую скорость воспроизведения.
	float						GetPlaybackRate( void ) const;
	/* [EN] SetStartTime: shifts start time of the slot (useful to offset animation phase); updates endtime accordingly. [RU] SetStartTime: смещает время старта слота (фаза анимации) и пересчитывает endtime. @param startTime [EN] New start time / [RU] Новое время старта */
	void						SetStartTime( int startTime );
	// [EN] GetStartTime: returns animation slot start time (game ms). / [RU] GetStartTime: время старта слота анимации (мс).
	int							GetStartTime( void ) const;
	// [EN] GetEndTime: returns animation slot end time (game ms; 0/-1 for looping/infinite). / [RU] GetEndTime: время конца слота (мс; 0/-1 для цикла/бесконечности).
	int							GetEndTime( void ) const;
	/* [EN] GetFrameNumber: returns current frame number at currenttime (not interpolated). [RU] GetFrameNumber: текущий номер кадра на currenttime (без интерполяции). @param currenttime [EN] Now / [RU] Сейчас @return [EN] Frame / [RU] Кадр */
	int							GetFrameNumber( int currenttime ) const;
	/* [EN] AnimTime: returns animation-relative time (currenttime - starttime + timeOffset) clamped/handled for playback. [RU] AnimTime: время внутри анимации (currenttime - starttime + timeOffset). @param currenttime [EN] Now / [RU] Сейчас @return [EN] Anim time ms / [RU] Время анимации */
	int							AnimTime( int currenttime ) const;
	// [EN] NumFrames: returns number of frames of the referenced animation. / [RU] NumFrames: число кадров текущей анимации.
	int							NumFrames( void ) const;
	// [EN] Length: returns length of the referenced animation in ms. / [RU] Length: длина текущей анимации в мс.
	int							Length( void ) const;
	// [EN] PlayLength: returns the actual play time (length adjusted by rate and cycle) used for endtime. / [RU] PlayLength: фактическая длительность воспроизведения (длина с учётом скорости и цикла).
	int							PlayLength( void ) const;
	/* [EN] AllowMovement: enables/disables root motion (origin offset) for this animation slot. [RU] AllowMovement: включает/отключает смещение корня для слота. @param allow [EN] Allow root motion / [RU] Разрешить смещение */
	void						AllowMovement( bool allow );
	/* [EN] AllowFrameCommands: enables/disables firing frame commands (sounds/damage/etc.) for this slot. [RU] AllowFrameCommands: включает/отключает выполнение команд кадров для слота. @param allow [EN] Allow commands / [RU] Разрешить команды */
	void						AllowFrameCommands( bool allow );
	// [EN] Anim: returns pointer to the referenced idAnim from modelDef (or NULL). / [RU] Anim: возвращает указатель на idAnim из modelDef (или NULL).
	const idAnim				*Anim( void ) const;
	// [EN] AnimNum: returns 1-based animation index in modelDef (0 if none). / [RU] AnimNum: 1-based индекс анимации в modelDef (0 если нет).
	int							AnimNum( void ) const;
};

/*
====================
idAFPoseJointMod / AFJointModType_t
[EN] Articulated-figure pose joint override data: AFJointModType_t selects
     whether axis, origin or both are overridden; idAFPoseJointMod stores the
     mode, rotation matrix and position for one joint. Filled by ragdoll physics
     (AF) and blended into skeleton joints in idAnimator::BlendAFPose so dead
     monsters/ragdolls match physics bodies.
[RU] Данные переопределения сустава AF-позы: AFJointModType_t выбирает, что
     переопределяется — ось, позиция или оба; idAFPoseJointMod хранит режим,
     матрицу поворота и позицию одного сустава. Заполняется физикой ragdoll (AF)
     и смешивается с суставами в idAnimator::BlendAFPose, чтобы тела монстров
     совпадали с физическими телами.
====================
*/
/* [EN] AFJointModType_t: which components of a joint are overridden by AF pose — AF_JOINTMOD_AXIS (rotation only), AF_JOINTMOD_ORIGIN (position only), AF_JOINTMOD_BOTH (both). [RU] AFJointModType_t: что переопределяется AF-позой — AF_JOINTMOD_AXIS (только поворот), AF_JOINTMOD_ORIGIN (только позиция), AF_JOINTMOD_BOTH (оба). */
/*
==============================================================================================

	idAFPoseJointMod

==============================================================================================
*/

typedef enum {
	AF_JOINTMOD_AXIS,
	AF_JOINTMOD_ORIGIN,
	AF_JOINTMOD_BOTH
} AFJointModType_t;

/* [EN] idAFPoseJointMod: one joint override for the AF ragdoll pose (mod type, desired axis and origin); default constructor sets mod=AF_JOINTMOD_AXIS, identity axis and zero origin. [RU] idAFPoseJointMod: одно переопределение сустава для AF-позы (тип, желаемые axis и origin); конструктор по умолчанию ставит mod=AF_JOINTMOD_AXIS, единичную ось и нулевой origin. */
class idAFPoseJointMod {
public:
	// [EN] Constructor: initializes to rotation-only override with identity axis and zero origin. / [RU] Конструктор: инициализирует переопределением только поворота (единичная ось, нулевой origin).
								idAFPoseJointMod( void );

	// [EN] Which joint components are overridden (axis/origin/both). / [RU] Какие компоненты сустава переопределяются (axis/origin/оба).
	AFJointModType_t			mod;
	// [EN] Target world/model rotation matrix for the joint. / [RU] Целевая матрица поворота сустава.
	idMat3						axis;
	// [EN] Target position for the joint. / [RU] Целевая позиция сустава.
	idVec3						origin;
};

// [EN] Inline constructor definition: sets rotation-only mode, identity axis and zero origin. / [RU] Inline-определение конструктора: режим только поворота, единичная ось и нулевой origin.
ID_INLINE idAFPoseJointMod::idAFPoseJointMod( void ) {
	// [EN] Default mode overrides only axis. / [RU] Режим по умолчанию переопределяет только ось.
	mod = AF_JOINTMOD_AXIS;
	// [EN] Start with identity rotation. / [RU] Начальная единичная матрица поворота.
	axis.Identity();
	// [EN] Start at zero position. / [RU] Начальная нулевая позиция.
	origin.Zero();
}

/*
====================
idAnimator
[EN] Per-entity animation controller: owns the model definition pointer and
     entity back-pointer, 5 animation channels x 3 blend slots (idAnimBlend),
     manual joint modifiers, joint matrices/frame bounds, force-update/stopped
     flags, and AF (ragdoll) pose blending data. Exposes animation playback
     (play/cycle/set frame/sync channels/clear), frame generation and bounds,
     origin/delta extraction for movement, contract/restore, joint lookup and
     local/world transforms, frame-command servicing, and AF pose override.
     Every animated monster, NPC, player viewmodel/weapon and prop uses it to
     look and move correctly and to trigger sounds/attacks at the right frames.
[RU] Контроллер анимации сущности: хранит описание модели и указатель на сущность,
     5 каналов анимации x 3 слота смешивания (idAnimBlend), ручные модификаторы
     суставов, матрицы суставов/границы кадра, флаги force-update/остановки и
     данные AF-позы (ragdoll). Предоставляет воспроизведение анимаций (play/cycle/
     set frame/sync/clear), генерацию кадра и границ, смещение/дельту для движения,
     сохранение/загрузку, поиск суставов и трансформации, обработку команд кадров
     и наложение AF-позы. Все анимированные монстры, NPC, оружие/вьюмодели игрока
     и объекты используют его для правильного вида/движения и событий на кадрах.
====================
*/
/*
==============================================================================================

	idAnimator

==============================================================================================
*/

class idAnimator {
public:
	// [EN] Constructor: initializes animator defaults (no model/entity, empty channels/joints). / [RU] Конструктор: инициализирует аниматор (без модели/сущности, пустые каналы/суставы).
								idAnimator();
	// [EN] Destructor: frees channels, joint modifiers and joint transform data. / [RU] Деструктор: освобождает каналы, модификаторы и данные суставов.
								~idAnimator();

	// [EN] Allocated: estimates dynamic memory used by animator data (joints/mods/lists) for diagnostics. / [RU] Allocated: оценка динамической памяти аниматора (суставы/модификаторы/списки).
	size_t						Allocated( void ) const;
	// [EN] Size: total memory estimate (sizeof animator + allocated data). / [RU] Size: общая оценка памяти (размер аниматора + данные).
	size_t						Size( void ) const;

	// [EN] Save: archives animator state (channels, joint mods, flags, AF pose data) into savegame. / [RU] Save: сохраняет состояние аниматора (каналы, модификаторы, флаги, AF-позу) в сохранение.
	void						Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: unarchives animator state from savegame (relinked to model by caller). / [RU] Restore: восстанавливает состояние аниматора из сохранения.
	void						Restore( idRestoreGame *savefile );					// unarchives object from save game file

	/* [EN] SetEntity: binds the animator to its owning entity (used for frame commands/activation). [RU] SetEntity: привязывает аниматор к сущности-владельцу (команды кадров/активация). @param ent [EN] Owning entity / [RU] Сущность-владелец */
	void						SetEntity( idEntity *ent );
	// [EN] GetEntity: returns owning entity pointer or NULL. / [RU] GetEntity: возвращает сущность-владельца или NULL.
	idEntity					*GetEntity( void ) const ;
	/* [EN] RemoveOriginOffset: enables/disables removing root origin motion from sampled poses (used when entity physics handles movement). [RU] RemoveOriginOffset: включает/отключает удаление смещения корня из поз (когда движением управляет физика). @param remove [EN] Remove offset / [RU] Убирать смещение */
	void						RemoveOriginOffset( bool remove );
	// [EN] RemoveOrigin: returns whether root origin offset removal is enabled. / [RU] RemoveOrigin: включено ли удаление смещения корня.
	bool						RemoveOrigin( void ) const;

	/* [EN] GetJointList: resolves joint name pattern string to handles using model definition. [RU] GetJointList: переводит шаблон имён суставов в хэндлы через описание модели. @param jointnames [EN] Pattern / [RU] Шаблон @param jointList [EN] Output handles / [RU] Выходные хэндлы */
	void						GetJointList( const char *jointnames, idList<jointHandle_t> &jointList ) const;

	// [EN] NumAnims: returns number of animations on the current model def. / [RU] NumAnims: число анимаций текущей модели.
	int							NumAnims( void ) const;
	/* [EN] GetAnim(index): returns 1-based animation entry from model def. [RU] GetAnim(index): возвращает 1-based анимацию из модели. @param index [EN] Index / [RU] Индекс @return [EN] Anim pointer or NULL / [RU] Анимация или NULL */
	const idAnim				*GetAnim( int index ) const;
	/* [EN] GetAnim(name): finds animation by short name (random/specific variant) returning 1-based index. [RU] GetAnim(name): ищет анимацию по имени (случайный/конкретный вариант), возвращает 1-based индекс. @param name [EN] Anim name / [RU] Имя @return [EN] Index or 0 / [RU] Индекс или 0 */
	int							GetAnim( const char *name ) const;
	/* [EN] HasAnim: returns true if current model has an animation with given name. [RU] HasAnim: true, если у модели есть анимация с данным именем. @param name [EN] Anim name / [RU] Имя @return [EN] True if exists / [RU] true если есть */
	bool						HasAnim( const char *name ) const;

	/* [EN] ServiceAnims: fires pending frame commands for all channels between fromtime and totime (sounds, attacks, triggers, IK toggles). [RU] ServiceAnims: выполняет команды кадров всех каналов между fromtime и totime (звуки, атаки, триггеры, IK). @param fromtime [EN] From time / [RU] С @param totime [EN] To time / [RU] По */
	void						ServiceAnims( int fromtime, int totime );
	/* [EN] IsAnimating: returns true if any channel has an active animation at currentTime. [RU] IsAnimating: true, если хотя бы один канал активен на currentTime. @param currentTime [EN] Now / [RU] Сейчас @return [EN] True if animating / [RU] true если анимируется */
	bool						IsAnimating( int currentTime ) const;

	/* [EN] GetJoints: creates/updates joint matrix list for current frame and returns count and pointer (used by renderer/physics). [RU] GetJoints: создаёт/обновляет список матриц суставов на текущий кадр и возвращает число и указатель (рендерер/физика). @param numJoints [EN] Output count / [RU] Число @param jointsPtr [EN] Output pointer / [RU] Указатель */
	void						GetJoints( int *numJoints, idJointMat **jointsPtr );
	// [EN] NumJoints: returns total number of joints in the current model. / [RU] NumJoints: общее число суставов текущей модели.
	int							NumJoints( void ) const;
	/* [EN] GetFirstChild(handle): returns handle of the first child joint of jointnum (or kInvalidJoint). [RU] GetFirstChild(handle): хэндл первого дочернего сустава (или kInvalidJoint). @param jointnum [EN] Parent joint / [RU] Родитель @return [EN] Child handle / [RU] Хэндл ребёнка */
	jointHandle_t				GetFirstChild( jointHandle_t jointnum ) const;
	/* [EN] GetFirstChild(name): resolves joint name and returns handle of its first child. [RU] GetFirstChild(name): по имени сустава возвращает хэндл его первого ребёнка. @param name [EN] Joint name / [RU] Имя @return [EN] Child handle / [RU] Хэндл ребёнка */
	jointHandle_t				GetFirstChild( const char *name ) const;

	/* [EN] SetModel: switches the animator to a model (loads model def from decl manager), resets data and sets up joints/model handle; returns render model or NULL. [RU] SetModel: переключает аниматор на модель (загружает описание из decl manager), сбрасывает данные и настраивает суставы/модель; возвращает модель или NULL. @param modelname [EN] Model name / [RU] Имя модели @return [EN] Render model pointer / [RU] Указатель модели */
	idRenderModel				*SetModel( const char *modelname );
	// [EN] ModelHandle: returns current render model handle. / [RU] ModelHandle: возвращает текущий хэндл модели рендера.
	idRenderModel				*ModelHandle( void ) const;
	// [EN] ModelDef: returns current model definition declaration pointer. / [RU] ModelDef: возвращает описание текущей модели.
	const idDeclModelDef		*ModelDef( void ) const;

	// [EN] ForceUpdate: marks that the next frame must be regenerated even if animation appears unchanged. / [RU] ForceUpdate: помечает, что следующий кадр нужно пересчитать даже без изменений анимации.
	void						ForceUpdate( void );
	// [EN] ClearForceUpdate: clears the force-update flag. / [RU] ClearForceUpdate: снимает флаг принудительного обновления.
	void						ClearForceUpdate( void );
	/* [EN] CreateFrame: samples/blends all active channels and joint mods into joint matrices at animtime; returns true if frame changed or force/forceUpdate. [RU] CreateFrame: смешивает активные каналы и модификаторы суставов в матрицы на animtime; true если кадр изменён/force. @param animtime [EN] Time ms / [RU] Время мс @param force [EN] Force update / [RU] Принудительно @return [EN] True if changed / [RU] true если изменён */
	bool						CreateFrame( int animtime, bool force );
	/* [EN] FrameHasChanged: returns true if animtime differs from lastTransformTime or any channel changed. [RU] FrameHasChanged: true, если animtime отличается от lastTransformTime или канал изменился. @param animtime [EN] Time ms / [RU] Время мс @return [EN] True if changed / [RU] true если изменился */
	bool						FrameHasChanged( int animtime ) const;
	/* [EN] GetDelta: accumulates root movement delta between fromtime and totime for all weighted anims (walks/moves). [RU] GetDelta: суммирует смещение корня между fromtime и totime по всем взвешенным анимациям (ходьба/движение). @param fromtime [EN] From / [RU] С @param totime [EN] To / [RU] По @param delta [EN] Output delta / [RU] Выходная дельта */
	void						GetDelta( int fromtime, int totime, idVec3 &delta ) const;
	/* [EN] GetDeltaRotation: returns true and rotation matrix if animations between times rotate the root (turn anims). [RU] GetDeltaRotation: true и матрица поворота, если анимации между временами вращают корень. @param fromtime [EN] From / [RU] С @param totime [EN] To / [RU] По @param delta [EN] Output axis / [RU] Выходная ось @return [EN] True if rotation / [RU] true если поворот */
	bool						GetDeltaRotation( int fromtime, int totime, idMat3 &delta ) const;
	/* [EN] GetOrigin: returns accumulated root origin offset at currentTime for all weighted anims. [RU] GetOrigin: возвращает суммарное смещение корня на currentTime по взвешенным анимациям. @param currentTime [EN] Now / [RU] Сейчас @param pos [EN] Output position / [RU] Выходная позиция */
	void						GetOrigin( int currentTime, idVec3 &pos ) const;
	/* [EN] GetBounds: creates current frame and computes the bounds of the animated pose; returns true if valid. [RU] GetBounds: строит кадр и вычисляет границы анимированной позы; true если есть. @param currentTime [EN] Now / [RU] Сейчас @param bounds [EN] Output bounds / [RU] Границы @return [EN] True if got bounds / [RU] true если есть */
	bool						GetBounds( int currentTime, idBounds &bounds );

	/* [EN] CurrentAnim: returns primary (slot 0) animation blend of a channel (or NULL for invalid channel). [RU] CurrentAnim: возвращает основной (слот 0) слот анимации канала (или NULL). @param channelNum [EN] Channel / [RU] Канал @return [EN] Blend pointer / [RU] Указатель слота */
	idAnimBlend					*CurrentAnim( int channelNum );
	/* [EN] Clear: clears/fades all anims on a channel over cleartime; used on death/teleport/stop. [RU] Clear: сбрасывает/гасит все анимации канала за cleartime; при смерти/телепорте/остановке. @param channelNum [EN] Channel / [RU] Канал @param currentTime [EN] Now / [RU] Сейчас @param cleartime [EN] Fade ms / [RU] Затухание */
	void						Clear( int channelNum, int currentTime, int cleartime );
	/* [EN] SetFrame: sets a specific frame of animation animnum on a channel (paused pose), blending from current. [RU] SetFrame: ставит конкретный кадр animnum на канал (пауза) со смешиванием. @param channelNum [EN] Channel / [RU] Канал @param animnum [EN] Anim index / [RU] Анимация @param frame [EN] Frame / [RU] Кадр @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание */
	void						SetFrame( int channelNum, int animnum, int frame, int currenttime, int blendtime );
	/* [EN] CycleAnim: starts looping animation animnum on a channel; pushes old anim to fade out. [RU] CycleAnim: запускает циклическую animnum на канале, вытесняя старую в затухание. @param channelNum [EN] Channel / [RU] Канал @param animnum [EN] Anim index / [RU] Анимация @param currenttime [EN] Now / [RU] Сейчас @param blendtime [EN] Blend ms / [RU] Смешивание */
	void						CycleAnim( int channelNum, int animnum, int currenttime, int blendtime );
	/* [EN] PlayAnim: starts one-shot animation animnum on a channel (attacks/pain/death) with blend. [RU] PlayAnim: запускает одиночную animnum на канале (атаки/боль/смерть) со смешиванием. @param channelNum [EN] Channel / [RU] Канал @param animnum [EN] Anim index / [RU] Анимация @param currenttime [EN] Now / [RU] Сейчас @param blendTime [EN] Blend ms / [RU] Смешивание */
	void						PlayAnim( int channelNum, int animnum, int currenttime, int blendTime );

	// [EN] Original comment below: copies the current animation from fromChannelNum to channelNum; copied anim has frame commands disabled to avoid firing them twice. / [RU] Оригинальный комментарий ниже: копирует анимацию с fromChannelNum на channelNum; у копии отключаются команды кадров против двойного срабатывания.
								// copies the current anim from fromChannelNum to channelNum.
								// the copied anim will have frame commands disabled to avoid executing them twice.
	/* [EN] SyncAnimChannels: copies current animation state from one channel to another with weight blending, disables frame commands on the copy and wakes entity animation. [RU] SyncAnimChannels: копирует анимацию с одного канала на другой со смешиванием веса, отключает команды кадров у копии и активирует анимацию сущности. @param channelNum [EN] Dest channel / [RU] Канал-приёмник @param fromChannelNum [EN] Source channel / [RU] Канал-источник @param currenttime [EN] Now / [RU] Сейчас @param blendTime [EN] Blend ms / [RU] Смешивание */
	void						SyncAnimChannels( int channelNum, int fromChannelNum, int currenttime, int blendTime );

	/* [EN] SetJointPos: sets manual joint position override (local/world, adjust/override); creates or updates jointMod entry. [RU] SetJointPos: ручное переопределение позиции сустава (локально/мир, изменить/задать); создаёт/обновляет jointMod. @param jointnum [EN] Joint handle / [RU] Сустав @param transform_type [EN] Mode / [RU] Режим @param pos [EN] Position / [RU] Позиция */
	void						SetJointPos( jointHandle_t jointnum, jointModTransform_t transform_type, const idVec3 &pos );
	/* [EN] SetJointAxis: sets manual joint rotation override (local/world, adjust/override). [RU] SetJointAxis: ручное переопределение поворота сустава (локально/мир). @param jointnum [EN] Joint handle / [RU] Сустав @param transform_type [EN] Mode / [RU] Режим @param mat [EN] Rotation matrix / [RU] Матрица */
	void						SetJointAxis( jointHandle_t jointnum, jointModTransform_t transform_type, const idMat3 &mat );
	/* [EN] ClearJoint: removes manual override for one joint (restores animation-driven transform). [RU] ClearJoint: убирает ручное переопределение сустава (возвращает анимацию). @param jointnum [EN] Joint handle / [RU] Сустав */
	void						ClearJoint( jointHandle_t jointnum );
	// [EN] ClearAllJoints: removes all manual joint overrides. / [RU] ClearAllJoints: убирает все ручные переопределения суставов.
	void						ClearAllJoints( void );

	// [EN] InitAFPose: prepares AF pose arrays (AFPoseJoints/Mods/Frame) sized to model joints for ragdoll blending. / [RU] InitAFPose: готовит массивы AF-позы под число суставов модели для ragdoll-смешивания.
	void						InitAFPose( void );
	/* [EN] SetAFPoseJointMod: records AF pose override (mode/axis/origin) for a joint and inserts it into sorted AFPoseJoints list. [RU] SetAFPoseJointMod: записывает AF-переопределение (режим/ось/позиция) сустава и добавляет его в отсортированный список AFPoseJoints. @param jointNum [EN] Joint handle / [RU] Сустав @param mod [EN] Override type / [RU] Тип @param axis [EN] Rotation / [RU] Поворот @param origin [EN] Position / [RU] Позиция */
	void						SetAFPoseJointMod( const jointHandle_t jointNum, const AFJointModType_t mod, const idMat3 &axis, const idVec3 &origin );
	/* [EN] FinishAFPose: computes world-space quaternion pose for modified AF joints from an anim frame + mods and stores bounds/time for blending. [RU] FinishAFPose: вычисляет позы изменённых суставов из кадра анимации + модификаторов и сохраняет границы/время для смешивания. @param animnum [EN] Reference anim / [RU] Анимация @param bounds [EN] AF bounds / [RU] Границы @param time [EN] Game time / [RU] Время */
	void						FinishAFPose( int animnum, const idBounds &bounds, const int time );
	/* [EN] SetAFPoseBlendWeight: sets strength (0..1) of ragdoll AF pose vs animation pose. [RU] SetAFPoseBlendWeight: задаёт силу (0..1) смешивания AF-позы ragdoll с анимацией. @param blendWeight [EN] Weight / [RU] Вес */
	void						SetAFPoseBlendWeight( float blendWeight );
	/* [EN] BlendAFPose: blends stored AF pose joints into blendFrame joint quats (applied during CreateFrame when weight > 0); returns true if applied. [RU] BlendAFPose: смешивает сохранённые суставы AF-позы в blendFrame (в CreateFrame при весе > 0); true если применено. @param blendFrame [EN] Inout pose / [RU] Позы @return [EN] True if blended / [RU] true если применено */
	bool						BlendAFPose( idJointQuat *blendFrame ) const;
	// [EN] ClearAFPose: resets AF pose data/weight so the skeleton returns to pure animation. / [RU] ClearAFPose: сбрасывает данные/вес AF-позы — скелет возвращается к чистой анимации.
	void						ClearAFPose( void );

	/* [EN] ClearAllAnims: clears/fades all animation channels at once (e.g. when resetting entity or starting ragdoll). [RU] ClearAllAnims: очищает/гасит все каналы анимации разом (сброс сущности/запуск ragdoll). @param currentTime [EN] Now / [RU] Сейчас @param cleartime [EN] Fade ms / [RU] Затухание */
	void						ClearAllAnims( int currentTime, int cleartime );

	/* [EN] GetJointHandle: resolves joint name to handle using model definition; returns invalid handle if missing. [RU] GetJointHandle: переводит имя сустава в хэндл через модель; невалидный если нет. @param name [EN] Joint name / [RU] Имя @return [EN] Handle / [RU] Хэндл */
	jointHandle_t				GetJointHandle( const char *name ) const;
	/* [EN] GetJointName: returns joint name for handle via model def/global joint table. [RU] GetJointName: возвращает имя сустава по хэндлу. @param handle [EN] Joint handle / [RU] Хэндл @return [EN] Name / [RU] Имя */
	const char *				GetJointName( jointHandle_t handle ) const;
	/* [EN] GetChannelForJoint: returns animation channel index controlling the given joint. [RU] GetChannelForJoint: возвращает индекс канала анимации, управляющего суставом. @param joint [EN] Joint handle / [RU] Сустав @return [EN] Channel index / [RU] Индекс канала */
	int							GetChannelForJoint( jointHandle_t joint ) const;
	/* [EN] GetJointTransform: gets world/model-space transform (offset+axis) of a joint at currenttime, forcing frame creation if needed; false if unavailable. [RU] GetJointTransform: мировые координаты (offset+axis) сустава на currenttime с обновлением кадра; false если нет. @param jointHandle [EN] Joint / [RU] Сустав @param currenttime [EN] Now / [RU] Сейчас @param offset [EN] Output pos / [RU] Позиция @param axis [EN] Output axis / [RU] Ось @return [EN] True if valid / [RU] true если есть */
	bool						GetJointTransform( jointHandle_t jointHandle, int currenttime, idVec3 &offset, idMat3 &axis );
	/* [EN] GetJointLocalTransform: gets joint transform in parent/local model space at currentTime. [RU] GetJointLocalTransform: локальные координаты сустава на currentTime. @param jointHandle [EN] Joint / [RU] Сустав @param currentTime [EN] Now / [RU] Сейчас @param offset [EN] Output pos / [RU] Позиция @param axis [EN] Output axis / [RU] Ось @return [EN] True if valid / [RU] true если есть */
	bool						GetJointLocalTransform( jointHandle_t jointHandle, int currentTime, idVec3 &offset, idMat3 &axis );

	/* [EN] GetAnimFlags: returns flags of animation animnum (idle override, random cycle, turn). [RU] GetAnimFlags: возвращает флаги анимации animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Flags / [RU] Флаги */
	const animFlags_t			GetAnimFlags( int animnum ) const;
	/* [EN] NumFrames: returns number of frames of animation animnum. [RU] NumFrames: число кадров анимации animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Frames / [RU] Кадры */
	int							NumFrames( int animnum ) const;
	/* [EN] NumSyncedAnims: returns number of synchronized animations for animnum. [RU] NumSyncedAnims: число синхронных анимаций для animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Count / [RU] Число */
	int							NumSyncedAnims( int animnum ) const;
	/* [EN] AnimName: returns short name of animnum. [RU] AnimName: короткое имя анимации animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Name / [RU] Имя */
	const char					*AnimName( int animnum ) const;
	/* [EN] AnimFullName: returns full name of animnum. [RU] AnimFullName: полное имя анимации animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Full name / [RU] Полное имя */
	const char					*AnimFullName( int animnum ) const;
	/* [EN] AnimLength: returns length in ms of animation animnum. [RU] AnimLength: длина анимации animnum в мс. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Length ms / [RU] Длина мс */
	int							AnimLength( int animnum ) const;
	/* [EN] TotalMovementDelta: returns total root motion vector of animation animnum. [RU] TotalMovementDelta: суммарное смещение корня анимации animnum. @param animnum [EN] Anim index / [RU] Индекс @return [EN] Delta vector / [RU] Вектор */
	const idVec3				&TotalMovementDelta( int animnum ) const;

private:
	// [EN] FreeData: frees model/animator dynamic data (channels, joints, joint mods) when switching/clearing model. / [RU] FreeData: освобождает динамические данные аниматора (каналы, суставы, модификаторы) при смене модели.
	void						FreeData( void );
	/* [EN] PushAnims: shifts channel blend slots down so a new animation can take slot 0 while old ones fade out in slots 1..2. [RU] PushAnims: сдвигает слоты канала, освобождая слот 0 для новой анимации, а старые затухают в слотах 1..2. @param channel [EN] Channel / [RU] Канал @param currentTime [EN] Now / [RU] Сейчас @param blendTime [EN] Blend ms / [RU] Смешивание */
	void						PushAnims( int channel, int currentTime, int blendTime );

private:
	// [EN] Current model definition declaration pointer (animation/joint source). / [RU] Указатель на текущее описание модели (анимации/суставы).
	const idDeclModelDef *		modelDef;
	// [EN] Owning entity that receives frame commands and animation activation. / [RU] Сущность-владелец, получающая команды кадров и активацию анимации.
	idEntity *					entity;

	// [EN] Animation channels [ANIM_NumAnimChannels][ANIM_MaxAnimsPerChannel]: slot 0 current anim, slots 1-2 fading out. / [RU] Каналы анимации [5][3]: слот 0 текущая, слоты 1-2 затухающие.
	idAnimBlend					channels[ ANIM_NumAnimChannels ][ ANIM_MaxAnimsPerChannel ];
	// [EN] List of manual joint modifiers (owned pointers) overriding sampled joint transforms. / [RU] Список ручных модификаторов суставов (указатели), переопределяющих позы.
	idList<jointMod_t *>		jointMods;
	// [EN] Number of joints in current model (size of joints matrix array). / [RU] Число суставов текущей модели (размер массива joints).
	int							numJoints;
	// [EN] Allocated array of joint matrices for the current sampled frame. / [RU] Массив матриц суставов для текущего кадра.
	idJointMat *				joints;

	// [EN] Last game time (ms) for which joint matrices were generated; mutable for lazy CreateFrame. / [RU] Последнее игровое время (мс), для которого строились матрицы; mutable для ленивого CreateFrame.
	mutable int					lastTransformTime;		// mutable because the value is updated in CreateFrame
	// [EN] True when animation reached rest state and updates were stopped (until forced/awakened). / [RU] true, когда анимация остановилась и обновления прекращены (до пробуждения).
	mutable bool				stoppedAnimatingUpdate;
	// [EN] If true, root origin offset is removed from sampled joints (physics drives movement). / [RU] Если true, смещение корня удаляется из суставов (движением управляет физика).
	bool						removeOriginOffset;
	// [EN] Force-next-update flag (set by ForceUpdate/SetModel/joint changes). / [RU] Флаг принудительного обновления кадра.
	bool						forceUpdate;

	// [EN] Bounds of the current animated pose (computed by CreateFrame/GetBounds). / [RU] Границы текущей анимированной позы.
	idBounds					frameBounds;

	// [EN] Blend weight (0..1) of the AF ragdoll pose over the animation pose. / [RU] Вес (0..1) AF-позы ragdoll поверх анимационной.
	float						AFPoseBlendWeight;
	// [EN] Sorted list of joint handles modified by the AF pose. / [RU] Отсортированный список суставов, изменённых AF-позой.
	idList<int>					AFPoseJoints;
	// [EN] Per-joint AF override data (mode/axis/origin) parallel to model joints. / [RU] Данные AF-переопределений суставов (режим/ось/позиция).
	idList<idAFPoseJointMod>	AFPoseJointMods;
	// [EN] Precomputed AF pose joint quats blended in BlendAFPose. / [RU] Предвычисленные позы суставов AF, смешиваемые в BlendAFPose.
	idList<idJointQuat>			AFPoseJointFrame;
	// [EN] Bounding box of the AF pose (used for culling/ragdoll bounds). / [RU] Габариты AF-позы (для отсечения/границ ragdoll).
	idBounds					AFPoseBounds;
	// [EN] Game time (ms) of the AF pose frame being blended. / [RU] Игровое время (мс) кадра AF-позы.
	int							AFPoseTime;
};

/*
====================
idAnimManager
[EN] Global animation manager/cache: maps animation filenames to loaded
     idMD5Anim objects (loading on demand, rejecting non-.md5anim names), reloads
     anims, lists memory statistics, maintains the global interned joint name
     table/index for fast name lookup across models, and flushes animations with
     zero references. Shared by all model definitions/entities; determines how
     animation assets are loaded, reused and freed during play.
[RU] Глобальный менеджер/кэш анимаций: сопоставляет имена файлов анимаций
     загруженным idMD5Anim (загрузка по требованию, только .md5anim), перезагружает
     анимации, печатает статистику памяти, ведёт глобальную таблицу/индекс имён
     суставов для быстрого поиска по всем моделям и удаляет анимации с нулём ссылок.
     Общий для всех моделей/сущностей; определяет загрузку, переиспользование и
     освобождение анимаций во время игры.
====================
*/
/*
==============================================================================================

	idAnimManager

==============================================================================================
*/

class idAnimManager {
public:
	// [EN] Constructor: initializes empty animation hash table and joint-name tables. / [RU] Конструктор: пустые хэш-таблица анимаций и таблицы имён суставов.
								idAnimManager();
	// [EN] Destructor: frees cached animations and joint-name tables. / [RU] Деструктор: освобождает кэш анимаций и таблицы имён суставов.
								~idAnimManager();

	// [EN] Static forceExport flag: set by reexportmodels command to force Maya re-export in idModelExport. / [RU] Статический флаг forceExport: включается командой reexportmodels для принудительного экспорта Maya в idModelExport.
	static bool					forceExport;

	// [EN] Shutdown: deletes all cached MD5 anims and clears joint-name tables (called on game shutdown). / [RU] Shutdown: удаляет кэш MD5-анимаций и очищает таблицы имён (при завершении игры).
	void						Shutdown( void );
	/* [EN] GetAnim: returns cached idMD5Anim for a .md5anim filename, loading it on first request; NULL for other extensions or failed load. [RU] GetAnim: возвращает кэшированный idMD5Anim по .md5anim, загружая при первом запросе; NULL для иных расширений/ошибки. @param name [EN] Anim filename / [RU] Имя файла @return [EN] Anim pointer or NULL / [RU] Указатель или NULL */
	idMD5Anim *					GetAnim( const char *name );
	// [EN] ReloadAnims: calls Reload on every cached animation so changed .md5anim files are reread. / [RU] ReloadAnims: перезагружает все кэшированные анимации (команда перезагрузки).
	void						ReloadAnims( void );
	// [EN] ListAnims: prints each cached animation's size/refs/name and totals to console. / [RU] ListAnims: печатает размер/ссылки/имя каждой анимации и итоги в консоль.
	void						ListAnims( void ) const;
	/* [EN] JointIndex: interns a joint name in the global table and returns its stable index (used by jointAnimInfo_t). [RU] JointIndex: добавляет имя сустава в глобальную таблицу и возвращает индекс. @param name [EN] Joint name / [RU] Имя @return [EN] Index / [RU] Индекс */
	int							JointIndex( const char *name );
	/* [EN] JointName: returns joint name string by its global index. [RU] JointName: возвращает имя сустава по глобальному индексу. @param index [EN] Index / [RU] Индекс @return [EN] Name / [RU] Имя */
	const char *				JointName( int index ) const;

	// [EN] ClearAnimsInUse: declared in original header but never defined/used anywhere in the codebase (legacy API, kept as-is). / [RU] ClearAnimsInUse: объявлен в оригинальном заголовке, но нигде в коде не определён/не используется (устаревший API, сохранён).
	void						ClearAnimsInUse( void );
	// [EN] FlushUnusedAnims: removes and deletes cached animations whose reference count is <= 0. / [RU] FlushUnusedAnims: удаляет и освобождает кэшированные анимации со счётчиком ссылок <= 0.
	void						FlushUnusedAnims( void );

private:
	// [EN] Hash table filename -> idMD5Anim* cache of loaded animations. / [RU] Хэш-таблица имя файла -> idMD5Anim* (кэш загруженных анимаций).
	idHashTable<idMD5Anim *>	animations;
	// [EN] Global table of interned joint names (indexed by jointAnimInfo_t::nameIndex). / [RU] Глобальная таблица имён суставов (индекс из jointAnimInfo_t::nameIndex).
	idStrList					jointnames;
	// [EN] Hash index accelerating lookup of joint names in jointnames. / [RU] Хэш-индекс для быстрого поиска имён в jointnames.
	idHashIndex					jointnamesHash;
};

// [EN] End of the animation header include guard. / [RU] Конец стража включения заголовка анимации.
#endif /* !__ANIM_H__ */
