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

#include "../../idlib/precompiled.h"
#pragma hdrstop

#include "../Game_local.h"

/*
===============================================================================

	[EN] File overview: the implementation of idPhysics_Player, Doom 3's
	Quake-style player movement. Every physics frame Evaluate() -> MovePlayer()
	reads one usercmd_t (client input: forwardmove/rightmove/upmove in
	-127..127 plus button bits), builds movement vectors from the view angles,
	checks water/ground/ladders/crouch and dispatches to a Move* routine
	(WalkMove, AirMove, WaterMove, LadderMove, DeadMove, SpectatorMove,
	NoclipMove, WaterJumpMove). Collision is resolved by SlideMove(), which
	sweeps the player's clip model (convex collision shape) through the world
	using "traces" (trace_t: result of a swept-shape query with fraction,
	endpos, hit plane normal, entityNum, material, contents) and slides
	velocity along hit planes. Ground detection uses the inherited contact list
	and synthesizes groundTrace. Water detection samples CONTENTS_WATER-like
	bits of the "contents" bit mask (MASK_WATER); solid geometry is MASK_SOLID.

	Concepts a modder needs:
	- clip model: the player's collision box/cylinder (rebuilt in CheckDuck()
	  according to pm_* height cvars; "cvar" = console variable);
	- usercmd_t: per-frame input from the client;
	- gravityVector (acceleration, magnitude g_gravity) and gravityNormal (unit
	  direction) come from idPhysics_Actor/idPhysics_Base;
	- SURF_LADDER / SURF_SLICK are surface flags of a material (shader);
	- pushers / idPush: moving objects that displace the player; pushVelocity
	  stores the velocity contributed by them;
	- network snapshots (WriteToSnapshot/ReadFromSnapshot) delta-compress the
	  movement state for client prediction/replication;
	- savegames store the whole structure field by field in Save()/Restore().
	The many const PM_* values below are the classic Quake tuning knobs.

	[RU] Обзор файла: реализация idPhysics_Player — движения игрока в Doom 3 в
	стиле Quake. Каждый физический кадр Evaluate() -> MovePlayer() читает один
	usercmd_t (ввод клиента: forwardmove/rightmove/upmove в -127..127 и биты
	кнопок), строит векторы движения по углам обзора, проверяет воду/землю/
	лестницы/присед и вызывает нужную процедуру Move* (WalkMove, AirMove,
	WaterMove, LadderMove, DeadMove, SpectatorMove, NoclipMove, WaterJumpMove).
	Столкновения решает SlideMove(): протягивает clip model игрока (выпуклую форму
	столкновений) через мир с помощью "трассировок" (trace_t: результат протяжки
	формы с fraction, endpos, нормалью задетой плоскости, entityNum, material,
	contents) и скользит скоростью вдоль задетых плоскостей. Определение земли
	использует унаследованный список контактов и синтезирует groundTrace.
	Определение воды проверяет биты вроде CONTENTS_WATER в битовой маске
	"contents" (MASK_WATER); твёрдая геометрия — MASK_SOLID.

	Понятия, нужные моддеру:
	- clip model: бокс/цилиндр столкновений игрока (пересобирается в CheckDuck()
	  по cvar'ам высот pm_*; "cvar" — консольная переменная);
	- usercmd_t: покадровый ввод клиента;
	- gravityVector (ускорение, величина g_gravity) и gravityNormal (единичное
	  направление) приходят из idPhysics_Actor/idPhysics_Base;
	- SURF_LADDER / SURF_SLICK — флаги поверхности материала (шейдера);
	- pusher'ы / idPush: движущиеся объекты, сдвигающие игрока; pushVelocity
	  хранит добавленную ими скорость;
	- сетевые снимки (WriteToSnapshot/ReadFromSnapshot) дельта-сжимают состояние
	  движения для предсказания/репликации на клиентах;
	- сохранения записывают всю структуру по полям в Save()/Restore().
	Многочисленные const PM_* ниже — классические настройки из Quake.

===============================================================================
*/
// [EN] Registers idPhysics_Player as a subclass of idPhysics_Actor in the
//      Doom 3 class system (reflection/savegame type info); macro untouched.
// [RU] Регистрирует idPhysics_Player как подкласс idPhysics_Actor в системе
//      классов Doom 3 (рефлексия/типовая информация для сохранений); макрос не изменён.
CLASS_DECLARATION( idPhysics_Actor, idPhysics_Player )
END_CLASS

// movement parameters
// [EN] Movement tuning constants (world units and seconds; gravity comes from
//      gravityVector/gravityNormal inherited from idPhysics_Actor):
//      PM_STOPSPEED - ground friction uses at least this speed (100 u/s) so slow
//      movement stops crisply; PM_SWIMSCALE - swimming speed multiplier (0.5);
//      PM_LADDERSPEED - max vertical speed on a ladder, 100 u/s; PM_STEPSCALE -
//      velocity multiplier after a successful step (1.0 = unchanged).
// [RU] Константы настройки движения (мировые юниты и секунды; гравитация берётся
//      из gravityVector/gravityNormal, унаследованных от idPhysics_Actor):
//      PM_STOPSPEED - трение земли считает скорость не меньше этой (100 юнитов/с),
//      чтобы остановка была чёткой; PM_SWIMSCALE - множитель скорости плавания (0.5);
//      PM_LADDERSPEED - макс. вертикальная скорость на лестнице, 100 юнитов/с;
//      PM_STEPSCALE - множитель скорости после успешного шага (1.0 = без изменений).
const float PM_STOPSPEED		= 100.0f;
const float PM_SWIMSCALE		= 0.5f;
const float PM_LADDERSPEED		= 100.0f;
const float PM_STEPSCALE		= 1.0f;

// [EN] Acceleration factors used by Accelerate():
//      PM_ACCELERATE - normal ground acceleration (10); PM_AIRACCELERATE - air
//      control (1, weak); PM_WATERACCELERATE - swimming (4); PM_FLYACCELERATE -
//      spectator/fly mode (8).
// [RU] Коэффициенты ускорения для Accelerate():
//      PM_ACCELERATE - обычное ускорение на земле (10); PM_AIRACCELERATE - контроль
//      в воздухе (1, слабый); PM_WATERACCELERATE - плавание (4); PM_FLYACCELERATE -
//      полёт/наблюдатель (8).
const float PM_ACCELERATE		= 10.0f;
const float PM_AIRACCELERATE	= 1.0f;
const float PM_WATERACCELERATE	= 4.0f;
const float PM_FLYACCELERATE	= 8.0f;

// [EN] Friction coefficients for Friction() (per second):
//      PM_FRICTION - ground friction (6); PM_AIRFRICTION - air friction (0, so
//      there is effectively no air drag); PM_WATERFRICTION - water friction,
//      multiplied by waterLevel 1..3 (1); PM_FLYFRICTION - spectator friction (3);
//      PM_NOCLIPFRICTION - noclip friction (12).
// [RU] Коэффициенты трения для Friction() (в секунду):
//      PM_FRICTION - трение земли (6); PM_AIRFRICTION - трение воздуха (0, то есть
//      сопротивления воздуха фактически нет); PM_WATERFRICTION - трение воды,
//      умножается на waterLevel 1..3 (1); PM_FLYFRICTION - трение наблюдателя (3);
//      PM_NOCLIPFRICTION - трение noclip (12).
const float PM_FRICTION			= 6.0f;
const float PM_AIRFRICTION		= 0.0f;
const float PM_WATERFRICTION	= 1.0f;
const float PM_FLYFRICTION		= 3.0f;
const float PM_NOCLIPFRICTION	= 12.0f;

// [EN] MIN_WALK_NORMAL: minimum dot product of surface normal with "up"
//      (-gravityNormal) for a slope to be walkable (0.7, about 45 degrees);
//      steeper slopes make the player slide. OVERCLIP: small overshoot factor
//      (1.001) when projecting velocity onto a plane so the result stays
//      slightly outside the wall (prevents re-colliding with the same plane).
// [RU] MIN_WALK_NORMAL: минимальное скалярное произведение нормали поверхности и
//      «верха» (-gravityNormal), при котором склон проходим (0.7, около 45°);
//      круче — игрок скользит. OVERCLIP: небольшой коэффициент запаса (1.001) при
//      проекции скорости на плоскость, чтобы результат оставался чуть снаружи
//      стены (защита от повторного столкновения с той же плоскостью).
const float MIN_WALK_NORMAL		= 0.7f;		// can't walk on very steep slopes
const float OVERCLIP			= 1.001f;

// movementFlags
// [EN] PMF_* movement flag bits (stored in playerPState_t::movementFlags):
//      PMF_DUCKED (1) - player is crouched; PMF_JUMPED (2) - jumped this frame;
//      PMF_STEPPED_UP (4) - stepped up this frame; PMF_STEPPED_DOWN (8) - stepped
//      down this frame; PMF_JUMP_HELD (16) - jump button is still held (must be
//      released before the next jump); PMF_TIME_LAND (32) - movementTime is the
//      post-landing jump delay; PMF_TIME_KNOCKBACK (64) - movementTime is the
//      knockback window (air-like control, no ground friction);
//      PMF_TIME_WATERJUMP (128) - movementTime is the water-jump duration;
//      PMF_ALL_TIMES - mask of the three PMF_TIME_* bits, cleared together.
// [RU] Биты флагов движения PMF_* (хранятся в playerPState_t::movementFlags):
//      PMF_DUCKED (1) - игрок присел; PMF_JUMPED (2) - прыгнул в этом кадре;
//      PMF_STEPPED_UP (4) - шагнул вверх в этом кадре; PMF_STEPPED_DOWN (8) -
//      шагнул вниз в этом кадре; PMF_JUMP_HELD (16) - кнопка прыжка всё ещё
//      зажата (до следующего прыжка её надо отпустить); PMF_TIME_LAND (32) -
//      movementTime хранит задержку прыжка после приземления;
//      PMF_TIME_KNOCKBACK (64) - movementTime хранит окно отбрасывания (управление
//      как в воздухе, нет трения земли); PMF_TIME_WATERJUMP (128) - movementTime
//      хранит длительность водяного прыжка; PMF_ALL_TIMES - маска всех трёх
//      битов PMF_TIME_*, сбрасываются вместе.
const int PMF_DUCKED			= 1;		// set when ducking
const int PMF_JUMPED			= 2;		// set when the player jumped this frame
const int PMF_STEPPED_UP		= 4;		// set when the player stepped up this frame
const int PMF_STEPPED_DOWN		= 8;		// set when the player stepped down this frame
const int PMF_JUMP_HELD			= 16;		// set when jump button is held down
const int PMF_TIME_LAND			= 32;		// movementTime is time before rejump
const int PMF_TIME_KNOCKBACK	= 64;		// movementTime is an air-accelerate only time
const int PMF_TIME_WATERJUMP	= 128;		// movementTime is waterjump
const int PMF_ALL_TIMES			= (PMF_TIME_WATERJUMP|PMF_TIME_LAND|PMF_TIME_KNOCKBACK);

// [EN] c_pmove: global move counter incremented once per MovePlayer() call.
//      Used only by debug printf output to identify the frame; original keeps
//      it as a non-static global variable (visible to the linker).
// [RU] c_pmove: глобальный счётчик ходов, увеличивается один раз за вызов MovePlayer().
//      Используется только в отладочном printf для номера кадра; в оригинале это
//      нестатическая глобальная переменная (видна линкеру).
int c_pmove = 0;

/*
============
idPhysics_Player::CmdScale

Returns the scale factor to apply to cmd movements
This allows the clients to use axial -127 to 127 values for all directions
without getting a sqrt(2) distortion in speed.
============
*/
/*
====================
[EN] CmdScale: computes the scale factor that converts usercmd move axes
     (-127..127) into actual speed. All three axes are scaled by the largest
     component so a diagonal press is not faster by sqrt(2); the result
     multiplies playerSpeed. On the ground upmove is ignored because the crouch
     key doubles as "down" and would otherwise reduce crouch speed.
     @param cmd [EN] Client usercmd with forwardmove/rightmove/upmove axes.
                 [RU] Клиентский usercmd с осями forwardmove/rightmove/upmove.
     @return [EN] Velocity scale factor, or 0 if there is no movement input.
             [RU] Множитель скорости или 0, если ввода движения нет.
[RU] CmdScale: вычисляет множитель, переводящий оси usercmd (-127..127) в
     реальную скорость. Все три оси масштабируются по максимальной компоненте,
     чтобы диагональ не была быстрее в sqrt(2); результат умножает playerSpeed.
     На земле upmove игнорируется, так как клавиша приседания совмещена с «вниз»
     и иначе занижала бы скорость приседания.
====================
*/
float idPhysics_Player::CmdScale( const usercmd_t &cmd ) const {
	// [EN] Locals: forwardmove/rightmove/upmove - copies of the usercmd axes
	//      (-127..127); max - largest absolute axis value; total - vector length
	//      of (forward,right,up) input; scale - returned speed multiplier.
	// [RU] Локальные переменные: forwardmove/rightmove/upmove - копии осей usercmd
	//      (-127..127); max - наибольшая абсолютная ось; total - длина вектора ввода
	//      (forward,right,up); scale - возвращаемый множитель скорости.
	int		max;
	float	total;
	float	scale;
	int		forwardmove;
	int		rightmove;
	int		upmove;

	forwardmove = cmd.forwardmove;
	rightmove = cmd.rightmove;

	// [EN] On the ground upmove is ignored: the crouch key doubles as downward
	//      movement and would otherwise make crouch speed lower than specified.
	// [RU] На земле upmove игнорируется: клавиша приседания совмещена с движением
	//      вниз и иначе занижала бы скорость приседания.
	// since the crouch key doubles as downward movement, ignore downward movement when we're on the ground
	// otherwise crouch speed will be lower than specified
	if ( walking ) {
		upmove = 0;
	} else {
		upmove = cmd.upmove;
	}

	max = abs( forwardmove );
	if ( abs( rightmove ) > max ) {
		max = abs( rightmove );
	}
	if ( abs( upmove ) > max ) {
		max = abs( upmove );
	}

	if ( !max ) {
		return 0.0f;
	}

	total = idMath::Sqrt( (float) forwardmove * forwardmove + rightmove * rightmove + upmove * upmove );
	scale = (float) playerSpeed * max / ( 127.0f * total );

	return scale;
}

/*
==============
idPhysics_Player::Accelerate

Handles user intended acceleration
==============
*/
/*
====================
[EN] Accelerate: accelerates current.velocity towards wishspeed along wishdir
     using Quake 2-style acceleration. Only the missing speed component
     (wishspeed - current projection) is added, capped by accel * frametime *
     wishspeed. The #else branch is an alternative "proper" vector-difference
     method that is compiled out (#if 1 selects the q2 branch).
     @param wishdir [EN] Unit desired movement direction.
                 [RU] Единичное желаемое направление движения.
     @param wishspeed [EN] Desired speed limit along wishdir, world units/sec.
                     [RU] Желаемая скорость вдоль wishdir, юниты/с.
     @param accel [EN] Acceleration factor (PM_*ACCELERATE).
                 [RU] Коэффициент ускорения (PM_*ACCELERATE).
[RU] Accelerate: разгоняет current.velocity к wishspeed вдоль wishdir
     Quake 2-стилем. Добавляется только недостающая часть скорости (wishspeed
     минус проекция текущей скорости), ограниченная accel * frametime *
     wishspeed. Ветка #else — альтернативный «правильный» метод через разность
     векторов, отключённый компилятором (#if 1 выбирает ветку q2).
====================
*/
void idPhysics_Player::Accelerate( const idVec3 &wishdir, const float wishspeed, const float accel ) {
#if 1
	// [EN] Active branch: Quake 2 style scalar acceleration (original choice).
	// [RU] Активная ветка: скалярное ускорение в стиле Quake 2 (выбор оригинала).
	// q2 style
	// [EN] currentspeed - projection of current velocity onto wishdir;
	//      addspeed - missing speed up to wishspeed; accelspeed - speed gained
	//      this frame (accel * frametime * wishspeed), clamped to addspeed.
	// [RU] currentspeed - проекция текущей скорости на wishdir; addspeed -
	//      недостающая до wishspeed скорость; accelspeed - прибавка за кадр
	//      (accel * frametime * wishspeed), ограничена addspeed.
	float addspeed, accelspeed, currentspeed;

	currentspeed = current.velocity * wishdir;
	addspeed = wishspeed - currentspeed;
	if (addspeed <= 0) {
		return;
	}
	accelspeed = accel * frametime * wishspeed;
	if (accelspeed > addspeed) {
		accelspeed = addspeed;
	}
	
	current.velocity += accelspeed * wishdir;
#else
	// [EN] Disabled branch (compiled out by #if 1): vector-difference acceleration
	//      that avoids the strafe-jump maxspeed bug but "feels bad" per original.
	// [RU] Отключённая ветка (исключена компилятором через #if 1): ускорение через
	//      разность векторов, избегает бага максимальной скорости при стрейф-прыжках,
	//      но, по комментарию оригинала, «ощущается плохо».
	// proper way (avoids strafe jump maxspeed bug), but feels bad
	// [EN] wishVelocity - target velocity vector; pushDir - normalized difference
	//      from current velocity; pushLen - its length; canPush - speed added this
	//      frame, clamped to pushLen.
	// [RU] wishVelocity - целевой вектор скорости; pushDir - нормированная разность
	//      с текущей скоростью; pushLen - её длина; canPush - прибавка за кадр,
	//      ограниченная pushLen.
	idVec3		wishVelocity;
	idVec3		pushDir;
	float		pushLen;
	float		canPush;

	wishVelocity = wishdir * wishspeed;
	pushDir = wishVelocity - current.velocity;
	pushLen = pushDir.Normalize();

	canPush = accel * frametime * wishspeed;
	if (canPush > pushLen) {
		canPush = pushLen;
	}

	current.velocity += canPush * pushDir;
#endif
}

/*
==================
idPhysics_Player::SlideMove

Returns true if the velocity was clipped in some way
==================
*/
// [EN] MAX_CLIP_PLANES: maximum number of collision planes SlideMove tracks in
//      one frame (5); if exceeded, velocity is zeroed and movement stops.
// [RU] MAX_CLIP_PLANES: максимум плоскостей столкновения, отслеживаемых
//      SlideMove за кадр (5); при превышении скорость обнуляется, движение стопорится.
#define	MAX_CLIP_PLANES	5

