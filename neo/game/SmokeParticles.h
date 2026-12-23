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

#ifndef __SMOKEPARTICLES_H__
#define __SMOKEPARTICLES_H__

/*
===============================================================================

[EN] File overview (SmokeParticles.h): declares idSmokeParticles, the manager for
     'smoke' particle systems — particles emitted from things that constantly
     change position/orientation (muzzle smoke attached to a weapon bone, blood
     spurting from a wound, trails from a monster limb). Unlike parametric world
     particle systems, smoke particles are evaluated and rendered every tic via a
     callback on a dummy render entity with huge bounds; this costs performance
     for continuous effects. All smoke systems share the same shaderparms, so
     color must be set in the particle definition; each particle model has its
     own shaderparms used by particle materials. Terms: stage = idParticleStage
     definition describing one particle type; tic/frame = one game update;
     renderEntity_t = dummy entity presented to the renderer so its callback
     builds geometry; snapshot network state not used here.
     (Translation of the original block below is included here.)

[RU] Обзор файла (SmokeParticles.h): объявляет idSmokeParticles — менеджер
     «дымовых» систем частиц, то есть частиц, испускаемых объектами, которые
     постоянно меняют положение и ориентацию (дым из дула на кости оружия, кровь
     из раны, шлейф от конечности монстра). В отличие от параметрических мировых
     систем частиц, дымовые частицы вычисляются и рисуются каждый тик через
     callback фиктивной сущности рендерера с огромными габаритами; для постоянных
     эффектов это даёт нагрузку. Все дымовые системы используют общие
     shaderparms, поэтому цвет задаётся в определении частиц; у каждой модели
     частиц свои shaderparms для материалов частиц. Термины: стадия (stage) —
     определение idParticleStage одного типа частиц; тик/кадр — одно обновление
     игры; renderEntity_t — фиктивная сущность для рендерера, чей callback строит
     геометрию.

===============================================================================
*/
/*
===============================================================================

	Smoke systems are for particles that are emitted off of things that are
	constantly changing position and orientation, like muzzle smoke coming
	from a bone on a weapon, blood spurting from a wound, or particles
	trailing from a monster limb.

	The smoke particles are always evaluated and rendered each tic, so there
	is a performance cost with using them for continuous effects. The general
	particle systems are completely parametric, and have no performance
	overhead when not in view.

	All smoke systems share the same shaderparms, so any coloration must be
	done in the particle definition.

	Each particle model has its own shaderparms, which can be used by the
	particle materials.

===============================================================================
*/

