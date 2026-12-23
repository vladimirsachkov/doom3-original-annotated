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

	[EN] File overview (Physics_Static.cpp): implementation of
	     idPhysics_Static, the "non-moving object" physics model used by
	     default for every idEntity (defaultPhysicsObj). It stores one pose
	     (staticPState_t current) and owns at most one collision clip model
	     (idClipModel *clipModel). Nothing here integrates motion: the only
	     dynamic behaviour is following a master entity in Evaluate().
	     All other physics-interface methods either forward simple operations
	     to the clip model (link/unlink, contents, clipping queries) or are
	     deliberate no-op stubs that model an infinitely heavy immovable body.
	     Terms: clip model = collision shape registered in the world's clip
	     sectors; master = entity this object is attached to; snapshot =
	     compact network state; trace = ray/shape sweep returning trace_t.

	[RU] Обзор файла (Physics_Static.cpp): реализация idPhysics_Static —
	     физической модели «неподвижного объекта», используемой по умолчанию
	     для каждой сущности idEntity (defaultPhysicsObj). Хранит одно положение
	     (staticPState_t current) и владеет не более чем одной клип-моделью
	     столкновений (idClipModel *clipModel). Движение здесь не интегрируется:
	     единственное «динамическое» поведение — следование за мастером в
	     Evaluate(). Остальные методы интерфейса физики либо переадресуют простые
	     операции клип-модели (привязка/отвязка, содержимое, запросы столкновений),
	     либо являются намеренными заглушками, описывающими бесконечно тяжёлое
	     неподвижное тело.
	     Термины: клип-модель — форма столкновений, зарегистрированная в секторах
	     мира; мастер — сущность, к которой привязан объект; снапшот — компактное
	     сетевое состояние; трассировка (trace) — «протягивание» формы, результат
	     которой имеет тип trace_t.

===============================================================================
*/
/*
====================
[EN] CLASS_DECLARATION / END_CLASS: registers idPhysics_Static as a concrete
     class derived from idPhysics in Doom 3's runtime class system (the same
     mechanism used by game classes for creation from script/savegames).
[RU] CLASS_DECLARATION / END_CLASS: регистрирует idPhysics_Static как конкретный
     класс, производный от idPhysics, в системе классов Doom 3 (тот же механизм,
     что и у игровых классов, — создание из скриптов и сохранений).
====================
*/
CLASS_DECLARATION( idPhysics, idPhysics_Static )
END_CLASS

/*
================
idPhysics_Static::idPhysics_Static
================
*/
/*
====================
[EN] idPhysics_Static: constructor. Initialises an empty, unbound static object: no owner entity, no clip model, world and local poses at the origin with identity orientation, master flags off.
[RU] idPhysics_Static: конструктор. Создаёт пустой несвязанный статический объект: нет сущности-владельца и клип-модели, мировое и локальное положение в начале координат с единичной ориентацией, флаги мастера сброшены.
====================
*/
idPhysics_Static::idPhysics_Static( void ) {
	// [EN] No owner entity and no clip model yet; SetSelf() and SetClipModel() fill them in later.
	// [RU] Сущности-владельца и клип-модели ещё нет; их позже задают SetSelf() и SetClipModel().
	self = NULL;
	clipModel = NULL;
	current.origin.Zero();
	current.axis.Identity();
	current.localOrigin.Zero();
	current.localAxis.Identity();
	// [EN] Start with no master: Evaluate() simply returns false until SetMaster() binds one.
	// [RU] Мастера нет: Evaluate() просто возвращает false, пока SetMaster() не привяжет его.
	hasMaster = false;
	isOrientated = false;
}

/*
================
idPhysics_Static::~idPhysics_Static
================
*/
/*
====================
[EN] ~idPhysics_Static: destructor. Clears the owning entity's physics pointer if it still points to this object, notifies all force generators that this physics object is going away, and deletes the owned clip model (if any).
[RU] ~idPhysics_Static: деструктор. Сбрасывает указатель physics у сущности-владельца, если он ещё указывает на этот объект, уведомляет все генераторы сил об удалении физического объекта и удаляет принадлежащую клип-модель (если она есть).
====================
*/
idPhysics_Static::~idPhysics_Static( void ) {
	// [EN] Only detach from the entity if it still uses THIS physics object (it may have switched to another one).
	// [RU] Отвязываемся от сущности, только если она всё ещё использует ИМЕННО этот объект (она могла переключиться на другой).
	if ( self && self->GetPhysics() == this ) {
		self->SetPhysics( NULL );
	}
	// [EN] Tell every idForce (springs, drag, constant forces) to drop pointers to this physics object, otherwise they would dangle.
	// [RU] Просим все idForce (пружины, сопротивление, постоянные силы) забыть указатель на этот объект, иначе он стал бы висячим.
	idForce::DeletePhysics( this );
	// [EN] The physics object owns its clip model, so it must free it here (original ownership contract of SetClipModel).
	// [RU] Физический объект владеет своей клип-моделью и обязан освободить её здесь (исходный контракт владения в SetClipModel).
	if ( clipModel ) {
		delete clipModel;
	}
}

/*
================
idPhysics_Static::Save
================
*/
/*
====================
[EN] Save: serialises the complete state of this static physics object into a savegame: owner entity reference, the four pose fields of current, the clip model and both master flags.
     @param savefile [EN] savegame writer provided by the engine.
                          [RU] объект записи сохранения, переданный движком.
[RU] Save: сохраняет полное состояние статического физического объекта в файл сохранения: ссылку на сущность-владельца, четыре поля положения current, клип-модель и оба флага мастера.
====================
*/
void idPhysics_Static::Save( idSaveGame *savefile ) const {
	// [EN] self is written as an object reference so loading can reconnect it to the restored entity.
	// [RU] self пишется как ссылка на объект, чтобы при загрузке восстановить связь с сущностью.
	savefile->WriteObject( self );

	savefile->WriteVec3( current.origin );
	savefile->WriteMat3( current.axis );
	savefile->WriteVec3( current.localOrigin );
	savefile->WriteMat3( current.localAxis );
	// [EN] WriteClipModel stores the clip model (NULL is allowed) so ReadClipModel can restore it.
	// [RU] WriteClipModel сохраняет клип-модель (NULL допустим), чтобы ReadClipModel мог её восстановить.
	savefile->WriteClipModel( clipModel );

	savefile->WriteBool( hasMaster );
	savefile->WriteBool( isOrientated );
}

/*
================
idPhysics_Static::Restore
================
*/
/*
====================
[EN] Restore: reads the state written by Save() back into this object. The clip model is recreated by ReadClipModel (idClipModel::Restore), which also relinks it into the world if it was saved as linked; a saved NULL stays NULL.
     @param savefile [EN] savegame reader provided by the engine.
                          [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает в этот объект состояние, записанное Save(). Клип-модель воссоздаётся через ReadClipModel (idClipModel::Restore), который сам перепривязывает её к миру, если она была сохранена привязанной; сохранённый NULL остаётся NULL.
====================
*/
void idPhysics_Static::Restore( idRestoreGame *savefile ) {
	// [EN] reinterpret_cast lets ReadObject write the typed self pointer through a reference to the base idClass.
	// [RU] reinterpret_cast позволяет ReadObject записать типизированный указатель self через ссылку на базовый idClass.
	savefile->ReadObject( reinterpret_cast<idClass *&>( self ) );

	savefile->ReadVec3( current.origin );
	savefile->ReadMat3( current.axis );
	savefile->ReadVec3( current.localOrigin );
	savefile->ReadMat3( current.localAxis );
	savefile->ReadClipModel( clipModel );

	savefile->ReadBool( hasMaster );
	savefile->ReadBool( isOrientated );
}

