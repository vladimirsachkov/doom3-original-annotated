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
[EN] File overview (Actor.h): idActor — shared base class for every animated
     character (player, monsters, NPCs). It adds skeletal head/body animation
     states, body damage groups and pain, eye/view/FOV vision checks, combat
     clip model and ragdoll, attachments, walk IK, script state machine and
     footstep/gib events. These systems directly affect combat, AI perception,
     hit locations, gore and how characters move and look in the 3D world.
[RU] Обзор файла (Actor.h): idActor — общий базовый класс всех анимированных
     персонажей (игрок, монстры, NPC). Добавляет состояния анимации скелета/головы,
     группы урона и боль, проверки зрения через глаза/взгляд/FOV, боевую модель
     столкновений и ragdoll, прикреплённые объекты, ходьбу с IK, скриптовый автомат
     состояний и события шагов/гибсов. Эти системы напрямую влияют на бой, восприятие
     ИИ, зоны попадания, расчленёнку, движение и вид персонажей в 3D-мире.
=============================================================================
*/
#ifndef __GAME_ACTOR_H__
#define __GAME_ACTOR_H__

/*
===============================================================================

	idActor

===============================================================================
*/

// [EN] Event: enable eye-focus animation/aiming for this actor (eyes track target). / [RU] Событие: включить фокус глаз/прицеливание для актёра (глаза следят за целью).
extern const idEventDef AI_EnableEyeFocus;
// [EN] Event: disable eye-focus animation/aiming to return eyes to normal motion. / [RU] Событие: выключить фокус глаз/прицеливание, вернув глазам обычное движение.
extern const idEventDef AI_DisableEyeFocus;
// [EN] Event: play a generic footstep (sound and/or footstep effects) for this actor. / [RU] Событие: сыграть общий шаг (звук/эффект шага) для актёра.
extern const idEventDef EV_Footstep;
// [EN] Event: play left-foot footstep event (alternating step sound/effect). / [RU] Событие: шаг левой ногой (чередующийся звук/эффект шага).
extern const idEventDef EV_FootstepLeft;
// [EN] Event: play right-foot footstep event (alternating step sound/effect). / [RU] Событие: шаг правой ногой (чередующийся звук/эффект шага).
extern const idEventDef EV_FootstepRight;
// [EN] Event: enable walk IK so legs adapt to floor steps while walking. / [RU] Событие: включить IK ходьбы, чтобы ноги подстраивались под ступени пола.
extern const idEventDef EV_EnableWalkIK;
// [EN] Event: disable walk IK (legs use plain animation). / [RU] Событие: выключить IK ходьбы (ноги используют обычную анимацию).
extern const idEventDef EV_DisableWalkIK;
// [EN] Event: enable leg IK for specified leg/channel; affects foot placement. / [RU] Событие: включить IK ноги для указанной ноги/канала; влияет на постановку стопы.
extern const idEventDef EV_EnableLegIK;
// [EN] Event: disable leg IK for specified leg/channel. / [RU] Событие: выключить IK ноги для указанной ноги/канала.
extern const idEventDef EV_DisableLegIK;
// [EN] Event: set animation prefix (e.g. weapon/class-specific anims); changes which animation names are played. / [RU] Событие: задать префикс анимаций (например, оружия/класса); меняет имена проигрываемых анимаций.
extern const idEventDef AI_SetAnimPrefix;
// [EN] Event: script request to play a one-shot animation on a channel by name. / [RU] Событие: запрос скрипта проиграть разовую анимацию на канале по имени.
extern const idEventDef AI_PlayAnim;
// [EN] Event: script request to play a looping/cycling animation on a channel. / [RU] Событие: запрос скрипта проиграть зацикленную анимацию на канале.
extern const idEventDef AI_PlayCycle;
// [EN] Event: script callback fired when an animation finishes (AI_AnimDone). / [RU] Событие: колбэк скрипта по завершении анимации (AI_AnimDone).
extern const idEventDef AI_AnimDone;
// [EN] Event: set animation blend frame count for transitions on a channel. / [RU] Событие: задать число кадров смешивания анимаций при переходах на канале.
extern const idEventDef AI_SetBlendFrames;
// [EN] Event: return current animation blend frame count for a channel to script. / [RU] Событие: вернуть текущее число кадров смешивания анимаций канала в скрипт.
extern const idEventDef AI_GetBlendFrames;

// [EN] Forward declaration: particle declaration type used by some actor effects. / [RU] Предварительное объявление: тип описания частиц для эффектов актёров.
class idDeclParticle;

/*
====================
idAnimState
[EN] Per-channel animation state for one actor: current state name, idle/cycling
     flag, blend frame counts, owning thread callback and enable/disable flag.
     Controls head/torso/legs animations (walk, attack, pain, idle, death) that
     determine how a character looks and when scripted animation events finish.
[RU] Состояние анимации одного канала актёра: имя состояния, признак idle/цикла,
     число кадров смешивания, поток-владелец и флаг включения. Управляет анимациями
     головы/торса/ног (ходьба, атака, боль, idle, смерть), определяя вид персонажа и
     момент завершения скриптовых анимационных событий.
====================
*/
class idAnimState {
public:
	// [EN] True when the current animation is the idle/looping animation rather than a one-shot action. / [RU] true, когда текущая анимация — idle/цикл, а не разовое действие.
	bool					idleAnim;
	// [EN] Name of the current animation state (e.g. "walk", "attack", "pain"); matched by scripts and GetAnimState. / [RU] Имя текущего состояния анимации (например, "walk", "attack", "pain"); используется скриптами и GetAnimState.
	idStr					state;
	// [EN] Number of frames used to blend into the current animation (smooth transition). / [RU] Число кадров смешивания при входе в текущую анимацию (плавный переход).
	int						animBlendFrames;
	// [EN] Blend frames used by the previous transition; lets override animations blend from the last transition time. / [RU] Кадры смешивания предыдущего перехода; позволяет override-анимациям смешиваться от времени прошлого перехода.
	int						lastAnimBlendFrames;		// allows override anims to blend based on the last transition time

public:
	// [EN] Constructor: initializes empty animation state (no owner/animator/thread, channel 0, idle false, disabled false). / [RU] Конструктор: создаёт пустое состояние анимации (нет владельца/аниматора/потока, канал 0, idle false, disabled false).
							idAnimState();
	// [EN] Destructor: releases thread/state resources owned by this anim state. / [RU] Деструктор: освобождает ресурсы потока/состояния анимации.
							~idAnimState();

