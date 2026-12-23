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

	[EN] File overview: implementation of idPhysics_Monster — the kinematic
	movement controller used by idAI monsters. Movement is driven by an
	animation-provided delta (or by velocity) and resolved against the
	collision world via two helpers: SlideMove (slide along walls, up to 3
	planes) and StepMove (SlideMove plus climbing/descending steps up to
	maxStepHeight). Evaluate() also handles gravity, flying, a master entity
	(the monster rides on a moving object) and pushing by other bodies.
	Network state is packed into idBitMsgDelta snapshots at the bottom.

	[RU] Обзор файла: реализация idPhysics_Monster — кинематического
	контроллера движения для монстров idAI. Движение задаётся анимационной
	delta (или скоростью) и разрешается в мире коллизий двумя помощниками:
	SlideMove (скольжение вдоль стен, до 3 плоскостей) и StepMove (SlideMove
	плюс подъём/спуск по ступенькам до maxStepHeight). Evaluate() также
	обрабатывает гравитацию, полёт, сущность-мастера (монстр едет на движущемся
	объекте) и толчки от других тел. Сетевое состояние упаковывается в снимки
	idBitMsgDelta в конце файла.

===============================================================================
*/
#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

// [EN] Registers idPhysics_Monster as a subclass of idPhysics_Actor in the
//      Doom 3 class system (reflection/savegame type info).
// [RU] Регистрирует idPhysics_Monster как подкласс idPhysics_Actor в системе
//      классов Doom 3 (рефлексия/типовая информация для сохранений).
CLASS_DECLARATION( idPhysics_Actor, idPhysics_Monster )
END_CLASS

// [EN] OVERCLIP: safety factor (1.001) used when projecting movement/velocity
//      onto a collision plane. The tiny 0.1% overshoot pushes the vector
//      slightly away from the surface so the next trace does not immediately
//      hit the same plane again (the classic Quake "overclip" trick).
// [RU] OVERCLIP: коэффициент запаса (1.001), используемый при проецировании
//      перемещения/скорости на плоскость столкновения. Крошечный вылет на 0.1%
//      слегка отводит вектор от поверхности, чтобы следующая трассировка не
//      ударилась сразу в ту же плоскость (классический приём Quake «overclip»).
const float OVERCLIP = 1.001f;

/*
=====================
[EN] CheckGround: looks for walkable ground directly under the monster.
     - If gravity is zero (vec3_zero) there is no "down": onGround = false and
       the ground entity is cleared.
     - Otherwise it traces the clip model from state.origin a tiny step
       (CONTACT_EPSILON) along gravityNormal (normalized gravity direction).
       fraction == 1 means no hit -> airborne.
     - On a hit it remembers the hit entity in groundEntityPtr, then checks
       the slope: dot(normal, -gravityNormal) < minFloorCosine means the floor
       is too steep -> onGround = false (note: the original code leaves
       groundEntityPtr set in this case).
     - On walkable ground: onGround = true, the owning entity gets Collide()
       with the trace and current velocity, and a movable (non-world) floor
       entity receives an impulse of velocity / (invMass * 10).
[RU] CheckGround: ищет проходимую землю прямо под монстром.
     - Если гравитация нулевая (vec3_zero), «низа» нет: onGround = false,
       сущность под ногами очищается.
     - Иначе clip model трассируется из state.origin на крошечный шаг
       (CONTACT_EPSILON) вдоль gravityNormal (нормированное направление
       гравитации). fraction == 1 — попадания нет, монстр в воздухе.
     - При попадании сущность запоминается в groundEntityPtr, затем проверяется
       склон: dot(нормаль, -gravityNormal) < minFloorCosine — пол слишком крутой,
       onGround = false (внимание: в оригинале groundEntityPtr при этом остаётся
       заполненным).
     - На проходимой земле: onGround = true, владеющая сущность получает
       Collide() с результатом трассировки и текущей скоростью, а подвижная (не
       мировая) сущность-пол получает импульс velocity / (invMass * 10).
@param state [EN] Monster state to update (current in Evaluate); its onGround
             and the physics groundEntityPtr are written here.
             [RU] Состояние монстра для обновления (current в Evaluate); сюда
             пишутся onGround и физический groundEntityPtr.
=====================
*/
/*
=====================
idPhysics_Monster::CheckGround
=====================
*/
void idPhysics_Monster::CheckGround( monsterPState_t &state ) {
	// [EN] groundTrace: result of the short downward collision trace;
	//      down: end point of that trace (origin shifted slightly along gravity).
	// [RU] groundTrace: результат короткой трассировки вниз; down: конечная
	//      точка этой трассировки (origin, сдвинутый чуть вдоль гравитации).
	trace_t groundTrace;
	idVec3 down;

	if ( gravityNormal == vec3_zero ) {
		state.onGround = false;
		groundEntityPtr = NULL;
		return;
	}

	// [EN] CONTACT_EPSILON is a tiny distance constant (collision headers), so
	//      this probes just below the feet: gravityNormal points down, hence
	//      adding it moves the end point downward.
	// [RU] CONTACT_EPSILON — крошечная константа расстояния (заголовки коллизий),
	//      поэтому проба идёт чуть ниже ног: gravityNormal направлен вниз, и
	//      прибавление сдвигает конечную точку вниз.
	down = state.origin + gravityNormal * CONTACT_EPSILON;
	gameLocal.clip.Translation( groundTrace, state.origin, down, clipModel, clipModel->GetAxis(), clipMask, self );

	if ( groundTrace.fraction == 1.0f ) {
		state.onGround = false;
		groundEntityPtr = NULL;
		return;
	}

	// [EN] Remember which entity was hit. This happens before the slope test
	//      below, so groundEntityPtr is already set even if the floor is
	//      rejected as too steep (original behavior).
	// [RU] Запоминаем, в какую сущность попали. Это происходит до проверки
	//      склона ниже, поэтому groundEntityPtr уже заполнен, даже если пол
	//      забракован как слишком крутой (так в оригинале).
	groundEntityPtr = gameLocal.entities[ groundTrace.c.entityNum ];

	// [EN] Slope test: gravityNormal points down, so -gravityNormal is "up".
	//      The dot product of the hit surface normal with "up" is the cosine of
	//      the floor angle (1 = perfectly flat, 0 = vertical wall). If it is
	//      below minFloorCosine the surface is too steep to stand on.
	// [RU] Проверка склона: gravityNormal направлен вниз, значит -gravityNormal —
	//      это «верх». Скалярное произведение нормали поверхности с «верхом» —
	//      косинус угла пола (1 = идеально плоско, 0 = вертикальная стена). Если
	//      он меньше minFloorCosine, поверхность слишком крутая, чтобы на ней
	//      стоять.
	if ( ( groundTrace.c.normal * -gravityNormal ) < minFloorCosine ) {
		state.onGround = false;
		return;
	}

	state.onGround = true;

	// [EN] Original comment above, translated: notify the owning entity about
	//      the collision via idEntity::Collide (lets triggers/scripts/anim
	//      code react to touching the ground).
	// [RU] Перевод комментария выше: сообщить владеющей сущности о столкновении
	//      через idEntity::Collide (триггеры/скрипты/анимации могут реагировать
	//      на касание земли).
	// let the entity know about the collision
	self->Collide( groundTrace, state.velocity );

	// [EN] Original comment above, translated: apply an impact to a floor
	//      entity that is not the static world. impactInfo_t info receives the
	//      hit entity impact data; invMass == 0 means immovable, so only
	//      movable (dynamic) entities are pushed. The impulse passed is
	//      velocity / (invMass * 10); multiplied by invMass inside ApplyImpulse
	//      this changes the floor velocity by roughly velocity / 10.
	// [RU] Перевод комментария выше: применить удар к сущности-полу, которая не
	//      является статичным миром. impactInfo_t info получает данные удара
	//      сущности; invMass == 0 означает несдвигаемость, поэтому толкаются
	//      только подвижные (динамические) сущности. Передаваемый импульс равен
	//      velocity / (invMass * 10); после умножения на invMass внутри
	//      ApplyImpulse скорость пола меняется примерно на velocity / 10.
	// apply impact to a non world floor entity
	if ( groundTrace.c.entityNum != ENTITYNUM_WORLD && groundEntityPtr.GetEntity() ) {
		impactInfo_t info;
		groundEntityPtr.GetEntity()->GetImpactInfo( self, groundTrace.c.id, groundTrace.c.point, &info );
		if ( info.invMass != 0.0f ) {
			groundEntityPtr.GetEntity()->ApplyImpulse( self, 0, groundTrace.c.point, state.velocity  / ( info.invMass * 10.0f ) );
		}
	}
}

