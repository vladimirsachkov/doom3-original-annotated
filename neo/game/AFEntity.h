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
[EN] File overview (AFEntity.h): articulated-figure (AF) entity classes. They
     simulate ragdolls, hanging chains, attached heads, gibs, vehicles, steam
     pipes and claws using AF bodies/constraints and combat clip models. These
     entities drive physical death/gibs, vehicles, environmental props and enemy
     body movement/damage in the 3D game world.
[RU] Обзор файла (AFEntity.h): сущности сочленённых фигур (AF). Симулируют
     ragdoll-тела, висячие цепи, прикреплённые головы, гибсы, транспорт, паровые
     трубы и когти через AF-тела/ограничители и боевые клип-модели. Управляют
     физической смертью/гибсами, транспортом, объектами окружения и движением/уроном
     тел врагов в 3D-мире игры.
=============================================================================
*/
#ifndef __GAME_AFENTITY_H__
#define __GAME_AFENTITY_H__


/*
===============================================================================

idMultiModelAF

Entity using multiple separate visual models animated with a single
articulated figure. Only used for debugging!

===============================================================================
*/
// [EN] Minimum delay in ms between gib spawns (200) to limit performance hits when multiple monsters explode. / [RU] Минимальная задержка в мс между гибсами (200), чтобы не перегружать производительность при взрыве нескольких монстров.
const int GIB_DELAY = 200;  // only gib this often to keep performace hits when blowing up several mobs

/*
====================
idMultiModelAF
[EN] Debug-only entity using multiple separate visual models animated by one
     articulated figure (idPhysics_AF). Spawn sets up AF bodies; Think updates
     physics; Present renders each model. Mainly developer test object.
[RU] Отладочная сущность с несколькими визуальными моделями, анимируемыми одной
     сочленённой фигурой (idPhysics_AF). Spawn создаёт AF-тела; Think обновляет
     физику; Present рисует модели. В основном тестовый объект разработчика.
====================
*/
class idMultiModelAF : public idEntity {
public:
	// [EN] Registers idMultiModelAF in class system for spawning/testing. / [RU] Регистрирует idMultiModelAF в системе классов.
	CLASS_PROTOTYPE( idMultiModelAF );

	// [EN] Spawn: initializes articulated figure physics and models for debug multi-model entity. / [RU] Spawn: инициализирует AF-физику и модели отладочной сущности.
	void					Spawn( void );
	// [EN] Destructor: frees AF physics/models owned by this entity. / [RU] Деструктор: освобождает AF-физику/модели сущности.
							~idMultiModelAF( void );

	// [EN] Think: per-frame update of AF physics and entity thinking; moves animated models. / [RU] Think: покадровое обновление AF-физики и сущности; двигает модели.
	virtual void			Think( void );
	// [EN] Present: submits each model's current transform to the renderer; draws multi-model AF entity. / [RU] Present: передаёт трансформации моделей рендереру; рисует сущность.
	virtual void			Present( void );

protected:
	// [EN] Articulated-figure physics object simulating bodies/constraints of debug entity. / [RU] Объект AF-физики, симулирующий тела/ограничители отладочной сущности.
	idPhysics_AF			physicsObj;

	/* [EN] SetModelForId: assigns a visual model by AF body id and stores its handles; lets each body render with chosen model. [RU] SetModelForId: задаёт визуальную модель по id AF-тела и сохраняет хэндлы; каждое тело рисуется своей моделью. @param id [EN] Body id / [RU] Id тела @param modelName [EN] Model path/name / [RU] Путь/имя модели */
	void					SetModelForId( int id, const idStr &modelName );

private:
	// [EN] Owned visual render-model pointers for each AF body; freed in destructor. / [RU] Указатели визуальных моделей каждого AF-тела; освобождаются в деструкторе.
	idList<idRenderModel *>	modelHandles;
	// [EN] Render world definition handles for the spawned models; used to update/remove entities. / [RU] Хэндлы определений моделей в мире рендера; обновление/удаление.
	idList<int>				modelDefHandles;
};


/*
====================
idChain
[EN] Debug-only hanging chain entity built from multiple articulated links
     (idMultiModelAF). Spawn reads chain parameters and constructs physics chain;
     simulates a swinging chain in the world.
[RU] Отладочная висячая цепь из нескольких сочленённых звеньев (idMultiModelAF).
     Spawn читает параметры цепи и строит физическую цепь; симулирует качание цепи.
====================
*/
/*
===============================================================================

idChain

Chain hanging down from the ceiling. Only used for debugging!

===============================================================================
*/

class idChain : public idMultiModelAF {
public:
	// [EN] Registers idChain in class system for spawning/debugging. / [RU] Регистрирует idChain в системе классов.
	CLASS_PROTOTYPE( idChain );

	// [EN] Spawn: reads chain length/links/density and builds chain AF physics. / [RU] Spawn: читает параметры цепи и строит её AF-физику.
	void					Spawn( void );

protected:
	/* [EN] BuildChain: creates numLinks articulated links of linkLength/linkWidth/density from origin, optionally binding first/last link to world; builds hanging chain. [RU] BuildChain: создаёт numLinks сочленённых звеньев длины/ширины/плотности из origin, при необходимости привязывая к миру; строит висячую цепь. @param name [EN] Chain/model name / [RU] Имя цепи/модели @param origin [EN] Chain top origin / [RU] Верхняя точка @param linkLength [EN] Link length / [RU] Длина звена @param linkWidth [EN] Link width / [RU] Ширина @param density [EN] Link density / [RU] Плотность @param numLinks [EN] Number of links / [RU] Число звеньев @param bindToWorld [EN] Bind top/bottom to world / [RU] Привязать к миру */
	void					BuildChain( const idStr &name, const idVec3 &origin, float linkLength, float linkWidth, float density, int numLinks, bool bindToWorld = true );
};


/*
====================
idAFAttachment
[EN] Attachable animated entity used for a monster's separate head model:
     attaches to a body entity at a joint, copies/animates head, forwards impacts
     and damage to the body/combat model. Controls visible head, hitbox and head
     gibs/decals when attached to characters.
[RU] Прикрепляемая анимированная сущность для отдельной модели головы монстра:
     крепится к телу в суставе, анимируется, передаёт импульсы/урон телу/боевой
     модели. Управляет видимой головой, хитбоксом и гибсами/декалями головы.
====================
*/
/*
===============================================================================

idAFAttachment

===============================================================================
*/

class idAFAttachment : public idAnimatedEntity {
public:
	// [EN] Registers idAFAttachment in class system for head entities. / [RU] Регистрирует idAFAttachment в системе классов.
	CLASS_PROTOTYPE( idAFAttachment );

