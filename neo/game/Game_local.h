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
[EN] File overview (Game_local.h): central header of the Doom 3 game module.
     Declares the local idGame implementation idGameLocal (the "gameLocal"
     singleton), network snapshot/event structures, the generic entity
     pointer idEntityPtr<T>, the old-style idEventQueue, HUD/lagometer image
     constants, sound channel mapping, collision/content masks, gravity
     constants, the idGameError exception and includes of all game classes
     (physics, AI, actors, weapons, movers, triggers, scripts, etc.).
     idGameLocal owns the world: entity array + name hash + spawn ids,
     spawn/active lists, worldspawn, script program/threads, collision/push/
     PVS systems, AAS instances, cameras/location entities, smoke particles,
     MP state/authority flags, reliable-message enum, server/client snapshot
     delta sync, event queues, saved/restored level state and the entire
     public idGame interface used by framework/session code (Init, map
     load/save/shutdown, RunFrame, Draw, HandleESC, menus, GUI commands,
     server/client connect/snapshots/reliable messages/prediction).
     In the game: this is the "world and rules engine" behind everything -
     spawning and updating entities/monsters/player, collisions, damage,
     level scripts, cinematics, networking snapshots, saves and level
     transitions all go through gameLocal.
[RU] Обзор файла (Game_local.h): центральный заголовок игрового модуля Doom 3.
     Объявляет локальную реализацию idGame — idGameLocal (синглтон
     "gameLocal"), сетевые структуры снимков/событий, обобщённый указатель на
     сущность idEntityPtr<T>, старую очередь idEventQueue, константы
     изображения лагометра/HUD, соответствие звуковых каналов, маски
     столкновений/содержимого, константы гравитации, исключение idGameError и
     подключает все игровые классы (физика, ИИ, актёры, оружие, движущиеся
     платформы, триггеры, скрипты и т.д.).
     idGameLocal владеет миром: массив сущностей + хэш имён + spawn id,
     списки заспавненных/активных, worldspawn, скриптовая программа/потоки,
     системы столкновений/толкания/PVS, экземпляры AAS, камеры/локации,
     частицы дыма, MP-состояние/флаги авторитета, перечисление reliable-
     сообщений, синхронизация снимков сервер/клиент, очереди событий,
     сохранение/восстановление состояния уровня и весь публичный интерфейс
     idGame для кода framework/сессии (Init, загрузка/сохранение/выгрузка
     карты, RunFrame, Draw, HandleESC, меню, команды GUI, подключение
     сервер/клиент, снимки/reliable-сообщения/предсказание).
     В игре: это «движок мира и правил» за всем — спавн и обновление
     сущностей/монстров/игрока, столкновения, урон, скрипты уровней,
     катсцены, сетевые снимки, сохранения и переходы уровней идут через
     gameLocal.
=============================================================================
*/
// [EN] Include guard for Game_local.h. / [RU] Защита включения Game_local.h.
#ifndef __GAME_LOCAL_H__
// [EN] Define the Game_local.h include guard macro. / [RU] Определить макрос защиты заголовка Game_local.h.
#define	__GAME_LOCAL_H__

// [EN] Existing header comment translation: "Local implementation of the public game interface." - title of the game module header below. / [RU] Перевод существующего комментария-заголовка: «Локальная реализация публичного интерфейса игры» — название заголовка игрового модуля ниже.
/*
===============================================================================

	Local implementation of the public game interface.

===============================================================================
*/

// [EN] LAGO_IMG_WIDTH: 64 - width in pixels of the lagometer image/texture used to draw network latency graph. / [RU] LAGO_IMG_WIDTH: 64 — ширина изображения/текстуры лагометра для графика сетевой задержки.
#define LAGO_IMG_WIDTH 64
// [EN] LAGO_IMG_HEIGHT: 64 - height in pixels of the lagometer image. / [RU] LAGO_IMG_HEIGHT: 64 — высота изображения лагометра в пикселях.
#define LAGO_IMG_HEIGHT 64
// [EN] LAGO_WIDTH: 64 - logical width of the lagometer drawing area. / [RU] LAGO_WIDTH: 64 — логическая ширина области отрисовки лагометра.
#define LAGO_WIDTH	64
// [EN] LAGO_HEIGHT: 44 - logical height of the lagometer graph area. / [RU] LAGO_HEIGHT: 44 — логическая высота области графика лагометра.
#define LAGO_HEIGHT	44
// [EN] LAGO_MATERIAL: "textures/sfx/lagometer" - material name used to render the lagometer in the HUD. / [RU] LAGO_MATERIAL: "textures/sfx/lagometer" — имя материала для отрисовки лагометра в HUD.
#define LAGO_MATERIAL	"textures/sfx/lagometer"
// [EN] LAGO_IMAGE: "textures/sfx/lagometer.tga" - source image file for the lagometer texture. / [RU] LAGO_IMAGE: "textures/sfx/lagometer.tga" — исходный файл изображения текстуры лагометра.
#define LAGO_IMAGE		"textures/sfx/lagometer.tga"

// [EN] Existing comment translation: "if set to 1 the server sends the client PVS with snapshots and the client compares against what it sees" - ASYNC_WRITE_PVS enables PVS diagnostic inclusion in snapshots. / [RU] Перевод существующего комментария: «если 1, сервер шлёт клиентский PVS в снимках, а клиент сравнивает со своим» — ASYNC_WRITE_PVS включает диагностическую передачу PVS в снимках.
// if set to 1 the server sends the client PVS with snapshots and the client compares against what it sees
// [EN] If ASYNC_WRITE_PVS is not predefined by the build, define it here (disabled by default: 0). / [RU] Если ASYNC_WRITE_PVS не задан сборкой, определить здесь (по умолчанию выключено: 0).
#ifndef ASYNC_WRITE_PVS
	// [EN] Default ASYNC_WRITE_PVS = 0 (server does not include client PVS in snapshots). / [RU] ASYNC_WRITE_PVS по умолчанию 0 (сервер не включает PVS клиента в снимки).
	#define ASYNC_WRITE_PVS 0
#endif

// [EN] Debug build option ID_DEBUG_UNINITIALIZED_MEMORY: enables the evil privacy hacks below for inspecting private class fields. / [RU] Отладочная опция ID_DEBUG_UNINITIALIZED_MEMORY: включает хаки ниже для доступа к приватным полям классов.
#ifdef ID_DEBUG_UNINITIALIZED_MEMORY
// [EN] Existing comment translation: "This is real evil but allows the code to inspect arbitrary class variables." - privacy is overridden to debug memory. / [RU] Перевод существующего комментария: «Это настоящее зло, но позволяет коду инспектировать произвольные переменные классов» — private/protected открываются для отладки памяти.
// This is real evil but allows the code to inspect arbitrary class variables.
// [EN] Map private to public in the debug-uninitialized-memory build. / [RU] Заменить private на public в отладочной сборке.
#define private		public
// [EN] Map protected to public in the debug-uninitialized-memory build. / [RU] Заменить protected на public в отладочной сборке.
#define protected	public
#endif

// [EN] gameRenderWorld: global pointer to the engine render world used by game entities for rendering, lights, decals, traces/PVS/debug drawing. / [RU] gameRenderWorld: глобальный указатель на render world движка для рендера, света, декалей, трасс/PVS/отладки.
extern idRenderWorld *				gameRenderWorld;
// [EN] gameSoundWorld: global pointer to the engine sound world used for all 3D/2D game sounds. / [RU] gameSoundWorld: глобальный указатель на sound world движка для всех 3D/2D-звуков игры.
extern idSoundWorld *				gameSoundWorld;

// [EN] Existing comment translation: "the 'gameversion' client command will print this plus compile date" - GAME_VERSION string identifies the game module version. / [RU] Перевод существующего комментария: «клиентская команда 'gameversion' печатает это плюс дату компиляции» — строка GAME_VERSION идентифицирует версию игрового модуля.
// the "gameversion" client command will print this plus compile date
// [EN] GAME_VERSION: "baseDOOM-1" - base Doom 3 game version string printed by gameversion command. / [RU] GAME_VERSION: "baseDOOM-1" — строка версии базовой игры Doom 3 для команды gameversion.
#define	GAME_VERSION		"baseDOOM-1"

// [EN] Existing comment translation: "classes used by idGameLocal" - forward declarations below break include cycles for pointers/refs in idGameLocal. / [RU] Перевод существующего комментария: «классы, используемые idGameLocal» — предварительные объявления ниже разрывают циклы включений для указателей/ссылок в idGameLocal.
// classes used by idGameLocal
// [EN] Forward declaration of base entity class idEntity. / [RU] Предварительное объявление базового класса сущностей idEntity.
class idEntity;
// [EN] Forward declaration of actor base idActor. / [RU] Предварительное объявление базового класса актёров idActor.
class idActor;
// [EN] Forward declaration of player class idPlayer. / [RU] Предварительное объявление класса игрока idPlayer.
class idPlayer;
// [EN] Forward declaration of camera class idCamera. / [RU] Предварительное объявление класса камеры idCamera.
class idCamera;
// [EN] Forward declaration of worldspawn class idWorldspawn. / [RU] Предварительное объявление класса worldspawn idWorldspawn.
class idWorldspawn;
// [EN] Forward declaration of test model helper idTestModel. / [RU] Предварительное объявление отладочной модели idTestModel.
class idTestModel;
// [EN] Forward declaration of AAS navigation interface idAAS. / [RU] Предварительное объявление интерфейса навигации AAS idAAS.
class idAAS;
// [EN] Forward declaration of monster AI class idAI. / [RU] Предварительное объявление класса ИИ монстров idAI.
class idAI;
// [EN] Forward declaration of smoke particle system idSmokeParticles. / [RU] Предварительное объявление системы дымовых частиц idSmokeParticles.
class idSmokeParticles;
// [EN] Forward declaration of FX helper idEntityFx. / [RU] Предварительное объявление помощника эффектов idEntityFx.
class idEntityFx;
// [EN] Forward declaration of class metadata idTypeInfo. / [RU] Предварительное объявление метаданных класса idTypeInfo.
class idTypeInfo;
// [EN] Forward declaration of script program idProgram. / [RU] Предварительное объявление скриптовой программы idProgram.
class idProgram;
// [EN] Forward declaration of script thread idThread. / [RU] Предварительное объявление скриптового потока idThread.
class idThread;
// [EN] Forward declaration of in-game entity editing helper idEditEntities. / [RU] Предварительное объявление редактора сущностей в игре idEditEntities.
class idEditEntities;
// [EN] Forward declaration of location name entity idLocationEntity. / [RU] Предварительное объявление сущности-локации idLocationEntity.
class idLocationEntity;

// [EN] MAX_CLIENTS: 32 - maximum clients/slots in server/userInfo/usercmd arrays. / [RU] MAX_CLIENTS: 32 — максимум клиентов/слотов в массивах сервера/userInfo/usercmd.
#define	MAX_CLIENTS				32
// [EN] GENTITYNUM_BITS: 12 - bits reserved for entity numbers in packed ids/spawn ids. / [RU] GENTITYNUM_BITS: 12 — бит под номер сущности в упакованных id/spawn id.
#define	GENTITYNUM_BITS			12
// [EN] MAX_GENTITIES: 1<<12 = 4096 - total entity slots in gameLocal.entities/spawnIds. / [RU] MAX_GENTITIES: 1<<12 = 4096 — всего слотов сущностей в массивах gameLocal.entities/spawnIds.
#define	MAX_GENTITIES			(1<<GENTITYNUM_BITS)
// [EN] ENTITYNUM_NONE: MAX_GENTITIES-1 (4095) - special "no entity" number. / [RU] ENTITYNUM_NONE: MAX_GENTITIES-1 (4095) — специальный номер «нет сущности».
#define	ENTITYNUM_NONE			(MAX_GENTITIES-1)
// [EN] ENTITYNUM_WORLD: MAX_GENTITIES-2 (4094) - pseudo entity number representing world geometry. / [RU] ENTITYNUM_WORLD: MAX_GENTITIES-2 (4094) — псевдо-номер сущности, представляющий геометрию мира.
#define	ENTITYNUM_WORLD			(MAX_GENTITIES-2)
// [EN] ENTITYNUM_MAX_NORMAL: MAX_GENTITIES-2 (4094) - highest normal entity index (world sentinel above it). / [RU] ENTITYNUM_MAX_NORMAL: MAX_GENTITIES-2 (4094) — максимальный нормальный индекс сущности (выше только мировой сентинел).
#define	ENTITYNUM_MAX_NORMAL	(MAX_GENTITIES-2)

//============================================================================

// [EN] gameError: error-reporting helper that raises a game error/exception with printf-style message (used across game subsystem). / [RU] gameError: помощник сообщения об ошибке игры/исключении с printf-форматированием (используется в игровой подсистеме).
void gameError( const char *fmt, ... );

// [EN] Include game event system (idEventDef/Event/EV_* event tables). / [RU] Подключение системы событий игры (idEventDef/Event/EV_* таблицы событий).
#include "gamesys/Event.h"
// [EN] Include class metadata/type info and CLASS_DECLARATION/CLASS_PROTOTYPE macros. / [RU] Подключение метаданных классов/типов и макросов CLASS_DECLARATION/CLASS_PROTOTYPE.
#include "gamesys/Class.h"
// [EN] Include game system console variables (g_* cvars) declarations. / [RU] Подключение объявлений консольных переменных игровой системы (cvar'ов g_*).
#include "gamesys/SysCvar.h"
// [EN] Include game system console command declarations and helpers. / [RU] Подключение объявлений консольных команд и помощников игровой системы.
#include "gamesys/SysCmds.h"
// [EN] Include savegame/loadgame classes (idSaveGame/idRestoreGame) used by entities and gameLocal. / [RU] Подключение классов сохранения/загрузки (idSaveGame/idRestoreGame) для сущностей и gameLocal.
#include "gamesys/SaveGame.h"
// [EN] Include debug graph helper (performance/debug plotting). / [RU] Подключение помощника отладочных графиков (производительность/отладка).
#include "gamesys/DebugGraph.h"

// [EN] Include script program declarations (idProgram, variables/functions/scripts) used by gameLocal.program. / [RU] Подключение объявлений скриптовой программы (idProgram, переменные/функции/скрипты) для gameLocal.program.
#include "script/Script_Program.h"

// [EN] Include animation system (idAnimManager/idAnimator/anim channels) used by entities and animationLib. / [RU] Подключение системы анимации (idAnimManager/idAnimator/каналы анимаций) для сущностей и animationLib.
#include "anim/Anim.h"

// [EN] Include AAS navigation interface (idAAS, path/travel flags, area queries). / [RU] Подключение интерфейса навигации AAS (idAAS, флаги путей/движения, запросы областей).
#include "ai/AAS.h"

// [EN] Include collision/clip detection system (idClip, trace_t, content masks). / [RU] Подключение системы столкновений/клипов (idClip, trace_t, маски содержимого).
#include "physics/Clip.h"
// [EN] Include geometric pushing system (idPush) for pushers/movers. / [RU] Подключение системы геометрического толкания (idPush) для толкателей/платформ.
#include "physics/Push.h"

// [EN] Include PVS (potentially visible set) manager idPVS used for alerts/visibility checks. / [RU] Подключение менеджера PVS idPVS для оповещений/проверок видимости.
#include "Pvs.h"
// [EN] Include multiplayer game rules/messages class idMultiplayerGame (mpGame). / [RU] Подключение класса многопользовательских правил/сообщений idMultiplayerGame (mpGame).
#include "MultiplayerGame.h"

//============================================================================

// [EN] MAX_GAME_MESSAGE_SIZE: 8192 bytes - maximum size of a game message buffer (server/client messages/events). / [RU] MAX_GAME_MESSAGE_SIZE: 8192 байт — максимальный размер буфера игрового сообщения (сервер/клиент/события).
const int MAX_GAME_MESSAGE_SIZE		= 8192;
// [EN] MAX_ENTITY_STATE_SIZE: 512 bytes - capacity of per-entity snapshot state buffer (entityState_t::stateBuf). / [RU] MAX_ENTITY_STATE_SIZE: 512 байт — ёмкость буфера состояния сущности в снимке (entityState_t::stateBuf).
const int MAX_ENTITY_STATE_SIZE		= 512;
// [EN] ENTITY_PVS_SIZE: number of 32-bit ints needed to store a PVS bitmask of MAX_GENTITIES bits ((4096+31)>>5 = 128). / [RU] ENTITY_PVS_SIZE: число 32-битных int для битовой маски PVS на MAX_GENTITIES бит ((4096+31)>>5 = 128).
const int ENTITY_PVS_SIZE			= ((MAX_GENTITIES+31)>>5);
// [EN] NUM_RENDER_PORTAL_BITS: number of bits needed to store PS_BLOCK_ALL portal-state mask in snapshots. / [RU] NUM_RENDER_PORTAL_BITS: число бит для маски состояний порталов PS_BLOCK_ALL в снимках.
const int NUM_RENDER_PORTAL_BITS	= idMath::BitsForInteger( PS_BLOCK_ALL );

/*
====================
[EN] entityState_t: one entity's serialized state inside a network snapshot:
     entity number, a bit message over the inline stateBuf, and link to the
     next entity state in the snapshot. Allocated from idBlockAlloc.
[RU] entityState_t: сериализованное состояние одной сущности в сетевом
     снимке: номер сущности, битовое сообщение поверх встроенного stateBuf и
     ссылка на следующее состояние сущности в снимке. Выделяется из
     idBlockAlloc.
====================
*/
typedef struct entityState_s {
	// [EN] entityNumber: entity slot index (0..MAX_GENTITIES-1) this state belongs to. / [RU] entityNumber: индекс слота сущности (0..MAX_GENTITIES-1), к которой относится состояние.
	int						entityNumber;
	// [EN] state: idBitMsg writing/reading the entity delta bytes inside stateBuf. / [RU] state: idBitMsg для записи/чтения дельты сущности внутри stateBuf.
	idBitMsg				state;
	// [EN] stateBuf: MAX_ENTITY_STATE_SIZE-byte storage backing the state bit message. / [RU] stateBuf: хранилище MAX_ENTITY_STATE_SIZE байт для битового сообщения состояния.
	byte					stateBuf[MAX_ENTITY_STATE_SIZE];
	// [EN] next: next entityState_t in this snapshot's linked list (or NULL). / [RU] next: следующее entityState_t в связном списке снимка (или NULL).
	struct entityState_s *	next;
} entityState_t;

