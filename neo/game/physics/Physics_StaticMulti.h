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

// [EN] Include guard macro __PHYSICS_STATICMULTI_H__: prevents this header from being included more than once in one translation unit.
// [RU] Макрос-страж включения __PHYSICS_STATICMULTI_H__: не даёт подключить этот заголовок дважды в одной единице трансляции.
#ifndef __PHYSICS_STATICMULTI_H__
#define __PHYSICS_STATICMULTI_H__

/*
===============================================================================

	[EN] File overview (Physics_StaticMulti.h): declares idPhysics_StaticMulti —
	     a "does not move by itself" physics model that can hold ZERO OR MANY
	     clip models at once. Every clip model gets its own pose entry
	     (staticPState_t from Physics_Static.h) stored in the parallel lists
	     current[] and clipModels[]. It is used by composite entities that need
	     several collision shapes but never simulate free motion, for example
	     idBrittleFracture (one intact clip model plus one per shard).
	     Most methods take a clip model index "id": a value >= 0 addresses one
	     slot, while id == -1 usually means "all clip models" (see each method).
	     Terms: clip model (idClipModel) = collision shape registered in the
	     world's clip sectors; master = entity this object follows; snapshot =
	     compact network state sent to clients; static model does not react to
	     forces, impulses, gravity or contacts.

	[RU] Обзор файла (Physics_StaticMulti.h): объявляет idPhysics_StaticMulti —
	     физическую модель «неподвижного» объекта, которая может хранить НОЛЬ
	     ИЛИ НЕСКОЛЬКО клип-моделей одновременно. У каждой клип-модели своя запись
	     положения (staticPState_t из Physics_Static.h) в параллельных списках
	     current[] и clipModels[]. Класс используется составными объектами,
	     которым нужно несколько форм столкновений без свободного движения,
	     например idBrittleFracture (целая клип-модель + по одной на каждый осколок).
	     Большинство методов принимают индекс клип-модели "id": значение >= 0
	     адресует один слот, а id == -1 обычно означает «все клип-модели»
	     (см. описание каждого метода).
	     Термины: клип-модель (idClipModel) — форма столкновений, зарегистрированная
	     в секторах мира; мастер — сущность, за которой следует объект; снапшот —
	     компактное сетевое состояние; статическая модель не реагирует на силы,
	     импульсы, гравитацию и контакты.

===============================================================================
*/
/*
===============================================================================

	Physics for a non moving object using no or multiple collision models.

===============================================================================
*/
// [RU] Физика неподвижного объекта, не использующего модели столкновений или использующего несколько таких моделей.

