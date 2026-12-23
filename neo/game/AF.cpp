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

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../idlib/precompiled.h"
// [EN] End of the precompiled part.
// [RU] Конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: gameLocal, entities, animator, physics and AF declarations.
// [RU] Заголовок игры: gameLocal, сущности, аниматор, физика и объявления AF.
#include "Game_local.h"


// [EN] Translation of the section banner: articulated figure controller.
// [RU] Перевод баннера секции: контроллер сочленённых фигур.
/*
===============================================================================

  Articulated figure controller.

===============================================================================
*/
// [EN] ARTICULATED_FIGURE_ANIM: animation used to write the simulated pose back to the skeleton.
// [RU] ARTICULATED_FIGURE_ANIM: анимация, в которую записывается смоделированная поза скелета.
#define ARTICULATED_FIGURE_ANIM		"af_pose"
// [EN] POSE_BOUNDS_EXPANSION: safety margin added to the pose bounds.
// [RU] POSE_BOUNDS_EXPANSION: запас, добавляемый к габаритам позы.
#define POSE_BOUNDS_EXPANSION		5.0f

/*
================
idAF::idAF
================
*/
// [EN] idAF constructor: everything unloaded and inactive.
// [RU] Конструктор idAF: всё не загружено и неактивно.
idAF::idAF( void ) {
// [EN] self: owning entity.
// [RU] self: сущность-владелец.
	self = NULL;
// [EN] animator: its animator.
// [RU] animator: её аниматор.
	animator = NULL;
// [EN] modifiedAnim: animation index being modified.
// [RU] modifiedAnim: индекс изменяемой анимации.
	modifiedAnim = 0;
// [EN] baseOrigin/baseAxis: frame of the base body.
// [RU] baseOrigin/baseAxis: система базового тела.
	baseOrigin.Zero();
	baseAxis.Identity();
// [EN] poseTime/restStartTime: -1 means "not yet".
// [RU] poseTime/restStartTime: -1 означает «ещё не было».
	poseTime = -1;
	restStartTime = -1;
// [EN] Loaded/active/bind-constraints flags.
// [RU] Флаги загруженности, активности и связывающих ограничений.
	isLoaded = false;
	isActive = false;
	hasBindConstraints = false;
}

/*
================
idAF::~idAF
================
*/
// [EN] idAF destructor: the physics object frees itself.
// [RU] Деструктор idAF: физический объект освобождается сам.
idAF::~idAF( void ) {
}

/*
================
idAF::Save
================
*/
// [EN] Save: writes the controller state (the animation is implicit, bodies are saved by physicsObj).
// [RU] Save: записывает состояние контроллера (анимация неявна, тела сохраняет physicsObj).
// @param savefile [EN] save writer / [RU] писатель сохранения
void idAF::Save( idSaveGame *savefile ) const {
	savefile->WriteObject( self );
	savefile->WriteString( GetName() );
	savefile->WriteBool( hasBindConstraints );
	savefile->WriteVec3( baseOrigin );
	savefile->WriteMat3( baseAxis );
	savefile->WriteInt( poseTime );
	savefile->WriteInt( restStartTime );
	savefile->WriteBool( isLoaded );
	savefile->WriteBool( isActive );
	savefile->WriteStaticObject( physicsObj );
}

/*
================
idAF::Restore
================
*/
// [EN] Restore: reads the state and rebuilds the AF from the .af declaration.
// [RU] Restore: читает состояние и заново строит AF по объявлению .af.
// @param savefile [EN] save reader / [RU] читатель сохранения
void idAF::Restore( idRestoreGame *savefile ) {
// [EN] Entity reference (through a cast, see SaveGame.h).
// [RU] Ссылка на сущность (через приведение, см. SaveGame.h).
	savefile->ReadObject( reinterpret_cast<idClass *&>( self ) );
// [EN] Name of the .af file.
// [RU] Имя файла .af.
	savefile->ReadString( name );
	savefile->ReadBool( hasBindConstraints );
	savefile->ReadVec3( baseOrigin );
	savefile->ReadMat3( baseAxis );
	savefile->ReadInt( poseTime );
	savefile->ReadInt( restStartTime );
	savefile->ReadBool( isLoaded );
	savefile->ReadBool( isActive );

// [EN] Animator and animation are re-resolved from the entity below.
// [RU] Аниматор и анимация заново находятся по сущности ниже.
	animator = NULL;
	modifiedAnim = 0;

// [EN] Rebind to the entity and reload the .af.
// [RU] Заново привязаться к сущности и перезагрузить .af.
	if ( self ) {
		SetAnimator( self->GetAnimator() );
// [EN] Reload bodies and constraints from the declaration.
// [RU] Заново загрузить тела и ограничения из объявления.
		Load( self, name );
// [EN] Restore the bind constraints if they existed.
// [RU] Восстановить связывающие ограничения, если они были.
		if ( hasBindConstraints ) {
			AddBindConstraints();
		}
	}

// [EN] Then restore the physics state itself.
// [RU] Затем восстановить само физическое состояние.
	savefile->ReadStaticObject( physicsObj );

// [EN] Put the figure back into the world if it was active.
// [RU] Вернуть фигуру в мир, если она была активна.
	if ( self ) {
// [EN] Active: the skeleton must be driven by the AF again.
// [RU] Активна: скелет снова должен управляться AF.
		if ( isActive ) {
// [EN] Original comment: clear all animations.
// [RU] Комментарий оригинала: очистить все анимации.
			// clear all animations
// [EN] Stop the animator and reset joints.
// [RU] Остановить аниматор и сбросить суставы.
			animator->ClearAllAnims( gameLocal.time, 0 );
			animator->ClearAllJoints();

// [EN] Original comment: switch to articulated figure physics.
// [RU] Комментарий оригинала: переключиться на физику сочленённой фигуры.
			// switch to articulated figure physics
// [EN] Make the entity use the AF physics object.
// [RU] Заставить сущность использовать физический объект AF.
			self->RestorePhysics( &physicsObj );
// [EN] And make it collide again.
// [RU] И снова включить столкновения.
			physicsObj.EnableClip();
		}
// [EN] Finally write the pose into the skeleton.
// [RU] Наконец записать позу в скелет.
		UpdateAnimation();
	}
}

/*
================
idAF::UpdateAnimation
================
*/
// [EN] UpdateAnimation: copies the simulated AF pose into the animator.
// [RU] UpdateAnimation: переносит смоделированную позу AF в аниматор.
// @return [EN] true if the pose was written / [RU] true, если поза записана
bool idAF::UpdateAnimation( void ) {
// [EN] i: joint conversion index.
// [RU] i: индекс преобразования суставов.
	int i;
// [EN] Temporary world/local origins and axes.
// [RU] Временные мировые/локальные позиции и оси.
	idVec3 origin, renderOrigin, bodyOrigin;
// [EN] axis/renderAxis/bodyAxis: orientation of the joint, the model and the body.
// [RU] axis/renderAxis/bodyAxis: ориентация сустава, модели и тела.
	idMat3 axis, renderAxis, bodyAxis;
// [EN] renderEntity: render entity of the owner.
// [RU] renderEntity: render entity владельца.
	renderEntity_t *renderEntity;

// [EN] Not loaded: nothing to update.
// [RU] Не загружено: обновлять нечего.
	if ( !IsLoaded() ) {
		return false;
	}

// [EN] Not active: the animation is not driven by the AF.
// [RU] Не активно: анимацией управляет не AF.
	if ( !IsActive() ) {
		return false;
	}

// [EN] The render entity gives the model frame.
// [RU] Render entity даёт систему модели.
	renderEntity = self->GetRenderEntity();
	if ( !renderEntity ) {
		return false;
	}

// [EN] If the AF is at rest and has been since the last update, skip the work.
// [RU] Если AF в покое и была в нём с прошлого обновления, пропустить работу.
	if ( physicsObj.IsAtRest() ) {
// [EN] Same rest timestamp: nothing changed.
// [RU] Та же метка покоя: ничего не изменилось.
		if ( restStartTime == physicsObj.GetRestStartTime() ) {
			return false;
		}
// [EN] New rest timestamp: remember it and update once.
// [RU] Новая метка покоя: запомнить и обновить один раз.
		restStartTime = physicsObj.GetRestStartTime();
	}

// [EN] Original comment (below): get the render position.
// [RU] Комментарий оригинала (ниже): получить позицию рендера.
	// get the render position
// [EN] Frame of the base body (body 0): origin and axis.
// [RU] Система базового тела (тело 0): позиция и ось.
	origin = physicsObj.GetOrigin( 0 );
	axis = physicsObj.GetAxis( 0 );
// [EN] Undo the base transform to get the model frame.
// [RU] Отменить преобразование базы, чтобы получить систему модели.
	renderAxis = baseAxis.Transpose() * axis;
	renderOrigin = origin - baseOrigin * renderAxis;

// [EN] Original comment: create an animation frame which reflects the current pose of the articulated figure.
// [RU] Комментарий оригинала: создать кадр анимации, отражающий текущую позу сочленённой фигуры.
	// create an animation frame which reflects the current pose of the articulated figure
// [EN] Begin collecting joint modifications.
// [RU] Начать сбор изменений суставов.
	animator->InitAFPose();
// [EN] For each joint/body link.
// [RU] Для каждой связи сустав-тело.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] Original comment: check for the origin joint (it is the base, handled separately).
// [RU] Комментарий оригинала: проверить сустав origin (это база, обрабатывается отдельно).
		// check for the origin joint
// [EN] Joint 0 is the origin: skip it.
// [RU] Сустав 0 — начало координат: пропустить.
		if ( jointMods[i].jointHandle == 0 ) {
			continue;
		}
// [EN] World frame of the body.
// [RU] Мировая система тела.
		bodyOrigin = physicsObj.GetOrigin( jointMods[i].bodyId );
		bodyAxis = physicsObj.GetAxis( jointMods[i].bodyId );
// [EN] Convert the body axis into the joint's local space.
// [RU] Перевести ось тела в локальное пространство сустава.
		axis = jointMods[i].jointBodyAxis.Transpose() * ( bodyAxis * renderAxis.Transpose() );
// [EN] Convert the body origin into the model space (relative to the render origin).
// [RU] Перевести позицию тела в пространство модели (относительно начала рендера).
		origin = ( bodyOrigin - jointMods[i].jointBodyOrigin * axis - renderOrigin ) * renderAxis.Transpose();
// [EN] Register the modification for this joint.
// [RU] Зарегистрировать изменение для этого сустава.
		animator->SetAFPoseJointMod( jointMods[i].jointHandle, jointMods[i].jointMod, axis, origin );
	}
// [EN] Finish the AF pose: apply it to modifiedAnim with slightly expanded bounds at the current time.
// [RU] Завершить позу AF: применить её к modifiedAnim с чуть расширенными габаритами на текущем времени.
	animator->FinishAFPose( modifiedAnim, GetBounds().Expand( POSE_BOUNDS_EXPANSION ), gameLocal.time );
// [EN] Full weight: the AF pose completely overrides the animation.
// [RU] Полный вес: поза AF полностью перекрывает анимацию.
	animator->SetAFPoseBlendWeight( 1.0f );

	return true;
}

