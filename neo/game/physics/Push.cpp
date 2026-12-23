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
===============================================================================

	[EN] File overview: implementation of idPush (declared in Push.h). idPush
	     moves a "pusher" entity (for example a moving door/platform driven by
	     idPhysics_Parametric, or the player via idPhysics_Player) and pushes
	     other entities that are in the way. A collision trace (trace_t) reports
	     how far the movement succeeded: fraction = completed part of the move
	     (0..1), endpos/endAxis = resulting pose, c = contact information
	     (entityNum, point, normal, ...). Collision shapes in Doom 3 are clip
	     models attached to entities' idPhysics objects; the clip world is the
	     spatial index that finds colliding clip models. Every entity holds a
	     physics object (idPhysics) with origin, axis, mass, clip mask, etc.
	     MAX_GENTITIES is the engine-wide limit on entities.
	     This file has two implementations selected by NEW_PUSH (declared in
	     Push.h and disabled/commented out in the original code, so the classic
	     #else branch is what actually ships):
	       - classic path (default): ClipTranslationalPush / ClipRotationalPush
	         collect nearby entities, filter them with DiscardEntities(), then
	         call TryTranslatePushEntity() / TryRotatePushEntity() for each one.
	         A push is all-or-nothing: if any entity is blocked, results.fraction
	         becomes 0 and the pusher's new pose is rejected by ClipPush().
	       - experimental NEW_PUSH path: builds a sorted "pushed group" and clips
	         all group members against the world together.
	     PUSHFL_* flags (see Push.h): ONLYMOVEABLE (only idMoveable),
	     NOGROUNDENTITIES (skip entities the pusher stands on), CLIP (also clip
	     against non-pushable world), CRUSH (damage blocking entities),
	     APPLYIMPULSE (give pushed entities an impulse so they keep moving).
	     Before moving a pusher, the caller (Entity.cpp / idPhysics_Player.cpp)
	     calls InitSavingPushedEntityPositions(); SaveEntityPosition() records
	     each moved entity's physics state, and RestorePushedEntityPositions()
	     rolls them back if the move is blocked.
	     Engine terms used below: spawnArgs = key/value spawn arguments of an
	     entity from the map; idAFEntity / AF = articulated figure (ragdoll-like
	     multi-body physics creature or prop); gib = break an entity into pieces
	     (EV_Gib event); projectile = idProjectile (rocket, plasma ball, ...);
	     event = idEntity::ProcessEvent script/engine event identified by EV_*
	     event declarations; trace model = a clip model used for sweeps
	     (IsTraceModel()).

	[RU] Обзор файла: реализация idPush (объявлен в Push.h). idPush двигает
	     «толкающую» сущность (например, движущуюся дверь/платформу под
	     управлением idPhysics_Parametric или игрока через idPhysics_Player) и
	     толкает другие сущности, оказавшиеся на пути. Трасса столкновений
	     (trace_t) сообщает, насколько удалось перемещение: fraction — доля
	     пройденного пути (0..1), endpos/endAxis — итоговые позиция и оси,
	     c — контакт (entityNum, точка, нормаль и т.д.). Формы столкновений в
	     Doom 3 — это клип-модели (clip model), прикреплённые к физическим
	     объектам сущностей (idPhysics); clip-мир — пространственный индекс,
	     который находит сталкивающиеся клип-модели. У каждой сущности есть
	     физический объект (idPhysics): origin, оси, масса, clip-маска и т.д.
	     MAX_GENTITIES — общий лимит числа сущностей в движке.
	     В файле две реализации, выбираемые макросом NEW_PUSH (объявлен в
	     Push.h и в оригинале закомментирован, поэтому реально компилируется
	     классическая ветка #else):
	       - классический путь (по умолчанию): ClipTranslationalPush /
	         ClipRotationalPush собирают соседние сущности, фильтруют их через
	         DiscardEntities() и вызывают TryTranslatePushEntity() /
	         TryRotatePushEntity(). Толкание работает по принципу «всё или
	         ничего»: если хоть одна сущность заблокирована, results.fraction
	         становится 0, и ClipPush() отклоняет новую позу толкающего.
	       - экспериментальный путь NEW_PUSH: строит отсортированную «группу
	         толкаемых» и проверяет столкновения всех участников группы с миром.
	     Флаги PUSHFL_* (см. Push.h): ONLYMOVEABLE (только idMoveable),
	     NOGROUNDENTITIES (не толкать сущности под толкающим), CLIP (учитывать
	     столкновения с неподвижным миром), CRUSH (наносить урон мешающим),
	     APPLYIMPULSE (прикладывать импульс, чтобы сдвинутые объекты
	     продолжили движение).
	     Перед движением вызывающий код (Entity.cpp / idPhysics_Player.cpp)
	     вызывает InitSavingPushedEntityPositions(); SaveEntityPosition()
	     запоминает физическое состояние каждой сдвинутой сущности, а
	     RestorePushedEntityPositions() откатывает их, если движение
	     заблокировано.
	     Термины движка ниже: spawnArgs — ключи/значения аргументов спавна
	     сущности из карты; idAFEntity / AF — сочленённая фигура (многотельная
	     физика вроде рэгдолла); gib — разбить сущность на куски (событие
	     EV_Gib); projectile — idProjectile (ракета, плазма и т.п.); event —
	     событие сущности idEntity::ProcessEvent, объявленное через EV_*;
	     trace model — клип-модель, используемая для свипов (IsTraceModel()).

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"


/*
============
idPush::InitSavingPushedEntityPositions
============
*/
/*
====================
[EN] InitSavingPushedEntityPositions: resets the bookkeeping of pushed
     entities (numPushed = 0) at the start of a new pusher movement. The old
     pushed[] entries are not cleared, only forgotten; saved physics states are
     restored only if the caller invokes RestorePushedEntityPositions().
[RU] InitSavingPushedEntityPositions: сбрасывает учёт сдвинутых сущностей
     (numPushed = 0) в начале нового перемещения толкающего объекта. Старые
     записи pushed[] не очищаются, а лишь забываются; сохранённые состояния
     физики восстанавливаются только при вызове RestorePushedEntityPositions().
====================
*/
void idPush::InitSavingPushedEntityPositions( void ) {
	// [EN] Forget all previously saved entries; no saved states are restored here.
	// [RU] Забываем все ранее сохранённые записи; состояния здесь не восстанавливаются.
	numPushed = 0;
}

/*
============
idPush::SaveEntityPosition
============
*/
/*
====================
[EN] SaveEntityPosition: remembers `ent` in pushed[] (if not already there)
     and saves its current physics state via idPhysics::SaveState(), so the
     push can be undone later with RestorePushedEntityPositions(). For actors
     (idActor descendants) it also stores the accumulated delta view angles
     (the view rotation applied to a standing actor while it is carried by the
     pusher). It is called right before an entity is actually moved. If the
     array is full (numPushed >= MAX_GENTITIES) it raises a fatal game error
     through gameLocal.Error() (which normally aborts the current game/map
     rather than returning); the `return` after it is only a formality.
     @param ent [EN] entity whose position/physics state must be remembered [RU] сущность, чьё положение/состояние физики нужно запомнить
[RU] SaveEntityPosition: запоминает `ent` в pushed[] (если её там ещё нет) и
     сохраняет текущее состояние физики через idPhysics::SaveState(), чтобы
     толкание можно было отменить в RestorePushedEntityPositions(). Для
     актёров (наследников idActor) дополнительно сохраняются накопленные delta
     view angles (поворот камеры/взгляда, применяемый к актёру, стоящему на
     толкающем объекте). Вызывается непосредственно перед реальным сдвигом
     сущности. При переполнении массива (numPushed >= MAX_GENTITIES) вызывает
     фатальную ошибку игры через gameLocal.Error() (обычно прерывает текущую
     игру/карту, а не возвращает управление); `return` после неё — формальность.
====================
*/
void idPush::SaveEntityPosition( idEntity *ent ) {
	// [EN] i: loop index used to search pushed[] for a duplicate entity.
	// [RU] i: индекс цикла для поиска уже сохранённой сущности в pushed[].
	int i;

	// [EN] If the physics state of this entity is already saved, do nothing (avoid duplicates).
	// [RU] Если физическое состояние этой сущности уже сохранено, ничего не делаем (без дублей).
	// if already saved the physics state for this entity
	for ( i = 0; i < numPushed; i++ ) {
		if ( pushed[i].ent == ent ) {
			return;
		}
	}

	// [EN] Do not overflow pushed[]: the engine cannot track more than MAX_GENTITIES entities.
	// [RU] Не переполнять pushed[]: движок не может отслеживать больше MAX_GENTITIES сущностей.
	// don't overflow
	if ( numPushed >= MAX_GENTITIES ) {
		// [EN] gameLocal.Error reports a fatal error (file, line and this text) and normally aborts the current game/map.
		// [RU] gameLocal.Error сообщает фатальную ошибку (файл, строка и этот текст) и обычно прерывает текущую игру/карту.
		gameLocal.Error( "more than MAX_GENTITIES pushed entities" );
		return;
	}

	// [EN] Store the entity pointer in the next free slot of pushed[].
	// [RU] Записываем указатель на сущность в следующий свободный слот pushed[].
	pushed[numPushed].ent = ent;

	// [EN] If the entity is an actor (runtime class check idActor::Type; only actors have view angles).
	// [RU] Если сущность — актёр (проверка класса idActor::Type во время выполнения; углы обзора есть только у актёров).
	// if the entity is an actor
	if ( ent->IsType( idActor::Type ) ) {
		// [EN] Save the accumulated delta view angles; static_cast is safe because of the IsType() check above.
		// [RU] Сохраняем накопленные delta view angles; static_cast безопасен благодаря проверке IsType() выше.
		// save the delta view angles
		pushed[numPushed].deltaViewAngles = static_cast<idActor *>(ent)->GetDeltaViewAngles();
	}

	// [EN] Save the physics state into the physics object's internal backup (idPhysics::SaveState).
	// [RU] Сохраняем состояние физики во внутренний backup физического объекта (idPhysics::SaveState).
	// save the physics state
	// [EN] idPhysics::RestoreState() will later restore exactly this snapshot.
	// [RU] idPhysics::RestoreState() позже восстановит именно этот снимок.
	ent->GetPhysics()->SaveState();

	numPushed++;
}

/*
============
idPush::RestorePushedEntityPositions
============
*/
/*
====================
[EN] RestorePushedEntityPositions: undoes the current push by walking pushed[]
     from 0 to numPushed-1. For each saved actor it restores the saved delta
     view angles (via idActor::SetDeltaViewAngles) and then restores the physics
     state saved earlier with idPhysics::RestoreState(). numPushed is NOT reset
     here (InitSavingPushedEntityPositions does that at the beginning of the
     next movement), so calling this twice in a row restores the same backup
     twice. Called by Entity.cpp when a pusher team is blocked.
[RU] RestorePushedEntityPositions: отменяет текущее толкание, проходя по
     pushed[] от 0 до numPushed-1. Для каждого сохранённого актёра
     восстанавливаются сохранённые delta view angles
     (idActor::SetDeltaViewAngles), затем восстанавливается состояние физики,
     сохранённое ранее через idPhysics::RestoreState(). numPushed здесь НЕ
     сбрасывается (это делает InitSavingPushedEntityPositions в начале
     следующего движения), поэтому повторный вызов подряд дважды восстановит
     один и тот же backup. Вызывается из Entity.cpp, когда группа толкающего
     заблокирована.
====================
*/
void idPush::RestorePushedEntityPositions( void ) {
	// [EN] i: loop index over the saved pushed[] entries.
	// [RU] i: индекс цикла по сохранённым записям pushed[].
	int i;

	for ( i = 0; i < numPushed; i++ ) {

		// [EN] If the entity is an actor, restore its view angle delta first.
		// [RU] Если сущность — актёр, сначала восстанавливаем её delta углов обзора.
		// if the entity is an actor
		if ( pushed[i].ent->IsType( idActor::Type ) ) {
			// [EN] Set back the delta view angles saved by SaveEntityPosition().
			// [RU] Возвращаем delta view angles, сохранённые в SaveEntityPosition().
			// set back the delta view angles
			static_cast<idActor *>(pushed[i].ent)->SetDeltaViewAngles( pushed[i].deltaViewAngles );
		}

		// [EN] Restore the physics position/orientation/velocity captured by SaveState().
		// [RU] Восстанавливаем позицию/ориентацию/скорость физики, сохранённые SaveState().
		// restore the physics state
		pushed[i].ent->GetPhysics()->RestoreState();
	}
}

/*
============
idPush::RotateEntityToAxial
============
*/
/*
====================
[EN] RotateEntityToAxial: tries to bring a rotated entity (typically an actor
     with idPhysics_Actor, whose bounding box is expected to stay axis-aligned)
     back to the identity orientation mat3_identity. It builds the reverse of
     the current rotation around `rotationPoint` and sweeps the entity with
     idPhysics::ClipRotation(). Up to 4 attempts are made; after a partial
     rotation the sweep stops at a collision and the next attempt rotates
     around that collision point. If the remaining rotation angle is exactly
     0.0f, the axis is forced to mat3_identity (workaround for tiny float
     residues that would otherwise leave the entity stuck). On success the
     entity's physics origin/axis are updated; on failure (still rotated after
     4 attempts) it returns false and leaves the entity in its last pose.
     Called from the rotational push code (NEW_PUSH and TryRotatePushEntity).
     @param ent [EN] entity whose physics orientation should be returned to axial [RU] сущность, чью ориентацию физики нужно вернуть к осевой
     @param rotationPoint [EN] world-space point (world units) around which to rotate; after a collision it becomes the hit point [RU] точка в мировых координатах (мировые юниты), вокруг которой выполняется поворот; после столкновения — точка удара
     @return [EN] true if the entity is axis-aligned (or already was), false if it is still rotated after 4 attempts [RU] true, если сущность выровнена по осям (или уже была), false — если после 4 попыток осталась повёрнутой
[RU] RotateEntityToAxial: пытается вернуть повёрнутую сущность (обычно актёра
     с idPhysics_Actor, чей ограничивающий бокс должен оставаться параллельным
     осям мира) к единичной ориентации mat3_identity. Строит обратный поворот
     вокруг `rotationPoint` и свипит сущность через idPhysics::ClipRotation().
     Делается не более 4 попыток; при частичном повороте свип останавливается
     на столкновении, и следующая попытка вращает вокруг этой точки
     столкновения. Если оставшийся угол поворота ровно 0.0f, оси
     принудительно ставятся в mat3_identity (обход крошечных ошибок float,
     из-за которых сущность могла бы «застрять»). При успехе origin/оси физики
     обновляются; при неудаче (сущность всё ещё повёрнута после 4 попыток)
     возвращается false, а сущность остаётся в последней позе.
     Вызывается из кода вращательного толкания (NEW_PUSH и TryRotatePushEntity).
====================
*/
bool idPush::RotateEntityToAxial( idEntity *ent, idVec3 rotationPoint ) {
	// [EN] i: attempt counter (0..3), at most four rotations are tried.
	// [RU] i: счётчик попыток (0..3), делается не более четырёх поворотов.
	int i;
	// [EN] trace: result of each ClipRotation() sweep: fraction, endpos, endAxis, contact.
	// [RU] trace: результат каждого свипа ClipRotation(): fraction, endpos, endAxis, контакт.
	trace_t trace;
	// [EN] rotation: reverse rotation built from the current axis, re-origined for each attempt.
	// [RU] rotation: обратный поворот, построенный из текущих осей и переставляемый по точке на каждую попытку.
	idRotation rotation;
	// [EN] axis: current physics orientation; IsRotated() checks identity, ToRotation() converts it to a rotation.
	// [RU] axis: текущая ориентация физики; IsRotated() проверяет единичность, ToRotation() превращает её в поворот.
	idMat3 axis;
	// [EN] physics: cached physics object of ent (fetched once).
	// [RU] physics: кэшированный физический объект ent (берётся один раз).
	idPhysics *physics;

	physics = ent->GetPhysics();
	axis = physics->GetAxis();
	// [EN] Already axis-aligned (identity orientation): nothing to do.
	// [RU] Уже выровнена по осям (единичная ориентация): делать нечего.
	if ( !axis.IsRotated() ) {
		return true;
	}
	// [EN] Try to rotate the bounding box back to axial with at most four rotation sweeps.
	// [RU] Пытаемся вернуть ограничивающий бокс к осям не более чем за четыре поворота.
	// try to rotate the bbox back to axial with at most four rotations
	for ( i = 0; i < 4; i++ ) {
		axis = physics->GetAxis();
		// [EN] Build the rotation that describes the current orientation, then negate it (Scale(-1)) to undo it around rotationPoint.
		// [RU] Строим поворот, описывающий текущую ориентацию, и инвертируем его (Scale(-1)), чтобы отменить вокруг rotationPoint.
		rotation = axis.ToRotation();
		rotation.Scale( -1 );
		rotation.SetOrigin( rotationPoint );
		// [EN] Tiny float residues in the clip axis can get the entity stuck; if the angle is exactly 0, force identity axes.
		// [RU] Крошечные остатки float в осях могут «застрять»; если угол ровно 0, принудительно ставим единичные оси.
		// tiny float numbers in the clip axis, this can get the entity stuck
		if ( rotation.GetAngle() == 0.0f ) {
			physics->SetAxis( mat3_identity );
			return true;
		}
		//
		// [EN] Sweep the entity's own clip model against the world (model = NULL). Original code re-fetches ent->GetPhysics() here instead of using the cached `physics` pointer (same object).
		// [RU] Свип собственной клип-модели сущности против мира (model = NULL). В оригинале здесь снова вызывается ent->GetPhysics() вместо кэшированного `physics` (тот же объект).
		ent->GetPhysics()->ClipRotation( trace, rotation, NULL );
		// [EN] If the full reverse rotation is possible, set the bbox to its final axial position/orientation.
		// [RU] Если полный обратный поворот возможен, ставим бокс в окончательную осевую позицию/ориентацию.
		// if the full rotation is possible
		if ( trace.fraction >= 1.0f ) {
			// [EN] Set the bbox in its final axial position (origin follows the rotation arc) and force identity axes.
			// [RU] Ставим бокс в окончательную осевую позицию (origin следует по дуге поворота) и принудительно ставим единичные оси.
			// set bbox in final axial position
			physics->SetOrigin( trace.endpos );
			physics->SetAxis( mat3_identity );
			return true;
		}
		// [EN] If only a partial rotation was possible (fraction > 0), accept that partial pose.
		// [RU] Если возможен только частичный поворот (fraction > 0), принимаем эту частичную позу.
		// if partial rotation was possible
		else if ( trace.fraction > 0.0f ) {
			// [EN] Partial rotation: move to trace.endpos and apply the partially rotated axes trace.endAxis.
			// [RU] Частичный поворот: переходим в trace.endpos и применяем частично повёрнутые оси trace.endAxis.
			// partial rotation
			physics->SetOrigin( trace.endpos );
			physics->SetAxis( trace.endAxis );
		}
		// [EN] Next attempt rotates around the collision point (unless fraction stayed 0, in which case the same point is retried).
		// [RU] Следующая попытка вращает вокруг точки столкновения (если fraction остался 0, повторяется та же точка).
		// next rotate around collision point
		rotationPoint = trace.c.point;
	}
	return false;
}

// [EN] ===== Experimental NEW_PUSH implementation (disabled in the original code). =====
//      Compiled only when NEW_PUSH is defined (see Push.h). It uses pushedGroup[]
//      and a group-based all-or-nothing algorithm instead of Try*PushEntity().
// [RU] ===== Экспериментальная реализация NEW_PUSH (в оригинале отключена). =====
//      Компилируется только при определённом NEW_PUSH (см. Push.h). Использует
//      pushedGroup[] и групповой алгоритм «всё или ничего» вместо Try*PushEntity().
#ifdef NEW_PUSH

/*
============
idPush::CanPushEntity
============
*/
/*
====================
[EN] CanPushEntity (NEW_PUSH only): decides whether `ent` is a valid push
     candidate for `pusher`. Checks, in order: physics pushable flag, clip mask
     intersects the pusher's contents (so the two can actually collide), the
     entity is not a noclip client/player, PUSHFL_ONLYMOVEABLE restricts to
     idMoveable, and PUSHFL_NOGROUNDENTITIES rejects entities the original
     `initialPusher` stands on. Note: original code checks `ent->client &&
     ent->client->noclip` here, whereas classic DiscardEntities checks
     idPlayer::Type; also in the group loop `pusher` receives the current group
     member (curPusher) while `initialPusher` is the real mover.
     @param ent [EN] candidate entity to test [RU] сущность-кандидат для проверки
     @param pusher [EN] entity that is doing the pushing (or current group member) [RU] толкающая сущность (или текущий участник группы)
     @param initialPusher [EN] original moving entity, used for the ground check [RU] изначально движущаяся сущность, используется для проверки опоры
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @return [EN] true if the entity may be pushed [RU] true, если сущность можно толкать
[RU] CanPushEntity (только NEW_PUSH): решает, является ли `ent` допустимым
     кандидатом для толкания `pusher`. Проверяет по порядку: флаг pushable у
     физики, пересечение clip-маски с contents толкающего (могут ли они вообще
     столкнуться), что сущность не noclip-клиент/игрок, PUSHFL_ONLYMOVEABLE
     (только idMoveable) и PUSHFL_NOGROUNDENTITIES (не толкать то, на чём стоит
     исходный `initialPusher`). Примечание: в оригинале здесь проверяется
     `ent->client && ent->client->noclip`, а классический DiscardEntities —
     idPlayer::Type; также в цикле группы в `pusher` передаётся текущий элемент
     группы (curPusher), а `initialPusher` — настоящий движущийся объект.
====================
*/
bool idPush::CanPushEntity( idEntity *ent, idEntity *pusher, idEntity *initialPusher, const int flags ) {

	// [EN] If the physics object is not pushable (IsPushable() == false), skip it.
	// [RU] Если физический объект не pushable (IsPushable() == false), пропускаем его.
	// if the physics object is not pushable
	if ( !ent->GetPhysics()->IsPushable() ) {
		return false;
	}

	// [EN] If the entity's clip mask does not intersect the pusher's contents mask, they never collide.
	// [RU] Если clip-маска сущности не пересекается с маской contents толкающего, они никогда не столкнутся.
	// if the entity doesn't clip with this pusher
	if ( !( ent->GetPhysics()->GetClipMask() & pusher->GetPhysics()->GetContents() ) ) {
		return false;
	}

	// [EN] Do not push clients/players flying in noclip mode (`ent->client->noclip`; original NEW_PUSH check).
	// [RU] Не толкаем клиентов/игроков в режиме noclip (`ent->client->noclip`; оригинальная проверка NEW_PUSH).
	// don't push players in noclip mode
	if ( ent->client && ent->client->noclip ) {
		return false;
	}

	// [EN] If PUSHFL_ONLYMOVEABLE is set, only idMoveable entities are allowed.
	// [RU] Если задан PUSHFL_ONLYMOVEABLE, разрешены только сущности idMoveable.
	// if we should only push idMoveable entities
	if ( ( flags & PUSHFL_ONLYMOVEABLE ) && !ent->IsType( idMoveable::Type ) ) {
		return false;
	}

	// [EN] If PUSHFL_NOGROUNDENTITIES is set, reject entities that are ground support for the original pusher.
	// [RU] Если задан PUSHFL_NOGROUNDENTITIES, отвергаем сущности, на которых стоит исходный толкающий (IsGroundEntity).
	// if we shouldn't push entities the original pusher rests upon
	if ( flags & PUSHFL_NOGROUNDENTITIES ) {
		if ( initialPusher->GetPhysics()->IsGroundEntity( ent->entityNumber ) ) {
			return false;
		}
	}

	// [EN] All checks passed: the entity may be pushed.
	// [RU] Все проверки пройдены: сущность можно толкать.
	return true;
}

/*
============
idPush::AddEntityToPushedGroup
============
*/
/*
====================
[EN] AddEntityToPushedGroup (NEW_PUSH only): inserts/updates `ent` in the
     pushed group. The group is kept sorted by descending `fraction` (largest
     allowed movement first), because IsFullyPushed() stops scanning at the
     first entry with fraction < 1. If `ent` is already in the group and the
     new fraction is larger, its fraction is raised, groundContact is ANDed
     (so a ground contact lost by any path stays false) and `test` is set to
     true so the entity is re-processed. Otherwise the entry is inserted before
     the first entry with a smaller fraction (shifting entries right), then any
     further duplicate of `ent` later in the array is removed. `test = true`
     marks a new/changed entry that the worklist loop must visit.
     Original oddity: there is no explicit bounds check before
     `pushedGroupSize++` / shifting; if the array already holds MAX_GENTITIES
     entries, pushedGroup[MAX_GENTITIES] would be written out of bounds.
     @param ent [EN] entity to add or update in the group [RU] сущность, добавляемая или обновляемая в группе
     @param fraction [EN] allowed fraction of the full pusher move (0..1; 1 = full move) [RU] допустимая доля полного перемещения толкающего (0..1; 1 = полностью)
     @param groundContact [EN] true if the entity is still touching the ground while being pushed [RU] true, если сущность при толкании всё ещё касается земли
[RU] AddEntityToPushedGroup (только NEW_PUSH): вставляет/обновляет `ent` в
     группе толкаемых. Группа отсортирована по убыванию `fraction` (сначала
     самые большие допустимые перемещения), потому что IsFullyPushed()
     останавливается на первой записи с fraction < 1. Если `ent` уже в группе и
     новый fraction больше, fraction повышается, groundContact объединяется
     через И (потеря контакта с землёй по любому пути остаётся false), а `test`
     ставится в true, чтобы сущность обработалась заново. Иначе запись
     вставляется перед первой записью с меньшим fraction (со сдвигом вправо),
     после чего все последующие дубликаты `ent` удаляются. `test = true`
     помечает новую/изменённую запись, которую должен посетить цикл.
     Особенность оригинала: нет явной проверки границ перед `pushedGroupSize++`
     и сдвигом; если в массиве уже MAX_GENTITIES записей, запись в
     pushedGroup[MAX_GENTITIES] выйдет за пределы массива.
====================
*/
void idPush::AddEntityToPushedGroup( idEntity *ent, float fraction, bool groundContact ) {
	// [EN] i: scan/insertion index in pushedGroup[]; j: shift/removal index.
	// [RU] i: индекс поиска/вставки в pushedGroup[]; j: индекс сдвига/удаления.
	int i, j;

	for ( i = 0; i < pushedGroupSize; i++ ) {
		if ( ent == pushedGroup[i].ent ) {
			// [EN] Existing entry for this entity: raise its fraction, keep ground contact only if both agree, mark for re-test.
			// [RU] Существующая запись этой сущности: повышаем fraction, сохраняем groundContact только при согласии обоих, помечаем для повторной проверки.
			if ( fraction > pushedGroup[i].fraction ) {
				pushedGroup[i].fraction = fraction;
				pushedGroup[i].groundContact &= groundContact;
				pushedGroup[i].test = true;
			}
			return;
		}
		// [EN] First entry with a smaller fraction: shift it and everything after it one slot right, then insert at i.
		// [RU] Первая запись с меньшим fraction: сдвигаем её и всё после неё на слот вправо, затем вставляем в i.
		else if ( fraction > pushedGroup[i].fraction ) {
			for ( j = pushedGroupSize; j > i; j-- ) {
				pushedGroup[j] = pushedGroup[j-1];
			}
			break;
		}
	}

	// [EN] Put the entity into the group at slot i (i == pushedGroupSize means append) with test = true.
	// [RU] Помещаем сущность в группу в слот i (i == pushedGroupSize означает добавление в конец) с test = true.
	// put the entity in the group
	pushedGroupSize++;
	pushedGroup[i].ent = ent;
	pushedGroup[i].fraction = fraction;
	pushedGroup[i].groundContact = groundContact;
	pushedGroup[i].test = true;

	// [EN] Remove any further occurrences of the same entity in the group (original spelling "occurances").
	// [RU] Удаляем все дальнейшие вхождения той же сущности в группе (орфография оригинала "occurances").
	// remove any further occurances of the same entity in the group
	for ( i++; i < pushedGroupSize; i++ ) {
		if ( ent == pushedGroup[i].ent ) {
			for ( j = i+1; j < pushedGroupSize; j++ ) {
				pushedGroup[j-1] = pushedGroup[j];
			}
			pushedGroupSize--;
			break;
		}
	}
}

/*
============
idPush::IsFullyPushed
============
*/
/*
====================
[EN] IsFullyPushed (NEW_PUSH only): returns true only if `ent` is present in
     pushedGroup[] AND no entry encountered before it has fraction < 1.0f.
     Because the group is sorted by descending fraction, all entries with
     fraction == 1 come first; as soon as a partial entry appears the function
     returns false. So an entity is "fully pushed" only when it is one of the
     leading full-movement entries; an unknown entity returns false.
     @param ent [EN] entity to look up in the pushed group [RU] сущность для поиска в группе толкаемых
     @return [EN] true if `ent` is in the group before any partial entry [RU] true, если `ent` есть в группе до первой частичной записи
[RU] IsFullyPushed (только NEW_PUSH): возвращает true, только если `ent` есть в
     pushedGroup[] И ни одна запись до неё не имеет fraction < 1.0f. Так как
     группа отсортирована по убыванию fraction, сначала идут все записи с
     fraction == 1; как только встречается частичная запись, функция
     возвращает false. То есть «полностью продвинутой» считается только одна
     из ведущих записей с полным перемещением; неизвестная сущность даёт false.
====================
*/
bool idPush::IsFullyPushed( idEntity *ent ) {
	// [EN] i: scan index over the sorted pushedGroup[].
	// [RU] i: индекс прохода по отсортированному pushedGroup[].
	int i;

	for ( i = 0; i < pushedGroupSize; i++ ) {
		if ( pushedGroup[i].fraction < 1.0f ) {
			return false;
		}
		if ( ent == pushedGroup[i].ent ) {
			return true;
		}
	}
	return false;
}

/*
============
idPush::ClipTranslationAgainstPusher
============
*/
/*
====================
[EN] ClipTranslationAgainstPusher (NEW_PUSH only): sweeps `ent`'s own clip
     model with `translation` against each clip model of `pusher` separately
     (idPhysics::ClipTranslation with the pusher's model as the "model"
     argument means "collide only with this model") and keeps the smallest
     fraction in `results`. On return `results.fraction` is 1.0f if nothing
     blocked. Note: `results` is only fully overwritten when some clip model
     reports a smaller fraction; if no pusher clip model blocks, only
     results.fraction is initialized and the other fields stay untouched.
     @param results [EN] output trace with the most restrictive collision [RU] выходная трасса с самым строгим столкновением
     @param ent [EN] entity whose clip model is swept [RU] сущность, чья клип-модель свипится
     @param pusher [EN] pusher whose clip models are tested one by one [RU] толкающий, чьи клип-модели проверяются по очереди
     @param translation [EN] translation vector in world units [RU] вектор перемещения в мировых юнитах
     @return [EN] true if blocked (fraction < 1.0) [RU] true, если движение заблокировано (fraction < 1.0)
[RU] ClipTranslationAgainstPusher (только NEW_PUSH): свипит собственную
     клип-модель `ent` на `translation` поочерёдно против каждой клип-модели
     `pusher` (idPhysics::ClipTranslation с моделью толкающего в аргументе
     "model" означает «сталкиваться только с этой моделью») и оставляет
     наименьший fraction в `results`. При возврате results.fraction == 1.0f,
     если ничего не помешало. Примечание: `results` полностью перезаписывается
     только когда какая-то модель дала меньший fraction; если ни одна модель
     толкающего не мешает, инициализируется только results.fraction, а
     остальные поля не трогаются.
====================
*/
bool idPush::ClipTranslationAgainstPusher( trace_t &results, idEntity *ent, idEntity *pusher, const idVec3 &translation ) {
	// [EN] i: clip model index; n: number of clip models owned by pusher's physics.
	// [RU] i: индекс клип-модели; n: число клип-моделей физики толкающего.
	int i, n;
	// [EN] t: scratch trace for the sweep against one clip model of the pusher.
	// [RU] t: временная трасса свипа против одной клип-модели толкающего.
	trace_t t;

	results.fraction = 1.0f;

	n = pusher->GetPhysics()->GetNumClipModels();
	for ( i = 0; i < n; i++ ) {
		ent->GetPhysics()->ClipTranslation( t, translation, pusher->GetPhysics()->GetClipModel( i ) );
		if ( t.fraction < results.fraction ) {
			results = t;
		}
	}
	return ( results.fraction < 1.0f );
}

/*
============
idPush::GetPushableEntitiesForTranslation
============
*/
/*
====================
[EN] GetPushableEntitiesForTranslation (NEW_PUSH only): collects entities near
     the pusher that could be pushed during `translation`. It builds an
     axis-aligned swept bounds (idBounds) covering the pusher's bounds over the
     whole move, expands it by 2 world units as a safety margin, asks the clip
     world for all entities touching it (content mask -1 = all contents), then
     drops `pusher`, `initialPusher` and anything rejected by CanPushEntity(),
     compacting the survivors in `entityList[]`. Original oddity: the
     `maxEntities` parameter is never used — EntitiesTouchingBounds() is called
     with MAX_GENTITIES, so the caller's array must hold MAX_GENTITIES pointers.
     @param pusher [EN] entity whose bounds/movement define the search area [RU] сущность, чьи границы/движение задают область поиска
     @param initialPusher [EN] original pusher to exclude and for ground checks [RU] исходный толкающий: исключается и используется для проверки опоры
     @param flags [EN] PUSHFL_* bit mask passed to CanPushEntity [RU] битовая маска PUSHFL_*, передаётся в CanPushEntity
     @param translation [EN] planned translation in world units [RU] планируемое перемещение в мировых юнитах
     @param entityList [EN] output array of entity pointers, size at least MAX_GENTITIES [RU] выходной массив указателей на сущности, размер не меньше MAX_GENTITIES
     @param maxEntities [EN] unused in original implementation [RU] не используется в оригинальной реализации
     @return [EN] number of pushable entities written to entityList [RU] число сдвигаемых сущностей, записанных в entityList
[RU] GetPushableEntitiesForTranslation (только NEW_PUSH): собирает сущности
     рядом с толкающим, которые можно сдвинуть за `translation`. Строит
     выровненный по осям свипированный bounding box (idBounds), покрывающий
     границы толкающего на всё перемещение, расширяет его на 2 мировые
     единицы как запас, запрашивает у clip-мира все сущности, касающиеся его
     (маска содержимого -1 = всё), затем отбрасывает `pusher`, `initialPusher`
     и всё, что отверг CanPushEntity(), уплотняя оставшихся в `entityList[]`.
     Особенность оригинала: параметр `maxEntities` не используется —
     EntitiesTouchingBounds() вызывается с MAX_GENTITIES, поэтому массив
     вызывающего должен вмещать MAX_GENTITIES указателей.
====================
*/
int idPush::GetPushableEntitiesForTranslation( idEntity *pusher, idEntity *initialPusher, const int flags,
											const idVec3 &translation, idEntity *entityList[], int maxEntities ) {
	// [EN] i: input scan index; n: number returned by EntitiesTouchingBounds(); l: output (compacted) count.
	// [RU] i: индекс входного прохода; n: число, возвращённое EntitiesTouchingBounds(); l: счётчик оставленных (уплотнённых) сущностей.
	int i, n, l;
	// [EN] bounds: local clip-model bounds; pushBounds: axis-aligned world box swept over translation plus 2 units margin.
	// [RU] bounds: локальные границы клип-модели; pushBounds: мировой AABB, свипированный на translation плюс запас 2 юнита.
	idBounds bounds, pushBounds;
	// [EN] physics: physics object of pusher (bounds, origin, axis).
	// [RU] physics: физический объект pusher (границы, origin, оси).
	idPhysics *physics;

	// [EN] Get bounds for the whole movement: FromBoundsTranslation() sweeps the local bounds along origin/axis/translation.
	// [RU] Получаем границы на всё перемещение: FromBoundsTranslation() свипит локальные границы по origin/axis/translation.
	// get bounds for the whole movement
	physics = pusher->GetPhysics();
	bounds = physics->GetBounds();
	pushBounds.FromBoundsTranslation( bounds, physics->GetOrigin(), physics->GetAxis(), translation );
	pushBounds.ExpandSelf( 2.0f );

	// [EN] Get all entities touching the push bounds (content mask -1 = any content, limit MAX_GENTITIES; maxEntities is ignored).
	// [RU] Получаем все сущности, касающиеся pushBounds (маска -1 = любое содержимое, лимит MAX_GENTITIES; maxEntities игнорируется).
	// get all entities within the push bounds
	n = gameLocal.clip.EntitiesTouchingBounds( pushBounds, -1, entityList, MAX_GENTITIES );

	// [EN] Filter candidates in place: skip pusher/initialPusher, keep only those accepted by CanPushEntity(); l is the compacted output index.
	// [RU] Фильтруем кандидатов на месте: пропускаем pusher/initialPusher, оставляем только принятых CanPushEntity(); l — индекс уплотнения.
	for ( l = i = 0; i < n; i++ ) {
		if ( entityList[i] == pusher || entityList[i] == initialPusher ) {
			continue;
		}
		// [EN] Keep the entity if CanPushEntity() allows it under the given flags.
		// [RU] Оставляем сущность, если CanPushEntity() разрешает её при данных флагах.
		if ( CanPushEntity( entityList[i], pusher, initialPusher, flags ) ) {
			entityList[l++] = entityList[i];
		}
	}

	return l;
}

/*
============
idPush::ClipTranslationalPush

  Try to push other entities by translating the given entity.
============
*/
/*
====================
[EN] ClipTranslationalPush (NEW_PUSH version): moves `pusher` by
     `translation` to `newOrigin`, trying to push every movable entity in the
     way. `translation` is the .cpp name of the parameter called `move` in
     Push.h. Algorithm:
       1. Reset `results` (fraction 1, endpos newOrigin, endAxis current).
       2. If PUSHFL_CLIP is set, clip the pusher against the non-pushable world
          with pushable candidates temporarily disabled; if fully blocked
          (fraction 0) return 0 mass. `realTranslation` becomes the clipped
          translation (`results.fraction * translation`). Without PUSHFL_CLIP
          the full `translation` is used and `results.fraction` stays 1.
       3. Seed pushedGroup[0] with the pusher (fraction 1, groundContact true).
       4. Worklist loop: for every entry marked test, find pushable entities in
          its swept bounds and compute, by sweeping an entity in reverse against
          the current group member, how far that entity must also move
          (fraction = (1 - reverseFraction) * parentFraction; ground-supported
          entities move by parentFraction and clear groundContact).
       5. Save states and disable clips of all group members (note: this loop
          starts at i = 0 in the translational version, so the pusher itself is
          saved and disabled too — unlike the rotational version).
       6. Clip each pushed entity (i >= 1) by its partial translation against
          the world with all group clips disabled. If any is blocked the whole
          push fails ("all or nothing").
       7. On success translate every pushed entity, accumulate their masses and
          translate/link the pusher's clip models; on failure return 0 / world
          clip results.
     Original oddities (experimental path, disabled by default):
       - On success, pusher clip models are translated by
         `results.fraction * realTranslation`, but `realTranslation` already
         contains `results.fraction` when PUSHFL_CLIP reduced the move, so the
         world-clip fraction is applied twice to the pusher's clip models
         (f² instead of f); ClipRotationalPush uses `realRotation` correctly.
       - Because the disable/enable loops for pushed entities start at i = 1,
         the pusher's own clip model was disabled in step 5 and is not
         re-enabled by the i >= 1 loop (it is only moved and Link()ed later).
       - SaveEntityPosition(pusher) also records the pusher's physics state.
     @param results [EN] output trace: fraction, end position/axis and contact [RU] выходная трасса: fraction, конечные позиция/оси и контакт
     @param pusher [EN] entity being translated [RU] перемещаемая сущность
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param newOrigin [EN] desired final origin of the pusher in world units [RU] желаемый конечный origin толкающего в мировых юнитах
     @param translation [EN] translation vector in world units (named `move` in Push.h) [RU] вектор перемещения в мировых юнитах (в Push.h назван `move`)
     @return [EN] total mass of all pushed entities (0 if nothing was moved) [RU] суммарная масса всех сдвинутых сущностей (0, если ничего не сдвинуто)
[RU] ClipTranslationalPush (версия NEW_PUSH): перемещает `pusher` на
     `translation` в `newOrigin`, пытаясь столкнуть все движимые сущности на
     пути. `translation` — имя параметра в .cpp, в Push.h он называется `move`.
     Алгоритм:
       1. Сброс `results` (fraction 1, endpos newOrigin, endAxis текущая).
       2. Если задан PUSHFL_CLIP, свип толкающего против неподвижного мира при
          временно отключённых кандидатах; при полной блокировке (fraction 0)
          вернуть массу 0. `realTranslation` становится обрезанным перемещением
          (`results.fraction * translation`). Без PUSHFL_CLIP используется всё
          `translation`, а `results.fraction` остаётся 1.
       3. pushedGroup[0] = толкающий (fraction 1, groundContact true).
       4. Цикл рабочего списка: для каждой записи с test ищутся сдвигаемые
          сущности в её свипированных границах; обратным свипом сущности против
          текущего участника группы вычисляется, насколько её нужно сдвинуть
          (fraction = (1 - reverseFraction) * parentFraction; сущности на опоре
          двигаются на parentFraction и теряют groundContact).
       5. Сохранить состояния и отключить клипы всех участников (примечание:
          в трансляционной версии цикл начинается с i = 0, поэтому сохраняется
          и отключается и сам толкающий — в отличие от вращательной версии).
       6. Свип каждой сдвигаемой сущности (i >= 1) на её частичное перемещение
          против мира при отключённых клипах группы. Если хоть одна
          заблокирована — всё толкание неудачно («всё или ничего»).
       7. При успехе сдвинуть все сущности, накопить их массы и
          сдвинуть/привязать клип-модели толкающего; при неудаче вернуть 0 /
          результат мирового свипа.
     Особенности оригинала (экспериментальный путь, по умолчанию отключён):
       - При успехе клип-модели толкающего сдвигаются на
         `results.fraction * realTranslation`, но `realTranslation` уже содержит
         `results.fraction`, если PUSHFL_CLIP уменьшил ход, поэтому доля
         мирового свипа применяется к клип-моделям толкающего дважды
         (f² вместо f); ClipRotationalPush использует `realRotation` корректно.
       - Так как циклы отключения/включения сдвигаемых начинаются с i = 1,
         клип-модель толкающего, отключённая на шаге 5, циклом i >= 1 не
         включается обратно (она только сдвигается и Link() позже).
       - SaveEntityPosition(pusher) также сохраняет состояние физики толкающего.
====================
*/
float idPush::ClipTranslationalPush( trace_t &results, idEntity *pusher, const int flags,
										const idVec3 &newOrigin, const idVec3 &translation ) {
	// [EN] i: worklist/group index; j: candidate index; numListedEntities: count returned by GetPushableEntitiesForTranslation().
	// [RU] i: индекс рабочего списка/группы; j: индекс кандидата; numListedEntities: число, возвращённое GetPushableEntitiesForTranslation().
	int i, j, numListedEntities;
	// [EN] curPusher: group member currently being expanded; ent: candidate entity in inner loop; entityList: scratch array of up to MAX_GENTITIES pointers.
	// [RU] curPusher: участник группы, которого сейчас обрабатываем; ent: сущность-кандидат во внутреннем цикле; entityList: временный массив до MAX_GENTITIES указателей.
	idEntity *curPusher, *ent, *entityList[ MAX_GENTITIES ];
	// [EN] fraction: allowed fraction of the full move (0..1) inherited by the current group member's push.
	// [RU] fraction: допустимая доля полного перемещения (0..1), наследуемая толканием текущего участника группы.
	float fraction;
	// [EN] groundContact: true if the current member still rests on the ground; blocked: set when a pushed entity's world clip fails.
	// [RU] groundContact: true, если текущий участник всё ещё стоит на земле; blocked: выставляется, когда мировой свип сдвигаемой сущности не прошёл.
	bool groundContact, blocked = false;
	// [EN] totalMass: sum of GetMass() over all successfully pushed entities.
	// [RU] totalMass: сумма GetMass() по всем успешно сдвинутым сущностям.
	float totalMass;
	// [EN] trace: scratch trace used for reverse-clip and world-clip sweeps.
	// [RU] trace: временная трасса для обратных свипов и свипов против мира.
	trace_t trace;
	// [EN] realTranslation: full translation after world clip (or the original translation); partialTranslation: per-entity translation (realTranslation * fraction).
	// [RU] realTranslation: полное перемещение после мирового свипа (или исходное); partialTranslation: перемещение отдельной сущности (realTranslation * fraction).
	idVec3 realTranslation, partialTranslation;

	totalMass = 0.0f;

	// [EN] Initialise results as a free move to newOrigin with the current orientation and no contact.
	// [RU] Инициализируем results как свободное перемещение в newOrigin с текущей ориентацией и без контакта.
	results.fraction = 1.0f;
	results.endpos = newOrigin;
	results.endAxis = pusher->GetPhysics()->GetAxis();
	memset( results.c, 0, sizeof( results.c ) );

	// [EN] Nothing to translate: return 0 mass immediately.
	// [RU] Перемещения нет: сразу возвращаем массу 0.
	if ( translation == vec3_origin ) {
		return totalMass;
	}

	// [EN] Clip against all non-pushable physics objects (only when PUSHFL_CLIP is set; otherwise world clipping is skipped here).
	// [RU] Свип против всех неподвижных (не-толкаемых) объектов (только при PUSHFL_CLIP; иначе мировой свип здесь пропускается).
	// clip against all non-pushable physics objects
	if ( flags & PUSHFL_CLIP ) {

		// [EN] Collect pushable candidates for the pusher (pusher is also initialPusher here).
		// [RU] Собираем сдвигаемых кандидатов для толкающего (здесь pusher одновременно и initialPusher).
		numListedEntities = GetPushableEntitiesForTranslation( pusher, pusher, flags, translation, entityList, MAX_GENTITIES );
		// [EN] Disable pushable entities for collision detection so the world sweep only sees non-pushable obstacles.
		// [RU] Отключаем сдвигаемые сущности от столкновений, чтобы мировой свип видел только неподвижные препятствия.
		// disable pushable entities for collision detection
		for ( i = 0; i < numListedEntities; i++ ) {
			entityList[i]->GetPhysics()->DisableClip();
		}
		// [EN] Clip the pusher translation against the world; the result (fraction, endpos, contact) goes into `results`.
		// [RU] Свипим перемещение толкающего против мира; результат (fraction, endpos, контакт) пишется в `results`.
		// clip translation
		pusher->GetPhysics()->ClipTranslation( results, translation, NULL );
		// [EN] Re-enable pushable entities for collision detection.
		// [RU] Снова включаем сдвигаемые сущности для столкновений.
		// enable pushable entities
		for ( i = 0; i < numListedEntities; i++ ) {
			entityList[i]->GetPhysics()->EnableClip();
		}
		// [EN] Fully blocked by the non-pushable world: nothing can move, return 0 mass.
		// [RU] Полностью заблокировано неподвижным миром: движение невозможно, возвращаем массу 0.
		if ( results.fraction == 0.0f ) {
			return totalMass;
		}
		// [EN] Only the world-clipped fraction of the requested translation remains available for pushing.
		// [RU] Для толкания остаётся только доля запрошенного перемещения, разрешённая мировым свипом.
		realTranslation = results.fraction * translation;
	}
	// [EN] PUSHFL_CLIP not set: use the full requested translation and leave results.fraction at 1.
	// [RU] PUSHFL_CLIP не задан: используем полное запрошенное перемещение, results.fraction остаётся 1.
	else {
		realTranslation = translation;
	}

	// [EN] Put the pusher itself into pushedGroup[0] (fraction 1, ground contact, test = true) and reset pushedGroupSize to 1.
	// [RU] Помещаем самого толкающего в pushedGroup[0] (fraction 1, опора на землю, test = true) и сбрасываем pushedGroupSize = 1.
	// put the pusher in the group of pushed physics objects
	pushedGroup[0].ent = pusher;
	pushedGroup[0].fraction = 1.0f;
	pushedGroup[0].groundContact = true;
	pushedGroup[0].test = true;
	pushedGroupSize = 1;

	// [EN] Worklist loop: process every group entry whose `test` flag is set (newly added or updated entries).
	// [RU] Цикл рабочего списка: обрабатываем каждую запись группы с флагом `test` (новые или обновлённые записи).
	// get all physics objects that need to be pushed
	for ( i = 0; i < pushedGroupSize; ) {
		if ( !pushedGroup[i].test ) {
			i++;
			continue;
		}
		// [EN] Mark entry as processed, snapshot its fields, then restart i from 0 because AddEntityToPushedGroup() can insert/reorder entries.
		// [RU] Помечаем запись обработанной, запоминаем её поля и сбрасываем i в 0, так как AddEntityToPushedGroup() может вставлять/переупорядочивать записи.
		pushedGroup[i].test = false;
		curPusher = pushedGroup[i].ent;
		fraction = pushedGroup[i].fraction;
		groundContact = pushedGroup[i].groundContact;
		i = 0;

		// [EN] Find candidates around curPusher that could be pushed by the full realTranslation.
		// [RU] Ищем кандидатов вокруг curPusher, которые могут быть сдвинуты полным realTranslation.
		numListedEntities = GetPushableEntitiesForTranslation( curPusher, pusher, flags, realTranslation, entityList, MAX_GENTITIES );

		for ( j = 0; j < numListedEntities; j++ ) {
			ent = entityList[ j ];

			// [EN] Skip entities already in the fully-pushed leading part of the group.
			// [RU] Пропускаем сущности, уже находящиеся в полностью продвинутой ведущей части группы.
			if ( IsFullyPushed( ent ) ) {
				continue;
			}

			// [EN] Redundant check: GetPushableEntitiesForTranslation() already called CanPushEntity() with the same arguments; kept as a harmless safety check.
			// [RU] Избыточная проверка: GetPushableEntitiesForTranslation() уже вызывал CanPushEntity() с теми же аргументами; оставлена как безвредная страховка.
			if ( !CanPushEntity( ent, curPusher, pusher, flags ) ) {
				continue;
			}

			// [EN] If curPusher stands on `ent` (ground contact), `ent` is pushed the full remaining fraction and loses groundContact.
			// [RU] Если curPusher стоит на `ent` (контакт с землёй), `ent` сдвигается на всю оставшуюся долю и теряет groundContact.
			if ( ent->GetPhysics()->IsGroundEntity( curPusher->entityNumber ) ) {
				AddEntityToPushedGroup( ent, 1.0f * fraction, false );
			}
			// [EN] Sweep `ent` in reverse (-fraction * realTranslation) against curPusher's clip models; overlap (1 - fraction) tells how far `ent` must move.
			// [RU] Свипим `ent` обратно (-fraction * realTranslation) против клип-моделей curPusher; перекрытие (1 - fraction) показывает, насколько нужно сдвинуть `ent`.
			else if ( ClipTranslationAgainstPusher( trace, ent, curPusher, -fraction * realTranslation ) ) {
				AddEntityToPushedGroup( ent, ( 1.0f - trace.fraction ) * fraction, groundContact );
			}
		}
	}

	// [EN] Save physics states and disable physics objects for collision detection (quirk: i starts at 0 here, so the pusher is saved and disabled too).
	// [RU] Сохраняем состояния физики и отключаем физические объекты от столкновений (особенность: здесь i начинается с 0, поэтому толкающий тоже сохраняется и отключается).
	// save physics states and disable physics objects for collision detection
	for ( i = 0; i < pushedGroupSize; i++ ) {
		SaveEntityPosition( pushedGroup[i].ent );
		pushedGroup[i].ent->GetPhysics()->DisableClip();
	}

	// [EN] Clip all pushed physics objects (starting at i = 1, i.e. excluding the pusher) against the world with each other disabled.
	// [RU] Свипим все сдвигаемые физические объекты (начиная с i = 1, т.е. без толкающего) против мира при отключённых друг для друга клипах.
	// clip all pushed physics objects
	for ( i = 1; i < pushedGroupSize; i++ ) {
		// [EN] Each pushed entity moves by its own fraction of realTranslation; all-or-nothing means any hit blocks the whole push.
		// [RU] Каждая сдвигаемая сущность движется на свою долю realTranslation; принцип «всё или ничего» — любое попадание блокирует всё толкание.
		partialTranslation = realTranslation * pushedGroup[i].fraction;

		pushedGroup[i].ent->GetPhysics()->ClipTranslation( trace, partialTranslation, NULL );

		// [EN] World blocked this entity: mark push as blocked and stop clipping the rest.
		// [RU] Мир заблокировал эту сущность: помечаем толкание заблокированным и прекращаем свип остальных.
		if ( trace.fraction < 1.0f ) {
			blocked = true;
			break;
		}
	}

	// [EN] Re-enable pushed entities for collision detection (loop starts at i = 1; the pusher's model is not re-enabled here — original quirk).
	// [RU] Снова включаем сдвигаемые сущности для столкновений (цикл с i = 1; модель толкающего здесь не включается — особенность оригинала).
	// enable all physics objects for collision detection
	for ( i = 1; i < pushedGroupSize; i++ ) {
		pushedGroup[i].ent->GetPhysics()->EnableClip();
	}

	// [EN] Push all or nothing: if anything was blocked, report failure; otherwise move every pushed entity and the pusher's clip models.
	// [RU] Всё или ничего: если что-то заблокировано — сообщаем о неудаче; иначе двигаем все сдвигаемые сущности и клип-модели толкающего.
	// push all or nothing
	// [EN] Blocked: with PUSHFL_CLIP re-clip the pusher to let the world report its own blocking fraction; otherwise zero the fraction and report the old pose.
	// [RU] Заблокировано: при PUSHFL_CLIP пересвипим толкающего, чтобы мир сообщил свою долю блокировки; иначе fraction = 0 и старая поза.
	if ( blocked ) {
		if ( flags & PUSHFL_CLIP ) {
			pusher->GetPhysics()->ClipTranslation( results, realTranslation, NULL );
		}
		else {
			results.fraction = 0.0f;
			results.endpos = pusher->GetPhysics()->GetOrigin();
			results.endAxis = pusher->GetPhysics()->GetAxis();
		}
	}
	else {
		// [EN] Translate all pushed physics objects (i >= 1) and accumulate their masses.
		// [RU] Сдвигаем все сдвигаемые физические объекты (i >= 1) и суммируем их массы.
		// translate all pushed physics objects
		for ( i = 1; i < pushedGroupSize; i++ ) {
			partialTranslation = realTranslation * pushedGroup[i].fraction;
			pushedGroup[i].ent->GetPhysics()->Translate( partialTranslation );
			totalMass += pushedGroup[i].ent->GetPhysics()->GetMass();
		}
		// [EN] Translate the clip models of the pusher and re-link them into the clip world (quirk: results.fraction is applied again to realTranslation, see function block).
		// [RU] Сдвигаем клип-модели толкающего и перепривязываем их в clip-мир (особенность: results.fraction применяется к realTranslation повторно, см. блок функции).
		// translate the clip models of the pusher
		for ( i = 0; i < pusher->GetPhysics()->GetNumClipModels(); i++ ) {
			// [EN] Original behavior: if PUSHFL_CLIP reduced the move, results.fraction * realTranslation applies the world-clip fraction twice (f² instead of f).
			// [RU] Поведение оригинала: если PUSHFL_CLIP сократил ход, results.fraction * realTranslation применяет долю мирового свипа дважды (f² вместо f).
			pusher->GetPhysics()->GetClipModel(i)->Translate( results.fraction * realTranslation );
			pusher->GetPhysics()->GetClipModel(i)->Link( gameLocal.clip );
		}
	}

	// [EN] Return the total mass of pushed entities (0 on failure/blocked).
	// [RU] Возвращаем суммарную массу сдвинутых сущностей (0 при неудаче/блокировке).
	return totalMass;
}

/*
============
idPush::ClipRotationAgainstPusher
============
*/
/*
====================
[EN] ClipRotationAgainstPusher (NEW_PUSH only): sweeps `ent`'s own clip model
     with `rotation` against each clip model of `pusher` one at a time and
     keeps the most restrictive (smallest) fraction in `results`. Returns true
     if blocked (results.fraction < 1.0). As with the translation variant, if
     no pusher clip model blocks, only results.fraction is initialized and the
     other fields of `results` are left untouched.
     @param results [EN] output trace with the most restrictive collision [RU] выходная трасса с самым строгим столкновением
     @param ent [EN] entity whose clip model is rotated [RU] сущность, чья клип-модель вращается
     @param pusher [EN] pusher whose clip models are tested [RU] толкающий, чьи клип-модели проверяются
     @param rotation [EN] rotation to test (axis and angle in degrees) [RU] проверяемый поворот (ось и угол в градусах)
     @return [EN] true if blocked (fraction < 1.0) [RU] true, если поворот заблокирован (fraction < 1.0)
[RU] ClipRotationAgainstPusher (только NEW_PUSH): свипит собственную
     клип-модель `ent` на `rotation` поочерёдно против каждой клип-модели
     `pusher` и оставляет наименьший fraction в `results`. Возвращает true при
     блокировке (results.fraction < 1.0). Как и в трансляционном варианте, если
     ни одна модель толкающего не мешает, инициализируется только
     results.fraction, а остальные поля `results` не трогаются.
====================
*/
bool idPush::ClipRotationAgainstPusher( trace_t &results, idEntity *ent, idEntity *pusher, const idRotation &rotation ) {
	// [EN] i: clip model index; n: number of clip models owned by pusher's physics.
	// [RU] i: индекс клип-модели; n: число клип-моделей физики толкающего.
	int i, n;
	// [EN] t: scratch trace for the sweep against one clip model of the pusher.
	// [RU] t: временная трасса свипа против одной клип-модели толкающего.
	trace_t t;

	results.fraction = 1.0f;

	n = pusher->GetPhysics()->GetNumClipModels();
	for ( i = 0; i < n; i++ ) {
		ent->GetPhysics()->ClipRotation( t, rotation, pusher->GetPhysics()->GetClipModel( i ) );
		if ( t.fraction < results.fraction ) {
			results = t;
		}
	}
	return ( results.fraction < 1.0f );
}

/*
============
idPush::GetPushableEntitiesForRotation
============
*/
/*
====================
[EN] GetPushableEntitiesForRotation (NEW_PUSH only): rotation counterpart of
     GetPushableEntitiesForTranslation(). Builds the axis-aligned bounds swept
     over the whole rotation with FromBoundsRotation(), expands them by 2 world
     units, gathers all touching entities (content mask -1), drops
     pusher/initialPusher and entities rejected by CanPushEntity(), and returns
     the compacted count. Original oddity: `maxEntities` is unused because
     EntitiesTouchingBounds() is called with MAX_GENTITIES.
     @param pusher [EN] entity whose bounds/rotation define the search area [RU] сущность, чьи границы/поворот задают область поиска
     @param initialPusher [EN] original pusher to exclude and for ground checks [RU] исходный толкающий: исключается и используется для проверки опоры
     @param flags [EN] PUSHFL_* bit mask passed to CanPushEntity [RU] битовая маска PUSHFL_*, передаётся в CanPushEntity
     @param rotation [EN] planned rotation (axis + angle in degrees) [RU] планируемый поворот (ось + угол в градусах)
     @param entityList [EN] output array of entity pointers, size at least MAX_GENTITIES [RU] выходной массив указателей на сущности, размер не меньше MAX_GENTITIES
     @param maxEntities [EN] unused in original implementation [RU] не используется в оригинальной реализации
     @return [EN] number of pushable entities written to entityList [RU] число сдвигаемых сущностей, записанных в entityList
[RU] GetPushableEntitiesForRotation (только NEW_PUSH): вращательный аналог
     GetPushableEntitiesForTranslation(). Строит выровненный по осям bounding
     box, свипированный на весь поворот через FromBoundsRotation(), расширяет
     его на 2 мировые единицы, собирает все касающиеся сущности (маска -1),
     отбрасывает pusher/initialPusher и отвергнутых CanPushEntity(), возвращает
     число после уплотнения. Особенность оригинала: `maxEntities` не
     используется, так как EntitiesTouchingBounds() вызывается с MAX_GENTITIES.
====================
*/
int idPush::GetPushableEntitiesForRotation( idEntity *pusher, idEntity *initialPusher, const int flags,
											const idRotation &rotation, idEntity *entityList[], int maxEntities ) {
	// [EN] i: input scan index; n: number returned by EntitiesTouchingBounds(); l: output (compacted) count.
	// [RU] i: индекс входного прохода; n: число, возвращённое EntitiesTouchingBounds(); l: счётчик оставленных (уплотнённых) сущностей.
	int i, n, l;
	// [EN] bounds: local clip-model bounds; pushBounds: axis-aligned world box swept over the rotation plus 2 units margin.
	// [RU] bounds: локальные границы клип-модели; pushBounds: мировой AABB, свипированный на поворот, плюс запас 2 юнита.
	idBounds bounds, pushBounds;
	// [EN] physics: physics object of pusher (bounds, origin, axis).
	// [RU] physics: физический объект pusher (границы, origin, оси).
	idPhysics *physics;

	// [EN] Get bounds for the whole rotation: FromBoundsRotation() sweeps the local bounds along origin/axis/rotation.
	// [RU] Получаем границы на весь поворот: FromBoundsRotation() свипит локальные границы по origin/axis/rotation.
	// get bounds for the whole movement
	physics = pusher->GetPhysics();
	bounds = physics->GetBounds();
	pushBounds.FromBoundsRotation( bounds, physics->GetOrigin(), physics->GetAxis(), rotation );
	pushBounds.ExpandSelf( 2.0f );

	// [EN] Get all entities touching the push bounds (content mask -1 = any content, limit MAX_GENTITIES; maxEntities is ignored).
	// [RU] Получаем все сущности, касающиеся pushBounds (маска -1 = любое содержимое, лимит MAX_GENTITIES; maxEntities игнорируется).
	// get all entities within the push bounds
	n = gameLocal.clip.EntitiesTouchingBounds( pushBounds, -1, entityList, MAX_GENTITIES );

	// [EN] Filter candidates in place: skip pusher/initialPusher, keep only those accepted by CanPushEntity(); l is the compacted output index.
	// [RU] Фильтруем кандидатов на месте: пропускаем pusher/initialPusher, оставляем только принятых CanPushEntity(); l — индекс уплотнения.
	for ( l = i = 0; i < n; i++ ) {
		if ( entityList[i] == pusher || entityList[i] == initialPusher ) {
			continue;
		}
		// [EN] Keep the entity if CanPushEntity() allows it under the given flags.
		// [RU] Оставляем сущность, если CanPushEntity() разрешает её при данных флагах.
		if ( CanPushEntity( entityList[i], pusher, initialPusher, flags ) ) {
			entityList[l++] = entityList[i];
		}
	}

	return l;
}

/*
============
idPush::ClipRotationalPush

  Try to push other entities by rotating the given entity.
============
*/
/*
====================
[EN] ClipRotationalPush (NEW_PUSH version): rotates `pusher` to `newAxis` by
     `rotation` while pushing entities in the way. Mirrors the NEW_PUSH
     ClipTranslationalPush with rotations: reset results, optionally clip the
     pusher against the non-pushable world (PUSHFL_CLIP), build pushedGroup[]
     by sweeping candidates in reverse, save and disable group clips, clip all
     pushed entities by their partial rotation, then either apply everything or
     fail as a whole. On success it rotates the pushed entities, rotates/links/
     enables the pusher's clip models by `realRotation`, and finally tries to
     re-align actor-physics entities back to axial with RotateEntityToAxial();
     if that fails it sets results.fraction = 0 so the caller rejects the move.
     Differences from the translational NEW_PUSH version (original behavior):
       - save/disable/clip/enable loops start at i = 1, so the pusher itself is
         neither saved nor disabled here; the rotational code calls Enable() on
         the pusher's clip models after Rotate().
       - there is no redundant CanPushEntity() call inside the candidate loop
         (GetPushableEntitiesForRotation already filters with it).
       - `oldAxis` is declared but never used in this function.
       - RotateEntityToAxial failure sets results to fraction 0 / old pose but
         does not undo the rotations already applied to pushed entities or the
         mass already accumulated; the caller is expected to roll back.
     @param results [EN] output trace: fraction, end position/axis and contact [RU] выходная трасса: fraction, конечные позиция/оси и контакт
     @param pusher [EN] entity being rotated [RU] поворачиваемая сущность
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param newAxis [EN] desired final orientation matrix of the pusher [RU] желаемая конечная матрица ориентации толкающего
     @param rotation [EN] rotation to apply (axis + angle in degrees) [RU] применяемый поворот (ось + угол в градусах)
     @return [EN] total mass of all pushed entities [RU] суммарная масса всех сдвинутых сущностей
[RU] ClipRotationalPush (версия NEW_PUSH): поворачивает `pusher` в `newAxis`
     на `rotation`, толкая встречающиеся сущности. Повторяет NEW_PUSH
     ClipTranslationalPush для вращения: сброс results, при необходимости свип
     толкающего против неподвижного мира (PUSHFL_CLIP), построение
     pushedGroup[] обратными свипами кандидатов, сохранение и отключение
     клипов группы, свип всех сдвигаемых на их частичный поворот, затем либо
     применение всего, либо общий отказ. При успехе поворачиваются сдвигаемые
     сущности, клип-модели толкающего поворачиваются/привязываются/включаются
     на `realRotation`, и в конце сущности с физикой актёра выравниваются по
     осям через RotateEntityToAxial(); при неудаче ставится results.fraction = 0,
     чтобы вызывающий отклонил движение.
     Отличия от трансляционной версии NEW_PUSH (поведение оригинала):
       - циклы сохранения/отключения/свипа/включения начинаются с i = 1, поэтому
         сам толкающий здесь не сохраняется и не отключается; вращательный код
         вызывает Enable() для его клип-моделей после Rotate().
       - в цикле кандидатов нет повторного вызова CanPushEntity()
         (GetPushableEntitiesForRotation уже фильтрует через него).
       - `oldAxis` объявлена, но нигде в функции не используется.
       - неудача RotateEntityToAxial ставит results fraction 0 / старую позу, но
         не отменяет уже применённые повороты сдвинутых сущностей и уже
         накопленную массу; откат выполняет вызывающий код.
====================
*/
float idPush::ClipRotationalPush( trace_t &results, idEntity *pusher, const int flags,
									const idMat3 &newAxis, const idRotation &rotation ) {
	// [EN] i: worklist/group index; j: candidate index; numListedEntities: count returned by GetPushableEntitiesForRotation().
	// [RU] i: индекс рабочего списка/группы; j: индекс кандидата; numListedEntities: число, возвращённое GetPushableEntitiesForRotation().
	int i, j, numListedEntities;
	// [EN] curPusher: group member currently being expanded; ent: candidate entity in inner loop; entityList: scratch array of up to MAX_GENTITIES pointers.
	// [RU] curPusher: участник группы, которого сейчас обрабатываем; ent: сущность-кандидат во внутреннем цикле; entityList: временный массив до MAX_GENTITIES указателей.
	idEntity *curPusher, *ent, *entityList[ MAX_GENTITIES ];
	// [EN] fraction: allowed fraction of the full rotation (0..1) inherited by the current group member's push.
	// [RU] fraction: допустимая доля полного поворота (0..1), наследуемая толканием текущего участника группы.
	float fraction;
	// [EN] groundContact: true if the current member still rests on the ground; blocked: set when a pushed entity's world clipping fails.
	// [RU] groundContact: true, если текущий участник всё ещё стоит на земле; blocked: выставляется, когда мировой свип сдвигаемой сущности не прошёл.
	bool groundContact, blocked = false;
	// [EN] totalMass: sum of GetMass() over all successfully pushed entities.
	// [RU] totalMass: сумма GetMass() по всем успешно сдвинутым сущностям.
	float totalMass;
	// [EN] trace: scratch trace used for reverse-clip and world-clip sweeps.
	// [RU] trace: временная трасса для обратных свипов и свипов против мира.
	trace_t trace;
	// [EN] realRotation: full rotation after world clip (or the original rotation); partialRotation: per-entity rotation (realRotation * fraction).
	// [RU] realRotation: полный поворот после мирового свипа (или исходный); partialRotation: поворот отдельной сущности (realRotation * fraction).
	idRotation realRotation, partialRotation;
	// [EN] oldAxis: declared in the original code but never used in this NEW_PUSH function (leftover; the #else classic version uses its own oldAxis).
	// [RU] oldAxis: объявлена в оригинальном коде, но в этой функции NEW_PUSH нигде не используется (остаток; в классической версии #else своя oldAxis).
	idMat3 oldAxis;

	totalMass = 0.0f;

	// [EN] Initialise results as a free rotation to newAxis at the current origin with no contact.
	// [RU] Инициализируем results как свободный поворот в newAxis в текущем origin и без контакта.
	results.fraction = 1.0f;
	results.endpos = pusher->GetPhysics()->GetOrigin();
	results.endAxis = newAxis;
	memset( results.c, 0, sizeof( results.c ) );

	// [EN] Zero rotation angle: nothing to do, return 0 mass.
	// [RU] Нулевой угол поворота: делать нечего, возвращаем массу 0.
	if ( !rotation.GetAngle() ) {
		return totalMass;
	}

	// [EN] Clip against all non-pushable physics objects (only when PUSHFL_CLIP is set).
	// [RU] Свип против всех неподвижных (не-толкаемых) объектов (только при PUSHFL_CLIP).
	// clip against all non-pushable physics objects
	if ( flags & PUSHFL_CLIP ) {

		// [EN] Collect pushable candidates for the pusher (pusher is also initialPusher here).
		// [RU] Собираем сдвигаемых кандидатов для толкающего (здесь pusher одновременно и initialPusher).
		numListedEntities = GetPushableEntitiesForRotation( pusher, pusher, flags, rotation, entityList, MAX_GENTITIES );
		// [EN] Disable pushable entities for collision detection so the world sweep only sees non-pushable obstacles.
		// [RU] Отключаем сдвигаемые сущности от столкновений, чтобы мировой свип видел только неподвижные препятствия.
		// disable pushable entities for collision detection
		for ( i = 0; i < numListedEntities; i++ ) {
			entityList[i]->GetPhysics()->DisableClip();
		}
		// [EN] Clip the pusher rotation against the world; the result goes into `results`.
		// [RU] Свипим поворот толкающего против мира; результат пишется в `results`.
		// clip rotation
		pusher->GetPhysics()->ClipRotation( results, rotation, NULL );
		// [EN] Re-enable pushable entities for collision detection.
		// [RU] Снова включаем сдвигаемые сущности для столкновений.
		// enable pushable entities
		for ( i = 0; i < numListedEntities; i++ ) {
			entityList[i]->GetPhysics()->EnableClip();
		}
		// [EN] Fully blocked by the non-pushable world: nothing can rotate, return 0 mass.
		// [RU] Полностью заблокировано неподвижным миром: поворот невозможен, возвращаем массу 0.
		if ( results.fraction == 0.0f ) {
			return totalMass;
		}
		// [EN] Only the world-clipped fraction of the requested rotation remains available for pushing.
		// [RU] Для толкания остаётся только доля запрошенного поворота, разрешённая мировым свипом.
		realRotation = results.fraction * rotation;
	}
	// [EN] PUSHFL_CLIP not set: use the full requested rotation and leave results.fraction at 1.
	// [RU] PUSHFL_CLIP не задан: используем полный запрошенный поворот, results.fraction остаётся 1.
	else {
		realRotation = rotation;
	}

	// [EN] Put the pusher itself into pushedGroup[0] (fraction 1, ground contact, test = true) and reset pushedGroupSize to 1.
	// [RU] Помещаем самого толкающего в pushedGroup[0] (fraction 1, опора на землю, test = true) и сбрасываем pushedGroupSize = 1.
	// put the pusher in the group of pushed physics objects
	pushedGroup[0].ent = pusher;
	pushedGroup[0].fraction = 1.0f;
	pushedGroup[0].groundContact = true;
	pushedGroup[0].test = true;
	pushedGroupSize = 1;

	// [EN] Worklist loop: process every group entry whose `test` flag is set (newly added or updated entries).
	// [RU] Цикл рабочего списка: обрабатываем каждую запись группы с флагом `test` (новые или обновлённые записи).
	// get all physics objects that need to be pushed
	for ( i = 0; i < pushedGroupSize; ) {
		if ( !pushedGroup[i].test ) {
			i++;
			continue;
		}
		// [EN] Mark entry as processed, snapshot its fields, then restart i from 0 because AddEntityToPushedGroup() can insert/reorder entries.
		// [RU] Помечаем запись обработанной, запоминаем её поля и сбрасываем i в 0, так как AddEntityToPushedGroup() может вставлять/переупорядочивать записи.
		pushedGroup[i].test = false;
		curPusher = pushedGroup[i].ent;
		fraction = pushedGroup[i].fraction;
		groundContact = pushedGroup[i].groundContact;
		i = 0;

		// [EN] Find candidates around curPusher that could be pushed by the full realRotation (already filtered by CanPushEntity()).
		// [RU] Ищем кандидатов вокруг curPusher, которые могут быть сдвинуты полным realRotation (уже отфильтрованы CanPushEntity()).
		numListedEntities = GetPushableEntitiesForRotation( curPusher, pusher, flags, realRotation, entityList, MAX_GENTITIES );

		for ( j = 0; j < numListedEntities; j++ ) {
			ent = entityList[ j ];

			// [EN] Skip entities already in the fully-pushed leading part of the group.
			// [RU] Пропускаем сущности, уже находящиеся в полностью продвинутой ведущей части группы.
			if ( IsFullyPushed( ent ) ) {
				continue;
			}

			// [EN] If curPusher stands on `ent` (ground contact), `ent` is pushed the full remaining fraction and loses groundContact.
			// [RU] Если curPusher стоит на `ent` (контакт с землёй), `ent` сдвигается на всю оставшуюся долю и теряет groundContact.
			if ( ent->GetPhysics()->IsGroundEntity( curPusher->entityNumber ) ) {
				AddEntityToPushedGroup( ent, 1.0f * fraction, false );
			}
			// [EN] Sweep `ent` in reverse (-fraction * realRotation) against curPusher's clip models; overlap (1 - fraction) tells how far `ent` must rotate.
			// [RU] Свипим `ent` обратно (-fraction * realRotation) против клип-моделей curPusher; перекрытие (1 - fraction) показывает, насколько нужно повернуть `ent`.
			else if ( ClipRotationAgainstPusher( trace, ent, curPusher, -fraction * realRotation ) ) {
				AddEntityToPushedGroup( ent, ( 1.0f - trace.fraction ) * fraction, groundContact );
			}
		}
	}

	// [EN] Save physics states and disable physics objects for collision detection (starts at i = 1, so the pusher is excluded — unlike NEW_PUSH translation).
	// [RU] Сохраняем состояния физики и отключаем физические объекты от столкновений (с i = 1, толкающий исключён — в отличие от NEW_PUSH-трансляции).
	// save physics states and disable physics objects for collision detection
	for ( i = 1; i < pushedGroupSize; i++ ) {
		SaveEntityPosition( pushedGroup[i].ent );
		pushedGroup[i].ent->GetPhysics()->DisableClip();
	}

	// [EN] Clip all pushed physics objects (i >= 1) by their partial rotation against the world with group clips disabled.
	// [RU] Свипим все сдвигаемые физические объекты (i >= 1) на их частичный поворот против мира при отключённых клипах группы.
	// clip all pushed physics objects
	for ( i = 1; i < pushedGroupSize; i++ ) {
		// [EN] Each pushed entity rotates by its own fraction of realRotation; all-or-nothing means any hit blocks the whole push.
		// [RU] Каждая сдвигаемая сущность поворачивается на свою долю realRotation; принцип «всё или ничего» — любое попадание блокирует всё толкание.
		partialRotation = realRotation * pushedGroup[i].fraction;

		pushedGroup[i].ent->GetPhysics()->ClipRotation( trace, partialRotation, NULL );

		// [EN] World blocked this entity: mark push as blocked and stop clipping the rest.
		// [RU] Мир заблокировал эту сущность: помечаем толкание заблокированным и прекращаем свип остальных.
		if ( trace.fraction < 1.0f ) {
			blocked = true;
			break;
		}
	}

	// [EN] Re-enable pushed entities for collision detection (i >= 1; pusher excluded).
	// [RU] Снова включаем сдвигаемые сущности для столкновений (i >= 1; толкающий исключён).
	// enable all physics objects for collision detection
	for ( i = 1; i < pushedGroupSize; i++ ) {
		pushedGroup[i].ent->GetPhysics()->EnableClip();
	}

	// [EN] Push all or nothing: if anything was blocked, report failure; otherwise rotate every pushed entity and the pusher's clip models.
	// [RU] Всё или ничего: если что-то заблокировано — сообщаем о неудаче; иначе поворачиваем все сдвигаемые сущности и клип-модели толкающего.
	// push all or nothing
	// [EN] Blocked: with PUSHFL_CLIP re-clip the pusher to let the world report its own blocking fraction; otherwise zero the fraction and report the old pose.
	// [RU] Заблокировано: при PUSHFL_CLIP пересвипим толкающего, чтобы мир сообщил свою долю блокировки; иначе fraction = 0 и старая поза.
	if ( blocked ) {
		if ( flags & PUSHFL_CLIP ) {
			pusher->GetPhysics()->ClipRotation( results, realRotation, NULL );
		}
		else {
			results.fraction = 0.0f;
			results.endpos = pusher->GetPhysics()->GetOrigin();
			results.endAxis = pusher->GetPhysics()->GetAxis();
		}
	}
	else {
		// [EN] Rotate all pushed physics objects (i >= 1) and accumulate their masses.
		// [RU] Поворачиваем все сдвигаемые физические объекты (i >= 1) и суммируем их массы.
		// rotate all pushed physics objects
		for ( i = 1; i < pushedGroupSize; i++ ) {
			partialRotation = realRotation * pushedGroup[i].fraction;
			pushedGroup[i].ent->GetPhysics()->Rotate( partialRotation );
			totalMass += pushedGroup[i].ent->GetPhysics()->GetMass();
		}
		// [EN] Rotate the pusher's clip models by realRotation (not multiplied by results.fraction again), re-link and explicitly Enable() them.
		// [RU] Поворачиваем клип-модели толкающего на realRotation (без повторного умножения на results.fraction), перепривязываем и явно вызываем Enable().
		// rotate the clip models of the pusher
		for ( i = 0; i < pusher->GetPhysics()->GetNumClipModels(); i++ ) {
			// [EN] Correct handling compared with NEW_PUSH translation: realRotation already includes results.fraction, so it is used once.
			// [RU] Корректная обработка по сравнению с NEW_PUSH-трансляцией: realRotation уже включает results.fraction и применяется один раз.
			pusher->GetPhysics()->GetClipModel(i)->Rotate( realRotation );
			pusher->GetPhysics()->GetClipModel(i)->Link( gameLocal.clip );
			// [EN] Unlike the NEW_PUSH translational branch, the pusher's clip models are explicitly enabled after the push.
			// [RU] В отличие от трансляционной ветки NEW_PUSH, клип-модели толкающего явно включаются после толкания.
			pusher->GetPhysics()->GetClipModel(i)->Enable();
		}
		// [EN] Rotate any actors back to axial: actor physics keeps an axis-aligned bounding box, so a rotated actor must be re-aligned.
		// [RU] Возвращаем актёров к осям: физика актёра требует осевого bounding box, поэтому повёрнутого актёра нужно выровнять.
		// rotate any actors back to axial
		for ( i = 1; i < pushedGroupSize; i++ ) {
			// [EN] If the entity is using actor physics (idPhysics_Actor::Type runtime check).
			// [RU] Если сущность использует физику актёра (проверка типа idPhysics_Actor::Type).
			// if the entity is using actor physics
			if ( pushedGroup[i].ent->GetPhysics()->IsType( idPhysics_Actor::Type ) ) {

				// [EN] Rotate the collision model back to axial around the entity's current origin.
				// [RU] Возвращаем клип-модель к осевой ориентации вокруг текущего origin сущности.
				// rotate the collision model back to axial
				if ( !RotateEntityToAxial( pushedGroup[i].ent, pushedGroup[i].ent->GetPhysics()->GetOrigin() ) ) {
					// [EN] If the bbox is no longer axial after 4 attempts, reject the whole move by zeroing results.fraction (already applied rotations remain until rollback).
					// [RU] Если бокс не удалось выровнять за 4 попытки, отклоняем всё движение, обнуляя results.fraction (уже применённые повороты остаются до отката).
					// don't allow rotation if the bbox is no longer axial
					results.fraction = 0.0f;
					results.endpos = pusher->GetPhysics()->GetOrigin();
					results.endAxis = pusher->GetPhysics()->GetAxis();
				}
			}
		}
	}

	// [EN] Return total mass of pushed entities (even if RotateEntityToAxial later rejected the move via results.fraction = 0).
	// [RU] Возвращаем суммарную массу сдвинутых сущностей (даже если RotateEntityToAxial позже отклонил движение через results.fraction = 0).
	return totalMass;
}

#else /* !NEW_PUSH */

// [EN] ===== Classic push implementation (compiled by default because NEW_PUSH is not defined). =====
// [RU] ===== Классическая реализация толкания (компилируется по умолчанию, так как NEW_PUSH не определён). =====
/*
====================
[EN] Result codes returned by TryTranslatePushEntity() and TryRotatePushEntity():
       PUSH_NO      (0) - the entity does not collide with the pusher, so it is not pushed;
       PUSH_OK      (1) - the entity was pushed successfully;
       PUSH_BLOCKED (2) - the entity is squeezed between the pusher and something else.
[RU] Коды результата TryTranslatePushEntity() и TryRotatePushEntity():
       PUSH_NO      (0) — сущность не сталкивается с толкающим, значит не толкается;
       PUSH_OK      (1) — сущность успешно сдвинута;
       PUSH_BLOCKED (2) — сущность зажата между толкающим и чем-то ещё.
====================
*/
enum {
	// [EN] PUSH_NO (0): not pushed (no contact with the pusher).
	// [RU] PUSH_NO (0): не толкалась (нет контакта с толкающим).
	PUSH_NO,			// not pushed
	// [EN] PUSH_OK (1): pushed successfully.
	// [RU] PUSH_OK (1): успешно сдвинута.
	PUSH_OK,			// pushed ok
	// [EN] PUSH_BLOCKED (2): crushed/blocked between the pusher and another object.
	// [RU] PUSH_BLOCKED (2): зажата/заблокирована между толкающим и другим объектом.
	PUSH_BLOCKED		// blocked
};

/*
============
idPush::ClipEntityRotation
============
*/
/*
====================
[EN] ClipEntityRotation: helper that sweeps `ent`'s own clip model through
     `rotation` and stores the result in `trace`. `clipModel` is forwarded as
     the "model" argument of idPhysics::ClipRotation: when non-NULL the sweep
     collides ONLY with that one clip model, when NULL it collides with the
     whole world except the owner entity. `skip` (if non-NULL) is temporarily
     disabled with idClipModel::Disable() during the sweep and re-enabled
     afterwards, so the moving model cannot hit that clip model (normally the
     pusher's own model is passed as `skip` when clipping against the world).
     @param trace [EN] output trace result [RU] выходная трасса столкновения
     @param ent [EN] entity whose physics/clip model is swept [RU] сущность, чья физика/клип-модель свипится
     @param clipModel [EN] if non-NULL, collide only with this clip model; if NULL, collide with the whole world [RU] если не NULL — сталкиваться только с этой клип-моделью; если NULL — со всем миром
     @param skip [EN] clip model temporarily disabled during the sweep, may be NULL [RU] клип-модель, временно отключаемая на время свипа; может быть NULL
     @param rotation [EN] rotation to sweep (axis + angle in degrees) [RU] свипируемый поворот (ось + угол в градусах)
[RU] ClipEntityRotation: вспомогательная функция, свипящая собственную
     клип-модель `ent` на `rotation` и записывающая результат в `trace`.
     `clipModel` передаётся как аргумент "model" в idPhysics::ClipRotation:
     если он не NULL, свип сталкивается ТОЛЬКО с этой одной клип-моделью; если
     NULL — со всем миром, кроме сущности-владельца. `skip` (если не NULL)
     временно отключается через idClipModel::Disable() на время свипа и затем
     включается обратно, чтобы движущаяся модель не попала в неё (обычно в
     качестве `skip` передают модель толкающего при свипе против мира).
====================
*/
void idPush::ClipEntityRotation( trace_t &trace, const idEntity *ent, const idClipModel *clipModel, idClipModel *skip, const idRotation &rotation ) {

	// [EN] Temporarily remove `skip` from the clip world so it cannot be hit.
	// [RU] Временно убираем `skip` из clip-мира, чтобы она не попала в столкновение.
	if ( skip ) {
		skip->Disable();
	}

	// [EN] Sweep ent's own clip model: clipModel != NULL => only against that model; NULL => against the whole world except ent.
	// [RU] Свип собственной клип-модели ent: clipModel != NULL => только против этой модели; NULL => против всего мира, кроме ent.
	ent->GetPhysics()->ClipRotation( trace, rotation, clipModel );

	// [EN] Restore `skip` to the clip world.
	// [RU] Возвращаем `skip` в clip-мир.
	if ( skip ) {
		skip->Enable();
	}
}

/*
============
idPush::ClipEntityTranslation
============
*/
/*
====================
[EN] ClipEntityTranslation: translation counterpart of ClipEntityRotation().
     Sweeps `ent`'s own clip model by `translation` and stores the trace in
     `trace`. `clipModel` is forwarded as the "model" argument of
     idPhysics::ClipTranslation: non-NULL means collide only with that clip
     model, NULL means collide with the whole world except the owner entity.
     `skip` (if non-NULL) is temporarily disabled during the sweep and
     re-enabled afterwards.
     @param trace [EN] output trace result [RU] выходная трасса столкновения
     @param ent [EN] entity whose physics/clip model is swept [RU] сущность, чья физика/клип-модель свипится
     @param clipModel [EN] if non-NULL, collide only with this clip model; if NULL, collide with the whole world [RU] если не NULL — сталкиваться только с этой клип-моделью; если NULL — со всем миром
     @param skip [EN] clip model temporarily disabled during the sweep, may be NULL [RU] клип-модель, временно отключаемая на время свипа; может быть NULL
     @param translation [EN] translation vector in world units [RU] вектор перемещения в мировых юнитах
[RU] ClipEntityTranslation: трансляционный аналог ClipEntityRotation().
     Свипит собственную клип-модель `ent` на `translation` и записывает трассу
     в `trace`. `clipModel` передаётся как аргумент "model" в
     idPhysics::ClipTranslation: не NULL — сталкиваться только с этой
     клип-моделью, NULL — со всем миром, кроме сущности-владельца. `skip`
     (если не NULL) временно отключается на время свипа и затем включается.
====================
*/
void idPush::ClipEntityTranslation( trace_t &trace, const idEntity *ent, const idClipModel *clipModel, idClipModel *skip, const idVec3 &translation ) {

	// [EN] Temporarily remove `skip` from the clip world so it cannot be hit.
	// [RU] Временно убираем `skip` из clip-мира, чтобы она не попала в столкновение.
	if ( skip ) {
		skip->Disable();
	}

	// [EN] Sweep ent's own clip model: clipModel != NULL => only against that model; NULL => against the whole world except ent.
	// [RU] Свип собственной клип-модели ent: clipModel != NULL => только против этой модели; NULL => против всего мира, кроме ent.
	ent->GetPhysics()->ClipTranslation( trace, translation, clipModel );

	// [EN] Restore `skip` to the clip world.
	// [RU] Возвращаем `skip` в clip-мир.
	if ( skip ) {
		skip->Enable();
	}
}

/*
============
idPush::TryRotatePushEntity
============
*/
// [EN] ROTATIONAL_PUSH_DEBUG: optional debug switch for TryRotatePushEntity(). It is commented out in the original code; defining it adds a ClipContents() start-solid check and a dummy `int bah = 1;` breakpoint variable in debug blocks.
// [RU] ROTATIONAL_PUSH_DEBUG: необязательный отладочный переключатель для TryRotatePushEntity(). В оригинале закомментирован; если определить, добавляет проверку стартового пересечения ClipContents() и пустую переменную-точку останова `int bah = 1;` в отладочных блоках.
#ifdef _DEBUG
//	#define ROTATIONAL_PUSH_DEBUG
#endif

/*
====================
[EN] TryRotatePushEntity (classic path): tries to rotate one candidate entity
     `check` together with the pusher's clip model `clipModel` (the pusher's
     own clip model from ClipRotationalPush) by `rotation` to `newAxis`.
     `results` is filled like a trace for this candidate; returns PUSH_NO,
     PUSH_OK or PUSH_BLOCKED. `flags` is accepted for symmetry but is NOT used
     inside this function (CRUSH/APPLYIMPULSE are handled by the caller).
     How it works:
       - If `check` currently rests on the pusher's clip model
         (idPhysics::IsGroundClipModel), it is always pushed: first rotate it
         against the world with the pusher's model disabled; if the world stops
         the rotation early, rotate the entity in reverse (by the remaining
         angle) against ONLY the pusher's clip model. If that reverse sweep
         also hits, the entity is crushed between the pusher and the world ->
         PUSH_BLOCKED.
       - Otherwise rotate in reverse against ONLY the pusher's clip model to
         measure how far the pusher overlaps the entity (results.fraction); no
         overlap -> PUSH_NO. Then rotate the entity forward by the overlap
         angle against the world with the pusher disabled; a hit means the
         entity is crushed -> PUSH_BLOCKED.
       - On success the entity's physics state is saved, the rotation is
         applied with idPhysics::Rotate(), the pusher's clip model is re-linked
         at `newAxis`, actor-physics entities are re-aligned to axial with
         RotateEntityToAxial() (failure -> PUSH_BLOCKED), and if an idActor
         with actor physics was standing on the pusher, its delta view yaw is
         increased by the yaw of the applied rotation.
     Original quirks:
       - Both crush branches negate `results.c.normal`/`dist`; in the
         non-ground branch `results` holds the contact from the reverse sweep
         against the pusher, while the wall hit is in `trace` (original code
         flips the pusher-side contact, not trace.c).
       - `static float shit = checkAngle;` is a workaround for an old MSVC 6/7
         release-build bug ("moving less floats than it should"); it is a
         function-local static initialized once and never read again.
     @param results [EN] output trace for this candidate (fraction, endpos, endAxis, contact) [RU] выходная трасса для этого кандидата (fraction, endpos, endAxis, контакт)
     @param check [EN] candidate entity to rotate [RU] сущность-кандидат для поворота
     @param clipModel [EN] pusher's clip model (used as pusher collision shape and linked to newAxis on success) [RU] клип-модель толкающего (форма столкновения толкающего; при успехе привязывается в newAxis)
     @param flags [EN] PUSHFL_* bit mask (unused in this function) [RU] битовая маска PUSHFL_* (в этой функции не используется)
     @param newAxis [EN] desired orientation of the pusher/clip model [RU] желаемая ориентация толкающего/clip-модели
     @param rotation [EN] full rotation to apply (axis + angle in degrees) [RU] полный применяемый поворот (ось + угол в градусах)
     @return [EN] PUSH_NO (not touched), PUSH_OK (pushed), PUSH_BLOCKED (crushed/blocked) [RU] PUSH_NO (не задет), PUSH_OK (сдвинут), PUSH_BLOCKED (зажат/заблокирован)
[RU] TryRotatePushEntity (классический путь): пытается повернуть одну
     сущность-кандидата `check` вместе с клип-моделью толкающего `clipModel`
     (его собственная clip-модель из ClipRotationalPush) на `rotation` в
     `newAxis`. `results` заполняется как трасса для кандидата; возвращается
     PUSH_NO, PUSH_OK или PUSH_BLOCKED. `flags` принимается для симметрии, но
     ВНУТРИ функции НЕ используется (CRUSH/APPLYIMPULSE обрабатывает
     вызывающий).
     Как работает:
       - Если `check` сейчас стоит на клип-модели толкающего
         (idPhysics::IsGroundClipModel), она толкается всегда: сначала
         поворачиваем её против мира с отключённой моделью толкающего; если
         мир остановил поворот раньше, поворачиваем сущность обратно (на
         оставшийся угол) ТОЛЬКО против клип-модели толкающего. Если и этот
         обратный свип попал — сущность зажата между толкающим и миром ->
         PUSH_BLOCKED.
       - Иначе поворачиваем обратно ТОЛЬКО против клип-модели толкающего,
         чтобы измерить перекрытие (results.fraction); нет перекрытия ->
         PUSH_NO. Затем поворачиваем сущность вперёд на угол перекрытия против
         мира с отключённым толкающим; попадание означает зажатие ->
         PUSH_BLOCKED.
       - При успехе сохраняется состояние физики сущности, поворот применяется
         через idPhysics::Rotate(), клип-модель толкающего перепривязывается в
         `newAxis`, сущности с физикой актёра выравниваются по осям через
         RotateEntityToAxial() (неудача -> PUSH_BLOCKED), а если idActor с
         физикой актёра стоял на толкающем, его delta view yaw увеличивается на
         yaw применённого поворота.
     Особенности оригинала:
       - Обе ветки «раздавливания» меняют знак у `results.c.normal`/`dist`; в
         ветке «не на толкающем» `results` хранит контакт обратного свипа с
         толкающим, а удар о стену лежит в `trace` (оригинал инвертирует
         контакт со стороны толкающего, а не trace.c).
       - `static float shit = checkAngle;` — обход бага release-сборок старых
         MSVC 6/7 («moving less floats than it should»); это локальная
         статическая переменная, инициализируемая один раз и больше не
         читаемая.
====================
*/
int idPush::TryRotatePushEntity( trace_t &results, idEntity *check, idClipModel *clipModel, const int flags,
											 const idMat3 &newAxis, const idRotation &rotation ) {
	// [EN] trace: scratch trace for the world sweep / reverse-overlap sweep depending on branch.
	// [RU] trace: временная трасса для свипа против мира / обратного свипа на перекрытие в зависимости от ветки.
	trace_t trace;
	// [EN] rotationPoint: point around which the entity is rotated (physics origin or collision point; used later for RotateEntityToAxial).
	// [RU] rotationPoint: точка, вокруг которой вращается сущность (origin физики или точка столкновения; позже используется в RotateEntityToAxial).
	idVec3 rotationPoint;
	// [EN] newRotation: temporary rotation (reverse test rotation, then the actual rotation applied to the entity).
	// [RU] newRotation: временный поворот (обратный проверочный, затем реальный поворот сущности).
	idRotation newRotation;
	// [EN] checkAngle: actual angle (degrees) by which `check` is pushed.
	// [RU] checkAngle: фактический угол (градусы), на который сдвигается `check`.
	float checkAngle;
	// [EN] physics: cached physics object of `check`.
	// [RU] physics: кэшированный физический объект `check`.
	idPhysics *physics;

	physics = check->GetPhysics();

#ifdef ROTATIONAL_PUSH_DEBUG
	// [EN] startsolid (debug only): true if clipModel already overlaps something before the push; used to skip debug breakpoints for pre-existing penetration.
	// [RU] startsolid (только отладка): true, если clipModel уже пересекается с чем-то до толкания; чтобы не срабатывали отладочные точки останова на исходном пересечении.
	bool startsolid = false;
	// [EN] Debug-only check: does the pusher's clip model already intersect anything?
	// [RU] Только отладочная проверка: пересекается ли уже клип-модель толкающего с чем-либо?
	if ( physics->ClipContents( clipModel ) ) {
		startsolid = true;
	}
#endif

	// [EN] Initialise results for this candidate: free move to newAxis, at clipModel's origin, no contact.
	// [RU] Инициализируем results для кандидата: свободное движение к newAxis, в origin clipModel, без контакта.
	results.fraction = 1.0f;
	results.endpos = clipModel->GetOrigin();
	results.endAxis = newAxis;
	memset( &results.c, 0, sizeof( results.c ) );

	// [EN] Always pushed when standing on the pusher: IsGroundClipModel checks whether `check` rests on the pusher's clip model.
	// [RU] Всегда толкается, если стоит на толкающем: IsGroundClipModel проверяет, опирается ли `check` на клип-модель толкающего.
	// always pushed when standing on the pusher
	if ( physics->IsGroundClipModel( clipModel->GetEntity()->entityNumber, clipModel->GetId() ) ) {
		// [EN] Rotate the entity colliding with the whole world except the pusher itself (clipModel is disabled as `skip`).
		// [RU] Поворачиваем сущность со столкновениями со всем миром, кроме самого толкающего (clipModel отключается как `skip`).
		// rotate the entity colliding with all other entities except the pusher itself
		ClipEntityRotation( trace, check, NULL, clipModel, rotation );
		// [EN] If the world stopped the rotation before it completed (collision).
		// [RU] Если мир остановил поворот до его завершения (столкновение).
		// if there is a collision
		if ( trace.fraction < 1.0f ) {
			// [EN] Angle along which the entity is pushed: full angle times the reached fraction.
			// [RU] Угол, на который толкается сущность: полный угол, умноженный на достигнутую долю.
			// angle along which the entity is pushed
			checkAngle = rotation.GetAngle() * trace.fraction;
			// [EN] Test if the entity can stay at its partly pushed position by rotating it in reverse (by the remaining angle) only colliding with the pusher (clipModel as the sole model).
			// [RU] Проверяем, может ли сущность остаться в частично сдвинутой позе: крутим её обратно (на оставшийся угол), сталкиваясь только с толкающим (clipModel как единственная модель).
			// test if the entity can stay at it's partly pushed position by rotating
			// the entity in reverse only colliding with pusher
			newRotation.Set( rotation.GetOrigin(), rotation.GetVec(), -(rotation.GetAngle() - checkAngle) );
			ClipEntityRotation( results, check, clipModel, NULL, newRotation );
			// [EN] If the reverse sweep also collides, the entity is squeezed between pusher and world.
			// [RU] Если и обратный свип сталкивается, сущность зажата между толкающим и миром.
			// if there is a collision
			if ( results.fraction < 1.0f ) {

				// [EN] FIXME (original): try to push the blocking entity as well or try to slide along collision plane(s)?
				// [RU] FIXME (оригинал): попробовать толкнуть и блокирующую сущность или скользить вдоль плоскости (плоскостей) столкновения?
				// FIXME: try to push the blocking entity as well or try to slide along collision plane(s)?

				// [EN] Flip the contact normal/distance to describe the crushing contact from the entity's side.
				// [RU] Инвертируем нормаль/дистанцию контакта, чтобы описать контакт раздавливания со стороны сущности.
				results.c.normal = -results.c.normal;
				results.c.dist = -results.c.dist;

				// [EN] The entity will be crushed between the pusher and some other entity -> blocked.
				// [RU] Сущность будет раздавлена между толкающим и другой сущностью -> блокировка.
				// the entity will be crushed between the pusher and some other entity
				return PUSH_BLOCKED;
			}
		}
		else {
			// [EN] Angle along which the entity is pushed: the full rotation angle.
			// [RU] Угол, на который толкается сущность: полный угол поворота.
			// angle along which the entity is pushed
			checkAngle = rotation.GetAngle();
		}
		// [EN] Point to rotate the entity bbox around when returning it to axial orientation: the entity's physics origin.
		// [RU] Точка, вокруг которой вращается bounding box при возврате к осям: origin физики сущности.
		// point to rotate entity bbox around back to axial
		rotationPoint = physics->GetOrigin();
	}
	else {
		// [EN] Rotate the entity in reverse (negative rotation) colliding ONLY with the pusher's clip model.
		// [RU] Поворачиваем сущность обратно (отрицательный поворот), сталкиваясь ТОЛЬКО с клип-моделью толкающего.
		// rotate entity in reverse only colliding with pusher
		newRotation = rotation;
		newRotation.Scale( -1 );
		//
		ClipEntityRotation( results, check, clipModel, NULL, newRotation );
		// [EN] If there is no collision with the pusher (fraction >= 1), the entity is not pushed by the pusher -> PUSH_NO.
		// [RU] Если столкновения с толкающим нет (fraction >= 1), сущность им не толкается -> PUSH_NO.
		// if no collision with the pusher then the entity is not pushed by the pusher
		if ( results.fraction >= 1.0f ) {
#ifdef ROTATIONAL_PUSH_DEBUG
			// [EN] Debug only: set the pusher clip model into its final newAxis position and check whether it now overlaps contents.
			// [RU] Только отладка: ставим клип-модель толкающего в конечную позицию newAxis и проверяем, не пересекается ли она теперь с содержимым.
			// set pusher into final position
			clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), newAxis );
			if ( physics->ClipContents( clipModel ) ) {
				if ( !startsolid ) {
					// [EN] Debug-only dummy local (`bah`) as a breakpoint target when the end state differs from the start-solid state; no gameplay effect.
					// [RU] Отладочная пустая локальная переменная (`bah`) как точка останова, когда конечное состояние отличается от стартового; на игру не влияет.
					int bah = 1;
				}
			}
#endif
			return PUSH_NO;
		}
		// [EN] Get the point (contact point with the pusher) to rotate the bbox around when returning it to axial.
		// [RU] Берём точку (точку контакта с толкающим), вокруг которой вращать bounding box при возврате к осям.
		// get point to rotate bbox around back to axial
		rotationPoint = results.c.point;
		// [EN] Angle along which the entity will be pushed: full angle times the overlap part (1 - reverse fraction).
		// [RU] Угол, на который будет сдвинута сущность: полный угол, умноженный на долю перекрытия (1 - обратная доля).
		// angle along which the entity will be pushed
		checkAngle = rotation.GetAngle() * (1.0f - results.fraction);
		// [EN] Rotate the entity colliding with the whole world except the pusher itself (clipModel disabled as `skip`).
		// [RU] Поворачиваем сущность со столкновениями со всем миром, кроме самого толкающего (clipModel отключается как `skip`).
		// rotate the entity colliding with all other entities except the pusher itself
		newRotation.Set( rotation.GetOrigin(), rotation.GetVec(), checkAngle );
		ClipEntityRotation( trace, check, NULL, clipModel, newRotation );
		// [EN] If this forward rotation collides, the entity would be squeezed against the world.
		// [RU] Если этот поворот вперёд сталкивается, сущность была бы зажата миром.
		// if there is a collision
		if ( trace.fraction < 1.0f ) {

			// [EN] FIXME (original): try to push the blocking entity as well or try to slide along collision plane(s)?
			// [RU] FIXME (оригинал): попробовать толкнуть и блокирующую сущность или скользить вдоль плоскости (плоскостей) столкновения?
			// FIXME: try to push the blocking entity as well or try to slide along collision plane(s)?

			// [EN] Original code flips results.c (the pusher-side contact from the reverse sweep), not trace.c (the world hit); kept as-is.
			// [RU] Оригинал инвертирует results.c (контакт со стороны толкающего из обратного свипа), а не trace.c (удар о мир); оставлено как есть.
			results.c.normal = -results.c.normal;
			results.c.dist = -results.c.dist;

			// [EN] The entity will be crushed between the pusher and some other entity -> blocked.
			// [RU] Сущность будет раздавлена между толкающим и другой сущностью -> блокировка.
			// the entity will be crushed between the pusher and some other entity
			return PUSH_BLOCKED;
		}
	}

	// [EN] Remember the entity's current physics state so the caller can roll the push back.
	// [RU] Запоминаем текущее состояние физики сущности, чтобы вызывающий мог откатить толкание.
	SaveEntityPosition( check );

	newRotation.Set( rotation.GetOrigin(), rotation.GetVec(), checkAngle );
	// [EN] NOTE: this code prevents MSVC 6.0 & 7.0 from screwing up the above code in release builds by moving fewer floats than it should.
	// [RU] ПРИМЕЧАНИЕ: этот код не даёт MSVC 6.0 и 7.0 испортить код выше в release-сборке, переместив меньше float-значений, чем нужно.
	// NOTE:	this code prevents msvc 6.0 & 7.0 from screwing up the above code in
	//			release builds moving less floats than it should
	// [EN] shit: function-local static variable initialized once with checkAngle; never read again, exists only as the MSVC 6/7 codegen workaround.
	// [RU] shit: локальная статическая переменная, один раз инициализируемая checkAngle; дальше не читается, нужна только как обход кодогенерации MSVC 6/7.
	static float shit = checkAngle;

	// [EN] Rotate the rotation origin around rotationPoint so the bbox turns around that point.
	// [RU] Переносим origin поворота вокруг rotationPoint, чтобы bounding box вращался вокруг этой точки.
	newRotation.RotatePoint( rotationPoint );

	// [EN] Rotate the entity's physics object by newRotation (actually moves the entity).
	// [RU] Поворачиваем физический объект сущности на newRotation (реально сдвигаем сущность).
	// rotate the entity
	physics->Rotate( newRotation );

	// [EN] Set pusher (clipModel) into its final orientation newAxis by re-linking it into the clip world at its current origin.
	// [RU] Ставим толкающего (clipModel) в конечную ориентацию newAxis, перепривязывая его в clip-мир в текущем origin.
	// set pusher into final position
	clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), newAxis );