/*
================
idPhysics_Static::SetSelf
================
*/
/*
====================
[EN] SetSelf: remembers which entity owns this physics object. Called while the entity is being set up, before SetClipModel (which asserts self != NULL).
     @param e [EN] owning entity; must not be NULL (checked by assert).
                   [RU] сущность-владелец; не должна быть NULL (проверяется assert).
[RU] SetSelf: запоминает, какой сущности принадлежит этот физический объект. Вызывается при настройке сущности, до SetClipModel (который требует self != NULL).
====================
*/
void idPhysics_Static::SetSelf( idEntity *e ) {
	assert( e );
	self = e;
}

/*
================
idPhysics_Static::SetClipModel
================
*/
/*
====================
[EN] SetClipModel: installs a new clip model (or removes it with model == NULL). The old model is deleted when it is different and freeOld is true; the new one is linked into the world with clip model id 0 at the current pose. density and id are ignored because static physics has a single massless model.
     @param model [EN] new clip model; ownership passes to this object (NULL removes the model).
                       [RU] новая клип-модель; владение переходит объекту (NULL убирает модель).
     @param density [EN] unused (no mass/inertia in static physics).
                         [RU] не используется (в статической физике нет массы/инерции).
     @param id [EN] unused (only clip model id 0 exists).
                    [RU] не используется (существует только id клип-модели 0).
     @param freeOld [EN] if true, delete the previous clip model when it is replaced.
                         [RU] если true — удалить старую клип-модель при замене.
[RU] SetClipModel: устанавливает новую клип-модель (или убирает её при model == NULL). Старая модель удаляется, если она отличается и freeOld == true; новая привязывается к миру с id клип-модели 0 в текущем положении. density и id игнорируются: у статической физики одна невесомая модель.
====================
*/
void idPhysics_Static::SetClipModel( idClipModel *model, float density, int id, bool freeOld ) {
	// [EN] The clip model is linked on behalf of the owner entity, so SetSelf() must have been called first.
	// [RU] Клип-модель привязывается от имени сущности-владельца, поэтому SetSelf() должен быть вызван заранее.
	assert( self );

	// [EN] Replace only when a different old model exists and the caller allows freeing it (passing the same model back just relinks it).
	// [RU] Заменяем, только если есть другая старая модель и вызывающий разрешил её освободить (передача той же модели просто перепривязывает её).
	if ( clipModel && clipModel != model && freeOld ) {
		delete clipModel;
	}
	clipModel = model;
	// [EN] Link registers the clip model in the world's clip sectors so traces and contents queries can find it.
	// [RU] Link регистрирует клип-модель в секторах мира, чтобы трассировки и проверки содержимого её видели.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::GetClipModel
================
*/
/*
====================
[EN] GetClipModel: returns the installed clip model, or the shared default clip model from the world when none is installed (so callers never get NULL).
     @param id [EN] ignored (only one clip model exists).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] pointer to clipModel or to gameLocal.clip.DefaultClipModel().
                  [RU] указатель на clipModel или на gameLocal.clip.DefaultClipModel().
[RU] GetClipModel: возвращает установленную клип-модель или общую клип-модель по умолчанию из мира, если своя не установлена (поэтому вызывающий никогда не получает NULL).
====================
*/
idClipModel *idPhysics_Static::GetClipModel( int id ) const {
	if ( clipModel ) {
		return clipModel;
	}
	// [EN] Fallback clip model: a small shared model owned by the world clip system; the caller must not delete it.
	// [RU] Запасная клип-модель: небольшая общая модель, принадлежащая мировой системе столкновений; вызывающий не должен её удалять.
	return gameLocal.clip.DefaultClipModel();
}

/*
================
idPhysics_Static::GetNumClipModels
================
*/
/*
====================
[EN] GetNumClipModels: reports whether a clip model is installed (1) or not (0).
     @return [EN] 1 when clipModel != NULL, otherwise 0.
                  [RU] 1, если clipModel != NULL, иначе 0.
[RU] GetNumClipModels: сообщает, установлена ли клип-модель: 1 — да, 0 — нет.
====================
*/
int idPhysics_Static::GetNumClipModels( void ) const {
	return ( clipModel != NULL );
}

/*
================
idPhysics_Static::SetMass
================
*/
/*
====================
[EN] SetMass: intentional no-op. A static object is treated as having infinite mass and ignores any requested mass.
     @param mass [EN] requested mass; ignored.
                      [RU] запрошенная масса; игнорируется.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
[RU] SetMass: намеренная заглушка. Статический объект считается имеющим бесконечную массу и игнорирует переданную массу.
====================
*/
void idPhysics_Static::SetMass( float mass, int id ) {
}

/*
================
idPhysics_Static::GetMass
================
*/
/*
====================
[EN] GetMass: intentional stub returning 0.0f (no mass is stored for a static object).
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] always 0.0f.
                  [RU] всегда 0.0f.
[RU] GetMass: намеренная заглушка, возвращающая 0.0f (масса статического объекта не хранится).
====================
*/
float idPhysics_Static::GetMass( int id ) const {
	return 0.0f;
}

/*
================
idPhysics_Static::SetContents
================
*/
/*
====================
[EN] SetContents: sets the contents bitmask on the clip model when one exists (ignored without a clip model). Other traces test this mask to decide what kind of thing they hit.
     @param contents [EN] contents bitmask (CONTENTS_* flags).
                          [RU] битовая маска содержимого (флаги CONTENTS_*).
     @param id [EN] ignored (single clip model).
                    [RU] игнорируется (клип-модель одна).
[RU] SetContents: задаёт битовую маску содержимого клип-модели, если она есть (без клип-модели вызов игнорируется). Другие трассировки проверяют эту маску, чтобы понять, обо что попали.
====================
*/
void idPhysics_Static::SetContents( int contents, int id ) {
	if ( clipModel ) {
		// [EN] The mask lives inside the clip model; without a clip model there is nowhere to store it.
		// [RU] Маска хранится внутри клип-модели; без клип-модели её негде хранить.
		clipModel->SetContents( contents );
	}
}

/*
================
idPhysics_Static::GetContents
================
*/
/*
====================
[EN] GetContents: returns the clip model's contents bitmask, or 0 when there is no clip model.
     @param id [EN] ignored (single clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] contents bitmask or 0.
                  [RU] битовая маска содержимого или 0.
[RU] GetContents: возвращает битовую маску содержимого клип-модели или 0, если клип-модели нет.
====================
*/
int idPhysics_Static::GetContents( int id ) const {
	if ( clipModel ) {
		return clipModel->GetContents();
	}
	return 0;
}

/*
================
idPhysics_Static::SetClipMask
================
*/
/*
====================
[EN] SetClipMask: intentional no-op. Static physics stores no clip mask; its own sweeps always use MASK_SOLID.
     @param mask [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetClipMask: намеренная заглушка. Статическая физика не хранит маску столкновений; её собственные трассировки всегда используют MASK_SOLID.
====================
*/
void idPhysics_Static::SetClipMask( int mask, int id ) {
}

/*
================
idPhysics_Static::GetClipMask
================
*/
/*
====================
[EN] GetClipMask: always returns 0 because no clip mask is stored.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetClipMask: всегда возвращает 0, так как маска столкновений не хранится.
====================
*/
int idPhysics_Static::GetClipMask( int id ) const {
	return 0;
}

/*
================
idPhysics_Static::GetBounds
================
*/
/*
====================
[EN] GetBounds: returns the clip model's local-space bounds, or the global zero bounds (bounds_zero) when no clip model is installed.
     @param id [EN] ignored (single clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] reference to the clip model's bounds or to bounds_zero.
                  [RU] ссылка на габариты клип-модели или на bounds_zero.
[RU] GetBounds: возвращает габариты клип-модели в локальном пространстве или глобальные нулевые габариты (bounds_zero), если клип-модели нет.
====================
*/
const idBounds &idPhysics_Static::GetBounds( int id ) const {
	if ( clipModel ) {
		return clipModel->GetBounds();
	}
	return bounds_zero;
}

/*
================
idPhysics_Static::GetAbsBounds
================
*/
/*
====================
[EN] GetAbsBounds: returns the clip model's world-space bounds. Without a clip model it returns a shared static box collapsed to the single point current.origin (so the object still has a position).
     @param id [EN] ignored (single clip model).
                    [RU] игнорируется (клип-модель одна).
     @return [EN] reference to the clip model's absolute bounds or to the shared static absBounds.
                  [RU] ссылка на абсолютные габариты клип-модели или на общий статический absBounds.
[RU] GetAbsBounds: возвращает габариты клип-модели в мировом пространстве. Без клип-модели возвращает общий статический бокс, вырожденный в точку current.origin (чтобы у объекта всё равно была позиция).
====================
*/
const idBounds &idPhysics_Static::GetAbsBounds( int id ) const {
	// [EN] absBounds: function-local static box used only when there is no clip model. It is shared by all calls and overwritten each time; returning it by reference is safe only until the next call (original design).
	// [RU] absBounds: локальный статический бокс функции, используется только без клип-модели. Он общий для всех вызовов и перезаписывается каждый раз; возвращать его по ссылке безопасно только до следующего вызова (так в оригинале).
	static idBounds absBounds;

	if ( clipModel ) {
		return clipModel->GetAbsBounds();
	}
	// [EN] Collapse the box to the single point of the object's origin (min == max == origin).
	// [RU] Вырождаем бокс в одну точку current.origin (min == max == origin).
	absBounds[0] = absBounds[1] = current.origin;
	return absBounds;
}

/*
================
idPhysics_Static::Evaluate
================
*/
/*
====================
[EN] Evaluate: called by the physics update for this object. A static object does not simulate anything: without a master it immediately returns false. With a master it copies the master's current world pose, recomputes this object's world origin/axis from the stored master-local pose, relinks the clip model and reports whether the world pose actually changed.
     @param timeStepMSec [EN] duration of the physics step in milliseconds; unused because nothing is integrated.
                              [RU] длительность физического шага в миллисекундах; не используется, так как ничего не интегрируется.
     @param endTimeMSec [EN] current game time in milliseconds; unused.
                             [RU] текущее игровое время в миллисекундах; не используется.
     @return [EN] true if the object has a master and its world origin or axis changed during this call; false otherwise.
                  [RU] true, если у объекта есть мастер и его мировые origin или axis изменились за вызов; иначе false.
[RU] Evaluate: вызывается при обновлении физики этого объекта. Статический объект ничего не симулирует: без мастера сразу возвращает false. С мастером берёт текущее мировое положение мастера, пересчитывает мировые origin/axis объекта из сохранённого локального положения, перепривязывает клип-модель и сообщает, изменилось ли мировое положение на самом деле.
====================
*/
bool idPhysics_Static::Evaluate( int timeStepMSec, int endTimeMSec ) {
	// [EN] masterOrigin, masterAxis: temporary copy of the master entity's current world pose, filled by GetMasterPosition().
	//      oldOrigin, oldAxis: pose before the update, compared at the end to report whether anything changed.
	// [RU] masterOrigin, masterAxis: временная копия текущего мирового положения мастера, заполняется в GetMasterPosition().
	//      oldOrigin, oldAxis: положение до обновления, сравнивается в конце, чтобы сообщить, изменилось ли что-нибудь.
	idVec3 masterOrigin, oldOrigin;
	idMat3 masterAxis, oldAxis;


	// [EN] No master -> static object never moves; with a master we recompute the world pose from master pose + local pose.
	// [RU] Без мастера объект никогда не движется; с мастером пересчитываем мировое положение как положение мастера + локальное положение.
	if ( hasMaster ) {
		oldOrigin = current.origin;
		oldAxis = current.axis;

		// [EN] Ask the owning entity where its master currently is (returns false and leaves outputs unchanged if the master is gone).
		// [RU] Спрашиваем у сущности-владельца, где сейчас её мастер (если мастер исчез, вернёт false и не тронет выходные параметры).
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + current.localOrigin * masterAxis;
		// [EN] Vector * matrix rotates the master-local offset into world space (idVec3 row-vector convention); then add the master's world origin.
		// [RU] Вектор * матрица поворачивает локальное смещение мастера в мировое пространство (соглашение idVec3 «вектор-строка»); затем прибавляется мировой origin мастера.
		// [EN] If bound with orientated=true, the master's rotation is applied to our local axis; otherwise the local axis is already the world axis.
		// [RU] Если привязка с orientated=true, поворот мастера применяется к локальной оси; иначе локальная ось уже является мировой осью.
		if ( isOrientated ) {
			current.axis = current.localAxis * masterAxis;
		} else {
			current.axis = current.localAxis;
		}
		// [EN] Relink so the clip model's collision data follows the new world pose (Link updates the clip sectors; id stays 0).
		// [RU] Перепривязываем клип-модель, чтобы её данные столкновений соответствовали новому мировому положению (Link обновляет сектора; id остаётся 0).
		if ( clipModel ) {
			clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
		}

		// [EN] Return true only when the computed world pose differs from the previous one, so callers can skip work for unmoving masters.
		// [RU] Возвращаем true, только когда вычисленное мировое положение отличается от предыдущего, чтобы вызывающие не делали лишнюю работу при неподвижном мастере.
		return ( current.origin != oldOrigin || current.axis != oldAxis );
	}
	return false;
}

/*
================
idPhysics_Static::UpdateTime
================
*/
/*
====================
[EN] UpdateTime: intentional no-op. Static physics has no clocks or timers, so there is no time to update.
     @param endTimeMSec [EN] current game time in milliseconds; ignored.
                             [RU] текущее игровое время в миллисекундах; игнорируется.
[RU] UpdateTime: намеренная заглушка. У статической физики нет часов и таймеров, поэтому обновлять время нечего.
====================
*/
void idPhysics_Static::UpdateTime( int endTimeMSec ) {
}

/*
================
idPhysics_Static::GetTime
================
*/
/*
====================
[EN] GetTime: intentional stub returning 0; a static object never records an update time.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetTime: намеренная заглушка, возвращающая 0; статический объект никогда не записывает время обновления.
====================
*/
int idPhysics_Static::GetTime( void ) const {
	return 0;
}

/*
================
idPhysics_Static::GetImpactInfo
================
*/
/*
====================
[EN] GetImpactInfo: fills *info with all zeros. That is the impact description of an immovable object: inverse mass 0, zero inverse inertia, zero velocity at the impact point.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] impact point in world space; ignored because the answer is always zero.
                       [RU] точка удара в мировом пространстве; игнорируется, так как ответ всегда нулевой.
     @param info [EN] output structure; zeroed with memset.
                      [RU] выходная структура; обнуляется через memset.
[RU] GetImpactInfo: заполняет *info нулями. Это описание удара о неподвижный объект: обратная масса 0, нулевая обратная инерция, нулевая скорость в точке удара.
====================
*/
void idPhysics_Static::GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const {
	// [EN] Zeroing gives invMass = 0 and invInertiaTensor = 0, which tells other bodies that this one cannot be moved by the collision.
	// [RU] Обнуление даёт invMass = 0 и invInertiaTensor = 0 — это говорит другим телам, что этот объект нельзя сдвинуть столкновением.
	memset( info, 0, sizeof( *info ) );
}

/*
================
idPhysics_Static::ApplyImpulse
================
*/
/*
====================
[EN] ApplyImpulse: intentional no-op; an impulse cannot change the pose of a static object.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] application point in world space; ignored.
                       [RU] точка приложения в мировом пространстве; игнорируется.
     @param impulse [EN] impulse vector (mass * velocity change); ignored.
                         [RU] вектор импульса (масса * изменение скорости); игнорируется.
[RU] ApplyImpulse: намеренная заглушка; импульс не может изменить положение статического объекта.
====================
*/
void idPhysics_Static::ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse ) {
}

