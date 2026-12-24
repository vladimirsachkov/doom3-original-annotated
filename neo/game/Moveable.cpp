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
[EN] File overview (Moveable.cpp): implementations of physics-driven movable
     objects built on idPhysics_RigidBody.
       - idMoveable: generic rigid body (crates, barrels, debris). Spawn()
         builds a trace model and sets mass, friction, bounce, contents, damage
         and respawn/death flags; Collide() plays bounce sounds, impact damage
         and collision fx with time throttles; Killed() swaps to the broken
         model and activates targets; Event_Activate() re-shows the body and
         applies initial velocity/angular velocity or an initial spline path.
         Save()/Restore() and snapshots preserve physics state for saves/network.
       - idBarrel: idMoveable that fakes rolling of a cylindrical barrel by
         accumulating a visual-only extra rotation about the barrel axis in
         BarrelThink() and returning it from GetPhysicsToVisualTransform().
       - idExplodingBarrel: idBarrel that can burn for a fuse time, then
         explode: hides itself, applies radius splash damage, plays explosion
         effects, spawns debris, optionally respawns in place and activates
         targets. Think() updates burning light/smoke; network events replicate
         the explosion effects to clients.
[RU] Обзор файла (Moveable.cpp): реализации движимых объектов на физике
     твёрдого тела idPhysics_RigidBody.
       - idMoveable: обычное твёрдое тело (ящики, бочки, обломки). Spawn()
         строит trace-модель и задаёт массу, трение, упругость, содержимое,
         урон и флаги респауна/смерти; Collide() проигрывает звук отскока,
         наносит урон при ударе и запускает fx столкновения с ограничением
         частоты; Killed() меняет модель на сломанную и активирует цели;
         Event_Activate() снова показывает тело и применяет начальную скорость/
         угловую скорость или начальный сплайн-путь. Save()/Restore() и
         снапшоты сохраняют физику для сохранений/сети.
       - idBarrel: idMoveable, имитирующий качение цилиндрической бочки:
         накапливает только визуальный дополнительный поворот вокруг оси
         бочки в BarrelThink() и отдаёт его из GetPhysicsToVisualTransform().
       - idExplodingBarrel: idBarrel, который может гореть заданное время,
         затем взорваться: скрывается, наносит радиусный урон, запускает
         эффекты взрыва, создаёт обломки, при необходимости возрождается на
         месте и активирует цели. Think() обновляет свет/дым горения; сетевые
         события повторяют эффекты взрыва на клиентах.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: idEntity, gameLocal, physics/clip, render world, script and sound APIs used by moveables. / [RU] Главный заголовок игры: idEntity, gameLocal, физика/клип, мир рендера, скрипты и звук для движимых объектов.
#include "Game_local.h"

/*
[EN] Section: idMoveable - base physics-driven moveable entity.
[RU] Раздел: idMoveable - базовый движимый объект на физике твёрдого тела.
*/
/*
===============================================================================

  idMoveable

===============================================================================
*/

// [EN] Event definition EV_BecomeNonSolid ("becomeNonSolid"): switches the moveable to non-solid contents (corpse/render model) so characters pass through but bullets still hit. / [RU] Определение события EV_BecomeNonSolid ("becomeNonSolid"): переводит объект в не-твёрдое содержимое (труп/модель рендера), персонажи проходят сквозь, пули ещё попадают.
const idEventDef EV_BecomeNonSolid( "becomeNonSolid" );
// [EN] Event definition EV_SetOwnerFromSpawnArgs ("<setOwnerFromSpawnArgs>"): deferred event that reads spawnarg "owner" and sends EV_SetOwner to this entity. / [RU] Определение события EV_SetOwnerFromSpawnArgs ("<setOwnerFromSpawnArgs>"): отложенное событие, читающее spawnarg "owner" и отправляющее EV_SetOwner этой сущности.
const idEventDef EV_SetOwnerFromSpawnArgs( "<setOwnerFromSpawnArgs>" );
// [EN] Event definition EV_IsAtRest ("isAtRest", returns 'd' double/int-like value): script queries whether the rigid body is sleeping, returning IsAtRest() via idThread::ReturnInt. / [RU] Определение события EV_IsAtRest ("isAtRest", возвращает 'd'): скрипт узнаёт, спит ли тело, ответ IsAtRest() через idThread::ReturnInt.
const idEventDef EV_IsAtRest( "isAtRest", NULL, 'd' );
// [EN] Event definition EV_EnableDamage ("enableDamage", argument 'f' float): turns collision impact damage on/off (or schedules delayed revert via EnableDamage). / [RU] Определение события EV_EnableDamage ("enableDamage", аргумент 'f' float): включает/выключает урон при столкновениях (или отложенный возврат через EnableDamage).
const idEventDef EV_EnableDamage( "enableDamage", "f" );

/*
=============================================================================
[EN] idMoveable class registration and event table. idMoveable extends
     idEntity with a rigid-body physics object, impact damage, breakable model
     ("broken"/"health"), bounce/impact fx and script events. Its gameplay role
     is to be thrown/pushed/destroyed (barrels, crates, debris, physics props).
[RU] Регистрация класса idMoveable и таблица событий. idMoveable расширяет
     idEntity физическим объектом твёрдого тела, уроном при ударе, ломаемой
     моделью ("broken"/"health"), звуком/fx удара и скриптовыми событиями.
     Игровая роль — брошенные/толкаемые/разрушаемые объекты (бочки, ящики,
     обломки, физический реквизит).
=============================================================================
*/
// [EN] Register idMoveable as subclass of idEntity in the runtime class system. / [RU] Зарегистрировать idMoveable как наследника idEntity в системе классов.
CLASS_DECLARATION( idEntity, idMoveable )
	// [EN] Map EV_Activate to Event_Activate (show/activate body and apply initial velocity/spline). / [RU] Связать EV_Activate с Event_Activate (показать/активировать тело и применить начальную скорость/сплайн).
	EVENT( EV_Activate,					idMoveable::Event_Activate )
	// [EN] Map EV_BecomeNonSolid to Event_BecomeNonSolid. / [RU] Связать EV_BecomeNonSolid с Event_BecomeNonSolid.
	EVENT( EV_BecomeNonSolid,			idMoveable::Event_BecomeNonSolid )
	// [EN] Map EV_SetOwnerFromSpawnArgs to Event_SetOwnerFromSpawnArgs. / [RU] Связать EV_SetOwnerFromSpawnArgs с Event_SetOwnerFromSpawnArgs.
	EVENT( EV_SetOwnerFromSpawnArgs,	idMoveable::Event_SetOwnerFromSpawnArgs )
	// [EN] Map EV_IsAtRest to Event_IsAtRest (script rest query). / [RU] Связать EV_IsAtRest с Event_IsAtRest (скриптовый запрос покоя).
	EVENT( EV_IsAtRest,					idMoveable::Event_IsAtRest )
	// [EN] Map EV_EnableDamage to Event_EnableDamage (delayed damage toggle). / [RU] Связать EV_EnableDamage с Event_EnableDamage (отложенное переключение урона).
	EVENT( EV_EnableDamage,				idMoveable::Event_EnableDamage )
// [EN] Close idMoveable event table. / [RU] Закрыть таблицу событий idMoveable.
END_CLASS


// [EN] Minimum impact speed along contact normal (80 units/s) that starts bounce sound calculation; below it no bounce sound plays. / [RU] Минимальная скорость удара по нормали (80 юнитов/с), с которой считается звук отскока; ниже звук не играет.
static const float BOUNCE_SOUND_MIN_VELOCITY	= 80.0f;
// [EN] Maximum reference impact speed (200 units/s): at or above it bounce sound volume scale is clamped to 1.0. / [RU] Максимальная опорная скорость удара (200 юнитов/с): при ней и выше громкость отскока ограничивается 1.0.
static const float BOUNCE_SOUND_MAX_VELOCITY	= 200.0f;

/*
================
idMoveable::idMoveable
================
*/
/*
================
[EN] idMoveable::idMoveable: constructor. Sets default impact thresholds
     (minDamageVelocity 100, maxDamageVelocity 200), zeroes throttling timers
     (nextCollideFxTime/nextDamageTime/nextSoundTime), no initial spline,
     zero spline direction and all behavior flags false (explode,
     unbindOnDeath, allowStep, canDamage). Spawn() later reads spawnargs and
     sets up physics; initial state affects gameplay before first Spawn.
[RU] idMoveable::idMoveable: конструктор. Ставит пороги урона по умолчанию
     (minDamageVelocity 100, maxDamageVelocity 200), обнуляет таймеры
     ограничений (nextCollideFxTime/nextDamageTime/nextSoundTime), нет
     начального сплайна, нулевое направление сплайна и все флаги поведения
     false (explode, unbindOnDeath, allowStep, canDamage). Spawn() позже читает
     spawnargs и настраивает физику; состояние влияет на игру до первого Spawn.
================
*/
idMoveable::idMoveable( void ) {
	// [EN] Default minimum impact speed (100 units/s) for impact damage; overwritten from spawnarg "minDamageVelocity". / [RU] Минимальная скорость удара по умолчанию (100 ед/с) для урона; перезаписывается из "minDamageVelocity".
	minDamageVelocity	= 100.0f;
	// [EN] Default maximum impact speed (200 units/s) for damage scale 1.0; overwritten from spawnarg "maxDamageVelocity". / [RU] Максимальная скорость (200 ед/с) для масштаба урона 1.0; перезаписывается из "maxDamageVelocity".
	maxDamageVelocity	= 200.0f;
	// [EN] No collision fx spawned yet; earliest time for fx throttling. / [RU] Эффект столкновения ещё не создавался; earliest время для ограничения fx.
	nextCollideFxTime	= 0;
	// [EN] Impact damage allowed immediately (timestamp 0); later set to time+1000 after a hit. / [RU] Урон при ударе разрешён сразу (время 0); после удара ставится time+1000.
	nextDamageTime		= 0;
	// [EN] Bounce sound allowed immediately (timestamp 0); later set to time+500 after playing. / [RU] Звук отскока разрешён сразу (время 0); после проигрывания ставится time+500.
	nextSoundTime		= 0;
	// [EN] No initial spline path attached until InitInitialSpline()/GetSpline(). / [RU] Начальный сплайн-путь отсутствует до InitInitialSpline()/GetSpline().
	initialSpline		= NULL;
	// [EN] Initial spline tangent direction is zero (filled when a spline starts). / [RU] Начальное направление касательной сплайна нулевое (заполняется при старте сплайна).
	initialSplineDir	= vec3_zero;
	// [EN] Do not auto-remove/explode after death by default. / [RU] Не удалять/взрывать автоматически после смерти по умолчанию.
	explode				= false;
	// [EN] Do not unbind from master on death by default. / [RU] Не отвязываться от мастера при смерти по умолчанию.
	unbindOnDeath		= false;
	// [EN] Monsters may not step on this moveable by default (Spawn sets default 1). / [RU] Монстры не могут наступать на объект по умолчанию (Spawn ставит 1).
	allowStep			= false;
	// [EN] Impact damage disabled until Spawn configures it (unless "damageWhenActive"). / [RU] Урон при ударе выключен до настройки в Spawn (если не "damageWhenActive").
	canDamage			= false;
}

/*
================
idMoveable::~idMoveable
================
*/
/*
================
[EN] idMoveable::~idMoveable: destructor. Deletes the optional initial spline
     curve and clears the pointer. No direct gameplay action beyond freeing
     owned memory when the entity is removed.
[RU] idMoveable::~idMoveable: деструктор. Удаляет необязательный начальный
     сплайн и обнуляет указатель. Прямого игрового действия нет — только
     освобождение памяти при удалении сущности.
================
*/
idMoveable::~idMoveable( void ) {
	// [EN] Free the owned initial spline curve if any. / [RU] Освободить принадлежащий объекту начальный сплайн, если он есть.
	delete initialSpline;
	// [EN] Clear spline pointer after deletion. / [RU] Обнулить указатель сплайна после удаления.
	initialSpline = NULL;
}

/*
================
idMoveable::Spawn
================
*/
/*
================
[EN] idMoveable::Spawn: builds the moveable's rigid-body physics and reads
     spawnargs. Clip model comes from "clipmodel" or falls back to "model"
     (visual model) via collisionModelManager->TrmFromModel; "clipshrink"
     shrinks it by clipShrink*CM_CLIP_EPSILON. Rigid-body settings: density
     (default 0.5, clamped 0.001..1000), friction (0.05, 0..1), bouncyness
     (0.6, 0..1), mass (10), explode, unbindondeath, fx_collide, health (0),
     broken model (validated if health>0), def_damage, damageWhenActive
     (disables impact damage when true), min/maxDamageVelocity, "nodrop"
     (PutToRest instead of DropToFloor), "noimpact"/"notPushable"
     (DisableImpact), "nonsolid" (BecomeNonSolid) and allowStep (default 1).
     Sets CONTENTS_SOLID, clip mask for solid/body/corpse/moveable clips and
     queues EV_SetOwnerFromSpawnArgs for the next frame. Defines how heavy,
     bouncy, breakable and damaging the object is in gameplay.
[RU] idMoveable::Spawn: строит физику твёрдого тела и читает spawnargs.
     Клип-модель берётся из "clipmodel" или из "model" (визуальная модель)
     через collisionModelManager->TrmFromModel; "clipshrink" сжимает её на
     clipShrink*CM_CLIP_EPSILON. Настройки тела: density (0.5, в пределах
     0.001..1000), friction (0.05, 0..1), bouncyness (0.6, 0..1), mass (10),
     explode, unbindondeath, fx_collide, health (0), модель поломки
     (проверяется при health>0), def_damage, damageWhenActive (выключает урон
     при ударе), min/maxDamageVelocity, "nodrop" (PutToRest вместо
     DropToFloor), "noimpact"/"notPushable" (DisableImpact), "nonsolid"
     (BecomeNonSolid) и allowStep (по умолчанию 1). Ставит CONTENTS_SOLID,
     маску клипа для solid/body/corpse/moveable и ставит в очередь
     EV_SetOwnerFromSpawnArgs на следующий кадр. Задаёт, насколько объект
     тяжёлый, упругий, ломкий и опасный в игре.
================
*/
void idMoveable::Spawn( void ) {
	// [EN] Local trace model: convex hull decomposition of the collision model for physics. / [RU] Локальная trace-модель: выпуклое разложение клип-модели для физики.
	idTraceModel trm;
	// [EN] Local floats: physics material properties and mass read from spawnargs. / [RU] Локальные float: физические свойства материала и масса из spawnargs.
	float density, friction, bouncyness, mass;
	// [EN] Local int: clip model shrink amount in CM_CLIP_EPSILON units. / [RU] Локальный int: величина сжатия клип-модели в единицах CM_CLIP_EPSILON.
	int clipShrink;
	// [EN] Local string: name of model/clipmodel used to build collision trace model. / [RU] Локальная строка: имя модели/клип-модели для построения trace-модели.
	idStr clipModelName;

	// check if a clip model is set
	// [EN] Existing comment translated: check whether a dedicated "clipmodel" spawnarg is set; yes/no decides whether visual "model" is used. / [RU] Перевод комментария: проверить, задан ли отдельный "clipmodel"; от этого зависит, брать ли визуальную "model".
	spawnArgs.GetString( "clipmodel", "", clipModelName );
	// [EN] Empty clipmodel name? / [RU] Имя клип-модели пустое?
	if ( !clipModelName[0] ) {
		// [EN] No dedicated clip model: use the visual model's name (existing inline comment: "use the visual model") as the collision model. / [RU] Отдельной клип-модели нет: взять имя визуальной модели (комментарий в строке: "use the visual model") как модель столкновений.
		clipModelName = spawnArgs.GetString( "model" );		// use the visual model
	}

	// [EN] Convert the model file into a trace model; failure is fatal for this entity. / [RU] Преобразовать файл модели в trace-модель; ошибка фатальна для сущности.
	if ( !collisionModelManager->TrmFromModel( clipModelName, trm ) ) {
		// [EN] Fatal error with entity name and model path (then return for compiler-only safety). / [RU] Фатальная ошибка с именем сущности и путём модели (далее return для формальности).
		gameLocal.Error( "idMoveable '%s': cannot load collision model %s", name.c_str(), clipModelName.c_str() );
		// [EN] Return after fatal error (gameLocal.Error does not return in normal runs). / [RU] Выход после фатальной ошибки (в обычном запуске gameLocal.Error не возвращает управление).
		return;
	}

	// if the model should be shrinked
	// [EN] Existing comment "if the model should be shrinked" translated: read "clipshrink" offset used to inset collision hull. / [RU] Перевод комментария «if the model should be shrinked»: прочитать "clipshrink" для сжатия коллизионного корпуса.
	clipShrink = spawnArgs.GetInt( "clipshrink" );
	// [EN] Non-zero shrink requested? / [RU] Запрошено ненулевое сжатие?
	if ( clipShrink != 0 ) {
		// [EN] Shrink trace model vertices inward by clipShrink collision epsilon steps. / [RU] Сжать вершины trace-модели внутрь на clipShrink шагов эпсилона столкновений.
		trm.Shrink( clipShrink * CM_CLIP_EPSILON );
	}

	// get rigid body properties
	// [EN] Existing comment "get rigid body properties" translated: read density (default 0.5) from spawnargs. / [RU] Перевод комментария «get rigid body properties»: прочитать плотность density (по умолчанию 0.5).
	spawnArgs.GetFloat( "density", "0.5", density );
	// [EN] Clamp density to safe range 0.001..1000 so mass calculations stay stable. / [RU] Ограничить плотность безопасным диапазоном 0.001..1000 для стабильной массы.
	density = idMath::ClampFloat( 0.001f, 1000.0f, density );
	// [EN] Read surface friction (default 0.05). / [RU] Прочитать трение поверхности (по умолчанию 0.05).
	spawnArgs.GetFloat( "friction", "0.05", friction );
	// [EN] Clamp friction to 0..1. / [RU] Ограничить трение диапазоном 0..1.
	friction = idMath::ClampFloat( 0.0f, 1.0f, friction );
	// [EN] Read bounciness/elasticity (default 0.6). / [RU] Прочитать упругость bouncyness (по умолчанию 0.6).
	spawnArgs.GetFloat( "bouncyness", "0.6", bouncyness );
	// [EN] Clamp bounciness to 0..1. / [RU] Ограничить упругость диапазоном 0..1.
	bouncyness = idMath::ClampFloat( 0.0f, 1.0f, bouncyness );
	// [EN] Read "explode" flag (auto-remove after death when no broken model). / [RU] Прочитать флаг "explode" (автоудаление после смерти без broken-модели).
	explode = spawnArgs.GetBool( "explode" );
	// [EN] Read "unbindondeath" flag (detach from bind master on death). / [RU] Прочитать флаг "unbindondeath" (отвязка от мастера при смерти).
	unbindOnDeath = spawnArgs.GetBool( "unbindondeath" );

	// [EN] Read collision effect name ("fx_collide") and reset its throttle timestamp. / [RU] Прочитать имя эффекта столкновения ("fx_collide") и сбросить его таймер.
	fxCollide = spawnArgs.GetString( "fx_collide" );
	// [EN] Allow collision effect immediately. / [RU] Разрешить эффект столкновения сразу.
	nextCollideFxTime = 0;

	// [EN] Enable damage handling on this entity (it can be hurt/killed). / [RU] Включить обработку урона сущностью (её можно ранить/убить).
	fl.takedamage = true;
	// [EN] Read impact damage definition name ("def_damage", empty = none). / [RU] Прочитать имя определения урона при ударе ("def_damage", пусто = нет).
	damage = spawnArgs.GetString( "def_damage", "" );
	// [EN] If "damageWhenActive" is true, impact damage starts disabled until activated/enabled; otherwise enabled immediately. / [RU] Если "damageWhenActive" истинен, урон при ударе выключен до активации/enable; иначе включён сразу.
	canDamage = spawnArgs.GetBool( "damageWhenActive" ) ? false : true;
	// [EN] Read minimum impact speed for damage (default 100). / [RU] Прочитать минимальную скорость удара для урона (по умолчанию 100).
	minDamageVelocity = spawnArgs.GetFloat( "minDamageVelocity", "100" );
	// [EN] Read maximum impact speed for full damage scale (default 200). / [RU] Прочитать максимальную скорость для полного масштаба урона (по умолчанию 200).
	maxDamageVelocity = spawnArgs.GetFloat( "maxDamageVelocity", "200" );
	// [EN] Impact damage allowed immediately. / [RU] Урон при ударе разрешён сразу.
	nextDamageTime = 0;
	// [EN] Bounce sound allowed immediately. / [RU] Звук отскока разрешён сразу.
	nextSoundTime = 0;

	// [EN] Read health (default 0 = indestructible/does not use health). / [RU] Прочитать здоровье health (0 = неразрушаемый/без здоровья).
	health = spawnArgs.GetInt( "health", "0" );
	// [EN] Read model shown after destruction ("broken", empty = keep model). / [RU] Прочитать модель после разрушения ("broken", пусто = оставить модель).
	spawnArgs.GetString( "broken", "", brokenModel );

	// [EN] Entity has health and can be destroyed? / [RU] У сущности есть здоровье и её можно разрушить?
	if ( health ) {
		// [EN] Broken model specified but missing from render model manager? / [RU] Модель поломки задана, но отсутствует в менеджере моделей?
		if ( brokenModel != "" && !renderModelManager->CheckModel( brokenModel ) ) {
			// [EN] Fatal error reporting missing broken model and spawn origin. / [RU] Фатальная ошибка отсутствующей broken-модели с позицией спавна.
			gameLocal.Error( "idMoveable '%s' at (%s): cannot load broken model '%s'", name.c_str(), GetPhysics()->GetOrigin().ToString(0), brokenModel.c_str() );
		}
	}

	// setup the physics
	// [EN] Existing comment "setup the physics" translated: bind the physics object to this entity. / [RU] Перевод комментария «setup the physics»: привязать физический объект к сущности.
	physicsObj.SetSelf( this );
	// [EN] Give physics a new clip model built from trace model and scaled by density. / [RU] Передать физике новую клип-модель из trace-модели с плотностью density.
	physicsObj.SetClipModel( new idClipModel( trm ), density );
	// [EN] Copy render surface material onto the collision clip model (impact/friction effects). / [RU] Скопировать материал рендера на клип-модель столкновений (эффекты удара/трения).
	physicsObj.GetClipModel()->SetMaterial( GetRenderModelMaterial() );
	// [EN] Sync physics origin with entity origin. / [RU] Синхронизировать origin физики с origin сущности.
	physicsObj.SetOrigin( GetPhysics()->GetOrigin() );
	// [EN] Sync physics orientation with entity axis. / [RU] Синхронизировать ориентацию физики с осью сущности.
	physicsObj.SetAxis( GetPhysics()->GetAxis() );
	// [EN] Apply bounciness to the rigid body. / [RU] Применить упругость к твёрдому телу.
	physicsObj.SetBouncyness( bouncyness );
	// [EN] Set contact friction: 0.6 for two linear axes and configured friction for the third. / [RU] Задать трение контакта: 0.6 по двум линейным осям и настроенное трение по третьей.
	physicsObj.SetFriction( 0.6f, 0.6f, friction );
	// [EN] Apply level gravity to physics. / [RU] Применить гравитацию уровня к физике.
	physicsObj.SetGravity( gameLocal.GetGravity() );
	// [EN] Moveable is a solid obstacle by default. / [RU] Движимый объект по умолчанию — твёрдое препятствие.
	physicsObj.SetContents( CONTENTS_SOLID );
	// [EN] Collide with solid world, bodies, corpses and other moveable clips. / [RU] Сталкиваться с твёрдым миром, телами, трупами и клипами других moveables.
	physicsObj.SetClipMask( MASK_SOLID | CONTENTS_BODY | CONTENTS_CORPSE | CONTENTS_MOVEABLECLIP );
	// [EN] Make this rigid body the active physics object of the entity. / [RU] Сделать это твёрдое тело активным физическим объектом сущности.
	SetPhysics( &physicsObj );

	// [EN] Read mass spawnarg (default 10); only apply if GetFloat succeeds/non-zero. / [RU] Прочитать массу (по умолчанию 10); применить, если GetFloat успешен/не ноль.
	if ( spawnArgs.GetFloat( "mass", "10", mass ) ) {
		// [EN] Set rigid-body mass. / [RU] Задать массу твёрдого тела.
		physicsObj.SetMass( mass );
	}

	// [EN] "nodrop" keeps the object exactly where placed instead of falling to floor. / [RU] "nodrop" оставляет объект на месте вместо падения на пол.
	if ( spawnArgs.GetBool( "nodrop" ) ) {
		// [EN] Put body to rest immediately (no initial gravity drop). / [RU] Сразу уложить тело в покой (без начального падения).
		physicsObj.PutToRest();
	// [EN] Otherwise default branch: let the barrel fall to the floor at spawn. / [RU] Иначе ветка по умолчанию: бочка падает на пол при спавне.
	} else {
		// [EN] Default: drop object to the floor at spawn. / [RU] По умолчанию: уронить объект на пол при спавне.
		physicsObj.DropToFloor();
	}

	// [EN] "noimpact" or "notPushable": disable physics impact impulses on this body. / [RU] "noimpact" или "notPushable": отключить импульсы ударов по этому телу.
	if ( spawnArgs.GetBool( "noimpact" ) || spawnArgs.GetBool( "notPushable" ) ) {
		// [EN] Disable impact response (other objects/bullets won't push it). / [RU] Отключить реакцию на удары (объекты/пули не толкают его).
		physicsObj.DisableImpact();
	}

	// [EN] "nonsolid" spawnarg requests non-solid state. / [RU] Spawnarg "nonsolid" требует не-твёрдого состояния.
	if ( spawnArgs.GetBool( "nonsolid" ) ) {
		// [EN] Switch physics to non-solid contents (corpse/render model). / [RU] Переключить физику в не-твёрдое содержимое (труп/модель рендера).
		BecomeNonSolid();
	}

	// [EN] Read allowStep (default true): whether monsters/AI may step on this object. / [RU] Прочитать allowStep (по умолчанию true): можно ли монстрам/AI наступать на объект.
	allowStep = spawnArgs.GetBool( "allowStep", "1" );

	// [EN] Queue owner assignment by spawnarg "owner" for next event processing (so all entities exist). / [RU] Отложить назначение владельца из "owner" на следующую обработку событий (когда все сущности созданы).
	PostEventMS( &EV_SetOwnerFromSpawnArgs, 0 );
}