#ifdef ROTATIONAL_PUSH_DEBUG
	// [EN] Debug-only check after rotating the pushed entity.
	// [RU] Только отладочная проверка после поворота сдвинутой сущности.
	if ( physics->ClipContents( clipModel ) ) {
		if ( !startsolid ) {
			// [EN] Debug-only dummy local (`bah`) breakpoint target; no gameplay effect.
			// [RU] Отладочная пустая локальная переменная (`bah`) как точка останова; на игру не влияет.
			int bah = 1;
		}
	}
#endif

	// [EN] If the entity uses actor physics (idPhysics_Actor::Type), its bbox must be re-aligned to axial.
	// [RU] Если сущность использует физику актёра (idPhysics_Actor::Type), её bounding box нужно снова выровнять по осям.
	// if the entity uses actor physics
	if ( physics->IsType( idPhysics_Actor::Type ) ) {

		// [EN] Rotate the collision model back to axial around rotationPoint; failure means the move is rejected.
		// [RU] Возвращаем клип-модель к осям вокруг rotationPoint; неудача означает отказ от движения.
		// rotate the collision model back to axial
		if ( !RotateEntityToAxial( check, rotationPoint ) ) {
			// [EN] Do not allow rotation if the bbox is no longer axial after 4 attempts -> PUSH_BLOCKED.
			// [RU] Не разрешаем поворот, если бокс не удалось выровнять за 4 попытки -> PUSH_BLOCKED.
			// don't allow rotation if the bbox is no longer axial
			return PUSH_BLOCKED;
		}
	}

