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

// [EN] Game entity base class header and license block.
// [RU] Заголовок и лицензийный блок базового游戏-сущности.
#ifndef __GAME_ENTITY_H__
#define __GAME_ENTITY_H__

/*
// [EN] Game entity base class description.
// [RU] Базовый класс игровой сущности.
===============================================================================
// [EN] Game entity base class description.
// [RU] Базовый класс игровой сущности.

	Game entity base class.

===============================================================================
// [EN] idEntity inherits from idClass.
// [RU] idEntity наследуется от idClass.
*/

// [EN] DELAY_DORMANT_TIME: time in milliseconds before dormant entity is cleaned up.
// [RU] DELAY_DORMANT_TIME: время в миллисекундах перед очисткой спящей сущности.
static const int DELAY_DORMANT_TIME = 3000;

// [EN] EV_PostSpawn: event called after entity spawn.
// [RU] EV_PostSpawn: событие, вызываемое после спавна сущности.
extern const idEventDef EV_PostSpawn;
// [EN] EV_FindTargets: event to find target entities.
// [RU] EV_FindTargets: событие для поиска целевых сущностей.
extern const idEventDef EV_FindTargets;
// [EN] EV_Touch: event triggered when another entity touches this.
// [RU] EV_Touch: событие, вызываемое при касании другой сущности.
extern const idEventDef EV_Touch;
// [EN] EV_Use: event triggered when this entity is used.
// [RU] EV_Use: событие, вызываемое при использовании сущности.
extern const idEventDef EV_Use;
// [EN] EV_Activate: event triggered when entity is activated.
// [RU] EV_Activate: событие, вызываемое при активации сущности.
extern const idEventDef EV_Activate;
// [EN] EV_ActivateTargets: event to activate linked targets.
// [RU] EV_ActivateTargets: событие для активации связанных сущностей.
extern const idEventDef EV_ActivateTargets;
// [EN] EV_Hide: event to hide the entity.
// [RU] EV_Hide: событие для скрытия сущности.
extern const idEventDef EV_Hide;
// [EN] EV_Show: event to show the entity.
// [RU] EV_Show: событие для отображения сущности.
extern const idEventDef EV_Show;
// [EN] EV_GetShaderParm: get shader parameter event.
// [RU] EV_GetShaderParm: событие получения параметра шейдера.
extern const idEventDef EV_GetShaderParm;
// [EN] EV_SetShaderParm: set shader parameter event.
// [RU] EV_SetShaderParm: событие установки параметра шейдера.
extern const idEventDef EV_SetShaderParm;
// [EN] EV_SetOwner: set event to set owner entity.
// [RU] EV_SetOwner: событие установки владельца сущности.
extern const idEventDef EV_SetOwner;
// [EN] EV_GetAngles: get angles event.
// [RU] EV_GetAngles: событие получения углов.
extern const idEventDef EV_GetAngles;
// [EN] EV_SetAngles: set angles event.
// [RU] EV_SetAngles: событие установки углов.
extern const idEventDef EV_SetAngles;
// [EN] EV_SetLinearVelocity: set linear velocity event.
// [RU] EV_SetLinearVelocity: событие установки линейной скорости.
extern const idEventDef EV_SetLinearVelocity;
// [EN] EV_SetAngularVelocity: set angular velocity event.
// [RU] EV_SetAngularVelocity: событие установки угловой скорости.
extern const idEventDef EV_SetAngularVelocity;
// [EN] EV_SetSkin: set skin event.
// [RU] EV_SetSkin: событие установки скин-модели.
extern const idEventDef EV_SetSkin;
// [EN] EV_StartSoundShader: start sound shader event.
// [RU] EV_StartSoundShader: событие запуска звука шейдера.
extern const idEventDef EV_StartSoundShader;
// [EN] EV_StopSound: stop sound event.
// [RU] EV_StopSound: событие остановки звука.
extern const idEventDef EV_StopSound;
// [EN] EV_CacheSoundShader: cache sound shader event.
// [RU] EV_CacheSoundShader: событие кэширования звука шейдера.
extern const idEventDef EV_CacheSoundShader;

// Think flags
// [EN] Think flags enum: TH_ALL means all flags.
// [RU] Флаги мысли: TH_ALL означает все флаги.
enum {
// [EN] TH_ALL: all flags set.
// [RU] TH_ALL: все флаги установлены.
	TH_ALL					= -1,
// [EN] TH_THINK: run think function each frame.
// [RU] TH_THINK: вызывать think-функцию каждый кадр.
	TH_THINK				= 1,		// run think function each frame
// [EN] TH_PHYSICS: run physics each frame.
// [RU] TH_PHYSICS: физику вычислять каждый кадр.
	TH_PHYSICS				= 2,		// run physics each frame
// [EN] TH_ANIMATE: update animation each frame.
// [RU] TH_ANIMATE: обновлять анимацию каждый кадр.
	TH_ANIMATE				= 4,		// update animation each frame
// [EN] TH_UPDATEVISUALS: update renderEntity.
// [RU] TH_UPDATEVISUALS: обновлять renderEntity.
	TH_UPDATEVISUALS		= 8,		// update renderEntity
// [EN] TH_UPDATEPARTICLES: update particles.
// [RU] TH_UPDATEPARTICLES: обновлять частицы.
	TH_UPDATEPARTICLES		= 16
// [EN] NUM_SIGNALS: total number of signal types.
// [RU] NUM_SIGNALS: общее число типов сигналов.
};

//
// Signals
// make sure to change script/doom_defs.script if you add any, or change their order
//
typedef enum {
	SIG_TOUCH,				// object was touched
	SIG_USE,				// object was used
	SIG_TRIGGER,			// object was activated
	SIG_REMOVED,			// object was removed from the game
	SIG_DAMAGE,				// object was damaged
	SIG_BLOCKED,			// object was blocked

	SIG_MOVER_POS1,			// mover at position 1 (door closed)
	SIG_MOVER_POS2,			// mover at position 2 (door open)
	SIG_MOVER_1TO2,			// mover changing from position 1 to 2
	SIG_MOVER_2TO1,			// mover changing from position 2 to 1

	NUM_SIGNALS
} signalNum_t;

// FIXME: At some point we may want to just limit it to one thread per signal, but
// for now, I'm allowing multiple threads.  We should reevaluate this later in the project
#define MAX_SIGNAL_THREADS 16		// probably overkill, but idList uses a granularity of 16

// [EN] signal_t: thread function and pointer for signal handling.
// [RU] signal_t: потоковая функция и указатель для обработки сигналов.
struct signal_t {
// [EN] threadnum: thread number.
// [RU] threadnum: номер потока.
	int					threadnum;
// [EN] function: pointer to the function.
// [RU] function: указатель на функцию.
	const function_t	*function;
};

class signalList_t {
public:
	idList<signal_t> signal[ NUM_SIGNALS ];
};