/*
====================
[EN] SlideMove: core collision response. Moves the player with current.velocity
     for frametime, clipping against the world in up to 4 "bumps" (iterations)
     and projecting (sliding) velocity along hit planes. Optionally applies
     gravity, tries stair stepping (stepUp/stepDown) and pushes moveable
     entities (push). At triple-plane contacts the player stops dead.
     Side effects: updates current.origin, current.velocity, current.stepUp,
     movementFlags (PMF_STEPPED_UP/DOWN), clipModel position, and calls
     self->Collide() for collisions. Note: the original comment says it returns
     true if velocity was clipped, but the code returns (bumpcount == 0), i.e.
     true when the loop exited on the first iteration without clipping.
     @param gravity [EN] Apply gravity and ground-plane projection.
                    [RU] Применять гравитацию и проекцию на плоскость земли.
     @param stepUp [EN] Allow stepping up onto ledges while blocked.
                   [RU] Разрешить шаг вверх на уступы при блокировке.
     @param stepDown [EN] After moving, trace down up to maxStepHeight to stay
                     glued to the ground.
                     [RU] После движения протрассировать вниз до maxStepHeight,
                     чтобы остаться на земле.
     @param push [EN] Allow pushing moveable entities (gameLocal.push).
                 [RU] Разрешить толкать подвижные сущности (gameLocal.push).
     @return [EN] Original quirk: (bumpcount == 0); callers currently ignore it.
             [RU] Особенность оригинала: (bumpcount == 0); вызывающие его не используют.
[RU] SlideMove: ядро отклика на столкновения. Двигает игрока со скоростью
     current.velocity за frametime, обрезая движение о мир за счёт до 4 «ударов»
     (итераций) и проецируя (скользя) скорость вдоль задетых плоскостей.
     Опционально применяет гравитацию, пробует шаг по ступеням (stepUp/stepDown)
     и толкает подвижные сущности (push). При контакте с тремя плоскостями игрок
     останавливается намертво. Побочные эффекты: меняет current.origin,
     current.velocity, current.stepUp, movementFlags (PMF_STEPPED_UP/DOWN),
     позицию clipModel и вызывает self->Collide() при столкновениях. Примечание:
     оригинальный комментарий говорит, что функция возвращает true, если скорость
     была обрезана, но код возвращает (bumpcount == 0), то есть true, когда цикл
     вышел на первой итерации без обрезания.
====================
*/
bool idPhysics_Player::SlideMove( bool gravity, bool stepUp, bool stepDown, bool push ) {
	// [EN] Locals:
	//      i, j, k - loop counters over clip planes; pushFlags - flags passed to
	//      gameLocal.push.ClipTranslationalPush(); bumpcount - current bump
	//      iteration; numbumps - max bumps (4); numplanes - number of stored clip
	//      planes; d - dot product helper; time_left - remaining frame time, sec;
	//      into - velocity dot plane normal (negative = moving into plane);
	//      totalMass - summed mass of entities pushed by the player; dir - crease
	//      direction; planes[5] - plane normals hit this frame (plus ground normal
	//      and initial velocity as pseudo-planes); end - attempted end position;
	//      stepEnd - end point of stair/down traces; primal_velocity - velocity
	//      before gravity is applied; endVelocity - velocity after gravity;
	//      endClipVelocity/clipVelocity - velocity projected onto planes;
	//      trace/stepTrace/downTrace - collision traces (world, stair step, down);
	//      nearGround - player is close to walkable ground or on a ladder;
	//      stepped - a stair step succeeded this bump; pushed - a moveable was
	//      pushed and slowed the player.
	// [RU] Локальные переменные:
	//      i, j, k - счётчики циклов по плоскостям; pushFlags - флаги для
	//      gameLocal.push.ClipTranslationalPush(); bumpcount - текущая итерация
	//      удара; numbumps - максимум итераций (4); numplanes - число сохранённых
	//      плоскостей; d - вспомогательное скалярное произведение; time_left -
	//      оставшееся время кадра, с; into - скорость на нормаль плоскости
	//      (отрицательно = движение внутрь плоскости); totalMass - суммарная масса
	//      толкаемых сущностей; dir - направление ребра между плоскостями;
	//      planes[5] - нормали задетых за кадр плоскостей (плюс нормаль земли и
	//      начальная скорость как псевдоплоскости); end - целевая точка движения;
	//      stepEnd - конец трассировок шага/вниз; primal_velocity - скорость до
	//      гравитации; endVelocity - скорость после гравитации;
	//      endClipVelocity/clipVelocity - скорость, спроецированная на плоскости;
	//      trace/stepTrace/downTrace - трассировки столкновений (мир, шаг, вниз);
	//      nearGround - игрок близко к проходимой земле или на лестнице;
	//      stepped - шаг по ступени удался в этой итерации; pushed - толкали
	//      подвижный объект и игрок замедлился.
	int			i, j, k, pushFlags;
	int			bumpcount, numbumps, numplanes;
	float		d, time_left, into, totalMass;
	idVec3		dir, planes[MAX_CLIP_PLANES];
	idVec3		end, stepEnd, primal_velocity, endVelocity, endClipVelocity, clipVelocity;
	trace_t		trace, stepTrace, downTrace;
	bool		nearGround, stepped, pushed;

	// [EN] Up to 4 collision bumps per call.
	// [RU] До 4 итераций столкновений за вызов.
	numbumps = 4;

	// [EN] Remember the velocity before gravity is applied (unused afterwards
	//      except as debug/historical value; kept from original code).
	// [RU] Запоминаем скорость до гравитации (далее не используется, кроме как
	//      историческое значение из оригинального кода).
	primal_velocity = current.velocity;

	// [EN] With gravity: compute end-of-frame velocity, use the average of
	//      start/end velocity for this frame's movement, and if on the ground
	//      project the average velocity onto the ground plane (slightly
	//      over-clipped) so gravity does not push the player into the floor.
	// [RU] С гравитацией: вычисляем скорость на конец кадра, для движения за кадр
	//      берём среднее начальной и конечной скорости, а на земле проецируем
	//      среднюю скорость на плоскость пола (с небольшим запасом), чтобы
	//      гравитация не вдавливала игрока в пол.
	if ( gravity ) {
		endVelocity = current.velocity + gravityVector * frametime;
		current.velocity = ( current.velocity + endVelocity ) * 0.5f;
		primal_velocity = endVelocity;
		if ( groundPlane ) {
			// slide along the ground plane
			current.velocity.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );
		}
	}
	// [EN] No gravity: end velocity equals current velocity.
	// [RU] Без гравитации: конечная скорость равна текущей.
	else {
		endVelocity = current.velocity;
	}

	// [EN] Time left to move in this frame, seconds.
	// [RU] Оставшееся время движения в кадре, секунды.
	time_left = frametime;

	// [EN] Never turn against the ground plane: seed clip planes with the ground
	//      normal (if any) so sliding keeps the player above the floor.
	// [RU] Никогда не поворачивать против плоскости земли: добавляем нормаль земли
	//      (если есть) в список плоскостей, чтобы скольжение не уводило под пол.
	// never turn against the ground plane
	if ( groundPlane ) {
		numplanes = 1;
		planes[0] = groundTrace.c.normal;
	} else {
		numplanes = 0;
	}

	// [EN] Never turn against the original velocity: add the normalized velocity
	//      as an extra clip plane (if velocity is zero the plane stays zero).
	// [RU] Никогда не поворачивать против исходной скорости: добавляем
	//      нормированную скорость как дополнительную плоскость (при нулевой
	//      скорости плоскость остаётся нулевой).
	// never turn against original velocity
	planes[numplanes] = current.velocity;
	planes[numplanes].Normalize();
	numplanes++;

	// [EN] Bump loop: try to move the remaining time along current.velocity up
	//      to numbumps times, clipping and sliding at each collision.
	// [RU] Цикл ударов: пытаемся пройти оставшееся время вдоль current.velocity
	//      до numbumps раз, обрезая и скользя при каждом столкновении.
	for ( bumpcount = 0; bumpcount < numbumps; bumpcount++ ) {

		// [EN] Target position for this bump = current origin + remaining time * velocity.
		// [RU] Целевая позиция итерации = текущий origin + оставшееся время * скорость.
		// calculate position we are trying to move to
		end = current.origin + time_left * current.velocity;

		// [EN] Sweep the clip model to the target; trace.endpos is where it stopped.
		// [RU] Протягиваем clip model к цели; trace.endpos — где она остановилась.
		// see if we can make it there
		gameLocal.clip.Translation( trace, current.origin, end, clipModel, clipModel->GetAxis(), clipMask, self );

		// [EN] Consume the covered fraction of time (fraction<1 means blocked partway)
		//      and move origin to where the sweep ended.
		// [RU] Списываем пройденную долю времени (fraction<1 значит блокировку на пути)
		//      и переносим origin туда, где закончилась протяжка.
		time_left -= time_left * trace.fraction;
		current.origin = trace.endpos;

		// [EN] If the whole remaining distance was free, movement is done.
		// [RU] Если всё оставшееся расстояние свободно, движение завершено.
		// if moved the entire distance
		if ( trace.fraction >= 1.0f ) {
			break;
		}

		// [EN] Reset per-bump step/push indicators.
		// [RU] Сбрасываем флаги шага/толчка итерации.
		stepped = pushed = false;

			// [EN] Step-up attempt (stairs): only if enabled by caller and the
			//      player is near the ground (or on a ladder).
			// [RU] Попытка шага вверх (ступени): только если разрешено вызывающим и
			//      игрок близко к земле (или на лестнице).
		// if we are allowed to step up
		if ( stepUp ) {

			nearGround = groundPlane | ladder;

			if ( !nearGround ) {
				// [EN] Trace down along gravity up to maxStepHeight to see whether a
				//      walkable floor is nearby. Allowing step checks while airborne
				//      close to the ground lets the player climb stairs while jumping.
				// [RU] Трассируем вниз по гравитации до maxStepHeight, чтобы узнать,
				//      есть ли рядом проходимый пол. Проверка шага в воздухе рядом с
				//      землёй позволяет прыгать по ступеням.
				// trace down to see if the player is near the ground
				// step checking when near the ground allows the player to move up stairs smoothly while jumping
				stepEnd = current.origin + maxStepHeight * gravityNormal;
				gameLocal.clip.Translation( downTrace, current.origin, stepEnd, clipModel, clipModel->GetAxis(), clipMask, self );
				nearGround = ( downTrace.fraction < 1.0f && (downTrace.c.normal * -gravityNormal) > MIN_WALK_NORMAL );
			}

			// [EN] Stepping is only allowed when near the ground or on a ladder.
			// [RU] Шаг разрешён только рядом с землёй или на лестнице.
			// may only step up if near the ground or on a ladder
			if ( nearGround ) {

				// [EN] 1) Trace up by maxStepHeight (opposite gravityNormal),
				//      2) trace forward along velocity from the raised point,
				//      3) trace down maxStepHeight to find the landing floor.
				// [RU] 1) Трассируем вверх на maxStepHeight (против gravityNormal),
				//      2) трассируем вперёд вдоль скорости из поднятой точки,
				//      3) трассируем вниз на maxStepHeight, чтобы найти пол.
				// step up
				stepEnd = current.origin - maxStepHeight * gravityNormal;
				gameLocal.clip.Translation( downTrace, current.origin, stepEnd, clipModel, clipModel->GetAxis(), clipMask, self );

				// trace along velocity
				stepEnd = downTrace.endpos + time_left * current.velocity;
				gameLocal.clip.Translation( stepTrace, downTrace.endpos, stepEnd, clipModel, clipModel->GetAxis(), clipMask, self );

				// step down
				stepEnd = stepTrace.endpos + maxStepHeight * gravityNormal;
				gameLocal.clip.Translation( downTrace, stepTrace.endpos, stepEnd, clipModel, clipModel->GetAxis(), clipMask, self );

				// [EN] Accept the step only if the downward trace found walkable ground
				//      (or hit nothing) — i.e. there is floor to land on.
				// [RU] Принимаем шаг, только если трассировка вниз нашла проходимую
				//      землю (или ничего не задела) — есть куда приземлиться.
				if ( downTrace.fraction >= 1.0f || (downTrace.c.normal * -gravityNormal) > MIN_WALK_NORMAL ) {

					// [EN] The raised move covered the whole remaining distance:
					//      commit the step, consume all time and break out.
					// [RU] Поднятое движение прошло всё оставшееся расстояние: фиксируем
					//      шаг, списываем всё время и выходим из цикла.
					// if moved the entire distance
					if ( stepTrace.fraction >= 1.0f ) {
						time_left = 0;
						current.stepUp -= ( downTrace.endpos - current.origin ) * gravityNormal;
						current.origin = downTrace.endpos;
						current.movementFlags |= PMF_STEPPED_UP;
						current.velocity *= PM_STEPSCALE;
						break;
					}

					// [EN] Otherwise accept the step only if it got further than the
					//      original blocked move; stepUp accumulates the vertical rise
					//      as -(displacement * gravityNormal) (positive upward).
					// [RU] Иначе принимаем шаг, только если он продвинулся дальше
					//      исходного заблокированного движения; stepUp накапливает
					//      подъём как -(смещение * gravityNormal) (положительно вверх).
					// if the move is further when stepping up
					if ( stepTrace.fraction > trace.fraction ) {
						time_left -= time_left * stepTrace.fraction;
						current.stepUp -= ( downTrace.endpos - current.origin ) * gravityNormal;
						current.origin = downTrace.endpos;
						current.movementFlags |= PMF_STEPPED_UP;
						current.velocity *= PM_STEPSCALE;
						trace = stepTrace;
						stepped = true;
					}
				}
			}
		}

		// [EN] Push other entities: only when enabled and the trace hit something
		//      other than the world (entityNum != ENTITYNUM_WORLD).
		// [RU] Толкание сущностей: только если разрешено и трассировка задела не мир
		//      (entityNum != ENTITYNUM_WORLD).
		// if we can push other entities and not blocked by the world
		if ( push && trace.c.entityNum != ENTITYNUM_WORLD ) {

			// [EN] The clip model was not moved yet during this bump; place it at
			//      current.origin before the push clip query.
			// [RU] Clip model в этой итерации ещё не двигалась; ставим её в
			//      current.origin перед запросом толкания.
			clipModel->SetPosition( current.origin, clipModel->GetAxis() );

			// [EN] Push clip flags: clip against the world, only moveable objects,
			//      never push entities the player stands on, and apply impact impulse.
			// [RU] Флаги толкания: обрезать о мир, толкать только moveable-объекты,
			//      не толкать сущности под ногами и применять импульс удара.
			// clip movement, only push idMoveables, don't push entities the player is standing on
			// apply impact to pushed objects
			pushFlags = PUSHFL_CLIP|PUSHFL_ONLYMOVEABLE|PUSHFL_NOGROUNDENTITIES|PUSHFL_APPLYIMPULSE;

			// [EN] Ask the push system to clip the translation and move moveables;
			//      it returns the total mass of objects pushed (0 if none).
			// [RU] Просим систему толкания обрезать перемещение и сдвинуть moveable;
			//      возвращается суммарная масса сдвинутых объектов (0 если нет).
			// clip & push
			totalMass = gameLocal.push.ClipTranslationalPush( trace, self, pushFlags, end, end - current.origin );

			if ( totalMass > 0.0f ) {
				// [EN] Slow the player according to pushed mass: first 20 mass units
				//      are free, then speed drops linearly up to 1000 extra mass
				//      (factor 1 - clamp(0..1000, totalMass-20) / 950). The original
				//      comment itself has a question mark.
				// [RU] Замедляем игрока по массе толкаемого: первые 20 единиц массы
				//      бесплатны, далее скорость падает линейно до +1000 массы
				//      (множитель 1 - clamp(0..1000, totalMass-20) / 950). В
				//      оригинальном комментарии стоит знак вопроса.
				// decrease velocity based on the total mass of the objects being pushed ?
				current.velocity *= 1.0f - idMath::ClampFloat( 0.0f, 1000.0f, totalMass - 20.0f ) * ( 1.0f / 950.0f );
				pushed = true;
			}
	
			// [EN] Continue from the push trace endpoint and consume covered time.
			// [RU] Продолжаем из конечной точки трассировки толкания и списываем время.
			current.origin = trace.endpos;
			time_left -= time_left * trace.fraction;

			// [EN] If the push move was not blocked, finish the bump loop.
			// [RU] Если движение с толканием не заблокировано, завершаем цикл.
			// if moved the entire distance
			if ( trace.fraction >= 1.0f ) {
				break;
			}
		}

		// [EN] Notify the owning entity about the collision unless we stepped over it.
		// [RU] Уведомляем сущность-владельца о столкновении, если не перешагнули его.
		if ( !stepped ) {
			// let the entity know about the collision
			self->Collide( trace, current.velocity );
		}

		// [EN] Too many distinct planes: stop all velocity (original guard against
		//      complex LWO models with many slanted triangles).
		// [RU] Слишком много разных плоскостей: обнуляем скорость (защита оригинала
		//      от сложных LWO-моделей со множеством наклонных треугольников).
		if ( numplanes >= MAX_CLIP_PLANES ) {
			// MrElusive: I think we have some relatively high poly LWO models with a lot of slanted tris
			// where it may hit the max clip planes
			current.velocity = vec3_origin;
			return true;
		}

		// [EN] If this is the same plane we already hit (normal almost parallel,
		//      dot > 0.999), nudge velocity a little along the normal and retry;
		//      this fixes epsilon issues with non-axial planes.
		// [RU] Если это та же плоскость, что уже задели (нормали почти параллельны,
		//      dot > 0.999), слегка подталкиваем скорость по нормали и повторяем;
		//      это лечит эпсилон-проблемы с неосевыми плоскостями.
		//
		// if this is the same plane we hit before, nudge velocity
		// out along it, which fixes some epsilon issues with
		// non-axial planes
		//
		for ( i = 0; i < numplanes; i++ ) {
			if ( ( trace.c.normal * planes[i] ) > 0.999f ) {
				current.velocity += trace.c.normal;
				break;
			}
		}
		if ( i < numplanes ) {
			continue;
		}
		// [EN] Remember the newly hit plane normal for the sliding tests below.
		// [RU] Запоминаем нормаль новой задетой плоскости для проверок скольжения ниже.
		planes[numplanes] = trace.c.normal;
		numplanes++;

		//
		// modify velocity so it parallels all of the clip planes
		//

		// [EN] Find a plane the velocity is moving into (into < 0.1); then project
		//      both current and end-of-frame velocity onto it. If that projection
		//      enters a second plane, clip to the second too; if it still enters a
		//      third plane, stop dead. Otherwise slide along the crease line.
		// [RU] Ищем плоскость, в которую входит скорость (into < 0.1); затем
		//      проецируем на неё текущую и конечную скорость кадра. Если проекция
		//      входит во вторую плоскость — обрезаем и по ней; если задевает третью —
		//      останавливаемся намертво. Иначе скользим вдоль линии ребра.
		// find a plane that it enters
		for ( i = 0; i < numplanes; i++ ) {
			into = current.velocity * planes[i];
			if ( into >= 0.1f ) {
				continue;		// move doesn't interact with the plane
			}

			// [EN] Project both current and end-of-frame velocity onto the plane
			//      (overclip keeps them slightly outside).
			// [RU] Проецируем и текущую, и конечную скорость кадра на плоскость
			//      (overclip оставляет их чуть снаружи).
			// slide along the plane
			clipVelocity = current.velocity;
			clipVelocity.ProjectOntoPlane( planes[i], OVERCLIP );

			// slide along the plane
			endClipVelocity = endVelocity;
			endClipVelocity.ProjectOntoPlane( planes[i], OVERCLIP );

			// [EN] Check whether the projected velocity still enters another plane.
			// [RU] Проверяем, входит ли спроецированная скорость ещё в одну плоскость.
			// see if there is a second plane that the new move enters
			for ( j = 0; j < numplanes; j++ ) {
				if ( j == i ) {
					continue;
				}
				if ( ( clipVelocity * planes[j] ) >= 0.1f ) {
					continue;		// move doesn't interact with the plane
				}

				// [EN] Clip to the second plane as well.
				// [RU] Обрезаем также по второй плоскости.
				// try clipping the move to the plane
				clipVelocity.ProjectOntoPlane( planes[j], OVERCLIP );
				endClipVelocity.ProjectOntoPlane( planes[j], OVERCLIP );

				// [EN] If clipping to the second plane pushed velocity back into the
				//      first plane, slide along the crease (intersection line) instead.
				// [RU] Если обрезка по второй плоскости вернула скорость в первую,
				//      скользим вдоль ребра (линии пересечения плоскостей).
				// see if it goes back into the first clip plane
				if ( ( clipVelocity * planes[i] ) >= 0 ) {
					continue;
				}

				// [EN] Crease direction = cross product of the plane normals; project
				//      current velocity onto it (normalized, so only its own direction
				//      survives); same for endVelocity.
				// [RU] Направление ребра = векторное произведение нормалей; проецируем
				//      текущую скорость на него (нормируем, остаётся только направление);
				//      то же для endVelocity.
				// slide the original velocity along the crease
				dir = planes[i].Cross( planes[j] );
				dir.Normalize();
				d = dir * current.velocity;
				clipVelocity = d * dir;

				dir = planes[i].Cross( planes[j] );
				dir.Normalize();
				d = dir * endVelocity;
				endClipVelocity = d * dir;

				// [EN] If a third plane is also entered, the player is wedged in a
				//      corner: stop dead (original comment has the typo "tripple").
				// [RU] Если входим и в третью плоскость, игрок зажат в углу: полностью
				//      останавливаемся (в оригинальном комментарии опечатка «tripple»).
				// see if there is a third plane the the new move enters
				for ( k = 0; k < numplanes; k++ ) {
					if ( k == i || k == j ) {
						continue;
					}
					if ( ( clipVelocity * planes[k] ) >= 0.1f ) {
						continue;		// move doesn't interact with the plane
					}

					// stop dead at a tripple plane interaction
					current.velocity = vec3_origin;
					return true;
				}
			}

			// [EN] Accept the new velocity and try another bump with the remaining time.
			// [RU] Принимаем новую скорость и пробуем ещё одну итерацию с остатком времени.
			// if we have fixed all interactions, try another move
			current.velocity = clipVelocity;
			endVelocity = endClipVelocity;
			break;
		}
	}

	// [EN] Step-down: after moving, if still flagged on the ground, trace down by
	//      maxStepHeight and snap to the floor if one is within that distance
	//      (fraction > 1e-4 to ignore zero-length touches). Records PMF_STEPPED_DOWN.
	// [RU] Шаг вниз: после движения, если флаг земли стоит, трассируем вниз на
	//      maxStepHeight и прилипаем к полу, если он в пределах этой дистанции
	//      (fraction > 1e-4 отсекает нулевое касание). Ставит PMF_STEPPED_DOWN.
	// step down
	if ( stepDown && groundPlane ) {
		stepEnd = current.origin + gravityNormal * maxStepHeight;
		gameLocal.clip.Translation( downTrace, current.origin, stepEnd, clipModel, clipModel->GetAxis(), clipMask, self );
		if ( downTrace.fraction > 1e-4f && downTrace.fraction < 1.0f ) {
			current.stepUp -= ( downTrace.endpos - current.origin ) * gravityNormal;
			current.origin = downTrace.endpos;
			current.movementFlags |= PMF_STEPPED_DOWN;
			current.velocity *= PM_STEPSCALE;
		}
	}

	// [EN] Restore the end-of-frame velocity after gravity.
	// [RU] Восстанавливаем конечную скорость кадра после гравитации.
	if ( gravity ) {
		current.velocity = endVelocity;
	}

	// [EN] If the horizontal (orthogonal to gravity) part of the velocity flipped
	//      direction because of clipping, remove it: come to a dead stop instead
	//      of sliding backwards.
	// [RU] Если ортогональная гравитации часть скорости из-за обрезания сменила
	//      знак, убираем её: останавливаемся, а не скользим назад.
	// come to a dead stop when the velocity orthogonal to the gravity flipped
	clipVelocity = current.velocity - gravityNormal * current.velocity * gravityNormal;
	endClipVelocity = endVelocity - gravityNormal * endVelocity * gravityNormal;
	if ( clipVelocity * endClipVelocity < 0.0f ) {
		current.velocity = gravityNormal * current.velocity * gravityNormal;
	}

	// [EN] Original quirk: returns true only if bumpcount == 0 (first iteration
	//      ended without a collision), not "clipped" as the original comment says.
	// [RU] Особенность оригинала: возвращает true только при bumpcount == 0
	//      (первая итерация завершилась без столкновения), а не «было обрезано»,
	//      как гласит оригинальный комментарий.
	return (bool)( bumpcount == 0 );
}

