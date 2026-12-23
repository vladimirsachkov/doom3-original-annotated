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

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"

/*
===============================================================================

	[EN] File overview (SmokeParticles.cpp): implements idSmokeParticles, the
	     manager of "smoke" particle systems declared in SmokeParticles.h. Such
	     systems are emitted by things that constantly move/rotate (muzzle smoke
	     on a weapon bone, blood spurts, monster limb trails): each call to
	     EmitSmoke() copies a snapshot of origin/axis for newly born particles
	     into a fixed pool of singleSmoke_t slots (MAX_SMOKE_PARTICLES = 10000).
	     Slots live either on the singly-linked free list (freeSmokes) or in the
	     per-stage list of an activeSmokeStage_t kept in activeStages. Particles
	     are rendered through one dummy renderEntity_t with huge bounds and a
	     callback (ModelCallback -> UpdateRenderEntity): the renderer calls it
	     for each view, the callback rebuilds the snapshot model geometry from
	     live particles, advances their age and lazily recycles expired ones.
	     Terms: particle declaration (idDeclParticle) = .prt resource parsed by
	     declManager, owning an idList of stages (idParticleStage) that define
	     totalParticles, cycleMsec, spawnBunching, particleLife (seconds),
	     material and geometry generation via CreateParticle(); particleGen_t =
	     per-particle generation state (origin, axis, age, random...); snapshot
	     model = dynamic model (idRenderModel) created with InitEmpty(name) whose
	     surfaces are replaced each rebuild; renderEntity_t = renderer handle to
	     a model instance (here a fake singleton covering the world); srfTriangles_t
	     = triangle surface storage; free list = singly-linked reuse list of
	     pool slots; tic = one game update (USERCMD_MSEC = 16 ms nominal frame
	     step used for look-back); gameLocal.isNewFrame = true only once per new
	     game frame; dedicated server = localClientNum < 0 (no local rendering);
	     shaderParms = material parameters (RED/GREEN/BLUE = color, index 3 =
	     alpha); declManager/renderModelManager = engine resource managers.

	[RU] Обзор файла (SmokeParticles.cpp): реализует idSmokeParticles —
	     менеджер «дымовых» систем частиц, объявленных в SmokeParticles.h.
	     Такие системы испускаются объектами, которые постоянно движутся или
	     вращаются (дым из дула на кости оружия, брызги крови, шлейфы конечностей
	     монстров): каждый вызов EmitSmoke() копирует снимок origin/axis для
	     новорождённых частиц в фиксированный пул слотов singleSmoke_t
	     (MAX_SMOKE_PARTICLES = 10000). Слоты лежат либо в односвязном списке
	     свободных (freeSmokes), либо в списке стадии activeSmokeStage_t внутри
	     activeStages. Отрисовка идёт через одну фиктивную renderEntity_t с
	     огромными габаритами и callback-ом (ModelCallback -> UpdateRenderEntity):
	     рендерер вызывает его на каждый вид, callback перестраивает геометрию
	     snapshot-модели по живым частицам, стареет их и лениво перерабатывает
	     истёкшие. Термины: объявление частиц (idDeclParticle) — ресурс .prt,
	     разбираемый declManager, владеет списком стадий (idParticleStage),
	     задающих totalParticles, cycleMsec, spawnBunching, particleLife (секунды),
	     материал и генерацию геометрии через CreateParticle(); particleGen_t —
	     состояние генерации одной частицы (origin, axis, age, random...);
	     snapshot-модель — динамическая модель (idRenderModel), созданная через
	     InitEmpty(name), поверхности которой заменяются при каждой перестройке;
	     renderEntity_t — дескриптор экземпляра модели в рендерере (здесь
	     фиктивный одиночный, покрывающий мир); srfTriangles_t — хранилище
	     треугольной поверхности; свободный список — односвязный список
	     переиспользуемых слотов пула; тик — одно обновление игры (USERCMD_MSEC =
	     16 мс, номинальный шаг кадра для обратного отсчёта); gameLocal.isNewFrame
	     истинно один раз за новый игровой кадр; выделенный сервер — localClientNum
	     < 0 (без локального рендеринга); shaderParms — параметры материала
	     (RED/GREEN/BLUE — цвет, индекс 3 — альфа); declManager и
	     renderModelManager — менеджеры ресурсов движка.

===============================================================================
*/
/* [EN] smokeParticle_SnapshotName: constant snapshot-model name "_SmokeParticle_Snapshot_" (static, internal linkage, string literal). It is passed to InitEmpty()/AllocSurfaceTriangles model rebuilds as the snapshot model name so the renderer/snapshot model machinery can identify and rebuild the dynamic geometry; it is not a network snapshot identifier.
   [RU] smokeParticle_SnapshotName: имя snapshot-модели "_SmokeParticle_Snapshot_" (static, внутреннее связывание, строковый литерал). Передаётся при создании/перестройке snapshot-модели через InitEmpty(), чтобы подсистема snapshot-моделей рендерера могла опознать и перестроить динамическую геометрию; это не идентификатор сетевого снапшота. */
static const char *smokeParticle_SnapshotName = "_SmokeParticle_Snapshot_";

/*
================
idSmokeParticles::idSmokeParticles
================
*/
/*
================
[EN] idSmokeParticles::idSmokeParticles: constructor. Only resets the object to an empty, non-initialized state; Init() must be called before use. No renderer or model resources are allocated here. Side effects: zeroes the whole smokes pool and renderEntity, sets freeSmokes = NULL, numActiveSmokes = 0, renderEntityHandle = -1, currentParticleTime = -1 (forces the first UpdateRenderEntity to rebuild), initialized = false.
[RU] idSmokeParticles::idSmokeParticles: конструктор. Лишь приводит объект в пустое неинициализированное состояние; перед использованием нужно вызвать Init(). Ресурсы рендерера и модели здесь не выделяются. Побочные эффекты: обнуляет весь пул smokes и renderEntity, ставит freeSmokes = NULL, numActiveSmokes = 0, renderEntityHandle = -1, currentParticleTime = -1 (заставляет первую UpdateRenderEntity перестроить геометрию), initialized = false.
================
*/
idSmokeParticles::idSmokeParticles( void ) {
	// [EN] initialized: false until Init() registers the dummy render entity; makes Init() skip Shutdown() on first init. renderEntity: dummy renderer entity zeroed by memset; renderEntityHandle: -1 = not registered in gameRenderWorld; smokes: fixed pool of singleSmoke_t slots zeroed; freeSmokes: head of free list, NULL until Init(); numActiveSmokes: live particle counter, 0.
	// [RU] initialized: false до регистрации фиктивной сущности в Init(); тогда Init() не вызывает Shutdown() при первой инициализации. renderEntity: фиктивная сущность рендерера, обнуляется memset; renderEntityHandle: -1 = не зарегистрирована в gameRenderWorld; smokes: фиксированный пул singleSmoke_t, обнулён; freeSmokes: голова списка свободных, NULL до Init(); numActiveSmokes: счётчик живых частиц, 0.
	initialized = false;
	memset( &renderEntity, 0, sizeof( renderEntity ) );
	renderEntityHandle = -1;
	memset( smokes, 0, sizeof( smokes ) );
	freeSmokes = NULL;
	numActiveSmokes = 0;
	// [EN] currentParticleTime: renderView->time of the last geometry rebuild in milliseconds; -1 means no view processed yet, so the first UpdateRenderEntity cannot hit the cached-time early return.
	// [RU] currentParticleTime: renderView->time последней перестройки геометрии в миллисекундах; -1 означает, что ни один вид ещё не обработан, поэтому первая UpdateRenderEntity не попадёт в ранний выход по времени кэша.
	currentParticleTime = -1;
}