// [EN] idEntity: base class for all game entities.
// [RU] idEntity: базовый класс для всех игровых сущностей.
class idEntity : public idClass {
public:
// [EN] MAX_PVS_AREAS: maximum PVS (Potentially Visible Set) areas.
// [RU] MAX_PVS_AREAS: максимальное число PVS-областей.
	static const int		MAX_PVS_AREAS = 4;

// [EN] entityNumber: index into the global entity list.
// [RU] entityNumber: индекс в глобальном списке сущностей.
	int						entityNumber;			// index into the entity list
// [EN] entityDefNumber: index into the entity definition list.
// [RU] entityDefNumber: индекс в списке определений сущностей.
	int						entityDefNumber;		// index into the entity def list

// [EN] spawnNode: linked list node for spawned entities.
// [RU] spawnNode: узел списка для сущностей, созданных через spawn.
	idLinkList<idEntity>	spawnNode;				// for being linked into spawnedEntities list
// [EN] activeNode: linked list node for active entities.
// [RU] activeNode: узел списка активных сущностей.
	idLinkList<idEntity>	activeNode;				// for being linked into activeEntities list

// [EN] snapshotNode: linked list node for snapshot entities.
// [RU] snapshotNode: узел списка сущностей в снимке.
	idLinkList<idEntity>	snapshotNode;			// for being linked into snapshotEntities list
// [EN] snapshotSequence: last snapshot sequence this entity was in.
// [RU] snapshotSequence: последняя последовательность снимка для этой сущности.
	int						snapshotSequence;		// last snapshot this entity was in
// [EN] snapshotBits: number of bits this entity occupied in last snapshot.
// [RU] snapshotBits: число бит, которое сущность занимала в последнем снимке.
	int						snapshotBits;			// number of bits this entity occupied in the last snapshot

// [EN] name: entity name (idStr).
// [RU] name: имя сущности (idStr).
	idStr					name;					// name of entity
// [EN] spawnArgs: key/value pairs for spawning and initialization.
// [RU] spawnArgs: пары ключ/значение для спавна и инициализации.
	idDict					spawnArgs;				// key/value pairs used to spawn and initialize entity
// [EN] scriptObject: container for all script-defined data.
// [RU] scriptObject: контейнер для всех данных, определенных скриптом.
	idScriptObject			scriptObject;			// contains all script defined data for this entity

// [EN] thinkFlags: flags controlling entity thinking behavior.
// [RU] thinkFlags: флаги, управляющие поведением мыслительной функции сущности.
	int						thinkFlags;				// TH_? flags
// [EN] dormantStart: time when entity was first marked dormant.
// [RU] dormantStart: время, когда сущность была впервые помечена как спящая.
	int						dormantStart;			// time that the entity was first closed off from player
// [EN] cinematic: during cinematics entity only thinks if set.
// [RU] cinematic: во время киноотрывков сущность мыслит только если установлен флаг.
	bool					cinematic;				// during cinematics, entity will only think if cinematic is set

// [EN] renderView: pointer to render view for camera views.
// [RU] renderView: указатель на renderView для камерных видов.
	renderView_t *			renderView;				// for camera views from this entity
// [EN] cameraTarget: target for remoteRenderMap shaders.
// [RU] cameraTarget: цель для remoteRenderMap шейдеров.
	idEntity *				cameraTarget;			// any remoteRenderMap shaders will use this

// [EN] targets: list of entities activated when this entity is activated.
// [RU] targets: список сущностей, которые активируются при активации этой сущности.
	idList< idEntityPtr<idEntity> >	targets;		// when this entity is activated these entities entity are activated

// [EN] health: entity health points (FIXME comment noted).
// [RU] health: количество здоровья сущности (комментарий FIXME оставлен).
	int						health;					// FIXME: do all objects really need health?

// [EN] entityFlags_s: bit-packed flags for entity properties.
// [RU] entityFlags_s: битово-скопленные флаги свойств сущности.
	struct entityFlags_s {
// [EN] notarget: if true, never attack or target this entity.
// [RU] notarget: если true, никогда не атаковать илиTargets эту сущность.
		bool				notarget			:1;	// if true never attack or target this entity
// [EN] noknockback: if true, no knockback from hits.
// [RU] noknockback: если true, нет отдачи от попаданий.
		bool				noknockback			:1;	// if true no knockback from hits
// [EN] takedamage: if true, this entity can be damaged.
// [RU] takedamage: если true, эту сущность можно повреждать.
		bool				takedamage			:1;	// if true this entity can be damaged
// [EN] hidden: if true, this entity is not visible.
// [RU] hidden: если true, эта сущность невидима.
		bool				hidden				:1;	// if true this entity is not visible
// [EN] bindOrientated: if true, both master orientation is used for binding.
// [RU] bindOrientated: если true, используется ориентация мастера для биндинга.
		bool				bindOrientated		:1;	// if true both the master orientation is used for binding
// [EN] solidForTeam: if true, entity is solid when physics teammate pushes.
// [RU] solidForTeam: если true, сущность считается твердой, когда напарь_team.pushes entities.
		bool				solidForTeam		:1;	// if true this entity is considered solid when a physics team mate pushes entities
// [EN] forcePhysicsUpdate: if true, always update from physics regardless of movement.
// [RU] forcePhysicsUpdate: если true, всегда обновлять из physics независимо от движения.
		bool				forcePhysicsUpdate	:1;	// if true always update from the physics whether the object moved or not
// [EN] selected: if true, the entity is selected for editing.
// [RU] selected: если true, сущность выделена для редактирования.
		bool				selected			:1;	// if true the entity is selected for editing
// [EN] neverDormant: if true, the entity never goes dormant.
// [RU] neverDormant: если true, сущность никогда не становится спящей.
		bool				neverDormant		:1;	// if true the entity never goes dormant
// [EN] isDormant: if true, the entity is dormant.
// [RU] isDormant: если true, сущность спящая.
		bool				isDormant			:1;	// if true the entity is dormant
// [EN] hasAwakened: before first awakening, use full PVS for dormant instead of area-connected.
// [RU] hasAwakened: до первого пробуждения используется полный PVS для спящей вместо связной области.
		bool				hasAwakened			:1;	// before a monster has been awakened the first time, use full PVS for dormant instead of area-connected
// [EN] networkSync: if true, the entity is synchronized over the network.
// [RU] networkSync: если true, сущность синхронизируется через сеть.
		bool				networkSync			:1; // if true the entity is synchronized over the network
	} fl;

public:
// [EN] ABSTRACT_PROTOTYPE: macro for prototype declaration.
// [RU] ABSTRACT_PROTOTYPE: макрос для объявления прототипа.
	ABSTRACT_PROTOTYPE( idEntity );

// [EN] idEntity default constructor.
// [RU] idEntity конструктор по умолчанию.
							idEntity();
// [EN] idEntity destructor.
// [RU] idEntity деструктор.
							~idEntity();

// [EN] Spawn: called when entity is spawned into the game world.
// [RU] Spawn: вызывается, когда сущность спавнится в игровой мир.
	void					Spawn( void );

// [EN] Save: save this entity to a save game file.
// [RU] Save: сохранить эту сущность в файл сохранения.
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: restore this entity from a save game file.
// [RU] Restore: восстановить эту сущность из файла сохранения.
	void					Restore( idRestoreGame *savefile );

// [EN] GetEntityDefName: get the entity definition name.
// [RU] GetEntityDefName: получить имя определения сущности.
	const char *			GetEntityDefName( void ) const;
// [EN] SetName: set the entity name.
// [RU] SetName: установить имя сущности.
	void					SetName( const char *name );
// [EN] GetName: get the entity name.
// [RU] GetName: получить имя сущности.
	const char *			GetName( void ) const;
// [EN] UpdateChangeableSpawnArgs: update changeable spawn arguments.
// [RU] UpdateChangeableSpawnArgs: обновить изменяемые аргументы спавна.
	virtual void			UpdateChangeableSpawnArgs( const idDict *source );

							// clients generate views based on all the player specific options,
							// cameras have custom code, and everything else just uses the axis orientation
// [EN] GetRenderView: get render view for this entity.
// [RU] GetRenderView: получить renderView для этой сущности.
	virtual renderView_t *	GetRenderView();

