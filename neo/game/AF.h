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

// [EN] Include guard: this header is included only once per translation unit.
// [RU] Защита от повторного включения: заголовок подключается один раз на единицу трансляции.
#ifndef __GAME_AF_H__
#define __GAME_AF_H__


// [EN] Translation of the section banner: articulated figure controller.
// [RU] Перевод баннера секции: контроллер сочленённых фигур.
/*
===============================================================================

  Articulated figure controller.

===============================================================================
*/

// [EN] jointConversion_t: links a skeletal-model joint to an AF body.
// [RU] jointConversion_t: связывает сустав скелетной модели с телом AF.
typedef struct jointConversion_s {
// [EN] bodyId: index of the AF body in the physics object.
// [RU] bodyId: индекс тела AF в физическом объекте (комментарий оригинала: id тела).
	int						bodyId;				// id of the body
// [EN] jointHandle: joint modified by this body.
// [RU] jointHandle: сустав, изменяемый этим телом (комментарий оригинала).
	jointHandle_t			jointHandle;		// handle of joint this body modifies
// [EN] jointMod: what is modified: joint axis, origin or both.
// [RU] jointMod: что изменяется: ось, позиция сустава или и то и другое (комментарий оригинала).
	AFJointModType_t		jointMod;			// modify joint axis, origin or both
// [EN] jointBodyOrigin: body origin relative to the joint.
// [RU] jointBodyOrigin: позиция тела относительно сустава (комментарий оригинала).
	idVec3					jointBodyOrigin;	// origin of body relative to joint
// [EN] jointBodyAxis: body orientation relative to the joint.
// [RU] jointBodyAxis: ориентация тела относительно сустава (комментарий оригинала).
	idMat3					jointBodyAxis;		// axis of body relative to joint
} jointConversion_t;

// [EN] afTouch_t: one contact between an AF body and another entity.
// [RU] afTouch_t: один контакт тела AF с другой сущностью.
typedef struct afTouch_s {
// [EN] touchedEnt: the other entity.
// [RU] touchedEnt: другая сущность.
	idEntity *				touchedEnt;
// [EN] touchedClipModel: its clip model.
// [RU] touchedClipModel: её клип-модель.
	idClipModel *			touchedClipModel;
// [EN] touchedByBody: the AF body that touched it.
// [RU] touchedByBody: тело AF, которое коснулось.
	idAFBody *				touchedByBody;
} afTouch_t;