/*
================
idSmokeParticles::Init
================
*/
/*
================
[EN] idSmokeParticles::Init: (re)initializes smoke particles for the current map. If already initialized, Shutdown() first releases the old render entity and snapshot model. Builds the singly-linked free list over the whole smokes[0..MAX_SMOKE_PARTICLES-1] pool, clears activeStages and numActiveSmokes, then resets renderEntity: identity axis, white shaderParms (RGB = 1, alpha slot 3 = 1), new empty snapshot model (smokeParticle_SnapshotName), noShadow = 1, huge +/-100000 bounds so the dummy entity is present in every world area, callback = ModelCallback. Registers the entity with gameRenderWorld->AddEntityDef and stores the returned handle, resets currentParticleTime = -1 and sets initialized = true. Side effects: allocates a model in renderModelManager and a renderer entity; must be paired with Shutdown().
[RU] idSmokeParticles::Init: (пере)инициализирует дымовые частицы для текущей карты. Если уже инициализировано, Shutdown() сначала освобождает старую сущность рендерера и snapshot-модель. Строит односвязный список свободных по всему пулу smokes[0..MAX_SMOKE_PARTICLES-1], очищает activeStages и numActiveSmokes, затем сбрасывает renderEntity: единичная ось, белые shaderParms (RGB = 1, альфа-слот 3 = 1), новая пустая snapshot-модель (smokeParticle_SnapshotName), noShadow = 1, огромные габариты +/-100000, чтобы фиктивная сущность присутствовала в каждой области мира, callback = ModelCallback. Регистрирует сущность через gameRenderWorld->AddEntityDef и сохраняет полученный дескриптор, сбрасывает currentParticleTime = -1 и ставит initialized = true. Побочные эффекты: выделяет модель в renderModelManager и сущность рендерера; должен сопровождаться Shutdown().
================
*/
void idSmokeParticles::Init( void ) {
	// [EN] Re-initialization guard: if a previous Init() already registered renderer resources, free them first via Shutdown() (FreeEntityDef + FreeModel) so they are not leaked.
	// [RU] Защита повторной инициализации: если предыдущий Init() уже зарегистрировал ресурсы рендерера, сначала освобождаем их через Shutdown() (FreeEntityDef + FreeModel), чтобы не было утечки.
	if ( initialized ) {
		Shutdown();
	}

	// [EN] Translation of the original note above: set up the free list over the fixed smokes pool.
	// [RU] Перевод исходного комментария выше: построить список свободных слотов по фиксированному пулу smokes.
	// set up the free list
	// [EN] i: loop index 0..MAX_SMOKE_PARTICLES-2. Each smokes[i].next points to smokes[i+1], chaining all slots into one singly-linked free list; the loop stops one short so the tail can be terminated with NULL below.
	// [RU] i: индекс цикла 0..MAX_SMOKE_PARTICLES-2. Каждый smokes[i].next указывает на smokes[i+1], связывая все слоты в один односвязный список свободных; цикл не доходит до последнего элемента, чтобы ниже обнулить хвост.
	for ( int i = 0; i < MAX_SMOKE_PARTICLES-1; i++ ) {
		smokes[i].next = &smokes[i+1];
	}
	// [EN] Tail slot ends the free list. freeSmokes becomes the head (smokes[0]), numActiveSmokes is reset to 0 and activeStages is cleared: every particle slot is free and no stage is active.
	// [RU] Последний слот завершает список свободных. freeSmokes становится головой (smokes[0]), numActiveSmokes сбрасывается в 0, activeStages очищается: все слоты свободны, активных стадий нет.
	smokes[MAX_SMOKE_PARTICLES-1].next = NULL;
	freeSmokes = &smokes[0];
	numActiveSmokes = 0;

	activeStages.Clear();

	// [EN] Reset the dummy render entity completely before configuring it. renderEntity.bounds.Clear() below clears bounds, but the huge +/-100000 bounds added later at lines 87-88 effectively replace them (original quirk: the Clear() has no lasting effect).
	// [RU] Полностью сбрасываем фиктивную сущность рендерера перед настройкой. renderEntity.bounds.Clear() ниже очищает габариты, но добавленные позже огромные границы +/-100000 (строки 87-88) фактически их заменяют (особенность оригинала: Clear() не даёт итогового эффекта).
	memset( &renderEntity, 0, sizeof( renderEntity ) );

	renderEntity.bounds.Clear();
	// [EN] axis: identity orientation (particles store their own world origin/axis; the dummy entity itself is unrotated). Shader parameters: RED, GREEN, BLUE = 1 makes the base tint white; index 3 (alpha/parity slot used by particle shaders) = 1. All smoke systems share these renderEntity.shaderParms, so particle color comes from the particle definition.
	// [RU] axis: единичная ориентация (частицы хранят собственные мировые origin/axis; сама фиктивная сущность не повёрнута). Параметры шейдера: RED, GREEN, BLUE = 1 задают белый базовый оттенок; индекс 3 (альфа/служебный слот шейдеров частиц) = 1. Все дымовые системы используют общие renderEntity.shaderParms, поэтому цвет частиц задаётся в их определении.
	renderEntity.axis = mat3_identity;
	renderEntity.shaderParms[ SHADERPARM_RED ]		= 1;
	renderEntity.shaderParms[ SHADERPARM_GREEN ]	= 1;
	renderEntity.shaderParms[ SHADERPARM_BLUE ]		= 1;
	renderEntity.shaderParms[3] = 1;

	// [EN] hModel: allocated render model owned by renderModelManager (freed in Shutdown via FreeModel). InitEmpty(smokeParticle_SnapshotName) initializes it as an empty snapshot model: no surfaces yet; they are rebuilt by UpdateRenderEntity through AllocSurfaceTriangles/AddSurface.
	// [RU] hModel: выделенная модель рендерера, принадлежит renderModelManager (освобождается в Shutdown через FreeModel). InitEmpty(smokeParticle_SnapshotName) инициализирует её как пустую snapshot-модель: поверхностей пока нет; их перестраивает UpdateRenderEntity через AllocSurfaceTriangles/AddSurface.
	renderEntity.hModel = renderModelManager->AllocModel();
	renderEntity.hModel->InitEmpty( smokeParticle_SnapshotName );

	// [EN] Translation of the original note above: we certainly don't want particle shadows. noShadow = 1 disables shadow casting for the dummy model.
	// [RU] Перевод исходного комментария выше: тени от частиц точно не нужны. noShadow = 1 отключает отбрасывание теней фиктивной моделью.
	// we certainly don't want particle shadows
	renderEntity.noShadow = 1;

	// [EN] Translation of the original note above: huge bounds so the dummy entity is present in every world area. Adding two opposite corners (+/-100000 world units on each axis) makes the AABB cover the whole world, ensuring the renderer always considers the callback entity potentially visible.
	// [RU] Перевод исходного комментария выше: огромные габариты, чтобы фиктивная сущность присутствовала в каждой области мира. Две противоположные точки (+/-100000 мировых юнитов по каждой оси) дают AABB на весь мир, и рендерер всегда считает сущность с callback потенциально видимой.
	// huge bounds, so it will be present in every world area
	renderEntity.bounds.AddPoint( idVec3(-100000, -100000, -100000) );
	renderEntity.bounds.AddPoint( idVec3( 100000,  100000,  100000) );

	// [EN] callback: static function called by the renderer whenever the model must be presented for a view (renderEntity and renderView passed); ModelCallback forwards to gameLocal.smokeParticles->UpdateRenderEntity().
	// [RU] callback: статическая функция, вызываемая рендерером каждый раз, когда модель нужно подготовить для вида (передаются renderEntity и renderView); ModelCallback перенаправляет вызов в gameLocal.smokeParticles->UpdateRenderEntity().
	renderEntity.callback = idSmokeParticles::ModelCallback;
	// [EN] Translation of the original note above: add to renderer list. AddEntityDef registers the dummy entity and returns its renderer handle, stored in renderEntityHandle (-1 initially); no UpdateEntityDef is needed because the callback builds geometry.
	// [RU] Перевод исходного комментария выше: добавить в список рендерера. AddEntityDef регистрирует фиктивную сущность и возвращает её дескриптор рендерера в renderEntityHandle (изначально -1); UpdateEntityDef не нужен, так как геометрию строит callback.
	// add to renderer list
	renderEntityHandle = gameRenderWorld->AddEntityDef( &renderEntity );

	// [EN] currentParticleTime = -1: no view rendered yet, so the first UpdateRenderEntity always rebuilds; initialized = true marks resources ready (Shutdown will be needed on next Init or destruction).
	// [RU] currentParticleTime = -1: ни один вид ещё не отрисован, поэтому первая UpdateRenderEntity всегда перестраивает геометрию; initialized = true отмечает готовность ресурсов (при следующем Init или уничтожении понадобится Shutdown).
	currentParticleTime = -1;

	initialized = true;
}

