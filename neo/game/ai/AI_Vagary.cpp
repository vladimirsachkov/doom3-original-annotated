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
[EN] File overview (AI_Vagary.cpp): Vagary boss/creature specific AI code.
     The Vagary picks up loose moveable objects near itself and throws them at
     the player; these functions choose a throwable object whose predicted
     trajectory can hit the enemy and apply the launch velocity (and damage for
     moveable objects). This changes boss combat and what the player must dodge.
[RU] Обзор файла (AI_Vagary.cpp): особый ИИ босса/существа Vagary.
     Vagary подбирает подходящие предметы рядом с собой и бросает их в игрока;
     функции выбирают бросаемый объект, чья предсказанная траектория попадёт в
     врага, и задают скорость броска (а для moveable — урон). Это меняет бой с
     боссом и то, что игроку нужно избегать.
=============================================================================
*/
/***********************************************************************

game/ai/AI_Vagary.cpp

Vagary specific AI code

***********************************************************************/

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
====================
idAI_Vagary
[EN] Vagary-specific AI class derived from idAI: registers two script/AI events
     to choose an object to throw and to throw it at the enemy. Makes the boss
     pick up nearby props and use them as projectiles against the player.
[RU] Класс ИИ Vagary, наследник idAI: регистрирует два события для выбора
     предмета для броска и самого броска во врага. Заставляет босса поднимать
     предметы рядом и использовать их как снаряды против игрока.
====================
*/
class idAI_Vagary : public idAI {
public:
	// [EN] Registers idAI_Vagary in the class system so maps/scripts can spawn it and use its AI. / [RU] Регистрирует idAI_Vagary в системе классов для спавна на карте и использования ИИ.
	CLASS_PROTOTYPE( idAI_Vagary );

private:
	/*
	[EN] Event_ChooseObjectToThrow: searches moveable objects in the given local
	     bounds around the Vagary, skips hidden/too-close objects and objects behind
	     it, and returns the first one whose predicted trajectory hits the enemy.
	[RU] Event_ChooseObjectToThrow: ищет moveable-объекты в заданных локальных
	     границах вокруг Vagary, пропускает скрытые/слишком близкие и объекты сзади
	     и возвращает первый, чья предсказанная траектория попадает во врага.
	@param mins [EN] Local minimum bounds for search / [RU] Локальные минимальные границы поиска
	@param maxs [EN] Local maximum bounds for search / [RU] Локальные максимальные границы поиска
	@param speed [EN] Throw speed used for trajectory prediction / [RU] Скорость броска для предсказания траектории
	@param minDist [EN] Minimum distance from object to enemy eye / [RU] Минимальная дистанция от объекта до глаз врага
	@param offset [EN] Vertical offset added to object launch point / [RU] Вертикальное смещение точки старта объекта
	*/
	void	Event_ChooseObjectToThrow( const idVec3 &mins, const idVec3 &maxs, float speed, float minDist, float offset );
	/*
	[EN] Event_ThrowObjectAtEnemy: launches a chosen object toward the enemy using
	     predicted trajectory, or forward if no enemy exists; enables damage for
	     moveable objects so the thrown prop hurts the player on hit.
	[RU] Event_ThrowObjectAtEnemy: запускает выбранный объект во врага по
	     предсказанной траектории или вперёд, если врага нет; включает урон для
	     moveable-объектов, чтобы брошенный предмет ранил игрока.
	@param ent [EN] Object to throw / [RU] Бросаемый объект
	@param speed [EN] Throw speed / [RU] Скорость броска
	*/
	void	Event_ThrowObjectAtEnemy( idEntity *ent, float speed );
};

