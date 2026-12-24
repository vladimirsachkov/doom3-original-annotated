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

  MODEL TESTING

Model viewing can begin with either "testmodel <modelname>"

The names must be the full pathname after the basedir, like
"models/weapons/v_launch/tris.md3" or "players/male/tris.md3"

Extension will default to ".ase" if not specified.

Testmodel will create a fake entity 100 units in front of the current view
position, directly facing the viewer.  It will remain immobile, so you can
move around it to view it from different angles.

  g_testModelRotate
  g_testModelAnimate
  g_testModelBlend

=============================================================================
*/

/*
=============================================================================
[EN] File overview (Anim_Testmodel.cpp): implementation of idTestModel, the
     developer-only preview entity used to inspect models, animations, skins,
     shader parameters and particle effects directly in game. It is spawned by
     the testmodel console command, attached head entity/animations can be
     copied from the body, and its Think method drives animation modes,
     rotation and preview physics. It only affects this preview entity (and
     the optional head it spawns), not the normal game world/monsters/player.
[RU] Обзор файла (Anim_Testmodel.cpp): реализация idTestModel — отладочной
     сущности предпросмотра для просмотра моделей, анимаций, скинов, шейдерных
     параметров и частиц прямо в игре. Создаётся консольной командой testmodel;
     при наличии головы прикрепляет отдельную сущность/анимации и копирует
     выбранные суставы тела, а Think управляет режимами анимации, вращением и
     физикой предпросмотра. Влияет только на эту сущность (и её голову), но не
     на обычный игровой мир, монстров или игрока.

[EN] Translation of the original "MODEL TESTING" comment above: model viewing
     starts with "testmodel <modelname>"; the name is a full path after the
     base dir, e.g. "models/weapons/v_launch/tris.md3" or
     "players/male/tris.md3"; the extension defaults to ".ase". A test model
     is placed 100 units in front of the current view position facing the
     viewer and remains immobile there so you can walk around it. Related
     cvars: g_testModelRotate, g_testModelAnimate, g_testModelBlend.
[RU] Перевод оригинального комментария «MODEL TESTING» выше: просмотр модели
     начинается с "testmodel <имя модели>"; имя задаётся полным путём после
     базовой папки, например "models/weapons/v_launch/tris.md3" или
     "players/male/tris.md3"; расширение по умолчанию — ".ase". Тестовая
     модель ставится в 100 юнитах перед текущей позицией взгляда лицом к
     зрителю и остаётся неподвижной там, чтобы её можно было обойти и осмотреть
     с разных сторон. Связанные cvar: g_testModelRotate, g_testModelAnimate,
     g_testModelBlend.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, idlib helpers). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, помощники idlib).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, class declaration macros, physics/animation/player/model APIs used by the test-model preview. / [RU] Главный заголовок игры: gameLocal, макросы регистрации классов, API физики/анимации/игрока/моделей для предпросмотра.
#include "../Game_local.h"

// [EN] Register idTestModel in the Doom 3 class/reflection system as a subclass of idAnimatedEntity so it can be spawned by classname and receive events. / [RU] Зарегистрировать idTestModel в системе классов/рефлексии Doom 3 как наследника idAnimatedEntity, чтобы её можно было создать по имени класса и отправлять ей события.
CLASS_DECLARATION( idAnimatedEntity, idTestModel )
	// [EN] Map the animation event EV_FootstepLeft to the shared footstep handler (plays snd_footstep for preview animation frames). / [RU] Связать событие анимации EV_FootstepLeft с общим обработчиком шага (играет snd_footstep для кадров анимации предпросмотра).
	EVENT( EV_FootstepLeft,			idTestModel::Event_Footstep )
	// [EN] Map EV_FootstepRight to the same footstep handler (second foot/side event). / [RU] Связать EV_FootstepRight с тем же обработчиком шага (событие второй ноги/стороны).
	EVENT( EV_FootstepRight,		idTestModel::Event_Footstep )
// [EN] End of the class registration table. / [RU] Конец таблицы регистрации класса.
END_CLASS

/*
================
idTestModel::idTestModel
================
*/
/*
================
[EN] idTestModel::idTestModel: constructor for the developer preview entity.
     Clears all preview state: no head entity/animator, no body/head animation
     index, zero start/animation times, animation mode 0 and frame 0. The base
     idAnimatedEntity/idEntity constructors and member objects (animator,
     physicsObj, etc.) run first; no gameplay entities are affected.
[RU] idTestModel::idTestModel: конструктор отладочной сущности предпросмотра.
     Обнуляет всё состояние: нет сущности/аниматора головы, нет индексов
     анимаций тела/головы, нулевые времена старта/длительности, режим
     анимации 0 и кадр 0. Сначала отрабатывают базовые конструкторы
     idAnimatedEntity/idEntity и члены (animator, physicsObj и т.д.); на игровые
     сущности это не влияет.
================
*/
idTestModel::idTestModel() {
	// [EN] No optional head entity attached yet. / [RU] Необязательная сущность головы пока не прикреплена.
	head = NULL;
	// [EN] No head animator pointer yet (set only when a head model is created). / [RU] Указателя на аниматор головы ещё нет (задаётся только при создании головы).
	headAnimator = NULL;
	// [EN] Body animation index 0 = no animation playing. / [RU] Индекс анимации тела 0 = анимация не проигрывается.
	anim = 0;
	// [EN] Head animation index 0 = no head animation. / [RU] Индекс анимации головы 0 = анимации головы нет.
	headAnim = 0;
	// [EN] Timestamp (gameLocal.time ms) when the current animation was started. / [RU] Метка времени (gameLocal.time, мс), когда началась текущая анимация.
	starttime = 0;
	// [EN] Duration in ms of the current animation (max of body and head lengths). / [RU] Длительность текущей анимации в мс (максимум длин тела и головы).
	animtime = 0;
	// [EN] Applied g_testModelAnimate mode; 0 until Spawn reads the cvar (manual commands set -1 to force reapply). / [RU] Применённый режим g_testModelAnimate; 0 до чтения cvar в Spawn (ручные команды ставят -1, чтобы заставить применить заново).
	mode = 0;
	// [EN] Current frame number for frame-by-frame preview modes (1-based). / [RU] Текущий номер кадра для покадровых режимов предпросмотра (с 1).
	frame = 0;
}

/*
================
idTestModel::Save
================
*/
/*
================
[EN] idTestModel::Save: intentionally does nothing. Preview models are not
     persisted in savegames; Restore deletes them instead when a save is
     loaded. Called only for interface consistency, so saving cannot affect
     normal gameplay state.
[RU] idTestModel::Save: намеренно ничего не делает. Модели предпросмотра не
     сохраняются в сохранениях игры; при загрузке Restore вместо этого удаляет
     их. Вызывается только для единообразия интерфейса и не влияет на обычное
     состояние игры.
@param savefile [EN] Savegame stream (unused) / [RU] Поток сохранения (не используется)
================
*/
void idTestModel::Save( idSaveGame *savefile ) {
}

/*
================
idTestModel::Restore
================
*/
/*
================
[EN] idTestModel::Restore: loading a savegame containing a test model deletes
     that preview entity instead of restoring its fields (see original FIXME
     above). This prevents developer preview models from lingering in a saved
     game; the destructor also clears gameLocal.testmodel if it pointed here.
[RU] idTestModel::Restore: при загрузке сохранения с тестовой моделью эта
     сущность предпросмотра удаляется вместо восстановления полей (см.
     оригинальный FIXME выше). Это не даёт моделям предпросмотра оставаться в
     сохранённой игре; деструктор также очищает gameLocal.testmodel, если он
     указывал сюда.
@param savefile [EN] Savegame stream (unused) / [RU] Поток сохранения (не используется)
================
*/
void idTestModel::Restore( idRestoreGame *savefile ) {
	// FIXME: one day we may actually want to save/restore test models, but for now we'll just delete them
	// [EN] Existing FIXME above translated: test models are not saved/restored yet; simply delete this entity during restore. / [RU] Перевод FIXME выше: тестовые модели пока не сохраняются/не восстанавливаются; просто удалить эту сущность при восстановлении.
	delete this;
}