/*
================
idSmokeParticles::Shutdown
================
*/
/*
================
[EN] idSmokeParticles::Shutdown: releases renderer resources created by Init(): unregisters the dummy entity via gameRenderWorld->FreeEntityDef(renderEntityHandle) if a handle is present (-1 otherwise), freeing the entity before its model; frees the snapshot model via renderModelManager->FreeModel(renderEntity.hModel) and NULLs the pointers. Sets initialized = false. The smokes pool, activeStages, freeSmokes and counters are left untouched (contents are not cleared); safe to call on an uninitialized object.
[RU] idSmokeParticles::Shutdown: освобождает ресурсы рендерера, созданные Init(): удаляет фиктивную сущность через gameRenderWorld->FreeEntityDef(renderEntityHandle), если дескриптор существует (-1 иначе), освобождая сущность раньше её модели; освобождает snapshot-модель через renderModelManager->FreeModel(renderEntity.hModel) и обнуляет указатели. Ставит initialized = false. Пул smokes, activeStages, freeSmokes и счётчики не трогаются (содержимое не очищается); безопасно вызывать для неинициализированного объекта.
================
*/
void idSmokeParticles::Shutdown( void ) {
	// [EN] Translation of the original note above: make sure the render entity is freed before the model is freed (the renderer may still reference the model through the entity). Order below follows that rule.
	// [RU] Перевод исходного комментария выше: убедиться, что сущность рендерера освобождена раньше модели (рендерер может ещё ссылаться на модель через сущность). Порядок ниже соблюдает это правило.
	// make sure the render entity is freed before the model is freed
	// [EN] renderEntityHandle: renderer handle returned by Init(); -1 means not registered (e.g. Shutdown called twice or before Init). FreeEntityDef removes the dummy entity from the renderer; then the handle is reset to -1.
	// [RU] renderEntityHandle: дескриптор рендерера от Init(); -1 означает, что сущность не зарегистрирована (повторный Shutdown или до Init). FreeEntityDef удаляет фиктивную сущность из рендерера; затем дескриптор сбрасывается в -1.
	if ( renderEntityHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( renderEntityHandle );
		renderEntityHandle = -1;
	}
	// [EN] hModel: snapshot model allocated in Init(); freed through its owning renderModelManager and set to NULL so a repeated Shutdown does not free it twice. After both resources are gone, initialized = false marks the manager as shut down.
	// [RU] hModel: snapshot-модель, выделенная в Init(); освобождается через владеющий renderModelManager и обнуляется, чтобы повторный Shutdown не освободил её дважды. После освобождения обоих ресурсов initialized = false отмечает менеджер как остановленный.
	if ( renderEntity.hModel != NULL ) {
		renderModelManager->FreeModel( renderEntity.hModel );
		renderEntity.hModel = NULL;
	}
	initialized = false;
}

/*
================
idSmokeParticles::FreeSmokes
================
*/
/*
================
[EN] idSmokeParticles::FreeSmokes: public cleanup pass that recycles all expired smoke particles ahead of rendering. Walks every activeSmokeStage_t in activeStages and, for each particle, computes age fraction frac = (gameLocal.time - privateStartTime) / (stage->particleLife * 1000); if frac >= 1.0f the particle is unlinked from the stage's singly-linked list, pushed onto the freeSmokes free list and numActiveSmokes is decremented. When a stage's particle list becomes empty the stage entry is removed from activeStages. Side effects: mutates activeStages, freeSmokes and numActiveSmokes; particles also expire lazily inside UpdateRenderEntity.
[RU] idSmokeParticles::FreeSmokes: открытый проход очистки, перерабатывающий все истёкшие дымовые частицы заранее, до отрисовки. Обходит каждую activeSmokeStage_t в activeStages и для каждой частицы вычисляет долю возраста frac = (gameLocal.time - privateStartTime) / (stage->particleLife * 1000); если frac >= 1.0f, частица исключается из односвязного списка стадии, кладётся в список свободных freeSmokes, а numActiveSmokes уменьшается. Когда список частиц стадии пустеет, элемент activeStages удаляется. Побочные эффекты: меняет activeStages, freeSmokes и numActiveSmokes; частицы также истекают лениво в UpdateRenderEntity.
================
*/
void idSmokeParticles::FreeSmokes( void ) {
	// [EN] activeStageNum: index loop over activeStages (idList<activeSmokeStage_t>). Note the list may shrink inside the loop (RemoveIndex + activeStageNum-- below), so the loop counter is adjusted to revisit the shifted entry.
	// [RU] activeStageNum: индексный цикл по activeStages (idList<activeSmokeStage_t>). Список может уменьшаться внутри цикла (RemoveIndex + activeStageNum-- ниже), поэтому счётчик корректируется, чтобы заново обработать сдвинувшийся элемент.
	for ( int activeStageNum = 0; activeStageNum < activeStages.Num(); activeStageNum++ ) {
	// [EN] smoke: current particle node in the stage list; next: saved smoke->next so the traversal survives unlinking/recycling of smoke; last: previous surviving particle (NULL before the head) used to splice out a removed node. All are borrowed pointers into the smokes pool.
	// [RU] smoke: текущий узел частицы в списке стадии; next: сохранённый smoke->next, чтобы обход не прервался после изъятия/переработки smoke; last: предыдущая выжившая частица (NULL перед головой) для вырезания удаляемого узла. Все — заимствованные указатели в пул smokes.
		singleSmoke_t *smoke, *next, *last;

	// [EN] active: pointer to the current activeSmokeStage_t entry; stage: pointer to its shared idParticleStage declaration (owned by the idDeclParticle smoke declaration, not freed here); active->smokes is the head of this stage's particle list.
	// [RU] active: указатель на текущий элемент activeSmokeStage_t; stage: указатель на общее объявление idParticleStage (принадлежит объявлению дыма idDeclParticle, здесь не освобождается); active->smokes — голова списка частиц этой стадии.
		activeSmokeStage_t *active = &activeStages[activeStageNum];
		const idParticleStage *stage = active->stage;

	// [EN] Walk the stage list from head to tail, keeping the next link in next before any modification; last starts as NULL because the head has no predecessor.
	// [RU] Обходим список стадии от головы до хвоста, сохраняя следующую связь в next до любых изменений; last изначально NULL, так как у головы нет предшественника.
		for ( last = NULL, smoke = active->smokes; smoke; smoke = next ) {
			next = smoke->next;

	// [EN] frac: dimensionless particle age fraction: elapsed game time in milliseconds since this particle's birth (privateStartTime) divided by its full life in milliseconds (stage->particleLife is in seconds, multiplied by 1000). 0 at birth, 1 at death; >= 1 means expired.
	// [RU] frac: безразмерная доля возраста частицы: прошедшее игровое время в миллисекундах с её рождения (privateStartTime), делённое на полное время жизни в миллисекундах (stage->particleLife в секундах, умножается на 1000). 0 при рождении, 1 при смерти; >= 1 — истекла.
			float frac = (float)( gameLocal.time - smoke->privateStartTime ) / ( stage->particleLife * 1000 );
	// [EN] Expired particle: remove it from the stage list and put it back on the free list. Original notes: "remove the particle from the stage list" and "put the particle on the free list". If a previous survivor exists (last != NULL), it is relinked to smoke->next; otherwise the head active->smokes is advanced. Then smoke->next = freeSmokes, freeSmokes = smoke, numActiveSmokes--; continue keeps last pointing at the last surviving node.
	// [RU] Истёкшая частица: удаляем её из списка стадии и возвращаем в список свободных. Исходные пометки: «убрать частицу из списка стадии» и «положить частицу в список свободных». Если есть предыдущая выжившая (last != NULL), она перелинковывается на smoke->next; иначе сдвигается голова active->smokes. Затем smoke->next = freeSmokes, freeSmokes = smoke, numActiveSmokes--; continue оставляет last указывать на последний выживший узел.
			if ( frac >= 1.0f ) {
				// remove the particle from the stage list
				if ( last != NULL ) {
					last->next = smoke->next;
				} else {
					active->smokes = smoke->next;
				}
				// put the particle on the free list
	// [EN] Push the expired slot onto the head of the freeSmokes free list and decrement numActiveSmokes (live particle count); continue skips last = smoke so last still points to the previous surviving node.
	// [RU] Кладём истёкший слот в голову списка свободных freeSmokes и уменьшаем numActiveSmokes (число живых частиц); continue пропускает last = smoke, поэтому last по-прежнему указывает на предыдущий выживший узел.
				smoke->next = freeSmokes;
				freeSmokes = smoke;
				numActiveSmokes--;
				continue;
			}

	// [EN] Particle is still alive: remember it as the predecessor for the next node so a later removal can splice around it; traversal advances via smoke = next.
	// [RU] Частица ещё жива: запоминаем её как предшественника для следующего узла, чтобы при будущем удалении вырезать его; переход — smoke = next.
			last = smoke;
		}

	// [EN] Original note: "remove this from the activeStages list". RemoveIndex shifts all later entries one slot down, so activeStageNum-- followed by the loop's activeStageNum++ makes the next iteration visit the entry that just moved into this index (no stage skipped). active pointer is not used after removal.
	// [RU] Исходная пометка: «удалить это из списка activeStages». RemoveIndex сдвигает все последующие элементы на одну позицию вниз, поэтому activeStageNum-- вместе с activeStageNum++ в цикле заставляет следующую итерацию обработать элемент, только что сдвинувшийся на этот индекс (ни одна стадия не пропускается). Указатель active после удаления не используется.
		if ( !active->smokes ) {
			// remove this from the activeStages list
			activeStages.RemoveIndex( activeStageNum );
			activeStageNum--;
		}
	}
}

