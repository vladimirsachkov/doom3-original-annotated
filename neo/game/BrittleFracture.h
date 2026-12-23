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
[EN] File overview (BrittleFracture.h): breakable static geometry built from
     the boundary representation of a render model. A wall, window or glass
     panel looks solid until damage; then it splits into shard_t pieces that
     get rigid-body physics, fall, bounce and fade. This changes the level
     visually and can open new paths for the player.
[RU] Обзор файла (BrittleFracture.h): разрушаемая статическая геометрия из
     граничного представления рендер-модели. Стена, окно или стекло выглядят
     целыми до получения урона; затем объект распадается на куски shard_t с
     жёсткой физикой, которые падают, отскакивают и исчезают. Это меняет уровень
     визуально и может открыть игроку новые проходы.
=============================================================================
*/
#ifndef __GAME_BRITTLEFRACTURE_H__
#define __GAME_BRITTLEFRACTURE_H__


/*
===============================================================================

B-rep Brittle Fracture - Static entity using the boundary representation
of the render model which can fracture.

===============================================================================
*/

/*
====================
shard_s / shard_t
[EN] One fragment of a brittle fracture object. Holds its polygon shape,
     collision model, attached decals, neighbour edges, optional rigid body and
     island membership. After shatter, each dropped shard becomes a physical
     piece of debris the player can see bouncing on the floor.
[RU] Один осколок разрушаемого объекта. Хранит форму полигона, модель
     столкновений, прикреплённые декали, соседние рёбра, необязательное твёрдое
     тело и номер острова. После разрушения отсоединённый осколок становится
     физическим обломком, который игрок видит отскакивающим от пола.
====================
*/
typedef struct shard_s {
	// [EN] Collision model of this shard (used by bullets, player and physics after it falls); part of the multi-model static physics. / [RU] Модель столкновений осколка (для пуль, игрока и физики после падения); входит в мультимодельную статическую физику.
	idClipModel *				clipModel;
	// [EN] Polygon outline and texture coordinates of the shard in its local space; determines visible shape and is used for decals/fracture. / [RU] Полигон контура и текстурные координаты осколка в локальном пространстве; задаёт видимую форму и используется для декалей/разлома.
	idFixedWinding				winding;
	// [EN] Decal polygons (bullet holes, scorch marks) attached to this shard; removed when the shard drops and fades. / [RU] Полигоны декалей (пулевые отверстия, подпалины), прикреплённые к осколку; удаляются, когда осколок падает и исчезает.
	idList<idFixedWinding *>	decals;
	// [EN] Per-edge flag: true if this edge of the shard is shared with another shard; used to find connected groups/islands. / [RU] Флаг для каждого ребра: true, если ребро общее с другим осколком; используется для поиска связных групп/островов.
	idList<bool>				edgeHasNeighbour;
	// [EN] Neighbouring shards sharing edges with this one; they detach references when this shard drops or is removed. / [RU] Соседние осколки, имеющие общие рёбра; при падении/удалении осколка ссылки на него очищаются.
	idList<struct shard_s *>	neighbours;
	// [EN] Rigid-body physics for a dropped shard (mass, gravity, friction, bounce); inactive while the shard is still attached. / [RU] Физика твёрдого тела для отсоединённого осколка (масса, гравитация, трение, отскок); неактивна, пока осколок ещё держится.
	idPhysics_RigidBody			physicsObj;
	// [EN] gameLocal.time (ms) when the shard started falling, or -1 while still attached; drives physics updates and fade/removal timer. / [RU] gameLocal.time (мс), когда осколок начал падать, или -1, пока он прикреплён; управляет физикой и таймером исчезновения.
	int							droppedTime;
	// [EN] True if this shard lies on the outer boundary of the original surface; helps decide whether a fragment is a floating island. / [RU] true, если осколок лежит на внешней границе исходной поверхности; помогает определить «плавающий остров».
	bool						atEdge;
	// [EN] Connected-component (island) number assigned by DropFloatingIslands; identifies fragments cut off from the rest of the object. / [RU] Номер связного компонента (острова), назначаемый в DropFloatingIslands; обозначает фрагменты, отрезанные от остального объекта.
	int							islandNum;
} shard_t;