/*
====================
[EN] singleSmoke_t: one live (or free-listed) smoke particle. Stores the linked-list
     pointer, birth time, index within the emitting stage, per-particle random
     state, and the world pose sampled when it was emitted. Slots live in the fixed
     idSmokeParticles::smokes[MAX_SMOKE_PARTICLES] pool and are linked either into
     freeSmokes or into one activeSmokeStage_t::smokes list.
[RU] singleSmoke_t: одна живая (или лежащая в списке свободных) дымовая частица.
     Хранит указатель связи, время рождения, индекс в испускающей стадии, состояние
     генератора случайных чисел частицы и мировое положение в момент испускания.
     Слоты живут в фиксированном пуле idSmokeParticles::smokes[MAX_SMOKE_PARTICLES]
     и связаны либо в список freeSmokes, либо в список activeSmokeStage_t::smokes.
====================
*/
typedef struct singleSmoke_s {
// [EN] next: singly-linked list pointer: next free slot when the particle is on the freeSmokes free list, or next particle of the same stage when active.
// [RU] next: указатель односвязного списка: следующий свободный слот, когда частица в списке freeSmokes, или следующая частица той же стадии, когда она активна.
	struct singleSmoke_s	 *	next;
// [EN] privateStartTime: gameLocal.time in milliseconds when this particular particle was born (systemStartTime + index * finalParticleTime / stage->totalParticles). Age fraction = (gameLocal.time - privateStartTime) / (stage->particleLife * 1000); when >= 1 the particle is removed and recycled. Original inline note: "start time for this particular particle".
// [RU] privateStartTime: gameLocal.time в миллисекундах, когда родилась именно эта частица (systemStartTime + index * finalParticleTime / stage->totalParticles). Доля возраста = (gameLocal.time - privateStartTime) / (stage->particleLife * 1000); при >= 1 частица удаляется и возвращается в пул. Исходная пометка: «время старта этой конкретной частицы».
	int							privateStartTime;	// start time for this particular particle
// [EN] index: particle index within its emitting system, 0 <= index < stage->totalParticles; passed to idParticleStage::CreateParticle() so the stage can vary shape/placement per particle. Original inline note: "particle index in system".
// [RU] index: индекс частицы внутри испускающей системы, 0 <= index < stage->totalParticles; передаётся в idParticleStage::CreateParticle(), чтобы стадия варьировала форму/положение частицы. Исходная пометка: «индекс частицы в системе».
	int							index;				// particle index in system, 0 <= index < stage->totalParticles
// [EN] random: per-particle random state (idRandom) seeded from the diversity argument; copied to particleGen_t when geometry is rebuilt so the particle keeps a stable random appearance over its lifetime.
// [RU] random: состояние генератора случайных чисел частицы (idRandom) с затравочным diversity; копируется в particleGen_t при перестройке геометрии, чтобы частица сохраняла стабильный случайный вид в течение жизни.
	idRandom					random;
// [EN] origin: world-space position in units at the moment the particle was emitted (stored, not tracked afterwards: it does not follow the moving emitter).
// [RU] origin: позиция в мировом пространстве (юниты) в момент испускания частицы (хранится, не отслеживается далее: не следует за движущимся источником).
	idVec3						origin;
// [EN] axis: world-space orientation (3x3 matrix) sampled at emission time; passed to particle geometry generation for orienting sprites/particles.
// [RU] axis: мировая ориентация (матрица 3x3), снятая при испускании; передаётся при генерации геометрии для ориентации спрайтов/частиц.
	idMat3						axis;
} singleSmoke_t;

/*
====================
[EN] activeSmokeStage_t: one particle stage that currently has live particles,
     registered in idSmokeParticles::activeStages. Pairs the shared stage
     declaration with the head of the singly-linked list of its active particles.
[RU] activeSmokeStage_t: одна стадия частиц, у которой сейчас есть живые частицы,
     хранится в idSmokeParticles::activeStages. Связывает общее определение стадии
     с головой односвязного списка её активных частиц.
====================
*/
typedef struct {
// [EN] stage: pointer to the shared idParticleStage definition (owned by the idDeclParticle smoke declaration; not owned here) describing emission, life, material and geometry.
// [RU] stage: указатель на общее определение idParticleStage (принадлежит объявлению дыма idDeclParticle; здесь не во владении), описывающее испускание, время жизни, материал и геометрию.
	const idParticleStage *		stage;
// [EN] smokes: head of the singly-linked list of live singleSmoke_t particles belonging to this stage (linked through singleSmoke_t::next); NULL when empty (then the stage is removed from activeStages).
// [RU] smokes: голова односвязного списка живых частиц singleSmoke_t этой стадии (связь через singleSmoke_t::next); NULL, когда список пуст (тогда стадия удаляется из activeStages).
	singleSmoke_t *				smokes;
} activeSmokeStage_t;