/*
===============================================================================

	[EN] idPhysics_StaticMulti: physics model for a non-moving object with zero
	     or multiple clip models. Inherits idPhysics so it can be assigned as an
	     entity's physics object. Lifecycle: created/owned by the entity that
	     needs it (for example a member of idBrittleFracture); SetSelf() binds
	     it to that entity; SetClipModel() stores heap-allocated clip models and
	     transfers ownership (they are deleted by RemoveIndex or the destructor).
	     The constructor creates one slot (index 0) holding defaultState and a
	     NULL clip model, so lists are normally never empty.
	     The object never simulates motion: Evaluate() only recomputes poses
	     while following a master entity; forces, velocities and contacts are
	     stubs, and ClipTranslation/ClipRotation are not implemented (they log a
	     warning and return an empty trace).

	[RU] idPhysics_StaticMulti: физическая модель неподвижного объекта с нулём
	     или несколькими клип-моделями. Наследует idPhysics, поэтому её можно
	     назначить физикой сущности. Жизненный цикл: создаётся/хранится сущностью,
	     которой нужна (например, член idBrittleFracture); SetSelf() связывает её
	     с этой сущностью; SetClipModel() хранит выделенные в куче клип-модели и
	     забирает владение (они удаляются в RemoveIndex или деструкторе).
	     Конструктор создаёт один слот (индекс 0) с defaultState и NULL-клип-моделью,
	     поэтому списки обычно не пусты.
	     Объект не симулирует движение: Evaluate() лишь пересчитывает положение при
	     следовании за мастером; силы, скорости и контакты — заглушки, а
	     ClipTranslation/ClipRotation не реализованы (пишут предупреждение и
	     возвращают пустую трассировку).

===============================================================================
*/
class idPhysics_StaticMulti : public idPhysics {

public:
	// [EN] CLASS_PROTOTYPE: registers idPhysics_StaticMulti in Doom 3's runtime class system (macro is untouched).
	// [RU] CLASS_PROTOTYPE: регистрирует idPhysics_StaticMulti в системе классов Doom 3 (макрос не изменён).
	CLASS_PROTOTYPE( idPhysics_StaticMulti );

/*
====================
[EN] idPhysics_StaticMulti: constructor. Clears self and master flags, resets the global defaultState to origin/identity, and creates one slot with defaultState and a NULL clip model.
[RU] idPhysics_StaticMulti: конструктор. Сбрасывает self и флаги мастера, сбрасывает глобальный defaultState в нулевое положение/единичную ориентацию и создаёт один слот с defaultState и NULL-клип-моделью.
====================
*/
							idPhysics_StaticMulti( void );
/*
====================
[EN] ~idPhysics_StaticMulti: virtual destructor. Clears the owner entity's physics pointer if it points here, notifies forces via idForce::DeletePhysics, and deletes every owned clip model in the list.
[RU] ~idPhysics_StaticMulti: виртуальный деструктор. Сбрасывает указатель physics у сущности-владельца, если он указывает сюда, уведомляет силы через idForce::DeletePhysics и удаляет все принадлежащие клип-модели из списка.
====================
*/
							~idPhysics_StaticMulti( void );

/*
====================
[EN] Save: writes the owner reference, the number and contents of all pose entries, the number and contents of all clip models, and the master flags.
     @param savefile [EN] savegame writer provided by the engine.
                          [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает ссылку на владельца, количество и содержимое всех записей положения, количество и содержимое всех клип-моделей и флаги мастера.
====================
*/
	void					Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads everything Save() wrote back into this object, resizing current and clipModels to the saved counts.
     @param savefile [EN] savegame reader provided by the engine.
                          [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает обратно всё, что записал Save(), изменяя размеры current и clipModels под сохранённые количества.
====================
*/
	void					Restore( idRestoreGame *savefile );

/*
====================
[EN] RemoveIndex: removes slot id from both lists (shifting later slots down). If freeClipModel is true and the slot has a clip model, that clip model is deleted first. Out-of-range ids are ignored.
     @param id [EN] index of the slot to remove.
                    [RU] индекс удаляемого слота.
     @param freeClipModel [EN] true = delete the clip model stored in the slot; false = leave it alive (ownership passes to the caller).
                               [RU] true — удалить клип-модель из слота; false — оставить её живой (владение переходит вызывающему).
[RU] RemoveIndex: удаляет слот id из обоих списков (последующие слоты сдвигаются). Если freeClipModel == true и в слоте есть клип-модель, она сначала удаляется. Некорректные id игнорируются.
====================
*/
	void					RemoveIndex( int id = 0, bool freeClipModel = true );

public:	// common physics interface

/*
====================
[EN] SetSelf: remembers the entity that owns this physics object; asserts e != NULL.
     @param e [EN] owning entity; must not be NULL.
                   [RU] сущность-владелец; не должна быть NULL.
[RU] SetSelf: запоминает сущность, владеющую этим физическим объектом; проверяет e != NULL.
====================
*/
	void					SetSelf( idEntity *e );

/*
====================
[EN] SetClipModel: stores model in slot id. If id is beyond the current list size, both lists grow to id+1 (pose entries filled with defaultState, clip models with NULL). The old model in that slot is deleted when different and freeOld is true; the new model is linked with clip model id id. Finally trailing NULL slots are trimmed (index 0 is always kept). Negative id is not checked (original behavior).
     @param model [EN] new clip model, ownership passes to this object (may be NULL).
                       [RU] новая клип-модель, владение переходит объекту (может быть NULL).
     @param density [EN] ignored by static physics (no mass/inertia).
                         [RU] игнорируется статической физикой (нет массы/инерции).
     @param id [EN] slot/clip model index; must be >= 0.
                    [RU] индекс слота/клип-модели; должен быть >= 0.
     @param freeOld [EN] if true, delete the previous clip model in that slot when replacing it.
                         [RU] если true — удалить предыдущую клип-модель в этом слоте при замене.
[RU] SetClipModel: сохраняет model в слоте id. Если id выходит за размер списков, оба списка растут до id+1 (записи положения заполняются defaultState, клип-модели — NULL). Старая модель в слоте удаляется, если она отличается и freeOld == true; новая привязывается с id клип-модели id. В конце хвостовые NULL-слоты обрезаются (индекс 0 сохраняется всегда). Отрицательный id не проверяется (так в оригинале).
====================
*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
/*
====================
[EN] GetClipModel: returns the clip model in slot id, or the shared default clip model when id is out of range or that slot is NULL.
     @param id [EN] slot/clip model index.
                    [RU] индекс слота/клип-модели.
     @return [EN] pointer to the requested clip model or to gameLocal.clip.DefaultClipModel().
                  [RU] указатель на запрошенную клип-модель или на gameLocal.clip.DefaultClipModel().
[RU] GetClipModel: возвращает клип-модель слота id или общую клип-модель по умолчанию, если id вне диапазона или слот содержит NULL.
====================
*/
	idClipModel *			GetClipModel( int id = 0 ) const;
/*
====================
[EN] GetNumClipModels: returns the current number of slots in clipModels (normally at least 1, and may include slots whose clip model is NULL).
     @return [EN] size of the clipModels list.
                  [RU] размер списка clipModels.
[RU] GetNumClipModels: возвращает текущее число слотов в clipModels (обычно не меньше 1; слоты с NULL-клип-моделью тоже считаются).
====================
*/
	int						GetNumClipModels( void ) const;

/*
====================
[EN] SetMass: does nothing; static objects ignore mass.
     @param mass [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetMass: ничего не делает; статические объекты игнорируют массу.
====================
*/
	void					SetMass( float mass, int id = -1 );
/*
====================
[EN] GetMass: always returns 0.0f.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.0f.
                  [RU] всегда 0.0f.
[RU] GetMass: всегда возвращает 0.0f.
====================
*/
	float					GetMass( int id = -1 ) const;

/*
====================
[EN] SetContents: sets the contents bitmask on the clip model in slot id, or on ALL clip models when id == -1. Out-of-range ids and NULL slots are ignored.
     @param contents [EN] contents bitmask (CONTENTS_* flags).
                          [RU] битовая маска содержимого (флаги CONTENTS_*).
     @param id [EN] slot index, or -1 for every clip model.
                    [RU] индекс слота или -1 для всех клип-моделей.
[RU] SetContents: задаёт битовую маску содержимого клип-модели слота id или ВСЕХ клип-моделей при id == -1. Некорректные id и NULL-слоты игнорируются.
====================
*/
	void					SetContents( int contents, int id = -1 );
/*
====================
[EN] GetContents: returns the contents bitmask of slot id, or the bitwise OR over ALL non-NULL clip models when id == -1. Out-of-range ids return 0.
     @param id [EN] slot index, or -1 for all clip models.
                    [RU] индекс слота или -1 для всех клип-моделей.
     @return [EN] contents bitmask, or 0 when nothing matched.
                  [RU] битовая маска содержимого или 0, если ничего не найдено.
[RU] GetContents: возвращает битовую маску содержимого слота id или побитовое ИЛИ по ВСЕМ не-NULL клип-моделям при id == -1. Некорректные id дают 0.
====================
*/
	int						GetContents( int id = -1 ) const;

/*
====================
[EN] SetClipMask: does nothing; static physics stores no clip mask.
     @param mask [EN] ignored.
                      [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetClipMask: ничего не делает; статическая физика не хранит маску столкновений.
====================
*/
	void					SetClipMask( int mask, int id = -1 );
/*
====================
[EN] GetClipMask: always returns 0.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetClipMask: всегда возвращает 0.
====================
*/
	int						GetClipMask( int id = -1 ) const;

/*
====================
[EN] GetBounds: slot id -> that clip model's local bounds. id == -1 -> union of all clip models' absolute bounds, shifted into local space relative to the first non-NULL model's origin. Otherwise (out of range, NULL slot) returns bounds_zero. Result lives in a shared static and is overwritten by the next call.
     @param id [EN] slot index, or -1 for the combined bounds of all models.
                    [RU] индекс слота или -1 для объединённых габаритов всех моделей.
     @return [EN] reference to clip model bounds, to a shared static idBounds, or to bounds_zero.
                  [RU] ссылка на габариты клип-модели, на общий статический idBounds или на bounds_zero.
[RU] GetBounds: слот id -> локальные габариты этой клип-модели. id == -1 -> объединение абсолютных габаритов всех клип-моделей, сдвинутое в локальное пространство относительно origin первой не-NULL модели. Иначе (вне диапазона, NULL-слот) возвращает bounds_zero. Результат хранится в общем статическом объекте и перезаписывается следующим вызовом.
====================
*/
	const idBounds &		GetBounds( int id = -1 ) const;
/*
====================
[EN] GetAbsBounds: slot id -> that clip model's world-space bounds. id == -1 -> union of all clip models' world-space bounds. Otherwise returns bounds_zero. Result lives in a shared static and is overwritten by the next call.
     @param id [EN] slot index, or -1 for the combined bounds of all models.
                    [RU] индекс слота или -1 для объединённых габаритов всех моделей.
     @return [EN] reference to absolute bounds, to a shared static idBounds, or to bounds_zero.
                  [RU] ссылка на абсолютные габариты, на общий статический idBounds или на bounds_zero.
[RU] GetAbsBounds: слот id -> мировые габариты этой клип-модели. id == -1 -> объединение мировых габаритов всех клип-моделей. Иначе возвращает bounds_zero. Результат хранится в общем статическом объекте и перезаписывается следующим вызовом.
====================
*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

/*
====================
[EN] Evaluate: per-frame update. With a master, recomputes every slot's world pose from the master pose and local pose, relinks every non-NULL clip model and ALWAYS returns true (original FIXME: should detect whether the master moved). Without a master returns false.
     @param timeStepMSec [EN] physics step duration in milliseconds; unused.
                              [RU] длительность физического шага в миллисекундах; не используется.
     @param endTimeMSec [EN] current game time in milliseconds; unused.
                             [RU] текущее игровое время в миллисекундах; не используется.
     @return [EN] true whenever a master is bound, false otherwise.
                  [RU] true при наличии мастера, иначе false.
[RU] Evaluate: обновление за кадр. С мастером пересчитывает мировое положение каждого слота из положения мастера и локального положения, перепривязывает каждую не-NULL клип-модель и ВСЕГДА возвращает true (исходный FIXME: нужно бы проверять, двигался ли мастер). Без мастера возвращает false.
====================
*/
	bool					Evaluate( int timeStepMSec, int endTimeMSec );
/*
====================
[EN] UpdateTime: does nothing; static physics tracks no time.
     @param endTimeMSec [EN] game time in milliseconds; ignored.
                             [RU] игровое время в миллисекундах; игнорируется.
[RU] UpdateTime: ничего не делает; статическая физика не отслеживает время.
====================
*/
	void					UpdateTime( int endTimeMSec );
/*
====================
[EN] GetTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetTime: всегда возвращает 0.
====================
*/
	int						GetTime( void ) const;

/*
====================
[EN] GetImpactInfo: zeroes *info, describing an immovable body (inverse mass 0, zero velocity).
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] impact point in world space; ignored.
                       [RU] точка удара в мировом пространстве; игнорируется.
     @param info [EN] output impact information, zeroed.
                      [RU] выходная информация об ударе, обнуляется.
[RU] GetImpactInfo: обнуляет *info, описывая неподвижное тело (обратная масса 0, нулевая скорость).
====================
*/
	void					GetImpactInfo( const int id, const idVec3 &point, impactInfo_t *info ) const;
/*
====================
[EN] ApplyImpulse: does nothing; an impulse cannot move a static object.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] application point; ignored.
                       [RU] точка приложения; игнорируется.
     @param impulse [EN] impulse vector; ignored.
                         [RU] вектор импульса; игнорируется.
[RU] ApplyImpulse: ничего не делает; импульс не может сдвинуть статический объект.
====================
*/
	void					ApplyImpulse( const int id, const idVec3 &point, const idVec3 &impulse );
/*
====================
[EN] AddForce: does nothing; forces cannot move a static object.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @param point [EN] application point; ignored.
                       [RU] точка приложения; игнорируется.
     @param force [EN] force vector; ignored.
                       [RU] вектор силы; игнорируется.
[RU] AddForce: ничего не делает; силы не могут сдвинуть статический объект.
====================
*/
	void					AddForce( const int id, const idVec3 &point, const idVec3 &force );
/*
====================
[EN] Activate: does nothing; a static object never sleeps.
[RU] Activate: ничего не делает; статический объект никогда не спит.
====================
*/
	void					Activate( void );
/*
====================
[EN] PutToRest: does nothing; the object is always at rest.
[RU] PutToRest: ничего не делает; объект всегда в покое.
====================
*/
	void					PutToRest( void );
/*
====================
[EN] IsAtRest: always returns true.
     @return [EN] always true.
                  [RU] всегда true.
[RU] IsAtRest: всегда возвращает true.
====================
*/
	bool					IsAtRest( void ) const;
/*
====================
[EN] GetRestStartTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetRestStartTime: всегда возвращает 0.
====================
*/
	int						GetRestStartTime( void ) const;
/*
====================
[EN] IsPushable: always returns false.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsPushable: всегда возвращает false.
====================
*/
	bool					IsPushable( void ) const;

/*
====================
[EN] SaveState: does nothing; the pose is persisted by Save().
[RU] SaveState: ничего не делает; положение сохраняется через Save().
====================
*/
	void					SaveState( void );
/*
====================
[EN] RestoreState: does nothing; there is no transient simulation state.
[RU] RestoreState: ничего не делает; временного состояния симуляции нет.
====================
*/
	void					RestoreState( void );

/*
====================
[EN] SetOrigin: moves one slot (id >= 0) to newOrigin (master-local if a master is bound, otherwise world) and relinks it. With id == -1 it shifts ALL models by Translate() so that slot 0's origin lands on newOrigin (with a master the target is masterOrigin + masterAxis * newOrigin).
     @param newOrigin [EN] new origin (world units); meaning depends on id and master binding.
                           [RU] новый origin (мировые юниты); смысл зависит от id и наличия мастера.
     @param id [EN] slot index, or -1 to move all clip models relative to slot 0.
                    [RU] индекс слота или -1, чтобы сдвинуть все клип-модели относительно слота 0.
[RU] SetOrigin: перемещает один слот (id >= 0) в newOrigin (локально у мастера, если мастер есть, иначе в мир) и перепривязывает его. При id == -1 сдвигает ВСЕ модели через Translate(), чтобы origin слота 0 попал в newOrigin (с мастером цель — masterOrigin + masterAxis * newOrigin).
====================
*/
	void					SetOrigin( const idVec3 &newOrigin, int id = -1 );
/*
====================
[EN] SetAxis: reorients one slot (id >= 0) to newAxis (multiplied by master axis only when hasMaster && isOrientated) and relinks it. With id == -1 it computes the delta rotation that turns slot 0's axis into the target axis (newAxis * masterAxis if master bound, else newAxis), sets the pivot to slot 0's origin and calls Rotate() for all slots.
     @param newAxis [EN] new orientation matrix (3x3).
                         [RU] новая матрица ориентации (3x3).
     @param id [EN] slot index, or -1 to rotate all clip models around slot 0.
                    [RU] индекс слота или -1, чтобы повернуть все клип-модели вокруг слота 0.
[RU] SetAxis: задаёт ориентацию одному слоту (id >= 0) равной newAxis (умножается на ось мастера только при hasMaster && isOrientated) и перепривязывает его. При id == -1 вычисляет дельта-поворот, переводящий ось слота 0 в целевую ось (newAxis * masterAxis при мастере, иначе newAxis), ставит центр в origin слота 0 и вызывает Rotate() для всех слотов.
====================
*/
	void					SetAxis( const idMat3 &newAxis, int id = -1 );

/*
====================
[EN] Translate: adds translation (world units) to both localOrigin and origin and relinks. id >= 0 moves only that slot, id == -1 moves every slot. As in idPhysics_Static, while a master is bound the world-space vector is still added to localOrigin (original behavior).
     @param translation [EN] offset to add (world units).
                             [RU] прибавляемое смещение (мировые юниты).
     @param id [EN] slot index, or -1 for all slots.
                    [RU] индекс слота или -1 для всех слотов.
[RU] Translate: прибавляет translation (мировые юниты) к localOrigin и origin и перепривязывает. id >= 0 двигает только этот слот, id == -1 — все слоты. Как и в idPhysics_Static, при наличии мастера мировой вектор всё равно прибавляется к localOrigin (так в оригинале).
====================
*/
	void					Translate( const idVec3 &translation, int id = -1 );
/*
====================
[EN] Rotate: rotates the world poses of one slot (id >= 0) or of every slot (id == -1) around rotation's origin, updates each slot's local pose (master-space when a master is bound) and relinks each non-NULL clip model.
     @param rotation [EN] rotation to apply (origin, axis, angle).
                          [RU] применяемый поворот (origin, ось, угол).
     @param id [EN] slot index, or -1 for all slots.
                    [RU] индекс слота или -1 для всех слотов.
[RU] Rotate: поворачивает мировое положение одного слота (id >= 0) или всех слотов (id == -1) вокруг origin из rotation, обновляет локальное положение каждого слота (в пространстве мастера, если мастер есть) и перепривязывает каждую не-NULL клип-модель.
====================
*/
	void					Rotate( const idRotation &rotation, int id = -1 );

/*
====================
[EN] GetOrigin: returns the world origin of slot id; for an invalid id returns slot 0's origin, or vec3_origin if the list is empty.
     @param id [EN] slot index; invalid values fall back to slot 0.
                    [RU] индекс слота; некорректные значения дают слот 0.
     @return [EN] const reference to current[id].origin, current[0].origin or vec3_origin.
                  [RU] const-ссылка на current[id].origin, current[0].origin или vec3_origin.
[RU] GetOrigin: возвращает мировой origin слота id; при некорректном id — origin слота 0 или vec3_origin, если список пуст.
====================
*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
/*
====================
[EN] GetAxis: returns the world axis of slot id; for an invalid id returns slot 0's axis, or mat3_identity if the list is empty.
     @param id [EN] slot index; invalid values fall back to slot 0.
                    [RU] индекс слота; некорректные значения дают слот 0.
     @return [EN] const reference to current[id].axis, current[0].axis or mat3_identity.
                  [RU] const-ссылка на current[id].axis, current[0].axis или mat3_identity.
[RU] GetAxis: возвращает мировую ось слота id; при некорректном id — ось слота 0 или mat3_identity, если список пуст.
====================
*/
	const idMat3 &			GetAxis( int id = 0 ) const;

/*
====================
[EN] SetLinearVelocity: does nothing; static objects have no velocity.
     @param newLinearVelocity [EN] ignored.
                                   [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetLinearVelocity: ничего не делает; у статических объектов нет скорости.
====================
*/
	void					SetLinearVelocity( const idVec3 &newLinearVelocity, int id = 0 );
/*
====================
[EN] SetAngularVelocity: does nothing; static objects have no angular velocity.
     @param newAngularVelocity [EN] ignored.
                                    [RU] игнорируется.
     @param id [EN] ignored.
                    [RU] игнорируется.
[RU] SetAngularVelocity: ничего не делает; у статических объектов нет угловой скорости.
====================
*/
	void					SetAngularVelocity( const idVec3 &newAngularVelocity, int id = 0 );

/*
====================
[EN] GetLinearVelocity: always returns vec3_origin.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetLinearVelocity: всегда возвращает vec3_origin.
====================
*/
	const idVec3 &			GetLinearVelocity( int id = 0 ) const;
/*
====================
[EN] GetAngularVelocity: always returns vec3_origin.
     @param id [EN] ignored.
                    [RU] игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetAngularVelocity: всегда возвращает vec3_origin.
====================
*/
	const idVec3 &			GetAngularVelocity( int id = 0 ) const;

/*
====================
[EN] SetGravity: does nothing; gravity does not act on static objects.
     @param newGravity [EN] ignored.
                            [RU] игнорируется.
[RU] SetGravity: ничего не делает; гравитация не действует на статические объекты.
====================
*/
	void					SetGravity( const idVec3 &newGravity );
/*
====================
[EN] GetGravity: returns (0, 0, -g_gravity), computed once in a static local on the first call (later cvar changes are ignored).
     @return [EN] const reference to the cached gravity vector.
                  [RU] const-ссылка на закэшированный вектор гравитации.
[RU] GetGravity: возвращает (0, 0, -g_gravity), вычисленное один раз в статической локальной переменной при первом вызове (позднейшие изменения cvar не учитываются).
====================
*/
	const idVec3 &			GetGravity( void ) const;
/*
====================
[EN] GetGravityNormal: returns the unit down direction (0, 0, -1).
     @return [EN] const reference to (0,0,-1).
                  [RU] const-ссылка на (0,0,-1).
[RU] GetGravityNormal: возвращает единичное направление вниз (0, 0, -1).
====================
*/
	const idVec3 &			GetGravityNormal( void ) const;

/*
====================
[EN] ClipTranslation: NOT IMPLEMENTED for multi static physics. Zeroes results and prints a gameLocal.Warning to the console; the requested sweep is not performed.
     @param results [EN] output trace, zeroed by this stub.
                         [RU] выходной trace, обнуляется этой заглушкой.
     @param translation [EN] requested movement (unused).
                             [RU] запрошенное перемещение (не используется).
     @param model [EN] optional target model (unused).
                       [RU] необязательная целевая модель (не используется).
[RU] ClipTranslation: НЕ РЕАЛИЗОВАНО для multi-статической физики. Обнуляет results и пишет gameLocal.Warning в консоль; сама трассировка не выполняется.
====================
*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
/*
====================
[EN] ClipRotation: NOT IMPLEMENTED for multi static physics. Zeroes results and prints a gameLocal.Warning to the console.
     @param results [EN] output trace, zeroed by this stub.
                         [RU] выходной trace, обнуляется этой заглушкой.
     @param rotation [EN] requested rotation (unused).
                          [RU] запрошенный поворот (не используется).
     @param model [EN] optional target model (unused).
                       [RU] необязательная целевая модель (не используется).
[RU] ClipRotation: НЕ РЕАЛИЗОВАНО для multi-статической физики. Обнуляет results и пишет gameLocal.Warning в консоль.
====================
*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
/*
====================
[EN] ClipContents: bitwise-ORs the contents overlapped by EVERY non-NULL clip model of this object, tested against model (if non-NULL) or against the whole world.
     @param model [EN] clip model to test against, or NULL for the world.
                       [RU] клип-модель для проверки или NULL для мира.
     @return [EN] combined contents bitmask, 0 when no clip models exist.
                  [RU] объединённая битовая маска содержимого, 0 если клип-моделей нет.
[RU] ClipContents: побитово объединяет содержимое, с которым пересекается КАЖДАЯ не-NULL клип-модель объекта, проверяя по model (если не NULL) или по всему миру.
====================
*/
	int						ClipContents( const idClipModel *model ) const;

/*
====================
[EN] DisableClip: disables every non-NULL clip model (ignored by traces, still linked).
[RU] DisableClip: отключает каждую не-NULL клип-модель (игнорируется трассировками, остаётся привязанной).
====================
*/
	void					DisableClip( void );
/*
====================
[EN] EnableClip: re-enables every non-NULL clip model.
[RU] EnableClip: снова включает каждую не-NULL клип-модель.
====================
*/
	void					EnableClip( void );

/*
====================
[EN] UnlinkClip: unlinks every non-NULL clip model from the clip sector tree.
[RU] UnlinkClip: отвязывает каждую не-NULL клип-модель от дерева секторов.
====================
*/
	void					UnlinkClip( void );
/*
====================
[EN] LinkClip: links every non-NULL clip model into the world at its own pose using its slot index as clip model id.
[RU] LinkClip: привязывает каждую не-NULL клип-модель к миру в её положении, используя индекс слота как id клип-модели.
====================
*/
	void					LinkClip( void );

/*
====================
[EN] EvaluateContacts: always returns false; static physics creates no contacts.
     @return [EN] always false.
                  [RU] всегда false.
[RU] EvaluateContacts: всегда возвращает false; статическая физика не создаёт контактов.
====================
*/
	bool					EvaluateContacts( void );
/*
====================
[EN] GetNumContacts: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetNumContacts: всегда возвращает 0.
====================
*/
	int						GetNumContacts( void ) const;
/*
====================
[EN] GetContact: returns a shared zeroed contactInfo_t; num is ignored.
     @param num [EN] contact index; ignored.
                     [RU] индекс контакта; игнорируется.
     @return [EN] reference to a static zeroed contactInfo_t.
                  [RU] ссылка на статическую обнулённую contactInfo_t.
[RU] GetContact: возвращает общую обнулённую contactInfo_t; num игнорируется.
====================
*/
	const contactInfo_t &	GetContact( int num ) const;
/*
====================
[EN] ClearContacts: does nothing; there are no contacts.
[RU] ClearContacts: ничего не делает; контактов нет.
====================
*/
	void					ClearContacts( void );
/*
====================
[EN] AddContactEntity: does nothing; no contact entity list is kept.
     @param e [EN] entity to subtract from contacts; ignored.
                   [RU] сущность, исключаемая из контактов; игнорируется.
[RU] AddContactEntity: ничего не делает; список контактирующих сущностей не ведётся.
====================
*/
	void					AddContactEntity( idEntity *e );
/*
====================
[EN] RemoveContactEntity: does nothing; no contact entity list is kept.
     @param e [EN] entity to re-include in contacts; ignored.
                   [RU] сущность, возвращаемая в контакты; игнорируется.
[RU] RemoveContactEntity: ничего не делает; список контактирующих сущностей не ведётся.
====================
*/
	void					RemoveContactEntity( idEntity *e );

/*
====================
[EN] HasGroundContacts: always returns false.
     @return [EN] always false.
                  [RU] всегда false.
[RU] HasGroundContacts: всегда возвращает false.
====================
*/
	bool					HasGroundContacts( void ) const;
/*
====================
[EN] IsGroundEntity: always returns false.
     @param entityNum [EN] entity index; ignored.
                           [RU] индекс сущности; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundEntity: всегда возвращает false.
====================
*/
	bool					IsGroundEntity( int entityNum ) const;
/*
====================
[EN] IsGroundClipModel: always returns false.
     @param entityNum [EN] entity index; ignored.
                           [RU] индекс сущности; игнорируется.
     @param id [EN] clip model index; ignored.
                    [RU] индекс клип-модели; игнорируется.
     @return [EN] always false.
                  [RU] всегда false.
[RU] IsGroundClipModel: всегда возвращает false.
====================
*/
	bool					IsGroundClipModel( int entityNum, int id ) const;

/*
====================
[EN] SetPushed: does nothing; a static object cannot be pushed.
     @param deltaTime [EN] time span in milliseconds; ignored.
                           [RU] интервал времени в миллисекундах; игнорируется.
[RU] SetPushed: ничего не делает; статический объект нельзя толкнуть.
====================
*/
	void					SetPushed( int deltaTime );
/*
====================
[EN] GetPushedLinearVelocity: always returns vec3_origin.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedLinearVelocity: всегда возвращает vec3_origin.
====================
*/
	const idVec3 &			GetPushedLinearVelocity( const int id = 0 ) const;
/*
====================
[EN] GetPushedAngularVelocity: always returns vec3_origin.
     @param id [EN] slot index; ignored.
                    [RU] индекс слота; игнорируется.
     @return [EN] const reference to vec3_origin.
                  [RU] const-ссылка на vec3_origin.
[RU] GetPushedAngularVelocity: всегда возвращает vec3_origin.
====================
*/
	const idVec3 &			GetPushedAngularVelocity( const int id = 0 ) const;

/*
====================
[EN] SetMaster: binds the object to master, converting every slot's current world pose into the master's local space (localOrigin always, localAxis only when orientated is true). master == NULL only clears hasMaster. An already bound object ignores new masters.
     @param master [EN] master entity to follow, or NULL to unbind.
                        [RU] сущность-мастер или NULL для отвязки.
     @param orientated [EN] true = also inherit master rotation; false = keep own world orientation.
                            [RU] true — наследовать и поворот мастера; false — сохранять свою мировую ориентацию.
[RU] SetMaster: привязывает объект к master, переводя мировое положение каждого слота в локальное пространство мастера (localOrigin всегда, localAxis только при orientated == true). master == NULL только сбрасывает hasMaster. Уже привязанный объект игнорирует нового мастера.
====================
*/
	void					SetMaster( idEntity *master, const bool orientated = true );

/*
====================
[EN] GetBlockingInfo: always returns NULL.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingInfo: всегда возвращает NULL.
====================
*/
	const trace_t *			GetBlockingInfo( void ) const;
/*
====================
[EN] GetBlockingEntity: always returns NULL.
     @return [EN] always NULL.
                  [RU] всегда NULL.
[RU] GetBlockingEntity: всегда возвращает NULL.
====================
*/
	idEntity *				GetBlockingEntity( void ) const;

/*
====================
[EN] GetLinearEndTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetLinearEndTime: всегда возвращает 0.
====================
*/
	int						GetLinearEndTime( void ) const;
/*
====================
[EN] GetAngularEndTime: always returns 0.
     @return [EN] always 0.
                  [RU] всегда 0.
[RU] GetAngularEndTime: всегда возвращает 0.
====================
*/
	int						GetAngularEndTime( void ) const;

/*
====================
[EN] WriteToSnapshot: writes the number of slots as one byte (truncates above 255, original limitation) and then for each slot the world origin and axis quaternion (full float each), followed by delta-encoded local origin and local axis quaternion.
     @param msg [EN] delta bit message to write into.
                     [RU] дельта-битовое сообщение для записи.
[RU] WriteToSnapshot: пишет число слотов одним байтом (при >255 обрезается, ограничение оригинала), затем для каждого слота мировые origin и кватернион оси (полными float), а после — дельта-кодированные локальные origin и кватернион оси.
====================
*/
	void					WriteToSnapshot( idBitMsgDelta &msg ) const;
/*
====================
[EN] ReadFromSnapshot: reads the slot count (asserts it equals current.Num()) and then each slot's world and local pose, writing them into current. Clip models are not relinked.
     @param msg [EN] delta bit message to read from.
                     [RU] дельта-битовое сообщение для чтения.
[RU] ReadFromSnapshot: читает число слотов (проверяет assert, что оно равно current.Num()), затем мировое и локальное положение каждого слота в current. Клип-модели не перепривязываются.
====================
*/
	void					ReadFromSnapshot( const idBitMsgDelta &msg );

protected:
	// [EN] self: entity that uses this physics object (back-pointer set by SetSelf, not owned). Original comment: "entity using this physics object".
	// [RU] self: сущность, использующая этот физический объект (обратный указатель из SetSelf, не принадлежит объекту). Перевод исходного комментария: «сущность, использующая этот физический объект».
	idEntity *				self;					// entity using this physics object
	// [EN] current: list of poses, one per clip model slot (parallel to clipModels). Original comment: "physics state".
	// [RU] current: список положений, по одному на слот клип-модели (параллельно clipModels). Перевод исходного комментария: «состояние физики».
	idList<staticPState_t>	current;				// physics state
	// [EN] clipModels: list of owned clip model pointers (NULL = empty slot); deleted by RemoveIndex or the destructor. Original comment: "collision model".
	// [RU] clipModels: список указателей на принадлежащие объекту клип-модели (NULL = пустой слот); удаляются в RemoveIndex или деструкторе. Перевод исходного комментария: «модель столкновений».
	idList<idClipModel *>	clipModels;				// collision model

	// master
	// [RU] мастер (привязка к сущности-мастеру)
	// [EN] hasMaster: true when the object follows a master entity.
	// [RU] hasMaster: true, когда объект следует за сущностью-мастером.
	bool					hasMaster;
	// [EN] isOrientated: true when the master's rotation is also applied to all slots.
	// [RU] isOrientated: true, когда поворот мастера применяется и ко всем слотам.
	bool					isOrientated;
};

#endif /* !__PHYSICS_STATICMULTI_H__ */