/*
================
idPhysics_Static::AddForce
================
*/
/*
====================
[EN] AddForce: intentional no-op; forces cannot accelerate a static object.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @param point [EN] application point in world space; ignored.
                       [RU] точка приложения в мировом пространстве; игнорируется.
     @param force [EN] force vector; ignored.
                       [RU] вектор силы; игнорируется.
[RU] AddForce: намеренная заглушка; силы не могут ускорить статический объект.
====================
*/
void idPhysics_Static::AddForce( const int id, const idVec3 &point, const idVec3 &force ) {
}

/*
================
idPhysics_Static::Activate
================
*/
/*
====================
[EN] Activate: intentional no-op; a static object is never asleep and needs no activation.
[RU] Activate: намеренная заглушка; статический объект никогда не спит и не нуждается в активации.
====================
*/
void idPhysics_Static::Activate( void ) {
}

/*
================
idPhysics_Static::PutToRest
================
*/
/*
====================
[EN] PutToRest: intentional no-op; the object is always at rest.
[RU] PutToRest: намеренная заглушка; объект всегда находится в покое.
====================
*/
void idPhysics_Static::PutToRest( void ) {
}

/*
================
idPhysics_Static::IsAtRest
================
*/
/*
====================
[EN] IsAtRest: always true because a static object never moves.
     @return [EN] always true.
                  [RU] всегда true.
[RU] IsAtRest: всегда true, так как статический объект никогда не движется.
====================
*/
bool idPhysics_Static::IsAtRest( void ) const {
	return true;
}