/*
================
idTestModel::Spawn
================
*/
/*
================
[EN] idTestModel::Spawn: builds the developer preview from spawnArgs. If the
     model failed to load and became the default model without an animation
     model def, warns and schedules removal. Reads g_testModelAnimate into mode
     and configures animator origin-offset removal, copies the entity transform
     into physicsObj, optionally creates a clip box from mins/maxs or size
     (contents 0 = non-solid preview), reads offsetModel, creates and attaches
     an optional head entity (def_head/head_joint) copying snd_* args, resolves
     copy_joint/copy_joint_world pairs into copyJoints for per-tick joint
     syncing, offsets shader time to spawn time, binds physicsObj, logs origin
     and angles and activates TH_THINK. Affects only this preview entity and its
     optional head; normal gameplay is untouched.
[RU] idTestModel::Spawn: создаёт отладочный предпросмотр из spawnArgs. Если
     модель не загрузилась и стала моделью по умолчанию без описания анимаций,
     выводит предупреждение и планирует удаление. Читает g_testModelAnimate в
     mode и настраивает удаление смещения origin в аниматоре, переносит
     трансформацию сущности в physicsObj, при необходимости создаёт клип-бокс из
     mins/maxs или size (contents 0 — не твёрдый предпросмотр), читает
     offsetModel, создаёт и прикрепляет необязательную голову
     (def_head/head_joint) с копированием snd_*-аргументов, разбирает пары
     copy_joint/copy_joint_world в copyJoints для покадровой синхронизации
     суставов, сдвигает время шейдера на момент спавна, привязывает physicsObj,
     печатает origin и углы и активирует TH_THINK. Влияет только на этот
     предпросмотр и его голову; обычный геймплей не затрагивается.
================
*/
void idTestModel::Spawn( void ) {
	// [EN] Local vector: optional "size" spawn arg (width x depth x height used to build bounds). / [RU] Локальный вектор: необязательный аргумент "size" (ширина x глубина x высота для построения bounds).
	idVec3				size;
	// [EN] Local bounds: corners for the preview clip box built from mins/maxs or size. / [RU] Локальные bounds: углы клип-бокса из mins/maxs или size.
	idBounds			bounds;
	// [EN] Local pointer: name of the optional head model from "def_head". / [RU] Локальный указатель: имя необязательной модели головы из "def_head".
	const char			*headModel;
	// [EN] Local variable: handle of the body joint where the head is attached. / [RU] Локальная переменная: handle сустава тела, к которому крепится голова.
	jointHandle_t		joint;
	// [EN] Local string: temporary joint name (from "head_joint" and copy_joint keys). / [RU] Локальная строка: временное имя сустава (из "head_joint" и ключей copy_joint).
	idStr				jointName;
	// [EN] Local vectors: calculated head origin and model offset from "offsetModel". / [RU] Локальные векторы: вычисленная позиция головы и смещение модели из "offsetModel".
	idVec3				origin, modelOffset;
	// [EN] Local matrix: receives joint axis from GetJointTransform (output only; head uses the entity axis). / [RU] Локальная матрица: получает ось сустава из GetJointTransform (только выход; голова использует ось сущности).
	idMat3				axis;
	// [EN] Local pointer: iterator over copy_joint spawn arguments. / [RU] Локальный указатель: итератор по аргументам спавна copy_joint.
	const idKeyValue	*kv;
	// [EN] Local descriptor: body-to-head joint copy pair filled in the copy_joint loop. / [RU] Локальный дескриптор: пара копирования сустава тело->голова в цикле copy_joint.
	copyJoints_t		copyJoint;

	// [EN] Did the model fail to load (default model) while the animator has no model definition? / [RU] Модель не загрузилась (стала моделью по умолчанию), а у аниматора нет описания модели?
	if ( renderEntity.hModel && renderEntity.hModel->IsDefaultModel() && !animator.ModelDef() ) {
		// [EN] Warn with the requested "model" spawn arg so the developer sees why the preview cannot be created. / [RU] Предупредить в консоли с запрошенным аргументом "model", чтобы разработчик понял, почему предпросмотр не создан.
		gameLocal.Warning( "Unable to create testmodel for '%s' : model defaulted", spawnArgs.GetString( "model" ) );
		// [EN] Schedule this broken preview entity for removal at the next event processing (delay 0 ms). / [RU] Запланировать удаление этой неисправной сущности на следующей обработке событий (задержка 0 мс).
		PostEventMS( &EV_Remove, 0 );
		// [EN] Abort Spawn without building the preview. / [RU] Прервать Spawn, не создавая предпросмотр.
		return;
	}

	// [EN] Read initial animation preview mode from cvar g_testModelAnimate (0..4/5; stored in mode). / [RU] Прочитать начальный режим предпросмотра анимации из cvar g_testModelAnimate (0..4/5; хранится в mode).
	mode = g_testModelAnimate.GetInteger();
	// [EN] Remove root origin motion only when mode == 1 (fixed origin); other modes keep animation origin offset. / [RU] Убирать смещение корня (origin) только при mode == 1 (фиксированный origin); остальные режимы сохраняют смещение анимации.
	animator.RemoveOriginOffset( g_testModelAnimate.GetInteger() == 1 );

	// [EN] Point the parametric preview physics object at this entity. / [RU] Привязать параметрический физический объект предпросмотра к этой сущности.
	physicsObj.SetSelf( this );
	// [EN] Initialize physics origin from the entity's current origin. / [RU] Задать начальный origin физики из текущего origin сущности.
	physicsObj.SetOrigin( GetPhysics()->GetOrigin() );
	// [EN] Initialize physics axis from the entity's current orientation. / [RU] Задать начальную ось физики из текущей ориентации сущности.
	physicsObj.SetAxis( GetPhysics()->GetAxis() );

	// [EN] If spawnArgs provides "mins", read "maxs" and use the explicit min/max corners. / [RU] Если в spawnArgs есть "mins", прочитать "maxs" и использовать явные углы min/max.
	if ( spawnArgs.GetVector( "mins", NULL, bounds[0] ) ) {
		// [EN] Read the corresponding "maxs" corner into bounds[1] (return value ignored in original). / [RU] Прочитать соответствующий угол "maxs" в bounds[1] (результат в оригинале не проверяется).
		spawnArgs.GetVector( "maxs", NULL, bounds[1] );
		// [EN] Create a clip box from these bounds with uniform scale 1.0. / [RU] Создать клип-бокс из этих границ с масштабом 1.0.
		physicsObj.SetClipBox( bounds, 1.0f );
		// [EN] Set contents to 0 (no collision/trigger contents): the preview box is not solid for the world. / [RU] Выставить contents 0 (нет содержимого для коллизий/триггеров): клип-бокс предпросмотра не твёрдый для мира.
		physicsObj.SetContents( 0 );
	// [EN] Otherwise, if spawnArgs provides "size", synthesize bounds from size. / [RU] Иначе, если в spawnArgs есть "size", построить bounds из размера.
	} else if ( spawnArgs.GetVector( "size", NULL, size ) ) {
		// [EN] Minimum corner: centered on X/Y (-half), bottom at Z=0. / [RU] Минимальный угол: центр по X/Y (-половина), низ на Z=0.
		bounds[ 0 ].Set( size.x * -0.5f, size.y * -0.5f, 0.0f );
		// [EN] Maximum corner: +half on X/Y, top at size.z. / [RU] Максимальный угол: +половина по X/Y, верх на size.z.
		bounds[ 1 ].Set( size.x * 0.5f, size.y * 0.5f, size.z );
		// [EN] Create the preview clip box from synthesized bounds, scale 1.0. / [RU] Создать клип-бокс предпросмотра из синтезированных границ, масштаб 1.0.
		physicsObj.SetClipBox( bounds, 1.0f );
		// [EN] Non-solid contents for this variant too. / [RU] Не твёрдое содержимое и для этого варианта.
		physicsObj.SetContents( 0 );
	}

	// [EN] Read "offsetModel" vector (default "0 0 0"): model-space offset used when positioning the attached head. / [RU] Прочитать вектор "offsetModel" (по умолчанию "0 0 0"): смещение в пространстве модели для позиционирования головы.
	spawnArgs.GetVector( "offsetModel", "0 0 0", modelOffset );

	// add the head model if it has one
	// [EN] Existing comment "add the head model if it has one" above: read optional "def_head" model name (default empty). / [RU] Существующий комментарий «add the head model if it has one» выше: прочитать необязательное имя модели головы "def_head" (по умолчанию пусто).
	headModel = spawnArgs.GetString( "def_head", "" );
	// [EN] Non-empty head model name: create and attach a head entity. / [RU] Непустое имя модели головы: создать и прикрепить сущность головы.
	if ( headModel[ 0 ] ) {
		// [EN] Read the body joint name "head_joint" where the head will attach. / [RU] Прочитать имя сустава тела "head_joint", к которому крепится голова.
		jointName = spawnArgs.GetString( "head_joint" );
		// [EN] Resolve the joint name to a body animator joint handle. / [RU] Преобразовать имя сустава в handle сустава аниматора тела.
		joint = animator.GetJointHandle( jointName );
		// [EN] Unknown/missing joint? / [RU] Неизвестный/отсутствующий сустав?
		if ( joint == INVALID_JOINT ) {
			// [EN] Warn that head_joint was not found on the body model; skip head creation. / [RU] Предупредить, что head_joint не найден в модели тела; пропустить создание головы.
			gameLocal.Warning( "Joint '%s' not found for 'head_joint'", jointName.c_str() );
		// [EN] Joint exists: proceed with head setup. / [RU] Сустав найден: перейти к созданию головы.
		} else {
			// copy any sounds in case we have frame commands on the head
			// [EN] Existing comment "copy any sounds in case we have frame commands on the head" above: local dict with snd_* args forwarded to the head entity. / [RU] Существующий комментарий «copy any sounds...» выше: локальный словарь с snd_* аргументами для сущности головы.
			idDict				args;
			// [EN] Find the first spawn argument whose key starts with "snd_". / [RU] Найти первый аргумент спавна с ключом, начинающимся на "snd_".
			const idKeyValue	*sndKV = spawnArgs.MatchPrefix( "snd_", NULL );
			// [EN] Loop over all snd_* arguments. / [RU] Цикл по всем аргументам snd_*.
			while( sndKV ) {
				// [EN] Copy this snd_* key/value into the head's args dictionary. / [RU] Скопировать эту пару snd_* ключ/значение в словарь аргументов головы.
				args.Set( sndKV->GetKey(), sndKV->GetValue() );
				// [EN] Advance to the next snd_* spawn argument. / [RU] Перейти к следующему аргументу спавна snd_*.
				sndKV = spawnArgs.MatchPrefix( "snd_", sndKV );
			}

			// [EN] Spawn an animated head entity with the copied sound args and store it in the safe idEntityPtr head. / [RU] Создать анимированную сущность головы с копированными звуковыми аргументами и сохранить её в безопасном указателе head.
			head = gameLocal.SpawnEntityType( idAnimatedEntity::Type, &args );
			// [EN] Get the body joint's local/model-space transform at current time (axis output is not used further here). / [RU] Получить трансформацию сустава тела в пространстве модели на текущее время (выход axis дальше здесь не используется).
			animator.GetJointTransform( joint, gameLocal.time, origin, axis );
			// [EN] Convert head position to world: entity origin + (joint origin + offsetModel) rotated by entity axis. / [RU] Перевести позицию головы в мир: origin сущности + (origin сустава + offsetModel), повёрнутое на ось сущности.
			origin = GetPhysics()->GetOrigin() + ( origin + modelOffset ) * GetPhysics()->GetAxis();
			// [EN] Assign the head model to the newly spawned head entity. / [RU] Назначить модель головы созданной сущности головы.
			head.GetEntity()->SetModel( headModel );
			// [EN] Place the head at the computed body-joint world position. / [RU] Поставить голову в вычисленную мировую позицию сустава тела.
			head.GetEntity()->SetOrigin( origin );
			// [EN] Give the head the same orientation matrix as the body entity initially. / [RU] Задать голове ту же ориентацию, что и у сущности тела, изначально.
			head.GetEntity()->SetAxis( GetPhysics()->GetAxis() );
			// [EN] Bind the head entity to the body's joint name with orientation binding (orientated = true), so it follows body motion. / [RU] Привязать сущность головы к суставу тела по имени с ориентацией (orientated = true), чтобы она следовала за телом.
			head.GetEntity()->BindToJoint( this, animator.GetJointName( joint ), true );

			// [EN] Cache the head entity's animator pointer for synchronized head animations and joint copying. / [RU] Сохранить указатель аниматора головы для синхронных анимаций и копирования суставов.
			headAnimator = head.GetEntity()->GetAnimator();

			// set up the list of joints to copy to the head
			// [EN] Existing comment "set up the list of joints to copy to the head" above: iterate all spawn args with copy_joint prefix (local and world variants). / [RU] Существующий комментарий «set up the list of joints...» выше: перебрать аргументы с префиксом copy_joint (локальный и мировой варианты).
			for( kv = spawnArgs.MatchPrefix( "copy_joint", NULL ); kv != NULL; kv = spawnArgs.MatchPrefix( "copy_joint", kv ) ) {
				// [EN] Current argument key, starting with copy_joint or copy_joint_world plus a joint name. / [RU] Текущий ключ аргумента, начинающийся с copy_joint или copy_joint_world и имени сустава.
				jointName = kv->GetKey();

				// [EN] Key with "copy_joint_world " prefix: strip it and use world-override joint mode. / [RU] Ключ с префиксом "copy_joint_world ": отрезать его и использовать мировой режим override сустава.
				if ( jointName.StripLeadingOnce( "copy_joint_world " ) ) {
					// [EN] World override: SetJointPos/Axis sets the head joint in model/world-oriented space (converted each Think). / [RU] Мировой override: SetJointPos/Axis задаёт сустав головы в модельно-мировом пространстве (пересчитывается в Think).
					copyJoint.mod = JOINTMOD_WORLD_OVERRIDE;
				// [EN] Otherwise it is the plain local "copy_joint " variant. / [RU] Иначе это обычный локальный вариант "copy_joint ".
				} else {
					// [EN] Strip the plain "copy_joint " prefix, leaving the joint name. / [RU] Отрезать простой префикс "copy_joint ", оставив имя сустава.
					jointName.StripLeadingOnce( "copy_joint " );
					// [EN] Local override: the head joint receives the body joint's local-space transform. / [RU] Локальный override: сустав головы получает локальную трансформацию сустава тела.
					copyJoint.mod = JOINTMOD_LOCAL_OVERRIDE;
				}

				// [EN] Find the source joint with this name on the body animator. / [RU] Найти исходный сустав с этим именем в аниматоре тела.
				copyJoint.from = animator.GetJointHandle( jointName );
				// [EN] Source joint missing on the body? / [RU] Исходный сустав отсутствует в теле?
				if ( copyJoint.from == INVALID_JOINT ) {
					// [EN] Warn and skip this broken copy_joint entry. / [RU] Предупредить и пропустить эту некорректную запись copy_joint.
					gameLocal.Warning( "Unknown copy_joint '%s'", jointName.c_str() );
					// [EN] Continue with the next spawn argument. / [RU] Перейти к следующему аргументу.
					continue;
				}

				// [EN] Find the target joint with the same name on the head animator. / [RU] Найти целевой сустав с тем же именем в аниматоре головы.
				copyJoint.to = headAnimator->GetJointHandle( jointName );
				// [EN] Target joint missing on the head? / [RU] Целевой сустав отсутствует в голове?
				if ( copyJoint.to == INVALID_JOINT ) {
					// [EN] Warn that the head has no such joint and skip this pair. / [RU] Предупредить, что в голове нет такого сустава, и пропустить пару.
					gameLocal.Warning( "Unknown copy_joint '%s' on head", jointName.c_str() );
					// [EN] Continue with the next spawn argument. / [RU] Перейти к следующему аргументу.
					continue;
				}

				// [EN] Store the validated body-to-head joint pair; Think copies its transform every frame. / [RU] Сохранить проверенную пару тело->голова; Think копирует её трансформацию каждый кадр.
				copyJoints.Append( copyJoint );
			}
		}
	}

	// start any shader effects based off of the spawn time
	// [EN] Existing comment "start any shader effects based off of the spawn time" above: offset shader time by negative spawn time (in seconds) so time-based materials start at 0. / [RU] Существующий комментарий «start any shader effects based off of the spawn time» выше: сдвинуть время шейдера на минус время спавна (в секундах), чтобы материалы со временем начинались с 0.
	renderEntity.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );

	// [EN] Attach the parametric preview physics object as this entity's physics (used for rotation and optional clip model). / [RU] Назначить параметрический объект физики предпросмотра физикой сущности (используется для вращения и необязательного клип-модели).
	SetPhysics( &physicsObj );

	// [EN] Log the added test model position and angles to the console for the developer. / [RU] Вывести в консоль позицию и углы добавленной тестовой модели для разработчика.
	gameLocal.Printf( "Added testmodel at origin = '%s',  angles = '%s'\n", GetPhysics()->GetOrigin().ToString(), GetPhysics()->GetAxis().ToAngles().ToString()  );
	// [EN] Become active for thinking so Think runs every frame (animations, rotation, head joint copy, debug output). / [RU] Активировать мышление, чтобы Think выполнялся каждый кадр (анимации, вращение, копирование суставов головы, отладочный вывод).
	BecomeActive( TH_THINK );
}

/*
================
idTestModel::~idTestModel
================
*/
/*
================
[EN] idTestModel::~idTestModel: removes the preview entity. Stops all body
     sounds, prints whether a named model is being removed, clears
     gameLocal.testmodel if it points to this object, and for an attached head
     entity stops its sounds and schedules its removal (EV_Remove, delay 0).
     The head is removed via an event rather than deleted directly. Affects
     only the developer preview and its optional head entity.
[RU] idTestModel::~idTestModel: удаляет сущность предпросмотра. Останавливает
     все звуки тела, печатает, какая модель удаляется, очищает
     gameLocal.testmodel, если он указывает на этот объект, а для прикреплённой
     головы останавливает звуки и планирует её удаление (EV_Remove, задержка 0).
     Голова удаляется событием, а не напрямую. Влияет только на отладочный
     предпросмотр и его необязательную голову.
================
*/
idTestModel::~idTestModel() {
	// [EN] Stop all body sounds on every channel (false = no network broadcast). / [RU] Остановить все звуки тела во всех каналах (false = без сетевой рассылки).
	StopSound( SND_CHANNEL_ANY, false );
	// [EN] Was a render model loaded? / [RU] Была ли загружена модель рендера?
	if ( renderEntity.hModel ) {
		// [EN] Print the removed model's name to the console. / [RU] Вывести в консоль имя удалённой модели.
		gameLocal.Printf( "Removing testmodel %s\n", renderEntity.hModel->Name() );
	// [EN] No render model (default/failed load). / [RU] Модели рендера нет (модель по умолчанию/ошибка загрузки).
	} else {
		// [EN] Print generic removal message. / [RU] Вывести общее сообщение об удалении.
		gameLocal.Printf( "Removing testmodel\n" );
	}
	// [EN] Is this the currently tracked preview model? / [RU] Это текущая отслеживаемая модель предпросмотра?
	if ( gameLocal.testmodel == this ) {
		// [EN] Clear the global pointer so future commands do not use a dangling pointer. / [RU] Очистить глобальный указатель, чтобы будущие команды не обращались к висячему указателю.
		gameLocal.testmodel = NULL;
	}
	// [EN] Is an attached head entity still alive? (idEntityPtr safely checks.) / [RU] Прикреплённая сущность головы ещё существует? (idEntityPtr проверяет безопасно.)
	if ( head.GetEntity() ) {
		// [EN] Stop all sounds on the head entity as well. / [RU] Остановить все звуки сущности головы тоже.
		head.GetEntity()->StopSound( SND_CHANNEL_ANY, false );
		// [EN] Schedule the head entity for removal on the next event processing (delay 0). / [RU] Запланировать удаление сущности головы на следующей обработке событий (задержка 0).
		head.GetEntity()->PostEventMS( &EV_Remove, 0 );
	}
}

/*
===============
idTestModel::Event_Footstep
===============
*/
/*
================
[EN] idTestModel::Event_Footstep: event handler called by animation frame
     commands (EV_FootstepLeft/Right mapped in CLASS_DECLARATION). Plays the
     entity's "snd_footstep" sound on SND_CHANNEL_BODY (flags 0, no broadcast,
     no length output) so the developer can hear footstep timing while
     previewing an animation. Affects only the preview model's sound.
[RU] idTestModel::Event_Footstep: обработчик события, вызываемый командами
     кадров анимации (EV_FootstepLeft/Right из CLASS_DECLARATION). Проигрывает
     звук сущности "snd_footstep" в SND_CHANNEL_BODY (флаги 0, без рассылки, без
     выходной длины), чтобы разработчик слышал ритм шагов при просмотре
     анимации. Влияет только на звук модели предпросмотра.
================
*/
void idTestModel::Event_Footstep( void ) {
	// [EN] Start the footstep sound on the body channel; only this preview entity emits it. / [RU] Запустить звук шага в канале тела; его издаёт только эта сущность предпросмотра.
	StartSound( "snd_footstep", SND_CHANNEL_BODY, 0, false, NULL );
}

/*
================
idTestModel::ShouldConstructScriptObjectAtSpawn

Called during idEntity::Spawn to see if it should construct the script object or not.
Overridden by subclasses that need to spawn the script object themselves.
================
*/
/*
================
[EN] idTestModel::ShouldConstructScriptObjectAtSpawn: returns false so a
     spawned test model never creates or runs a map script object (an entity
     script could otherwise execute level logic just by previewing a model).
     Affects only this developer preview entity.
[RU] idTestModel::ShouldConstructScriptObjectAtSpawn: возвращает false, чтобы
     созданная тестовая модель никогда не создавала и не запускала объект
     скрипта карты (иначе предпросмотр модели мог бы выполнить логику уровня).
     Влияет только на эту отладочную сущность предпросмотра.
@return [EN] Always false / [RU] Всегда false
================
*/
bool idTestModel::ShouldConstructScriptObjectAtSpawn( void ) const {
	// [EN] Never construct/run a script object for a test model. / [RU] Никогда не создавать/не запускать объект скрипта для тестовой модели.
	return false;
}