	// [EN] Constructor: initializes attachment fields (body/combat model/idle anim/joint). / [RU] Конструктор: инициализирует поля привязки (тело/боевая модель/анима/сустав).
							idAFAttachment( void );
	// [EN] Destructor: releases combat model/attachment resources. / [RU] Деструктор: освобождает боевую модель/ресурсы привязки.
	virtual					~idAFAttachment( void );

	// [EN] Spawn: initializes the head attachment entity from spawnArgs. / [RU] Spawn: инициализирует сущность головы из spawnArgs.
	void					Spawn( void );

	// [EN] Save: serializes attachment body link, combat model, idle anim and joint into savegame. / [RU] Save: сохраняет привязку к телу, боевую модель, idle-анимацию и сустав в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores head attachment state and body link from savegame. / [RU] Restore: восстанавливает состояние головы и привязку к телу. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	/* [EN] SetBody: attaches this head entity to bodyEnt model headModel at attachJoint; links head to body and sets up animation/combat. [RU] SetBody: прикрепляет голову к bodyEnt с моделью headModel в attachJoint; связывает голову с телом и настраивает анимацию/бой. @param bodyEnt [EN] Owning body entity / [RU] Сущность-тело @param headModel [EN] Head model name / [RU] Имя модели головы @param attachJoint [EN] Body joint to attach / [RU] Сустав тела для привязки */
	void					SetBody( idEntity *bodyEnt, const char *headModel, jointHandle_t attachJoint );
	// [EN] ClearBody: detaches from body (sets body NULL, clears links/idle anim); head becomes standalone/inactive. / [RU] ClearBody: отвязывает от тела (body=NULL, очистка ссылок/анимации); голова становится отдельной.
	void					ClearBody( void );
	// [EN] GetBody: returns owning body entity pointer or NULL. / [RU] GetBody: возвращает сущность-тело или NULL. / @return [EN] Body entity pointer / [RU] Указатель тела
	idEntity *				GetBody( void ) const;

	// [EN] Think: per-frame update of attached head animation/link to body. / [RU] Think: покадровое обновление анимации/связи головы с телом.
	virtual void			Think( void );

	// [EN] Hide: hides head visual/combat model when body/character is hidden. / [RU] Hide: скрывает голову/боевую модель при скрытии тела.
	virtual void			Hide( void );
	// [EN] Show: shows head again after Hide. / [RU] Show: снова показывает голову после Hide.
	virtual void			Show( void );

	/* [EN] PlayIdleAnim: plays the head's idle animation with blendTime; keeps face alive when idle. [RU] PlayIdleAnim: проигрывает idle-анимацию головы с blendTime; оживляет лицо в покое. @param blendTime [EN] Blend time / [RU] Время смешивания */
	void					PlayIdleAnim( int blendTime );

	/* [EN] GetImpactInfo: forwards impact query (velocity/mass/material) to body or head combat model; determines physics response to hits. [RU] GetImpactInfo: передаёт запрос удара (скорость/масса/материал) телу/боевой модели головы; физический отклик на попадания. @param ent [EN] Hitting entity / [RU] Сущность @param id [EN] Body/clip id / [RU] Id тела @param point [EN] Hit point / [RU] Точка @param info [EN] Output info / [RU] Выходная информация */
	virtual void			GetImpactInfo( idEntity *ent, int id, const idVec3 &point, impactInfo_t *info );
	/* [EN] ApplyImpulse: forwards impulse applied to head to owning body/head physics; makes shots/explosions push head/body realistically. [RU] ApplyImpulse: передаёт импульс головы телу/физике головы; выстрелы/взрывы толкают голову/тело. @param ent [EN] Applying entity / [RU] Сущность @param id [EN] Clip id / [RU] Id @param point [EN] Point / [RU] Точка @param impulse [EN] Impulse vector / [RU] Вектор импульса */
	virtual void			ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
	/* [EN] AddForce: forwards continuous force on head to body/head physics; explosions/wind affect head. [RU] AddForce: передаёт силу на голову физике головы/тела; взрывы/ветер влияют на голову. @param ent [EN] Entity / [RU] Сущность @param id [EN] Clip id / [RU] Id @param point [EN] Point / [RU] Точка @param force [EN] Force vector / [RU] Вектор силы */
	virtual void			AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force );

	/* [EN] Damage: handles damage hitting the head: forwards to body or head combat model with location scaling; affects character health/head gore. [RU] Damage: обрабатывает урон по голове: передаёт телу/боевой модели головы с масштабом места; влияет на здоровье/гибсы головы. @param inflictor [EN] Damage source / [RU] Источник @param attacker [EN] Attacker / [RU] Атакующий @param dir [EN] Direction / [RU] Направление @param damageDefName [EN] Damage def / [RU] Описание урона @param damageScale [EN] Damage multiplier / [RU] Множитель @param location [EN] Hit location / [RU] Место */
	virtual	void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName, const float damageScale, const int location );
	/* [EN] AddDamageEffect: spawns head impact blood/decal/effect at collision point on head model. [RU] AddDamageEffect: создаёт эффект попадания (кровь/декаль) в точке столкновения с головой. @param collision [EN] Hit trace / [RU] Трейс @param velocity [EN] Impact velocity / [RU] Скорость @param damageDefName [EN] Damage def / [RU] Описание урона */
	virtual void			AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName );

	// [EN] SetCombatModel: creates combat clip model for the head from head model for hit detection. / [RU] SetCombatModel: создаёт боевую клип-модель головы для проверки попаданий.
	void					SetCombatModel( void );
	// [EN] GetCombatModel: returns head combat clip model pointer. / [RU] GetCombatModel: возвращает боевую клип-модель головы. / @return [EN] Clip model pointer / [RU] Указатель клип-модели
	idClipModel *			GetCombatModel( void ) const;
	// [EN] LinkCombat: links head combat model into world so shots/explosions can hit the head. / [RU] LinkCombat: добавляет боевую модель головы в мир для попаданий.
	virtual void			LinkCombat( void );
	// [EN] UnlinkCombat: unlinks head combat model from world (hidden/detached head not targetable). / [RU] UnlinkCombat: убирает боевую модель головы из мира (скрытая/отвязанная голова не цель).
	virtual void			UnlinkCombat( void );

protected:
	// [EN] Owning body entity pointer; head follows/forwards damage to it when set. / [RU] Указатель на тело-владельца; голова следует за ним/передаёт урон.
	idEntity *				body;
	// [EN] Combat clip model for head hit detection (render model shape). / [RU] Боевая клип-модель головы для проверки попаданий.
	idClipModel *			combatModel;	// render model for hit detection of head
	// [EN] Idle animation index used when head is idle. / [RU] Индекс idle-анимации головы.
	int						idleAnim;
	// [EN] Joint handle on body where head is attached. / [RU] Хэндл сустава тела для привязки головы.
	jointHandle_t			attachJoint;
};