/*
================
// [EN] Original documentation: returns bounds for the current pose.
// [RU] Исходная документация: возвращает габариты для текущей позы.
idAF::GetBounds

  returns bounds for the current pose
================
*/
// [EN] GetBounds: world-space bounds of all bodies in the current pose.
// [RU] GetBounds: мировые габариты всех тел в текущей позе.
// @return [EN] bounds / [RU] габариты
idBounds idAF::GetBounds( void ) const {
// [EN] i: joint conversion index.
// [RU] i: индекс преобразования суставов.
	int i;
// [EN] body: current body.
// [RU] body: текущее тело.
	idAFBody *body;
// [EN] Temporary origins and axes.
// [RU] Временные позиции и оси.
	idVec3 origin, entityOrigin;
	idMat3 axis, entityAxis;
// [EN] bounds: accumulated result / b: bounds of one body.
// [RU] bounds: накопленный результат / b: габариты одного тела.
	idBounds bounds, b;

// [EN] Start empty.
// [RU] Начать с пустого.
	bounds.Clear();

// [EN] Original comment: get model base transform.
// [RU] Комментарий оригинала: получить базовое преобразование модели.
	// get model base transform
// [EN] Base body frame.
// [RU] Система базового тела.
	origin = physicsObj.GetOrigin( 0 );
	axis = physicsObj.GetAxis( 0 );

// [EN] Model frame derived from it.
// [RU] Система модели, выведенная из неё.
	entityAxis = baseAxis.Transpose() * axis;
	entityOrigin = origin - baseOrigin * entityAxis;

// [EN] Original comment: get bounds relative to base.
// [RU] Комментарий оригинала: получить габариты относительно базы.
	// get bounds relative to base
// [EN] For each linked body.
// [RU] Для каждого связанного тела.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] The body record.
// [RU] Запись тела.
		body = physicsObj.GetBody( jointMods[i].bodyId );
// [EN] Body origin in model space.
// [RU] Позиция тела в пространстве модели.
		origin = ( body->GetWorldOrigin() - entityOrigin ) * entityAxis.Transpose();
// [EN] Body axis in model space.
// [RU] Ось тела в пространстве модели.
		axis = body->GetWorldAxis() * entityAxis.Transpose();
// [EN] Bounds of the body's clip model transformed into model space.
// [RU] Габариты клип-модели тела, переведённые в пространство модели.
		b.FromTransformedBounds( body->GetClipModel()->GetBounds(), origin, axis );

// [EN] Union with the result.
// [RU] Объединить с результатом.
		bounds += b;
	}

	return bounds;
}

// [EN] Original documentation: transforms the articulated figure to match the current animation pose of the given entity.
// [RU] Исходная документация: ставит сочленённую фигуру в позу текущей анимации заданной сущности.
/*
================
idAF::SetupPose

  Transforms the articulated figure to match the current animation pose of the given entity.
================
*/
// [EN] SetupPose: moves every AF body to the animation pose; does nothing while the AF itself drives the physics.
// [RU] SetupPose: двигает каждое тело AF в позу анимации; ничего не делает, пока физикой управляет сам AF.
// @param ent [EN] entity / [RU] сущность
// @param time [EN] game time in ms / [RU] игровое время в мс
void idAF::SetupPose( idEntity *ent, int time ) {
// [EN] i: joint conversion index.
// [RU] i: индекс преобразования суставов.
	int i;
// [EN] body: current body.
// [RU] body: текущее тело.
	idAFBody *body;
// [EN] origin/axis: joint transform.
// [RU] origin/axis: трансформация сустава.
	idVec3 origin;
	idMat3 axis;
// [EN] animatorPtr: animator of the entity.
// [RU] animatorPtr: аниматор сущности.
	idAnimator *animatorPtr;
// [EN] renderEntity: its render entity.
// [RU] renderEntity: его render entity.
	renderEntity_t *renderEntity;

// [EN] Needs a loaded AF and an entity.
// [RU] Нужны загруженный AF и сущность.
	if ( !IsLoaded() || !ent ) {
		return;
	}

// [EN] And an animator.
// [RU] И аниматор.
	animatorPtr = ent->GetAnimator();
	if ( !animatorPtr ) {
		return;
	}

// [EN] And a render entity.
// [RU] И render entity.
	renderEntity = ent->GetRenderEntity();
	if ( !renderEntity ) {
		return;
	}

// [EN] Original comment: if the animation is driven by the physics.
// [RU] Комментарий оригинала: если анимацией управляет физика.
	// if the animation is driven by the physics
// [EN] In that case the physics is authoritative: do not overwrite it from the animation.
// [RU] В этом случае главенствует физика: не перезаписывать её из анимации.
	if ( self->GetPhysics() == &physicsObj ) {
		return;
	}

// [EN] Original comment: if the pose was already updated this frame.
// [RU] Комментарий оригинала: если поза уже обновлялась в этом кадре.
	// if the pose was already updated this frame
// [EN] Same timestamp: already done.
// [RU] Та же метка времени: уже сделано.
	if ( poseTime == time ) {
		return;
	}
// [EN] Remember the time.
// [RU] Запомнить время.
	poseTime = time;

// [EN] For each linked body: read the joint transform and write it into the body.
// [RU] Для каждого связанного тела: прочитать трансформацию сустава и записать её в тело.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] The body.
// [RU] Тело.
		body = physicsObj.GetBody( jointMods[i].bodyId );
// [EN] The joint's local transform at `time`.
// [RU] Локальная трансформация сустава на момент `time`.
		animatorPtr->GetJointTransform( jointMods[i].jointHandle, time, origin, axis );
// [EN] Body origin = render origin + (joint origin + offset) rotated into world space.
// [RU] Позиция тела = позиция рендера + (позиция сустава + смещение), повёрнутые в мир.
		body->SetWorldOrigin( renderEntity->origin + ( origin + jointMods[i].jointBodyOrigin * axis ) * renderEntity->axis );
// [EN] Body orientation = joint-to-body axis * joint axis * render axis.
// [RU] Ориентация тела = ось сустав-тело * ось сустава * ось рендера.
		body->SetWorldAxis( jointMods[i].jointBodyAxis * axis * renderEntity->axis );
	}

// [EN] If the AF is active, its clip models must move with the bodies.
// [RU] Если AF активна, её клип-модели должны двигаться вместе с телами.
	if ( isActive ) {
// [EN] Recompute world-space clip model positions.
// [RU] Пересчитать мировые позиции клип-моделей.
		physicsObj.UpdateClipModels();
	}
}

/*
================
// [EN] Original documentation: change the articulated figure to match the current animation pose of the given entity and set the velocity relative to the previous pose.
// [RU] Исходная документация: поставить фигуру в позу текущей анимации сущности и задать скорость относительно предыдущей позы.
idAF::ChangePose

   Change the articulated figure to match the current animation pose of the given entity
   and set the velocity relative to the previous pose.
================
*/
// [EN] ChangePose: like SetupPose, but also estimates each body's linear velocity from the movement since the previous pose.
// [RU] ChangePose: как SetupPose, но ещё оценивает линейную скорость каждого тела по перемещению с прошлой позы.
// @param ent [EN] entity / [RU] сущность
// @param time [EN] game time in ms / [RU] игровое время в мс
void idAF::ChangePose( idEntity *ent, int time ) {
// [EN] i: joint conversion index.
// [RU] i: индекс преобразования суставов.
	int i;
// [EN] invDelta: 1 / seconds since the previous pose.
// [RU] invDelta: 1 / секунды с прошлой позы.
	float invDelta;
// [EN] body: current body.
// [RU] body: текущее тело.
	idAFBody *body;
// [EN] origin/lastOrigin: new and old body positions.
// [RU] origin/lastOrigin: новая и старая позиции тела.
	idVec3 origin, lastOrigin;
// [EN] axis: joint orientation.
// [RU] axis: ориентация сустава.
	idMat3 axis;
// [EN] animatorPtr: animator of the entity.
// [RU] animatorPtr: аниматор сущности.
	idAnimator *animatorPtr;
// [EN] renderEntity: its render entity.
// [RU] renderEntity: его render entity.
	renderEntity_t *renderEntity;

// [EN] Same guards as SetupPose.
// [RU] Те же проверки, что в SetupPose.
	if ( !IsLoaded() || !ent ) {
		return;
	}

	animatorPtr = ent->GetAnimator();
	if ( !animatorPtr ) {
		return;
	}

	renderEntity = ent->GetRenderEntity();
	if ( !renderEntity ) {
		return;
	}

// [EN] Physics-driven: do not touch.
// [RU] Управляется физикой: не трогать.
	// if the animation is driven by the physics
	if ( self->GetPhysics() == &physicsObj ) {
		return;
	}

// [EN] Already updated this frame.
// [RU] Уже обновлено в этом кадре.
	// if the pose was already updated this frame
	if ( poseTime == time ) {
		return;
	}
// [EN] Time since the previous pose in seconds, inverted.
// [RU] Время с прошлой позы в секундах, обратное.
	invDelta = 1.0f / MS2SEC( time - poseTime );
// [EN] Update the timestamp.
// [RU] Обновить метку времени.
	poseTime = time;

// [EN] For each linked body: move it, then set its velocity from the displacement.
// [RU] Для каждого связанного тела: переместить его, затем задать скорость по перемещению.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] The body.
// [RU] Тело.
		body = physicsObj.GetBody( jointMods[i].bodyId );
// [EN] Joint transform at `time`.
// [RU] Трансформация сустава на момент `time`.
		animatorPtr->GetJointTransform( jointMods[i].jointHandle, time, origin, axis );
// [EN] Remember where it was.
// [RU] Запомнить, где оно было.
		lastOrigin = body->GetWorldOrigin();
// [EN] New origin (same formula as SetupPose).
// [RU] Новая позиция (та же формула, что в SetupPose).
		body->SetWorldOrigin( renderEntity->origin + ( origin + jointMods[i].jointBodyOrigin * axis ) * renderEntity->axis );
// [EN] New axis.
// [RU] Новая ось.
		body->SetWorldAxis( jointMods[i].jointBodyAxis * axis * renderEntity->axis );
// [EN] Velocity = displacement / elapsed time.
// [RU] Скорость = перемещение / прошедшее время.
		body->SetLinearVelocity( ( body->GetWorldOrigin() - lastOrigin ) * invDelta );
	}

// [EN] Clip models follow.
// [RU] Клип-модели следуют за телами.
	physicsObj.UpdateClipModels();
}

/*
================
idAF::EntitiesTouchingAF
================
*/
// [EN] EntitiesTouchingAF: finds all foreign entity clip models touched by this AF.
// [RU] EntitiesTouchingAF: находит все чужие клип-модели сущностей, которых касается эта AF.
// @param touchList [EN] output array / [RU] выходной массив
// @return [EN] number of contacts / [RU] число контактов
int idAF::EntitiesTouchingAF( afTouch_t touchList[ MAX_GENTITIES ] ) const {
// [EN] i/j: loops / numClipModels: candidates found.
// [RU] i/j: циклы / numClipModels: найдено кандидатов.
	int i, j, numClipModels;
// [EN] body: current AF body.
// [RU] body: текущее тело AF.
	idAFBody *body;
// [EN] cm: current candidate clip model.
// [RU] cm: текущая клип-модель-кандидат.
	idClipModel *cm;
// [EN] clipModels: all clip models near the AF (stack array).
// [RU] clipModels: все клип-модели рядом с AF (массив в стеке).
	idClipModel *clipModels[ MAX_GENTITIES ];
// [EN] numTouching: contacts found.
// [RU] numTouching: найдено контактов.
	int numTouching;

// [EN] Needs a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return 0;
	}

