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

// [EN] Include guard macro __GAME_EDIT_H__: prevents this header from being included more than once in one translation unit.
// [RU] Include guard macro __GAME_EDIT_H__: макрос защиты от повторного включения заголовка в одной единице трансляции.
#ifndef __GAME_EDIT_H__
#define __GAME_EDIT_H__


/*
===============================================================================
[EN] File overview (GameEdit.h): declarations for Doom 3's in-game editing
	 helpers. There are three independent pieces:
	   1) idCursor3D - an invisible idEntity following the mouse/drag target
	      with an idForce_Drag force; it draws debug arrows while editing.
	   2) idDragEntity - the "drag" mode of the player (g_dragEntity): grabs an
	      entity with a ray (trace), keeps the grabbed point in entity space
	      and drives a cursor entity + idForce_Drag every frame.
	   3) idEditEntities - entity selection helper used by g_editEntityMode
	      (in-game entity inspector / editing keys). It collects selectable
	      entity classes and tracks the selected list.
	 Terms: entity = idEntity object placed in a map; trace = ray/shape sweep
	 returning trace_t; joint = skeleton joint of an articulated figure;
	 idEntityPtr<T> = safe (spawn-id checked) pointer to an entity.

[RU] Обзор файла (GameEdit.h): объявления вспомогательных средств для
	 внутриигрового редактирования Doom 3. Здесь три независимые части:
	   1) idCursor3D - невидимая сущность idEntity, за которой тянется
	      idForce_Drag (сила перетаскивания); при редактировании рисует
	      отладочные стрелки.
	   2) idDragEntity - режим «перетаскивания» игрока (g_dragEntity):
	      захватывает сущность лучом (трассировкой), хранит захваченную точку
	      в системе координат сущности и каждый кадр управляет курсором и
	      силой idForce_Drag.
	   3) idEditEntities - помощник выбора сущностей для g_editEntityMode
	      (внутриигровой просмотр/правка сущностей клавишами). Хранит список
	      классов, доступных для выбора, и список выбранных сущностей.
	 Термины: сущность (entity) — объект idEntity, размещённый на карте;
	 трассировка (trace) — «протягивание» луча/формы с результатом trace_t;
	 сустав (joint) — сочленение скелета артикулированной фигуры;
	 idEntityPtr<T> — безопасный указатель на сущность (проверяет spawn id).
===============================================================================
*/
/*
===============================================================================

	Ingame cursor.

===============================================================================
*/

/*
===============================================================================
[EN] idCursor3D: invisible helper entity used while dragging objects in edit
	 mode. It owns an idForce_Drag (a spring-like force that pulls a physics
	 body toward a target point) and the world-space point being dragged to.
	 Created on demand by idDragEntity (new idCursor3D) and deleted in the
	 idDragEntity destructor; its Think() evaluates the drag force and draws
	 debug arrows.

[RU] idCursor3D: невидимая служебная сущность, используемая при
	 перетаскивании объектов в режиме редактирования. Хранит idForce_Drag
	 (силу наподобие пружины, тянущую физическое тело к целевой точке) и
	 мировую точку, к которой тянет курсор. Создаётся по необходимости из
	 idDragEntity (new idCursor3D) и удаляется в деструкторе idDragEntity;
	 Think() вычисляет силу перетаскивания и рисует отладочные стрелки.
===============================================================================
*/
class idCursor3D : public idEntity {
public:
	/*
	====================
	[EN] CLASS_PROTOTYPE: registers idCursor3D in Doom 3's runtime class system
	     (macro is untouched; needed for save/restore and type checks).
	[RU] CLASS_PROTOTYPE: регистрирует idCursor3D в системе классов Doom 3
	     (макрос не изменён; нужен для сохранения/восстановления и проверки типов).
	====================
	*/
	CLASS_PROTOTYPE( idCursor3D );

	/*
	====================
	[EN] idCursor3D: constructor. Zeroes draggedPosition; spawnArgs and physics
	     are set up later by the entity spawner / Spawn().
	[RU] idCursor3D: конструктор. Обнуляет draggedPosition; spawnargs и
	     физика настраиваются позже при спавне сущности / в Spawn().
	====================
	*/
							idCursor3D( void );
	/*
	====================
	[EN] ~idCursor3D: destructor; base idEntity cleanup only (force object
	     `drag` detaches itself from the force list in its own destructor).
	[RU] ~idCursor3D: деструктор; только обычная очистка idEntity (объект
	     силы `drag` сам отвязывается от списка сил в своём деструкторе).
	====================
	*/
							~idCursor3D( void );