/*
================
idSmokeParticles::EmitSmoke

Called by game code to drop another particle into the list
================
*/
/*
================
[EN] idSmokeParticles::EmitSmoke: called by game code to emit smoke particles for particle declaration smoke from its systemStartTime up to the current game frame (original banner note above: "Called by game code to drop another particle into the list"). For each stage in smoke->stages that is valid (cycleMsec != 0, material != NULL, particleLife > 0), computes how many particles should have been born between the previous frame's count and the current count, locates or creates the matching activeSmokeStage_t in activeStages, and moves that many slots from freeSmokes into the stage's particle list with index, emission origin/axis snapshot, per-particle random state and privateStartTime. Returns false immediately for NULL smoke, non-new frames, dedicated servers, or future start times. Side effects: mutates activeStages, freeSmokes, numActiveSmokes and particle slots; prints a diagnostic and returns true when the pool is exhausted. Timing: must be called once per new game frame (gameLocal.isNewFrame); requires systemStartTime <= gameLocal.time (asserted in debug).
     @param smoke [EN] particle declaration (idDeclParticle) describing the smoke system and its stages; NULL returns false. Owned by declManager.
                  [RU] объявление частиц (idDeclParticle) с описанием системы дыма и её стадий; NULL возвращает false. Принадлежит declManager.
     @param systemStartTime [EN] game time in milliseconds when the smoke system started emitting; must not be in the future (<= gameLocal.time, or time 0).
                             [RU] игровое время в миллисекундах, когда система дыма начала испускать; не должно быть в будущем (<= gameLocal.time или время 0).
     @param diversity [EN] seed factor for the local deterministic RNG (idRandom seeded with 0xffff * diversity, truncated to int); different systems get different particle variations.
                      [RU] множитель-затравка локального детерминированного ГПСЧ (idRandom с затравкой 0xffff * diversity, усечённой до int); разные системы получают разные вариации частиц.
     @param origin [EN] world-space emission position in units, copied into each new particle (not tracked afterwards).
                   [RU] позиция испускания в мировом пространстве (юниты), копируется в каждую новую частицу (далее не отслеживается).
     @param axis [EN] world-space emission orientation matrix (3x3), copied into each new particle.
                 [RU] матрица ориентации (3x3) в мировом пространстве, копируется в каждую новую частицу.
     @return [EN] true if any stage will still emit particles in later frames (continues == true) or if the pool ran out (original quirk: returns true after "no free smokes" diagnostic); false when smoke is NULL, call rejected (not a new frame, dedicated server, future start), or all stages have finished emitting.
             [RU] true, если какая-либо стадия будет испускать частицы в последующих кадрах (continues == true) или если пул исчерпан (особенность оригинала: после диагностики "no free smokes" возвращается true); false при smoke == NULL, отклонённом вызове (не новый кадр, выделенный сервер, старт в будущем) или когда все стадии закончили испускать.
================
*/
bool idSmokeParticles::EmitSmoke( const idDeclParticle *smoke, const int systemStartTime, const float diversity, const idVec3 &origin, const idMat3 &axis ) {
	// [EN] continues: local result flag, initially false; set to true at line 236 if at least one stage still has particles left to emit in future frames (nowCount < totalParticles-1) and returned at the end at line 280 so the caller knows to keep calling EmitSmoke next frame.
	// [RU] continues: локальный флаг результата, изначально false; становится true на строке 236, если хотя бы у одной стадии ещё остались частицы для испускания в следующих кадрах (nowCount < totalParticles-1), и возвращается в конце на строке 280, чтобы вызывающий знал о необходимости продолжать вызовы EmitSmoke.
	bool	continues = false;

	// [EN] No particle declaration: nothing can be emitted, return false.
	// [RU] Нет объявления частиц: испускать нечего, возвращаем false.
	if ( !smoke ) {
		return false;
	}

	// [EN] gameLocal.isNewFrame: true only on the first EmitSmoke/game update for a new game frame; repeated calls within the same frame are rejected so one frame does not emit particles twice.
	// [RU] gameLocal.isNewFrame: истинно только при первом обновлении/вызове EmitSmoke в новом игровом кадре; повторные вызовы в том же кадре отклоняются, чтобы частицы не испускались дважды за кадр.
	if ( !gameLocal.isNewFrame ) {
		return false;
	}

	// [EN] Translation of the original note above: a dedicated server doesn't smoke. It has no UpdateRenderEntity/render callback, so emitted particles would never be freed. gameLocal.localClientNum < 0 identifies a dedicated server; return false there.
	// [RU] Перевод исходного комментария выше: выделенный сервер не «дымит». У него нет UpdateRenderEntity/рендер-callback, поэтому испущенные частицы никогда не освобождались бы. gameLocal.localClientNum < 0 обозначает выделенный сервер; там возвращаем false.
	// dedicated doesn't smoke. No UpdateRenderEntity, so they would not be freed
	if ( gameLocal.localClientNum < 0 ) {
		return false;
	}

	// [EN] Debug-only sanity check (assert compiled out in release): the system cannot have started in the future relative to game time (except at time 0). The following runtime check enforces the same rule by returning false.
	// [RU] Проверка только в отладочной сборке (assert исчезает в release): система не могла стартовать в будущем относительно игрового времени (кроме времени 0). Следующая рабочая проверка обеспечивает то же правило возвратом false.
	assert( gameLocal.time == 0 || systemStartTime <= gameLocal.time );
	if ( systemStartTime > gameLocal.time ) {
		return false;
	}

	// [EN] steppingRandom: local deterministic random generator state for this call, seeded with 0xffff * diversity (float-to-int truncation). It is copied into each new particle's random field and advanced once per emitted particle (line 276), giving reproducible per-particle variation independent of gameLocal.random. Loop below: "for each stage in the smoke that is still emitting particles, emit a new singleSmoke_t" (original note).
	// [RU] steppingRandom: локальное детерминированное состояние ГПСЧ для этого вызова с затравкой 0xffff * diversity (усечение float в int). Копируется в поле random каждой новой частицы и продвигается один раз на частицу (строка 276), давая воспроизводимую вариацию частиц независимо от gameLocal.random. Цикл ниже: «для каждой стадии дыма, которая ещё испускает частицы, создать новый singleSmoke_t» (исходная пометка).
	idRandom steppingRandom( 0xffff * diversity );

	// for each stage in the smoke that is still emitting particles, emit a new singleSmoke_t
	// [EN] stageNum: index loop over smoke->stages (idList<idParticleStage*> owned by the declaration); stage: borrowed pointer to the current stage's definition. Stages are skipped below if cycleMsec == 0, material == NULL, or particleLife <= 0.
	// [RU] stageNum: индексный цикл по smoke->stages (idList<idParticleStage*> из объявления); stage: заимствованный указатель на определение текущей стадии. Стадии пропускаются ниже при cycleMsec == 0, material == NULL или particleLife <= 0.
	for ( int stageNum = 0; stageNum < smoke->stages.Num(); stageNum++ ) {
		const idParticleStage *stage = smoke->stages[stageNum];

	// [EN] cycleMsec = (particleLife + deadTime) * 1000 in ms; 0 means the stage is disabled/invalid and would divide by zero in the emission math, so skip it. Also skip stages with no material (nothing to draw) and non-positive particleLife (line 200).
	// [RU] cycleMsec = (particleLife + deadTime) * 1000 мс; 0 означает отключённую/некорректную стадию и деление на ноль в расчёте испускания, поэтому пропускаем. Также пропускаем стадии без материала (нечего рисовать) и с particleLife <= 0 (строка 200).
		if ( !stage->cycleMsec ) {
			continue;
		}

		if ( !stage->material ) {
			continue;
		}

		if ( stage->particleLife <= 0 ) {
			continue;
		}

	// [EN] Translation of the original note above: see how many particles we should emit this tic. Original FIXME note below (line 205) says stage->timeOffset (seconds offset from system start for the first particle) is not applied: the line "smoke.privateStartTime += stage->timeOffset;" is commented out in the original.
	// [RU] Перевод исходного комментария выше: определить, сколько частиц нужно испустить в этом тике. Исходная пометка FIXME ниже (строка 205): stage->timeOffset (смещение в секундах от старта системы для первой частицы) не применяется — строка "smoke.privateStartTime += stage->timeOffset;" закомментирована в оригинале.
		// see how many particles we should emit this tic
		// FIXME: 			smoke.privateStartTime += stage->timeOffset;
	// [EN] finalParticleTime: effective emission window in milliseconds as int = cycleMsec (ms) * spawnBunching (float 0..1: 0 = all particles at the first instant, 1 = evenly spread over the cycle); fractional ms truncated. Special case 0 means "spawn all at once" (handled below).
	// [RU] finalParticleTime: эффективное окно испускания в миллисекундах (int) = cycleMsec (мс) * spawnBunching (float 0..1: 0 — все частицы в первый миг, 1 — равномерно за цикл); дробные мс отбрасываются. Особый случай 0 означает «все сразу» (обрабатывается ниже).
		int		finalParticleTime = stage->cycleMsec * stage->spawnBunching;
	// [EN] deltaMsec: milliseconds elapsed since the smoke system started emitting; non-negative because future systemStartTime already returned false. Both nowCount and prevCount are particle counts used as loop bounds (0-based indices).
	// [RU] deltaMsec: прошедшие миллисекунды с начала испускания системы; неотрицательно, так как systemStartTime в будущем уже отсечён. nowCount и prevCount — количества частиц, используемые как границы цикла (0-базовые индексы).
		int		deltaMsec = gameLocal.time - systemStartTime;

		int		nowCount, prevCount;
	// [EN] spawnBunching == 0 (finalParticleTime == 0): all particles come out at once (original note line 211). If this is the start frame (gameLocal.time == systemStartTime), prevCount = -1 and nowCount = totalParticles-1 so the loop below emits particles 0..totalParticles-1. Otherwise prevCount = totalParticles and nowCount is left uninitialized on purpose in the original; the guard at line 229 (prevCount >= totalParticles) always continues before nowCount is read.
	// [RU] spawnBunching == 0 (finalParticleTime == 0): все частицы выходят сразу (исходная пометка строка 211). Если это кадр старта (gameLocal.time == systemStartTime), prevCount = -1 и nowCount = totalParticles-1, так что цикл ниже испускает частицы 0..totalParticles-1. Иначе prevCount = totalParticles, а nowCount в оригинале намеренно остаётся неинициализированным; проверка на строке 229 (prevCount >= totalParticles) всегда делает continue до чтения nowCount.
		if ( finalParticleTime == 0 ) {
			// if spawnBunching is 0, they will all come out at once
			if ( gameLocal.time == systemStartTime ) {
				prevCount = -1;
				nowCount = stage->totalParticles-1;
			} else {
				prevCount = stage->totalParticles;
			}
		} else {
	// [EN] Normal case: nowCount = floor((deltaMsec / finalParticleTime) * totalParticles) = how many particles should have been emitted by now (0..totalParticles); clamped to totalParticles-1 just below so it stays a valid 0-based index. prevCount repeats the same formula one nominal frame earlier (deltaMsec - USERCMD_MSEC, where USERCMD_MSEC = 16 ms) and is clamped to at least -1 (lines 223-226).
	// [RU] Обычный случай: nowCount = floor((deltaMsec / finalParticleTime) * totalParticles) — сколько частиц должно было выйти к этому моменту (0..totalParticles); чуть ниже ограничивается totalParticles-1, чтобы оставаться корректным 0-базовым индексом. prevCount повторяет ту же формулу на один номинальный кадр раньше (deltaMsec - USERCMD_MSEC, USERCMD_MSEC = 16 мс) и ограничивается снизу значением -1 (строки 223-226).
			nowCount = floor( ( (float)deltaMsec / finalParticleTime ) * stage->totalParticles );
			if ( nowCount >= stage->totalParticles ) {
				nowCount = stage->totalParticles-1;
			}
			prevCount = floor( ((float)( deltaMsec - USERCMD_MSEC ) / finalParticleTime) * stage->totalParticles );
			if ( prevCount < -1 ) {
				prevCount = -1;
			}
		}

	// [EN] Original note line 230: "no more particles from this stage". This stage already emitted its last particle in a previous frame (prevCount >= totalParticles), so skip it. Also this guard prevents reading uninitialized nowCount in the finalParticleTime == 0 path.
	// [RU] Исходная пометка строка 230: «больше нет частиц от этой стадии». Стадия уже испустила последнюю частицу в прошлом кадре (prevCount >= totalParticles), пропускаем её. Эта же проверка не даёт прочитать неинициализированный nowCount в ветке finalParticleTime == 0.
		if ( prevCount >= stage->totalParticles ) {
			// no more particles from this stage
			continue;
		}

	// [EN] Original note lines 235-236: "the system will need to emit particles next frame as well". If the current target index is below the last particle index, the stage is not finished -> continues = true.
	// [RU] Исходные пометки строки 235-236: «системе потребуется испускать частицы и в следующем кадре». Если текущий целевой индекс меньше последнего индекса частицы, стадия не завершена -> continues = true.
		if ( nowCount < stage->totalParticles-1 ) {
			// the system will need to emit particles next frame as well
			continues = true;
		}

	// [EN] Translation of the original note above: find an activeSmokeStage that matches this stage pointer. activeSmokeStage_t *active (line 240) is the found/new entry; int i (line 241) is the search index over activeStages and then the index returned by Append.
	// [RU] Перевод исходного комментария выше: найти activeSmokeStage, соответствующий этой стадии. activeSmokeStage_t *active (строка 240) — найденный/новый элемент; int i (строка 241) — индекс поиска по activeStages, затем индекс, возвращённый Append.
		// find an activeSmokeStage that matches this
		activeSmokeStage_t	*active;
		int i;
	// [EN] Linear search for an active stage whose stage pointer equals this stage; break leaves i at the match, otherwise i == activeStages.Num() means not found. If not found (line 248), a new activeSmokeStage_t newActive (line 250) is filled with smokes = NULL and stage = stage, appended (Append returns its index i), and active is re-derived from &activeStages[i] because Append can reallocate the list.
	// [RU] Линейный поиск активной стадии с указателем stage, равным текущему; break оставляет i на совпадении, иначе i == activeStages.Num() означает «не найдено». Если не найдено (строка 248), новый activeSmokeStage_t newActive (строка 250) заполняется smokes = NULL и stage = stage, добавляется через Append (возвращает индекс i), а active заново берётся как &activeStages[i], так как Append может перевыделить список.
		for ( i = 0 ; i < activeStages.Num() ; i++ ) {
			active = &activeStages[i];
			if ( active->stage == stage ) {
				break;
			}
		}
		if ( i == activeStages.Num() ) {
			// add a new one
			activeSmokeStage_t	newActive;

			newActive.smokes = NULL;
			newActive.stage = stage;
			i = activeStages.Append( newActive );
			active = &activeStages[i];
		}

		// add all the required particles
	// [EN] Emit every missing particle index from prevCount+1 through nowCount inclusive (inclusive loop bound nowCount). If the pool is exhausted before all are added (!freeSmokes at line 260), print "idSmokeParticles::EmitSmoke: no free smokes with %d active stages" and return true immediately (original quirk: reports "continues" even though no further particles were added and previous stages may be unfinished).
	// [RU] Испускаем все недостающие индексы частиц от prevCount+1 до nowCount включительно (включённая граница nowCount). Если пул исчерпан до добавления всех (!freeSmokes на строке 260), печатаем "idSmokeParticles::EmitSmoke: no free smokes with %d active stages" и сразу возвращаем true (особенность оригинала: сообщаем «продолжить», хотя новые частицы не добавлены и предыдущие стадии могли не завершиться).
		for ( prevCount++ ; prevCount <= nowCount ; prevCount++ ) {
			if ( !freeSmokes ) {
				gameLocal.Printf( "idSmokeParticles::EmitSmoke: no free smokes with %d active stages\n", activeStages.Num() );
				return true;
			}
	// [EN] newSmoke: next free slot popped from the head of freeSmokes; freeSmokes advances to freeSmokes->next and numActiveSmokes is incremented because the slot is now live.
	// [RU] newSmoke: очередной свободный слот, снятый с головы freeSmokes; freeSmokes сдвигается на freeSmokes->next, а numActiveSmokes увеличивается, так как слот стал живым.
			singleSmoke_t	*newSmoke = freeSmokes;
			freeSmokes = freeSmokes->next;
			numActiveSmokes++;

	// [EN] Fill the new particle: index = prevCount (0-based particle index within the stage, passed to CreateParticle); axis/origin = emitter pose snapshot from the arguments (world units/3x3 orientation); random = steppingRandom copy (per-particle RNG state); privateStartTime = birth time in ms = systemStartTime + prevCount * finalParticleTime / stage->totalParticles (staggered birth times across the emission window, integer division). Then push onto the front of the stage list: newSmoke->next = active->smokes; active->smokes = newSmoke (reverses insertion order).
	// [RU] Заполняем новую частицу: index = prevCount (0-базовый индекс частицы в стадии, передаётся в CreateParticle); axis/origin = снимок позы эмиттера из аргументов (мировые юниты/ориентация 3x3); random = копия steppingRandom (состояние ГПСЧ частицы); privateStartTime = время рождения в мс = systemStartTime + prevCount * finalParticleTime / stage->totalParticles (разнесённые времена рождения по окну испускания, целочисленное деление). Затем вставка в голову списка стадии: newSmoke->next = active->smokes; active->smokes = newSmoke (обратный порядок добавления).
			newSmoke->index = prevCount;
			newSmoke->axis = axis;
			newSmoke->origin = origin;
			newSmoke->random = steppingRandom;
			newSmoke->privateStartTime = systemStartTime + prevCount * finalParticleTime / stage->totalParticles;
			newSmoke->next = active->smokes;
			active->smokes = newSmoke;

	// [EN] Advance the local generator one step (translation of the original trailing comment: advance the random) so the next particle gets a different random state; at the end return continues (true if more frames of emission remain, false otherwise).
	// [RU] Продвигаем локальный генератор на шаг (перевод исходного комментария в конце строки: продвинуть генератор) чтобы следующая частица получила другое случайное состояние; в конце возвращается continues (true, если остались кадры испускания, иначе false).
			steppingRandom.RandomInt();	// advance the random
		}
	}

	return continues;
}