/*
====================
idAFEntity_Base
[EN] Base articulated-figure entity: owns idAF physics, combat clip model, spawn
     origin/axis and animation controllers; supports ragdoll physics, impacts,
     traces/collisions, combat model linking and AF state save/load. Base for
     gibs, monsters/NPC bodies, vehicles and props.
[RU] Базовый класс AF-сущности: владеет idAF-физикой, боевой клип-моделью,
     spawn-origin/осью и контроллерами анимации; поддерживает ragdoll, импульсы,
     трассы/коллизии, привязку боевой модели и сохранение состояния AF. Основа
     гибсов, тел монстров/NPC, транспорта и объектов.
====================
*/
/*
===============================================================================

idAFEntity_Base

===============================================================================
*/

class idAFEntity_Base : public idAnimatedEntity {
public:
	// [EN] Registers idAFEntity_Base in class system for AF entity subclasses. / [RU] Регистрирует idAFEntity_Base в системе классов.
	CLASS_PROTOTYPE( idAFEntity_Base );

	// [EN] Constructor: initializes AF entity state (physics/combat model/spawn origin). / [RU] Конструктор: инициализирует состояние AF-сущности.
							idAFEntity_Base( void );
	// [EN] Destructor: frees AF/combat model/model resource references. / [RU] Деструктор: освобождает ресурсы AF/боевой модели.
	virtual					~idAFEntity_Base( void );

	// [EN] Spawn: reads spawnArgs and sets up articulated figure, physics, models and AF bodies for the entity. / [RU] Spawn: читает spawnArgs и настраивает сочленённую фигуру, физику, модели и AF-тела.
	void					Spawn( void );

	// [EN] Save: serializes AF state, combat model contents, spawn transform, sound timer and physics into savegame. / [RU] Save: сохраняет состояние AF, содержимое боевой модели, spawn-трансформацию, таймер звука и физику в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores AF/combat/physics state from savegame. / [RU] Restore: восстанавливает состояние AF/боевой модели/физики из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Think: per-frame update of AF physics and entity thinking; drives ragdoll movement. / [RU] Think: покадровое обновление AF-физики и сущности; двигает ragdoll.
	virtual void			Think( void );
	/* [EN] GetImpactInfo: returns mass/velocity/material response info for AF body hit; used for realistic physical impacts. [RU] GetImpactInfo: возвращает массу/скорость/материал для удара по AF-телу; реалистичный отклик. @param ent [EN] Hitting entity / [RU] Сущность @param id [EN] Body/clip id / [RU] Id @param point [EN] Hit point / [RU] Точка @param info [EN] Output impact info / [RU] Выходные данные */
	virtual void			GetImpactInfo( idEntity *ent, int id, const idVec3 &point, impactInfo_t *info );
	/* [EN] ApplyImpulse: applies physics impulse to an AF body at point; bullets/explosions push ragdoll/body. [RU] ApplyImpulse: применяет импульс к AF-телу в точке; пули/взрывы толкают тело. @param ent [EN] Entity / [RU] Сущность @param id [EN] Body id / [RU] Id тела @param point [EN] Point / [RU] Точка @param impulse [EN] Impulse / [RU] Импульс */
	virtual void			ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
	/* [EN] AddForce: applies continuous force to an AF body at point; explosions/wind/gravity effects on ragdoll. [RU] AddForce: применяет постоянную силу к AF-телу; взрывы/ветер/гравитация на ragdoll. @param ent [EN] Entity / [RU] Сущность @param id [EN] Body id / [RU] Id @param point [EN] Point / [RU] Точка @param force [EN] Force / [RU] Сила */
	virtual void			AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force );
	/* [EN] Collide: physics collision callback for AF entity (body hitting world/actors); runs contact response/effects; returns handled. [RU] Collide: колбэк столкновения AF-сущности (тело с миром/актёрами); отклик/эффекты; возвращает обработано. @param collision [EN] Hit trace / [RU] Трейс @param velocity [EN] Velocity / [RU] Скорость @return [EN] True if handled / [RU] true если обработано */
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );
	/* [EN] GetPhysicsToVisualTransform: computes transform from AF physics to rendered model (origin/axis), aligning visual with ragdoll bodies. [RU] GetPhysicsToVisualTransform: вычисляет transform от AF-физики к модели (origin/axis), выравнивая вид с ragdoll. @param origin [EN] Output origin / [RU] Выходной origin @param axis [EN] Output axis / [RU] Выходная ось @return [EN] True if custom transform / [RU] true если используется */
	virtual bool			GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis );
	// [EN] UpdateAnimationControllers: updates IK/ragdoll controllers for AF entity animation each frame; returns true if updated. / [RU] UpdateAnimationControllers: обновляет IK/ragdoll-контроллеры анимации AF-сущности; true если обновлено. / @return [EN] True if updated / [RU] true если обновлено
	virtual bool			UpdateAnimationControllers( void );
	// [EN] FreeModelDef: removes this entity's model definition from the render world and clears handles. / [RU] FreeModelDef: удаляет определение модели из мира рендера и очищает хэндлы.
	virtual void			FreeModelDef( void );

	// [EN] LoadAF: loads articulated figure definition (.af) from spawn args for physics/ragdoll; false if missing. / [RU] LoadAF: загружает описание сочленённой фигуры (.af) из spawn args; false если нет. / @return [EN] True if AF loaded / [RU] true если AF загружен
	virtual bool			LoadAF( void );
	// [EN] IsActiveAF: inline, true if AF physics is active (simulating); used to decide animation/ragdoll updates. / [RU] IsActiveAF: inline, true если AF-физика активна; для анимации/ragdoll. / @return [EN] True if active / [RU] true если активна
	bool					IsActiveAF( void ) const { return af.IsActive(); }
	// [EN] GetAFName: inline, returns AF definition name string; diagnostics/logic. / [RU] GetAFName: inline, возвращает имя AF-описания; диагностика/логика. / @return [EN] AF name / [RU] Имя AF
	const char *			GetAFName( void ) const { return af.GetName(); }
	// [EN] GetAFPhysics: inline, returns pointer to idPhysics_AF used by this entity; callers manipulate AF bodies/constraints. / [RU] GetAFPhysics: inline, возвращает указатель на idPhysics_AF сущности. / @return [EN] AF physics pointer / [RU] Указатель AF-физики
	idPhysics_AF *			GetAFPhysics( void ) { return af.GetPhysics(); }

	// [EN] SetCombatModel: creates combat clip model for this AF entity from render/ragdoll geometry for hit detection. / [RU] SetCombatModel: создаёт боевую клип-модель AF-сущности по модели/ragdoll.
	void					SetCombatModel( void );
	// [EN] GetCombatModel: returns combat clip model pointer used for damage hits. / [RU] GetCombatModel: возвращает боевую клип-модель. / @return [EN] Clip model pointer / [RU] Указатель клип-модели
	idClipModel *			GetCombatModel( void ) const;
							// contents of combatModel can be set to 0 or re-enabled (mp)
	/* [EN] SetCombatContents: enables or disables combat clip model contents (0 = non-colliding, e.g. dead/inactive); affects hit detection. [RU] SetCombatContents: включает/отключает содержимое боевой клип-модели (0 — без коллизии, например мёртв/неактивен); влияет на попадания. @param enable [EN] True to enable collision / [RU] true включить коллизию */
	void					SetCombatContents( bool enable );
	// [EN] LinkCombat: adds combat model to the world/physics for hit detection. / [RU] LinkCombat: добавляет боевую модель в мир/физику для попаданий.
	virtual void			LinkCombat( void );
	// [EN] UnlinkCombat: removes combat model from the world (entity no longer targetable/hidden). / [RU] UnlinkCombat: убирает боевую модель из мира (сущность не цель/скрыта).
	virtual void			UnlinkCombat( void );

	/* [EN] BodyForClipModelId: maps a clip model id hit by trace to AF body index (or -1); lets damage/impulses target correct ragdoll body. [RU] BodyForClipModelId: переводит id клип-модели из трейса в индекс AF-тела (или -1); урон/импульс попадают в правильное тело. @param id [EN] Clip model id / [RU] Id клип-модели @return [EN] Body index or -1 / [RU] Индекс тела или -1 */
	int						BodyForClipModelId( int id ) const;

	/* [EN] SaveState: stores current AF entity state/transform/bodies into an idDict for copying/saving. [RU] SaveState: сохраняет состояние/трансформацию/тела AF-сущности в idDict для копирования/сохранения. @param args [EN] Output dictionary / [RU] Выходной словарь */
	void					SaveState( idDict &args ) const;
	/* [EN] LoadState: restores AF entity state/transform/bodies from idDict. [RU] LoadState: восстанавливает состояние/трансформацию/тела из idDict. @param args [EN] Source dictionary / [RU] Словарь-источник */
	void					LoadState( const idDict &args );

	// [EN] AddBindConstraints: adds constraints binding AF bodies to world/entity (so it stays attached/hinged). / [RU] AddBindConstraints: добавляет ограничители привязки AF-тел к миру/сущности.
	void					AddBindConstraints( void );
	// [EN] RemoveBindConstraints: removes binding constraints, freeing AF bodies to move/fall. / [RU] RemoveBindConstraints: удаляет ограничители привязки, освобождая тела.
	void					RemoveBindConstraints( void );

	// [EN] ShowEditingDialog: opens developer/editor dialog for AF entity (in Radiant/editor context); editor-only. / [RU] ShowEditingDialog: открывает диалог редактора/разработчика для AF-сущности; только редактор.
	virtual void			ShowEditingDialog( void );

	/* [EN] DropAFs: static helper enumerating AF-related entities for cleanup/list transfer (type/list); used when converting/dropping AF bodies. [RU] DropAFs: статический помощник сбора AF-сущностей по типу в список; для очистки/преобразования. @param ent [EN] Root entity / [RU] Корневая сущность @param type [EN] Entity type name / [RU] Тип @param list [EN] Output list / [RU] Выходной список */
	static void				DropAFs( idEntity *ent, const char *type, idList<idEntity *> *list );