#ifdef ROTATIONAL_PUSH_DEBUG
	// [EN] Debug-only check after re-aligning an actor entity.
	// [RU] Только отладочная проверка после выравнивания сущности-актёра.
	if ( physics->ClipContents( clipModel ) ) {
		if ( !startsolid ) {
			// [EN] Debug-only dummy local (`bah`) breakpoint target; no gameplay effect.
			// [RU] Отладочная пустая локальная переменная (`bah`) как точка останова; на игру не влияет.
			int bah = 1;
		}
	}
#endif

	// [EN] If the entity is an actor using actor physics (idActor + idPhysics_Actor), adjust its view angles when it is carried on top of the pusher.
	// [RU] Если сущность — актёр с физикой актёра (idActor + idPhysics_Actor), корректируем углы обзора, когда он стоит сверху на толкающем.
	// if the entity is an actor using actor physics
	if ( check->IsType( idActor::Type ) && physics->IsType( idPhysics_Actor::Type ) ) {

		// [EN] If the actor is standing on top of the pusher (still reports the pusher's clip model as ground).
		// [RU] Если актёр стоит сверху на толкающем (модель толкающего всё ещё числится его опорой).
		// if the entity is standing ontop of the pusher
		if ( physics->IsGroundClipModel( clipModel->GetEntity()->entityNumber, clipModel->GetId() ) ) {
			// [EN] Rotate actor view: add the yaw (degrees) of the applied rotation's forward axis to the actor's delta view angles.
			// [RU] Поворачиваем взгляд актёра: прибавляем yaw (градусы) передней оси применённого поворота к delta view angles актёра.
			// rotate actor view
			// [EN] actor: typed pointer to the checked entity (safe because of the idActor::Type check above).
			// [RU] actor: типизированный указатель на проверяемую сущность (безопасен благодаря проверке idActor::Type выше).
			idActor *actor = static_cast<idActor *>(check);
			// [EN] delta: copy of the actor's accumulated delta view angles (pitch/yaw/roll in degrees).
			// [RU] delta: копия накопленных delta view angles актёра (pitch/yaw/roll в градусах).
			idAngles delta = actor->GetDeltaViewAngles();
			// [EN] newRotation.ToMat3()[0] is the rotated forward axis; ToYaw() returns its yaw angle in degrees, added to delta.yaw.
			// [RU] newRotation.ToMat3()[0] — повёрнутая передняя ось; ToYaw() возвращает её yaw в градусах, который прибавляется к delta.yaw.
			delta.yaw += newRotation.ToMat3()[0].ToYaw();
			actor->SetDeltaViewAngles( delta );
		}
	}

	// [EN] Entity successfully rotated and recorded.
	// [RU] Сущность успешно повёрнута и записана в список сдвинутых.
	return PUSH_OK;
}