/*
====================
idBrittleFracture
[EN] Destructible static entity (wall, glass, panel) that renders from a
     boundary-representation mesh and can fracture into physics-driven shards.
     Receives damage, projects decals, shatters into pieces and lets the player
     break through or see a new passage. Gameplay effect: destructible
     environment, debris, changed collision/traversability.
[RU] Разрушаемая статическая сущность (стена, стекло, панель), рисуемая из
     граничного представления и распадающаяся на осколки с физикой. Получает
     урон, наносит декали, разлетается на куски и позволяет игроку сломать
     препятствие или увидеть новый проход. Игровой эффект: разрушаемое окружение,
     обломки, изменение проходимости и столкновений.
====================
*/
class idBrittleFracture : public idEntity {

public:
	// [EN] Registers idBrittleFracture in the Doom 3 class system so maps can spawn it and scripts can reference it. / [RU] Регистрирует idBrittleFracture в системе классов Doom 3, чтобы карты могли её создать и скрипты сослаться.
	CLASS_PROTOTYPE( idBrittleFracture );

	// [EN] Constructor: clears materials/settings, bounds and render cache, allows fracture and enables network sync; actual shards are created in Spawn. / [RU] Конструктор: обнуляет материалы/настройки, границы и кэш рендера, разрешает разрушение и включает сетевую синхронизацию; осколки создаются в Spawn.
								idBrittleFracture( void );
	// [EN] Destructor: frees decals and shards and releases the render model/entity so broken walls do not leak memory. / [RU] Деструктор: освобождает декали и осколки и освобождает рендер-модель/сущность, чтобы разрушенные стены не теряли память.
	virtual						~idBrittleFracture( void );

	// [EN] Saves all fracture settings, remaining shards, their physics/decals/neighbours and dropped state into a savegame; loading keeps the wall in the same broken state. / [RU] Сохраняет настройки разрушения, оставшиеся осколки, их физику/декали/соседей и состояние падения в сохранение; после загрузки стена остаётся в том же разрушенном состоянии. / @param savefile [EN] Save file being written / [RU] Файл сохранения для записи
	void						Save( idSaveGame *savefile ) const;
	// [EN] Restores fracture settings and shards from a savegame, rebuilding the broken geometry and simulating/visualizing the saved state. / [RU] Восстанавливает настройки разрушения и осколки из сохранения, восстанавливая разрушенную геометрию и сохранённое состояние физики/вида. / @param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
	void						Restore( idRestoreGame *savefile );

	// [EN] Spawn: reads shard/decal/physics settings and health from spawnArgs, creates fracture shards from the render model, links neighbours and sets up the dynamic render callback; makes this Map object breakable. / [RU] Spawn: читает настройки осколков/декалей/физики и здоровье из spawnArgs, создаёт осколки из рендер-модели, связывает соседей и ставит динамический рендер-колбэк; делает объект карты разрушаемым.
	void						Spawn( void );