protected:
	// [EN] Articulated figure object (idAF): owns bodies/joints/constraints and simulates ragdoll/kinematics. / [RU] Объект сочленённой фигуры idAF: тела/суставы/ограничители, ragdoll/кинематика.
	idAF					af;				// articulated figure
	// [EN] Combat clip model used for hit detection against this AF entity; created by SetCombatModel. / [RU] Боевая клип-модель для попаданий по AF-сущности; создаётся в SetCombatModel.
	idClipModel *			combatModel;	// render model for hit detection
	// [EN] Saved physics contents flags for combatModel (to enable/disable collision later, e.g. on death/respawn). / [RU] Сохранённые флаги содержимого combatModel (включение/отключение коллизии).
	int						combatModelContents;
	// [EN] Spawn origin of the AF entity; used to reset/restore position. / [RU] Spawn-origin AF-сущности; для сброса/восстановления позиции.
	idVec3					spawnOrigin;	// spawn origin
	// [EN] Spawn rotation axis of the AF entity; used to reset orientation. / [RU] Ось поворота при спавне AF-сущности.
	idMat3					spawnAxis;		// rotation axis used when spawned
	// [EN] Game time (ms) when AF entity may next play a sound (throttles impact/ragdoll sounds). / [RU] Время игры (мс) следующего разрешённого звука AF-сущности (ограничение звуков удара).
	int						nextSoundTime;	// next time this can make a sound

	/* [EN] Event_SetConstraintPosition: script event moving named AF constraint to position; alters ragdoll/mechanical linkage. [RU] Event_SetConstraintPosition: скриптовое событие переноса именованного AF-ограничителя в позицию; меняет связь ragdoll/механизма. @param name [EN] Constraint name / [RU] Имя ограничителя @param pos [EN] New position / [RU] Новая позиция */
	void					Event_SetConstraintPosition( const char *name, const idVec3 &pos );
};

/*
====================
idAFEntity_Gibbable
[EN] Gibbable AF entity: adds skeleton model (for dismemberment/gibs) and gibbed
     flag; when damaged lethally/violently it can Gib/SpawnGibs into physical
     body pieces and skeleton; Present handles skeleton-gib rendering. Controls
     gore/death visuals and physical remains of characters.
[RU] AF-сущность с гибсами: добавляет модель скелета и флаг gibbed; при смертельном/
     сильном уроне может Gib/SpawnGibs на физические куски и скелет; Present рисует
     скелетные гибсы. Управляет кровавой смертью и физическими останками персонажей.
====================
*/
/*
===============================================================================

idAFEntity_Gibbable

===============================================================================
*/

// [EN] Event definition EV_Gib: script/engine event to gib an entity (with damage definition). / [RU] Определение события EV_Gib: событие гибса сущности (с damage-описанием).
extern const idEventDef		EV_Gib;
// [EN] Event definition EV_Gibbed: notification/event that entity has been gibbed. / [RU] Определение события EV_Gibbed: уведомление, что сущность расчленена.
extern const idEventDef		EV_Gibbed;

class idAFEntity_Gibbable : public idAFEntity_Base {
public:
	// [EN] Registers idAFEntity_Gibbable in class system for gibbing AF entities. / [RU] Регистрирует idAFEntity_Gibbable в системе классов.
	CLASS_PROTOTYPE( idAFEntity_Gibbable );