// [EN] Script event definition for choosing a throwable object (args: 3 floats mins/maxs, 2 floats speed/minDist/offset, returns entity). / [RU] Определение события выбора бросаемого объекта (аргументы: 3 float mins/maxs, 2 float speed/minDist/offset; возвращает сущность).
const idEventDef AI_Vagary_ChooseObjectToThrow( "vagary_ChooseObjectToThrow", "vvfff", 'e' );
// [EN] Script event definition for throwing an object at the enemy (args: entity + float speed). / [RU] Определение события броска объекта во врага (аргументы: сущность + float скорость).
const idEventDef AI_Vagary_ThrowObjectAtEnemy( "vagary_ThrowObjectAtEnemy", "ef" );

// [EN] Class registration macro: declares idAI_Vagary as a subclass of idAI and binds its event handlers below. / [RU] Макрос регистрации класса: объявляет idAI_Vagary наследником idAI и привязывает обработчики событий ниже.
CLASS_DECLARATION( idAI, idAI_Vagary )
	// [EN] Binds ChooseObjectToThrow event to idAI_Vagary::Event_ChooseObjectToThrow. / [RU] Привязывает событие ChooseObjectToThrow к idAI_Vagary::Event_ChooseObjectToThrow.
	EVENT( AI_Vagary_ChooseObjectToThrow,	idAI_Vagary::Event_ChooseObjectToThrow )
	// [EN] Binds ThrowObjectAtEnemy event to idAI_Vagary::Event_ThrowObjectAtEnemy. / [RU] Привязывает событие ThrowObjectAtEnemy к idAI_Vagary::Event_ThrowObjectAtEnemy.
	EVENT( AI_Vagary_ThrowObjectAtEnemy,	idAI_Vagary::Event_ThrowObjectAtEnemy )
END_CLASS