/*
==================
idPhysics_Player::Friction

Handles both ground friction and water friction
==================
*/
/*
====================
[EN] Friction: applies speed-dependent friction to current.velocity for the
     current movement mode/surface. Ground friction uses PM_FRICTION with a
     minimum control speed PM_STOPSPEED and is skipped on SURF_SLICK surfaces
     (ice) and during knockback; water friction scales with waterLevel; air
     friction constant is 0; spectator uses fly friction. On the ground the
     velocity component along gravity (slope motion) is ignored when computing
     speed. If the remaining speed is tiny (< 1 u/s), movement perpendicular to
     gravity is removed so the player can sink in water without sliding.
[RU] Friction: применяет к current.velocity зависящее от скорости трение для
     текущего режима/поверхности. Наземное трение использует PM_FRICTION с
     минимальной контрольной скоростью PM_STOPSPEED и отключается на
     SURF_SLICK-поверхностях (лёд) и во время отбрасывания; трение воды
     масштабируется waterLevel; константа трения воздуха 0; наблюдатель
     использует трение полёта. На земле компонента скорости вдоль гравитации
     (движение по склону) при расчёте скорости игнорируется. Если оставшаяся
     скорость мала (< 1 юнит/с), движение перпендикулярно гравитации убирается,
     чтобы игрок мог тонуть в воде, не скользя.
====================
*/
void idPhysics_Player::Friction( void ) {
	// [EN] vel - velocity projected perpendicular to gravity when walking (used
	//      only to measure speed); speed - its magnitude, u/s; newspeed - speed
	//      after friction; control - speed clamped from below for ground friction;
	//      drop - speed lost this frame, u/s.
	// [RU] vel - скорость, спроецированная перпендикулярно гравитации при ходьбе
	//      (только для измерения скорости); speed - её модуль, юниты/с; newspeed -
	//      скорость после трения; control - скорость с нижней границей для
	//      наземного трения; drop - потеря скорости за кадр, юниты/с.
	idVec3	vel;
	float	speed, newspeed, control;
	float	drop;
	
	vel = current.velocity;
	// [EN] On the ground, remove the gravity-parallel part of velocity before
	//      measuring speed, so walking up/down slopes does not inflate friction.
	// [RU] На земле убираем параллельную гравитации часть скорости до измерения,
	//      чтобы ходьба по склонам не завышала трение.
	if ( walking ) {
		// ignore slope movement, remove all velocity in gravity direction
		vel += (vel * gravityNormal) * gravityNormal;
	}

	speed = vel.Length();
	// [EN] Very slow (< 1 u/s): kill motion parallel to the ground (orthogonal to
	//      gravity); if there is also almost no vertical motion, zero velocity
	//      completely. Allows sinking underwater.
	// [RU] Очень медленно (< 1 юнит/с): гасим движение в плоскости, перпендикулярной
	//      гравитации; если и вертикального движения почти нет (< 1e-5), обнуляем
	//      скорость совсем. Позволяет тонуть под водой.
	if ( speed < 1.0f ) {
		// remove all movement orthogonal to gravity, allows for sinking underwater
		if ( fabs( current.velocity * gravityNormal ) < 1e-5f ) {
			current.velocity.Zero();
		} else {
			current.velocity = (current.velocity * gravityNormal) * gravityNormal;
		}
		// [EN] Original FIXME note: z-axis (vertical) friction underwater is still
		//      an open question in the original code.
		// [RU] Оригинальный FIXME: вопрос о вертикальном (z) трении под водой так и
		//      остался открытым в оригинале.
		// FIXME: still have z friction underwater?
		return;
	}

	drop = 0;

	// [EN] Spectator mode uses fly friction.
	// [RU] Режим наблюдателя использует трение полёта.
	// spectator friction
	if ( current.movementType == PM_SPECTATOR ) {
		drop += speed * PM_FLYFRICTION * frametime;
	}
	// [EN] Ground friction: only when walking and at most ankle-deep water; no
	//      friction on SURF_SLICK surfaces (ice) or during knockback.
	// [RU] Трение земли: только при ходьбе и воде не выше щиколоток; нет трения на
	//      SURF_SLICK-поверхностях (лёд) и во время отбрасывания.
	// apply ground friction
	else if ( walking && waterLevel <= WATERLEVEL_FEET ) {
		// no friction on slick surfaces
		if ( !(groundMaterial && groundMaterial->GetSurfaceFlags() & SURF_SLICK) ) {
			// if getting knocked back, no friction
			if ( !(current.movementFlags & PMF_TIME_KNOCKBACK) ) {
				control = speed < PM_STOPSPEED ? PM_STOPSPEED : speed;
				drop += control * PM_FRICTION * frametime;
			}
		}
	}
	// [EN] Water friction applies whenever waterLevel != 0, even when merely
	//      wading (FEET..HEAD -> multiplier 1..3).
	// [RU] Трение воды действует при любом waterLevel != 0, даже при броде
	//      (FEET..HEAD -> множитель 1..3).
	// apply water friction even if just wading
	else if ( waterLevel ) {
		drop += speed * PM_WATERFRICTION * waterLevel * frametime;
	}
	// [EN] Air friction (PM_AIRFRICTION == 0, so normally no change).
	// [RU] Трение воздуха (PM_AIRFRICTION == 0, поэтому обычно без изменений).
	// apply air friction
	else {
		drop += speed * PM_AIRFRICTION * frametime;
	}

	// [EN] Apply the speed loss by scaling the whole velocity vector.
	// [RU] Применяем потерю скорости масштабированием всего вектора скорости.
	// scale the velocity
	newspeed = speed - drop;
	if (newspeed < 0) {
		newspeed = 0;
	}
	current.velocity *= ( newspeed / speed );
}

/*
===================
idPhysics_Player::WaterJumpMove

Flying out of the water
===================
*/
/*
====================
[EN] WaterJumpMove: movement while in the timed water-jump state started by
     CheckWaterJump(). No user control: slides with gravity, then adds
     gravityNormal * frametime to velocity. Original quirk: it adds the unit
     gravity direction gravityNormal (magnitude 1), not gravityVector, so the
     extra acceleration is tiny compared to real gravity. As soon as the
     velocity points along gravityNormal (falling down), the water-jump timer
     PMF_TIME_WATERJUMP (and other time bits) is cleared.
[RU] WaterJumpMove: движение в состоянии водяного прыжка, запущенном
     CheckWaterJump(). Управления нет: скользит с гравитацией, затем добавляет
     к скорости gravityNormal * frametime. Особенность оригинала: добавляется
     единичное направление гравитации gravityNormal (модуль 1), а не
     gravityVector, поэтому добавка крошечная по сравнению с реальной
     гравитацией. Как только скорость направлена вдоль gravityNormal (падение
     вниз), таймер водяного прыжка PMF_TIME_WATERJUMP (и остальные биты времени)
     сбрасывается.
====================
*/
void idPhysics_Player::WaterJumpMove( void ) {

	// [EN] No control, but gravity and collision apply (stepUp allowed, no stepDown/push).
	// [RU] Без управления, но действуют гравитация и коллизии (stepUp разрешён, stepDown/push нет).
	// waterjump has no control, but falls
	idPhysics_Player::SlideMove( true, true, false, false );

	// [EN] Original adds gravityNormal * frametime (unit direction, not gravityVector).
	// [RU] Оригинал добавляет gravityNormal * frametime (единичное направление, не gravityVector).
	// add gravity
	current.velocity += gravityNormal * frametime;
	// [EN] Once moving along gravityNormal, end the water jump and clear time flags.
	// [RU] Как только движение пошло вдоль gravityNormal, завершаем водяной прыжок и сбрасываем флаги времени.
	// if falling down
	if ( current.velocity * gravityNormal > 0.0f ) {
		// cancel as soon as we are falling down again
		current.movementFlags &= ~PMF_ALL_TIMES;
		current.movementTime = 0;
	}
}

/*
===================
idPhysics_Player::WaterMove
===================
*/
/*
====================
[EN] WaterMove: swimming. If the player can climb out (CheckWaterJump) it
     performs WaterJumpMove instead. Otherwise applies Friction, builds a 3D
     wish velocity from forward/right/up axes relative to view and gravity
     (or sinks at 60 u/s with no input), caps speed at playerSpeed *
     PM_SWIMSCALE, accelerates with PM_WATERACCELERATE, slides velocity along
     the ground plane if swimming into it, and finally calls SlideMove without
     gravity but with stepUp allowed.
[RU] WaterMove: плавание. Если можно выпрыгнуть (CheckWaterJump), выполняется
     WaterJumpMove. Иначе применяется Friction, строится 3D-желаемая скорость
     из осей forward/right/up относительно взгляда и гравитации (или погружение
     на 60 юнитов/с без ввода), скорость ограничивается playerSpeed *
     PM_SWIMSCALE, разгон идёт с PM_WATERACCELERATE, скорость скользит по
     плоскости земли при движении в неё, затем вызывается SlideMove без
     гравитации, но с разрешённым stepUp.
====================
*/
void idPhysics_Player::WaterMove( void ) {
	// [EN] wishvel - desired velocity vector before normalization; wishspeed - its
	//      length after clamping, u/s; wishdir - normalized wish direction; scale -
	//      input scale from CmdScale(); vel - saved speed when projecting onto the
	//      ground plane.
	// [RU] wishvel - желаемый вектор скорости до нормировки; wishspeed - его длина
	//      после ограничения, юниты/с; wishdir - нормированное направление; scale -
	//      масштаб ввода из CmdScale(); vel - сохранённая скорость при проекции
	//      на плоскость земли.
	idVec3	wishvel;
	float	wishspeed;
	idVec3	wishdir;
	float	scale;
	float	vel;

	if ( idPhysics_Player::CheckWaterJump() ) {
		idPhysics_Player::WaterJumpMove();
		return;
	}

	idPhysics_Player::Friction();

	scale = idPhysics_Player::CmdScale( command );

	// [EN] Build wish velocity from input; with no input, sink slowly (60 u/s).
	// [RU] Строим желаемую скорость из ввода; без ввода медленно тонем (60 юнитов/с).
	// user intentions
	if ( !scale ) {
		wishvel = gravityNormal * 60; // sink towards bottom
	} else {
		wishvel = scale * (viewForward * command.forwardmove + viewRight * command.rightmove);
		wishvel -= scale * gravityNormal * command.upmove;
	}

	wishdir = wishvel;
	wishspeed = wishdir.Normalize();

	if ( wishspeed > playerSpeed * PM_SWIMSCALE ) {
		wishspeed = playerSpeed * PM_SWIMSCALE;
	}

	idPhysics_Player::Accelerate( wishdir, wishspeed, PM_WATERACCELERATE );

	// [EN] If moving into the ground plane, project velocity onto it but keep its
	//      original length, so slopes do not slow swimming.
	// [RU] Если движемся в плоскость земли, проецируем скорость на неё, сохраняя
	//      исходную длину, чтобы склоны не замедляли плавание.
	// make sure we can go up slopes easily under water
	if ( groundPlane && ( current.velocity * groundTrace.c.normal ) < 0.0f ) {
		vel = current.velocity.Length();
		// slide along the ground plane
		current.velocity.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );

		current.velocity.Normalize();
		current.velocity *= vel;
	}

	idPhysics_Player::SlideMove( false, true, false, false );
}

/*
===================
idPhysics_Player::FlyMove
===================
*/
/*
====================
[EN] FlyMove: flying movement used in fly/spectator-like mode with collision
     but no gravity: applies Friction (spectator branch -> PM_FLYFRICTION),
     builds a 3D wish velocity including upmove (negative along gravityNormal),
     accelerates with PM_FLYACCELERATE and calls SlideMove with no gravity, no
     stepping and no pushing. Note: the current MovePlayer() uses
     SpectatorMove() for PM_SPECTATOR; FlyMove is kept as an original helper.
[RU] FlyMove: полёт (режим вроде наблюдателя) с коллизиями, но без гравитации:
     применяет Friction (ветка наблюдателя -> PM_FLYFRICTION), строит 3D-желаемую
     скорость с учётом upmove (отрицательно по gravityNormal), разгоняет с
     PM_FLYACCELERATE и вызывает SlideMove без гравитации, ступеней и толкания.
     Примечание: текущий MovePlayer() для PM_SPECTATOR использует SpectatorMove();
     FlyMove сохранён как оригинальный помощник.
====================
*/
void idPhysics_Player::FlyMove( void ) {
	// [EN] wishvel - desired velocity vector; wishspeed - normalized magnitude,
	//      u/s; wishdir - normalized wish direction; scale - CmdScale() factor.
	// [RU] wishvel - желаемый вектор скорости; wishspeed - нормированная величина,
	//      юниты/с; wishdir - нормированное направление; scale - множитель CmdScale().
	idVec3	wishvel;
	float	wishspeed;
	idVec3	wishdir;
	float	scale;

	// [EN] Apply friction (spectator branch uses PM_FLYFRICTION).
	// [RU] Применяем трение (ветка наблюдателя использует PM_FLYFRICTION).
	// normal slowdown
	idPhysics_Player::Friction();

	scale = idPhysics_Player::CmdScale( command );

	if ( !scale ) {
		wishvel = vec3_origin;
	} else {
		wishvel = scale * (viewForward * command.forwardmove + viewRight * command.rightmove);
		wishvel -= scale * gravityNormal * command.upmove;
	}

	wishdir = wishvel;
	wishspeed = wishdir.Normalize();

	idPhysics_Player::Accelerate( wishdir, wishspeed, PM_FLYACCELERATE );

	idPhysics_Player::SlideMove( false, false, false, false );
}

/*
===================
idPhysics_Player::AirMove
===================
*/
/*
====================
[EN] AirMove: movement in the air. Applies Friction (no air drag, constant 0),
     projects viewForward/viewRight onto the plane perpendicular to gravity,
     builds wish velocity from forward/right axes (upmove is not used here),
     scales wishspeed by CmdScale() and accelerates with the weak
     PM_AIRACCELERATE factor. If a (possibly steep) ground plane is still
     tracked, projects velocity onto it, then calls SlideMove with gravity and
     without stepping/pushing.
[RU] AirMove: движение в воздухе. Применяет Friction (сопротивления воздуха нет,
     константа 0), проецирует viewForward/viewRight на плоскость, перпендикулярную
     гравитации, строит желаемую скорость из осей forward/right (upmove здесь не
     используется), умножает wishspeed на CmdScale() и разгоняет слабым
     PM_AIRACCELERATE. Если всё ещё есть (возможно крутая) плоскость земли,
     проецирует на неё скорость, затем вызывает SlideMove с гравитацией без
     ступеней и толкания.
====================
*/
void idPhysics_Player::AirMove( void ) {
	// [EN] wishvel - desired velocity vector; wishdir - normalized wish direction;
	//      wishspeed - its length times CmdScale(), u/s; scale - CmdScale() factor.
	// [RU] wishvel - желаемый вектор скорости; wishdir - нормированное направление;
	//      wishspeed - его длина, умноженная на CmdScale(), юниты/с; scale - множитель CmdScale().
	idVec3		wishvel;
	idVec3		wishdir;
	float		wishspeed;
	float		scale;

	idPhysics_Player::Friction();

	scale = idPhysics_Player::CmdScale( command );

	// [EN] Remove the gravity-parallel component from view vectors so movement is
	//      horizontal, then normalize them.
	// [RU] Убираем параллельную гравитации компоненту из векторов взгляда, чтобы
	//      движение было горизонтальным, затем нормируем.
	// project moves down to flat plane
	viewForward -= (viewForward * gravityNormal) * gravityNormal;
	viewRight -= (viewRight * gravityNormal) * gravityNormal;
	viewForward.Normalize();
	viewRight.Normalize();

	wishvel = viewForward * command.forwardmove + viewRight * command.rightmove;
	wishvel -= (wishvel * gravityNormal) * gravityNormal;
	wishdir = wishvel;
	wishspeed = wishdir.Normalize();
	wishspeed *= scale;

	// [EN] Air acceleration is weak, so input barely changes velocity in the air.
	// [RU] Воздушное ускорение слабое, поэтому ввод почти не меняет скорость в воздухе.
	// not on ground, so little effect on velocity
	idPhysics_Player::Accelerate( wishdir, wishspeed, PM_AIRACCELERATE );

	// [EN] A steep ground plane may still be tracked even without standing on it;
	//      slide velocity along it to avoid sticking to steep walls.
	// [RU] Крутая плоскость земли может отслеживаться, даже если игрок не стоит на
	//      ней; скользим скоростью вдоль неё, чтобы не прилипать к крутым стенам.
	// we may have a ground plane that is very steep, even
	// though we don't have a groundentity
	// slide along the steep plane
	if ( groundPlane ) {
		current.velocity.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );
	}

	idPhysics_Player::SlideMove( true, false, false, false );
}

/*
===================
idPhysics_Player::WalkMove
===================
*/
/*
====================
[EN] WalkMove: ground walking. Order:
     - if waist-deep or deeper and looking out of the water, switch to WaterMove;
     - CheckJump(): if a jump starts, continue with WaterMove (in water above
       feet) or AirMove (otherwise);
     - Friction(), CmdScale();
     - project viewForward/viewRight first onto the horizontal plane, then onto
       the ground plane (overclipped), normalize;
     - build horizontal wish velocity, clamp speed in water by a wading factor
       interpolated between PM_SWIMSCALE and 1 by waterLevel/3;
     - use air-like acceleration (PM_AIRACCELERATE) on SURF_SLICK ground or
       during knockback, and add gravity manually in that case;
     - project velocity onto ground plane, compensate length loss on slopes when
       the projection did not flip direction, skip movement when standing still;
     - notify the push system and call SlideMove(false, true, true, true).
[RU] WalkMove: ходьба по земле. Порядок:
     - если вода по пояс или глубже и взгляд направлен из воды, переходим в WaterMove;
     - CheckJump(): если прыжок начался, продолжаем WaterMove (в воде выше ног) или
       AirMove (иначе);
     - Friction(), CmdScale();
     - проецируем viewForward/viewRight сначала на горизонтальную плоскость, затем
       на плоскость земли (с overclip), нормируем;
     - строим горизонтальную желаемую скорость, ограничиваем её в воде коэффициентом
       брода, интерполированным между PM_SWIMSCALE и 1 по waterLevel/3;
     - на SURF_SLICK-земле или при отбрасывании используем воздушное ускорение
       (PM_AIRACCELERATE) и вручную добавляем гравитацию;
     - проецируем скорость на плоскость земли, компенсируем потерю длины на склонах,
       если проекция не сменила знак; стоя на месте не двигаемся;
     - уведомляем систему толкания и вызываем SlideMove(false, true, true, true).
====================
*/
void idPhysics_Player::WalkMove( void ) {
	// [EN] Locals: wishvel - desired velocity; wishdir - normalized wish direction;
	//      wishspeed - desired speed, u/s; scale - CmdScale() factor; accelerate -
	//      chosen acceleration constant; oldVelocity - velocity before ground-plane
	//      projection; vel - horizontal velocity used to test standing still; oldVel
	//      and newVel - squared speeds before/after projection for slope compensation.
	//      waterScale (declared inside the waterLevel block) - wading speed factor.
	// [RU] Локальные: wishvel - желаемая скорость; wishdir - нормированное
	//      направление; wishspeed - желаемая скорость, юниты/с; scale - множитель
	//      CmdScale(); accelerate - выбранная константа ускорения; oldVelocity -
	//      скорость до проекции на землю; vel - горизонтальная скорость для
	//      проверки «стоим на месте»; oldVel и newVel - квадраты скоростей до/после
	//      проекции для компенсации склона. waterScale (внутри блока waterLevel) -
	//      коэффициент скорости брода.
	idVec3		wishvel;
	idVec3		wishdir;
	float		wishspeed;
	float		scale;
	float		accelerate;
	idVec3		oldVelocity, vel;
	float		oldVel, newVel;

	// [EN] Deep enough to swim (above waist) and looking out of the water surface?
	//      Then switch to swimming movement. Original condition uses
	//      viewForward * groundTrace.c.normal > 0.
	// [RU] Достаточно глубоко для плавания (выше пояса) и взгляд направлен из воды?
	//      Тогда переходим к плаванию. Оригинальное условие использует
	//      viewForward * groundTrace.c.normal > 0.
	if ( waterLevel > WATERLEVEL_WAIST && ( viewForward * groundTrace.c.normal ) > 0.0f ) {
		// begin swimming
		idPhysics_Player::WaterMove();
		return;
	}

	// [EN] Try to jump; if it succeeded, immediately perform a movement step:
	//      swimming if above feet-level water, otherwise air movement.
	// [RU] Пробуем прыгнуть; при успехе сразу выполняем шаг движения: плавание,
	//      если вода выше уровня ног, иначе движение в воздухе.
	if ( idPhysics_Player::CheckJump() ) {
		// jumped away
		if ( waterLevel > WATERLEVEL_FEET ) {
			idPhysics_Player::WaterMove();
		}
		else {
			idPhysics_Player::AirMove();
		}
		return;
	}

	idPhysics_Player::Friction();

	scale = idPhysics_Player::CmdScale( command );

	// [EN] Remove gravity-parallel components from view vectors, then project
	//      them onto the ground plane so walking follows slopes and faces walls.
	// [RU] Убираем параллельные гравитации компоненты векторов взгляда, затем
	//      проецируем их на плоскость земли, чтобы ходьба шла по склонам и вдоль стен.
	// project moves down to flat plane
	viewForward -= (viewForward * gravityNormal) * gravityNormal;
	viewRight -= (viewRight * gravityNormal) * gravityNormal;

	// project the forward and right directions onto the ground plane
	viewForward.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );
	viewRight.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );
	//
	viewForward.Normalize();
	viewRight.Normalize();

	wishvel = viewForward * command.forwardmove + viewRight * command.rightmove;
	wishdir = wishvel;
	wishspeed = wishdir.Normalize();
	wishspeed *= scale;

	// [EN] In water, reduce speed gradually: waterScale interpolates from 1.0
	//      (FEET level) down to PM_SWIMSCALE (1 - (1-PM_SWIMSCALE)*waterLevel/3).
	// [RU] В воде плавно снижаем скорость: waterScale интерполируется от 1.0
	//      (уровень FEET) до PM_SWIMSCALE (1 - (1-PM_SWIMSCALE)*waterLevel/3).
	// clamp the speed lower if wading or walking on the bottom
	if ( waterLevel ) {
		float	waterScale;

		waterScale = waterLevel / 3.0f;
		waterScale = 1.0f - ( 1.0f - PM_SWIMSCALE ) * waterScale;
		if ( wishspeed > playerSpeed * waterScale ) {
			wishspeed = playerSpeed * waterScale;
		}
	}

	// [EN] On slippery surfaces (SURF_SLICK) or while knocked back, use weak
	//      air-like acceleration and apply gravity manually below, giving less
	//      control over the player's movement.
	// [RU] На скользких поверхностях (SURF_SLICK) или при отбрасывании используем
	//      слабое воздушное ускорение и вручную применяем гравитацию ниже — контроль
	//      над движением игрока уменьшается.
	// when a player gets hit, they temporarily lose full control, which allows them to be moved a bit
	if ( ( groundMaterial && groundMaterial->GetSurfaceFlags() & SURF_SLICK ) || current.movementFlags & PMF_TIME_KNOCKBACK ) {
		accelerate = PM_AIRACCELERATE;
	}
	else {
		accelerate = PM_ACCELERATE;
	}

	idPhysics_Player::Accelerate( wishdir, wishspeed, accelerate );

	// [EN] Manual gravity for the slick/knockback case (same flags as above).
	// [RU] Ручная гравитация для случая скользкой поверхности/отбрасывания.
	if ( ( groundMaterial && groundMaterial->GetSurfaceFlags() & SURF_SLICK ) || current.movementFlags & PMF_TIME_KNOCKBACK ) {
		current.velocity += gravityVector * frametime;
	}

	// [EN] Save velocity, project it onto the ground plane, then if the
	//      projection did not flip the direction, rescale the projected velocity
	//      so its length matches the original (walking up/down slopes keeps speed).
	// [RU] Сохраняем скорость, проецируем её на плоскость земли, и если проекция не
	//      сменила направление, масштабируем обратно до исходной длины (ходьба по
	//      склонам сохраняет скорость).
	oldVelocity = current.velocity;

	// slide along the ground plane
	current.velocity.ProjectOntoPlane( groundTrace.c.normal, OVERCLIP );

	// if not clipped into the opposite direction
	if ( oldVelocity * current.velocity > 0.0f ) {
		newVel = current.velocity.LengthSqr();
		if ( newVel > 1.0f ) {
			oldVel = oldVelocity.LengthSqr();
			if ( oldVel > 1.0f ) {
				// don't decrease velocity when going up or down a slope
				current.velocity *= idMath::Sqrt( oldVel / newVel );
			}
		}
	}

	// [EN] Remove the vertical (gravity-parallel) component; if no horizontal
	//      velocity remains, skip the slide move. Original assigns the result to
	//      local vel and only checks its length.
	// [RU] Убираем вертикальную (параллельную гравитации) компоненту; если
	//      горизонтальной скорости не осталось, пропускаем SlideMove. Оригинал
	//      пишет результат в локальную vel и проверяет только её длину.
	// don't do anything if standing still
	vel = current.velocity - (current.velocity * gravityNormal) * gravityNormal;
	if ( !vel.LengthSqr() ) {
		return;
	}

	// [EN] Tell the push system to remember positions of entities the player may
	//      push this frame (for SetPushed()/push rollback).
	// [RU] Просим систему толкания запомнить позиции сущностей, которые игрок может
	//      толкнуть в этом кадре (для SetPushed()/отката толчка).
	gameLocal.push.InitSavingPushedEntityPositions();

	idPhysics_Player::SlideMove( false, true, true, true );
}

