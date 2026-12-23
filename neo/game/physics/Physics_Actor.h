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

	[EN] File overview: declares idPhysics_Actor, the simplified physics base
	class used by walking actors (the player in Physics_Player and monsters/AI in
	Physics_Monster). It wraps exactly one collision model ("clip model") that is
	kept upright and aligned with the gravity direction, plus a small amount of
	state: mass, optional master (parent object the actor rides on) and the
	ground entity from the last move. Collision queries are delegated to the
	world collision system (gameLocal.clip).

	[RU] Обзор файла: объявляет idPhysics_Actor — упрощённый физический базовый
	класс для «ходячих» актёров (игрока в Physics_Player и монстров/AI в
	Physics_Monster). Он содержит ровно одну модель столкновений («clip model»),
	которая держится вертикально и выравнивается по направлению гравитации, плюс
	немного состояния: масса, необязательный мастер (объект, на котором актёр
	едет) и сущность под ногами после последнего шага. Запросы столкновений
	делегируются мировой системе коллизий (gameLocal.clip).

===============================================================================
*/
#ifndef __PHYSICS_ACTOR_H__
#define __PHYSICS_ACTOR_H__

/*
===================================================================================

	Actor physics base class

	An actor typically uses one collision model which is aligned with the gravity
	direction. The collision model is usually a simple box with the origin at the
	bottom center.

===================================================================================
*/

/*
===================================================================================

	[EN] idPhysics_Actor: base class for character-like physics objects. An
	actor typically uses one collision model aligned with the gravity direction;
	the model is usually a simple box with the origin at the bottom center.
	Because the box is re-oriented along gravity, the actor stays upright even
	if the gravity direction changes. It is embedded as a member in idPlayer
	(via idPhysics_Player) and in idAI (via idPhysics_Monster); the owning entity
	sets "self" and supplies its clip model via SetClipModel().

	[RU] Перевод комментария выше: «Базовый класс физики актёра. Актёр
	обычно использует одну модель столкновений, выровненную по направлению
	гравитации; модель — обычно простой бокс с началом координат в центре нижней
	грани.»
	[RU] idPhysics_Actor: базовый класс для физики персонажей. Актёр обычно
	использует одну модель столкновений (clip model), выровненную по направлению
	гравитации; это обычно простой бокс с началом координат в центре нижней
	грани. Поскольку бокс переориентируется по гравитации, актёр остаётся
	вертикальным даже при смене направления гравитации. Класс встроен как поле в
	idPlayer (через idPhysics_Player) и в idAI (через idPhysics_Monster);
	владеющая сущность задаёт указатель "self" и передаёт модель столкновений
	через SetClipModel().

===================================================================================
*/
class idPhysics_Actor : public idPhysics_Base {

public:
	// [EN] Registers the class with the Doom 3 class/reflection system (macro body unchanged).
	// [RU] Регистрирует класс в системе классов/рефлексии Doom 3 (тело макроса не изменено).
	CLASS_PROTOTYPE( idPhysics_Actor );

	/*
	====================
	[EN] idPhysics_Actor: constructor. Initializes the clip model pointer to
	     NULL, builds a gravity-aligned clip axis, sets the default mass to 100
	     and clears all master/ground state.
	[RU] idPhysics_Actor: конструктор. Обнуляет указатель clipModel, строит
	     выровненную по гравитации ось, задаёт массу по умолчанию 100 и очищает
	     всё состояние мастера и земли.
	====================
	*/
							idPhysics_Actor( void );
	/*
	====================
	[EN] ~idPhysics_Actor: virtual destructor (implicitly virtual through
	     idPhysics). Deletes the owned clip model if one was set.
	[RU] ~idPhysics_Actor: виртуальный деструктор (виртуален через idPhysics).
	     Удаляет принадлежащую объекту clip model, если она была задана.
	====================
	*/
							~idPhysics_Actor( void );