	// thinking
// [EN] Think: called each frame to think.
// [RU] Think: вызывается каждый кадр для мышления.
	virtual void			Think( void );
// [EN] CheckDormant: check if entity is dormant (active but out of PVS).
// [RU] CheckDormant: проверить, является ли сущность спятой (на активном списке, но вне PVS).
	bool					CheckDormant( void );	// dormant == on the active list, but out of PVS
// [EN] DormantBegin: called when entity becomes dormant.
// [RU] DormantBegin: вызывается когда сущность становится спящей.
	virtual	void			DormantBegin( void );	// called when entity becomes dormant
// [EN] DormantEnd: called when entity wakes from dormancy.
// [RU] DormantEnd: вызывается когда сущность просыпается из спящего состояния.
	virtual	void			DormantEnd( void );		// called when entity wakes from being dormant
// [EN] IsActive: check if entity is active.
// [RU] IsActive: проверить, активна ли сущность.
	bool					IsActive( void ) const;
// [EN] BecomeActive: make entity active with given flags.
// [RU] BecomeActive: сделать сущность активной с указанными флагами.
	void					BecomeActive( int flags );
// [EN] BecomeInactive: make entity inactive with given flags.
// [RU] BecomeInactive: сделать сущность неактивной с указанными флагами.
	void					BecomeInactive( int flags );
// [EN] UpdatePVSAreas: update PVS areas for given position.
// [RU] UpdatePVSAreas: обновить PVS-области для заданной позиции.
	void					UpdatePVSAreas( const idVec3 &pos );

	// visuals
// [EN] Present: present this entity to the renderer.
// [RU] Present: представить эту сущность рендереру.
	virtual void			Present( void );
// [EN] GetRenderEntity: get render entity for this entity.
// [RU] GetRenderEntity: получить renderEntity для этой сущности.
	virtual renderEntity_t *GetRenderEntity( void );
// [EN] GetModelDefHandle: get model definition handle.
// [RU] GetModelDefHandle: получить handle к модели.
	virtual int				GetModelDefHandle( void );
// [EN] SetModel: set the model name for this entity.
// [RU] SetModel: установить имя модели для этой сущности.
	virtual void			SetModel( const char *modelname );
// [EN] SetSkin: set the skin for this entity.
// [RU] SetSkin: установить скин для этой сущности.
	void					SetSkin( const idDeclSkin *skin );
// [EN] GetSkin: get the current skin.
// [RU] GetSkin: получить текущий скин.
	const idDeclSkin *		GetSkin( void ) const;
// [EN] SetShaderParm: set a shader parameter by index and float value.
// [RU] SetShaderParm: установить параметр шейдера по индексу и float-значению.
	void					SetShaderParm( int parmnum, float value );
// [EN] SetColor: set color with float RGB values.
// [RU] SetColor: установить цвет с float RGB значениями.
	virtual void			SetColor( float red, float green, float blue );
// [EN] SetColor: set color with idVec3 color.
// [RU] SetColor: установить цвет с idVec3.
	virtual void			SetColor( const idVec3 &color );
// [EN] GetColor: get color into idVec3 output.
// [RU] GetColor: получить цвет в idVec3 output.
	virtual void			GetColor( idVec3 &out ) const;
// [EN] SetColor: set color with idVec4.
// [RU] SetColor: установить цвет с idVec4.
	virtual void			SetColor( const idVec4 &color );
// [EN] GetColor: get color into idVec4 output.
// [RU] GetColor: получить цвет в idVec4 output.
	virtual void			GetColor( idVec4 &out ) const;
// [EN] FreeModelDef: free the model definition.
// [RU] FreeModelDef: освободить определение модели.
	virtual void			FreeModelDef( void );
// [EN] FreeLightDef: free the light definition.
// [RU] FreeLightDef: освободить определение света.
	virtual void			FreeLightDef( void );
// [EN] Hide: hide this entity.
// [RU] Hide: скрыть сущность.
	virtual void			Hide( void );
// [EN] Show: show this entity.
// [RU] Show: показать сущность.
	virtual void			Show( void );
// [EN] IsHidden: check if entity is hidden.
// [RU] IsHidden: проверить, скрыта ли сущность.
	bool					IsHidden( void ) const;
// [EN] UpdateVisuals: update visual state.
// [RU] UpdateVisuals: обновить визуальное состояние.
	void					UpdateVisuals( void );
// [EN] UpdateModel: update model transformation.
// [RU] UpdateModel: обновить модель.
	void					UpdateModel( void );
// [EN] UpdateModelTransform: update model transform.
// [RU] UpdateModelTransform: обновить трансформацию модели.
	void					UpdateModelTransform( void );
// [EN] ProjectOverlay: project overlay at position with direction and size.
// [RU] ProjectOverlay: проектировать overlay на позиции с направлением и размером.
	virtual void			ProjectOverlay( const idVec3 &origin, const idVec3 &dir, float size, const char *material );
// [EN] GetNumPVSAreas: get number of PVS areas.
// [RU] GetNumPVSAreas: получить число PVS-областей.
	int						GetNumPVSAreas( void );
// [EN] GetPVSAreas: get array of PVS area numbers.
// [RU] GetPVSAreas: получить массив номеров PVS-областей.
	const int *				GetPVSAreas( void );
// [EN] ClearPVSAreas: clear all PVS areas.
// [RU] ClearPVSAreas: очистить все PVS-области.
	void					ClearPVSAreas( void );
// [EN] PhysicsTeamInPVS: check if physics team is in PVS.
// [RU] PhysicsTeamInPVS: проверить, находится ли физическая команда в PVS.
	bool					PhysicsTeamInPVS( pvsHandle_t pvsHandle );

	// animation
// [EN] UpdateAnimationControllers: update animation controllers.
// [RU] UpdateAnimationControllers: обновлять контроллеры анимации.
	virtual bool			UpdateAnimationControllers( void );
// [EN] UpdateRenderEntity: update render entity.
// [RU] UpdateRenderEntity: обновлять renderEntity.
	bool					UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView );
// [EN] ModelCallback: static callback for model events.
// [RU] ModelCallback: статический callback для событий модели.
	static bool				ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView );
// [EN] GetAnimator: get the animator object.
// [RU] GetAnimator: получить объект аниматора.
	virtual idAnimator *	GetAnimator( void );	// returns animator object used by this entity

	// sound
// [EN] CanPlayChatterSounds: check if entity can play chatter sounds.
// [RU] CanPlayChatterSounds: проверить, может ли сущность играть звуки чattering.
	virtual bool			CanPlayChatterSounds( void ) const;
// [EN] StartSound: start playing a sound.
// [RU] StartSound: начать воспроизведение звука.
	bool					StartSound( const char *soundName, const s_channelType channel, int soundShaderFlags, bool broadcast, int *length );
// [EN] StartSoundShader: start playing a sound shader.
// [RU] StartSoundShader: начать воспроизведение звука шейдера.
	bool					StartSoundShader( const idSoundShader *shader, const s_channelType channel, int soundShaderFlags, bool broadcast, int *length );
// [EN] StopSound: stop sound on given channel.
// [RU] StopSound: остановить звук на заданном канале.
	void					StopSound( const s_channelType channel, bool broadcast );	// pass SND_CHANNEL_ANY to stop all sounds
// [EN] SetSoundVolume: set sound volume.
// [RU] SetSoundVolume: установить громкость звука.
	void					SetSoundVolume( float volume );
// [EN] UpdateSound: update sound state.
// [RU] UpdateSound: обновить состояние звука.
	void					UpdateSound( void );
// [EN] GetListenerId: get listener ID.
// [RU] GetListenerId: получить ID слушателя.
	int						GetListenerId( void ) const;
// [EN] GetSoundEmitter: get sound emitter.
// [RU] GetSoundEmitter: получить sound emitter.
	idSoundEmitter *		GetSoundEmitter( void ) const;