	// [EN] Constructor: initializes gibbable fields (skeleton model/handle, gibbed flag). / [RU] Конструктор: инициализирует поля гибсов (модель/хэндл скелета, флаг gibbed).
							idAFEntity_Gibbable( void );
	// [EN] Destructor: releases skeleton model/combat/AF resources. / [RU] Деструктор: освобождает модель скелета/ресурсы.
							~idAFEntity_Gibbable( void );

	// [EN] Spawn: sets up AF entity plus gibbable skeleton model/handles from spawn args. / [RU] Spawn: настраивает AF-сущность и модель/хэндлы скелета для гибсов.
	void					Spawn( void );
	// [EN] Save: saves gibbed state, skeleton model handle and AF/gib fields into savegame. / [RU] Save: сохраняет состояние gibbed, хэндл скелета и поля AF/гибсов в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores gibbed/skeleton state from savegame. / [RU] Restore: восстанавливает состояние gibbed/скелета из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );
	// [EN] Present: draws AF body models and skeleton/gib pieces, updating render entities each frame. / [RU] Present: рисует модели AF-тела и скелет/гибсы, обновляя render entity.
	virtual void			Present( void );
	/* [EN] Damage: handles damage to gibbable AF entity and may trigger gibbing when lethal/violent; affects death/gore behavior. [RU] Damage: обрабатывает урон gibbable AF-сущности и может запускать гибс при смертельном уроне; влияет на смерть/кровь. @param inflictor [EN] Damage source / [RU] Источник @param attacker [EN] Attacker / [RU] Атакующий @param dir [EN] Direction / [RU] Направление @param damageDefName [EN] Damage def / [RU] Описание урона @param damageScale [EN] Multiplier / [RU] Множитель @param location [EN] Hit location / [RU] Место */
	virtual	void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName, const float damageScale, const int location );
	/* [EN] SpawnGibs: virtual method spawning gib pieces/effects from this entity in direction dir with damageDefName; gore output on death. [RU] SpawnGibs: виртуальный метод создания кусков/эффектов в направлении dir; кровавый эффект смерти. @param dir [EN] Gib direction / [RU] Направление гибсов @param damageDefName [EN] Damage definition / [RU] Описание урона */
	virtual void			SpawnGibs( const idVec3 &dir, const char *damageDefName );

protected:
	// [EN] Skeleton model used to render remaining skeleton after gibbing/torso removal; NULL if none. / [RU] Модель скелета для отрисовки остатков после гибса; NULL если нет.
	idRenderModel *			skeletonModel;
	// [EN] Render-world handle for skeleton model definition; used to update/remove skeleton visual. / [RU] Хэндл определения скелета в мире рендера.
	int						skeletonModelDefHandle;
	// [EN] True after entity has been gibbed (prevents repeat gibs, controls visuals/state). / [RU] true после расчленения сущности (защита от повторного гибса, визуал/состояние).
	bool					gibbed;

	/* [EN] Gib: performs dismemberment/gibbing: removes body parts, spawns gibs/skeleton/effects based on dir/damageDefName. [RU] Gib: выполняет расчленение: убирает части тела, создаёт гибсы/скелет/эффекты по dir/damageDefName. @param dir [EN] Direction / [RU] Направление @param damageDefName [EN] Damage def / [RU] Описание урона */
	virtual void			Gib( const idVec3 &dir, const char *damageDefName );
	// [EN] InitSkeletonModel: loads/creates skeleton render model from spawn args and stores its handle for gibbable rendering. / [RU] InitSkeletonModel: загружает/создаёт модель скелета из spawn args и сохраняет хэндл.
	void					InitSkeletonModel( void );

	/* [EN] Event_Gib: script event handler that calls Gib using damageDefName. [RU] Event_Gib: обработчик скриптового события, вызывающий Gib с damageDefName. @param damageDefName [EN] Damage definition / [RU] Описание урона */
	void					Event_Gib( const char *damageDefName );
};

/*
====================
idAFEntity_Generic
[EN] Generic gibbable AF entity: ragdoll body placed in the world (props, dead
     bodies, destructible objects) with optional keepRunningPhysics. Spawn sets up
     AF; Think simulates physics; activation may keep it running.
[RU] Общая gibbable AF-сущность: ragdoll-тело в мире (объекты, мёртвые тела,
     разрушаемые вещи) с опциональным keepRunningPhysics. Spawn настраивает AF;
     Think симулирует физику; активация может продолжать физику.
====================
*/
/*
===============================================================================

	idAFEntity_Generic

===============================================================================
*/

class idAFEntity_Generic : public idAFEntity_Gibbable {
public:
	// [EN] Registers idAFEntity_Generic in class system for map AF props. / [RU] Регистрирует idAFEntity_Generic в системе классов.
	CLASS_PROTOTYPE( idAFEntity_Generic );

	// [EN] Constructor: initializes generic AF entity fields (keepRunningPhysics=false). / [RU] Конструктор: инициализирует общие поля AF-сущности.
							idAFEntity_Generic( void );
	// [EN] Destructor: frees AF/generic resources. / [RU] Деструктор: освобождает ресурсы.
							~idAFEntity_Generic( void );

	// [EN] Spawn: creates AF physics from spawnArgs/model for generic prop/body; starts ragdoll. / [RU] Spawn: создаёт AF-физику из spawnArgs/модели для объекта/тела; запускает ragdoll.
	void					Spawn( void );

	// [EN] Save: serializes generic AF entity state (incl. keepRunningPhysics) into savegame. / [RU] Save: сохраняет состояние generic AF-сущности в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores generic AF entity state/physics from savegame. / [RU] Restore: восстанавливает состояние/физику из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Think: per-frame update of generic AF physics; stops when sleeping unless keepRunningPhysics. / [RU] Think: покадровое обновление физики; останавливается при сне, если не keepRunningPhysics.
	virtual void			Think( void );
	// [EN] KeepRunningPhysics: inline setter forcing physics to stay active even when at rest (e.g. attached/forced props). / [RU] KeepRunningPhysics: inline-сеттер, заставляющий физику работать даже в покое.
	void					KeepRunningPhysics( void ) { keepRunningPhysics = true; }

private:
	/* [EN] Event_Activate: script/trigger activation for generic AF entity: starts/keeps physics or triggers behavior. [RU] Event_Activate: активация скриптом/триггером: запускает/продолжает физику или поведение. @param activator [EN] Activating entity / [RU] Активирующая сущность */
	void					Event_Activate( idEntity *activator );

	// [EN] True if physics should keep running instead of sleeping at rest; affects performance/physics simulation. / [RU] true если физика работает постоянно вместо сна; влияет на производительность/симуляцию.
	bool					keepRunningPhysics;
};