/*
================
idMoveable::Save
================
*/
/*
================
[EN] idMoveable::Save: serialises all persistent moveable state in fixed
     order: brokenModel, damage, fxCollide strings; nextCollideFxTime;
     minDamageVelocity, maxDamageVelocity; explode, unbindOnDeath, allowStep,
     canDamage booleans; nextDamageTime, nextSoundTime; initial spline start
     time (or -1 when no spline); initialSplineDir vector; and the rigid-body
     physics object (position/orientation, velocities, clip). Restores exact
     physical state and behavior after loading a saved game.
[RU] idMoveable::Save: сохраняет всё постоянное состояние объекта в фиксированном
     порядке: строки brokenModel, damage, fxCollide; nextCollideFxTime;
     min/maxDamageVelocity; bool explode, unbindOnDeath, allowStep, canDamage;
     nextDamageTime, nextSoundTime; время старта начального сплайна (или -1,
     если сплайна нет); вектор initialSplineDir; и физический объект
     твёрдого тела (позиция/ориентация, скорости, клип). Восстанавливает
     точное физическое состояние и поведение после загрузки сохранения.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idMoveable::Save( idSaveGame *savefile ) const {

	// [EN] Save broken-model name string. / [RU] Сохранить строку brokenModel.
	savefile->WriteString( brokenModel );
	// [EN] Save impact damage definition name string. / [RU] Сохранить строку damage.
	savefile->WriteString( damage );
	// [EN] Save collision effect name string. / [RU] Сохранить строку fxCollide.
	savefile->WriteString( fxCollide );
	// [EN] Save collision effect throttle timestamp. / [RU] Сохранить nextCollideFxTime.
	savefile->WriteInt( nextCollideFxTime );
	// [EN] Save minimum impact speed for damage. / [RU] Сохранить minDamageVelocity.
	savefile->WriteFloat( minDamageVelocity );
	// [EN] Save maximum impact speed for damage scale. / [RU] Сохранить maxDamageVelocity.
	savefile->WriteFloat( maxDamageVelocity );
	// [EN] Save auto-remove/explode flag. / [RU] Сохранить флаг explode.
	savefile->WriteBool( explode );
	// [EN] Save unbind-on-death flag. / [RU] Сохранить флаг unbindOnDeath.
	savefile->WriteBool( unbindOnDeath );
	// [EN] Save allowStep flag. / [RU] Сохранить флаг allowStep.
	savefile->WriteBool( allowStep );
	// [EN] Save impact damage enabled flag. / [RU] Сохранить флаг canDamage.
	savefile->WriteBool( canDamage );
	// [EN] Save next impact damage timestamp. / [RU] Сохранить nextDamageTime.
	savefile->WriteInt( nextDamageTime );
	// [EN] Save next bounce sound timestamp. / [RU] Сохранить nextSoundTime.
	savefile->WriteInt( nextSoundTime );
	// [EN] Save initial spline start time, or -1 if there is no initial spline. / [RU] Сохранить время старта сплайна или -1, если сплайна нет.
	savefile->WriteInt( initialSpline != NULL ? initialSpline->GetTime( 0 ) : -1 );
	// [EN] Save initial spline tangent direction vector. / [RU] Сохранить вектор initialSplineDir.
	savefile->WriteVec3( initialSplineDir );

	// [EN] Save rigid-body physics object state (origin, axes, velocities, clip model). / [RU] Сохранить состояние физики (origin, оси, скорости, клип-модель).
	savefile->WriteStaticObject( physicsObj );
}

/*
================
idMoveable::Restore
================
*/
/*
================
[EN] idMoveable::Restore: reads back every field written by Save() in the same
     order. If the saved spline time is not -1, reattaches the entity spline
     via InitInitialSpline() starting at the saved time; otherwise clears
     initialSpline. Reads the rigid-body physics object and calls
     RestorePhysics(&physicsObj) so simulated objects resume exactly where
     saved. Affects physics props after loading.
[RU] idMoveable::Restore: читает все поля, записанные Save(), в том же порядке.
     Если сохранённое время сплайна не -1, заново привязывает сплайн сущности
     через InitInitialSpline() со стартом в сохранённое время; иначе очищает
     initialSpline. Читает объект физики и вызывает RestorePhysics(&physicsObj),
     чтобы тела продолжили движение с места сохранения. Влияет на физический
     реквизит после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idMoveable::Restore( idRestoreGame *savefile ) {
	// [EN] Local int: saved initial spline start time (-1 = no spline). / [RU] Локальный int: сохранённое время старта сплайна (-1 = нет сплайна).
	int initialSplineTime;

	// [EN] Restore broken-model name. / [RU] Восстановить brokenModel.
	savefile->ReadString( brokenModel );
	// [EN] Restore impact damage definition name. / [RU] Восстановить damage.
	savefile->ReadString( damage );
	// [EN] Restore collision effect name. / [RU] Восстановить fxCollide.
	savefile->ReadString( fxCollide );
	// [EN] Restore collision effect throttle time. / [RU] Восстановить nextCollideFxTime.
	savefile->ReadInt( nextCollideFxTime );
	// [EN] Restore minimum impact damage speed. / [RU] Восстановить minDamageVelocity.
	savefile->ReadFloat( minDamageVelocity );
	// [EN] Restore maximum impact damage speed. / [RU] Восстановить maxDamageVelocity.
	savefile->ReadFloat( maxDamageVelocity );
	// [EN] Restore explode flag. / [RU] Восстановить explode.
	savefile->ReadBool( explode );
	// [EN] Restore unbind-on-death flag. / [RU] Восстановить unbindOnDeath.
	savefile->ReadBool( unbindOnDeath );
	// [EN] Restore allowStep flag. / [RU] Восстановить allowStep.
	savefile->ReadBool( allowStep );
	// [EN] Restore canDamage flag. / [RU] Восстановить canDamage.
	savefile->ReadBool( canDamage );
	// [EN] Restore next impact damage timestamp. / [RU] Восстановить nextDamageTime.
	savefile->ReadInt( nextDamageTime );
	// [EN] Restore next bounce sound timestamp. / [RU] Восстановить nextSoundTime.
	savefile->ReadInt( nextSoundTime );
	// [EN] Read saved spline start time. / [RU] Прочитать сохранённое время старта сплайна.
	savefile->ReadInt( initialSplineTime );
	// [EN] Restore initial spline direction vector. / [RU] Восстановить вектор initialSplineDir.
	savefile->ReadVec3( initialSplineDir );

	// [EN] Saved state contains an initial spline? / [RU] В сохранении есть начальный сплайн?
	if ( initialSplineTime != -1 ) {
		// [EN] Reattach and start spline at saved start time. / [RU] Заново привязать и запустить сплайн с сохранённого времени.
		InitInitialSpline( initialSplineTime );
	// [EN] No saved spline. / [RU] Сохранённого сплайна нет.
	} else {
		// [EN] Clear initial spline pointer. / [RU] Очистить указатель initialSpline.
		initialSpline = NULL;
	}

	// [EN] Read rigid-body physics object. / [RU] Прочитать физический объект твёрдого тела.
	savefile->ReadStaticObject( physicsObj );
	// [EN] Make restored physics object active for this entity. / [RU] Сделать восстановленную физику активной для сущности.
	RestorePhysics( &physicsObj );
}

/*
================
idMoveable::Hide
================
*/
/*
================
[EN] idMoveable::Hide: hides the entity visually via idEntity::Hide and sets
     physics contents to 0 so hidden props do not collide or block anything.
     Affects collisions/visibility of hidden moveables in gameplay.
[RU] idMoveable::Hide: скрывает сущность через idEntity::Hide и ставит
     содержимое физики в 0, чтобы скрытый объект не сталкивался и ничего не
     перекрывал. Влияет на столкновения/видимость скрытых объектов.
================
*/
void idMoveable::Hide( void ) {
	// [EN] Hide render model/entity. / [RU] Скрыть модель/сущность рендера.
	idEntity::Hide();
	// [EN] Disable all physics contents (no collisions). / [RU] Отключить всё содержимое физики (нет столкновений).
	physicsObj.SetContents( 0 );
}

/*
================
idMoveable::Show
================
*/
/*
================
[EN] idMoveable::Show: shows the render entity again via idEntity::Show and,
     unless spawnarg "nonsolid" is set, restores CONTENTS_SOLID so the prop
     becomes solid again. Affects visibility and collision of respawned/shown
     objects.
[RU] idMoveable::Show: снова показывает сущность через idEntity::Show и,
     если не задан "nonsolid", возвращает CONTENTS_SOLID, чтобы объект снова
     стал твёрдым. Влияет на видимость и столкновения показанных/возрождённых
     объектов.
================
*/
void idMoveable::Show( void ) {
	// [EN] Show render model/entity. / [RU] Показать модель/сущность рендера.
	idEntity::Show();
	// [EN] Not marked non-solid? / [RU] Не помечен как non-solid?
	if ( !spawnArgs.GetBool( "nonsolid" ) ) {
		// [EN] Restore solid collision contents. / [RU] Вернуть твёрдое содержимое столкновений.
		physicsObj.SetContents( CONTENTS_SOLID );
	}
}