// [EN] FreeSoundEmitter: free sound emitter.
// [RU] FreeSoundEmitter: освободить sound emitter.
	void					FreeSoundEmitter( bool immediate );

	// entity binding
// [EN] PreBind: called before binding.
// [RU] PreBind: вызывается перед биндингом.
	virtual void			PreBind( void );
// [EN] PostBind: called after binding.
// [RU] PostBind: вызывается после биндинга.
	virtual void			PostBind( void );
// [EN] PreUnbind: called before unbinding.
// [RU] PreUnbind: вызывается перед отбиндингом.
	virtual void			PreUnbind( void );
// [EN] PostUnbind: called after unbinding.
// [RU] PostUnbind: вызывается после отбиндинга.
	virtual void			PostUnbind( void );
// [EN] JoinTeam: join a team with another entity.
// [RU] JoinTeam: присоединиться к команде с другой сущностью.
	void					JoinTeam( idEntity *teammember );
// [EN] Bind: bind this entity to a master entity.
// [RU] Bind: привязать эту сущность к мастер-сущности.
	void					Bind( idEntity *master, bool orientated );
// [EN] BindToJoint: bind to a joint by name.
// [RU] BindToJoint: привязать к joint по имени.
	void					BindToJoint( idEntity *master, const char *jointname, bool orientated );
// [EN] BindToJoint: bind to a joint by joint handle.
// [RU] BindToJoint: привязать к joint по handle.
	void					BindToJoint( idEntity *master, jointHandle_t jointnum, bool orientated );
// [EN] BindToBody: bind to a body by ID.
// [RU] BindToBody: привязать к телу по ID.
	void					BindToBody( idEntity *master, int bodyId, bool orientated );
// [EN] Unbind: unbind from master entity.
// [RU] Unbind: отвязать от мастер-сущности.
	void					Unbind( void );
// [EN] IsBound: check if entity is bound.
// [RU] IsBound: проверить, привязана ли сущность.
	bool					IsBound( void ) const;
// [EN] IsBoundTo: check if bound to specific master.
// [RU] IsBoundTo: проверить, привязана ли сущность к конкретному мастеру.
	bool					IsBoundTo( idEntity *master ) const;
// [EN] GetBindMaster: get the bind master entity.
// [RU] GetBindMaster: получить мастер-сущность биндинга.
	idEntity *				GetBindMaster( void ) const;
// [EN] GetBindJoint: get the bind joint handle.
// [RU] GetBindJoint: получить handle jointа биндинга.
	jointHandle_t			GetBindJoint( void ) const;
// [EN] GetBindBody: get the bind body ID.
// [RU] GetBindBody: получить ID биндингового тела.
	int						GetBindBody( void ) const;
// [EN] GetTeamMaster: get the team master entity.
// [RU] GetTeamMaster: получить мастер команды.
	idEntity *				GetTeamMaster( void ) const;
// [EN] GetNextTeamEntity: get next entity in physics team.
// [RU] GetNextTeamEntity: получить следующую сущность в физической команде.
	idEntity *				GetNextTeamEntity( void ) const;
// [EN] ConvertLocalToWorldTransform: convert local offset/axis to world.
// [RU] ConvertLocalToWorldTransform: преобразовать локальный offset/axis в world.
	void					ConvertLocalToWorldTransform( idVec3 &offset, idMat3 &axis );
// [EN] GetLocalVector: get local-space vector.
// [RU] GetLocalVector: получить вектор в локальном пространстве.
	idVec3					GetLocalVector( const idVec3 &vec ) const;
// [EN] GetLocalCoordinates: get local coordinates.
// [RU] GetLocalCoordinates: получить локальные координаты.
	idVec3					GetLocalCoordinates( const idVec3 &vec ) const;
// [EN] GetWorldVector: get world-space vector.
// [RU] GetWorldVector: получить вектор в мировом пространстве.
	idVec3					GetWorldVector( const idVec3 &vec ) const;
// [EN] GetWorldCoordinates: get world coordinates.
// [RU] GetWorldCoordinates: получить мировые координаты.
	idVec3					GetWorldCoordinates( const idVec3 &vec ) const;
// [EN] GetMasterPosition: get master entity position and axis.
// [RU] GetMasterPosition: получить позицию и ось мастера.
	bool					GetMasterPosition( idVec3 &masterOrigin, idMat3 &masterAxis ) const;
// [EN] GetWorldVelocities: get linear and angular velocities.
// [RU] GetWorldVelocities: получить линейные и угловые скорости.
	void					GetWorldVelocities( idVec3 &linearVelocity, idVec3 &angularVelocity ) const;

	// physics
							// set a new physics object to be used by this entity
// [EN] SetPhysics: set a new physics object for this entity.
// [RU] SetPhysics: установить новый physics-объект для этой сущности.
	void					SetPhysics( idPhysics *phys );
							// get the physics object used by this entity
// [EN] GetPhysics: get the physics object used by this entity.
// [RU] GetPhysics: получить physics-объект, используемый этой сущностью.
	idPhysics *				GetPhysics( void ) const;
							// restore physics pointer for save games
// [EN] RestorePhysics: restore physics pointer for save games.
// [RU] RestorePhysics: восстановить указатель physics для сохранений.
	void					RestorePhysics( idPhysics *phys );
							// run the physics for this entity
// [EN] RunPhysics: run the physics simulation for this entity.
// [RU] RunPhysics: выполнить физическую симуляцию для этой сущности.
	bool					RunPhysics( void );
							// set the origin of the physics object (relative to bindMaster if not NULL)
// [EN] SetOrigin: set the origin of the physics object.
// [RU] SetOrigin: установить origin physics-объекта.
	void					SetOrigin( const idVec3 &org );
// [EN] SetAxis: set the axis of the physics object.
// [RU] SetAxis: установить axis physics-объекта.
							// set the axis of the physics object (relative to bindMaster if not NULL)
	void					SetAxis( const idMat3 &axis );
							// use angles to set the axis of the physics object (relative to bindMaster if not NULL)
// [EN] SetAngles: set the axis using angles.
// [RU] SetAngles: установить axis через углы.
	void					SetAngles( const idAngles &ang );
							// get the floor position underneath the physics object
// [EN] GetFloorPos: get the floor position underneath the physics object.
// [RU] GetFloorPos: получить позицию пола под physics-объектом.
	bool					GetFloorPos( float max_dist, idVec3 &floorpos ) const;
							// retrieves the transformation going from the physics origin/axis to the visual origin/axis
// [EN] GetPhysicsToVisualTransform: transform from physics to visual coordinates.
// [RU] GetPhysicsToVisualTransform: трансформация из физических в визуальные координаты.
	virtual bool			GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis );
							// retrieves the transformation going from the physics origin/axis to the sound origin/axis
// [EN] GetPhysicsToSoundTransform: transform from physics to sound coordinates.
// [RU] GetPhysicsToSoundTransform: трансформация из физических в звуковые координаты.
	virtual bool			GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis );
							// called from the physics object when colliding, should return true if the physics simulation should stop
// [EN] Collide: called when colliding, return true to stop simulation.
// [RU] Collide: вызывается при столкновении, вернуть true для остановки симуляции.
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );
							// retrieves impact information, 'ent' is the entity retrieving the info
// [EN] GetImpactInfo: retrieve impact information.
// [RU] GetImpactInfo: получить информацию о точке контакта.
	virtual void			GetImpactInfo( idEntity *ent, int id, const idVec3 &point, impactInfo_t *info );
							// apply an impulse to the physics object, 'ent' is the entity applying the impulse
// [EN] ApplyImpulse: apply impulse to physics object.
// [RU] ApplyImpulse: применить импульс к physics-объекту.
	virtual void			ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
							// add a force to the physics object, 'ent' is the entity adding the force