/*
==============
idPhysics_Player::DeadMove
==============
*/
/*
====================
[EN] DeadMove: movement for PM_DEAD. The player has no input; only if standing
     on the ground (walking) an extra constant 20 u/s friction is subtracted
     from the velocity magnitude each frame; below zero velocity is zeroed.
[RU] DeadMove: движение для PM_DEAD. Ввода у игрока нет; только если он стоит на
     земле (walking), из модуля скорости каждый кадр вычитается дополнительное
     постоянное трение 20 юнитов/с; ниже нуля скорость обнуляется.
====================
*/
void idPhysics_Player::DeadMove( void ) {
	// [EN] forward: current speed magnitude (u/s), reused as the reduced speed.
	// [RU] forward: модуль текущей скорости (юниты/с), затем уменьшенная скорость.
	float	forward;

	// [EN] Extra friction only applies while standing on the ground.
	// [RU] Дополнительное трение действует только стоя на земле.
	if ( !walking ) {
		return;
	}

	// [EN] Subtract 20 u/s from speed; if nothing remains, stop completely.
	// [RU] Вычитаем 20 юнитов/с из скорости; если ничего не осталось — стоп.
	// extra friction
	forward = current.velocity.Length();
	forward -= 20;
	if ( forward <= 0 ) {
		current.velocity = vec3_origin;
	}
	else {
		current.velocity.Normalize();
		current.velocity *= forward;
	}
}

/*
===============
idPhysics_Player::NoclipMove
===============
*/
/*
====================
[EN] NoclipMove: free-fly debug/cheat mode (PM_NOCLIP): no collision queries,
     no gravity, no water; the origin is moved directly by velocity*frametime.
     Strong friction (PM_NOCLIPFRICTION) slows the player when no input is
     given. Original quirk: scale from CmdScale() is applied BOTH to the wish
     direction vector and to wishspeed after normalization, so the actual
     noclip speed scales with scale^2 (input magnitude squared).
[RU] NoclipMove: свободный полёт (отладочный/читерский режим PM_NOCLIP): без
     запросов коллизий, гравитации и воды; origin двигается напрямую на
     velocity*frametime. Сильное трение (PM_NOCLIPFRICTION) тормозит игрока без
     ввода. Особенность оригинала: множитель scale из CmdScale() применяется И к
     вектору желаемого направления, И к wishspeed после нормировки, поэтому
     реальная скорость noclip масштабируется как scale^2 (квадрат ввода).
====================
*/
void idPhysics_Player::NoclipMove( void ) {
	// [EN] speed - current velocity magnitude, u/s; drop - speed lost this frame;
	//      friction - chosen friction coefficient; newspeed - speed after friction;
	//      stopspeed - minimum speed considered by friction (playerSpeed*0.3);
	//      scale - CmdScale() factor; wishspeed - normalized wish speed (times
	//      scale again — original quirk); wishdir - desired velocity direction.
	// [RU] speed - модуль текущей скорости, юниты/с; drop - потеря скорости за кадр;
	//      friction - коэффициент трения; newspeed - скорость после трения;
	//      stopspeed - минимальная учитываемая скорость (playerSpeed*0.3);
	//      scale - множитель CmdScale(); wishspeed - нормированная желаемая скорость
	//      (ещё раз умноженная на scale — особенность оригинала); wishdir -
	//      направление желаемой скорости.
	float		speed, drop, friction, newspeed, stopspeed;
	float		scale, wishspeed;
	idVec3		wishdir;

	// [EN] Friction: below 20 u/s stop completely; otherwise drop speed by
	//      speed * PM_NOCLIPFRICTION * frametime (with a minimum speed floor).
	// [RU] Трение: ниже 20 юнитов/с полная остановка; иначе уменьшаем скорость на
	//      speed * PM_NOCLIPFRICTION * frametime (с нижней границей скорости).
	// friction
	speed = current.velocity.Length();
	if ( speed < 20.0f ) {
		current.velocity = vec3_origin;
	}
	else {
		stopspeed = playerSpeed * 0.3f;
		if ( speed < stopspeed ) {
			speed = stopspeed;
		}
		friction = PM_NOCLIPFRICTION;
		drop = speed * friction * frametime;

		// scale the velocity
		newspeed = speed - drop;
		if (newspeed < 0) {
			newspeed = 0;
		}

		current.velocity *= newspeed / speed;
	}

	// [EN] Build wish direction from forward/right/up axes and accelerate.
	//      Note the double application of scale (direction and speed).
	// [RU] Строим направление из осей forward/right/up и разгоняемся.
	//      Обратите внимание на двойное применение scale (к направлению и скорости).
	// accelerate
	scale = idPhysics_Player::CmdScale( command );

	wishdir = scale * (viewForward * command.forwardmove + viewRight * command.rightmove);
	wishdir -= scale * gravityNormal * command.upmove;
	wishspeed = wishdir.Normalize();
	wishspeed *= scale;

	idPhysics_Player::Accelerate( wishdir, wishspeed, PM_ACCELERATE );

	// [EN] Move directly: no collision checks at all in noclip mode.
	// [RU] Двигаемся напрямую: в режиме noclip проверок коллизий нет вообще.
	// move
	current.origin += frametime * current.velocity;
}

/*
===============
idPhysics_Player::SpectatorMove
===============
*/
/*
====================
[EN] SpectatorMove: movement for PM_SPECTATOR. Applies Friction (spectator
     branch uses PM_FLYFRICTION), builds a horizontal wish velocity from
     forward/right only, accelerates with PM_FLYACCELERATE and calls SlideMove
     without gravity but WITH collision. Original quirks: upmove is ignored
     (no vertical flight input) and the local variables trace/end are declared
     and unused.
[RU] SpectatorMove: движение для PM_SPECTATOR. Применяет Friction (ветка
     наблюдателя использует PM_FLYFRICTION), строит горизонтальную желаемую
     скорость только из forward/right, разгоняет с PM_FLYACCELERATE и вызывает
     SlideMove без гравитации, но С коллизиями. Особенности оригинала: upmove
     игнорируется (нет вертикального ввода) и локальные trace/end объявлены, но
     не используются.
====================
*/
void idPhysics_Player::SpectatorMove( void ) {
	// [EN] wishvel - desired velocity; wishspeed - its normalized length, u/s;
	//      wishdir - normalized direction; scale - CmdScale() factor; trace and
	//      end - unused locals kept from the original code.
	// [RU] wishvel - желаемая скорость; wishspeed - её нормированная длина, юниты/с;
	//      wishdir - нормированное направление; scale - множитель CmdScale(); trace
	//      и end - неиспользуемые локальные переменные из оригинала.
	idVec3	wishvel;
	float	wishspeed;
	idVec3	wishdir;
	float	scale;

	trace_t	trace;
	idVec3	end;

	// [EN] Fly movement without gravity; collision is still checked in SlideMove.
	// [RU] Полёт без гравитации; коллизии всё равно проверяются в SlideMove.
	// fly movement

	idPhysics_Player::Friction();

	scale = idPhysics_Player::CmdScale( command );

	if ( !scale ) {
		wishvel = vec3_origin;
	} else {
		wishvel = scale * (viewForward * command.forwardmove + viewRight * command.rightmove);
	}

	wishdir = wishvel;
	wishspeed = wishdir.Normalize();

	idPhysics_Player::Accelerate( wishdir, wishspeed, PM_FLYACCELERATE );

	idPhysics_Player::SlideMove( false, false, false, false );
}

/*
============
idPhysics_Player::LadderMove
============
*/
/*
====================
[EN] LadderMove: climbing when CheckLadder() found a ladder surface this frame.
     - Sticks the player to the ladder: keeps only the gravity-parallel part
       of velocity and adds -100 * ladderNormal (push into ladder, 100 u/s).
     - upscale = (-gravityNormal * viewForward + 0.5) * 2.5 clamped to [-1,1]:
       looking up climbs faster, looking down reverses direction.
     - forwardmove drives climbing speed along -gravityNormal with factor 0.9;
     - rightmove strafes along a right vector projected into the ladder plane
       (reversed when looking away from the ladder) with factor 2.0;
     - upmove moves along -gravityNormal with factor 0.5;
     - Friction then Accelerate (PM_ACCELERATE), vertical speed capped to
       +-PM_LADDERSPEED (100 u/s);
     - with no vertical wish input (wishvel orthogonal to gravity), cancels
       gravity drift by adding/subtracting gravityVector*frametime depending on
       current vertical direction, clamping tiny flips;
     - SlideMove without gravity; stepUp is allowed only when pressing forward.
[RU] LadderMove: подъём по лестнице, когда CheckLadder() нашёл поверхность
     лестницы в этом кадре.
     - Прижимает игрока к лестнице: оставляет только параллельную гравитации часть
       скорости и добавляет -100 * ladderNormal (толчок в лестницу, 100 юнитов/с).
     - upscale = (-gravityNormal * viewForward + 0.5) * 2.5 с ограничением [-1,1]:
       взгляд вверх ускоряет подъём, вниз — разворачивает.
     - forwardmove задаёт скорость подъёма вдоль -gravityNormal с коэффициентом 0.9;
     - rightmove — стрейф вдоль вектора вправо, спроецированного в плоскость
       лестницы (разворачивается при взгляде от лестницы), коэффициент 2.0;
     - upmove — движение вдоль -gravityNormal с коэффициентом 0.5;
     - Friction, затем Accelerate (PM_ACCELERATE), вертикальная скорость
       ограничивается +-PM_LADDERSPEED (100 юнитов/с);
     - без вертикального ввода (wishvel ортогонален гравитации) гасим дрейф
       гравитации, прибавляя/вычитая gravityVector*frametime в зависимости от
       текущего вертикального направления, с отсечением мелких смен знака;
     - SlideMove без гравитации; stepUp разрешён только при нажатом вперёд.
====================
*/
void idPhysics_Player::LadderMove( void ) {
	// [EN] wishdir declared but unused in original; wishvel - desired velocity
	//      built from stick/climb/strafe/up parts; right - strafing direction in
	//      the ladder plane; wishspeed - normalized wish speed, u/s; scale -
	//      CmdScale() factor; upscale - temporary view-pitch factor, later reused
	//      as vertical velocity along -gravityNormal.
	// [RU] wishdir объявлена, но не используется в оригинале; wishvel - желаемая
	//      скорость из прилипания/подъёма/стрейфа/upmove; right - направление
	//      стрейфа в плоскости лестницы; wishspeed - нормированная желаемая
	//      скорость, юниты/с; scale - множитель CmdScale(); upscale - временный
	//      коэффициент наклона взгляда, затем вертикальная скорость вдоль -gravityNormal.
	idVec3	wishdir, wishvel, right;
	float	wishspeed, scale;
	float	upscale;

	// [EN] Stick to the ladder: keep gravity-parallel velocity and add a constant
	//      velocity of 100 u/s into the ladder surface.
	// [RU] Прилипание к лестнице: оставляем скорость вдоль гравитации и добавляем
	//      постоянную скорость 100 юнитов/с в сторону поверхности лестницы.
	// stick to the ladder
	wishvel = -100.0f * ladderNormal;
	current.velocity = (gravityNormal * current.velocity) * gravityNormal + wishvel;

	// [EN] Climb direction factor from view pitch: facing up gives positive
	//      upscale (climb up), facing down negative; clamped to [-1, 1].
	// [RU] Коэффициент направления подъёма по наклону взгляда: вверх — положительный
	//      upscale (подъём), вниз — отрицательный; ограничен [-1, 1].
	upscale = (-gravityNormal * viewForward + 0.5f) * 2.5f;
	if ( upscale > 1.0f ) {
		upscale = 1.0f;
	}
	else if ( upscale < -1.0f ) {
		upscale = -1.0f;
	}

	// [EN] Forward input drives vertical climbing velocity along -gravityNormal;
	//      note upscale already includes a +0.5 offset, so even a horizontal view
	//      with forwardmove gives some upward climb (original tuning).
	// [RU] Ввод вперёд задаёт вертикальную скорость подъёма вдоль -gravityNormal;
	//      upscale уже содержит смещение +0.5, поэтому даже при горизонтальном
	//      взгляде и forwardmove игрок немного поднимается (настройка оригинала).
	scale = idPhysics_Player::CmdScale( command );
	wishvel = -0.9f * gravityNormal * upscale * scale * (float)command.forwardmove;

	// [EN] Strafe along the ladder: take viewRight, remove gravity component,
	//      project into the ladder plane, normalize; reverse it when looking
	//      away from the ladder (ladderNormal * viewForward > 0).
	// [RU] Стрейф по лестнице: берём viewRight, убираем компоненту гравитации,
	//      проецируем в плоскость лестницы, нормируем; разворачиваем при взгляде
	//      от лестницы (ladderNormal * viewForward > 0).
	// strafe
	if ( command.rightmove ) {
		// right vector orthogonal to gravity
		right = viewRight - (gravityNormal * viewRight) * gravityNormal;
		// project right vector into ladder plane
		right = right - (ladderNormal * right) * ladderNormal;
		right.Normalize();

		// if we are looking away from the ladder, reverse the right vector
		if ( ladderNormal * viewForward > 0.0f ) {
			right = -right;
		}
		wishvel += 2.0f * right * scale * (float) command.rightmove;
	}

	// [EN] Up/down input (jump/crouch keys) moves along -gravityNormal at 0.5x.
	// [RU] Ввод вверх/вниз (прыжок/присед) двигает вдоль -gravityNormal с 0.5x.
	// up down movement
	if ( command.upmove ) {
		wishvel += -0.5f * gravityNormal * scale * (float) command.upmove;
	}

	// [EN] Apply friction to damp lateral velocity not aligned with the climb.
	// [RU] Применяем трение, чтобы погасить боковую скорость.
	// do strafe friction
	idPhysics_Player::Friction();

	// [EN] Normalize wishvel to get desired speed and accelerate towards it.
	// [RU] Нормируем wishvel, получаем желаемую скорость и разгоняемся к ней.
	// accelerate
	wishspeed = wishvel.Normalize();
	idPhysics_Player::Accelerate( wishvel, wishspeed, PM_ACCELERATE );

	// [EN] Cap vertical speed (velocity * -gravityNormal = upward speed) to
	//      +-PM_LADDERSPEED by removing the excess along gravityNormal.
	// [RU] Ограничиваем вертикальную скорость (velocity * -gravityNormal = скорость
	//      вверх) до +-PM_LADDERSPEED, убирая излишек вдоль gravityNormal.
	// cap the vertical velocity
	upscale = current.velocity * -gravityNormal;
	if ( upscale < -PM_LADDERSPEED ) {
		current.velocity += gravityNormal * (upscale + PM_LADDERSPEED);
	}
	else if ( upscale > PM_LADDERSPEED ) {
		current.velocity += gravityNormal * (upscale - PM_LADDERSPEED);
	}

	// [EN] No vertical wish input: counter gravity so the player does not slide
	//      down (moving up: add gravity; moving down: subtract gravity); if the
	//      small push flips the sign, drop the gravity-parallel component. This
	//      is original heuristics for holding position on a ladder.
	// [RU] Нет вертикального ввода: компенсируем гравитацию, чтобы игрок не сползал
	//      (движется вверх: добавляем гравитацию; вниз: вычитаем); если толчок
	//      меняет знак, убираем компоненту вдоль гравитации. Это оригинальная
	//      эвристика удержания на лестнице.
	if ( (wishvel * gravityNormal) == 0.0f ) {
		if ( current.velocity * gravityNormal < 0.0f ) {
			current.velocity += gravityVector * frametime;
			if ( current.velocity * gravityNormal > 0.0f ) {
				current.velocity -= (gravityNormal * current.velocity) * gravityNormal;
			}
		}
		else {
			current.velocity -= gravityVector * frametime;
			if ( current.velocity * gravityNormal < 0.0f ) {
				current.velocity -= (gravityNormal * current.velocity) * gravityNormal;
			}
		}
	}

	// [EN] Slide with no gravity; stepping up is allowed only while moving forward.
	// [RU] Скольжение без гравитации; шаг вверх разрешён только при движении вперёд.
	idPhysics_Player::SlideMove( false, ( command.forwardmove > 0 ), false, false );
}

/*
=============
idPhysics_Player::CorrectAllSolid
=============
*/
/*
====================
[EN] CorrectAllSolid: called from CheckGround() when the player's clip model is
     inside solid geometry (contents & MASK_SOLID). If groundTrace.fraction is
     still >= 1.0 (no contact was found), it fabricates an upward-facing contact
     at the player's origin: zeroes the trace, sets endpos/endAxis/fraction 0,
     plane normal (0,0,1), point = origin, entityNum = ENTITYNUM_WORLD, type
     CONTACT_TRMVERTEX, material NULL and contents. Original quirk: the normal
     is hardcoded to +Z instead of -gravityNormal (wrong on non-default gravity).
     Also prints "allsolid" when debugLevel is set.
     @param trace [EN] Ground trace filled in place when it had no hit.
                 [RU] Трассировка земли, заполняемая на месте, если попаданий не было.
     @param contents [EN] Solid contents bit mask found at the origin.
                     [RU] Битовая маска твёрдого содержимого, найденная в origin.
[RU] CorrectAllSolid: вызывается из CheckGround(), когда clip model игрока внутри
     монолитной геометрии (contents & MASK_SOLID). Если groundTrace.fraction всё
     ещё >= 1.0 (контакт не найден), создаёт фиктивный контакт, смотрящий вверх,
     в origin игрока: обнуляет трассировку, ставит endpos/endAxis/fraction 0,
     нормаль плоскости (0,0,1), point = origin, entityNum = ENTITYNUM_WORLD, тип
     CONTACT_TRMVERTEX, material NULL и contents. Особенность оригинала: нормаль
     жёстко задана +Z вместо -gravityNormal (неверно при нестандартной
     гравитации). При debugLevel печатает "allsolid".
====================
*/
void idPhysics_Player::CorrectAllSolid( trace_t &trace, int contents ) {
	if ( debugLevel ) {
		gameLocal.Printf( "%i:allsolid\n", c_pmove );
	}

	// [EN] Original FIXME: try jittering around to find a free spot? (not implemented)
	// [RU] Оригинальный FIXME: попробовать подёргаться, чтобы найти свободное место?
	//      (не реализовано)
	// FIXME: jitter around to find a free spot ?

	// [EN] Only fabricate a contact if the trace found nothing (fraction >= 1).
	// [RU] Создаём контакт, только если трассировка ничего не нашла (fraction >= 1).
	if ( trace.fraction >= 1.0f ) {
		memset( &trace, 0, sizeof( trace ) );
		trace.endpos = current.origin;
		trace.endAxis = clipModelAxis;
		trace.fraction = 0.0f;
		trace.c.dist = current.origin.z;
		trace.c.normal.Set( 0, 0, 1 );
		trace.c.point = current.origin;
		trace.c.entityNum = ENTITYNUM_WORLD;
		trace.c.id = 0;
		trace.c.type = CONTACT_TRMVERTEX;
		trace.c.material = NULL;
		trace.c.contents = contents;
	}
}