/*
============
idPush::TryTranslatePushEntity
============
*/
// [EN] TRANSLATIONAL_PUSH_DEBUG: optional debug switch for TryTranslatePushEntity(). Commented out in the original; when defined it adds a ClipContents() start-solid check and debug-only `int bah = 1;` breakpoints.
// [RU] TRANSLATIONAL_PUSH_DEBUG: необязательный отладочный переключатель для TryTranslatePushEntity(). В оригинале закомментирован; при определении добавляет проверку стартового пересечения ClipContents() и отладочные точки останова `int bah = 1;`.
#ifdef _DEBUG
//	#define TRANSLATIONAL_PUSH_DEBUG
#endif

/*
====================
[EN] TryTranslatePushEntity (classic path): tries to push one candidate entity
     `check` by `move` (towards `newOrigin`) using the pusher's clip model
     `clipModel`. Returns PUSH_NO (not touched by pusher), PUSH_OK (moved) or
     PUSH_BLOCKED (crushed between pusher and world). `results` is filled with
     the trace for this candidate. As with the rotational variant, `flags` is
     unused inside this function (the caller handles CRUSH/APPLYIMPULSE).
     How it works:
       - If `check` stands on the pusher's clip model
         (idPhysics::IsGroundClipModel), move it forward against the world
         with the pusher model disabled; if the world blocks it partially,
         sweep the entity in reverse by the remaining movement against ONLY the
         pusher model. If that reverse sweep hits too, the entity is squeezed ->
         PUSH_BLOCKED.
       - Otherwise sweep the entity in reverse against ONLY the pusher model to
         find how deep the pusher overlaps it (results.fraction); no overlap ->
         PUSH_NO. The overlap distance is checkMove = move * (1 -
         results.fraction); then sweep forward by checkMove against the world
         with the pusher model disabled. If the world blocks that forward sweep,
         the entity would be crushed -> PUSH_BLOCKED.
       - On success the entity's physics state is saved and
         idPhysics::Translate(checkMove) moves it.
     Original quirks:
       - `oldOrigin` is declared but only used inside the large commented-out
         alternative (plane-sliding) block below, so it is unused in compiled
         code; that disabled block also has the original FIXME notes about the
         box-in-corner problem ("maps/mre/aaron/test.map").
       - In the non-ground branch, `if ( trace.fraction < 1.0f )` is nested
         inside the same `if ( trace.fraction < 1.0f )` check, so the inner
         condition is always true and the function always returns PUSH_BLOCKED
         there; the commented-out sliding code was meant to resolve this.
       - Both crush branches flip `results.c.normal`/`dist` (in the non-ground
         branch results holds the reverse pusher contact, not trace.c).
     @param results [EN] output trace for this candidate [RU] выходная трасса для этого кандидата
     @param check [EN] candidate entity to push [RU] сущность-кандидат для толкания
     @param clipModel [EN] pusher's clip model [RU] клип-модель толкающего
     @param flags [EN] PUSHFL_* bit mask (unused in this function) [RU] битовая маска PUSHFL_* (в этой функции не используется)
     @param newOrigin [EN] desired origin of the pusher after the move (used for results.endpos) [RU] желаемый origin толкающего после перемещения (для results.endpos)
     @param move [EN] pusher translation vector in world units [RU] вектор перемещения толкающего в мировых юнитах
     @return [EN] PUSH_NO, PUSH_OK or PUSH_BLOCKED [RU] PUSH_NO, PUSH_OK или PUSH_BLOCKED
[RU] TryTranslatePushEntity (классический путь): пытается сдвинуть одну
     сущность-кандидата `check` на `move` (к `newOrigin`), используя
     клип-модель толкающего `clipModel`. Возвращает PUSH_NO (толкающий не
     задел), PUSH_OK (сдвинута) или PUSH_BLOCKED (зажата между толкающим и
     миром). `results` заполняется трассой для кандидата. Как и во вращательном
     варианте, `flags` внутри функции не используется (CRUSH/APPLYIMPULSE
     обрабатывает вызывающий).
     Как работает:
       - Если `check` стоит на клип-модели толкающего
         (idPhysics::IsGroundClipModel), двигаем её вперёд против мира с
         отключённой моделью толкающего; если мир частично остановил её,
         свипим сущность обратно на оставшееся перемещение ТОЛЬКО против
         модели толкающего. Если и обратный свип попал — сущность зажата ->
         PUSH_BLOCKED.
       - Иначе свипим сущность обратно ТОЛЬКО против модели толкающего, чтобы
         найти глубину перекрытия (results.fraction); нет перекрытия -> PUSH_NO.
         Расстояние перекрытия checkMove = move * (1 - results.fraction); затем
         свип вперёд на checkMove против мира с отключённой моделью
         толкающего. Если мир заблокировал этот свип — сущность была бы
         раздавлена -> PUSH_BLOCKED.
       - При успехе сохраняется состояние физики сущности и
         idPhysics::Translate(checkMove) сдвигает её.
     Особенности оригинала:
       - `oldOrigin` объявлена, но используется только в большом
         закомментированном альтернативном блоке (скольжение по плоскости)
         ниже, поэтому в компилируемом коде не задействована; в том
         отключённом блоке также оригинальные FIXME про застревание коробки в
         углу ("maps/mre/aaron/test.map").
       - В ветке «не на толкающем» `if ( trace.fraction < 1.0f )` вложен в
         такой же внешний `if ( trace.fraction < 1.0f )`, поэтому внутреннее
         условие всегда истинно и функция там всегда возвращает PUSH_BLOCKED;
         закомментированный код скольжения как раз должен был это решать.
       - Обе ветки «раздавливания» инвертируют `results.c.normal`/`dist` (в
         ветке «не на толкающем» results хранит контакт обратного свипа с
         толкающим, а не trace.c).
====================
*/
int idPush::TryTranslatePushEntity( trace_t &results, idEntity *check, idClipModel *clipModel, const int flags,
										const idVec3 &newOrigin, const idVec3 &move ) {
	// [EN] trace: scratch trace for the world sweep / reverse-overlap sweep depending on branch.
	// [RU] trace: временная трасса для свипа против мира / обратного свипа на перекрытие в зависимости от ветки.
	trace_t		trace;
	// [EN] checkMove: how far (world units) the candidate is actually translated along `move`.
	// [RU] checkMove: насколько (в мировых юнитах) кандидат реально сдвигается вдоль `move`.
	idVec3		checkMove;
	// [EN] oldOrigin: unused in compiled code — original code only referenced it inside the commented-out plane-sliding block below.
	// [RU] oldOrigin: не используется в компилируемом коде — в оригинале на неё ссылались только внутри закомментированного блока скольжения ниже.
	idVec3		oldOrigin;
	// [EN] physics: cached physics object of `check`.
	// [RU] physics: кэшированный физический объект `check`.
	idPhysics	*physics;

	physics = check->GetPhysics();

#ifdef TRANSLATIONAL_PUSH_DEBUG
	// [EN] startsolid (debug only): true if clipModel already overlaps something before the push; filters debug breakpoints for pre-existing penetration.
	// [RU] startsolid (только отладка): true, если clipModel уже пересекается с чем-то до толкания; отсекает отладочные точки останова на исходном пересечении.
	bool startsolid = false;
	// [EN] Debug-only check: does the pusher's clip model already intersect anything?
	// [RU] Только отладочная проверка: пересекается ли уже клип-модель толкающего с чем-либо?
	if ( physics->ClipContents( clipModel ) ) {
		startsolid = true;
	}
#endif

	// [EN] Initialise results for this candidate: free move to newOrigin, with clipModel's axis, no contact.
	// [RU] Инициализируем results для кандидата: свободное движение к newOrigin, с осями clipModel, без контакта.
	results.fraction = 1.0f;
	results.endpos = newOrigin;
	results.endAxis = clipModel->GetAxis();
	memset( &results.c, 0, sizeof( results.c ) );

	// [EN] Always pushed when standing on the pusher: IsGroundClipModel checks whether `check` rests on the pusher's clip model.
	// [RU] Всегда толкается, если стоит на толкающем: IsGroundClipModel проверяет, опирается ли `check` на клип-модель толкающего.
	// always pushed when standing on the pusher
	if ( physics->IsGroundClipModel( clipModel->GetEntity()->entityNumber, clipModel->GetId() ) ) {
		// [EN] Move the entity colliding with the whole world except the pusher itself (clipModel is disabled as `skip`).
		// [RU] Двигаем сущность со столкновениями со всем миром, кроме самого толкающего (clipModel отключается как `skip`).
		// move the entity colliding with all other entities except the pusher itself
		ClipEntityTranslation( trace, check, NULL, clipModel, move );
		// [EN] If the world stopped the movement before it completed (collision).
		// [RU] Если мир остановил движение до его завершения (столкновение).
		// if there is a collision
		if ( trace.fraction < 1.0f ) {
			// [EN] Vector along which the entity is pushed: full move times the reached fraction.
			// [RU] Вектор, на который сдвигается сущность: полный move, умноженный на достигнутую долю.
			// vector along which the entity is pushed
			checkMove = move * trace.fraction;
			// [EN] Test if the entity can stay at its partly pushed position by moving it in reverse (by the remaining distance) only colliding with the pusher (clipModel as the sole model).
			// [RU] Проверяем, может ли сущность остаться в частично сдвинутой позиции: двигаем её обратно (на оставшееся расстояние), сталкиваясь только с толкающим (clipModel как единственная модель).
			// test if the entity can stay at it's partly pushed position by moving the entity in reverse only colliding with pusher
			ClipEntityTranslation( results, check, clipModel, NULL, -(move - checkMove) );
			// [EN] If the reverse sweep also collides, the entity is squeezed between pusher and world.
			// [RU] Если и обратный свип сталкивается, сущность зажата между толкающим и миром.
			// if there is a collision
			if ( results.fraction < 1.0f ) {

				// [EN] FIXME (original): try to push the blocking entity as well or try to slide along collision plane(s)?
				// [RU] FIXME (оригинал): попробовать толкнуть и блокирующую сущность или скользить вдоль плоскости (плоскостей) столкновения?
				// FIXME: try to push the blocking entity as well or try to slide along collision plane(s)?

				// [EN] Flip the contact normal/distance to describe the crushing contact from the entity's side.
				// [RU] Инвертируем нормаль/дистанцию контакта, чтобы описать контакт раздавливания со стороны сущности.
				results.c.normal = -results.c.normal;
				results.c.dist = -results.c.dist;

				// [EN] The entity will be crushed between the pusher and some other entity -> blocked.
				// [RU] Сущность будет раздавлена между толкающим и другой сущностью -> блокировка.
				// the entity will be crushed between the pusher and some other entity
				return PUSH_BLOCKED;
			}
		}
		else {
			// [EN] Vector along which the entity is pushed: the full move.
			// [RU] Вектор, на который сдвигается сущность: полный move.
			// vector along which the entity is pushed
			checkMove = move;
		}
	}
	else {
		// [EN] Move the entity in reverse colliding ONLY with the pusher's clip model to measure overlap.
		// [RU] Двигаем сущность обратно, сталкиваясь ТОЛЬКО с клип-моделью толкающего, чтобы измерить перекрытие.
		// move entity in reverse only colliding with pusher
		ClipEntityTranslation( results, check, clipModel, NULL, -move );
		// [EN] If there is no collision with the pusher (fraction >= 1), the entity is not pushed by the pusher -> PUSH_NO.
		// [RU] Если столкновения с толкающим нет (fraction >= 1), сущность им не толкается -> PUSH_NO.
		// if no collision with the pusher then the entity is not pushed by the pusher
		if ( results.fraction >= 1.0f ) {
			return PUSH_NO;
		}
		// [EN] Vector along which the entity is pushed: full move times the overlap part (1 - reverse fraction).
		// [RU] Вектор, на который сдвигается сущность: полный move, умноженный на долю перекрытия (1 - обратная доля).
		// vector along which the entity is pushed
		checkMove = move * (1.0f - results.fraction);
		// [EN] Move the entity colliding with the whole world except the pusher itself (clipModel disabled as `skip`).
		// [RU] Двигаем сущность со столкновениями со всем миром, кроме самого толкающего (clipModel отключается как `skip`).
		// move the entity colliding with all other entities except the pusher itself
		ClipEntityTranslation( trace, check, NULL, clipModel, checkMove );
		// [EN] If this forward movement collides, the entity would be squeezed against the world (original grammar "a collisions").
		// [RU] Если это движение вперёд сталкивается, сущность была бы зажата миром (орфография оригинала "a collisions").
		// if there is a collisions
		if ( trace.fraction < 1.0f ) {

			results.c.normal = -results.c.normal;
			results.c.dist = -results.c.dist;

			// [EN] FIXME (original): try to push the blocking entity as well?
			// [RU] FIXME (оригинал): попробовать толкнуть и блокирующую сущность?
			// FIXME: try to push the blocking entity as well ?
			// [EN] FIXME (original): handle sliding along more than one collision plane?
			// [RU] FIXME (оригинал): обрабатывать скольжение более чем по одной плоскости столкновения?
			// FIXME: handle sliding along more than one collision plane ?
			// [EN] FIXME (original): this code has issues, e.g. player pushing a box into a corner in "maps/mre/aaron/test.map".
			// [RU] FIXME (оригинал): у этого кода есть проблемы, например игрок заталкивает коробку в угол на "maps/mre/aaron/test.map".
			// FIXME: this code has issues, player pushing box into corner in "maps/mre/aaron/test.map"

			// [EN] The whole block below is original disabled (commented-out) alternative code that tried to slide the entity along a collision plane using ProjectAlongPlane(); it is not compiled. Its original English comments are preserved inside.
			// [RU] Весь блок ниже — оригинальный отключённый (закомментированный) альтернативный код, который пытался скользить сущность вдоль плоскости столкновения через ProjectAlongPlane(); он не компилируется. Оригинальные английские комментарии внутри сохранены.
/*
			oldOrigin = physics->GetOrigin();

			// movement still remaining
			checkMove *= (1.0f - trace.fraction);

			// project the movement along the collision plane
			if ( !checkMove.ProjectAlongPlane( trace.c.normal, 0.1f, 1.001f ) ) {
				return PUSH_BLOCKED;
			}
			checkMove *= 1.001f;

			// move entity from collision point along the collision plane
			physics->SetOrigin( trace.endpos );
			ClipEntityTranslation( trace, check, NULL, NULL, checkMove );

			if ( trace.fraction < 1.0f ) {
				physics->SetOrigin( oldOrigin );
				return PUSH_BLOCKED;
			}

			checkMove = trace.endpos - oldOrigin;

			// move entity in reverse only colliding with pusher
			physics->SetOrigin( trace.endpos );
			ClipEntityTranslation( trace, check, clipModel, NULL, -move );

			physics->SetOrigin( oldOrigin );
*/
			// [EN] Redundant original check: we are already inside `if ( trace.fraction < 1.0f )` above, so this always returns PUSH_BLOCKED (the commented-out sliding code above was meant to replace it).
			// [RU] Избыточная проверка оригинала: мы уже внутри `if ( trace.fraction < 1.0f )` выше, поэтому здесь всегда возвращается PUSH_BLOCKED (закомментированный код скольжения выше должен был это заменить).
			if ( trace.fraction < 1.0f ) {
				return PUSH_BLOCKED;
			}
		}
	}

	// [EN] Remember the entity's current physics state so the caller can roll the push back.
	// [RU] Запоминаем текущее состояние физики сущности, чтобы вызывающий мог откатить толкание.
	SaveEntityPosition( check );

	// [EN] Translate the entity's physics object by checkMove (actually moves the entity).
	// [RU] Сдвигаем физический объект сущности на checkMove (реально перемещаем сущность).
	// translate the entity
	physics->Translate( checkMove );

#ifdef TRANSLATIONAL_PUSH_DEBUG
	// [EN] Debug only: set the pusher clip model into the translated position newOrigin and check whether it now overlaps contents.
	// [RU] Только отладка: ставим клип-модель толкающего в перемещённую позицию newOrigin и проверяем, не пересекается ли она теперь с содержимым.
	// set the pusher in the translated position
	clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), newOrigin, clipModel->GetAxis() );
	if ( physics->ClipContents( clipModel ) ) {
		if ( !startsolid ) {
			// [EN] Debug-only dummy local (`bah`) breakpoint target when the end state differs from the start-solid state; no gameplay effect.
			// [RU] Отладочная пустая локальная переменная (`bah`) как точка останова, когда конечное состояние отличается от стартового; на игру не влияет.
			int bah = 1;
		}
	}