/*
=====================
[EN] SlideMove: moves "start" by "delta" with wall sliding. Up to three
     traces are performed (the classic three-plane limit). On each hit the
     remaining move vector and the velocity are projected onto the hit plane
     (with OVERCLIP so the next trace starts just off the surface).
     - No hit on the first trace -> MM_OK.
     - No hit after at least one slide -> MM_SLIDING.
     - Still hitting after 3 traces -> MM_BLOCKED (corner / dead end).
     blockingEntity is set to the last entity hit (unless entityNum is NONE).
     Note: velocity is clipped even if the caller discards the move (callers
     keep it only on success).
[RU] SlideMove: двигает start на delta со скольжением вдоль стен. Выполняется
     до трёх трассировок (классический предел в три плоскости). При каждом
     попадании оставшийся вектор перемещения и скорость проецируются на
     плоскость удара (с OVERCLIP, чтобы следующая трассировка началась чуть
     в стороне от поверхности).
     - Нет попадания на первой трассировке -> MM_OK.
     - Нет попадания после хотя бы одного скольжения -> MM_SLIDING.
     - Попадание продолжается после 3 трассировок -> MM_BLOCKED (угол/тупик).
     blockingEntity получает последнюю задетую сущность (если entityNum не NONE).
     Примечание: скорость подрезается даже если вызывающий отбросит перемещение
     (оставляют её только при успехе).
@param start [EN] In/out position: updated to the final trace endpos.
             [RU] Входная/выходная позиция: обновляется до конечного endpos.
@param velocity [EN] In/out velocity (units/sec); clipped along hit planes.
                [RU] Входная/выходная скорость (юниты/с); подрезается по плоскостям удара.
@param delta [EN] Desired displacement for this move, world units.
             [RU] Желаемое смещение на это движение, мировые юниты.
@return [EN] MM_OK, MM_SLIDING or MM_BLOCKED.
        [RU] MM_OK, MM_SLIDING или MM_BLOCKED.
=====================
*/
/*
=====================
idPhysics_Monster::SlideMove
=====================
*/
monsterMoveResult_t idPhysics_Monster::SlideMove( idVec3 &start, idVec3 &velocity, const idVec3 &delta ) {
	// [EN] i: slide iteration counter (at most 3 planes); tr: trace result of
	//      the current sweep; move: remaining displacement, projected onto each
	//      hit plane after a collision.
	// [RU] i: счётчик итераций скольжения (максимум 3 плоскости); tr: результат
	//      текущей трассировки; move: оставшееся перемещение, проецируемое на
	//      каждую плоскость удара после столкновения.
	int i;
	trace_t tr;
	idVec3 move;

	blockingEntity = NULL;
	move = delta;
	// [EN] Three attempts: each hit consumes one plane. If the sweep hits
	//      nothing, the move is finished (MM_SLIDING if it already slid at
	//      least once, otherwise MM_OK). If all three attempts hit something,
	//      the loop exits and the move is reported as MM_BLOCKED.
	// [RU] Три попытки: каждое попадание расходует одну плоскость. Если
	//      трассировка ни во что не попала, движение завершено (MM_SLIDING,
	//      если уже было скольжение, иначе MM_OK). Если все три попытки во что-то
	//      попали, цикл завершается и движение считается MM_BLOCKED.
	for( i = 0; i < 3; i++ ) {
		gameLocal.clip.Translation( tr, start, start + move, clipModel, clipModel->GetAxis(), clipMask, self );

		start = tr.endpos;

		if ( tr.fraction == 1.0f ) {
			if ( i > 0 ) {
				return MM_SLIDING;
			}
			return MM_OK;
		}

		if ( tr.c.entityNum != ENTITYNUM_NONE ) {
			blockingEntity = gameLocal.entities[ tr.c.entityNum ];
		} 
		
	// [EN] Original comment above, translated: clip the remaining movement and
	//      the velocity against the hit plane. ProjectOntoPlane removes the
	//      component pointing into the surface; OVERCLIP leaves a tiny outward
	//      bias so the next trace does not immediately re-hit the same plane.
	// [RU] Перевод комментария выше: подрезать оставшееся перемещение и
	//      скорость по плоскости удара. ProjectOntoPlane убирает составляющую,
	//      направленную в поверхность; OVERCLIP оставляет крошечный вылет наружу,
	//      чтобы следующая трассировка не попала сразу в ту же плоскость.
		// clip the movement delta and velocity
		move.ProjectOntoPlane( tr.c.normal, OVERCLIP );
		velocity.ProjectOntoPlane( tr.c.normal, OVERCLIP );
	}

	return MM_BLOCKED;
}