/*
====================
[EN] snapshot_t: one network game snapshot: sequence number, linked list of
     per-entity states, PVS bitmask of the client, and list link.
[RU] snapshot_t: один сетевой снимок игры: номер последовательности, связный
     список состояний сущностей, битовая маска PVS клиента и ссылка списка.
====================
*/
typedef struct snapshot_s {
	// [EN] sequence: snapshot sequence number used for delta/ack ordering. / [RU] sequence: номер последовательности снимка для дельт/подтверждений.
	int						sequence;
	// [EN] firstEntityState: head of the linked list of serialized entity states. / [RU] firstEntityState: голова связного списка сериализованных состояний сущностей.
	entityState_t *			firstEntityState;
	// [EN] pvs: bitmask of entities potentially visible to this client at snapshot time. / [RU] pvs: битовая маска сущностей, потенциально видимых клиенту на момент снимка.
	int						pvs[ENTITY_PVS_SIZE];
	// [EN] next: next snapshot in the client's snapshot list (or NULL). / [RU] next: следующий снимок в списке клиента (или NULL).
	struct snapshot_s *		next;
} snapshot_t;

// [EN] MAX_EVENT_PARAM_SIZE: 128 bytes - maximum serialized parameter payload of one entity network event. / [RU] MAX_EVENT_PARAM_SIZE: 128 байт — максимум сериализованных параметров одного сетевого события сущности.
const int MAX_EVENT_PARAM_SIZE		= 128;

/*
====================
[EN] entityNetEvent_t: queued/reliable network event for an entity (script
     events, sounds, effects): target spawn id, event id, timestamp, parameter
     payload and doubly-linked queue pointers.
[RU] entityNetEvent_t: поставленное в очередь/reliable сетевое событие сущности
     (скриптовые события, звуки, эффекты): spawn id цели, id события, время,
     параметры и указатели двусвязной очереди.
====================
*/
typedef struct entityNetEvent_s {
	// [EN] spawnId: packed spawn id of the entity the event applies to. / [RU] spawnId: упакованный spawn id сущности, к которой относится событие.
	int						spawnId;
	// [EN] event: event id (EV_* / script event number). / [RU] event: id события (EV_* / номер скриптового события).
	int						event;
	// [EN] time: game time (ms) when the event was generated/should run. / [RU] time: игровое время (мс), когда событие создано/должно выполниться.
	int						time;
	// [EN] paramsSize: number of valid bytes in paramsBuf. / [RU] paramsSize: число действительных байт в paramsBuf.
	int						paramsSize;
	// [EN] paramsBuf: inline payload of serialized event parameters (up to MAX_EVENT_PARAM_SIZE). / [RU] paramsBuf: встроенный буфер сериализованных параметров события (до MAX_EVENT_PARAM_SIZE).
	byte					paramsBuf[MAX_EVENT_PARAM_SIZE];
	// [EN] next: next event in the FIFO/ordered queue. / [RU] next: следующее событие в очереди.
	struct entityNetEvent_s	*next;
	// [EN] prev: previous event (doubly-linked for RemoveLast/out-of-order insertion). / [RU] prev: предыдущее событие (двусвязный список для RemoveLast/вставки по порядку).
	struct entityNetEvent_s *prev;
} entityNetEvent_t;

/*
====================
[EN] Reliable game message ids exchanged between server and clients
     (idMultiplayerGame/gameLocal network protocol): each byte id selects a
     handler in ServerProcessReliableMessage/ClientProcessReliableMessage.
[RU] Идентификаторы надёжных игровых сообщений между сервером и клиентами
     (сетевой протокол idMultiplayerGame/gameLocal): байт id выбирает
     обработчик в ServerProcessReliableMessage/ClientProcessReliableMessage.
====================
*/
enum {
	// [EN] INIT_DECL_REMAP: server asks client to reset/init its declaration index remap tables. / [RU] INIT_DECL_REMAP: сервер просит клиента инициализировать таблицы переназначения индексов деклараций.
	GAME_RELIABLE_MESSAGE_INIT_DECL_REMAP,
	// [EN] REMAP_DECL: tells client a declaration index mapping (type, server index, name -> local index). / [RU] REMAP_DECL: сообщает клиенту соответствие индекса декларации (тип, серверный индекс, имя -> локальный индекс).
	GAME_RELIABLE_MESSAGE_REMAP_DECL,
	// [EN] SPAWN_PLAYER: instructs client to spawn/attach the player entity for a client slot and sync its spawnId. / [RU] SPAWN_PLAYER: указывает клиенту создать/привязать сущность игрока для слота клиента и синхронизировать spawnId.
	GAME_RELIABLE_MESSAGE_SPAWN_PLAYER,
	// [EN] DELETE_ENT: delete the entity identified by its packed 32-bit spawnId. / [RU] DELETE_ENT: удалить сущность по упакованному 32-битному spawnId.
	GAME_RELIABLE_MESSAGE_DELETE_ENT,
	// [EN] CHAT: global text chat message (name + text) shown via mpGame.AddChatLine. / [RU] CHAT: общее текстовое сообщение чата (имя + текст), выводимое через mpGame.AddChatLine.
	GAME_RELIABLE_MESSAGE_CHAT,
	// [EN] TCHAT: team-only text chat message (server->client only; clients should not receive it). / [RU] TCHAT: командное текстовое сообщение чата (только сервер->клиент; клиенты его получать не должны).
	GAME_RELIABLE_MESSAGE_TCHAT,
	// [EN] SOUND_EVENT: predefined global multiplayer sound event (snd_evt_t) played by mpGame.PlayGlobalSound. / [RU] SOUND_EVENT: предопределённое глобальное MP-звуковое событие (snd_evt_t), проигрываемое mpGame.PlayGlobalSound.
	GAME_RELIABLE_MESSAGE_SOUND_EVENT,
	// [EN] SOUND_INDEX: play a global sound by remapped declaration index (server sound shader index -> client sound decl). / [RU] SOUND_INDEX: проиграть глобальный звук по переназначенному индексу декларации (индекс звука сервера -> декларация клиента).
	GAME_RELIABLE_MESSAGE_SOUND_INDEX,
	// [EN] DB: multiplayer game message event (msg_evt_t + two byte params) printed via mpGame.PrintMessageEvent. / [RU] DB: событие-сообщение MP (msg_evt_t + два байтовых параметра), выводимое через mpGame.PrintMessageEvent.
	GAME_RELIABLE_MESSAGE_DB,
	// [EN] KILL: multiplayer kill/obituary notification message. / [RU] KILL: уведомление об убийстве/obituary в мультиплеере.
	GAME_RELIABLE_MESSAGE_KILL,
	// [EN] DROPWEAPON: instruction to drop the current weapon on the client. / [RU] DROPWEAPON: указание сбросить текущее оружие на клиенте.
	GAME_RELIABLE_MESSAGE_DROPWEAPON,
	// [EN] RESTART: tells clients to perform MapRestart(). / [RU] RESTART: указывает клиентам выполнить MapRestart().
	GAME_RELIABLE_MESSAGE_RESTART,
	// [EN] SERVERINFO: delta dictionary update of gameLocal.serverInfo settings. / [RU] SERVERINFO: дельта-обновление словаря настроек gameLocal.serverInfo.
	GAME_RELIABLE_MESSAGE_SERVERINFO,
	// [EN] TOURNEYLINE: sets the recipient player's tourneyLine (queue position) in tournament mode. / [RU] TOURNEYLINE: задаёт tourneyLine (позицию в очереди) игрока в турнирном режиме.
	GAME_RELIABLE_MESSAGE_TOURNEYLINE,
	// [EN] CALLVOTE: multiplayer vote call message (contains vote string/client). / [RU] CALLVOTE: сообщение вызова голосования в мультиплеере (строка голосования/клиент).
	GAME_RELIABLE_MESSAGE_CALLVOTE,
	// [EN] CASTVOTE: multiplayer vote cast by a client. / [RU] CASTVOTE: голос клиента в голосовании.
	GAME_RELIABLE_MESSAGE_CASTVOTE,
	// [EN] STARTVOTE: starts vote UI/state on clients (vote string + initiator clientNum). / [RU] STARTVOTE: запускает UI/состояние голосования у клиентов (строка голосования + clientNum инициатора).
	GAME_RELIABLE_MESSAGE_STARTVOTE,
	// [EN] UPDATEVOTE: updates vote result/counts (result, yes count, no count). / [RU] UPDATEVOTE: обновляет результат/счётчики голосования (результат, голоса за, против).
	GAME_RELIABLE_MESSAGE_UPDATEVOTE,
	// [EN] PORTALSTATES: full array of render portal blocking states for every portal in the map. / [RU] PORTALSTATES: полный массив состояний блокировки всех порталов рендера карты.
	GAME_RELIABLE_MESSAGE_PORTALSTATES,
	// [EN] PORTAL: single portal state change (portal handle + NUM_RENDER_PORTAL_BITS blocking bits). / [RU] PORTAL: изменение состояния одного портала (хэндл портала + NUM_RENDER_PORTAL_BITS бит блокировки).
	GAME_RELIABLE_MESSAGE_PORTAL,
	// [EN] VCHAT: voice-chat/voice-command message handled by mpGame. / [RU] VCHAT: сообщение голосового чата/голосовой команды, обрабатываемое mpGame.
	GAME_RELIABLE_MESSAGE_VCHAT,
	// [EN] STARTSTATE: multiplayer match start state payload (teams/ready) read via mpGame.ClientReadStartState. / [RU] STARTSTATE: данные стартового состояния MP-матча (команды/готовность), читаемые mpGame.ClientReadStartState.
	GAME_RELIABLE_MESSAGE_STARTSTATE,
	// [EN] MENU: menu/UI-related reliable command message for the client. / [RU] MENU: надёжное сообщение команды меню/UI для клиента.
	GAME_RELIABLE_MESSAGE_MENU,
	// [EN] WARMUPTIME: warmup remaining time update read via mpGame.ClientReadWarmupTime. / [RU] WARMUPTIME: обновление оставшегося времени разминки через mpGame.ClientReadWarmupTime.
	GAME_RELIABLE_MESSAGE_WARMUPTIME,
	// [EN] EVENT: serialized entity network event (spawnId, event id, time, parameter data) queued in eventQueue. / [RU] EVENT: сериализованное сетевое событие сущности (spawnId, id события, время, параметры), ставится в eventQueue.
	GAME_RELIABLE_MESSAGE_EVENT
};

/*
====================
[EN] gameState_t: lifecycle state of gameLocal (uninitialized, no map, spawning
     a map, normal gameplay, shutting down a map); used by SpawnEntityDef/map
     load/save code to know what phase the game is in.
[RU] gameState_t: состояние жизненного цикла gameLocal (не инициализировано,
     нет карты, спавн карты, обычная игра, выгрузка карты); используется
     SpawnEntityDef/загрузкой/сохранением для определения фазы игры.
====================
*/
typedef enum {
	// [EN] GAMESTATE_UNINITIALIZED: before Init() has run (original trailing comment translated). / [RU] GAMESTATE_UNINITIALIZED: до вызова Init() (перевод оригинального комментария).
	GAMESTATE_UNINITIALIZED,		// prior to Init being called
	// [EN] GAMESTATE_NOMAP: initialized but no map currently loaded (original trailing comment translated). / [RU] GAMESTATE_NOMAP: инициализировано, но карта не загружена (перевод оригинального комментария).
	GAMESTATE_NOMAP,				// no map loaded
	// [EN] GAMESTATE_STARTUP: inside InitFromNewMap(), spawning map entities (original trailing comment translated). / [RU] GAMESTATE_STARTUP: внутри InitFromNewMap(), спавн сущностей карты (перевод оригинального комментария).
	GAMESTATE_STARTUP,				// inside InitFromNewMap().  spawning map entities.
	// [EN] GAMESTATE_ACTIVE: normal gameplay running (original trailing comment translated). / [RU] GAMESTATE_ACTIVE: обычный игровой процесс (перевод оригинального комментария).
	GAMESTATE_ACTIVE,				// normal gameplay
	// [EN] GAMESTATE_SHUTDOWN: inside MapShutdown(), clearing memory/resources (original trailing comment translated). / [RU] GAMESTATE_SHUTDOWN: внутри MapShutdown(), очистка памяти/ресурсов (перевод оригинального комментария).
	GAMESTATE_SHUTDOWN				// inside MapShutdown().  clearing memory.
} gameState_t;

/*
====================
[EN] spawnSpot_t: candidate multiplayer/single spawn point entity plus distance
     used when sorting/choosing spawn spots.
[RU] spawnSpot_t: сущность-кандидат точки спавна (MP/одиночная игра) и
     дистанция, используемые при сортировке/выборе точек спавна.
====================
*/
typedef struct {
	// [EN] ent: entity acting as a spawn spot (info_player_start, team spawn, etc.). / [RU] ent: сущность-точка спавна (info_player_start, командный спавн и т.п.).
	idEntity	*ent;
	// [EN] dist: computed distance rank used to choose/sort spots. / [RU] dist: вычисленный ранжирующий показатель дистанции для выбора/сортировки точек.
	int			dist;
} spawnSpot_t;

//============================================================================

/*
====================
[EN] idEventQueue: doubly-linked FIFO (with optional out-of-order handling) of
     entityNetEvent_t network events. Events are allocated/freed through an
     idBlockAlloc<entityNetEvent_t,32>; used as gameLocal.eventQueue (client
     event queue) and gameLocal.savedEventQueue (saved during saves/predict).
[RU] idEventQueue: двусвязная FIFO-очередь (с обработкой нарушений порядка)
     сетевых событий entityNetEvent_t. События выделяются/освобождаются через
     idBlockAlloc<entityNetEvent_t,32>; используется как gameLocal.eventQueue
     (очередь событий клиента) и gameLocal.savedEventQueue (сохраняемая
     очередь).
====================
*/
class idEventQueue {
public:
	// [EN] outOfOrderBehaviour_t: policy when Enqueue receives an event older than the queue tail. / [RU] outOfOrderBehaviour_t: политика при добавлении события старше хвоста очереди.
	typedef enum {
		// [EN] OUTOFORDER_IGNORE: append event to the end even if out of order. / [RU] OUTOFORDER_IGNORE: добавить событие в конец даже при нарушении порядка.
		OUTOFORDER_IGNORE,
		// [EN] OUTOFORDER_DROP: drop/remove older tail events until the queue is ordered before appending. / [RU] OUTOFORDER_DROP: удалить более старые события с хвоста, пока очередь не станет упорядоченной, затем добавить.
		OUTOFORDER_DROP,
		// [EN] OUTOFORDER_SORT: insert event at its sorted position by timestamp (marked untested in original). / [RU] OUTOFORDER_SORT: вставить событие в отсортированную по времени позицию (в оригинале помечено как непроверенное).
		OUTOFORDER_SORT
	} outOfOrderBehaviour_t;

							// [EN] Inline constructor: empty queue (start = end = NULL). / [RU] Inline-конструктор: пустая очередь (start = end = NULL).
							idEventQueue() : start( NULL ), end( NULL ) {}

	// [EN] Alloc: takes an entityNetEvent_t from eventAllocator and clears its next/prev links. / [RU] Alloc: берёт entityNetEvent_t из eventAllocator, обнуляя next/prev.
	entityNetEvent_t *		Alloc();
	// [EN] Free: returns an unlinked event to eventAllocator (asserts next/prev are NULL). / [RU] Free: возвращает отвязанное событие в eventAllocator (assert next/prev == NULL).
	void					Free( entityNetEvent_t *event );
	// [EN] Shutdown: frees the block allocator and reinitializes the queue as empty. / [RU] Shutdown: освобождает блочный аллокатор и переинициализирует очередь пустой.
	void					Shutdown();

	// [EN] Init: sets start = end = NULL (drops links to any queued events without freeing them). / [RU] Init: ставит start = end = NULL (сбрасывает ссылки на события без их освобождения).
	void					Init();
	// [EN] Enqueue: appends event using the chosen out-of-order behaviour (DROP scans/removes tail events with later time, SORT inserts by event->time, otherwise append). / [RU] Enqueue: добавляет событие с выбранной политикой (DROP удаляет с хвоста события с большим time, SORT вставляет по event->time, иначе в конец).
	void					Enqueue( entityNetEvent_t* event, outOfOrderBehaviour_t oooBehaviour );
	// [EN] Dequeue: removes and returns the event at the front (start), or NULL if empty. / [RU] Dequeue: извлекает и возвращает событие из начала очереди (start) или NULL если пусто.
	entityNetEvent_t *		Dequeue( void );
	// [EN] RemoveLast: removes and returns the event at the tail (end), or NULL if empty. / [RU] RemoveLast: извлекает и возвращает событие с хвоста очереди (end) или NULL если пусто.
	entityNetEvent_t *		RemoveLast( void );

	// [EN] Start: inline returns the first event pointer (for iteration). / [RU] Start: inline возвращает указатель первого события (для обхода).
	entityNetEvent_t *		Start( void ) { return start; }

private:
	// [EN] start: head (oldest/first) event of the queue. / [RU] start: голова (первое) очереди.
	entityNetEvent_t *					start;
	// [EN] end: tail (newest/last) event of the queue. / [RU] end: хвост (последнее) очереди.
	entityNetEvent_t *					end;
	// [EN] eventAllocator: block allocator for entityNetEvent_t objects (blocks of 32). / [RU] eventAllocator: блочный аллокатор для entityNetEvent_t (блоки по 32).
	idBlockAlloc<entityNetEvent_t,32>	eventAllocator;
};

//============================================================================

/*
====================
[EN] idEntityPtr<type>: type-safe, save/network-safe reference to an entity.
     Instead of a raw pointer it stores a packed 32-bit spawnId:
       spawnId = (gameLocal.spawnIds[entityNumber] << GENTITYNUM_BITS) | entityNumber.
     IsValid/GetEntity compare the stored generation/spawn-id against
     gameLocal.spawnIds[slot], so stale references to deleted/reused entity
     slots safely return NULL/false. Pointer is re-resolved on demand; no
     ownership. Inline template methods are defined after idGameLocal.
[RU] idEntityPtr<type>: типобезопасная и сохраняемая/сетевая ссылка на
     сущность. Вместо сырого указателя хранит упакованный 32-битный spawnId:
       spawnId = (gameLocal.spawnIds[entityNumber] << GENTITYNUM_BITS) | entityNumber.
     IsValid/GetEntity сверяют сохранённое поколение со
     gameLocal.spawnIds[слот], поэтому устаревшие ссылки на удалённые/
     переиспользованные слоты безопасно дают NULL/false. Указатель
     разыменовывается по запросу; владения нет. Inline-методы шаблона
     определены после idGameLocal.
====================
*/
template< class type >
class idEntityPtr {
public:
							// [EN] Constructor: spawnId = 0 (null reference). / [RU] Конструктор: spawnId = 0 (пустая ссылка).
							idEntityPtr();