/*
=============
idPhysics_Player::CheckGround
=============
*/
/*
====================
[EN] CheckGround: refreshes the ground state from collision contacts.
     1) Saves whether contacts existed before, positions the clip model at
        current.origin and calls EvaluateContacts() (inherited; scans shapes
        touching the clip model into contacts[]).
     2) Builds groundTrace: if contacts exist, takes contacts[0] and replaces
        its normal with the normalized sum of all contact normals (fraction 0);
        otherwise fraction 1 (no ground).
     3) Queries solid contents at origin; if inside solid, calls
        CorrectAllSolid().
     4) No contact -> free fall: groundPlane = walking = false, groundEntityPtr
        = NULL.
     5) Otherwise stores groundMaterial and groundEntityPtr. If moving upward
        and away from the surface (velocity * -gravityNormal > 0 and velocity *
        normal > 10), the player is kicked off the ground (not walking).
     6) Steep slope (normal * -gravityNormal < MIN_WALK_NORMAL): groundPlane =
        true, walking = false; sliding speed along gravity is capped at 150 u/s.
     7) Walkable ground: groundPlane = walking = true; clears water-jump timers;
        if there were no contacts last frame and the impact speed downward
        (velocity * -gravityNormal < -200) is high, sets PMF_TIME_LAND with a
        250 ms delay before the next jump.
     8) Calls self->Collide(groundTrace, velocity); if the ground is an entity
        with non-zero invMass, transfers an impulse scaled by velocity/(invMass*10)
        (original formula).
[RU] CheckGround: обновляет состояние земли по контактам коллизий.
     1) Запоминает, были ли контакты раньше, ставит clip model в current.origin
        и вызывает EvaluateContacts() (унаследованный метод; собирает формы,
        касающиеся clip model, в contacts[]).
     2) Строит groundTrace: при наличии контактов берёт contacts[0] и заменяет его
        нормаль нормированной суммой нормалей всех контактов (fraction 0); иначе
        fraction 1 (земли нет).
     3) Проверяет твёрдое содержимое в origin; если внутри твёрдого, вызывает
        CorrectAllSolid().
     4) Нет контакта -> свободное падение: groundPlane = walking = false,
        groundEntityPtr = NULL.
     5) Иначе сохраняет groundMaterial и groundEntityPtr. Если игрок движется
        вверх и от поверхности (velocity * -gravityNormal > 0 и velocity *
        normal > 10), его отрывает от земли (не walking).
     6) Крутой склон (normal * -gravityNormal < MIN_WALK_NORMAL): groundPlane =
        true, walking = false; скорость скольжения вдоль гравитации ограничена
        150 юнитами/с.
     7) Проходимая земля: groundPlane = walking = true; сбрасываются таймеры
        водяного прыжка; если в прошлом кадре контактов не было и скорость удара
        вниз велика (velocity * -gravityNormal < -200), ставится PMF_TIME_LAND с
        задержкой 250 мс до следующего прыжка.
     8) Вызывает self->Collide(groundTrace, velocity); если под ногами сущность с
        ненулевой invMass, передаёт ей импульс velocity/(invMass*10) (формула
        оригинала).
====================
*/
void idPhysics_Player::CheckGround( void ) {
	// [EN] Locals: i - contact loop counter; contents - solid contents mask at
	//      the origin; point - declared but unused in the original;
	//      hadGroundContacts - whether contacts existed before this update (used
	//      to detect first landing).
	// [RU] Локальные: i - счётчик контактов; contents - маска твёрдого содержимого в
	//      origin; point - объявлена, но не используется в оригинале;
	//      hadGroundContacts - были ли контакты до обновления (для определения
	//      первого приземления).
	int i, contents;
	idVec3 point;
	bool hadGroundContacts;

	// [EN] Remember previous contact state, then update the clip model position.
	// [RU] Запоминаем прошлое состояние контактов, затем обновляем позицию clip model.
	hadGroundContacts = HasGroundContacts();

	// [EN] Set the clip model position before querying contacts (it may have moved).
	// [RU] Ставим позицию clip model перед запросом контактов (она могла сдвинуться).
	// set the clip model origin before getting the contacts
	clipModel->SetPosition( current.origin, clipModel->GetAxis() );

	// [EN] Collect current contact points into contacts[] (inherited idPhysics_Base).
	// [RU] Собираем текущие точки контакта в contacts[] (наследуется от idPhysics_Base).
	EvaluateContacts();

	// [EN] Synthesize groundTrace from contacts: fraction 0 and averaged normal
	//      when any contact exists, fraction 1 otherwise. Only normal is averaged;
	//      dist/point/entityNum come from contacts[0].
	// [RU] Синтезируем groundTrace из контактов: fraction 0 и усреднённая нормаль
	//      при наличии контактов, иначе fraction 1. Усредняется только нормаль;
	//      dist/point/entityNum берутся из contacts[0].
	// setup a ground trace from the contacts
	groundTrace.endpos = current.origin;
	groundTrace.endAxis = clipModel->GetAxis();
	if ( contacts.Num() ) {
		groundTrace.fraction = 0.0f;
		groundTrace.c = contacts[0];
		for ( i = 1; i < contacts.Num(); i++ ) {
			groundTrace.c.normal += contacts[i].normal;
		}
		groundTrace.c.normal.Normalize();
	} else {
		groundTrace.fraction = 1.0f;
	}

	// [EN] If the player origin is inside solid geometry, fabricate a ground
	//      contact under the player (see CorrectAllSolid).
	// [RU] Если origin игрока внутри твёрдой геометрии, создаём фиктивный контакт
	//      земли под игроком (см. CorrectAllSolid).
	contents = gameLocal.clip.Contents( current.origin, clipModel, clipModel->GetAxis(), -1, self );
	if ( contents & MASK_SOLID ) {
		// do something corrective if stuck in solid
		idPhysics_Player::CorrectAllSolid( groundTrace, contents );
	}

	// [EN] No ground contact -> free fall: clear walking/groundPlane/ground entity.
	// [RU] Нет контакта с землёй -> свободное падение: сбрасываем walking/groundPlane/
	//      сущность под ногами.
	// if the trace didn't hit anything, we are in free fall
	if ( groundTrace.fraction == 1.0f ) {
		groundPlane = false;
		walking = false;
		groundEntityPtr = NULL;
		return;
	}

	// [EN] Remember what we stand on: surface material (for SURF_SLICK checks
	//      later) and the entity (for impact impulse transfer).
	// [RU] Запоминаем, на чём стоим: материал поверхности (для проверок SURF_SLICK
	//      позже) и сущность (для передачи импульса).
	groundMaterial = groundTrace.c.material;
	groundEntityPtr = gameLocal.entities[ groundTrace.c.entityNum ];

	// [EN] Kick-off: moving upward (velocity * -gravityNormal > 0) and separating
	//      from the surface (velocity * normal > 10) -> leave the ground.
	// [RU] Отрыв (kickoff): движемся вверх (velocity * -gravityNormal > 0) и
	//      отрываемся от поверхности (velocity * normal > 10) -> покидаем землю.
	// check if getting thrown off the ground
	if ( (current.velocity * -gravityNormal) > 0.0f && ( current.velocity * groundTrace.c.normal ) > 10.0f ) {
		if ( debugLevel ) {
			gameLocal.Printf( "%i:kickoff\n", c_pmove );
		}

		groundPlane = false;
		walking = false;
		return;
	}
	
	// [EN] Steep slope: surface normal tilted more than about 45 degrees from up.
	//      The player cannot walk here (walking=false) but still has
	//      groundPlane=true so SlideMove slides along it.
	// [RU] Крутой склон: нормаль наклонена более чем на ~45° от верха. Ходить тут
	//      нельзя (walking=false), но groundPlane=true, чтобы SlideMove скользил по нему.
	// slopes that are too steep will not be considered onground
	if ( ( groundTrace.c.normal * -gravityNormal ) < MIN_WALK_NORMAL ) {
		if ( debugLevel ) {
			gameLocal.Printf( "%i:steep\n", c_pmove );
		}

		// [EN] Original FIXME: if they cannot slide down the slope, let them walk
		//      (sharp crevices) — not implemented.
		// [RU] Оригинальный FIXME: если не могут съехать по склону, разрешить идти
		//      (острые щели) — не реализовано.
		// FIXME: if they can't slide down the slope, let them walk (sharp crevices)

		// [EN] Cap downward sliding speed along gravity at 150 u/s (prevents death
		//      from extremely fast sliding down steep slopes).
		// [RU] Ограничиваем скорость скольжения вниз по гравитации 150 юнитами/с
		//      (защита от смерти при слишком быстром сползании по крутым склонам).
		// make sure we don't die from sliding down a steep slope
		if ( current.velocity * gravityNormal > 150.0f ) {
			current.velocity -= ( current.velocity * gravityNormal - 150.0f ) * gravityNormal;
		}

		groundPlane = true;
		walking = false;
		return;
	}

	// [EN] Walkable ground: groundPlane and walking both true.
	// [RU] Проходимая земля: groundPlane и walking оба true.
	groundPlane = true;
	walking = true;

	// [EN] Landing on solid ground cancels an active water jump and landing timer.
	// [RU] Приземление на твёрдую землю отменяет водяной прыжок и таймер приземления.
	// hitting solid ground will end a waterjump
	if ( current.movementFlags & PMF_TIME_WATERJUMP ) {
		current.movementFlags &= ~( PMF_TIME_WATERJUMP | PMF_TIME_LAND );
		current.movementTime = 0;
	}

	// [EN] First frame with ground contact: if falling fast (downward speed > 200
	//      u/s, checked as velocity * -gravityNormal < -200), start a 250 ms
	//      landing delay before the next jump. Not triggered when merely walking
	//      down slopes.
	// [RU] Первый кадр с контактом земли: если падение быстрое (скорость вниз > 200
	//      юнитов/с, проверка velocity * -gravityNormal < -200), запускаем задержку
	//      250 мс перед следующим прыжком. Не срабатывает при простом спуске со склона.
	// if the player didn't have ground contacts the previous frame
	if ( !hadGroundContacts ) {

		// don't do landing time if we were just going down a slope
		if ( (current.velocity * -gravityNormal) < -200.0f ) {
			// don't allow another jump for a little while
			current.movementFlags |= PMF_TIME_LAND;
			current.movementTime = 250;
		}
	}

	// [EN] Notify the entity about the ground collision.
	// [RU] Уведомляем сущность о столкновении с землёй.
	// let the entity know about the collision
	self->Collide( groundTrace, current.velocity );

	// [EN] If standing on a dynamic entity, query its impact info and, if it has
	//      non-zero inverse mass, apply an impulse to it proportional to the
	//      player's velocity divided by (invMass * 10) — original formula.
	// [RU] Если стоим на динамической сущности, запрашиваем её impact info и при
	//      ненулевой обратной массе применяем к ней импульс, пропорциональный
	//      скорости игрока, делённой на (invMass * 10) — формула оригинала.
	if ( groundEntityPtr.GetEntity() ) {
		impactInfo_t info;
		groundEntityPtr.GetEntity()->GetImpactInfo( self, groundTrace.c.id, groundTrace.c.point, &info );
		if ( info.invMass != 0.0f ) {
			groundEntityPtr.GetEntity()->ApplyImpulse( self, groundTrace.c.id, groundTrace.c.point, current.velocity / ( info.invMass * 10.0f ) );
		}
	}
}

/*
==============
idPhysics_Player::CheckDuck

Sets clip model size
==============
*/
/*
====================
[EN] CheckDuck: updates crouch state and the clip model height each frame.
     - Dead players get height cvar pm_deadheight.
     - Otherwise, holding crouch (command.upmove < 0) while not on a ladder sets
       PMF_DUCKED. If the crouch key is released, tries to stand: traces up by
       (pm_normalheight - pm_crouchheight) against gravity; if the whole move is
       free (fraction >= 1), clears PMF_DUCKED.
     - When ducked, playerSpeed becomes crouchSpeed and target height is
       pm_crouchheight; otherwise pm_normalheight.
     - If the clip model top Z differs from the target height, rebuilds its
       bounds and reloads the trace model: an 8-sided cylinder if cvar
       pm_usecylinder is set, otherwise a box.
     (The pm_* height/usecylinder cvars are global console variables configured
     in Player.cpp / defaults.)
[RU] CheckDuck: обновляет состояние приседа и высоту clip model каждый кадр.
     - Мёртвым игрокам задаётся высота из cvar pm_deadheight.
     - Иначе удержание приседа (command.upmove < 0) не на лестнице ставит
       PMF_DUCKED. При отпускании клавиши пытается встать: трассирует вверх на
       (pm_normalheight - pm_crouchheight) против гравитации; если весь путь
       свободен (fraction >= 1), сбрасывает PMF_DUCKED.
     - В приседе playerSpeed становится crouchSpeed, целевая высота —
       pm_crouchheight; иначе pm_normalheight.
     - Если верхняя Z-граница clip model не равна целевой высоте, границы
       пересобираются и trace model перезагружается: 8-гранный цилиндр при cvar
       pm_usecylinder, иначе коробка.
     (cvar'ы высот pm_* и pm_usecylinder — глобальные консольные переменные,
     настроенные в Player.cpp / значениях по умолчанию.)
====================
*/
void idPhysics_Player::CheckDuck( void ) {
	// [EN] Locals: trace - upward standing trace; end - target point for standing
	//      up; bounds - clip model bounding box (modified in place); maxZ - target
	//      top Z height of the clip model, world units.
	// [RU] Локальные: trace - трассировка вверх при попытке встать; end - целевая
	//      точка подъёма; bounds - ограничивающий бокс clip model (меняется на
	//      месте); maxZ - целевая верхняя Z-высота clip model, мировые юниты.
	trace_t	trace;
	idVec3 end;
	idBounds bounds;
	float maxZ;

	// [EN] Dead players always use the dead-body height.
	// [RU] Мёртвые игроки всегда используют высоту тела мёртвого.
	if ( current.movementType == PM_DEAD ) {
		maxZ = pm_deadheight.GetFloat();
	} else {
	// [EN] Crouch key (upmove < 0) while not on a ladder ducks; otherwise, if
	//      ducked, try to stand up when there is vertical room.
	// [RU] Клавиша приседа (upmove < 0) не на лестнице включает присед; иначе, если
	//      игрок в приседе, пытаемся встать при наличии места сверху.
		// stand up when up against a ladder
		if ( command.upmove < 0 && !ladder ) {
			// duck
			current.movementFlags |= PMF_DUCKED;
		} else {
		// [EN] To stand up, trace upward by the height difference between normal
		//      and crouch height; only fully free space allows standing.
		// [RU] Чтобы встать, трассируем вверх на разницу высот обычного и присевшего
		//      тела; встать можно только при полностью свободном месте.
			// stand up if possible
			if ( current.movementFlags & PMF_DUCKED ) {
				// try to stand up
				end = current.origin - ( pm_normalheight.GetFloat() - pm_crouchheight.GetFloat() ) * gravityNormal;
				gameLocal.clip.Translation( trace, current.origin, end, clipModel, clipModel->GetAxis(), clipMask, self );
				if ( trace.fraction >= 1.0f ) {
					current.movementFlags &= ~PMF_DUCKED;
				}
			}
		}

		// [EN] Apply chosen speed/height according to the final crouch flag.
		// [RU] Применяем выбранные скорость/высоту по итоговому флагу приседа.
		if ( current.movementFlags & PMF_DUCKED ) {
			playerSpeed = crouchSpeed;
			maxZ = pm_crouchheight.GetFloat();
		} else {
			maxZ = pm_normalheight.GetFloat();
		}
	}
	// [EN] Rebuild the clip model only if its top Z differs from target height.
	//      Cylinder (8 sides) when pm_usecylinder is true, box otherwise.
	// [RU] Пересобираем clip model, только если верхняя Z отличается от целевой.
	//      Цилиндр (8 сторон) при pm_usecylinder, иначе коробка.
	// if the clipModel height should change
	if ( clipModel->GetBounds()[1][2] != maxZ ) {

		bounds = clipModel->GetBounds();
		bounds[1][2] = maxZ;
		if ( pm_usecylinder.GetBool() ) {
			clipModel->LoadModel( idTraceModel( bounds, 8 ) );
		} else {
			clipModel->LoadModel( idTraceModel( bounds ) );
		}
	}
}

/*
================
idPhysics_Player::CheckLadder
================
*/
/*
====================
[EN] CheckLadder: detects a ladder in front of the player. Returns immediately
     if a timed state is active (movementTime != 0) or while walking and not
     pressing forward (forwardmove <= 0). Builds a horizontal forward direction
     (viewForward without gravity component), traces forward: only 1 unit when
     walking (so walking past a ladder does not snap to it), 48 units when
     airborne. If the hit surface material has SURF_LADDER, repeats the probe
     from 0.75 * maxStepHeight higher; only if that also hits SURF_LADDER does
     it set ladder = true and ladderNormal = hit normal. The ladder flag is
     cleared at the start of every MovePlayer().
[RU] CheckLadder: обнаруживает лестницу перед игроком. Сразу выходит, если активен
     таймер (movementTime != 0) или если игрок идёт по земле и не жмёт вперёд
     (forwardmove <= 0). Строит горизонтальное направление вперёд (viewForward без
     компоненты гравитации), трассирует вперёд: всего на 1 юнит при ходьбе (чтобы
     не «прилипать» к лестнице на ходу), на 48 юнитов в воздухе. Если материал
     задетой поверхности имеет SURF_LADDER, повторяет пробу на 0.75*maxStepHeight
     выше; только если и там SURF_LADDER, ставит ladder = true и ladderNormal =
     нормаль попадания. Флаг ladder сбрасывается в начале каждого MovePlayer().
====================
*/
void idPhysics_Player::CheckLadder( void ) {
	// [EN] Locals: forward - horizontal unit direction of view; start/end - trace
	//      segment endpoints; trace - probe trace; tracedist - probe length in
	//      world units (1 on ground, 48 in air).
	// [RU] Локальные: forward - горизонтальное единичное направление взгляда;
	//      start/end - концы отрезка трассировки; trace - трассировка-проба;
	//      tracedist - длина пробы в юнитах (1 на земле, 48 в воздухе).
	idVec3		forward, start, end;
	trace_t		trace;
	float		tracedist;
	
	// [EN] Ignore ladders while a timed state (knockback/land/waterjump) runs.
	// [RU] Игнорируем лестницы, пока идёт таймерное состояние (knockback/land/waterjump).
	if ( current.movementTime ) {
		return;
	}

	// [EN] While walking on the ground, only look for ladders when pressing forward.
	// [RU] Идя по земле, ищем лестницу, только если нажато «вперёд».
	// if on the ground moving backwards
	if ( walking && command.forwardmove <= 0 ) {
		return;
	}

	// [EN] Make forward horizontal: subtract its component along gravityNormal.
	// [RU] Делаем forward горизонтальным: убираем компоненту вдоль gravityNormal.
	// forward vector orthogonal to gravity
	forward = viewForward - (gravityNormal * viewForward) * gravityNormal;
	forward.Normalize();

	// [EN] Probe distance: 1 unit while walking, 48 units while airborne (so a
	//      jumping/falling player can grab a ladder ahead).
	// [RU] Длина пробы: 1 юнит при ходьбе, 48 юнитов в воздухе (чтобы прыгающий/
	//      падающий игрок мог ухватиться за лестницу впереди).
	if ( walking ) {
		// don't want to get sucked towards the ladder when still walking
		tracedist = 1.0f;
	} else {
		tracedist = 48.0f;
	}

	end = current.origin + tracedist * forward;
	gameLocal.clip.Translation( trace, current.origin, end, clipModel, clipModel->GetAxis(), clipMask, self );

	// [EN] Hit something within probe distance?
	// [RU] Задели что-то в пределах длины пробы?
	// if near a surface
	if ( trace.fraction < 1.0f ) {

		// [EN] Surface is a ladder if its material has the SURF_LADDER flag.
		// [RU] Поверхность — лестница, если у её материала есть флаг SURF_LADDER.
		// if a ladder surface
		if ( trace.c.material && ( trace.c.material->GetSurfaceFlags() & SURF_LADDER ) ) {

			// [EN] Repeat the probe from 0.75 * maxStepHeight higher (opposite
			//      gravityNormal); require ladder material there too.
			// [RU] Повторяем пробу на 0.75 * maxStepHeight выше (в направлении
			//      -gravityNormal); там тоже должен быть материал лестницы.
			// check a step height higher
			end = current.origin - gravityNormal * ( maxStepHeight * 0.75f );
			gameLocal.clip.Translation( trace, current.origin, end, clipModel, clipModel->GetAxis(), clipMask, self );
			start = trace.endpos;
			end = start + tracedist * forward;
			gameLocal.clip.Translation( trace, start, end, clipModel, clipModel->GetAxis(), clipMask, self );

			// [EN] Confirm the raised probe also hits a ladder surface, then record
			//      the ladder and its outward normal.
			// [RU] Подтверждаем, что поднятая проба тоже попала в лестницу, и
			//      запоминаем лестницу с её внешней нормалью.
			// if also near a surface a step height higher
			if ( trace.fraction < 1.0f ) {

				// if it also is a ladder surface
				if ( trace.c.material && trace.c.material->GetSurfaceFlags() & SURF_LADDER ) {
					ladder = true;
					ladderNormal = trace.c.normal;
				}
			}
		}
	}
}