/*
=====================
[EN] StepMove: moves the monster by delta, allowing it to climb stairs and
     stay on the ground when walking down slopes. Original banner comment:
     "move start into the delta direction, the velocity is clipped conform any
     collisions". Algorithm:
     1. Try a normal SlideMove (no step) -> noStepPos/noStepVel. If it fully
        succeeded (MM_OK): with gravity, trace downward up to maxStepHeight to
        stick to descending floors; if that hits, accept the lower position and
        report MM_STEPPED, otherwise MM_OK.
     2. If the no-step move was blocked by another actor, do the same downward
        probe and return MM_BLOCKED (lets monsters follow down stairs behind
        each other).
     3. If gravity is zero, just return the no-step result.
     4. Try lifting the monster up by maxStepHeight (trace from start to "up").
        If immediately blocked (fraction 0), keep the no-step result.
     5. From the raised position try SlideMove again. If that is blocked, keep
        the no-step result.
     6. Trace down from the stepped position by maxStepHeight ("step down
        again"). Compare squared distance from the original start: if the
        no-step result travelled as far or farther, or the floor found by the
        last downward trace is too steep (< minFloorCosine), revert to the
        no-step position and return MM_SLIDING.
     7. Otherwise accept the stepped position and velocity, return MM_STEPPED.
[RU] StepMove: двигает монстра на delta, позволяя взбираться по ступенькам и
     оставаться на земле при спуске по склонам. Оригинальный комментарий в
     шапке: «двигать start в направлении delta; скорость подрезается в
     соответствии со столкновениями». Алгоритм:
     1. Пробуем обычный SlideMove (без шага) -> noStepPos/noStepVel. Если он
        полностью успешен (MM_OK): при наличии гравитации трассируем вниз до
        maxStepHeight, чтобы прилипнуть к уходящему вниз полу; если попали —
        принимаем нижнюю позицию и возвращаем MM_STEPPED, иначе MM_OK.
     2. Если движение без шага заблокировал другой актёр, делаем ту же пробу
        вниз и возвращаем MM_BLOCKED (монстры могут спускаться по лестнице
        друг за другом).
     3. Если гравитация нулевая — просто возвращаем результат без шага.
     4. Пробуем поднять монстра на maxStepHeight (трассировка из start в up).
        Если сразу упёрлись (fraction 0) — оставляем результат без шага.
     5. Из поднятой позиции пробуем SlideMove снова. Если заблокирован —
        оставляем результат без шага.
     6. Трассируем вниз из поднятой позиции на maxStepHeight («шаг вниз»).
        Сравниваем квадраты расстояний от исходного start: если без шага
        прошли не меньше или пол, найденный последней трассировкой вниз, слишком
        крутой (< minFloorCosine), возвращаемся в позицию без шага и отдаём
        MM_SLIDING.
     7. Иначе принимаем позицию и скорость после шага, возвращаем MM_STEPPED.
@param start [EN] In/out position (world units).
             [RU] Входная/выходная позиция (мировые юниты).
@param velocity [EN] In/out velocity (units/sec).
                [RU] Входная/выходная скорость (юниты/с).
@param delta [EN] Desired displacement (world units).
             [RU] Желаемое смещение (мировые юниты).
@return [EN] MM_OK, MM_SLIDING, MM_BLOCKED or MM_STEPPED (MM_FALLING is never
             returned here).
        [RU] MM_OK, MM_SLIDING, MM_BLOCKED или MM_STEPPED (MM_FALLING здесь
             никогда не возвращается).
=====================
*/
/*
=====================
idPhysics_Monster::StepMove

  move start into the delta direction
  the velocity is clipped conform any collisions
=====================
*/
monsterMoveResult_t idPhysics_Monster::StepMove( idVec3 &start, idVec3 &velocity, const idVec3 &delta ) {
	// [EN] tr: temporary trace result; up/down: end points for step-up and
	//      step-down probes; noStepPos/noStepVel: position and velocity after a
	//      plain SlideMove; stepPos/stepVel: position and velocity after trying
	//      to step; result1/result2: move result codes of the no-step and
	//      stepped SlideMove calls; stepdist/nostepdist: squared distances from
	//      the original start, used to decide which path is longer (squared to
	//      avoid a square root).
	// [RU] tr: временный результат трассировки; up/down: конечные точки
	//      трассировок подъёма и спуска; noStepPos/noStepVel: позиция и скорость
	//      после обычного SlideMove; stepPos/stepVel: позиция и скорость после
	//      попытки шага; result1/result2: коды результата SlideMove без шага и
	//      с шагом; stepdist/nostepdist: квадраты расстояний от исходного start,
	//      по ним выбирается более длинный путь (квадраты — без извлечения корня).
	trace_t tr;
	idVec3 up, down, noStepPos, noStepVel, stepPos, stepVel;
	monsterMoveResult_t result1, result2;
	float	stepdist;
	float	nostepdist;

	// [EN] Nothing to move -> nothing to step, success without movement.
	// [RU] Двигаться некуда -> шагать не нужно, успех без перемещения.
	if ( delta == vec3_origin ) {
		return MM_OK;
	}

	// [EN] Original comment above, translated: first try to move normally,
	//      without lifting the monster at all (noStepPos/noStepVel are copies so
	//      that the original start/velocity remain available for comparison).
	// [RU] Перевод комментария выше: сначала пробуем обычное движение, вообще не
	//      поднимая монстра (noStepPos/noStepVel — копии, чтобы исходные
	//      start/velocity остались доступны для сравнения).
	// try to move without stepping up
	noStepPos = start;
	noStepVel = velocity;
	result1 = SlideMove( noStepPos, noStepVel, delta );
	// [EN] The path is unobstructed. With gravity, probe downward by
	//      maxStepHeight to snap onto a lower floor: if something is hit
	//      (fraction < 1) the monster steps down onto it and returns
	//      MM_STEPPED, otherwise it stays in the air at the same height with
	//      MM_OK. With zero gravity the no-step result is accepted immediately.
	// [RU] Путь свободен. При гравитации пробуем вниз на maxStepHeight, чтобы
	//      «прилипнуть» к более низкому полу: если что-то попалось
	//      (fraction < 1), монстр шагает вниз на это место и возвращает
	//      MM_STEPPED, иначе остаётся на той же высоте в воздухе с MM_OK. При
	//      нулевой гравитации результат без шага принимается сразу.
	if ( result1 == MM_OK ) {
		velocity = noStepVel;
		if ( gravityNormal == vec3_zero ) {
			start = noStepPos;
			return MM_OK;
		}

	// [EN] Original comment above, translated: try to step down so the monster
	//      walks down slopes and stairs at a normal rate instead of flying off
	//      the edge; "down" is a point maxStepHeight below noStepPos along
	//      gravity.
	// [RU] Перевод комментария выше: попробовать шагнуть вниз, чтобы монстр
	//      спускался по склонам и лестницам с нормальной скоростью, а не слетал
	//      с края; "down" — точка на maxStepHeight ниже noStepPos вдоль
	//      гравитации.
		// try to step down so that we walk down slopes and stairs at a normal rate
		down = noStepPos + gravityNormal * maxStepHeight;
		gameLocal.clip.Translation( tr, noStepPos, down, clipModel, clipModel->GetAxis(), clipMask, self );
		if ( tr.fraction < 1.0f ) {
			start = tr.endpos;
			return MM_STEPPED;
		} else {
			start = noStepPos;
			return MM_OK;
		}
	}

	// [EN] Walking into another actor (idActor is the base class of the player,
	//      monsters and AI actors). Instead of trying to climb over it, probe
	//      downward from noStepPos so the monster can follow another actor down
	//      stairs. Note: start is always set to tr.endpos and MM_BLOCKED is
	//      returned even if the downward trace hits nothing (original behavior).
	// [RU] Идём в другого актёра (idActor — базовый класс игрока, монстров и
	//      AI-актёров). Вместо попытки залезть на него пробуем вниз из noStepPos,
	//      чтобы монстр мог идти за другим актёром по лестнице. Примечание: start
	//      всегда ставится в tr.endpos и возвращается MM_BLOCKED, даже если
	//      трассировка вниз ничего не задела (так в оригинале).
	if ( blockingEntity && blockingEntity->IsType( idActor::Type ) ) {
	// [EN] Original comment above, translated: try to step down in case we are
	//      walking into an actor while descending steps.
	// [RU] Перевод комментария выше: попробовать шагнуть вниз на случай, если мы
	//      идём в другого актёра, спускаясь по ступенькам.
		// try to step down in case walking into an actor while going down steps
		down = noStepPos + gravityNormal * maxStepHeight;
		gameLocal.clip.Translation( tr, noStepPos, down, clipModel, clipModel->GetAxis(), clipMask, self );
		start = tr.endpos;
		velocity = noStepVel;
		return MM_BLOCKED;
	}

	// [EN] No gravity means there is no "up" direction to step toward, so the
	//      no-step result is final.
	// [RU] Без гравитации нет направления «вверх», куда шагать, поэтому результат
	//      без шага окончателен.
	if ( gravityNormal == vec3_zero ) {
		return result1;
	}

	// [EN] Original comment above, translated: try to step up. gravityNormal
	//      points down, so start - gravityNormal * maxStepHeight is the probe
	//      point maxStepHeight above the monster. If the trace is blocked right
	//      away (fraction == 0) the monster cannot rise and keeps the no-step
	//      result.
	// [RU] Перевод комментария выше: попробовать шагнуть вверх. gravityNormal
	//      направлен вниз, поэтому start - gravityNormal * maxStepHeight — точка
	//      на maxStepHeight выше монстра. Если трассировка сразу заблокирована
	//      (fraction == 0), подняться нельзя и остаётся результат без шага.
	// try to step up
	up = start - gravityNormal * maxStepHeight;
	gameLocal.clip.Translation( tr, start, up, clipModel, clipModel->GetAxis(), clipMask, self );
	if ( tr.fraction == 0.0f ) {
		start = noStepPos;
		velocity = noStepVel;
		return result1;
	}

	// [EN] Original comment above, translated: try to move at the stepped-up
	//      position (same delta, starting from the raised tr.endpos). If this
	//      SlideMove is blocked, the step is abandoned and the no-step result is
	//      returned.
	// [RU] Перевод комментария выше: попробовать сдвинуться из поднятой позиции
	//      (та же delta, старт из поднятого tr.endpos). Если этот SlideMove
	//      заблокирован, шаг отменяется и возвращается результат без шага.
	// try to move at the stepped up position
	stepPos = tr.endpos;
	stepVel = velocity;
	result2 = SlideMove( stepPos, stepVel, delta );
	if ( result2 == MM_BLOCKED ) {
		start = noStepPos;
		velocity = noStepVel;
		return result1;
	}

	// [EN] Original comment above, translated: step down again — trace downward
	//      from the stepped position by maxStepHeight to find the floor the
	//      monster would land on; tr.endpos becomes the candidate stepPos.
	// [RU] Перевод комментария выше: снова шагнуть вниз — трассировка вниз из
	//      поднятой позиции на maxStepHeight, чтобы найти пол, на который монстр
	//      встанет; tr.endpos становится кандидатом stepPos.
	// step down again
	down = stepPos + gravityNormal * maxStepHeight;
	gameLocal.clip.Translation( tr, stepPos, down, clipModel, clipModel->GetAxis(), clipMask, self );
	stepPos = tr.endpos;

	// [EN] Original comment above (with its original typo "steap"), translated:
	//      if the move is farther without stepping up, or the slope is too
	//      steep, do not step up. LengthSqr() is compared instead of lengths to
	//      avoid a square root. Note: this path returns MM_SLIDING even if
	//      result1 was MM_BLOCKED, and the normal tr.c.normal comes from the
	//      last downward trace above.
	// [RU] Перевод комментария выше (с оригинальной опечаткой "steap"): если без
	//      шага проходим дальше или склон слишком крутой — не шагаем вверх.
	//      Сравниваются LengthSqr(), а не длины, чтобы избежать квадратного
	//      корня. Примечание: эта ветка возвращает MM_SLIDING, даже если result1
	//      был MM_BLOCKED, а нормаль tr.c.normal взята из последней трассировки
	//      вниз выше.
	// if the move is further without stepping up, or the slope is too steap, don't step up
	nostepdist = ( noStepPos - start ).LengthSqr();
	stepdist = ( stepPos - start ).LengthSqr();
	if ( ( nostepdist >= stepdist ) || ( ( tr.c.normal * -gravityNormal ) < minFloorCosine ) ) {
		start = noStepPos;
		velocity = noStepVel;
		return MM_SLIDING;
	}

	start = stepPos;
	velocity = stepVel;

	return MM_STEPPED;
}

/*
================
[EN] Activate: wakes the monster (atRest = -1) and requests the entity
     physics thinking (TH_PHYSICS) so idEntity keeps calling Evaluate.
[RU] Activate: будит монстра (atRest = -1) и запрашивает физический поток
     сущности (TH_PHYSICS), чтобы idEntity продолжал вызывать Evaluate.
================
*/
/*
================
idPhysics_Monster::Activate
================
*/
void idPhysics_Monster::Activate( void ) {
	current.atRest = -1;
	self->BecomeActive( TH_PHYSICS );
}

/*
================
[EN] Rest: puts the monster to rest. Stores the current game time (ms) in
     atRest so IsAtRest() becomes true, zeroes the velocity and tells the
     entity it no longer needs physics thinking (TH_PHYSICS).
[RU] Rest: усыпляет монстра. Запоминает текущее игровое время (мс) в atRest,
     так что IsAtRest() становится true, обнуляет скорость и сообщает сущности,
     что физический поток (TH_PHYSICS) больше не нужен.
================
*/
/*
================
idPhysics_Monster::Rest
================
*/
void idPhysics_Monster::Rest( void ) {
	current.atRest = gameLocal.time;
	current.velocity.Zero();
	self->BecomeInactive( TH_PHYSICS );
}

/*
================
[EN] PutToRest: idPhysics interface entry point that just calls Rest().
[RU] PutToRest: точка входа интерфейса idPhysics, просто вызывает Rest().
================
*/
/*
================
idPhysics_Monster::PutToRest
================
*/
void idPhysics_Monster::PutToRest( void ) {
	Rest();
}

/*
================
[EN] idPhysics_Monster: constructor. Clears current (memset to 0), sets
     atRest = -1 (active), copies current into saved, zeroes delta and sets
     defaults: maxStepHeight = 18 (world units), minFloorCosine = 0.7 (about 45
     degrees), moveResult = MM_OK, forceDeltaMove/fly/useVelocityMove/noImpact
     = false, blockingEntity = NULL.
[RU] idPhysics_Monster: конструктор. Очищает current (memset в 0), ставит
     atRest = -1 (активен), копирует current в saved, обнуляет delta и задаёт
     значения по умолчанию: maxStepHeight = 18 (мировые юниты),
     minFloorCosine = 0.7 (около 45 градусов), moveResult = MM_OK,
     forceDeltaMove/fly/useVelocityMove/noImpact = false,
     blockingEntity = NULL.
================
*/
/*
================
idPhysics_Monster::idPhysics_Monster
================
*/
idPhysics_Monster::idPhysics_Monster( void ) {

	memset( &current, 0, sizeof( current ) );
	current.atRest = -1;
	saved = current;
	
	delta.Zero();
	maxStepHeight = 18.0f;
	minFloorCosine = 0.7f;
	moveResult = MM_OK;
	forceDeltaMove = false;
	fly = false;
	useVelocityMove = false;
	noImpact = false;
	blockingEntity = NULL;
}