/*
=================
idMoveable::Collide
=================
*/
/*
================
[EN] idMoveable::Collide: physics callback invoked on each contact of the
     rigid body with another object. Computes impact speed v along the
     contact normal: if v > BOUNCE_SOUND_MIN_VELOCITY and sound cooldown
     elapsed, plays "snd_bounce" and sets its volume scale f (0..1 via sqrt
     between min/max velocity) and 500 ms cooldown. If canDamage and
     "def_damage" non-empty and damage cooldown elapsed, looks up hit entity
     from collision.c.entityNum; when velocity exceeds minDamageVelocity it
     applies ent->Damage(this, owner, dir, damage, scale f up to
     maxDamageVelocity) and 1000 ms cooldown. If fxCollide set and fx cooldown
     elapsed, starts fxCollide at contact point with 3500 ms cooldown. Always
     returns false (does not stop physics). Gameplay: bouncing/thrown props
     make noise and hurt whatever they hit.
[RU] idMoveable::Collide: физический callback при каждом контакте тела с другим
     объектом. Считает скорость удара v по нормали контакта: при
     v > BOUNCE_SOUND_MIN_VELOCITY и истёкшей паузе звука играет "snd_bounce",
     ставит громкость f (0..1 через sqrt между min/max скоростями) и паузу
     500 мс. Если canDamage и "def_damage" непусто и пауза урона прошла, берёт
     задетую сущность из collision.c.entityNum; при скорости выше
     minDamageVelocity наносит ent->Damage(this, владелец, dir, damage, масштаб
     f до maxDamageVelocity) и паузу 1000 мс. Если задан fxCollide и пауза fx
     прошла, запускает fxCollide в точке контакта с паузой 3500 мс. Всегда
     возвращает false (не останавливает физику). В игре: скачущие/брошенные
     объекты шумят и ранят то, во что попали.
@param collision [EN] Contact trace result (normal, point, entityNum). / [RU] Результат трассировки контакта (нормаль, точка, entityNum).
@param velocity [EN] Linear velocity at impact (units/s). / [RU] Линейная скорость в момент удара (ед/с).
@return [EN] Always false in original (physics impulse response unchanged). / [RU] В оригинале всегда false (физический отклик не меняется).
================
*/
bool idMoveable::Collide( const trace_t &collision, const idVec3 &velocity ) {
	// [EN] Local floats: impact speed along normal and calculated volume/scale factor. / [RU] Локальные float: скорость удара по нормали и вычисленный коэффициент громкости/масштаба.
	float v, f;
	// [EN] Local vector: impact direction for damage. / [RU] Локальный вектор: направление удара для урона.
	idVec3 dir;
	// [EN] Local pointer: entity hit by the rigid body. / [RU] Локальный указатель: сущность, по которой ударило тело.
	idEntity *ent;

	// [EN] Impact speed along contact normal (negative dot of velocity and normal). / [RU] Скорость удара по нормали контакта (отрицательное скалярное произведение скорости и нормали).
	v = -( velocity * collision.c.normal );
	// [EN] Loud enough impact and bounce sound cooldown elapsed? / [RU] Удар достаточно сильный и пауза звука отскока прошла?
	if ( v > BOUNCE_SOUND_MIN_VELOCITY && gameLocal.time > nextSoundTime ) {
		// [EN] Compute normalized bounce volume factor f: 1.0 at/above max speed, sqrt ramp between min and max speed. / [RU] Вычислить нормированную громкость отскока f: 1.0 на/выше max, sqrt-нарастание между min и max.
		f = v > BOUNCE_SOUND_MAX_VELOCITY ? 1.0f : idMath::Sqrt( v - BOUNCE_SOUND_MIN_VELOCITY ) * ( 1.0f / idMath::Sqrt( BOUNCE_SOUND_MAX_VELOCITY - BOUNCE_SOUND_MIN_VELOCITY ) );
		// [EN] Start "snd_bounce" on any channel; only remember volume if sound exists. / [RU] Запустить "snd_bounce" на любом канале; запоминать громкость только если звук есть.
		if ( StartSound( "snd_bounce", SND_CHANNEL_ANY, 0, false, NULL ) ) {
			// don't set the volume unless there is a bounce sound as it overrides the entire channel
			// which causes footsteps on ai's to not honor their shader parms
			// [EN] Existing comments above translated: do not set volume unless a bounce sound actually played, because overriding the whole channel would break AI footstep shader parameters. / [RU] Перевод комментариев выше: не задавать громкость, если звук отскока реально не проигрался, иначе переопределение всего канала испортит параметры шейдера шагов AI.
			SetSoundVolume( f );
		}
		// [EN] Throttle next bounce sound for 500 ms. / [RU] Ограничить следующий звук отскока на 500 мс.
		nextSoundTime = gameLocal.time + 500;
	}

	// [EN] Impact damage enabled, damage def set, and 1 s cooldown elapsed? / [RU] Урон включён, def_damage задан и пауза 1 с прошла?
	if ( canDamage && damage.Length() && gameLocal.time > nextDamageTime ) {
		// [EN] Resolve hit entity from contact entity number. / [RU] Получить задетую сущность по номеру сущности контакта.
		ent = gameLocal.entities[ collision.c.entityNum ];
		// [EN] Valid entity and impact stronger than minimum damage velocity? / [RU] Есть сущность и удар сильнее минимальной скорости урона?
		if ( ent && v > minDamageVelocity ) {
			// [EN] Damage scale f: 1.0 at/above maxDamageVelocity, sqrt ramp between min and max. / [RU] Масштаб урона f: 1.0 на/выше maxDamageVelocity, sqrt-нарастание между min и max.
			f = v > maxDamageVelocity ? 1.0f : idMath::Sqrt( v - minDamageVelocity ) * ( 1.0f / idMath::Sqrt( maxDamageVelocity - minDamageVelocity ) );
			// [EN] Use impact velocity as damage direction. / [RU] Использовать скорость удара как направление урона.
			dir = velocity;
			// [EN] Normalize direction quickly (fast inverse sqrt). / [RU] Нормализовать направление быстро (быстрый обратный корень).
			dir.NormalizeFast();
			// [EN] Hurt hit entity: this moveable is inflictor and its clip owner is attacker, damage scale f, no specific joint. / [RU] Ранить задетую сущность: этот объект — inflictor, владелец клипа — attacker, масштаб f, без конкретного сустава.
			ent->Damage( this, GetPhysics()->GetClipModel()->GetOwner(), dir, damage, f, INVALID_JOINT );
			// [EN] Throttle next impact damage for 1000 ms. / [RU] Ограничить следующий урон при ударе на 1000 мс.
			nextDamageTime = gameLocal.time + 1000;
		}
	}

	// [EN] Collision fx configured and its 3.5 s cooldown elapsed? / [RU] Эффект столкновения задан и его пауза 3.5 с прошла?
	if ( fxCollide.Length() && gameLocal.time > nextCollideFxTime ) {
		// [EN] Spawn fxCollide at contact point, owned by this moveable. / [RU] Создать fxCollide в точке контакта, привязав к этому объекту.
		idEntityFx::StartFx( fxCollide, &collision.c.point, NULL, this, false );
		// [EN] Throttle collision fx for 3500 ms. / [RU] Ограничить эффект столкновения на 3500 мс.
		nextCollideFxTime = gameLocal.time + 3500;
	}

	// [EN] Return false: do not alter physics response. / [RU] Вернуть false: не менять физический отклик.
	return false;
}

/*
============
idMoveable::Killed
============
*/
/*
================
[EN] idMoveable::Killed: called when health reaches zero (or killed by
     script/explosion). If unbindOnDeath, detaches from bind master; swaps
     render model to brokenModel if set; if explode and no brokenModel,
     schedules entity removal in 1000 ms; clears first GUI; activates all
     targets with this moveable as activator; disables further damage
     (fl.takedamage=false). Determines what the player sees/who gets triggered
     when a breakable prop is destroyed.
[RU] idMoveable::Killed: вызывается при падении здоровья до нуля (или убийстве
     скриптом/взрывом). При unbindOnDeath отвязывается от мастера; меняет
     модель на brokenModel, если задана; при explode без brokenModel планирует
     удаление сущности через 1000 мс; очищает первый GUI; активирует все цели,
     передав этот объект как активатор; запрещает дальнейший урон
     (fl.takedamage=false). Определяет, что увидит игрок и какие цели
     сработают при разрушении объекта.
@param inflictor [EN] Entity that caused the fatal damage / [RU] Сущность, нанесшая смертельный урон
@param attacker [EN] Entity credited as attacker / [RU] Сущность, засчитанная атакующим
@param damage [EN] Final damage amount / [RU] Итоговая величина урона
@param dir [EN] Direction of the hit / [RU] Направление удара
@param location [EN] Hit location/joint index / [RU] Индекс места/сустава попадания
================
*/
void idMoveable::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	// [EN] Should unbind from master on death? / [RU] Нужно отвязаться от мастера при смерти?
	if ( unbindOnDeath ) {
		// [EN] Detach from bind master. / [RU] Отцепить от мастера привязки.
		Unbind();
	}

	// [EN] Broken model specified? / [RU] Задана модель поломки?
	if ( brokenModel != "" ) {
		// [EN] Replace visual model with broken/destroyed model. / [RU] Заменить визуальную модель на сломанную/разрушенную.
		SetModel( brokenModel );
	}

	// [EN] Auto-explode/remove behavior enabled? / [RU] Включено автоудаление/взрыв?
	if ( explode ) {
		// [EN] No broken model to leave behind? / [RU] Нет модели поломки, которую оставить?
		if ( brokenModel == "" ) {
			// [EN] Remove entity after 1000 ms. / [RU] Удалить сущность через 1000 мс.
			PostEventMS( &EV_Remove, 1000 );
		}
	}

	// [EN] Has a GUI surface (e.g. screen/panel)? / [RU] Есть GUI-поверхность (экран/панель)?
	if ( renderEntity.gui[ 0 ] ) {
		// [EN] Clear GUI so destroyed object no longer shows/uses it. / [RU] Очистить GUI, чтобы разрушенный объект его больше не показывал/использовал.
		renderEntity.gui[ 0 ] = NULL;
	}

	// [EN] Activate all targets (doors, scripts, counters) with this entity as activator. / [RU] Активировать все цели (двери, скрипты, счётчики), передав эту сущность как активатор.
	ActivateTargets( this );

	// [EN] Stop accepting damage after death. / [RU] Прекратить принимать урон после смерти.
	fl.takedamage = false;
}

/*
================
idMoveable::AllowStep
================
*/
/*
================
[EN] idMoveable::AllowStep: returns allowStep flag (from spawnarg "allowStep",
     default true). AI/monster movement queries it to decide whether it may
     walk/step onto this physics object; false makes AI treat it as an
     obstacle it cannot step on.
[RU] idMoveable::AllowStep: возвращает флаг allowStep (из "allowStep", по
     умолчанию true). Логика движения AI/монстров спрашивает его, можно ли
     наступать на этот физический объект; false заставляет AI считать его
     препятствием, на которое нельзя наступить.
@return [EN] true if monsters may step on this moveable / [RU] true, если монстрам можно наступать
================
*/
bool idMoveable::AllowStep( void ) const {
	// [EN] Return configured step permission flag. / [RU] Вернуть настроенный флаг разрешения шага.
	return allowStep;
}

/*
================
idMoveable::BecomeNonSolid
================
*/
/*
================
[EN] idMoveable::BecomeNonSolid: switches physics contents to CONTENTS_CORPSE |
     CONTENTS_RENDERMODEL and clip mask to solid/corpse/moveableclip. The
     object stops blocking characters (they pass through) but bullets still
     collide with its render model (can still be shot); used for "nonsolid"
     spawnarg/EV_BecomeNonSolid.
[RU] idMoveable::BecomeNonSolid: меняет содержимое физики на CONTENTS_CORPSE |
     CONTENTS_RENDERMODEL, а маску клипа — на solid/corpse/moveableclip.
     Объект перестаёт блокировать персонажей (они проходят сквозь), но пули
     всё ещё сталкиваются с его моделью рендера (по нему можно стрелять);
     используется для "nonsolid"/EV_BecomeNonSolid.
================
*/
void idMoveable::BecomeNonSolid( void ) {
	// set CONTENTS_RENDERMODEL so bullets still collide with the moveable
	// [EN] Existing comment "set CONTENTS_RENDERMODEL so bullets still collide with the moveable" translated: set corpse+render model contents and update clip mask accordingly. / [RU] Перевод комментария «set CONTENTS_RENDERMODEL so bullets still collide with the moveable»: задать содержимое corpse+render model и обновить маску клипа.
	physicsObj.SetContents( CONTENTS_CORPSE | CONTENTS_RENDERMODEL );
	// [EN] Update clip mask to collide with solid world, corpses and other moveable clips. / [RU] Обновить маску клипа: столкновения с твёрдым миром, трупами и клипами других объектов.
	physicsObj.SetClipMask( MASK_SOLID | CONTENTS_CORPSE | CONTENTS_MOVEABLECLIP );
}

/*
================
idMoveable::EnableDamage
================
*/
/*
================
[EN] idMoveable::EnableDamage: sets canDamage to enable; if duration non-zero,
     queues EV_EnableDamage after duration seconds with 0 (disable) or 1
     (enable) to automatically restore/toggle the flag. Lets scripts/maps
     temporarily arm or disarm impact damage.
[RU] idMoveable::EnableDamage: ставит canDamage = enable; при ненулевой
     duration ставит EV_EnableDamage через duration секунд с 0 (выключить) или
     1 (включить), чтобы автоматически вернуть/переключить флаг. Позволяет
     скриптам/картам временно включать или выключать урон от ударов.
@param enable [EN] true to allow impact damage, false to forbid / [RU] true — разрешить урон при ударах, false — запретить
@param duration [EN] seconds until delayed toggle (0 = no delayed event) / [RU] секунды до отложенного переключения (0 = без события)
================
*/
void idMoveable::EnableDamage( bool enable, float duration ) {
	// [EN] Set impact damage permission now. / [RU] Сразу задать разрешение урона при ударе.
	canDamage = enable;
	// [EN] Auto-toggle requested after a delay? / [RU] Нужно автопереключение через задержку?
	if ( duration ) {
		// [EN] Queue delayed EV_EnableDamage with 1.0 if enabling or 0.0 if disabling. / [RU] Поставить отложенное EV_EnableDamage с 1.0 при включении или 0.0 при выключении.
		PostEventSec( &EV_EnableDamage, duration, ( !enable ) ? 0.0f : 1.0f );
	}
}

/*
================
idMoveable::InitInitialSpline
================
*/
/*
================
[EN] idMoveable::InitInitialSpline: grabs the entity's spline via GetSpline()
     and the uniform duration spawnarg "initialSplineTime" (default 300 ms).
     If a spline exists: makes it uniformly parameterized over that duration,
     shifts its time so it starts at startTime, computes initialSplineDir as
     the spline derivative at startTime transformed into body local space
     (multiplied by transposed physics axis), normalizes it and activates
     TH_THINK so Think() follows the spline. Moves a thrown/launched object
     along a designer curve in gameplay.
[RU] idMoveable::InitInitialSpline: берёт сплайн сущности через GetSpline() и
     длительность "initialSplineTime" (по умолчанию 300 мс). Если сплайн есть:
     делает его равномерным на эту длительность, сдвигает время к startTime,
     считает initialSplineDir как производную сплайна в startTime в локальном
     пространстве тела (умножением на транспонированную ось физики),
     нормализует и включает TH_THINK, чтобы Think() вёл объект по сплайну.
     Двигает брошенный/запущенный объект по кривой дизайнера.
@param startTime [EN] gameLocal.time (ms) at which spline following starts / [RU] gameLocal.time (мс), с которого начинается движение по сплайну
================
*/
void idMoveable::InitInitialSpline( int startTime ) {
	// [EN] Local int: uniform spline duration in ms read from spawnargs. / [RU] Локальный int: длительность равномерного сплайна в мс из spawnargs.
	int initialSplineTime;

	// [EN] Obtain spline curve attached to this entity (may be NULL). / [RU] Получить сплайн-кривую сущности (может быть NULL).
	initialSpline = GetSpline();
	// [EN] Read uniform traversal time (default 300 ms). / [RU] Прочитать время прохождения (по умолчанию 300 мс).
	initialSplineTime = spawnArgs.GetInt( "initialSplineTime", "300" );

	// [EN] Entity actually has a spline? / [RU] У сущности действительно есть сплайн?
	if ( initialSpline != NULL ) {
		// [EN] Re-parameterize spline uniformly over initialSplineTime ms. / [RU] Перепараметризовать сплайн равномерно на initialSplineTime мс.
		initialSpline->MakeUniform( initialSplineTime );
		// [EN] Shift spline timestamps so spline start equals requested startTime. / [RU] Сдвинуть времена сплайна так, чтобы старт совпал с startTime.
		initialSpline->ShiftTime( startTime - initialSpline->GetTime( 0 ) );
		// [EN] Store spline tangent at startTime as initial direction in world space. / [RU] Запомнить касательную сплайна в startTime как начальное направление в мире.
		initialSplineDir = initialSpline->GetCurrentFirstDerivative( startTime );
		// [EN] Convert direction into the body's local coordinate frame. / [RU] Перевести направление в локальные координаты тела.
		initialSplineDir *= physicsObj.GetAxis().Transpose();
		// [EN] Normalize stored direction to unit vector. / [RU] Нормализовать сохранённое направление до единичного вектора.
		initialSplineDir.Normalize();
		// [EN] Activate thinking so Think() advances along the spline. / [RU] Включить обновление, чтобы Think() вёл объект по сплайну.
		BecomeActive( TH_THINK );
	}
}

/*
================
idMoveable::FollowInitialSplinePath
================
*/
/*
================
[EN] idMoveable::FollowInitialSplinePath: if initialSpline exists and current
     gameLocal.time is before the spline's last timestamp, samples spline
     position at current time and sets physics linear velocity =
     (splinePos - physicsOrigin) * USERCMD_HZ so the body reaches the sample
     within about one frame. Also computes spline tangent derivative and
     desired local direction (initialSplineDir rotated by physics axis),
     sets angular velocity around cross(dir, splineDir) with magnitude =
     acos(dot normalization)*USERCMD_HZ, and returns true. When time reaches
     the end, deletes the spline and returns false; if no spline returns false.
     Controls scripted throw arcs/camera-like movement of moveables.
[RU] idMoveable::FollowInitialSplinePath: если initialSpline есть и текущее
     gameLocal.time меньше последней метки сплайна, берёт позицию сплайна в
     текущее время и ставит линейную скорость физики =
     (splinePos - physicsOrigin) * USERCMD_HZ, чтобы тело дошло до точки
     примерно за кадр. Также считает касательную сплайна и желаемое локальное
     направление (initialSplineDir, повёрнутый осью физики), задаёт угловую
     скорость вокруг cross(dir, splineDir) с величиной acos(скалярное
     произведение)*USERCMD_HZ и возвращает true. По достижении конца удаляет
     сплайн и возвращает false; без сплайна — false. Управляет движением
     брошенных объектов по дуге/скриптовой траектории.
@return [EN] true while the spline is still active/being followed, false when done or absent / [RU] true, пока сплайн активен и отслеживается; false по завершении/отсутствии
================
*/
bool idMoveable::FollowInitialSplinePath( void ) {
	// [EN] Initial spline present? / [RU] Начальный сплайн присутствует?
	if ( initialSpline != NULL ) {
		// [EN] Current time still before last spline key time? / [RU] Текущее время ещё до последней ключевой точки сплайна?
		if ( gameLocal.time < initialSpline->GetTime( initialSpline->GetNumValues() - 1 ) ) {
			// [EN] Sample target spline position at current game time. / [RU] Получить целевую позицию сплайна в текущее игровое время.
			idVec3 splinePos = initialSpline->GetCurrentValue( gameLocal.time );
			// [EN] Desired linear velocity to reach spline sample at USERCMD_HZ rate. / [RU] Желаемая линейная скорость к точке сплайна с частотой USERCMD_HZ.
			idVec3 linearVelocity = ( splinePos - physicsObj.GetOrigin() ) * USERCMD_HZ;
			// [EN] Apply computed linear velocity to rigid body. / [RU] Применить вычисленную линейную скорость к телу.
			physicsObj.SetLinearVelocity( linearVelocity );

			// [EN] Sample spline tangent (first derivative) at current time. / [RU] Получить касательную сплайна (первую производную) в текущее время.
			idVec3 splineDir = initialSpline->GetCurrentFirstDerivative( gameLocal.time );
			// [EN] Rotate stored local initial direction into current world orientation. / [RU] Повернуть сохранённое локальное направление в текущую мировую ориентацию.
			idVec3 dir = initialSplineDir * physicsObj.GetAxis();
			// [EN] Rotation axis needed to align dir with spline tangent. / [RU] Ось вращения для совмещения dir с касательной сплайна.
			idVec3 angularVelocity = dir.Cross( splineDir );
			// [EN] Normalize rotation axis. / [RU] Нормализовать ось вращения.
			angularVelocity.Normalize();
			// [EN] Angular speed = angle between dir and tangent (acos of normalized dot) scaled by USERCMD_HZ. / [RU] Угловая скорость = угол между dir и касательной (acos нормированного скалярного произведения), умноженный на USERCMD_HZ.
			angularVelocity *= idMath::ACos16( dir * splineDir / splineDir.Length() ) * USERCMD_HZ;
			// [EN] Apply angular velocity to physics body. / [RU] Применить угловую скорость к телу.
			physicsObj.SetAngularVelocity( angularVelocity );
			// [EN] Report that spline following is still active. / [RU] Сообщить, что движение по сплайну ещё активно.
			return true;
		// [EN] Current time reached or passed spline end. / [RU] Время дошло до конца сплайна или прошло его.
		} else {
			// [EN] Free finished spline curve. / [RU] Освободить завершённый сплайн.
			delete initialSpline;
			// [EN] Clear spline pointer so movement stops. / [RU] Обнулить указатель сплайна, чтобы движение остановилось.
			initialSpline = NULL;
		}
	}
	// [EN] No active spline: return false. / [RU] Активного сплайна нет: вернуть false.
	return false;
}

/*
================
idMoveable::Think
================
*/
/*
================
[EN] idMoveable::Think: per-frame moveable update. While TH_THINK is set,
     calls FollowInitialSplinePath(); if no spline remains active, clears
     TH_THINK so the entity stops thinking. Always calls idEntity::Think()
     for base entity logic. Keeps propulsion along an initial spline working
     in gameplay.
[RU] idMoveable::Think: покадровое обновление объекта. Пока активен TH_THINK,
     вызывает FollowInitialSplinePath(); если активного сплайна больше нет,
     снимает TH_THINK, чтобы сущность перестала обновляться. Всегда вызывает
     idEntity::Think() для базовой логики сущности. Обеспечивает движение
     объекта по начальному сплайну в игре.
================
*/
void idMoveable::Think( void ) {
	// [EN] Spline-following flag active? / [RU] Активен ли флаг движения по сплайну?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Still following an active spline? / [RU] Всё ещё идём по активному сплайну?
		if ( !FollowInitialSplinePath() ) {
			// [EN] Spline finished: stop thinking. / [RU] Сплайн завершён: прекратить обновление.
			BecomeInactive( TH_THINK );
		}
	}
	// [EN] Run base entity Think (presentation/child updates). / [RU] Выполнить базовый Think сущности (презентация/дочерние обновления).
	idEntity::Think();
}