/*
====================
idAFEntity_WithAttachedHead
[EN] Gibbable AF body with a separately spawned idAFAttachment head attached to
     a neck joint; head follows body, takes damage/hits, can be gibbed separately
     (headshot gore). Used for monsters/NPCs with detachable heads.
[RU] Gibbable AF-тело с отдельной головой idAFAttachment на суставе шеи; голова
     следует за телом, получает урон/импульсы, может быть отдельно оторвана
     (хедшот-гибс). Используется для монстров/NPC с отрываемой головой.
====================
*/
/*
===============================================================================

idAFEntity_WithAttachedHead

===============================================================================
*/

class idAFEntity_WithAttachedHead : public idAFEntity_Gibbable {
public:
	// [EN] Registers idAFEntity_WithAttachedHead in class system for monsters with separate heads. / [RU] Регистрирует idAFEntity_WithAttachedHead в системе классов.
	CLASS_PROTOTYPE( idAFEntity_WithAttachedHead );

	// [EN] Constructor: initializes attached head field before Spawn. / [RU] Конструктор: инициализирует поле головы до Spawn.
							idAFEntity_WithAttachedHead();
	// [EN] Destructor: releases head/body resources. / [RU] Деструктор: освобождает ресурсы головы/тела.
							~idAFEntity_WithAttachedHead();

	// [EN] Spawn: sets up AF body + attached head from spawnArgs (body/head models/joints). / [RU] Spawn: настраивает AF-тело и голову из spawnArgs.
	void					Spawn( void );

	// [EN] Save: saves attached head reference/state and body AF fields into savegame. / [RU] Save: сохраняет ссылку/состояние головы и поля AF-тела в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores attached head and body state from savegame. / [RU] Restore: восстанавливает голову и тело из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] SetupHead: creates/attaches head entity (idAFAttachment) to body joint from spawnArgs, linking model/combat. / [RU] SetupHead: создаёт/прикрепляет голову idAFAttachment к суставу тела из spawnArgs.
	void					SetupHead( void );

	// [EN] Think: updates body physics and attached head animation/sync; drives visible head movement. / [RU] Think: обновляет физику тела и синхронизацию головы; двигает голову.
	virtual void			Think( void );

	// [EN] Hide: hides body and attached head visuals/combat models. / [RU] Hide: скрывает тело и голову/боевые модели.
	virtual void			Hide( void );
	// [EN] Show: shows body and attached head again. / [RU] Show: снова показывает тело и голову.
	virtual void			Show( void );
	/* [EN] ProjectOverlay: forwards damage overlay (blood/soot) to both body and attached head models. [RU] ProjectOverlay: передаёт overlay повреждения на тело и голову. @param origin [EN] Hit origin / [RU] Точка @param dir [EN] Direction / [RU] Направление @param size [EN] Size / [RU] Размер @param material [EN] Overlay material / [RU] Материал */
	virtual void			ProjectOverlay( const idVec3 &origin, const idVec3 &dir, float size, const char *material );

	// [EN] LinkCombat: links both body and head combat models into world for hit detection. / [RU] LinkCombat: добавляет боевые модели тела и головы в мир.
	virtual void			LinkCombat( void );
	// [EN] UnlinkCombat: unlinks body and head combat models from world. / [RU] UnlinkCombat: убирает боевые модели тела и головы из мира.
	virtual void			UnlinkCombat( void );

protected:
	/* [EN] Gib: gibs body and/or head separately when lethal damage occurs; controls head/body dismemberment. [RU] Gib: расчленяет тело/голову при смертельном уроне. @param dir [EN] Direction / [RU] Направление @param damageDefName [EN] Damage def / [RU] Описание урона */
	virtual void			Gib( const idVec3 &dir, const char *damageDefName );

private:
	// [EN] Weak-safe pointer to attached head entity (idAFAttachment); NULL if no head/removed. / [RU] Безопасный указатель на прикреплённую голову; NULL если головы нет.
	idEntityPtr<idAFAttachment>	head;

	/* [EN] Event_Gib: script event handler calling Gib with damageDefName on this body/head entity. [RU] Event_Gib: обработчик события, вызывающий Gib. @param damageDefName [EN] Damage def / [RU] Описание урона */
	void					Event_Gib( const char *damageDefName );
	/* [EN] Event_Activate: activation handler for the entity (trigger/corpse activation); may start physics/ragdoll. [RU] Event_Activate: обработчик активации сущности; может запустить физику/ragdoll. @param activator [EN] Activator / [RU] Активатор */
	void					Event_Activate( idEntity *activator );
};


/*
====================
idAFEntity_Vehicle
[EN] Base AF vehicle: articulated chassis/hinge bodies with player seat, eyes
     joint, steering wheel joint, wheel radius/steer parameters and dust smoke.
     Player uses vehicles in maps; steering/rotation/movement affect vehicle
     handling and what the player sees while driving.
[RU] Базовый AF-транспорт: сочленённое шасси на ограничителях, место игрока,
     сустав глаз, сустав руля, радиус колёс/параметры руления и пыль. Игрок
     использует транспорт на картах; руление/поворот/движение влияют на управление.
====================
*/
/*
===============================================================================

idAFEntity_Vehicle

===============================================================================
*/

class idAFEntity_Vehicle : public idAFEntity_Base {
public:
	// [EN] Registers idAFEntity_Vehicle in class system for vehicle entities. / [RU] Регистрирует idAFEntity_Vehicle в системе классов.
	CLASS_PROTOTYPE( idAFEntity_Vehicle );

	// [EN] Constructor: initializes vehicle fields before Spawn. / [RU] Конструктор: инициализирует поля транспорта до Spawn.
							idAFEntity_Vehicle( void );

	// [EN] Spawn: sets up vehicle AF bodies/constraints, eyes/steering joints, wheel radius and dust smoke from spawnArgs. / [RU] Spawn: настраивает AF-тела/ограничители, суставы глаз/руля, радиус колёс и пыль из spawnArgs.
	void					Spawn( void );
	/* [EN] Use: lets player enter/use this vehicle (attaches camera/controls to vehicle); affects player control/vehicle state. [RU] Use: позволяет игроку сесть/использовать транспорт (камера/управление); влияет на управление и состояние. @param player [EN] Using player / [RU] Игрок */
	void					Use( idPlayer *player );

protected:
	// [EN] Pointer to player currently controlling/using vehicle; NULL if empty. / [RU] Указатель на управляющего игрока; NULL если пусто.
	idPlayer *				player;
	// [EN] Joint handle of vehicle eyes/camera position (driver view). / [RU] Хэндл сустава глаз/камеры водителя.
	jointHandle_t			eyesJoint;
	// [EN] Joint handle of steering wheel visual that rotates with steering. / [RU] Хэндл сустава руля, вращающегося при рулении.
	jointHandle_t			steeringWheelJoint;
	// [EN] Wheel radius in world units for vehicle movement/rotation. / [RU] Радиус колеса в мировых юнитах для движения/поворота.
	float					wheelRadius;
	// [EN] Current steering angle (radians/degrees); affects wheel/steering joints and turning. / [RU] Текущий угол руления; влияет на колёса/руль и поворот.
	float					steerAngle;
	// [EN] Steering speed/turn rate for steering toward input; affects vehicle handling. / [RU] Скорость руления; влияет на управление транспортом.
	float					steerSpeed;
	// [EN] Dust/smoke particle declaration emitted by wheels/movement; visual feedback. / [RU] Объявление частиц пыли от колёс/движения; визуальный эффект.
	const idDeclParticle *	dustSmoke;