#endif

	// [EN] Entity successfully translated and recorded.
	// [RU] Сущность успешно перемещена и записана в список сдвинутых.
	return PUSH_OK;
}

/*
============
idPush::DiscardEntities
============
*/
/*
====================
[EN] DiscardEntities (classic path): filters `entityList[]` in place and keeps
     only entities that may be pushed by `pusher` under `flags`. Rejected:
       - physics not pushable (idPhysics::IsPushable() == false);
       - clip mask does not intersect pusher's contents (they cannot collide);
       - idPlayer currently in noclip mode (original checks idPlayer::Type and
         static_cast<idPlayer*>->noclip; NEW_PUSH checks ent->client->noclip);
       - PUSHFL_ONLYMOVEABLE: keep only idMoveable entities;
       - PUSHFL_NOGROUNDENTITIES: skip entities that are ground for the pusher
         (idPhysics::IsGroundEntity).
     Kept entities are compacted at the front of the array; returns the new
     count. Note: the noclip check here applies only to idPlayer, unlike
     CanPushEntity().
     @param entityList [EN] array of candidate entity pointers, compacted in place [RU] массив указателей на сущности-кандидаты, уплотняется на месте
     @param numEntities [EN] number of valid entries on input [RU] число действительных элементов на входе
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param pusher [EN] entity doing the pushing [RU] толкающая сущность
     @return [EN] number of entities left in entityList [RU] число сущностей, оставшихся в entityList
[RU] DiscardEntities (классический путь): фильтрует `entityList[]` на месте,
     оставляя только сущности, которые можно толкать `pusher` с флагами
     `flags`. Отбрасываются:
       - физика не pushable (idPhysics::IsPushable() == false);
       - clip-маска не пересекается с contents толкающего (не могут
         столкнуться);
       - idPlayer в режиме noclip (оригинал проверяет idPlayer::Type и
         static_cast<idPlayer*>->noclip; в NEW_PUSH проверяется
         ent->client->noclip);
       - PUSHFL_ONLYMOVEABLE: остаются только idMoveable;
       - PUSHFL_NOGROUNDENTITIES: пропускаются сущности, являющиеся опорой
         толкающего (idPhysics::IsGroundEntity).
     Оставшиеся уплотняются в начале массива; возвращается новое количество.
     Примечание: здесь проверка noclip относится только к idPlayer, в отличие
     от CanPushEntity().
====================
*/
int idPush::DiscardEntities( idEntity *entityList[], int numEntities, int flags, idEntity *pusher ) {
	// [EN] i: input scan index; num: compacted output count (also the returned value).
	// [RU] i: индекс входного прохода; num: счётчик оставленных (уплотнённых) сущностей (он же возвращаемое значение).
	int i, num;
	// [EN] check: current candidate entity from entityList[i].
	// [RU] check: текущая сущность-кандидат из entityList[i].
	idEntity *check;

	// [EN] Remove all entities we cannot or should not push from the list (in-place compaction).
	// [RU] Убираем из списка все сущности, которые нельзя или не нужно толкать (уплотнение на месте).
	// remove all entities we cannot or should not push from the list
	for ( num = i = 0; i < numEntities; i++ ) {
		check = entityList[ i ];

		// [EN] If the physics object is not pushable, skip it.
		// [RU] Если физический объект не pushable, пропускаем его.
		// if the physics object is not pushable
		if ( !check->GetPhysics()->IsPushable() ) {
			continue;
		}

		// [EN] If the entity's clip mask does not intersect the pusher's contents mask, they never collide.
		// [RU] Если clip-маска сущности не пересекается с маской contents толкающего, они никогда не столкнутся.
		// if the entity doesn't clip with this pusher
		if ( !( check->GetPhysics()->GetClipMask() & pusher->GetPhysics()->GetContents() ) ) {
			continue;
		}

		// [EN] Do not push players in noclip mode (original classic check: idPlayer::Type + noclip field).
		// [RU] Не толкаем игроков в режиме noclip (классическая проверка оригинала: idPlayer::Type + поле noclip).
		// don't push players in noclip mode
		if ( check->IsType( idPlayer::Type ) && static_cast<idPlayer *>(check)->noclip ) {
			continue;
		}

		// [EN] If PUSHFL_ONLYMOVEABLE is set, only idMoveable entities are allowed.
		// [RU] Если задан PUSHFL_ONLYMOVEABLE, разрешены только сущности idMoveable.
		// if we should only push idMoveable entities
		if ( ( flags & PUSHFL_ONLYMOVEABLE ) && !check->IsType( idMoveable::Type ) ) {
			continue;
		}

		// [EN] If PUSHFL_NOGROUNDENTITIES is set, skip entities that are ground support for the pusher's clip model.
		// [RU] Если задан PUSHFL_NOGROUNDENTITIES, пропускаем сущности, служащие опорой клип-модели толкающего.
		// if we shouldn't push entities the clip model rests upon
		if ( flags & PUSHFL_NOGROUNDENTITIES ) {
			if ( pusher->GetPhysics()->IsGroundEntity( check->entityNumber ) ) {
				continue;
			}
		}

		// [EN] Keep the entity in the list: write it to the compacted position num and advance num.
		// [RU] Оставляем сущность в списке: пишем её в уплотнённую позицию num и увеличиваем num.
		// keep entity in list
		entityList[ num++ ] = entityList[i];
	}

	return num;
}