	// [EN] Save: writes animation state name/idle/blend flags and thread state into savegame so animations resume after loading. / [RU] Save: сохраняет имя состояния/idle/смешивание и состояние потока в сохранение, чтобы анимации продолжились после загрузки. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores animation state and its thread callback from a savegame. / [RU] Restore: восстанавливает состояние анимации и её поток-колбэк из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	/* [EN] Init: binds this state to an actor owner, its animator and animation channel number. [RU] Init: привязывает состояние к актёру-владельцу, его аниматору и номеру канала анимации. @param owner [EN] Owning actor / [RU] Актёр-владелец @param _animator [EN] Actor's animator / [RU] Аниматор актёра @param animchannel [EN] Channel index / [RU] Индекс канала */
	void					Init( idActor *owner, idAnimator *_animator, int animchannel );
	// [EN] Shutdown: clears owner/animator/thread links and resets animation state when actor is destroyed/reloaded. / [RU] Shutdown: очищает связи с владельцем/аниматором/потоком и сбрасывает состояние анимации при удалении/перезагрузке актёра.
	void					Shutdown( void );
	/* [EN] SetState: changes current animation state name and blend frames; may trigger state transition animations/scripts. [RU] SetState: меняет имя состояния анимации и кадры смешивания; может запускать переходные анимации/скрипты. @param name [EN] New state name / [RU] Новое имя состояния @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					SetState( const char *name, int blendFrames );
	/* [EN] StopAnim: fades out/stops current animation over frames; returns channel to idle or empty. [RU] StopAnim: плавно останавливает текущую анимацию за указанные кадры; возвращает канал в idle/пусто. @param frames [EN] Blend frames for stop / [RU] Кадры остановки */
	void					StopAnim( int frames );
	/* [EN] PlayAnim: plays a one-shot animation by index on this channel; determines visible action/attack/gesture. [RU] PlayAnim: проигрывает разовую анимацию по индексу на канале; определяет видимое действие/атаку/жест. @param anim [EN] Animation index / [RU] Индекс анимации */
	void					PlayAnim( int anim );
	/* [EN] CycleAnim: plays a looping animation by index on this channel; used for idle/walk cycles. [RU] CycleAnim: проигрывает зацикленную анимацию по индексу на канале; для idle/ходьбы. @param anim [EN] Animation index / [RU] Индекс анимации */
	void					CycleAnim( int anim );
	// [EN] BecomeIdle: switches state to idle and clears one-shot animation flags; actor stops attack/action animation. / [RU] BecomeIdle: переводит состояние в idle и сбрасывает флаги разовой анимации; актёр прекращает анимацию действия/атаки.
	void					BecomeIdle( void );
	// [EN] UpdateState: per-frame update of animation state (checks completion/loops/thread callbacks); returns true if state changed. / [RU] UpdateState: покадровое обновление состояния анимации (завершение/цикл/колбэк потока); true если состояние изменилось. / @return [EN] True if animation state changed / [RU] true если состояние изменилось
	bool					UpdateState( void );
	// [EN] Disabled: returns true if animation on this channel is disabled (override/script control off). / [RU] Disabled: true, если анимация канала отключена (override/скриптовое управление). / @return [EN] True if disabled / [RU] true если отключено
	bool					Disabled( void ) const;
	/* [EN] Enable: re-enables animation updates on this channel with blend frames; restores visible animation. [RU] Enable: снова включает обновление анимации канала с кадрами смешивания; возвращает видимую анимацию. @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					Enable( int blendFrames );
	// [EN] Disable: disables animation updates on this channel (e.g. while overridden by another model/system). / [RU] Disable: отключает обновление анимации канала (например, при перекрытии другой моделью/системой).
	void					Disable( void );
	/* [EN] AnimDone: returns true when current animation has finished (within blendFrames tolerance); used by scripts/AI to chain actions. [RU] AnimDone: true, когда текущая анимация завершилась (с допуском blendFrames); скрипты/ИИ переходят к следующему действию. @param blendFrames [EN] Blend tolerance / [RU] Допуск смешивания @return [EN] True if finished / [RU] true если завершена */
	bool					AnimDone( int blendFrames ) const;
	// [EN] IsIdle: returns true if this channel is in idle/looping state with no active action. / [RU] IsIdle: true, если канал в idle/цикле без активного действия. / @return [EN] True if idle / [RU] true если idle
	bool					IsIdle( void ) const;
	// [EN] GetAnimFlags: returns animation flags of current animation (e.g. loop, attack, pain flags) for AI/scripts. / [RU] GetAnimFlags: возвращает флаги текущей анимации (цикл, атака, боль и т.п.) для ИИ/скриптов. / @return [EN] Animation flags / [RU] Флаги анимации
	animFlags_t				GetAnimFlags( void ) const;

private:
	// [EN] Owning idActor whose model/animation is controlled; not owned by this state. / [RU] Актёр-владелец, чьей моделью/анимацией управляет состояние; не принадлежит состоянию.
	idActor *				self;
	// [EN] Animator of the owning actor's model; performs actual animation playback on channels. / [RU] Аниматор модели актёра-владельца; выполняет реальное воспроизведение анимаций по каналам.
	idAnimator *			animator;
	// [EN] Thread waiting for this animation to finish (AnimDone callback); NULL if no script waits. / [RU] Поток, ожидающий завершения анимации (колбэк AnimDone); NULL если скрипт не ждёт.
	idThread *				thread;
	// [EN] Animation channel number controlled by this state (head/torso/legs); identifies which body part animates. / [RU] Номер канала анимации (голова/торс/ноги); определяет, какая часть тела анимируется.
	int						channel;
	// [EN] True when animation updates on this channel are disabled (frozen/overridden state). / [RU] true, когда обновление анимации канала отключено (заморожено/перекрыто).
	bool					disabled;
};

/* [EN] idAttachInfo: one attached entity (weapon/accessory/effect) with the animation channel/joint it follows; attachments affect visible gear on characters. [RU] idAttachInfo: одна прикреплённая сущность (оружие/аксессуар/эффект) с каналом/суставом, за которым она следует; влияет на видимое снаряжение персонажа. */
class idAttachInfo {
public:
	// [EN] Weak-safe pointer to attached entity; NULL if removed/destroyed. / [RU] Безопасный указатель на прикреплённую сущность; NULL при удалении/уничтожении.
	idEntityPtr<idEntity>	ent;
	// [EN] Animation channel/joint index where the attachment is bound. / [RU] Индекс канала анимации/сустава для привязки.
	int						channel;
};

/* [EN] copyJoints_t: descriptor for copying transform from one joint (body) to another joint (head) using jointModTransform_t mod; keeps head/eyes aligned with body pose. [RU] copyJoints_t: описание копирования трансформации с сустава тела на сустав головы с режимом mod; выравнивает голову/глаза по позе тела. */
typedef struct {
	// [EN] Joint modification mode (local/world override) used when copying transform. / [RU] Режим модификации сустава (local/world override) при копировании.
	jointModTransform_t		mod;
	// [EN] Source joint handle on the body model. / [RU] Хэндл исходного сустава на модели тела.
	jointHandle_t			from;
	// [EN] Destination joint handle on the head model. / [RU] Хэндл целевого сустава на модели головы.
	jointHandle_t			to;
} copyJoints_t;

/*
====================
idActor
[EN] Base class for playable/animated characters inheriting gibbable articulated
     figure entity: shared team/rank/enemy tracking, animation states (head/torso/
     legs), damage groups/pain, vision (eyes/FOV/line of sight), combat clip model
     and ragdoll, attachments, walk IK, script state machine and gibs. Drives how
     the player and monsters perceive, move, fight, take damage and die.
[RU] Базовый класс управляемых/анимированных персонажей, наследник gibbable AF-
     сущности: общие команда/ранг/учёт врагов, состояния анимации (голова/торс/ноги),
     группы урона/боль, зрение (глаза/FOV/линия видимости), боевая модель и ragdoll,
     прикреплённые объекты, IK ходьбы, скриптовый автомат состояний и гибсы. Определяет,
     как игрок и монстры видят, двигаются, сражаются, получают урон и умирают.
====================
*/
class idActor : public idAFEntity_Gibbable {
public:
	// [EN] Registers idActor in the Doom 3 class/event system for players/monsters inheritance and spawning. / [RU] Регистрирует idActor в системе классов/событий Doom 3 для наследования игроком/монстрами и спавна.
	CLASS_PROTOTYPE( idActor );

	// [EN] Team ID of this actor; attacks/friendly fire/AI target selection can use teams to decide allies vs enemies. / [RU] ID команды актёра; атаки/дружественный огонь/выбор цели ИИ учитывают команды для союзников и врагов.
	int						team;
	// [EN] Rank/power level: monsters don't fight back if the attacker's rank is higher; controls AI courage/targeting hierarchy. / [RU] Ранг/уровень силы: монстры не дают сдачи, если ранг атакующего выше; управляет смелостью/иерархией целей ИИ.
	int						rank;				// monsters don't fight back if the attacker's rank is higher
	// [EN] View orientation matrix of the actor (where eyes/body look); used for aiming, FOV checks, AI vision and camera. / [RU] Матрица ориентации взгляда актёра (куда смотрят глаза/тело); для прицеливания, проверок FOV, зрения ИИ и камеры.
	idMat3					viewAxis;			// view axis of the actor