	// [EN] GetSteerAngle: computes current steering angle from input/steering state; returned angle used for wheel/steering joints. / [RU] GetSteerAngle: вычисляет текущий угол руления; используется для сустава руля/колёс. / @return [EN] Current steer angle / [RU] Угол руления
	float					GetSteerAngle( void );
};


/*
====================
idAFEntity_VehicleSimple
[EN] Simple AF vehicle using one wheel clip model and four suspension
     constraints/joints/angles; Think updates suspension/wheel visuals and driving
     physics. Used for simple drivable objects.
[RU] Простой AF-транспорт с одной клип-моделью колеса и четырьмя подвесками/
     суставами/углами; Think обновляет подвеску/колёса и физику езды.
====================
*/
/*
===============================================================================

idAFEntity_VehicleSimple

===============================================================================
*/

class idAFEntity_VehicleSimple : public idAFEntity_Vehicle {
public:
	// [EN] Registers idAFEntity_VehicleSimple in class system. / [RU] Регистрирует idAFEntity_VehicleSimple в системе классов.
	CLASS_PROTOTYPE( idAFEntity_VehicleSimple );

	// [EN] Constructor: initializes simple vehicle fields before Spawn. / [RU] Конструктор: инициализирует поля простого транспорта.
							idAFEntity_VehicleSimple( void );
	// [EN] Destructor: frees wheel model/vehicle resources. / [RU] Деструктор: освобождает модель колеса/ресурсы.
							~idAFEntity_VehicleSimple( void );

	// [EN] Spawn: reads simple vehicle spawnArgs, creates wheels/suspension/joints and AF constraints. / [RU] Spawn: читает spawnArgs, создаёт колёса/подвеску/суставы и AF-ограничители.
	void					Spawn( void );
	// [EN] Think: updates simple vehicle wheel rotation/suspension visuals and physics each frame; drives vehicle motion. / [RU] Think: обновляет вращение колёс/подвеску и физику транспорта каждый кадр.
	virtual void			Think( void );

protected:
	// [EN] Wheel clip model shared for simple vehicle wheel collision/visual. / [RU] Клип-модель колеса для коллизии/визуала.
	idClipModel *			wheelModel;
	// [EN] Four suspension constraints connecting wheels to chassis (array size 4). / [RU] Четыре ограничителя подвески колёс к шасси.
	idAFConstraint_Suspension *	suspension[4];
	// [EN] Four wheel joint handles (rotation/visual attachment). / [RU] Четыре хэндла суставов колёс.
	jointHandle_t			wheelJoints[4];
	// [EN] Four wheel rotation angles (radians) updated from driving velocity. / [RU] Четыре угла вращения колёс (радианы).
	float					wheelAngles[4];
};


/*
====================
idAFEntity_VehicleFourWheels
[EN] AF vehicle with four explicit wheel bodies and two steering hinge
     constraints; Think updates wheel rotation/steering and driving physics for a
     four-wheeled vehicle.
[RU] AF-транспорт с четырьмя явными телами колёс и двумя рулевыми шарнирами;
     Think обновляет вращение/руление и физику четырёхколёсного транспорта.
====================
*/
/*
===============================================================================

idAFEntity_VehicleFourWheels

===============================================================================
*/

class idAFEntity_VehicleFourWheels : public idAFEntity_Vehicle {
public:
	// [EN] Registers idAFEntity_VehicleFourWheels in class system. / [RU] Регистрирует idAFEntity_VehicleFourWheels в системе классов.
	CLASS_PROTOTYPE( idAFEntity_VehicleFourWheels );

	// [EN] Constructor: initializes four-wheel vehicle fields before Spawn. / [RU] Конструктор: инициализирует поля четырехколёсного транспорта.
							idAFEntity_VehicleFourWheels( void );

	// [EN] Spawn: creates four wheel bodies, steering hinges, joints and constraints from spawnArgs. / [RU] Spawn: создаёт четыре тела колёс, рулевые шарниры, суставы и ограничители.
	void					Spawn( void );
	// [EN] Think: updates wheel rotation, steering hinge targets and vehicle physics each frame. / [RU] Think: обновляет вращение колёс, цели шарниров и физику транспорта.
	virtual void			Think( void );

protected:
	// [EN] Array of four wheel AF bodies (array size 4). / [RU] Массив четырёх тел колёс.
	idAFBody *				wheels[4];
	// [EN] Array of two steering hinge constraints (front wheels). / [RU] Массив двух рулевых шарниров (передние колёса).
	idAFConstraint_Hinge *	steering[2];
	// [EN] Array of four wheel joint handles. / [RU] Массив четырёх хэндлов суставов колёс.
	jointHandle_t			wheelJoints[4];
	// [EN] Array of four wheel rotation angles. / [RU] Массив четырёх углов вращения колёс.
	float					wheelAngles[4];
};


/*
====================
idAFEntity_VehicleSixWheels
[EN] AF vehicle with six wheel bodies and four steering hinges; Think updates
     rotation/steering/physics for a six-wheeled vehicle.
[RU] AF-транспорт с шестью телами колёс и четырьмя рулевыми шарнирами; Think
     обновляет вращение/руление/физику шестиколёсного транспорта.
====================
*/
/*
===============================================================================

idAFEntity_VehicleSixWheels

===============================================================================
*/

class idAFEntity_VehicleSixWheels : public idAFEntity_Vehicle {
public:
	// [EN] Registers idAFEntity_VehicleSixWheels in class system. / [RU] Регистрирует idAFEntity_VehicleSixWheels в системе классов.
	CLASS_PROTOTYPE( idAFEntity_VehicleSixWheels );

	// [EN] Constructor: initializes six-wheel vehicle fields before Spawn. / [RU] Конструктор: инициализирует поля шестиколёсного транспорта.
							idAFEntity_VehicleSixWheels( void );