/*
================
[EN] idPhysics_Monster_SavePState: file-local helper that writes one
     monsterPState_t snapshot to a savegame field by field in a fixed order
     (origin, velocity, localOrigin, pushVelocity, onGround, atRest).
[RU] idPhysics_Monster_SavePState: локальный помощник, записывающий один снимок
     monsterPState_t в сохранение по полям в фиксированном порядке (origin,
     velocity, localOrigin, pushVelocity, onGround, atRest).
@param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
@param state [EN] State snapshot to write. [RU] Записываемый снимок состояния.
================
*/
/*
================
idPhysics_Monster_SavePState
================
*/
void idPhysics_Monster_SavePState( idSaveGame *savefile, const monsterPState_t &state ) {
	savefile->WriteVec3( state.origin );
	savefile->WriteVec3( state.velocity );
	savefile->WriteVec3( state.localOrigin );
	savefile->WriteVec3( state.pushVelocity );
	savefile->WriteBool( state.onGround );
	savefile->WriteInt( state.atRest );
}

/*
================
[EN] idPhysics_Monster_RestorePState: file-local helper that reads one
     monsterPState_t snapshot from a savegame in the same order used by
     idPhysics_Monster_SavePState.
[RU] idPhysics_Monster_RestorePState: локальный помощник, читающий один снимок
     monsterPState_t из сохранения в том же порядке, что и
     idPhysics_Monster_SavePState.
@param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
@param state [EN] State snapshot to fill. [RU] Заполняемый снимок состояния.
================
*/
/*
================
idPhysics_Monster_RestorePState
================
*/
void idPhysics_Monster_RestorePState( idRestoreGame *savefile, monsterPState_t &state ) {
	savefile->ReadVec3( state.origin );
	savefile->ReadVec3( state.velocity );
	savefile->ReadVec3( state.localOrigin );
	savefile->ReadVec3( state.pushVelocity );
	savefile->ReadBool( state.onGround );
	savefile->ReadInt( state.atRest );
}

/*
================
[EN] Save: serializes the whole monster physics state into a savegame: both
     state snapshots (current and saved), tuning properties (maxStepHeight,
     minFloorCosine, delta), mode flags (forceDeltaMove, fly, useVelocityMove,
     noImpact) and last move info (moveResult cast to int, blockingEntity).
[RU] Save: сериализует всё состояние физики монстра в сохранение: оба снимка
     (current и saved), параметры настройки (maxStepHeight, minFloorCosine,
     delta), флаги режимов (forceDeltaMove, fly, useVelocityMove, noImpact) и
     информацию последнего движения (moveResult с приведением к int,
     blockingEntity).
@param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
================
*/
/*
================
idPhysics_Monster::Save
================
*/
void idPhysics_Monster::Save( idSaveGame *savefile ) const {

	idPhysics_Monster_SavePState( savefile, current );
	idPhysics_Monster_SavePState( savefile, saved );

	savefile->WriteFloat( maxStepHeight );
	savefile->WriteFloat( minFloorCosine );
	savefile->WriteVec3( delta );

	savefile->WriteBool( forceDeltaMove );
	savefile->WriteBool( fly );
	savefile->WriteBool( useVelocityMove );
	savefile->WriteBool( noImpact );
	
	savefile->WriteInt( (int)moveResult );
	savefile->WriteObject( blockingEntity );
}

/*
================
[EN] Restore: reads everything written by Save() back from a savegame, in the
     same order. Original code does not call the base-class Save/Restore here;
     only the fields shown are written and read. moveResult is read through an
     int reference cast and blockingEntity through an idClass* reference cast.
[RU] Restore: читает из сохранения всё, что записал Save(), в том же порядке.
     Оригинальный код не вызывает здесь Save/Restore базового класса;
     записываются и читаются только перечисленные поля. moveResult читается
     через приведение ссылки к int, а blockingEntity — к idClass*.
@param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
================
*/
/*
================
idPhysics_Monster::Restore
================
*/
void idPhysics_Monster::Restore( idRestoreGame *savefile ) {

	idPhysics_Monster_RestorePState( savefile, current );
	idPhysics_Monster_RestorePState( savefile, saved );

	savefile->ReadFloat( maxStepHeight );
	savefile->ReadFloat( minFloorCosine );
	savefile->ReadVec3( delta );

	savefile->ReadBool( forceDeltaMove );
	savefile->ReadBool( fly );
	savefile->ReadBool( useVelocityMove );
	savefile->ReadBool( noImpact );

	savefile->ReadInt( (int &)moveResult );
	savefile->ReadObject( reinterpret_cast<idClass *&>( blockingEntity ) );
}

/*
================
[EN] SetDelta: stores the desired displacement for the next Evaluate (world
     units) and, if it is non-zero, wakes the monster via Activate().
[RU] SetDelta: сохраняет желаемое смещение для следующего Evaluate (мировые
     юниты) и, если оно ненулевое, будит монстра через Activate().
@param d [EN] Desired displacement vector. [RU] Желаемый вектор смещения.
================
*/
/*
================
idPhysics_Monster::SetDelta
================
*/
void idPhysics_Monster::SetDelta( const idVec3 &d ) {
	delta = d;
	if ( delta != vec3_origin ) {
		Activate();
	}
}

/*
================
[EN] SetMaxStepHeight: sets the maximum step height in world units (default
     18). Used by StepMove both for climbing and for downward probing.
[RU] SetMaxStepHeight: задаёт максимальную высоту ступеньки в мировых юнитах
     (по умолчанию 18). Используется StepMove и для подъёма, и для пробы вниз.
@param newMaxStepHeight [EN] New step height in world units.
                        [RU] Новая высота ступеньки в мировых юнитах.
================
*/
/*
================
idPhysics_Monster::SetMaxStepHeight
================
*/
void idPhysics_Monster::SetMaxStepHeight( const float newMaxStepHeight ) {
	maxStepHeight = newMaxStepHeight;
}

/*
================
[EN] GetMaxStepHeight: returns the current maximum step height in world units.
[RU] GetMaxStepHeight: возвращает текущую максимальную высоту ступеньки в
     мировых юнитах.
@return [EN] Step height in world units. [RU] Высота ступеньки в мировых юнитах.
================
*/
/*
================
idPhysics_Monster::GetMaxStepHeight
================
*/
float idPhysics_Monster::GetMaxStepHeight( void ) const {
	return maxStepHeight;
}

/*
================
[EN] OnGround: returns current.onGround, i.e. whether the last ground check
     found a walkable floor.
[RU] OnGround: возвращает current.onGround — нашла ли последняя проверка земли
     проходимый пол.
@return [EN] True if standing on the ground. [RU] True, если монстр стоит на земле.
================
*/
/*
================
idPhysics_Monster::OnGround
================
*/
bool idPhysics_Monster::OnGround( void ) const {
	return current.onGround;
}

/*
================
[EN] GetSlideMoveEntity: returns blockingEntity — the last entity hit while
     sliding/stepping in the last move, or NULL. This is a raw pointer, not a
     safe idEntityPtr, and it is cleared at the start of each Evaluate.
[RU] GetSlideMoveEntity: возвращает blockingEntity — последнюю сущность,
     задетую при скольжении/шаге в последнем движении, или NULL. Это «сырой»
     указатель, а не безопасный idEntityPtr; он очищается в начале каждого
     Evaluate.
@return [EN] Blocking entity pointer or NULL. [RU] Указатель на блокирующую сущность или NULL.
================
*/
/*
================
idPhysics_Monster::GetSlideMoveEntity
================
*/
idEntity *idPhysics_Monster::GetSlideMoveEntity( void ) const {
	return blockingEntity;
}

/*
================
[EN] GetMoveResult: returns moveResult — the outcome of the last movement
     attempt (see monsterMoveResult_t).
[RU] GetMoveResult: возвращает moveResult — результат последней попытки
     движения (см. monsterMoveResult_t).
@return [EN] Last movement result. [RU] Результат последнего движения.
================
*/
/*
================
idPhysics_Monster::GetMoveResult
================
*/
monsterMoveResult_t idPhysics_Monster::GetMoveResult( void ) const {
	return moveResult;
}

/*
================
[EN] ForceDeltaMove: sets the forceDeltaMove flag so Evaluate keeps using the
     walking/StepMove branch (animation delta) even when the monster is not on
     the ground or is moving upward.
[RU] ForceDeltaMove: устанавливает флаг forceDeltaMove, чтобы Evaluate продолжал
     использовать ветку ходьбы/StepMove (анимационную delta), даже когда монстр
     не на земле или движется вверх.
@param force [EN] True to force delta movement, false for normal behavior.
             [RU] True — форсировать движение по delta, false — обычное поведение.
================
*/
/*
================
idPhysics_Monster::ForceDeltaMove
================
*/
void idPhysics_Monster::ForceDeltaMove( bool force ) {
	forceDeltaMove = force;
}

/*
================
[EN] UseFlyMove: sets the fly flag. A flying monster ignores gravity and
     never uses StepMove; movement is applied with SlideMove from velocity.
[RU] UseFlyMove: устанавливает флаг fly. Летающий монстр игнорирует гравитацию
     и не использует StepMove; движение применяется через SlideMove из скорости.
@param force [EN] True to enable flying, false to use normal gravity.
             [RU] True — включить полёт, false — обычная гравитация.
================
*/
/*
================
idPhysics_Monster::UseFlyMove
================
*/
void idPhysics_Monster::UseFlyMove( bool force ) {
	fly = force;
}

/*
================
[EN] UseVelocityMove: sets the useVelocityMove flag. When true, the walking
     branch converts velocity into displacement (velocity * timeStep) instead
     of deriving velocity from delta (delta / timeStep).
[RU] UseVelocityMove: устанавливает флаг useVelocityMove. Когда true, ветка
     ходьбы превращает скорость в перемещение (velocity * timeStep), а не
     вычисляет скорость из delta (delta / timeStep).
@param force [EN] True to move by velocity, false to move by delta.
             [RU] True — двигаться по скорости, false — по delta.
================
*/
/*
================
idPhysics_Monster::UseVelocityMove
================
*/
void idPhysics_Monster::UseVelocityMove( bool force ) {
	useVelocityMove = force;
}