// [EN] Start with no contacts.
// [RU] Начать без контактов.
	numTouching = 0;
// [EN] Broad phase: all clip models in the AF bounds (-1 = ignore contents).
// [RU] Широкий этап: все клип-модели в габаритах AF (-1 = не смотреть содержимое).
	numClipModels = gameLocal.clip.ClipModelsTouchingBounds( physicsObj.GetAbsBounds(), -1, clipModels, MAX_GENTITIES );

// [EN] Narrow phase, for every linked body.
// [RU] Точный этап, для каждого связанного тела.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] The body.
// [RU] Тело.
		body = physicsObj.GetBody( jointMods[i].bodyId );

// [EN] Against every candidate.
// [RU] Против каждого кандидата.
		for ( j = 0; j < numClipModels; j++ ) {
// [EN] The candidate.
// [RU] Кандидат.
			cm = clipModels[j];

// [EN] Skip empty slots and the entity itself.
// [RU] Пропустить пустые слоты и саму сущность.
			if ( !cm || cm->GetEntity() == self ) {
				continue;
			}

// [EN] Only trace-model clip models can be tested exactly.
// [RU] Точно проверять можно только клип-модели-модели трассировки.
			if ( !cm->IsTraceModel() ) {
				continue;
			}

// [EN] Bounds must overlap first.
// [RU] Сначала должны пересекаться габариты.
			if ( !body->GetClipModel()->GetAbsBounds().IntersectsBounds( cm->GetAbsBounds() ) ) {
				continue;
			}

// [EN] Exact contents test: does the body's clip model overlap the candidate?
// [RU] Точная проверка содержимого: пересекается ли клип-модель тела с кандидатом?
			if ( gameLocal.clip.ContentsModel( body->GetWorldOrigin(), body->GetClipModel(), body->GetWorldAxis(), -1, cm->Handle(), cm->GetOrigin(), cm->GetAxis() ) ) {
// [EN] Contact found: record body, clip model and entity.
// [RU] Контакт найден: записать тело, клип-модель и сущность.
				touchList[ numTouching ].touchedByBody = body;
				touchList[ numTouching ].touchedClipModel = cm;
// [EN] And the entity owning it.
// [RU] И владеющую ею сущность.
				touchList[ numTouching ].touchedEnt  = cm->GetEntity();
// [EN] One more contact.
// [RU] На один контакт больше.
				numTouching++;
// [EN] Clear the slot so the same clip model is not reported twice.
// [RU] Очистить слот, чтобы одна клип-модель не попала дважды.
				clipModels[j] = NULL;
			}
		}
	}

// [EN] Return the number of contacts.
// [RU] Вернуть число контактов.
	return numTouching;
}

/*
================
idAF::BodyForClipModelId
================
*/
// [EN] BodyForClipModelId: converts a clip model id into an AF body index.
// [RU] BodyForClipModelId: превращает id клип-модели в индекс тела AF.
// @param id [EN] clip model id / [RU] id клип-модели
// @return [EN] body index / [RU] индекс тела
int idAF::BodyForClipModelId( int id ) const {
// [EN] Non-negative ids are body indices already.
// [RU] Неотрицательные id уже являются индексами тел.
	if ( id >= 0 ) {
		return id;
	} else {
// [EN] Negative ids encode a joint handle.
// [RU] Отрицательные id кодируют дескриптор сустава.
		id = CLIPMODEL_ID_TO_JOINT_HANDLE( id );
// [EN] If the joint is known, return the body containing it...
// [RU] Если сустав известен, вернуть содержащее его тело...
		if ( id < jointBody.Num() ) {
			return jointBody[id];
		} else {
// [EN] ...otherwise the base body.
// [RU] ...иначе базовое тело.
			return 0;
		}
	}
}

/*
================
idAF::GetPhysicsToVisualTransform
================
*/
// [EN] GetPhysicsToVisualTransform: transform from physics space to model space.
// [RU] GetPhysicsToVisualTransform: преобразование из пространства физики в пространство модели.
// @param origin [EN] receives the origin / [RU] сюда записывается позиция
// @param axis [EN] receives the axis / [RU] сюда записывается ориентация
void idAF::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) const {
// [EN] The inverse of the base transform.
// [RU] Обратное базовое преобразование.
	origin = - baseOrigin;
	axis = baseAxis.Transpose();
}

/*
================
idAF::GetImpactInfo
================
*/
// [EN] GetImpactInfo: forwards a contact query to the AF physics of the right body.
// [RU] GetImpactInfo: передаёт запрос контакта в физику AF нужного тела.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] contact point / [RU] точка контакта
// @param info [EN] output info / [RU] выходные сведения
void idAF::GetImpactInfo( idEntity *ent, int id, const idVec3 &point, impactInfo_t *info ) {
// [EN] Make sure the pose is current before querying.
// [RU] Убедиться, что поза актуальна, перед запросом.
	SetupPose( self, gameLocal.time );
	physicsObj.GetImpactInfo( BodyForClipModelId( id ), point, info );
}

/*
================
idAF::ApplyImpulse
================
*/
// [EN] ApplyImpulse: applies an impulse to the body under the clip model id.
// [RU] ApplyImpulse: применяет импульс к телу под указанным id клип-модели.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] point of application / [RU] точка приложения
// @param impulse [EN] impulse vector / [RU] вектор импульса
void idAF::ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse ) {
	SetupPose( self, gameLocal.time );
	physicsObj.ApplyImpulse( BodyForClipModelId( id ), point, impulse );
}

/*
================
idAF::AddForce
================
*/
// [EN] AddForce: applies a force to the body under the clip model id.
// [RU] AddForce: применяет силу к телу под указанным id клип-модели.
// @param ent [EN] other entity / [RU] другая сущность
// @param id [EN] clip model id / [RU] id клип-модели
// @param point [EN] point of application / [RU] точка приложения
// @param force [EN] force vector / [RU] вектор силы
void idAF::AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force ) {
	SetupPose( self, gameLocal.time );
	physicsObj.AddForce( BodyForClipModelId( id ), point, force );
}

/*
================
// [EN] Original documentation: adds a body.
// [RU] Исходная документация: добавляет тело.
idAF::AddBody

  Adds a body.
================
*/
// [EN] AddBody: links a physics body to a skeleton joint and records the conversion.
// [RU] AddBody: связывает тело физики с суставом скелета и запоминает преобразование.
// @param body [EN] body to link / [RU] связываемое тело
// @param joints [EN] skeleton pose / [RU] поза скелета
// @param jointName [EN] joint name / [RU] имя сустава
// @param mod [EN] what the body modifies / [RU] что изменяет тело
void idAF::AddBody( idAFBody *body, const idJointMat *joints, const char *jointName, const AFJointModType_t mod ) {
// [EN] index: slot in jointMods.
// [RU] index: слот в jointMods.
	int index;
// [EN] handle: joint handle.
// [RU] handle: дескриптор сустава.
	jointHandle_t handle;
// [EN] origin/axis: joint transform in the pose.
// [RU] origin/axis: трансформация сустава в позе.
	idVec3 origin;
	idMat3 axis;

// [EN] Resolve the joint by name.
// [RU] Найти сустав по имени.
	handle = animator->GetJointHandle( jointName );
// [EN] Unknown joint is a fatal map error.
// [RU] Неизвестный сустав — фатальная ошибка карты.
	if ( handle == INVALID_JOINT ) {
		gameLocal.Error( "idAF for entity '%s' at (%s) modifies unknown joint '%s'", self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0), jointName );
	}

// [EN] Sanity check the handle.
// [RU] Проверить дескриптор.
	assert( handle < animator->NumJoints() );
// [EN] Joint transform from the pose buffer.
// [RU] Трансформация сустава из буфера позы.
	origin = joints[ handle ].ToVec3();
	axis = joints[ handle ].ToMat3();

// [EN] Append one conversion record (SetNum with false = no init).
// [RU] Добавить одну запись преобразования (SetNum с false = без инициализации).
	index = jointMods.Num();
	jointMods.SetNum( index + 1, false );
// [EN] Which body it is.
// [RU] Какое это тело.
	jointMods[index].bodyId = physicsObj.GetBodyId( body );
// [EN] Which joint it modifies.
// [RU] Какой сустав оно изменяет.
	jointMods[index].jointHandle = handle;
// [EN] What it modifies.
// [RU] Что оно изменяет.
	jointMods[index].jointMod = mod;
// [EN] Body origin relative to the joint.
// [RU] Позиция тела относительно сустава.
	jointMods[index].jointBodyOrigin = ( body->GetWorldOrigin() - origin ) * axis.Transpose();
// [EN] Body axis relative to the joint.
// [RU] Ось тела относительно сустава.
	jointMods[index].jointBodyAxis = body->GetWorldAxis() * axis.Transpose();
}

/*
================
// [EN] Original documentation: sets the base body.
// [RU] Исходная документация: задаёт базовое тело.
idAF::SetBase

  Sets the base body.
================
*/
// [EN] SetBase: makes one body body 0 (the base) and records it as modifying the "origin" joint.
// [RU] SetBase: делает одно тело телом 0 (базой) и записывает его как изменяющее сустав "origin".
// @param body [EN] base body / [RU] базовое тело
// @param joints [EN] skeleton pose / [RU] поза скелета
void idAF::SetBase( idAFBody *body, const idJointMat *joints ) {
// [EN] Force the body to index 0.
// [RU] Принудительно поставить тело на индекс 0.
	physicsObj.ForceBodyId( body, 0 );
// [EN] Cache its frame as the base frame.
// [RU] Закэшировать его систему как базовую.
	baseOrigin = body->GetWorldOrigin();
	baseAxis = body->GetWorldAxis();
// [EN] Attach it to the first child of the "origin" joint, modifying only the axis.
// [RU] Привязать его к первому потомку сустава "origin", изменяя только ось.
	AddBody( body, joints, animator->GetJointName( animator->GetFirstChild( "origin" ) ), AF_JOINTMOD_AXIS );
}