	// [EN] Existing comment translation: "save games" - Save/Restore below serialize the packed spawnId. / [RU] Перевод существующего комментария: «сохранения» — Save/Restore ниже сериализуют упакованный spawnId.
	// save games
	// [EN] Save: writes spawnId (int) to the savegame (original trailing comment translated). / [RU] Save: записывает spawnId (int) в сохранение (перевод оригинального комментария).
	void					Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: reads spawnId back from the savegame (original trailing comment translated). / [RU] Restore: читает spawnId обратно из сохранения (перевод оригинального комментария).
	void					Restore( idRestoreGame *savefile );					// unarchives object from save game file

	// [EN] operator=: assigns an entity pointer by packing its current slot and spawnIds value into spawnId (NULL -> 0); returns *this. / [RU] operator=: присваивает указатель сущности, упаковывая слот и spawnIds в spawnId (NULL -> 0); возвращает *this.
	idEntityPtr<type> &		operator=( type *ent );

	// [EN] Existing comment translation: "synchronize entity pointers over the network" - GetSpawnId/SetSpawnId/UpdateSpawnId exchange packed ids in snapshots/events. / [RU] Перевод существующего комментария: «синхронизировать указатели сущностей по сети» — GetSpawnId/SetSpawnId/UpdateSpawnId передают упакованные id в снимках/событиях.
	// synchronize entity pointers over the network
	// [EN] GetSpawnId: inline returns packed 32-bit spawn id stored in this reference. / [RU] GetSpawnId: inline возвращает упакованный 32-битный spawn id этой ссылки.
	int						GetSpawnId( void ) const { return spawnId; }
	// [EN] SetSpawnId: validates/sets spawnId from a network id; returns false if unchanged (or entity missing) and true if accepted. / [RU] SetSpawnId: проверяет/задаёт spawnId из сетевого id; false если не изменился (или сущность отсутствует), true если принят.
	bool					SetSpawnId( int id );
	// [EN] UpdateSpawnId: refreshes/revalidates the stored spawnId against current gameLocal entity table (used after snapshot/entity registration). / [RU] UpdateSpawnId: обновляет/перепроверяет сохранённый spawnId по текущей таблице сущностей gameLocal (после снимка/регистрации).
	bool					UpdateSpawnId( void );

	// [EN] IsValid: returns true if the referenced slot still holds the same spawn generation (entity alive and matching). / [RU] IsValid: возвращает true, если слот всё ещё содержит ту же генерацию spawn (сущность жива и совпадает).
	bool					IsValid( void ) const;
	// [EN] GetEntity: resolves and returns the typed entity pointer, or NULL if the slot is empty/reused/deleted. / [RU] GetEntity: возвращает типизированный указатель сущности или NULL если слот пуст/переиспользован/удалён.
	type *					GetEntity( void ) const;
	// [EN] GetEntityNum: returns the low GENTITYNUM_BITS bits of spawnId (slot index) without validating it. / [RU] GetEntityNum: возвращает младшие GENTITYNUM_BITS бит spawnId (индекс слота) без проверки.
	int						GetEntityNum( void ) const;

private:
	// [EN] spawnId: packed (spawn generation << GENTITYNUM_BITS) | entity slot; 0 means empty. / [RU] spawnId: упакованный (поколение spawn << GENTITYNUM_BITS) | слот сущности; 0 = пусто.
	int						spawnId;
};

//============================================================================

/*
====================
[EN] idGameLocal: the game module's world/rule manager and implementation of
     the public idGame interface (one global instance gameLocal). Owns:
       - registries: entities[MAX_GENTITIES], spawnIds generation array, name
         entityHash, firstFreeIndex, worldspawn, spawnedEntities/activeEntities
         lists, spawnSpots/initialSpots for player spawning;
       - gameplay subsystems: idClip clip (collisions/traces), idPush push
         (pushing), idPVS pvs (visibility/alert), AAS list, idMultiplayerGame
         mpGame, smoke particles, edit entities, camera, location entities;
       - scripts: idProgram program, frameCommandThread and per-map script init;
       - time/state: framenum/time/previousTime, static msec, gameState,
         gameType/isMultiplayer/isServer/isClient/localClientNum, cinematics;
       - networking: reliable-message ids, per-client userInfo/usercmds and
         declaration remaps, entityState/snapshot pools and lists, event queues,
         snapshot write/read/apply, client prediction, lagometer;
       - persistence: SaveGame/InitFromSaveGame, persistent player/level dicts,
         map load/restart/shutdown;
       - utility/debug: Printf/Warning/Error, entity lookup/spawn/hash, radius
         damage/push, decals/blood, AAS obstacles, entity target lookup, post
         map loading.
     In the game: gameLocal is the hub every entity/system calls to spawn
     things, find entities, trace/damage/alert, run scripts, load maps/saves
     and synchronize multiplayer clients.
[RU] idGameLocal: менеджер мира/правил игрового модуля и реализация публичного
     интерфейса idGame (один глобальный экземпляр gameLocal). Владеет:
       - реестрами: entities[MAX_GENTITIES], массив поколений spawnIds, хэш
         имён entityHash, firstFreeIndex, worldspawn, списки spawnedEntities/
         activeEntities, spawnSpots/initialSpots для спавна игроков;
       - игровыми подсистемами: idClip clip (столкновения/трассы), idPush push
         (толкание), idPVS pvs (видимость/оповещения), список AAS,
         idMultiplayerGame mpGame, дымовые частицы, редактор сущностей, камера,
         сущности-локации;
       - скриптами: idProgram program, frameCommandThread и инициализация
         скриптов карты;
       - временем/состоянием: framenum/time/previousTime, статический msec,
         gamestate, gameType/isMultiplayer/isServer/isClient/localClientNum,
         катсцены;
       - сетью: id reliable-сообщений, userInfo/usercmds по клиентам и
         переназначение деклараций, пулы/списки entityState/snapshot, очереди
         событий, запись/чтение/применение снимков, предсказание клиента,
         лагометр;
       - сохранением: SaveGame/InitFromSaveGame, словари постоянных данных
         игрока/уровня, загрузка/рестарт/выгрузка карты;
       - утилитами/отладкой: Printf/Warning/Error, поиск/спавн/хэш сущностей,
         радиусный урон/толчок, декали/кровь, препятствия AAS, поиск целей,
         пост-загрузочные операции карты.
     В игре: gameLocal — центральная точка, куда обращаются все сущности/
     системы для спавна, поиска сущностей, трасс/урона/оповещений, запуска
     скриптов, загрузки карт/сохранений и синхронизации MP-клиентов.
====================
*/
class idGameLocal : public idGame {
public:
	// [EN] serverInfo: server settings dictionary (numclients, si_map, gametype, timelimit, etc.) copied from CVAR_SERVERINFO/server settings (original trailing comment translated). / [RU] serverInfo: словарь серверных настроек (numclients, si_map, gametype, timelimit и т.д.), копируемый из CVAR_SERVERINFO/настроек сервера (перевод оригинального комментария).
	idDict					serverInfo;				// all the tunable parameters, like numclients, etc
	// [EN] numClients: validated number of active clients pulled from serverInfo ("numclients") (original trailing comment translated). / [RU] numClients: проверенное число активных клиентов из serverInfo ("numclients") (перевод оригинального комментария).
	int						numClients;				// pulled from serverInfo and verified
	// [EN] userInfo: per-client user settings dictionaries (name, model, skin, team, ready, ui_* cvars) (original trailing comment translated). / [RU] userInfo: словари пользовательских настроек каждого клиента (имя, модель, кожа, команда, готовность, ui_* cvar'ы) (перевод оригинального комментария).
	idDict					userInfo[MAX_CLIENTS];	// client specific settings
	// [EN] usercmds: most recent usercmd_t input command received for each client (original trailing comment translated). / [RU] usercmds: последняя команда ввода usercmd_t, полученная от каждого клиента (перевод оригинального комментария).
	usercmd_t				usercmds[MAX_CLIENTS];	// client input commands
	// [EN] persistentPlayerInfo: per-client dictionary persisted across level transitions (inventory/health/weapon via idPlayer::SavePersistantInfo). / [RU] persistentPlayerInfo: словарь каждого клиента, сохраняемый между уровнями (инвентарь/здоровье/оружие через idPlayer::SavePersistantInfo).
	idDict					persistentPlayerInfo[MAX_CLIENTS];
	// [EN] entities: central entity pointer table indexed by entity number (original trailing comment: "index to entities"). / [RU] entities: центральная таблица указателей сущностей по номеру (оригинальный комментарий: "index to entities").
	idEntity *				entities[MAX_GENTITIES];// index to entities
	// [EN] spawnIds: per-slot spawn generation/counter paired with entities[] for idEntityPtr validation (original trailing comment translated). / [RU] spawnIds: поколение/счётчик spawn для каждого слота в паре с entities[] для проверки idEntityPtr (перевод оригинального комментария).
	int						spawnIds[MAX_GENTITIES];// for use in idEntityPtr
	// [EN] firstFreeIndex: hint index where search for a free entity slot starts (original trailing comment translated). / [RU] firstFreeIndex: подсказка индекса, с которого начинается поиск свободного слота сущности (перевод оригинального комментария).
	int						firstFreeIndex;			// first free index in the entities array
	// [EN] num_entities: current number of used entity slots (<= MAX_GENTITIES; original trailing comment translated). / [RU] num_entities: текущее число занятых слотов сущностей (<= MAX_GENTITIES; перевод оригинального комментария).
	int						num_entities;			// current number <= MAX_GENTITIES
	// [EN] entityHash: hash table mapping entity name strings to entity numbers for fast FindEntity (original trailing comment translated). / [RU] entityHash: хэш-таблица имён сущностей -> номеров для быстрого FindEntity (перевод оригинального комментария).
	idHashIndex				entityHash;				// hash table to quickly find entities by name
	// [EN] world: worldspawn entity pointer (world geometry/global environment) (original trailing comment: "world entity"). / [RU] world: указатель на сущность worldspawn (геометрия мира/окружение) (оригинальный комментарий: "world entity").
	idWorldspawn *			world;					// world entity
	// [EN] spawnedEntities: linked list of every currently spawned entity (original trailing comment translated). / [RU] spawnedEntities: связный список всех заспавненных сущностей (перевод оригинального комментария).
	idLinkList<idEntity>	spawnedEntities;		// all spawned entities
	// [EN] activeEntities: linked list of entities with non-zero thinkFlags (thinking/physics/anim active) (original trailing comment translated). / [RU] activeEntities: связный список сущностей с ненулевыми thinkFlags (активное мышление/физика/анимация) (перевод оригинального комментария).
	idLinkList<idEntity>	activeEntities;			// all thinking entities (idEntity::thinkFlags != 0)
	// [EN] numEntitiesToDeactivate: count of entities that became inactive this frame (used to retire them from active list; original trailing comment translated). / [RU] numEntitiesToDeactivate: число сущностей, ставших неактивными в этом кадре (для удаления из активного списка; перевод оригинального комментария).
	int						numEntitiesToDeactivate;// number of entities that became inactive in current frame
	// [EN] sortPushers: if true, activeEntities must be re-sorted to place pushers at the front (original trailing comment translated). / [RU] sortPushers: если true, activeEntities нужно пересортировать, поставив толкатели в начало (перевод оригинального комментария).
	bool					sortPushers;			// true if active lists needs to be reordered to place pushers at the front
	// [EN] sortTeamMasters: if true, re-sort active list so physics team masters precede their slaves (original trailing comment translated). / [RU] sortTeamMasters: если true, пересортировать активный список так, чтобы мастера физических групп шли перед ведомыми (перевод оригинального комментария).
	bool					sortTeamMasters;		// true if active lists needs to be reordered to place physics team masters before their slaves
	// [EN] persistentLevelInfo: dictionary of level-related arguments kept across levels (original trailing comment translated). / [RU] persistentLevelInfo: словарь аргументов уровня, сохраняемых между уровнями (перевод оригинального комментария).
	idDict					persistentLevelInfo;	// contains args that are kept around between levels

	// can be used to automatically effect every material in the world that references globalParms
	// [EN] globalShaderParms: MAX_GLOBAL_SHADER_PARMS values applied to all world materials referencing global parms (original comment translated). / [RU] globalShaderParms: MAX_GLOBAL_SHADER_PARMS значений, применяемых ко всем материалам мира со ссылками на глобальные параметры (перевод оригинального комментария).
	float					globalShaderParms[ MAX_GLOBAL_SHADER_PARMS ];

	// [EN] random: shared idRandom number generator for game logic (spawn/wander/loot/chatter randomness; original trailing comment translated). / [RU] random: общий генератор случайных чисел idRandom для игровой логики (спавн/блуждание/добыча/болтовня; перевод оригинального комментария).
	idRandom				random;					// random number generator used throughout the game

	// [EN] program: loaded script program/data space for the current map (original trailing comment translated). / [RU] program: загруженная скриптовая программа/пространство данных текущей карты (перевод оригинального комментария).
	idProgram				program;				// currently loaded script and data space
	// [EN] frameCommandThread: script thread currently executing animation frame commands (or NULL). / [RU] frameCommandThread: скриптовый поток, выполняющий команды кадров анимации (или NULL).
	idThread *				frameCommandThread;

	// [EN] clip: central collision/clip world used for traces, contacts, contents (original trailing comment: "collision detection"). / [RU] clip: центральный мир столкновений/клипов для трасс, контактов, содержимого (оригинальный комментарий: "collision detection").
	idClip					clip;					// collision detection
	// [EN] push: geometric pushing solver for pushers/movers (original trailing comment translated). / [RU] push: решатель геометрического толкания для толкателей/платформ (перевод оригинального комментария).
	idPush					push;					// geometric pushing
	// [EN] pvs: potentially visible set manager for area/entity visibility (original trailing comment translated). / [RU] pvs: менеджер потенциально видимых множеств для видимости областей/сущностей (перевод оригинального комментария).
	idPVS					pvs;					// potential visible set

	// [EN] testmodel: developer test model entity (model viewer/animation testing; original trailing comment translated). / [RU] testmodel: отладочная сущность тестовой модели (просмотр моделей/анимаций; перевод оригинального комментария).
	idTestModel *			testmodel;				// for development testing of models
	// [EN] testFx: developer test effect entity for FX testing (original trailing comment translated). / [RU] testFx: отладочная сущность тестового эффекта (перевод оригинального комментария).
	idEntityFx *			testFx;					// for development testing of fx

	// [EN] sessionCommand: string a target_sessionCommand/script can set to return a command to the session (original trailing comment translated). / [RU] sessionCommand: строка, которую target_sessionCommand/скрипт может установить для возврата команды сессии (перевод оригинального комментария).
	idStr					sessionCommand;			// a target_sessionCommand can set this to return something to the session

	// [EN] mpGame: multiplayer game rules/state (chat, votes, scoreboard, warmup, teams) (original trailing comment translated). / [RU] mpGame: правила/состояние многопользовательской игры (чат, голосования, табло, разминка, команды) (перевод оригинального комментария).
	idMultiplayerGame		mpGame;					// handles rules for standard dm

	// [EN] smokeParticles: global smoke trail particle system manager (original trailing comment translated). / [RU] smokeParticles: глобальный менеджер систем дымовых следов/частиц (перевод оригинального комментария).
	idSmokeParticles *		smokeParticles;			// global smoke trails
	// [EN] editEntities: in-game entity editing helper (original trailing comment translated). / [RU] editEntities: помощник редактирования сущностей в игре (перевод оригинального комментария).
	idEditEntities *		editEntities;			// in game editing

	// [EN] cinematicSkipTime: gameLocal.time (ms) before which skipping a cinematic is disallowed (prevents accidental skip from firefight; original trailing comment translated). / [RU] cinematicSkipTime: время gameLocal.time (мс), до которого нельзя пропустить катсцену (защита от случайного пропуска в бою; перевод оригинального комментария).
	int						cinematicSkipTime;		// don't allow skipping cinemetics until this time has passed so player doesn't skip out accidently from a firefight
	// [EN] cinematicStopTime: time when the current cinematic sequence stops/was stopped (avoids resetting skip time on every camera change; original trailing comment translated). / [RU] cinematicStopTime: время остановки текущей катсцены (чтобы не сбрасывать время пропуска на каждой смене камеры; перевод оригинального комментария).
	int						cinematicStopTime;		// cinematics have several camera changes, so keep track of when we stop them so that we don't reset cinematicSkipTime unnecessarily
	// [EN] cinematicMaxSkipTime: safety deadline for ending a skipped cinematic (guards against infinite camera loops; original trailing comment translated). / [RU] cinematicMaxSkipTime: предельное время завершения пропущенной катсцены (защита от бесконечных циклов камер; перевод оригинального комментария).
	int						cinematicMaxSkipTime;	// time to end cinematic when skipping.  there's a possibility of an infinite loop if the map isn't set up right.
	// [EN] inCinematic: true while a story cinematic plays and player controls are frozen (original trailing comment translated). / [RU] inCinematic: true пока идёт сюжетная катсцена и управление игрока заморожено (перевод оригинального комментария).
	bool					inCinematic;			// game is playing cinematic (player controls frozen)
	// [EN] skipCinematic: true when the current cinematic is being skipped/fast-forwarded. / [RU] skipCinematic: true когда текущая катсцена пропускается/ускоряется.
	bool					skipCinematic;

													// are kept up to date with changes to serverInfo
	// [EN] framenum: frame counter (incremented each game frame; kept in sync with serverInfo changes; original comment translated). / [RU] framenum: счётчик кадров (увеличивается каждый игровой кадр; синхронизируется с serverInfo; перевод оригинального комментария).
	int						framenum;
	// [EN] previousTime: game time in ms of the previous frame (original trailing comment translated). / [RU] previousTime: игровое время в мс прошлого кадра (перевод оригинального комментария).
	int						previousTime;			// time in msec of last frame
	// [EN] time: current game time in milliseconds (original trailing comment: "in msec"). / [RU] time: текущее игровое время в миллисекундах (оригинальный комментарий: "in msec").
	int						time;					// in msec
	// [EN] msec: fixed duration of one game frame/tick in milliseconds = USERCMD_MSEC (original trailing comment translated). / [RU] msec: фиксированная длительность одного игрового кадра/тика в мс = USERCMD_MSEC (перевод оригинального комментария).
	static const int		msec = USERCMD_MSEC;	// time since last update in milliseconds