// [EN] AddForce: add a force to the physics object.
// [RU] AddForce: добавить силу к physics-объекту.
	virtual void			AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force );
							// activate the physics object, 'ent' is the entity activating this entity
// [EN] ActivatePhysics: activate the physics object.
// [RU] ActivatePhysics: активировать physics-объект.
	virtual void			ActivatePhysics( idEntity *ent );
							// returns true if the physics object is at rest
// [EN] IsAtRest: check if physics object is at rest.
// [RU] IsAtRest: проверить, находится ли physics-объект в покое.
	virtual bool			IsAtRest( void ) const;
							// returns the time the physics object came to rest
// [EN] GetRestStartTime: get time when physics came to rest.
// [RU] GetRestStartTime: получить время, когда physics пришел в покой.
	virtual int				GetRestStartTime( void ) const;
							// add a contact entity
// [EN] AddContactEntity: add a contact entity.
// [RU] AddContactEntity: добавить контактную сущность.
	virtual void			AddContactEntity( idEntity *ent );
							// remove a touching entity
// [EN] RemoveContactEntity: remove a touching entity.
// [RU] RemoveContactEntity: удалить контактную сущность.
	virtual void			RemoveContactEntity( idEntity *ent );

	// damage
							// returns true if this entity can be damaged from the given origin
// [EN] CanDamage: check if entity can be damaged from given origin.
// [RU] CanDamage: проверить, можно ли повредить сущность из данной-origin.
	virtual bool			CanDamage( const idVec3 &origin, idVec3 &damagePoint ) const;
							// applies damage to this entity
// [EN] Damage: apply damage to this entity.
// [RU] Damage: нанести урон этой сущности.
	virtual	void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName, const float damageScale, const int location );
							// adds a damage effect like overlays, blood, sparks, debris etc.
// [EN] AddDamageEffect: add damage effect (overlays, blood, sparks, debris).
// [RU] AddDamageEffect: добавить эффект повреждения (наложения, кровь, искры, мусор).
	virtual void			AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName );
							// callback function for when another entity received damage from this entity.  damage can be adjusted and returned to the caller.
// [EN] DamageFeedback: callback when another entity received damage from this.
// [RU] DamageFeedback: callback-функция когда другая сущность получила урон от этой.
	virtual void			DamageFeedback( idEntity *victim, idEntity *inflictor, int &damage );
							// notifies this entity that it is in pain
// [EN] Pain: notify this entity that it received pain.
// [RU] Pain: уведомить эту сущность о получении урона.
	virtual bool			Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
							// notifies this entity that is has been killed
// [EN] Killed: notify this entity that it was killed.
// [RU] Killed: уведомить эту сущность, что она была убита.
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

	// scripting
// [EN] ShouldConstructScriptObjectAtSpawn: should script object be constructed at spawn?
// [RU] ShouldConstructScriptObjectAtSpawn: должен ли script-object строиться при спавне?
	virtual bool			ShouldConstructScriptObjectAtSpawn( void ) const;
// [EN] ConstructScriptObject: construct the script object.
// [RU] ConstructScriptObject: построить script-объект.
	virtual idThread *		ConstructScriptObject( void );
// [EN] DeconstructScriptObject: deconstruct the script object.
// [RU] DeconstructScriptObject: разобрать script-объект.
	virtual void			DeconstructScriptObject( void );
// [EN] SetSignal: set a signal with thread, function, and signal number.
// [RU] SetSignal: установить сигнал с потоком, функцией и номером сигнала.
	void					SetSignal( signalNum_t signalnum, idThread *thread, const function_t *function );
// [EN] ClearSignal: clear a signal for a given thread and signal number.
// [RU] ClearSignal: очистить сигнал для given thread и signalNum.
	void					ClearSignal( idThread *thread, signalNum_t signalnum );
// [EN] ClearSignalThread: clear signal thread for a given signal number.
// [RU] ClearSignalThread: очистить поток сигнала для given signalNum.
	void					ClearSignalThread( signalNum_t signalnum, idThread *thread );
// [EN] HasSignal: check if a signal is set.
// [RU] HasSignal: проверить, установлен ли сигнал.
	bool					HasSignal( signalNum_t signalnum ) const;
// [EN] Signal: send/signal this event.
// [RU] Signal: послать/сигнализировать это событие.
	void					Signal( signalNum_t signalnum );
// [EN] SignalEvent: signal a specific event on a thread.
// [RU] SignalEvent: послать событие на specific thread.
	void					SignalEvent( idThread *thread, signalNum_t signalnum );

	// gui
// [EN] TriggerGuis: trigger GUI commands.
// [RU] TriggerGuis: инициализировать GUI команды.
	void					TriggerGuis( void );
// [EN] HandleGuiCommands: handle GUI command strings.
// [RU] HandleGuiCommands: обработать строки команд GUI.
	bool					HandleGuiCommands( idEntity *entityGui, const char *cmds );
// [EN] HandleSingleGuiCommand: handle a single GUI command.
// [RU] HandleSingleGuiCommand: обработать одиночную командu GUI.
	virtual bool			HandleSingleGuiCommand( idEntity *entityGui, idLexer *src );

	// targets
// [EN] FindTargets: find and set target entities.
// [RU] FindTargets: найти и задать целевые сущности.
	void					FindTargets( void );
// [EN] RemoveNullTargets: remove null targets from the list.
// [RU] RemoveNullTargets: удалить null-цели из списка.
	void					RemoveNullTargets( void );
// [EN] ActivateTargets: activate the target entities.
// [RU] ActivateTargets: активировать целевые сущности.
	void					ActivateTargets( idEntity *activator ) const;

	// misc
// [EN] Teleport: teleport entity to new position/orientation.
// [RU] Teleport: телепортировать сущность в новую позицию/ориентацию.
	virtual void			Teleport( const idVec3 &origin, const idAngles &angles, idEntity *destination );
// [EN] TouchTriggers: check for trigger touches.
// [RU] TouchTriggers: проверить триггерные касания.
	bool					TouchTriggers( void ) const;
// [EN] GetSpline: get spline curve.
// [RU] GetSpline: получить spline-кривую.
	idCurve_Spline<idVec3> *GetSpline( void ) const;
// [EN] ShowEditingDialog: show editing dialog for this entity.
// [RU] ShowEditingDialog: показать редактор диалог для этой сущности.
	virtual void			ShowEditingDialog( void );

// [EN] EVENT_STARTSOUNDSHADER: first sound shader event number.
// [RU] EVENT_STARTSOUNDSHADER: первый номер события звука шейдера.
	enum {
// [EN] EVENT_STOPSOUNDSHADER: stop sound shader event number.
// [RU] EVENT_STOPSOUNDSHADER: номер события остановки звука шейдера.
		EVENT_STARTSOUNDSHADER,
// [EN] EVENT_MAXEVENTS: maximum number of events.
// [RU] EVENT_MAXEVENTS: максимальное число событий.
		EVENT_STOPSOUNDSHADER,
		EVENT_MAXEVENTS
	};

// [EN] ClientPredictionThink: client-side prediction think.
// [RU] ClientPredictionThink: client-side prediction think.
	virtual void			ClientPredictionThink( void );
// [EN] WriteToSnapshot: write entity state to snapshot message.
// [RU] WriteToSnapshot: записать состояние сущности в сообщение снимка.
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
// [EN] ReadFromSnapshot: read entity state from snapshot message.
// [RU] ReadFromSnapshot: прочитать состояние сущности из сообщения снимка.
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );
// [EN] ServerReceiveEvent: server receive custom event.
// [RU] ServerReceiveEvent: сервер получает пользовательское событие.
	virtual bool			ServerReceiveEvent( int event, int time, const idBitMsg &msg );