/*
=============
idPhysics_Player::CheckJump
=============
*/
/*
====================
[EN] CheckJump: starts a jump if all conditions hold:
     - jump input is pressed (command.upmove >= 10; usercmd axis threshold);
     - the button was released since the last jump (PMF_JUMP_HELD not set);
     - the player is not crouched (cannot jump from duck).
     On jump: clears groundPlane/walking, sets PMF_JUMP_HELD | PMF_JUMPED, and
     adds an upward velocity that reaches maxJumpHeight:
       addVelocity = 2 * maxJumpHeight * -gravityVector;
       addVelocity *= sqrt(addVelocity.Normalize());
     Normalize() returns the original length L = 2*h*|g| and leaves a unit
     vector, so the result is a unit up vector of length sqrt(2*h*|g|) — the
     physically correct jump speed.
     @return [EN] True if the jump started, false otherwise.
             [RU] True, если прыжок начался, иначе false.
[RU] CheckJump: запускает прыжок при всех условиях:
     - прыжок нажат (command.upmove >= 10; порог оси usercmd);
     - кнопка была отпущена после прошлого прыжка (PMF_JUMP_HELD не стоит);
     - игрок не в приседе (из приседа прыгать нельзя).
     При прыжке: сбрасываются groundPlane/walking, ставятся PMF_JUMP_HELD |
     PMF_JUMPED и добавляется вертикальная скорость, достаточная для maxJumpHeight:
       addVelocity = 2 * maxJumpHeight * -gravityVector;
       addVelocity *= sqrt(addVelocity.Normalize());
     Normalize() возвращает исходную длину L = 2*h*|g| и оставляет единичный
     вектор, поэтому получается единичный вектор вверх длины sqrt(2*h*|g|) —
     физически правильная скорость прыжка.
====================
*/
bool idPhysics_Player::CheckJump( void ) {
	// [EN] addVelocity: upward velocity to add, world units/sec.
	// [RU] addVelocity: добавляемая скорость вверх, мировые юниты/с.
	idVec3 addVelocity;

	// [EN] upmove < 10 means the jump key is not pressed (or pressed weakly).
	// [RU] upmove < 10 означает, что кнопка прыжка не нажата (или нажата слабо).
	if ( command.upmove < 10 ) {
		// not holding jump
		return false;
	}

	// [EN] Require the jump button to be released and pressed again for every jump.
	// [RU] Требуем отпустить и снова нажать кнопку прыжка для каждого прыжка.
	// must wait for jump to be released
	if ( current.movementFlags & PMF_JUMP_HELD ) {
		return false;
	}

	// [EN] Crouched players cannot jump until they stand up.
	// [RU] Присевший игрок не может прыгнуть, пока не встанет.
	// don't jump if we can't stand up
	if ( current.movementFlags & PMF_DUCKED ) {
		return false;
	}

	// [EN] Leave the ground and mark the jump; then compute launch velocity.
	// [RU] Покидаем землю и отмечаем прыжок; затем вычисляем скорость взлёта.
	groundPlane = false;		// jumping away
	walking = false;
	current.movementFlags |= PMF_JUMP_HELD | PMF_JUMPED;

	addVelocity = 2.0f * maxJumpHeight * -gravityVector;
	addVelocity *= idMath::Sqrt( addVelocity.Normalize() );
	current.velocity += addVelocity;

	return true;
}

/*
=============
idPhysics_Player::CheckWaterJump
=============
*/
/*
====================
[EN] CheckWaterJump: allows climbing out of water onto a ledge. Conditions:
     no active timer (movementTime == 0), water exactly at waist level
     (WATERLEVEL_WAIST), a solid wall at 30 units forward and slightly below
     the origin (spot = origin + 30*flatforward - 4*gravityNormal), and free
     space (no contents) 16 units further along gravityNormal (space above the
     ledge). On success sets velocity to 200*viewForward - 350*gravityNormal
     (jump up and forward), sets PMF_TIME_WATERJUMP and movementTime = 2000 ms.
     @return [EN] True if a water jump was started. [RU] True, если водяной прыжок начат.
[RU] CheckWaterJump: позволяет выпрыгнуть из воды на уступ. Условия:
     нет активного таймера (movementTime == 0), вода ровно по пояс (WATERLEVEL_WAIST),
     сплошная стена в 30 юнитах впереди и чуть ниже origin
     (spot = origin + 30*flatforward - 4*gravityNormal), и свободное место (нет
     содержимого) на 16 юнитов дальше вдоль gravityNormal (пространство над
     уступом). При успехе скорость = 200*viewForward - 350*gravityNormal (прыжок
     вверх и вперёд), ставится PMF_TIME_WATERJUMP и movementTime = 2000 мс.
====================
*/
bool idPhysics_Player::CheckWaterJump( void ) {
	// [EN] Locals: spot - sampled world point; cont - contents bit mask at spot;
	//      flatforward - horizontal unit forward direction.
	// [RU] Локальные: spot - проверяемая точка мира; cont - маска содержимого в
	//      точке; flatforward - горизонтальное единичное направление вперёд.
	idVec3	spot;
	int		cont;
	idVec3	flatforward;

	// [EN] Don't start a new water jump while another timer is active.
	// [RU] Не начинаем новый водяной прыжок, пока активен другой таймер.
	if ( current.movementTime ) {
		return false;
	}

	// [EN] Water jump is only possible when water is exactly at waist level.
	// [RU] Водяной прыжок возможен, только когда вода ровно по пояс.
	// check for water jump
	if ( waterLevel != WATERLEVEL_WAIST ) {
		return false;
	}

	flatforward = viewForward - (viewForward * gravityNormal) * gravityNormal;
	flatforward.Normalize();

	// [EN] Probe a point 30 units forward, 4 units below the origin along gravity:
	//      it must be inside solid geometry (a wall/ledge face).
	// [RU] Проверяем точку на 30 юнитов вперёд и на 4 юнита ниже origin по
	//      гравитации: она должна быть внутри твёрдой геометрии (стена/уступ).
	spot = current.origin + 30.0f * flatforward;
	spot -= 4.0f * gravityNormal;
	cont = gameLocal.clip.Contents( spot, NULL, mat3_identity, -1, self );
	if ( !(cont & CONTENTS_SOLID) ) {
		return false;
	}

	// [EN] 16 units further down along gravity must be empty (space above the ledge).
	// [RU] Ещё на 16 юнитов вниз по гравитации должно быть пусто (место над уступом).
	spot -= 16.0f * gravityNormal;
	cont = gameLocal.clip.Contents( spot, NULL, mat3_identity, -1, self );
	if ( cont ) {
		return false;
	}

	// [EN] Launch up and forward, start the 2000 ms water-jump timer.
	// [RU] Запускаем вверх и вперёд, стартует таймер водяного прыжка 2000 мс.
	// jump out of water
	current.velocity = 200.0f * viewForward - 350.0f * gravityNormal;
	current.movementFlags |= PMF_TIME_WATERJUMP;
	current.movementTime = 2000;

	return true;
}

/*
=============
idPhysics_Player::SetWaterLevel
=============
*/
/*
====================
[EN] SetWaterLevel: determines how deep the player is submerged by sampling
     contents at three points of the clip model bounding box (bounds from
     clipModel->GetBounds(), local Z extents):
     - feet: 1 unit below the bottom (origin - (bounds[0][2]+1)*gravityNormal);
     - waist: half height;
     - head: 1 unit below the top (origin - (bounds[1][2]-1)*gravityNormal).
     Note the minus gravityNormal terms assume gravityNormal points down and the
     origin is at the bottom of the box (original math kept). If water is found
     at feet, waterType = contents bit mask; waterLevel is raised to FEET/WAIST/
     HEAD accordingly; waterLevel/waterType start at NONE/0.
     Called twice per MovePlayer() (before and after movement).
[RU] SetWaterLevel: определяет глубину погружения, проверяя содержимое в трёх
     точках ограничивающего бокса clip model (bounds из clipModel->GetBounds(),
     локальные Z-границы):
     - ноги: на 1 юнит ниже низа (origin - (bounds[0][2]+1)*gravityNormal);
     - пояс: половина высоты;
     - голова: на 1 юнит ниже верха (origin - (bounds[1][2]-1)*gravityNormal).
     Знаки с минус gravityNormal рассчитаны на то, что gravityNormal смотрит вниз,
     а origin — у нижней грани бокса (оригинальная математика сохранена). Если у
     ног найдена вода, waterType = маска содержимого; waterLevel повышается до
     FEET/WAIST/HEAD; изначально NONE/0. Вызывается дважды за MovePlayer() (до и
     после движения).
====================
*/
void idPhysics_Player::SetWaterLevel( void ) {
	// [EN] Locals: point - sampled world position; bounds - clip model bounds;
	//      contents - contents bit mask at the current sample point.
	// [RU] Локальные: point - проверяемая точка мира; bounds - границы clip model;
	//      contents - маска содержимого в текущей точке.
	idVec3		point;
	idBounds	bounds;
	int			contents;

	// [EN] Reset results; use current clip model bounds so crouching/dead heights
	//      change the sample points.
	// [RU] Сбрасываем результаты; используем текущие границы clip model, чтобы
	//      присед/высота мёртвого тела меняли точки замера.
	//
	// get waterlevel, accounting for ducking
	//
	waterLevel = WATERLEVEL_NONE;
	waterType = 0;

	bounds = clipModel->GetBounds();

	// [EN] Sample at feet level first; only if water is there continue upward.
	// [RU] Сначала проверяем уровень ног; только если вода есть, идём выше.
	// check at feet level
	point = current.origin - ( bounds[0][2] + 1.0f ) * gravityNormal;
	contents = gameLocal.clip.Contents( point, NULL, mat3_identity, -1, self );
	if ( contents & MASK_WATER ) {

		waterType = contents;
		waterLevel = WATERLEVEL_FEET;

	// [EN] Sample at mid-height (waist), then at head level if water is there.
	// [RU] Проверяем середину высоты (пояс), затем голову, если вода есть и там.
		// check at waist level
		point = current.origin - ( bounds[1][2] - bounds[0][2] ) * 0.5f * gravityNormal;
		contents = gameLocal.clip.Contents( point, NULL, mat3_identity, -1, self );
		if ( contents & MASK_WATER ) {

			waterLevel = WATERLEVEL_WAIST;

		// [EN] Head sample uses the top of the current clip model (crouch-aware).
		// [RU] Замер головы использует верх текущей clip model (с учётом приседа).
			// check at head level
			point = current.origin - ( bounds[1][2] - 1.0f ) * gravityNormal;
			contents = gameLocal.clip.Contents( point, NULL, mat3_identity, -1, self );
			if ( contents & MASK_WATER ) {
				waterLevel = WATERLEVEL_HEAD;
			}
		}
	}
}

/*
================
idPhysics_Player::DropTimers
================
*/
/*
====================
[EN] DropTimers: counts the shared timer movementTime down by framemsec
     (current frame duration in ms). When the remaining time expires, clears
     all PMF_TIME_* flag bits (PMF_ALL_TIMES) and sets movementTime to 0.
     movementTime is used together with PMF_TIME_LAND, PMF_TIME_KNOCKBACK and
     PMF_TIME_WATERJUMP.
[RU] DropTimers: уменьшает общий таймер movementTime на framemsec (длительность
     кадра в мс). Когда время выходит, сбрасывает все биты PMF_TIME_*
     (PMF_ALL_TIMES) и обнуляет movementTime. movementTime используется вместе с
     PMF_TIME_LAND, PMF_TIME_KNOCKBACK и PMF_TIME_WATERJUMP.
====================
*/
void idPhysics_Player::DropTimers( void ) {
	// [EN] Tick down the active timer, or clear its flags if it expired this frame.
	// [RU] Тикаем активный таймер или сбрасываем флаги, если он истёк в этом кадре.
	// drop misc timing counter
	if ( current.movementTime ) {
		if ( framemsec >= current.movementTime ) {
			current.movementFlags &= ~PMF_ALL_TIMES;
			current.movementTime = 0;
		}
		else {
			current.movementTime -= framemsec;
		}
	}
}

/*
================
idPhysics_Player::MovePlayer
================
*/
/*
====================
[EN] MovePlayer: the per-frame player movement pipeline.
     1) c_pmove++; reset walking/groundPlane/ladder; store frame time
        (framemsec ms, frametime s); playerSpeed = walkSpeed; clear one-frame
        flags (PMF_JUMPED/STEPPED_UP/STEPPED_DOWN) and stepUp; clear
        PMF_JUMP_HELD if jump is not pressed (upmove < 10).
     2) PM_FREEZE returns immediately (no movement at all).
     3) Convert velocity from pusher frame: subtract pushVelocity (added back at
        the end after movement).
     4) Build viewForward from viewAngles rotated by clipModelAxis and viewRight
        as gravityNormal.Cross(viewForward) normalized.
     5) PM_SPECTATOR -> SpectatorMove + DropTimers, return.
        PM_NOCLIP -> NoclipMove + DropTimers, return.
        (Quirk: pushVelocity is subtracted before these branches but not added
        back/cleared on their early return.)
     6) PM_DEAD zeros forwardmove/rightmove/upmove (no control).
     7) SetWaterLevel, CheckGround, CheckLadder, CheckDuck, DropTimers.
     8) Choose movement routine by state priority: PM_DEAD -> DeadMove; ladder
        -> LadderMove; PMF_TIME_WATERJUMP -> WaterJumpMove; waterLevel > 1
        (deeper than feet) -> WaterMove; walking -> WalkMove; otherwise AirMove.
     9) Refresh SetWaterLevel and CheckGround; add pushVelocity back to velocity
        and clear it (current.pushVelocity.Zero()).
     @param msec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
[RU] MovePlayer: конвейер движения игрока за кадр.
     1) c_pmove++; сброс walking/groundPlane/ladder; время кадра (framemsec мс,
        frametime с); playerSpeed = walkSpeed; сброс одночных флагов
        (PMF_JUMPED/STEPPED_UP/STEPPED_DOWN) и stepUp; сброс PMF_JUMP_HELD, если
        прыжок не нажат (upmove < 10).
     2) PM_FREEZE сразу выходит (движения нет вообще).
     3) Переводим скорость из системы толкателя: вычитаем pushVelocity
        (возвращается в конце после движения).
     4) Строим viewForward из viewAngles с поворотом на clipModelAxis, а
        viewRight — как нормированное gravityNormal.Cross(viewForward).
     5) PM_SPECTATOR -> SpectatorMove + DropTimers, выход.
        PM_NOCLIP -> NoclipMove + DropTimers, выход.
        (Особенность: pushVelocity вычитается до этих веток, но при раннем
        выходе не возвращается и не обнуляется.)
     6) PM_DEAD обнуляет forwardmove/rightmove/upmove (управления нет).
     7) SetWaterLevel, CheckGround, CheckLadder, CheckDuck, DropTimers.
     8) Выбор процедуры движения по приоритету: PM_DEAD -> DeadMove; ladder ->
        LadderMove; PMF_TIME_WATERJUMP -> WaterJumpMove; waterLevel > 1 (глубже
        ног) -> WaterMove; walking -> WalkMove; иначе AirMove.
     9) Повторно SetWaterLevel и CheckGround; возвращаем скорость в мировую
        систему: velocity += pushVelocity и обнуляем pushVelocity.
====================
*/
void idPhysics_Player::MovePlayer( int msec ) {

	// [EN] Increment global move counter (used by debug output and conditional
	//      breakpoints to find the previous frame).
	// [RU] Увеличиваем глобальный счётчик ходов (используется отладочным выводом и
	//      условными точками останова, чтобы остановиться на прошлом кадре).
	// this counter lets us debug movement problems with a journal
	// by setting a conditional breakpoint for the previous frame
	c_pmove++;

	// [EN] Reset per-frame movement state; these are recomputed below.
	// [RU] Сбрасываем покадровое состояние движения; оно пересчитывается ниже.
	walking = false;
	groundPlane = false;
	ladder = false;

	// [EN] Store current frame duration in milliseconds and seconds; default
	//      speed is walking speed (crouch/wading may lower it later).
	// [RU] Запоминаем длительность кадра в мс и секундах; скорость по умолчанию —
	//      скорость ходьбы (присед/брод могут позже её уменьшить).
	// determine the time
	framemsec = msec;
	frametime = framemsec * 0.001f;

	// default speed
	playerSpeed = walkSpeed;

	// [EN] Clear one-frame event flags and step displacement; release jump-held
	//      flag when the jump key is not pressed.
	// [RU] Сбрасываем одночные флаги событий и смещение шага; снимаем флаг
	//      удержания прыжка, когда кнопка не нажата.
	// remove jumped and stepped up flag
	current.movementFlags &= ~(PMF_JUMPED|PMF_STEPPED_UP|PMF_STEPPED_DOWN);
	current.stepUp = 0.0f;

	if ( command.upmove < 10 ) {
		// not holding jump
		current.movementFlags &= ~PMF_JUMP_HELD;
	}

	// [EN] PM_FREEZE: completely immobile (not even pushed by pushers this frame).
	// [RU] PM_FREEZE: полная неподвижность (даже толкатели не двигают в этом кадре).
	// if no movement at all
	if ( current.movementType == PM_FREEZE ) {
		return;
	}

	// [EN] Subtract pushVelocity so movement runs in the pusher's reference
	//      frame; it is added back at the end of MovePlayer().
	// [RU] Вычитаем pushVelocity, чтобы движение шло в системе отсчёта толкателя;
	//      в конце MovePlayer() она добавляется обратно.
	// move the player velocity into the frame of a pusher
	current.velocity -= current.pushVelocity;

	// [EN] Build view vectors: viewForward from viewAngles rotated by
	//      clipModelAxis (gravity-aligned basis); viewRight = gravityNormal x
	//      viewForward, normalized (orthogonal to gravity and view).
	// [RU] Строим векторы взгляда: viewForward из viewAngles с поворотом на
	//      clipModelAxis (базис, выровненный по гравитации); viewRight =
	//      gravityNormal x viewForward, нормированный (ортогонален гравитации и взгляду).
	// view vectors
	viewAngles.ToVectors( &viewForward, NULL, NULL );
	viewForward *= clipModelAxis;
	viewRight = gravityNormal.Cross( viewForward );
	viewRight.Normalize();

	// [EN] Spectator mode: fly, tick timers, done for this frame.
	// [RU] Режим наблюдателя: полёт, тик таймеров, на кадр готово.
	// fly in spectator mode
	if ( current.movementType == PM_SPECTATOR ) {
		SpectatorMove();
		idPhysics_Player::DropTimers();
		return;
	}

	// [EN] Noclip mode: free flight without collision or gravity, tick timers, done.
	// [RU] Режим noclip: свободный полёт без коллизий и гравитации, тик таймеров, готово.
	// special no clip mode
	if ( current.movementType == PM_NOCLIP ) {
		idPhysics_Player::NoclipMove();
		idPhysics_Player::DropTimers();
		return;
	}

	// [EN] Dead: discard movement input (the body still falls/slides via DeadMove).
	// [RU] Мёртв: отбрасываем ввод движения (тело всё ещё падает/скользит через DeadMove).
	// no control when dead
	if ( current.movementType == PM_DEAD ) {
		command.forwardmove = 0;
		command.rightmove = 0;
		command.upmove = 0;
	}

	// [EN] Refresh environment: water depth/type, ground contacts, ladder, clip
	//      model height (crouch), timers.
	// [RU] Обновляем окружение: глубину/тип воды, контакты земли, лестницу, высоту
	//      clip model (присед), таймеры.
	// set watertype and waterlevel
	idPhysics_Player::SetWaterLevel();

	// check for ground
	idPhysics_Player::CheckGround();

	// check if up against a ladder
	idPhysics_Player::CheckLadder();

	// set clip model size
	idPhysics_Player::CheckDuck();

	// handle timers
	idPhysics_Player::DropTimers();

	// [EN] Dispatch to the movement routine by state priority (see block above).
	// [RU] Выбираем процедуру движения по приоритету состояний (см. блок выше).
	// move
	if ( current.movementType == PM_DEAD ) {
		// dead
		idPhysics_Player::DeadMove();
	}
	else if ( ladder ) {
		// going up or down a ladder
		idPhysics_Player::LadderMove();
	}
	else if ( current.movementFlags & PMF_TIME_WATERJUMP ) {
		// jumping out of water
		idPhysics_Player::WaterJumpMove();
	}
	// [EN] waterLevel > 1 means deeper than WATERLEVEL_FEET (i.e. WAIST or HEAD).
	// [RU] waterLevel > 1 означает глубже WATERLEVEL_FEET (то есть WAIST или HEAD).
	else if ( waterLevel > 1 ) {
		// swimming
		idPhysics_Player::WaterMove();
	}
	else if ( walking ) {
		// walking on ground
		idPhysics_Player::WalkMove();
	}
	else {
		// airborne
		idPhysics_Player::AirMove();
	}

	// [EN] Refresh water and ground after movement; restore world-frame velocity
	//      by adding pushVelocity back, then clear it.
	// [RU] После движения заново обновляем воду и землю; возвращаем скорость в
	//      мировую систему, прибавляя pushVelocity, и обнуляем её.
	// set watertype, waterlevel and groundentity
	idPhysics_Player::SetWaterLevel();
	idPhysics_Player::CheckGround();

	// move the player velocity back into the world frame
	current.velocity += current.pushVelocity;
	current.pushVelocity.Zero();
}