	/*
	====================
	[EN] Save: writes this physics object's persistent state (clip model, clip
	     axis, mass, master binding and ground entity) into a savegame file.
	[RU] Save: записывает долговременное состояние физики (clip model, ось,
	     массу, привязку к мастеру и сущность под ногами) в файл сохранения.
	@param savefile [EN] Savegame writer owned by the engine.
	                [RU] Объект записи сохранения, принадлежит движку.
	====================
	*/
	void					Save( idSaveGame *savefile ) const;
	/*
	====================
	[EN] Restore: reads everything written by Save() back from a savegame.
	[RU] Restore: читает из сохранения всё, что было записано Save().
	@param savefile [EN] Savegame reader owned by the engine.
	                [RU] Объект чтения сохранения, принадлежит движку.
	====================
	*/
	void					Restore( idRestoreGame *savefile );

							// get delta yaw of master
	/*
	====================
	[EN] GetMasterDeltaYaw: returns how much the master's yaw (heading angle)
	     changed during the last physics evaluation, in degrees. Used by bound
	     actors to turn together with the master (e.g. an animated platform).
	[RU] GetMasterDeltaYaw: возвращает, на сколько изменился угол рыскания
	     (yaw) мастера за последний пересчёт физики, в градусах. Нужен
	     привязанным актёрам, чтобы поворачиваться вместе с мастером (например,
	     платформой).
	@return [EN] Yaw delta in degrees. [RU] Разница yaw в градусах.
	====================
	*/
	float					GetMasterDeltaYaw( void ) const;
							// returns the ground entity
	/*
	====================
	[EN] GetGroundEntity: returns the entity detected under the feet during the
	     last ground check, or NULL if there is none / it was removed. Uses
	     idEntityPtr, a "safe" entity pointer that becomes NULL after the target
	     is deleted instead of dangling.
	[RU] GetGroundEntity: возвращает сущность, обнаруженную под ногами при
	     последней проверке земли, или NULL, если её нет / она была удалена.
	     Использует idEntityPtr — «безопасный» указатель на сущность, который
	     после удаления цели становится NULL, а не висячим.
	@return [EN] Pointer to the ground entity or NULL.
	        [RU] Указатель на сущность под ногами или NULL.
	====================
	*/
	idEntity *				GetGroundEntity( void ) const;
							// align the clip model with the gravity direction
	/*
	====================
	[EN] SetClipModelAxis: rebuilds clipModelAxis so that its local Z axis
	     points opposite to gravity (up) and X/Y span the horizontal plane; then
	     relinks the clip model (if present) with that axis. Called from the
	     constructor and whenever gravity changes.
	[RU] SetClipModelAxis: перестраивает clipModelAxis так, чтобы локальная ось Z
	     смотрела против гравитации (вверх), а X/Y лежали в горизонтальной
	     плоскости; затем перепривязывает clip model (если есть) с этой осью.
	     Вызывается из конструктора и при каждом изменении гравитации.
	====================
	*/
	void					SetClipModelAxis( void );

	// [EN] The methods below override the generic idPhysics interface; for an
	//      actor most calls simply forward to its single clip model.
	// [RU] Методы ниже переопределяют общий интерфейс idPhysics; у актёра
	//      большинство вызовов просто перенаправляются единственной clip model.
public:	// common physics interface
	/*
	====================
	[EN] SetClipModel: replaces the actor's single collision model. The model
	     must be a "trace model" (convex shape used for movement sweeps). The
	     old model is deleted when freeOld is true and it is different from the
	     new one; with freeOld false the old pointer is simply forgotten (not
	     deleted). The new model becomes owned by this object and is immediately
	     linked into the collision world at its own origin with clipModelAxis
	     (gravity-aligned). Density is only asserted > 0 and otherwise unused:
	     actor mass is set separately through SetMass().
	[RU] SetClipModel: заменяет единственную модель столкновений актёра. Модель
	     должна быть «trace model» (выпуклая форма для заметающих трассировок).
	     Старая модель удаляется, если freeOld == true и она отличается от новой;
	     при freeOld == false старый указатель просто забывается (не удаляется).
	     Новая модель переходит во владение объекта и сразу привязывается к миру
	     коллизий в своей позиции с осью clipModelAxis (выровненной по
	     гравитации). Плотность только проверяется assert'ом > 0 и иначе не
	     используется: масса актёра задаётся отдельно через SetMass().
	@param model [EN] Clip model to store and link; ownership passes to this object.
	             [RU] Clip model для хранения и привязки; владение переходит объекту.
	@param density [EN] Must be > 0; asserted only, not stored.
	               [RU] Должна быть > 0; только проверяется assert'ом, не хранится.
	@param id [EN] Clip model slot index; actors only have slot 0, ignored.
	          [RU] Номер слота clip model; у актёра только слот 0, игнорируется.
	@param freeOld [EN] If true, delete the previously stored clip model.
	               [RU] Если true, удалить предыдущую сохранённую clip model.
	====================
	*/
	void					SetClipModel( idClipModel *model, float density, int id = 0, bool freeOld = true );
	/*
	====================
	[EN] GetClipModel: returns the actor's clip model (always the same single
	     pointer; the id argument is ignored). May return NULL before the first
	     SetClipModel call.
	[RU] GetClipModel: возвращает clip model актёра (всегда один и тот же
	     указатель; аргумент id игнорируется). До первого SetClipModel может
	     вернуть NULL.
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Pointer to the clip model. [RU] Указатель на clip model.
	====================
	*/
	idClipModel *			GetClipModel( int id = 0 ) const;
	/*
	====================
	[EN] GetNumClipModels: always returns 1, even if clipModel is still NULL
	     (original behavior).
	[RU] GetNumClipModels: всегда возвращает 1, даже если clipModel ещё NULL
	     (так в оригинале).
	@return [EN] Always 1. [RU] Всегда 1.
	====================
	*/
	int						GetNumClipModels( void ) const;

