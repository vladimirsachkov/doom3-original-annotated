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

#ifndef __PUSH_H__
#define __PUSH_H__

/*
===============================================================================

  Allows physics objects to be pushed geometrically.

===============================================================================
*/

/*
===============================================================================

	[EN] File overview: declares idPush, the helper that "pushes" other entities
	     geometrically. When the pusher moves, idPush clips its move against the
	     world and against pushable entities; movable entities can be moved out
	     of the way (and optionally receive an impulse). Saving and restoring is
	     done through idPhysics::SaveState/RestoreState, so a blocked move can
	     be rolled back exactly.
	[RU] Обзор файла: объявляет idPush — помощник, который «толкает» другие
	     сущности геометрически. Когда толкающий объект движется, idPush
	     проверяет его перемещение против мира и сдвигаемых сущностей; движимые
	     сущности можно сдвинуть с пути (и при необходимости приложить импульс).
	     Сохранение и восстановление идёт через idPhysics::SaveState/RestoreState,
	     поэтому заблокированное движение можно точно откатить.
	     (Исходный комментарий выше: "Allows physics objects to be pushed
	     geometrically" — «позволяет толкать физические объекты геометрически».)

===============================================================================
*/
/*
====================
[EN] Push flags (bit mask `flags` in Clip* calls):
       PUSHFL_ONLYMOVEABLE (1)  - only push movable entities (idMoveable), ignore other dynamic objects;
       PUSHFL_NOGROUNDENTITIES (2) - do not push entities the pusher stands on;
       PUSHFL_CLIP (4)          - also clip the move against all non-movable entities;
       PUSHFL_CRUSH (8)         - kill (crush) entities that block the push;
       PUSHFL_APPLYIMPULSE (16) - apply an impulse to the pushed entities so they keep moving.
[RU] Флаги толкания (битовая маска `flags` в вызовах Clip*):
       PUSHFL_ONLYMOVEABLE (1)  — толкать только движимые сущности (idMoveable), остальные динамические объекты игнорировать;
       PUSHFL_NOGROUNDENTITIES (2) — не толкать сущности, на которых стоит толкающий;
       PUSHFL_CLIP (4)          — также проверять столкновения со всеми неподвижными сущностями;
       PUSHFL_CRUSH (8)         — убивать (раздавливать) сущности, мешающие движению;
       PUSHFL_APPLYIMPULSE (16) — прикладывать импульс к сдвигаемым сущностям, чтобы они продолжили движение.
====================
*/
#define PUSHFL_ONLYMOVEABLE			1		// only push moveable entities
#define PUSHFL_NOGROUNDENTITIES		2		// don't push entities the clip model rests upon
#define PUSHFL_CLIP					4		// also clip against all non-moveable entities
#define PUSHFL_CRUSH				8		// kill blocking entities
#define PUSHFL_APPLYIMPULSE			16		// apply impulse to pushed entities

// [EN] Experimental newer push algorithm (disabled: commented out). When defined, Push.cpp compiles the pushedGroup-based branches instead of the classic Try*PushEntity path.
// [RU] Экспериментальный новый алгоритм толкания (отключён: закомментирован). Если раскомментировать, Push.cpp соберёт ветки на основе pushedGroup вместо классического пути Try*PushEntity.
//#define NEW_PUSH