/*
================
idPhysics_Player::GetWaterLevel
================
*/
/*
====================
[EN] GetWaterLevel: returns the water depth computed in the last MovePlayer().
     @return [EN] waterLevel_t depth enum. [RU] Перечисление глубины waterLevel_t.
[RU] GetWaterLevel: возвращает глубину воды, вычисленную в последнем MovePlayer().
====================
*/
waterLevel_t idPhysics_Player::GetWaterLevel( void ) const {
	return waterLevel;
}

/*
================
idPhysics_Player::GetWaterType
================
*/
/*
====================
[EN] GetWaterType: returns contents bit mask of the liquid (e.g. CONTENTS_WATER,
     CONTENTS_LAVA) or 0 when out of water.
     @return [EN] Contents bit mask. [RU] Битовая маска содержимого.
[RU] GetWaterType: возвращает битовую маску содержимого жидкости (например,
     CONTENTS_WATER, CONTENTS_LAVA) или 0 вне воды.
====================
*/
int idPhysics_Player::GetWaterType( void ) const {
	return waterType;
}

/*
================
idPhysics_Player::HasJumped
================
*/
/*
====================
[EN] HasJumped: true when the player started a jump this frame.
     @return [EN] True if PMF_JUMPED is set. [RU] True, если установлен PMF_JUMPED.
[RU] HasJumped: true, когда игрок начал прыжок в этом кадре.
====================
*/
bool idPhysics_Player::HasJumped( void ) const {
	return ( ( current.movementFlags & PMF_JUMPED ) != 0 );
}

/*
================
idPhysics_Player::HasSteppedUp
================
*/
/*
====================
[EN] HasSteppedUp: true when a step up OR down happened this frame (original
     checks PMF_STEPPED_UP | PMF_STEPPED_DOWN).
     @return [EN] True if either step flag is set. [RU] True, если установлен любой флаг шага.
[RU] HasSteppedUp: true, когда в этом кадре был шаг вверх ИЛИ вниз (оригинал
     проверяет PMF_STEPPED_UP | PMF_STEPPED_DOWN).
====================
*/
bool idPhysics_Player::HasSteppedUp( void ) const {
	return ( ( current.movementFlags & ( PMF_STEPPED_UP | PMF_STEPPED_DOWN ) ) != 0 );
}

/*
================
idPhysics_Player::GetStepUp
================
*/
/*
====================
[EN] GetStepUp: signed vertical displacement from stepping this frame.
     @return [EN] Step amount, world units (positive up, negative down). [RU] Величина шага, юниты (вверх +, вниз -).
[RU] GetStepUp: знаковое вертикальное смещение от шага за кадр.
====================
*/
float idPhysics_Player::GetStepUp( void ) const {
	return current.stepUp;
}

/*
================
idPhysics_Player::IsCrouching
================
*/
/*
====================
[EN] IsCrouching: true when the player is ducked.
     @return [EN] True if PMF_DUCKED is set. [RU] True, если установлен PMF_DUCKED.
[RU] IsCrouching: true, когда игрок присел.
====================
*/
bool idPhysics_Player::IsCrouching( void ) const {
	return ( ( current.movementFlags & PMF_DUCKED ) != 0 );
}

/*
================
idPhysics_Player::OnLadder
================
*/
/*
====================
[EN] OnLadder: true when CheckLadder() detected a ladder this frame.
     @return [EN] Value of the ladder flag. [RU] Значение флага ladder.
[RU] OnLadder: true, когда CheckLadder() обнаружил лестницу в этом кадре.
====================
*/
bool idPhysics_Player::OnLadder( void ) const {
	return ladder;
}

/*
================
idPhysics_Player::idPhysics_Player
================
*/
/*
====================
[EN] idPhysics_Player: constructor. Initializes every member to a safe zero
     state; the base idPhysics_Actor constructor already cleared clipModel,
     master/ground pointers and set default mass/gravity. Note clipModel is set
     to NULL again here (redundant but original) and clipMask = 0 means nothing
     is collided with until the owner sets a real clip mask.
[RU] idPhysics_Player: конструктор. Инициализирует все поля безопасным нулевым
     состоянием; базовый конструктор idPhysics_Actor уже обнулил clipModel,
     указатели мастера/земли и задал массу/гравитацию по умолчанию. clipModel
     здесь ещё раз ставится в NULL (избыточно, но так в оригинале), а clipMask = 0
     означает отсутствие коллизий, пока владелец не задаст реальную маску.
====================
*/
idPhysics_Player::idPhysics_Player( void ) {
	// [EN] Reset tunables, clip model/mask, current/saved state, input, runtime
	//      vectors and ground/ladder/water state (fields are explained in the header).
	// [RU] Сбрасываем настройки, clip model/маску, состояния current/saved, ввод,
	//      рабочие векторы и состояние земли/лестницы/воды (поля описаны в заголовке).
	debugLevel = false;
	clipModel = NULL;
	clipMask = 0;
	memset( &current, 0, sizeof( current ) );
	saved = current;
	walkSpeed = 0;
	crouchSpeed = 0;
	maxStepHeight = 0;
	maxJumpHeight = 0;
	memset( &command, 0, sizeof( command ) );
	viewAngles.Zero();
	framemsec = 0;
	frametime = 0;
	playerSpeed = 0;
	viewForward.Zero();
	viewRight.Zero();
	walking = false;
	groundPlane = false;
	memset( &groundTrace, 0, sizeof( groundTrace ) );
	groundMaterial = NULL;
	ladder = false;
	ladderNormal.Zero();
	waterLevel = WATERLEVEL_NONE;
	waterType = 0;
}

/*
================
idPhysics_Player_SavePState
================
*/
/*
====================
[EN] idPhysics_Player_SavePState: file-level helper that writes one
     playerPState_t into a savegame in fixed field order (origin, velocity,
     localOrigin, pushVelocity, stepUp, movementType, movementFlags,
     movementTime). Original keeps it as a non-static global function.
     @param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
     @param state [EN] State snapshot to write. [RU] Записываемый снимок состояния.
[RU] idPhysics_Player_SavePState: функция уровня файла, записывающая один
     playerPState_t в сохранение в фиксированном порядке полей (origin, velocity,
     localOrigin, pushVelocity, stepUp, movementType, movementFlags, movementTime).
     В оригинале это нестатическая глобальная функция.
====================
*/
void idPhysics_Player_SavePState( idSaveGame *savefile, const playerPState_t &state ) {
	savefile->WriteVec3( state.origin );
	savefile->WriteVec3( state.velocity );
	savefile->WriteVec3( state.localOrigin );
	savefile->WriteVec3( state.pushVelocity );
	savefile->WriteFloat( state.stepUp );
	savefile->WriteInt( state.movementType );
	savefile->WriteInt( state.movementFlags );
	savefile->WriteInt( state.movementTime );
}

/*
================
idPhysics_Player_RestorePState
================
*/
/*
====================
[EN] idPhysics_Player_RestorePState: reads one playerPState_t written by
     idPhysics_Player_SavePState, in the same field order. Original keeps it as
     a non-static global function.
     @param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
     @param state [EN] State snapshot to fill. [RU] Заполняемый снимок состояния.
[RU] idPhysics_Player_RestorePState: читает один playerPState_t, записанный
     idPhysics_Player_SavePState, в том же порядке полей. В оригинале это
     нестатическая глобальная функция.
====================
*/
void idPhysics_Player_RestorePState( idRestoreGame *savefile, playerPState_t &state ) {
	savefile->ReadVec3( state.origin );
	savefile->ReadVec3( state.velocity );
	savefile->ReadVec3( state.localOrigin );
	savefile->ReadVec3( state.pushVelocity );
	savefile->ReadFloat( state.stepUp );
	savefile->ReadInt( state.movementType );
	savefile->ReadInt( state.movementFlags );
	savefile->ReadInt( state.movementTime );
}

/*
================
idPhysics_Player::Save
================
*/
/*
====================
[EN] Save: writes the full player physics state in a fixed order: current and
     saved pstates, tunables (walkSpeed, crouchSpeed, maxStepHeight,
     maxJumpHeight, debugLevel), input (command, viewAngles), runtime values
     (framemsec, frametime, playerSpeed, viewForward, viewRight), ground state
     (walking, groundPlane, groundTrace, groundMaterial), ladder state (ladder,
     ladderNormal) and water state (waterLevel as int, waterType).
     @param savefile [EN] Savegame writer. [RU] Объект записи сохранения.
[RU] Save: записывает полное состояние физики игрока в фиксированном порядке:
     состояния current и saved, настройки (walkSpeed, crouchSpeed, maxStepHeight,
     maxJumpHeight, debugLevel), ввод (command, viewAngles), рабочие значения
     (framemsec, frametime, playerSpeed, viewForward, viewRight), состояние земли
     (walking, groundPlane, groundTrace, groundMaterial), лестницы (ladder,
     ladderNormal) и воды (waterLevel как int, waterType).
====================
*/
void idPhysics_Player::Save( idSaveGame *savefile ) const {

	idPhysics_Player_SavePState( savefile, current );
	idPhysics_Player_SavePState( savefile, saved );

	savefile->WriteFloat( walkSpeed );
	savefile->WriteFloat( crouchSpeed );
	savefile->WriteFloat( maxStepHeight );
	savefile->WriteFloat( maxJumpHeight );
	savefile->WriteInt( debugLevel );

	savefile->WriteUsercmd( command );
	savefile->WriteAngles( viewAngles );

	savefile->WriteInt( framemsec );
	savefile->WriteFloat( frametime );
	savefile->WriteFloat( playerSpeed );
	savefile->WriteVec3( viewForward );
	savefile->WriteVec3( viewRight );

	savefile->WriteBool( walking );
	savefile->WriteBool( groundPlane );
	savefile->WriteTrace( groundTrace );
	savefile->WriteMaterial( groundMaterial );

	savefile->WriteBool( ladder );
	savefile->WriteVec3( ladderNormal );

	savefile->WriteInt( (int)waterLevel );
	savefile->WriteInt( waterType );
}

/*
================
idPhysics_Player::Restore
================
*/
/*
====================
[EN] Restore: reads the state written by Save() in exactly the same order.
     Quirk: waterLevel (an enum) is read through an int reference cast
     `(int &)waterLevel`.
     @param savefile [EN] Savegame reader. [RU] Объект чтения сохранения.
[RU] Restore: читает состояние, записанное Save(), ровно в том же порядке.
     Особенность: waterLevel (enum) читается через приведение ссылки к int
     `(int &)waterLevel`.
====================
*/
void idPhysics_Player::Restore( idRestoreGame *savefile ) {

	idPhysics_Player_RestorePState( savefile, current );
	idPhysics_Player_RestorePState( savefile, saved );

	savefile->ReadFloat( walkSpeed );
	savefile->ReadFloat( crouchSpeed );
	savefile->ReadFloat( maxStepHeight );
	savefile->ReadFloat( maxJumpHeight );
	savefile->ReadInt( debugLevel );

	savefile->ReadUsercmd( command );
	savefile->ReadAngles( viewAngles );

	savefile->ReadInt( framemsec );
	savefile->ReadFloat( frametime );
	savefile->ReadFloat( playerSpeed );
	savefile->ReadVec3( viewForward );
	savefile->ReadVec3( viewRight );

	savefile->ReadBool( walking );
	savefile->ReadBool( groundPlane );
	savefile->ReadTrace( groundTrace );
	savefile->ReadMaterial( groundMaterial );

	savefile->ReadBool( ladder );
	savefile->ReadVec3( ladderNormal );

	savefile->ReadInt( (int &)waterLevel );
	savefile->ReadInt( waterType );
}

/*
================
idPhysics_Player::SetPlayerInput
================
*/
/*
====================
[EN] SetPlayerInput: copies the client usercmd and view angles for the next
     physics frame. viewAngles is passed separately because cmd.angles already
     contains delta_angles applied by the client and cannot be used directly on
     the server (original comment).
     @param cmd [EN] usercmd_t: movement axes (-127..127) and buttons. [RU] usercmd_t: оси движения (-127..127) и кнопки.
     @param newViewAngles [EN] Server-side view angles (pitch/yaw/roll, degrees). [RU] Углы обзора сервера (pitch/yaw/roll, градусы).
[RU] SetPlayerInput: копирует клиентский usercmd и углы обзора для следующего
     физического кадра. viewAngles передаются отдельно, потому что cmd.angles уже
     содержит delta_angles, применённые клиентом, и не может использоваться на
     сервере напрямую (комментарий оригинала).
====================
*/
void idPhysics_Player::SetPlayerInput( const usercmd_t &cmd, const idAngles &newViewAngles ) {
	command = cmd;
	viewAngles = newViewAngles;		// can't use cmd.angles cause of the delta_angles
}

/*
================
idPhysics_Player::SetSpeed
================
*/
/*
====================
[EN] SetSpeed: stores walk and crouch speeds used as the playerSpeed base.
     @param newWalkSpeed [EN] Normal walking speed, world units/sec. [RU] Обычная скорость ходьбы, юниты/с.
     @param newCrouchSpeed [EN] Crouched speed, world units/sec. [RU] Скорость в приседе, юниты/с.
[RU] SetSpeed: сохраняет скорости ходьбы и приседа, используемые как база playerSpeed.
====================
*/
void idPhysics_Player::SetSpeed( const float newWalkSpeed, const float newCrouchSpeed ) {
	walkSpeed = newWalkSpeed;
	crouchSpeed = newCrouchSpeed;
}

/*
================
idPhysics_Player::SetMaxStepHeight
================
*/
/*
====================
[EN] SetMaxStepHeight: sets the maximum step-up height used by SlideMove and CheckLadder.
     @param newMaxStepHeight [EN] Step height, world units. [RU] Высота ступени, мировые юниты.
[RU] SetMaxStepHeight: задаёт максимальную высоту шага для SlideMove и CheckLadder.
====================
*/
void idPhysics_Player::SetMaxStepHeight( const float newMaxStepHeight ) {
	maxStepHeight = newMaxStepHeight;
}

/*
================
idPhysics_Player::GetMaxStepHeight
================
*/
/*
====================
[EN] GetMaxStepHeight: returns the current step-up height limit.
     @return [EN] Step height, world units. [RU] Высота ступени, мировые юниты.
[RU] GetMaxStepHeight: возвращает текущий лимит высоты шага.
====================
*/
float idPhysics_Player::GetMaxStepHeight( void ) const {
	return maxStepHeight;
}

/*
================
idPhysics_Player::SetMaxJumpHeight
================
*/
/*
====================
[EN] SetMaxJumpHeight: sets the jump height converted into velocity by CheckJump().
     @param newMaxJumpHeight [EN] Jump height, world units. [RU] Высота прыжка, мировые юниты.
[RU] SetMaxJumpHeight: задаёт высоту прыжка, переводимую в скорость в CheckJump().
====================
*/
void idPhysics_Player::SetMaxJumpHeight( const float newMaxJumpHeight ) {
	maxJumpHeight = newMaxJumpHeight;
}

/*
================
idPhysics_Player::SetMovementType
================
*/
/*
====================
[EN] SetMovementType: changes the movement mode stored in current.movementType.
     @param type [EN] New pmtype_t mode (NORMAL/DEAD/SPECTATOR/FREEZE/NOCLIP). [RU] Новый режим pmtype_t (NORMAL/DEAD/SPECTATOR/FREEZE/NOCLIP).
[RU] SetMovementType: меняет режим движения в current.movementType.
====================
*/
void idPhysics_Player::SetMovementType( const pmtype_t type ) {
	current.movementType = type;
}

/*
================
idPhysics_Player::SetKnockBack
================
*/
/*
====================
[EN] SetKnockBack: starts knockback (PMF_TIME_KNOCKBACK) with the given duration,
     but only if no other timer is active (movementTime == 0). During knockback
     ground friction is skipped and acceleration is air-like (see WalkMove/Friction).
     @param knockBackTime [EN] Duration in milliseconds. [RU] Длительность в миллисекундах.
[RU] SetKnockBack: запускает отбрасывание (PMF_TIME_KNOCKBACK) на заданное время,
     но только если другой таймер не активен (movementTime == 0). Во время
     отбрасывания нет трения земли, а ускорение как в воздухе (см. WalkMove/Friction).
====================
*/
void idPhysics_Player::SetKnockBack( const int knockBackTime ) {
	if ( current.movementTime ) {
		return;
	}
	current.movementFlags |= PMF_TIME_KNOCKBACK;
	current.movementTime = knockBackTime;
}

/*
================
idPhysics_Player::SetDebugLevel
================
*/
/*
====================
[EN] SetDebugLevel: enables/disables debug printf output (allsolid/kickoff/steep).
     @param set [EN] True to enable debug output. [RU] True — включить отладочный вывод.
[RU] SetDebugLevel: включает/выключает отладочный вывод printf (allsolid/kickoff/steep).
====================
*/
void idPhysics_Player::SetDebugLevel( bool set ) {
	debugLevel = set;
}

/*
================
idPhysics_Player::Evaluate
================
*/
/*
====================
[EN] Evaluate: called by the physics owner once per game frame. Resets water
     info, remembers the old origin and unlinks the clip model from the
     collision world. If bound to a master entity (masterEntity != NULL),
     follows the master: origin = masterOrigin + localOrigin * masterAxis,
     relinks the clip model, derives velocity from the origin change divided by
     the frame time, updates masterYaw and masterDeltaYaw (degrees) and returns
     true without running MovePlayer(). Otherwise: ActivateContactEntities(),
     run MovePlayer(timeStepMSec), relink the clip model at the new origin, warn
     if the origin left the world bounds, return true.
     Original quirks: endTimeMSec is unused; the return statement is always true
     (the comparison `current.origin != oldOrigin` is commented out); in the
     master branch no outside-world warning is printed.
     @param timeStepMSec [EN] Frame duration in milliseconds. [RU] Длительность кадра в миллисекундах.
     @param endTimeMSec [EN] Current game time in milliseconds (unused). [RU] Текущее игровое время в мс (не используется).
     @return [EN] Always true. [RU] Всегда true.
[RU] Evaluate: вызывается владельцем физики раз за игровой кадр. Сбрасывает
     информацию о воде, запоминает старый origin и отвязывает clip model от мира
     коллизий. Если игрок привязан к мастеру (masterEntity != NULL), следует за
     ним: origin = masterOrigin + localOrigin * masterAxis, перепривязывает clip
     model, вычисляет скорость как изменение origin, делённое на время кадра,
     обновляет masterYaw и masterDeltaYaw (градусы) и возвращает true без вызова
     MovePlayer(). Иначе: ActivateContactEntities(), MovePlayer(timeStepMSec),
     привязка clip model в новом origin, предупреждение при выходе за границы
     мира, возврат true.
     Особенности оригинала: endTimeMSec не используется; return всегда true
     (сравнение `current.origin != oldOrigin` закомментировано); в ветке мастера
     предупреждение о выходе за мир не печатается.
====================
*/
bool idPhysics_Player::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] Locals: masterOrigin, masterAxis - master's world position and axis
	//      when bound; oldOrigin - origin at the start of the frame.
	// [RU] Локальные: masterOrigin, masterAxis - мировая позиция и базис мастера
	//      при привязке; oldOrigin - origin на начало кадра.
	idVec3 masterOrigin, oldOrigin;
	idMat3 masterAxis;

	waterLevel = WATERLEVEL_NONE;
	waterType = 0;
	oldOrigin = current.origin;

	// [EN] Unlink clip model while the state is being updated; relinked below.
	// [RU] Отвязываем clip model на время обновления состояния; привяжем ниже.
	clipModel->Unlink();

	// [EN] Master-bound branch: position is computed from the master transform;
	//      localOrigin stays in master space. Velocity comes from the actual
	//      origin delta over this frame. Yaw delta is tracked for movers that
	//      rotate their riders (though SetMaster() ignores orientation).
	// [RU] Ветка привязки к мастеру: позиция считается из преобразования мастера;
	//      localOrigin остаётся в системе мастера. Скорость берётся из реального
	//      смещения origin за кадр. Дельта yaw отслеживается для mover'ов,
	//      вращающих пассажиров (хотя SetMaster() игнорирует ориентацию).
	// if bound to a master
	if ( masterEntity ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + current.localOrigin * masterAxis;
		clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );
		// [EN] Derive velocity from origin change / frame time (seconds).
		// [RU] Вычисляем скорость как изменение origin / время кадра (секунды).
		current.velocity = ( current.origin - oldOrigin ) / ( timeStepMSec * 0.001f );
		// [EN] Track master yaw change (degrees): previous yaw -> new yaw -> delta.
		// [RU] Отслеживаем изменение yaw мастера (градусы): прошлый yaw -> новый -> дельта.
		masterDeltaYaw = masterYaw;
		masterYaw = masterAxis[0].ToYaw();
		masterDeltaYaw = masterYaw - masterDeltaYaw;
		return true;
	}

	// [EN] Wake up contact entities then run the full movement step.
	// [RU] Будим контактные сущности и выполняем полный шаг движения.
	ActivateContactEntities();

	idPhysics_Player::MovePlayer( timeStepMSec );

	// [EN] Relink clip model at the final origin so collision queries see the new position.
	// [RU] Привязываем clip model в итоговой позиции, чтобы коллизии видели новое положение.
	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );

	// [EN] Warn (developer/console) if the player left the valid world bounds.
	// [RU] Предупреждаем (developer/консоль), если игрок вышел за допустимые границы мира.
	if ( IsOutsideWorld() ) {
		gameLocal.Warning( "clip model outside world bounds for entity '%s' at (%s)", self->name.c_str(), current.origin.ToString(0) );
	}

	// [EN] Original always reports movement (returns true); the old-origin comparison
	//      is commented out.
	// [RU] Оригинал всегда сообщает о движении (возвращает true); сравнение со старым
	//      origin закомментировано.
	return true; //( current.origin != oldOrigin );
}