/*
================
idMoveable::GetRenderModelMaterial
================
*/
/*
================
[EN] idMoveable::GetRenderModelMaterial: finds the material to assign to the
     collision clip model. If a custom shader override (renderEntity.
     customShader) exists, returns it; else if a render model with surfaces
     exists, returns surface 0's shader; otherwise NULL. Gives impacts/friction
     the same visual material as the model.
[RU] idMoveable::GetRenderModelMaterial: находит материал для клип-модели
     столкновений. Если задан customShader в renderEntity, возвращает его;
     иначе если у модели рендера есть поверхности — шейдер поверхности 0;
     иначе NULL. Даёт ударам/трению тот же материал, что у модели.
@return [EN] Material pointer or NULL / [RU] Указатель на материал или NULL
================
*/
const idMaterial *idMoveable::GetRenderModelMaterial( void ) const {
	// [EN] Custom shader override present? / [RU] Задан ли переопределяющий customShader?
	if ( renderEntity.customShader ) {
		// [EN] Return custom shader material. / [RU] Вернуть материал customShader.
		return renderEntity.customShader;
	}
	// [EN] Render model loaded and has at least one surface? / [RU] Модель рендера загружена и имеет хотя бы одну поверхность?
	if ( renderEntity.hModel && renderEntity.hModel->NumSurfaces() ) {
		 // [EN] Return shader of first surface. / [RU] Вернуть шейдер первой поверхности.
		 return renderEntity.hModel->Surface( 0 )->shader;
	}
	// [EN] No material available: return NULL. / [RU] Материала нет: вернуть NULL.
	return NULL;
}

/*
================
idMoveable::WriteToSnapshot
================
*/
/*
================
[EN] idMoveable::WriteToSnapshot: writes the rigid-body physics state into the
     outgoing network snapshot delta so clients can reproduce the object's
     position, orientation and velocities. Networking/presentation only.
[RU] idMoveable::WriteToSnapshot: записывает состояние физики твёрдого тела в
     дельту сетевого снапшота, чтобы клиенты могли воспроизвести позицию,
     ориентацию и скорости объекта. Только сеть/представление.
@param msg [EN] Snapshot message writer / [RU] Писатель сообщения снапшота
================
*/
void idMoveable::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] Serialize physics state into snapshot delta. / [RU] Записать состояние физики в дельту снапшота.
	physicsObj.WriteToSnapshot( msg );
}

/*
================
idMoveable::ReadFromSnapshot
================
*/
/*
================
[EN] idMoveable::ReadFromSnapshot: reads physics state from a network snapshot
     delta; if the scroll/state message changed, calls UpdateVisuals() so the
     rendered model follows the replicated physics on clients. Networking only.
[RU] idMoveable::ReadFromSnapshot: читает состояние физики из дельты сетевого
     снапшота; если сообщение изменилось, вызывает UpdateVisuals(), чтобы
     визуальная модель следовала за реплицированной физикой у клиентов.
     Только сеть.
@param msg [EN] Snapshot message reader / [RU] Читатель сообщения снапшота
================
*/
void idMoveable::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] Read physics state from snapshot delta. / [RU] Прочитать состояние физики из дельты снапшота.
	physicsObj.ReadFromSnapshot( msg );
	// [EN] Snapshot data changed? / [RU] Данные снапшота изменились?
	if ( msg.HasChanged() ) {
		// [EN] Refresh rendered model/entity from new physics state. / [RU] Обновить модель рендера по новому состоянию физики.
		UpdateVisuals();
	}
}

/*
================
idMoveable::Event_BecomeNonSolid
================
*/
/*
================
[EN] idMoveable::Event_BecomeNonSolid: script event handler for
     EV_BecomeNonSolid; simply calls BecomeNonSolid() to make the object
     passable for characters while keeping bullet collisions. Affects prop
     collision in gameplay.
[RU] idMoveable::Event_BecomeNonSolid: обработчик события EV_BecomeNonSolid;
     просто вызывает BecomeNonSolid(), чтобы персонажи проходили сквозь
     объект, а пули продолжали попадать. Влияет на столкновения объекта.
================
*/
void idMoveable::Event_BecomeNonSolid( void ) {
	// [EN] Switch to non-solid collision contents. / [RU] Переключить на не-твёрдое содержимое.
	BecomeNonSolid();
}

/*
================
idMoveable::Event_Activate
================
*/
/*
================
[EN] idMoveable::Event_Activate: EV_Activate handler used to (re)launch a
     moveable. Shows the entity; if "notPushable" is not set, re-enables
     physics impact; calls physicsObj.Activate(). Reads spawnargs
     "init_velocity"/"init_avelocity" (default "0 0 0") and their delays
     ("init_velocityDelay"/"init_avelocityDelay", default 0): zero delay sets
     physics velocity immediately, positive delay posts EV_SetLinearVelocity/
     EV_SetAngularVelocity after that many seconds. Finally starts the initial
     spline path at current time. Gameplay: pushes/throws crates, barrels,
     debris or scripted projectiles.
[RU] idMoveable::Event_Activate: обработчик EV_Activate для (пере)запуска
     объекта. Показывает сущность; если не задан "notPushable", снова включает
     физические удары; вызывает physicsObj.Activate(). Читает spawnargs
     "init_velocity"/"init_avelocity" (по умолчанию "0 0 0") и задержки
     "init_velocityDelay"/"init_avelocityDelay" (0): нулевая задержка сразу
     задаёт скорость, положительная ставит EV_SetLinearVelocity/
     EV_SetAngularVelocity через указанное время. В конце запускает начальный
     сплайн с текущего времени. В игре: толкает/бросает ящики, бочки, обломки
     или скриптовые снаряды.
@param activator [EN] Entity that activated the moveable / [RU] Сущность, активировавшая объект
================
*/
void idMoveable::Event_Activate( idEntity *activator ) {
	// [EN] Local float: delay before setting initial velocity/angular velocity. / [RU] Локальный float: задержка перед заданием начальной скорости.
	float delay;
	// [EN] Local vectors: initial linear and angular velocities read from spawnargs. / [RU] Локальные векторы: начальные линейная и угловая скорости из spawnargs.
	idVec3 init_velocity, init_avelocity;

	// [EN] Make object visible again. / [RU] Снова сделать объект видимым.
	Show();

	// [EN] "notPushable" not set? / [RU] "notPushable" не задан?
	if ( !spawnArgs.GetInt( "notPushable" ) ) {
		// [EN] Re-enable physics impact response so body can be hit/pushed. / [RU] Снова включить реакцию физики на удары, чтобы тело можно было толкать/бить.
        physicsObj.EnableImpact();
	}

	// [EN] Activate physics object (wake/attach to simulation). / [RU] Активировать физический объект (разбудить/подключить к симуляции).
	physicsObj.Activate();

	// [EN] Read initial linear velocity vector (default 0 0 0). / [RU] Прочитать начальную линейную скорость (по умолчанию 0 0 0).
	spawnArgs.GetVector( "init_velocity", "0 0 0", init_velocity );
	// [EN] Read initial angular velocity vector (default 0 0 0). / [RU] Прочитать начальную угловую скорость (по умолчанию 0 0 0).
	spawnArgs.GetVector( "init_avelocity", "0 0 0", init_avelocity );

	// [EN] Read linear velocity delay seconds (default 0). / [RU] Прочитать задержку линейной скорости (по умолчанию 0).
	delay = spawnArgs.GetFloat( "init_velocityDelay", "0" );
	// [EN] Apply linear velocity immediately? / [RU] Применить линейную скорость сразу?
	if ( delay == 0.0f ) {
		// [EN] Set linear velocity now. / [RU] Задать линейную скорость сейчас.
		physicsObj.SetLinearVelocity( init_velocity );
	// [EN] Delay requested. / [RU] Запрошена задержка.
	} else {
		// [EN] Post delayed EV_SetLinearVelocity with initial velocity. / [RU] Поставить отложенное EV_SetLinearVelocity с начальной скоростью.
		PostEventSec( &EV_SetLinearVelocity, delay, init_velocity );
	}

	// [EN] Read angular velocity delay seconds (default 0). / [RU] Прочитать задержку угловой скорости (по умолчанию 0).
	delay = spawnArgs.GetFloat( "init_avelocityDelay", "0" );
	// [EN] Apply angular velocity immediately? / [RU] Применить угловую скорость сразу?
	if ( delay == 0.0f ) {
		// [EN] Set angular velocity now. / [RU] Задать угловую скорость сейчас.
		physicsObj.SetAngularVelocity( init_avelocity );
	// [EN] Delay requested for angular velocity. / [RU] Запрошена задержка угловой скорости.
	} else {
		// [EN] Post delayed EV_SetAngularVelocity with initial angular velocity. / [RU] Поставить отложенное EV_SetAngularVelocity с начальной угловой скоростью.
		PostEventSec( &EV_SetAngularVelocity, delay, init_avelocity );
	}

	// [EN] Start following initial spline (if any) from current game time. / [RU] Запустить движение по начальному сплайну (если есть) с текущего времени.
	InitInitialSpline( gameLocal.time );
}

/*
================
idMoveable::Event_SetOwnerFromSpawnArgs
================
*/
/*
================
[EN] idMoveable::Event_SetOwnerFromSpawnArgs: deferred initialization event
     posted by Spawn(). If spawnarg "owner" is set, looks up that entity by
     name and sends EV_SetOwner to this moveable with it. Lets level designers
     bind physics objects (e.g. attached props) to another entity after the
     map is fully spawned.
[RU] idMoveable::Event_SetOwnerFromSpawnArgs: отложенное событие из Spawn().
     Если задан "owner", находит сущность по имени и отправляет этому объекту
     EV_SetOwner с ней. Позволяет привязывать физические объекты к другой
     сущности после полного спавна карты.
================
*/
void idMoveable::Event_SetOwnerFromSpawnArgs( void ) {
	// [EN] Local string: owner entity name from spawnargs. / [RU] Локальная строка: имя сущности-владельца из spawnargs.
	idStr owner;

	// [EN] "owner" spawnarg exists/non-empty? / [RU] Spawnarg "owner" существует/непуст?
	if ( spawnArgs.GetString( "owner", "", owner ) ) {
		// [EN] Send EV_SetOwner with entity found by name (NULL if not found). / [RU] Отправить EV_SetOwner с найденной по имени сущностью (NULL если не найдена).
		ProcessEvent( &EV_SetOwner, gameLocal.FindEntity( owner ) );
	}
}

/*
================
idMoveable::Event_IsAtRest
================
*/
/*
================
[EN] idMoveable::Event_IsAtRest: script event handler for EV_IsAtRest; returns
     1 if the rigid body is at rest/asleep, 0 if moving, to the calling script
     thread via idThread::ReturnInt(). Lets scripts wait until a prop settles.
[RU] idMoveable::Event_IsAtRest: обработчик EV_IsAtRest; возвращает 1, если
     тело покоится/спит, и 0, если движется, в вызвавший скриптовый поток через
     idThread::ReturnInt(). Позволяет скриптам ждать остановки объекта.
================
*/
void idMoveable::Event_IsAtRest( void ) {
	// [EN] Return 1/0 rest state of physics object to script. / [RU] Вернуть в скрипт 1/0 состояния покоя физики.
	idThread::ReturnInt( physicsObj.IsAtRest() );
}

/*
================
idMoveable::Event_EnableDamage
================
*/
/*
================
[EN] idMoveable::Event_EnableDamage: delayed event handler that sets canDamage
     to (enable != 0). Used by EnableDamage() with a duration to restore or
     flip impact damage permission after time passes.
[RU] idMoveable::Event_EnableDamage: обработчик отложенного события, ставящий
     canDamage = (enable != 0). Используется EnableDamage() с длительностью,
     чтобы через время вернуть/переключить разрешение урона при ударах.
@param enable [EN] 0.0 disables impact damage, non-zero enables it / [RU] 0.0 выключает урон, ненулевое включает
================
*/
void idMoveable::Event_EnableDamage( float enable ) {
	// [EN] Set damage permission from float flag. / [RU] Задать разрешение урона из float-флага.
	canDamage = ( enable != 0.0f );
}


/*
=============================================================================
[EN] Section: idBarrel - idMoveable that visually rolls like a cylinder.
     It registers in the class system with no extra events; rolling logic is
     implemented in BarrelThink()/Think() and exported to rendering through
     GetPhysicsToVisualTransform(). No direct gameplay rules are changed, only
     how the barrel looks while sliding across the floor.
[RU] Раздел: idBarrel - idMoveable, визуально катящийся как цилиндр.
     Регистрируется в системе классов без дополнительных событий; логика
     качения реализована в BarrelThink()/Think() и передаётся рендеру через
     GetPhysicsToVisualTransform(). Игровые правила не меняются — только вид
     бочки при скольжении по полу.
=============================================================================
*/
/*
===============================================================================

  idBarrel

===============================================================================
*/

// [EN] Register idBarrel as subclass of idMoveable in the runtime class system (inherits all moveable physics/events). / [RU] Зарегистрировать idBarrel как наследника idMoveable в системе классов (наследует всю физику/события moveable).
CLASS_DECLARATION( idMoveable, idBarrel )
// [EN] Close idBarrel class declaration (no extra event mappings). / [RU] Закрыть объявление класса idBarrel (дополнительных событий нет).
END_CLASS

/*
================
idBarrel::idBarrel
================
*/
/*
================
[EN] idBarrel::idBarrel: constructor. Initializes radius=1, barrelAxis=0,
     lastOrigin=0, lastAxis=identity, additionalRotation=0,
     additionalAxis=identity and enables network synchronization
     (fl.networkSync=true) so clients receive barrel state. Spawn() later
     computes real radius/axis; rolling is purely visual.
[RU] idBarrel::idBarrel: конструктор. Инициализирует radius=1, barrelAxis=0,
     lastOrigin=0, lastAxis=единичная, additionalRotation=0,
     additionalAxis=единичная и включает сетевую синхронизацию
     (fl.networkSync=true), чтобы клиенты получали состояние бочки. Spawn()
     позже считает реальные радиус/ось; качение чисто визуальное.
================
*/
idBarrel::idBarrel() {
	// [EN] Initial visual radius = 1 (recomputed in Spawn from physics bounds). / [RU] Начальный радиус = 1 (пересчитывается в Spawn по границам физики).
	radius = 1.0f;
	// [EN] Initial barrel cylinder axis index = 0 (Spawn sets 2 = Z). / [RU] Начальный индекс оси цилиндра = 0 (Spawn ставит 2 = Z).
	barrelAxis = 0;
	// [EN] Clear previous-frame origin used for rolling math. / [RU] Обнулить origin прошлого кадра для расчёта качения.
	lastOrigin.Zero();
	// [EN] Identity orientation for previous physics axis. / [RU] Единичная ориентация оси физики прошлого кадра.
	lastAxis.Identity();
	// [EN] No accumulated visual roll angle yet. / [RU] Накопленный визуальный угол качения пока нулевой.
	additionalRotation = 0.0f;
	// [EN] Identity visual rotation matrix initially. / [RU] Единичная матрица визуального поворота изначально.
	additionalAxis.Identity();
	// [EN] Enable network synchronization for barrel state (clients need rolling visuals). / [RU] Включить сетевую синхронизацию бочки (клиентам нужен визуал качения).
	fl.networkSync = true;
}