// [EN] idAF: articulated-figure controller; it loads an .af declaration, drives idPhysics_AF from the animation and syncs the result back to the skeleton.
// [RU] idAF: контроллер сочленённой фигуры; загружает объявление .af, управляет idPhysics_AF по анимации и передаёт результат обратно в скелет.
class idAF {
public:
// [EN] Constructor.
// [RU] Конструктор.
							idAF( void );
// [EN] Destructor.
// [RU] Деструктор.
							~idAF( void );

// [EN] Save: writes the controller state.
// [RU] Save: записывает состояние контроллера.
// @param savefile [EN] save writer / [RU] писатель сохранения
	void					Save( idSaveGame *savefile ) const;
// [EN] Restore: reads the controller state.
// [RU] Restore: читает состояние контроллера.
// @param savefile [EN] save reader / [RU] читатель сохранения
	void					Restore( idRestoreGame *savefile );

// [EN] SetAnimator: sets the animator used to read the skeleton.
// [RU] SetAnimator: задаёт аниматор для чтения скелета.
// @param a [EN] animator / [RU] аниматор
	void					SetAnimator( idAnimator *a ) { animator = a; }
// [EN] Load: loads an .af declaration and creates bodies/constraints.
// [RU] Load: загружает объявление .af и создаёт тела и ограничения.
// @param ent [EN] owning entity / [RU] сущность-владелец
// @param fileName [EN] name of the .af declaration / [RU] имя объявления .af
// @return [EN] true on success / [RU] true при успехе
	bool					Load( idEntity *ent, const char *fileName );
// [EN] IsLoaded: true if an .af file was loaded and an entity is set.
// [RU] IsLoaded: true, если .af загружен и сущность задана.
// @return [EN] true if usable / [RU] true, если можно использовать
	bool					IsLoaded( void ) const { return isLoaded && self != NULL; }
// [EN] GetName: name of the loaded .af.
// [RU] GetName: имя загруженного .af.
// @return [EN] name string / [RU] строка имени
	const char *			GetName( void ) const { return name.c_str(); }
// [EN] SetupPose: moves the AF to the pose of the animation at `time`.
// [RU] SetupPose: ставит AF в позу анимации на момент `time`.
// @param ent [EN] entity / [RU] сущность
// @param time [EN] game time in ms / [RU] игровое время в мс
	void					SetupPose( idEntity *ent, int time );
// [EN] ChangePose: updates the AF to a new animation pose.
// [RU] ChangePose: обновляет AF под новую позу анимации.
// @param ent [EN] entity / [RU] сущность
// @param time [EN] game time in ms / [RU] игровое время в мс
	void					ChangePose( idEntity *ent, int time );
// [EN] EntitiesTouchingAF: fills touchList with entities the AF touches.
// [RU] EntitiesTouchingAF: заполняет touchList сущностями, которых касается AF.
// @param touchList [EN] output array of contacts / [RU] выходной массив контактов
// @return [EN] number of contacts / [RU] число контактов
	int						EntitiesTouchingAF( afTouch_t touchList[ MAX_GENTITIES ] ) const;
// [EN] Start: starts the AF simulation from the current animation pose.
// [RU] Start: запускает симуляцию AF с текущей позы анимации.
	void					Start( void );
// [EN] StartFromCurrentPose: starts from the pose currently shown, inheriting velocity for a while.
// [RU] StartFromCurrentPose: запускает с текущей показанной позы, наследуя скорость на заданное время.
// @param inheritVelocityTime [EN] how long to inherit velocity, in ms / [RU] сколько наследовать скорость, в мс
	void					StartFromCurrentPose( int inheritVelocityTime );
// [EN] Stop: stops the simulation.
// [RU] Stop: останавливает симуляцию.
	void					Stop( void );
// [EN] Rest: puts the AF to rest (sleeps) if possible.
// [RU] Rest: по возможности укладывает AF в покой (сон).
	void					Rest( void );
// [EN] IsActive: true while the AF physics is running.
// [RU] IsActive: true, пока физика AF работает.
// @return [EN] true if active / [RU] true, если активна
	bool					IsActive( void ) const { return isActive; }
// [EN] SetConstraintPosition: moves a constraint by name (debug/editor use).
// [RU] SetConstraintPosition: сдвигает ограничение по имени (отладка/редактор).
// @param name [EN] constraint name / [RU] имя ограничения
// @param pos [EN] new position / [RU] новая позиция
	void					SetConstraintPosition( const char *name, const idVec3 &pos );

// [EN] GetPhysics: access to the AF physics object.
// [RU] GetPhysics: доступ к физическому объекту AF.
// @return [EN] physics object / [RU] физический объект
	idPhysics_AF *			GetPhysics( void ) { return &physicsObj; }
// [EN] GetPhysics const: same, read-only.
// [RU] GetPhysics const: то же, только для чтения.
// @return [EN] physics object / [RU] физический объект
	const idPhysics_AF *	GetPhysics( void ) const { return &physicsObj; }
// [EN] GetBounds: world bounds of the AF.
// [RU] GetBounds: мировые габариты AF.
// @return [EN] bounds / [RU] габариты
	idBounds				GetBounds( void ) const;
// [EN] UpdateAnimation: copies the simulated bodies back into the skeleton.
// [RU] UpdateAnimation: переносит смоделированные тела обратно в скелет.
// @return [EN] true if the animation was updated / [RU] true, если анимация обновлена
	bool					UpdateAnimation( void );

// [EN] GetPhysicsToVisualTransform: transform from the physics object to the visual model.
// [RU] GetPhysicsToVisualTransform: преобразование от физического объекта к визуальной модели.
// @param origin [EN] receives the origin / [RU] сюда записывается позиция
// @param axis [EN] receives the axis / [RU] сюда записывается ориентация
	void					GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) const;
// [EN] GetImpactInfo: fills contact info for a point.
// [RU] GetImpactInfo: заполняет сведения о контакте для точки.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] contact point / [RU] точка контакта
// @param info [EN] output info / [RU] выходные сведения
	void					GetImpactInfo( idEntity *ent, int id, const idVec3 &point, impactInfo_t *info );
// [EN] ApplyImpulse: applies an impulse at a point.
// [RU] ApplyImpulse: применяет импульс в точке.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] application point / [RU] точка приложения
// @param impulse [EN] impulse vector / [RU] вектор импульса
	void					ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
// [EN] AddForce: applies a force at a point.
// [RU] AddForce: применяет силу в точке.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] application point / [RU] точка приложения
// @param force [EN] force vector / [RU] вектор силы
	void					AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force );
// [EN] BodyForClipModelId: maps a clip model id to an AF body index.
// [RU] BodyForClipModelId: сопоставляет id клип-модели индексу тела AF.
// @param id [EN] clip model id / [RU] id клип-модели
// @return [EN] body index / [RU] индекс тела
	int						BodyForClipModelId( int id ) const;

// [EN] SaveState: writes the AF state into a dictionary (used by save games).
// [RU] SaveState: записывает состояние AF в словарь (для сохранений).
// @param args [EN] destination dictionary / [RU] словарь-приёмник
	void					SaveState( idDict &args ) const;
// [EN] LoadState: reads the AF state from a dictionary.
// [RU] LoadState: читает состояние AF из словаря.
// @param args [EN] source dictionary / [RU] словарь-источник
	void					LoadState( const idDict &args );

// [EN] AddBindConstraints: adds constraints binding the AF to the entity.
// [RU] AddBindConstraints: добавляет ограничения, привязывающие AF к сущности.
	void					AddBindConstraints( void );
// [EN] RemoveBindConstraints: removes them again.
// [RU] RemoveBindConstraints: снова удаляет их.
	void					RemoveBindConstraints( void );