	// [EN] vacuumAreaNum: AAS area number of the level's vacuum/outside region, or -1 if the map has none (original trailing comment translated). / [RU] vacuumAreaNum: номер AAS-области вакуума/внешней зоны уровня или -1 если её нет (перевод оригинального комментария).
	int						vacuumAreaNum;			// -1 if level doesn't have any outside areas

	// [EN] gameType: current game mode (single player, DM, TDM, Last Man Standing, etc.) as gameType_t. / [RU] gameType: текущий игровой режим (одиночная, DM, TDM, Last Man Standing и т.д.) типа gameType_t.
	gameType_t				gameType;
	// [EN] isMultiplayer: true when the game runs in multiplayer mode (original trailing comment translated). / [RU] isMultiplayer: true когда игра идёт в многопользовательском режиме (перевод оригинального комментария).
	bool					isMultiplayer;			// set if the game is run in multiplayer mode
	// [EN] isServer: true when this process is a listen/dedicated server running authoritative game logic (original trailing comment translated). / [RU] isServer: true когда процесс — listen/dedicated сервер с авторитетной игровой логикой (перевод оригинального комментария).
	bool					isServer;				// set if the game is run for a dedicated or listen server
	// [EN] isClient: true when this process runs a client side (listen server has isClient=false; original trailing comment translated). / [RU] isClient: true когда процесс — клиент (у listen-сервера isClient=false; перевод оригинального комментария).
	bool					isClient;				// set if the game is run for a client
													// [EN] Existing comment translation: "discriminates between the RunFrame path and the ClientPrediction path; NOTE: on a listen server, isClient is false". / [RU] Перевод существующего комментария: «различает путь RunFrame и путь ClientPrediction; ПРИМЕЧАНИЕ: на listen-сервере isClient == false».
													// discriminates between the RunFrame path and the ClientPrediction path
													// NOTE: on a listen server, isClient is false
	// [EN] localClientNum: client slot number of the local player on this process; -1 on dedicated server (original trailing comment translated). / [RU] localClientNum: номер слота локального игрока в этом процессе; -1 на выделенном сервере (перевод оригинального комментария).
	int						localClientNum;			// number of the local client. MP: -1 on a dedicated
	// [EN] snapshotEntities: linked list of entities present in the last received/created snapshot (original trailing comment translated). / [RU] snapshotEntities: связный список сущностей из последнего полученного/созданного снимка (перевод оригинального комментария).
	idLinkList<idEntity>	snapshotEntities;		// entities from the last snapshot
	// [EN] realClientTime: client-side accumulated real time (not prediction game time; original trailing comment translated). / [RU] realClientTime: накопленное реальное время клиента (не игровое время предсказания; перевод оригинального комментария).
	int						realClientTime;			// real client time
	// [EN] isNewFrame: true if this is a fresh game frame rather than a prediction rerun (original trailing comment translated). / [RU] isNewFrame: true если это новый игровой кадр, а не повтор предсказания (перевод оригинального комментария).
	bool					isNewFrame;				// true if this is a new game frame, not a rerun due to prediction
	// [EN] clientSmoothing: interpolation/smoothing factor for other clients' movement in view (original trailing comment translated). / [RU] clientSmoothing: коэффициент сглаживания/интерполяции движения других клиентов в виде (перевод оригинального комментария).
	float					clientSmoothing;		// smoothing of other clients in the view
	// [EN] entityDefBits: number of bits needed to store an entityDef index in network messages (original trailing comment translated). / [RU] entityDefBits: число бит для индекса entityDef в сетевых сообщениях (перевод оригинального комментария).
	int						entityDefBits;			// bits required to store an entity def number

	// [EN] sufaceTypeNames (spelling from original): static table of text names for surface types MAX_SURFACE_TYPES (footstep/impact sounds etc; original trailing comment translated). / [RU] sufaceTypeNames (написание из оригинала): статическая таблица текстовых имён типов поверхностей MAX_SURFACE_TYPES (звуки шагов/попаданий и т.п.; перевод оригинального комментария).
	static const char *		sufaceTypeNames[ MAX_SURFACE_TYPES ];	// text names for surface types

	// [EN] lastGUIEnt: last entity with a GUI found by Cmd_NextGUI_f debug command (original trailing comment translated). / [RU] lastGUIEnt: последняя сущность с GUI, найденная отладочной командой Cmd_NextGUI_f (перевод оригинального комментария).
	idEntityPtr<idEntity>	lastGUIEnt;				// last entity with a GUI, used by Cmd_NextGUI_f
	// [EN] lastGUI: last GUI index on lastGUIEnt (original trailing comment translated). / [RU] lastGUI: последний индекс GUI на lastGUIEnt (перевод оригинального комментария).
	int						lastGUI;				// last GUI on the lastGUIEnt

	// ---------------------- Public idGame Interface -------------------

							// [EN] Constructor: initializes gameLocal members/pointers to empty before Init (no map/world loaded). / [RU] Конструктор: инициализирует члены/указатели gameLocal в пустое состояние до Init (карта/мир не загружены).
							idGameLocal();

	// [EN] Init: initializes the game module once at startup: console commands, cvars, game error/type registration, async network, random, AAS list, etc. / [RU] Init: инициализация игрового модуля при старте: консольные команды, cvar'ы, типы/ошибки игры, async-сеть, random, список AAS и т.д.
	virtual void			Init( void );
	// [EN] Shutdown: frees game module resources/shuts down network/AAS/console commands and resets singleton state. / [RU] Shutdown: освобождает ресурсы игрового модуля, выключает сеть/AAS/консольные команды и сбрасывает состояние синглтона.
	virtual void			Shutdown( void );
	// [EN] SetLocalClient: sets which client slot is the local client (initializes local player view/input context; -1 for dedicated server). / [RU] SetLocalClient: задаёт слот локального клиента (инициализирует контекст вида/ввода локального игрока; -1 для выделенного сервера).
	virtual void			SetLocalClient( int clientNum );
	// [EN] ThrottleUserInfo: delegates to mpGame.ThrottleUserInfo() to rate-limit client userInfo changes/messages in MP. / [RU] ThrottleUserInfo: делегирует mpGame.ThrottleUserInfo() для ограничения частоты смен/сообщений userInfo в MP.
	virtual void			ThrottleUserInfo( void );
	// [EN] SetUserInfo: validates/stores a client's userInfo dict (name/skin/team/ready/ui_*); canModify permits server corrections; returns stored dict or NULL. / [RU] SetUserInfo: проверяет/сохраняет словарь userInfo клиента (имя/кожа/команда/готовность/ui_*); canModify разрешает исправления сервера; возвращает сохранённый словарь или NULL.
	virtual const idDict *	SetUserInfo( int clientNum, const idDict &userInfo, bool isClient, bool canModify );
	// [EN] GetUserInfo: returns pointer to the stored userInfo dict for clientNum (or NULL if invalid). / [RU] GetUserInfo: возвращает указатель на сохранённый userInfo клиента (или NULL если неверный номер).
	virtual const idDict *	GetUserInfo( int clientNum );
	// [EN] SetServerInfo: stores serverInfo dict and updates derived quick-access flags via UpdateServerInfoFlags(). / [RU] SetServerInfo: сохраняет словарь serverInfo и обновляет производные флаги через UpdateServerInfoFlags().
	virtual void			SetServerInfo( const idDict &serverInfo );

	// [EN] GetPersistentPlayerInfo: returns persistentPlayerInfo dictionary for a client across level transitions. / [RU] GetPersistentPlayerInfo: возвращает словарь persistentPlayerInfo клиента между уровнями.
	virtual const idDict &	GetPersistentPlayerInfo( int clientNum );
	// [EN] SetPersistentPlayerInfo: replaces persistentPlayerInfo[clientNum] from a dict (used on level changes/MP state sync). / [RU] SetPersistentPlayerInfo: заменяет persistentPlayerInfo[clientNum] из словаря (смена уровня/синхронизация MP).
	virtual void			SetPersistentPlayerInfo( int clientNum, const idDict &playerInfo );
	// [EN] InitFromNewMap: loads and starts a fresh map: assigns render/sound worlds, sets up gameType/flags, resets/clears state, loads map, spawns entities/world, initializes scripts/PVS/spawns. / [RU] InitFromNewMap: загружает и запускает новую карту: назначает render/sound миры, настраивает gameType/флаги, сбрасывает состояние, загружает карту, спавнит сущности/мир, инициализирует скрипты/PVS/спавны.
	virtual void			InitFromNewMap( const char *mapName, idRenderWorld *renderWorld, idSoundWorld *soundWorld, bool isServer, bool isClient, int randSeed );
	// [EN] InitFromSaveGame: restores a saved game into a loaded map world: reads game/entity state from saveGameFile and reconstructs entities/PVS/scripts; returns false on failure. / [RU] InitFromSaveGame: восстанавливает сохранённую игру в мир карты: читает состояние игры/сущностей из saveGameFile и восстанавливает сущности/PVS/скрипты; false при ошибке.
	virtual bool			InitFromSaveGame( const char *mapName, idRenderWorld *renderWorld, idSoundWorld *soundWorld, idFile *saveGameFile );
	// [EN] SaveGame: writes full game state (map, globals, entities/classes, scripts, event queue, spawn ids, level info) to saveGameFile. / [RU] SaveGame: записывает полное состояние игры (карту, глобалы, сущности/классы, скрипты, очередь событий, spawn id, данные уровня) в saveGameFile.
	virtual void			SaveGame( idFile *saveGameFile );
	// [EN] MapShutdown: tears down the current map: clears clients/entities/scripts, frees snapshots/AAS/media, sets GAMESTATE_SHUTDOWN/NOMAP. / [RU] MapShutdown: выгружает текущую карту: очищает клиентов/сущности/скрипты, освобождает снимки/AAS/медиа, ставит GAMESTATE_SHUTDOWN/NOMAP.
	virtual void			MapShutdown( void );
	// [EN] CacheDictionaryMedia: precaches all media (models/sounds/materials/skins/etc.) referenced by keys in dict before use. / [RU] CacheDictionaryMedia: кэширует все медиа (модели/звуки/материалы/скины и т.п.) по ключам dict до использования.
	virtual void			CacheDictionaryMedia( const idDict *dict );
	// [EN] SpawnPlayer: spawns/creates the idPlayer entity for a client slot (MP/local player setup, userInfo, initial spawn). / [RU] SpawnPlayer: создаёт/спавнит сущность idPlayer для слота клиента (настройка MP/локального игрока, userInfo, начальный спавн).
	virtual void			SpawnPlayer( int clientNum );
	// [EN] RunFrame: runs one authoritative game frame: applies client usercmds, runs entity think/physics/animations/scripts, snapshots/network queues, cinematic/timers; returns gameReturn_t for session (sound/visual/state). / [RU] RunFrame: выполняет один авторитетный игровой кадр: применяет usercmd, запускает think/физику/анимации/скрипты сущностей, снимки/сетевые очереди, катсцены/таймеры; возвращает gameReturn_t сессии.
	virtual gameReturn_t	RunFrame( const usercmd_t *clientCmds );
	// [EN] Draw: lets the game render client-specific 2D/HUD overlays/debug text for clientNum; returns true if anything drawn. / [RU] Draw: позволяет игре отрисовать клиентские 2D/HUD-оверлеи/отладочный текст для clientNum; true если что-то нарисовано.
	virtual bool			Draw( int clientNum );
	// [EN] HandleESC: game-side Escape handling (close PDA/scoreboard/menus, start menu) returning escReply_t and adjusting *gui. / [RU] HandleESC: обработка Escape на стороне игры (закрыть PDA/табло/меню, открыть меню) с возвратом escReply_t и изменением *gui.
	virtual escReply_t		HandleESC( idUserInterface **gui );
	// [EN] StartMenu: returns the idUserInterface of the in-game pause/start menu (creating/showing it). / [RU] StartMenu: возвращает idUserInterface экрана паузы/меню (создавая/показывая его).
	virtual idUserInterface	*StartMenu( void );
	// [EN] HandleGuiCommands: executes game-specific GUI menu commands (new game/load/save/quit/restart/map etc.) and returns optional follow-up command/string. / [RU] HandleGuiCommands: выполняет игровые команды GUI-меню (новая игра/загрузка/сохранение/выход/рестарт/карта и т.п.) и возвращает строку-продолжение.
	virtual const char *	HandleGuiCommands( const char *menuCommand );
	// [EN] HandleMainMenuCommands: handles main-menu device/settings commands (apply video/audio/input changes) using gui state. / [RU] HandleMainMenuCommands: обрабатывает команды главного меню по устройствам/настройкам (применение видео/звука/ввода) по состоянию gui.
	virtual void			HandleMainMenuCommands( const char *menuCommand, idUserInterface *gui );
	// [EN] ServerAllowClient: server policy check whether a new client is allowed (password/pure/ban/max clients), fills reason on refusal; returns allowReply_t. / [RU] ServerAllowClient: серверная проверка допустимости нового клиента (пароль/pure/бан/лимит), заполняет reason при отказе; возвращает allowReply_t.
	virtual allowReply_t	ServerAllowClient( int numClients, const char *IP, const char *guid, const char *password, char reason[MAX_STRING_CHARS] );
	// [EN] ServerClientConnect: server notification that clientNum connected (stores guid, initializes userInfo/MP state). / [RU] ServerClientConnect: уведомление сервера о подключении клиента clientNum (сохраняет guid, инициализирует userInfo/MP-состояние).
	virtual void			ServerClientConnect( int clientNum, const char *guid );
	// [EN] ServerClientBegin: server notification that client began playing/joined the map (spawns/activates player, sends initial state). / [RU] ServerClientBegin: уведомление сервера о начале игры клиента/входе на карту (спавн/активация игрока, отправка начального состояния).
	virtual void			ServerClientBegin( int clientNum );
	// [EN] ServerClientDisconnect: server cleanup when client disconnects (removes player, notifies MP/chat/scoreboard, frees slots). / [RU] ServerClientDisconnect: очистка на сервере при отключении клиента (удаление игрока, уведомления MP/чата/табло, освобождение слотов).
	virtual void			ServerClientDisconnect( int clientNum );
	// [EN] ServerWriteInitialReliableMessages: writes initial reliable messages (decl remaps, serverinfo, player spawns, portal states/start state) for a newly connected client. / [RU] ServerWriteInitialReliableMessages: формирует начальные reliable-сообщения (переназначения деклараций, serverinfo, спавн игроков, состояния порталов/старт) для нового клиента.
	virtual void			ServerWriteInitialReliableMessages( int clientNum );
	// [EN] ServerWriteSnapshot: writes one snapshot for clientNum at sequence: game state delta, entity states/PVS/events/remapped decls into msg. / [RU] ServerWriteSnapshot: пишет снимок для clientNum с номером sequence: дельту состояния игры, состояния сущностей/PVS/события/переназначенные декларации в msg.
	virtual void			ServerWriteSnapshot( int clientNum, int sequence, idBitMsg &msg, byte *clientInPVS, int numPVSClients );
	// [EN] ServerApplySnapshot: applied when a client acknowledges snapshot sequence (frees older snapshots/history, records ack); returns true if valid. / [RU] ServerApplySnapshot: вызывается при подтверждении клиентом снимка sequence (освобождает старые снимки/историю, фиксирует ack); true если валиден.
	virtual bool			ServerApplySnapshot( int clientNum, int sequence );
	// [EN] ServerProcessReliableMessage: dispatches one reliable client->server message (chat/vote/dropweapon/event/menu/etc.) for clientNum. / [RU] ServerProcessReliableMessage: диспетчеризует одно reliable-сообщение клиент->сервер (чат/голосование/оружие/событие/меню и т.п.) от clientNum.
	virtual void			ServerProcessReliableMessage( int clientNum, const idBitMsg &msg );
	// [EN] ClientReadSnapshot: reads a server snapshot for clientNum (sequence/frame/time/usercmds delta, game state, entity deltas, events) into snapshot structures. / [RU] ClientReadSnapshot: читает серверный снимок для clientNum (последовательность/кадр/время/дельта usercmd, состояние игры, дельты сущностей, события) в структуры снимков.
	virtual void			ClientReadSnapshot( int clientNum, int sequence, const int gameFrame, const int gameTime, const int dupeUsercmds, const int aheadOfServer, const idBitMsg &msg );
	// [EN] ClientApplySnapshot: applies the read snapshot sequence on the client (updates entities/game state and reconciles prediction); returns true if applied. / [RU] ClientApplySnapshot: применяет прочитанный снимок sequence на клиенте (обновляет сущности/состояние игры и согласует предсказание); true если применён.
	virtual bool			ClientApplySnapshot( int clientNum, int sequence );
	// [EN] ClientProcessReliableMessage: dispatches one reliable server->client message (spawn/delete entity, chat, sound, vote, serverinfo, portals, events, etc.). / [RU] ClientProcessReliableMessage: диспетчеризует одно reliable-сообщение сервер->клиент (спавн/удаление сущности, чат, звук, голосование, serverinfo, порталы, события и т.п.).
	virtual void			ClientProcessReliableMessage( int clientNum, const idBitMsg &msg );
	// [EN] ClientPrediction: runs client-side prediction of player/entities for clientNum using queued usercmds (re-simulates until lastPredictFrame), returning gameReturn_t. / [RU] ClientPrediction: выполняет клиентское предсказание игрока/сущностей для clientNum по usercmd (пересимуляция до lastPredictFrame), возвращая gameReturn_t.
	virtual gameReturn_t	ClientPrediction( int clientNum, const usercmd_t *clientCmds, bool lastPredictFrame );

	// [EN] GetClientStats: formats server/client connection statistics for clientNum into data (latency/packets/loss etc. for scoreboard/status). / [RU] GetClientStats: форматирует статистику соединения клиента clientNum в data (задержка/пакеты/потери и т.п. для табло/статуса).
	virtual void			GetClientStats( int clientNum, char *data, const int len );
	// [EN] SwitchTeam: moves clientNum to team in MP (spectator/red/blue), updating MP state/skins/scoreboard. / [RU] SwitchTeam: переводит клиента clientNum в команду team в MP (наблюдатель/красные/синие), обновляя состояние MP/кожи/табло.
	virtual void			SwitchTeam( int clientNum, int team );