/*
====================
[EN] idSmokeParticles: owns the global smoke particle pool and presents a single
     dummy render entity whose callback rebuilds particle geometry each view. One
     instance lives in idGameLocal (gameLocal.smokeParticles); Init() creates the
     free list and dummy entity, EmitSmoke() allocates particles, FreeSmokes()/
     UpdateRenderEntity() recycle expired ones, and Shutdown() releases renderer
     resources. Used by weapons, monsters and movers via gameLocal.smokeParticles.
[RU] idSmokeParticles: владеет глобальным пулом дымовых частиц и выставляет одну
     фиктивную сущность рендерера, чей callback перестраивает геометрию частиц на
     каждый вид. Один экземпляр живёт в idGameLocal (gameLocal.smokeParticles);
     Init() создаёт список свободных и фиктивную сущность, EmitSmoke() выделяет
     частицы, FreeSmokes()/UpdateRenderEntity() перерабатывают истёкшие, Shutdown()
     освобождает ресурсы рендерера. Используется оружием, монстрами и движущимися
     объектами через gameLocal.smokeParticles.
====================
*/
class idSmokeParticles {
public:
/*
====================
[EN] idSmokeParticles: constructor (SmokeParticles.cpp). Sets initialized = false, zeroes renderEntity and the whole smokes pool, sets renderEntityHandle = -1, freeSmokes = NULL, numActiveSmokes = 0 and currentParticleTime = -1. Call Init() before use.
[RU] idSmokeParticles: конструктор (SmokeParticles.cpp). Ставит initialized = false, обнуляет renderEntity и весь пул smokes, задаёт renderEntityHandle = -1, freeSmokes = NULL, numActiveSmokes = 0 и currentParticleTime = -1. Перед использованием нужен Init().
====================
*/
								idSmokeParticles( void );

// [EN] (translation of the existing comment) Original note: "creats an entity covering the entire world that will call back each rendering" (typo "creats" is in the source).
// [RU] (перевод существующего комментария) Исходная заметка: «создаёт сущность, покрывающую весь мир, с callback на каждый рендер» (опечатка «creats» в исходнике).
	// creats an entity covering the entire world that will call back each rendering
/*
====================
[EN] Init: (re)initializes smoke particles for the current map. Calls Shutdown() if already initialized, builds the free list over smokes[0..MAX_SMOKE_PARTICLES-1], clears activeStages and numActiveSmokes, resets renderEntity (white shaderParms, empty snapshot model named smokeParticle_SnapshotName, huge +/-100000 bounds, noShadow, callback = ModelCallback), adds it to gameRenderWorld (renderEntityHandle), sets currentParticleTime = -1 and initialized = true.
[RU] Init: (пере)инициализирует дымовые частицы для текущей карты. При повторном вызове вызывает Shutdown(), строит список свободных по smokes[0..MAX_SMOKE_PARTICLES-1], очищает activeStages и numActiveSmokes, сбрасывает renderEntity (белые shaderParms, пустая snapshot-модель smokeParticle_SnapshotName, огромные габариты +/-100000, noShadow, callback = ModelCallback), добавляет её в gameRenderWorld (renderEntityHandle), ставит currentParticleTime = -1 и initialized = true.
====================
*/
	void						Init( void );
/*
====================
[EN] Shutdown: frees renderer resources: removes the dummy render entity via gameRenderWorld->FreeEntityDef(renderEntityHandle) if registered, frees its snapshot model via renderModelManager->FreeModel(), resets handle to -1 and initialized = false. Pool contents are not cleared.
[RU] Shutdown: освобождает ресурсы рендерера: удаляет фиктивную сущность через gameRenderWorld->FreeEntityDef(renderEntityHandle), если она зарегистрирована, освобождает её snapshot-модель через renderModelManager->FreeModel(), сбрасывает дескриптор в -1 и initialized = false. Содержимое пула не очищается.
====================
*/
	void						Shutdown( void );

// [EN] (translation of the existing comment) Original note: "spits out a particle, returning false if the system will not emit any more particles in the future".
// [RU] (перевод существующего комментария) Исходная заметка: «испускает частицу; возвращает false, если система больше не будет испускать частицы в будущем».
	// spits out a particle, returning false if the system will not emit any more particles in the future
/*
====================
[EN] EmitSmoke: called by game code to emit smoke particles for a particle declaration up to systemStartTime. Returns false when smoke is NULL, when gameLocal.isNewFrame is false, on dedicated servers (localClientNum < 0: no render callback would free particles), or when systemStartTime is in the future. Otherwise steps a deterministic idRandom seeded by diversity across each stage in smoke->stages (skipping stages without cycleMsec/material/particleLife), works out how many particles should have been born between the previous frame and now, finds or creates the matching activeSmokeStage_t in activeStages, and moves slots from freeSmokes into the stage's list with index/origin/axis/random/privateStartTime. Returns true if any stage will still emit next frame (or if the pool ran out, after printing a diagnostic), false when all stages are done emitting.
     @param smoke [EN] particle declaration (idDeclParticle) describing the smoke system and its stages; NULL returns false.
     @param smoke [RU] объявление частиц (idDeclParticle) с описанием системы дыма и её стадий; NULL возвращает false.
     @param startTime [EN] game time in milliseconds when the smoke system started emitting; must be <= gameLocal.time.
     @param startTime [RU] игровое время в миллисекундах, когда система дыма начала испускать; должно быть <= gameLocal.time.
     @param diversity [EN] seed factor for the deterministic per-particle random generator (idRandom seeded with 0xffff * diversity).
     @param diversity [RU] множитель-затравка детерминированного генератора частиц (idRandom с затравкой 0xffff * diversity).
     @param origin [EN] world-space emission position in units (stored per new particle).
     @param origin [RU] позиция испускания в мировом пространстве (юниты), запоминается в каждой новой частице.
     @param axis [EN] world-space emission orientation (3x3 matrix), stored per new particle.
     @param axis [RU] ориентация испускания в мировом пространстве (матрица 3x3), запоминается в каждой новой частице.
     @return [EN] true if more particles should be emitted in future frames (or pool exhausted); false if system will emit no more or call was rejected.
     @return [RU] true, если в следующих кадрах нужно испускать ещё частицы (или пул исчерпан); false, если система больше не испускает или вызов отклонён.
[RU] EmitSmoke: вызывается игровым кодом для испускания дымовых частиц по объявлению частиц с моментом systemStartTime. Возвращает false, если smoke == NULL, gameLocal.isNewFrame ложно, на выделенном сервере (localClientNum < 0: некому освобождать частицы без callback рендера) или systemStartTime в будущем. Иначе детерминированный idRandom с затравкой diversity проходит по стадиям smoke->stages (пропуская стадии без cycleMsec/материала/particleLife), вычисляет, сколько частиц должно было родиться между прошлым кадром и текущим, находит или создаёт подходящую activeSmokeStage_t в activeStages и переносит слоты из freeSmokes в список стадии с index/origin/axis/random/privateStartTime. Возвращает true, если какая-то стадия продолжит испускать в следующем кадре (или если пул исчерпан — после вывода диагностики), и false, когда все стадии закончили испускать.
====================
*/
	bool						EmitSmoke( const idDeclParticle *smoke, const int startTime, const float diversity,
											const idVec3 &origin, const idMat3 &axis );

// [EN] (translation of the existing comment) Original note: "free old smokes" (recycles expired particles).
// [RU] (перевод существующего комментария) Исходная заметка: «освободить старые дымовые частицы» (возврат истёкших частиц в пул).
	// free old smokes
/*
====================
[EN] FreeSmokes: recycles expired particles. Walks every activeSmokeStage_t in activeStages; for each particle whose age fraction (gameLocal.time - privateStartTime)/(stage->particleLife*1000) is >= 1 removes it from the stage list, pushes it onto freeSmokes and decrements numActiveSmokes. When a stage's particle list becomes empty the stage is removed from activeStages. (Particles are also recycled lazily during UpdateRenderEntity.)
[RU] FreeSmokes: перерабатывает истёкшие частицы. Обходит каждую activeSmokeStage_t в activeStages; для каждой частицы с долей возраста (gameLocal.time - privateStartTime)/(stage->particleLife*1000) >= 1 удаляет её из списка стадии, кладёт в freeSmokes и уменьшает numActiveSmokes. Если список частиц стадии опустел, стадия удаляется из activeStages. (Частицы также перерабатываются лениво в UpdateRenderEntity.)
====================
*/
	void						FreeSmokes( void );

private:
// [EN] initialized: true after Init() has built the free list and registered the dummy render entity, false initially and after Shutdown(); used to decide whether Init() must Shutdown() first.
// [RU] initialized: true после того как Init() построил список свободных и зарегистрировал фиктивную сущность рендерера; false изначально и после Shutdown(); определяет, нужно ли Init() сначала вызвать Shutdown().
	bool						initialized;

// [EN] renderEntity: dummy renderEntity_t presented to the renderer: huge bounds so it is present in every world area, noShadow, shaderParms white, hModel is an allocated snapshot model (smokeParticle_SnapshotName) whose surfaces are rebuilt in UpdateRenderEntity; callback is set to ModelCallback. Original inline note: "used to present a model to the renderer".
// [RU] renderEntity: фиктивная renderEntity_t для рендерера: огромные габариты, чтобы присутствовать во всех областях мира, noShadow, белые shaderParms, hModel — выделенная snapshot-модель (smokeParticle_SnapshotName), чьи поверхности перестраиваются в UpdateRenderEntity; callback = ModelCallback. Исходная пометка: «используется для показа модели рендереру».
	renderEntity_t				renderEntity;			// used to present a model to the renderer
// [EN] renderEntityHandle: renderer handle returned by gameRenderWorld->AddEntityDef(&renderEntity) in Init(), or -1 when not registered; passed to UpdateEntityDef/FreeEntityDef. Original inline note: "handle to static renderer model".
// [RU] renderEntityHandle: дескриптор рендерера от gameRenderWorld->AddEntityDef(&renderEntity) в Init() или -1, если не зарегистрирована; передаётся в UpdateEntityDef/FreeEntityDef. Исходная пометка: «дескриптор статической модели рендерера».
	int							renderEntityHandle;		// handle to static renderer model

// [EN] MAX_SMOKE_PARTICLES: compile-time capacity of the static particle pool (10000 singleSmoke_t slots). When the pool is exhausted EmitSmoke() prints a diagnostic and stops emitting.
// [RU] MAX_SMOKE_PARTICLES: ёмкость статического пула частиц времени компиляции (10000 слотов singleSmoke_t). При исчерпании пула EmitSmoke() печатает диагностику и прекращает испускание.
	static const int			MAX_SMOKE_PARTICLES = 10000;
// [EN] smokes: fixed inline pool of MAX_SMOKE_PARTICLES (10000) singleSmoke_t particles. Init() links them into the freeSmokes free list; each slot is either free or in one active stage list. Part of the object (large static array).
// [RU] smokes: фиксированный встроенный пул из MAX_SMOKE_PARTICLES (10000) частиц singleSmoke_t. Init() связывает их в список свободных freeSmokes; каждый слот либо свободен, либо в списке одной активной стадии. Часть объекта (большой статический массив).
	singleSmoke_t				smokes[MAX_SMOKE_PARTICLES];

// [EN] activeStages: list of activeSmokeStage_t entries for particle stages that currently have at least one live particle; looked up by matching stage in EmitSmoke(), iterated in UpdateRenderEntity()/FreeSmokes(), and entries are removed when their particle list becomes empty.
// [RU] activeStages: список activeSmokeStage_t для стадий частиц, у которых сейчас есть хотя бы одна живая частица; ищется по совпадению stage в EmitSmoke(), перебирается в UpdateRenderEntity()/FreeSmokes(), элементы удаляются, когда их список частиц пустеет.
	idList<activeSmokeStage_t>	activeStages;
// [EN] freeSmokes: head of the singly-linked free list of unused singleSmoke_t slots (linked by singleSmoke_t::next); NULL means the pool is exhausted. Init() fills it with smokes[0..N-2]; EmitSmoke() pops and expired particles push back.
// [RU] freeSmokes: голова односвязного списка свободных слотов singleSmoke_t (связь через singleSmoke_t::next); NULL — пул исчерпан. Init() заполняет его smokes[0..N-2]; EmitSmoke() забирает слоты, а истёкшие частицы возвращаются обратно в начало списка.
	singleSmoke_t *				freeSmokes;
// [EN] numActiveSmokes: current count of live particles (incremented on allocation in EmitSmoke(), decremented when expired particles are recycled in FreeSmokes()/UpdateRenderEntity()). Reset to 0 in Init(); not directly used to limit allocation (freeSmokes manages that).
// [RU] numActiveSmokes: текущее число живых частиц (увеличивается при выделении в EmitSmoke(), уменьшается при возврате истёкших частиц в FreeSmokes()/UpdateRenderEntity()). Сбрасывается в 0 в Init(); напрямую не ограничивает выделение (этим управляет freeSmokes).
	int							numActiveSmokes;
// [EN] currentParticleTime: renderView->time in milliseconds of the last frame for which particle geometry was regenerated (-1 initially/after Init); if the next render view has the same time and forceUpdate is false, UpdateRenderEntity returns immediately without rebuilding. Original inline note: "don't need to recalculate if == view time".
// [RU] currentParticleTime: renderView->time в миллисекундах последнего кадра, для которого перестраивалась геометрия частиц (-1 изначально/после Init); если следующий вид имеет то же время и forceUpdate ложен, UpdateRenderEntity сразу выходит без перестройки. Исходная пометка: «не нужно пересчитывать, если == времени вида».
	int							currentParticleTime;	// don't need to recalculate if == view time

/*
====================
[EN] UpdateRenderEntity: callback implementation invoked through ModelCallback. Empties the snapshot hModel first. Returns false if renderView is NULL (e.g. trace/non-view queries should see an empty model) or if renderView->time equals currentParticleTime and forceUpdate is off. Otherwise stores currentParticleTime, and for every active stage allocates surface triangles sized for all its particles, removes expired particles (frac >= 1, returning them to freeSmokes), calls stage->CreateParticle() for live ones, and if any vertices were produced builds quads' index list and adds a surface with stage->material; stages left without particles are removed from activeStages. Returns true when geometry was regenerated.
     @param renderEntity [EN] render entity whose hModel is rebuilt (passed by the renderer; in practice the manager's dummy renderEntity).
     @param renderEntity [RU] сущность рендерера, чья hModel перестраивается (передаётся рендерером; на практике фиктивная renderEntity менеджера).
     @param renderView [EN] current render view providing time and forceUpdate; NULL means no view is available.
     @param renderView [RU] текущий вид рендера с полями time и forceUpdate; NULL означает отсутствие вида.
     @return [EN] true if particle geometry was rebuilt, false if skipped (no view, cached time, or empty model setup).
     @return [RU] true, если геометрия частиц перестроена; false, если вызов пропущен (нет вида, время уже обработано и т.п.).
[RU] UpdateRenderEntity: реализация callback, вызываемая через ModelCallback. Сначала очищает snapshot-модель hModel. Возвращает false, если renderView == NULL (например, трассировки/не-видовые запросы должны видеть пустую модель) или если renderView->time равен currentParticleTime и forceUpdate выключен. Иначе сохраняет currentParticleTime и для каждой активной стадии выделяет поверхность-треугольники под все её частицы, удаляет истёкшие (frac >= 1, возвращая их в freeSmokes), вызывает stage->CreateParticle() для живых, а если вершины появились — строит список индексов квадов и добавляет поверхность с материалом stage->material; стадии без частиц удаляются из activeStages. Возвращает true при перестройке геометрии.
====================
*/
	bool						UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView );
/*
====================
[EN] ModelCallback: static renderer callback installed as renderEntity.callback. Forwards the call to gameLocal.smokeParticles->UpdateRenderEntity(renderEntity, renderView) when the manager exists; otherwise returns true (telling the renderer the model is up to date / empty).
     @param renderEntity [EN] render entity being prepared for drawing.
     @param renderEntity [RU] сущность рендерера, подготавливаемая к отрисовке.
     @param renderView [EN] current render view (NULL for non-view queries).
     @param renderView [RU] текущий вид рендера (NULL для не-видовых запросов).
     @return [EN] result of UpdateRenderEntity(), or true when gameLocal.smokeParticles is NULL.
     @return [RU] результат UpdateRenderEntity() или true, если gameLocal.smokeParticles == NULL.
[RU] ModelCallback: статический callback рендерера, установленный в renderEntity.callback. Передаёт вызов в gameLocal.smokeParticles->UpdateRenderEntity(renderEntity, renderView), если менеджер существует; иначе возвращает true (сообщая рендереру, что модель актуальна/пуста).
====================
*/
	static bool					ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView );
};

#endif /* !__SMOKEPARTICLES_H__ */