	/*
	====================
	[EN] Spawn: overrides idEntity::Spawn but intentionally does nothing; the
	     cursor is configured by idDragEntity::Update(), not by map spawnargs.
	[RU] Spawn: переопределяет idEntity::Spawn, но намеренно ничего не делает;
	     курсор настраивается в idDragEntity::Update(), а не через spawnargs.
	====================
	*/
	void					Spawn( void );
	/*
	====================
	[EN] Present: if TH_UPDATEVISUALS is set, draws two debug arrows in the
	     render world (yellow small arrow and red line to draggedPosition) and
	     clears the flag. Called from Think().
	[RU] Present: если установлен флаг TH_UPDATEVISUALS, рисует в мире
	     рендера две отладочные стрелки (маленькую жёлтую и красную к
	     draggedPosition) и сбрасывает флаг. Вызывается из Think().
	====================
	*/
	void					Present( void );
	/*
	====================
	[EN] Think: per-frame update. While TH_THINK is active it evaluates the
	     drag force (drag.Evaluate(gameLocal.time)), then calls Present().
	[RU] Think: пошаговое обновление. Пока активен TH_THINK, вычисляет силу
	     перетаскивания (drag.Evaluate(gameLocal.time)), затем вызывает Present().
	====================
	*/
	void					Think( void );

	// [EN] drag: spring-like drag force applied by this cursor to the grabbed physics body; Evaluate() is driven by Think().
	// [RU] drag: сила перетаскивания (как пружина), прикладываемая курсором к захваченному телу; Evaluate() вызывается в Think().
	idForce_Drag			drag;
	// [EN] draggedPosition: world-space target point (game units) the dragged entity is pulled toward; set by idDragEntity and drawn in Present().
	// [RU] draggedPosition: целевая точка в мировых координатах (игровые юниты), к которой тянет перетаскиваемую сущность; задаётся idDragEntity и рисуется в Present().
	idVec3					draggedPosition;
};


/*
===============================================================================

	Allows entities to be dragged through the world with physics.

===============================================================================
*/

/*
===============================================================================
[EN] idDragEntity: implements in-game physics dragging (cvar g_dragEntity).
	 Owned by the local player/game and updated each frame with Update().
	 Pressing the drag key traces a ray from the view, selects a body (or a
	 joint of an articulated figure), stores the hit point relative to both
	 the entity and the player, spawns an idCursor3D and lets idForce_Drag
	 pull the body toward the cursor. Supports delete, bind/unbind of the
	 selected entity. Raw ids are resolved through idEntityPtr to avoid
	 dangling pointers after an entity is removed.

[RU] idDragEntity: реализует перетаскивание объектов физикой в игре
	 (cvar g_dragEntity). Принадлежит локальному игроку/игре и обновляется
	 каждый кадр через Update(). При нажатии клавиши перетаскивания из вида
	 пускается луч трассировки, выбирается тело (или сустав артикулированной
	 фигуры), точка попадания запоминается относительно сущности и игрока,
	 создаётся idCursor3D, и сила idForce_Drag тянет тело к курсору. Умеет
	 удалять выбранную сущность, привязывать/отвязывать её. Сырые id
	 проверяются через idEntityPtr, чтобы не держать висячие указатели.
===============================================================================
*/
class idDragEntity {
public:
	/*
	====================
	[EN] idDragEntity: constructor. Sets cursor = NULL and calls Clear() to
	     reset the drag/selection state.
	[RU] idDragEntity: конструктор. Обнуляет cursor и вызывает Clear() для
	     сброса состояния перетаскивания и выделения.
	====================
	*/
							idDragEntity( void );
	/*
	====================
	[EN] ~idDragEntity: destructor. Stops dragging, forgets the selected
	     entity and deletes the owned cursor entity (if one was created).
	[RU] ~idDragEntity: деструктор. Останавливает перетаскивание, забывает
	     выбранную сущность и удаляет принадлежащую ему сущность-курсор.
	====================
	*/
							~idDragEntity( void );