/*
================
idAI_Vagary::Event_ChooseObjectToThrow
================
*/
/*
====================
idAI_Vagary::Event_ChooseObjectToThrow
[EN] Finds a moveable prop near the Vagary that can be thrown at the enemy:
     takes entities touching the check box, starts from a random index, ignores
     non-moveable/hidden/too-close/behind objects and tests predicted trajectory.
     Returns the first suitable entity (or NULL) to the AI script.
[RU] Находит moveable-предмет рядом с Vagary, который можно бросить во врага:
     берёт сущности в проверочном боксе, начинает со случайного индекса, отбрасывает
     не-moveable/скрытые/слишком близкие/сзади объекты и проверяет траекторию.
     Возвращает в AI-скрипт первую подходящую сущность (или NULL).
====================
*/
void idAI_Vagary::Event_ChooseObjectToThrow( const idVec3 &mins, const idVec3 &maxs, float speed, float minDist, float offset ) {
	// [EN] Current candidate entity from the spatial query. / [RU] Текущая сущность-кандидат из пространственного запроса.
	idEntity *	ent;
	// [EN] Array of entities found touching the search bounds (up to MAX_GENTITIES). / [RU] Массив сущностей, найденных в границах поиска (до MAX_GENTITIES).
	idEntity *	entityList[ MAX_GENTITIES ];
	// [EN] Number of entities written into entityList. / [RU] Число сущностей, записанных в entityList.
	int			numListedEntities;
	// [EN] Loop index and shuffled candidate index into entityList. / [RU] Индекс цикла и перемешанный индекс кандидата в entityList.
	int			i, index;
	// [EN] Distance from candidate object to enemy eye position; filters out too-close objects. / [RU] Расстояние от объекта-кандидата до глаз врага; отсекает слишком близкие.
	float		dist;
	// [EN] Predicted launch velocity output from PredictTrajectory; not used after check, but required by the API. / [RU] Выходная предсказанная скорость броска из PredictTrajectory; после проверки не используется, но нужна API.
	idVec3		vel;
	// [EN] Vertical offset added to the object's origin for the throw start point. / [RU] Вертикальное смещение к origin объекта для точки старта броска.
	idVec3		offsetVec( 0, 0, offset );
	// [EN] Pointer to the Vagary's current enemy entity (NULL if none). / [RU] Указатель на текущего врага Vagary (NULL, если нет).
	idEntity	*enemyEnt = enemy.GetEntity();

	if ( !enemyEnt ) {
		idThread::ReturnEntity( NULL );
	}

	// [EN] World-space position of the enemy's eyes used as the throw target. / [RU] Мировая позиция глаз врага — цель броска.
	idVec3 enemyEyePos = lastVisibleEnemyPos + lastVisibleEnemyEyeOffset;
	// [EN] Bounds of the Vagary itself (to reject objects behind it). / [RU] Границы самого Vagary (чтобы отсечь объекты сзади).
	const idBounds &myBounds = physicsObj.GetAbsBounds();
	// [EN] Local search box around the Vagary built from mins/maxs parameters. / [RU] Локальный проверочный бокс вокруг Vagary из параметров mins/maxs.
	idBounds checkBounds( mins, maxs );
	// [EN] Converts checkBounds from Vagary-local to world space by translating with its origin. / [RU] Переводит checkBounds из локальных координат Vagary в мировые переносом на его origin.
	checkBounds.TranslateSelf( physicsObj.GetOrigin() );
	// [EN] EntitiesTouchingBounds fills entityList with all entities intersecting the world-space search box. / [RU] EntitiesTouchingBounds заполняет entityList всеми сущностями, пересекающими мировой бокс поиска.
	numListedEntities = gameLocal.clip.EntitiesTouchingBounds( checkBounds, -1, entityList, MAX_GENTITIES );

	// [EN] Random starting index so identical props are chosen roughly evenly. / [RU] Случайный стартовый индекс, чтобы одинаковые предметы выбирались примерно равномерно.
	index = gameLocal.random.RandomInt( numListedEntities );
	// [EN] Walk cyclic through candidates starting at the random index. / [RU] Циклический обход кандидатов, начиная со случайного индекса.
	for ( i = 0; i < numListedEntities; i++, index++ ) {
		if ( index >= numListedEntities ) {
			index = 0;
		}
		ent = entityList[ index ];
	// [EN] Skip entities that are not movable props (e.g. static walls, characters). / [RU] Пропуск сущностей, не являющихся moveable-предметами (стены, персонажи).
		if ( !ent->IsType( idMoveable::Type ) ) {
			continue;
		}

	// [EN] Skip hidden objects (developer-hidden/invisible entities should not be thrown). / [RU] Пропуск скрытых объектов (невидимые/скрытые сущности нельзя бросать).
		if ( ent->fl.hidden ) {
			// don't throw hidden objects
			continue;
		}

	// [EN] Physics interface of the candidate object for origin, gravity and clipping data. / [RU] Физический интерфейс объекта-кандидата для origin, гравитации и обрезки.
		idPhysics *entPhys = ent->GetPhysics();
	// [EN] Current world origin of the candidate object. / [RU] Текущий мировой origin объекта-кандидата.
		const idVec3 &entOrg = entPhys->GetOrigin();
	// [EN] Distance from object origin to enemy eyes; objects closer than minDist are rejected. / [RU] Расстояние от origin объекта до глаз врага; ближе minDist отклоняется.
		dist = ( entOrg - enemyEyePos ).LengthFast();
		if ( dist < minDist ) {
			continue;
		}

	// [EN] Vagary bounds expanded by object radius for line-of-sight/behind check. / [RU] Границы Vagary, расширенные на радиус объекта для проверки «позади».
		idBounds expandedBounds = myBounds.Expand( entPhys->GetBounds().GetRadius() );
		if ( expandedBounds.LineIntersection( entOrg, enemyEyePos ) ) {
			// ignore objects that are behind us
			continue;
		}

	// [EN] PredictTrajectory checks whether the object thrown from its origin+offset at speed would hit the enemy eye; if yes, return it. / [RU] PredictTrajectory проверяет, попадёт ли объект из origin+offset со скоростью speed в глаза врага; если да — вернуть его.
		if ( PredictTrajectory( entPhys->GetOrigin() + offsetVec, enemyEyePos, speed, entPhys->GetGravity(),
			entPhys->GetClipModel(), entPhys->GetClipMask(), MAX_WORLD_SIZE, NULL, enemyEnt, ai_debugTrajectory.GetBool() ? 4000 : 0, vel ) ) {
			idThread::ReturnEntity( ent );
            return;
		}
	}

	// [EN] No suitable projectile found: return NULL to the AI script. / [RU] Подходящий снаряд не найден: вернуть NULL в AI-скрипт.
	idThread::ReturnEntity( NULL );
}