	// [EN] Link node in the enemy's list of actors targeting it; lets AI quickly iterate attackers/enemies. / [RU] Узел связи в списке врагов, нацеленных на актёра; ИИ быстро перебирает атакующих/врагов.
	idLinkList<idActor>		enemyNode;			// node linked into an entity's enemy list for quick lookups of who is attacking him
	// [EN] List of other actors that have targeted this actor (enemy list head); used for quick enemy lookups/AI awareness. / [RU] Список других актёров, выбравших этого целью (голова списка врагов); быстрый поиск врагов/осведомлённость ИИ.
	idLinkList<idActor>		enemyList;			// list of characters that have targeted the player as their enemy

public:
	// [EN] Constructor: initializes actor fields (team/rank, view axis, enemy lists, IK/animation states, pain/damage data) before Spawn. / [RU] Конструктор: инициализирует поля актёра (команда/ранг, ось взгляда, списки врагов, IK/анимации, боль/урон) до Spawn.
							idActor( void );
	// [EN] Destructor: shuts down threads/IK/animation states and frees actor-owned resources (head/attachments). / [RU] Деструктор: завершает потоки/IK/анимации и освобождает ресурсы актёра (голову/прикреплённые объекты).
	virtual					~idActor( void );

	// [EN] Spawn: reads actor spawnArgs (team, rank, health/damage groups, head, vision/FOV, sounds/anims) and initializes body/head/animations/script for a map character. / [RU] Spawn: читает spawnArgs актёра (команда, ранг, здоровье/группы урона, голова, зрение/FOV, звуки/анимации) и настраивает тело/голову/анимации/скрипт для персонажа карты.
	void					Spawn( void );
	// [EN] Restart: reinitializes actor script/animation state when the map/script restarts; affects scripted character behavior. / [RU] Restart: переинициализирует скрипт/анимации актёра при перезапуске карты/скрипта; влияет на скриптовое поведение персонажа.
	virtual void			Restart( void );

	// [EN] Save: serializes actor team/rank/viewAxis, enemy lists, animation states, IK, head/attachments, pain/script state into savegame. / [RU] Save: сохраняет команду/ранг/оси, списки врагов, состояния анимации, IK, голову/прикреплённые объекты, боль/скрипт в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores actor state and its animation/script/head/IK links from a savegame. / [RU] Restore: восстанавливает состояние актёра и связи анимаций/скрипта/головы/IK из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Hide: makes actor invisible and stops rendering/shadow effects (e.g. teleport/scripted disappearance). / [RU] Hide: скрывает актёра и отключает рендер/тени (телепорт/скрытие скриптом).
	virtual void			Hide( void );
	// [EN] Show: makes hidden actor visible again and restores its rendering. / [RU] Show: снова показывает скрытого актёра и возвращает рендер.
	virtual void			Show( void );
	// [EN] GetDefaultSurfaceType: returns default surface material type for body hit effects (flesh/metal/etc.); affects impact particles/decals. / [RU] GetDefaultSurfaceType: возвращает тип поверхности тела по умолчанию для эффектов попадания (плоть/металл); влияет на частицы/декали.
	virtual int				GetDefaultSurfaceType( void ) const;
	/* [EN] ProjectOverlay: projects a damage overlay material (blood/soot) at origin/direction/size on the actor's model; visual battle damage. [RU] ProjectOverlay: наносит overlay-материал (кровь/копоть) в точке/направлении/размере на модель актёра; визуальные повреждения. @param origin [EN] World point / [RU] Мировая точка @param dir [EN] Direction / [RU] Направление @param size [EN] Size / [RU] Размер @param material [EN] Overlay material name / [RU] Имя материала */
	virtual void			ProjectOverlay( const idVec3 &origin, const idVec3 &dir, float size, const char *material );

	// [EN] LoadAF: loads the articulated figure (.af) physics/skeleton for ragdoll; returns false if unavailable (actor uses default physics). / [RU] LoadAF: загружает сочленённую фигуру (.af) для ragdoll; false если нет (используется обычная физика). / @return [EN] True if AF loaded / [RU] true если AF загружен
	virtual bool			LoadAF( void );
	// [EN] SetupBody: initializes body clip models, physics bounds and combat collision from actor model/settings. / [RU] SetupBody: инициализирует клип-модели тела, физические границы и боевые коллизии по модели/настройкам.
	void					SetupBody( void );

	// [EN] CheckBlink: randomly triggers eye blink animation on the head when due; makes characters look alive and updates eye anim state. / [RU] CheckBlink: случайно запускает анимацию моргания головы по таймеру; оживляет персонажей и обновляет анимацию глаз.
	void					CheckBlink( void );