/*
================
[EN] EnableImpact: clears noImpact, so ApplyImpulse() from collisions and
     explosions affects the monster velocity again.
[RU] EnableImpact: сбрасывает noImpact, так что ApplyImpulse() от столкновений
     и взрывов снова влияет на скорость монстра.
================
*/
/*
================
idPhysics_Monster::EnableImpact
================
*/
void idPhysics_Monster::EnableImpact( void ) {
	noImpact = false;
}

/*
================
[EN] DisableImpact: sets noImpact, so ApplyImpulse() calls are ignored and the
     monster keeps its animation-driven velocity.
[RU] DisableImpact: включает noImpact, так что вызовы ApplyImpulse()
     игнорируются, а монстр сохраняет скорость, заданную анимацией.
================
*/
/*
================
idPhysics_Monster::DisableImpact
================
*/
void idPhysics_Monster::DisableImpact( void ) {
	noImpact = true;
}

/*
================
[EN] Evaluate: performs one physics step of timeStepMSec milliseconds, ending
     at game time endTimeMSec. Order:
     1. Convert the step to seconds (timeStep).
     2. Reset moveResult/blockingEntity, remember oldOrigin.
     3. If bound to a master entity, snap origin to the master (see below)
        and return true early.
     4. If at rest (atRest >= 0), do nothing and return false.
     5. Wake contact entities, remove the pusher velocity, unlink the clip
        model, check the ground.
     6. Airborne/flying branch or walking/stepping branch (see inline notes).
     7. Relink the clip model, refresh contacts, restore pusher velocity,
        warn and rest if outside the world, return whether origin changed.
[RU] Evaluate: выполняет один физический шаг длительностью timeStepMSec
     миллисекунд, заканчиваясь на игровом времени endTimeMSec. Порядок:
     1. Перевод шага в секунды (timeStep).
     2. Сброс moveResult/blockingEntity, запоминание oldOrigin.
     3. Если есть привязка к мастеру — позиция берётся у мастера (см. ниже) и
        сразу возвращается true.
     4. Если монстр в покое (atRest >= 0) — ничего не делать и вернуть false.
     5. Разбудить контактные сущности, убрать скорость толчка, отвязать
        clip model, проверить землю.
     6. Ветка полёта/падения или ветка ходьбы/шагов (см. пояснения по коду).
     7. Перепривязать clip model, обновить контакты, вернуть скорость толчка,
        предупредить и усыпить при выходе за мир, вернуть, изменилась ли позиция.
@param timeStepMSec [EN] Duration of this physics step in milliseconds.
                     [RU] Длительность этого физического шага в миллисекундах.
@param endTimeMSec [EN] Game time at the end of the step, milliseconds.
                    [RU] Игровое время на конец шага, миллисекунды.
@return [EN] True if bound to a master or the origin changed, false otherwise.
         [RU] True, если есть привязка к мастеру или позиция изменилась, иначе false.
================
*/
/*
================
idPhysics_Monster::Evaluate
================
*/
bool idPhysics_Monster::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] masterOrigin/masterAxis: world position and orientation of the master
	//      entity (used only when bound); oldOrigin: origin before this step
	//      (to compute movement and the return value); timeStep: frame duration
	//      in seconds; upspeed: velocity component against gravity (positive =
	//      moving up).
	// [RU] masterOrigin/masterAxis: мировая позиция и ориентация мастера
	//      (используются только при привязке); oldOrigin: позиция до этого шага
	//      (для вычисления перемещения и возвращаемого значения); timeStep:
	//      длительность кадра в секундах; upspeed: составляющая скорости против
	//      гравитации (положительная — движение вверх).
	idVec3 masterOrigin, oldOrigin;
	idMat3 masterAxis;
	float timeStep;

	// [EN] MS2SEC converts milliseconds to seconds (multiplies by 0.001), so
	//      velocities below are in world units per second.
	// [RU] MS2SEC переводит миллисекунды в секунды (умножение на 0.001), поэтому
	//      скорости ниже — в мировых юнитах в секунду.
	timeStep = MS2SEC( timeStepMSec );

	moveResult = MM_OK;
	blockingEntity = NULL;
	oldOrigin = current.origin;

	// [EN] Original comment above ("if bound to a master"), translated: if
	//      bound to a master, compute the world origin from the master position
	//      and the stored localOrigin rotated by masterAxis, relink the clip
	//      model, derive velocity from the origin change, and update the master
	//      yaw delta (old masterYaw is saved in masterDeltaYaw first, then new
	//      yaw minus old yaw is stored back). Original quirks: the clip model
	//      is relinked with clipModel->GetAxis() rather than clipModelAxis, and
	//      this branch always returns true even if the position did not change.
	// [RU] Перевод комментария выше («если привязан к мастеру»): при привязке к
	//      мастеру вычисляем мировую позицию из позиции мастера и localOrigin,
	//      повёрнутого на masterAxis, перепривязываем clip model, получаем
	//      скорость из изменения позиции и обновляем дельту yaw мастера (старый
	//      masterYaw сначала сохраняется в masterDeltaYaw, затем туда пишется
	//      новый yaw минус старый). Особенности оригинала: clip model
	//      перепривязывается с clipModel->GetAxis(), а не с clipModelAxis, и
	//      ветка всегда возвращает true, даже если позиция не изменилась.
	// if bound to a master
	if ( masterEntity ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + current.localOrigin * masterAxis;
		clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );
		current.velocity = ( current.origin - oldOrigin ) / timeStep;
		masterDeltaYaw = masterYaw;
		masterYaw = masterAxis[0].ToYaw();
		masterDeltaYaw = masterYaw - masterDeltaYaw;
		return true;
	}

	// [EN] Original comment above ("if the monster is at rest"), translated: a
	//      resting monster (atRest >= 0) does no physics work; return false to
	//      tell the entity it did not move.
	// [RU] Перевод комментария выше («если монстр в покое»): спящий монстр
	//      (atRest >= 0) не выполняет физику; возвращаем false, сообщая
	//      сущности, что движения не было.
	// if the monster is at rest
	if ( current.atRest >= 0 ) {
		return false;
	}

	// [EN] Activate all entities currently touching this monster (the contact
	//      list maintained by idPhysics_Base), so they wake up when the monster
	//      starts moving.
	// [RU] Разбудить все сущности, которые сейчас касаются монстра (список
	//      контактов ведётся в idPhysics_Base), чтобы они активировались, когда
	//      монстр начинает двигаться.
	ActivateContactEntities();

	// [EN] Original comment above ("move the monster velocity into the frame of
	//      a pusher"), translated: subtract pushVelocity so the physics step
	//      runs in the frame of a moving pusher (platform); at the end of
	//      Evaluate pushVelocity is added back and cleared (see below).
	// [RU] Перевод комментария выше («перевести скорость монстра в систему
	//      толкателя»): вычитаем pushVelocity, чтобы физический шаг выполнялся в
	//      системе движущегося толкателя (платформы); в конце Evaluate
	//      pushVelocity прибавляется обратно и обнуляется (см. ниже).
	// move the monster velocity into the frame of a pusher
	current.velocity -= current.pushVelocity;

	// [EN] Remove the clip model from the collision world while CheckGround and
	//      the movement traces run; it is relinked at the new position later.
	// [RU] Убираем clip model из мира коллизий на время CheckGround и
	//      трассировок движения; позже она привязывается на новой позиции.
	clipModel->Unlink();

	// [EN] Original comment above ("check if on the ground"), translated: run
	//      CheckGround on the live state to set current.onGround and the ground
	//      entity (may also call Collide and push a movable floor).
	// [RU] Перевод комментария выше («проверить, на земле ли монстр»): запускаем
	//      CheckGround для текущего состояния, чтобы выставить current.onGround и
	//      сущность под ногами (также может вызвать Collide и толкнуть подвижный
	//      пол).
	// check if on the ground
	idPhysics_Monster::CheckGround( current );

	// [EN] Original comment above ("if not on the ground or moving upwards"),
	//      translated. upspeed is computed first: gravityNormal points down, so
	//      -(velocity * gravityNormal) is positive when moving up; with zero
	//      gravity the Z component of velocity is used instead.
	// [RU] Перевод комментария выше («если не на земле или движется вверх»).
	//      Сначала вычисляется upspeed: gravityNormal направлен вниз, поэтому
	//      -(velocity * gravityNormal) положителен при движении вверх; при
	//      нулевой гравитации берётся Z-компонента скорости.
	// if not on the ground or moving upwards
	float upspeed;
	if ( gravityNormal != vec3_zero ) {
		upspeed = -( current.velocity * gravityNormal );
	} else {
		upspeed = current.velocity.z;
	}
	// [EN] Free-flight/free-fall branch. Entered when flying, or when delta
	//      movement is not forced and the monster is airborne or moving upward
	//      faster than 1 unit/s (the small 1.0 threshold avoids treating tiny
	//      vertical jitter as jumping). In this branch gravity is integrated and
	//      the move is a plain SlideMove without stair stepping.
	// [RU] Ветка свободного полёта/падения. Включается при полёте или когда
	//      движение по delta не форсировано, а монстр в воздухе или движется
	//      вверх быстрее 1 юнита/с (маленький порог 1.0 не даёт считать мелкое
	//      вертикальное дрожание прыжком). В этой ветке интегрируется гравитация,
	//      а движение — обычный SlideMove без ступенек.
	if ( fly || ( !forceDeltaMove && ( !current.onGround || upspeed > 1.0f ) ) ) {
	// [EN] Negative upspeed means moving downward along gravity -> falling;
	//      otherwise the monster rises or hovers (interpreted as flying, so it
	//      is explicitly marked as not on the ground) with result MM_OK.
	// [RU] Отрицательный upspeed — движение вниз по гравитации, падение; иначе
	//      монстр поднимается или висит (трактуется как полёт, поэтому явно
	//      снимается флаг земли) с результатом MM_OK.
		if ( upspeed < 0.0f ) {
			moveResult = MM_FALLING;
		}
		else {
			current.onGround = false;
			moveResult = MM_OK;
		}
	// [EN] Displacement for this step = velocity * duration. SlideMove handles
	//      the actual collision response and overwrites moveResult (so
	//      MM_FALLING set above survives only if delta is zero); delta is then
	//      zeroed so it does not leak into the walking branch on the next frame.
	// [RU] Перемещение за шаг = скорость * длительность. SlideMove обрабатывает
	//      столкновения и перезаписывает moveResult (поэтому MM_FALLING выше
	//      сохраняется, только если delta нулевая); затем delta обнуляется,
	//      чтобы не «протечь» в ветку ходьбы на следующем кадре.
		delta = current.velocity * timeStep;
		if ( delta != vec3_origin ) {
			moveResult = idPhysics_Monster::SlideMove( current.origin, current.velocity, delta );
            delta.Zero();
		}

	// [EN] Apply gravity to the velocity after moving (semi-implicit Euler:
	//      position first, then velocity). Flying monsters skip this.
	// [RU] Применяем гравитацию к скорости после перемещения (полунеявный
	//      Эйлер: сначала позиция, потом скорость). Летающие монстры это
	//      пропускают.
		if ( !fly ) {
			current.velocity += gravityVector * timeStep;
		}
	// [EN] Walking/stepping branch: the monster is on the ground (or forced to
	//      move by delta). Either delta drives velocity (animation-driven
	//      movement), or velocity drives delta (UseVelocityMove); then the
	//      vertical velocity component is removed, and the monster either rests
	//      (zero delta) or performs StepMove (stairs/slopes).
	// [RU] Ветка ходьбы/шагов: монстр на земле (или движение по delta
	//      форсировано). Либо delta задаёт скорость (движение из анимации), либо
	//      скорость задаёт delta (UseVelocityMove); затем убирается вертикальная
	//      составляющая скорости, и монстр либо отдыхает (нулевая delta), либо
	//      выполняет StepMove (ступеньки/склоны).
	} else {
	// [EN] UseVelocityMove mode: displacement = velocity * timeStep. Normal
	//      mode: velocity = delta / timeStep (delta from SetDelta is a
	//      per-frame displacement, not a speed).
	// [RU] Режим UseVelocityMove: перемещение = скорость * timeStep. Обычный
	//      режим: скорость = delta / timeStep (delta из SetDelta — это смещение
	//      за кадр, а не скорость).
		if ( useVelocityMove ) {
			delta = current.velocity * timeStep;
		} else {
			current.velocity = delta / timeStep;
		}

	// [EN] Project the velocity onto the plane perpendicular to gravity: v -=
	//      (v . g) * g, where g is the unit gravity normal. This removes any
	//      vertical component so walking velocity stays parallel to the floor
	//      (gravity direction may be arbitrary).
	// [RU] Проецируем скорость на плоскость, перпендикулярную гравитации:
	//      v -= (v . g) * g, где g — единичная нормаль гравитации. Это убирает
	//      вертикальную составляющую, чтобы скорость ходьбы была параллельна
	//      полу (направление гравитации может быть любым).
		current.velocity -= ( current.velocity * gravityNormal ) * gravityNormal;

	// [EN] No movement requested this frame -> go to rest (zero velocity,
	//      atRest = gameLocal.time, physics thinking off). Otherwise perform a
	//      step move and zero delta, so walking stops unless SetDelta is called
	//      again next frame.
	// [RU] Движения в этом кадре не запрошено -> уходим в покой (нулевая
	//      скорость, atRest = gameLocal.time, физический поток выключен). Иначе
	//      выполняем шаговое движение и обнуляем delta, чтобы ходьба
	//      остановилась, если SetDelta не вызван снова на следующем кадре.
		if ( delta == vec3_origin ) {
			Rest();
		} else {
	// [EN] Original comment above ("try moving into the desired direction"),
	//      translated: run StepMove with the current position, velocity and
	//      delta; the result code is stored in moveResult.
	// [RU] Перевод комментария выше («попытаться сдвинуться в желаемом
	//      направлении»): запускаем StepMove с текущими позицией, скоростью и
	//      delta; код результата сохраняется в moveResult.
			// try moving into the desired direction
			moveResult = idPhysics_Monster::StepMove( current.origin, current.velocity, delta );
			delta.Zero();
		}
	}

	// [EN] Put the clip model back into the collision world at the new origin.
	//      Original quirk: it links with clipModel->GetAxis(), not with the
	//      gravity-aligned clipModelAxis (same in the master branch above).
	// [RU] Возвращаем clip model в мир коллизий на новой позиции. Особенность
	//      оригинала: привязка идёт с clipModel->GetAxis(), а не с выровненной по
	//      гравитации clipModelAxis (как и в ветке мастера выше).
	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );

	// [EN] Original comment above ("get all the ground contacts"), translated:
	//      rebuild ground contacts and contact entities for the new position
	//      (EvaluateContacts from idPhysics_Actor).
	// [RU] Перевод комментария выше («получить все контакты с землёй»): заново
	//      собрать контакты земли и контактные сущности для новой позиции
	//      (EvaluateContacts из idPhysics_Actor).
	// get all the ground contacts
	EvaluateContacts();

	// [EN] Original comment above ("move the monster velocity back into the
	//      world frame"), translated: add pushVelocity back and clear it so a
	//      push is applied for exactly one step (the engine calls SetPushed
	//      again when a pusher moves the monster).
	// [RU] Перевод комментария выше («вернуть скорость монстра в мировую систему
	//      координат»): прибавляем pushVelocity обратно и обнуляем его, чтобы
	//      толчок действовал ровно один шаг (движок снова вызовет SetPushed,
	//      когда толкатель сдвинет монстра).
	// move the monster velocity back into the world frame
	current.velocity += current.pushVelocity;
	current.pushVelocity.Zero();

	// [EN] Safety check inherited from idPhysics_Base: if the whole clip model
	//      left the world bounds, log a warning with the entity name and origin
	//      and put the monster to rest (prevents further runaway movement).
	// [RU] Проверка из idPhysics_Base: если clip model целиком вышла за границы
	//      мира, пишем предупреждение с именем сущности и позицией и усыпляем
	//      монстра (чтобы он не улетал дальше).
	if ( IsOutsideWorld() ) {
		gameLocal.Warning( "clip model outside world bounds for entity '%s' at (%s)", self->name.c_str(), current.origin.ToString(0) );
		Rest();
	}

	// [EN] Report whether the origin changed during this step (idEntity uses it
	//      to decide whether the entity moved and needs to be relinked/updated).
	// [RU] Сообщаем, изменилась ли позиция за этот шаг (idEntity использует это,
	//      чтобы понять, сдвинулась ли сущность и нужно ли её обновлять).
	return ( current.origin != oldOrigin );
}