/*
====================
[EN] idPush: stateful helper used while moving a pusher entity. It keeps `pushed[]` (entities already moved by the current operation and their saved state) and `pushedGroup[]` (working set for the experimental NEW_PUSH path). Typical owners are idPhysics_Actor/idPhysics_Player, which call ClipPush from their movement code; after a blocked move they call RestorePushedEntityPositions to undo everything.
[RU] idPush: вспомогательный объект с состоянием, используемый при перемещении толкающей сущности. Хранит `pushed[]` (сущности, уже сдвинутые текущей операцией, и их сохранённое состояние) и `pushedGroup[]` (рабочий набор экспериментального пути NEW_PUSH). Обычно входит в состав idPhysics_Actor/idPhysics_Player, которые вызывают ClipPush из кода движения; при заблокированном перемещении вызывают RestorePushedEntityPositions, чтобы всё откатить.
====================
*/
class idPush {
public:
					// Try to push other entities by moving the given entity.
					// If results.fraction < 1.0 the move was blocked by results.c.entityNum
					// Returns total mass of all pushed entities.
/*
====================
[EN] Attempts to translate the `pusher` entity to `newOrigin` (by vector `move`), pushing pushable entities that are in the way. `results` is filled like a clip trace (`fraction`, `endpos`, `endAxis`, `c.entityNum`); if `results.fraction < 1.0` the move was blocked by entity `results.c.entityNum`. Moved entities' states are saved so the caller can undo them with RestorePushedEntityPositions().
@param results [EN] output trace: resulting fraction, end position/axis and blocking entity [RU] выходная трасса: итоговая доля пути, конечные позиция/оси и заблокировавшая сущность
@param pusher [EN] entity being moved (the one that pushes) [RU] перемещаемая сущность (тот, кто толкает)
@param flags [EN] bit mask of PUSHFL_* options [RU] битовая маска флагов PUSHFL_*
@param newOrigin [EN] desired origin of the pusher in world units [RU] желаемая точка origin толкающего в мировых юнитах
@param move [EN] translation vector (newOrigin - oldOrigin) in world units [RU] вектор перемещения (newOrigin - oldOrigin) в мировых юнитах
@return [EN] total mass of all entities pushed during the attempt [RU] суммарная масса всех сдвинутых сущностей
====================
*/
	float			ClipTranslationalPush( trace_t &results, idEntity *pusher, const int flags,
											const idVec3 &newOrigin, const idVec3 &move );

/*
====================
[EN] Attempts to rotate the `pusher` entity to `newAxis` by the rotation `rotation`, pushing pushable entities in the way. Works like ClipTranslationalPush but for rotation; `results` receives the clipped trace and blocking entity, and pushed entities' states are saved for rollback.
@param results [EN] output trace with resulting fraction, orientation and blocking entity [RU] выходная трасса: доля поворота, итоговая ориентация и заблокировавшая сущность
@param pusher [EN] entity being rotated [RU] поворачиваемая сущность
@param flags [EN] bit mask of PUSHFL_* options [RU] битовая маска флагов PUSHFL_*
@param newAxis [EN] desired axis matrix of the pusher [RU] желаемая матрица осей толкающего
@param rotation [EN] rotation (axis + angle) to attempt [RU] поворот (ось и угол), который нужно выполнить
@return [EN] total mass of all pushed entities [RU] суммарная масса всех сдвинутых сущностей
====================
*/
	float			ClipRotationalPush( trace_t &results, idEntity *pusher, const int flags,
											const idMat3 &newAxis, const idRotation &rotation );

/*
====================
[EN] Combined push entry point: tries to move `pusher` from `oldOrigin`/`oldAxis` to `newOrigin`/`newAxis`. First performs the translational part, then the rotational part, clipping against the world and pushable entities; on return `newOrigin` and `newAxis` may be adjusted to the actually reachable pose. Returns the total mass of pushed entities and updates `results`.
@param results [EN] output trace (fraction, end position/axis, blocking entity) [RU] выходная трасса (доля пути, конечные позиция/оси, заблокировавшая сущность)
@param pusher [EN] entity that is moving/pushing [RU] движущаяся/толкающая сущность
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param oldOrigin [EN] origin before the move, in world units [RU] origin до перемещения в мировых юнитах
@param oldAxis [EN] axis matrix before the move [RU] матрица осей до перемещения
@param newOrigin [EN] desired origin; updated to the clipped result [RU] желаемый origin; по возвращении — скорректированный по столкновениям
@param newAxis [EN] desired axis; updated to the clipped result [RU] желаемые оси; по возвращении — скорректированные по столкновениям
@return [EN] total mass of pushed entities [RU] суммарная масса сдвинутых сущностей
====================
*/
	float			ClipPush( trace_t &results, idEntity *pusher, const int flags,
											const idVec3 &oldOrigin, const idMat3 &oldAxis,
												idVec3 &newOrigin, idMat3 &newAxis );

// [EN] Starts a new push operation: clears the list of saved/pushed entities (numPushed = 0). Call before moving a pusher.
// [RU] Начинает новую операцию толкания: очищает список сохранённых/сдвинутых сущностей (numPushed = 0). Вызывать перед движением толкающего.
					// initialize saving the positions of entities being pushed
	void			InitSavingPushedEntityPositions( void );
// [EN] Undoes the last push: for every entity in `pushed[]` restores its physics state (idPhysics::RestoreState) and, for actors, its saved delta view angles.
// [RU] Отменяет последнее толкание: для каждой сущности из `pushed[]` восстанавливает физическое состояние (idPhysics::RestoreState) и, для актёров, сохранённые delta view angles.
					// move all pushed entities back to their previous position
	void			RestorePushedEntityPositions( void );
/*
====================
[EN] Returns how many entities were pushed and saved by the current/last operation.
@return [EN] count of pushed entities (0..MAX_GENTITIES)
[RU] Возвращает, сколько сущностей было сдвинуто и сохранено текущей/последней операцией.
@return [RU] количество сдвинутых сущностей (0..MAX_GENTITIES)
====================
*/
					// returns the number of pushed entities
	int				GetNumPushedEntities( void ) const { return numPushed; }
					// get the ith pushed entity
/*
====================
[EN] Returns the i-th entity pushed in the current operation.
@param i [EN] index in the `pushed` array, 0 <= i < GetNumPushedEntities(); checked by assert in debug builds
@return [EN] pointer to the pushed entity
[RU] Возвращает i-ю сущность, сдвинутую в текущей операции.
@param i [RU] индекс в массиве `pushed`, 0 <= i < GetNumPushedEntities(); проверяется assert'ом в отладочной сборке
@return [RU] указатель на сдвинутую сущность
====================
*/
	idEntity *		GetPushedEntity( int i ) const { assert( i >= 0 && i < numPushed ); return pushed[i].ent; }

private:
/*
====================
[EN] pushed_s: one record of a pushed entity. `ent` is the pushed entity; `deltaViewAngles` stores an actor's change of view angles caused by the push so it can be restored/read afterwards.
[RU] pushed_s: одна запись о сдвинутой сущности. `ent` — сдвинутая сущность; `deltaViewAngles` хранит изменение углов обзора актёра, вызванное толканием, чтобы его можно было восстановить/прочитать после.
====================
*/
	struct pushed_s {
		// [EN] pushed entity (moved out of the pusher's way).
		// [RU] сдвинутая сущность (которую убрали с пути толкающего).
		idEntity *	ent;					// pushed entity
		// [EN] actor's accumulated change of view angles (pitch/yaw/roll, degrees) produced by this push; meaningful only for idActor descendants.
		// [RU] накопленное изменение углов обзора актёра (pitch/yaw/roll, градусы), вызванное этим толканием; имеет смысл только для наследников idActor.
		idAngles	deltaViewAngles;		// actor delta view angles
		// [EN] table of all entities pushed in the current operation; MAX_GENTITIES is the engine-wide entity limit.
		// [RU] таблица всех сущностей, сдвинутых в текущей операции; MAX_GENTITIES — общий лимит сущностей движка.
	}				pushed[MAX_GENTITIES];	// pushed entities
	// [EN] number of valid entries in `pushed[]` (0..MAX_GENTITIES); incremented by SaveEntityPosition and reset by InitSavingPushedEntityPositions.
	// [RU] число занятых записей в `pushed[]` (0..MAX_GENTITIES); увеличивается в SaveEntityPosition и сбрасывается в InitSavingPushedEntityPositions.
	int				numPushed;				// number of pushed entities

/*
====================
[EN] pushedGroup_s: entry of the working set used by the experimental NEW_PUSH code (compiled only when NEW_PUSH is defined). `ent` is a candidate entity, `fraction` is how far the pusher can move while pushing it, `groundContact` marks ground support, and `test` marks a tentative entry that still has to be confirmed.
[RU] pushedGroup_s: запись рабочего набора экспериментального кода NEW_PUSH (компилируется только при определённом NEW_PUSH). `ent` — сущность-кандидат, `fraction` — насколько далеко может продвинуться толкающий, толкая её, `groundContact` отмечает опору на землю, а `test` — пробная запись, которую ещё нужно подтвердить.
====================
*/
	struct pushedGroup_s {
		// [EN] candidate entity that may be pushed.
		// [RU] сущность-кандидат, которую можно сдвинуть.
		idEntity *	ent;
		// [EN] allowed fraction of the full move for this candidate (0..1; 1 = full movement).
		// [RU] допустимая доля полного перемещения для этого кандидата (0..1; 1 = движение целиком).
		float		fraction;
		// [EN] true if the pusher stands on / contacts this entity from below (ground support handling).
		// [RU] true, если толкающий стоит на этой сущности / касается её снизу (учёт опоры).
		bool		groundContact;
		// [EN] true while the entry is a tentative (test) candidate that still needs confirmation.
		// [RU] true, пока запись — пробный (тестовый) кандидат, который ещё нужно подтвердить.
		bool		test;
		// [EN] working array of the NEW_PUSH entity group (at most MAX_GENTITIES entries).
		// [RU] рабочий массив группы сущностей для NEW_PUSH (не более MAX_GENTITIES записей).
	}				pushedGroup[MAX_GENTITIES];
	// [EN] number of entries currently stored in `pushedGroup[]`.
	// [RU] число записей, сейчас хранящихся в `pushedGroup[]`.
	int				pushedGroupSize;

private:
/*
====================
[EN] Saves the current physics state of `ent` into `pushed[]` so RestorePushedEntityPositions() can undo the push. For idActor entities also stores the accumulated delta view angles. If the entity is already saved, does nothing; errors if more than MAX_GENTITIES entities are pushed.
@param ent [EN] entity to remember (its physics state is saved via idPhysics::SaveState)
[RU] Сохраняет текущее физическое состояние `ent` в `pushed[]`, чтобы RestorePushedEntityPositions() мог отменить толкание. Для сущностей idActor также запоминает накопленные delta view angles. Если сущность уже сохранена, ничего не делает; при превышении MAX_GENTITIES — ошибка.
@param ent [RU] сущность, которую нужно запомнить (её состояние сохраняется через idPhysics::SaveState)
====================
*/
	void			SaveEntityPosition( idEntity *ent );
/*
====================
[EN] Tries to rotate the entity's bounding box/orientation back to the axis-aligned identity (`mat3_identity`) around `rotationPoint`, making at most 4 clipped rotation attempts. Used to settle a rotated entity; updates the physics origin/axis when only a partial rotation is possible.
@param ent [EN] entity whose physics axis should be reset to identity [RU] сущность, чьи оси физики нужно вернуть к единичным
@param rotationPoint [EN] world-space point of rotation, in world units [RU] точка вращения в мировых координатах, в мировых юнитах
@return [EN] true if the entity is axis-aligned (or already was), false if still rotated after 4 tries [RU] true, если сущность выровнена по осям (или уже была), false — если после 4 попыток осталась повёрнутой
====================
*/
	bool			RotateEntityToAxial( idEntity *ent, idVec3 rotationPoint );
// [EN] The following declarations exist only when NEW_PUSH is defined (experimental push algorithm); by default the #else branch is compiled.
// [RU] Следующие объявления существуют только при определённом NEW_PUSH (экспериментальный алгоритм); по умолчанию компилируется ветка #else.
#ifdef NEW_PUSH
/*
====================
[EN] Checks whether `ent` may be pushed by `pusher` under the given flags: its physics must be pushable, its clip mask must intersect the pusher contents, noclip players are skipped, PUSHFL_ONLYMOVEABLE restricts to idMoveable, and PUSHFL_NOGROUNDENTITIES rejects entities the initial pusher rests on.
@param ent [EN] candidate entity [RU] сущность-кандидат
@param pusher [EN] entity doing the pushing [RU] толкающая сущность
@param initialPusher [EN] originally moving entity (for the ground-contact check) [RU] изначально движущаяся сущность (для проверки опоры)
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@return [EN] true if the entity may be pushed [RU] true, если сущность можно толкать
====================
*/
	bool			CanPushEntity( idEntity *ent, idEntity *pusher, idEntity *initialPusher, const int flags );
/*
====================
[EN] Adds a candidate to `pushedGroup[]` with the allowed movement fraction and ground-contact flag (NEW_PUSH path).
@param ent [EN] entity to add [RU] добавляемая сущность
@param fraction [EN] allowed fraction of the full move (0..1) [RU] допустимая доля полного перемещения (0..1)
@param groundContact [EN] true if the pusher stands on the entity [RU] true, если толкающий стоит на сущности
====================
*/
	void			AddEntityToPushedGroup( idEntity *ent, float fraction, bool groundContact );
/*
====================
[EN] Checks whether the candidate is already fully pushed: returns false if any entry currently in `pushedGroup[]` has fraction < 1.0 or if `ent` is not in the group; returns true if every entry has full fraction and `ent` is found.
@param ent [EN] entity to query [RU] проверяемая сущность
@return [EN] true if the entity is in a fully pushed group [RU] true, если сущность входит в полностью продвинутую группу
====================
*/
	bool			IsFullyPushed( idEntity *ent );
/*
====================
[EN] Clips `ent`'s translation against every clip model of `pusher`; keeps the smallest fraction in `results`.
@param results [EN] output trace with the most restrictive fraction [RU] выходная трасса с самой строгой долей
@param ent [EN] entity being translated [RU] перемещаемая сущность
@param pusher [EN] pusher whose clip models are tested [RU] толкающий, чьи клип-модели проверяются
@param translation [EN] translation vector in world units [RU] вектор перемещения в мировых юнитах
@return [EN] true if the translation is blocked (fraction < 1.0) [RU] true, если перемещение заблокировано (fraction < 1.0)
====================
*/
	bool			ClipTranslationAgainstPusher( trace_t &results, idEntity *ent, idEntity *pusher, const idVec3 &translation );
/*
====================
[EN] Collects entities that could be pushed during a translation: builds expanded bounds for the full move, queries touching entities, removes `pusher`/`initialPusher` and entities rejected by CanPushEntity(), and stores survivors in `entityList[]`. In the original code the `maxEntities` argument is not used: the clip query is called with MAX_GENTITIES.
@param pusher [EN] moving pusher [RU] движущийся толкающий
@param initialPusher [EN] original moving entity [RU] изначально движущаяся сущность
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param translation [EN] planned translation in world units [RU] планируемое перемещение в мировых юнитах
@param entityList [EN] output array receiving pushable entities [RU] выходной массив, получающий сдвигаемые сущности
@param maxEntities [EN] capacity of entityList (documented but unused in the original implementation) [RU] вместимость entityList (в оригинале параметр не используется)
@return [EN] number of entities written to entityList [RU] число сущностей, записанных в entityList
====================
*/
	int				GetPushableEntitiesForTranslation( idEntity *pusher, idEntity *initialPusher, const int flags,
											const idVec3 &translation, idEntity *entityList[], int maxEntities );
/*
====================
[EN] Clips `ent`'s rotation against every clip model of `pusher`; keeps the smallest fraction in `results`.
@param results [EN] output trace with the most restrictive fraction [RU] выходная трасса с самой строгой долей
@param ent [EN] entity being rotated [RU] поворачиваемая сущность
@param pusher [EN] pusher whose clip models are tested [RU] толкающий, чьи клип-модели проверяются
@param rotation [EN] rotation (axis + angle) to test [RU] проверяемый поворот (ось и угол)
@return [EN] true if the rotation is blocked (fraction < 1.0) [RU] true, если поворот заблокирован (fraction < 1.0)
====================
*/
	bool			ClipRotationAgainstPusher( trace_t &results, idEntity *ent, idEntity *pusher, const idRotation &rotation );
/*
====================
[EN] Collects entities that could be pushed during a rotation: builds expanded bounds for the full rotation, queries touching entities, removes `pusher`/`initialPusher` and entities rejected by CanPushEntity(), and stores survivors in `entityList[]`. In the original code the `maxEntities` argument is not used: the clip query is called with MAX_GENTITIES.
@param pusher [EN] rotating pusher [RU] поворачивающийся толкающий
@param initialPusher [EN] original moving entity [RU] изначально движущаяся сущность
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param rotation [EN] planned rotation (axis + angle) [RU] планируемый поворот (ось и угол)
@param entityList [EN] output array receiving pushable entities [RU] выходной массив, получающий сдвигаемые сущности
@param maxEntities [EN] capacity of entityList (documented but unused in the original implementation) [RU] вместимость entityList (в оригинале параметр не используется)
@return [EN] number of entities written to entityList [RU] число сущностей, записанных в entityList
====================
*/
	int				GetPushableEntitiesForRotation( idEntity *pusher, idEntity *initialPusher, const int flags,
											const idRotation &rotation, idEntity *entityList[], int maxEntities );
#else
// [EN] Classic push path (used by default since NEW_PUSH is not defined): helper clipping and try-push methods implemented in Push.cpp.
// [RU] Классический путь толкания (используется по умолчанию, так как NEW_PUSH не определён): вспомогательные методы проверки и попытки толкания реализованы в Push.cpp.
/*
====================
[EN] Clips a rotation of the entity `ent` (using `clipModel` as the collision filter: NULL = test against the whole world, non-NULL = test only against this specific clip model) while temporarily disabling `skip`, so the pusher entity does not collide with itself. Fills `trace` with the resulting fraction, end position and blocking contact.
@param trace [EN] output trace [RU] выходная трасса
@param ent [EN] entity that owns the physics and the tested clip model [RU] сущность-владелец физики и проверяемой клип-модели
@param clipModel [EN] if non-NULL, clip only against this specific collision model; if NULL, clip against the whole world (the entity itself is skipped) [RU] если не NULL — проверять столкновения только с этой конкретной клип-моделью; если NULL — со всем миром (сама сущность пропускается)
@param skip [EN] clip model temporarily disabled during the test (usually the pusher's own model), may be NULL [RU] клип-модель, временно отключаемая на время проверки (обычно модель толкающего), может быть NULL
@param rotation [EN] rotation to apply, axis + angle in degrees [RU] применяемый поворот: ось и угол в градусах
====================
*/
	void			ClipEntityRotation( trace_t &trace, const idEntity *ent, const idClipModel *clipModel,
										idClipModel *skip, const idRotation &rotation );
/*
====================
[EN] Clips a translation of the entity `ent` (using `clipModel` as the collision filter: NULL = test against the whole world, non-NULL = test only against this specific clip model) while temporarily disabling `skip`, so the pusher entity does not collide with itself. Fills `trace` with the resulting fraction, end position and blocking contact.
@param trace [EN] output trace [RU] выходная трасса
@param ent [EN] entity that owns the physics and the tested clip model [RU] сущность-владелец физики и проверяемой клип-модели
@param clipModel [EN] if non-NULL, clip only against this specific collision model; if NULL, clip against the whole world (the entity itself is skipped) [RU] если не NULL — проверять столкновения только с этой конкретной клип-моделью; если NULL — со всем миром (сама сущность пропускается)
@param skip [EN] clip model temporarily disabled during the test (usually the pusher's own model), may be NULL [RU] клип-модель, временно отключаемая на время проверки (обычно модель толкающего), может быть NULL
@param translation [EN] translation vector in world units [RU] вектор перемещения в мировых юнитах
====================
*/
	void			ClipEntityTranslation( trace_t &trace, const idEntity *ent, const idClipModel *clipModel,
										idClipModel *skip, const idVec3 &translation );
/*
====================
[EN] Tries to push the entity `check` (with its `clipModel`) to `newOrigin` by `move`, updating `results`. Used by the classic translational push, which may recursively push other entities.
@param results [EN] output/in-out trace for this entity [RU] выходная/промежуточная трасса для этой сущности
@param check [EN] candidate entity to push [RU] сущность-кандидат для толкания
@param clipModel [EN] collision model used for the push test [RU] клип-модель для проверки толкания
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param newOrigin [EN] desired origin of `check` in world units [RU] желаемый origin сущности `check` в мировых юнитах
@param move [EN] full translation vector being applied [RU] полный применяемый вектор перемещения
@return [EN] PUSH_OK if the move succeeds, PUSH_BLOCKED if blocked, PUSH_NO if the entity is not pushable (constants from Push.cpp) [RU] PUSH_OK при успехе, PUSH_BLOCKED при блокировке, PUSH_NO если сущность нельзя толкать (константы из Push.cpp)
====================
*/
	int				TryTranslatePushEntity( trace_t &results, idEntity *check, idClipModel *clipModel, const int flags,
												const idVec3 &newOrigin, const idVec3 &move );
/*
====================
[EN] Tries to rotate the entity `check` (with its `clipModel`) to `newAxis` by `rotation`, updating `results`. Used by the classic rotational push.
@param results [EN] output/in-out trace for this entity [RU] выходная/промежуточная трасса для этой сущности
@param check [EN] candidate entity to rotate [RU] сущность-кандидат для поворота
@param clipModel [EN] collision model used for the push test [RU] клип-модель для проверки толкания
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param newAxis [EN] desired axis matrix of `check` [RU] желаемая матрица осей сущности `check`
@param rotation [EN] full rotation (axis + angle) being applied [RU] полный применяемый поворот (ось и угол)
@return [EN] PUSH_OK if the move succeeds, PUSH_BLOCKED if blocked, PUSH_NO if the entity is not pushable (constants from Push.cpp) [RU] PUSH_OK при успехе, PUSH_BLOCKED при блокировке, PUSH_NO если сущность нельзя толкать (константы из Push.cpp)
====================
*/
	int				TryRotatePushEntity( trace_t &results, idEntity *check, idClipModel *clipModel, const int flags,
												const idMat3 &newAxis, const idRotation &rotation );
/*
====================
[EN] Removes from `entityList[]` (in place) entities that cannot or should not be pushed: non-pushable physics, clip mask not matching the pusher contents, noclip players, and flag restrictions such as PUSHFL_ONLYMOVEABLE / PUSHFL_NOGROUNDENTITIES.
@param entityList [EN] array of candidate entities; compacted in place [RU] массив сущностей-кандидатов; уплотняется на месте
@param numEntities [EN] number of valid entries in entityList on input [RU] число действительных элементов entityList на входе
@param flags [EN] PUSHFL_* bit mask [RU] битовая маска PUSHFL_*
@param pusher [EN] entity doing the pushing [RU] толкающая сущность
@return [EN] number of entities kept in entityList [RU] число сущностей, оставленных в entityList
====================
*/
	int				DiscardEntities( idEntity *entityList[], int numEntities, int flags, idEntity *pusher );
#endif
};

#endif /* !__PUSH_H__ */