	/*
	====================
	[EN] SetMass: sets the actor's mass (arbitrary game units, not kilograms)
	     and caches invMass = 1 / mass for impulse math. Must be > 0.
	[RU] SetMass: задаёт массу актёра (условные игровые единицы, не килограммы)
	     и кэширует invMass = 1 / mass для расчёта импульсов. Должна быть > 0.
	@param mass [EN] New mass value, > 0. [RU] Новое значение массы, > 0.
	@param id [EN] Ignored slot index (kept for interface compatibility).
	          [RU] Игнорируемый номер слота (для совместимости с интерфейсом).
	====================
	*/
	void					SetMass( float mass, int id = -1 );
	/*
	====================
	[EN] GetMass: returns the mass in game units as set by SetMass().
	[RU] GetMass: возвращает массу в игровых единицах, заданную через SetMass().
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Current mass. [RU] Текущая масса.
	====================
	*/
	float					GetMass( int id = -1 ) const;

	/*
	====================
	[EN] SetContents: sets the "contents" bitmask of the clip model, i.e. what
	     kind of object this actor is for other collision queries
	     (CONTENTS_SOLID, CONTENTS_BODY, CONTENTS_CORPSE, ...; see
	     cm_types.h). Original behavior: dereferences clipModel without a NULL
	     check.
	[RU] SetContents: задаёт битовую маску «содержимого» (contents) clip model —
	     кем является актёр для чужих запросов столкновений (CONTENTS_SOLID,
	     CONTENTS_BODY, CONTENTS_CORPSE, ...; см. cm_types.h). В оригинале:
	     разыменовывает clipModel без проверки на NULL.
	@param contents [EN] New contents bitmask. [RU] Новая битовая маска содержимого.
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	====================
	*/
	void					SetContents( int contents, int id = -1 );
	/*
	====================
	[EN] GetContents: returns the collision contents bitmask of the clip model.
	[RU] GetContents: возвращает битовую маску содержимого clip model.
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Current contents bitmask. [RU] Текущая маска содержимого.
	====================
	*/
	int						GetContents( int id = -1 ) const;

	/*
	====================
	[EN] GetBounds: returns the clip model's bounds in its own local space
	     (axis-aligned box, world units).
	[RU] GetBounds: возвращает границы clip model в её локальном пространстве
	     (axis-aligned box, мировые юниты).
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Reference to local bounds. [RU] Ссылка на локальные границы.
	====================
	*/
	const idBounds &		GetBounds( int id = -1 ) const;
	/*
	====================
	[EN] GetAbsBounds: returns the clip model's bounds in world space (the
	     local box transformed by position and axis).
	[RU] GetAbsBounds: возвращает границы clip model в мировых координатах
	     (локальный бокс, преобразованный позицией и осью).
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Reference to world-space bounds. [RU] Ссылка на мировые границы.
	====================
	*/
	const idBounds &		GetAbsBounds( int id = -1 ) const;