/*
================
[EN] UpdateTime: intentionally empty in the original code. Monsters have no
     extrapolated physics time; GetTime() always returns gameLocal.time.
[RU] UpdateTime: намеренно пустой метод в оригинале. У монстров нет
     экстраполированного физического времени; GetTime() всегда возвращает
     gameLocal.time.
@param endTimeMSec [EN] Current game time in ms; unused.
                    [RU] Текущее игровое время в мс; не используется.
================
*/
/*
================
idPhysics_Monster::UpdateTime
================
*/
void idPhysics_Monster::UpdateTime( int endTimeMSec ) {
}

/*
================
[EN] GetTime: returns the current game time in milliseconds.
[RU] GetTime: возвращает текущее игровое время в миллисекундах.
@return [EN] gameLocal.time in ms. [RU] gameLocal.time в мс.
================
*/
/*
================
idPhysics_Monster::GetTime
================
*/
int idPhysics_Monster::GetTime( void ) const {
	return gameLocal.time;
}

/*
================
[EN] GetImpactInfo: reports the monster as a point mass: inverse mass and
     current velocity; inverse inertia tensor and position offset are set to
     zero (the monster cannot be spun by collisions). "id" and "point" are
     ignored in the original code; existing values of *info are overwritten.
[RU] GetImpactInfo: описывает монстра как точечную массу: обратная масса и
     текущая скорость; тензор обратной инерции и смещение позиции обнуляются
     (монстра нельзя раскрутить столкновениями). Параметры id и point в
     оригинале игнорируются; прежние значения *info перезаписываются.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
@param point [EN] Contact point, ignored. [RU] Точка контакта, игнорируется.
@param info [EN] Output impact data, must be non-NULL.
             [RU] Выходные данные удара, должен быть не NULL.
================
*/
/*
================
idPhysics_Monster::GetImpactInfo
================
*/
void idPhysics_Monster::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	info->invMass = invMass;
	info->invInertiaTensor.Zero();
	info->position.Zero();
	info->velocity = current.velocity;
}

/*
================
[EN] ApplyImpulse: adds impulse / mass to current.velocity and wakes the
     monster. If noImpact is true (DisableImpact), the impulse is ignored.
     The point of application is ignored — no torque is produced.
[RU] ApplyImpulse: добавляет impulse / mass к current.velocity и будит
     монстра. Если noImpact == true (DisableImpact), импульс игнорируется.
     Точка приложения игнорируется — момент не создаётся.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
@param point [EN] Application point, ignored. [RU] Точка приложения, игнорируется.
@param impulse [EN] Impulse vector, mass * velocity change.
                [RU] Вектор импульса, масса * изменение скорости.
================
*/
/*
================
idPhysics_Monster::ApplyImpulse
================
*/
void idPhysics_Monster::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
	if ( noImpact ) {
		return;
	}
	current.velocity += impulse * invMass;
	Activate();
}