// [EN] ClientReceiveEvent: client receive custom event.
// [RU] ClientReceiveEvent: клиент получает пользовательское событие.
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

// [EN] WriteBindToSnapshot: write bind info to snapshot.
// [RU] WriteBindToSnapshot: записать информацию о биндинге в сnapshot.
	void					WriteBindToSnapshot( idBitMsgDelta &msg ) const;
// [EN] ReadBindFromSnapshot: read bind info from snapshot.
// [RU] ReadBindFromSnapshot: прочитать информацию о биндинге из сnapshot.
	void					ReadBindFromSnapshot( const idBitMsgDelta &msg );
// [EN] WriteColorToSnapshot: write color info to snapshot.
// [RU] WriteColorToSnapshot: записать информацию о цвете в сnapshot.
	void					WriteColorToSnapshot( idBitMsgDelta &msg ) const;
// [EN] ReadColorFromSnapshot: read color info from snapshot.
// [RU] ReadColorFromSnapshot: прочитать информацию о цвете из сnapshot.
	void					ReadColorFromSnapshot( const idBitMsgDelta &msg );
// [EN] WriteGUIToSnapshot: write GUI state to snapshot.
// [RU] WriteGUIToSnapshot: записать состояние GUI в сnapshot.
	void					WriteGUIToSnapshot( idBitMsgDelta &msg ) const;
// [EN] ReadGUIFromSnapshot: read GUI state from snapshot.
// [RU] ReadGUIFromSnapshot: прочитать состояние GUI из сnapshot.
	void					ReadGUIFromSnapshot( const idBitMsgDelta &msg );

// [EN] ServerSendEvent: send event from server to clients.
// [RU] ServerSendEvent: отправить событие от сервера к клиентам.
	void					ServerSendEvent( int eventId, const idBitMsg *msg, bool saveEvent, int excludeClient ) const;
// [EN] ClientSendEvent: send event from client to server.
// [RU] ClientSendEvent: отправить событие от клиента к серверу.
	void					ClientSendEvent( int eventId, const idBitMsg *msg ) const;

protected:
// [EN] renderEntity: used to present a model to the renderer.
// [RU] renderEntity: используется для представления модели рендереру.
	renderEntity_t			renderEntity;						// used to present a model to the renderer
// [EN] modelDefHandle: handle to static renderer model.
// [RU] modelDefHandle: handle к статической модели рендера.
	int						modelDefHandle;						// handle to static renderer model
// [EN] refSound: used to present sound to the audio engine.
// [RU] refSound: используется для presentation звука аудишему движку.
	refSound_t				refSound;							// used to present sound to the audio engine

private:
// [EN] defaultPhysicsObj: default physics object static member.
// [RU] defaultPhysicsObj: статический объект physics по умолчанию.
	idPhysics_Static		defaultPhysicsObj;					// default physics object
// [EN] physics: physics used for this entity.
// [RU] physics: physics, используемый для этой сущности.
	idPhysics *				physics;							// physics used for this entity
// [EN] bindMaster: entity bound to if unequal NULL.
// [RU] bindMaster: сущность, привязанная к этой, если не NULL.
	idEntity *				bindMaster;							// entity bound to if unequal NULL
// [EN] bindJoint: joint bound to if unequal INVALID_JOINT.
// [RU] bindJoint: joint, привязанный если не INVALID_JOINT.
	jointHandle_t			bindJoint;							// joint bound to if unequal INVALID_JOINT
// [EN] bindBody: body bound to if unequal -1.
// [RU] bindBody: тело, привязанное если не -1.
	int						bindBody;							// body bound to if unequal -1
// [EN] teamMaster: master of the physics team.
// [RU] teamMaster: мастер физической команды.
	idEntity *				teamMaster;							// master of the physics team
// [EN] teamChain: next entity in physics team.
// [RU] teamChain: следующая сущность в физической команде.
	idEntity *				teamChain;							// next entity in physics team

// [EN] numPVSAreas: number of renderer areas the entity covers.
// [RU] numPVSAreas: число renderer-областей, покрываемых сущностью.
	int						numPVSAreas;						// number of renderer areas the entity covers
// [EN] PVSAreas: array of renderer area numbers.
// [RU] PVSAreas: массив номеров renderer-областей.
	int						PVSAreas[MAX_PVS_AREAS];			// numbers of the renderer areas the entity covers

// [EN] signals: pointer to signal list.
// [RU] signals: указатель на список сигналов.
	signalList_t *			signals;

// [EN] mpGUIState: local cache to avoid systematic SetStateInt.
// [RU] mpGUIState: локальный кэш для избежания systematic SetStateInt.
	int						mpGUIState;							// local cache to avoid systematic SetStateInt

private:
// [EN] FixupLocalizedStrings: fix up localized strings.
// [RU] FixupLocalizedStrings: поправить локализированные строки.
	void					FixupLocalizedStrings();

// [EN] DoDormantTests: do dormant tests.
// [RU] DoDormantTests: проверить dormant-тесты.
	bool					DoDormantTests( void );				// dormant == on the active list, but out of PVS

	// physics
							// initialize the default physics
// [EN] InitDefaultPhysics: initialize the default physics with origin and axis.
// [RU] InitDefaultPhysics: инициализировать default physics с origin и axis.
	void					InitDefaultPhysics( const idVec3 &origin, const idMat3 &axis );
							// update visual position from the physics
// [EN] UpdateFromPhysics: update visual position from the physics.
// [RU] UpdateFromPhysics: обновить позицию от physics.
	void					UpdateFromPhysics( bool moveBack );

	// entity binding
// [EN] InitBind: initialize an entity binding.
// [RU] InitBind: инициализировать биндинг сущности.
	bool					InitBind( idEntity *master );		// initialize an entity binding
// [EN] FinishBind: finish an entity binding.
// [RU] FinishBind: закончить биндинг сущности.
	void					FinishBind( void );					// finish an entity binding
// [EN] RemoveBinds: delete any entities bound to this object.
// [RU] RemoveBinds: удалить любые сущности, привязанные к этому объекту.
	void					RemoveBinds( void );				// deletes any entities bound to this object
// [EN] QuitTeam: leave the current team.
// [RU] QuitTeam: opustiть текущую команду.
	void					QuitTeam( void );					// leave the current team

// [EN] UpdatePVSAreas: update PVS areas (no params, uses internal state).
// [RU] UpdatePVSAreas: обновить PVS-обласи (без параметров, использует внутреннее состояние).
	void					UpdatePVSAreas( void );

	// events
// [EN] Event_GetName: get the event name.
// [RU] Event_GetName: получить имя события.
	void					Event_GetName( void );
// [EN] Event_SetName: set the event name.
// [RU] Event_SetName: установить имя события.
	void					Event_SetName( const char *name );
// [EN] Event_FindTargets: find targets for this entity.
// [RU] Event_FindTargets: найти цели для этой сущности.
	void					Event_FindTargets( void );
// [EN] Event_ActivateTargets: activate targets with given activator.
// [RU] Event_ActivateTargets: активировать цели с given activator.
	void					Event_ActivateTargets( idEntity *activator );
// [EN] Event_NumTargets: get number of targets.
// [RU] Event_NumTargets: получить число целей.
	void					Event_NumTargets( void );
// [EN] Event_GetTarget: get target at given index.
// [RU] Event_GetTarget: получить цель по индексу.
	void					Event_GetTarget( float index );
// [EN] Event_RandomTarget: get random target, ignoring given entity.
// [RU] Event_RandomTarget: получить случайную цель, игнорируя given entity.
	void					Event_RandomTarget( const char *ignore );