	/*
	====================
	[EN] Clear: resets all drag state (dragEnt, joint, body id, local points,
	     body name) and clears the remembered selected entity.
	[RU] Clear: сбрасывает всё состояние перетаскивания (dragEnt, сустав,
	     id тела, локальные точки, имя тела) и очищает запомненную выбранную
	     сущность.
	====================
	*/
	void					Clear();
	/*
	====================
	[EN] Update: per-frame handler called by the local player. Reads the view
	     ray, handles press/release of the drag key, traces world geometry to
	     pick/drag an entity, updates the drag force target and cursor, and
	     handles delete/bind/unbind keys.
	     @param player [EN] local player whose view and usercmd drive dragging. [RU] локальный игрок, чей вид и usercmd управляют перетаскиванием.
	[RU] Update: покадровый обработчик, вызываемый локальным игроком. Берёт
	     луч вида, обрабатывает нажатие/отпускание клавиши перетаскивания,
	     трассирует геометрию мира, чтобы выбрать/тащить сущность, обновляет
	     цель силы и курсор, обрабатывает клавиши удаления/привязки/отвязки.
	====================
	*/
	void					Update( idPlayer *player );
	/*
	====================
	[EN] SetSelected: remembers the entity selected for later Bind/Unbind/
	     Delete actions (stored as a safe idEntityPtr, so NULL clears it).
	     @param ent [EN] entity to remember as selected, or NULL. [RU] сущность, которую запомнить как выбранную, или NULL.
	[RU] SetSelected: запоминает сущность, выбранную для последующих действий
	     Bind/Unbind/Delete (хранится как безопасный idEntityPtr; NULL очищает).
	====================
	*/
	void					SetSelected( idEntity *ent );
	/*
	====================
	[EN] GetSelected: resolves the remembered selected entity pointer.
	     @return [EN] the selected entity, or NULL if none/gone. [RU] выбранная сущность или NULL, если её нет/она удалена.
	[RU] GetSelected: возвращает указатель на запомненную выбранную сущность.
	====================
	*/
	idEntity *				GetSelected( void ) const { return selected.GetEntity(); }
	/*
	====================
	[EN] DeleteSelected: posts EV_Remove for the selected entity (in-game
	     "delete" editing action) and clears the selection.
	[RU] DeleteSelected: отправляет EV_Remove выбранной сущности
	     (внутриигровое действие «удалить») и очищает выбор.
	====================
	*/
	void					DeleteSelected( void );
	/*
	====================
	[EN] BindSelected: binds the selected physics body to the entity being
	     dragged (or to the drag cursor) so it follows the drag; used by the
	     in-game editing bind command.
	[RU] BindSelected: привязывает физическое тело выбранной сущности к
	     перетаскиваемой сущности (или к курсору), чтобы оно следовало за
	     перетаскиванием; команда привязки внутриигрового редактирования.
	====================
	*/
	void					BindSelected( void );
	/*
	====================
	[EN] UnbindSelected: reverses BindSelected(), restoring the selected
	     entity's normal physics binding.
	[RU] UnbindSelected: отменяет BindSelected(), возвращая выбранной
	     сущности обычную физическую привязку.
	====================
	*/
	void					UnbindSelected( void );

private:
	// [EN] dragEnt: safe pointer to the entity currently being dragged (or NULL). Trailing note: entity being dragged.
	// [RU] dragEnt: безопасный указатель на перетаскиваемую сущность (или NULL). Исходный комментарий: entity being dragged.
	idEntityPtr<idEntity>	dragEnt;			// entity being dragged
	// [EN] joint: skeleton joint index being dragged on an articulated figure, or INVALID_JOINT when dragging a rigid body as a whole.
	// [RU] joint: индекс сустава скелета, который тянут у артикулированной фигуры, или INVALID_JOINT, когда тянут всё твёрдое тело.
	jointHandle_t			joint;				// joint being dragged
	// [EN] id: index (0, 1, ...) of the physics body/articulated part being dragged; original member name is literally `id`.
	// [RU] id: индекс (0, 1, ...) физического тела/части артикулированной фигуры, которую тянут; исходное имя поля — буквально `id`.
	int						id;					// id of body being dragged
	// [EN] localEntityPoint: point on the dragged entity hit by the trace, expressed in the entity's local space (game units).
	// [RU] localEntityPoint: точка на перетаскиваемой сущности, куда попал луч, в локальных координатах сущности (игровые юниты).
	idVec3					localEntityPoint;	// dragged point in entity space
	// [EN] localPlayerPoint: same grab point expressed in the player's local space, used to keep the hold distance stable.
	// [RU] localPlayerPoint: та же точка захвата в локальных координатах игрока; используется, чтобы сохранять дистанцию удержания.
	idVec3					localPlayerPoint;	// dragged point in player space
	// [EN] bodyName: name of the dragged articulated-figure body (used to re-find the body after a detach); empty for simple rigid bodies.
	// [RU] bodyName: имя тела артикулированной фигуры (по нему ищут тело заново после отрыва); пусто для обычных твёрдых тел.
	idStr					bodyName;			// name of the body being dragged
	// [EN] cursor: lazily created idCursor3D helper that owns the drag force; deleted in ~idDragEntity.
	// [RU] cursor: создаваемая по требованию служебная сущность idCursor3D с силой перетаскивания; удаляется в ~idDragEntity.
	idCursor3D *			cursor;				// cursor entity
	// [EN] selected: safe pointer to the last dragged entity (for Bind/Unbind/Delete selected); NULL if none.
	// [RU] selected: безопасный указатель на последнюю перетаскивавшуюся сущность (для Bind/Unbind/Delete); NULL, если нет.
	idEntityPtr<idEntity>	selected;			// last dragged entity