	/* [EN] GetPhysicsToVisualTransform: computes origin/axis transform from physics position to visual model position (modelOffset); keeps visible mesh aligned with physical body. [RU] GetPhysicsToVisualTransform: вычисляет origin/axis от физики к визуальной модели (modelOffset); выравнивает меш с физическим телом. @param origin [EN] Output model offset / [RU] Выходное смещение модели @param axis [EN] Output axis / [RU] Выходная ось @return [EN] True if custom transform applies / [RU] true если используется */
	virtual bool			GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis );
	/* [EN] GetPhysicsToSoundTransform: computes where sounds originate relative to physics origin (e.g. mouth/head offset); affects 3D audio of actor. [RU] GetPhysicsToSoundTransform: вычисляет точку источника звуков относительно физики (смещение рта/головы); влияет на 3D-звук актёра. @param origin [EN] Output sound offset / [RU] Выходное смещение звука @param axis [EN] Output sound axis / [RU] Выходная ось @return [EN] True if transform applies / [RU] true если применимо */
	virtual bool			GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis );

							// script state management
	// [EN] ShutdownThreads: stops/kills all script threads owned by this actor (state/anim threads); stops scripted AI actions on death/removal. / [RU] ShutdownThreads: останавливает/убивает все потоки скриптов актёра (состояние/анимации); останавливает скриптовые действия ИИ при смерти/удалении.
	void					ShutdownThreads( void );
	// [EN] ShouldConstructScriptObjectAtSpawn: returns true if actor should build its script object during spawn; controls whether map scripts/AI run. / [RU] ShouldConstructScriptObjectAtSpawn: true, если актёр должен создать скриптовый объект при спавне; определяет, запускаются ли скрипты карты/ИИ. / @return [EN] True to construct script object / [RU] true для создания скриптового объекта
	virtual bool			ShouldConstructScriptObjectAtSpawn( void ) const;
	// [EN] ConstructScriptObject: creates the script object and thread that run the actor's script/AI state machine; returns thread pointer. / [RU] ConstructScriptObject: создаёт скриптовый объект и поток для скрипта/автомата состояний ИИ актёра; возвращает поток. / @return [EN] Script thread / [RU] Поток скрипта
	virtual idThread *		ConstructScriptObject( void );
	// [EN] UpdateScript: per-frame script state update: evaluates current/ideal state and switches state when needed; drives AI/character behavior scripts. / [RU] UpdateScript: покадровое обновление скриптового состояния: проверяет текущее/идеальное состояние и переключает при необходимости; двигает скрипты поведения ИИ/персонажа.
	void					UpdateScript( void );
	/* [EN] GetScriptFunction: finds a script function by name in actor's script object/state namespace; NULL if missing. [RU] GetScriptFunction: ищет функцию скрипта по имени в объекте/пространстве состояний актёра; NULL если нет. @param funcname [EN] Function name / [RU] Имя функции @return [EN] Function pointer or NULL / [RU] Указатель функции или NULL */
	const function_t		*GetScriptFunction( const char *funcname );
	/* [EN] SetState(function): switches actor to a new script state function; runs state enter/exit logic that controls AI/character actions. [RU] SetState(function): переключает актёра на новую функцию скриптового состояния; запускает логику входа/выхода, управляющую действиями ИИ/персонажа. @param newState [EN] New state function / [RU] Новая функция состояния */
	void					SetState( const function_t *newState );
	/* [EN] SetState(statename): resolves state name to script function and switches state; scripts/AI use it to change behavior (idle, attack, pain, etc.). [RU] SetState(statename): находит функцию состояния по имени и переключает состояние; скрипты/ИИ меняют поведение (idle, атака, боль и т.п.). @param statename [EN] State function name / [RU] Имя функции состояния */
	void					SetState( const char *statename );

							// vision testing
	/* [EN] SetEyeHeight: sets eye height above origin used for vision/aiming; changes from which point the actor sees and shoots. [RU] SetEyeHeight: задаёт высоту глаз над origin для зрения/прицела; меняет точку, из которой актёр видит и стреляет. @param height [EN] Eye height in units / [RU] Высота глаз в юнитах */
	void					SetEyeHeight( float height );
	// [EN] EyeHeight: returns current eye height above actor origin; used by vision/aim calculations. / [RU] EyeHeight: возвращает текущую высоту глаз над origin; используется зрением/прицелом. / @return [EN] Eye height / [RU] Высота глаз
	float					EyeHeight( void ) const;
	// [EN] EyeOffset: returns 3D offset from physics origin to eyes (including model offset); aim/camera origin. / [RU] EyeOffset: возвращает 3D-смещение от физического origin до глаз (с учётом модели); начало прицела/камеры. / @return [EN] Eye offset vector / [RU] Вектор смещения глаз
	idVec3					EyeOffset( void ) const;
	// [EN] GetEyePosition: returns world-space position of the eyes; used for line-of-sight, aiming and AI perception. / [RU] GetEyePosition: возвращает мировую позицию глаз; для линии видимости, прицела и восприятия ИИ. / @return [EN] World eye position / [RU] Мировая позиция глаз
	idVec3					GetEyePosition( void ) const;
	/* [EN] GetViewPos: returns camera/view position and axis for rendering/player view; actor's perspective for camera or weapon aim. [RU] GetViewPos: возвращает позицию и ось камеры/взгляда для рендера/вида игрока; перспектива актёра для камеры или прицела оружия. @param origin [EN] Output view origin / [RU] Выходная позиция взгляда @param axis [EN] Output view axis / [RU] Выходная ось взгляда */
	virtual void			GetViewPos( idVec3 &origin, idMat3 &axis ) const;
	/* [EN] SetFOV: sets actor field-of-view in degrees and updates fovDot cosine; controls vision cone for AI/Perception. [RU] SetFOV: задаёт угол обзора актёра в градусах и обновляет косинус fovDot; управляет конусом зрения ИИ. @param fov [EN] Field of view degrees / [RU] Угол обзора в градусах */
	void					SetFOV( float fov );
	/* [EN] CheckFOV: returns true if position lies inside actor's view cone (based on fovDot); AI uses it to decide what it sees. [RU] CheckFOV: true, если позиция внутри конуса обзора актёра (по fovDot); ИИ решает, что видит. @param pos [EN] World point / [RU] Мировая точка @return [EN] True if inside FOV / [RU] true если внутри FOV */
	bool					CheckFOV( const idVec3 &pos ) const;
	/* [EN] CanSee: returns true if entity is visible to actor, optionally requiring FOV cone and line-of-sight trace; drives AI detection/alert. [RU] CanSee: true, если сущность видна актёру, с необязательной проверкой конуса FOV и линии видимости; определяет обнаружение ИИ. @param ent [EN] Target entity / [RU] Целевая сущность @param useFOV [EN] Require FOV check / [RU] Проверять FOV @return [EN] True if visible / [RU] true если видно */
	bool					CanSee( idEntity *ent, bool useFOV ) const;
	/* [EN] PointVisible: returns true if world point is visible from actor's eyes (line of sight trace); used for aiming/AI visibility. [RU] PointVisible: true, если мировая точка видна с глаз актёра (трассировка видимости); прицел/видимость ИИ. @param point [EN] World point / [RU] Мировая точка @return [EN] True if visible / [RU] true если видно */
	bool					PointVisible( const idVec3 &point ) const;
	/* [EN] GetAIAimTargets: returns head and chest positions of actor for AI aiming/attacks (e.g. where monsters shoot); changes hit target points. [RU] GetAIAimTargets: возвращает позиции головы и груди актёра для прицеливания/атак ИИ (куда стреляют монстры); задаёт точки попадания. @param lastSightPos [EN] Last seen position / [RU] Последняя видимая позиция @param headPos [EN] Output head target / [RU] Выходная цель головы @param chestPos [EN] Output chest target / [RU] Выходная цель груди */
	virtual void			GetAIAimTargets( const idVec3 &lastSightPos, idVec3 &headPos, idVec3 &chestPos );

							// damage
	// [EN] SetupDamageGroups: parses damage groups/scales from spawnArgs (e.g. head, torso, legs); determines how much damage each body part takes. / [RU] SetupDamageGroups: разбирает группы/множители урона из spawnArgs (голова, торс, ноги); определяет, сколько урона получает каждая часть тела.
	void					SetupDamageGroups( void );
	/* [EN] Damage: applies damage from inflictor/attacker/damageDef at hit location, scaled by damageScale and damage group; reduces health, triggers pain/death/gibs/AI reaction. Core combat damage entry for characters. [RU] Damage: наносит урон от inflictor/attacker/damageDef в точке попадания с учётом damageScale и группы урона; уменьшает здоровье, запускает боль/смерть/гибсы/реакцию ИИ. Основная точка получения урона персонажами. @param inflictor [EN] Damage source (bullet/explosion) / [RU] Источник урона @param attacker [EN] Attacker / [RU] Атакующий @param dir [EN] Hit direction / [RU] Направление удара @param damageDefName [EN] Damage definition / [RU] Описание урона @param damageScale [EN] Damage multiplier / [RU] Множитель урона @param location [EN] Hit body location / [RU] Место попадания */
	virtual	void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName, const float damageScale, const int location );
	/* [EN] GetDamageForLocation: scales incoming damage according to body location/group (headshots etc.); returns actual damage applied. [RU] GetDamageForLocation: масштабирует входящий урон по части тела/группе (хедшоты и т.п.); возвращает фактический урон. @param damage [EN] Incoming damage / [RU] Входящий урон @param location [EN] Hit location / [RU] Место попадания @return [EN] Scaled damage / [RU] Масштабированный урон */
	int						GetDamageForLocation( int damage, int location );
	/* [EN] GetDamageGroup: returns name of the damage group for a hit location (e.g. "head", "legs"); used for damage effects/sounds. [RU] GetDamageGroup: возвращает имя группы урона для места попадания (например, "head", "legs"); для эффектов/звуков урона. @param location [EN] Hit location / [RU] Место попадания @return [EN] Group name / [RU] Имя группы */
	const char *			GetDamageGroup( int location );
	// [EN] ClearPain: resets pain animation/debounce state so actor can play pain again; affects combat reactions after damage. / [RU] ClearPain: сбрасывает состояние анимации боли/debounce, чтобы актёр мог снова реагировать на урон; влияет на боевую реакцию.
	void					ClearPain( void );
	/* [EN] Pain: handles non-fatal damage reaction: decides if/when pain animation/sound plays, returns true if pain interrupted current action; affects AI/combat pacing. [RU] Pain: обрабатывает реакцию на несмертельный урон: решает, когда играть анимацию/звук боли, true если боль прервала действие; влияет на темп боя/ИИ. @param inflictor [EN] Damage source / [RU] Источник @param attacker [EN] Attacker / [RU] Атакующий @param damage [EN] Damage amount / [RU] Урон @param dir [EN] Direction / [RU] Направление @param location [EN] Hit location / [RU] Место @return [EN] True if pain reaction played / [RU] true если реакция боли была */
	virtual bool			Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

							// model/combat model/ragdoll
	// [EN] SetCombatModel: creates/sets simplified combat clip model used for melee/bullet hit detection against actor; affects hitboxes. / [RU] SetCombatModel: создаёт/задаёт упрощённую боевую клип-модель для проверки попаданий по актёру; влияет на хитбоксы.
	void					SetCombatModel( void );
	// [EN] GetCombatModel: returns pointer to actor's combat clip model; hit detection uses it. / [RU] GetCombatModel: возвращает указатель на боевую клип-модель актёра; используется проверкой попаданий. / @return [EN] Combat clip model pointer / [RU] Указатель боевой клип-модели
	idClipModel *			GetCombatModel( void ) const;
	// [EN] LinkCombat: links combat clip model into physics/world so attacks/explosions can hit the actor; enables damage collision. / [RU] LinkCombat: добавляет боевую клип-модель в физику/мир, чтобы атаки/взрывы могли попасть по актёру; включает коллизию урона.
	virtual void			LinkCombat( void );
	// [EN] UnlinkCombat: removes combat clip model from physics/world (hidden/dead/teleported actor no longer targetable); disables hit detection. / [RU] UnlinkCombat: убирает боевую клип-модель из физики/мира (скрытый/мёртвый/телепортированный актёр перестаёт быть целью); отключает попадания.
	virtual void			UnlinkCombat( void );
	// [EN] StartRagdoll: starts articulated-figure ragdoll physics on death/blast; makes body go limp and tumble realistically. / [RU] StartRagdoll: запускает ragdoll-физику сочленённой фигуры при смерти/взрыве; тело обмякает и реалистично падает.
	bool					StartRagdoll( void );
	// [EN] StopRagdoll: stops ragdoll physics and returns actor to normal animation/physics control. / [RU] StopRagdoll: останавливает ragdoll-физику и возвращает актёра к обычной анимации/физике.
	void					StopRagdoll( void );
	// [EN] UpdateAnimationControllers: updates IK/ragdoll/controller constraints for the actor model each frame; returns true if controllers updated. / [RU] UpdateAnimationControllers: обновляет IK/ragdoll/ограничители модели актёра каждый кадр; true если контроллеры обновлены. / @return [EN] True if updated / [RU] true если обновлены
	virtual bool			UpdateAnimationControllers( void );

							// delta view angles to allow movers to rotate the view of the actor
	// [EN] GetDeltaViewAngles: returns additional angles applied to actor's view (from movers/vehicles rotating); affects aiming/camera direction. / [RU] GetDeltaViewAngles: возвращает дополнительные углы обзора актёра (от движимых объектов/техники); влияют на прицел/камеру. / @return [EN] Delta view angles / [RU] Дополнительные углы обзора
	const idAngles &		GetDeltaViewAngles( void ) const;
	/* [EN] SetDeltaViewAngles: sets extra view-angle offset for actor (mover rotation compensation); changes effective view/aim direction. [RU] SetDeltaViewAngles: задаёт дополнительное смещение углов обзора (компенсация поворота движимого объекта); меняет реальное направление взгляда/прицела. @param delta [EN] Delta angles / [RU] Дополнительные углы */
	void					SetDeltaViewAngles( const idAngles &delta );

	// [EN] HasEnemies: returns true if any actors currently target this actor as enemy; used by AI/scripts/combat state. / [RU] HasEnemies: true, если какие-то актёры сейчас видят в нём врага; используется ИИ/скриптами/боем. / @return [EN] True if enemy list non-empty / [RU] true если список врагов не пуст
	bool					HasEnemies( void ) const;
	/* [EN] ClosestEnemyToPoint: returns the enemy of this actor closest to world point pos; AI uses to pick immediate threat/attack target. [RU] ClosestEnemyToPoint: возвращает врага актёра, ближайшего к мировой точке pos; ИИ выбирает ближайшую угрозу/цель атаки. @param pos [EN] Reference point / [RU] Опорная точка @return [EN] Closest enemy or NULL / [RU] Ближайший враг или NULL */
	idActor *				ClosestEnemyToPoint( const idVec3 &pos );
	// [EN] EnemyWithMostHealth: returns enemy with highest current health; AI uses for target selection/finishing decisions. / [RU] EnemyWithMostHealth: возвращает врага с наибольшим здоровьем; ИИ выбирает цель/добивание. / @return [EN] Enemy actor or NULL / [RU] Враг или NULL
	idActor *				EnemyWithMostHealth();

	// [EN] OnLadder: returns true if actor is currently on a ladder (AI/player movement logic); affects climbing/movement state. / [RU] OnLadder: true, если актёр сейчас на лестнице (логика движения ИИ/игрока); влияет на лазание. / @return [EN] True if on ladder / [RU] true если на лестнице
	virtual bool			OnLadder( void ) const;

	/* [EN] GetAASLocation: computes actor's AAS area/location position for navigation (using bounds/eye); AI pathfinding starts from this location. [RU] GetAASLocation: вычисляет позицию/область AAS актёра для навигации; с неё ИИ строит путь. @param aas [EN] AAS instance / [RU] Экземпляр AAS @param pos [EN] Output location / [RU] Выходная позиция @param areaNum [EN] Output area / [RU] Выходная область */
	virtual void			GetAASLocation( idAAS *aas, idVec3 &pos, int &areaNum ) const;

	/* [EN] Attach: attaches entity ent to this actor's animation channel (weapon/accessory/effect) and records it in attachments for cleanup/updates. [RU] Attach: прикрепляет сущность ent к каналу анимации актёра (оружие/аксессуар/эффект) и записывает в attachments для обновления/очистки. @param ent [EN] Entity to attach / [RU] Прикрепляемая сущность */
	void					Attach( idEntity *ent );

	/* [EN] Teleport: moves actor to origin/angles, optionally relative to destination entity, updating physics and unloading/reloading combat/ragdoll state; moves player/monster between places. [RU] Teleport: перемещает актёра в origin/углы, при необходимости относительно destination, обновляя физику и боевую модель/ragdoll; перенос игрока/монстра. @param origin [EN] Target origin / [RU] Целевой origin @param angles [EN] Target angles / [RU] Целевые углы @param destination [EN] Optional destination entity / [RU] Необязательная сущность-назначение */
	virtual void			Teleport( const idVec3 &origin, const idAngles &angles, idEntity *destination );

	// [EN] GetRenderView: returns renderView_t for this actor's first-person/camera view; player rendering uses it. / [RU] GetRenderView: возвращает renderView_t для вида от первого лица/камеры актёра; используется рендером игрока. / @return [EN] Render view pointer / [RU] Указатель на render view
	virtual	renderView_t *	GetRenderView();

							// animation state control
	/* [EN] GetAnim: returns animation index by channel name from animator; used by scripts/AI to select animation to play. [RU] GetAnim: возвращает индекс анимации по имени на канале из аниматора; скрипты/ИИ выбирают анимацию. @param channel [EN] Animation channel / [RU] Канал анимации @param name [EN] Animation name / [RU] Имя анимации @return [EN] Animation index / [RU] Индекс анимации */
	int						GetAnim( int channel, const char *name );
	// [EN] UpdateAnimState: updates head/torso/legs animation states and script callbacks each frame; keeps character animations synchronized with behavior. / [RU] UpdateAnimState: обновляет состояния анимации головы/торса/ног и колбэки скриптов каждый кадр; синхронизирует анимации с поведением.
	void					UpdateAnimState( void );
	/* [EN] SetAnimState: changes named animation state on a channel with blend frames; triggers state animations (walk/attack/idle) and script callbacks. [RU] SetAnimState: меняет именованное состояние анимации канала с кадрами смешивания; запускает анимации состояний и колбэки. @param channel [EN] Channel / [RU] Канал @param name [EN] State name / [RU] Имя состояния @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					SetAnimState( int channel, const char *name, int blendFrames );
	/* [EN] GetAnimState: returns current animation state name on channel; scripts/AI inspect current action. [RU] GetAnimState: возвращает имя текущего состояния анимации канала; скрипты/ИИ проверяют действие. @param channel [EN] Channel / [RU] Канал @return [EN] State name / [RU] Имя состояния */
	const char *			GetAnimState( int channel ) const;
	/* [EN] InAnimState: returns true if channel is currently in named animation state; scripts branch on character's animation. [RU] InAnimState: true, если канал сейчас в указанном состоянии анимации; скрипты проверяют анимацию персонажа. @param channel [EN] Channel / [RU] Канал @param name [EN] State name / [RU] Имя состояния @return [EN] True if in state / [RU] true если в состоянии */
	bool					InAnimState( int channel, const char *name ) const;
	// [EN] WaitState: returns current script wait-state string (e.g. waiting for animation/action to finish); scripts/AI inspect progress. / [RU] WaitState: возвращает строку текущего состояния ожидания скрипта (ожидание анимации/действия); скрипты/ИИ проверяют прогресс. / @return [EN] Wait-state string / [RU] Строка состояния ожидания
	const char *			WaitState( void ) const;
	/* [EN] SetWaitState: sets script wait-state string used to track which action/animation the script is waiting for; changes script Flow. [RU] SetWaitState: задаёт строку состояния ожидания скрипта (какое действие/анимацию он ждёт); меняет ход скрипта. @param _waitstate [EN] Wait state name / [RU] Имя состояния ожидания */
	void					SetWaitState( const char *_waitstate );
	/* [EN] AnimDone: returns true if animation on channel finished within blend frames; AI/scripts use to trigger next action. [RU] AnimDone: true, если анимация канала завершилась с учётом кадров смешивания; ИИ/скрипты запускают следующее действие. @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend tolerance / [RU] Допуск смешивания @return [EN] True if finished / [RU] true если завершена */
	bool					AnimDone( int channel, int blendFrames ) const;
	/* [EN] SpawnGibs: spawns damage/gib pieces and effects when actor is violently killed (based on damage def/direction); creates gore and physical remains. [RU] SpawnGibs: создаёт куски/эффекты при насильственной смерти актёра (по damage def/направлению); кровь и физические останки. @param dir [EN] Kill direction / [RU] Направление удара @param damageDefName [EN] Damage definition / [RU] Описание урона */
	virtual void			SpawnGibs( const idVec3 &dir, const char *damageDefName );