/*
================
[EN] IsAtRest: true when current.atRest >= 0 (the monster was put to rest).
[RU] IsAtRest: true, когда current.atRest >= 0 (монстр остановлен).
@return [EN] True if resting. [RU] True, если монстр в покое.
================
*/
/*
================
idPhysics_Monster::IsAtRest
================
*/
bool idPhysics_Monster::IsAtRest( void ) const {
	return current.atRest >= 0;
}

/*
================
[EN] GetRestStartTime: returns current.atRest — -1 while active, otherwise the
     game time in milliseconds when the monster came to rest.
[RU] GetRestStartTime: возвращает current.atRest — -1 пока активен, иначе
     игровое время в миллисекундах, когда монстр остановился.
@return [EN] Rest start time in ms, or -1. [RU] Время начала покоя в мс или -1.
================
*/
/*
================
idPhysics_Monster::GetRestStartTime
================
*/
int idPhysics_Monster::GetRestStartTime( void ) const {
	return current.atRest;
}

/*
================
[EN] SaveState: copies current into saved. Useful before a tentative physics
     evaluation or teleport; SetPushed compares origins against saved, and
     RestoreState rolls current back.
[RU] SaveState: копирует current в saved. Полезно перед пробным пересчётом
     физики или телепортацией; SetPushed сравнивает позиции с saved, а
     RestoreState откатывает current.
================
*/
/*
================
idPhysics_Monster::SaveState
================
*/
void idPhysics_Monster::SaveState( void ) {
	saved = current;
}

/*
================
[EN] RestoreState: restores current from saved, relinks the clip model at the
     restored origin (with clipModel->GetAxis()) and calls EvaluateContacts()
     to refresh the ground contacts.
[RU] RestoreState: восстанавливает current из saved, перепривязывает clip
     model в восстановленной позиции (с clipModel->GetAxis()) и вызывает
     EvaluateContacts() для обновления контактов земли.
================
*/
/*
================
idPhysics_Monster::RestoreState
================
*/
void idPhysics_Monster::RestoreState( void ) {
	current = saved;

	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );

	EvaluateContacts();
}

/*
================
[EN] SetOrigin (the original banner above incorrectly says
     "idPhysics_Player::SetOrigin"): moves the monster to newOrigin and wakes it.
     newOrigin is stored in localOrigin; if bound to a master it is converted
     to world space using the master transform (current.origin = masterOrigin +
     newOrigin * masterAxis), otherwise current.origin = newOrigin.
     Original quirk: the clip model is linked at newOrigin (the local input),
     not at the computed current.origin — with a master the clip model is
     therefore linked at the local position rather than the world position.
[RU] SetOrigin (оригинальная шапка выше ошибочно говорит
     "idPhysics_Player::SetOrigin"): перемещает монстра в newOrigin и будит его.
     newOrigin сохраняется в localOrigin; при привязке к мастеру переводится в
     мировые координаты через трансформ мастера (current.origin = masterOrigin +
     newOrigin * masterAxis), иначе current.origin = newOrigin.
     Особенность оригинала: clip model привязывается в newOrigin (локальном
     аргументе), а не в вычисленном current.origin — при наличии мастера
     clip model оказывается в локальной позиции, а не в мировой.
@param newOrigin [EN] New origin in world units (local to master if bound).
                 [RU] Новая позиция в мировых юнитах (локальная к мастеру при привязке).
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
================
*/
/*
================
idPhysics_Player::SetOrigin
================
*/
void idPhysics_Monster::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] masterOrigin/masterAxis: world transform of the master, filled only
	//      when the monster is bound to one.
	// [RU] masterOrigin/masterAxis: мировой трансформ мастера, заполняется
	//      только при привязке монстра к мастеру.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	current.localOrigin = newOrigin;
	if ( masterEntity ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + newOrigin * masterAxis;
	}
	else {
		current.origin = newOrigin;
	}
	// [EN] Original quirk: links the clip model at newOrigin (local space when
	//      bound to a master) instead of current.origin (world space).
	// [RU] Особенность оригинала: clip model привязывается в newOrigin
	//      (локальное пространство при привязке к мастеру), а не в
	//      current.origin (мировое пространство).
	clipModel->Link( gameLocal.clip, self, 0, newOrigin, clipModel->GetAxis() );
	Activate();
}

/*
================
[EN] SetAxis (the original banner above incorrectly says
     "idPhysics_Player::SetAxis"): relinks the clip model at its current origin
     with newAxis as orientation and wakes the monster. The monster state itself
     stores no axis; orientation lives entirely in the clip model.
[RU] SetAxis (оригинальная шапка выше ошибочно говорит
     "idPhysics_Player::SetAxis"): перепривязывает clip model в текущей позиции
     с ориентацией newAxis и будит монстра. Само состояние монстра ось не
     хранит; ориентация целиком живёт в clip model.
@param newAxis [EN] New 3x3 orientation matrix. [RU] Новая матрица ориентации 3x3.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
================
*/
/*
================
idPhysics_Player::SetAxis
================
*/
void idPhysics_Monster::SetAxis( const idMat3 &newAxis, int id ) {
	clipModel->Link( gameLocal.clip, self, 0, clipModel->GetOrigin(), newAxis );
	Activate();
}

/*
================
[EN] Translate: adds a world-space translation to both current.localOrigin and
     current.origin, relinks the clip model at the new origin with its current
     axis, and wakes the monster. Original behavior: when bound to a master the
     world vector is added to localOrigin directly (no master-space transform).
[RU] Translate: прибавляет мировой вектор к current.localOrigin и
     current.origin, перепривязывает clip model в новой позиции с текущей осью
     и будит монстра. Так в оригинале: при привязке к мастеру мировой вектор
     прибавляется прямо к localOrigin (без преобразования в систему мастера).
@param translation [EN] Displacement in world units. [RU] Смещение в мировых юнитах.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
================
*/
/*
================
idPhysics_Monster::Translate
================
*/
void idPhysics_Monster::Translate( const idVec3 &translation, int id ) {

	current.localOrigin += translation;
	current.origin += translation;
	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );
	Activate();
}

/*
================
[EN] Rotate: multiplies current.origin by the rotation (rotates the position
     around the rotation origin). If bound to a master, localOrigin is
     recomputed as (origin - masterOrigin) * masterAxis.Transpose(); otherwise
     localOrigin = origin. Relinks the clip model at the rotated origin with
     its axis multiplied by rotation.ToMat3() and wakes the monster. Velocity is
     not rotated.
[RU] Rotate: умножает current.origin на вращение (поворачивает позицию вокруг
     центра вращения). При привязке к мастеру localOrigin пересчитывается как
     (origin - masterOrigin) * masterAxis.Transpose(); иначе localOrigin =
     origin. Перепривязывает clip model в повёрнутой позиции с осью, умноженной
     на rotation.ToMat3(), и будит монстра. Скорость не поворачивается.
@param rotation [EN] Rotation to apply (axis, angle, origin).
                 [RU] Применяемый поворот (ось, угол, центр).
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
================
*/
/*
================
idPhysics_Monster::Rotate
================
*/
void idPhysics_Monster::Rotate( const idRotation &rotation, int id ) {
	// [EN] masterOrigin/masterAxis: world transform of the master, filled only
	//      when the monster is bound to one (used to recompute localOrigin).
	// [RU] masterOrigin/masterAxis: мировой трансформ мастера, заполняется
	//      только при привязке монстра к мастеру (для пересчёта localOrigin).
	idVec3 masterOrigin;
	idMat3 masterAxis;

	current.origin *= rotation;
	if ( masterEntity ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.localOrigin = ( current.origin - masterOrigin ) * masterAxis.Transpose();
	}
	else {
		current.localOrigin = current.origin;
	}
	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() * rotation.ToMat3() );
	Activate();
}

/*
================
[EN] SetLinearVelocity: directly sets current.velocity (world units/sec) and
     wakes the monster. Delta is not modified.
[RU] SetLinearVelocity: напрямую задаёт current.velocity (мировые юниты/с) и
     будит монстра. Delta не изменяется.
@param newLinearVelocity [EN] New velocity vector in units/sec.
                         [RU] Новый вектор скорости в юнитах/с.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
================
*/
/*
================
idPhysics_Monster::SetLinearVelocity
================
*/
void idPhysics_Monster::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
	current.velocity = newLinearVelocity;
	Activate();
}

/*
================
[EN] GetLinearVelocity: returns current.velocity in world units per second.
[RU] GetLinearVelocity: возвращает current.velocity в мировых юнитах в секунду.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
@return [EN] Const reference to the current velocity.
        [RU] Const-ссылка на текущую скорость.
================
*/
/*
================
idPhysics_Monster::GetLinearVelocity
================
*/
const idVec3 &idPhysics_Monster::GetLinearVelocity( int id ) const {
	return current.velocity;
}