/*
================
idBarrel::Save
================
*/
/*
================
[EN] idBarrel::Save: writes barrel visual-rolling state to a savegame in order:
     radius, barrelAxis, lastOrigin, lastAxis, additionalRotation,
     additionalAxis. Preserves barrel appearance/rolling continuity after load.
[RU] idBarrel::Save: записывает состояние визуального качения бочки в
     сохранение в порядке: radius, barrelAxis, lastOrigin, lastAxis,
     additionalRotation, additionalAxis. Сохраняет вид/непрерывность качения
     после загрузки.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idBarrel::Save( idSaveGame *savefile ) const {
	// [EN] Save barrel cylinder radius. / [RU] Сохранить радиус цилиндра бочки.
	savefile->WriteFloat( radius );
	// [EN] Save cylinder axis index. / [RU] Сохранить индекс оси цилиндра.
	savefile->WriteInt( barrelAxis );
	// [EN] Save previous-frame origin. / [RU] Сохранить origin прошлого кадра.
	savefile->WriteVec3( lastOrigin );
	// [EN] Save previous-frame orientation matrix. / [RU] Сохранить матрицу ориентации прошлого кадра.
	savefile->WriteMat3( lastAxis );
	// [EN] Save accumulated visual roll angle. / [RU] Сохранить накопленный визуальный угол качения.
	savefile->WriteFloat( additionalRotation );
	// [EN] Save accumulated visual rotation matrix. / [RU] Сохранить накопленную матрицу визуального поворота.
	savefile->WriteMat3( additionalAxis );
}

/*
================
idBarrel::Restore
================
*/
/*
================
[EN] idBarrel::Restore: reads back radius, barrelAxis, lastOrigin, lastAxis,
     additionalRotation, additionalAxis in Save() order, restoring rolling
     visuals after loading a save.
[RU] idBarrel::Restore: читает radius, barrelAxis, lastOrigin, lastAxis,
     additionalRotation, additionalAxis в порядке Save(), восстанавливая
     визуал качения после загрузки сохранения.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idBarrel::Restore( idRestoreGame *savefile ) {
	// [EN] Restore barrel radius. / [RU] Восстановить радиус бочки.
	savefile->ReadFloat( radius );
	// [EN] Restore cylinder axis index. / [RU] Восстановить индекс оси цилиндра.
	savefile->ReadInt( barrelAxis );
	// [EN] Restore previous origin. / [RU] Восстановить прошлый origin.
	savefile->ReadVec3( lastOrigin );
	// [EN] Restore previous orientation matrix. / [RU] Восстановить прошлую матрицу ориентации.
	savefile->ReadMat3( lastAxis );
	// [EN] Restore accumulated roll angle. / [RU] Восстановить накопленный угол качения.
	savefile->ReadFloat( additionalRotation );
	// [EN] Restore visual rotation matrix. / [RU] Восстановить матрицу визуального поворота.
	savefile->ReadMat3( additionalAxis );
}

/*
================
idBarrel::BarrelThink
================
*/
/*
================
[EN] idBarrel::BarrelThink: advances barrel physics via RunPhysics() then, if
     the body was not already at rest, compares how far it moved along the
     ground (projected perpendicular to gravity) with how much it rotated about
     its cylinder axis. When the glass/barrel slides further than it rotates
     on the ground and is not aligned with gravity, extra angle
     180*(movedDistance - rotatedDistance)/(radius*PI) is added/subtracted
     to additionalRotation depending on slide direction, and additionalAxis
     is rebuilt with idRotation. This visually makes the barrel roll instead
     of slide; lastOrigin/lastAxis are remembered and Present() updates the
     render transform. Gameplay physics stays normal rigid-body sliding.
[RU] idBarrel::BarrelThink: продвигает физику через RunPhysics(); если тело
     не спало, сравнивает, как далеко оно сдвинулось по земле (перпендикулярно
     гравитации), с тем, сколько успело повернуться вокруг оси цилиндра. Если
     бочка скользит дальше, чем катится, и не выровнена по гравитации, к
     additionalRotation прибавляется/вычитается угол
     180*(movedDistance - rotatedDistance)/(radius*PI), а additionalAxis
     перестраивается через idRotation. Визуально бочка катится вместо
     скольжения; запоминаются lastOrigin/lastAxis, Present() обновляет
     визуальное преобразование. Игровая физика остаётся обычным скольжением.
================
*/
void idBarrel::BarrelThink( void ) {
	// [EN] Local bools: was body at rest before physics, does it touch ground now. / [RU] Локальные bool: спало ли тело до физики и касается ли земли сейчас.
	bool wasAtRest, onGround;
	// [EN] Local floats: ground travel, rotated hull distance, roll angle. / [RU] Локальные float: пройденный по земле путь, путь по ободу и угол поворота.
	float movedDistance, rotatedDistance, angle;
	// [EN] Local vectors: current origin, gravity normal and movement direction. / [RU] Локальные векторы: текущий origin, нормаль гравитации и направление движения.
	idVec3 curOrigin, gravityNormal, dir;
	// [EN] Local matrices: current physics orientation and axis alignment helper. / [RU] Локальные матрицы: текущая ориентация физики и вспомогательная ось.
	idMat3 curAxis, axis;

	// [EN] Remember whether physics was asleep before this update. / [RU] Запомнить, спала ли физика до этого обновления.
	wasAtRest = IsAtRest();

	// run physics
	// [EN] Existing comment "run physics" translated: advance rigid-body simulation one step. / [RU] Перевод комментария «run physics»: выполнить один шаг симуляции тела.
	RunPhysics();

	// only need to give the visual model an additional rotation if the physics were run
	// [EN] Existing comment above translated: compute additional visual rotation only if physics actually ran (body moved/woke). / [RU] Перевод комментария выше: считать дополнительный визуальный поворот только если физика реально работала (тело двигалось/проснулось).
	if ( !wasAtRest ) {

		// current physics state
		// [EN] Existing comment "current physics state" translated: read ground contact flag, origin and orientation after physics. / [RU] Перевод комментария «current physics state»: прочитать флаг контакта с землёй, origin и ориентацию после физики.
		onGround = GetPhysics()->HasGroundContacts();
		// [EN] Store current physics origin. / [RU] Запомнить текущий origin физики.
		curOrigin = GetPhysics()->GetOrigin();
		// [EN] Store current physics axis matrix. / [RU] Запомнить текущую матрицу осей физики.
		curAxis = GetPhysics()->GetAxis();

		// if the barrel is on the ground
		// [EN] Existing comment "if the barrel is on the ground" translated: rolling logic only applies while touching ground. / [RU] Перевод комментария «if the barrel is on the ground»: логика качения работает только при контакте с землёй.
		if ( onGround ) {
			// [EN] Read gravity direction normal at current location. / [RU] Прочитать нормаль направления гравитации в текущем месте.
			gravityNormal = GetPhysics()->GetGravityNormal();

			// [EN] Displacement vector since previous BarrelThink frame. / [RU] Вектор перемещения с прошлого кадра BarrelThink.
			dir = curOrigin - lastOrigin;
			// [EN] Project displacement onto plane perpendicular to gravity (ground travel). / [RU] Спроецировать перемещение на плоскость, перпендикулярную гравитации (путь по земле).
			dir -= gravityNormal * dir * gravityNormal;
			// [EN] Squared length of ground travel (cheap non-zero test). / [RU] Квадрат длины пути по земле (дешёвая проверка на ненулевость).
			movedDistance = dir.LengthSqr();

			// if the barrel moved and the barrel is not aligned with the gravity direction
			// [EN] Existing comment above translated: barrel moved on ground and cylinder axis is not aligned with gravity (abs dot < 0.7)? / [RU] Перевод комментария выше: бочка сдвинулась по земле и ось цилиндра не выровнена с гравитацией (|dot| < 0.7)?
			if ( movedDistance > 0.0f && idMath::Fabs( gravityNormal * curAxis[barrelAxis] ) < 0.7f ) {

				// barrel movement since last think frame orthogonal to the barrel axis
				// [EN] Existing comment "barrel movement since last think frame orthogonal to the barrel axis" translated: take actual ground distance length. / [RU] Перевод комментария «barrel movement since last think frame orthogonal to the barrel axis»: взять реальную длину пути по земле.
				movedDistance = idMath::Sqrt( movedDistance );
				// [EN] Normalize displacement direction. / [RU] Нормализовать направление перемещения.
				dir *= 1.0f / movedDistance;
				// [EN] Keep only movement component perpendicular to barrel axis (sideways rolling distance). / [RU] Оставить только компоненту движения перпендикулярно оси бочки (расстояние бокового качения).
				movedDistance = ( 1.0f - idMath::Fabs( dir * curAxis[barrelAxis] ) ) * movedDistance;

				// get rotation about barrel axis since last think frame
				// [EN] Existing comment "get rotation about barrel axis since last think frame" translated: cosine of angle between previous and current barrel-perpendicular axes. / [RU] Перевод комментария «get rotation about barrel axis since last think frame»: косинус угла между прошлой и текущей перпендикулярной осью бочки.
				angle = lastAxis[(barrelAxis+1)%3] * curAxis[(barrelAxis+1)%3];
				// [EN] Convert cosine to rotation angle in radians. / [RU] Перевести косинус в угол поворота в радианах.
				angle = idMath::ACos( angle );
				// distance along cylinder hull
				// [EN] Existing comment "distance along cylinder hull" translated: arc length rolled along the barrel surface (angle * radius). / [RU] Перевод комментария «distance along cylinder hull»: путь по ободу цилиндра (угол * радиус).
				rotatedDistance = angle * radius;

				// if the barrel moved further than it rotated about it's axis
				// [EN] Existing comment above translated: if ground travel exceeds the distance already explained by rolling, barrel is sliding. / [RU] Перевод комментария выше: если путь по земле больше пути, объяснённого качением, бочка скользит.
				if ( movedDistance > rotatedDistance ) {

					// additional rotation of the visual model to make it look
					// like the barrel rolls instead of slides
					// [EN] Existing comments above translated: add extra visual rotation so the barrel looks like it rolls instead of slides; convert excess distance into degrees along the circumference: 180*(slide)/(radius*PI). / [RU] Перевод комментариев выше: добавить визуальный поворот, чтобы бочка казалась катящейся, а не скользящей; перевести лишний путь в градусы по окружности: 180*(slide)/(radius*PI).
					angle = 180.0f * (movedDistance - rotatedDistance) / (radius * idMath::PI);
					// [EN] Determine roll direction from cross product of gravity normal and barrel axis against slide direction. / [RU] Определить направление качения по знаку векторного произведения нормали гравитации и оси бочки относительно направления скольжения.
					if ( gravityNormal.Cross( curAxis[barrelAxis] ) * dir < 0.0f ) {
						// [EN] Roll one way: increase visual angle. / [RU] Качение в одну сторону: увеличить визуальный угол.
						additionalRotation += angle;
					// [EN] Otherwise roll the opposite way. / [RU] Иначе катить в противоположную сторону.
					} else {
						// [EN] Decrease visual angle. / [RU] Уменьшить визуальный угол.
						additionalRotation -= angle;
					}
					// [EN] Build rotation axis along barrel cylinder axis (positive axis direction). / [RU] Построить ось вращения вдоль оси цилиндра бочки (положительное направление оси).
					dir = vec3_origin;
					// [EN] Select barrel axis component as rotation axis. / [RU] Выбрать компоненту оси бочки как ось вращения.
					dir[barrelAxis] = 1.0f;
					// [EN] Compose visual-only rotation matrix from accumulated angle around barrel axis. / [RU] Составить матрицу визуального поворота из накопленного угла вокруг оси бочки.
					additionalAxis = idRotation( vec3_origin, dir, additionalRotation ).ToMat3();
				}
			}
		}

		// save state for next think
		// [EN] Existing comment "save state for next think" translated: remember current origin for next frame's travel measurement. / [RU] Перевод комментария «save state for next think»: запомнить текущий origin для замера пути на следующем кадре.
		lastOrigin = curOrigin;
		// [EN] Remember current orientation for next frame's rotation measurement. / [RU] Запомнить текущую ориентацию для замера поворота на следующем кадре.
		lastAxis = curAxis;
	}

	// [EN] Present updated entity transform to renderer. / [RU] Передать обновлённое преобразование сущности рендеру.
	Present();
}

/*
================
idBarrel::Think
================
*/
/*
================
[EN] idBarrel::Think: overrides idMoveable::Think. First, if TH_THINK is set,
     follows the initial spline (stopping TH_THINK when done) via
     FollowInitialSplinePath(); then always runs BarrelThink() for physics and
     visual rolling.
[RU] idBarrel::Think: переопределяет idMoveable::Think. Сначала при TH_THINK
     ведёт объект по начальному сплайну (снимая TH_THINK по завершении) через
     FollowInitialSplinePath(); затем всегда вызывает BarrelThink() для физики
     и визуального качения.
================
*/
void idBarrel::Think( void ) {
	// [EN] Initial spline following active? / [RU] Активно движение по начальному сплайну?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Continue following spline while it remains active? / [RU] Продолжать движение по сплайну, пока он активен?
		if ( !FollowInitialSplinePath() ) {
			// [EN] Spline finished: clear TH_THINK. / [RU] Сплайн завершён: снять TH_THINK.
			BecomeInactive( TH_THINK );
		}
	}

	// [EN] Run barrel physics + visual rolling update. / [RU] Выполнить физику бочки и обновление визуального качения.
	BarrelThink();
}

/*
================
idBarrel::GetPhysicsToVisualTransform
================
*/
/*
================
[EN] idBarrel::GetPhysicsToVisualTransform: provides the visual-only offset
     from physics to render model. Sets origin to zero and axis to
     additionalAxis (accumulated roll rotation), returns true so the renderer
     applies it. Makes sliding barrels appear to roll.
[RU] idBarrel::GetPhysicsToVisualTransform: задаёт визуальное преобразование
     от физики к модели рендера. Origin = 0, axis = additionalAxis
     (накопленный поворот качения), возвращает true, чтобы рендер применил
     его. Заставляет скользящие бочки выглядеть катящимися.
@param origin [EN] Output visual origin offset (set to zero) / [RU] Выходное смещение визуального origin (ставится 0)
@param axis [EN] Output visual rotation matrix (set to additionalAxis) / [RU] Выходная матрица визуального поворота (additionalAxis)
@return [EN] Always true (transform is supplied) / [RU] Всегда true (преобразование задаётся)
================
*/
bool idBarrel::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	// [EN] No visual position offset. / [RU] Нет визуального смещения позиции.
	origin = vec3_origin;
	// [EN] Apply accumulated roll rotation matrix visually. / [RU] Применить накопленную матрицу поворота качения визуально.
	axis = additionalAxis;
	// [EN] Tell renderer the transform is valid. / [RU] Сообщить рендеру, что преобразование действительно.
	return true;
}

/*
================
idBarrel::Spawn
================
*/
/*
================
[EN] idBarrel::Spawn: assumes a vertical barrel. Computes cylinder radius as
     half of physics X bounds width, fixes barrelAxis = 2 (Z), saves initial
     origin/axis as previous-frame references and resets additionalRotation
     and additionalAxis. Called as part of the entity's Spawn chain after
     idMoveable::Spawn() sets up physics; prepares rolling math.
[RU] idBarrel::Spawn: предполагает вертикальную бочку. Считает радиус
     цилиндра как половину ширины физических границ по X, фиксирует
     barrelAxis = 2 (Z), сохраняет начальные origin/axis как прошлый кадр и
     сбрасывает additionalRotation/additionalAxis. Вызывается в цепочке Spawn
     после idMoveable::Spawn(); готовит расчёт качения.
================
*/
void idBarrel::Spawn( void ) {
	// [EN] Local bounds reference: axis-aligned bounds of barrel collision/physics model. / [RU] Локальная ссылка на bounds: габариты коллизионной/физической модели бочки.
	const idBounds &bounds = GetPhysics()->GetBounds();

	// radius of the barrel cylinder
	// [EN] Existing comment "radius of the barrel cylinder" translated: half width along X gives cylinder radius. / [RU] Перевод комментария «radius of the barrel cylinder»: половина ширины по X даёт радиус цилиндра.
	radius = ( bounds[1][0] - bounds[0][0] ) * 0.5f;

	// always a vertical barrel with cylinder axis parallel to the z-axis
	// [EN] Existing comment "always a vertical barrel with cylinder axis parallel to the z-axis" translated: set axis index 2 = Z. / [RU] Перевод комментария «always a vertical barrel with cylinder axis parallel to the z-axis»: задать индекс оси 2 = Z.
	barrelAxis = 2;

	// [EN] Initial previous-frame origin = current physics origin. / [RU] Начальный origin прошлого кадра = текущий origin физики.
	lastOrigin = GetPhysics()->GetOrigin();
	// [EN] Initial previous-frame axis = current physics axis. / [RU] Начальная ось прошлого кадра = текущая ось физики.
	lastAxis = GetPhysics()->GetAxis();

	// [EN] Start with zero visual roll angle. / [RU] Начать с нулевого визуального угла качения.
	additionalRotation = 0.0f;
	// [EN] Start with identity visual rotation matrix. / [RU] Начать с единичной матрицы визуального поворота.
	additionalAxis.Identity();
}

/*
================
idBarrel::ClientPredictionThink
================
*/
/*
================
[EN] idBarrel::ClientPredictionThink: client-side prediction entry point;
     simply calls Think() so barrels predict rolling visuals like the server.
[RU] idBarrel::ClientPredictionThink: точка входа клиентского предсказания;
     просто вызывает Think(), чтобы визуал качения бочки предсказывался как
     на сервере.
================
*/
void idBarrel::ClientPredictionThink( void ) {
	// [EN] Run standard barrel Think update. / [RU] Выполнить обычное обновление бочки Think.
	Think();
}


/*
=============================================================================
[EN] Section: idExplodingBarrel - idBarrel that can burn and explode when
     damaged or activated. State enum explode_state_t: NORMAL (intact),
     BURNING (fuse running), BURNEXPIRED (fuse done -> Killed explodes),
     EXPLODING (explosion effects already started). Explosion hides the barrel,
     deals radius splash damage, spawns debris/fx, optionally respawns it or
     removes it, and replicates EVENT_EXPLODE to clients. Affects combat:
     exploding barrels damage players, monsters and nearby objects.
[RU] Раздел: idExplodingBarrel - idBarrel, который горит и взрывается от
     урона или активации. Состояния explode_state_t: NORMAL (целая), BURNING
     (идёт фитиль), BURNEXPIRED (фитиль догорел -> Killed взрывает),
     EXPLODING (эффекты взрыва уже запущены). Взрыв скрывает бочку, наносит
     радиусный урон, создаёт обломки/fx, при необходимости возрождает или
     удаляет её и реплицирует EVENT_EXPLODE клиентам. Влияет на бой: взрывы
     ранят игрока, монстров и соседние объекты.
=============================================================================
*/
/*
===============================================================================

idExplodingBarrel

===============================================================================
*/
// [EN] Event definition EV_Respawn ("<respawn>"): internal event that tries to respawn the barrel at its saved spawn origin/axis (reposted if a player is too close). / [RU] Определение события EV_Respawn ("<respawn>"): внутреннее событие попытки возрождения бочки в сохранённых origin/axis (перезапускается, если игрок слишком близко).
const idEventDef EV_Respawn( "<respawn>" );
// [EN] Event definition EV_TriggerTargets ("<triggertargets>"): internal event that activates the barrel's targets. / [RU] Определение события EV_TriggerTargets ("<triggertargets>"): внутреннее событие активации целей бочки.
const idEventDef EV_TriggerTargets( "<triggertargets>" );

/*
=============================================================================
[EN] idExplodingBarrel class registration and event table. Inherits barrel
     physics/rolling and adds activation-triggered explosion, delayed respawn,
     delayed explosion (fuse) and target triggering. Registered as subclass of
     idBarrel.
[RU] Регистрация класса idExplodingBarrel и таблица событий. Наследует физику/
     качение бочки и добавляет взрыв по активации, отложенный респаун,
     отложенный взрыв (фитиль) и запуск целей. Зарегистрирован как наследник
     idBarrel.
=============================================================================
*/
// [EN] Register idExplodingBarrel as subclass of idBarrel. / [RU] Зарегистрировать idExplodingBarrel как наследника idBarrel.
CLASS_DECLARATION( idBarrel, idExplodingBarrel )
	// [EN] Map EV_Activate to Event_Activate (immediately explode barrel). / [RU] Связать EV_Activate с Event_Activate (немедленный взрыв бочки).
	EVENT( EV_Activate,					idExplodingBarrel::Event_Activate )
	// [EN] Map EV_Respawn to Event_Respawn (try respawn at original spot). / [RU] Связать EV_Respawn с Event_Respawn (попытка респауна на исходном месте).
	EVENT( EV_Respawn,					idExplodingBarrel::Event_Respawn )
	// [EN] Map EV_Explode to Event_Explode (fuse expiry handler). / [RU] Связать EV_Explode с Event_Explode (обработчик окончания фитиля).
	EVENT( EV_Explode,					idExplodingBarrel::Event_Explode )
	// [EN] Map EV_TriggerTargets to Event_TriggerTargets. / [RU] Связать EV_TriggerTargets с Event_TriggerTargets.
	EVENT( EV_TriggerTargets,			idExplodingBarrel::Event_TriggerTargets )
// [EN] Close idExplodingBarrel event table. / [RU] Закрыть таблицу событий idExplodingBarrel.
END_CLASS

/*
================
idExplodingBarrel::idExplodingBarrel
================
*/
/*
================
[EN] idExplodingBarrel::idExplodingBarrel: constructor. Zeroes spawnOrigin and
     spawnAxis, sets state=NORMAL, render handles particleModelDefHandle and
     lightDefHandle to -1, clears particleRenderEntity/light structs and timers
     particleTime/lightTime/time. Spawn() later fills real values.
[RU] idExplodingBarrel::idExplodingBarrel: конструктор. Обнуляет spawnOrigin и
     spawnAxis, ставит state=NORMAL, хэндлы particleModelDefHandle и
     lightDefHandle в -1, очищает структуры particleRenderEntity/light и
     таймеры particleTime/lightTime/time. Spawn() заполняет реальные значения.
================
*/
idExplodingBarrel::idExplodingBarrel() {
	// [EN] Zero saved respawn origin. / [RU] Обнулить сохранённый origin респауна.
	spawnOrigin.Zero();
	// [EN] Zero saved respawn axis. / [RU] Обнулить сохранённую ось респауна.
	spawnAxis.Zero();
	// [EN] Barrel starts intact (not burning/exploding). / [RU] Бочка изначально целая (не горит/не взрывается).
	state = NORMAL;
	// [EN] No particle render entity handle yet. / [RU] Хэндла сущности частиц ещё нет.
	particleModelDefHandle = -1;
	// [EN] No point light handle yet. / [RU] Хэндла точечного света ещё нет.
	lightDefHandle = -1;
	// [EN] Clear particle render entity description. / [RU] Очистить описание сущности частиц.
	memset( &particleRenderEntity, 0, sizeof( particleRenderEntity ) );
	// [EN] Clear point light description. / [RU] Очистить описание точечного света.
	memset( &light, 0, sizeof( light ) );
	// [EN] Reset particle creation timestamp. / [RU] Сбросить метку времени создания частиц.
	particleTime = 0;
	// [EN] Reset light creation timestamp. / [RU] Сбросить метку времени создания света.
	lightTime = 0;
	// [EN] Reset stored custom time float. / [RU] Сбросить сохранённое время time.
	time = 0.0f;
}