/*
================
idAF::LoadBody
================
*/
// [EN] LoadBody: creates or updates one AF body from its .af declaration.
// [RU] LoadBody: создаёт или обновляет одно тело AF по его объявлению .af.
// @param fb [EN] body declaration / [RU] объявление тела
// @param joints [EN] skeleton pose / [RU] поза скелета
// @return [EN] true on success / [RU] true при успехе
bool idAF::LoadBody( const idDeclAF_Body *fb, const idJointMat *joints ) {
// [EN] id: body index / i: joint list index.
// [RU] id: индекс тела / i: индекс списка суставов.
	int id, i;
// [EN] length: bone length / mass: computed mass.
// [RU] length: длина кости / mass: вычисленная масса.
	float length, mass;
// [EN] trm: trace model (collision shape) of the body.
// [RU] trm: модель трассировки (форма столкновений) тела.
	idTraceModel trm;
// [EN] clip: its clip model.
// [RU] clip: его клип-модель.
	idClipModel *clip;
// [EN] body: the AF body object.
// [RU] body: объект тела AF.
	idAFBody *body;
// [EN] axis: body orientation / inertiaTensor: computed inertia.
// [RU] axis: ориентация тела / inertiaTensor: вычисленный тензор инерции.
	idMat3 axis, inertiaTensor;
// [EN] centerOfMass/origin: mass center and body position.
// [RU] centerOfMass/origin: центр масс и позиция тела.
	idVec3 centerOfMass, origin;
// [EN] bounds: v1..v2 box of the declaration.
// [RU] bounds: коробка v1..v2 из объявления.
	idBounds bounds;
// [EN] jointList: joints contained in this body.
// [RU] jointList: суставы, содержащиеся в этом теле.
	idList<jointHandle_t> jointList;

// [EN] Position and orientation from the declaration.
// [RU] Позиция и ориентация из объявления.
	origin = fb->origin.ToVec3();
	axis = fb->angles.ToMat3();
// [EN] The two corner points define the shape's bounding box.
// [RU] Две угловые точки задают коробку формы.
	bounds[0] = fb->v1.ToVec3();
	bounds[1] = fb->v2.ToVec3();

// [EN] Build the trace model according to the declared shape type.
// [RU] Построить модель трассировки по объявленному типу формы.
	switch( fb->modelType ) {
// [EN] Box.
// [RU] Коробка.
		case TRM_BOX: {
			trm.SetupBox( bounds );
			break;
		}
// [EN] Octahedron.
// [RU] Октаэдр.
		case TRM_OCTAHEDRON: {
			trm.SetupOctahedron( bounds );
			break;
		}
// [EN] Dodecahedron.
// [RU] Додекаэдр.
		case TRM_DODECAHEDRON: {
			trm.SetupDodecahedron( bounds );
			break;
		}
// [EN] Cylinder with numSides sides.
// [RU] Цилиндр с numSides сторонами.
		case TRM_CYLINDER: {
			trm.SetupCylinder( bounds, fb->numSides );
			break;
		}
// [EN] Cone.
// [RU] Конус.
		case TRM_CONE: {
// [EN] Move the apex to the origin: shift the lower bound down by the upper z and set the top to 0.
// [RU] Перенести вершину в начало координат: сдвинуть нижнюю границу на верхний z и верх сделать 0.
			// place the apex at the origin
			bounds[0].z -= bounds[1].z;
			bounds[1].z = 0.0f;
			trm.SetupCone( bounds, fb->numSides );
			break;
		}
// [EN] Bone (a capsule-like shape along v1->v2).
// [RU] Кость (похожая на капсулу форма вдоль v1->v2).
		case TRM_BONE: {
// [EN] Bone direction.
// [RU] Направление кости.
			// direction of bone
			axis[2] = fb->v2.ToVec3() - fb->v1.ToVec3();
// [EN] Its length (Normalize returns the old length).
// [RU] Её длина (Normalize возвращает прежнюю длину).
			length = axis[2].Normalize();
// [EN] Axis of the bone trace model.
// [RU] Оси модели трассировки кости.
			// axis of bone trace model
// [EN] Two perpendicular vectors.
// [RU] Два перпендикулярных вектора.
			axis[2].NormalVectors( axis[0], axis[1] );
// [EN] Flip one so the basis is right-handed.
// [RU] Перевернуть один, чтобы тройка была правой.
			axis[1] = -axis[1];
			// create bone trace model
// [EN] Create it from the length and width.
// [RU] Создать её по длине и ширине.
			trm.SetupBone( length, fb->width );
			break;
		}
// [EN] Unknown shape type: programming error.
// [RU] Неизвестный тип формы: ошибка в коде.
		default:
			assert( 0 );
			break;
	}
// [EN] Mass properties for density 1.
// [RU] Свойства массы для плотности 1.
	trm.GetMassProperties( 1.0f, mass, centerOfMass, inertiaTensor );
// [EN] Shift the trace model so its origin is the mass center.
// [RU] Сдвинуть модель, чтобы её начало было центром масс.
	trm.Translate( -centerOfMass );
// [EN] And move the body origin accordingly.
// [RU] И сдвинуть позицию тела соответственно.
	origin += centerOfMass * axis;

// [EN] Reuse the body if a body with this name exists (reload case).
// [RU] Переиспользовать тело, если тело с таким именем уже есть (случай перезагрузки).
	body = physicsObj.GetBody( fb->name );
// [EN] Existing body: update it in place.
// [RU] Тело есть: обновить его на месте.
	if ( body ) {
// [EN] Its clip model.
// [RU] Его клип-модель.
		clip = body->GetClipModel();
// [EN] Rebuild it only if the shape changed.
// [RU] Пересоздать, только если форма изменилась.
		if ( !clip->IsEqual( trm ) ) {
// [EN] New clip model from the trace model.
// [RU] Новая клип-модель из модели трассировки.
			clip = new idClipModel( trm );
// [EN] Copy contents.
// [RU] Скопировать содержимое.
			clip->SetContents( fb->contents );
// [EN] Link it into the world for this entity.
// [RU] Привязать её к миру для этой сущности.
			clip->Link( gameLocal.clip, self, 0, origin, axis );
// [EN] Give it to the body.
// [RU] Отдать её телу.
			body->SetClipModel( clip );
		}
// [EN] Always refresh contents (cheap).
// [RU] Всегда обновить содержимое (это дёшево).
		clip->SetContents( fb->contents );
// [EN] Density, inertia scale, position and orientation.
// [RU] Плотность, масштаб инерции, позиция и ориентация.
		body->SetDensity( fb->density, fb->inertiaScale );
		body->SetWorldOrigin( origin );
		body->SetWorldAxis( axis );
// [EN] Remember the index.
// [RU] Запомнить индекс.
		id = physicsObj.GetBodyId( body );
	}
// [EN] New body: create everything.
// [RU] Новое тело: создать всё.
	else {
// [EN] Clip model from the trace model.
// [RU] Клип-модель из модели трассировки.
		clip = new idClipModel( trm );
// [EN] Contents from the declaration.
// [RU] Содержимое из объявления.
		clip->SetContents( fb->contents );
// [EN] Link it into the world.
// [RU] Привязать её к миру.
		clip->Link( gameLocal.clip, self, 0, origin, axis );
// [EN] Create the body and add it to the physics object.
// [RU] Создать тело и добавить его в физический объект.
		body = new idAFBody( fb->name, clip, fb->density );
// [EN] Non-identity inertia scale must be applied explicitly.
// [RU] Неединичный масштаб инерции нужно применить отдельно.
		if ( fb->inertiaScale != mat3_identity ) {
			body->SetDensity( fb->density, fb->inertiaScale );
		}
// [EN] AddBody returns the new index.
// [RU] AddBody возвращает новый индекс.
		id = physicsObj.AddBody( body );
	}
// [EN] Friction is only overridden when the declaration sets it (-1 = default).
// [RU] Трение переопределяется, только если оно задано в объявлении (-1 = по умолчанию).
	if ( fb->linearFriction != -1.0f ) {
		body->SetFriction( fb->linearFriction, fb->angularFriction, fb->contactFriction );
	}
// [EN] Clip mask and self-collision from the declaration.
// [RU] Маска столкновений и самоколлизии из объявления.
	body->SetClipMask( fb->clipMask );
	body->SetSelfCollision( fb->selfCollision );

// [EN] The body attached to the "origin" joint is the base.
// [RU] Тело, привязанное к суставу "origin", является базой.
	if ( fb->jointName == "origin" ) {
// [EN] Make it base body.
// [RU] Сделать его базовым.
		SetBase( body, joints );
	} else {
// [EN] Otherwise convert the declared joint mod type (default: axis).
// [RU] Иначе перевести объявленный тип изменения сустава (по умолчанию: ось).
		AFJointModType_t mod;
// [EN] Axis only.
// [RU] Только ось.
		if ( fb->jointMod == DECLAF_JOINTMOD_AXIS ) {
			mod = AF_JOINTMOD_AXIS;
// [EN] Origin only.
// [RU] Только позиция.
		} else if ( fb->jointMod == DECLAF_JOINTMOD_ORIGIN ) {
			mod = AF_JOINTMOD_ORIGIN;
// [EN] Both.
// [RU] И то и другое.
		} else if ( fb->jointMod == DECLAF_JOINTMOD_BOTH ) {
			mod = AF_JOINTMOD_BOTH;
		} else {
			mod = AF_JOINTMOD_AXIS;
		}
// [EN] Register the body/joint link.
// [RU] Зарегистрировать связь тело-сустав.
		AddBody( body, joints, fb->jointName, mod );
	}

// [EN] Optional friction direction.
// [RU] Необязательное направление трения.
	if ( fb->frictionDirection.ToVec3() != vec3_origin ) {
		body->SetFrictionDirection( fb->frictionDirection.ToVec3() );
	}
// [EN] Optional contact motor direction.
// [RU] Необязательное направление контактного мотора.
	if ( fb->contactMotorDirection.ToVec3() != vec3_origin ) {
		body->SetContactMotorDirection( fb->contactMotorDirection.ToVec3() );
	}

// [EN] Original comment: update table to find the nearest articulated figure body for a joint of the skeletal model.
// [RU] Комментарий оригинала: обновить таблицу поиска ближайшего тела AF для сустава скелетной модели.
	// update table to find the nearest articulated figure body for a joint of the skeletal model
// [EN] Resolve the contained joint names to handles.
// [RU] Перевести имена содержащихся суставов в дескрипторы.
	animator->GetJointList( fb->containedJoints, jointList );
// [EN] For each joint of this body.
// [RU] Для каждого сустава этого тела.
	for( i = 0; i < jointList.Num(); i++ ) {
// [EN] If another body already claimed it, warn: the .af declaration is ambiguous.
// [RU] Если его уже заняло другое тело, предупредить: объявление .af неоднозначно.
		if ( jointBody[ jointList[ i ] ] != -1 ) {
			gameLocal.Warning( "%s: joint '%s' is already contained by body '%s'",
						name.c_str(), animator->GetJointName( (jointHandle_t)jointList[i] ),
							physicsObj.GetBody( jointBody[ jointList[ i ] ] )->GetName().c_str() );
		}
// [EN] Claim the joint for this body.
// [RU] Закрепить сустав за этим телом.
		jointBody[ jointList[ i ] ] = id;
	}

// [EN] Always true: errors above are fatal, else the body is loaded.
// [RU] Всегда true: ошибки выше фатальны, иначе тело загружено.
	return true;
}