/*
================
idPhysics_Player::UpdateTime
================
*/
/*
====================
[EN] UpdateTime: empty override. Player physics has no internal time to update
     (GetTime() reads gameLocal.time directly).
     @param endTimeMSec [EN] Game time in milliseconds (ignored). [RU] Игровое время в мс (игнорируется).
[RU] UpdateTime: пустое переопределение. У физики игрока нет собственного времени
     (GetTime() читает gameLocal.time напрямую).
====================
*/
void idPhysics_Player::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_Player::GetTime
================
*/
/*
====================
[EN] GetTime: returns the current game time, not a physics-internal timestamp.
     @return [EN] gameLocal.time in milliseconds. [RU] gameLocal.time в миллисекундах.
[RU] GetTime: возвращает текущее игровое время, а не внутреннюю метку физики.
====================
*/
int idPhysics_Player::GetTime( void ) const {
	return gameLocal.time;
}

/*
================
idPhysics_Player::GetImpactInfo
================
*/
/*
====================
[EN] GetImpactInfo: fills impactInfo_t for a collision/impulse at a point. The
     player is treated as a point mass: invMass copied from base, inverse
     inertia tensor zeroed, position zeroed, velocity = current.velocity.
     @param id [EN] Clip model/contact id (ignored). [RU] Id clip model/контакта (игнорируется).
     @param point [EN] World impact point (ignored). [RU] Мировая точка удара (игнорируется).
     @param info [EN] Output impact info. [RU] Выходная структура impact info.
[RU] GetImpactInfo: заполняет impactInfo_t для столкновения/импульса в точке.
     Игрок рассматривается как точечная масса: invMass из базового класса,
     обратный тензор инерции обнулён, position обнулён, velocity = current.velocity.
====================
*/
void idPhysics_Player::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	info->invMass = invMass;
	info->invInertiaTensor.Zero();
	info->position.Zero();
	info->velocity = current.velocity;
}

/*
================
idPhysics_Player::ApplyImpulse
================
*/
/*
====================
[EN] ApplyImpulse: changes velocity by impulse * invMass. Application point is
     ignored (no angular effect) and the whole call is ignored in PM_NOCLIP.
     @param id [EN] Clip model/contact id (ignored). [RU] Id clip model/контакта (игнорируется).
     @param point [EN] Application point (ignored). [RU] Точка приложения (игнорируется).
     @param impulse [EN] Impulse vector (mass * units/sec). [RU] Вектор импульса (масса * юниты/с).
[RU] ApplyImpulse: меняет скорость на impulse * invMass. Точка приложения
     игнорируется (без вращения), в PM_NOCLIP вызов полностью игнорируется.
====================
*/
void idPhysics_Player::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
	if ( current.movementType != PM_NOCLIP ) {
		current.velocity += impulse * invMass;
	}
}

/*
================
idPhysics_Player::IsAtRest
================
*/
/*
====================
[EN] IsAtRest: player physics is never considered at rest.
     @return [EN] Always false. [RU] Всегда false.
[RU] IsAtRest: физика игрока никогда не считается находящейся в покое.
====================
*/
bool idPhysics_Player::IsAtRest( void ) const {
	return false;
}

/*
================
idPhysics_Player::GetRestStartTime
================
*/
/*
====================
[EN] GetRestStartTime: sentinel because the player never rests.
     @return [EN] Always -1. [RU] Всегда -1.
[RU] GetRestStartTime: заглушка, так как игрок никогда не находится в покое.
====================
*/
int idPhysics_Player::GetRestStartTime( void ) const {
	return -1;
}

/*
================
idPhysics_Player::SaveState
================
*/
/*
====================
[EN] SaveState: copies current into saved (used for rollback and push delta).
[RU] SaveState: копирует current в saved (для откатов и расчёта толчка).
====================
*/
void idPhysics_Player::SaveState( void ) {
	saved = current;
}

/*
================
idPhysics_Player::RestoreState
================
*/
/*
====================
[EN] RestoreState: copies saved back to current, relinks the clip model at the
     restored origin and refreshes contacts.
[RU] RestoreState: копирует saved обратно в current, привязывает clip model в
     восстановленном origin и обновляет контакты.
====================
*/
void idPhysics_Player::RestoreState( void ) {
	current = saved;

	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );

	EvaluateContacts();
}

/*
================
idPhysics_Player::SetOrigin
================
*/
/*
====================
[EN] SetOrigin: sets a new origin. Stores it in localOrigin; when bound to a
     master, converts it into world space (masterOrigin + newOrigin*masterAxis),
     otherwise stores it directly. Relinks the clip model.
     Original quirk: the clip model is linked with `newOrigin` even in the master
     case, where current.origin differs (likely an original oversight).
     @param newOrigin [EN] New world position, world units. [RU] Новая мировая позиция, юниты.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
[RU] SetOrigin: задаёт новый origin. Сохраняет его в localOrigin; при привязке к
     мастеру переводит в мировое пространство (masterOrigin + newOrigin*masterAxis),
     иначе сохраняет напрямую. Перепривязывает clip model.
     Особенность оригинала: clip model привязывается к `newOrigin` даже в случае
     мастера, где current.origin отличается (похоже на недоработку оригинала).
====================
*/
void idPhysics_Player::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] Locals: masterOrigin, masterAxis - master transform when bound.
	// [RU] Локальные: masterOrigin, masterAxis - преобразование мастера при привязке.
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

	clipModel->Link( gameLocal.clip, self, 0, newOrigin, clipModel->GetAxis() );
}

/*
================
idPhysics_Player::GetOrigin
================
*/
/*
====================
[EN] PlayerGetOrigin: returns the live origin. Despite the original block label
     saying GetOrigin, the function is PlayerGetOrigin (see header comment
     "!= GetOrigin") to avoid hiding idPhysics::GetOrigin().
     @return [EN] Const reference to current.origin. [RU] Const-ссылка на current.origin.
[RU] PlayerGetOrigin: возвращает текущий origin. Несмотря на заголовок блока
     GetOrigin, функция называется PlayerGetOrigin (см. комментарий в .h
     "!= GetOrigin"), чтобы не скрывать idPhysics::GetOrigin().
====================
*/
const idVec3 & idPhysics_Player::PlayerGetOrigin( void ) const {
	return current.origin;
}

/*
================
idPhysics_Player::SetAxis
================
*/
/*
====================
[EN] SetAxis: relinks the clip model with a new orientation; the axis is not
     stored in player state (the next Relink/Evaluate uses clipModel->GetAxis()).
     @param newAxis [EN] New 3x3 orientation matrix. [RU] Новая матрица ориентации 3x3.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
[RU] SetAxis: перепривязывает clip model с новой ориентацией; ось не хранится в
     состоянии игрока (следующая привязка/Evaluate берёт clipModel->GetAxis()).
====================
*/
void idPhysics_Player::SetAxis( const idMat3 &newAxis, int id ) {
	clipModel->Link( gameLocal.clip, self, 0, clipModel->GetOrigin(), newAxis );
}

/*
================
idPhysics_Player::Translate
================
*/
/*
====================
[EN] Translate: adds translation to both localOrigin and origin (for a
     master-bound player this simply moves both; original behavior) and relinks
     the clip model at the new origin.
     @param translation [EN] Offset in world units. [RU] Смещение в мировых юнитах.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
[RU] Translate: прибавляет translation и к localOrigin, и к origin (для игрока,
     привязанного к мастеру, просто двигает оба; так в оригинале) и перепривязывает
     clip model в новом origin.
====================
*/
void idPhysics_Player::Translate( const idVec3 &translation, int id ) {

	current.localOrigin += translation;
	current.origin += translation;

	clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );
}

/*
================
idPhysics_Player::Rotate
================
*/
/*
====================
[EN] Rotate: rotates current.origin by the rotation; if bound to a master,
     recomputes localOrigin in master space, otherwise localOrigin = origin.
     Relinks the clip model with its axis multiplied by rotation.ToMat3().
     @param rotation [EN] Rotation (axis, angle in degrees, origin). [RU] Вращение (ось, угол в градусах, центр).
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
[RU] Rotate: поворачивает current.origin заданным вращением; при привязке к
     мастеру пересчитывает localOrigin в системе мастера, иначе localOrigin = origin.
     Перепривязывает clip model с осью, умноженной на rotation.ToMat3().
====================
*/
void idPhysics_Player::Rotate( const idRotation &rotation, int id ) {
	// [EN] Locals: masterOrigin, masterAxis - master transform when bound.
	// [RU] Локальные: masterOrigin, masterAxis - преобразование мастера при привязке.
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
}

/*
================
idPhysics_Player::SetLinearVelocity
================
*/
/*
====================
[EN] SetLinearVelocity: replaces current.velocity directly.
     @param newLinearVelocity [EN] New velocity, world units/sec. [RU] Новая скорость, мировые юниты/с.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
[RU] SetLinearVelocity: напрямую заменяет current.velocity.
====================
*/
void idPhysics_Player::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
	current.velocity = newLinearVelocity;
}

/*
================
idPhysics_Player::GetLinearVelocity
================
*/
/*
====================
[EN] GetLinearVelocity: returns current velocity.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
     @return [EN] Const reference to current.velocity, units/sec. [RU] Const-ссылка на current.velocity, юниты/с.
[RU] GetLinearVelocity: возвращает текущую скорость.
====================
*/
const idVec3 &idPhysics_Player::GetLinearVelocity( int id ) const {
	return current.velocity;
}

/*
================
idPhysics_Player::SetPushed
================
*/
/*
====================
[EN] SetPushed: called after the player was displaced by pushing/pusher logic.
     Computes the average velocity of that displacement as
     (current.origin - saved.origin) / (deltaTime * M_MS2SEC) (deltaTime is in
     milliseconds), removes any downward push component along gravityNormal
     (d > 0 means down since gravityNormal points down), and accumulates the
     result into current.pushVelocity. Original assumes deltaTime > 0.
     @param deltaTime [EN] Time over which the push happened, milliseconds. [RU] Время толчка в миллисекундах.
[RU] SetPushed: вызывается после смещения игрока системой толкания/pusher'ами.
     Вычисляет среднюю скорость смещения как
     (current.origin - saved.origin) / (deltaTime * M_MS2SEC) (deltaTime в
     миллисекундах), убирает нисходящую компоненту толчка вдоль gravityNormal
     (d > 0 означает «вниз», т.к. gravityNormal смотрит вниз) и накапливает
     результат в current.pushVelocity. Оригинал предполагает deltaTime > 0.
====================
*/
void idPhysics_Player::SetPushed( int deltaTime ) {
	// [EN] Locals: velocity - push velocity derived from displacement; d - its
	//      component along gravityNormal.
	// [RU] Локальные: velocity - скорость толчка из смещения; d - её компонента
	//      вдоль gravityNormal.
	idVec3 velocity;
	float d;

	// [EN] Velocity with which the player was pushed (average over deltaTime).
	// [RU] Скорость, с которой игрока толкнули (средняя за deltaTime).
	// velocity with which the player is pushed
	velocity = ( current.origin - saved.origin ) / ( deltaTime * idMath::M_MS2SEC );

	// [EN] Remove any velocity component in the gravity direction (downward push):
	//      a positive dot with gravityNormal means moving along gravity.
	// [RU] Убираем компоненту скорости вдоль гравитации (толчок вниз):
	//      положительное скалярное произведение с gravityNormal = движение по гравитации.
	// remove any downward push velocity
	d = velocity * gravityNormal;
	if ( d > 0.0f ) {
		velocity -= d * gravityNormal;
	}

	current.pushVelocity += velocity;
}

/*
================
idPhysics_Player::GetPushedLinearVelocity
================
*/
/*
====================
[EN] GetPushedLinearVelocity: returns accumulated pusher velocity.
     @param id [EN] Clip model id (ignored). [RU] Id clip model (игнорируется).
     @return [EN] Const reference to current.pushVelocity, units/sec. [RU] Const-ссылка на current.pushVelocity, юниты/с.
[RU] GetPushedLinearVelocity: возвращает накопленную скорость от толкателей.
====================
*/
const idVec3 &idPhysics_Player::GetPushedLinearVelocity( const int id ) const {
	return current.pushVelocity;
}

/*
================
idPhysics_Player::ClearPushedVelocity
================
*/
/*
====================
[EN] ClearPushedVelocity: zeroes current.pushVelocity.
[RU] ClearPushedVelocity: обнуляет current.pushVelocity.
====================
*/
void idPhysics_Player::ClearPushedVelocity( void ) {
	current.pushVelocity.Zero();
}

/*
================
idPhysics_Player::SetMaster

  the binding is never orientated
================
*/
/*
====================
[EN] SetMaster: binds/unbinds the player to a master entity (e.g. a mover).
     Binding (master != NULL): if not bound yet, converts world origin into the
     master's local space: localOrigin = (origin - masterOrigin) *
     masterAxis.Transpose(); stores masterEntity and masterYaw (degrees). Clears
     contacts (ClearContacts()) even if already bound.
     Unbinding (master == NULL): just clears masterEntity; localOrigin is NOT
     converted back to world space (original behavior).
     Original notes: the binding is never orientated; the `orientated` parameter
     is unused. Original block comment says "the binding is never orientated".
     @param master [EN] Master entity or NULL to unbind. [RU] Сущность-мастер или NULL для отвязки.
     @param orientated [EN] Unused (binding never rotates). [RU] Не используется (привязка не вращает).
[RU] SetMaster: привязывает/отвязывает игрока к сущности-мастеру (например, mover'у).
     Привязка (master != NULL): если ещё не привязан, переводит мировой origin в
     локальное пространство мастера: localOrigin = (origin - masterOrigin) *
     masterAxis.Transpose(); сохраняет masterEntity и masterYaw (градусы). Очищает
     контакты (ClearContacts()) даже если уже был привязан.
     Отвязка (master == NULL): просто обнуляет masterEntity; localOrigin НЕ
     переводится обратно в мировое пространство (так в оригинале).
     Примечания оригинала: привязка никогда не ориентируется; параметр
     `orientated` не используется. Оригинальный комментарий блока гласит
     "the binding is never orientated".
====================
*/
void idPhysics_Player::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] Locals: masterOrigin, masterAxis - master transform used when binding.
	// [RU] Локальные: masterOrigin, masterAxis - преобразование мастера при привязке.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	if ( master ) {
		if ( !masterEntity ) {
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
		}
	}
}

/*
====================
[EN] Network snapshot quantization constants (delta snapshot compression):
     - PLAYER_VELOCITY_MAX: max velocity magnitude represented, 4000 units/sec;
     - PLAYER_VELOCITY_TOTAL_BITS: total bits per velocity component (16);
     - PLAYER_VELOCITY_EXPONENT_BITS: bits for the float exponent, derived from
       BitsForInteger(BitsForFloat(PLAYER_VELOCITY_MAX)) + 1 (original formula);
     - PLAYER_VELOCITY_MANTISSA_BITS: remaining bits for the mantissa
       (total - 1 sign - exponent bits);
     - PLAYER_MOVEMENT_TYPE_BITS: bits for movementType (3 bits, holds 0..7);
     - PLAYER_MOVEMENT_FLAGS_BITS: bits for movementFlags (8 bits, holds all
       PMF_* bits up to 128).
[RU] Константы квантования сетевых снимков (сжатие дельта-снимков):
     - PLAYER_VELOCITY_MAX: максимальный модуль скорости, 4000 юнитов/с;
     - PLAYER_VELOCITY_TOTAL_BITS: всего бит на компоненту скорости (16);
     - PLAYER_VELOCITY_EXPONENT_BITS: биты экспоненты float, из формулы
       BitsForInteger(BitsForFloat(PLAYER_VELOCITY_MAX)) + 1 (формула оригинала);
     - PLAYER_VELOCITY_MANTISSA_BITS: оставшиеся биты мантиссы
       (всего - 1 знак - биты экспоненты);
     - PLAYER_MOVEMENT_TYPE_BITS: биты для movementType (3 бита, 0..7);
     - PLAYER_MOVEMENT_FLAGS_BITS: биты для movementFlags (8 бит, вмещают все
       биты PMF_* до 128).
====================
*/
const float	PLAYER_VELOCITY_MAX				= 4000;
const int	PLAYER_VELOCITY_TOTAL_BITS		= 16;
const int	PLAYER_VELOCITY_EXPONENT_BITS	= idMath::BitsForInteger( idMath::BitsForFloat( PLAYER_VELOCITY_MAX ) ) + 1;
const int	PLAYER_VELOCITY_MANTISSA_BITS	= PLAYER_VELOCITY_TOTAL_BITS - 1 - PLAYER_VELOCITY_EXPONENT_BITS;
const int	PLAYER_MOVEMENT_TYPE_BITS		= 3;
const int	PLAYER_MOVEMENT_FLAGS_BITS		= 8;

/*
================
idPhysics_Player::WriteToSnapshot
================
*/
/*
====================
[EN] WriteToSnapshot: writes current state into a network snapshot delta.
     Layout (in order): origin x,y,z as full floats; velocity x,y,z with
     exponent/mantissa quantization; localOrigin x,y,z as deltas from origin;
     pushVelocity x,y,z as quantized deltas from 0; stepUp as delta from 0;
     movementType in PLAYER_MOVEMENT_TYPE_BITS bits; movementFlags in
     PLAYER_MOVEMENT_FLAGS_BITS bits; movementTime as delta long from 0.
     @param msg [EN] Bit message delta writer. [RU] Объект записи дельта-сообщения.
[RU] WriteToSnapshot: записывает текущее состояние в дельту сетевого снимка.
     Порядок: origin x,y,z полными float; velocity x,y,z с квантованием
     экспонента/мантисса; localOrigin x,y,z как дельты от origin; pushVelocity
     x,y,z как квантованные дельты от 0; stepUp как дельта от 0; movementType в
     PLAYER_MOVEMENT_TYPE_BITS битах; movementFlags в PLAYER_MOVEMENT_FLAGS_BITS
     битах; movementTime как delta long от 0.
====================
*/
void idPhysics_Player::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteFloat( current.origin[0] );
	msg.WriteFloat( current.origin[1] );
	msg.WriteFloat( current.origin[2] );
	msg.WriteFloat( current.velocity[0], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteFloat( current.velocity[1], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteFloat( current.velocity[2], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( current.origin[0], current.localOrigin[0] );
	msg.WriteDeltaFloat( current.origin[1], current.localOrigin[1] );
	msg.WriteDeltaFloat( current.origin[2], current.localOrigin[2] );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[0], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[1], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.pushVelocity[2], PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	msg.WriteDeltaFloat( 0.0f, current.stepUp );
	msg.WriteBits( current.movementType, PLAYER_MOVEMENT_TYPE_BITS );
	msg.WriteBits( current.movementFlags, PLAYER_MOVEMENT_FLAGS_BITS );
	msg.WriteDeltaLong( 0, current.movementTime );
}

/*
================
idPhysics_Player::ReadFromSnapshot
================
*/
/*
====================
[EN] ReadFromSnapshot: reads the fields written by WriteToSnapshot in the same
     order into current, then relinks the clip model at the received origin if a
     clip model exists.
     @param msg [EN] Bit message delta reader. [RU] Объект чтения дельта-сообщения.
[RU] ReadFromSnapshot: читает в current поля, записанные WriteToSnapshot, в том же
     порядке, затем при наличии clip model перепривязывает её в полученном origin.
====================
*/
void idPhysics_Player::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	current.origin[0] = msg.ReadFloat();
	current.origin[1] = msg.ReadFloat();
	current.origin[2] = msg.ReadFloat();
	current.velocity[0] = msg.ReadFloat( PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.velocity[1] = msg.ReadFloat( PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.velocity[2] = msg.ReadFloat( PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.localOrigin[0] = msg.ReadDeltaFloat( current.origin[0] );
	current.localOrigin[1] = msg.ReadDeltaFloat( current.origin[1] );
	current.localOrigin[2] = msg.ReadDeltaFloat( current.origin[2] );
	current.pushVelocity[0] = msg.ReadDeltaFloat( 0.0f, PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[1] = msg.ReadDeltaFloat( 0.0f, PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.pushVelocity[2] = msg.ReadDeltaFloat( 0.0f, PLAYER_VELOCITY_EXPONENT_BITS, PLAYER_VELOCITY_MANTISSA_BITS );
	current.stepUp = msg.ReadDeltaFloat( 0.0f );
	current.movementType = msg.ReadBits( PLAYER_MOVEMENT_TYPE_BITS );
	current.movementFlags = msg.ReadBits( PLAYER_MOVEMENT_FLAGS_BITS );
	current.movementTime = msg.ReadDeltaLong( 0 );

	// [EN] Keep the collision shape in sync with the received origin.
	// [RU] Синхронизируем форму столкновений с полученным origin.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, clipModel->GetAxis() );
	}
}