	// [EN] Present: rebuilds the dynamic render model from intact and dropped shards (fades out old ones) and sends it to the renderer; this is what the player sees as the wall changes when pieces break off. / [RU] Present: пересобирает динамическую рендер-модель из целых и упавших осколков (старые затухают) и передаёт её рендереру; так игрок видит, как стена меняется при откалывании кусков.
	virtual void				Present( void );
	// [EN] Think: ages/removes faded shards, runs rigid-body physics for dropped pieces, recalculates bounds and removes the entity when no shards remain. Affects visible debris and collisions, not unrelated game logic. / [RU] Think: удаляет устаревшие исчезнувшие осколки, считает физику упавших кусков, пересчитывает границы и удаляет сущность, когда осколков не осталось. Влияет на видимые обломки и коллизии, а не на остальную логику игры.
	virtual void				Think( void );
	/*
	[EN] ApplyImpulse: applies an impulse to a dropped shard, or shatters the
	     intact wall when its health is <= 0 and fracture is allowed. Used by
	     explosions/weapons/physics contacts; changes how the wall reacts to hits.
	[RU] ApplyImpulse: применяет импульс к упавшему осколку или раскалывает целую
	     стену, если её здоровье <= 0 и разрушение разрешено. Используется
	     взрывами/оружием/физикой; меняет реакцию стены на удары.
	@param ent [EN] Entity that applied the impulse / [RU] Сущность, применившая импульс
	@param id [EN] Shard index (as collision id) / [RU] Индекс осколка (как id коллизии)
	@param point [EN] World point of application / [RU] Точка приложения в мире
	@param impulse [EN] Impulse vector / [RU] Вектор импульса
	*/
	virtual void				ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
	/*
	[EN] AddForce: applies a continuous force to a dropped shard or triggers
	     Shatter on an intact wall whose health is already <= 0. Affects debris
	     motion and wall breaking from forces.
	[RU] AddForce: применяет постоянную силу к упавшему осколку или запускает
	     Shatter для целой стены с уже нулевым здоровьем. Влияет на движение
	     обломков и разрушение стены от сил.
	@param ent [EN] Entity applying the force / [RU] Сущность, применившая силу
	@param id [EN] Shard index / [RU] Индекс осколка
	@param point [EN] World point of application / [RU] Точка приложения в мире
	@param force [EN] Force vector / [RU] Вектор силы
	*/
	virtual void				AddForce( idEntity *ent, int id, const idVec3 &point, const idVec3 &force );
	/*
	[EN] AddDamageEffect: called when a projectile/attack hits the wall; projects
	     a decal (bullet hole) and plays the hit/shatter sound unless fracture is
	     disabled. Changes visible surface damage and lets the player see hits.
	[RU] AddDamageEffect: вызывается при попадании снаряда/атаки в стену; наносит
	     декаль (отверстие от пули) и проигрывает звук попадания/осыпания, если
	     разрушение не отключено. Меняет видимые повреждения поверхности и даёт
	     игроку понять, куда он попал.
	@param collision [EN] Trace collision point/normal/id / [RU] Точка/нормаль/id столкновения
	@param velocity [EN] Projectile velocity at impact / [RU] Скорость снаряда при ударе
	@param damageDefName [EN] Damage definition name for sound/decals / [RU] Имя damage-определения для звука/декалей
	*/
	virtual void				AddDamageEffect( const trace_t &collision, const idVec3 &velocity, const char *damageDefName );
	/*
	[EN] Killed: called when health reaches zero; if fracture is enabled, activates
	     targets and marks the entity broken (stops taking damage, becomes a trigger)
	     so broken walls can fire map logic and let things pass.
	[RU] Killed: вызывается при здоровье 0; если разрушение включено, активирует
	     цели и помечает сущность разрушенной (больше не получает урон, становится
	     триггером), чтобы сломанная стена запускала логику карты и пропускала объекты.
	@param inflictor [EN] Entity that caused the damage / [RU] Сущность-источник урона
	@param attacker [EN] Attacker for kill credit / [RU] Атакующий для учёта убийства
	@param damage [EN] Amount of damage dealt / [RU] Нанесённый урон
	@param dir [EN] Direction of the hit / [RU] Направление удара
	@param location [EN] Hit location index (body part) / [RU] Индекс места попадания
	*/
	virtual void				Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