	// [EN] DownloadRequest: decides whether missing paks may be downloaded over HTTP from IP/guid and fills urls redirect (server policy); returns true if download allowed. / [RU] DownloadRequest: решает, можно ли скачать недостающие paks по HTTP для IP/guid, и заполняет urls (серверная политика); true если загрузка разрешена.
	virtual bool			DownloadRequest( const char *IP, const char *guid, const char *paks, char urls[ MAX_STRING_CHARS ] );

	// ---------------------- Public idGameLocal Interface -------------------

	// [EN] Printf: game console/log print with printf formatting and attributes. / [RU] Printf: вывод в консоль/лог игры с printf-форматированием.
	void					Printf( const char *fmt, ... ) const id_attribute((format(printf,2,3)));
	// [EN] DPrintf: developer/debug console print (filtered by developer cvar). / [RU] DPrintf: отладочный вывод в консоль (фильтруется cvar'ом developer).
	void					DPrintf( const char *fmt, ... ) const id_attribute((format(printf,2,3)));
	// [EN] Warning: prints a warning message with location/prefix to console/log (non-fatal). / [RU] Warning: печатает предупреждение с префиксом в консоль/лог (не фатально).
	void					Warning( const char *fmt, ... ) const id_attribute((format(printf,2,3)));
	// [EN] DWarning: developer-only warning print (filtered by developer cvar). / [RU] DWarning: отладочное предупреждение (только при developer).
	void					DWarning( const char *fmt, ... ) const id_attribute((format(printf,2,3)));
	// [EN] Error: reports a fatal game error (prints and raises gameError/aborts map execution). / [RU] Error: фатальная ошибка игры (печатает и вызывает gameError/прерывает выполнение карты).
	void					Error( const char *fmt, ... ) const id_attribute((format(printf,2,3)));

							// [EN] Existing comment translation: "Initializes all map variables common to both save games and spawned games" - LoadMap resets/initializes common per-map state. / [RU] Перевод существующего комментария: «Инициализирует все переменные карты, общие для сохранений и новых игр» — LoadMap сбрасывает/инициализирует общее состояние карты.
							// Initializes all map variables common to both save games and spawned games
	// [EN] LoadMap: opens/parses the map file and loads common map state (before entities/spawns); mapName + randseed. / [RU] LoadMap: открывает/разбирает файл карты и загружает общее состояние карты (до сущностей/спавна); mapName + randseed.
	void					LoadMap( const char *mapName, int randseed );

	// [EN] LocalMapRestart: performs a local (listen/single-player) map restart using stored map name/client state. / [RU] LocalMapRestart: выполняет локальный (listen/одиночный) рестарт карты по сохранённому имени карты/состоянию клиента.
	void					LocalMapRestart( void );
	// [EN] MapRestart: restarts the current map (MP server broadcast or local): resets game rules/entities and reloads map. / [RU] MapRestart: перезапускает текущую карту (рассылка MP-сервером или локально): сбрасывает правила/сущности и перезагружает карту.
	void					MapRestart( void );
	// [EN] MapRestart_f: console command callback for "map_restart" / game restart command. / [RU] MapRestart_f: консольный обработчик команды "map_restart" / рестарта игры.
	static void				MapRestart_f( const idCmdArgs &args );
	// [EN] NextMap: advances to the next map in map cycle/rotation; returns true if serverinfo settings changed (requiring restart) (original trailing comment translated). / [RU] NextMap: переходит к следующей карте в цикле ротации; возвращает true если настройки serverinfo изменились (перевод оригинального комментария).
	bool					NextMap( void );	// returns wether serverinfo settings have been modified
	// [EN] NextMap_f: console callback for "nextmap" command. / [RU] NextMap_f: консольный обработчик команды "nextmap".
	static void				NextMap_f( const idCmdArgs &args );

	// [EN] GetLevelMap: returns idMapFile for current map (parsed map geometry/entities for edit/debug), or NULL. / [RU] GetLevelMap: возвращает idMapFile текущей карты (геометрия/сущности для редактирования/отладки) или NULL.
	idMapFile *				GetLevelMap( void );
	// [EN] GetMapName: returns internal map filename string of loaded map. / [RU] GetMapName: возвращает строку имени файла загруженной карты.
	const char *			GetMapName( void ) const;

	// [EN] NumAAS: returns number of loaded AAS instances in aasList. / [RU] NumAAS: возвращает число загруженных экземпляров AAS в aasList.
	int						NumAAS( void ) const;
	// [EN] GetAAS(num): returns AAS instance by index num or NULL if out of range. / [RU] GetAAS(num): возвращает экземпляр AAS по индексу num или NULL.
	idAAS *					GetAAS( int num ) const;
	// [EN] GetAAS(name): returns AAS instance matching name string or NULL. / [RU] GetAAS(name): возвращает экземпляр AAS с указанным именем или NULL.
	idAAS *					GetAAS( const char *name ) const;
	// [EN] SetAASAreaState: marks AAS areas overlapping bounds as closed/open (areaContents) in all AAS instances (blocks paths dynamically). / [RU] SetAASAreaState: помечает AAS-области в bounds закрытыми/открытыми (areaContents) во всех AAS (динамическая блокировка путей).
	void					SetAASAreaState( const idBounds &bounds, const int areaContents, bool closed );
	// [EN] AddAASObstacle: adds a dynamic obstacle bounds to AAS routing (doors/movers/vehicles) and returns handle. / [RU] AddAASObstacle: добавляет динамическое препятствие bounds в маршрутизацию AAS (двери/платформы/техника) и возвращает хэндл.
	aasHandle_t				AddAASObstacle( const idBounds &bounds );
	// [EN] RemoveAASObstacle: removes a dynamic AAS obstacle by handle. / [RU] RemoveAASObstacle: удаляет динамическое препятствие AAS по хэндлу.
	void					RemoveAASObstacle( const aasHandle_t handle );
	// [EN] RemoveAllAASObstacles: clears all dynamic AAS obstacles (e.g. on map unload/restart). / [RU] RemoveAllAASObstacles: очищает все динамические препятствия AAS (при выгрузке/рестарте карты).
	void					RemoveAllAASObstacles( void );

	// [EN] CheatsOk: returns whether cheat codes are allowed (server/single-player rules; requirePlayer checks player alive/loaded too). / [RU] CheatsOk: возвращает, разрешены ли читы (правила SP/сервера; requirePlayer также проверяет живого/загруженного игрока).
	bool					CheatsOk( bool requirePlayer = true );
	// [EN] SetSkill: applies skill level value (g_skill/entity spawn filtering/weapon start). / [RU] SetSkill: применяет уровень сложности value (g_skill/фильтрация спавна/стартовое оружие).
	void					SetSkill( int value );
	// [EN] GameState: returns current gameState_t lifecycle state. / [RU] GameState: возвращает текущее состояние жизненного цикла gameState_t.
	gameState_t				GameState( void ) const;
	// [EN] SpawnEntityType: spawns an entity of C++ class classdef with optional spawn args dict (bIsClientReadSnapshot marks client snapshot creation); returns new entity pointer. / [RU] SpawnEntityType: создаёт сущность C++ класса classdef с необязательным словарём аргументов (bIsClientReadSnapshot — создание при чтении снимка клиентом); возвращает указатель.
	idEntity *				SpawnEntityType( const idTypeInfo &classdef, const idDict *args = NULL, bool bIsClientReadSnapshot = false );
	// [EN] SpawnEntityDef: spawns entity described by entityDef/spawnArgs dict (inheritance/defaults), optionally outputs pointer; returns false if inhibited/missing class. / [RU] SpawnEntityDef: спавнит сущность по словарю entityDef/spawnArgs (наследование/умолчания), при необходимости выдаёт указатель; false если спавн запрещён/нет класса.
	bool					SpawnEntityDef( const idDict &args, idEntity **ent = NULL, bool setDefaults = true );
	// [EN] GetSpawnId: returns packed 32-bit spawnId for a given entity pointer (slot + current generation), or 0. / [RU] GetSpawnId: возвращает упакованный 32-битный spawnId для сущности (слот + текущее поколение) или 0.
	int						GetSpawnId( const idEntity *ent ) const;

	// [EN] FindEntityDef: looks up entityDef declaration by name; makeDefault returns/creates a default fallback if missing. / [RU] FindEntityDef: ищет декларацию entityDef по имени; makeDefault возвращает/создаёт стандартную замену при отсутствии.
	const idDeclEntityDef *	FindEntityDef( const char *name, bool makeDefault = true ) const;
	// [EN] FindEntityDefDict: returns the idDict inside the named entityDef (with defaults applied) or fallback. / [RU] FindEntityDefDict: возвращает idDict указанного entityDef (с применёнными умолчаниями) или запасной.
	const idDict *			FindEntityDefDict( const char *name, bool makeDefault = true ) const;

	// [EN] RegisterEntity: registers a spawned entity in entities[], assigns spawnId, adds to spawnedEntities/hash/active lists and increments num_entities. / [RU] RegisterEntity: регистрирует заспавненную сущность в entities[], назначает spawnId, добавляет в spawnedEntities/хэш/активный список и увеличивает num_entities.
	void					RegisterEntity( idEntity *ent );
	// [EN] UnregisterEntity: removes an entity from all registries/hash/lists, frees its slot and increments spawnIds generation to invalidate entity pointers. / [RU] UnregisterEntity: удаляет сущность из реестров/хэша/списков, освобождает слот и увеличивает поколение spawnIds, инвалидируя указатели.
	void					UnregisterEntity( idEntity *ent );

	// [EN] RequirementMet: checks whether activator (player) owns inventory item named requires; if removeItem != 0 consumes it; returns true if no requirement or item found. Used by locked doors/triggers. / [RU] RequirementMet: проверяет, есть ли у activator (игрока) предмет инвентаря requires; при removeItem != 0 забирает его; true если требования нет или предмет найден. Используется запертыми дверями/триггерами.
	bool					RequirementMet( idEntity *activator, const idStr &requires, int removeItem );

	// [EN] AlertAI: records ent as the last entity that alerted monsters (stores lastAIAlertEntity + time) so AI scripts can react via Event_HeardSound. / [RU] AlertAI: запоминает ent как последнюю сущность, привлёкшую монстров (lastAIAlertEntity + время), чтобы AI-скрипты реагировали через Event_HeardSound.
	void					AlertAI( idEntity *ent );
	// [EN] GetAlertEntity: returns the last alerting actor (idActor) if recent enough, else NULL; used by Event_HeardSound. / [RU] GetAlertEntity: возвращает последний актёр-источник шума (idActor), если он ещё актуален, иначе NULL; используется Event_HeardSound.
	idActor *				GetAlertEntity( void );

	// [EN] InPlayerPVS: returns true if entity ent is in the PVS of any local/connected player (controls AI dormancy and player-area checks). / [RU] InPlayerPVS: возвращает true, если сущность ent в PVS любого/локального игрока (управляет спячкой ИИ и проверками зоны игрока).
	bool					InPlayerPVS( idEntity *ent ) const;
	// [EN] InPlayerConnectedArea: returns true if ent lies in an AAS area connected to any player's area (reachable region). / [RU] InPlayerConnectedArea: true если ent находится в AAS-зоне, связанной с зоной игрока (достижимая область).
	bool					InPlayerConnectedArea( idEntity *ent ) const;

	// [EN] SetCamera: overrides the active game camera with cam (cinematics/scripted views); NULL restores player view. / [RU] SetCamera: заменяет активную камеру игры на cam (катсцены/сценарный вид); NULL возвращает вид игрока.
	void					SetCamera( idCamera *cam );
	// [EN] GetCamera: returns the currently active override idCamera or NULL. / [RU] GetCamera: возвращает текущую активную камеру idCamera или NULL.
	idCamera *				GetCamera( void ) const;
	// [EN] SkipCinematic: tries to skip the current cinematic (delay check/camera jump to end); returns true if skipping is allowed/started. / [RU] SkipCinematic: пытается пропустить текущую катсцену (проверка задержки/прыжок камеры в конец); true если пропуск разрешён/запущен.
	bool					SkipCinematic( void );
	// [EN] CalcFov: converts base_fov (horizontal/4:3) into actual fov_x and fov_y for the current screen aspect ratio; used for camera/render view. / [RU] CalcFov: переводит base_fov (горизонтальный/4:3) в фактические fov_x и fov_y под текущее соотношение сторон; для камеры/renderView.
	void					CalcFov( float base_fov, float &fov_x, float &fov_y ) const;

	// [EN] AddEntityToHash: inserts name -> ent mapping into entityHash for FindEntity lookups. / [RU] AddEntityToHash: добавляет соответствие имя -> ent в entityHash для поиска FindEntity.
	void					AddEntityToHash( const char *name, idEntity *ent );
	// [EN] RemoveEntityFromHash: removes name -> ent mapping from entityHash; returns true if removed. / [RU] RemoveEntityFromHash: удаляет соответствие имя -> ent из entityHash; true если удалено.
	bool					RemoveEntityFromHash( const char *name, idEntity *ent );
	// [EN] GetTargets: parses "target" / "target0.." keys from args (with optional ref prefix), resolves entities and fills list of idEntityPtr; returns count. / [RU] GetTargets: разбирает ключи "target"/"target0.." из args (с префиксом ref), находит сущности и заполняет список idEntityPtr; возвращает количество.
	int						GetTargets( const idDict &args, idList< idEntityPtr<idEntity> > &list, const char *ref ) const;

							// [EN] Existing comment translation: "returns the master entity of a trace. for example, if the trace entity is the player's head, it will return the player." - GetTraceEntity resolves trace.c.entityNum to owning entity. / [RU] Перевод существующего комментария: «возвращает основную сущность трассы: если сущность трассы — голова игрока, вернётся игрок» — GetTraceEntity преобразует trace.c.entityNum в владельца.
							// returns the master entity of a trace.  for example, if the trace entity is the player's head, it will return the player.
	// [EN] GetTraceEntity: returns the master idEntity owning the clip model hit by trace (handles attached/child clip models), or NULL for world/none. / [RU] GetTraceEntity: возвращает главную idEntity-владельца клип-модели, задетой трассой (учитывает прикреплённые/дочерние модели), или NULL для мира/нет.
	idEntity *				GetTraceEntity( const trace_t &trace ) const;

	// [EN] ArgCompletion_EntityName: console argument completion callback enumerating entity names (calls callback for each). / [RU] ArgCompletion_EntityName: автодополнение аргумента консоли, перечисляющее имена сущностей (вызывает callback для каждого).
	static void				ArgCompletion_EntityName( const idCmdArgs &args, void(*callback)( const char *s ) );
	// [EN] FindTraceEntity: traces segment start->end and returns the first entity of class c (skipping skip entity); used for aim/use checks. / [RU] FindTraceEntity: трассирует отрезок start->end и возвращает первую сущность класса c (пропуская skip); используется для прицела/использования.
	idEntity *				FindTraceEntity( idVec3 start, idVec3 end, const idTypeInfo &c, const idEntity *skip ) const;
	// [EN] FindEntity: looks up an entity by name in entityHash; returns NULL if absent. / [RU] FindEntity: ищет сущность по имени в entityHash; NULL если нет.
	idEntity *				FindEntity( const char *name ) const;
	// [EN] FindEntityUsingDef: searches for an entity whose entityDef matches match starting from from (used for script target lookups). / [RU] FindEntityUsingDef: ищет сущность, чей entityDef соответствует match, начиная с from (для поиска целей скриптами).
	idEntity *				FindEntityUsingDef( idEntity *from, const char *match ) const;
	// [EN] EntitiesWithinRadius: collects up to maxCount entities within radius of org into entityList and returns the count. / [RU] EntitiesWithinRadius: собирает до maxCount сущностей в радиусе от org в entityList и возвращает количество.
	int						EntitiesWithinRadius( const idVec3 org, float radius, idEntity **entityList, int maxCount ) const;

	// [EN] KillBox: teleports/kills all entities occupying the box/volume of ent (e.g. at teleport destination), handling gibbing/teleport catch rules. / [RU] KillBox: убивает/телепортирует все сущности в объёме ent (например в точке выхода телепорта) по правилам гиббсов/захвата телепорта.
	void					KillBox( idEntity *ent, bool catch_teleport = false );
	// [EN] RadiusDamage: applies area damage with damageDefName to entities within the damage def radius around origin (skip ignoreDamage/ignorePush, dmgPower scales); explosions/radius attacks. / [RU] RadiusDamage: наносит площадной урон damageDefName сущностям в радиусе вокруг origin (исключая ignoreDamage/ignorePush, dmgPower масштабирует); взрывы/радиусные атаки.
	void					RadiusDamage( const idVec3 &origin, idEntity *inflictor, idEntity *attacker, idEntity *ignoreDamage, idEntity *ignorePush, const char *damageDefName, float dmgPower = 1.0f );
	// [EN] RadiusPush: applies push impulse to physics entities in radius around origin; inflictorScale/ignore/quake control magnitude/falloff. / [RU] RadiusPush: применяет импульс толкания к физическим сущностям в радиусе от origin; inflictorScale/ignore/quake управляют силой/затуханием.
	void					RadiusPush( const idVec3 &origin, const float radius, const float push, const idEntity *inflictor, const idEntity *ignore, float inflictorScale, const bool quake );
	// [EN] RadiusPushClipModel: pushes entities contacted by/moving clipModel away from origin by push. / [RU] RadiusPushClipModel: толкает сущности, задетые/движущиеся с clipModel, от origin с силой push.
	void					RadiusPushClipModel( const idVec3 &origin, const float push, const idClipModel *clipModel );

	// [EN] ProjectDecal: projects a decal material onto world geometry along dir from origin (parallel/size/depth/angle controls); visual bullet/impact marks. / [RU] ProjectDecal: проецирует материал декали на геометрию мира по dir из origin (parallel/size/depth/angle); визуальные следы пуль/ударов.
	void					ProjectDecal( const idVec3 &origin, const idVec3 &dir, float depth, bool parallel, float size, const char *material, float angle = 0 );
	// [EN] BloodSplat: projects a blood decal/splat and effects with given size/material at origin along dir; visual damage feedback. / [RU] BloodSplat: создаёт декаль/брызги крови с размером/материалом в origin по dir; визуальная обратная связь урона.
	void					BloodSplat( const idVec3 &origin, const idVec3 &dir, float size, const char *material );