/*
============
idPush::ClipTranslationalPush

  Try to push other entities by moving the given entity.
============
*/
/*
====================
[EN] ClipTranslationalPush (classic/default path): tries to translate `pusher`
     by `translation` towards `newOrigin`, pushing every eligible entity in
     the swept area. `translation` is the .cpp name of the parameter called
     `move` in Push.h. Called by ClipPush() and directly by
     idPhysics_Player.cpp (for player movement). Returns the total mass of the
     pushed entities. Outline:
       1. Take the pusher's first clip model (`clipModel`), reset `results`
          (fraction 1, endpos newOrigin, endAxis model axis, zero contact) and
          return 0 for an empty translation.
       2. Compute a push direction vector `dir` = normalize(translation) with
          +1 added to Z, multiplied by 10; it is only used to build the wake-up
          impulse when PUSHFL_APPLYIMPULSE is set (impulse = mass * dir).
       3. Validate the clip model bounds (bounds[0].x >= bounds[1].x means an
          empty/invalid box -> return 0; only the X axis is tested), build the
          swept world bounds and find all touching entities.
       4. Disable the pusher's clip model so it does not appear in the list
          (remember `wasEnabled`), query EntitiesTouchingBounds() and filter
          the list with DiscardEntities().
       5. If PUSHFL_CLIP is set, assert that the clip model is a trace model,
          temporarily disable the to-be-pushed entities, sweep the pusher
          model against the world (clip mask of the pusher's physics) via
          gameLocal.clip.Translation() and re-enable them. If the pusher is
          completely blocked (fraction 0) restore the clip model state and
          return 0. `clipMove`/`clipOrigin` describe the world-clipped move;
          without PUSHFL_CLIP they are the full translation/newOrigin.
       6. Enable the pusher's clip model (needed while pushing), save
          `oldOrigin`, then loop over candidate entities: disable the
          candidate's clip, call TryTranslatePushEntity() (which may refuse
          PUSH_NO, move it PUSH_OK, or report PUSH_BLOCKED), enable its clip.
       7. For PUSH_OK: temporarily link the pusher's clip model at `newOrigin`,
          let the pushed entity `EvaluateContacts()` (it might have been moved
          off the ground), link the pusher back to `oldOrigin`, build the
          impulse (mass * dir if PUSHFL_APPLYIMPULSE, else zero) and call
          check->ApplyImpulse() (this also wakes the object), add its mass.
       8. For PUSH_BLOCKED: a blocking projectile is exploded and ignored; if
          PUSHFL_CRUSH is set the entity receives "damage_crush" damage and is
          ignored; a gib-enabled articulated figure (idAFEntity_Base, active)
          or gib-enabled idMoveableItem gets EV_Gib; otherwise the push fails:
          results is replaced with pushResults, fraction forced to 0, end
          position/axis reset to the pusher's old pose, contact entity set to
          the blocker, and the function returns the mass pushed so far.
       9. Restore the disabled state of the pusher's clip model if it was
          originally disabled and return totalMass.
     Original quirks:
       - The temporary Link() during EvaluateContacts uses `newOrigin`, not
         `clipOrigin` (the world-clipped origin), so evaluation sees the
         requested final origin even when PUSHFL_CLIP shortened the move.
       - When a blocker triggers gibbing, the code does not `continue`: it
         still reports the push as blocked afterwards (EV_Gib is a side effect).
       - Only this translational version has the idMoveableItem "gib" branch;
         ClipRotationalPush has the AF-entity branch but not the moveable item
         one.
       - If the pusher's clip model was originally disabled it is temporarily
         enabled for pushing and disabled again at the end; on the PUSH_OK path
         the caller is responsible for linking the pusher's clip model to its
         final pose.
     @param results [EN] output trace: fraction, final pose and blocking contact [RU] выходная трасса: fraction, итоговая поза и контакт блокировки
     @param pusher [EN] entity being translated [RU] перемещаемая сущность
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param newOrigin [EN] desired final origin of the pusher in world units [RU] желаемый конечный origin толкающего в мировых юнитах
     @param translation [EN] translation vector in world units (named `move` in Push.h) [RU] вектор перемещения в мировых юнитах (в Push.h назван `move`)
     @return [EN] total mass of all pushed entities [RU] суммарная масса всех сдвинутых сущностей
[RU] ClipTranslationalPush (классический/основной путь): пытается сдвинуть
     `pusher` на `translation` к `newOrigin`, толкая все подходящие сущности в
     области свипа. `translation` — имя параметра в .cpp, в Push.h он называется
     `move`. Вызывается из ClipPush() и напрямую из idPhysics_Player.cpp (для
     движения игрока). Возвращает суммарную массу сдвинутых сущностей.
     Кратко:
       1. Берётся первая клип-модель толкающего (`clipModel`), сбрасывается
          `results` (fraction 1, endpos newOrigin, endAxis ось модели, контакт
          нулевой); при нулевом перемещении возвращается 0.
       2. Строится вектор направления `dir` = normalize(translation) с +1 по Z,
          умноженный на 10; он нужен только для импульса пробуждения при
          PUSHFL_APPLYIMPULSE (импульс = масса * dir).
       3. Проверяются границы клип-модели (bounds[0].x >= bounds[1].x —
          пустой/некорректный бокс -> вернуть 0; проверяется только ось X),
          строится свипированный мировой AABB и ищутся все касающиеся
          сущности.
       4. Клип-модель толкающего отключается, чтобы не попасть в список
          (запоминается `wasEnabled`), вызывается EntitiesTouchingBounds(), а
          список фильтруется DiscardEntities().
       5. Если задан PUSHFL_CLIP: проверяется assert'ом, что модель — trace
          model; временно отключаются клипы сдвигаемых сущностей, свип модели
          толкающего против мира (clip-маска физики толкающего) через
          gameLocal.clip.Translation(), затем клипы включаются. При полной
          блокировке (fraction 0) состояние clip-модели восстанавливается и
          возвращается 0. `clipMove`/`clipOrigin` — обрезанное миром
          перемещение/точка; без PUSHFL_CLIP это полное translation/newOrigin.
       6. Клип-модель толкающего включается (нужна при толкании), сохраняется
          `oldOrigin`, затем цикл по кандидатам: отключить клип кандидата,
          вызвать TryTranslatePushEntity() (PUSH_NO — не тронут, PUSH_OK —
          сдвинут, PUSH_BLOCKED — заблокирован), включить клип.
       7. При PUSH_OK: клип-модель толкающего временно привязывается в
          `newOrigin`, у сдвинутой сущности вызывается EvaluateContacts()
          (она могла оторваться от земли), толкающий возвращается в
          `oldOrigin`, формируется импульс (масса * dir при PUSHFL_APPLYIMPULSE,
          иначе ноль), вызывается check->ApplyImpulse() (заодно будит объект),
          масса прибавляется к totalMass.
       8. При PUSH_BLOCKED: блокирующий projectile подрывается и игнорируется;
          при PUSHFL_CRUSH сущность получает урон "damage_crush" и
          игнорируется; у AF-сущности (idAFEntity_Base, активная) или
          idMoveableItem с spawnArgs "gib" вызывается EV_Gib; иначе толкание
          неудачно: results заменяется на pushResults, fraction
          принудительно 0, позиция/оси сбрасываются на старую позу толкающего,
          в контакт пишется номер блокирующей сущности, функция возвращает
          накопленную массу.
       9. Если клип-модель толкающего изначально была отключена, она снова
          отключается; возвращается totalMass.
     Особенности оригинала:
       - Временный Link() для EvaluateContacts использует `newOrigin`, а не
         `clipOrigin` (обрезанную миром точку), поэтому проверка контактов
         видит желаемую конечную точку, даже если PUSHFL_CLIP сократил ход.
       - При срабатывании gib-ветки нет `continue`: толкание всё равно
         считается заблокированным (EV_Gib — побочный эффект).
       - Только в этой трансляционной версии есть ветка "gib" для
         idMoveableItem; в ClipRotationalPush есть ветка для AF-сущностей, но
         нет для moveable item.
       - Если клип-модель толкающего изначально была отключена, она временно
         включается для толкания и снова отключается в конце; при PUSH_OK
         вызывающий сам отвечает за привязку клип-модели толкающего к
         конечной позе.
====================
*/
float idPush::ClipTranslationalPush( trace_t &results, idEntity *pusher, const int flags,
										const idVec3 &newOrigin, const idVec3 &translation ) {
	// [EN] i: candidate loop index; listedEntities: number of entities left after DiscardEntities(); res: result code of TryTranslatePushEntity().
	// [RU] i: индекс цикла по кандидатам; listedEntities: число сущностей после DiscardEntities(); res: код результата TryTranslatePushEntity().
	int			i, listedEntities, res;
	// [EN] check: current candidate entity; entityList: scratch array of up to MAX_GENTITIES entity pointers.
	// [RU] check: текущая сущность-кандидат; entityList: временный массив до MAX_GENTITIES указателей на сущности.
	idEntity	*check, *entityList[ MAX_GENTITIES ];
	// [EN] bounds: local clip-model bounds; pushBounds: world-space AABB swept over the whole translation.
	// [RU] bounds: локальные границы клип-модели; pushBounds: мировой AABB, свипированный на всё перемещение.
	idBounds	bounds, pushBounds;
	// [EN] clipMove: actual move after world clipping; clipOrigin: its target origin; oldOrigin: pusher model origin before temporary re-links; dir: impulse direction (normalized move + up, *10); impulse: vector passed to ApplyImpulse().
	// [RU] clipMove: фактическое перемещение после мирового свипа; clipOrigin: его целевой origin; oldOrigin: origin модели толкающего до временных перепривязок; dir: направление импульса (нормированный move + вверх, *10); impulse: вектор для ApplyImpulse().
	idVec3		clipMove, clipOrigin, oldOrigin, dir, impulse;
	// [EN] pushResults: per-candidate trace returned by TryTranslatePushEntity().
	// [RU] pushResults: трасса кандидата, возвращаемая TryTranslatePushEntity().
	trace_t		pushResults;
	// [EN] wasEnabled: whether the pusher's clip model was enabled before this call; used to restore its disabled state on exit.
	// [RU] wasEnabled: была ли клип-модель толкающего включена до вызова; чтобы восстановить отключённое состояние на выходе.
	bool		wasEnabled;
	// [EN] totalMass: accumulated mass of all entities pushed so far.
	// [RU] totalMass: накопленная масса всех сдвинутых к этому моменту сущностей.
	float		totalMass;
	// [EN] clipModel: pusher's default (first) clip model used for all sweeps, temporary links and impulses.
	// [RU] clipModel: основная (первая) клип-модель толкающего для всех свипов, временных привязок и импульсов.
	idClipModel *clipModel;

	clipModel = pusher->GetPhysics()->GetClipModel();

	totalMass = 0.0f;

	// [EN] Initialise results as a free move to newOrigin with clipModel's axis and zero contact.
	// [RU] Инициализируем results как свободное перемещение в newOrigin с осями clipModel и нулевым контактом.
	results.fraction = 1.0f;
	results.endpos = newOrigin;
	results.endAxis = clipModel->GetAxis();
	memset( &results.c, 0, sizeof( results.c ) );

	// [EN] Nothing to translate: return 0 mass immediately.
	// [RU] Перемещения нет: сразу возвращаем массу 0.
	if ( translation == vec3_origin ) {
		return totalMass;
	}

	// [EN] Build impulse direction: unit vector of translation, +1 on Z (upward bias so pushed things lift slightly), scaled by 10.
	// [RU] Строим направление импульса: единичный вектор translation, +1 по Z (подъём вверх, чтобы сдвигаемые объекты чуть приподнимались), умноженный на 10.
	dir = translation;
	dir.Normalize();
	dir.z += 1.0f;
	dir *= 10.0f;

	// get bounds for the whole movement
	// [EN] Get the pusher clip model's local bounds; if the X extent is empty/inverted, the model has no usable box -> return 0 (original checks only X).
	// [RU] Берём локальные границы клип-модели толкающего; если протяжённость по X пуста/инвертирована, у модели нет пригодного бокса -> вернуть 0 (оригинал проверяет только X).
	bounds = clipModel->GetBounds();
	if ( bounds[0].x >= bounds[1].x ) {
		return totalMass;
	}
	// [EN] Build the world-space AABB that covers the clip model at all points of the translation.
	// [RU] Строим мировой AABB, покрывающий клип-модель во всех точках перемещения.
	pushBounds.FromBoundsTranslation( bounds, clipModel->GetOrigin(), clipModel->GetAxis(), translation );

	// [EN] Remember whether the pusher clip model was enabled so it can be restored on every exit path.
	// [RU] Запоминаем, была ли клип-модель толкающего включена, чтобы восстановить это на любом выходе.
	wasEnabled = clipModel->IsEnabled();

	// [EN] Make sure we don't get the pushing clip model in the list: disable it before the bounds query.
	// [RU] Убеждаемся, что толкающая клип-модель не попадёт в список: отключаем её перед запросом по границам.
	// make sure we don't get the pushing clip model in the list
	clipModel->Disable();

	// [EN] Query all entities whose clip models touch pushBounds (content mask -1 = all contents, max MAX_GENTITIES).
	// [RU] Запрашиваем все сущности, чьи клип-модели касаются pushBounds (маска -1 = всё содержимое, максимум MAX_GENTITIES).
	listedEntities = gameLocal.clip.EntitiesTouchingBounds( pushBounds, -1, entityList, MAX_GENTITIES );

	// [EN] Discard entities we cannot or should not push (pushable, clip mask, noclip, PUSHFL flags).
	// [RU] Отбрасываем сущности, которые нельзя или не нужно толкать (pushable, clip-маска, noclip, флаги PUSHFL).
	// discard entities we cannot or should not push
	listedEntities = DiscardEntities( entityList, listedEntities, flags, pusher );

	// [EN] PUSHFL_CLIP: also clip the pusher's move against all non-pushable world geometry before pushing.
	// [RU] PUSHFL_CLIP: перед толканием свипим перемещение толкающего против всей неподвижной геометрии мира.
	if ( flags & PUSHFL_CLIP ) {

		// [EN] Can only clip movement of a trace model: gameLocal.clip.Translation() needs a trace-model clip model (assert in debug builds).
		// [RU] Свипить можно только движение trace model: gameLocal.clip.Translation() требует клип-модель типа trace model (assert в отладочной сборке).
		// can only clip movement of a trace model
		assert( clipModel->IsTraceModel() );

		// [EN] Disable to-be-pushed entities for collision detection so the world clip ignores them.
		// [RU] Отключаем сдвигаемые сущности от столкновений, чтобы мировой свип их игнорировал.
		// disable to be pushed entities for collision detection
		for ( i = 0; i < listedEntities; i++ ) {
			entityList[i]->GetPhysics()->DisableClip();
		}

		// [EN] Sweep the pusher clip model from its origin by translation against the world using the pusher's clip mask; passEntity is NULL.
		// [RU] Свипим клип-модель толкающего из origin на translation против мира с clip-маской толкающего; passEntity = NULL.
		gameLocal.clip.Translation( results, clipModel->GetOrigin(), clipModel->GetOrigin() + translation, clipModel, clipModel->GetAxis(), pusher->GetPhysics()->GetClipMask(), NULL );

		// [EN] Re-enable to-be-pushed entities for collision detection.
		// [RU] Снова включаем сдвигаемые сущности для столкновений.
		// enable to be pushed entities for collision detection
		for ( i = 0; i < listedEntities; i++ ) {
			entityList[i]->GetPhysics()->EnableClip();
		}

		// [EN] Completely blocked by the world: restore the clip model state and return 0 mass.
		// [RU] Полностью заблокировано миром: восстанавливаем состояние клип-модели и возвращаем массу 0.
		if ( results.fraction == 0.0f ) {
			if ( wasEnabled ) {
				clipModel->Enable();
			}
			return totalMass;
		}

		// [EN] The world-clipped move is only the part reached before the collision; its target origin is results.endpos.
		// [RU] Обрезанное миром перемещение — только часть до столкновения; его целевая точка — results.endpos.
		clipMove = results.endpos - clipModel->GetOrigin();
		clipOrigin = results.endpos;

	}
	else {

		// [EN] Without PUSHFL_CLIP use the full requested translation and newOrigin (results.fraction stays 1).
		// [RU] Без PUSHFL_CLIP используем полное запрошенное перемещение и newOrigin (results.fraction остаётся 1).
		clipMove = translation;
		clipOrigin = newOrigin;
	}

	// [EN] We have to enable the clip model because we use it during pushing (TryTranslatePushEntity sweeps against it and Link() moves it).
	// [RU] Нам нужно включить клип-модель, потому что она используется при толкании (TryTranslatePushEntity свипит против неё, а Link() её двигает).
	// we have to enable the clip model because we use it during pushing
	clipModel->Enable();

	// [EN] Save the pusher clip model's old origin so temporary links can be undone.
	// [RU] Сохраняем старый origin клип-модели толкающего, чтобы отменить временные привязки.
	// save pusher old position
	oldOrigin = clipModel->GetOrigin();

	// [EN] Try to push the entities one by one (classic per-entity loop).
	// [RU] Пытаемся толкнуть сущности по одной (классический цикл по сущностям).
	// try to push the entities
	for ( i = 0; i < listedEntities; i++ ) {

		check = entityList[ i ];

		// [EN] physics: cached physics object of the current candidate (declared inside the loop in the original code).
		// [RU] physics: кэшированный физический объект текущего кандидата (объявлен внутри цикла в оригинальном коде).
		idPhysics *physics = check->GetPhysics();

		// [EN] Disable the candidate entity for collision detection during TryTranslatePushEntity().
		// [RU] Отключаем сущность-кандидата от столкновений на время TryTranslatePushEntity().
		// disable the entity for collision detection
		physics->DisableClip();

		// [EN] Ask TryTranslatePushEntity() to push this candidate; it returns PUSH_NO, PUSH_OK or PUSH_BLOCKED and fills pushResults.
		// [RU] Просим TryTranslatePushEntity() толкнуть кандидата; она возвращает PUSH_NO, PUSH_OK или PUSH_BLOCKED и заполняет pushResults.
		res = TryTranslatePushEntity( pushResults, check, clipModel, flags, clipOrigin, clipMove );

		// [EN] Re-enable the candidate entity for collision detection.
		// [RU] Снова включаем сущность-кандидата для столкновений.
		// enable the entity for collision detection
		physics->EnableClip();

		// [EN] If the candidate was pushed (PUSH_OK), finalize its push feedback.
		// [RU] Если кандидат сдвинут (PUSH_OK), завершаем обратную связь для него.
		// if the entity is pushed
		if ( res == PUSH_OK ) {
			// [EN] Set the pusher in the translated position: temporarily link its clip model at newOrigin (note: requested newOrigin, not clipOrigin).
			// [RU] Ставим толкающего в перемещённую позицию: временно привязываем его клип-модель в newOrigin (запрошенный newOrigin, а не clipOrigin).
			// set the pusher in the translated position
			clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), newOrigin, clipModel->GetAxis() );
			// [EN] The entity might be pushed off the ground: EvaluateContacts() refreshes its ground/contact state with the pusher at the new position.
			// [RU] Сущность могла оторваться от земли: EvaluateContacts() обновляет её контакты/опору при толкающем в новой позиции.
			// the entity might be pushed off the ground
			physics->EvaluateContacts();
			// [EN] Put the pusher back in its old position for the remaining candidate tests.
			// [RU] Возвращаем толкающего в старую позицию для проверки остальных кандидатов.
			// put pusher back in old position
			clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), oldOrigin, clipModel->GetAxis() );

			// [EN] Wake up this object: with PUSHFL_APPLYIMPULSE give it mass * dir, otherwise a zero impulse; ApplyImpulse() also wakes physics.
			// [RU] Будим объект: при PUSHFL_APPLYIMPULSE даём импульс масса * dir, иначе нулевой; ApplyImpulse() заодно активирует физику.
			// wake up this object
			if ( flags & PUSHFL_APPLYIMPULSE ) {
				// [EN] Impulse vector scales with the pushed entity's mass so lighter/heavier objects get the same velocity change (dir includes *10 and upward bias).
				// [RU] Вектор импульса масштабируется массой сущности, чтобы лёгкие и тяжёлые объекты получали одинаковое изменение скорости (dir включает *10 и подъём вверх).
				impulse = physics->GetMass() * dir;
			} else {
				impulse.Zero();
			}
			// [EN] Apply impulse at the pusher clip model's origin: (from entity = pusher entity, clip model id, point, impulse).
			// [RU] Прикладываем импульс в origin клип-модели толкающего: (сущность-источник, id клип-модели, точка, импульс).
			check->ApplyImpulse( clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), impulse );

			// [EN] Add mass of pushed entity to the returned total.
			// [RU] Прибавляем массу сдвинутой сущности к возвращаемой сумме.
			// add mass of pushed entity
			totalMass += physics->GetMass();
		}

		// [EN] If the entity is not blocking (PUSH_NO or PUSH_OK), continue with the next candidate.
		// [RU] Если сущность не блокирует (PUSH_NO или PUSH_OK), переходим к следующему кандидату.
		// if the entity is not blocking
		if ( res != PUSH_BLOCKED ) {
			continue;
		}

		// [EN] If the blocking entity is a projectile (idProjectile), explode it (EV_Explode) and continue pushing; it is not treated as a blocker.
		// [RU] Если блокирующая сущность — снаряд (idProjectile), подрываем его (EV_Explode) и продолжаем толкание; он не считается блокером.
		// if the blocking entity is a projectile
		if ( check->IsType( idProjectile::Type ) ) {
			check->ProcessEvent( &EV_Explode );
			continue;
		}

		// [EN] If blocking entities should be crushed (PUSHFL_CRUSH), damage the blocker with "damage_crush" (amount 1.0, joint from contact clip model id) and continue.
		// [RU] Если блокирующие сущности нужно давить (PUSHFL_CRUSH), наносим урон "damage_crush" (1.0, joint из id контактной клип-модели) и продолжаем.
		// if blocking entities should be crushed
		if ( flags & PUSHFL_CRUSH ) {
			check->Damage( clipModel->GetEntity(), clipModel->GetEntity(), vec3_origin, "damage_crush", 1.0f, CLIPMODEL_ID_TO_JOINT_HANDLE( pushResults.c.id ) );
			continue;
		}

		// [EN] If the entity is an active articulated figure (idAFEntity_Base with spawnArgs "gib"), trigger EV_Gib with "damage_Gib".
		// [RU] Если сущность — активная сочленённая фигура (idAFEntity_Base со spawnArgs "gib"), запускаем EV_Gib с "damage_Gib".
		// if the entity is an active articulated figure and gibs
		if ( check->IsType( idAFEntity_Base::Type ) && check->spawnArgs.GetBool( "gib" ) ) {
			if ( static_cast<idAFEntity_Base *>(check)->IsActiveAF() ) {
				check->ProcessEvent( &EV_Gib, "damage_Gib" );
			}
		}

		// [EN] If the entity is a moveable item (idMoveableItem) with spawnArgs "gib", trigger EV_Gib with "damage_Gib".
		// [RU] Если сущность — движимый предмет (idMoveableItem) со spawnArgs "gib", запускаем EV_Gib с "damage_Gib".
		// if the entity is a moveable item and gibs
		if ( check->IsType( idMoveableItem::Type ) && check->spawnArgs.GetBool( "gib" ) ) {
			check->ProcessEvent( &EV_Gib, "damage_Gib" );
		}

		// [EN] Blocked: EV_Gib above does not continue, so gib-enabled blockers also reach this failure path. results reports fraction 0, old pose and the blocker entity number.
		// [RU] Заблокировано: EV_Gib выше не делает continue, поэтому «гибящиеся» блокеры тоже попадают сюда. results: fraction 0, старая поза и номер блокирующей сущности.
		// blocked
		results = pushResults;
		results.fraction = 0.0f;
		results.endAxis = clipModel->GetAxis();
		results.endpos = clipModel->GetOrigin();
		results.c.entityNum = check->entityNumber;
		results.c.id = 0;

		// [EN] Restore the pusher clip model's original disabled state before returning.
		// [RU] Восстанавливаем исходное состояние отключённости клип-модели толкающего перед возвратом.
		if ( !wasEnabled ) {
			clipModel->Disable();
		}

		return totalMass;
	}

	// [EN] All candidates processed: restore original disabled state and return total mass.
	// [RU] Все кандидаты обработаны: восстанавливаем исходное состояние отключённости и возвращаем суммарную массу.
	if ( !wasEnabled ) {
		clipModel->Disable();
	}

	return totalMass;
}