// [EN] protected: state of the controller.
// [RU] protected: состояние контроллера.
protected:
// [EN] name: name of the loaded .af file.
// [RU] name: имя загруженного .af файла (комментарий оригинала).
	idStr					name;				// name of the loaded .af file
// [EN] physicsObj: the articulated figure physics.
// [RU] physicsObj: физика сочленённой фигуры (комментарий оригинала).
	idPhysics_AF			physicsObj;			// articulated figure physics
// [EN] self: entity using the animated model.
// [RU] self: сущность, использующая анимированную модель (комментарий оригинала).
	idEntity *				self;				// entity using the animated model
// [EN] animator: animator of that entity.
// [RU] animator: аниматор этой сущности (комментарий оригинала).
	idAnimator *			animator;			// animator on entity
// [EN] modifiedAnim: animation being modified.
// [RU] modifiedAnim: изменяемая анимация (комментарий оригинала).
	int						modifiedAnim;		// anim to modify
// [EN] baseOrigin: offset of the base body relative to the skeletal model origin.
// [RU] baseOrigin: смещение базового тела относительно начала скелетной модели (комментарий оригинала).
	idVec3					baseOrigin;			// offset of base body relative to skeletal model origin
// [EN] baseAxis: orientation of the base body relative to the skeletal model origin.
// [RU] baseAxis: ориентация базового тела относительно начала скелетной модели (комментарий оригинала).
	idMat3					baseAxis;			// axis of base body relative to skeletal model origin
// [EN] jointMods: transforms from skeletal joints to AF bodies.
// [RU] jointMods: преобразования от суставов скелета к телам AF (комментарий оригинала).
	idList<jointConversion_t>jointMods;			// list with transforms from skeletal model joints to articulated figure bodies
// [EN] jointBody: for each joint, the nearest AF body.
// [RU] jointBody: для каждого сустава ближайшее тело AF (комментарий оригинала).
	idList<int>				jointBody;			// table to find the nearest articulated figure body for a joint of the skeletal model
// [EN] poseTime: last time the AF was fitted to the animation pose.
// [RU] poseTime: последнее время подгонки AF под позу анимации (комментарий оригинала).
	int						poseTime;			// last time the articulated figure was transformed to reflect the current animation pose
// [EN] restStartTime: time the AF came to rest.
// [RU] restStartTime: время, когда AF успокоилась (комментарий оригинала).
	int						restStartTime;		// time the articulated figure came to rest
// [EN] isLoaded: true when the .af is properly loaded.
// [RU] isLoaded: true, когда .af корректно загружен (комментарий оригинала).
	bool					isLoaded;			// true when the articulated figure is properly loaded
// [EN] isActive: true if the physics is active.
// [RU] isActive: true, если физика активна (комментарий оригинала).
	bool					isActive;			// true if the articulated figure physics is active
// [EN] hasBindConstraints: true if bind constraints were added.
// [RU] hasBindConstraints: true, если связывающие ограничения добавлены (комментарий оригинала).
	bool					hasBindConstraints;	// true if the bind constraints have been added

// [EN] protected helpers.
// [RU] protected-помощники.
protected:
// [EN] SetBase: makes one body the base of the figure.
// [RU] SetBase: делает одно тело базой фигуры.
// @param body [EN] base body / [RU] базовое тело
// @param joints [EN] skeleton joints / [RU] суставы скелета
	void					SetBase( idAFBody *body, const idJointMat *joints );
// [EN] AddBody: adds a body linked to a skeleton joint.
// [RU] AddBody: добавляет тело, связанное с суставом скелета.
// @param body [EN] body to add / [RU] добавляемое тело
// @param joints [EN] skeleton joints / [RU] суставы скелета
// @param jointName [EN] name of the joint / [RU] имя сустава
// @param mod [EN] what the body modifies / [RU] что изменяет тело
	void					AddBody( idAFBody *body, const idJointMat *joints, const char *jointName, const AFJointModType_t mod );

// [EN] LoadBody: creates one body from an .af declaration.
// [RU] LoadBody: создаёт одно тело из объявления .af.
// @param fb [EN] body declaration / [RU] объявление тела
// @param joints [EN] skeleton joints / [RU] суставы скелета
// @return [EN] true on success / [RU] true при успехе
	bool					LoadBody( const idDeclAF_Body *fb, const idJointMat *joints );
// [EN] LoadConstraint: creates one constraint from an .af declaration.
// [RU] LoadConstraint: создаёт одно ограничение из объявления .af.
// @param fc [EN] constraint declaration / [RU] объявление ограничения
// @return [EN] true on success / [RU] true при успехе
	bool					LoadConstraint( const idDeclAF_Constraint *fc );

// [EN] TestSolid: checks whether the AF starts inside solid geometry.
// [RU] TestSolid: проверяет, не начинается ли AF внутри твёрдой геометрии.
// @return [EN] true if stuck in solid / [RU] true, если застряла в твёрдом
	bool					TestSolid( void ) const;
};

// [EN] End of the include guard.
// [RU] Конец защиты от повторного включения.
#endif /* !__GAME_AF_H__ */