protected:
	// [EN] Friend idAnimState: per-channel animation state helper may access actor internals (animator/scripts). / [RU] Дружественный idAnimState: помощник состояния анимации канала имеет доступ к внутренностям актёра.
	friend class			idAnimState;

	// [EN] Cosine of field-of-view angle (cos fov); used for fast CheckFOV dot-product visibility checks. / [RU] Косинус угла обзора (cos fov); используется для быстрой проверки видимости через скалярное произведение.
	float					fovDot;				// cos( fovDegrees )
	// [EN] Eye offset relative to physics origin (x,y,z); determines eye position/aim/camera origin and height. / [RU] Смещение глаз относительно физического origin (x,y,z); задаёт позицию глаз/прицел/камеру.
	idVec3					eyeOffset;			// offset of eye relative to physics origin
	// [EN] Visual model offset relative to physics origin; aligns rendered mesh with physical body. / [RU] Смещение визуальной модели относительно физического origin; выравнивает меш с физическим телом.
	idVec3					modelOffset;		// offset of visual model relative to the physics origin

	// [EN] Additional view-angle delta applied to actor's view (movers/vehicles rotation); changes effective look/aim. / [RU] Дополнительная дельта углов взгляда (поворот движимых объектов/техники); меняет эффективное направление взгляда/прицела.
	idAngles				deltaViewAngles;	// delta angles relative to view input angles

	// [EN] Game time (ms) until which pain is debounced; prevents pain reactions playing too often. / [RU] Время игры (мс), до которого боль подавляется (debounce); не даёт реакции боли срабатывать слишком часто.
	int						pain_debounce_time;	// next time the actor can show pain
	// [EN] Minimum delay in ms between pain animation/sound plays. / [RU] Минимальная задержка в мс между проигрыванием анимации/звука боли.
	int						pain_delay;			// time between playing pain sound
	// [EN] Damage amount threshold above which a single hit triggers pain animation/sound. / [RU] Порог урона, выше которого одиночное попадание вызывает анимацию/звук боли.
	int						pain_threshold;		// how much damage monster can take at any one time before playing pain animation

	// [EN] Names of body damage groups from spawnArgs (e.g. head, torso, legs); maps hit locations to body parts. / [RU] Имена групп урона тела из spawnArgs (голова, торс, ноги); сопоставляют места попадания с частями тела.
	idStrList				damageGroups;		// body damage groups
	// [EN] Damage multiplier per damage group; scales damage applied to that body part (headshots etc.). / [RU] Множитель урона для каждой группы; масштабирует урон по части тела (хедшоты и т.п.).
	idList<float>			damageScale;		// damage scale per damage gruop

	// [EN] True to use a simple bounding box (instead of detail clip model) for combat hit detection; affects hitbox accuracy. / [RU] true использовать простой bounding box (вместо детальной клип-модели) для боевых попаданий; влияет на точность хитбокса.
	bool						use_combat_bbox;	// whether to use the bounding box for combat collision
	// [EN] Weak pointer to attached head entity (idAFAttachment) rendered/attached to body; NULL if character has no separate head. / [RU] Безопасный указатель на прикреплённую сущность головы (idAFAttachment); NULL если отдельной головы нет.
	idEntityPtr<idAFAttachment>	head;
	// [EN] List of body-to-head joint transform copies; keeps head/eyes aligned with body animations. / [RU] Список копируемых трансформаций суставов «тело→голова»; выравнивает голову/глаза по анимациям тела.
	idList<copyJoints_t>		copyJoints;			// copied from the body animation to the head model

	// state variables
	// [EN] Current script state function of the actor (AI/behavior state); drives UpdateScript/SetState. / [RU] Текущая функция скриптового состояния актёра (состояние ИИ/поведения); используется UpdateScript/SetState.
	const function_t		*state;
	// [EN] Desired/ideal script state function requested by script/AI; UpdateScript switches to it when possible. / [RU] Желаемая/идеальная функция состояния скрипта от скрипта/ИИ; UpdateScript переключается на неё при возможности.
	const function_t		*idealState;

	// joint handles
	// [EN] Joint handle of the actor's left eye (eye-focus animation, blinking, eyes tracking); invalid if absent. / [RU] Хэндл сустава левого глаза (фокус/моргание/слежение); недействителен если отсутствует.
	jointHandle_t			leftEyeJoint;
	// [EN] Joint handle of the actor's right eye. / [RU] Хэндл сустава правого глаза.
	jointHandle_t			rightEyeJoint;
	// [EN] Joint handle where actor sounds originate (mouth/head/body); affects 3D sound position. / [RU] Хэндл сустава источника звуков актёра (рот/голова/тело); влияет на позицию 3D-звука.
	jointHandle_t			soundJoint;

	// [EN] Walk IK solver: adjusts legs/feet to terrain while walking; improves foot placement on stairs/slopes. / [RU] Решатель IK ходьбы: подстраивает ноги/ступни под рельеф при ходьбе; улучшает постановку шагов на лестницах/склонах.
	idIK_Walk				walkIK;

	// [EN] Prefix prepended to animation names (weapon/class-specific animation sets); selects which anims play. / [RU] Префикс имён анимаций (наборы для оружия/класса); выбирает проигрываемые анимации.
	idStr					animPrefix;
	// [EN] Name of the pain animation played when actor is hurt; determines hurt reaction visuals. / [RU] Имя анимации боли при ранении; определяет визуальную реакцию на урон.
	idStr					painAnim;

	// blinking
	// [EN] Animation index of eye blink animation on the head; 0/none if no blink. / [RU] Индекс анимации моргания глаз на голове; 0/нет если моргания нет.
	int						blink_anim;
	// [EN] Game time (ms) of the next scheduled eye blink; controls blinking rate. / [RU] Время игры (мс) следующего моргания; управляет частотой моргания.
	int						blink_time;
	// [EN] Minimum random interval in ms between blinks. / [RU] Минимальный случайный интервал в мс между морганиями.
	int						blink_min;
	// [EN] Maximum random interval in ms between blinks. / [RU] Максимальный случайный интервал в мс между морганиями.
	int						blink_max;

	// script variables
	// [EN] Script thread currently running this actor's script/AI state; NULL if no script object/thread. / [RU] Поток скрипта, исполняющий скрипт/состояние ИИ актёра; NULL если скриптового потока нет.
	idThread *				scriptThread;
	// [EN] Current script wait-state string (what action/animation script waits for); used by UpdateScript/anim callbacks. / [RU] Текущая строка ожидания скрипта (какое действие/анимацию ждёт скрипт); используется UpdateScript/колбэками анимаций.
	idStr					waitState;
	// [EN] Animation state controller for the head/face channel (blink/look/pain facial anims). / [RU] Контроллер состояния анимации головы/лица (моргание/взгляд/мимика боли).
	idAnimState				headAnim;
	// [EN] Animation state controller for the torso/upper-body channel (aiming/attacks/pain). / [RU] Контроллер состояния анимации торса/верхней части тела (прицел/атаки/боль).
	idAnimState				torsoAnim;
	// [EN] Animation state controller for the legs/lower-body channel (walking/running/crouch). / [RU] Контроллер состояния анимации ног/нижней части тела (ходьба/бег/присед).
	idAnimState				legsAnim;

	// [EN] True if actor is allowed to play pain reactions; scripts can temporarily disable pain via events. / [RU] true, если актёру разрешено реагировать на боль; скрипты могут временно отключать боль событиями.
	bool					allowPain;
	// [EN] True if eye-focus animation/eye tracking is enabled; scripts toggle it for cutscenes/AI. / [RU] true, если включён фокус глаз/слежение; скрипты переключают для катсцен/ИИ.
	bool					allowEyeFocus;
	// [EN] True for a final boss actor; special AI/script handling (e.g. special death/behavior). / [RU] true для финального босса; особая обработка ИИ/скрипта (особая смерть/поведение).
	bool					finalBoss;

	// [EN] Game time (ms) of last pain reaction/check; used for pain timing/audio. / [RU] Время игры (мс) последней реакции/проверки боли; для тайминга боли/звука.
	int						painTime;

	// [EN] List of entities attached to actor animation channels (weapons, accessories, effects) with their channels; updated/removed with actor. / [RU] Список сущностей, прикреплённых к каналам анимации (оружие/аксессуары/эффекты), с каналами; обновляются/удаляются вместе с актёром.
	idList<idAttachInfo>	attachments;

	/* [EN] Gib: actor-specific gibbing on violent death; spawns gibs/blood/remains based on damage. [RU] Gib: расчленение актёра при насильственной смерти; создаёт гибсы/кровь/останки по урону. @param dir [EN] Death direction / [RU] Направление смерти @param damageDefName [EN] Damage definition / [RU] Описание урона */
	virtual void			Gib( const idVec3 &dir, const char *damageDefName );

							// removes attachments with "remove" set for when character dies
	// [EN] RemoveAttachments: deletes attachments marked "remove" when the character dies; prevents weapons/gear floating after death. / [RU] RemoveAttachments: удаляет прикреплённые объекты с флагом "remove" при смерти персонажа; не даёт оружию/снаряжению висеть после смерти.
	void					RemoveAttachments( void );

							// copies animation from body to head joints
	// [EN] CopyJointsFromBodyToHead: copies transforms from listed body joints to head joints every frame; keeps attached head/face aligned with body animation. / [RU] CopyJointsFromBodyToHead: каждый кадр копирует трансформации указанных суставов тела на суставы головы; выравнивает голову/лицо по анимации тела.
	void					CopyJointsFromBodyToHead( void );