	/*
	[EN] ProjectDecal: builds a decal polygon around point in direction dir and
	     clips it onto every shard's winding; on server sends EVENT_PROJECT_DECAL
	     to clients and plays the shatter/bullethole sound. Visible damage only.
	[RU] ProjectDecal: строит полигон декали вокруг точки по направлению dir и
	     обрезает его по неразбитым/видимым осколкам; на сервере шлёт клиентам
	     EVENT_PROJECT_DECAL и проигрывает звук осыпания/пулевого отверстия.
	     Меняет только видимые повреждения.
	@param point [EN] World position of the hit / [RU] Мировая точка попадания
	@param dir [EN] Surface normal / direction of decal axis / [RU] Нормаль поверхности / ось декали
	@param time [EN] Game time of the hit (for sound/network event) / [RU] Игровое время попадания (для звука/события сети)
	@param damageDefName [EN] Damage def for sound choice / [RU] Damage-определение для выбора звука
	*/
	void						ProjectDecal( const idVec3 &point, const idVec3 &dir, const int time, const char *damageDefName );
	// [EN] IsBroken: returns true once the entity no longer takes damage (Killed ran), telling game logic that the wall is destroyed. / [RU] IsBroken: возвращает true, когда сущность больше не получает урон (сработал Killed), сообщая логике игры, что стена разрушена. / @return [EN] True when broken / [RU] true, если объект разрушен
	bool						IsBroken( void ) const;

	/* [EN] Network event IDs above idEntity::EVENT_MAXEVENTS: EVENT_PROJECT_DECAL tells clients to draw a bullet-hole decal; EVENT_SHATTER tells clients to break the wall at the sent point/impulse; EVENT_MAXEVENTS is the count marker. [RU] Сетевые события сверх idEntity::EVENT_MAXEVENTS: EVENT_PROJECT_DECAL просит клиентов нарисовать декаль отверстия; EVENT_SHATTER просит клиентов расколоть стену в переданной точке с импульсом; EVENT_MAXEVENTS — граница-счётчик. */
	enum {
		EVENT_PROJECT_DECAL = idEntity::EVENT_MAXEVENTS,
		EVENT_SHATTER,
		EVENT_MAXEVENTS
	};

	// [EN] ClientPredictionThink: on clients runs Think only on a new frame (state is not synced via snapshots), so predicted debris/breaking stays smooth. / [RU] ClientPredictionThink: на клиентах выполняет Think только на новом кадре (состояние не синхронизируется снапшотами), чтобы предсказанные обломки/разрушение были плавными.
	virtual void				ClientPredictionThink( void );
	/*
	[EN] ClientReceiveEvent: receives EVENT_PROJECT_DECAL / EVENT_SHATTER from the
	     server and replays ProjectDecal/Shatter locally, so all players see the
	     wall break and its decals at the same place.
	[RU] ClientReceiveEvent: принимает от сервера EVENT_PROJECT_DECAL / EVENT_SHATTER
	     и локально повторяет ProjectDecal/Shatter, чтобы все игроки видели разлом
	     стены и декали в одном и том же месте.
	@param event [EN] Event id / [RU] Идентификатор события
	@param time [EN] Event game time / [RU] Игровое время события
	@param msg [EN] Message with point/direction floats / [RU] Сообщение с координатами точки/направления
	@return [EN] True if the event was handled / [RU] true, если событие обработано
	*/
	virtual bool				ClientReceiveEvent( int event, int time, const idBitMsg &msg );

private:
	// setttings
	// [EN] Material of the intact surface (from the render model), used for textures and physics contents. / [RU] Материал целой поверхности (из рендер-модели); используется для текстур и флагов физики.
	const idMaterial *			material;
	// [EN] Material of bullet-hole/scorch decals projected on the wall (mtr_decal spawn key). / [RU] Материал декалей отверстий/подпалин на стене (spawn-ключ mtr_decal).
	const idMaterial *			decalMaterial;
	// [EN] Size of one decal in world units (spawn key decalSize, default 40). / [RU] Размер одной декали в мировых юнитах (spawn-ключ decalSize, по умолчанию 40).
	float						decalSize;
	// [EN] Maximum area of one shard in square units before it is split further (spawn key maxShardArea, 100..10000). / [RU] Максимальная площадь одного осколка в квадратных юнитах, после которой он дробится дальше (spawn-ключ maxShardArea, 100..10000).
	float						maxShardArea;
	// [EN] Distance in world units from impact beyond which shards are fully pushed when the wall shatters (spawn key maxShatterRadius, default 40). / [RU] Расстояние в мировых юнитах от удара, дальше которого осколки получают полный импульс при разрушении (spawn-ключ maxShatterRadius, по умолчанию 40).
	float						maxShatterRadius;
	// [EN] Distance from impact inside which shards get almost no push (spawn key minShatterRadius, default 10). / [RU] Расстояние от удара, внутри которого осколки почти не получают импульс (spawn-ключ minShatterRadius, по умолчанию 10).
	float						minShatterRadius;
	// [EN] Multiplier for linear velocity given to dropped shards from the shatter impulse (spawn key linearVelocityScale, default 0.1). / [RU] Множитель линейной скорости упавших осколков от импульса разрушения (spawn-ключ linearVelocityScale, по умолчанию 0.1).
	float						linearVelocityScale;
	// [EN] Multiplier for angular velocity (spin) given to dropped shards (spawn key angularVelocityScale, default 40). / [RU] Множитель угловой скорости (вращения) упавших осколков (spawn-ключ angularVelocityScale, по умолчанию 40).
	float						angularVelocityScale;
	// [EN] Mass of one falling shard in physics units (spawn key shardMass, default 20, clamped 0.001..1000); heavier shards push through lighter objects harder. / [RU] Масса одного падающего осколка в физических единицах (spawn-ключ shardMass, по умолчанию 20, диапазон 0.001..1000); тяжёлые сильнее толкают объекты.
	float						shardMass;
	// [EN] Density used for physics mass/inertia of shards (spawn key density, default 0.1, clamped 0.001..1000). / [RU] Плотность для расчёта массы/инерции осколков (spawn-ключ density, по умолчанию 0.1, диапазон 0.001..1000).
	float						density;
	// [EN] Friction coefficient of shards on surfaces (spawn key friction, default 0.4, range 0..1); higher stops sliding sooner. / [RU] Коэффициент трения осколков о поверхности (spawn-ключ friction, по умолчанию 0.4, диапазон 0..1); больше — быстрее останавливаются.
	float						friction;
	// [EN] Bounciness (restitution) of shards (spawn key bouncyness, default 0.01, range 0..1); 0 means no bounce. / [RU] Упругость отскока осколков (spawn-ключ bouncyness, по умолчанию 0.01, диапазон 0..1); 0 — без отскока.
	float						bouncyness;
	// [EN] Name of the fracture particle effect (spawn key fx) played by the game when the wall breaks; empty means no effect. / [RU] Имя эффекта частиц разрушения (spawn-ключ fx), запускаемого при разломе стены; пусто — без эффекта.
	idStr						fxFracture;