/*
================
idAI_Vagary::Event_ThrowObjectAtEnemy
================
*/
/*
====================
idAI_Vagary::Event_ThrowObjectAtEnemy
[EN] Launches the chosen object at the enemy: if an enemy exists, predicts the
     velocity toward its eyes; otherwise throws forward along the view axis.
     Sets the object's linear velocity and enables damage for moveable props
     (so a thrown chair/barrel hurts the player).
[RU] Запускает выбранный объект во врага: если враг есть, предсказывает скорость
     к его глазам; иначе бросает вперёд по оси взгляда. Задаёт линейную скорость
     объекта и включает урон для moveable-предметов (брошенный стул/бочка ранят игрока).
====================
*/
void idAI_Vagary::Event_ThrowObjectAtEnemy( idEntity *ent, float speed ) {
	// [EN] Launch velocity to assign to the thrown object. / [RU] Скорость броска, задаваемая объекту.
	idVec3		vel;
	// [EN] Pointer to the current enemy entity (NULL if none). / [RU] Указатель на текущего врага (NULL, если нет).
	idEntity	*enemyEnt;
	// [EN] Physics interface of the thrown object. / [RU] Физический интерфейс бросаемого объекта.
	idPhysics	*entPhys;

	// [EN] Get the object's physics component to set velocity and read origin/bounds. / [RU] Получить физику объекта для задания скорости и чтения origin/границ.
	entPhys	= ent->GetPhysics();
	// [EN] Get current enemy entity to aim the throw. / [RU] Получить текущего врага для прицеливания броска.
	enemyEnt = enemy.GetEntity();
	if ( !enemyEnt ) {
	// [EN] No enemy: throw straight forward along the Vagary's view axis at speed. / [RU] Врага нет: бросить прямо вперёд по оси взгляда Vagary со скоростью speed.
		vel = ( viewAxis[ 0 ] * physicsObj.GetGravityAxis() ) * speed;
	} else {
	// [EN] Enemy exists: predict direction to enemy eyes at chosen speed and scale velocity. / [RU] Враг есть: предсказать направление к глазам врага со скоростью speed и масштабировать скорость.
		PredictTrajectory( entPhys->GetOrigin(), lastVisibleEnemyPos + lastVisibleEnemyEyeOffset, speed, entPhys->GetGravity(),
			entPhys->GetClipModel(), entPhys->GetClipMask(), MAX_WORLD_SIZE, NULL, enemyEnt, ai_debugTrajectory.GetBool() ? 4000 : 0, vel );
	// [EN] PredictTrajectory returns normalized direction in vel; multiply by speed to get actual velocity. / [RU] PredictTrajectory возвращает нормированное направление в vel; умножаем на speed для реальной скорости.
		vel *= speed;
	}

	// [EN] Apply the computed velocity to the object so it flies as a thrown projectile. / [RU] Применить вычисленную скорость к объекту, чтобы он полетел как снаряд.
	entPhys->SetLinearVelocity( vel );

	// [EN] If the object is a moveable prop, enable damage so hitting the player hurts (2.5x modifier). / [RU] Если объект — moveable-предмет, включить урон, чтобы попадание ранило игрока (множитель 2.5).
	if ( ent->IsType( idMoveable::Type ) ) {
		idMoveable *ment = static_cast<idMoveable*>( ent );
		ment->EnableDamage( true, 2.5f );
	}
}