	// [EN] CallFrameCommand: executes a compiled script function as a frame command for ent using frameCommandThread. / [RU] CallFrameCommand: выполняет скомпилированную скриптовую функцию как команду кадра для ent через frameCommandThread.
	void					CallFrameCommand( idEntity *ent, const function_t *frameCommand );
	// [EN] CallObjectFrameCommand: resolves named function on ent's script object and executes it as frame command. / [RU] CallObjectFrameCommand: находит именованную функцию в скриптовом объекте ent и выполняет её как команду кадра.
	void					CallObjectFrameCommand( idEntity *ent, const char *frameCommand );

	// [EN] GetGravity: returns the current global gravity vector (level/game cvars). / [RU] GetGravity: возвращает текущий глобальный вектор гравитации (уровень/cvar'ы).
	const idVec3 &			GetGravity( void ) const;

	// [EN] Existing comment translation: "added the following to assist licensees with merge issues" - GetFrameNum/GetTime/GetMSec helpers were added for external licensees. / [RU] Перевод существующего комментария: «следующее добавлено, чтобы помочь лицензиатам с конфликтами слияния» — помощники GetFrameNum/GetTime/GetMSec добавлены для внешних лицензиатов.
	// added the following to assist licensees with merge issues
	// [EN] GetFrameNum: inline returns current frame counter framenum. / [RU] GetFrameNum: inline возвращает текущий счётчик кадров framenum.
	int						GetFrameNum() const { return framenum; };
	// [EN] GetTime: inline returns current game time in ms. / [RU] GetTime: inline возвращает текущее игровое время в мс.
	int						GetTime() const { return time; };
	// [EN] GetMSec: inline returns fixed frame duration in ms (USERCMD_MSEC). / [RU] GetMSec: inline возвращает фиксированную длительность кадра в мс (USERCMD_MSEC).
	int						GetMSec() const { return msec; };

	// [EN] GetNextClientNum: returns the next valid/client slot after current in ring order (cycles clients). / [RU] GetNextClientNum: возвращает следующий слот клиента после current по кругу.
	int						GetNextClientNum( int current ) const;
	// [EN] GetClientByNum: returns idPlayer entity for clientNum if present/valid, else NULL. / [RU] GetClientByNum: возвращает сущность idPlayer для clientNum, если есть, иначе NULL.
	idPlayer *				GetClientByNum( int current ) const;
	// [EN] GetClientByName: finds a client idPlayer whose userInfo name matches name (case-insensitive), or NULL. / [RU] GetClientByName: находит клиента idPlayer с именем userInfo name (без учёта регистра) или NULL.
	idPlayer *				GetClientByName( const char *name ) const;
	// [EN] GetClientByCmdArgs: parses console args (client number or name) and returns corresponding idPlayer or NULL. / [RU] GetClientByCmdArgs: разбирает аргументы консоли (номер или имя клиента) и возвращает idPlayer или NULL.
	idPlayer *				GetClientByCmdArgs( const idCmdArgs &args ) const;

	// [EN] GetLocalPlayer: returns the local client's idPlayer (via localClientNum), or NULL if none/dedicated server. / [RU] GetLocalPlayer: возвращает idPlayer локального клиента (через localClientNum) или NULL если нет/выделенный сервер.
	idPlayer *				GetLocalPlayer() const;

	// [EN] SpreadLocations: assigns location entities to AAS/world areas so LocationForPoint can find location names efficiently. / [RU] SpreadLocations: распределяет сущности-локации по AAS/областям мира для быстрого поиска имён в LocationForPoint.
	void					SpreadLocations();
	// [EN] LocationForPoint: returns the idLocationEntity whose area/region contains point, or NULL (original trailing comment: "May return NULL"). / [RU] LocationForPoint: возвращает idLocationEntity, чья область содержит point, или NULL (оригинальный комментарий: "May return NULL").
	idLocationEntity *		LocationForPoint( const idVec3 &point );	// May return NULL
	// [EN] SelectInitialSpawnPoint: chooses the spawn spot entity for player at game start/restart (team/game type/available spots). / [RU] SelectInitialSpawnPoint: выбирает сущность точки спавна для игрока на старте/рестарте (команда/режим/доступные точки).
	idEntity *				SelectInitialSpawnPoint( idPlayer *player );

	// [EN] SetPortalState: sets blocking state (blockingBits) of a render portal handle (areaportals/doors), affecting visibility in renderWorld. / [RU] SetPortalState: задаёт состояние блокировки (blockingBits) портала рендера (areaportal/двери), влияя на видимость в renderWorld.
	void					SetPortalState( qhandle_t portal, int blockingBits );
	// [EN] SaveEntityNetworkEvent: queues a reliable network event for entity ent (event id + serialized msg) to replicate to clients/save queue. / [RU] SaveEntityNetworkEvent: ставит надёжное сетевое событие сущности ent (id события + сериализованное msg) в очередь для клиентов.
	void					SaveEntityNetworkEvent( const idEntity *ent, int event, const idBitMsg *msg );
	// [EN] ServerSendChatMessage: sends a chat message from name/text to client slot `to` (or broadcast) via reliable messages. / [RU] ServerSendChatMessage: отправляет сообщение чата от name/text клиенту `to` (или всем) через reliable-сообщения.
	void					ServerSendChatMessage( int to, const char *name, const char *text );
	// [EN] ServerRemapDecl: maps a server declaration index of type to the client's local declaration index using clientDeclRemap (or -1). / [RU] ServerRemapDecl: переназначает серверный индекс декларации типа на локальный индекс клиента через clientDeclRemap (или -1).
	int						ServerRemapDecl( int clientNum, declType_t type, int index );
	// [EN] ClientRemapDecl: maps a server-sent declaration index to the local declaration index on client using clientDeclRemap (or -1). / [RU] ClientRemapDecl: переводит присланный сервером индекс декларации в локальный индекс клиента через clientDeclRemap (или -1).
	int						ClientRemapDecl( declType_t type, int index );

	// [EN] SetGlobalMaterial: sets globalMaterial override applied to every rendered surface (e.g. hell/end-game tint); NULL clears. / [RU] SetGlobalMaterial: задаёт глобальный материал globalMaterial для всех поверхностей (ад/концовка); NULL снимает.
	void					SetGlobalMaterial( const idMaterial *mat );
	// [EN] GetGlobalMaterial: returns current globalMaterial override or NULL. / [RU] GetGlobalMaterial: возвращает текущий глобальный материал или NULL.
	const idMaterial *		GetGlobalMaterial();

	// [EN] SetGibTime: inline sets nextGibTime (next game time when gibbing is allowed). / [RU] SetGibTime: inline задаёт nextGibTime (следующее время, когда разрешены гиббсы).
	void					SetGibTime( int _time ) { nextGibTime = _time; };
	// [EN] GetGibTime: inline returns nextGibTime. / [RU] GetGibTime: inline возвращает nextGibTime.
	int						GetGibTime() { return nextGibTime; };

	// [EN] NeedRestart: compares CVAR_SERVERINFO with serverInfo; returns true if server settings changed in a way requiring full server restart (si_map etc). / [RU] NeedRestart: сравнивает CVAR_SERVERINFO с serverInfo; возвращает true если серверные настройки изменились так, что нужен полный рестарт сервера (si_map и т.п.).
	bool					NeedRestart();

private:
	// [EN] INITIAL_SPAWN_COUNT: 1 - constant used during initial player spawn count logic. / [RU] INITIAL_SPAWN_COUNT: 1 — константа для логики начального числа спавнов игрока.
	const static int		INITIAL_SPAWN_COUNT = 1;

	// [EN] mapFileName: currently loaded map file name; empty if no map loaded (original trailing comment translated). / [RU] mapFileName: имя файла текущей карты; пусто если карта не загружена (перевод оригинального комментария).
	idStr					mapFileName;			// name of the map, empty string if no map loaded
	// [EN] mapFile: parsed idMapFile for the map, normally NULL during play unless in-game editing is active (original trailing comment translated). / [RU] mapFile: разобранный idMapFile карты, обычно NULL в игре, кроме режима редактирования (перевод оригинального комментария).
	idMapFile *				mapFile;				// will be NULL during the game unless in-game editing is used
	// [EN] mapCycleLoaded: true when map cycle/rotation list has been loaded from serverInfo/cycle files. / [RU] mapCycleLoaded: true когда список цикла карт загружен из serverInfo/файлов цикла.
	bool					mapCycleLoaded;

	// [EN] spawnCount: running unique spawn counter used to seed/generate entity spawn ids. / [RU] spawnCount: счётчик уникальных спавнов для генерации spawn id сущностей.
	int						spawnCount;
	// [EN] mapSpawnCount: spawnCount value at map start so map-embedded entities can be distinguished from runtime-spawned ones (original trailing comment translated). / [RU] mapSpawnCount: значение spawnCount на старте карты, позволяющее отличать сущности карты от созданных во время игры (перевод оригинального комментария).
	int						mapSpawnCount;			// it's handy to know which entities are part of the map

	// [EN] locationEntities: array of idLocationEntity pointers indexed by location/area number for fast LocationForPoint lookups (original trailing comment translated). / [RU] locationEntities: массив указателей idLocationEntity по номеру локации/области для быстрого LocationForPoint (перевод оригинального комментария).
	idLocationEntity **		locationEntities;		// for location names, etc

	// [EN] camera: currently active overridden idCamera for cinematics/scripted camera, or NULL for player view. / [RU] camera: активная заменяющая idCamera для катсцен/скриптовых камер или NULL для вида игрока.
	idCamera *				camera;
	// [EN] globalMaterial: global material override applied to all rendered surfaces when set (original trailing comment: "for overriding everything"). / [RU] globalMaterial: глобальный материал-переопределение для всех поверхностей (оригинальный комментарий: "for overriding everything").
	const idMaterial *		globalMaterial;			// for overriding everything

	// [EN] aasList: list of loaded AAS navigation instances for the current map (original trailing comment: "area system"). / [RU] aasList: список загруженных экземпляров навигации AAS текущей карты (оригинальный комментарий: "area system").
	idList<idAAS *>			aasList;				// area system
	// [EN] aasNames: names of loaded AAS instances parallel to aasList (for GetAAS(name)). / [RU] aasNames: имена загруженных экземпляров AAS параллельно aasList (для GetAAS(name)).
	idStrList				aasNames;

	// [EN] lastAIAlertEntity: safe pointer to the actor/entity that most recently alerted monsters (AlertAI). / [RU] lastAIAlertEntity: безопасный указатель на актёра/сущность, последним привлёкшую монстров (AlertAI).
	idEntityPtr<idActor>	lastAIAlertEntity;
	// [EN] lastAIAlertTime: gameLocal.time (ms) of the last AlertAI call (alert validity window). / [RU] lastAIAlertTime: gameLocal.time (мс) последнего вызова AlertAI (окно актуальности оповещения).
	int						lastAIAlertTime;

	// [EN] spawnArgs: temporary spawn argument dictionary active during entity spawning (original trailing comment translated; marked FIXME as possibly unnecessary). / [RU] spawnArgs: временный словарь аргументов, активный во время спавна сущности (перевод оригинального комментария; помечен FIXME как возможно ненужный).
	idDict					spawnArgs;				// spawn args used during entity spawning  FIXME: shouldn't be necessary anymore

	// [EN] playerPVS: merged PVS handle of all players (original trailing comment translated). / [RU] playerPVS: объединённый PVS-хэндл всех игроков (перевод оригинального комментария).
	pvsHandle_t				playerPVS;				// merged pvs of all players
	// [EN] playerConnectedAreas: PVS/areas connected to any player's current area (original trailing comment translated). / [RU] playerConnectedAreas: области, связанные с текущей областью любого игрока (перевод оригинального комментария).
	pvsHandle_t				playerConnectedAreas;	// all areas connected to any player area

	// [EN] gravity: current global gravity vector (original trailing comment translated). / [RU] gravity: текущий глобальный вектор гравитации (перевод оригинального комментария).
	idVec3					gravity;				// global gravity vector
	// [EN] gamestate: current gameState_t lifecycle state (original trailing comment translated). / [RU] gamestate: текущее состояние жизненного цикла gameState_t (перевод оригинального комментария).
	gameState_t				gamestate;				// keeps track of whether we're spawning, shutting down, or normal gameplay
	// [EN] influenceActive: true when a phantasm/influence event is happening (original trailing comment translated). / [RU] influenceActive: true когда происходит событие-фантазм/влияние (перевод оригинального комментария).
	bool					influenceActive;		// true when a phantasm is happening
	// [EN] nextGibTime: earliest gameLocal.time (ms) for the next gib/death explosion effect. / [RU] nextGibTime: раннее gameLocal.time (мс) следующего эффекта гиббсов/взрыва при смерти.
	int						nextGibTime;

	// [EN] clientDeclRemap: per-client, per-declaration-type mapping from server declaration index to client index. / [RU] clientDeclRemap: соответствие индекса декларации сервера индексу клиента для каждого клиента/типа декларации.
	idList<int>				clientDeclRemap[MAX_CLIENTS][DECL_MAX_TYPES];

	// [EN] clientEntityStates: last serialized entityState_t for each entity and client (baseline for deltas). / [RU] clientEntityStates: последнее сериализованное entityState_t для каждой сущности и клиента (база для дельт).
	entityState_t *			clientEntityStates[MAX_CLIENTS][MAX_GENTITIES];
	// [EN] clientPVS: last sent PVS bitmask per client (entity visibility baseline). / [RU] clientPVS: последняя отправленная маска PVS по каждому клиенту (база видимости сущностей).
	int						clientPVS[MAX_CLIENTS][ENTITY_PVS_SIZE];
	// [EN] clientSnapshots: per-client linked list of recent snapshot_t records. / [RU] clientSnapshots: связный список последних снимков snapshot_t для каждого клиента.
	snapshot_t *			clientSnapshots[MAX_CLIENTS];
	// [EN] entityStateAllocator: block allocator (256 states/block) for entityState_t snapshot nodes. / [RU] entityStateAllocator: блочный аллокатор (256 состояний/блок) для узлов entityState_t.
	idBlockAlloc<entityState_t,256>entityStateAllocator;
	// [EN] snapshotAllocator: block allocator (64 snapshots/block) for snapshot_t records. / [RU] snapshotAllocator: блочный аллокатор (64 снимка/блок) для записей snapshot_t.
	idBlockAlloc<snapshot_t,64>snapshotAllocator;

	// [EN] eventQueue: live queue of received/queued entity network events (processed on client/server). / [RU] eventQueue: текущая очередь полученных/поставленных сетевых событий сущностей (обрабатывается клиентом/сервером).
	idEventQueue			eventQueue;
	// [EN] savedEventQueue: backup of eventQueue stored during save/load or prediction replays. / [RU] savedEventQueue: сохранённая копия eventQueue на время сохранения/загрузки или повторов предсказания.
	idEventQueue			savedEventQueue;

	// [EN] spawnSpots: static list of candidate spawn spot entities with distances used to choose/respawn. / [RU] spawnSpots: статический список сущностей-точек спавна с дистанциями для выбора/респавна.
	idStaticList<spawnSpot_t, MAX_GENTITIES> spawnSpots;
	// [EN] initialSpots: static list of initial single-player/MP spawn entities for map start. / [RU] initialSpots: статический список начальных сущностей спавна (SP/MP) на старте карты.
	idStaticList<idEntity *, MAX_GENTITIES> initialSpots;
	// [EN] currentInitialSpot: index of the next initial spawn spot to use. / [RU] currentInitialSpot: индекс следующей используемой начальной точки спавна.
	int						currentInitialSpot;

	// [EN] newInfo: temporary dictionary of current CVAR_SERVERINFO values used by NeedRestart comparison. / [RU] newInfo: временный словарь текущих значений CVAR_SERVERINFO для сравнения в NeedRestart.
	idDict					newInfo;

	// [EN] shakeSounds: list of loaded/registered shake sound names for camera/quake events. / [RU] shakeSounds: список загруженных/зарегистрированных звуков тряски для событий камеры/землетрясений.
	idStrList				shakeSounds;

	// [EN] lagometer: raw RGBA pixel buffer (LAGO_IMG_HEIGHT x LAGO_IMG_WIDTH x 4) rendered into the lagometer texture for the MP network graph. / [RU] lagometer: сырой RGBA-буфер пикселей (LAGO_IMG_HEIGHT x LAGO_IMG_WIDTH x 4) для текстуры лагометра сетевого графика в MP.
	byte					lagometer[ LAGO_IMG_HEIGHT ][ LAGO_IMG_WIDTH ][ 4 ];

	// [EN] Clear: resets/free all gameLocal runtime state (entities, lists, AAS, scripts, snapshots, queues, dicts) before map unload/load. / [RU] Clear: сбрасывает/освобождает всё текущее состояние gameLocal (сущности, списки, AAS, скрипты, снимки, очереди, словари) перед выгрузкой/загрузкой карты.
	void					Clear( void );
							// [EN] Existing comment translation: "returns true if the entity shouldn't be spawned at all in this game type or difficulty level" - InhibitEntitySpawn checks spawn rules/g_skill/gameType. / [RU] Перевод существующего комментария: «возвращает true, если сущность вообще не должна спавниться в этом режиме или сложности» — InhibitEntitySpawn проверяет правила спавна/g_skill/gameType.
							// returns true if the entity shouldn't be spawned at all in this game type or difficulty level
	// [EN] InhibitEntitySpawn: evaluates spawnArgs (e.g. "spawnclass" restrictions, single/multiplayer-only, skill-based) and returns true to skip spawning the entity. / [RU] InhibitEntitySpawn: проверяет spawnArgs (ограничения "spawnclass", только SP/MP, сложность) и возвращает true, чтобы не спавнить сущность.
	bool					InhibitEntitySpawn( idDict &spawnArgs );
							// [EN] Existing comment translation: "spawn entities from the map file" - SpawnMapEntities iterates map entities and spawns worldspawn/entities. / [RU] Перевод существующего комментария: «заспавнить сущности из файла карты» — SpawnMapEntities обходит сущности карты и спавнит worldspawn/объекты.
							// spawn entities from the map file
	// [EN] SpawnMapEntities: parses mapFile entities, spawns worldspawn first, then every map entity respecting InhibitEntitySpawn/game type/skill, sets up spawn spots. / [RU] SpawnMapEntities: разбирает сущности mapFile, спавнит worldspawn первым, затем все сущности карты с учётом InhibitEntitySpawn/режима/сложности, настраивает точки спавна.
	void					SpawnMapEntities( void );
							// [EN] Existing comment translation: "commons used by init, shutdown, and restart" - MapPopulate/MapClear are shared map setup/teardown helpers. / [RU] Перевод существующего комментария: «общие функции для init, shutdown и restart» — MapPopulate/MapClear используются при загрузке/выгрузке/рестарте карты.
							// commons used by init, shutdown, and restart
	// [EN] MapPopulate: creates/populates runtime systems after map load (spawns, AAS/PVS setup, player spawns, scripts, sequences). / [RU] MapPopulate: создаёт/наполняет рабочие системы после загрузки карты (спавны, настройка AAS/PVS, игроки, скрипты, последовательности).
	void					MapPopulate( void );
	// [EN] MapClear: clears map entities/state during shutdown/restart; clearClients also clears client-specific player/user state. / [RU] MapClear: очищает сущности/состояние карты при выгрузке/рестарте; clearClients также сбрасывает клиентские данные игрока/user.
	void					MapClear( bool clearClients );