/*
================
idTestModel::Think
================
*/
/*
================
[EN] idTestModel::Think: per-tick update of the preview entity. When TH_THINK is
     active it:
       1) watches cvar g_testModelAnimate: if an animation exists, this is the
          tracked gameLocal.testmodel and the stored mode differs from the
          cvar, stops all body/head sounds and reapplies the body/head
          animation in the new mode using blend time FRAME2MS(g_testModelBlend):
          0/default = play with origin reset (single-frame animations use
          CycleAnim; longer head animates with looping body), 1 = CycleAnim
          with fixed origin (RemoveOriginOffset(true)), 2 = CycleAnim with
          continuous origin, 3 = SetFrame continuous origin, 4 = PlayAnim once,
          5 = SetFrame fixed origin (supported by code; note SysCvar declares
          the cvar range 0..4). Stores the applied mode.
       2) in mode 0 restarts the animation when gameLocal.time reaches
          starttime + animtime: updates starttime, stops sounds and replays
          body/head, looping the body if the head animation is longer. Original
          quirk: this check has no "anim != 0" guard, so with no animation
          (anim = 0, animtime/starttime = 0) it runs StopSound and a no-op
          PlayAnim(0) every tick.
       3) if a head animator exists, copies each copyJoints body joint to the
          corresponding head joint: WORLD_OVERRIDE converts the body joint's
          world transform into the head entity's local space; LOCAL_OVERRIDE
          copies the body joint's local transform directly.
       4) runs parametric physics, reads current angles and sets linear
          angular extrapolation rotating yaw continuously by
          g_testModelRotate * 360 / 60 degrees per second, then if a clip model
          exists relinks it to the current "origin" joint world position
          (accounting for visual offset, physics axis/origin).
     Always (also without TH_THINK): UpdateAnimation and Present push the pose
     to the renderer; if this is the tracked test model, g_showTestModelFrame
     is non-zero and an animation is selected, prints body/head animation
     name, current frame/total frames and elapsed seconds with console colors.
     Coordinates/sounds/debug output affect only the preview, not real gameplay.
[RU] idTestModel::Think: обновление сущности предпросмотра каждый тик. При
     активном TH_THINK:
       1) следит за cvar g_testModelAnimate: если есть анимация, это
          отслеживаемая gameLocal.testmodel и сохранённый mode отличается от
          cvar, останавливает все звуки тела/головы и заново применяет анимации
          тела/головы в новом режиме с временем смешивания
          FRAME2MS(g_testModelBlend): 0/default = проигрывание со сбросом
          origin (однокадровые через CycleAnim; при более длинной анимации
          головы тело зацикливается), 1 = CycleAnim с фиксированным origin
          (RemoveOriginOffset(true)), 2 = CycleAnim с непрерывным origin,
          3 = SetFrame с непрерывным origin, 4 = PlayAnim один раз,
          5 = SetFrame с фиксированным origin (поддерживается кодом; в SysCvar
          диапазон cvar объявлен 0..4). Сохраняет применённый mode.
       2) в режиме 0 перезапускает анимацию, когда gameLocal.time достигает
          starttime + animtime: обновляет starttime, останавливает звуки и
          заново проигрывает тело/голову, зацикливая тело при более длинной
          анимации головы. Особенность оригинала: проверка не требует anim != 0,
          поэтому без анимации (anim = 0, animtime/starttime = 0) каждый тик
          выполняются StopSound и пустой PlayAnim(0).
       3) при наличии аниматора головы копирует каждый сустав из copyJoints с
          тела на голову: WORLD_OVERRIDE переводит мировой трансформ сустава
          тела в локальное пространство сущности головы; LOCAL_OVERRIDE
          напрямую копирует локальный трансформ сустава тела.
       4) запускает параметрическую физику, читает углы и задаёт линейную
          угловую экстраполяцию с непрерывным вращением yaw со скоростью
          g_testModelRotate * 360 / 60 градусов в секунду, затем при наличии
          клип-модели перепривязывает её к мировой позиции сустава "origin"
          (с учётом визуального смещения, оси и origin физики).
     Всегда (даже без TH_THINK): UpdateAnimation и Present передают позу
     рендереру; если это отслеживаемая тестовая модель,
     g_showTestModelFrame ненулевой и анимация выбрана, печатает имя анимации
     тела/головы, текущий кадр/всего кадров и прошедшие секунды с цветами
     консоли. Координаты/звуки/отладочный вывод влияют только на предпросмотр,
     а не на реальный геймплей.
================
*/
void idTestModel::Think( void ) {
	// [EN] Local vector: receives joint positions when copying/querying joint transforms. / [RU] Локальный вектор: получает позиции суставов при копировании/запросе трансформаций.
	idVec3 pos;
	// [EN] Local matrix: receives joint axis (outer variable, while a shadowed axis is used in the clip block). / [RU] Локальная матрица: получает ось сустава (внешняя переменная; внутри блока клипа используется затенённая axis).
	idMat3 axis;
	// [EN] Local angles: current rotation read from parametric physics before adding yaw speed. / [RU] Локальные углы: текущий поворот из параметрической физики до добавления скорости yaw.
	idAngles ang;
	// [EN] Local loop counter i for iterating copyJoints. / [RU] Локальный счётчик цикла i для перебора copyJoints.
	int	i;

	// [EN] Run the main preview update only while the entity is flagged for thinking. / [RU] Выполнять основное обновление предпросмотра только пока сущность помечена для thinking.
	if ( thinkFlags & TH_THINK ) {
		// [EN] Detect a manual change of g_testModelAnimate while this is the active tracked test model with an animation selected. / [RU] Обнаружить ручное изменение g_testModelAnimate, когда это активная отслеживаемая тестовая модель с выбранной анимацией.
		if ( anim && ( gameLocal.testmodel == this ) && ( mode != g_testModelAnimate.GetInteger() ) ) {
			// [EN] Stop all sounds on the body before restarting/changing animation mode. / [RU] Остановить все звуки тела перед сменой/перезапуском режима анимации.
			StopSound( SND_CHANNEL_ANY, false );
			// [EN] Also stop sounds on the attached head entity if it exists. / [RU] Также остановить звуки прикреплённой сущности головы, если она есть.
			if ( head.GetEntity() ) {
				// [EN] Stop all head sounds. / [RU] Остановить все звуки головы.
				head.GetEntity()->StopSound( SND_CHANNEL_ANY, false );
			}
			// [EN] Apply the new g_testModelAnimate integer mode; default label falls through to case 0. / [RU] Применить новое целое значение g_testModelAnimate; default переходит в case 0.
			switch( g_testModelAnimate.GetInteger() ) {
			// [EN] Unknown mode falls through to case 0 (same behavior as origin-reset playback). / [RU] Неизвестный режим переходит в case 0 (то же поведение, что и проигрывание со сбросом origin).
			default:
			// [EN] Mode 0: play animation once per period then restart with origin reset. / [RU] Режим 0: проиграть анимацию за период и перезапустить со сбросом origin.
			case 0:
				// cycle anim with origin reset
				// [EN] Existing comment "cycle anim with origin reset" above: single-frame animations finish immediately, so cycle them to keep the pose visible. / [RU] Существующий комментарий «cycle anim with origin reset» выше: однокадровые анимации завершаются сразу, поэтому зацикливаем их, чтобы поза оставалась видимой.
				if ( animator.NumFrames( anim ) <= 1 ) {
					// single frame animations end immediately, so just cycle it since it's the same result
					// [EN] Existing comment above: one-frame animation is looped with CycleAnim (same visual result as ending immediately) using blend time from g_testModelBlend. / [RU] Существующий комментарий выше: однокадровая анимация зацикливается через CycleAnim (тот же результат, что мгновенное завершение) с временем смешивания из g_testModelBlend.
					animator.CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
					// [EN] If a head animation index exists, keep the head animation in sync. / [RU] Если есть индекс анимации головы, синхронизировать и её.
					if ( headAnim ) {
						// [EN] Cycle the head animation on all channels with the same blend duration. / [RU] Зациклить анимацию головы на всех каналах с той же длительностью смешивания.
						headAnimator->CycleAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
					}
				// [EN] Multi-frame animation: play body normally (non-looping) so the mode-0 timer can restart it with origin reset. / [RU] Многокадровая анимация: проиграть тело обычно (без цикла), чтобы таймер режима 0 перезапустил её со сбросом origin.
				} else {
					// [EN] Play body animation from current time with blend time from g_testModelBlend frames. / [RU] Запустить анимацию тела с текущего времени со временем смешивания из кадров g_testModelBlend.
					animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
					// [EN] Play matching head animation if present. / [RU] Проиграть подходящую анимацию головы, если она есть.
					if ( headAnim ) {
						// [EN] Start head animation alongside the body. / [RU] Запустить анимацию головы одновременно с телом.
						headAnimator->PlayAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
						// [EN] If head animation is longer than body animation, body would freeze while head continues. / [RU] Если анимация головы длиннее тела, тело замрёт, пока голова продолжает играть.
						if ( headAnimator->AnimLength( headAnim ) > animator.AnimLength( anim ) ) {
							// loop the body anim when the head anim is longer
							// [EN] Existing comment above: make the body animation loop forever (-1 cycles) so it stays alive until the longer head animation finishes. / [RU] Существующий комментарий выше: зациклить анимацию тела навсегда (-1 циклов), чтобы она не замирала до конца более длинной анимации головы.
							animator.CurrentAnim( ANIMCHANNEL_ALL )->SetCycleCount( -1 );
						}
					}
				}
				// [EN] Keep animation origin motion (false = do not remove origin offset). / [RU] Сохранять движение origin анимации (false = не убирать смещение origin).
				animator.RemoveOriginOffset( false );
				// [EN] Finish case 0. / [RU] Завершить case 0.
				break;

			// [EN] Mode 1: cycle animation with a fixed origin. / [RU] Режим 1: циклическая анимация с фиксированным origin.
			case 1:
				// cycle anim with fixed origin
				// [EN] Existing comment "cycle anim with fixed origin" above: cycle body animation. / [RU] Существующий комментарий «cycle anim with fixed origin» выше: зациклить анимацию тела.
				animator.CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] Remove root origin offset (true) so the model stays at fixed origin while cycling. / [RU] Убрать смещение корня origin (true), чтобы модель оставалась в фиксированном origin при цикле.
				animator.RemoveOriginOffset( true );
				// [EN] Also cycle the head animation if present. / [RU] Также зациклить анимацию головы, если она есть.
				if ( headAnim ) {
					// [EN] Cycle head animation with the same blend time. / [RU] Зациклить анимацию головы с тем же временем смешивания.
					headAnimator->CycleAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				}
				// [EN] Finish case 1. / [RU] Завершить case 1.
				break;

			// [EN] Mode 2: cycle animation with continuous origin motion. / [RU] Режим 2: циклическая анимация с непрерывным движением origin.
			case 2:
				// cycle anim with continuous origin
				// [EN] Existing comment "cycle anim with continuous origin" above: cycle body animation. / [RU] Существующий комментарий «cycle anim with continuous origin» выше: зациклить анимацию тела.
				animator.CycleAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] Keep animation origin offset (false = continuous origin). / [RU] Сохранять смещение origin анимации (false = непрерывный origin).
				animator.RemoveOriginOffset( false );
				// [EN] Cycle head animation if present. / [RU] Зациклить анимацию головы, если она есть.
				if ( headAnim ) {
					// [EN] Apply cycle to the head animation with blend time. / [RU] Применить цикл к анимации головы с временем смешивания.
					headAnimator->CycleAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				}
				// [EN] Finish case 2. / [RU] Завершить case 2.
				break;

			// [EN] Mode 3: manual frame-by-frame preview with continuous origin. / [RU] Режим 3: ручной покадровый просмотр с непрерывным origin.
			case 3:
				// frame by frame with continuous origin
				// [EN] Existing comment "frame by frame with continuous origin" above: set body animation to the stored frame number `frame`. / [RU] Существующий комментарий «frame by frame with continuous origin» выше: установить анимацию тела на сохранённый кадр `frame`.
				animator.SetFrame( ANIMCHANNEL_ALL, anim, frame, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] Keep origin offset while stepping frames. / [RU] Сохранять смещение origin при покадровом шаге.
				animator.RemoveOriginOffset( false );
				// [EN] Also set the head to the same frame if a head animation exists. / [RU] Также выставить голове тот же кадр, если есть анимация головы.
				if ( headAnim ) {
					// [EN] Set head animation frame to the same stored frame. / [RU] Выставить анимации головы тот же сохранённый кадр.
					headAnimator->SetFrame( ANIMCHANNEL_ALL, headAnim, frame, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				}
				// [EN] Finish case 3. / [RU] Завершить case 3.
				break;

			// [EN] Mode 4: play the selected animation once and stop. / [RU] Режим 4: проиграть выбранную анимацию один раз и остановиться.
			case 4:
				// play anim once
				// [EN] Existing comment "play anim once" above: start body animation without looping. / [RU] Существующий комментарий «play anim once» выше: запустить анимацию тела без цикла.
				animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] Keep animation origin offset for the one-shot play. / [RU] Сохранять смещение origin для однократного проигрывания.
				animator.RemoveOriginOffset( false );
				// [EN] Start the matching head animation once if present. / [RU] Однократно запустить подходящую анимацию головы, если она есть.
				if ( headAnim ) {
					// [EN] Play head animation once from current time. / [RU] Проиграть анимацию головы один раз с текущего времени.
					headAnimator->PlayAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				}
				// [EN] Finish case 4. / [RU] Завершить case 4.
				break;

			// [EN] Mode 5 (not advertised by the SysCvar 0..4 range): manual frame with fixed origin. / [RU] Режим 5 (не указан в диапазоне 0..4 в SysCvar): ручной кадр с фиксированным origin.
			case 5:
				// frame by frame with fixed origin
				// [EN] Existing comment "frame by frame with fixed origin" above: set body frame. / [RU] Существующий комментарий «frame by frame with fixed origin» выше: выставить кадр тела.
				animator.SetFrame( ANIMCHANNEL_ALL, anim, frame, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] Remove origin offset (true) for fixed-origin frame stepping. / [RU] Убрать смещение origin (true) для покадрового шага с фиксированным origin.
				animator.RemoveOriginOffset( true );
				// [EN] Set the head to the same frame if present. / [RU] Выставить голове тот же кадр, если она есть.
				if ( headAnim ) {
					// [EN] Set head animation frame with same blend duration. / [RU] Выставить кадр анимации головы с той же длительностью смешивания.
					headAnimator->SetFrame( ANIMCHANNEL_ALL, headAnim, frame, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				}
				// [EN] Finish case 5. / [RU] Завершить case 5.
				break;
			}

			// [EN] Remember which cvar mode was just applied, so the mode-change check does not run again every tick. / [RU] Запомнить применённый режим cvar, чтобы проверка смены режима не срабатывала каждый тик.
			mode = g_testModelAnimate.GetInteger();
		}

		// [EN] Mode 0 timing: when elapsed time reaches animtime, restart the body/head animation with origin reset. / [RU] Тайминг режима 0: когда прошло animtime, перезапустить анимацию тела/головы со сбросом origin.
		if ( ( mode == 0 ) && ( gameLocal.time >= starttime + animtime ) ) {
			// [EN] Record new animation cycle start time. / [RU] Запомнить время начала нового цикла анимации.
			starttime = gameLocal.time;
			// [EN] Stop all sounds before restarting the animation (footstep/voice events can retrigger from start). / [RU] Остановить все звуки перед перезапуском анимации (события шагов/голоса могут сработать заново с начала).
			StopSound( SND_CHANNEL_ANY, false );
			// [EN] Replay body animation from now with blend time from g_testModelBlend frames. / [RU] Заново проиграть анимацию тела с текущего момента со временем смешивания из кадров g_testModelBlend.
			animator.PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
			// [EN] Replay head animation if present. / [RU] Заново проиграть анимацию головы, если она есть.
			if ( headAnim ) {
				// [EN] Start head animation at the same time as the restarted body. / [RU] Запустить анимацию головы одновременно с перезапущенным телом.
				headAnimator->PlayAnim( ANIMCHANNEL_ALL, headAnim, gameLocal.time, FRAME2MS( g_testModelBlend.GetInteger() ) );
				// [EN] If the head animation is longer than the body animation, the body needs to loop while the head finishes. / [RU] Если анимация головы длиннее тела, тело должно зациклиться, пока голова заканчивается.
				if ( headAnimator->AnimLength( headAnim ) > animator.AnimLength( anim ) ) {
					// loop the body anim when the head anim is longer
					// [EN] Existing comment above: set body cycle count to -1 (infinite loop) to cover the longer head animation. / [RU] Существующий комментарий выше: выставить числу циклов тела -1 (бесконечный цикл), чтобы покрыть более длинную анимацию головы.
					animator.CurrentAnim( ANIMCHANNEL_ALL )->SetCycleCount( -1 );
				}
			}
		}

		// [EN] Synchronize copied body joints onto the attached head every Think tick. / [RU] Синхронизировать копируемые суставы тела с прикреплённой головой каждый тик Think.
		if ( headAnimator ) {
			// copy the animation from the body to the head
			// [EN] Existing comment "copy the animation from the body to the head" above: iterate all configured body->head joint pairs. / [RU] Существующий комментарий «copy the animation from the body to the head» выше: перебрать все настроенные пары суставов тело->голова.
			for( i = 0; i < copyJoints.Num(); i++ ) {
				// [EN] World-space override mode for this pair? / [RU] Для этой пары включён мировой режим override?
				if ( copyJoints[ i ].mod == JOINTMOD_WORLD_OVERRIDE ) {
					// [EN] Inverse (transpose) rotation matrix of the head entity: converts world vectors into head-local space. / [RU] Обратная (транспонированная) матрица поворота сущности головы: переводит мировые векторы в локальное пространство головы.
					idMat3 mat = head.GetEntity()->GetPhysics()->GetAxis().Transpose();
					// [EN] Read the source body joint's world-space position and axis at current time. / [RU] Прочитать мировую позицию и ось исходного сустава тела на текущее время.
					GetJointWorldTransform( copyJoints[ i ].from, gameLocal.time, pos, axis );
					// [EN] Subtract head entity origin to make the position relative to the head. / [RU] Вычесть origin сущности головы, чтобы позиция стала относительной для головы.
					pos -= head.GetEntity()->GetPhysics()->GetOrigin();
					// [EN] Rotate into head-local space via inverse head matrix and override the target head joint position. / [RU] Повернуть в локальное пространство головы обратной матрицей и переопределить позицию целевого сустава головы.
					headAnimator->SetJointPos( copyJoints[ i ].to, copyJoints[ i ].mod, pos * mat );
					// [EN] Rotate the body joint axis into head-local space and override the target head joint orientation. / [RU] Повернуть ось сустава тела в локальное пространство головы и переопределить ориентацию целевого сустава головы.
					headAnimator->SetJointAxis( copyJoints[ i ].to, copyJoints[ i ].mod, axis * mat );
				// [EN] Local-space override mode: copy the body joint's local transform directly. / [RU] Локальный режим override: скопировать локальный трансформ сустава тела напрямую.
				} else {
					// [EN] Get source body joint transform in local/parent space at current time. / [RU] Получить трансформ исходного сустава тела в локальном/родительском пространстве на текущее время.
					animator.GetJointLocalTransform( copyJoints[ i ].from, gameLocal.time, pos, axis );
					// [EN] Set same local position on the target head joint with its configured mod (LOCAL_OVERRIDE). / [RU] Задать ту же локальную позицию целевому суставу головы с его mod (LOCAL_OVERRIDE).
					headAnimator->SetJointPos( copyJoints[ i ].to, copyJoints[ i ].mod, pos );
					// [EN] Set same local orientation axis on the target head joint. / [RU] Задать ту же локальную ось ориентации целевому суставу головы.
					headAnimator->SetJointAxis( copyJoints[ i ].to, copyJoints[ i ].mod, axis );
				}
			}
		}

		// update rotation
		// [EN] Existing comment "update rotation" above: advance the entity's parametric preview physics to current time. / [RU] Существующий комментарий «update rotation» выше: продвинуть параметрическую физику предпросмотра до текущего времени.
		RunPhysics();

		// [EN] Read current Euler angles from the parametric physics object. / [RU] Прочитать текущие углы Эйлера из параметрической физики.
		physicsObj.GetAngles( ang );
		// [EN] Configure unlimited linear angular extrapolation starting at current angles `ang`: yaw speed = g_testModelRotate * 360 / 60 = g_testModelRotate * 6 degrees/second, pitch/roll 0, zero base speed, with NOSTOP so the preview keeps rotating continuously. / [RU] Задать бесконечную линейную угловую экстраполяцию от текущих углов `ang`: скорость yaw = g_testModelRotate * 360 / 60 = g_testModelRotate * 6 градусов/с, pitch/roll 0, нулевая базовая скорость, с NOSTOP — предпросмотр вращается непрерывно.
		physicsObj.SetAngularExtrapolation( extrapolation_t(EXTRAPOLATION_LINEAR|EXTRAPOLATION_NOSTOP), gameLocal.time, 0, ang, idAngles( 0, g_testModelRotate.GetFloat() * 360.0f / 60.0f, 0 ), ang_zero );

		// [EN] Get the preview physics clip model (may be NULL if no mins/maxs/size box was created). / [RU] Получить клип-модель физики предпросмотра (может быть NULL, если бокс из mins/maxs/size не создавался).
		idClipModel *clip = physicsObj.GetClipModel();
		// [EN] Relink clip only when both clip model and model definition exist (needs the "origin" joint). / [RU] Перепривязывать клип только если есть и клип-модель, и описание модели (нужен сустав "origin").
		if ( clip && animator.ModelDef() ) {
			// [EN] Local vector: world position computed from the animation's origin joint. / [RU] Локальный вектор: мировая позиция из сустава origin анимации.
			idVec3 neworigin;
			// [EN] Local matrix: receives the origin joint axis (shadows outer `axis`; only used as output here). / [RU] Локальная матрица: получает ось сустава origin (затеняет внешнюю `axis`; здесь только выход).
			idMat3 axis;
			// [EN] Local variable: handle of the model's "origin" joint. / [RU] Локальная переменная: handle сустава "origin" модели.
			jointHandle_t joint;

			// [EN] Look up the root "origin" joint handle on the body animator. / [RU] Найти handle корневого сустава "origin" в аниматоре тела.
			joint = animator.GetJointHandle( "origin" );
			// [EN] Get origin joint transform at current time into neworigin/axis (return value not checked; assumes an "origin" joint exists). / [RU] Получить трансформ сустава origin на текущее время в neworigin/axis (результат не проверяется; предполагается наличие сустава "origin").
			animator.GetJointTransform( joint, gameLocal.time, neworigin, axis );
			// [EN] Convert joint origin to world: subtract model visual offset, rotate by preview physics axis, add entity origin. / [RU] Перевести origin сустава в мир: вычесть визуальное смещение модели, повернуть осью физики предпросмотра, прибавить origin сущности.
			neworigin = ( ( neworigin - animator.ModelDef()->GetVisualOffset() ) * physicsObj.GetAxis() ) + GetPhysics()->GetOrigin();
			// [EN] Relink the preview clip model to the clip world at the new origin, keeping its current axis and owner this (body id 0). / [RU] Перепривязать клип-модель предпросмотра в мир коллизий по новой позиции origin, сохранив текущую ось и владельца this (body id 0).
			clip->Link( gameLocal.clip, this, 0, neworigin, clip->GetAxis() );
		}
	}

	// [EN] Update the animation channels/skeleton for the entity at current time (called every Think even without TH_THINK). / [RU] Обновить каналы анимации/скелет сущности на текущее время (вызывается каждый Think даже без TH_THINK).
	UpdateAnimation();
	// [EN] Present the preview entity to the renderer with its current animation/pose. / [RU] Передать сущность предпросмотра рендереру с текущей анимацией/позой.
	Present();

	// [EN] Debug print only for the active tracked test model when g_showTestModelFrame is non-zero and an animation is selected. / [RU] Отладочный вывод только для активной отслеживаемой тестовой модели, когда g_showTestModelFrame ненулевой и выбрана анимация.
	if ( ( gameLocal.testmodel == this ) && g_showTestModelFrame.GetInteger() && anim ) {
		// [EN] Print body animation full name, current frame/total frames and elapsed seconds (console colors ^5/^7); statement continues on the next line with time calculation. / [RU] Вывести полное имя анимации тела, текущий кадр/всего кадров и прошедшие секунды (цвета консоли ^5/^7); оператор продолжается на следующей строке расчётом времени.
		gameLocal.Printf( "^5 Anim: ^7%s  ^5Frame: ^7%d/%d  Time: %.3f\n", animator.AnimFullName( anim ), animator.CurrentAnim( ANIMCHANNEL_ALL )->GetFrameNumber( gameLocal.time ),
			animator.CurrentAnim( ANIMCHANNEL_ALL )->NumFrames(), MS2SEC( gameLocal.time - animator.CurrentAnim( ANIMCHANNEL_ALL )->GetStartTime() ) );
		// [EN] If a head animation is also active, print its separate frame/time line below the body line. / [RU] Если активна и анимация головы, вывести отдельную строку её кадров/времени под строкой тела.
		if ( headAnim ) {
			// [EN] Print head animation name, current frame/total frames and elapsed seconds with console colors; statement continues on next line. / [RU] Вывести имя анимации головы, текущий кадр/всего кадров и прошедшие секунды с цветами консоли; оператор продолжается на следующей строке.
			gameLocal.Printf( "^5 Head: ^7%s  ^5Frame: ^7%d/%d  Time: %.3f\n\n", headAnimator->AnimFullName( headAnim ), headAnimator->CurrentAnim( ANIMCHANNEL_ALL )->GetFrameNumber( gameLocal.time ),
				headAnimator->CurrentAnim( ANIMCHANNEL_ALL )->NumFrames(), MS2SEC( gameLocal.time - headAnimator->CurrentAnim( ANIMCHANNEL_ALL )->GetStartTime() ) );
		// [EN] No head animation: still add two newlines after the body line for spacing. / [RU] Анимации головы нет: всё равно добавить два перевода строки после строки тела.
		} else {
			// [EN] Print a blank separator line when no head animation is shown. / [RU] Вывести пустую разделительную строку, если анимация головы не показывается.
			gameLocal.Printf( "\n\n" );
		}
	}
}