	/*
	====================
	[EN] StopDrag: private helper that drops dragEnt (sets it to NULL) and
	     deactivates TH_THINK on the cursor, ending the current drag.
	[RU] StopDrag: закрытый помощник, который сбрасывает dragEnt (в NULL) и
	     снимает TH_THINK с курсора, завершая текущее перетаскивание.
	====================
	*/
	void					StopDrag( void );
};


/*
===============================================================================

	Handles ingame entity editing.

===============================================================================
*/
/*
===============================================================================
[EN] selectedTypeInfo_s / selectedTypeInfo_t: one selectable entity class entry
	 for idEditEntities. It pairs the runtime class description with the
	 spawnarg key displayed to the player when that class is picked.
[RU] selectedTypeInfo_s / selectedTypeInfo_t: запись об одном выбираемом
	 классе сущностей для idEditEntities. Связывает описание класса в
	 системе типов с ключом spawnargs, который показывается игроку при
	 выборе сущности этого класса.
===============================================================================
*/
typedef struct selectedTypeInfo_s {
	// [EN] typeInfo: pointer to the idTypeInfo descriptor of the selectable class (e.g. idLight::Type); compared with ent->GetType().
	// [RU] typeInfo: указатель на дескриптор idTypeInfo выбираемого класса (например, idLight::Type); сравнивается с ent->GetType().
	idTypeInfo *typeInfo;
	// [EN] textKey: spawnarg name whose value is shown as the edited property (e.g. "texture", "s_shader", "articulatedFigure").
	// [RU] textKey: имя spawnarg, значение которого показывается как редактируемое свойство (например, "texture", "s_shader", "articulatedFigure").
	idStr		textKey;
} selectedTypeInfo_t;