/*
================
idExplodingBarrel::~idExplodingBarrel
================
*/
/*
================
[EN] idExplodingBarrel::~idExplodingBarrel: destructor. Frees the particle
     render entity (if handle valid) and point light (if handle valid) from the
     render world so no stray smoke/light remains after entity removal.
[RU] idExplodingBarrel::~idExplodingBarrel: деструктор. Освобождает сущность
     частиц и точечный свет в мире рендера (если хэндлы действительны), чтобы
     после удаления сущности не оставалось дыма/света.
================
*/
idExplodingBarrel::~idExplodingBarrel() {
	// [EN] Valid particle entity handle? / [RU] Действителен ли хэндл сущности частиц?
	if ( particleModelDefHandle >= 0 ){
		// [EN] Free particle entity from render world. / [RU] Освободить сущность частиц в мире рендера.
		gameRenderWorld->FreeEntityDef( particleModelDefHandle );
	}
	// [EN] Valid light handle? / [RU] Действителен ли хэндл света?
	if ( lightDefHandle >= 0 ) {
		// [EN] Free light definition from render world. / [RU] Освободить источник света в мире рендера.
		gameRenderWorld->FreeLightDef( lightDefHandle );
	}
}

/*
================
idExplodingBarrel::Save
================
*/
/*
================
[EN] idExplodingBarrel::Save: writes spawn origin/axis, explode state,
     particle/light render handles, full particleRenderEntity and renderLight
     structs, and timers particleTime/lightTime/time into a savegame.
     Restores burning/explosion state across saves.
[RU] idExplodingBarrel::Save: записывает spawn origin/axis, состояние взрыва,
     хэндлы частиц/света, полные структуры particleRenderEntity и renderLight,
     таймеры particleTime/lightTime/time в сохранение. Восстанавливает
     состояние горения/взрыва при загрузке.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idExplodingBarrel::Save( idSaveGame *savefile ) const {
	// [EN] Save respawn origin vector. / [RU] Сохранить вектор spawnOrigin.
	savefile->WriteVec3( spawnOrigin );
	// [EN] Save respawn orientation matrix. / [RU] Сохранить матрицу spawnAxis.
	savefile->WriteMat3( spawnAxis );

	// [EN] Save explode_state_t as integer. / [RU] Сохранить explode_state_t как int.
	savefile->WriteInt( state );
	// [EN] Save particle handle. / [RU] Сохранить хэндл частиц.
	savefile->WriteInt( particleModelDefHandle );
	// [EN] Save light handle. / [RU] Сохранить хэндл света.
	savefile->WriteInt( lightDefHandle );

	// [EN] Save particle render entity description. / [RU] Сохранить описание сущности частиц.
	savefile->WriteRenderEntity( particleRenderEntity );
	// [EN] Save render light description. / [RU] Сохранить описание источника света.
	savefile->WriteRenderLight( light );

	// [EN] Save particle timer. / [RU] Сохранить таймер частиц.
	savefile->WriteInt( particleTime );
	// [EN] Save light timer. / [RU] Сохранить таймер света.
	savefile->WriteInt( lightTime );
	// [EN] Save custom time float. / [RU] Сохранить float time.
	savefile->WriteFloat( time );
}

/*
================
idExplodingBarrel::Restore
================
*/
/*
================
[EN] idExplodingBarrel::Restore: reads back every field written by Save() in
     order: spawnOrigin, spawnAxis, state, particleModelDefHandle,
     lightDefHandle, particleRenderEntity, light, particleTime, lightTime,
     time. Restores barrel explosion/burning state after load.
[RU] idExplodingBarrel::Restore: читает все поля Save() в порядке:
     spawnOrigin, spawnAxis, state, particleModelDefHandle, lightDefHandle,
     particleRenderEntity, light, particleTime, lightTime, time.
     Восстанавливает состояние взрыва/горения бочки после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idExplodingBarrel::Restore( idRestoreGame *savefile ) {
	// [EN] Restore spawnOrigin. / [RU] Восстановить spawnOrigin.
	savefile->ReadVec3( spawnOrigin );
	// [EN] Restore spawnAxis. / [RU] Восстановить spawnAxis.
	savefile->ReadMat3( spawnAxis );

	// [EN] Restore state via int reference cast. / [RU] Восстановить state через приведение ссылки к int.
	savefile->ReadInt( (int &)state );
	// [EN] Restore particle handle via int reference cast. / [RU] Восстановить хэндл частиц через int-ссылку.
	savefile->ReadInt( (int &)particleModelDefHandle );
	// [EN] Restore light handle via int reference cast. / [RU] Восстановить хэндл света через int-ссылку.
	savefile->ReadInt( (int &)lightDefHandle );

	// [EN] Restore particle render entity description. / [RU] Восстановить описание сущности частиц.
	savefile->ReadRenderEntity( particleRenderEntity );
	// [EN] Restore render light description. / [RU] Восстановить описание источника света.
	savefile->ReadRenderLight( light );

	// [EN] Restore particle timer. / [RU] Восстановить particleTime.
	savefile->ReadInt( particleTime );
	// [EN] Restore light timer. / [RU] Восстановить lightTime.
	savefile->ReadInt( lightTime );
	// [EN] Restore custom time float. / [RU] Восстановить time.
	savefile->ReadFloat( time );
}

/*
================
idExplodingBarrel::Spawn
================
*/
/*
================
[EN] idExplodingBarrel::Spawn: reads "health" (default 5), enables damage,
     saves current physics origin/axis for respawn, sets state=NORMAL, clears
     particle/light handles (-1), timers and render structs, reads spawnarg
     "time" into time. Base idBarrel/idMoveable Spawn chain sets up physics
     and rolling. Makes the barrel a destructible explosive prop.
[RU] idExplodingBarrel::Spawn: читает "health" (по умолчанию 5), включает урон,
     сохраняет текущие origin/axis физики для респауна, ставит state=NORMAL,
     сбрасывает хэндлы частиц/света (-1), таймеры и структуры рендера, читает
     "time" в time. Базовая цепочка idBarrel/idMoveable настраивает физику и
     качение. Делает бочку разрушаемым взрывным объектом.
================
*/
void idExplodingBarrel::Spawn( void ) {
	// [EN] Read barrel health (default 5). / [RU] Прочитать здоровье бочки (по умолчанию 5).
	health = spawnArgs.GetInt( "health", "5" );
	// [EN] Barrel can take damage. / [RU] Бочка может получать урон.
	fl.takedamage = true;
	// [EN] Save initial physics origin for respawn. / [RU] Сохранить начальный origin физики для респауна.
	spawnOrigin = GetPhysics()->GetOrigin();
	// [EN] Save initial physics orientation for respawn. / [RU] Сохранить начальную ориентацию физики для респауна.
	spawnAxis = GetPhysics()->GetAxis();
	// [EN] Start intact. / [RU] Начать целой.
	state = NORMAL;
	// [EN] No particle entity before burning/exploding. / [RU] Нет частиц до горения/взрыва.
	particleModelDefHandle = -1;
	// [EN] No light before burning/exploding. / [RU] Нет света до горения/взрыва.
	lightDefHandle = -1;
	// [EN] Reset light timer. / [RU] Сбросить таймер света.
	lightTime = 0;
	// [EN] Reset particle timer. / [RU] Сбросить таймер частиц.
	particleTime = 0;
	// [EN] Read spawnarg "time" into stored time float. / [RU] Прочитать spawnarg "time" в поле time.
	time = spawnArgs.GetFloat( "time" );
	// [EN] Clear particle render entity. / [RU] Очистить сущность частиц.
	memset( &particleRenderEntity, 0, sizeof( particleRenderEntity ) );
	// [EN] Clear light struct. / [RU] Очистить структуру света.
	memset( &light, 0, sizeof( light ) );
}

/*
================
idExplodingBarrel::Think
================
*/
/*
================
[EN] idExplodingBarrel::Think: runs idBarrel::BarrelThink() for physics and
     rolling. If a light exists: while BURNING, ramps RGB/ALPHA brightness
     from 0 to 1 over 250 ms from lightTime, moves light to barrel bounds
     center and updates render light; otherwise after 250 ms frees the light
     and returns. On server (not client) when state is neither BURNING nor
     EXPLODING, clears TH_THINK and returns (idle barrels stop thinking). If
     particle entity exists, moves/updates it at barrel bounds center. Drives
     burning/explosion visuals; gameplay state unchanged except thinking flag.
[RU] idExplodingBarrel::Think: выполняет idBarrel::BarrelThink() для физики и
     качения. Если есть свет: в состоянии BURNING наращивает яркость RGB/ALPHA
     от 0 до 1 за 250 мс по lightTime, ставит свет в центр bounds бочки и
     обновляет его; иначе через 250 мс освобождает свет и выходит. На сервере
     (не клиенте), если состояние не BURNING и не EXPLODING, снимает TH_THINK
     и выходит (спокойные бочки не обновляются). При наличии частиц двигает/
     обновляет их в центре bounds бочки. Управляет визуалом горения/взрыва;
     игровое состояние не меняется, кроме флага обновления.
================
*/
void idExplodingBarrel::Think( void ) {
	// [EN] Run barrel physics and rolling logic. / [RU] Выполнить физику и логику качения бочки.
	idBarrel::BarrelThink();

	// [EN] Active burning/explosion light exists? / [RU] Есть активный свет горения/взрыва?
	if ( lightDefHandle >= 0 ){
		// [EN] Barrel currently burning (fuse phase)? / [RU] Бочка сейчас горит (фаза фитиля)?
		if ( state == BURNING ) {
			// ramp the color up over 250 ms
			// [EN] Existing comment "ramp the color up over 250 ms" translated: compute brightness fraction pct from elapsed time since light creation. / [RU] Перевод комментария «ramp the color up over 250 ms»: вычислить долю яркости pct по времени с момента создания света.
			float pct = (gameLocal.time - lightTime) / 250.f;
			// [EN] Fraction exceeded 1? / [RU] Доля превысила 1?
			if ( pct > 1.0f ) {
				// [EN] Clamp brightness to full. / [RU] Ограничить яркость максимумом.
				pct = 1.0f;
			}
			// [EN] Place light at center of barrel's absolute bounds. / [RU] Поставить свет в центр абсолютных bounds бочки.
			light.origin = physicsObj.GetAbsBounds().GetCenter();
			// [EN] Light has no rotation. / [RU] У света нет поворота.
			light.axis = mat3_identity;
			// [EN] Set red brightness ramp value. / [RU] Задать красную компоненту яркости.
			light.shaderParms[ SHADERPARM_RED ] = pct;
			// [EN] Set green brightness ramp value. / [RU] Задать зелёную компоненту яркости.
			light.shaderParms[ SHADERPARM_GREEN ] = pct;
			// [EN] Set blue brightness ramp value. / [RU] Задать синюю компоненту яркости.
			light.shaderParms[ SHADERPARM_BLUE ] = pct;
			// [EN] Set alpha brightness ramp value. / [RU] Задать альфа-компоненту яркости.
			light.shaderParms[ SHADERPARM_ALPHA ] = pct;
			// [EN] Send updated light parameters to render world. / [RU] Отправить обновлённые параметры света в мир рендера.
			gameRenderWorld->UpdateLightDef( lightDefHandle, &light );
		// [EN] Not burning: light is fading out/expired. / [RU] Не горит: свет затухает/истёк.
		} else {
			// [EN] More than 250 ms since light was created/updated? / [RU] Прошло больше 250 мс с создания/обновления света?
			if ( gameLocal.time - lightTime > 250 ) {
				// [EN] Free expired light. / [RU] Освободить истёкший свет.
				gameRenderWorld->FreeLightDef( lightDefHandle );
				// [EN] Clear light handle. / [RU] Сбросить хэндл света.
				lightDefHandle = -1;
			}
			// [EN] Return early while light fade-out was handled (skip particle/server logic). / [RU] Выйти раньше после обработки затухания света (пропустить частицы/сервер).
			return;
		}
	}

	// [EN] On server, if barrel is neither burning nor exploding, stop thinking. / [RU] На сервере, если бочка не горит и не взрывается, прекратить обновление.
	if ( !gameLocal.isClient && state != BURNING && state != EXPLODING ) {
		// [EN] Deactivate TH_THINK for idle barrel. / [RU] Снять TH_THINK для спокойной бочки.
		BecomeInactive( TH_THINK );
		// [EN] Return without updating particles. / [RU] Выйти без обновления частиц.
		return;
	}

	// [EN] Particle entity exists? / [RU] Существует ли сущность частиц?
	if ( particleModelDefHandle >= 0 ){
		// [EN] Move particle model to barrel bounds center. / [RU] Поместить модель частиц в центр bounds бочки.
		particleRenderEntity.origin = physicsObj.GetAbsBounds().GetCenter();
		// [EN] Particles have no rotation. / [RU] У частиц нет поворота.
		particleRenderEntity.axis = mat3_identity;
		// [EN] Update particle render entity in render world. / [RU] Обновить сущность частиц в мире рендера.
		gameRenderWorld->UpdateEntityDef( particleModelDefHandle, &particleRenderEntity );
	}
}

/*
================
idExplodingBarrel::AddParticles
================
*/
/*
================
[EN] idExplodingBarrel::AddParticles: adds/replaces the particle model
     (smoke/fire) attached to barrel center. If name non-empty: frees old
     particle entity, clears particleRenderEntity, finds DECL_MODELDEF by name;
     if found, places it at barrel bounds center with identity axis, uses
     modelDef->ModelHandle() (falling back to renderModelManager->FindModel),
     sets shader parms RGB/ALPHA to rgb (0 for burning, 1 for normal smoke),
     TIMEOFFSET to -seconds(realClientTime), DIVERSITY to 1 for burning or
     random 0..89 otherwise; adds render entity, activates TH_THINK when
     burn=true and records particleTime. Creates visible smoke/fire.
[RU] idExplodingBarrel::AddParticles: добавляет/заменяет модель частиц (дым/огонь)
     в центре бочки. При непустом name: освобождает старую сущность, очищает
     particleRenderEntity, ищет DECL_MODELDEF по имени; если найдена, ставит в
     центр bounds бочки с единичной осью, берёт modelDef->ModelHandle() (или
     renderModelManager->FindModel), задаёт RGB/ALPHA = rgb (0 для горения, 1
     для обычного дыма), TIMEOFFSET = -секунды(realClientTime), DIVERSITY = 1
     для горения или случайный 0..89 иначе; добавляет сущность, при burn=true
     включает TH_THINK и запоминает particleTime. Создаёт видимый дым/огонь.
@param name [EN] Model/material name of particle effect (NULL/empty = no-op) / [RU] Имя модели/материала частиц (NULL/пусто — ничего)
@param burn [EN] true for burning fire particles, false for explosion/detonation smoke / [RU] true для частиц горения, false для дыма взрыва/детонации
================
*/
void idExplodingBarrel::AddParticles( const char *name, bool burn ) {
	// [EN] Non-empty particle model name? / [RU] Непустое имя модели частиц?
	if ( name && *name ) {
		// [EN] Previous particle entity exists? / [RU] Предыдущая сущность частиц существует?
		if ( particleModelDefHandle >= 0 ){
			// [EN] Free previous particle render entity. / [RU] Освободить предыдущую сущность частиц.
			gameRenderWorld->FreeEntityDef( particleModelDefHandle );
		}
		// [EN] Reset particle render entity fields. / [RU] Очистить поля сущности частиц.
		memset( &particleRenderEntity, 0, sizeof ( particleRenderEntity ) );
		// [EN] Look up model definition by name (DECL_MODELDEF) and cast. / [RU] Найти определение модели по имени (DECL_MODELDEF) и привести тип.
		const idDeclModelDef *modelDef = static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name ) );
		// [EN] Model definition exists? / [RU] Определение модели найдено?
		if ( modelDef ) {
			// [EN] Position particle model at barrel bounds center. / [RU] Поместить модель частиц в центр bounds бочки.
			particleRenderEntity.origin = physicsObj.GetAbsBounds().GetCenter();
			// [EN] Particle model uses world identity orientation. / [RU] Модель частиц использует единичную мировую ориентацию.
			particleRenderEntity.axis = mat3_identity;
			// [EN] Use render model handle from model definition. / [RU] Взять хэндл модели рендера из modelDef.
			particleRenderEntity.hModel = modelDef->ModelHandle();
			// [EN] Burning particles use rgb=0 (blackened fire model), normal explosion smoke uses rgb=1 (white). / [RU] Частицы горения используют rgb=0 (затемнённая модель огня), обычный дым взрыва — rgb=1 (белый).
			float rgb = ( burn ) ? 0.0f : 1.0f;
			// [EN] Set red shader parameter. / [RU] Задать красный параметр шейдера.
			particleRenderEntity.shaderParms[ SHADERPARM_RED ] = rgb;
			// [EN] Set green shader parameter. / [RU] Задать зелёный параметр шейдера.
			particleRenderEntity.shaderParms[ SHADERPARM_GREEN ] = rgb;
			// [EN] Set blue shader parameter. / [RU] Задать синий параметр шейдера.
			particleRenderEntity.shaderParms[ SHADERPARM_BLUE ] = rgb;
			// [EN] Set alpha shader parameter. / [RU] Задать альфа-параметр шейдера.
			particleRenderEntity.shaderParms[ SHADERPARM_ALPHA ] = rgb;
			// [EN] Offset particle animation time by negative current real time (starts at phase 0). / [RU] Сместить время анимации частиц на минус текущее real time (старт с фазы 0).
			particleRenderEntity.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.realClientTime );
			// [EN] Diversity: 1 for burning, random 0..89 for explosion smoke variation. / [RU] Diversity: 1 для горения, случайное 0..89 для разнообразия дыма взрыва.
			particleRenderEntity.shaderParms[ SHADERPARM_DIVERSITY ] = ( burn ) ? 1.0f : gameLocal.random.RandomInt( 90 );
			// [EN] Model handle missing from modelDef fallback? / [RU] Хэндл модели отсутствует в modelDef?
			if ( !particleRenderEntity.hModel ) {
				// [EN] Fallback: find render model directly in renderModelManager. / [RU] Запасной вариант: найти модель рендера напрямую в renderModelManager.
				particleRenderEntity.hModel = renderModelManager->FindModel( name );
			}
			// [EN] Add particle entity to render world and store handle. / [RU] Добавить сущность частиц в мир рендера и сохранить хэндл.
			particleModelDefHandle = gameRenderWorld->AddEntityDef( &particleRenderEntity );
			// [EN] Burning particles require continued Think updates? / [RU] Частицам горения нужно постоянное обновление Think?
			if ( burn ) {
				// [EN] Activate TH_THINK so barrel keeps updating burning effects. / [RU] Включить TH_THINK, чтобы бочка продолжала обновлять горение.
				BecomeActive( TH_THINK );
			}
			// [EN] Record particle creation real time. / [RU] Запомнить реальное время создания частиц.
			particleTime = gameLocal.realClientTime;
		}
	}
}