/*
================
idTestModel::NextAnim
================
*/
/*
================
[EN] idTestModel::NextAnim: switches the preview to the next body animation
     (wrapping from the last valid index back to 1; index 0 means "no anim").
     Updates starttime/animtime/animname, clears headAnim, and if a head exists
     clears all head channels, tries to play the same animation name on the
     head (falling back to "idle"), and extends animtime to the head length if
     it is longer. Prints body/head animation info to the console, then sets
     mode = -1 and frame = 1 so Think reapplies the animation in the current
     g_testModelAnimate mode. Affects only the preview model.
[RU] idTestModel::NextAnim: переключает предпросмотр на следующую анимацию тела
     (с переходом от последнего допустимого индекса обратно к 1; индекс 0
     означает «нет анимации»). Обновляет starttime/animtime/animname, сбрасывает
     headAnim и, если есть голова, очищает все её каналы, пытается найти на
     голове анимацию с тем же именем (иначе "idle") и увеличивает animtime до
     длины анимации головы, если она длиннее. Печатает информацию о
     анимациях тела/головы в консоль, затем ставит mode = -1 и frame = 1,
     чтобы Think заново применил анимацию в текущем режиме g_testModelAnimate.
     Влияет только на модель предпросмотра.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
================
*/
void idTestModel::NextAnim( const idCmdArgs &args ) {
	// [EN] No animations on this model: nothing to switch to. / [RU] У этой модели нет анимаций: переключать нечего.
	if ( !animator.NumAnims() ) {
		// [EN] Return without changes. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Advance to the next 1-based animation index. / [RU] Перейти к следующему 1-based индексу анимации.
	anim++;
	// [EN] Past the last animation index (NumAnims includes index 0 sentinel)? / [RU] Вышли за последний индекс анимации (NumAnims включает служебный индекс 0)?
	if ( anim >= animator.NumAnims() ) {
		// anim 0 is no anim
		// [EN] Existing comment "anim 0 is no anim" above: wrap around to animation index 1 (skip no-animation index 0). / [RU] Существующий комментарий «anim 0 is no anim» выше: перейти к индексу 1 (пропуская индекс 0 «без анимации»).
		anim = 1;
	}

	// [EN] Reset animation cycle start time to current game time. / [RU] Сбросить время начала цикла анимации на текущее игровое время.
	starttime = gameLocal.time;
	// [EN] Get body animation duration in ms (may be extended by longer head animation below). / [RU] Получить длительность анимации тела в мс (может быть увеличена более длинной анимацией головы ниже).
	animtime = animator.AnimLength( anim );
	// [EN] Remember full body animation name for console output and head lookup. / [RU] Запомнить полное имя анимации тела для вывода в консоль и поиска на голове.
	animname = animator.AnimFullName( anim );
	// [EN] Clear current head animation index before looking for a matching animation. / [RU] Сбросить индекс текущей анимации головы перед поиском подходящей.
	headAnim = 0;
	// [EN] If an attached head animator exists, set up its synchronized animation. / [RU] Если есть аниматор прикреплённой головы, настроить её синхронную анимацию.
	if ( headAnimator ) {
		// [EN] Immediately clear all animation channels on the head (blend time 0). / [RU] Немедленно очистить все каналы анимации головы (время смешивания 0).
		headAnimator->ClearAllAnims( gameLocal.time, 0 );
		// [EN] Try to find an animation with the same full name on the head animator. / [RU] Попытаться найти анимацию с тем же полным именем в аниматоре головы.
        headAnim = headAnimator->GetAnim( animname );
		// [EN] No matching head animation? / [RU] Подходящая анимация головы не найдена?
		if ( !headAnim ) {
			// [EN] Fall back to the head's "idle" animation. / [RU] Использовать запасную анимацию головы "idle".
			headAnim = headAnimator->GetAnim( "idle" );
		}

		// [EN] If a head animation exists and is longer than the body animation, use its length for the whole cycle timer. / [RU] Если анимация головы есть и длиннее тела, использовать её длительность для общего таймера цикла.
		if ( headAnim && ( headAnimator->AnimLength( headAnim ) > animtime ) ) {
			// [EN] Extend animtime to the longer head animation length. / [RU] Увеличить animtime до большей длительности анимации головы.
			animtime = headAnimator->AnimLength( headAnim );
		}
	}

	// [EN] Print body animation name, seconds (ms/1000 and ms%1000) and frame count for the developer. / [RU] Вывести в консоль имя анимации тела, секунды (мс/1000 и мс%1000) и число кадров для разработчика.
	gameLocal.Printf( "anim '%s', %d.%03d seconds, %d frames\n", animname.c_str(), animator.AnimLength( anim ) / 1000, animator.AnimLength( anim ) % 1000, animator.NumFrames( anim ) );
	// [EN] If a head animation was selected, also print its info. / [RU] Если анимация головы выбрана, вывести и её информацию.
	if ( headAnim ) {
		// [EN] Print head animation full name, duration and frame count. / [RU] Вывести полное имя анимации головы, длительность и число кадров.
		gameLocal.Printf( "head '%s', %d.%03d seconds, %d frames\n", headAnimator->AnimFullName( headAnim ), headAnimator->AnimLength( headAnim ) / 1000, headAnimator->AnimLength( headAnim ) % 1000, headAnimator->NumFrames( headAnim ) );
	}

	// reset the anim
	// [EN] Existing comment "reset the anim" above: set mode = -1 so Think sees a mode mismatch and reapplies the new animation in the current g_testModelAnimate mode. / [RU] Существующий комментарий «reset the anim» выше: поставить mode = -1, чтобы Think увидел несовпадение режима и заново применил новую анимацию в текущем режиме g_testModelAnimate.
	mode = -1;
	// [EN] Start frame-by-frame preview from frame 1. / [RU] Начать покадровый предпросмотр с кадра 1.
	frame = 1;
}

/*
================
idTestModel::PrevAnim
================
*/
/*
================
[EN] idTestModel::PrevAnim: switches the preview to the previous body animation
     (wrapping from index 0/negative to NumAnims-1, the last valid 1-based
     animation). Mirrors NextAnim: updates timing/name (clearing headAnim twice
     in the original - once before decrementing and again before head setup),
     clears head channels, looks up the same animation name on the head with
     fallback "idle", extends animtime to a longer head animation, prints body
     and head info, then resets mode = -1 and frame = 1 so Think reapplies it.
     Affects only the preview model.
[RU] idTestModel::PrevAnim: переключает предпросмотр на предыдущую анимацию тела
     (с переходом из 0/отрицательного индекса к NumAnims-1, последнему
     допустимому 1-based индексу). Повторяет NextAnim: обновляет время/имя
     (в оригинале headAnim сбрасывается дважды — перед уменьшением и снова
     перед настройкой головы), очищает каналы головы, ищет на голове анимацию
     с тем же именем с запасной "idle", увеличивает animtime до более длинной
     анимации головы, печатает информацию тела и головы, затем ставит
     mode = -1 и frame = 1, чтобы Think применил её заново. Влияет только на
     модель предпросмотра.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
================
*/
void idTestModel::PrevAnim( const idCmdArgs &args ) {
	// [EN] No animations on this model: nothing to switch. / [RU] У этой модели нет анимаций: переключать нечего.
	if ( !animator.NumAnims() ) {
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Clear head animation index before stepping back (original clears it again later too). / [RU] Сбросить индекс анимации головы перед шагом назад (в оригинале позже сбрасывается ещё раз).
	headAnim = 0;
	// [EN] Move to the previous 1-based body animation index. / [RU] Перейти к предыдущему 1-based индексу анимации тела.
	anim--;
	// [EN] Underflowed below 0? / [RU] Ушли ниже 0?
	if ( anim < 0 ) {
		// [EN] Wrap to the last valid animation index (NumAnims-1 because NumAnims counts sentinel 0). / [RU] Перейти к последнему допустимому индексу (NumAnims-1, т.к. NumAnims учитывает служебный 0).
		anim = animator.NumAnims() - 1;
	}

	// [EN] Reset cycle start time to now. / [RU] Сбросить время начала цикла на текущее.
	starttime = gameLocal.time;
	// [EN] Read body animation duration in ms. / [RU] Прочитать длительность анимации тела в мс.
	animtime = animator.AnimLength( anim );
	// [EN] Remember full body animation name. / [RU] Запомнить полное имя анимации тела.
	animname = animator.AnimFullName( anim );
	// [EN] Redundant headAnim = 0 (already done before decrement, kept as in original). / [RU] Повторный headAnim = 0 (уже был до уменьшения; оставлен как в оригинале).
	headAnim = 0;
	// [EN] Set up matching head animation if head exists. / [RU] Настроить подходящую анимацию головы, если голова есть.
	if ( headAnimator ) {
		// [EN] Clear all head animation channels immediately (blend 0). / [RU] Немедленно очистить все каналы анимации головы (смешивание 0).
		headAnimator->ClearAllAnims( gameLocal.time, 0 );
		// [EN] Look for the same full animation name on the head. / [RU] Найти то же полное имя анимации на голове.
        headAnim = headAnimator->GetAnim( animname );
		// [EN] No matching head animation? / [RU] Подходящая анимация головы не найдена?
		if ( !headAnim ) {
			// [EN] Fall back to "idle". / [RU] Использовать запасную "idle".
			headAnim = headAnimator->GetAnim( "idle" );
		}

		// [EN] Does a head animation exist and last longer than the body animation? / [RU] Есть анимация головы и она длиннее анимации тела?
		if ( headAnim && ( headAnimator->AnimLength( headAnim ) > animtime ) ) {
			// [EN] Use the longer head animation duration for animtime. / [RU] Использовать большую длительность анимации головы для animtime.
			animtime = headAnimator->AnimLength( headAnim );
		}
	}

	// [EN] Print body animation name, seconds and frame count. / [RU] Вывести имя анимации тела, секунды и число кадров.
	gameLocal.Printf( "anim '%s', %d.%03d seconds, %d frames\n", animname.c_str(), animator.AnimLength( anim ) / 1000, animator.AnimLength( anim ) % 1000, animator.NumFrames( anim ) );
	// [EN] Print head animation info if one is active. / [RU] Вывести информацию об анимации головы, если она активна.
	if ( headAnim ) {
		// [EN] Print head animation full name, duration and frame count. / [RU] Вывести полное имя анимации головы, длительность и число кадров.
		gameLocal.Printf( "head '%s', %d.%03d seconds, %d frames\n", headAnimator->AnimFullName( headAnim ), headAnimator->AnimLength( headAnim ) / 1000, headAnimator->AnimLength( headAnim ) % 1000, headAnimator->NumFrames( headAnim ) );
	}

	// reset the anim
	// [EN] Existing comment "reset the anim" above: set mode = -1 so Think reapplies the new animation. / [RU] Существующий комментарий «reset the anim» выше: поставить mode = -1, чтобы Think заново применил новую анимацию.
	mode = -1;
	// [EN] Reset frame-by-frame counter to 1. / [RU] Сбросить счётчик кадров на 1.
	frame = 1;
}

/*
================
idTestModel::NextFrame
================
*/
/*
================
[EN] idTestModel::NextFrame: advances the preview one frame when there is a
     selected body animation and g_testModelAnimate is 3 or 5 (frame-by-frame
     modes with continuous/fixed origin). Wraps from the last frame back to 1,
     prints the body animation and frame using console colors, and sets
     mode = -1 so Think applies SetFrame with the new frame next tick. Head
     animation is stepped using the same index by Think. Preview only.
[RU] idTestModel::NextFrame: переводит предпросмотр на один кадр вперёд, если
     выбрана анимация тела и g_testModelAnimate равен 3 или 5 (покадровые
     режимы с непрерывным/фиксированным origin). Переход с последнего кадра
     обратно на 1, печать анимации тела и кадра с цветами консоли и mode = -1,
     чтобы Think применил SetFrame с новым кадром на следующем тике. Голова
     сдвигается тем же индексом в Think. Только предпросмотр.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
================
*/
void idTestModel::NextFrame( const idCmdArgs &args ) {
	// [EN] Ignore if no animation or current cvar mode is not frame-by-frame mode 3 or 5. / [RU] Игнорировать, если нет анимации или текущий режим cvar не покадровый 3 или 5.
	if ( !anim || ( ( g_testModelAnimate.GetInteger() != 3 ) && ( g_testModelAnimate.GetInteger() != 5 ) ) ) {
		// [EN] Return without changing frame. / [RU] Выйти без изменения кадра.
		return;
	}

	// [EN] Step to the next frame number. / [RU] Перейти к следующему номеру кадра.
	frame++;
	// [EN] Past the last frame of the current animation? / [RU] Вышли за последний кадр текущей анимации?
	if ( frame > animator.NumFrames( anim ) ) {
		// [EN] Wrap to first frame. / [RU] Перейти к первому кадру.
		frame = 1;
	}

	// [EN] Print current body animation full name and frame/total with console colors (two lines plus blank line). / [RU] Вывести полное имя анимации тела и кадр/всего с цветами консоли (две строки и пустая строка).
	gameLocal.Printf( "^5 Anim: ^7%s\n^5Frame: ^7%d/%d\n\n", animator.AnimFullName( anim ), frame, animator.NumFrames( anim ) );

	// reset the anim
	// [EN] Existing comment "reset the anim" above: set mode = -1 so Think reapplies the selected frame. / [RU] Существующий комментарий «reset the anim» выше: поставить mode = -1, чтобы Think заново применил выбранный кадр.
	mode = -1;
}

/*
================
idTestModel::PrevFrame
================
*/
/*
================
[EN] idTestModel::PrevFrame: steps the preview one frame backward in
     frame-by-frame modes (g_testModelAnimate 3 or 5) when a body animation is
     selected. Underflow below frame 1 wraps to the animation's last frame;
     prints the animation/frame to console; sets mode = -1 so Think reapplies
     SetFrame next tick. Preview only.
[RU] idTestModel::PrevFrame: переводит предпросмотр на один кадр назад в
     покадровых режимах (g_testModelAnimate 3 или 5), если выбрана анимация
     тела. При уходе ниже кадра 1 переход к последнему кадру анимации; печатает
     анимацию/кадр в консоль; ставит mode = -1, чтобы Think заново применил
     SetFrame на следующем тике. Только предпросмотр.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
================
*/
void idTestModel::PrevFrame( const idCmdArgs &args ) {
	// [EN] Ignore unless an animation is selected and mode is frame-by-frame 3 or 5. / [RU] Игнорировать, если анимация не выбрана или режим не покадровый 3 или 5.
	if ( !anim || ( ( g_testModelAnimate.GetInteger() != 3 ) && ( g_testModelAnimate.GetInteger() != 5 ) ) ) {
		// [EN] Return without changing frame. / [RU] Выйти без изменения кадра.
		return;
	}

	// [EN] Step to the previous frame number. / [RU] Перейти к предыдущему номеру кадра.
	frame--;
	// [EN] Underflowed below frame 1? / [RU] Ушли ниже кадра 1?
	if ( frame < 1 ) {
		// [EN] Wrap to the last frame of the current animation. / [RU] Перейти к последнему кадру текущей анимации.
		frame = animator.NumFrames( anim );
	}

	// [EN] Print current body animation name and frame/total with console colors. / [RU] Вывести имя анимации тела и кадр/всего с цветами консоли.
	gameLocal.Printf( "^5 Anim: ^7%s\n^5Frame: ^7%d/%d\n\n", animator.AnimFullName( anim ), frame, animator.NumFrames( anim ) );

	// reset the anim
	// [EN] Existing comment "reset the anim" above: mode = -1 forces Think to reapply the frame. / [RU] Существующий комментарий «reset the anim» выше: mode = -1 заставляет Think заново применить кадр.
	mode = -1;
}

/*
================
idTestModel::TestAnim
================
*/
/*
================
[EN] idTestModel::TestAnim: handles "testanim <animname>" for the preview.
     Prints usage and returns if no name argument. Resolves the name on the
     body animator via GetAnim (see disabled #if 0 legacy block above it for
     Maya .ma/.mb on-the-fly export using idModelExport/customAnim/newanim;
     not compiled here). If index 0, prints "Animation '%s' not found." and
     returns. Stores anim, starttime, body animtime, clears headAnim, and if a
     head exists clears its channels and tries to find a matching head
     animation. ORIGINAL QUIRK: it looks up headAnim with `animname` (the
     previously selected body animation) BEFORE assigning `animname = name`
     near the end, so the head lookup uses the old name (or empty/idle on the
     first call). If no matching animation, falls back to "idle" and warns if
     even idle is missing; extends animtime to a longer head animation. Sets
     animname to the requested key, prints body animation info, then sets
     mode = -1 so Think reapplies playback. Unlike Next/Prev it does not reset
     `frame`, so frame-by-frame modes keep the previous frame number. Preview
     only; normal game entities are unaffected.
[RU] idTestModel::TestAnim: обрабатывает "testanim <animname>" для
     предпросмотра. Печатает использование и выходит без аргумента имени.
     Ищет имя в аниматоре тела через GetAnim (см. отключённый блок #if 0 выше —
     устаревший экспорт Maya .ma/.mb на лету через idModelExport/customAnim/
     newanim; здесь не компилируется). При индексе 0 печатает "Animation '%s'
     not found." и выходит. Сохраняет anim, starttime, animtime тела, очищает
     headAnim и, если голова есть, очищает её каналы и пытается найти
     подходящую анимацию головы. ОСОБЕННОСТЬ ОРИГИНАЛА: headAnim ищется по
     `animname` (имени предыдущей выбранной анимации тела) ДО присваивания
     `animname = name` ближе к концу, поэтому поиск на голове использует старое
     имя (или пустое/idle при первом вызове). Если совпадения нет — запасная
     "idle" с предупреждением, если нет и её; animtime увеличивается до более
     длинной анимации головы. В конце animname получает запрошенное имя,
     печатается информация анимации тела, mode = -1 для повторного применения
     в Think. В отличие от Next/Prev `frame` не сбрасывается, поэтому
     покадровые режимы сохраняют старый номер кадра. Только предпросмотр; на
     обычные игровые сущности не влияет.
@param args [EN] Console arguments; args[1] is the animation name / [RU] Аргументы консоли; args[1] — имя анимации
================
*/
void idTestModel::TestAnim( const idCmdArgs &args ) {
	// [EN] Local string: requested animation name copied from args.Argv(1). / [RU] Локальная строка: запрошенное имя анимации из args.Argv(1).
	idStr			name;
	// [EN] Local variable: 1-based body animation index returned by GetAnim (0 = not found). / [RU] Локальная переменная: 1-based индекс анимации тела из GetAnim (0 = не найдено).
	int				animNum;
	// [EN] Local pointer: only used by the disabled #if 0 custom animation path (stays NULL in the active build). / [RU] Локальный указатель: используется только отключённой веткой #if 0 (в активной сборке остаётся NULL).
	const idAnim	*newanim;

	// [EN] Need at least one animation name argument after the command. / [RU] Нужен хотя бы один аргумент имени анимации после команды.
	if ( args.Argc() < 2 ) {
		// [EN] Print command usage to the console. / [RU] Вывести использование команды в консоль.
		gameLocal.Printf( "usage: testanim <animname>\n" );
		// [EN] Abort with no changes. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Initialize pointer to NULL (only the disabled custom path could set it). / [RU] Инициализировать указатель NULL (только отключённый путь мог бы его задать).
	newanim = NULL;

	// [EN] Copy first argument (animation name) into local idStr name. / [RU] Скопировать первый аргумент (имя анимации) в локальную idStr name.
	name = args.Argv( 1 );
// [EN] Preprocessor #if 0: the Maya .ma/.mb live-export branch below is disabled in this build; only its comments document the legacy code. / [RU] Препроцессор #if 0: ветка живого экспорта Maya .ma/.mb ниже отключена в этой сборке; комментарии лишь документируют устаревший код.
#if 0
	// [EN] Disabled legacy branch for Maya source files (.ma/.mb). / [RU] Отключённая устаревшая ветка для исходников Maya (.ma/.mb).
	if ( strstr( name, ".ma" ) || strstr( name, ".mb" ) ) {
		// [EN] Disabled: temporary array of synchronized MD5 animation pointers (up to ANIM_MaxSyncedAnims). / [RU] Отключено: временный массив указателей синхронизированных MD5-анимаций (до ANIM_MaxSyncedAnims).
		const idMD5Anim	*md5anims[ ANIM_MaxSyncedAnims ];
		// [EN] Disabled: exporter helper that would convert Maya files into engine assets. / [RU] Отключено: помощник экспорта для преобразования файлов Maya в ассеты движка.
		idModelExport exporter;
		// [EN] Disabled: export the animation from the .ma/.mb file. / [RU] Отключено: экспорт анимации из файла .ma/.mb.
		exporter.ExportAnim( name );
		// [EN] Disabled: switch name extension to the exported MD5 animation extension. / [RU] Отключено: сменить расширение имени на расширение экспортированной MD5-анимации.
		name.SetFileExtension( MD5_ANIM_EXT );
		// [EN] Disabled: load the first exported MD5 animation from animationLib. / [RU] Отключено: загрузить первую экспортированную MD5-анимацию из animationLib.
		md5anims[ 0 ] = animationLib.GetAnim( name );
		// [EN] Disabled: success if the exported animation was found. / [RU] Отключено: успех, если экспортированная анимация найдена.
		if ( md5anims[ 0 ] ) {
			// [EN] Disabled: configure the temporary customAnim with the model def and exported MD5 anim. / [RU] Отключено: настроить временный customAnim описанием модели и экспортированной MD5-анимацией.
			customAnim.SetAnim( animator.ModelDef(), name, name, 1, md5anims );
			// [EN] Disabled: point newanim at the temporary custom animation. / [RU] Отключено: направить newanim на временную пользовательскую анимацию.
			newanim = &customAnim;
		// [EN] Disabled: end md5anims[0] check. / [RU] Отключено: конец проверки md5anims[0].
		}
	// [EN] Disabled: non-Maya name falls back to normal animator lookup. / [RU] Отключено: не-Maya имя идёт в обычный поиск по аниматору.
	} else {
		// [EN] Disabled: lookup animation index by name. / [RU] Отключено: поиск индекса анимации по имени.
		animNum = animator.GetAnim( name );
	// [EN] Disabled: end non-Maya branch. / [RU] Отключено: конец ветки не-Maya.
	}
// [EN] Preprocessor #else: in the active build only normal animator lookup is compiled (see next line). / [RU] Препроцессор #else: в активной сборке компилируется только обычный поиск по аниматору (см. следующую строку).
#else
	// [EN] Active build: resolve requested animation name in the body animator (returns 1-based index or 0). / [RU] Активная сборка: найти запрошенное имя анимации в аниматоре тела (возвращает 1-based индекс или 0).
	animNum = animator.GetAnim( name );
// [EN] Preprocessor #endif: end of the #if 0 legacy export block. / [RU] Препроцессор #endif: конец отключённого блока экспорта #if 0.
#endif

	// [EN] Index 0 means animation not found. / [RU] Индекс 0 означает, что анимация не найдена.
	if ( !animNum ) {
		// [EN] Report missing animation name in console. / [RU] Сообщить об отсутствующей анимации в консоль.
		gameLocal.Printf( "Animation '%s' not found.\n", name.c_str() );
		// [EN] Leave preview unchanged. / [RU] Оставить предпросмотр без изменений.
		return;
	}

	// [EN] Select the found body animation index. / [RU] Выбрать найденный индекс анимации тела.
	anim = animNum;
	// [EN] Record animation start time (ms). / [RU] Запомнить время старта анимации (мс).
	starttime = gameLocal.time;
	// [EN] Read body animation length in ms. / [RU] Прочитать длительность анимации тела в мс.
	animtime = animator.AnimLength( anim );
	// [EN] Clear head animation index before head lookup. / [RU] Сбросить индекс анимации головы перед поиском на голове.
	headAnim = 0;
	// [EN] Configure head animation if a head exists. / [RU] Настроить анимацию головы, если голова есть.
	if ( headAnimator ) {
		// [EN] Clear all head animation channels immediately (blend 0). / [RU] Немедленно очистить все каналы анимации головы (смешивание 0).
		headAnimator->ClearAllAnims( gameLocal.time, 0 );
		// [EN] ORIGINAL QUIRK: lookup uses `animname` before it is set to the requested `name` below, so this uses the previously selected animation name (empty on first call). / [RU] ОСОБЕННОСТЬ ОРИГИНАЛА: поиск идёт по `animname` до присваивания запрошенного `name` ниже, то есть по имени предыдущей анимации (пусто при первом вызове).
        headAnim = headAnimator->GetAnim( animname );
		// [EN] No matching head animation found? / [RU] Подходящая анимация головы не найдена?
		if ( !headAnim ) {
			// [EN] Fall back to the head's "idle" animation. / [RU] Использовать запасную анимацию головы "idle".
			headAnim = headAnimator->GetAnim( "idle" );
			// [EN] Even "idle" is missing on the head? / [RU] Даже "idle" отсутствует на голове?
			if ( !headAnim ) {
				// [EN] Warn that no idle anim exists for the head. / [RU] Предупредить, что запасной анимации idle для головы нет.
				gameLocal.Printf( "Missing 'idle' anim for head.\n" );
			}
		}

		// [EN] If a head animation is active and longer than the body animation, extend the cycle duration. / [RU] Если анимация головы активна и длиннее тела, увеличить длительность цикла.
		if ( headAnim && ( headAnimator->AnimLength( headAnim ) > animtime ) ) {
			// [EN] Set animtime to the longer head animation length. / [RU] Задать animtime по большей длительности анимации головы.
			animtime = headAnimator->AnimLength( headAnim );
		}
	}

	// [EN] Store the requested animation name for console output/next head lookup (done after head lookup above). / [RU] Сохранить запрошенное имя анимации для вывода и следующего поиска на голове (после поиска на голове выше).
	animname = name;
	// [EN] Print body animation name, seconds and frame count for the developer. / [RU] Вывести имя анимации тела, секунды и число кадров для разработчика.
	gameLocal.Printf( "anim '%s', %d.%03d seconds, %d frames\n", animname.c_str(), animator.AnimLength( anim ) / 1000, animator.AnimLength( anim ) % 1000, animator.NumFrames( anim ) );

	// reset the anim
	// [EN] Existing comment "reset the anim" above: set mode = -1 so Think reapplies the selected animation in the current cvar mode (frame number is left unchanged). / [RU] Существующий комментарий «reset the anim» выше: поставить mode = -1, чтобы Think заново применил выбранную анимацию в текущем режиме cvar (номер кадра не меняется).
	mode = -1;
}

/*
=====================
idTestModel::BlendAnim
=====================
*/
/*
================
[EN] idTestModel::BlendAnim: blends two body animations for preview. Requires
     args: "testblend <anim1> <anim2> <frames>" (otherwise prints usage).
     Looks up anim1 and anim2 through gameLocal.testmodel->animator (directly
     using the global active preview rather than this->animator); missing
     animation prints an error and returns. Stores animname from args[2],
     starts anim1 with CycleAnim blend 0, then starts anim2 with CycleAnim
     blend time FRAME2MS(atoi(args[3])) so the model blends from anim1 to
     anim2 over that many frames; sets anim=anim2 and headAnim=0. Original
     quirks: starttime/animtime/mode are not updated, so mode 0's periodic
     restart timer can cut the blend short; headAnim is cleared but the head
     animator channels are not cleared here. Affects only the preview model.
[RU] idTestModel::BlendAnim: смешивает две анимации тела для предпросмотра.
     Требует аргументы "testblend <anim1> <anim2> <frames>" (иначе печатает
     использование). Ищет anim1 и anim2 через gameLocal.testmodel->animator
     (используется глобальный активный предпросмотр, а не this->animator);
     при отсутствии анимации печатает ошибку и выходит. Сохраняет animname из
     args[2], запускает anim1 через CycleAnim со смешиванием 0, затем anim2
     через CycleAnim со временем смешивания FRAME2MS(atoi(args[3])) — модель
     переходит от anim1 к anim2 за указанное число кадров; ставит anim=anim2 и
     headAnim=0. Особенности оригинала: starttime/animtime/mode не обновляются,
     поэтому таймер перезапуска режима 0 может прервать смешивание; headAnim
     сбрасывается, но каналы аниматора головы здесь не очищаются. Влияет только
     на модель предпросмотра.
@param args [EN] Console arguments: args[1]=first anim, args[2]=second anim, args[3]=blend frames / [RU] Аргументы консоли: args[1]=первая анимация, args[2]=вторая, args[3]=кадры смешивания
================
*/
void idTestModel::BlendAnim( const idCmdArgs &args ) {
	// [EN] Local variable: 1-based index of the first (source) animation. / [RU] Локальная переменная: 1-based индекс первой (исходной) анимации.
	int anim1;
	// [EN] Local variable: 1-based index of the second (target/blended-to) animation. / [RU] Локальная переменная: 1-based индекс второй (целевой) анимации.
	int anim2;

	// [EN] Need three arguments: anim1, anim2 and blend frame count. / [RU] Нужны три аргумента: anim1, anim2 и число кадров смешивания.
	if ( args.Argc() < 4 ) {
		// [EN] Print blend command usage. / [RU] Вывести использование команды смешивания.
		gameLocal.Printf( "usage: testblend <anim1> <anim2> <frames>\n" );
		// [EN] Abort without changing animations. / [RU] Выйти без изменения анимаций.
		return;
	}

	// [EN] Resolve first animation name via the global active test model's animator. / [RU] Найти имя первой анимации в аниматоре глобальной активной тестовой модели.
	anim1 = gameLocal.testmodel->animator.GetAnim( args.Argv( 1 ) );
	// [EN] First animation not found? / [RU] Первая анимация не найдена?
	if ( !anim1 ) {
		// [EN] Report missing first animation by name. / [RU] Сообщить об отсутствии первой анимации по имени.
		gameLocal.Printf( "Animation '%s' not found.\n", args.Argv( 1 ) );
		// [EN] Abort unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Resolve second animation name. / [RU] Найти имя второй анимации.
	anim2 = gameLocal.testmodel->animator.GetAnim( args.Argv( 2 ) );
	// [EN] Second animation not found? / [RU] Вторая анимация не найдена?
	if ( !anim2 ) {
		// [EN] Report missing second animation by name. / [RU] Сообщить об отсутствии второй анимации по имени.
		gameLocal.Printf( "Animation '%s' not found.\n", args.Argv( 2 ) );
		// [EN] Abort unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Name the currently previewed (target) animation as args[2] for console/lookup. / [RU] Запомнить имя текущей (целевой) анимации как args[2] для консоли/поиска.
	animname = args.Argv( 2 );
	// [EN] Start first animation immediately (blend time 0) on all channels. / [RU] Запустить первую анимацию сразу (время смешивания 0) на всех каналах.
	animator.CycleAnim( ANIMCHANNEL_ALL, anim1, gameLocal.time, 0 );
	// [EN] Start second animation over the same channel with blend time = frames from args[3] converted with FRAME2MS; it blends from the first animation. / [RU] Запустить вторую анимацию на том же канале со временем смешивания = кадры из args[3] через FRAME2MS; идёт переход от первой анимации.
	animator.CycleAnim( ANIMCHANNEL_ALL, anim2, gameLocal.time, FRAME2MS( atoi( args.Argv( 3 ) ) ) );

	// [EN] Track the second animation as current body animation (so Next/Prev continue from it). / [RU] Считать вторую анимацию текущей анимацией тела (чтобы Next/Prev продолжали с неё).
	anim = anim2;
	// [EN] Disable head animation index for this blend (head channels are left as-is in original). / [RU] Отключить индекс анимации головы для этого смешивания (каналы головы в оригинале не трогаются).
	headAnim = 0;
}

/***********************************************************************

	Testmodel console commands

***********************************************************************/

/*
=============================================================================
[EN] Existing banner above translated: "Testmodel console commands" - the
     following static methods are console command handlers exposed for the
     developer test model. Original function description: "Makes the current
     test model permanent, allowing you to place multiple test models".
[RU] Перевод баннера выше: «Консольные команды testmodel» — следующие
     статические методы являются обработчиками консольных команд для
     отладочной тестовой модели. Оригинальное описание функции: «Делает
     текущую тестовую модель постоянной, позволяя размещать несколько
     тестовых моделей».
=============================================================================
*/
/*
=================
idTestModel::KeepTestModel_f

Makes the current test model permanent, allowing you to place
multiple test models
=================
*/
/*
=================
[EN] idTestModel::KeepTestModel_f: console command that "keeps" the current
     preview model permanently in the level. If no gameLocal.testmodel is
     active, prints "No active testModel." and returns. Otherwise prints
     "modelDef <pointer> kept" and simply clears gameLocal.testmodel = NULL
     without deleting the entity, so the next testmodel command cannot remove
     it and you can spawn multiple preview models. Affects only developer
     preview entities in the current level session.
[RU] idTestModel::KeepTestModel_f: консольная команда, «оставляющая» текущую
     модель предпросмотра навсегда в уровне. Если gameLocal.testmodel не
     активна, печатает "No active testModel." и выходит. Иначе печатает
     "modelDef <указатель> kept" и просто очищает gameLocal.testmodel = NULL,
     не удаляя сущность, поэтому следующая команда testmodel не сможет её
     удалить и можно создать несколько моделей предпросмотра. Влияет только на
     отладочные сущности предпросмотра в текущей сессии уровня.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
=================
*/
void idTestModel::KeepTestModel_f( const idCmdArgs &args ) {
	// [EN] Is any tracked test model active? / [RU] Есть ли активная отслеживаемая тестовая модель?
	if ( !gameLocal.testmodel ) {
		// [EN] Inform the developer there is nothing to keep. / [RU] Сообщить разработчику, что сохранять нечего.
		gameLocal.Printf( "No active testModel.\n" );
		// [EN] Return without changes. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Print the kept model pointer (renderEntity.hModel) for console feedback. / [RU] Вывести указатель сохранённой модели (renderEntity.hModel) в консоль.
	gameLocal.Printf( "modelDef %p kept\n", gameLocal.testmodel->renderEntity.hModel );

	// [EN] Detach the global pointer without deleting the entity: the preview stays in the world permanently. / [RU] Отвязать глобальный указатель без удаления сущности: предпросмотр остаётся в мире навсегда.
	gameLocal.testmodel = NULL;
}

/*
=================
idTestModel::TestSkin_f

Sets a skin on an existing testModel
=================
*/
/*
=================
[EN] idTestModel::TestSkin_f: console command "testskin [skinname]". Original
     banner above says "Sets a skin on an existing testModel". Requires a local
     player and gameLocal.CheatsOk() (cheats enabled); otherwise silently
     returns. If no active test model exists, prints "No active testModel".
     With no argument prints "removing testSkin." and calls SetSkin(NULL) to
     restore the model's default skin; with args[1] resolves the skin
     declaration via declManager->FindSkin(name) and applies it. The local
     offset/idDict variables and the banner phrase "delete" are leftovers:
     the code only checks activity, it does not delete the test model. Affects
     only the developer preview model's skin.
[RU] idTestModel::TestSkin_f: консольная команда "testskin [имя_скина]".
     Оригинальный баннер выше: «Устанавливает скин существующей testModel».
     Требует локального игрока и gameLocal.CheatsOk() (читы включены); иначе
     молча выходит. Если активной тестовой модели нет, печатает "No active
     testModel". Без аргумента печатает "removing testSkin." и вызывает
     SetSkin(NULL), возвращая скин по умолчанию; с args[1] находит декларацию
     скина через declManager->FindSkin(name) и применяет его. Локальные
     offset/idDict и слово "delete" в комментарии — наследие: код лишь
     проверяет наличие активной модели, но не удаляет её. Влияет только на скин
     отладочной модели предпросмотра.
@param args [EN] Console arguments; optional args[1] = skin name / [RU] Аргументы консоли; необязательный args[1] = имя скина
=================
*/
void idTestModel::TestSkin_f( const idCmdArgs &args ) {
	// [EN] Local vector offset: declared but unused in this function (original leftover). / [RU] Локальный вектор offset: объявлен, но не используется (наследие оригинала).
	idVec3		offset;
	// [EN] Local string: skin name from args[1]. / [RU] Локальная строка: имя скина из args[1].
	idStr		name;
	// [EN] Local pointer: local player used for the cheat/permission guard. / [RU] Локальный указатель: локальный игрок для проверки разрешения/читов.
	idPlayer *	player;
	// [EN] Local dictionary: declared but unused in this function (original leftover). / [RU] Локальный словарь: объявлен, но не используется (наследие оригинала).
	idDict		dict;

	// [EN] Get the local player to verify that someone is in game. / [RU] Получить локального игрока, чтобы убедиться, что игра идёт.
	player = gameLocal.GetLocalPlayer();
	// [EN] Require a local player and allowed cheats (sv_cheats); otherwise the developer command is ignored. / [RU] Требовать локального игрока и разрешённые читы (sv_cheats); иначе отладочная команда игнорируется.
	if ( !player || !gameLocal.CheatsOk() ) {
		// [EN] Silently return when cheats are not allowed. / [RU] Молча выйти, если читы не разрешены.
		return;
	}

	// delete the testModel if active
	// [EN] Existing comment "delete the testModel if active" above is misleading: this actually checks that a test model is active and aborts if not (no deletion). / [RU] Существующий комментарий «delete the testModel if active» выше вводит в заблуждение: здесь проверяется наличие активной тестовой модели и выход, если её нет (удаления нет).
	if ( !gameLocal.testmodel ) {
		// [EN] Tell the developer no preview model is active. / [RU] Сообщить разработчику, что активной модели предпросмотра нет.
		common->Printf( "No active testModel\n" );
		// [EN] Abort without touching anything. / [RU] Выйти, ничего не меняя.
		return;
	}

	// [EN] No skin name argument: remove the currently applied skin. / [RU] Нет аргумента имени скина: снять текущий скин.
	if ( args.Argc() < 2 ) {
		// [EN] Print status to console. / [RU] Вывести статус в консоль.
		common->Printf( "removing testSkin.\n" );
		// [EN] Set NULL skin, restoring the model's default material/skin. / [RU] Выставить NULL-скин, возвращая стандартный материал/скин модели.
		gameLocal.testmodel->SetSkin( NULL );
		// [EN] Done removing skin. / [RU] Снятие скина завершено.
		return;
	}

	// [EN] Copy image skin name from argument 1. / [RU] Скопировать имя скина из аргумента 1.
	name = args.Argv( 1 );
	// [EN] Resolve skin declaration by name and apply it to the preview entity (FindSkin returns null/default on failure handled by SetSkin). / [RU] Найти декларацию скина по имени и применить к сущности предпросмотра (при ошибке FindSkin вернёт null/стандарт, SetSkin обработает).
	gameLocal.testmodel->SetSkin( declManager->FindSkin( name ) );
}

/*
=================
idTestModel::TestShaderParm_f

Sets a shaderParm on an existing testModel
=================
*/
/*
=================
[EN] idTestModel::TestShaderParm_f: console command
     "testshaderparm <parmNum> <float|time>". Original banner above says
     "Sets a shaderParm on an existing testModel". Requires local player and
     CheatsOk(); if no active testModel prints "No active testModel". Requires
     exactly 3 args, otherwise prints usage. Parses parmNum with atoi and
     validates 0 <= parm < MAX_ENTITY_SHADER_PARMS; out-of-range prints an
     error. Value is either the literal string "time" (case-insensitive) ->
     gameLocal.time * -0.001 (negative seconds, typical time-based shader
     parameter) or atof(args[2]). Calls SetShaderParm(parm, value) on the
     preview entity, changing its render material parameters/effects. Only
     the developer preview is affected.
[RU] idTestModel::TestShaderParm_f: консольная команда
     "testshaderparm <parmNum> <float|time>". Оригинальный баннер выше:
     «Устанавливает shaderParm существующей testModel». Требует локального
     игрока и CheatsOk(); если активной testModel нет, печатает "No active
     testModel". Нужно ровно 3 аргумента, иначе печатает использование.
     parmNum разбирается через atoi и проверяется 0 <= parm <
     MAX_ENTITY_SHADER_PARMS; вне диапазона — ошибка. Значение: строка "time"
     (без учёта регистра) -> gameLocal.time * -0.001 (отрицательные секунды,
     типичный временной параметр шейдера), либо atof(args[2]). Вызывает
     SetShaderParm(parm, value) у сущности предпросмотра, меняя параметры
     материала/эффекты. Затрагивается только отладочный предпросмотр.
@param args [EN] args[1] = shader parm index, args[2] = float value or "time" / [RU] args[1] = индекс shader parm, args[2] = число или "time"
=================
*/
void idTestModel::TestShaderParm_f( const idCmdArgs &args ) {
	// [EN] Local vector offset: declared but unused in this function (original leftover). / [RU] Локальный вектор offset: объявлен, но не используется (наследие оригинала).
	idVec3		offset;
	// [EN] Local string name: declared but unused in this function. / [RU] Локальная строка name: объявлена, но не используется.
	idStr		name;
	// [EN] Local pointer: local player used for the cheat/permission guard. / [RU] Локальный указатель: локальный игрок для проверки читов/прав.
	idPlayer *	player;
	// [EN] Local dictionary dict: declared but unused in this function. / [RU] Локальный словарь dict: объявлен, но не используется.
	idDict		dict;

	// [EN] Get the local player for the guard below. / [RU] Получить локального игрока для проверки ниже.
	player = gameLocal.GetLocalPlayer();
	// [EN] Require a local player and cheats allowed. / [RU] Требовать локального игрока и разрешённые читы.
	if ( !player || !gameLocal.CheatsOk() ) {
		// [EN] Silently return if not allowed. / [RU] Молча выйти, если не разрешено.
		return;
	}

	// delete the testModel if active
	// [EN] Existing comment "delete the testModel if active" above is misleading: code checks that an active test model exists and returns if not (no deletion). / [RU] Существующий комментарий «delete the testModel if active» выше вводит в заблуждение: код проверяет наличие активной тестовой модели и выходит, если её нет (без удаления).
	if ( !gameLocal.testmodel ) {
		// [EN] Print that no active preview model exists. / [RU] Вывести, что активной модели предпросмотра нет.
		common->Printf( "No active testModel\n" );
		// [EN] Return without changing anything. / [RU] Выйти, ничего не меняя.
		return;
	}

	// [EN] Require exactly two arguments: <parmNum> and <value|time>. / [RU] Требовать ровно два аргумента: <parmNum> и <значение|time>.
	if ( args.Argc() != 3 ) {
		// [EN] Print command usage line. / [RU] Вывести строку использования команды.
		common->Printf( "USAGE: testShaderParm <parmNum> <float | \"time\">\n" );
		// [EN] Abort on wrong argument count. / [RU] Выйти при неверном числе аргументов.
		return;
	}

	// [EN] Local variable: parse shader parameter index from args[1] with atoi. / [RU] Локальная переменная: разобрать индекс параметра шейдера из args[1] через atoi.
	int	parm = atoi( args.Argv( 1 ) );
	// [EN] Validate shader parameter index range 0..MAX_ENTITY_SHADER_PARMS-1. / [RU] Проверить диапазон индекса параметра шейдера 0..MAX_ENTITY_SHADER_PARMS-1.
	if ( parm < 0 || parm >= MAX_ENTITY_SHADER_PARMS ) {
		// [EN] Report out-of-range parameter number. / [RU] Сообщить о номере параметра вне диапазона.
		common->Printf( "parmNum %i out of range\n", parm );
		// [EN] Abort on invalid parameter index. / [RU] Выйти при неверном индексе параметра.
		return;
	}

	// [EN] Local variable: float shader parameter value to apply. / [RU] Локальная переменная: дробное значение параметра шейдера.
	float	value;
	// [EN] Special value "time" (case-insensitive) means use current game time. / [RU] Особая строка "time" (без учёта регистра) означает использовать текущее игровое время.
	if ( !idStr::Icmp( args.Argv( 2 ), "time" ) ) {
		// [EN] Convert current game time in ms to negative seconds (-0.001 factor); time-based shader stages use this to animate from a reference time. / [RU] Перевести текущее игровое время из мс в отрицательные секунды (множитель -0.001); временные стадии шейдера используют это для анимации от опорного времени.
		value = gameLocal.time * -0.001;
	// [EN] Otherwise parse the explicit float value. / [RU] Иначе разобрать явное дробное значение.
	} else {
		// [EN] Parse args[2] as a float with atof. / [RU] Разобрать args[2] как float через atof.
		value = atof( args.Argv( 2 ) );
	}

	// [EN] Apply the chosen shader parameter/value to the active preview entity's render entity. / [RU] Применить выбранный параметр/значение шейдера к renderEntity активной модели предпросмотра.
	gameLocal.testmodel->SetShaderParm( parm, value );
}

/*
=================
idTestModel::TestModel_f

Creates a static modelDef in front of the current position, which
can then be moved around
=================
*/
/*
=================
[EN] idTestModel::TestModel_f: console command "testmodel <name>" (the main
     developer preview spawner). Requires local player and CheatsOk(); if an
     old test model exists it is deleted and gameLocal.testmodel cleared. If
     no name argument, just stops there (removing the old model). Name can be:
       - an entityDef name -> copy that entityDef dict into dict;
       - a modelDef declaration name -> dict just gets "model" = name;
       - a model path/file -> unless the name starts with '_', append default
         ".ase" extension; if name contains ".ma" or ".mb", run idModelExport
         to export it and switch extension to MD5_MESH_EXT; verify with
         renderModelManager->CheckModel, print "Can't register model" and return
         if it fails; then set dict "model" = name.
     Places the preview 100 units along the player's view direction from the
     player physics origin, sets "origin" and "angle" = player yaw + 180 so the
     model faces the viewer, spawns idTestModel::Type with dict, stores it in
     gameLocal.testmodel and sets shader time offset to -MS2SEC(game time).
     Original quirk: no NULL check on the spawn result before dereferencing it.
     Affects only a temporary developer preview; no real game entities change.
[RU] idTestModel::TestModel_f: консольная команда "testmodel <имя>" (основной
     создатель отладочного предпросмотра). Требует локального игрока и
     CheatsOk(); если старая тестовая модель есть, она удаляется, а
     gameLocal.testmodel очищается. Без аргумента имени работа заканчивается
     (просто удалив старую модель). Имя может быть:
       - именем entityDef -> словарь этого entityDef копируется в dict;
       - именем декларации modelDef -> в dict задаётся только "model" = имя;
       - путём/файлом модели -> если имя не начинается с '_', добавить
         расширение по умолчанию ".ase"; если имя содержит ".ma" или ".mb",
         выполнить экспорт через idModelExport и сменить расширение на
         MD5_MESH_EXT; проверить через renderModelManager->CheckModel, при
         неудаче вывести "Can't register model" и выйти; затем задать
         dict "model" = имя.
     Ставит предпросмотр на 100 юнитов по направлению взгляда игрока от origin
     физики игрока, задаёт "origin" и "angle" = yaw игрока + 180, чтобы модель
     была лицом к зрителю, создаёт idTestModel::Type с dict, сохраняет в
     gameLocal.testmodel и ставит смещение времени шейдера
     -MS2SEC(игровое время). Особенность оригинала: результат SpawnEntityType
     разыменовывается без проверки на NULL. Влияет только на временный
     отладочный предпросмотр; реальные игровые сущности не меняются.
@param args [EN] args[1] = entityDef/modelDef/model filename to preview / [RU] args[1] = entityDef/modelDef/имя файла модели для предпросмотра
=================
*/
void idTestModel::TestModel_f( const idCmdArgs &args ) {
	// [EN] Local vector: spawn position 100 units in front of the player. / [RU] Локальный вектор: позиция спавна в 100 юнитах перед игроком.
	idVec3			offset;
	// [EN] Local string: requested entityDef/modelDef/model file name. / [RU] Локальная строка: запрошенное имя entityDef/modelDef/файла модели.
	idStr			name;
	// [EN] Local pointer: local player (position/orientation and cheat guard). / [RU] Локальный указатель: локальный игрок (позиция/ориентация и проверка читов).
	idPlayer *		player;
	// [EN] Local pointer: optional entityDef dictionary found for the name. / [RU] Локальный указатель: найденный при необходимости словарь entityDef.
	const idDict *	entityDef;
	// [EN] Local dictionary: spawn args passed to the new test model entity. / [RU] Локальный словарь: аргументы спавна для новой сущности тестовой модели.
	idDict			dict;

	// [EN] Get local player to attach the preview in front of them. / [RU] Получить локального игрока, чтобы поставить предпросмотр перед ним.
	player = gameLocal.GetLocalPlayer();
	// [EN] Require a local player and allowed cheats. / [RU] Требовать локального игрока и разрешённые читы.
	if ( !player || !gameLocal.CheatsOk() ) {
		// [EN] Silently return when not allowed. / [RU] Молча выйти, если не разрешено.
		return;
	}

	// delete the testModel if active
	// [EN] Existing comment "delete the testModel if active" above: if an old preview model exists, delete it now so only one tracked preview remains. / [RU] Существующий комментарий «delete the testModel if active» выше: если старая модель предпросмотра есть, удалить её, чтобы оставалась одна отслеживаемая.
	if ( gameLocal.testmodel ) {
		// [EN] Destroy the old preview entity (its destructor also cleans up its head and clears the global pointer). / [RU] Уничтожить старую сущность предпросмотра (деструктор также удалит голову и очистит глобальный указатель).
		delete gameLocal.testmodel;
		// [EN] Explicitly clear the global pointer (already done by destructor when matching). / [RU] Явно очистить глобальный указатель (деструктор уже делает это при совпадении).
		gameLocal.testmodel = NULL;
	}

	// [EN] No model name given: old preview was removed; nothing new to spawn. / [RU] Имя модели не задано: старая модель удалена, создавать новую не нужно.
	if ( args.Argc() < 2 ) {
		// [EN] Return without spawning. / [RU] Выйти без создания сущности.
		return;
	}

	// [EN] Copy model argument to local name. / [RU] Скопировать аргумент модели в локальное имя.
	name = args.Argv( 1 );

	// [EN] Try to find an entity definition with this name (false = no error if absent). / [RU] Попытаться найти определение сущности с этим именем (false = без ошибки при отсутствии).
	entityDef = gameLocal.FindEntityDefDict( name, false );
	// [EN] Found an entityDef: use its spawn arguments as base. / [RU] Найден entityDef: использовать его аргументы спавна как основу.
	if ( entityDef ) {
		// [EN] Copy the entityDef key/value dictionary into local dict. / [RU] Скопировать словарь ключ/значение entityDef в локальный dict.
		dict = *entityDef;
	// [EN] Not an entityDef: either a modelDef declaration name or a raw model file. / [RU] Не entityDef: либо имя декларации modelDef, либо файл модели.
	} else {
		// [EN] Is it a declared model definition? / [RU] Это объявленное описание модели (modelDef)?
		if ( declManager->FindType( DECL_MODELDEF, name, false ) ) {
			// [EN] ModelDef name: spawn args only need "model" set to that name. / [RU] Имя modelDef: в аргументах спавна достаточно "model" = это имя.
			dict.Set( "model", name );
		// [EN] Otherwise treat the argument as a model file/path. / [RU] Иначе считать аргумент файлом/путём модели.
		} else {
			// allow map models with underscore prefixes to be tested during development
			// without appending an ase
			// [EN] Existing comments above (dev map models with underscore prefix allowed without .ase): if name does not start with '_', append default file extension. / [RU] Существующие комментарии выше (отладочные map-модели с префиксом '_' без .ase): если имя не начинается с '_', добавить расширение файла по умолчанию.
			if ( name[ 0 ] != '_' ) {
				// [EN] Default extension ".ase" is added when no extension is present. / [RU] Расширение по умолчанию ".ase" добавляется, если расширения нет.
				name.DefaultFileExtension( ".ase" );
			}

			// [EN] Maya source file (.ma/.mb) needs on-the-fly export to engine mesh format. / [RU] Исходник Maya (.ma/.mb) требует экспорта на лету в формат меша движка.
			if ( strstr( name, ".ma" ) || strstr( name, ".mb" ) ) {
				// [EN] Local exporter helper for converting the model file. / [RU] Локальный помощник экспорта для преобразования файла модели.
				idModelExport exporter;
				// [EN] Export the Maya model file to disk. / [RU] Экспортировать файл модели Maya на диск.
				exporter.ExportModel( name );
				// [EN] Switch name extension to the exported MD5 mesh extension. / [RU] Сменить расширение имени на расширение экспортированного MD5-меша.
				name.SetFileExtension( MD5_MESH_EXT );
			}

			// [EN] Verify that the render model manager can register/find the model file. / [RU] Проверить, что менеджер моделей рендера может зарегистрировать/найти файл модели.
			if ( !renderModelManager->CheckModel( name ) ) {
				// [EN] Report unusable model name/path. / [RU] Сообщить о непригодном имени/пути модели.
				gameLocal.Printf( "Can't register model\n" );
				// [EN] Abort without spawning a preview. / [RU] Выйти, не создавая предпросмотр.
				return;
			}
			// [EN] Valid model file: set it as the preview entity's "model" spawn arg. / [RU] Корректный файл модели: задать его как аргумент спавна "model" сущности предпросмотра.
			dict.Set( "model", name );
		}
	}

	// [EN] Spawn position = player physics origin + player view forward * 100 units (directly in front of the view). / [RU] Позиция спавна = origin физики игрока + направление взгляда вперёд * 100 юнитов (прямо перед взглядом).
	offset = player->GetPhysics()->GetOrigin() + player->viewAngles.ToForward() * 100.0f;

	// [EN] Pass the computed spawn position as "origin" in spawn args. / [RU] Передать вычисленную позицию спавна как "origin" в аргументах спавна.
	dict.Set( "origin", offset.ToString() );
	// [EN] Face the preview toward the player: yaw = player view yaw + 180 degrees. / [RU] Повернуть предпросмотр лицом к игроку: yaw = yaw взгляда игрока + 180 градусов.
	dict.Set( "angle", va( "%f", player->viewAngles.yaw + 180.0f ) );
	// [EN] Spawn the idTestModel entity with prepared args and keep it in the global developer preview pointer (no NULL check in original). / [RU] Создать сущность idTestModel с подготовленными аргументами и сохранить её в глобальном указателе отладочного предпросмотра (без проверки NULL в оригинале).
	gameLocal.testmodel = ( idTestModel * )gameLocal.SpawnEntityType( idTestModel::Type, &dict );
	// [EN] Offset shader time by negative current game time so animated materials/particles start at preview spawn. / [RU] Сместить время шейдера на минус текущее игровое время, чтобы анимированные материалы/частицы начинались со спавна предпросмотра.
	gameLocal.testmodel->renderEntity.shaderParms[SHADERPARM_TIMEOFFSET] = -MS2SEC( gameLocal.time );
}

/*
=====================
idTestModel::ArgCompletion_TestModel
=====================
*/
/*
=====================
[EN] idTestModel::ArgCompletion_TestModel: tab-completion callback for the
     "testmodel" console command. Enumerates every entityDef declaration and
     every modelDef declaration, calling callback(command + " " + declName)
     for each, then asks cmdSystem to complete files under "models/" with
     model extensions .lwo, .ase, .md5mesh, .ma, .mb. Development convenience
     only; it does not spawn or modify anything.
[RU] idTestModel::ArgCompletion_TestModel: callback автодополнения по Tab для
     консольной команды "testmodel". Перебирает все декларации entityDef и все
     декларации modelDef, вызывая callback(команда + " " + имя) для каждой,
     затем просит cmdSystem дополнить файлы в "models/" с расширениями модели
     .lwo, .ase, .md5mesh, .ma, .mb. Только удобство разработки; ничего не
     создаёт и не меняет.
@param args [EN] Current console arguments (args[0] = command name) / [RU] Текущие аргументы консоли (args[0] = имя команды)
@param callback [EN] Callback receiving each completed suggestion string / [RU] Колбэк, получающий каждую готовую строку-подсказку
=====================
*/
void idTestModel::ArgCompletion_TestModel( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	// [EN] Local loop variables: index i and number of declarations num. / [RU] Локальные переменные цикла: индекс i и число деклараций num.
	int i, num;

	// [EN] Get count of registered entityDef declarations. / [RU] Получить количество зарегистрированных деклараций entityDef.
	num = declManager->GetNumDecls( DECL_ENTITYDEF );
	// [EN] Iterate all entityDef declarations. / [RU] Перебрать все декларации entityDef.
	for ( i = 0; i < num; i++ ) {
		// [EN] Suggest command + space + entityDef name (false = do not force-load by index). / [RU] Подсказать команду + пробел + имя entityDef (false = не форсировать загрузку по индексу).
		callback( idStr( args.Argv( 0 ) ) + " " + declManager->DeclByIndex( DECL_ENTITYDEF, i , false )->GetName() );
	}
	// [EN] Get count of registered modelDef declarations. / [RU] Получить количество зарегистрированных деклараций modelDef.
	num = declManager->GetNumDecls( DECL_MODELDEF );
	// [EN] Iterate all modelDef declarations. / [RU] Перебрать все декларации modelDef.
	for ( i = 0; i < num; i++ ) {
		// [EN] Suggest command + space + modelDef name. / [RU] Подсказать команду + пробел + имя modelDef.
		callback( idStr( args.Argv( 0 ) ) + " " + declManager->DeclByIndex( DECL_MODELDEF, i , false )->GetName() );
	}
	// [EN] Delegate file completion for models/ files with the listed model/animation extensions. / [RU] Делегировать дополнение файлов в models/ с перечисленными расширениями моделей/анимаций.
	cmdSystem->ArgCompletion_FolderExtension( args, callback, "models/", false, ".lwo", ".ase", ".md5mesh", ".ma", ".mb", NULL );
}

/*
=====================
idTestModel::TestParticleStopTime_f
=====================
*/
/*
=====================
[EN] idTestModel::TestParticleStopTime_f: console command that freezes the
     particle effects on the active preview model at the current game time.
     If no test model exists, prints "No testModel active." and returns.
     Otherwise sets renderEntity.shaderParms[SHADERPARM_PARTICLE_STOPTIME] to
     MS2SEC(gameLocal.time) (seconds) and calls UpdateVisuals() so the
     renderer refreshes the frozen particle pose. Developer preview only.
[RU] idTestModel::TestParticleStopTime_f: консольная команда, замораживающая
     частицы активной модели предпросмотра на текущем игровом времени. Если
     тестовой модели нет, печатает "No testModel active." и выходит. Иначе
     задаёт renderEntity.shaderParms[SHADERPARM_PARTICLE_STOPTIME] =
     MS2SEC(gameLocal.time) (в секундах) и вызывает UpdateVisuals(), чтобы
     рендерер обновил замороженную позу частиц. Только отладочный предпросмотр.
@param args [EN] Console command arguments (unused) / [RU] Аргументы консольной команды (не используются)
=====================
*/
void idTestModel::TestParticleStopTime_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Report that no test model is active. / [RU] Сообщить, что активной тестовой модели нет.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Freeze preview particles at current game time in seconds (SHADERPARM_PARTICLE_STOPTIME). / [RU] Заморозить частицы предпросмотра на текущем игровом времени в секундах (SHADERPARM_PARTICLE_STOPTIME).
	gameLocal.testmodel->renderEntity.shaderParms[SHADERPARM_PARTICLE_STOPTIME] = MS2SEC( gameLocal.time );
	// [EN] Refresh entity visuals so the new particle stop time is applied immediately. / [RU] Обновить визуальные данные сущности, чтобы новая точка остановки частиц применилась сразу.
	gameLocal.testmodel->UpdateVisuals();
}

/*
=====================
idTestModel::TestAnim_f
=====================
*/
/*
=====================
[EN] idTestModel::TestAnim_f: console command "testanim <name>" wrapper. If no
     active test model exists prints "No testModel active." and returns;
     otherwise forwards the console arguments to gameLocal.testmodel->TestAnim
     so the active preview switches to the requested animation. Developer
     preview only; normal entities are unaffected.
[RU] idTestModel::TestAnim_f: обёртка консольной команды "testanim <имя>".
     Если активной тестовой модели нет, печатает "No testModel active." и
     выходит; иначе передаёт аргументы в gameLocal.testmodel->TestAnim, и
     активный предпросмотр переключается на запрошенную анимацию. Только
     отладочный предпросмотр; обычные сущности не затрагиваются.
@param args [EN] Console arguments forwarded to TestAnim (args[1] = anim name) / [RU] Аргументы консоли, передаваемые в TestAnim (args[1] = имя анимации)
=====================
*/
void idTestModel::TestAnim_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Forward arguments to the active preview's TestAnim implementation. / [RU] Передать аргументы в реализацию TestAnim активного предпросмотра.
	gameLocal.testmodel->TestAnim( args );
}


/*
=====================
idTestModel::ArgCompletion_TestAnim
=====================
*/
/*
=====================
[EN] idTestModel::ArgCompletion_TestAnim: tab-completion helper for the
     "testanim" command. If a test model is active, gets its animator and for
     each animator index i from 0 to NumAnims()-1 calls callback with
     "command animFullName(i)". Note the loop starts at 0, which is the
     no-animation sentinel index (its name is empty in original animator), so
     the list can contain an empty suggestion. Development convenience only.
[RU] idTestModel::ArgCompletion_TestAnim: помощник автодополнения по Tab для
     команды "testanim". Если тестовая модель активна, получает её аниматор и
     для каждого индекса i от 0 до NumAnims()-1 вызывает callback со строкой
     "команда animFullName(i)". Цикл начинается с 0 — служебного индекса «без
     анимации» (его имя в оригинальном аниматоре пустое), поэтому список может
     содержать пустую подсказку. Только удобство разработки.
@param args [EN] Current console arguments (args[0] = command) / [RU] Текущие аргументы консоли (args[0] = команда)
@param callback [EN] Callback receiving each animation suggestion / [RU] Колбэк, получающий каждую подсказку анимации
=====================
*/
void idTestModel::ArgCompletion_TestAnim( const idCmdArgs &args, void(*callback)( const char *s ) ) {
	// [EN] Only offer animation names when a preview model is active. / [RU] Предлагать имена анимаций только при активной модели предпросмотра.
	if ( gameLocal.testmodel ) {
		// [EN] Local pointer: active preview's animator. / [RU] Локальный указатель: аниматор активного предпросмотра.
		idAnimator *animator = gameLocal.testmodel->GetAnimator();
		// [EN] Iterate every animator animation index (including sentinel 0). / [RU] Перебрать все индексы анимаций аниматора (включая служебный 0).
		for( int i = 0; i < animator->NumAnims(); i++ ) {
			// [EN] Suggest current command + space + animation full name using va formatting. / [RU] Подсказать текущую команду + пробел + полное имя анимации через форматирование va.
			callback( va( "%s %s", args.Argv( 0 ), animator->AnimFullName( i ) ) );
		}
	}
}

/*
=====================
idTestModel::TestBlend_f
=====================
*/
/*
=====================
[EN] idTestModel::TestBlend_f: console command "testblend <anim1> <anim2>
     <frames>" wrapper. If no active preview model exists prints "No testModel
     active." and returns; otherwise forwards arguments to
     gameLocal.testmodel->BlendAnim to preview blending between two body
     animations. Developer preview only.
[RU] idTestModel::TestBlend_f: обёртка консольной команды
     "testblend <anim1> <anim2> <frames>". Если активной модели предпросмотра
     нет, печатает "No testModel active." и выходит; иначе передаёт аргументы
     в gameLocal.testmodel->BlendAnim для предпросмотра смешивания двух
     анимаций тела. Только отладочный предпросмотр.
@param args [EN] Console arguments forwarded to BlendAnim / [RU] Аргументы консоли, передаваемые в BlendAnim
=====================
*/
void idTestModel::TestBlend_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Forward blend request to the active preview. / [RU] Передать запрос смешивания активному предпросмотру.
	gameLocal.testmodel->BlendAnim( args );
}

/*
=====================
idTestModel::TestModelNextAnim_f
=====================
*/
/*
=====================
[EN] idTestModel::TestModelNextAnim_f: console wrapper that switches the active
     test model to its next body/head animation via NextAnim; prints "No
     testModel active." if none. Developer preview only.
[RU] idTestModel::TestModelNextAnim_f: консольная обёртка, переключающая активную
     тестовую модель на следующую анимацию тела/головы через NextAnim;
     печатает "No testModel active." если модели нет. Только предпросмотр.
@param args [EN] Console arguments forwarded to NextAnim / [RU] Аргументы консоли, передаваемые в NextAnim
=====================
*/
void idTestModel::TestModelNextAnim_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Switch active preview to next animation. / [RU] Переключить активный предпросмотр на следующую анимацию.
	gameLocal.testmodel->NextAnim( args );
}

/*
=====================
idTestModel::TestModelPrevAnim_f
=====================
*/
/*
=====================
[EN] idTestModel::TestModelPrevAnim_f: console wrapper that switches the active
     test model to its previous body/head animation via PrevAnim; prints "No
     testModel active." if none. Developer preview only.
[RU] idTestModel::TestModelPrevAnim_f: консольная обёртка, переключающая
     активную тестовую модель на предыдущую анимацию тела/головы через
     PrevAnim; печатает "No testModel active." если модели нет. Только
     предпросмотр.
@param args [EN] Console arguments forwarded to PrevAnim / [RU] Аргументы консоли, передаваемые в PrevAnim
=====================
*/
void idTestModel::TestModelPrevAnim_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Switch active preview to previous animation. / [RU] Переключить активный предпросмотр на предыдущую анимацию.
	gameLocal.testmodel->PrevAnim( args );
}

/*
=====================
idTestModel::TestModelNextFrame_f
=====================
*/
/*
=====================
[EN] idTestModel::TestModelNextFrame_f: console wrapper that advances the
     active preview one frame (only meaningful in frame-by-frame modes 3/5)
     via NextFrame; prints "No testModel active." if none. Preview only.
[RU] idTestModel::TestModelNextFrame_f: консольная обёртка, переводящая
     активный предпросмотр на один кадр вперёд (имеет смысл только в
     покадровых режимах 3/5) через NextFrame; печатает "No testModel active."
     если модели нет. Только предпросмотр.
@param args [EN] Console arguments forwarded to NextFrame / [RU] Аргументы консоли, передаваемые в NextFrame
=====================
*/
void idTestModel::TestModelNextFrame_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Step active preview to the next animation frame. / [RU] Перевести активный предпросмотр на следующий кадр анимации.
	gameLocal.testmodel->NextFrame( args );
}