/*
================
idAF::LoadConstraint
================
*/
// [EN] LoadConstraint: creates or updates one constraint of the AF from its declaration.
// [RU] LoadConstraint: создаёт или обновляет одно ограничение AF по его объявлению.
// @param fc [EN] constraint declaration / [RU] объявление ограничения
// @return [EN] true on success / [RU] true при успехе
bool idAF::LoadConstraint( const idDeclAF_Constraint *fc ) {
// [EN] body1/body2: constrained bodies.
// [RU] body1/body2: связываемые тела.
	idAFBody *body1, *body2;
// [EN] angles/axis: scratch for limit computation.
// [RU] angles/axis: временные для вычисления пределов.
	idAngles angles;
// [EN] axis: scratch matrix.
// [RU] axis: временная матрица.
	idMat3 axis;	

// [EN] Resolve both bodies by name.
// [RU] Найти оба тела по имени.
	body1 = physicsObj.GetBody( fc->body1 );
	body2 = physicsObj.GetBody( fc->body2 );

// [EN] Dispatch on the declared constraint type; each case reuses an existing constraint with the same name or creates it.
// [RU] Ветвление по объявленному типу ограничения; каждая ветка переиспользует существующее ограничение с тем же именем или создаёт его.
	switch( fc->type ) {
// [EN] Fixed constraint (rigid weld).
// [RU] Фиксированное ограничение (жёсткая сварка).
		case DECLAF_CONSTRAINT_FIXED: {
			idAFConstraint_Fixed *c;
// [EN] Existing one?
// [RU] Уже есть?
			c = static_cast<idAFConstraint_Fixed *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
// [EN] Then just re-point it to the (possibly new) bodies.
// [RU] Тогда просто перенаправить его на (возможно, новые) тела.
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
// [EN] Otherwise create and register it.
// [RU] Иначе создать и зарегистрировать.
				c = new idAFConstraint_Fixed( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
			break;
		}
// [EN] Ball-and-socket (hip/shoulder-like joint).
// [RU] Шар в гнезде (сустав вроде бедра или плеча).
		case DECLAF_CONSTRAINT_BALLANDSOCKETJOINT: {
			idAFConstraint_BallAndSocketJoint *c;
			c = static_cast<idAFConstraint_BallAndSocketJoint *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
				c = new idAFConstraint_BallAndSocketJoint( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
// [EN] Anchor point and friction.
// [RU] Точка крепления и трение.
			c->SetAnchor( fc->anchor.ToVec3() );
			c->SetFriction( fc->friction );
// [EN] Optional limit shape.
// [RU] Необязательная форма предела.
			switch( fc->limit ) {
// [EN] Cone limit: axis, angle, shaft.
// [RU] Конусный предел: ось, угол, направляющая.
				case idDeclAF_Constraint::LIMIT_CONE: {
					c->SetConeLimit( fc->limitAxis.ToVec3(), fc->limitAngles[0], fc->shaft[0].ToVec3() );
					break;
				}
// [EN] Pyramid limit: build axes from the limit axis and roll.
// [RU] Пирамидальный предел: оси из оси предела и крена.
				case idDeclAF_Constraint::LIMIT_PYRAMID: {
					angles = fc->limitAxis.ToVec3().ToAngles();
					angles.roll = fc->limitAngles[2];
					axis = angles.ToMat3();
					c->SetPyramidLimit( axis[0], axis[1], fc->limitAngles[0], fc->limitAngles[1], fc->shaft[0].ToVec3() );
					break;
				}
// [EN] No limit.
// [RU] Без предела.
				default: {
					c->SetNoLimit();
					break;
				}
			}
			break;
		}
// [EN] Universal joint (two hinge axes).
// [RU] Универсальный сустав (две оси шарнира).
		case DECLAF_CONSTRAINT_UNIVERSALJOINT: {
			idAFConstraint_UniversalJoint *c;
			c = static_cast<idAFConstraint_UniversalJoint *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
				c = new idAFConstraint_UniversalJoint( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
// [EN] Anchor and shafts.
// [RU] Точка крепления и оси.
			c->SetAnchor( fc->anchor.ToVec3() );
			c->SetShafts( fc->shaft[0].ToVec3(), fc->shaft[1].ToVec3() );
// [EN] Friction.
// [RU] Трение.
			c->SetFriction( fc->friction );
// [EN] Limits as for the ball-and-socket.
// [RU] Пределы как у шара в гнезде.
			switch( fc->limit ) {
				case idDeclAF_Constraint::LIMIT_CONE: {
					c->SetConeLimit( fc->limitAxis.ToVec3(), fc->limitAngles[0] );
					break;
				}
				case idDeclAF_Constraint::LIMIT_PYRAMID: {
					angles = fc->limitAxis.ToVec3().ToAngles();
					angles.roll = fc->limitAngles[2];
					axis = angles.ToMat3();
					c->SetPyramidLimit( axis[0], axis[1], fc->limitAngles[0], fc->limitAngles[1] );
					break;
				}
				default: {
					c->SetNoLimit();
					break;
				}
			}
			break;
		}
// [EN] Hinge (elbow/knee-like joint).
// [RU] Шарнир (сустав вроде локтя или колена).
		case DECLAF_CONSTRAINT_HINGE: {
			idAFConstraint_Hinge *c;
			c = static_cast<idAFConstraint_Hinge *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
				c = new idAFConstraint_Hinge( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
// [EN] Anchor and axis.
// [RU] Точка крепления и ось.
			c->SetAnchor( fc->anchor.ToVec3() );
			c->SetAxis( fc->axis.ToVec3() );
// [EN] Friction.
// [RU] Трение.
			c->SetFriction( fc->friction );
// [EN] Optional cone limit: rotated axes give the limit axes.
// [RU] Необязательный конусный предел: повёрнутые оси дают оси предела.
			switch( fc->limit ) {
				case idDeclAF_Constraint::LIMIT_CONE: {
// [EN] left/up: orthogonal basis of the hinge axis.
// [RU] left/up: ортогональный базис оси шарнира.
					idVec3 left, up, axis, shaft;
					fc->axis.ToVec3().OrthogonalBasis( left, up );
// [EN] axis and shaft are the basis rotated by the limit angles.
// [RU] axis и shaft — базис, повёрнутый на углы предела.
					axis = left * idRotation( vec3_origin, fc->axis.ToVec3(), fc->limitAngles[0] );
					shaft = left * idRotation( vec3_origin, fc->axis.ToVec3(), fc->limitAngles[2] );
// [EN] Set the limit with the second angle.
// [RU] Задать предел со вторым углом.
					c->SetLimit( axis, fc->limitAngles[1], shaft );
					break;
				}
				default: {
					c->SetNoLimit();
					break;
				}
			}
			break;
		}
// [EN] Slider (prismatic joint).
// [RU] Скользящее ограничение (призматический сустав).
		case DECLAF_CONSTRAINT_SLIDER: {
			idAFConstraint_Slider *c;
			c = static_cast<idAFConstraint_Slider *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
				c = new idAFConstraint_Slider( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
// [EN] Only the sliding axis is needed.
// [RU] Нужна только ось скольжения.
			c->SetAxis( fc->axis.ToVec3() );
			break;
		}
// [EN] Spring between two points.
// [RU] Пружина между двумя точками.
		case DECLAF_CONSTRAINT_SPRING: {
			idAFConstraint_Spring *c;
			c = static_cast<idAFConstraint_Spring *>(physicsObj.GetConstraint( fc->name ));
			if ( c ) {
				c->SetBody1( body1 );
				c->SetBody2( body2 );
			}
			else {
				c = new idAFConstraint_Spring( fc->name, body1, body2 );
				physicsObj.AddConstraint( c );
			}
// [EN] Anchors, spring parameters and length limits.
// [RU] Точки крепления, параметры пружины и пределы длины.
			c->SetAnchor( fc->anchor.ToVec3(), fc->anchor2.ToVec3() );
			c->SetSpring( fc->stretch, fc->compress, fc->damping, fc->restLength );
			c->SetLimit( fc->minLength, fc->maxLength );
			break;
		}
	}
// [EN] True unless a type is unknown (unknown types are silently ignored).
// [RU] True, если тип не неизвестен (неизвестные типы молча игнорируются).
	return true;
}

// [EN] GetJointTransform: callback used by idDeclAF::Finish to resolve joint positions.
// [RU] GetJointTransform: колбэк для idDeclAF::Finish, разрешающий позиции суставов.
/*
================
GetJointTransform
================
*/
// [EN] GetJointTransform: returns the origin/axis of a joint in a pose buffer.
// [RU] GetJointTransform: возвращает позицию/ось сустава в буфере позы.
// @param model [EN] animator (void* to match the callback type) / [RU] аниматор (void* под тип колбэка)
// @param frame [EN] joint matrices / [RU] матрицы суставов
// @param jointName [EN] joint name / [RU] имя сустава
// @param origin [EN] receives the origin / [RU] сюда записывается позиция
// @param axis [EN] receives the axis / [RU] сюда записывается ось
// @return [EN] true if the joint exists / [RU] true, если сустав существует
static bool GetJointTransform( void *model, const idJointMat *frame, const char *jointName, idVec3 &origin, idMat3 &axis ) {
// [EN] joint: resolved handle.
// [RU] joint: найденный дескриптор.
	jointHandle_t	joint;

// [EN] The model pointer is really an idAnimator.
// [RU] Указатель model на самом деле idAnimator.
	joint = reinterpret_cast<idAnimator *>(model)->GetJointHandle( jointName );
// [EN] Range check before indexing frame[].
// [RU] Проверить диапазон перед индексацией frame[].
	if ( ( joint >= 0 ) && ( joint < reinterpret_cast<idAnimator *>(model)->NumJoints() ) ) {
// [EN] Copy origin and axis out of the frame.
// [RU] Скопировать позицию и ось из кадра.
		origin = frame[ joint ].ToVec3();
		axis = frame[ joint ].ToMat3();
		return true;
// [EN] Unknown joint.
// [RU] Неизвестный сустав.
	} else {
		return false;
	}
}

/*
================
idAF::Load
================
*/
// [EN] Load: builds the AF from an .af declaration and binds it to the entity's skeleton.
// [RU] Load: строит AF по объявлению .af и привязывает её к скелету сущности.
// @param ent [EN] owning entity / [RU] сущность-владелец
// @param fileName [EN] .af declaration name / [RU] имя объявления .af
// @return [EN] true on success / [RU] true при успехе
bool idAF::Load( idEntity *ent, const char *fileName ) {
// [EN] i/j: loops.
// [RU] i/j: циклы.
	int i, j;
// [EN] file: the .af declaration.
// [RU] file: объявление .af.
	const idDeclAF *file;
// [EN] modelDef: model definition of the entity.
// [RU] modelDef: определение модели сущности.
	const idDeclModelDef *modelDef;
// [EN] model: render model.
// [RU] model: модель рендера.
	idRenderModel *model;
// [EN] numJoints: joints of the model / joints: pose buffer.
// [RU] numJoints: суставов у модели / joints: буфер позы.
	int numJoints;
	idJointMat *joints;

// [EN] The caller guarantees an entity.
// [RU] Вызывающий гарантирует сущность.
	assert( ent );

// [EN] Bind the physics object to the entity.
// [RU] Привязать физический объект к сущности.
	self = ent;
	physicsObj.SetSelf( self );

// [EN] Needs an animator (set by the entity before Load).
// [RU] Нужен аниматор (выставляется сущностью до Load).
	if ( animator == NULL ) {
		gameLocal.Warning( "Couldn't load af '%s' for entity '%s' at (%s): NULL animator\n", name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}

// [EN] The name is stored without extension.
// [RU] Имя хранится без расширения.
	name = fileName;
	name.StripFileExtension();

// [EN] Look the declaration up in the declaration manager.
// [RU] Найти объявление в менеджере объявлений.
	file = static_cast<const idDeclAF *>( declManager->FindType( DECL_AF, name ) );
// [EN] Missing declaration: warn and fail.
// [RU] Объявления нет: предупредить и сдаться.
	if ( !file ) {
		gameLocal.Warning( "Couldn't load af '%s' for entity '%s' at (%s)\n", name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}

// [EN] The first body must modify the "origin" joint, otherwise the AF has no base.
// [RU] Первое тело должно изменять сустав "origin", иначе у AF нет базы.
	if ( file->bodies.Num() == 0 || file->bodies[0]->jointName != "origin" ) {
		gameLocal.Warning( "idAF::Load: articulated figure '%s' for entity '%s' at (%s) has no body which modifies the origin joint.",
							name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0) );
		return false;
	}

// [EN] Model definition and its state.
// [RU] Определение модели и её состояние.
	modelDef = animator->ModelDef();
// [EN] A defaulted model is not usable for IK/AF.
// [RU] Модель по умолчанию непригодна для IK/AF.
	if ( modelDef == NULL || modelDef->GetState() == DS_DEFAULTED ) {
		gameLocal.Warning( "idAF::Load: articulated figure '%s' for entity '%s' at (%s) has no or defaulted modelDef '%s'",
							name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0), modelDef ? modelDef->GetName() : "" );
		return false;
	}

// [EN] Render model handle.
// [RU] Дескриптор модели рендера.
	model = animator->ModelHandle();
// [EN] Same for the model itself.
// [RU] То же для самой модели.
	if ( model == NULL || model->IsDefaultModel() ) {
		gameLocal.Warning( "idAF::Load: articulated figure '%s' for entity '%s' at (%s) has no or defaulted model '%s'",
							name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0), model ? model->Name() : "" );
		return false;
	}

// [EN] Original comment: get the modified animation.
// [RU] Комментарий оригинала: получить изменяемую анимацию.
	// get the modified animation
// [EN] The "af_pose" animation must exist.
// [RU] Анимация "af_pose" должна существовать.
	modifiedAnim = animator->GetAnim( ARTICULATED_FIGURE_ANIM );
// [EN] If not: warn and fail.
// [RU] Если нет: предупредить и сдаться.
	if ( !modifiedAnim ) {
		gameLocal.Warning( "idAF::Load: articulated figure '%s' for entity '%s' at (%s) has no modified animation '%s'",
							name.c_str(), ent->name.c_str(), ent->GetPhysics()->GetOrigin().ToString(0), ARTICULATED_FIGURE_ANIM );
		return false;
	}

// [EN] Original comment: create the animation frame used to set up the articulated figure.
// [RU] Комментарий оригинала: создать кадр анимации для настройки сочленённой фигуры.
	// create the animation frame used to setup the articulated figure
// [EN] Joint count and stack buffer.
// [RU] Число суставов и буфер в стеке.
	numJoints = animator->NumJoints();
	joints = ( idJointMat * )_alloca16( numJoints * sizeof( joints[0] ) );
// [EN] Evaluate the first frame of the animation with the visual offset.
// [RU] Вычислить первый кадр анимации с визуальным смещением.
	gameEdit->ANIM_CreateAnimFrame( model, animator->GetAnim( modifiedAnim )->MD5Anim( 0 ), numJoints, joints, 1, animator->ModelDef()->GetVisualOffset(), animator->RemoveOrigin() );

// [EN] Original comment: set all vector positions from model joints.
// [RU] Комментарий оригинала: задать все векторные позиции по суставам модели.
	// set all vector positions from model joints
// [EN] Finish resolves every body/constraint origin from the joint pose using GetJointTransform.
// [RU] Finish вычисляет все позиции тел и ограничений из позы суставов через GetJointTransform.
	file->Finish( GetJointTransform, joints, animator );

// [EN] Original comment: initialize articulated figure physics.
// [RU] Комментарий оригинала: инициализировать физику сочленённой фигуры.
	// initialize articulated figure physics
// [EN] Global gravity.
// [RU] Глобальная гравитация.
	physicsObj.SetGravity( gameLocal.GetGravity() );
// [EN] Clip mask.
// [RU] Маска столкновений.
	physicsObj.SetClipMask( file->clipMask );
// [EN] Default friction.
// [RU] Трение по умолчанию.
	physicsObj.SetDefaultFriction( file->defaultLinearFriction, file->defaultAngularFriction, file->defaultContactFriction );
// [EN] Suspension thresholds and tolerances.
// [RU] Пороги и допуски «засыпания».
	physicsObj.SetSuspendSpeed( file->suspendVelocity, file->suspendAcceleration );
	physicsObj.SetSuspendTolerance( file->noMoveTime, file->noMoveTranslation, file->noMoveRotation );
// [EN] Min/max time before it goes to rest.
// [RU] Мин/макс время до перехода в покой.
	physicsObj.SetSuspendTime( file->minMoveTime, file->maxMoveTime );
// [EN] Self-collision.
// [RU] Самоколлизии.
	physicsObj.SetSelfCollision( file->selfCollision );

// [EN] Original comment: clear the list with transforms from joints to bodies.
// [RU] Комментарий оригинала: очистить список преобразований от суставов к телам.
	// clear the list with transforms from joints to bodies
	jointMods.SetNum( 0, false );

// [EN] Original comment: clear the joint to body conversion list.
// [RU] Комментарий оригинала: очистить список преобразования сустав-тело.
	// clear the joint to body conversion list
// [EN] One entry per joint, all -1 ("not contained").
// [RU] По записи на сустав, все -1 («не содержится»).
	jointBody.AssureSize( animator->NumJoints() );
	for ( i = 0; i < jointBody.Num(); i++ ) {
		jointBody[i] = -1;
	}

// [EN] Original comment: delete any bodies in the physicsObj that are no longer in the idDeclAF.
// [RU] Комментарий оригинала: удалить тела, которых больше нет в idDeclAF.
	// delete any bodies in the physicsObj that are no longer in the idDeclAF
// [EN] For every body of the physics object.
// [RU] Для каждого тела физического объекта.
	for ( i = 0; i < physicsObj.GetNumBodies(); i++ ) {
// [EN] Current body.
// [RU] Текущее тело.
		idAFBody *body = physicsObj.GetBody( i );
// [EN] Look for it in the declaration.
// [RU] Искать его в объявлении.
		for ( j = 0; j < file->bodies.Num(); j++ ) {
// [EN] Names are compared case-insensitively.
// [RU] Имена сравниваются без учёта регистра.
			if ( file->bodies[j]->name.Icmp( body->GetName() ) == 0 ) {
				break;
			}
		}
// [EN] Not found: delete it and re-check the same index (i--).
// [RU] Не найдено: удалить и проверить тот же индекс заново (i--).
		if ( j >= file->bodies.Num() ) {
			physicsObj.DeleteBody( i );
			i--;
		}
	}

// [EN] Original comment: delete any constraints in the physicsObj that are no longer in the idDeclAF.
// [RU] Комментарий оригинала: удалить ограничения, которых больше нет в idDeclAF.
	// delete any constraints in the physicsObj that are no longer in the idDeclAF
// [EN] For every constraint.
// [RU] Для каждого ограничения.
	for ( i = 0; i < physicsObj.GetNumConstraints(); i++ ) {
// [EN] Current constraint.
// [RU] Текущее ограничение.
		idAFConstraint *constraint = physicsObj.GetConstraint( i );
// [EN] It must exist in the declaration with the same name AND type.
// [RU] Оно должно быть в объявлении с тем же именем И типом.
		for ( j = 0; j < file->constraints.Num(); j++ ) {
			if ( file->constraints[j]->name.Icmp( constraint->GetName() ) == 0 &&
					file->constraints[j]->type == constraint->GetType() ) {
				break;
			}
		}
// [EN] Otherwise delete it and re-check the index.
// [RU] Иначе удалить и проверить индекс заново.
		if ( j >= file->constraints.Num() ) {
			physicsObj.DeleteConstraint( i );
			i--;
		}
	}

// [EN] Original comment: load bodies from the file.
// [RU] Комментарий оригинала: загрузить тела из файла.
	// load bodies from the file
// [EN] For each body declaration.
// [RU] Для каждого объявления тела.
	for ( i = 0; i < file->bodies.Num(); i++ ) {
// [EN] Create or update it.
// [RU] Создать или обновить его.
		LoadBody( file->bodies[i], joints );
	}

// [EN] Original comment: load constraints from the file.
// [RU] Комментарий оригинала: загрузить ограничения из файла.
	// load constraints from the file
// [EN] For each constraint declaration.
// [RU] Для каждого объявления ограничения.
	for ( i = 0; i < file->constraints.Num(); i++ ) {
// [EN] Create or update it.
// [RU] Создать или обновить его.
		LoadConstraint( file->constraints[i] );
	}

// [EN] All bodies/constraints changed: update the clip models.
// [RU] Тела и ограничения изменились: обновить клип-модели.
	physicsObj.UpdateClipModels();

// [EN] Original comment: check if each joint is contained by a body.
// [RU] Комментарий оригинала: проверить, что каждый сустав содержится в теле.
	// check if each joint is contained by a body
// [EN] For every joint of the model.
// [RU] Для каждого сустава модели.
	for( i = 0; i < animator->NumJoints(); i++ ) {
// [EN] -1 means no body claimed it: the skeleton has an unbound joint (usually harmless, but suspicious).
// [RU] -1 значит, что сустав не занят ни одним телом: у скелета есть несвязанный сустав (обычно безвредно, но подозрительно).
		if ( jointBody[i] == -1 ) {
			gameLocal.Warning( "idAF::Load: articulated figure '%s' for entity '%s' at (%s) joint '%s' is not contained by a body",
				name.c_str(), self->name.c_str(), self->GetPhysics()->GetOrigin().ToString(0), animator->GetJointName( (jointHandle_t)i ) );
		}
	}

// [EN] Distribute the declared total mass over the bodies.
// [RU] Распределить объявленную суммарную массу по телам.
	physicsObj.SetMass( file->totalMass );
// [EN] Mark the physics as changed.
// [RU] Пометить физику как изменённую.
	physicsObj.SetChanged();

// [EN] Original comment: disable the articulated figure for collision detection until activated.
// [RU] Комментарий оригинала: отключить сочленённую фигуру от столкновений до активации.
	// disable the articulated figure for collision detection until activated
// [EN] It only starts colliding when Start() is called.
// [RU] Столкновения включаются только в Start().
	physicsObj.DisableClip();

// [EN] Loaded successfully.
// [RU] Успешно загружено.
	isLoaded = true;

	return true;
}

/*
================
idAF::Start
================
*/
// [EN] Start: switches the entity from animated physics to the AF simulation.
// [RU] Start: переключает сущность с анимированной физики на симуляцию AF.
void idAF::Start( void ) {
// [EN] Requires a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return;
	}
// [EN] Original comment: clear all animations.
// [RU] Комментарий оригинала: очистить все анимации.
	// clear all animations
	animator->ClearAllAnims( gameLocal.time, 0 );
	animator->ClearAllJoints();
// [EN] Original comment: switch to articulated figure physics.
// [RU] Комментарий оригинала: переключиться на физику сочленённой фигуры.
	// switch to articulated figure physics
// [EN] The entity now uses the AF physics object.
// [RU] Сущность теперь использует физический объект AF.
	self->SetPhysics( &physicsObj );
// [EN] Original comment: start the articulated figure physics simulation.
// [RU] Комментарий оригинала: запустить симуляцию физики сочленённой фигуры.
	// start the articulated figure physics simulation
// [EN] Enable collisions...
// [RU] Включить столкновения...
	physicsObj.EnableClip();
// [EN] ...and the simulation itself.
// [RU] ...и саму симуляцию.
	physicsObj.Activate();
// [EN] Mark active.
// [RU] Пометить активной.
	isActive = true;
}

// [EN] TestSolid: checks whether bodies start inside solid geometry (debug helper).
// [RU] TestSolid: проверяет, не начинаются ли тела внутри твёрдой геометрии (отладочный помощник).
/*
================
idAF::TestSolid
================
*/
// [EN] TestSolid: for each body, traces in place and pushes it out of the wall if stuck.
// [RU] TestSolid: для каждого тела трассирует на месте и выталкивает его из стены, если застряло.
// @return [EN] true if any body was stuck / [RU] true, если хоть одно тело застряло
bool idAF::TestSolid( void ) const {
// [EN] i: body index.
// [RU] i: индекс тела.
	int i;
// [EN] body: current body.
// [RU] body: текущее тело.
	idAFBody *body;
// [EN] trace: result of the in-place trace.
// [RU] trace: результат трассировки на месте.
	trace_t trace;
// [EN] str: unused scratch string.
// [RU] str: неиспользуемая временная строка.
	idStr str;
// [EN] solid: set when any body was stuck.
// [RU] solid: выставляется, если хоть одно тело застряло.
	bool solid;

// [EN] Requires a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return false;
	}

// [EN] Only when the af_testSolid cvar is enabled.
// [RU] Только при включённом cvar af_testSolid.
	if ( !af_testSolid.GetBool() ) {
		return false;
	}

// [EN] Nothing stuck yet.
// [RU] Пока ничего не застряло.
	solid = false;

// [EN] For every body.
// [RU] Для каждого тела.
	for ( i = 0; i < physicsObj.GetNumBodies(); i++ ) {
// [EN] Current body.
// [RU] Текущее тело.
		body = physicsObj.GetBody( i );
// [EN] Zero-length translation: if it hits, the body is already inside something.
// [RU] Перевод нулевой длины: если он во что-то попал, тело уже внутри.
		if ( gameLocal.clip.Translation( trace, body->GetWorldOrigin(), body->GetWorldOrigin(), body->GetClipModel(), body->GetWorldAxis(), body->GetClipMask(), self ) ) {
// [EN] Penetration depth: distance of the contact point from the contact plane.
// [RU] Глубина проникновения: расстояние точки контакта от плоскости контакта.
			float depth = idMath::Fabs( trace.c.point * trace.c.normal - trace.c.dist );

// [EN] Push the body out along the normal by depth + 8 units.
// [RU] Вытолкнуть тело по нормали на глубину + 8 юнитов.
			body->SetWorldOrigin( body->GetWorldOrigin() + trace.c.normal * ( depth + 8.0f ) );

// [EN] Report it.
// [RU] Сообщить об этом.
			gameLocal.DWarning( "%s: body '%s' stuck in %d (normal = %.2f %.2f %.2f, depth = %.2f)", self->name.c_str(),
						body->GetName().c_str(), trace.c.contents, trace.c.normal.x, trace.c.normal.y, trace.c.normal.z, depth );
// [EN] Remember that something was stuck.
// [RU] Запомнить, что что-то застряло.
			solid = true;

		}
	}
// [EN] Return whether anything was stuck.
// [RU] Вернуть, застряло ли что-нибудь.
	return solid;
}

/*
================
idAF::StartFromCurrentPose
================
*/
// [EN] StartFromCurrentPose: starts the simulation at the current pose, optionally inheriting the animation velocity.
// [RU] StartFromCurrentPose: запускает симуляцию с текущей позы, при желании наследуя скорость анимации.
// @param inheritVelocityTime [EN] how many ms of movement to use for velocity (0 = none) / [RU] сколько мс движения использовать для скорости (0 = не использовать)
void idAF::StartFromCurrentPose( int inheritVelocityTime ) {

// [EN] Requires a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return;
	}

// [EN] Original comment: if the ragdoll should inherit velocity from the animation.
// [RU] Комментарий оригинала: если ragdoll должен унаследовать скорость анимации.
	// if the ragdoll should inherit velocity from the animation
// [EN] Positive time means "estimate a velocity".
// [RU] Положительное время значит «оценить скорость».
	if ( inheritVelocityTime > 0 ) {

// [EN] Original comment: make sure the ragdoll is at rest.
// [RU] Комментарий оригинала: убедиться, что ragdoll в покое.
		// make sure the ragdoll is at rest
		physicsObj.PutToRest();

// [EN] Original comment: set the pose for some time back.
// [RU] Комментарий оригинала: поставить позу на несколько мс назад.
		// set the pose for some time back
		SetupPose( self, gameLocal.time - inheritVelocityTime );

// [EN] Original comment: change the pose for the current time and set velocities.
// [RU] Комментарий оригинала: переменить позу на текущее время и задать скорости.
		// change the pose for the current time and set velocities
		ChangePose( self, gameLocal.time );
	}
// [EN] No velocity inheritance:
// [RU] Без наследования скорости:
	else {
// [EN] Original comment: transform the articulated figure to reflect the current animation pose.
// [RU] Комментарий оригинала: поставить фигуру в текущую позу анимации.
		// transform the articulated figure to reflect the current animation pose
		SetupPose( self, gameLocal.time );
	}

// [EN] Clip models follow the bodies.
// [RU] Клип-модели следуют за телами.
	physicsObj.UpdateClipModels();

// [EN] Push bodies out of solid geometry before simulating.
// [RU] Вытолкнуть тела из твёрдой геометрии до симуляции.
	TestSolid();

// [EN] Start the simulation.
// [RU] Запустить симуляцию.
	Start();

// [EN] Write the pose back to the skeleton.
// [RU] Записать позу обратно в скелет.
	UpdateAnimation();

// [EN] Original comment: update the render entity origin and axis.
// [RU] Комментарий оригинала: обновить позицию и ось render entity.
	// update the render entity origin and axis
// [EN] Let the entity recompute its model.
// [RU] Пусть сущность пересчитает свою модель.
	self->UpdateModel();

// [EN] Original comment: make sure the renderer gets the updated origin and axis.
// [RU] Комментарий оригинала: убедиться, что рендерер получил новые позицию и ось.
	// make sure the renderer gets the updated origin and axis
// [EN] And present them.
// [RU] И отправить их.
	self->Present();
}

/*
================
idAF::Stop
================
*/
// [EN] Stop: stops the AF simulation.
// [RU] Stop: останавливает симуляцию AF.
void idAF::Stop( void ) {
// [EN] Original comment: disable the articulated figure for collision detection.
// [RU] Комментарий оригинала: отключить сочленённую фигуру от столкновений.
	// disable the articulated figure for collision detection
// [EN] Remove its clip models from the world.
// [RU] Убрать её клип-модели из мира.
	physicsObj.UnlinkClip();
// [EN] Mark inactive.
// [RU] Пометить неактивной.
	isActive = false;
}

/*
================
idAF::Rest
================
*/
// [EN] Rest: puts the physics to sleep (it wakes up on impacts).
// [RU] Rest: укладывает физику в сон (она проснётся при ударах).
void idAF::Rest( void ) {
// [EN] Ask the physics object to rest.
// [RU] Попросить физический объект успокоиться.
	physicsObj.PutToRest();
}

/*
================
// [EN] Original documentation: only moves constraints that bind the entity to another entity.
// [RU] Исходная документация: двигает только ограничения, привязывающие сущность к другой сущности.
idAF::SetConstraintPosition

  Only moves constraints that bind the entity to another entity.
================
*/
// [EN] SetConstraintPosition: moves a binding constraint to a new position.
// [RU] SetConstraintPosition: сдвигает связывающее ограничение в новую позицию.
// @param name [EN] constraint name / [RU] имя ограничения
// @param pos [EN] new anchor position / [RU] новая позиция крепления
void idAF::SetConstraintPosition( const char *name, const idVec3 &pos ) {
// [EN] constraint: found constraint.
// [RU] constraint: найденное ограничение.
	idAFConstraint *constraint;

// [EN] Look it up by name.
// [RU] Найти его по имени.
	constraint = GetPhysics()->GetConstraint( name );

// [EN] Missing: warn.
// [RU] Нет: предупредить.
	if ( !constraint ) {
		gameLocal.Warning( "can't find a constraint with the name '%s'", name );
		return;
	}

// [EN] Only constraints with body2 == NULL bind this entity to another one.
// [RU] Только ограничения с body2 == NULL привязывают эту сущность к другой.
	if ( constraint->GetBody2() != NULL ) {
		gameLocal.Warning( "constraint '%s' does not bind to another entity", name );
		return;
	}

// [EN] Dispatch on the concrete type.
// [RU] Ветвление по конкретному типу.
	switch( constraint->GetType() ) {
// [EN] Ball-and-socket: translate by the difference to the anchor.
// [RU] Шар в гнезде: сдвинуть на разницу до точки крепления.
		case CONSTRAINT_BALLANDSOCKETJOINT: {
			idAFConstraint_BallAndSocketJoint *bs = static_cast<idAFConstraint_BallAndSocketJoint *>(constraint);
			bs->Translate( pos - bs->GetAnchor() );
			break;
		}
// [EN] Universal joint.
// [RU] Универсальный сустав.
		case CONSTRAINT_UNIVERSALJOINT: {
			idAFConstraint_UniversalJoint *uj = static_cast<idAFConstraint_UniversalJoint *>(constraint);
			uj->Translate( pos - uj->GetAnchor() );
			break;
		}
// [EN] Hinge.
// [RU] Шарнир.
		case CONSTRAINT_HINGE: {
			idAFConstraint_Hinge *hinge = static_cast<idAFConstraint_Hinge *>(constraint);
			hinge->Translate( pos - hinge->GetAnchor() );
			break;
		}
// [EN] Other types cannot be moved this way.
// [RU] Другие типы так сдвинуть нельзя.
		default: {
			gameLocal.Warning( "cannot set the constraint position for '%s'", name );
			break;
		}
	}
}

/*
================
idAF::SaveState
================
*/
// [EN] SaveState: writes body positions/orientations into a dictionary.
// [RU] SaveState: записывает позиции и ориентации тел в словарь.
// @param args [EN] destination dictionary / [RU] словарь-приёмник
void idAF::SaveState( idDict &args ) const {
// [EN] i: joint conversion index.
// [RU] i: индекс преобразования суставов.
	int i;
// [EN] body: current body.
// [RU] body: текущее тело.
	idAFBody *body;
// [EN] key/value: temporary strings.
// [RU] key/value: временные строки.
	idStr key, value;

// [EN] For every linked body.
// [RU] Для каждого связанного тела.
	for ( i = 0; i < jointMods.Num(); i++ ) {
// [EN] The body.
// [RU] Тело.
		body = physicsObj.GetBody( jointMods[i].bodyId );

// [EN] Key "body <name>".
// [RU] Ключ "body <имя>".
		key = "body " + body->GetName();
// [EN] Value "origin angles".
// [RU] Значение "позиция углы".
		value = body->GetWorldOrigin().ToString( 8 );
		value += " ";
		value += body->GetWorldAxis().ToAngles().ToString( 8 );
// [EN] Store it.
// [RU] Сохранить.
		args.Set( key, value );
	}
}

/*
================
idAF::LoadState
================
*/
// [EN] LoadState: reads the body positions/orientations written by SaveState.
// [RU] LoadState: читает позиции и ориентации тел, записанные SaveState.
// @param args [EN] source dictionary / [RU] словарь-источник
void idAF::LoadState( const idDict &args ) {
// [EN] kv: current dictionary entry.
// [RU] kv: текущая запись словаря.
	const idKeyValue *kv;
// [EN] name: body name.
// [RU] name: имя тела.
	idStr name;
// [EN] body: resolved body.
// [RU] body: найденное тело.
	idAFBody *body;
// [EN] origin/angles: parsed transform.
// [RU] origin/angles: разобранная трансформация.
	idVec3 origin;
	idAngles angles;

// [EN] First entry with the "body " prefix.
// [RU] Первая запись с префиксом "body ".
	kv = args.MatchPrefix( "body ", NULL );
// [EN] Walk all of them.
// [RU] Обойти все.
	while ( kv ) {

// [EN] Remove the prefix to get the body name.
// [RU] Убрать префикс, чтобы получить имя тела.
		name = kv->GetKey();
		name.Strip( "body " );
// [EN] Find the body.
// [RU] Найти тело.
		body = physicsObj.GetBody( name );
		if ( body ) {
// [EN] Parse "x y z pitch yaw roll".
// [RU] Разобрать "x y z pitch yaw roll".
			sscanf( kv->GetValue(), "%f %f %f %f %f %f", &origin.x, &origin.y, &origin.z, &angles.pitch, &angles.yaw, &angles.roll );
// [EN] Apply position...
// [RU] Применить позицию...
			body->SetWorldOrigin( origin );
// [EN] ...and orientation.
// [RU] ...и ориентацию.
			body->SetWorldAxis( angles.ToMat3() );
// [EN] Unknown body: warn.
// [RU] Неизвестное тело: предупредить.
		} else {
			gameLocal.Warning("Unknown body part %s in articulated figure %s", name.c_str(), this->name.c_str()); 
		}

// [EN] Next entry.
// [RU] Следующая запись.
		kv = args.MatchPrefix( "body ", kv );
	}

// [EN] Clip models moved with the bodies.
// [RU] Клип-модели сдвинулись вместе с телами.
	physicsObj.UpdateClipModels();
}

/*
================
idAF::AddBindConstraints
================
*/
// [EN] AddBindConstraints: creates constraints that bind the AF to other entities, from spawn args.
// [RU] AddBindConstraints: создаёт ограничения, привязывающие AF к другим сущностям, по spawnargs.
void idAF::AddBindConstraints( void ) {
// [EN] kv: current spawn arg.
// [RU] kv: текущий spawnarg.
	const idKeyValue *kv;
// [EN] name: constraint name.
// [RU] name: имя ограничения.
	idStr name;
// [EN] body: target body.
// [RU] body: целевое тело.
	idAFBody *body;
// [EN] lexer: parses the bindConstraint value.
// [RU] lexer: разбирает значение bindConstraint.
	idLexer lexer;
// [EN] type/bodyName/jointName: tokens of the value.
// [RU] type/bodyName/jointName: токены значения.
	idToken type, bodyName, jointName;
// [EN] origin/renderOrigin: joint and model positions.
// [RU] origin/renderOrigin: позиции сустава и модели.
	idVec3 origin, renderOrigin;
// [EN] axis/renderAxis: joint and model orientations.
// [RU] axis/renderAxis: ориентации сустава и модели.
	idMat3 axis, renderAxis;

// [EN] Requires a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return;
	}

// [EN] Spawn args of the owner.
// [RU] Spawnargs владельца.
	const idDict &args = self->spawnArgs;

// [EN] Original comment: get the render position.
// [RU] Комментарий оригинала: получить позицию рендера.
	// get the render position
// [EN] Base body frame.
// [RU] Система базового тела.
	origin = physicsObj.GetOrigin( 0 );
	axis = physicsObj.GetAxis( 0 );
// [EN] Model frame derived from it.
// [RU] Система модели, выведенная из неё.
	renderAxis = baseAxis.Transpose() * axis;
	renderOrigin = origin - baseOrigin * renderAxis;

// [EN] Original comment: parse all the bind constraints.
// [RU] Комментарий оригинала: разобрать все связывающие ограничения.
	// parse all the bind constraints
// [EN] For each "bindConstraint <name>" key.
// [RU] Для каждого ключа "bindConstraint <имя>".
	for ( kv = args.MatchPrefix( "bindConstraint ", NULL ); kv; kv = args.MatchPrefix( "bindConstraint ", kv ) ) {
// [EN] The full key...
// [RU] Полный ключ...
		name = kv->GetKey();
// [EN] ...minus the prefix is the constraint name.
// [RU] ...минус префикс — имя ограничения.
		name.Strip( "bindConstraint " );

// [EN] Parse the value as tokens.
// [RU] Разобрать значение на токены.
		lexer.LoadMemory( kv->GetValue(), kv->GetValue().Length(), kv->GetKey() );
// [EN] First token: the type.
// [RU] Первый токен: тип.
		lexer.ReadToken( &type );

// [EN] Second token: the body name.
// [RU] Второй токен: имя тела.
		lexer.ReadToken( &bodyName );
// [EN] Resolve it.
// [RU] Найти его.
		body = physicsObj.GetBody( bodyName );
// [EN] Unknown body: warn, free the lexer and skip.
// [RU] Неизвестное тело: предупредить, освободить лексер и пропустить.
		if ( !body ) {
			gameLocal.Warning( "idAF::AddBindConstraints: body '%s' not found on entity '%s'", bodyName.c_str(), self->name.c_str() );
			lexer.FreeSource();
			continue;
		}

// [EN] Type "fixed": a fixed constraint to the world.
// [RU] Тип "fixed": фиксированное ограничение к миру.
		if ( type.Icmp( "fixed" ) == 0 ) {
// [EN] c: the new constraint.
// [RU] c: новое ограничение.
			idAFConstraint_Fixed *c;

// [EN] body2 = NULL means "bound to the world".
// [RU] body2 = NULL значит «привязано к миру».
			c = new idAFConstraint_Fixed( name, body, NULL );
// [EN] Register it.
// [RU] Зарегистрировать его.
			physicsObj.AddConstraint( c );
		}
// [EN] Type "ballAndSocket".
// [RU] Тип "ballAndSocket".
		else if ( type.Icmp( "ballAndSocket" ) == 0 ) {
			idAFConstraint_BallAndSocketJoint *c;

// [EN] Create and register.
// [RU] Создать и зарегистрировать.
			c = new idAFConstraint_BallAndSocketJoint( name, body, NULL );
			physicsObj.AddConstraint( c );
// [EN] Third token: the joint whose position is the anchor.
// [RU] Третий токен: сустав, чья позиция задаёт точку крепления.
			lexer.ReadToken( &jointName );

// [EN] Resolve the joint.
// [RU] Найти сустав.
			jointHandle_t joint = animator->GetJointHandle( jointName );
// [EN] Unknown: warn (it continues with an invalid joint below, an original quirk).
// [RU] Неизвестен: предупредить (ниже продолжается с недействительным суставом — особенность оригинала).
			if ( joint == INVALID_JOINT ) {
				gameLocal.Warning( "idAF::AddBindConstraints: joint '%s' not found", jointName.c_str() );
			}

// [EN] Joint transform at the current time.
// [RU] Трансформация сустава на текущем времени.
			animator->GetJointTransform( joint, gameLocal.time, origin, axis );
// [EN] Anchor in world space.
// [RU] Точка крепления в мире.
			c->SetAnchor( renderOrigin + origin * renderAxis );
		}
// [EN] Type "universal".
// [RU] Тип "universal".
		else if ( type.Icmp( "universal" ) == 0 ) {
			idAFConstraint_UniversalJoint *c;

// [EN] Create and register.
// [RU] Создать и зарегистрировать.
			c = new idAFConstraint_UniversalJoint( name, body, NULL );
			physicsObj.AddConstraint( c );
// [EN] Joint token.
// [RU] Токен сустава.
			lexer.ReadToken( &jointName );

// [EN] Resolve it.
// [RU] Найти его.
			jointHandle_t joint = animator->GetJointHandle( jointName );
// [EN] Unknown: warn (same quirk as above).
// [RU] Неизвестен: предупредить (та же особенность).
			if ( joint == INVALID_JOINT ) {
				gameLocal.Warning( "idAF::AddBindConstraints: joint '%s' not found", jointName.c_str() );
			}
// [EN] Joint transform.
// [RU] Трансформация сустава.
			animator->GetJointTransform( joint, gameLocal.time, origin, axis );
// [EN] Anchor.
// [RU] Точка крепления.
			c->SetAnchor( renderOrigin + origin * renderAxis );
// [EN] Shafts along +Z and -Z.
// [RU] Оси вдоль +Z и -Z.
			c->SetShafts( idVec3( 0, 0, 1 ), idVec3( 0, 0, -1 ) );
		}
// [EN] Anything else: warn and ignore.
// [RU] Всё остальное: предупредить и проигнорировать.
		else {
			gameLocal.Warning( "idAF::AddBindConstraints: unknown constraint type '%s' on entity '%s'", type.c_str(), self->name.c_str() );
		}

// [EN] Release the lexer.
// [RU] Освободить лексер.
		lexer.FreeSource();
	}

// [EN] Remember that they exist (so Restore can recreate them).
// [RU] Запомнить, что они есть (чтобы Restore мог их создать).
	hasBindConstraints = true;
}