	// [EN] GetClientPVS: returns/updates PVS handle of the client's player for visibility type type (normal/alert/etc). / [RU] GetClientPVS: возвращает/обновляет PVS-хэндл игрока клиента для типа видимости type.
	pvsHandle_t				GetClientPVS( idPlayer *player, pvsType_t type );
	// [EN] SetupPlayerPVS: builds merged playerPVS and playerConnectedAreas from all players for AI visibility/alerts. / [RU] SetupPlayerPVS: строит объединённые playerPVS и playerConnectedAreas по всем игрокам для видимости/оповещений ИИ.
	void					SetupPlayerPVS( void );
	// [EN] FreePlayerPVS: frees the PVS handles created by SetupPlayerPVS. / [RU] FreePlayerPVS: освобождает PVS-хэндлы, созданные SetupPlayerPVS.
	void					FreePlayerPVS( void );
	// [EN] UpdateGravity: reads current gravity cvar/level settings and updates gameLocal.gravity vector. / [RU] UpdateGravity: читает текущие настройки гравитации (cvar/уровень) и обновляет вектор gameLocal.gravity.
	void					UpdateGravity( void );
	// [EN] SortActiveEntityList: reorders activeEntities when sortPushers/sortTeamMasters flags set (pushers before others, masters before slaves). / [RU] SortActiveEntityList: пересортировывает activeEntities при флагах sortPushers/sortTeamMasters (толкатели вперёд, мастера перед ведомыми).
	void					SortActiveEntityList( void );
	// [EN] ShowTargets: debug visualization of target/targetname connections between entities (developer/debug command). / [RU] ShowTargets: отладочная визуализация связей target/targetname между сущностями.
	void					ShowTargets( void );
	// [EN] RunDebugInfo: gathers/prints debug information (entity counts, active lists, memory/performance stats). / [RU] RunDebugInfo: собирает/печатает отладочную информацию (число сущностей, активные списки, память/производительность).
	void					RunDebugInfo( void );

	// [EN] InitScriptForMap: loads/initializes the map's script file and program/threads for the current map. / [RU] InitScriptForMap: загружает/инициализирует скриптовый файл карты и программу/потоки текущей карты.
	void					InitScriptForMap( void );

	// [EN] InitConsoleCommands: registers game console commands (map, spawn, kills, give, etc.) with cmdSystem. / [RU] InitConsoleCommands: регистрирует игровые консольные команды (map, spawn, kills, give и т.п.) в cmdSystem.
	void					InitConsoleCommands( void );
	// [EN] ShutdownConsoleCommands: removes/unregisters game console commands on game shutdown. / [RU] ShutdownConsoleCommands: удаляет/снимает регистрацию игровых консольных команд при выключении игры.
	void					ShutdownConsoleCommands( void );

	// [EN] InitAsyncNetwork: initializes async multiplayer networking state (server/client callbacks, snapshot buffers). / [RU] InitAsyncNetwork: инициализирует состояние async-сети мультиплеера (колбэки сервера/клиента, буферы снимков).
	void					InitAsyncNetwork( void );
	// [EN] ShutdownAsyncNetwork: shuts down async network resources. / [RU] ShutdownAsyncNetwork: выключает ресурсы async-сети.
	void					ShutdownAsyncNetwork( void );
	// [EN] InitLocalClient: initializes prediction/input state for the local client slot (localClientNum). / [RU] InitLocalClient: инициализирует состояние предсказания/ввода для локального клиента (localClientNum).
	void					InitLocalClient( int clientNum );
	// [EN] InitClientDeclRemap: clears/initializes clientDeclRemap tables for a newly connected client. / [RU] InitClientDeclRemap: очищает/инициализирует таблицы clientDeclRemap для нового клиента.
	void					InitClientDeclRemap( int clientNum );
	// [EN] ServerSendDeclRemapToClient: sends a GAME_RELIABLE_MESSAGE_REMAP_DECL mapping for declaration type/index to client. / [RU] ServerSendDeclRemapToClient: отправляет клиенту GAME_RELIABLE_MESSAGE_REMAP_DECL для типа/индекса декларации.
	void					ServerSendDeclRemapToClient( int clientNum, declType_t type, int index );
	// [EN] FreeSnapshotsOlderThanSequence: frees clientSnapshots entries with sequence older than the acknowledged sequence. / [RU] FreeSnapshotsOlderThanSequence: освобождает записи clientSnapshots со старыми sequence (до подтверждённого).
	void					FreeSnapshotsOlderThanSequence( int clientNum, int sequence );
	// [EN] ApplySnapshot: applies snapshot sequence for clientNum to live entity/game state (client side reconciliation). / [RU] ApplySnapshot: применяет снимок sequence для clientNum к текущему состоянию сущностей/игры (согласование на клиенте).
	bool					ApplySnapshot( int clientNum, int sequence );
	// [EN] WriteGameStateToSnapshot: serializes global game state (time/framenum/flags/serverinfo etc.) into a snapshot delta. / [RU] WriteGameStateToSnapshot: сериализует глобальное состояние игры (время/кадры/флаги/serverinfo и т.п.) в дельту снимка.
	void					WriteGameStateToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadGameStateFromSnapshot: reads global game state written by WriteGameStateToSnapshot from a snapshot delta. / [RU] ReadGameStateFromSnapshot: читает глобальное состояние, записанное WriteGameStateToSnapshot, из дельты снимка.
	void					ReadGameStateFromSnapshot( const idBitMsgDelta &msg );
	// [EN] NetworkEventWarning: printf-style warning helper for malformed network entity events (prepends event info). / [RU] NetworkEventWarning: помощник предупреждений о некорректных сетевых событиях сущностей (добавляет информацию о событии).
	void					NetworkEventWarning( const entityNetEvent_t *event, const char *fmt, ... ) id_attribute((format(printf,3,4)));
	// [EN] ServerProcessEntityNetworkEventQueue: processes queued entity events on the server, applying them and forwarding reliable ones to clients. / [RU] ServerProcessEntityNetworkEventQueue: обрабатывает очередь событий сущностей на сервере, применяя их и пересылая reliable-события клиентам.
	void					ServerProcessEntityNetworkEventQueue( void );
	// [EN] ClientProcessEntityNetworkEventQueue: processes queued entity network events received by the client (calls entity event handlers). / [RU] ClientProcessEntityNetworkEventQueue: обрабатывает полученные клиентом сетевые события сущностей (вызывает обработчики событий).
	void					ClientProcessEntityNetworkEventQueue( void );
	// [EN] ClientShowSnapshot: debug prints summary/content of snapshots for clientNum. / [RU] ClientShowSnapshot: отладочная печать сводки/содержимого снимков clientNum.
	void					ClientShowSnapshot( int clientNum ) const;
							// [EN] Existing comment translation: "call after any change to serverInfo. Will update various quick-access flags" - UpdateServerInfoFlags refreshes derived gameLocal fields. / [RU] Перевод существующего комментария: «вызывать после любого изменения serverInfo; обновит разные быстрые флаги» — UpdateServerInfoFlags обновляет производные поля gameLocal.
							// call after any change to serverInfo. Will update various quick-access flags
	// [EN] UpdateServerInfoFlags: recomputes derived flags/values from serverInfo (numClients, gameType, isMultiplayer, max clients, etc.). / [RU] UpdateServerInfoFlags: пересчитывает производные флаги/значения из serverInfo (numClients, gameType, isMultiplayer и т.п.).
	void					UpdateServerInfoFlags( void );
	// [EN] RandomizeInitialSpawns: shuffles/sorts initial spawn spots (e.g. MP random spawns) using gameLocal.random. / [RU] RandomizeInitialSpawns: перемешивает/сортирует начальные точки спавна (случайный спавн в MP) через gameLocal.random.
	void					RandomizeInitialSpawns( void );
	// [EN] sortSpawnPoints: static qsort comparator ordering spawnSpot_t entries by their dist rank. / [RU] sortSpawnPoints: статический компаратор qsort для сортировки spawnSpot_t по полю dist.
	static int				sortSpawnPoints( const void *ptr1, const void *ptr2 );

	// [EN] DumpOggSounds: developer utility that logs/dumps Ogg sounds used by the map for conversion/diagnostics. / [RU] DumpOggSounds: отладочная утилита, выводящая Ogg-звуки карты для диагностики/конвертации.
	void					DumpOggSounds( void );
	// [EN] GetShakeSounds: collects/loads all snd_shake* sound names from a dictionary into shakeSounds. / [RU] GetShakeSounds: собирает/загружает имена звуков snd_shake* из словаря в shakeSounds.
	void					GetShakeSounds( const idDict *dict );

	// [EN] SelectTimeGroup: stub in original implementation (empty) declared for time-group interface compatibility. / [RU] SelectTimeGroup: в оригинале пустая заглушка для совместимости интерфейса групп времени.
	void					SelectTimeGroup( int timeGroup );
	// [EN] GetTimeGroupTime: returns gameLocal.time regardless of timeGroup (original simplified implementation). / [RU] GetTimeGroupTime: возвращает gameLocal.time независимо от timeGroup (упрощённая реализация оригинала).
	int						GetTimeGroupTime( int timeGroup );
	// [EN] GetBestGameType: returns the effective game type name for a map/gametype into buf (original copies gametype unchanged). / [RU] GetBestGameType: возвращает итоговое имя режима для карты/gametype в buf (в оригинале просто копирует gametype).
	void					GetBestGameType( const char* map, const char* gametype, char buf[ MAX_STRING_CHARS ] );

	// [EN] Tokenize: splits input string into whitespace/quote-delimited tokens appended to out list. / [RU] Tokenize: разбивает входную строку на токены (пробелы/кавычки) и добавляет их в список out.
	void					Tokenize( idStrList &out, const char *in );

	// [EN] UpdateLagometer: updates the lagometer pixel buffer from network prediction metrics aheadOfServer/dupeUsercmds. / [RU] UpdateLagometer: обновляет буфер пикселей лагометра по метрикам предсказания aheadOfServer/dupeUsercmds.
	void					UpdateLagometer( int aheadOfServer, int dupeUsercmds );

	// [EN] GetMapLoadingGUI: original stub (empty) for returning the loading-screen GUI name; declared for interface compatibility. / [RU] GetMapLoadingGUI: пустая заглушка оригинала для имени GUI экрана загрузки; объявлена для совместимости.
	void					GetMapLoadingGUI( char gui[ MAX_STRING_CHARS ] );
};

//============================================================================

// [EN] gameLocal: the single global idGameLocal instance (the game world/rules manager) used by all game entities and framework. / [RU] gameLocal: единственный глобальный экземпляр idGameLocal (менеджер мира/правил игры), используемый всеми сущностями и framework.
extern idGameLocal			gameLocal;
// [EN] animationLib: global animation manager (loaded animation data/animator resources) shared by models/entities. / [RU] animationLib: глобальный менеджер анимации (загруженные данные/ресурсы аниматоров) для моделей/сущностей.
extern idAnimManager		animationLib;

//============================================================================

// [EN] Template header for idEntityPtr<type> inline method definitions. / [RU] Заголовок шаблона для inline-методов idEntityPtr<type>.
template< class type >
// [EN] idEntityPtr constructor: initializes spawnId to 0 (invalid/null reference). / [RU] Конструктор idEntityPtr: инициализирует spawnId нулём (невалидная/пустая ссылка).
ID_INLINE idEntityPtr<type>::idEntityPtr() {
	// [EN] Set spawnId = 0. / [RU] Задать spawnId = 0.
	spawnId = 0;
}

// [EN] Template header for idEntityPtr::Save. / [RU] Заголовок шаблона для idEntityPtr::Save.
template< class type >
// [EN] idEntityPtr::Save: writes the packed spawnId int to the savegame (pointer is re-resolved on restore). / [RU] idEntityPtr::Save: пишет упакованный int spawnId в сохранение (указатель восстанавливается по нему).
ID_INLINE void idEntityPtr<type>::Save( idSaveGame *savefile ) const {
	// [EN] Write spawnId. / [RU] Записать spawnId.
	savefile->WriteInt( spawnId );
}

// [EN] Template header for idEntityPtr::Restore. / [RU] Заголовок шаблона для idEntityPtr::Restore.
template< class type >
// [EN] idEntityPtr::Restore: reads the packed spawnId int back from the savegame. / [RU] idEntityPtr::Restore: читает упакованный int spawnId из сохранения.
ID_INLINE void idEntityPtr<type>::Restore( idRestoreGame *savefile ) {
	// [EN] Read spawnId. / [RU] Прочитать spawnId.
	savefile->ReadInt( spawnId );
}

// [EN] Template header for idEntityPtr::operator=. / [RU] Заголовок шаблона для idEntityPtr::operator=.
template< class type >
// [EN] operator=: assign entity pointer ent by packing (gameLocal.spawnIds[entityNumber] << GENTITYNUM_BITS) | entityNumber; NULL clears to 0. / [RU] operator=: присвоить указатель сущности ent, упаковав (gameLocal.spawnIds[entityNumber] << GENTITYNUM_BITS) | entityNumber; NULL сбрасывает в 0.
ID_INLINE idEntityPtr<type> &idEntityPtr<type>::operator=( type *ent ) {
	// [EN] Assigning NULL entity pointer: / [RU] Присваивание NULL-указателя сущности:
	if ( ent == NULL ) {
		// [EN] Clear the reference (spawnId 0). / [RU] Очистить ссылку (spawnId 0).
		spawnId = 0;
	// [EN] Non-null entity: pack its slot number and current spawn generation. / [RU] Не-NULL сущность: упаковать номер слота и текущее поколение spawn.
	} else {
		// [EN] Pack: high bits = spawn generation, low GENTITYNUM_BITS = entityNumber. / [RU] Упаковать: старшие биты = поколение spawn, младшие GENTITYNUM_BITS = entityNumber.
		spawnId = ( gameLocal.spawnIds[ent->entityNumber] << GENTITYNUM_BITS ) | ent->entityNumber;
	}
	// [EN] Return *this for chaining. / [RU] Вернуть *this для цепочки присваиваний.
	return *this;
}

// [EN] Template header for idEntityPtr::SetSpawnId. / [RU] Заголовок шаблона для idEntityPtr::SetSpawnId.
template< class type >
// [EN] SetSpawnId: assigns a network-packed spawnId only if its generation matches the current gameLocal.spawnIds for that slot; returns true if changed/accepted. / [RU] SetSpawnId: принимает сетевой упакованный spawnId, только если его поколение совпадает с текущим gameLocal.spawnIds для слота; true если изменён/принят.
ID_INLINE bool idEntityPtr<type>::SetSpawnId( int id ) {
	// [EN] Existing comment translation: "the reason for this first check is unclear: the function returning false may mean the spawnId is already set right, or the entity is missing". / [RU] Перевод существующего комментария: «причина первой проверки неясна: false может означать, что spawnId уже верный, либо сущность отсутствует».
	// the reason for this first check is unclear:
	// [EN] Existing comment translation: "the function returning false may mean the spawnId is already set right, or the entity is missing". / [RU] Перевод существующего комментария: «возврат false может означать, что spawnId уже установлен верно, либо сущность отсутствует».
	// the function returning false may mean the spawnId is already set right, or the entity is missing
	// [EN] Same id already stored: report false (no change). / [RU] Тот же id уже сохранён: вернуть false (без изменений).
	if ( id == spawnId ) {
		// [EN] No change. / [RU] Без изменений.
		return false;
	}
	// [EN] Extract slot = low GENTITYNUM_BITS; accept id only if generation high bits equals gameLocal.spawnIds[slot]. / [RU] Извлечь слот = младшие GENTITYNUM_BITS; принять id, только если старшие биты поколения равны gameLocal.spawnIds[слот].
	if ( ( id >> GENTITYNUM_BITS ) == gameLocal.spawnIds[ id & ( ( 1 << GENTITYNUM_BITS ) - 1 ) ] ) {
		// [EN] Store validated spawnId. / [RU] Сохранить проверенный spawnId.
		spawnId = id;
		// [EN] Report change accepted. / [RU] Сообщить, что изменение принято.
		return true;
	}
	// [EN] Generation mismatch / stale id: reject, leave old spawnId. / [RU] Поколение не совпало / устаревший id: отклонить, оставив старый spawnId.
	return false;
}

// [EN] Template header for idEntityPtr::IsValid. / [RU] Заголовок шаблона для idEntityPtr::IsValid.
template< class type >
// [EN] IsValid: true if the current gameLocal.spawnIds for the stored slot still equals the stored generation. / [RU] IsValid: true если текущий gameLocal.spawnIds для сохранённого слота всё ещё равен сохранённому поколению.
ID_INLINE bool idEntityPtr<type>::IsValid( void ) const {
	// [EN] Compare stored generation with current slot generation. / [RU] Сравнить сохранённое поколение с текущим поколением слота.
	return ( gameLocal.spawnIds[ spawnId & ( ( 1 << GENTITYNUM_BITS ) - 1 ) ] == ( spawnId >> GENTITYNUM_BITS ) );
}

// [EN] Template header for idEntityPtr::GetEntity. / [RU] Заголовок шаблона для idEntityPtr::GetEntity.
template< class type >
// [EN] GetEntity: resolves slot + validates generation, then returns static_cast<type*>(gameLocal.entities[slot]) or NULL if stale/empty. / [RU] GetEntity: извлекает слот + проверяет поколение, затем возвращает static_cast<type*>(gameLocal.entities[slot]) или NULL если устарел/пуст.
ID_INLINE type *idEntityPtr<type>::GetEntity( void ) const {
	// [EN] Low bits of spawnId = entity slot number. / [RU] Младшие биты spawnId = номер слота сущности.
	int entityNum = spawnId & ( ( 1 << GENTITYNUM_BITS ) - 1 );
	// [EN] Check whether stored generation still matches the slot. / [RU] Проверить, совпадает ли сохранённое поколение со слотом.
	if ( ( gameLocal.spawnIds[ entityNum ] == ( spawnId >> GENTITYNUM_BITS ) ) ) {
		// [EN] Return casted entity pointer from gameLocal.entities slot. / [RU] Вернуть приведённый указатель сущности из слота gameLocal.entities.
		return static_cast<type *>( gameLocal.entities[ entityNum ] );
	}
	// [EN] Stale or empty reference -> NULL. / [RU] Устаревшая или пустая ссылка -> NULL.
	return NULL;
}