/*
================
idSmokeParticles::UpdateRenderEntity
================
*/
/*
================
[EN] idSmokeParticles::UpdateRenderEntity: callback implementation invoked by the renderer through ModelCallback to present the dummy smoke model for a view. First empties the snapshot model (InitEmpty) because there is no persistent geometry; returns false if renderView is NULL (non-view queries such as traces should see an empty model) or if renderView->time equals currentParticleTime and forceUpdate is false. Otherwise records currentParticleTime = renderView->time and rebuilds geometry per active stage: allocates srfTriangles_t sized for all live particles (count * stage->NumQuadsPerParticle() quads, 4 verts and 6 indices each), walks each stage's particle list removing expired particles (frac >= 1) back to freeSmokes, fills particleGen_t for survivors (index, random, origin, axis, originalRandom, age, frac) and appends vertices via stage->CreateParticle(); when vertices exist it writes the 6-index-per-quad list and adds a modelSurface_t with stage->material to hModel. Stages whose lists become empty are removed from activeStages. Returns true when the geometry was regenerated. Side effects: mutates the snapshot model, particle lists, freeSmokes, numActiveSmokes, activeStages and currentParticleTime; original FIXME at line 290 notes surfaces could be reused instead of re-created each call.
     @param renderEntity [EN] render entity whose hModel is rebuilt; normally the manager's own dummy renderEntity (callback installed in Init()).
                         [RU] сущность рендерера, чья hModel перестраивается; обычно собственная фиктивная renderEntity менеджера (callback установлен в Init()).
     @param renderView [EN] current render view supplying time (ms) and forceUpdate; NULL for non-view queries.
                       [RU] текущий вид рендера с полями time (мс) и forceUpdate; NULL для не-видовых запросов.
     @return [EN] true if particle geometry was rebuilt (new surfaces added, renderer should use them); false if skipped because renderView is NULL or the same view time was already processed without forceUpdate.
             [RU] true, если геометрия частиц перестроена (поверхности добавлены, рендерер должен их использовать); false, если вызов пропущен из-за renderView == NULL или то же время вида уже обработано без forceUpdate.
================
*/
bool idSmokeParticles::UpdateRenderEntity( renderEntity_s *renderEntity, const renderView_t *renderView ) {

	// [EN] Translation of original FIXME: re-use model surfaces. Original behavior: InitEmpty() wipes the snapshot model at line 291 on every call, even before the early returns below, and new triangle surfaces are allocated every rebuild.
	// [RU] Перевод исходной пометки FIXME: переиспользовать поверхности модели. Так в оригинале: InitEmpty() очищает snapshot-модель на строке 291 при каждом вызове, даже до ранних выходов ниже, а новые треугольные поверхности выделяются при каждой перестройке.
	// FIXME: re-use model surfaces
	// [EN] Empties the snapshot model surface list and re-initializes it under smokeParticle_SnapshotName. Original quirk: this happens before the NULL-view and cached-time checks, so when those return false the model has been emptied (returns false = "not regenerated").
	// [RU] Очищает список поверхностей snapshot-модели и заново инициализирует её под именем smokeParticle_SnapshotName. Особенность оригинала: это происходит до проверок renderView == NULL и кэша времени, поэтому при их срабатывании (возврат false) модель уже очищена (false = «не перестроено»).
	renderEntity->hModel->InitEmpty( smokeParticle_SnapshotName );

	// [EN] Translation of the original comment (lines 293-294): this may be triggered by a model trace or other non-view related source, to which we should look like an empty model. Hence if renderView is NULL, return false immediately with the model left empty.
	// [RU] Перевод исходного комментария (строки 293-294): вызов может прийти от трассировки по модели или другого не-видового источника, для которых мы должны выглядеть пустой моделью. Поэтому при renderView == NULL сразу возвращаем false, оставляя модель пустой.
	// this may be triggered by a model trace or other non-view related source,
	// to which we should look like an empty model
	if ( !renderView ) {
		return false;
	}

	// don't regenerate it if it is current
	// [EN] Cache check: renderView->time (view time in ms) already equals currentParticleTime and forceUpdate is false -> geometry is already up to date for this view time, return false. Original translation of note in header: don't regenerate if current. Note the model was already emptied at line 291 before this check.
	// [RU] Проверка кэша: renderView->time (время вида в мс) уже равно currentParticleTime и forceUpdate ложен -> геометрия для этого времени вида уже актуальна, возвращаем false. Перевод пометки из заголовка: не пересчитывать, если актуально. Заметим: модель уже очищена на строке 291 до этой проверки.
	if ( renderView->time == currentParticleTime && !renderView->forceUpdate ) {
		return false;
	}
	currentParticleTime = renderView->time;

	// [EN] g: particleGen_t per-particle generation context passed to stage->CreateParticle(). renderEnt/renderView point at the callback arguments; per particle the loop fills frac (age fraction 0..1), index (particle index in stage), random (particle RNG state), origin/axis (world emission pose) and originalRandom (copy of random before generation), age (seconds = frac * particleLife). currentParticleTime = renderView->time (line 303) records the rebuilt view time.
	// [RU] g: контекст генерации одной частицы particleGen_t, передаваемый в stage->CreateParticle(). renderEnt/renderView указывают на аргументы callback; для каждой частицы цикл заполняет frac (доля возраста 0..1), index (индекс частицы в стадии), random (состояние ГПСЧ частицы), origin/axis (мировая поза испускания) и originalRandom (копия random до генерации), age (секунды = frac * particleLife). currentParticleTime = renderView->time (строка 303) запоминает время перестроенного вида.
	particleGen_t g;

	// [EN] Set constant context pointers once: renderEnt = the render entity being rebuilt, renderView = the view being rendered (shader/render-time queries by particle code).
	// [RU] Один раз задаём постоянные указатели контекста: renderEnt = перестраиваемая сущность рендерера, renderView = отрисовываемый вид (запросы кода частиц к шейдеру/времени рендера).
	g.renderEnt = renderEntity;
	g.renderView = renderView;

	// [EN] activeStageNum: loop index over activeStages; entries may be removed inside the loop (RemoveIndex + activeStageNum-- at lines 381-382). Locals: activeSmokeStage_t *active (line 313) current entry; const idParticleStage *stage (line 314) its shared stage declaration; singleSmoke_t *smoke, *next, *last (line 311) list traversal pointers (current node, saved next, previous survivor).
	// [RU] activeStageNum: индекс цикла по activeStages; элементы могут удаляться внутри цикла (RemoveIndex + activeStageNum-- на строках 381-382). Локальные: activeSmokeStage_t *active (строка 313) текущий элемент; const idParticleStage *stage (строка 314) его общее объявление стадии; singleSmoke_t *smoke, *next, *last (строка 311) указатели обхода списка (текущий узел, сохранённый следующий, предыдущий выживший).
	for ( int activeStageNum = 0; activeStageNum < activeStages.Num(); activeStageNum++ ) {
		singleSmoke_t *smoke, *next, *last;

		activeSmokeStage_t *active = &activeStages[activeStageNum];
		const idParticleStage *stage = active->stage;

	// [EN] Skip stages without a material: nothing can be rendered for them (their particles are not even expired/recycled here; original behavior).
	// [RU] Пропускаем стадии без материала: для них нечего рисовать (их частицы здесь даже не истекают/не перерабатываются; так в оригинале).
		if ( !stage->material ) {
			continue;
		}

	// [EN] Translation of the original note above: allocate srfTriangles that can hold all the particles. count (line 321) is the number of particles in this stage list counted by the loop at lines 322-324; quads (line 325) = count * stage->NumQuadsPerParticle() (a stage may use several quads per particle for trails/cross-faded animation frames).
	// [RU] Перевод исходного комментария выше: выделить srfTriangles, вмещающие все частицы. count (строка 321) — число частиц в списке стадии, посчитанное циклом строк 322-324; quads (строка 325) = count * stage->NumQuadsPerParticle() (стадия может использовать несколько квадов на частицу для шлейфов/кроссфейда кадров анимации).
		// allocate a srfTriangles that can hold all the particles
		int count = 0;
		for ( smoke = active->smokes; smoke; smoke = smoke->next ) {
			count++;
		}
	// [EN] quads: maximum number of quads needed. tri (line 326) is a new srfTriangles_t from hModel->AllocSurfaceTriangles(quads * 4, quads * 6): capacity quads*4 vertices and quads*6 indices. numIndexes/numVerts are first set to full capacity (lines 327-328), numVerts is then reset to 0 at line 338 so CreateParticle can fill actual vertices, and numIndexes is rewritten at line 396.
	// [RU] quads: максимальное число квадов. tri (строка 326) — новые srfTriangles_t из hModel->AllocSurfaceTriangles(quads * 4, quads * 6): ёмкость quads*4 вершин и quads*6 индексов. numIndexes/numVerts сначала ставятся в полную ёмкость (строки 327-328), затем numVerts сбрасывается в 0 на строке 338, чтобы CreateParticle заполнил фактические вершины, а numIndexes переписывается на строке 396.
		int	quads = count * stage->NumQuadsPerParticle();
		srfTriangles_t *tri = renderEntity->hModel->AllocSurfaceTriangles( quads * 4, quads * 6 );
		tri->numIndexes = quads * 6;
		tri->numVerts = quads * 4;

	// [EN] Translation of the original note above: just always draw the particles. All six bounds entries (mins[0..2] lines 331-333, maxs[0..2] lines 334-336) are set to -99999 and +99999 so the surface is never frustum/area culled based on its own bounds (particles are always considered visible; sorting/rendering still applies).
	// [RU] Перевод исходного комментария выше: просто всегда рисовать частицы. Все шесть элементов границ (минимумы[0..2] строки 331-333, максимумы[0..2] строки 334-336) ставятся в -99999 и +99999, чтобы поверхность никогда не отсекалась по фрустуму/области по собственным габаритам (частицы всегда считаются видимыми; сортировка/отрисовка при этом работают).
		// just always draw the particles
		tri->bounds[0][0] =
		tri->bounds[0][1] =
		tri->bounds[0][2] = -99999;
		tri->bounds[1][0] =
		tri->bounds[1][1] =
		tri->bounds[1][2] = 99999;

	// [EN] Reset vertex write cursor to 0; the loop below walks the stage particle list from head, saving next at line 340, and increments numVerts by the vertex count returned by CreateParticle.
	// [RU] Сбрасываем курсор записи вершин в 0; цикл ниже обходит список частиц стадии с головы, сохраняя next на строке 340, и увеличивает numVerts на число вершин, возвращённое CreateParticle.
		tri->numVerts = 0;
		for ( last = NULL, smoke = active->smokes; smoke; smoke = next ) {
			next = smoke->next;

	// [EN] g.frac: particle age fraction (same formula as FreeSmokes; elapsed ms / (particleLife seconds * 1000)). If >= 1 the particle expired while rendering: unlink it from the stage list (relink last or advance active->smokes, lines 345-349), push it onto freeSmokes and decrement numActiveSmokes (lines 350-353), then continue without generating geometry (last unchanged). Covering original notes: "remove the particle from the stage list" and "put the particle on the free list".
	// [RU] g.frac: доля возраста частицы (та же формула, что в FreeSmokes; прошедшие мс / (particleLife в секундах * 1000)). Если >= 1, частица истекла во время отрисовки: исключаем её из списка стадии (перелинковываем last или сдвигаем active->smokes, строки 345-349), кладём в freeSmokes и уменьшаем numActiveSmokes (строки 350-353), затем continue без генерации геометрии (last не меняется). Перевод исходных пометок: «убрать частицу из списка стадии» и «положить частицу в список свободных».
			g.frac = (float)( gameLocal.time - smoke->privateStartTime ) / ( stage->particleLife * 1000 );
			if ( g.frac >= 1.0f ) {
				// remove the particle from the stage list
				if ( last != NULL ) {
					last->next = smoke->next;
				} else {
					active->smokes = smoke->next;
				}
				// put the particle on the free list
				smoke->next = freeSmokes;
				freeSmokes = smoke;
				numActiveSmokes--;
				continue;
			}

	// [EN] Fill generation inputs for a live particle: g.index = particle index within its stage (0..totalParticles-1); g.random = per-particle RNG state stored at birth (line 358); g.origin/g.axis = world emission position/orientation snapshot (lines 360-361); g.originalRandom = g.random copy before CreateParticle may advance g.random (line 363); g.age = g.frac * stage->particleLife in seconds (line 364).
	// [RU] Заполняем входные данные генерации для живой частицы: g.index = индекс частицы в стадии (0..totalParticles-1); g.random = состояние ГПСЧ частицы, сохранённое при рождении (строка 358); g.origin/g.axis = снимок мировой позиции/ориентации испускания (строки 360-361); g.originalRandom = копия g.random до того, как CreateParticle может продвинуть g.random (строка 363); g.age = g.frac * stage->particleLife в секундах (строка 364).
			g.index = smoke->index;
			g.random = smoke->random;

			g.origin = smoke->origin;
			g.axis = smoke->axis;

			g.originalRandom = g.random;
			g.age = g.frac * stage->particleLife;

	// [EN] Stage geometry generation: CreateParticle writes 0..4*NumQuadsPerParticle() idDrawVert vertices at tri->verts + tri->numVerts and returns how many were written; numVerts advances by that count. Surviving particle becomes last (line 368) so a later expired node can be unlinked after it.
	// [RU] Генерация геометрии стадии: CreateParticle записывает 0..4*NumQuadsPerParticle() вершин idDrawVert в tri->verts + tri->numVerts и возвращает число записанных; numVerts увеличивается на это число. Выжившая частица становится last (строка 368), чтобы позже истёкший узел можно было вырезать после неё.
			tri->numVerts += stage->CreateParticle( &g, tri->verts + tri->numVerts );

			last = smoke;
		}
	// [EN] Safety check: if CreateParticle produced more vertices than the allocated capacity (quads * 4), report a fatal gameLocal.Error("idSmokeParticles::UpdateRenderEntity: miscounted verts") — original behavior for a stage exceeding NumQuadsPerParticle().
	// [RU] Проверка безопасности: если CreateParticle записал больше вершин, чем вмещает выделенная ёмкость (quads * 4), вызывается фатальная gameLocal.Error("idSmokeParticles::UpdateRenderEntity: miscounted verts") — так в оригинале при превышении NumQuadsPerParticle().
		if ( tri->numVerts > quads * 4 ) {
			gameLocal.Error( "idSmokeParticles::UpdateRenderEntity: miscounted verts" );
		}

	// [EN] Original note line 376: "they were all removed". No live particles produced vertices, so discard the triangle allocation with FreeSurfaceTriangles(tri). If the stage's particle list is now empty (line 379, original note line 380 "remove this from the activeStages list"), RemoveIndex(activeStageNum) shifts later entries down and activeStageNum-- compensates for the for-loop increment at line 382 (same pattern as FreeSmokes).
	// [RU] Исходная пометка строка 376: «все они удалены». Живые частицы не дали вершин, поэтому освобождаем выделенные треугольники через FreeSurfaceTriangles(tri). Если список частиц стадии теперь пуст (строка 379, исходная пометка строка 380 «удалить это из списка activeStages»), RemoveIndex(activeStageNum) сдвигает последующие элементы вниз, а activeStageNum-- компенсирует инкремент цикла for на строке 382 (тот же приём, что в FreeSmokes).
		if ( tri->numVerts == 0 ) {

			// they were all removed
			renderEntity->hModel->FreeSurfaceTriangles( tri );

			if ( !active->smokes ) {
				// remove this from the activeStages list
				activeStages.RemoveIndex( activeStageNum );
				activeStageNum--;
			}
		} else {
	// [EN] Translation of the original note above: build the index list. indexes (line 386) is the running write offset into tri->indexes (initially 0, +6 per quad); i (line 387) iterates vertex base indices 0, 4, 8, ... while i < tri->numVerts (4 vertices per quad).
	// [RU] Перевод исходного комментария выше: построить список индексов. indexes (строка 386) — текущая позиция записи в tri->indexes (изначально 0, +6 на квад); i (строка 387) перебирает базовые индексы вершин 0, 4, 8, ... пока i < tri->numVerts (4 вершины на квад).
			// build the index list
			int	indexes = 0;
			for ( int i = 0 ; i < tri->numVerts ; i += 4 ) {
	// [EN] Two triangles per quad using vertex order (i, i+2, i+3) and (i, i+3, i+1) — lines 388-393; indexes += 6 advances to the next quad. After the loop tri->numIndexes = indexes (line 396) records the actual index count (overwriting the full-capacity value set at line 327).
	// [RU] Два треугольника на квад в порядке вершин (i, i+2, i+3) и (i, i+3, i+1) — строки 388-393; indexes += 6 переходит к следующему кваду. После цикла tri->numIndexes = indexes (строка 396) записывает фактическое число индексов (перезаписывая значение полной ёмкости со строки 327).
				tri->indexes[indexes+0] = i;
				tri->indexes[indexes+1] = i+2;
				tri->indexes[indexes+2] = i+3;
				tri->indexes[indexes+3] = i;
				tri->indexes[indexes+4] = i+3;
				tri->indexes[indexes+5] = i+1;
				indexes += 6;
			}
			tri->numIndexes = indexes;

	// [EN] surf: local modelSurface_t binding the new geometry (tri) to shader = stage->material (pointer owned by the declaration/declManager) with surface id 0; AddSurface (line 403) gives the surface to renderEntity->hModel so the snapshot model now contains it. Function returns true at line 406 (geometry rebuilt).
	// [RU] surf: локальная modelSurface_t, связывающая новую геометрию (tri) с шейдером stage->material (указатель принадлежит объявлению/declManager) и id поверхности 0; AddSurface (строка 403) передаёт поверхность в renderEntity->hModel, и snapshot-модель теперь содержит её. Функция возвращает true на строке 406 (геометрия перестроена).
			modelSurface_t	surf;
			surf.geometry = tri;
			surf.shader = stage->material;
			surf.id = 0;

			renderEntity->hModel->AddSurface( surf );
		}
	}
	return true;
}