// [EN] Event_Bind: bind this entity to a master.
// [RU] Event_Bind: привязать эту сущность к мастеру.
	void					Event_Bind( idEntity *master );
// [EN] Event_BindPosition: bind position to master.
// [RU] Event_BindPosition: привязать позицию к мастеру.
	void					Event_BindPosition( idEntity *master );
// [EN] Event_BindToJoint: bind to a joint.
// [RU] Event_BindToJoint: привязать к joint.
	void					Event_BindToJoint( idEntity *master, const char *jointname, float orientated );
// [EN] Event_Unbind: unbind from master.
// [RU] Event_Unbind: отвязать от master.
	void					Event_Unbind( void );
// [EN] Event_RemoveBinds: remove all binds.
// [RU] Event_RemoveBinds: удалить все биндинги.
	void					Event_RemoveBinds( void );
// [EN] Event_SpawnBind: spawn-time bind initialization.
// [RU] Event_SpawnBind: инициализация биндинга при спавне.
	void					Event_SpawnBind( void );
// [EN] Event_SetOwner: set the owner entity.
// [RU] Event_SetOwner: установить владельца сущности.
	void					Event_SetOwner( idEntity *owner );
// [EN] Event_SetModel: set the model name.
// [RU] Event_SetModel: установить имя модели.
	void					Event_SetModel( const char *modelname );
// [EN] Event_SetSkin: set the skin name.
// [RU] Event_SetSkin: установить имя скин.
	void					Event_SetSkin( const char *skinname );
// [EN] Event_GetShaderParm: get shader parameter.
// [RU] Event_GetShaderParm: получить параметр шейдера.
	void					Event_GetShaderParm( int parmnum );
// [EN] Event_SetShaderParm: set shader parameter.
// [RU] Event_SetShaderParm: установить параметр шейдера.
	void					Event_SetShaderParm( int parmnum, float value );
// [EN] Event_SetShaderParms: set shader parms (4 values).
// [RU] Event_SetShaderParms: установить 4 параметра шейдера.
	void					Event_SetShaderParms( float parm0, float parm1, float parm2, float parm3 );
// [EN] Event_SetColor: set color.
// [RU] Event_SetColor: установить цвет.
	void					Event_SetColor( float red, float green, float blue );
// [EN] Event_GetColor: get color.
// [RU] Event_GetColor: получить цвет.
	void					Event_GetColor( void );
// [EN] Event_IsHidden: check if hidden.
// [RU] Event_IsHidden: проверьте, скрыта ли сущность.
	void					Event_IsHidden( void );
// [EN] Event_Hide: hide the entity.
// [RU] Event_Hide: скрыть сущность.
	void					Event_Hide( void );
// [EN] Event_Show: show the entity.
// [RU] Event_Show: показать сущность.
	void					Event_Show( void );
// [EN] Event_CacheSoundShader: cache sound shader.
// [RU] Event_CacheSoundShader: кэшировать звук шейдера.
	void					Event_CacheSoundShader( const char *soundName );
// [EN] Event_StartSoundShader: start sound shader event.
// [RU] Event_StartSoundShader: запустить событие звука шейдера.
	void					Event_StartSoundShader( const char *soundName, int channel );
// [EN] Event_StopSound: stop sound event.
// [RU] Event_StopSound: остановить событие звука.
	void					Event_StopSound( int channel, int netSync );
// [EN] Event_StartSound: start sound event.
// [RU] Event_StartSound: начать событие звука.
	void					Event_StartSound( const char *soundName, int channel, int netSync );
// [EN] Event_FadeSound: fade sound over time.
// [RU] Event_FadeSound: затухание звука со временем.
	void					Event_FadeSound( int channel, float to, float over );
// [EN] Event_GetWorldOrigin: get world origin.
// [RU] Event_GetWorldOrigin: получить мировую-origin.
	void					Event_GetWorldOrigin( void );
// [EN] Event_SetWorldOrigin: set world origin.
// [RU] Event_SetWorldOrigin: установить мировую-origin.
	void					Event_SetWorldOrigin( idVec3 const &org );
// [EN] Event_GetOrigin: get origin.
// [RU] Event_GetOrigin: получить origin.
	void					Event_GetOrigin( void );
// [EN] Event_SetOrigin: set origin.
// [RU] Event_SetOrigin: установить origin.
	void					Event_SetOrigin( const idVec3 &org );
// [EN] Event_GetAngles: get angles.
// [RU] Event_GetAngles: получить углы.
	void					Event_GetAngles( void );
// [EN] Event_SetAngles: set angles.
// [RU] Event_SetAngles: установить углы.
	void					Event_SetAngles( const idAngles &ang );
// [EN] Event_SetLinearVelocity: set linear velocity.
// [RU] Event_SetLinearVelocity: установить линейную скорость.
	void					Event_SetLinearVelocity( const idVec3 &velocity );
// [EN] Event_GetLinearVelocity: get linear velocity.
// [RU] Event_GetLinearVelocity: получить линейную скорость.
	void					Event_GetLinearVelocity( void );
// [EN] Event_SetAngularVelocity: set angular velocity.
// [RU] Event_SetAngularVelocity: установить угловую скорость.
	void					Event_SetAngularVelocity( const idVec3 &velocity );
// [EN] Event_GetAngularVelocity: get angular velocity.
// [RU] Event_GetAngularVelocity: получить угловую скорость.
	void					Event_GetAngularVelocity( void );
// [EN] Event_SetSize: set size (mins/maxs).
// [RU] Event_SetSize: установить size (mins/maxs).
	void					Event_SetSize( const idVec3 &mins, const idVec3 &maxs );
// [EN] Event_GetSize: get size.
// [RU] Event_GetSize: получить size.
	void					Event_GetSize( void );
// [EN] Event_GetMins: get mins.
// [RU] Event_GetMins: получить mins.
	void					Event_GetMins( void );
// [EN] Event_GetMaxs: get maxs.
// [RU] Event_GetMaxs: получить maxs.
	void					Event_GetMaxs( void );
// [EN] Event_Touches: check if this entity touches given entity.
// [RU] Event_Touches: проверить, касается ли эта сущность given entity.
	void					Event_Touches( idEntity *ent );
// [EN] Event_SetGuiParm: set GUI parameter key/val.
// [RU] Event_SetGuiParm: установить параметр GUI key/val.
	void					Event_SetGuiParm( const char *key, const char *val );
// [EN] Event_SetGuiFloat: set GUI parameter as float.
// [RU] Event_SetGuiFloat: установить параметр GUI как float.
	void					Event_SetGuiFloat( const char *key, float f );
// [EN] Event_GetNextKey: get next key matching prefix.
// [RU] Event_GetNextKey: получить следующую key, matching prefix.
	void					Event_GetNextKey( const char *prefix, const char *lastMatch );
// [EN] Event_SetKey: set a key-value pair.
// [RU] Event_SetKey: установить пару key-value.
	void					Event_SetKey( const char *key, const char *value );
// [EN] Event_GetKey: get a key value.
// [RU] Event_GetKey: получить значение key.
	void					Event_GetKey( const char *key );
// [EN] Event_GetIntKey: get integer key value.
// [RU] Event_GetIntKey: получить integer значение key.
	void					Event_GetIntKey( const char *key );
// [EN] Event_GetFloatKey: get float key value.
// [RU] Event_GetFloatKey: получить float значение key.
	void					Event_GetFloatKey( const char *key );
// [EN] Event_GetVectorKey: get vector key value.
// [RU] Event_GetVectorKey: получить vector значение key.
	void					Event_GetVectorKey( const char *key );