	/*
	====================
	[EN] IsPushable: an actor is pushable only when it is not bound to a master
	     (bound objects follow their master and ignore being pushed).
	[RU] IsPushable: актёр «толкаем» только когда он не привязан к мастеру
	     (привязанные объекты следуют за мастером и не принимают толчки).
	@return [EN] True if masterEntity == NULL. [RU] True, если masterEntity == NULL.
	====================
	*/
	bool					IsPushable( void ) const;

	/*
	====================
	[EN] GetOrigin: returns the world-space origin of the clip model (for an
	     actor usually the bottom center of its box).
	[RU] GetOrigin: возвращает начало координат clip model в мире (у актёра
	     обычно центр нижней грани бокса).
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Const reference to the origin vector. [RU] Const-ссылка на вектор позиции.
	====================
	*/
	const idVec3 &			GetOrigin( int id = 0 ) const;
	/*
	====================
	[EN] GetAxis: returns the clip model's current orientation matrix (3x3).
	[RU] GetAxis: возвращает текущую матрицу ориентации clip model (3x3).
	@param id [EN] Ignored slot index. [RU] Игнорируемый номер слота.
	@return [EN] Const reference to the axis matrix. [RU] Const-ссылка на матрицу ориентации.
	====================
	*/
	const idMat3 &			GetAxis( int id = 0 ) const;

	/*
	====================
	[EN] SetGravity: overrides idPhysics_Base::SetGravity. If the gravity vector
	     actually changes, it stores the new vector in the base class (which
	     derives gravityNormal) and re-aligns the clip model axis to the new
	     "down" direction.
	[RU] SetGravity: переопределяет idPhysics_Base::SetGravity. Если вектор
	     гравитации действительно изменился, сохраняет его в базовом классе
	     (там вычисляется gravityNormal) и заново выравнивает ось clip model по
	     новой «вертикали».
	@param newGravity [EN] Gravity acceleration vector; direction is down, length
	                   is acceleration in units/s^2.
	                   [RU] Вектор ускорения свободного падения; направление —
	                   вниз, длина — ускорение в юнитах/с^2.
	====================
	*/
	void					SetGravity( const idVec3 &newGravity );
	/*
	====================
	[EN] GetGravityAxis: returns clipModelAxis — the gravity-aligned basis
	     (local Z = up = -gravityNormal), not the raw gravity vector. AI code
	     uses it to interpret movement directions relative to gravity.
	[RU] GetGravityAxis: возвращает clipModelAxis — базис, выровненный по
	     гравитации (локальная Z = вверх = -gravityNormal), а не сам вектор
	     гравитации. Код AI использует его для направлений движения относительно
	     гравитации.
	@return [EN] Const reference to the gravity-aligned axis.
	        [RU] Const-ссылка на ось, выровненную по гравитации.
	====================
	*/
	const idMat3 &			GetGravityAxis( void ) const;