/*
============
idPush::ClipRotationalPush

  Try to push other entities by moving the given entity.
============
*/
/*
====================
[EN] ClipRotationalPush (classic/default path): tries to rotate `pusher` to
     `newAxis` by `rotation`, pushing eligible entities in the swept area.
     Rotational counterpart of ClipTranslationalPush (called from ClipPush()).
     Returns the total mass of pushed entities. Outline:
       1. Take the pusher's first clip model, reset `results` (fraction 1,
          endpos model origin, endAxis newAxis, zero contact) and return 0 for
          a zero rotation angle.
       2. Validate clip model bounds (empty X range -> return 0), build swept
          world bounds with FromBoundsRotation(), remember `wasEnabled`, disable
          the pusher's clip model, query EntitiesTouchingBounds() and filter
          with DiscardEntities().
       3. If PUSHFL_CLIP is set: assert trace model, disable candidate clips,
          sweep the pusher model with gameLocal.clip.Rotation(), re-enable
          candidates, return 0 on fraction 0 (restoring clip model state), and
          set clipRotation = rotation * results.fraction, clipAxis =
          results.endAxis. Otherwise use the full rotation/newAxis.
       4. Enable the pusher's clip model, save `oldAxis`, loop over candidates:
          disable candidate clip, call TryRotatePushEntity() with
          clipAxis/clipRotation, enable candidate clip.
       5. On PUSH_OK: temporarily Link the pusher's clip model with `newAxis`
          (origin unchanged), call physics->EvaluateContacts(), Link it back
          with `oldAxis`, wake the pushed entity with ApplyImpulse(...,
          vec3_origin) (always zero impulse; PUSHFL_APPLYIMPULSE is ignored in
          the classic rotational path), and add its mass.
       6. On PUSH_BLOCKED: explode projectile and continue; PUSHFL_CRUSH deals
          "damage_crush" and continues; active AF entity with spawnArgs "gib"
          gets EV_Gib (still falls through to blocked!); otherwise the push
          fails with results = pushResults, fraction 0, old pose and blocking
          entity number, returning totalMass.
       7. Restore original disabled state of the pusher clip model; return
          totalMass.
     Original quirks:
       - PUSHFL_APPLYIMPULSE is never checked here: rotational pushes always
         pass vec3_origin as the impulse (still waking the entity).
       - Unlike ClipTranslationalPush there is no idMoveableItem "gib" branch.
       - Temporary Link during EvaluateContacts uses `newAxis`, not
         `clipAxis` (the world-clipped orientation).
       - EV_Gib does not `continue`; the entity is still treated as blocking.
     @param results [EN] output trace: fraction, final pose and blocking contact [RU] выходная трасса: fraction, итоговая поза и контакт блокировки
     @param pusher [EN] entity being rotated [RU] поворачиваемая сущность
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param newAxis [EN] desired final orientation matrix of the pusher [RU] желаемая конечная матрица ориентации толкающего
     @param rotation [EN] rotation to apply (axis + angle in degrees) [RU] применяемый поворот (ось + угол в градусах)
     @return [EN] total mass of all pushed entities [RU] суммарная масса всех сдвинутых сущностей
[RU] ClipRotationalPush (классический/основной путь): пытается повернуть
     `pusher` в `newAxis` на `rotation`, толкая подходящие сущности в области
     свипа. Вращательный аналог ClipTranslationalPush (вызывается из
     ClipPush()). Возвращает суммарную массу сдвинутых сущностей. Кратко:
       1. Берётся первая клип-модель толкающего, сбрасывается `results`
          (fraction 1, endpos origin модели, endAxis newAxis, контакт нулевой);
          при нулевом угле возвращается 0.
       2. Проверяются границы клип-модели (пустой диапазон X -> вернуть 0),
          строится свипированный AABB через FromBoundsRotation(), запоминается
          `wasEnabled`, клип-модель толкающего отключается, вызывается
          EntitiesTouchingBounds(), список фильтруется DiscardEntities().
       3. Если задан PUSHFL_CLIP: assert trace model, отключаются клипы
          кандидатов, свип модели толкающего через gameLocal.clip.Rotation(),
          клипы включаются; при fraction 0 вернуть 0 (восстановив состояние
          клип-модели), иначе clipRotation = rotation * results.fraction,
          clipAxis = results.endAxis. Без PUSHFL_CLIP — полный поворот/newAxis.
       4. Клип-модель толкающего включается, сохраняется `oldAxis`, цикл по
          кандидатам: отключить клип кандидата, вызвать TryRotatePushEntity()
          с clipAxis/clipRotation, включить клип кандидата.
       5. При PUSH_OK: временно привязать клип-модель толкающего с `newAxis`
          (origin не меняется), вызвать physics->EvaluateContacts(), вернуть
          её в `oldAxis`, разбудить сдвинутую сущность через ApplyImpulse(...,
          vec3_origin) (импульс всегда нулевой; PUSHFL_APPLYIMPULSE в
          классическом вращательном пути игнорируется), прибавить массу.
       6. При PUSH_BLOCKED: projectile подрывается и continue; PUSHFL_CRUSH
          наносит "damage_crush" и continue; активная AF-сущность со spawnArgs
          "gib" получает EV_Gib (но всё равно проваливается в блокировку!);
          иначе толкание неудачно: results = pushResults, fraction 0, старая
          поза, номер блокирующей сущности, возврат totalMass.
       7. Восстановить исходное состояние отключённости клип-модели
          толкающего; вернуть totalMass.
     Особенности оригинала:
       - PUSHFL_APPLYIMPULSE здесь никогда не проверяется: вращательное
         толкание всегда передаёт vec3_origin как импульс (всё равно будя
         сущность).
       - В отличие от ClipTranslationalPush нет ветки "gib" для
         idMoveableItem.
       - Временный Link() для EvaluateContacts использует `newAxis`, а не
         `clipAxis` (обрезанную миром ориентацию).
       - EV_Gib не делает `continue`; сущность всё равно считается
         блокирующей.
====================
*/
float idPush::ClipRotationalPush( trace_t &results, idEntity *pusher, const int flags,
									const idMat3 &newAxis, const idRotation &rotation ) {
	// [EN] i: candidate loop index; listedEntities: number of entities left after DiscardEntities(); res: result code of TryRotatePushEntity().
	// [RU] i: индекс цикла по кандидатам; listedEntities: число сущностей после DiscardEntities(); res: код результата TryRotatePushEntity().
	int			i, listedEntities, res;
	// [EN] check: current candidate entity; entityList: scratch array of up to MAX_GENTITIES entity pointers.
	// [RU] check: текущая сущность-кандидат; entityList: временный массив до MAX_GENTITIES указателей на сущности.
	idEntity	*check, *entityList[ MAX_GENTITIES ];
	// [EN] bounds: local clip-model bounds; pushBounds: world-space AABB swept over the whole rotation.
	// [RU] bounds: локальные границы клип-модели; pushBounds: мировой AABB, свипированный на весь поворот.
	idBounds	bounds, pushBounds;
	// [EN] clipRotation: rotation actually attempted after optional world clip (rotation * results.fraction or full rotation).
	// [RU] clipRotation: поворот, реально применяемый после мирового свипа (rotation * results.fraction или полный rotation).
	idRotation	clipRotation;
	// [EN] clipAxis: orientation reached after world clip (or newAxis); oldAxis: pusher clip model's orientation before temporary re-links.
	// [RU] clipAxis: ориентация после мирового свипа (или newAxis); oldAxis: ориентация клип-модели толкающего до временных перепривязок.
	idMat3		clipAxis, oldAxis;
	// [EN] pushResults: per-candidate trace returned by TryRotatePushEntity().
	// [RU] pushResults: трасса кандидата, возвращаемая TryRotatePushEntity().
	trace_t		pushResults;
	// [EN] wasEnabled: whether the pusher's clip model was enabled before this call; used to restore its disabled state on exit.
	// [RU] wasEnabled: была ли клип-модель толкающего включена до вызова; чтобы восстановить отключённое состояние на выходе.
	bool		wasEnabled;
	// [EN] totalMass: accumulated mass of all entities pushed so far.
	// [RU] totalMass: накопленная масса всех сдвинутых к этому моменту сущностей.
	float		totalMass;
	// [EN] clipModel: pusher's default (first) clip model used for all sweeps, temporary links, rotations and impulses.
	// [RU] clipModel: основная (первая) клип-модель толкающего для всех свипов, временных привязок, поворотов и импульсов.
	idClipModel *clipModel;

	clipModel = pusher->GetPhysics()->GetClipModel();

	totalMass = 0.0f;

	// [EN] Initialise results as a free rotation to newAxis at clipModel's origin with zero contact.
	// [RU] Инициализируем results как свободный поворот в newAxis в origin clipModel с нулевым контактом.
	results.fraction = 1.0f;
	results.endpos = clipModel->GetOrigin();
	results.endAxis = newAxis;
	memset( &results.c, 0, sizeof( results.c ) );

	// [EN] Zero rotation angle: nothing to rotate, return 0 mass immediately.
	// [RU] Нулевой угол поворота: вращать нечего, сразу возвращаем массу 0.
	if ( !rotation.GetAngle() ) {
		return totalMass;
	}

	// [EN] Get bounds for the whole movement; an empty/inverted X range means the clip model has no usable box -> return 0.
	// [RU] Получаем границы на всё движение; пустой/инвертированный диапазон X означает непригодный бокс -> возвращаем 0.
	// get bounds for the whole movement
	bounds = clipModel->GetBounds();
	if ( bounds[0].x >= bounds[1].x ) {
		return totalMass;
	}
	// [EN] Build the world-space AABB covering the clip model during the whole rotation.
	// [RU] Строим мировой AABB, покрывающий клип-модель на протяжении всего поворота.
	pushBounds.FromBoundsRotation( bounds, clipModel->GetOrigin(), clipModel->GetAxis(), rotation );

	// [EN] Remember whether the pusher clip model was enabled so it can be restored on every exit path.
	// [RU] Запоминаем, была ли клип-модель толкающего включена, чтобы восстановить это на любом выходе.
	wasEnabled = clipModel->IsEnabled();

	// [EN] Make sure we don't get the pushing clip model in the list: disable it before the bounds query.
	// [RU] Убеждаемся, что толкающая клип-модель не попадёт в список: отключаем её перед запросом по границам.
	// make sure we don't get the pushing clip model in the list
	clipModel->Disable();

	// [EN] Query all entities whose clip models touch pushBounds (content mask -1 = all contents, max MAX_GENTITIES).
	// [RU] Запрашиваем все сущности, чьи клип-модели касаются pushBounds (маска -1 = всё содержимое, максимум MAX_GENTITIES).
	listedEntities = gameLocal.clip.EntitiesTouchingBounds( pushBounds, -1, entityList, MAX_GENTITIES );

	// [EN] Discard entities we cannot or should not push (pushable, clip mask, noclip, PUSHFL flags).
	// [RU] Отбрасываем сущности, которые нельзя или не нужно толкать (pushable, clip-маска, noclip, флаги PUSHFL).
	// discard entities we cannot or should not push
	listedEntities = DiscardEntities( entityList, listedEntities, flags, pusher );

	// [EN] PUSHFL_CLIP: also clip the pusher's rotation against all non-pushable world geometry before pushing.
	// [RU] PUSHFL_CLIP: перед толканием свипим поворот толкающего против всей неподвижной геометрии мира.
	if ( flags & PUSHFL_CLIP ) {

		// [EN] Can only clip movement of a trace model: gameLocal.clip.Rotation() needs a trace-model clip model (assert in debug builds).
		// [RU] Свипить можно только движение trace model: gameLocal.clip.Rotation() требует клип-модель типа trace model (assert в отладочной сборке).
		// can only clip movement of a trace model
		assert( clipModel->IsTraceModel() );

		// [EN] Disable to-be-pushed entities for collision detection so the world rotation sweep ignores them.
		// [RU] Отключаем сдвигаемые сущности от столкновений, чтобы мировой свип поворота их игнорировал.
		// disable to be pushed entities for collision detection
		for ( i = 0; i < listedEntities; i++ ) {
			entityList[i]->GetPhysics()->DisableClip();
		}

		// [EN] Sweep the pusher clip model around its origin by rotation against the world using the pusher's clip mask; passEntity is NULL.
		// [RU] Свипим клип-модель толкающего вокруг origin на rotation против мира с clip-маской толкающего; passEntity = NULL.
		gameLocal.clip.Rotation( results, clipModel->GetOrigin(), rotation, clipModel, clipModel->GetAxis(), pusher->GetPhysics()->GetClipMask(), NULL );

		// [EN] Re-enable to-be-pushed entities for collision detection.
		// [RU] Снова включаем сдвигаемые сущности для столкновений.
		// enable to be pushed entities for collision detection
		for ( i = 0; i < listedEntities; i++ ) {
			entityList[i]->GetPhysics()->EnableClip();
		}

		// [EN] Completely blocked by the world: restore the clip model state and return 0 mass.
		// [RU] Полностью заблокировано миром: восстанавливаем состояние клип-модели и возвращаем массу 0.
		if ( results.fraction == 0.0f ) {
			if ( wasEnabled ) {
				clipModel->Enable();
			}
			return totalMass;
		}

		// [EN] The world-clipped rotation is the reached fraction of rotation; clipAxis is the orientation reported by the sweep.
		// [RU] Обрезанный миром поворот — достигнутая доля rotation; clipAxis — ориентация из результата свипа.
		clipRotation = rotation * results.fraction;
		clipAxis = results.endAxis;
	}
	else {

		// [EN] Without PUSHFL_CLIP use the full requested rotation and newAxis (results.fraction stays 1).
		// [RU] Без PUSHFL_CLIP используем полный запрошенный поворот и newAxis (results.fraction остаётся 1).
		clipRotation = rotation;
		clipAxis = newAxis;
	}

	// [EN] We have to enable the clip model because we use it during pushing (TryRotatePushEntity sweeps against it and Link() moves it).
	// [RU] Нам нужно включить клип-модель, потому что она используется при толкании (TryRotatePushEntity свипит против неё, а Link() её двигает).
	// we have to enable the clip model because we use it during pushing
	clipModel->Enable();

	// [EN] Save the pusher clip model's old axis so temporary links can be undone.
	// [RU] Сохраняем старые оси клип-модели толкающего, чтобы отменить временные привязки.
	// save pusher old position
	oldAxis = clipModel->GetAxis();

	// [EN] Try to rotate/push all the listed entities (classic per-entity loop).
	// [RU] Пытаемся повернуть/сдвинуть все перечисленные сущности (классический цикл по сущностям).
	// try to push all the entities
	for ( i = 0; i < listedEntities; i++ ) {

		check = entityList[ i ];

		// [EN] physics: cached physics object of the current candidate (declared inside the loop in the original code).
		// [RU] physics: кэшированный физический объект текущего кандидата (объявлен внутри цикла в оригинальном коде).
		idPhysics *physics = check->GetPhysics();

		// [EN] Disable the candidate entity for collision detection during TryRotatePushEntity().
		// [RU] Отключаем сущность-кандидата от столкновений на время TryRotatePushEntity().
		// disable the entity for collision detection
		physics->DisableClip();

		// [EN] Ask TryRotatePushEntity() to rotate/push this candidate; it returns PUSH_NO, PUSH_OK or PUSH_BLOCKED and fills pushResults.
		// [RU] Просим TryRotatePushEntity() повернуть/сдвинуть кандидата; она возвращает PUSH_NO, PUSH_OK или PUSH_BLOCKED и заполняет pushResults.
		res = TryRotatePushEntity( pushResults, check, clipModel, flags, clipAxis, clipRotation );

		// [EN] Re-enable the candidate entity for collision detection.
		// [RU] Снова включаем сущность-кандидата для столкновений.
		// enable the entity for collision detection
		physics->EnableClip();

		// [EN] If the candidate was pushed (PUSH_OK), finalize its push feedback.
		// [RU] Если кандидат сдвинут (PUSH_OK), завершаем обратную связь для него.
		// if the entity is pushed
		if ( res == PUSH_OK ) {
			// [EN] Set the pusher in the rotated position: temporarily link its clip model at newAxis (requested newAxis, not clipAxis), keeping its origin.
			// [RU] Ставим толкающего в повёрнутую позицию: временно привязываем его клип-модель в newAxis (запрошенный newAxis, а не clipAxis), сохраняя origin.
			// set the pusher in the rotated position
			clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), newAxis );
			// [EN] The entity might be pushed off the ground: EvaluateContacts() refreshes its ground/contact state with the pusher in the new orientation.
			// [RU] Сущность могла оторваться от земли: EvaluateContacts() обновляет её контакты/опору при толкающем в новой ориентации.
			// the entity might be pushed off the ground
			physics->EvaluateContacts();
			// [EN] Put the pusher back in its old orientation for the remaining candidate tests.
			// [RU] Возвращаем толкающего в старую ориентацию для проверки остальных кандидатов.
			// put pusher back in old position
			clipModel->Link( gameLocal.clip, clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), oldAxis );

			// [EN] Wake up this object: ApplyImpulse() with vec3_origin always wakes the physics but never applies a directional impulse here (PUSHFL_APPLYIMPULSE is ignored).
			// [RU] Будим объект: ApplyImpulse() с vec3_origin всегда активирует физику, но направленный импульс здесь не даётся (PUSHFL_APPLYIMPULSE игнорируется).
			// wake up this object
			check->ApplyImpulse( clipModel->GetEntity(), clipModel->GetId(), clipModel->GetOrigin(), vec3_origin );

			// [EN] Add mass of pushed entity to the returned total.
			// [RU] Прибавляем массу сдвинутой сущности к возвращаемой сумме.
			// add mass of pushed entity
			totalMass += physics->GetMass();
		}

		// [EN] If the entity is not blocking (PUSH_NO or PUSH_OK), continue with the next candidate.
		// [RU] Если сущность не блокирует (PUSH_NO или PUSH_OK), переходим к следующему кандидату.
		// if the entity is not blocking
		if ( res != PUSH_BLOCKED ) {
			continue;
		}

		// [EN] If the blocking entity is a projectile (idProjectile), explode it (EV_Explode) and continue rotating; it is not treated as a blocker.
		// [RU] Если блокирующая сущность — снаряд (idProjectile), подрываем его (EV_Explode) и продолжаем поворот; он не считается блокером.
		// if the blocking entity is a projectile
		if ( check->IsType( idProjectile::Type ) ) {
			check->ProcessEvent( &EV_Explode );
			continue;
		}

		// [EN] If blocking entities should be crushed (PUSHFL_CRUSH), damage the blocker with "damage_crush" (amount 1.0, joint from contact clip model id) and continue.
		// [RU] Если блокирующие сущности нужно давить (PUSHFL_CRUSH), наносим урон "damage_crush" (1.0, joint из id контактной клип-модели) и продолжаем.
		// if blocking entities should be crushed
		if ( flags & PUSHFL_CRUSH ) {
			check->Damage( clipModel->GetEntity(), clipModel->GetEntity(), vec3_origin, "damage_crush", 1.0f, CLIPMODEL_ID_TO_JOINT_HANDLE( pushResults.c.id ) );
			continue;
		}

		// [EN] If the entity is an active articulated figure (idAFEntity_Base with spawnArgs "gib"), trigger EV_Gib with "damage_Gib"; original code has no idMoveableItem branch here.
		// [RU] Если сущность — активная сочленённая фигура (idAFEntity_Base со spawnArgs "gib"), запускаем EV_Gib с "damage_Gib"; ветки idMoveableItem здесь в оригинале нет.
		// if the entity is an active articulated figure and gibs
		if ( check->IsType( idAFEntity_Base::Type ) && check->spawnArgs.GetBool( "gib" ) ) {
			if ( static_cast<idAFEntity_Base *>(check)->IsActiveAF() ) {
				check->ProcessEvent( &EV_Gib, "damage_Gib" );
			}
		}

		// [EN] Blocked: EV_Gib above does not continue, so gib-enabled blockers also reach this failure path. results reports fraction 0, old pose and the blocker entity number.
		// [RU] Заблокировано: EV_Gib выше не делает continue, поэтому «гибящиеся» блокеры тоже попадают сюда. results: fraction 0, старая поза и номер блокирующей сущности.
		// blocked
		results = pushResults;
		results.fraction = 0.0f;
		results.endAxis = clipModel->GetAxis();
		results.endpos = clipModel->GetOrigin();
		results.c.entityNum = check->entityNumber;
		results.c.id = 0;

		// [EN] Restore the pusher clip model's original disabled state before returning.
		// [RU] Восстанавливаем исходное состояние отключённости клип-модели толкающего перед возвратом.
		if ( !wasEnabled ) {
			clipModel->Disable();
		}

		return totalMass;
	}

	// [EN] All candidates processed: restore original disabled state and return total mass.
	// [RU] Все кандидаты обработаны: восстанавливаем исходное состояние отключённости и возвращаем суммарную массу.
	if ( !wasEnabled ) {
		clipModel->Disable();
	}

	return totalMass;
}