/*
================
idExplodingBarrel::AddLight
================
*/
/*
================
[EN] idExplodingBarrel::AddLight: adds/replaces a point light effect at the
     barrel. Frees previous light if any, clears light struct, sets identity
     axis, radius from spawnarg "light_radius" (x=y=z), origin at barrel
     physics origin +128 Z, pointLight=true, shader=material(name), all shader
     parms RGBA=2.0, adds light to render world, records lightTime and
     activates TH_THINK. Note: `burn` parameter is declared but unused in
     stock code. Produces visible explosion/burning light.
[RU] idExplodingBarrel::AddLight: добавляет/заменяет точечный свет у бочки.
     Освобождает старый свет, очищает структуру, ставит единичную ось, радиус
     из "light_radius" (x=y=z), origin в origin физики бочки +128 по Z,
     pointLight=true, шейдер material(name), все RGBA-параметры = 2.0,
     добавляет свет в мир рендера, запоминает lightTime и включает TH_THINK.
     Примечание: параметр `burn` объявлен, но в стоковом коде не используется.
     Создаёт видимый свет взрыва/горения.
@param name [EN] Material/shader name of the light / [RU] Имя материала/шейдера света
@param burn [EN] Declared but unused in stock code / [RU] Объявлен, но не используется в стоковом коде
================
*/
void idExplodingBarrel::AddLight( const char *name, bool burn ) {
	// [EN] Previous light exists? / [RU] Предыдущий свет существует?
	if ( lightDefHandle >= 0 ){
		// [EN] Free previous light from render world. / [RU] Освободить предыдущий свет из мира рендера.
		gameRenderWorld->FreeLightDef( lightDefHandle );
	}
	// [EN] Clear light structure before filling. / [RU] Очистить структуру света перед заполнением.
	memset( &light, 0, sizeof ( light ) );
	// [EN] Light orientation identity. / [RU] Ориентация света единичная.
	light.axis = mat3_identity;
	// [EN] Read light radius spawnarg for x component. / [RU] Прочитать радиус света для компоненты x.
	light.lightRadius.x = spawnArgs.GetFloat( "light_radius" );
	// [EN] Use spherical radius (y=z=x). / [RU] Использовать сферический радиус (y=z=x).
	light.lightRadius.y = light.lightRadius.z = light.lightRadius.x;
	// [EN] Start light at barrel physics origin. / [RU] Начать свет в origin физики бочки.
	light.origin = physicsObj.GetOrigin();
	// [EN] Raise light 128 units above barrel. / [RU] Поднять свет на 128 единиц над бочкой.
	light.origin.z += 128;
	// [EN] Light is omnidirectional point light. / [RU] Свет — всенаправленный точечный источник.
	light.pointLight = true;
	// [EN] Resolve material by name as light shader. / [RU] Найти материал по имени как шейдер света.
	light.shader = declManager->FindMaterial( name );
	// [EN] Initial red intensity = 2.0. / [RU] Начальная красная яркость = 2.0.
	light.shaderParms[ SHADERPARM_RED ] = 2.0f;
	// [EN] Initial green intensity = 2.0. / [RU] Начальная зелёная яркость = 2.0.
	light.shaderParms[ SHADERPARM_GREEN ] = 2.0f;
	// [EN] Initial blue intensity = 2.0. / [RU] Начальная синяя яркость = 2.0.
	light.shaderParms[ SHADERPARM_BLUE ] = 2.0f;
	// [EN] Initial alpha intensity = 2.0. / [RU] Начальная альфа-яркость = 2.0.
	light.shaderParms[ SHADERPARM_ALPHA ] = 2.0f;
	// [EN] Add light to render world and store handle. / [RU] Добавить свет в мир рендера и сохранить хэндл.
	lightDefHandle = gameRenderWorld->AddLightDef( &light );
	// [EN] Record light creation time. / [RU] Запомнить время создания света.
	lightTime = gameLocal.realClientTime;
	// [EN] Activate TH_THINK so Think updates the light. / [RU] Включить TH_THINK, чтобы Think обновлял свет.
	BecomeActive( TH_THINK );
}

/*
================
idExplodingBarrel::ExplodingEffects
================
*/
/*
================
[EN] idExplodingBarrel::ExplodingEffects: plays "snd_explode", then reads and
     applies optional spawnargs: "model_damage" (switch visual model and Show),
     "model_detonate" (AddParticles smoke), "mtr_lightexplode" (AddLight flash)
     and "mtr_burnmark" (project decal at barrel origin along gravity, radius
     128, 96 size). Produces explosion audio/visuals; called on server when
     exploding and on clients on EVENT_EXPLODE. No damage dealt here.
[RU] idExplodingBarrel::ExplodingEffects: играет "snd_explode", затем читает
     необязательные spawnargs: "model_damage" (сменить модель и Show),
     "model_detonate" (частицы дыма через AddParticles), "mtr_lightexplode"
     (вспышка через AddLight) и "mtr_burnmark" (декаль подпалины в origin вдоль
     гравитации, радиус 128, размер 96). Создаёт звук/визуал взрыва;
     вызывается на сервере при взрыве и на клиентах по EVENT_EXPLODE. Урон
     здесь не наносится.
================
*/
void idExplodingBarrel::ExplodingEffects( void ) {
	// [EN] Local pointer: temporary spawnarg string value. / [RU] Локальный указатель: временная строка значения spawnarg.
	const char *temp;

	// [EN] Play explosion sound on any channel. / [RU] Проиграть звук взрыва на любом канале.
	StartSound( "snd_explode", SND_CHANNEL_ANY, 0, false, NULL );

	// [EN] Read "model_damage" spawnarg (damaged/explosion model name). / [RU] Прочитать "model_damage" (модель повреждения/взрыва).
	temp = spawnArgs.GetString( "model_damage" );
	// [EN] Non-empty model name? / [RU] Имя модели непустое?
	if ( *temp != '\0' ) {
		// [EN] Swap visual model to damage model. / [RU] Сменить визуальную модель на модель повреждения.
		SetModel( temp );
		// [EN] Ensure damaged model is visible. / [RU] Убедиться, что модель повреждения видима.
		Show();
	}

	// [EN] Read "model_detonate" spawnarg (detonation smoke/particles). / [RU] Прочитать "model_detonate" (дым/частицы детонации).
	temp = spawnArgs.GetString( "model_detonate" );
	// [EN] Non-empty detonate model name? / [RU] Имя модели детонации непустое?
	if ( *temp != '\0' ) {
		// [EN] Add non-burning explosion smoke particles. / [RU] Добавить частицы дыма взрыва (не горение).
		AddParticles( temp, false );
	}

	// [EN] Read "mtr_lightexplode" spawnarg (explosion light material). / [RU] Прочитать "mtr_lightexplode" (материал света взрыва).
	temp = spawnArgs.GetString( "mtr_lightexplode" );
	// [EN] Non-empty light material? / [RU] Материал света непустой?
	if ( *temp != '\0' ) {
		// [EN] Add explosion light with given material. / [RU] Добавить свет взрыва с указанным материалом.
		AddLight( temp, false );
	}

	// [EN] Read "mtr_burnmark" spawnarg (burn mark decal material). / [RU] Прочитать "mtr_burnmark" (материал декали подпалины).
	temp = spawnArgs.GetString( "mtr_burnmark" );
	// [EN] Non-empty decal material? / [RU] Материал декали непустой?
	if ( *temp != '\0' ) {
		// [EN] Project burn decal at barrel origin along gravity, radius 128, size 96. / [RU] Спроецировать декаль подпалины в origin бочки вдоль гравитации, радиус 128, размер 96.
		gameLocal.ProjectDecal( GetPhysics()->GetOrigin(), GetPhysics()->GetGravity(), 128.0f, true, 96.0f, temp );
	}
}

/*
================
idExplodingBarrel::Killed
================
*/
/*
================
[EN] idExplodingBarrel::Killed: handles fatal damage. Returns immediately if
     barrel is hidden, already EXPLODING or BURNING. Reads "burn" spawnarg:
     if > 0 and state NORMAL, enters BURNING, schedules EV_Explode after
     "burn" seconds, plays "snd_burn" and adds burning particles
     ("model_burn", burn=true), then returns (delayed explosion). Otherwise
     sets state EXPLODING; on server sends EVENT_EXPLODE with current time to
     clients. Hides the barrel and zeroes collision contents before radius
     damage so it does not block explosion traces. Reads "def_splash_damage"
     (default "damage_explosion") and calls gameLocal.RadiusDamage at barrel
     origin (inflictor/attacker/entity = this), then ExplodingEffects().
     Spawns every "def_debris*" entityDef as idDebris, launches it along
     physics Y axis with random x/y spread, sets its death time +1500 ms and
     updates visuals. Stops barrel physics, cancels EV_Explode/EV_Activate;
     if "respawn" > 0 schedules EV_Respawn after that time, else removes
     entity after 5000 ms. If "triggerTargets" is true activates targets.
     Core gameplay behavior: barrels burn as a warning fuse and explode
     hurting nearby players/monsters.
[RU] idExplodingBarrel::Killed: обработка смертельного урона. Сразу выходит,
     если бочка скрыта, уже EXPLODING или BURNING. Читает "burn": если > 0 и
     state NORMAL, переходит в BURNING, планирует EV_Explode через "burn"
     секунд, играет "snd_burn" и добавляет частицы горения ("model_burn",
     burn=true), затем выходит (отложенный взрыв). Иначе ставит EXPLODING; на
     сервере шлёт клиентам EVENT_EXPLODE с текущим временем. Скрывает бочку и
     обнуляет содержимое столкновений до радиусного урона, чтобы она не
     мешала трассировкам взрыва. Читает "def_splash_damage" (по умолчанию
     "damage_explosion") и вызывает gameLocal.RadiusDamage в origin бочки
     (inflictor/attacker/entity = this), затем ExplodingEffects(). Создаёт
     каждую "def_debris*" entityDef как idDebris, запускает её вдоль оси Y
     физики со случайным разбросом x/y, ставит время исчезновения +1500 мс и
     обновляет визуал. Останавливает физику бочки, отменяет EV_Explode/
     EV_Activate; при "respawn" > 0 планирует EV_Respawn через это время,
     иначе удаляет сущность через 5000 мс. При "triggerTargets" активирует
     цели. Ключевое игровое поведение: бочки горят как предупреждающий фитиль
     и взрываются, раня игрока/монстров рядом.
@param inflictor [EN] Entity that caused the lethal damage / [RU] Сущность, нанесшая смертельный урон
@param attacker [EN] Entity credited as attacker / [RU] Сущность, засчитанная атакующим
@param damage [EN] Damage amount (0 from events) / [RU] Величина урона (0 из событий)
@param dir [EN] Damage direction / [RU] Направление урона
@param location [EN] Hit location/joint / [RU] Место/сустав попадания
================
*/
void idExplodingBarrel::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {

	// [EN] Hidden or already burning/exploding barrel cannot trigger another death? / [RU] Скрытая или уже горящая/взрывающаяся бочка не может умереть повторно?
	if ( IsHidden() || state == EXPLODING || state == BURNING ) {
		// [EN] Ignore duplicate fatal damage. / [RU] Игнорировать повторный смертельный урон.
		return;
	}

	// [EN] Read burn fuse duration seconds from spawnarg "burn" (default 0). / [RU] Прочитать длительность фитиля "burn" в секундах (по умолчанию 0).
	float f = spawnArgs.GetFloat( "burn" );
	// [EN] Burn fuse configured and barrel still intact? / [RU] Фитиль задан и бочка ещё целая?
	if ( f > 0.0f && state == NORMAL ) {
		// [EN] Enter BURNING state (fuse running). / [RU] Перейти в состояние BURNING (идёт фитиль).
		state = BURNING;
		// [EN] Schedule EV_Explode after burn seconds. / [RU] Запланировать EV_Explode через burn секунд.
		PostEventSec( &EV_Explode, f );
		// [EN] Play burning start sound. / [RU] Проиграть звук начала горения.
		StartSound( "snd_burn", SND_CHANNEL_ANY, 0, false, NULL );
		// [EN] Add burning particles using "model_burn" (burning mode true). / [RU] Добавить частицы горения из "model_burn" (режим горения true).
		AddParticles( spawnArgs.GetString ( "model_burn", "" ), true );
		// [EN] Return; explosion will happen later via EV_Explode. / [RU] Выйти; взрыв произойдёт позже по EV_Explode.
		return;
	// [EN] No fuse: explode immediately. / [RU] Без фитиля: взорвать сразу.
	} else {
		// [EN] Enter EXPLODING state. / [RU] Перейти в состояние EXPLODING.
		state = EXPLODING;
		// [EN] Running on server? Only server broadcasts network event. / [RU] Работаем на сервере? Только сервер рассылает сетевое событие.
		if ( gameLocal.isServer ) {
			// [EN] Local network message for event payload. / [RU] Локальное сетевое сообщение для данных события.
			idBitMsg	msg;
			// [EN] Local byte buffer for event message data. / [RU] Локальный байтовый буфер данных события.
			byte		msgBuf[MAX_EVENT_PARAM_SIZE];

			// [EN] Initialize message over local buffer. / [RU] Инициализировать сообщение поверх локального буфера.
			msg.Init( msgBuf, sizeof( msgBuf ) );
			// [EN] Write server explosion timestamp into message. / [RU] Записать серверную метку времени взрыва в сообщение.
			msg.WriteLong( gameLocal.time );
			// [EN] Reliably broadcast EVENT_EXPLODE to all clients (except none). / [RU] Надёжно разослать EVENT_EXPLODE всем клиентам (без исключений).
			ServerSendEvent( EVENT_EXPLODE, &msg, false, -1 );
		}
	}

	// do this before applying radius damage so the ent can trace to any damagable ents nearby
	// [EN] Existing comment above translated: hide and disable collisions before RadiusDamage so explosion trace can reach nearby entities unobstructed. / [RU] Перевод комментария выше: скрыть бочку и отключить столкновения до RadiusDamage, чтобы трассировка взрыва дошла до ближайших сущностей без препятствия.
	// [EN] Hide barrel model. / [RU] Скрыть модель бочки.
	Hide();
	// [EN] Zero physics contents so barrel no longer collides. / [RU] Обнулить содержимое физики, чтобы бочка больше не сталкивалась.
	physicsObj.SetContents( 0 );

	// [EN] Read splash damage definition name (default "damage_explosion"). / [RU] Прочитать имя радиусного урона (по умолчанию "damage_explosion").
	const char *splash = spawnArgs.GetString( "def_splash_damage", "damage_explosion" );
	// [EN] Valid non-empty splash damage name? / [RU] Корректное непустое имя радиусного урона?
	if ( splash && *splash ) {
		// [EN] Apply radius damage at barrel origin; this is inflictor, attacker, and entity. / [RU] Нанести радиусный урон в origin бочки; this — inflictor, attacker и entity.
		gameLocal.RadiusDamage( GetPhysics()->GetOrigin(), this, attacker, this, this, splash );
	}

	// [EN] Play explosion sound/model/particles/light/decal effects. / [RU] Запустить звук/модель/частицы/свет/декаль взрыва.
	ExplodingEffects( );

	//FIXME: need to precache all the debris stuff here and in the projectiles
	// [EN] Existing FIXME comment above translated: developer note that all debris assets still need precaching here and in projectiles. Read first "def_debris*" key/value pair from spawnargs. / [RU] Перевод FIXME выше: заметка разработчику, что все ассеты обломков ещё нужно предзагрузить здесь и в снарядах. Прочитать первую пару "def_debris*" из spawnargs.
	const idKeyValue *kv = spawnArgs.MatchPrefix( "def_debris" );
	// [EN] Commented-out original code: a "first debris" flag was disabled; kept only as historical commented source, not executed. / [RU] Закомментированный код оригинала: флаг «первого обломка» отключён; оставлен только как исторический комментарий, не выполняется.
	// bool first = true;
	// [EN] Iterate all spawnargs starting with "def_debris" (each is a debris entityDef). / [RU] Перебрать все spawnargs с префиксом "def_debris" (каждый — entityDef обломка).
	while ( kv ) {
		// [EN] Resolve debris entityDef dictionary by key value; false = do not create if missing. / [RU] Найти словарь entityDef обломка по значению ключа; false = не создавать при отсутствии.
		const idDict *debris_args = gameLocal.FindEntityDefDict( kv->GetValue(), false );
		// [EN] Debris definition exists? / [RU] Определение обломка существует?
		if ( debris_args ) {
			// [EN] Local pointer: spawned debris entity. / [RU] Локальный указатель: созданная сущность обломка.
			idEntity *ent;
			// [EN] Local vector: launch direction for debris. / [RU] Локальный вектор: направление запуска обломка.
			idVec3 dir;
			// [EN] Local pointer: debris cast to idDebris. / [RU] Локальный указатель: обломок как idDebris.
			idDebris *debris;
			// [EN] Commented-out original code: branch that gave only the first debris the plain barrel side axis; disabled. / [RU] Закомментированный код: ветка, дававшая только первому обломку чистое боковое направление бочки; отключена.
			//if ( first ) {
				// [EN] Base launch direction = barrel physics Y axis (`[1]`). / [RU] Базовое направление запуска = ось Y физики бочки (`[1]`).
				dir = physicsObj.GetAxis()[1];
			// [EN] Commented-out original code: would clear the "first" flag after first debris; disabled. / [RU] Закомментированный код: сбрасывал бы флаг first после первого обломка; отключён.
			//	first = false;
			// [EN] Commented-out original code: start of alternative random-only direction branch; disabled. / [RU] Закомментированный код: начало альтернативной ветки только случайного направления; отключено.
			//} else {
				// [EN] Add random horizontal X spread (-4..4) to debris direction. / [RU] Добавить случайный разброс по X (-4..4) к направлению обломка.
				dir.x += gameLocal.random.CRandomFloat() * 4.0f;
				// [EN] Add random horizontal Y spread (-4..4) to debris direction. / [RU] Добавить случайный разброс по Y (-4..4) к направлению обломка.
				dir.y += gameLocal.random.CRandomFloat() * 4.0f;
				// [EN] Commented-out original code: optional random vertical Z component (0..8) for debris; disabled. / [RU] Закомментированный код: необязательная случайная вертикальная составляющая Z (0..8) для обломков; отключена.
				//dir.z = gameLocal.random.RandomFloat() * 8.0f;
			// [EN] Commented-out original code: closing brace of disabled else branch. / [RU] Закомментированный код: закрывающая скобка отключённой ветки else.
			//}
			// [EN] Normalize random debris launch direction. / [RU] Нормализовать случайное направление запуска обломка.
			dir.Normalize();

			// [EN] Spawn debris entity from entityDef (no network sync). / [RU] Создать сущность обломка из entityDef (без сетевой синхронизации).
			gameLocal.SpawnEntityDef( *debris_args, &ent, false );
			// [EN] Spawn failed or entity is not idDebris? / [RU] Спавн не удался или сущность не idDebris?
			if ( !ent || !ent->IsType( idDebris::Type ) ) {
				// [EN] Fatal error: debris entityDef must use idDebris class. / [RU] Фатальная ошибка: entityDef обломка должен быть классом idDebris.
				gameLocal.Error( "'projectile_debris' is not an idDebris" );
			}

			// [EN] Cast spawned entity to idDebris. / [RU] Привести созданную сущность к idDebris.
			debris = static_cast<idDebris *>(ent);
			// [EN] Initialize debris at barrel origin with orientation built from direction, owned by this barrel. / [RU] Инициализировать обломок в origin бочки с ориентацией из направления, владелец — эта бочка.
			debris->Create( this, physicsObj.GetOrigin(), dir.ToMat3() );
			// [EN] Launch debris with its physics velocity/effects. / [RU] Запустить обломок с его физической скоростью/эффектами.
			debris->Launch();
			// [EN] Set debris shader time-of-death to game time +1500 ms (seconds). / [RU] Задать времени исчезновения шейдера обломка game time +1500 мс (в секундах).
			debris->GetRenderEntity()->shaderParms[ SHADERPARM_TIME_OF_DEATH ] = ( gameLocal.time + 1500 ) * 0.001f;
			// [EN] Refresh debris render entity. / [RU] Обновить визуал сущности обломка.
			debris->UpdateVisuals();

		}
		// [EN] Advance to next "def_debris*" spawnarg. / [RU] Перейти к следующему spawnarg "def_debris*".
		kv = spawnArgs.MatchPrefix( "def_debris", kv );
	}

	// [EN] Put empty barrel physics to rest. / [RU] Уложить физику пустой бочки в покой.
	physicsObj.PutToRest();
	// [EN] Cancel pending fuse explosion event. / [RU] Отменить ожидающее событие взрыва по фитилю.
	CancelEvents( &EV_Explode );
	// [EN] Cancel pending activation events. / [RU] Отменить ожидающие события активации.
	CancelEvents( &EV_Activate );

	// [EN] Read respawn delay seconds from spawnarg "respawn" (0/absent = no respawn). / [RU] Прочитать задержку респауна "respawn" (0/нет = без респауна).
	f = spawnArgs.GetFloat( "respawn" );
	// [EN] Respawn enabled? / [RU] Респаун включён?
	if ( f > 0.0f ) {
		// [EN] Schedule EV_Respawn after respawn seconds. / [RU] Запланировать EV_Respawn через respawn секунд.
		PostEventSec( &EV_Respawn, f );
	// [EN] No respawn: remove barrel after 5000 ms. / [RU] Без респауна: удалить бочку через 5000 мс.
	} else {
		// [EN] Queue entity removal in 5000 ms. / [RU] Запланировать удаление сущности через 5000 мс.
		PostEventMS( &EV_Remove, 5000 );
	}

	// [EN] Should explosion activate target entities? / [RU] Взрыв должен активировать цели?
	if ( spawnArgs.GetBool( "triggerTargets" ) ) {
		// [EN] Activate targets with barrel as activator. / [RU] Активировать цели, передав бочку как активатор.
		ActivateTargets( this );
	}
}