	// state
	// [EN] Multi-static physics object holding all intact and dropped shards; when a shard drops it moves from static to rigid-body simulation. / [RU] Мультистатический физический объект со всеми целыми и упавшими осколками; при падении осколок переходит из статики в твёрдотельную симуляцию.
	idPhysics_StaticMulti		physicsObj;
	// [EN] Owned list of shards; empty after all debris faded and the entity is removed. / [RU] Список принадлежащих сущности осколков; пуст после исчезновения всех обломков и удаления сущности.
	idList<shard_t *>			shards;
	// [EN] World-space bounds around all remaining shards; recalculated when broken pieces move and used for culling/visibility. / [RU] Мировые границы вокруг оставшихся осколков; пересчитываются при движении обломков и используются для отсечения/видимости.
	idBounds					bounds;
	// [EN] If true, the wall never fractures (spawn key disableFracture); hits only make decals. Can be cleared by Event_Activate. / [RU] Если true, стена не разрушается (spawn-ключ disableFracture); попадания только оставляют декали. Может сбрасываться в Event_Activate.
	bool						disableFracture;

	// for rendering
	// [EN] Mutable render cache: gameLocal.time of the last render-model update so Present does not rebuild every frame. / [RU] Мутабельный кэш рендера: gameLocal.time последнего обновления рендер-модели, чтобы Present не пересобирал её каждый кадр.
	mutable int					lastRenderEntityUpdate;
	// [EN] Mutable dirty flag: true when shards/decals changed and the dynamic render model must be rebuilt for the player. / [RU] Мутабельный флаг изменений: true, когда осколки/декали изменились и динамическую рендер-модель нужно пересобрать для игрока.
	mutable bool				changed;