/*
================
[EN] SetPushed: called by the engine when another object pushes the monster
     over deltaTime milliseconds. It adds the average displacement since
     SaveState() to pushVelocity: (current.origin - saved.origin) / (deltaTime
     * M_MS2SEC). M_MS2SEC converts ms to seconds, so the result is in
     world units per second.
[RU] SetPushed: вызывается движком, когда другой объект толкает монстра в
     течение deltaTime миллисекунд. Добавляет среднее смещение со времени
     SaveState() в pushVelocity: (current.origin - saved.origin) / (deltaTime
     * M_MS2SEC). M_MS2SEC переводит мс в секунды, поэтому результат — в
     мировых юнитах в секунду.
@param deltaTime [EN] Time elapsed since the saved state, milliseconds.
                 [RU] Время, прошедшее с сохранённого состояния, миллисекунды.
================
*/
/*
================
idPhysics_Monster::SetPushed
================
*/
void idPhysics_Monster::SetPushed( int deltaTime ) {
	// [EN] Original comment above ("velocity with which the monster is pushed"),
	//      translated: add this step's average push velocity (displacement over
	//      time in seconds) to the accumulated pushVelocity.
	// [RU] Перевод комментария выше («скорость, с которой толкают монстра»):
	//      прибавляем среднюю скорость толчка за этот шаг (смещение, делённое
	//      на время в секундах) к накопленной pushVelocity.
	// velocity with which the monster is pushed
	current.pushVelocity += ( current.origin - saved.origin ) / ( deltaTime * idMath::M_MS2SEC );
}

/*
================
[EN] GetPushedLinearVelocity: returns current.pushVelocity in units/sec — the
     velocity contributed by pushers during the last step. Only index 0 exists,
     so id is ignored.
[RU] GetPushedLinearVelocity: возвращает current.pushVelocity в юнитах/с —
     скорость, добавленную толкателями за последний шаг. Индекс только один
     (0), поэтому id игнорируется.
@param id [EN] Clip model id, ignored. [RU] Номер clip model, игнорируется.
@return [EN] Const reference to the push velocity.
        [RU] Const-ссылка на скорость толчка.
================
*/
/*
================
idPhysics_Monster::GetPushedLinearVelocity
================
*/
const idVec3 &idPhysics_Monster::GetPushedLinearVelocity( const int id ) const {
	return current.pushVelocity;
}

/*
================
[EN] SetMaster: binds or unbinds the monster to a master entity (e.g. a moving
     platform). Original banner comment: "the binding is never orientated".
     - master != NULL: if not bound yet, convert current.origin into the master
       local space (localOrigin = (origin - masterOrigin) * masterAxis^T),
       store masterEntity and masterYaw = masterAxis[0].ToYaw(). Contacts are
       cleared in all cases when a master is passed.
     - master == NULL: if bound, clear masterEntity and wake the monster.
     The orientated parameter is accepted but completely ignored.
[RU] SetMaster: привязывает или отвязывает монстра к сущности-мастеру
     (например, движущейся платформе). Оригинальный комментарий в шапке:
     «привязка никогда не ориентируется».
     - master != NULL: если ещё не привязан, переводит current.origin в
       локальное пространство мастера (localOrigin = (origin - masterOrigin) *
       masterAxis^T), сохраняет masterEntity и masterYaw =
       masterAxis[0].ToYaw(). Контакты очищаются всегда, когда передан мастер.
     - master == NULL: если привязан, очищает masterEntity и будит монстра.
     Параметр orientated принимается, но полностью игнорируется.
@param master [EN] Master entity to follow, or NULL to unbind.
             [RU] Сущность-мастер, за которой следовать, или NULL для отвязки.
@param orientated [EN] Ignored in the original implementation.
                   [RU] Игнорируется в оригинальной реализации.
================
*/
/*
================
idPhysics_Monster::SetMaster

  the binding is never orientated
================
*/
void idPhysics_Monster::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] masterOrigin/masterAxis: world transform of the master, filled only
	//      when binding to a non-NULL master.
	// [RU] masterOrigin/masterAxis: мировой трансформ мастера, заполняется
	//      только при привязке к ненулевому мастеру.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	if ( master ) {
		if ( !masterEntity ) {
	// [EN] Original comment above ("transform from world space to master
	//      space"), translated: multiply (origin - masterOrigin) by the
	//      transposed master axis to get coordinates in the master local frame.
	// [RU] Перевод комментария выше («преобразовать из мирового пространства в
	//      пространство мастера»): умножаем (origin - masterOrigin) на
	//      транспонированную ось мастера, получая координаты в локальной системе
	//      мастера.
			// transform from world space to master space
			self->GetMasterPosition( masterOrigin, masterAxis );
			current.localOrigin = ( current.origin - masterOrigin ) * masterAxis.Transpose();
			masterEntity = master;
			masterYaw = masterAxis[0].ToYaw();
		}
		ClearContacts();
	}
	else {
		if ( masterEntity ) {
			masterEntity = NULL;
			Activate();
		}
	}
}

// [EN] Wire-format constants for compressed monster velocity in network
//      snapshots. MONSTER_VELOCITY_MAX: largest velocity magnitude (units/sec)
//      the 16-bit format must cover. MONSTER_VELOCITY_TOTAL_BITS: total bits
//      per compressed float (16). MONSTER_VELOCITY_EXPONENT_BITS: bits for the
//      exponent = BitsForInteger(BitsForFloat(4000)) + 1 = 4 + 1 = 5.
//      MONSTER_VELOCITY_MANTISSA_BITS: remaining mantissa bits excluding the
//      sign bit: 16 - 1 - 5 = 10. Each velocity component is packed as
//      1 sign + 5 exponent + 10 mantissa bits.
// [RU] Константы формата для сжатой скорости монстра в сетевых снимках.
//      MONSTER_VELOCITY_MAX: максимальная скорость (юниты/с), которую должен
//      покрывать 16-битный формат. MONSTER_VELOCITY_TOTAL_BITS: всего бит на
//      сжатый float (16). MONSTER_VELOCITY_EXPONENT_BITS: биты экспоненты =
//      BitsForInteger(BitsForFloat(4000)) + 1 = 4 + 1 = 5.
//      MONSTER_VELOCITY_MANTISSA_BITS: оставшиеся биты мантиссы без знака:
//      16 - 1 - 5 = 10. Каждая компонента скорости упакована как
//      1 бит знака + 5 бит экспоненты + 10 бит мантиссы.
const float	MONSTER_VELOCITY_MAX			= 4000;
const int	MONSTER_VELOCITY_TOTAL_BITS		= 16;
const int	MONSTER_VELOCITY_EXPONENT_BITS	= idMath::BitsForInteger( idMath::BitsForFloat( MONSTER_VELOCITY_MAX ) ) + 1;
const int	MONSTER_VELOCITY_MANTISSA_BITS	= MONSTER_VELOCITY_TOTAL_BITS - 1 - MONSTER_VELOCITY_EXPONENT_BITS;

/*
================
[EN] WriteToSnapshot: packs the live state (current) into a network delta
     message (idBitMsgDelta — buffer of changed/quantized fields sent to
     clients). Order: origin x,y,z as full floats; velocity x,y,z as compressed
     floats (exponent/mantissa bits above); localOrigin as delta relative to
     origin; pushVelocity as delta from 0 as compressed floats; atRest as a
     32-bit long; onGround as 1 bit.
[RU] WriteToSnapshot: упаковывает текущее состояние (current) в сетевое
     дельта-сообщение (idBitMsgDelta — буфер изменённых/квантованных полей для
     клиентов). Порядок: origin x,y,z полными float; velocity x,y,z сжатыми
     float (биты экспоненты/мантиссы выше); localOrigin — дельтой относительно
     origin; pushVelocity — дельтой от 0 сжатыми float; atRest — 32-битным
     long; onGround — 1 битом.
@param msg [EN] Output message buffer. [RU] Выходной буфер сообщения.
================
*/
/*
================
idPhysics_Monster::WriteToSnapshot
================
*/
void idPhysics_Monster::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteFloat( current.origin[0] );
	msg.WriteFloat( current.origin[1] );
	msg.WriteFloat( current.origin[2] );
	msg.WriteFloat( current.velocity[0], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteFloat( current.velocity[1], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteFloat( current.velocity[2], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( current.origin[0], current.localOrigin[0] );
	msg.WriteDeltaFloat( current.origin[1], current.localOrigin[1] );
	msg.WriteDeltaFloat( current.origin[2], current.localOrigin[2] );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[0], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[1], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[2], MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	msg.WriteLong( current.atRest );
	msg.WriteBits( current.onGround, 1 );
}

/*
================
[EN] ReadFromSnapshot: unpacks fields written by WriteToSnapshot from a network
     delta message into current (same order and quantization; must match
     WriteToSnapshot exactly). Only current is updated: saved and the tuning/
     flag fields are not transmitted. onGround is read as a 1-bit value and
     compared with 0 to get a bool.
[RU] ReadFromSnapshot: распаковывает поля, записанные WriteToSnapshot, из
     сетевого дельта-сообщения в current (тот же порядок и квантование; должно
     точно совпадать с WriteToSnapshot). Обновляется только current: saved и
     поля настроек/флагов не передаются. onGround читается как 1-битное
     значение и сравнивается с 0 для получения bool.
@param msg [EN] Input message buffer. [RU] Входной буфер сообщения.
================
*/
/*
================
idPhysics_Monster::ReadFromSnapshot
================
*/
void idPhysics_Monster::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	current.origin[0] = msg.ReadFloat();
	current.origin[1] = msg.ReadFloat();
	current.origin[2] = msg.ReadFloat();
	current.velocity[0] = msg.ReadFloat( MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.velocity[1] = msg.ReadFloat( MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.velocity[2] = msg.ReadFloat( MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.localOrigin[0] = msg.ReadDeltaFloat( current.origin[0] );
	current.localOrigin[1] = msg.ReadDeltaFloat( current.origin[1] );
	current.localOrigin[2] = msg.ReadDeltaFloat( current.origin[2] );
	current.pushVelocity[0] = msg.ReadDeltaFloat( 0.0f, MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[1] = msg.ReadDeltaFloat( 0.0f, MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[2] = msg.ReadDeltaFloat( 0.0f, MONSTER_VELOCITY_EXPONENT_BITS, MONSTER_VELOCITY_MANTISSA_BITS );
	current.atRest = msg.ReadLong();
	current.onGround = msg.ReadBits( 1 ) != 0;
}