/*
================
idExplodingBarrel::Damage
================
*/
/*
================
[EN] idExplodingBarrel::Damage: intercepts damage before idEntity::Damage.
     Looks up damageDef by name (fatal error if unknown). If the definition
     has a "radius" key, barrel physics contents are non-zero (still solid)
     and barrel has no bind master, schedules EV_Explode after 400 ms instead
     of applying normal damage; otherwise forwards all parameters to
     idEntity::Damage(). Radius-damage weapons therefore detonate barrels
     quickly; explosive barrels bound to something or already non-solid take
     normal damage handling. Affects combat chain reactions.
[RU] idExplodingBarrel::Damage: перехватывает урон до idEntity::Damage.
     Находит damageDef по имени (фатальная ошибка, если неизвестен). Если в
     определении есть ключ "radius", содержимое физики ненулевое (бочка ещё
     твёрдая) и у бочки нет bind-мастера, планирует EV_Explode через 400 мс
     вместо обычного урона; иначе передаёт все параметры в idEntity::Damage().
     Оружие с радиусным уроном быстро подрывает бочки; привязанные или уже
     не-твёрдые бочки обрабатываются обычным уроном. Влияет на цепные взрывы.
@param inflictor [EN] Entity causing damage / [RU] Сущность, вызвавшая урон
@param attacker [EN] Entity credited as attacker / [RU] Сущность, засчитанная атакующим
@param dir [EN] Damage direction / [RU] Направление урона
@param damageDefName [EN] Damage definition name / [RU] Имя определения урона
@param damageScale [EN] Damage multiplier / [RU] Множитель урона
@param location [EN] Hit location/joint / [RU] Место/сустав попадания
================
*/
void idExplodingBarrel::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir,
					  // [EN] Continuation of Damage() parameters: damage definition name, damage scale multiplier and hit location/joint (covered by the block above). / [RU] Продолжение параметров Damage(): имя определения урона, множитель масштаба и место/сустав попадания (см. блок выше).
					  const char *damageDefName, const float damageScale, const int location ) {

	// [EN] Resolve damage definition dictionary by name. / [RU] Найти словарь определения урона по имени.
	const idDict *damageDef = gameLocal.FindEntityDefDict( damageDefName );
	// [EN] Unknown damageDef? / [RU] Неизвестный damageDef?
	if ( !damageDef ) {
		// [EN] Fatal error with unknown damage definition name. / [RU] Фатальная ошибка с именем неизвестного определения урона.
		gameLocal.Error( "Unknown damageDef '%s'\n", damageDefName );
	}
	// [EN] Radius damage type AND barrel still has solid contents AND not bound to master? / [RU] Радиусный тип урона И у бочки есть твёрдое содержимое И нет привязки к мастеру?
	if ( damageDef->FindKey( "radius" ) && GetPhysics()->GetContents() != 0 && GetBindMaster() == NULL ) {
		// [EN] Delay explosion by 400 ms (short fuse after radius damage). / [RU] Отложить взрыв на 400 мс (короткий фитиль после радиусного урона).
		PostEventMS( &EV_Explode, 400 );
	// [EN] Otherwise apply normal entity damage. / [RU] Иначе применить обычный урон сущности.
	} else {
		// [EN] Forward damage to idEntity::Damage (health reduction/death pipeline). / [RU] Передать урон в idEntity::Damage (здоровье/смерть).
		idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	}
}

/*
================
idExplodingBarrel::Event_TriggerTargets
================
*/
/*
================
[EN] idExplodingBarrel::Event_TriggerTargets: event handler that activates
     all targets of this barrel with the barrel as activator. Used by
     EV_TriggerTargets script/event flow.
[RU] idExplodingBarrel::Event_TriggerTargets: обработчик события, активирующий
     все цели бочки, передавая саму бочку как активатор. Используется
     событием EV_TriggerTargets.
================
*/
void idExplodingBarrel::Event_TriggerTargets() {
	// [EN] Activate all targets with this barrel. / [RU] Активировать все цели, передав эту бочку.
	ActivateTargets( this );
}

/*
================
idExplodingBarrel::Event_Explode
================
*/
/*
================
[EN] idExplodingBarrel::Event_Explode: EV_Explode handler used as delayed fuse
     expiry. If barrel is still NORMAL or BURNING, sets state=BURNEXPIRED and
     calls Killed(NULL,NULL,0,vec3_zero,0), which runs the actual explosion
     path (since BURNEXPIRED is not ignored by Killed). Ignored once already
     exploding/hidden.
[RU] idExplodingBarrel::Event_Explode: обработчик EV_Explode, срабатывающий
     при истечении фитиля. Если бочка всё ещё NORMAL или BURNING, ставит
     state=BURNEXPIRED и вызывает Killed(NULL,NULL,0,vec3_zero,0), запуская
     реальный взрыв (BURNEXPIRED не игнорируется в Killed). Игнорируется, если
     бочка уже взрывается/скрыта.
================
*/
void idExplodingBarrel::Event_Explode() {
	// [EN] Barrel still intact or burning fuse? / [RU] Бочка ещё цела или горит фитиль?
	if ( state == NORMAL || state == BURNING ) {
		// [EN] Mark fuse as expired before calling Killed. / [RU] Пометить фитиль истёкшим перед вызовом Killed.
		state = BURNEXPIRED;
		// [EN] Trigger explosion logic via Killed with no inflictor/attacker and zero damage. / [RU] Запустить логику взрыва через Killed без inflictor/attacker и с нулевым уроном.
		Killed( NULL, NULL, 0, vec3_zero, 0 );
	}
}

/*
================
idExplodingBarrel::Event_Respawn
================
*/
/*
================
[EN] idExplodingBarrel::Event_Respawn: brings barrel back at saved spawnOrigin/
     spawnAxis. Reads "respawn_range" (default 256): if non-zero, finds the
     closest player among gameLocal.numClients; if that distance is smaller
     than respawn_range, re-posts EV_Respawn after "respawn_again" seconds
     (default 10) and returns without respawning (avoids popping in on player).
     Otherwise (or if respawn_range==0): reads optional "model" and sets it,
     resets health (default 5), enables takedamage, restores physics origin/
     axis and CONTENTS_SOLID, drops to floor, sets state NORMAL, Shows barrel
     and updates visuals. Gameplay: reusable exploding barrels/traps.
[RU] idExplodingBarrel::Event_Respawn: возвращает бочку в сохранённые
     spawnOrigin/spawnAxis. Читает "respawn_range" (по умолчанию 256): если
     не ноль, ищет ближайшего игрока среди gameLocal.numClients; если
     расстояние меньше respawn_range, заново ставит EV_Respawn через
     "respawn_again" секунд (по умолчанию 10) и выходит без респауна (не
     появляется вплотную к игроку). Иначе (или при respawn_range==0): читает
     необязательную "model" и ставит её, сбрасывает health (5), включает
     takedamage, возвращает физике origin/axis и CONTENTS_SOLID, роняет на пол,
     ставит state NORMAL, показывает бочку и обновляет визуал. В игре:
     многоразовые взрывающиеся бочки/ловушки.
================
*/
void idExplodingBarrel::Event_Respawn() {
	// [EN] Local int loop counter over clients/players. / [RU] Локальный int-счётчик цикла по клиентам/игрокам.
	int i;
	// [EN] Read minimum respawn distance from players (default 256 units). / [RU] Прочитать минимальную дистанцию респауна от игроков (по умолчанию 256 ед.).
	int minRespawnDist = spawnArgs.GetInt( "respawn_range", "256" );
	// [EN] Distance check enabled? / [RU] Проверка дистанции включена?
	if ( minRespawnDist ) {
		// [EN] Local minDist: closest player distance found so far (-1 = none). / [RU] Локальный minDist: минимальная найденная дистанция до игрока (-1 = нет).
		float minDist = -1;
		// [EN] Loop over all client slots. / [RU] Цикл по всем слотам клиентов.
		for ( i = 0; i < gameLocal.numClients; i++ ) {
			// [EN] Skip empty client slot or non-player entity. / [RU] Пропустить пустой слот клиента или не-игрока.
			if ( !gameLocal.entities[ i ] || !gameLocal.entities[ i ]->IsType( idPlayer::Type ) ) {
				// [EN] Skip this slot. / [RU] Пропустить этот слот.
				continue;
			}
			// [EN] Vector from barrel origin to player physics origin. / [RU] Вектор от origin бочки до origin физики игрока.
			idVec3 v = gameLocal.entities[ i ]->GetPhysics()->GetOrigin() - GetPhysics()->GetOrigin();
			// [EN] Distance to player. / [RU] Расстояние до игрока.
			float dist = v.Length();
			// [EN] First player or closer than current minimum? / [RU] Первый игрок или ближе текущего минимума?
			if ( minDist < 0 || dist < minDist ) {
				// [EN] Remember new closest distance. / [RU] Запомнить новую минимальную дистанцию.
				minDist = dist;
			}
		}
		// [EN] Some player is closer than minimum respawn range? / [RU] Какой-то игрок ближе минимальной дистанции респауна?
		if ( minDist < minRespawnDist ) {
			// [EN] Retry respawn after "respawn_again" seconds (default 10). / [RU] Повторить респаун через "respawn_again" секунд (по умолчанию 10).
			PostEventSec( &EV_Respawn, spawnArgs.GetInt( "respawn_again", "10" ) );
			// [EN] Do not respawn yet while player is near. / [RU] Пока не возрождать, игрок рядом.
			return;
		}
	}
	// [EN] Read optional barrel model name from spawnargs. / [RU] Прочитать необязательное имя модели бочки из spawnargs.
	const char *temp = spawnArgs.GetString( "model" );
	// [EN] Model name non-null and non-empty? / [RU] Имя модели не NULL и непустое?
	if ( temp && *temp ) {
		// [EN] Restore original barrel model. / [RU] Вернуть исходную модель бочки.
		SetModel( temp );
	}
	// [EN] Restore health from spawnarg (default 5). / [RU] Восстановить здоровье из spawnarg (по умолчанию 5).
	health = spawnArgs.GetInt( "health", "5" );
	// [EN] Re-enable damage handling. / [RU] Снова включить обработку урона.
	fl.takedamage = true;
	// [EN] Restore physics origin to saved spawnOrigin. / [RU] Вернуть origin физики в сохранённый spawnOrigin.
	physicsObj.SetOrigin( spawnOrigin );
	// [EN] Restore physics orientation to saved spawnAxis. / [RU] Вернуть ориентацию физики в сохранённый spawnAxis.
	physicsObj.SetAxis( spawnAxis );
	// [EN] Restore solid collision contents. / [RU] Вернуть твёрдое содержимое столкновений.
	physicsObj.SetContents( CONTENTS_SOLID );
	// [EN] Drop respawned barrel to floor. / [RU] Уронить возрождённую бочку на пол.
	physicsObj.DropToFloor();
	// [EN] Reset state to intact NORMAL. / [RU] Сбросить состояние в целое NORMAL.
	state = NORMAL;
	// [EN] Show barrel model. / [RU] Показать модель бочки.
	Show();
	// [EN] Update render entity visuals. / [RU] Обновить визуал сущности рендера.
	UpdateVisuals();
}

/*
================
idMoveable::Event_Activate
================
*/
/*
================
[EN] idExplodingBarrel::Event_Activate: EV_Activate handler (script/trigger
     activation). Immediately calls Killed(activator, activator, 0,
     vec3_origin, 0), detonating the barrel with the activator credited as
     attacker and inflictor. Used for scripted/triggered barrel explosions.
[RU] idExplodingBarrel::Event_Activate: обработчик EV_Activate (активация
     скриптом/триггером). Сразу вызывает Killed(activator, activator, 0,
     vec3_origin, 0), подрывая бочку с активатором в роли attacker и
     inflictor. Используется для скриптовых/триггерных взрывов бочек.
================
*/
void idExplodingBarrel::Event_Activate( idEntity *activator ) {
	// [EN] Detonate immediately via Killed with activator as attacker/inflictor. / [RU] Подорвать сразу через Killed, активатор — attacker/inflictor.
	Killed( activator, activator, 0, vec3_origin, 0 );
}

/*
================
idMoveable::WriteToSnapshot
================
*/
/*
================
[EN] idExplodingBarrel::WriteToSnapshot: writes base idMoveable physics
     snapshot plus one bit for IsHidden() so clients hide/show exploded
     barrels. Networking/presentation.
[RU] idExplodingBarrel::WriteToSnapshot: пишет снапшот физики idMoveable плюс
     один бит IsHidden(), чтобы клиенты скрывали/показывали взорванные бочки.
     Сеть/представление.
@param msg [EN] Snapshot message writer / [RU] Писатель сообщения снапшота
================
*/
void idExplodingBarrel::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] Write base moveable physics state. / [RU] Записать состояние физики базового moveable.
	idMoveable::WriteToSnapshot( msg );
	// [EN] Write hidden/visible flag as one bit. / [RU] Записать флаг скрытости одним битом.
	msg.WriteBits( IsHidden(), 1 );
}

/*
================
idMoveable::ReadFromSnapshot
================
*/
/*
================
[EN] idExplodingBarrel::ReadFromSnapshot: reads base idMoveable physics state
     and one hidden bit; if bit is set calls Hide(), otherwise Show().
     Keeps barrel visibility synced on clients after explosions/server state.
[RU] idExplodingBarrel::ReadFromSnapshot: читает физику idMoveable и один бит
     скрытости; если бит установлен, вызывает Hide(), иначе Show(). Синхронизирует
     видимость бочки у клиентов после взрывов/серверного состояния.
@param msg [EN] Snapshot message reader / [RU] Читатель сообщения снапшота
================
*/
void idExplodingBarrel::ReadFromSnapshot( const idBitMsgDelta &msg ) {

	// [EN] Read base moveable physics snapshot. / [RU] Прочитать снапшот физики базового moveable.
	idMoveable::ReadFromSnapshot( msg );
	// [EN] Read one-bit hidden flag. / [RU] Прочитать однобитный флаг скрытости.
	if ( msg.ReadBits( 1 ) ) {
		// [EN] Flag set: hide exploded barrel. / [RU] Флаг установлен: скрыть взорванную бочку.
		Hide();
	// [EN] Flag clear: show barrel. / [RU] Флаг сброшен: показать бочку.
	} else {
		// [EN] Show barrel. / [RU] Показать бочку.
		Show();
	}
}

/*
================
idExplodingBarrel::ClientReceiveEvent
================
*/
/*
================
[EN] idExplodingBarrel::ClientReceiveEvent: client-side network event handler.
     For EVENT_EXPLODE reads server timestamp from msg and, if elapsed
     realClientTime - timestamp < spawnArgs "explode_lapse" (default 1000 ms),
     plays ExplodingEffects() locally so clients see explosion even if the
     barrel was already hidden; always returns true for EVENT_EXPLODE.
     Other events are forwarded to idBarrel::ClientReceiveEvent(). Falls
     through to false only if switch somehow ends without return.
[RU] idExplodingBarrel::ClientReceiveEvent: клиентский обработчик сетевых
     событий. Для EVENT_EXPLODE читает серверную метку времени из msg и, если
     realClientTime - метка < spawnArgs "explode_lapse" (по умолчанию 1000 мс),
     локально запускает ExplodingEffects(), чтобы клиент увидел взрыв даже у
     уже скрытой бочки; для EVENT_EXPLODE всегда возвращает true. Остальные
     события передаёт в idBarrel::ClientReceiveEvent(). Возврат false — только
     если switch почему-то завершился без return.
@param event [EN] Event id (EVENT_EXPLODE or base-class event) / [RU] Id события (EVENT_EXPLODE или событие базового класса)
@param time [EN] Local receive time (ms) / [RU] Локальное время получения (мс)
@param msg [EN] Event payload message / [RU] Сообщение с данными события
@return [EN] true if event handled, false otherwise / [RU] true если событие обработано, иначе false
================
*/
bool idExplodingBarrel::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {

	// [EN] Dispatch by replicated event id. / [RU] Диспетчеризация по id реплицированного события.
	switch( event ) {
		// [EN] Explosion effects event case. / [RU] Ветка события эффектов взрыва.
		case EVENT_EXPLODE: {
			// [EN] Explosion event fresh enough (elapsed < explode_lapse, default 1000 ms)? / [RU] Событие взрыва достаточно свежее (прошло < explode_lapse, по умолчанию 1000 мс)?
			if ( gameLocal.realClientTime - msg.ReadLong() < spawnArgs.GetInt( "explode_lapse", "1000" ) ) {
				// [EN] Play local explosion effects. / [RU] Запустить локальные эффекты взрыва.
				ExplodingEffects( );
			}
			// [EN] EVENT_EXPLODE consumed. / [RU] Событие EVENT_EXPLODE обработано.
			return true;
		}
		// [EN] All other events: delegate to base idBarrel handler. / [RU] Все остальные события: передать базовому обработчику idBarrel.
		default: {
			// [EN] Let idBarrel/idEntity handle unknown event. / [RU] Позволить idBarrel/idEntity обработать неизвестное событие.
			return idBarrel::ClientReceiveEvent( event, time, msg );
		}
	}
	// [EN] Event not handled; return false (unreachable in stock switch). / [RU] Событие не обработано; вернуть false (в стоковом switch недостижимо).
	return false;
}