	// [EN] Spawn: creates six wheel bodies, four steering hinges, joints/constraints and physics from spawnArgs. / [RU] Spawn: создаёт шесть тел колёс, четыре шарнира, суставы/ограничители и физику.
	void					Spawn( void );
	// [EN] Think: updates six wheel rotations, steering hinges and vehicle physics each frame. / [RU] Think: обновляет вращение шести колёс, руление и физику.
	virtual void			Think( void );

private:
	// [EN] Array of six wheel AF bodies. / [RU] Массив шести тел колёс.
	idAFBody *				wheels[6];
	// [EN] Array of four steering hinge constraints. / [RU] Массив четырёх рулевых шарниров.
	idAFConstraint_Hinge *	steering[4];
	// [EN] Array of six wheel joint handles. / [RU] Массив шести хэндлов суставов колёс.
	jointHandle_t			wheelJoints[6];
	// [EN] Array of six wheel rotation angles. / [RU] Массив шести углов вращения колёс.
	float					wheelAngles[6];
};


/*
====================
idAFEntity_SteamPipe
[EN] AF entity simulating a steam pipe: one AF body (steamBody) pushed by upward/
     directional constant force and emitting a steam particle render entity.
     Think updates force/steam visual; produces steam hazard/effect in maps.
[RU] AF-сущность паровой трубы: одно тело steamBody под действием силы вверх/
     по направлению и эмиссия частиц пара через render entity. Think обновляет
     силу/пар; создаёт паровой эффект/опасность на картах.
====================
*/
/*
===============================================================================

idAFEntity_SteamPipe

===============================================================================
*/

class idAFEntity_SteamPipe : public idAFEntity_Base {
public:
	// [EN] Registers idAFEntity_SteamPipe in class system. / [RU] Регистрирует idAFEntity_SteamPipe в системе классов.
	CLASS_PROTOTYPE( idAFEntity_SteamPipe );

	// [EN] Constructor: initializes steam pipe entity fields before Spawn. / [RU] Конструктор: инициализирует поля паровой трубы.
							idAFEntity_SteamPipe( void );
	// [EN] Destructor: frees steam render entity/force resources. / [RU] Деструктор: освобождает render entity/силу пара.
							~idAFEntity_SteamPipe( void );

	// [EN] Spawn: reads steam pipe spawnArgs, configures AF body, forces and steam render entity (InitSteamRenderEntity). / [RU] Spawn: читает spawnArgs, настраивает AF-тело, силы и render entity пара.
	void					Spawn( void );
	// [EN] Save: saves steam body index, forces and steam render state into savegame. / [RU] Save: сохраняет индекс тела, силы и состояние пара в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores steam pipe physics/force/visual state from savegame. / [RU] Restore: восстанавливает физику/силы/визуал пара из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

	// [EN] Think: updates steam body force/velocity and steam particle emission/visual each frame; creates steam flow. / [RU] Think: обновляет силу/скорость тела и эмиссию/визуал пара каждый кадр; создаёт поток пара.
	virtual void			Think( void );

private:
	// [EN] Index of the AF body representing the steam/pipe body being pushed. / [RU] Индекс AF-тела, представляющего паровое/трубное тело.
	int						steamBody;
	// [EN] Magnitude of steam push force applied to steamBody. / [RU] Величина силы пара, действующей на steamBody.
	float					steamForce;
	// [EN] Upward force component of steam (lift/pressure); affects body movement. / [RU] Восходящая составляющая силы пара; влияет на движение тела.
	float					steamUpForce;
	// [EN] Constant force generator applying steam force to physics. / [RU] Генератор постоянной силы пара для физики.
	idForce_Constant		force;
	// [EN] Render entity used to display steam particles/model; updated by Think. / [RU] Render entity для отображения частиц/модели пара.
	renderEntity_t			steamRenderEntity;
	// [EN] Render-world handle for steam render entity; used to add/update/remove steam visual. / [RU] Хэндл render entity пара в мире рендера.
	qhandle_t				steamModelDefHandle;

	// [EN] InitSteamRenderEntity: creates/configures the steam particle render entity from spawnArgs and adds it to the render world. / [RU] InitSteamRenderEntity: создаёт/настраивает render entity частиц пара из spawnArgs и добавляет в мир.
	void					InitSteamRenderEntity( void );
};


/*
====================
idAFEntity_ClawFourFingers
[EN] AF entity with four hinge fingers (claw): constraints control finger
     rotation; events set finger angle or stop fingers. Used for scripted claw/
     trap animation that grabs/holds things via physics.
[RU] AF-сущность с четырьмя пальцами-шарнирами (коготь): ограничители управляют
     поворотом пальцев; события задают угол/остановку. Используется для скриптовой
     анимации когтя/ловушки, захватывающей объекты физикой.
====================
*/
/*
===============================================================================

idAFEntity_ClawFourFingers

===============================================================================
*/

class idAFEntity_ClawFourFingers : public idAFEntity_Base {
public:
	// [EN] Registers idAFEntity_ClawFourFingers in class system. / [RU] Регистрирует idAFEntity_ClawFourFingers в системе классов.
	CLASS_PROTOTYPE( idAFEntity_ClawFourFingers );

	// [EN] Constructor: initializes claw entity fields before Spawn. / [RU] Конструктор: инициализирует поля когтя.
							idAFEntity_ClawFourFingers( void );

	// [EN] Spawn: creates claw AF body/constraints and four hinge fingers from spawnArgs. / [RU] Spawn: создаёт AF-тело/ограничители когтя и четыре шарнирных пальца.
	void					Spawn( void );
	// [EN] Save: saves hinge finger constraint state/angles into savegame. / [RU] Save: сохраняет состояние/углы шарниров пальцев в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: restores claw finger constraints/angles from savegame. / [RU] Restore: восстанавливает ограничители/углы пальцев из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );

private:
	// [EN] Array of four hinge constraints for the claw fingers. / [RU] Массив четырёх шарниров пальцев когтя.
	idAFConstraint_Hinge *	fingers[4];

	/* [EN] Event_SetFingerAngle: script event setting target angle of claw finger hinges (open/close); moves claw fingers. [RU] Event_SetFingerAngle: скриптовое событие задания угла пальцев (открыть/закрыть); двигает коготь. @param angle [EN] Target angle / [RU] Целевой угол */
	void					Event_SetFingerAngle( float angle );
	// [EN] Event_StopFingers: script event stopping claw finger hinge motion at current angle. / [RU] Event_StopFingers: скриптовое событие остановки шарниров пальцев.
	void					Event_StopFingers( void );
};

// [EN] End of AF entity header include guard. / [RU] Конец стража включения заголовка AF-сущностей.
#endif /* !__GAME_AFENTITY_H__ */