/*
================
idPhysics_Static::GetRestStartTime
================
*/
/*
====================
[EN] GetRestStartTime: always 0; no rest timer is maintained.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetRestStartTime: всегда 0; таймер покоя не ведётся.
====================
*/
int idPhysics_Static::GetRestStartTime( void ) const {
	return 0;
}

/*
================
idPhysics_Static::IsPushable
================
*/
/*
====================
[EN] IsPushable: always false; the player and other objects cannot push a static object.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsPushable: всегда false; игрок и другие объекты не могут толкнуть статический объект.
====================
*/
bool idPhysics_Static::IsPushable( void ) const {
	return false;
}

/*
================
idPhysics_Static::SaveState
================
*/
/*
====================
[EN] SaveState: intentional no-op; the pose is persisted by Save() and never changes by simulation.
[RU] SaveState: намеренная заглушка; положение сохраняется через Save() и не меняется симуляцией.
====================
*/
void idPhysics_Static::SaveState( void ) {
}

/*
================
idPhysics_Static::RestoreState
================
*/
/*
====================
[EN] RestoreState: intentional no-op; there is no transient simulation state to restore.
[RU] RestoreState: намеренная заглушка; временного состояния симуляции для восстановления нет.
====================
*/
void idPhysics_Static::RestoreState( void ) {
}

/*
================
idPhysics_Static::SetOrigin
================
*/
/*
====================
[EN] SetOrigin: moves the object. newOrigin is stored as localOrigin and, if a master is bound, converted to world space using the master's current pose; without a master it is used directly as the world origin. The clip model is relinked.
     @param newOrigin [EN] new origin: world space without master, master-local space with master (world units).
                           [RU] новый origin: мировое пространство без мастера, локальное пространство мастера с мастером (мировые юниты).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] SetOrigin: перемещает объект. newOrigin сохраняется в localOrigin и, если есть мастер, переводится в мировое пространство через текущее положение мастера; без мастера сразу используется как мировой origin. Клип-модель перепривязывается.
====================
*/
void idPhysics_Static::SetOrigin( const idVec3 &newOrigin, int id ) {
	// [EN] masterOrigin, masterAxis: temporary master world pose used when this object is bound to a master.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, используется при привязке к мастеру.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] newOrigin is always remembered as the master-local origin first; the world origin is derived from it below.
	// [RU] newOrigin всегда сначала запоминается как локальный origin у мастера; мировой origin выводится из него ниже.
	current.localOrigin = newOrigin;

	// [EN] With a master, newOrigin is in master-local space: rotate it by masterAxis and add masterOrigin.
	// [RU] С мастером newOrigin задан в локальном пространстве мастера: поворачиваем его на masterAxis и прибавляем masterOrigin.
	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.origin = masterOrigin + newOrigin * masterAxis;
	} else {
		// [EN] No master: the requested origin is already a world-space origin. Original code does not touch localAxis here.
		// [RU] Мастера нет: запрошенный origin уже мировой. Исходный код не трогает здесь localAxis.
		current.origin = newOrigin;
	}

	// [EN] Relink at the new world pose so collision queries and other traces see the object at its new position immediately.
	// [RU] Перепривязываем в новом мировом положении, чтобы трассировки сразу видели объект на новом месте.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::SetAxis