/*
================
idAF::RemoveBindConstraints
================
*/
// [EN] RemoveBindConstraints: removes the constraints created by AddBindConstraints.
// [RU] RemoveBindConstraints: удаляет ограничения, созданные AddBindConstraints.
void idAF::RemoveBindConstraints( void ) {
// [EN] kv: current spawn arg.
// [RU] kv: текущий spawnarg.
	const idKeyValue *kv;

// [EN] Requires a loaded AF.
// [RU] Нужна загруженная AF.
	if ( !IsLoaded() ) {
		return;
	}

// [EN] Spawn args of the owner.
// [RU] Spawnargs владельца.
	const idDict &args = self->spawnArgs;
// [EN] name: constraint name.
// [RU] name: имя ограничения.
	idStr name;

// [EN] First bindConstraint entry.
// [RU] Первая запись bindConstraint.
	kv = args.MatchPrefix( "bindConstraint ", NULL );
// [EN] Walk them all.
// [RU] Обойти все.
	while ( kv ) {
// [EN] Extract the name...
// [RU] Извлечь имя...
		name = kv->GetKey();
// [EN] ...from the key.
// [RU] ...из ключа.
		name.Strip( "bindConstraint " );

// [EN] Delete the constraint if it exists.
// [RU] Удалить ограничение, если оно есть.
		if ( physicsObj.GetConstraint( name ) ) {
            physicsObj.DeleteConstraint( name );
		}

// [EN] Next entry.
// [RU] Следующая запись.
		kv = args.MatchPrefix( "bindConstraint ", kv );
	}

// [EN] They no longer exist.
// [RU] Их больше нет.
	hasBindConstraints = false;
}