	/*
	[EN] Render callback: fills the renderEntity with the current shard geometry
	     and decals when the renderer asks for it; this makes broken walls and
	     bullet holes visible to the player.
	[RU] Колбэк рендера: заполняет renderEntity текущей геометрией осколков и
	     декалями по запросу рендерера; так игрок видит разрушенные стены и отверстия.
	@param renderEntity [EN] Entity data to fill / [RU] Данные сущности для заполнения
	@param renderView [EN] Current view / [RU] Текущий вид
	@return [EN] True if geometry was updated / [RU] true, если геометрия обновлена
	*/
	bool						UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView ) const;
	/*
	[EN] Static callback used by the renderer: finds the owning idBrittleFracture
	     through renderEntity->callbackData and calls UpdateRenderEntity; bridges
	     renderer C-callback with object state.
	[RU] Статический колбэк для рендерера: находит владельца idBrittleFracture через
	     renderEntity->callbackData и вызывает UpdateRenderEntity; связывает
	     C-колбэк рендерера с состоянием объекта.
	@param renderEntity [EN] Render entity data / [RU] Данные рендер-сущности
	@param renderView [EN] Current view / [RU] Текущий вид
	@return [EN] True if updated / [RU] true, если обновлено
	*/
	static bool					ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView );

	// [EN] AddShard: appends a new shard_t built from clipModel and winding to the shard list, initializing it as attached (droppedTime = -1); called by Fracture_r. / [RU] AddShard: добавляет новый shard_t из clipModel и winding в список осколков, помечая его прикреплённым (droppedTime = -1); вызывается из Fracture_r. / @param clipModel [EN] Collision model for the new shard / [RU] Модель столкновений нового осколка / @param w [EN] Polygon winding of the shard / [RU] Полигон контура осколка
	void						AddShard( idClipModel *clipModel, idFixedWinding &w );
	// [EN] RemoveShard: deletes a shard at index and removes its physics/neighbour references, shifting indices in the static physics; called when fade time expires. / [RU] RemoveShard: удаляет осколок по индексу и его ссылки в физике/соседях, сдвигая индексы в статической физике; вызывается по истечении времени исчезновения. / @param index [EN] Index in shards list / [RU] Индекс в списке осколков
	void						RemoveShard( int index );
	/*
	[EN] DropShard: detaches one shard from the intact wall, clears its decals and
	     neighbour links, creates rigid-body physics and gives it linear/angular
	     velocity from the impact. This is the moment a piece starts falling as debris.
	[RU] DropShard: отсоединяет осколок от целой стены, удаляет его декали и связи
	     с соседями, создаёт физику твёрдого тела и задаёт линейную/угловую скорость
	     от удара. С этого момента кусок начинает падать как обломок.
	@param shard [EN] Shard to detach / [RU] Отсоединяемый осколок
	@param point [EN] Impact point / [RU] Точка удара
	@param dir [EN] Impact direction / [RU] Направление удара
	@param impulse [EN] Impulse magnitude / [RU] Величина импульса
	@param time [EN] Game time of the hit / [RU] Игровое время удара
	*/
	void						DropShard( shard_t *shard, const idVec3 &point, const idVec3 &dir, const float impulse, const int time );
	/*
	[EN] Shatter: breaks the wall around point with impulse: plays sound, sends
	     the network event, drops shards within shatter radius and drops detached
	     islands. The player sees and hears the wall break apart.
	[RU] Shatter: раскалывает стену вокруг точки с импульсом: проигрывает звук,
	     рассылает сетевое событие, сбрасывает осколки в радиусе разрушения и
	     обваливает оторванные острова. Игрок видит и слышит, как стена разлетается.
	@param point [EN] Center of the break / [RU] Центр разрушения
	@param impulse [EN] Impulse vector for shards / [RU] Вектор импульса для осколков
	@param time [EN] Game time of the break / [RU] Игровое время разрушения
	*/
	void						Shatter( const idVec3 &point, const idVec3 &impulse, const int time );
	/*
	[EN] DropFloatingIslands: finds groups of shards disconnected from boundary
	     shards and drops them, so pieces hanging after a break realistically fall
	     down instead of floating in air. Affects wall debris and collisions.
	[RU] DropFloatingIslands: находит группы осколков, оторванные от граничных, и
	     сбрасывает их, чтобы висящие после разлома куски реалистично падали вниз, а
	     не оставались в воздухе. Влияет на обломки и коллизии стены.
	@param point [EN] Impact point for the push / [RU] Точка удара для толчка
	@param impulse [EN] Impulse to apply / [RU] Применяемый импульс
	@param time [EN] Game time of the break / [RU] Время разрушения
	*/
	void						DropFloatingIslands( const idVec3 &point, const idVec3 &impulse, const int time );
	// [EN] Break: marks the wall as no longer damageable and turns its physics contents into a render model/trigger so objects and bullets pass through while debris remains. / [RU] Break: помечает стену как не получающую урон и превращает физику в рендер-модель/триггер, чтобы объекты и пули проходили сквозь неё, а обломки оставались.
	void						Break( void );
	// [EN] Fracture_r: recursively splits a polygon winding by random planes until its area is <= maxShardArea, creating collision/rigid shards along the way; determines how small and numerous the debris pieces will be. / [RU] Fracture_r: рекурсивно делит полигон случайными плоскостями, пока его площадь не станет <= maxShardArea, создавая модели столкновений и куски; определяет размер и количество обломков. / @param w [EN] Winding to split (modified) / [RU] Делимый контур (изменяется)
	void						Fracture_r( idFixedWinding &w );
	// [EN] CreateFractures: reads triangles from the render model surface and runs Fracture_r on each to build all shard geometry; sets up the multi-static physics for the intact wall. / [RU] CreateFractures: читает треугольники поверхности рендер-модели и запускает Fracture_r для каждого, строя геометрию всех осколков; настраивает мультистатическую физику целой стены. / @param renderModel [EN] Source render model of the wall / [RU] Исходная рендер-модель стены
	void						CreateFractures( const idRenderModel *renderModel );
	// [EN] FindNeighbours: for every shard edge finds touching edges of other shards, fills edgeHasNeighbour and neighbours, and marks outer-boundary shards with atEdge; needed for realistic connected collapse. / [RU] FindNeighbours: для каждого ребра осколка ищет касающиеся рёбра других осколков, заполняет edgeHasNeighbour и neighbours, а внешние помечает atEdge; нужно для реалистичного связного обрушения.
	void						FindNeighbours( void );

	/*
	[EN] Event_Activate: map/script activation for the wall; re-enables fracture
	     and breaks immediately if health is already <= 0. Lets scripted events
	     destroy the wall (or allow it to break again).
	[RU] Event_Activate: активация стены картой/скриптом; снова разрешает разрушение
	     и сразу ломает её, если здоровье уже <= 0. Позволяет скриптовым событиям
	     разрушить стену или снова разрешить ей ломаться.
	@param activator [EN] Entity that triggered activation / [RU] Сущность, активировавшая событие
	*/
	void						Event_Activate( idEntity *activator );
	/*
	[EN] Event_Touch: called when another entity touches an already broken wall;
	     uses the touched shard and the toucher's momentum to Shatter it further,
	     so walking into debris knocks pieces loose.
	[RU] Event_Touch: вызывается, когда другая сущность касается уже разрушенной
	     стены; по задетому осколку и импульсу объекта запускает Shatter, чтобы
	     проход через обломки расшевеливал куски.
	@param other [EN] Entity touching the wall / [RU] Сущность, касающаяся стены
	@param trace [EN] Collision trace with shard id / [RU] Трейс столкновения с id осколка
	*/
	void						Event_Touch( idEntity *other, trace_t *trace );
};

// [EN] End of brittle fracture header include guard. / [RU] Конец стража включения заголовка разрушаемой геометрии.
#endif /* !__GAME_BRITTLEFRACTURE_H__ */