================
*/
/*
====================
[EN] SetAxis: changes the orientation. newAxis is stored as localAxis; if a master is bound AND orientated is enabled, it is multiplied by the master's current axis, otherwise it becomes the world axis directly. The clip model is relinked.
     @param newAxis [EN] new orientation (3x3 rotation matrix), world space or master-local depending on master binding.
                         [RU] новая ориентация (матрица поворота 3x3): мировое или локальное у мастера пространство в зависимости от привязки.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] SetAxis: меняет ориентацию. newAxis сохраняется в localAxis; если есть мастер И включена ориентация по мастеру, значение умножается на текущую ось мастера, иначе сразу становится мировой осью. Клип-модель перепривязывается.
====================
*/
void idPhysics_Static::SetAxis( const idMat3 &newAxis, int id ) {
	// [EN] masterOrigin, masterAxis: temporary master world pose used when the object follows a master.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, используется при следовании за мастером.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Always store the requested orientation as the master-local axis; the world axis is derived depending on hasMaster/isOrientated.
	// [RU] Всегда сохраняем запрошенную ориентацию как локальную ось у мастера; мировая ось выводится в зависимости от hasMaster/isOrientated.
	current.localAxis = newAxis;

	// [EN] Only when both flags are set does the master's rotation contribute to the world axis.
	// [RU] Только когда выставлены оба флага, поворот мастера влияет на мировую ось.
	if ( hasMaster && isOrientated ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		current.axis = newAxis * masterAxis;
	} else {
		// [EN] Either no master or a non-orientated binding: the requested matrix is used as the world axis as-is.
		// [RU] Либо мастера нет, либо привязка без ориентации: запрошенная матрица используется как мировая ось без изменений.
		current.axis = newAxis;
	}

	// [EN] Relink so the collision data uses the new axis immediately.
	// [RU] Перепривязываем, чтобы данные столкновений сразу использовали новую ось.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::Translate
================
*/
/*
====================
[EN] Translate: shifts the object by translation (world units). It adds the vector to BOTH localOrigin and origin unconditionally and relinks the clip model. Note (original behavior): while a master is bound, localOrigin is relative to the master, yet the world-space translation is still added to it without rotating into master space; the next Evaluate() with a master will overwrite origin from localOrigin.
     @param translation [EN] offset to add in world units.
                             [RU] смещение для прибавления в мировых юнитах.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] Translate: сдвигает объект на translation (мировые юниты). Вектор прибавляется к localOrigin И к origin без условий, затем клип-модель перепривязывается. Замечание (так в оригинале): при наличии мастера localOrigin задан относительно мастера, но мировой вектор всё равно прибавляется к нему без перевода в пространство мастера; следующий Evaluate() с мастером перезапишет origin из localOrigin.
====================
*/
void idPhysics_Static::Translate( const idVec3 &translation, int id ) {
	// [EN] Both the master-local and the world origin are shifted by the same vector; this is exact only when there is no master (see block note).
	// [RU] И локальный у мастера, и мировой origin сдвигаются одним и тем же вектором; это точно только без мастера (см. примечание в блоке).
	current.localOrigin += translation;
	current.origin += translation;

	// [EN] Relink so the clip model moves together with the stored pose.
	// [RU] Перепривязываем, чтобы клип-модель переместилась вместе с сохранённым положением.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::Rotate
================
*/
/*
====================
[EN] Rotate: rotates the object around rotation's origin by rotation's angle. The world origin and axis are rotated first; then the master-local pose is recomputed (if bound to a master) or copied from the world pose (if not). Finally the clip model is relinked.
     @param rotation [EN] rotation to apply: origin (pivot), axis (direction) and angle.
                          [RU] применяемый поворот: origin (центр), axis (ось) и угол.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
[RU] Rotate: поворачивает объект вокруг origin из rotation на угол из rotation. Сначала поворачиваются мировые origin и axis; затем пересчитывается локальное положение у мастера (если мастер есть) или копируется из мирового (если мастера нет). В конце клип-модель перепривязывается.
====================
*/
void idPhysics_Static::Rotate( const idRotation &rotation, int id ) {
	// [EN] masterOrigin, masterAxis: temporary master world pose used to convert the rotated world pose back into master-local space.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, нужно для перевода повёрнутого мирового положения обратно в локальное пространство мастера.
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] idVec3 *= idRotation rotates the point around rotation's origin; idMat3 *= rotation.ToMat3() applies the same rotation to the orientation.
	// [RU] idVec3 *= idRotation поворачивает точку вокруг origin из rotation; idMat3 *= rotation.ToMat3() применяет тот же поворот к ориентации.
	current.origin *= rotation;
	current.axis *= rotation.ToMat3();

	if ( hasMaster ) {
		self->GetMasterPosition( masterOrigin, masterAxis );
		// [EN] Master bound: rotate the local axis by the same matrix and recompute localOrigin = (worldOrigin - masterOrigin) rotated by masterAxis^T (convert world -> master-local).
		// [RU] Есть мастер: поворачиваем локальную ось той же матрицей и пересчитываем localOrigin = (worldOrigin - masterOrigin), повёрнутый на masterAxis^T (перевод мир -> локальное мастера).
		current.localAxis *= rotation.ToMat3();
		current.localOrigin = ( current.origin - masterOrigin ) * masterAxis.Transpose();
	} else {
		current.localAxis = current.axis;
		// [EN] No master: local pose is simply a copy of the world pose.
		// [RU] Мастера нет: локальное положение — просто копия мирового.
		current.localOrigin = current.origin;
	}

	// [EN] Relink at the rotated world pose.
	// [RU] Перепривязываем в повёрнутом мировом положении.
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::GetOrigin
================
*/
/*
====================
[EN] GetOrigin: returns the world-space origin of the object (world units).
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
     @return [EN] const reference to current.origin.
                  [RU] const-ссылка на current.origin.
[RU] GetOrigin: возвращает origin объекта в мировом пространстве (мировые юниты).
====================
*/
const idVec3 &idPhysics_Static::GetOrigin( int id ) const {
	return current.origin;
}

/*
================
idPhysics_Static::GetAxis
================
*/
/*
====================
[EN] GetAxis: returns the world-space orientation matrix of the object.
     @param id [EN] clip model index; ignored (only one model).
                    [RU] индекс клип-модели; игнорируется (модель одна).
     @return [EN] const reference to current.axis.
                  [RU] const-ссылка на current.axis.
[RU] GetAxis: возвращает матрицу ориентации объекта в мировом пространстве.
====================
*/
const idMat3 &idPhysics_Static::GetAxis( int id ) const {
	return current.axis;
}

/*
================
idPhysics_Static::SetLinearVelocity
================
*/
/*
====================
[EN] SetLinearVelocity: intentional no-op; a static object has no velocity state.
     @param newLinearVelocity [EN] requested linear velocity (units/sec); ignored.
                                   [RU] запрошенная линейная скорость (юниты/сек); игнорируется.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
[RU] SetLinearVelocity: намеренная заглушка; у статического объекта нет состояния скорости.
====================
*/
void idPhysics_Static::SetLinearVelocity( const idVec3 &newLinearVelocity, int id ) {
}

/*
================
idPhysics_Static::SetAngularVelocity
================
*/
/*
====================
[EN] SetAngularVelocity: intentional no-op; a static object has no angular velocity state.
     @param newAngularVelocity [EN] requested angular velocity (radians/sec around its axis); ignored.
                                    [RU] запрошенная угловая скорость (рад/сек вокруг оси); игнорируется.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
[RU] SetAngularVelocity: намеренная заглушка; у статического объекта нет состояния угловой скорости.
====================
*/
void idPhysics_Static::SetAngularVelocity( const idVec3 &newAngularVelocity, int id ) {
}

/*
================
idPhysics_Static::GetLinearVelocity
================
*/
/*
====================
[EN] GetLinearVelocity: always returns the zero vector vec3_origin.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin (0,0,0).
                  [RU] const-ссылка на vec3_origin (0,0,0).
[RU] GetLinearVelocity: всегда возвращает нулевой вектор vec3_origin.
====================
*/
const idVec3 &idPhysics_Static::GetLinearVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Static::GetAngularVelocity
================
*/
/*
====================
[EN] GetAngularVelocity: always returns the zero vector vec3_origin.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin (0,0,0).
                  [RU] const-ссылка на vec3_origin (0,0,0).
[RU] GetAngularVelocity: всегда возвращает нулевой вектор vec3_origin.
====================
*/
const idVec3 &idPhysics_Static::GetAngularVelocity( int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Static::SetGravity
================
*/
/*
====================
[EN] SetGravity: intentional no-op; gravity does not act on static objects.
     @param newGravity [EN] gravity vector (units/sec^2); ignored.
                            [RU] вектор гравитации (юниты/сек^2); игнорируется.
[RU] SetGravity: намеренная заглушка; гравитация не действует на статические объекты.
====================
*/
void idPhysics_Static::SetGravity( const idVec3 &newGravity ) {
}

/*
================
idPhysics_Static::GetGravity
================
*/
/*
====================
[EN] GetGravity: returns a gravity vector pointing down along -Z with magnitude taken from the g_gravity cvar. The value is computed once in a function-local static, so changing g_gravity at runtime does not update it (original behavior).
     @return [EN] const reference to the cached vector (0, 0, -g_gravity at first call).
                  [RU] const-ссылка на закэшированный вектор (0, 0, -g_gravity на момент первого вызова).
[RU] GetGravity: возвращает вектор гравитации вниз по -Z с величиной из cvar g_gravity. Значение вычисляется один раз в локальной статической переменной, поэтому изменение g_gravity во время игры его не обновляет (так в оригинале).
====================
*/
const idVec3 &idPhysics_Static::GetGravity( void ) const {
	// [EN] gravity: static local initialized only on the first call (thread-safety and cvar capture are original behavior).
	// [RU] gravity: локальная статическая переменная, инициализируется только при первом вызове (захват cvar и потокобезопасность — как в оригинале).
	static idVec3 gravity( 0, 0, -g_gravity.GetFloat() );
	return gravity;
}

/*
================
idPhysics_Static::GetGravityNormal
================
*/
/*
====================
[EN] GetGravityNormal: returns the unit-length gravity direction (0, 0, -1).
     @return [EN] const reference to the static vector (0, 0, -1).
                  [RU] const-ссылка на статический вектор (0, 0, -1).
[RU] GetGravityNormal: возвращает единичное направление гравитации (0, 0, -1).
====================
*/
const idVec3 &idPhysics_Static::GetGravityNormal( void ) const {
	// [EN] gravity: static local unit vector pointing straight down; constructed once.
	// [RU] gravity: локальный статический единичный вектор строго вниз; создаётся один раз.
	static idVec3 gravity( 0, 0, -1 );
	return gravity;
}

/*
================
idPhysics_Static::ClipTranslation
================
*/
/*
====================
[EN] ClipTranslation: sweeps this object's clip model by translation from its current pose and stores the first hit in results. If model is given, only that clip model is tested (TranslationModel); otherwise the whole world is tested while ignoring the owner entity self (Translation). Always clips against contents MASK_SOLID.
     @param results [EN] output trace: fraction of movement completed, end position, end axis and hit contact.
                         [RU] выходной trace: доля пройденного пути, конечная позиция, конечная ось и контакт попадания.
     @param translation [EN] movement vector in world units.
                             [RU] вектор перемещения в мировых юнитах.
     @param model [EN] if non-NULL, collide only against this clip model; if NULL, collide against the world.
                       [RU] если не NULL — сталкиваться только с этой клип-моделью; если NULL — сталкиваться с миром.
[RU] ClipTranslation: «протягивает» клип-модель объекта на translation из текущего положения и записывает первое попадание в results. Если задана model, проверяется только она (TranslationModel); иначе проверяется весь мир с игнорированием сущности-владельца self (Translation). Всегда используется маска содержимого MASK_SOLID.
====================
*/
void idPhysics_Static::ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const {
	// [EN] Two variants: against one specific clip model (using its handle/origin/axis) or against the world except self.
	// [RU] Два варианта: против одной конкретной клип-модели (по её handle/origin/axis) или против мира, исключая self.
	if ( model ) {
		gameLocal.clip.TranslationModel( results, current.origin, current.origin + translation,
			clipModel, current.axis, MASK_SOLID, model->Handle(), model->GetOrigin(), model->GetAxis() );
	} else {
		// [EN] World sweep: start at current origin, end at origin + translation, sweep THIS clip model (may be NULL -> treated as a point), pass self so the owner is not hit.
		// [RU] Трассировка по миру: старт в текущем origin, конец в origin + translation, протягивается ЭТА клип-модель (при NULL считается точкой), self передаётся, чтобы не задеть владельца.
		gameLocal.clip.Translation( results, current.origin, current.origin + translation,
			clipModel, current.axis, MASK_SOLID, self );
	}	
}

/*
================
idPhysics_Static::ClipRotation
================
*/
/*
====================
[EN] ClipRotation: rotates this object's clip model by rotation from its current pose and stores the first collision in results. If model is non-NULL only that model is tested (RotationModel), otherwise the whole world except self (Rotation). Always uses MASK_SOLID.
     @param results [EN] output trace result.
                         [RU] выходной результат трассировки.
     @param rotation [EN] rotation to sweep through (origin, axis, angle).
                          [RU] поворот для «протягивания» (origin, ось, угол).
     @param model [EN] if non-NULL, collide only against this clip model; if NULL, collide against the world.
                       [RU] если не NULL — сталкиваться только с этой клип-моделью; если NULL — с миром.
[RU] ClipRotation: поворачивает клип-модель объекта на rotation из текущего положения и записывает первое столкновение в results. Если model не NULL, проверяется только она (RotationModel), иначе весь мир кроме self (Rotation). Всегда используется MASK_SOLID.
====================
*/
void idPhysics_Static::ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const {
	// [EN] Same two variants as ClipTranslation: specific model versus whole world.
	// [RU] Те же два варианта, что и в ClipTranslation: конкретная модель или весь мир.
	if ( model ) {
		gameLocal.clip.RotationModel( results, current.origin, rotation,
			clipModel, current.axis, MASK_SOLID, model->Handle(), model->GetOrigin(), model->GetAxis() );
	} else {
		gameLocal.clip.Rotation( results, current.origin, rotation, clipModel, current.axis, MASK_SOLID, self );
	}
}

/*
================
idPhysics_Static::ClipContents
================
*/
/*
====================
[EN] ClipContents: returns the contents bitmask of everything this object's clip model currently overlaps. Without an own clip model it returns 0. With model it tests against that clip model only, otherwise against the world. The tested pose is taken from clipModel->GetOrigin()/GetAxis() (the clip model's own pose, not current directly).
     @param model [EN] clip model to test against, or NULL to test the world.
                       [RU] клип-модель для проверки или NULL для проверки мира.
     @return [EN] bitwise OR of overlapped contents flags, or 0 without an own clip model.
                  [RU] побитовое ИЛИ пересечённых флагов содержимого или 0 без собственной клип-модели.
[RU] ClipContents: возвращает битовую маску содержимого всего, с чем сейчас пересекается клип-модель объекта. Без собственной клип-модели возвращает 0. С model проверяется только она, иначе мир. Положение берётся из clipModel->GetOrigin()/GetAxis() (собственное положение клип-модели, а не current напрямую).
====================
*/
int idPhysics_Static::ClipContents( const idClipModel *model ) const {
	// [EN] No own clip model -> nothing can overlap; return 0. With one, choose single-model or world contents test.
	// [RU] Нет своей клип-модели -> пересекаться нечему, возвращаем 0. Если есть — выбираем проверку по одной модели или по миру.
	if ( clipModel ) {
		if ( model ) {
			return gameLocal.clip.ContentsModel( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1,
				model->Handle(), model->GetOrigin(), model->GetAxis() );
		} else {
			// [EN] contentMask -1 means all contents bits are reported; passEntity NULL means self is not excluded.
			// [RU] contentMask -1 означает, что сообщаются все биты содержимого; passEntity NULL означает, что self не исключается.
			return gameLocal.clip.Contents( clipModel->GetOrigin(), clipModel, clipModel->GetAxis(), -1, NULL );
		}
	}
	return 0;
}

/*
================
idPhysics_Static::DisableClip
================
*/
/*
====================
[EN] DisableClip: marks the clip model as disabled (kept linked but ignored by collision queries).
[RU] DisableClip: помечает клип-модель отключённой (остаётся привязанной, но игнорируется запросами столкновений).
====================
*/
void idPhysics_Static::DisableClip( void ) {
	if ( clipModel ) {
		clipModel->Disable();
	}
}

/*
================
idPhysics_Static::EnableClip
================
*/
/*
====================
[EN] EnableClip: re-enables the clip model for collision queries.
[RU] EnableClip: снова включает клип-модель для запросов столкновений.
====================
*/
void idPhysics_Static::EnableClip( void ) {
	if ( clipModel ) {
		clipModel->Enable();
	}
}

/*
================
idPhysics_Static::UnlinkClip
================
*/
/*
====================
[EN] UnlinkClip: removes the clip model from the clip sector tree so spatial queries no longer see it.
[RU] UnlinkClip: убирает клип-модель из дерева секторов, поэтому пространственные запросы её больше не видят.
====================
*/
void idPhysics_Static::UnlinkClip( void ) {
	if ( clipModel ) {
		clipModel->Unlink();
	}
}

/*
================
idPhysics_Static::LinkClip
================
*/
/*
====================
[EN] LinkClip: inserts the clip model into the clip sector tree at the stored world pose with clip model id 0 and owner self.
[RU] LinkClip: вставляет клип-модель в дерево секторов в сохранённом мировом положении с id клип-модели 0 и владельцем self.
====================
*/
void idPhysics_Static::LinkClip( void ) {
	if ( clipModel ) {
		clipModel->Link( gameLocal.clip, self, 0, current.origin, current.axis );
	}
}

/*
================
idPhysics_Static::EvaluateContacts
================
*/
/*
====================
[EN] EvaluateContacts: intentional stub returning false; static physics generates no contacts.
     @return [EN] always false.
                  [RU] всегда false.
[RU] EvaluateContacts: намеренная заглушка, возвращает false; статическая физика не создаёт контактов.
====================
*/
bool idPhysics_Static::EvaluateContacts( void ) {
	return false;
}

/*
================
idPhysics_Static::GetNumContacts
================
*/
/*
====================
[EN] GetNumContacts: always 0 because no contacts are tracked.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetNumContacts: всегда 0, так как контакты не отслеживаются.
====================
*/
int idPhysics_Static::GetNumContacts( void ) const {
	return 0;
}

/*
================
idPhysics_Static::GetContact
================
*/
/*
====================
[EN] GetContact: returns a shared zero-initialised contactInfo_t; the num parameter is ignored and there is no real contact data.
     @param num [EN] contact index; ignored.
                     [RU] индекс контакта; игнорируется.
     @return [EN] const reference to a static zeroed contactInfo_t.
                  [RU] const-ссылка на статическую обнулённую contactInfo_t.
[RU] GetContact: возвращает общую обнулённую contactInfo_t; параметр num игнорируется, реальных данных о контакте нет.
====================
*/
const contactInfo_t &idPhysics_Static::GetContact( int num ) const {
	// [EN] info: shared static contact record, zeroed on every call.
	// [RU] info: общая статическая запись контакта, обнуляется при каждом вызове.
	static contactInfo_t info;
	memset( &info, 0, sizeof( info ) );
	return info;
}

/*
================
idPhysics_Static::ClearContacts
================
*/
/*
====================
[EN] ClearContacts: intentional no-op; there are no contacts to clear.
[RU] ClearContacts: намеренная заглушка; контактов для очистки нет.
====================
*/
void idPhysics_Static::ClearContacts( void ) {
}

/*
================
idPhysics_Static::AddContactEntity
================
*/
/*
====================
[EN] AddContactEntity: intentional no-op; static physics has no contact filtering list.
     @param e [EN] entity to subtract from contacts; ignored.
                   [RU] сущность, исключаемая из контактов; игнорируется.
[RU] AddContactEntity: намеренная заглушка; у статической физики нет списка фильтрации контактов.
====================
*/
void idPhysics_Static::AddContactEntity( idEntity *e ) {
}

/*
================
idPhysics_Static::RemoveContactEntity
================
*/
/*
====================
[EN] RemoveContactEntity: intentional no-op; static physics has no contact filtering list.
     @param e [EN] entity to re-include in contacts; ignored.
                   [RU] сущность, возвращаемая в контакты; игнорируется.
[RU] RemoveContactEntity: намеренная заглушка; у статической физики нет списка фильтрации контактов.
====================
*/
void idPhysics_Static::RemoveContactEntity( idEntity *e ) {
}

/*
================
idPhysics_Static::HasGroundContacts
================
*/
/*
====================
[EN] HasGroundContacts: always false; a static object never has ground contacts.
     @return [EN] always false.
                  [RU] всегда false.
[RU] HasGroundContacts: всегда false; у статического объекта никогда нет контактов с землёй.
====================
*/
bool idPhysics_Static::HasGroundContacts( void ) const {
	return false;
}

/*
================
idPhysics_Static::IsGroundEntity
================
*/
/*
====================
[EN] IsGroundEntity: always false.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundEntity: всегда false.
====================
*/
bool idPhysics_Static::IsGroundEntity( int entityNum ) const {
	return false;
}

/*
================
idPhysics_Static::IsGroundClipModel
================
*/
/*
====================
[EN] IsGroundClipModel: always false.
     @param entityNum [EN] entity index to test; ignored.
                           [RU] индекс сущности для проверки; игнорируется.
     @param id [EN] clip model index to test; ignored.
                    [RU] индекс клип-модели для проверки; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundClipModel: всегда false.
====================
*/
bool idPhysics_Static::IsGroundClipModel( int entityNum, int id ) const {
	return false;
}

/*
================
idPhysics_Static::SetPushed
================
*/
/*
====================
[EN] SetPushed: intentional no-op; a static object cannot be pushed, so there is no pushed state to set.
     @param deltaTime [EN] time span in milliseconds; ignored.
                           [RU] интервал времени в миллисекундах; игнорируется.
[RU] SetPushed: намеренная заглушка; статический объект нельзя толкнуть, поэтому состояние толчка не задаётся.
====================
*/
void idPhysics_Static::SetPushed( int deltaTime ) {
}

/*
================
idPhysics_Static::GetPushedLinearVelocity
================
*/
/*
====================
[EN] GetPushedLinearVelocity: always returns vec3_origin because the object is never pushed.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedLinearVelocity: всегда возвращает vec3_origin, потому что объект никогда не толкают.
====================
*/
const idVec3 &idPhysics_Static::GetPushedLinearVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Static::GetPushedAngularVelocity
================
*/
/*
====================
[EN] GetPushedAngularVelocity: always returns vec3_origin.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedAngularVelocity: всегда возвращает vec3_origin.
====================
*/
const idVec3 &idPhysics_Static::GetPushedAngularVelocity( const int id ) const {
	return vec3_origin;
}

/*
================
idPhysics_Static::SetMaster
================
*/
/*
====================
[EN] SetMaster: binds the object to a master entity or unbinds it. On the first bind with a non-NULL master it converts the current world pose into the master's local space (localOrigin and, when orientated=true, localAxis) and sets hasMaster/isOrientated. Passing NULL only clears hasMaster; the world pose and local data are left as they are (original behavior). Calling it again while already bound does nothing.
     @param master [EN] master entity to follow, or NULL to unbind.
                        [RU] сущность-мастер, за которой следовать, или NULL для отвязки.
     @param orientated [EN] true = also inherit the master's rotation; false = keep own world orientation.
                            [RU] true — также наследовать поворот мастера; false — сохранять собственную мировую ориентацию.
[RU] SetMaster: привязывает объект к сущности-мастеру или отвязывает его. При первой привязке с master != NULL переводит текущее мировое положение в локальное пространство мастера (localOrigin и, при orientated=true, localAxis) и выставляет hasMaster/isOrientated. Передача NULL только сбрасывает hasMaster; мировое положение и локальные данные остаются как были (так в оригинале). Повторный вызов при уже установленной привязке ничего не делает.
====================
*/
void idPhysics_Static::SetMaster( idEntity *master, const bool orientated ) {
	// [EN] masterOrigin, masterAxis: temporary world pose of the master, needed to convert world pose <-> master-local pose.
	// [RU] masterOrigin, masterAxis: временное мировое положение мастера, нужно для перевода «мировое положение» <-> «локальное у мастера».
	idVec3 masterOrigin;
	idMat3 masterAxis;

	// [EN] Binding with a master: only the first call (while hasMaster is false) performs the world-to-local conversion.
	// [RU] Привязка с мастером: только первый вызов (пока hasMaster == false) выполняет перевод из мира в локальное пространство.
	if ( master ) {
		if ( !hasMaster ) {
			// transform from world space to master space
			// [EN] translates world coordinates into the master's local coordinate system.
			// [RU] переводит мировые координаты в локальную систему координат мастера.
			// [EN] Subtract the master origin, then multiply by the transposed master axis (= inverse rotation) to get the offset in master-local axes (see the next line).
			// [RU] Вычитаем origin мастера, затем умножаем на транспонированную ось мастера (= обратный поворот), получая смещение в локальных осях мастера (см. следующую строку).
			self->GetMasterPosition( masterOrigin, masterAxis );
			current.localOrigin = ( current.origin - masterOrigin ) * masterAxis.Transpose();
			// [EN] If the object should rotate together with the master, store the relative orientation (world axis * inverse master rotation); otherwise keep the world axis as the local axis.
			// [RU] Если объект должен поворачиваться вместе с мастером, сохраняем относительную ориентацию (мировая ось * обратный поворот мастера); иначе оставляем мировую ось как локальную.
			if ( orientated ) {
				current.localAxis = current.axis * masterAxis.Transpose();
			} else {
				current.localAxis = current.axis;
			}
			hasMaster = true;
			isOrientated = orientated;
		}
	} else {
		if ( hasMaster ) {
			// [EN] Unbinding only clears the flag; the world origin/axis still hold the pose from the last Evaluate()/SetOrigin()/SetAxis().
			// [RU] Отвязка только сбрасывает флаг; мировые origin/axis всё ещё хранят положение с последнего Evaluate()/SetOrigin()/SetAxis().
			hasMaster = false;
		}
	}
}

/*
================
idPhysics_Static::GetBlockingInfo
================
*/
/*
====================
[EN] GetBlockingInfo: always NULL; a static object never moves and therefore is never blocked.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingInfo: всегда NULL; статический объект не движется и потому никогда не бывает заблокирован.
====================
*/
const trace_t *idPhysics_Static::GetBlockingInfo( void ) const {
	return NULL;
}

/*
================
idPhysics_Static::GetBlockingEntity
================
*/
/*
====================
[EN] GetBlockingEntity: always NULL.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingEntity: всегда NULL.
====================
*/
idEntity *idPhysics_Static::GetBlockingEntity( void ) const {
	return NULL;
}

/*
================
idPhysics_Static::GetLinearEndTime
================
*/
/*
====================
[EN] GetLinearEndTime: always 0; static physics has no predefined linear motion.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetLinearEndTime: всегда 0; у статической физики нет заданного линейного движения.
====================
*/
int idPhysics_Static::GetLinearEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_Static::GetAngularEndTime
================
*/
/*
====================
[EN] GetAngularEndTime: always 0; static physics has no predefined angular motion.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetAngularEndTime: всегда 0; у статической физики нет заданного углового движения.
====================
*/
int idPhysics_Static::GetAngularEndTime( void ) const {
	return 0;
}

/*
================
idPhysics_Static::WriteToSnapshot
================
*/
/*
====================
[EN] WriteToSnapshot: serialises the pose into a network snapshot for clients. First the world origin (x, y, z) and world axis as a compact 3-component quaternion (idCQuat stores x, y, z; w is reconstructed) are written as full floats; then the local origin and local axis quaternion are written as deltas from the world values to save bandwidth.
     @param msg [EN] delta bit message to write into (network snapshot buffer).
                     [RU] дельта-битовое сообщение для записи (буфер сетевого снапшота).
[RU] WriteToSnapshot: сериализует положение в сетевой снапшот для клиентов. Сначала пишутся мировые origin (x, y, z) и мировая ось в виде компактного кватерниона из 3 компонент (idCQuat хранит x, y, z; w восстанавливается) полными float; затем локальные origin и кватернион оси пишутся дельтами относительно мировых значений для экономии трафика.
====================
*/
void idPhysics_Static::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] quat, localQuat: temporary compact quaternions (x, y, z only) converted from current.axis and current.localAxis for transmission.
	// [RU] quat, localQuat: временные компактные кватернионы (только x, y, z), полученные из current.axis и current.localAxis для передачи.
	idCQuat quat, localQuat;

	quat = current.axis.ToCQuat();
	localQuat = current.localAxis.ToCQuat();

	msg.WriteFloat( current.origin[0] );
	msg.WriteFloat( current.origin[1] );
	msg.WriteFloat( current.origin[2] );
	msg.WriteFloat( quat.x );
	msg.WriteFloat( quat.y );
	msg.WriteFloat( quat.z );
	// [EN] Delta floats send only the difference from the previous value (here world origin component -> local origin component), which keeps snapshots small.
	// [RU] Дельта-float передаёт только разницу с предыдущим значением (здесь компонента мирового origin -> компонента локального origin), что уменьшает размер снапшота.
	msg.WriteDeltaFloat( current.origin[0], current.localOrigin[0] );
	msg.WriteDeltaFloat( current.origin[1], current.localOrigin[1] );
	msg.WriteDeltaFloat( current.origin[2], current.localOrigin[2] );
	msg.WriteDeltaFloat( quat.x, localQuat.x );
	msg.WriteDeltaFloat( quat.y, localQuat.y );
	msg.WriteDeltaFloat( quat.z, localQuat.z );
}

/*
================
idPhysics_Base::ReadFromSnapshot
================
*/
/*
====================
[EN] ReadFromSnapshot: reads the pose written by WriteToSnapshot back into current (world origin/axis and local origin/axis). Note: the original header comment above calls this "idPhysics_Base::ReadFromSnapshot" (copy-paste typo in the original); this is idPhysics_Static's method. It does not relink clipModel (original behavior).
     @param msg [EN] delta bit message to read from (network snapshot buffer).
                     [RU] дельта-битовое сообщение для чтения (буфер сетевого снапшота).
[RU] ReadFromSnapshot: читает в current положение, записанное WriteToSnapshot (мировые origin/axis и локальные origin/axis). Примечание: исходный комментарий-заголовок над функцией называет её "idPhysics_Base::ReadFromSnapshot" (опечатка копированием в оригинале); на самом деле это метод idPhysics_Static. Клип-модель clipModel здесь не перепривязывается (так в оригинале).
====================
*/
void idPhysics_Static::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] quat, localQuat: temporary compact quaternions filled from the message and converted back to matrices with ToMat3().
	// [RU] quat, localQuat: временные компактные кватернионы, заполняются из сообщения и переводятся обратно в матрицы через ToMat3().
	idCQuat quat, localQuat;

	current.origin[0] = msg.ReadFloat();
	current.origin[1] = msg.ReadFloat();
	current.origin[2] = msg.ReadFloat();
	quat.x = msg.ReadFloat();
	quat.y = msg.ReadFloat();
	quat.z = msg.ReadFloat();
	current.localOrigin[0] = msg.ReadDeltaFloat( current.origin[0] );
	current.localOrigin[1] = msg.ReadDeltaFloat( current.origin[1] );
	current.localOrigin[2] = msg.ReadDeltaFloat( current.origin[2] );
	localQuat.x = msg.ReadDeltaFloat( quat.x );
	localQuat.y = msg.ReadDeltaFloat( quat.y );
	localQuat.z = msg.ReadDeltaFloat( quat.z );

	// [EN] Rebuild the 3x3 rotation matrices from the compact quaternions. Note that clipModel is not relinked here (original behavior).
	// [RU] Восстанавливаем матрицы поворота 3x3 из компактных кватернионов. Обратите внимание: clipModel здесь не перепривязывается (так в оригинале).
	current.axis = quat.ToMat3();
	current.localAxis = localQuat.ToMat3();
}