/*
=====================
idTestModel::TestModelPrevFrame_f
=====================
*/
/*
=====================
[EN] idTestModel::TestModelPrevFrame_f: console wrapper that steps the active
     preview back one frame (only meaningful in frame-by-frame modes 3/5) via
     PrevFrame; prints "No testModel active." if none. Preview only.
[RU] idTestModel::TestModelPrevFrame_f: консольная обёртка, переводящая
     активный предпросмотр на один кадр назад (имеет смысл только в
     покадровых режимах 3/5) через PrevFrame; печатает "No testModel active."
     если модели нет. Только предпросмотр.
@param args [EN] Console arguments forwarded to PrevFrame / [RU] Аргументы консоли, передаваемые в PrevFrame
=====================
*/
void idTestModel::TestModelPrevFrame_f( const idCmdArgs &args ) {
	// [EN] No active preview model? / [RU] Нет активной модели предпросмотра?
	if ( !gameLocal.testmodel ) {
		// [EN] Print no active test model message. / [RU] Вывести сообщение об отсутствии активной тестовой модели.
		gameLocal.Printf( "No testModel active.\n" );
		// [EN] Return unchanged. / [RU] Выйти без изменений.
		return;
	}

	// [EN] Step active preview to the previous animation frame. / [RU] Перевести активный предпросмотр на предыдущий кадр анимации.
	gameLocal.testmodel->PrevFrame( args );
}