// [EN] Template header for idEntityPtr::GetEntityNum. / [RU] Заголовок шаблона для idEntityPtr::GetEntityNum.
template< class type >
// [EN] GetEntityNum: returns low GENTITYNUM_BITS bits of spawnId (slot index without validation). / [RU] GetEntityNum: возвращает младшие GENTITYNUM_BITS бит spawnId (индекс слота без проверки).
ID_INLINE int idEntityPtr<type>::GetEntityNum( void ) const {
	// [EN] Extract and return slot index. / [RU] Извлечь и вернуть индекс слота.
	return ( spawnId & ( ( 1 << GENTITYNUM_BITS ) - 1 ) );
}

//============================================================================

/*
====================
[EN] idGameError: exception class (derived from idException) thrown for
     fatal game errors (gameError/Error), caught by session/module boundaries.
[RU] idGameError: класс исключения (наследник idException), бросаемого при
     фатальных игровых ошибках (gameError/Error) и перехватываемого на границах
     сессии/модуля.
====================
*/
class idGameError : public idException {
public:
	// [EN] Constructor: initializes the exception with the error text message. / [RU] Конструктор: инициализирует исключение текстом ошибки.
	idGameError( const char *text ) : idException( text ) {}
};

//============================================================================


// [EN] Existing comment translation: "these defines work for all startsounds from all entity types; make sure to change script/doom_defs.script if you add any channels, or change their order" - sound channel numbering must match script definitions. / [RU] Перевод существующего комментария: «эти определения работают для всех startsounds всех типов сущностей; меняйте script/doom_defs.script при добавлении каналов или изменении их порядка» — нумерация звуковых каналов должна совпадать со скриптами.
//
// these defines work for all startsounds from all entity types
// [EN] Existing comment translation: "make sure to change script/doom_defs.script if you add any channels, or change their order" - mirrored constants in scripts. / [RU] Перевод существующего комментария: «меняйте script/doom_defs.script при добавлении каналов или изменении их порядка» — константы дублируются в скриптах.
// make sure to change script/doom_defs.script if you add any channels, or change their order
//
/*
====================
[EN] gameSoundChannel_t: named entity sound channels passed to StartSound/
     StartSoundShader. Values 0..11 map to script constants; AMBIENT and
     DAMAGE are internal-only (not exposed to script/framecommands).
[RU] gameSoundChannel_t: именованные звуковые каналы сущностей для
     StartSound/StartSoundShader. Значения 0..11 соответствуют константам
     скриптов; AMBIENT и DAMAGE — только внутренние (не доступны скриптам/
     framecommands).
====================
*/
typedef enum {
	// [EN] SND_CHANNEL_ANY = SCHANNEL_ANY: let sound system choose any free channel. / [RU] SND_CHANNEL_ANY = SCHANNEL_ANY: звуковая система выбирает любой свободный канал.
	SND_CHANNEL_ANY = SCHANNEL_ANY,
	// [EN] SND_CHANNEL_VOICE = SCHANNEL_ONE: primary voice/dialogue channel. / [RU] SND_CHANNEL_VOICE = SCHANNEL_ONE: основной канал голоса/диалогов.
	SND_CHANNEL_VOICE = SCHANNEL_ONE,
	// [EN] SND_CHANNEL_VOICE2: secondary voice channel (overlapping speech/barks). / [RU] SND_CHANNEL_VOICE2: дополнительный голосовой канал (перекрывающаяся речь/реплики).
	SND_CHANNEL_VOICE2,
	// [EN] SND_CHANNEL_BODY: body/foley sounds (movement, impacts, pain). / [RU] SND_CHANNEL_BODY: звуки тела/фоли (движение, удары, боль).
	SND_CHANNEL_BODY,
	// [EN] SND_CHANNEL_BODY2: second body/foley channel. / [RU] SND_CHANNEL_BODY2: второй канал звуков тела/фоли.
	SND_CHANNEL_BODY2,
	// [EN] SND_CHANNEL_BODY3: third body/foley channel. / [RU] SND_CHANNEL_BODY3: третий канал звуков тела/фоли.
	SND_CHANNEL_BODY3,
	// [EN] SND_CHANNEL_WEAPON: weapon firing/reload/mechanism sounds. / [RU] SND_CHANNEL_WEAPON: звуки стрельбы/перезарядки/механизмов оружия.
	SND_CHANNEL_WEAPON,
	// [EN] SND_CHANNEL_ITEM: item use/pickup sounds. / [RU] SND_CHANNEL_ITEM: звуки использования/подбора предметов.
	SND_CHANNEL_ITEM,
	// [EN] SND_CHANNEL_HEART: player heartbeat sound channel. / [RU] SND_CHANNEL_HEART: канал звука сердцебиения игрока.
	SND_CHANNEL_HEART,
	// [EN] SND_CHANNEL_PDA: PDA/audio-log/video playback channel. / [RU] SND_CHANNEL_PDA: канал проигрывания PDA/аудио-логов/видео.
	SND_CHANNEL_PDA,
	// [EN] SND_CHANNEL_DEMONIC: demonic/hellish voice or effect channel. / [RU] SND_CHANNEL_DEMONIC: канал демонического/адского голоса или эффекта.
	SND_CHANNEL_DEMONIC,
	// [EN] SND_CHANNEL_RADIO: radio/communications channel (voices/static). / [RU] SND_CHANNEL_RADIO: канал радио/связи (голоса/помехи).
	SND_CHANNEL_RADIO,

	// [EN] Existing comment translation: "internal use only. not exposed to script or framecommands." - channels below are hidden from scripts. / [RU] Перевод существующего комментария: «только для внутреннего использования; не доступны скриптам или framecommands» — каналы ниже скрыты от скриптов.
	// internal use only.  not exposed to script or framecommands.
	// [EN] SND_CHANNEL_AMBIENT: internal looping ambient sound channel (e.g. monster ambient loop). / [RU] SND_CHANNEL_AMBIENT: внутренний канал зацикленного фонового звука (например ambient-петля монстра).
	SND_CHANNEL_AMBIENT,
	// [EN] SND_CHANNEL_DAMAGE: internal damage/hit sound channel. / [RU] SND_CHANNEL_DAMAGE: внутренний канал звуков урона/попаданий.
	SND_CHANNEL_DAMAGE
} gameSoundChannel_t;

// [EN] Existing comment translation: "content masks" - collision/trace content bitmasks below. / [RU] Перевод существующего комментария: «маски содержимого» — битовые маски содержимого для столкновений/трасс ниже.
// content masks
// [EN] MASK_ALL: -1 (all content bits) - everything collides/is traced. / [RU] MASK_ALL: -1 (все биты содержимого) — сталкивается/трассируется всё.
#define	MASK_ALL					(-1)
// [EN] MASK_SOLID: CONTENTS_SOLID - solid world geometry only. / [RU] MASK_SOLID: CONTENTS_SOLID — только твёрдая геометрия мира.
#define	MASK_SOLID					(CONTENTS_SOLID)
// [EN] MASK_MONSTERSOLID: solid world + monster clip + body contents (monster movement/clip tests). / [RU] MASK_MONSTERSOLID: твёрдый мир + monster clip + body (движение/столкновения монстров).
#define	MASK_MONSTERSOLID			(CONTENTS_SOLID|CONTENTS_MONSTERCLIP|CONTENTS_BODY)
// [EN] MASK_PLAYERSOLID: solid world + player clip + body contents (player movement collision). / [RU] MASK_PLAYERSOLID: твёрдый мир + player clip + body (столкновения движения игрока).
#define	MASK_PLAYERSOLID			(CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_BODY)
// [EN] MASK_DEADSOLID: solid world + player clip only (corpses/ragdolls pass body contents). / [RU] MASK_DEADSOLID: твёрдый мир + player clip (тела/ragdoll не задевают body).
#define	MASK_DEADSOLID				(CONTENTS_SOLID|CONTENTS_PLAYERCLIP)
// [EN] MASK_WATER: CONTENTS_WATER - water volumes. / [RU] MASK_WATER: CONTENTS_WATER — водные объёмы.
#define	MASK_WATER					(CONTENTS_WATER)
// [EN] MASK_OPAQUE: CONTENTS_OPAQUE - opaque surfaces blocking visibility/line-of-sight. / [RU] MASK_OPAQUE: CONTENTS_OPAQUE — непрозрачные поверхности, блокирующие видимость.
#define	MASK_OPAQUE					(CONTENTS_OPAQUE)
// [EN] MASK_SHOT_RENDERMODEL: solid world + render models (hit-scan weapons hitting models). / [RU] MASK_SHOT_RENDERMODEL: твёрдый мир + render models (хитскан-оружие по моделям).
#define	MASK_SHOT_RENDERMODEL		(CONTENTS_SOLID|CONTENTS_RENDERMODEL)
// [EN] MASK_SHOT_BOUNDINGBOX: solid world + body contents (simplified bounding-box hit-scan). / [RU] MASK_SHOT_BOUNDINGBOX: твёрдый мир + body (упрощённый хитскан по bounding box).
#define	MASK_SHOT_BOUNDINGBOX		(CONTENTS_SOLID|CONTENTS_BODY)

// [EN] DEFAULT_GRAVITY: 1066.0 game units/s^2 - default downward gravity magnitude. / [RU] DEFAULT_GRAVITY: 1066.0 игровых единиц/с^2 — стандартная величина гравитации вниз.
const float DEFAULT_GRAVITY			= 1066.0f;
// [EN] DEFAULT_GRAVITY_STRING: "1066" - string form of DEFAULT_GRAVITY for cvars/spawn args. / [RU] DEFAULT_GRAVITY_STRING: "1066" — строковая форма DEFAULT_GRAVITY для cvar'ов/spawn-аргументов.
#define DEFAULT_GRAVITY_STRING		"1066"
// [EN] DEFAULT_GRAVITY_VEC3: (0, 0, -1066) - default gravity acceleration vector. / [RU] DEFAULT_GRAVITY_VEC3: (0, 0, -1066) — стандартный вектор ускорения гравитации.
const idVec3 DEFAULT_GRAVITY_VEC3( 0, 0, -DEFAULT_GRAVITY );

// [EN] CINEMATIC_SKIP_DELAY: SEC2MS(2.0f) = 2000 ms - earliest time after cinematic start when player may skip it. / [RU] CINEMATIC_SKIP_DELAY: SEC2MS(2.0f) = 2000 мс — минимальное время после начала катсцены, когда игрок может её пропустить.
const int	CINEMATIC_SKIP_DELAY	= SEC2MS( 2.0f );

//============================================================================

// [EN] Include basic force generator interface for physics (force/impulse producers). / [RU] Подключение базового интерфейса генераторов сил физики.
#include "physics/Force.h"
// [EN] Include constant force generator implementation. / [RU] Подключение реализации постоянной силы.
#include "physics/Force_Constant.h"
// [EN] Include drag (viscous damping) force generator. / [RU] Подключение генератора вязкого сопротивления (drag).
#include "physics/Force_Drag.h"
// [EN] Include field force generator (uniform/radial field forces). / [RU] Подключение генератора поля сил (однородные/радиальные поля).
#include "physics/Force_Field.h"
// [EN] Include spring force generator. / [RU] Подключение генератора пружинной силы.
#include "physics/Force_Spring.h"
// [EN] Include base physics object/manager declarations. / [RU] Подключение базовых объявлений физических объектов/менеджера.
#include "physics/Physics.h"
// [EN] Include static non-moving physics object implementation. / [RU] Подключение реализации статической физики.
#include "physics/Physics_Static.h"
// [EN] Include multi-clip-model static physics object. / [RU] Подключение статической физики с несколькими клип-моделями.
#include "physics/Physics_StaticMulti.h"
// [EN] Include base moving physics helper class. / [RU] Подключение базового вспомогательного класса движущейся физики.
#include "physics/Physics_Base.h"
// [EN] Include actor (monster/NPC) physics implementation. / [RU] Подключение физики актёров (монстров/NPC).
#include "physics/Physics_Actor.h"
// [EN] Include idPhysics_Monster monster movement/collision physics. / [RU] Подключение физики движения/столкновений монстров idPhysics_Monster.
#include "physics/Physics_Monster.h"
// [EN] Include idPhysics_Player player movement/collision physics. / [RU] Подключение физики движения/столкновений игрока idPhysics_Player.
#include "physics/Physics_Player.h"
// [EN] Include parametric physics object (movers/elevators/platforms following curves). / [RU] Подключение параметрической физики (movers/лифты/платформы по траекториям).
#include "physics/Physics_Parametric.h"
// [EN] Include rigid body physics implementation (moveables/debris). / [RU] Подключение физики твёрдых тел (moveables/обломки).
#include "physics/Physics_RigidBody.h"
// [EN] Include articulated figure (ragdoll) physics implementation. / [RU] Подключение физики артикулированных фигур (ragdoll).
#include "physics/Physics_AF.h"

// [EN] Include global smoke particle system manager idSmokeParticles. / [RU] Подключение глобального менеджера дымовых частиц idSmokeParticles.
#include "SmokeParticles.h"

// [EN] Include base entity class idEntity and entity event/type helpers. / [RU] Подключение базового класса сущностей idEntity и помощников событий/типов.
#include "Entity.h"
// [EN] Include in-game map/entity editing helper declarations (GameEdit). / [RU] Подключение объявлений редактирования карты/сущностей в игре (GameEdit).
#include "GameEdit.h"
// [EN] Include articulated figure (AF) joint/controller declarations. / [RU] Подключение объявлений суставов/контроллеров артикулированных фигур (AF).
#include "AF.h"
// [EN] Include inverse kinematics (IK) solver declarations. / [RU] Подключение объявлений решателя обратной кинематики (IK).
#include "IK.h"
// [EN] Include articulated-figure entity base classes idAFEntity_Base/idAFEntity_WithAttachedHead etc. / [RU] Подключение базовых классов AF-сущностей idAFEntity_Base/idAFEntity_WithAttachedHead и т.п.
#include "AFEntity.h"
// [EN] Include miscellaneous entity classes (func_*, triggers, lights, etc.). / [RU] Подключение разных вспомогательных классов сущностей (func_*, триггеры, свет и т.п.).
#include "Misc.h"
// [EN] Include idActor base class for AI characters and player. / [RU] Подключение базового класса актёров idActor для ИИ-персонажей и игрока.
#include "Actor.h"
// [EN] Include idProjectile projectile entity class. / [RU] Подключение класса сущности снаряда idProjectile.
#include "Projectile.h"
// [EN] Include idWeapon weapon entity class (viewmodel/firing logic). / [RU] Подключение класса сущности оружия idWeapon (модель/стрельба).
#include "Weapon.h"
// [EN] Include idLight light entity class. / [RU] Подключение класса сущности света idLight.
#include "Light.h"
// [EN] Include idWorldspawn world entity class. / [RU] Подключение класса мировой сущности idWorldspawn.
#include "WorldSpawn.h"
// [EN] Include idItem pickup item entity class. / [RU] Подключение класса подбираемого предмета idItem.
#include "Item.h"
// [EN] Include idPlayerView damage kick/effect helper class. / [RU] Подключение класса idPlayerView (толчки/эффекты вида игрока).
#include "PlayerView.h"
// [EN] Include idPlayerIcon multiplayer player icon helper. / [RU] Подключение помощника MP-иконки игрока idPlayerIcon.
#include "PlayerIcon.h"
// [EN] Include idPlayer player entity class. / [RU] Подключение класса сущности игрока idPlayer.
#include "Player.h"
// [EN] Include idMover moving platform/door mover entity class. / [RU] Подключение класса движущейся платформы/двери idMover.
#include "Mover.h"
// [EN] Include idCamera cinematic/scripted camera entity classes. / [RU] Подключение классов камер idCamera.
#include "Camera.h"
// [EN] Include idMoveable physics moveable object entity class. / [RU] Подключение класса физических подвижных объектов idMoveable.
#include "Moveable.h"
// [EN] Include target_* entity classes (script/target/gui/entity targeting). / [RU] Подключение классов сущностей target_* (скрипты/цели/GUI).
#include "Target.h"
// [EN] Include trigger_* entity classes (volume triggers, teleporters, etc.). / [RU] Подключение классов сущностей trigger_* (объёмные триггеры, телепорты и т.п.).
#include "Trigger.h"
// [EN] Include idSound/idSoundWorld sound entity and sound helper classes. / [RU] Подключение классов звуковых сущностей/помощников idSound/idSoundWorld.
#include "Sound.h"
// [EN] Include idEntityFx visual effect entity class. / [RU] Подключение класса визуальных эффектов idEntityFx.
#include "Fx.h"
// [EN] Include idSecurityCamera security camera entity class. / [RU] Подключение класса камеры наблюдения idSecurityCamera.
#include "SecurityCamera.h"
// [EN] Include idBrittleFracture breakable glass/fracture entity class. / [RU] Подключение класса разрушаемых стекол/фрактур idBrittleFracture.
#include "BrittleFracture.h"

// [EN] Include monster AI class idAI and AI helpers (see AI.h). / [RU] Подключение ИИ монстров idAI и помощников (см. AI.h).
#include "ai/AI.h"
// [EN] Include idTestModel developer test-model entity. / [RU] Подключение отладочной сущности тестовой модели idTestModel.
#include "anim/Anim_Testmodel.h"

// [EN] Include script compiler declarations (parsing script files into program). / [RU] Подключение объявлений компилятора скриптов (разбор скриптов в программу).
#include "script/Script_Compiler.h"
// [EN] Include script interpreter declarations (executing script statements). / [RU] Подключение объявлений интерпретатора скриптов (выполнение операторов).
#include "script/Script_Interpreter.h"
// [EN] Include script thread classes (idThread execution/scheduling). / [RU] Подключение классов скриптовых потоков (выполнение/планирование idThread).
#include "script/Script_Thread.h"

// [EN] End of Game_local.h include guard (closes __GAME_LOCAL_H__). / [RU] Конец защиты включения Game_local.h (закрывает __GAME_LOCAL_H__).
#endif	/* !__GAME_LOCAL_H__ */