// [EN] End of the classic / NEW_PUSH conditional implementation.
// [RU] Конец условной реализации classic / NEW_PUSH.
#endif /* !NEW_PUSH */


/*
============
idPush::ClipPush

  Try to push other entities by moving the given entity.
============
*/
/*
====================
[EN] ClipPush: main entry point that combines a translational and a rotational
     push for a pusher that moves from (`oldOrigin`, `oldAxis`) to
     (`newOrigin`, `newAxis`). Called by idPhysics_Parametric::Evaluate() for
     pusher movers/doors; the player's movement code calls
     ClipTranslationalPush() directly. Steps:
       1. Initialise `results` (fraction 1, endpos newOrigin, endAxis newAxis,
          zero contact) and `mass = 0`.
       2. If the origin changes, compute `translation = newOrigin - oldOrigin`
          and add ClipTranslationalPush()'s returned mass. If results.fraction
          < 1 the move is blocked: reset newOrigin/newAxis to the old pose and
          return the mass accumulated so far.
       3. Compute the rotational difference `rotation` from oldAxis to newAxis
          in the local frame ((oldAxis^T * newAxis).ToRotation()), set its
          origin to the (possibly updated) newOrigin, normalize the angle to
          [-180, 180], and recalculate its matrix to avoid accumulated rounding
          errors. If the angle is non-zero, rebuild newAxis from
          oldAxis * rotation.ToMat3(), orthonormalize/fix denormals and
          degeneracies, put the pusher's clip model at (newOrigin, oldAxis),
          and add ClipRotationalPush()'s mass. If that results in fraction < 1,
          again reset newOrigin/newAxis to the old pose and return mass.
       4. Otherwise keep newAxis unchanged when there is no rotation.
     Note: ClipPush itself does not move the pusher's physics object or leave
     its clip model at the final pose in the classic path; it only pushes other
     entities, adjusts the requested newOrigin/newAxis and fills `results`.
     On a blocked push it also does not call RestorePushedEntityPositions();
     the caller (for example Entity.cpp) performs the rollback.
     @param results [EN] output trace for the combined move [RU] выходная трасса совмещённого перемещения
     @param pusher [EN] entity that is moving/pushing [RU] движущаяся/толкающая сущность
     @param flags [EN] PUSHFL_* bit mask [RU] битовая маска флагов PUSHFL_*
     @param oldOrigin [EN] origin before the move, in world units [RU] origin до перемещения в мировых юнитах
     @param oldAxis [EN] orientation before the move [RU] ориентация до перемещения
     @param newOrigin [EN] desired origin; updated to the actually reached origin [RU] желаемый origin; обновляется до фактически достигнутого
     @param newAxis [EN] desired orientation; updated to the actually reached orientation [RU] желаемая ориентация; обновляется до фактически достигнутой
     @return [EN] total mass of all pushed entities (translational + rotational) [RU] суммарная масса всех сдвинутых сущностей (трансляции + вращения)
[RU] ClipPush: главная точка входа, объединяющая поступательное и вращательное
     толкание для объекта, движущегося из (`oldOrigin`, `oldAxis`) в
     (`newOrigin`, `newAxis`). Вызывается из idPhysics_Parametric::Evaluate()
     для дверей/платформ-толкателей; код движения игрока вызывает
     ClipTranslationalPush() напрямую. Шаги:
       1. Инициализировать `results` (fraction 1, endpos newOrigin, endAxis
          newAxis, нулевой контакт) и `mass = 0`.
       2. Если origin изменился, вычислить `translation = newOrigin - oldOrigin`
          и прибавить массу от ClipTranslationalPush(). Если results.fraction < 1
          — движение заблокировано: вернуть newOrigin/newAxis к старой позе и
          вернуть накопленную массу.
       3. Вычислить разницу поворотов `rotation` от oldAxis к newAxis в
          локальных координатах ((oldAxis^T * newAxis).ToRotation()), задать её
          origin в (возможно обновлённый) newOrigin, нормализовать угол в
          [-180, 180] и пересчитать матрицу, чтобы избежать накопленных ошибок
          округления. Если угол ненулевой — пересобрать newAxis как
          oldAxis * rotation.ToMat3(), ортонормировать/исправить денормалы и
          вырождения, поставить клип-модель толкающего в (newOrigin, oldAxis) и
          прибавить массу от ClipRotationalPush(). Если снова fraction < 1 —
          вернуть newOrigin/newAxis к старой позе и вернуть mass.
       4. Если поворота нет — оставить newAxis без изменений.
     Примечание: в классическом пути ClipPush сам не двигает физический объект
     толкающего и не оставляет его клип-модель в конечной позе; он только
     толкает другие сущности, корректирует запрошенные newOrigin/newAxis и
     заполняет `results`. При заблокированном толкании он также не вызывает
     RestorePushedEntityPositions(); откат делает вызывающий код (например,
     Entity.cpp).
====================
*/
float idPush::ClipPush( trace_t &results, idEntity *pusher, const int flags,
								const idVec3 &oldOrigin, const idMat3 &oldAxis,
									idVec3 &newOrigin, idMat3 &newAxis ) {
	// [EN] translation: requested origin change (newOrigin - oldOrigin) in world units.
	// [RU] translation: запрошенное изменение origin (newOrigin - oldOrigin) в мировых юнитах.
	idVec3 translation;
	// [EN] rotation: requested orientation change from oldAxis to newAxis, around newOrigin.
	// [RU] rotation: запрошенное изменение ориентации от oldAxis к newAxis вокруг newOrigin.
	idRotation rotation;
	// [EN] mass: accumulated total mass of all pushed entities (translational + rotational parts).
	// [RU] mass: накопленная суммарная масса всех сдвинутых сущностей (трансляционная + вращательная части).
	float mass;

    mass = 0.0f;

	// [EN] Initialise results as a free combined move to (newOrigin, newAxis) with zero contact.
	// [RU] Инициализируем results как свободное совмещённое движение в (newOrigin, newAxis) с нулевым контактом.
	results.fraction = 1.0f;
	results.endpos = newOrigin;
	results.endAxis = newAxis;
	memset( &results.c, 0, sizeof( results.c ) );

	// translational push
	// [EN] Translation part of the move: from oldOrigin to newOrigin.
	// [RU] Трансляционная часть движения: от oldOrigin к newOrigin.
	translation = newOrigin - oldOrigin;

	// [EN] If the pusher translates (non-zero translation), run the translational push first.
	// [RU] Если толкающий перемещается (ненулевое translation), сначала выполняем поступательное толкание.
	// if the pusher translates
	if ( translation != vec3_origin ) {

		// [EN] Translational push: adds the mass of entities it pushed; updates results (fraction, endpos, contact).
		// [RU] Поступательное толкание: прибавляет массу сдвинутых сущностей; обновляет results (fraction, endpos, контакт).
		mass += ClipTranslationalPush( results, pusher, flags, newOrigin, translation );
		// [EN] Blocked: reset the requested final pose to the old one and return the mass pushed so far (caller rolls back pushed entities).
		// [RU] Заблокировано: возвращаем запрошенную конечную позу к старой и возвращаем уже накопленную массу (вызывающий откатывает сдвинутых).
		if ( results.fraction < 1.0f ) {
			newOrigin = oldOrigin;
			newAxis = oldAxis;
			return mass;
		}
	// [EN] No translation: keep newOrigin equal to oldOrigin.
	// [RU] Перемещения нет: оставляем newOrigin равным oldOrigin.
	} else {
		newOrigin = oldOrigin;
	}

	// [EN] Rotational push: compute the rotation from oldAxis to newAxis about newOrigin.
	// [RU] Вращательное толкание: вычисляем поворот от oldAxis к newAxis вокруг newOrigin.
	// rotational push
	// [EN] oldAxis.Transpose() * newAxis expresses newAxis in oldAxis's local frame, so ToRotation() gives the relative rotation.
	// [RU] oldAxis.Transpose() * newAxis выражает newAxis в локальных осях oldAxis, поэтому ToRotation() даёт относительный поворот.
	rotation = ( oldAxis.Transpose() * newAxis ).ToRotation();
	// [EN] Rotate around the (possibly adjusted) newOrigin, wrap the angle into [-180, 180] and rebuild the rotation matrix.
	// [RU] Вращаем вокруг (возможно скорректированного) newOrigin, приводим угол к [-180, 180] и пересобираем матрицу поворота.
	rotation.SetOrigin( newOrigin );
	rotation.Normalize180();
	// [EN] Recalculate the rotation matrix to avoid accumulating rounding errors.
	// [RU] Пересчитываем матрицу поворота, чтобы избежать накопления ошибок округления.
	rotation.ReCalculateMatrix();		// recalculate the rotation matrix to avoid accumulating rounding errors

	// [EN] If the pusher rotates (non-zero angle), run the rotational push.
	// [RU] Если толкающий поворачивается (ненулевой угол), выполняем вращательное толкание.
	// if the pusher rotates
	if ( rotation.GetAngle() != 0.0f ) {

		// [EN] Recalculate newAxis from oldAxis * rotation.ToMat3() and clean up floating-point drift (orthonormalize, fix denormals/degeneracies).
		// [RU] Пересобираем newAxis как oldAxis * rotation.ToMat3() и чистим дрейф плавающей точки (ортонормировка, денормалы/вырождения).
		// recalculate new axis to avoid floating point rounding problems
		newAxis = oldAxis * rotation.ToMat3();
		newAxis.OrthoNormalizeSelf();
		newAxis.FixDenormals();
		newAxis.FixDegeneracies();

		// [EN] Put the pusher's clip model at the new origin with its old orientation before the rotational push test.
		// [RU] Ставим клип-модель толкающего в новый origin со старой ориентацией перед проверкой вращательного толкания.
		pusher->GetPhysics()->GetClipModel()->SetPosition( newOrigin, oldAxis );

		// [EN] Rotational push: adds the mass of rotated entities; updates results (fraction, endAxis/endpos, contact).
		// [RU] Вращательное толкание: прибавляет массу повёрнутых сущностей; обновляет results (fraction, endAxis/endpos, контакт).
		mass += ClipRotationalPush( results, pusher, flags, newAxis, rotation );
		// [EN] Rotation blocked: reset the requested final pose to the old one and return the accumulated mass.
		// [RU] Поворот заблокирован: возвращаем запрошенную конечную позу к старой и возвращаем накопленную массу.
		if ( results.fraction < 1.0f ) {
			newOrigin = oldOrigin;
			newAxis = oldAxis;
			return mass;
		}
	// [EN] No rotation: keep newAxis equal to oldAxis.
	// [RU] Поворота нет: оставляем newAxis равным oldAxis.
	} else {
		newAxis = oldAxis;
	}

	// [EN] Return the total mass of all entities pushed by the combined move.
	// [RU] Возвращаем суммарную массу всех сущностей, сдвинутых совмещённым движением.
	return mass;
}