// [EN] Event_GetEntityKey: get entity key value.
// [RU] Event_GetEntityKey: получить entity значение key.
	void					Event_GetEntityKey( const char *key );
// [EN] Event_RestorePosition: restore original position.
// [RU] Event_RestorePosition: восстановить оригинальную позицию.
	void					Event_RestorePosition( void );
// [EN] Event_UpdateCameraTarget: update camera target.
// [RU] Event_UpdateCameraTarget: обновить camera target.
	void					Event_UpdateCameraTarget( void );
// [EN] Event_DistanceTo: get distance to given entity.
// [RU] Event_DistanceTo: получить расстояние до given entity.
	void					Event_DistanceTo( idEntity *ent );
// [EN] Event_DistanceToPoint: get distance to given point.
// [RU] Event_DistanceToPoint: получить расстояние до given point.
	void					Event_DistanceToPoint( const idVec3 &point );
// [EN] Event_StartFx: start visual effect.
// [RU] Event_StartFx: начать визуальный эффект.
	void					Event_StartFx( const char *fx );
// [EN] Event_WaitFrame: wait for one frame.
// [RU] Event_WaitFrame: подождать один кадр.
	void					Event_WaitFrame( void );
// [EN] Event_Wait: wait for given time (in seconds).
// [RU] Event_Wait: подождать given time (в секундах).
	void					Event_Wait( float time );
// [EN] Event_HasFunction: check if script function exists.
// [RU] Event_HasFunction: проверить, существует ли скрипт-функция.
	void					Event_HasFunction( const char *name );
// [EN] Event_CallFunction: call a script function by name.
// [RU] Event_CallFunction: вызвать скрипт-функцию по имени.
	void					Event_CallFunction( const char *name );
// [EN] Event_SetNeverDormant: enable never-dormant flag.
// [RU] Event_SetNeverDormant: включить флаг never-dormant.
	void					Event_SetNeverDormant( int enable );
};

// [EN] Animated entity base class description.
// [RU] Базовый класс анимируемой сущности.
/*
===============================================================================

	Animated entity base class.

===============================================================================
*/

typedef struct damageEffect_s {
	jointHandle_t			jointNum;
	idVec3					localOrigin;
	idVec3					localNormal;
	int						time;
	const idDeclParticle*	type;
	struct damageEffect_s *	next;
} damageEffect_t;

class idAnimatedEntity : public idEntity {
public:
	CLASS_PROTOTYPE( idAnimatedEntity );

// [EN] idAnimatedEntity default constructor.
// [RU] idAnimatedEntity конструктор по умолчанию.
							idAnimatedEntity();
// [EN] idAnimatedEntity destructor.
// [RU] idAnimatedEntity деструктор.
							~idAnimatedEntity();

// [EN] Save: save animated entity.
// [RU] Save: сохранить анимируемую сущность.
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: restore animated entity.
// [RU] Restore: восстановить анимируемую сущность.
	void					Restore( idRestoreGame *savefile );

// [EN] ClientPredictionThink: client prediction think for animated entity.
// [RU] ClientPredictionThink: client prediction think для анимируемой сущности.
	virtual void			ClientPredictionThink( void );
// [EN] Think: think function for animated entity.
// [RU] Think: функция мысли для анимируемой сущности.
	virtual void			Think( void );

// [EN] UpdateAnimation: update animation state.
// [RU] UpdateAnimation: обновлять состояние анимации.
	void					UpdateAnimation( void );

	virtual idAnimator *	GetAnimator( void );
// [EN] SetModel: set model for animated entity.
// [RU] SetModel: установить модель для анимируемой сущности.
	virtual void			SetModel( const char *modelname );

// [EN] GetJointWorldTransform: get joint world transform.
// [RU] GetJointWorldTransform: получить мировую трансформацию jointа.
	bool					GetJointWorldTransform( jointHandle_t jointHandle, int currentTime, idVec3 &offset, idMat3 &axis );
// [EN] GetJointTransformForAnim: get joint transform for animation frame.
// [RU] GetJointTransformForAnim: получить трансформацию jointа для кадра анимации.
	bool					GetJointTransformForAnim( jointHandle_t jointHandle, int animNum, int currentTime, idVec3 &offset, idMat3 &axis ) const;

// [EN] GetDefaultSurfaceType: get default surface type.
// [RU] GetDefaultSurfaceType: получить тип поверхности по умолчанию.
	virtual int				GetDefaultSurfaceType( void ) const;
// [EN] AddDamageEffect: add damage effect (override).
// [RU] AddDamageEffect: добавить эффект повреждения (override).
	virtual void			AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName );
// [EN] AddLocalDamageEffect: add local damage effect.
// [RU] AddLocalDamageEffect: добавить локальный эффект повреждения.
	void					AddLocalDamageEffect( jointHandle_t jointNum, const idVec3 &localPoint, const idVec3 &localNormal, const idVec3 &localDir, const idDeclEntityDef *def, const idMaterial *collisionMaterial );
// [EN] UpdateDamageEffects: update damage effects list.
// [RU] UpdateDamageEffects: обновить список эффектов повреждения.
	void					UpdateDamageEffects( void );

// [EN] ClientReceiveEvent: client receive event for animated entity.
// [RU] ClientReceiveEvent: клиент получает событие для анимируемой сущности.
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

// [EN] EVENT_ADD_DAMAGE_EFFECT: first event after idEntity MAXEVENTS.
// [RU] EVENT_ADD_DAMAGE_EFFECT: первое событие после idEntity MAXEVENTS.
	enum {
		EVENT_ADD_DAMAGE_EFFECT = idEntity::EVENT_MAXEVENTS,
// [EN] EVENT_MAXEVENTS: maximum events (same idEntity value).
// [RU] EVENT_MAXEVENTS: максимальное число событий (то же значение idEntity).
		EVENT_MAXEVENTS
	};

protected:
// [EN] animator: the animator object used by this entity.
// [RU] animator: объект аниматора, используемый этой сущностью.
	idAnimator				animator;
// [EN] damageEffects: linked list of active damage effects.
// [RU] damageEffects: связанный список активных эффектов повреждения.
	damageEffect_t *		damageEffects;

private:
// [EN] Event_GetJointHandle: get joint handle by name.
// [RU] Event_GetJointHandle: получить handle jointа по имени.
	void					Event_GetJointHandle( const char *jointname );
// [EN] Event_ClearAllJoints: clear all joint handles.
// [RU] Event_ClearAllJoints: очистить все handle jointов.
	void 					Event_ClearAllJoints( void );
// [EN] Event_ClearJoint: clear a specific joint handle.
// [RU] Event_ClearJoint: очистить specific handle joint.
	void 					Event_ClearJoint( jointHandle_t jointnum );
// [EN] Event_SetJointPos: set joint position with transform type.
// [RU] Event_SetJointPos: установить позицию jointа с типом transform.
	void 					Event_SetJointPos( jointHandle_t jointnum, jointModTransform_t transform_type, const idVec3 &pos );
// [EN] Event_SetJointAngle: set joint angle with transform type.
// [RU] Event_SetJointAngle: установить угол jointа с типом transform.
	void 					Event_SetJointAngle( jointHandle_t jointnum, jointModTransform_t transform_type, const idAngles &angles );
// [EN] Event_GetJointPos: get joint position.
// [RU] Event_GetJointPos: получить позицию jointа.
	void 					Event_GetJointPos( jointHandle_t jointnum );
// [EN] Event_GetJointAngle: get joint angle.
// [RU] Event_GetJointAngle: получить угол jointа.
	void 					Event_GetJointAngle( jointHandle_t jointnum );
};

#endif /* !__GAME_ENTITY_H__ */