private:
	/* [EN] SyncAnimChannels: synchronizes animation timing of one channel with another using blend frames (e.g. torso follows legs); keeps body parts in sync. [RU] SyncAnimChannels: синхронизирует время анимации одного канала с другим с кадрами смешивания (торс за ногами); согласует части тела. @param channel [EN] Channel to sync / [RU] Синхронизируемый канал @param syncToChannel [EN] Reference channel / [RU] Опорный канал @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					SyncAnimChannels( int channel, int syncToChannel, int blendFrames );
	// [EN] FinishSetup: finalizes actor initialization after Spawn (sets up head, combat model, anims, script/IK); completes character setup. / [RU] FinishSetup: завершает инициализацию актёра после Spawn (голова, боевая модель, анимации, скрипт/IK); донастраивает персонажа.
	void					FinishSetup( void );
	// [EN] SetupHead: attaches head model/entity (if configured by def_head) and sets up head animation states/joint copies. / [RU] SetupHead: прикрепляет модель/сущность головы (если задана def_head) и настраивает анимации головы/копирование суставов.
	void					SetupHead( void );
	// [EN] PlayFootStepSound: plays footstep sound/event based on current animation/flags; gives audible footsteps in game. / [RU] PlayFootStepSound: проигрывает звук/событие шага по текущей анимации/флагам; делает шаги слышимыми в игре.
	void					PlayFootStepSound( void );

	// [EN] Event_EnableEyeFocus: script event enabling eye-focus tracking/aim animation; changes where actor's eyes look. / [RU] Event_EnableEyeFocus: скриптовое событие включения фокуса глаз/слежения; меняет направление взгляда.
	void					Event_EnableEyeFocus( void );
	// [EN] Event_DisableEyeFocus: script event disabling eye-focus tracking; returns eyes to default motion. / [RU] Event_DisableEyeFocus: событие выключения фокуса глаз; возвращает глазам обычное движение.
	void					Event_DisableEyeFocus( void );
	// [EN] Event_Footstep: plays a footstep sound/effect from animation event; affects audio and AI hearing. / [RU] Event_Footstep: проигрывает звук/эффект шага по событию анимации; влияет на звук и слух ИИ.
	void					Event_Footstep( void );
	// [EN] Event_EnableWalkIK: script event enabling walk IK (feet adapt to ground). / [RU] Event_EnableWalkIK: событие включения IK ходьбы (ступни подстраиваются под землю).
	void					Event_EnableWalkIK( void );
	// [EN] Event_DisableWalkIK: script event disabling walk IK. / [RU] Event_DisableWalkIK: событие выключения IK ходьбы.
	void					Event_DisableWalkIK( void );
	/* [EN] Event_EnableLegIK: script event enabling IK on a specific leg/channel; improves foot placement. [RU] Event_EnableLegIK: событие включения IK конкретной ноги/канала; улучшает постановку стопы. @param num [EN] Leg index/channel / [RU] Индекс ноги/канала */
	void					Event_EnableLegIK( int num );
	/* [EN] Event_DisableLegIK: script event disabling IK on a specific leg/channel. [RU] Event_DisableLegIK: событие выключения IK конкретной ноги/канала. @param num [EN] Leg index/channel / [RU] Индекс ноги/канала */
	void					Event_DisableLegIK( int num );
	/* [EN] Event_SetAnimPrefix: sets animation name prefix from script; changes which walk/attack/pain animations are used. [RU] Event_SetAnimPrefix: задаёт префикс анимаций из скрипта; меняет используемые анимации ходьбы/атак/боли. @param name [EN] Prefix string / [RU] Строка префикса */
	void					Event_SetAnimPrefix( const char *name );
	/* [EN] Event_LookAtEntity: makes actor look at entity ent for duration seconds; NPCs move eyes/head toward target in cutscenes/AI. [RU] Event_LookAtEntity: заставляет актёра смотреть на сущность ent duration секунд; NPC поворачивают глаза/голову к цели в катсценах/ИИ. @param ent [EN] Target entity / [RU] Целевая сущность @param duration [EN] Duration seconds / [RU] Длительность в секундах */
	void					Event_LookAtEntity( idEntity *ent, float duration );
	/* [EN] Event_PreventPain: suppresses pain reactions for duration seconds; prevents stun/interrupt animations during scripted moments. [RU] Event_PreventPain: подавляет реакции боли на duration секунд; не даёт боли прерывать сценарий. @param duration [EN] Seconds / [RU] Секунды */
	void					Event_PreventPain( float duration );
	// [EN] Event_DisablePain: script event disabling all pain reactions on actor; actor won't flinch/stun from damage. / [RU] Event_DisablePain: событие отключения всех реакций боли; актёр не вздрагивает/не стопорится от урона.
	void					Event_DisablePain( void );
	// [EN] Event_EnablePain: script event re-enabling pain reactions. / [RU] Event_EnablePain: событие включения реакций боли.
	void					Event_EnablePain( void );
	// [EN] Event_GetPainAnim: returns current pain animation name to script; scripts query hurt animation. / [RU] Event_GetPainAnim: возвращает имя текущей анимации боли в скрипт; скрипты узнают анимацию ранения.
	void					Event_GetPainAnim( void );
	/* [EN] Event_StopAnim: script event stopping animation on channel with blend frames; freezes/ends action animation. [RU] Event_StopAnim: событие остановки анимации канала с кадрами смешивания; завершает/замораживает анимацию действия. @param channel [EN] Channel / [RU] Канал @param frames [EN] Blend frames / [RU] Кадры */
	void					Event_StopAnim( int channel, int frames );
	/* [EN] Event_PlayAnim: script event playing one-shot animation by name on channel; triggers visible action/attack. [RU] Event_PlayAnim: событие проигрывания разовой анимации по имени на канале; запускает видимое действие/атаку. @param channel [EN] Channel / [RU] Канал @param name [EN] Animation name / [RU] Имя анимации */
	void					Event_PlayAnim( int channel, const char *name );
	/* [EN] Event_PlayCycle: script event playing looping animation by name on channel. [RU] Event_PlayCycle: событие проигрывания зацикленной анимации по имени на канале. @param channel [EN] Channel / [RU] Канал @param name [EN] Animation name / [RU] Имя анимации */
	void					Event_PlayCycle( int channel, const char *name );
	/* [EN] Event_IdleAnim: script event setting looping idle animation by name on channel (returns to idle pose). [RU] Event_IdleAnim: событие установки циклической idle-анимации по имени на канале (возврат в покой). @param channel [EN] Channel / [RU] Канал @param name [EN] Animation name / [RU] Имя анимации */
	void					Event_IdleAnim( int channel, const char *name );
	/* [EN] Event_SetSyncedAnimWeight: script event setting weight (blend amount) for synced animation on channel; blends multiple animations. [RU] Event_SetSyncedAnimWeight: событие задания веса (смешивания) синхронизированной анимации канала; смешивает несколько анимаций. @param channel [EN] Channel / [RU] Канал @param anim [EN] Animation index / [RU] Индекс анимации @param weight [EN] Weight 0..1 / [RU] Вес 0..1 */
	void					Event_SetSyncedAnimWeight( int channel, int anim, float weight );
	/* [EN] Event_OverrideAnim: script event overriding animation on channel (script-driven animation wins over state machine). [RU] Event_OverrideAnim: событие перекрытия анимации канала (скриптовая анимация важнее автомата состояний). @param channel [EN] Channel / [RU] Канал */
	void					Event_OverrideAnim( int channel );
	/* [EN] Event_EnableAnim: script event enabling animation updates on channel with blend frames. [RU] Event_EnableAnim: событие включения обновления анимации канала с кадрами смешивания. @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend frames / [RU] Кадры */
	void					Event_EnableAnim( int channel, int blendFrames );
	/* [EN] Event_SetBlendFrames: script event setting blend frames for animation transitions on channel. [RU] Event_SetBlendFrames: событие задания кадров смешивания переходов анимации канала. @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend frames / [RU] Кадры */
	void					Event_SetBlendFrames( int channel, int blendFrames );
	/* [EN] Event_GetBlendFrames: script event returning current blend frames of channel to script. [RU] Event_GetBlendFrames: событие возврата текущих кадров смешивания канала в скрипт. @param channel [EN] Channel / [RU] Канал */
	void					Event_GetBlendFrames( int channel );
	/* [EN] Event_AnimState: script event setting animation state name and blend frames on channel. [RU] Event_AnimState: событие установки имени состояния анимации и кадров смешивания канала. @param channel [EN] Channel / [RU] Канал @param name [EN] State name / [RU] Имя состояния @param blendFrames [EN] Blend frames / [RU] Кадры */
	void					Event_AnimState( int channel, const char *name, int blendFrames );
	/* [EN] Event_GetAnimState: script event returning current animation state name of channel. [RU] Event_GetAnimState: событие возврата имени текущего состояния анимации канала. @param channel [EN] Channel / [RU] Канал */
	void					Event_GetAnimState( int channel );
	/* [EN] Event_InAnimState: script event returning whether channel is in named animation state. [RU] Event_InAnimState: событие проверки, находится ли канал в указанном состоянии анимации. @param channel [EN] Channel / [RU] Канал @param name [EN] State name / [RU] Имя состояния */
	void					Event_InAnimState( int channel, const char *name );
	/* [EN] Event_FinishAction: script event marking named action/animation as finished for AI/script sequencing. [RU] Event_FinishAction: событие отметки завершения именованного действия/анимации для ИИ/скриптов. @param name [EN] Action/state name / [RU] Имя действия/состояния */
	void					Event_FinishAction( const char *name );
	/* [EN] Event_AnimDone: script event returning whether animation on channel finished (with blend tolerance). [RU] Event_AnimDone: событие проверки завершения анимации канала (с допуском смешивания). @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend tolerance / [RU] Допуск */
	void					Event_AnimDone( int channel, int blendFrames );
	/* [EN] Event_HasAnim: script event returning true if model has named animation on channel. [RU] Event_HasAnim: событие проверки наличия именованной анимации на канале модели. @param channel [EN] Channel / [RU] Канал @param name [EN] Animation name / [RU] Имя анимации */
	void					Event_HasAnim( int channel, const char *name );
	/* [EN] Event_CheckAnim: script event checking/validating animation by name on channel (warning if missing). [RU] Event_CheckAnim: событие проверки/валидации анимации по имени на канале (предупреждение при отсутствии). @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_CheckAnim( int channel, const char *animname );
	/* [EN] Event_ChooseAnim: script event selecting an animation by name/index for later use on channel. [RU] Event_ChooseAnim: событие выбора анимации по имени/индексу для последующего использования на канале. @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_ChooseAnim( int channel, const char *animname );
	/* [EN] Event_AnimLength: script event returning animation duration in ms to script. [RU] Event_AnimLength: событие возврата длительности анимации в мс в скрипт. @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_AnimLength( int channel, const char *animname );
	/* [EN] Event_AnimDistance: script event returning root movement distance of animation to script (AI movement planning). [RU] Event_AnimDistance: событие возврата дистанции перемещения анимации в скрипт (планирование движения ИИ). @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_AnimDistance( int channel, const char *animname );
	// [EN] Event_HasEnemies: script event returning whether actor has any enemies targeting it. / [RU] Event_HasEnemies: событие возврата, есть ли у актёра враги, нацеленные на него.
	void					Event_HasEnemies( void );
	/* [EN] Event_NextEnemy: script event iterating to next enemy actor in enemy list (ent is current). [RU] Event_NextEnemy: событие перехода к следующему врагу в списке (ent — текущий). @param ent [EN] Current enemy / [RU] Текущий враг */
	void					Event_NextEnemy( idEntity *ent );
	/* [EN] Event_ClosestEnemyToPoint: script event returning closest enemy to world point pos. [RU] Event_ClosestEnemyToPoint: событие возврата ближайшего врага к мировой точке pos. @param pos [EN] World point / [RU] Мировая точка */
	void					Event_ClosestEnemyToPoint( const idVec3 &pos );
	/* [EN] Event_StopSound: script event stopping sound on channel (optional network sync). [RU] Event_StopSound: событие остановки звука на канале (с необязательной сетевой синхронизацией). @param channel [EN] Sound channel / [RU] Канал звука @param netsync [EN] Network sync flag / [RU] Флаг сети */
	void					Event_StopSound( int channel, int netsync );
	/* [EN] Event_SetNextState: script event requesting actor to switch to next script state by name on next update. [RU] Event_SetNextState: событие запроса перехода актёра в следующее скриптовое состояние по имени при обновлении. @param name [EN] State name / [RU] Имя состояния */
	void					Event_SetNextState( const char *name );
	/* [EN] Event_SetState: script event immediately switching actor to named script state. [RU] Event_SetState: событие немедленного перехода актёра в указанное скриптовое состояние. @param name [EN] State name / [RU] Имя состояния */
	void					Event_SetState( const char *name );
	// [EN] Event_GetState: script event returning current script state name of actor to script. / [RU] Event_GetState: событие возврата имени текущего скриптового состояния актёра в скрипт.
	void					Event_GetState( void );
	// [EN] Event_GetHead: script event returning actor's attached head entity (or NULL) to script. / [RU] Event_GetHead: событие возврата прикреплённой сущности головы актёра (или NULL) в скрипт.
	void					Event_GetHead( void );
};

// [EN] End of actor header include guard. / [RU] Конец стража включения заголовка актёра.
#endif /* !__GAME_ACTOR_H__ */