	/*
	====================
	[EN] ClipTranslation: sweeps (traces) the actor's clip model along
	     "translation" and writes the hit into "results". A trace_t is the
	     result of a collision sweep: fraction (0 = blocked immediately,
	     1 = full distance travelled), endpos, hit normal, hit entity and
	     surface id. If "model" is given, only that clip model is tested
	     (TranslationModel); otherwise the whole world and all entities are
	     tested (Translation) with self excluded. The inherited clipMask says
	     which contents the sweep collides with.
	[RU] ClipTranslation: «протягивает» (трассирует) clip model актёра вдоль
	     вектора translation и записывает результат в results. trace_t — результат
	     трассировки: fraction (0 = упёрлись сразу, 1 = прошли всю дистанцию),
	     endpos, нормаль в точке удара, сущность и id поверхности. Если передан
	     model, проверяется только эта clip model (TranslationModel); иначе —
	     весь мир и все сущности (Translation) без учёта self. Унаследованная
	     clipMask задаёт, с каким содержимым сталкивается трассировка.
	@param results [EN] Output trace result. [RU] Выходной результат трассировки.
	@param translation [EN] Desired displacement vector in world units.
	                   [RU] Желаемое перемещение в мировых юнитах.
	@param model [EN] Optional other clip model, or NULL for the whole world.
	             [RU] Необязательная чужая clip model или NULL для всего мира.
	====================
	*/
	void					ClipTranslation( trace_t &results, const idVec3 &translation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipRotation: same as ClipTranslation, but rotates the clip model by
	     "rotation" and traces the swept rotation against the world or "model".
	[RU] ClipRotation: то же, что ClipTranslation, но вращает clip model на
	     rotation и трассирует заметаемый при повороте объём против мира или
	     model.
	@param results [EN] Output trace result. [RU] Выходной результат трассировки.
	@param rotation [EN] Rotation to test (axis, angle, origin). [RU] Проверяемый поворот (ось, угол, центр).
	@param model [EN] Optional other clip model, or NULL for the world. [RU] Необязательная чужая clip model или NULL для мира.
	====================
	*/
	void					ClipRotation( trace_t &results, const idRotation &rotation, const idClipModel *model ) const;
	/*
	====================
	[EN] ClipContents: returns the contents bitmask of everything the actor's
	     clip model currently overlaps (0 if nothing). With "model" it checks
	     overlap against that one clip model (ContentsModel, mask -1 = all
	     contents); with NULL it checks the world (Contents, no entity).
	[RU] ClipContents: возвращает битовую маску содержимого всего, с чем сейчас
	     пересекается clip model актёра (0 — ни с чем). С model проверяется
	     пересечение с этой одной моделью (ContentsModel, маска -1 = всё
	     содержимое); с NULL — с миром (Contents, без сущности).
	@param model [EN] Optional other clip model, or NULL for the world. [RU] Необязательная чужая clip model или NULL для мира.
	@return [EN] Bitmask of overlapped contents, 0 if none. [RU] Битовая маска пересечённого содержимого, 0 если нет.
	====================
	*/
	int						ClipContents( const idClipModel *model ) const;

	/*
	====================
	[EN] DisableClip: calls clipModel->Disable() — the clip model stops
	     participating in collision detection (it is unlinked from the world
	     but not deleted).
	[RU] DisableClip: вызывает clipModel->Disable() — clip model перестаёт
	     участвовать в проверке столкновений (отвязывается от мира, но не
	     удаляется).
	====================
	*/
	void					DisableClip( void );
	/*
	====================
	[EN] EnableClip: calls clipModel->Enable() — re-enables collision for the
	     clip model after DisableClip().
	[RU] EnableClip: вызывает clipModel->Enable() — снова включает столкновения
	     для clip model после DisableClip().
	====================
	*/
	void					EnableClip( void );

	/*
	====================
	[EN] UnlinkClip: removes the clip model from the collision world's spatial
	     structure (no collisions are reported while unlinked).
	[RU] UnlinkClip: убирает clip model из пространственной структуры мира
	     коллизий (пока отвязана, столкновения не обнаруживаются).
	====================
	*/
	void					UnlinkClip( void );
	/*
	====================
	[EN] LinkClip: inserts the clip model back into the collision world at its
	     current origin and its own current axis. Note: unlike SetClipModel()
	     and SetClipModelAxis(), this uses clipModel->GetAxis(), not the
	     gravity-aligned clipModelAxis (original behavior).
	[RU] LinkClip: возвращает clip model в мир коллизий в её текущей позиции и
	     с её собственной текущей осью. Примечание: в отличие от SetClipModel()
	     и SetClipModelAxis(), используется clipModel->GetAxis(), а не
	     выровненная по гравитации clipModelAxis (так в оригинале).
	====================
	*/
	void					LinkClip( void );

	/*
	====================
	[EN] EvaluateContacts: rebuilds the list of ground contacts for the clip
	     model, registers the touching contact entities and returns true if
	     there is at least one contact.
	[RU] EvaluateContacts: заново строит список контактов с землёй для clip
	     model, регистрирует касающиеся сущности-контакты и возвращает true,
	     если контакт есть хотя бы один.
	@return [EN] True if any ground contact exists. [RU] True, если есть хотя бы один контакт с землёй.
	====================
	*/
	bool					EvaluateContacts( void );

protected:
	// [EN] clipModel: the single collision model used for all traces; original
	//      comment: "clip model used for collision detection". Owned by this
	//      object (deleted in the destructor and by SetClipModel when freeOld
	//      is true). Usually a box whose origin is at the bottom center.
	// [RU] clipModel: единственная модель столкновений для всех трассировок;
	//      оригинальный комментарий: «модель столкновений для обнаружения
	//      коллизий». Принадлежит этому объекту (удаляется в деструкторе и в
	//      SetClipModel при freeOld == true). Обычно бокс с началом в центре
	//      нижней грани.
	idClipModel *			clipModel;			// clip model used for collision detection
	// [EN] clipModelAxis: 3x3 basis built by SetClipModelAxis(); original
	//      comment: "axis of clip model aligned with gravity direction".
	//      Column 2 is "up" (-gravityNormal); columns 0/1 lie in the horizontal
	//      plane. Keeps the actor upright for any gravity direction and is what
	//      GetGravityAxis() returns.
	// [RU] clipModelAxis: базис 3x3, строящийся в SetClipModelAxis();
	//      оригинальный комментарий: «ось clip model, выровненная по
	//      направлению гравитации». Столбец 2 — «вверх» (-gravityNormal);
	//      столбцы 0/1 лежат в горизонтальной плоскости. Держит актёра
	//      вертикально при любом направлении гравитации; именно его возвращает
	//      GetGravityAxis().
	idMat3					clipModelAxis;		// axis of clip model aligned with gravity direction

	// derived properties
	// [EN] mass: mass in arbitrary game units (default 100), used to scale
	//      impulses. invMass: cached 1 / mass; zero is never allowed
	//      (SetMass asserts mass > 0).
	// [RU] mass: масса в условных игровых единицах (по умолчанию 100), масштаб
	//      импульсов. invMass: кэш 1 / mass; ноль не допускается
	//      (SetMass требует массу > 0).
	float					mass;
	// [EN] invMass: inverse of mass (1 / mass), multiplied by an impulse to get
	//      the velocity change.
	// [RU] invMass: обратная масса (1 / mass), умножается на импульс для
	//      получения изменения скорости.
	float					invMass;

	// master
	// [EN] Master binding: when masterEntity != NULL the actor follows another
	//      entity (a moving platform, an attachment parent, etc.).
	//      masterEntity: the master entity or NULL.
	//      masterYaw: master's yaw (heading) angle in degrees at the last evaluate.
	//      masterDeltaYaw: change of master yaw during the last evaluate, degrees.
	// [RU] Привязка к мастеру: когда masterEntity != NULL, актёр следует за
	//      другой сущностью (движущаяся платформа, родитель для прикрепления
	//      и т.п.).
	//      masterEntity: сущность-мастер или NULL.
	//      masterYaw: угол рыскания (yaw) мастера в градусах на последнем пересчёте.
	//      masterDeltaYaw: изменение yaw мастера за последний пересчёт, градусы.
	idEntity *				masterEntity;
	// [EN] masterYaw: master's yaw angle in degrees from the last evaluate; used
	//      as the previous value to compute masterDeltaYaw on the next evaluate.
	//      Original: filled only by the monster physics (Physics_Monster.cpp).
	// [RU] masterYaw: угол рыскания мастера в градусах с последнего пересчёта;
	//      используется как предыдущее значение для вычисления masterDeltaYaw на
	//      следующем пересчёте. В оригинале заполняется только физикой монстра
	//      (Physics_Monster.cpp).
	float					masterYaw;
	// [EN] masterDeltaYaw: change of the master's yaw during the last evaluate,
	//      in degrees; returned by GetMasterDeltaYaw().
	// [RU] masterDeltaYaw: изменение yaw мастера за последний пересчёт, в
	//      градусах; возвращается GetMasterDeltaYaw().
	float					masterDeltaYaw;

	// results of last evaluate
	// [EN] groundEntityPtr: results of the last evaluate — safe pointer
	//      (idEntityPtr tracks the entity's spawn id) to the entity touching the
	//      actor's feet, filled by CheckGround() in derived classes. Becomes
	//      NULL if that entity is deleted.
	// [RU] groundEntityPtr: результат последнего пересчёта — безопасный указатель
	//      (idEntityPtr хранит spawn id сущности) на сущность под ногами актёра;
	//      заполняется CheckGround() в производных классах. Становится NULL,
	//      если сущность удалена.
	idEntityPtr<idEntity>	groundEntityPtr;
};

#endif /* !__PHYSICS_ACTOR_H__ */