/*
===============================================================================
[EN] idEditEntities: in-game entity selection/bookkeeping used by edit mode
	 (cvar g_editEntityMode: lights, sounds, articulated figures, etc.).
	 SelectEntity() ray-picks an entity among registered classes at most once
	 every 300 ms (nextSelectTime), EntityIsSelectable() checks membership and
	 returns display color/text, DisplayEntities() draws debug outlines for
	 all matching entities. Owned by the game (idGameLocal).

[RU] idEditEntities: учёт выбора сущностей в игре для режима правки
	 (cvar g_editEntityMode: свет, звуки, артикулированные фигуры и т.п.).
	 SelectEntity() выбирает сущность лучом среди зарегистрированных
	 классов не чаще раза в 300 мс (nextSelectTime), EntityIsSelectable()
	 проверяет принадлежность и выдаёт цвет/текст, DisplayEntities() рисует
	 отладочные контуры всех подходящих сущностей. Принадлежит игре
	 (idGameLocal).
===============================================================================
*/
class idEditEntities {
public:
	/*
	====================
	[EN] idEditEntities: constructor. Initialises the selection throttle timer
	     and empty lists.
	[RU] idEditEntities: конструктор. Инициализирует таймер ограничения
	     выбора и пустые списки.
	====================
	*/
							idEditEntities( void );
	/*
	====================
	[EN] SelectEntity: casts a 4096-unit ray from origin along dir, tries each
	     selectable class in order and, if a selectable entity is hit, clears
	     the old selection, adds the new one and opens its editing dialog.
	     Throttled to one attempt per 300 ms; requires g_editEntityMode != 0.
	     @param origin [EN] ray start in world space (game units). [RU] начало луча в мировых координатах (игровые юниты).
	     @param dir [EN] normalised ray direction. [RU] нормированное направление луча.
	     @param skip [EN] entity to ignore during tracing (usually the player). [RU] сущность, которую игнорировать при трассировке (обычно игрок).
	     @return [EN] true if a selectable entity was found/selected, false otherwise. [RU] true, если выбираемая сущность найдена и выбрана, иначе false.
	[RU] SelectEntity: пускает луч длиной 4096 юнитов из origin по dir,
	     перебирает выбираемые классы по порядку и при попадании очищает
	     старый выбор, добавляет новую сущность и открывает её диалог правки.
	     Не чаще одного раза в 300 мс; требует g_editEntityMode != 0.
	====================
	*/
	bool					SelectEntity( const idVec3 &origin, const idVec3 &dir, const idEntity *skip );
	/*
	====================
	[EN] AddSelectedEntity: marks ent->fl.selected = true and appends the
	     entity to selectedEntities if not already present.
	     @param ent [EN] entity to mark as selected. [RU] сущность, помечаемая как выбранная.
	[RU] AddSelectedEntity: ставит ent->fl.selected = true и добавляет
	     сущность в selectedEntities, если её там ещё нет.
	====================
	*/
	void					AddSelectedEntity( idEntity *ent );
	/*
	====================
	[EN] RemoveSelectedEntity: removes ent from selectedEntities (does not
	     clear ent->fl.selected itself).
	     @param ent [EN] entity to remove from the selection list. [RU] сущность, удаляемая из списка выбранных.
	[RU] RemoveSelectedEntity: удаляет ent из selectedEntities (сам флаг
	     ent->fl.selected здесь не сбрасывается).
	====================
	*/
	void					RemoveSelectedEntity( idEntity *ent );
	/*
	====================
	[EN] ClearSelectedEntities: resets fl.selected on every remembered entity
	     and empties selectedEntities.
	[RU] ClearSelectedEntities: сбрасывает fl.selected у всех запомненных
	     сущностей и очищает selectedEntities.
	====================
	*/
	void					ClearSelectedEntities( void );
	/*
	====================
	[EN] DisplayEntities: rebuilds selectableEntityClasses from the current
	     g_editEntityMode and draws colored debug bounds/names for matching
	     entities near the local player's view.
	[RU] DisplayEntities: заново заполняет selectableEntityClasses по
	     текущему g_editEntityMode и рисует цветные отладочные рамки/имена
	     подходящих сущностей рядом с видом локального игрока.
	====================
	*/
	void					DisplayEntities( void );
	/*
	====================
	[EN] EntityIsSelectable: checks whether ent's class is in
	     selectableEntityClasses; optionally returns the debug color (red if
	     selected, else yellow/blue/green by class index) and the textKey.
	     @param ent [EN] entity to test. [RU] проверяемая сущность.
	     @param color [EN] optional output RGBA debug color; may be NULL. [RU] необязательный выходной цвет RGBA для отладки; может быть NULL.
	     @param text [EN] optional output idStr receiving the class textKey; may be NULL. [RU] необязательная выходная строка idStr с textKey класса; может быть NULL.
	     @return [EN] true if the entity's type matches a selectable class. [RU] true, если тип сущности совпадает с выбираемым классом.
	[RU] EntityIsSelectable: проверяет, входит ли класс ent в
	     selectableEntityClasses; при необходимости возвращает отладочный
	     цвет (красный для выбранной, иначе жёлтый/синий/зелёный по индексу
	     класса) и textKey.
	====================
	*/
	bool					EntityIsSelectable( idEntity *ent, idVec4 *color = NULL, idStr *text = NULL );
private:
	// [EN] nextSelectTime: earliest gameLocal.time (milliseconds) when SelectEntity() may pick again; gives 300 ms throttle.
	// [RU] nextSelectTime: ближайшее gameLocal.time (миллисекунды), когда SelectEntity() снова может выбирать; пауза 300 мс.
	int						nextSelectTime;
	// [EN] selectableEntityClasses: list of selectable class descriptors rebuilt by DisplayEntities(); order also picks the debug color.
	// [RU] selectableEntityClasses: список описателей выбираемых классов, перестраивается в DisplayEntities(); порядок также задаёт отладочный цвет.
	idList<selectedTypeInfo_t> selectableEntityClasses;
	// [EN] selectedEntities: raw-point list of currently selected entities (cleared/rebuilt only via edit helpers).
	// [RU] selectedEntities: список сырых указателей на выбранные сущности (очищается/меняется только через помощников редактирования).
	idList<idEntity *>		selectedEntities;
};

#endif /* !__GAME_EDIT_H__ */