/*
================
idSmokeParticles::ModelCallback
================
*/
/*
================
[EN] idSmokeParticles::ModelCallback: static callback installed as renderEntity.callback in Init(). The renderer invokes it whenever the dummy snapshot model must be presented for a view. If the global manager gameLocal.smokeParticles exists, forwards to gameLocal.smokeParticles->UpdateRenderEntity(renderEntity, renderView) and returns its result; otherwise (manager not created/destroyed) returns true, meaning the model needs no update / is up to date.
     @param renderEntity [EN] render entity being prepared by the renderer (the dummy smoke entity with huge bounds).
                         [RU] сущность рендерера, подготавливаемая рендерером (фиктивная дымовая сущность с огромными габаритами).
     @param renderView [EN] current render view (NULL for non-view queries such as traces).
                       [RU] текущий вид рендера (NULL для не-видовых запросов вроде трассировок).
     @return [EN] result of UpdateRenderEntity() when the manager exists; true when gameLocal.smokeParticles is NULL.
             [RU] результат UpdateRenderEntity(), если менеджер существует; true, если gameLocal.smokeParticles == NULL.
================
*/
bool idSmokeParticles::ModelCallback( renderEntity_s *renderEntity, const renderView_t *renderView ) {
	// update the particles
	// [EN] gameLocal.smokeParticles: global manager pointer owned by idGameLocal; if NULL (before creation or after destruction) there is no particle data to rebuild, so return true without touching the model (line 420).
	// [RU] gameLocal.smokeParticles: глобальный указатель менеджера, принадлежащий idGameLocal; если NULL (до создания или после уничтожения), перестраивать нечего, возвращаем true, не трогая модель (строка 420).
	if ( gameLocal.smokeParticles ) {
		return gameLocal.smokeParticles->UpdateRenderEntity( renderEntity, renderView );
	}

	return true;
}
