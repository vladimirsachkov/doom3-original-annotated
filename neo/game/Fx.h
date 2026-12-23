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

#ifndef __GAME_FX_H__
#define __GAME_FX_H__

/*
===============================================================================

[EN] File overview (Fx.h): declares idEntityFx, the map entity that plays a
     scripted special effect (declared in .fx files as idDeclFX). An effect is a
     list of single actions (FX_LIGHT, FX_SOUND, FX_MODEL, FX_SHAKE, FX_DECAL,
     FX_PARTICLE, FX_LAUNCH, FX_ATTACH*, ...); idEntityFx stores one runtime
     idFXLocalAction per action and advances them in Run() each frame while
     thinking, handling per-action delay, lifetime, fade in/out, restarts and
     one-shot flags. idTeleporter is a tiny subclass whose FX action teleports
     the activating entity. Terms: FX declaration (.fx) = resource parsed by
     declManager; renderEntity_t/renderLight_t = descriptions sent to renderer;
     entityDef = named entity template in .def files; spawnargs = map entity
     key/value settings; snapshot = network state packet; g_skipFX = console
     variable (cvar) disabling effects; joint = named attachment point in a model.

[RU] Обзор файла (Fx.h): объявляет idEntityFx — сущность карты, проигрывающую
     заданный специальный эффект (описан в .fx-файлах как idDeclFX). Эффект — это
     список отдельных действий (FX_LIGHT, FX_SOUND, FX_MODEL, FX_SHAKE, FX_DECAL,
     FX_PARTICLE, FX_LAUNCH, FX_ATTACH* и т.д.); idEntityFx хранит по одному
     рабочему idFXLocalAction на действие и продвигает их в Run() каждый кадр, пока
     активен TH_THINK, обрабатывая задержку, время жизни, плавное появление/
     исчезновение, перезапуск и флаги однократного срабатывания. idTeleporter —
     маленький наследник, чьё FX-действие телепортирует активировавшую сущность.
     Термины: объявление FX (.fx) — ресурс, разбираемый declManager; renderEntity_t/
     renderLight_t — описания для рендерера; entityDef — именованный шаблон
     сущности в .def-файлах; spawnargs — пары «ключ-значение» сущности на карте;
     снапшот — пакет сетевого состояния; g_skipFX — консольная переменная (cvar), отключающая эффекты;
     joint — именованная точка крепления в модели.

===============================================================================
*/
// [EN] (translation of the existing comment) Original note: "Special effects."
// [RU] (перевод существующего комментария) Исходная заметка: «Специальные эффекты».
/*
===============================================================================

  Special effects.

===============================================================================
*/

/*
====================
[EN] idFXLocalAction: runtime state of ONE action of an idEntityFx effect (one
     entry per fxEffect->events item, kept in the same order). Holds the renderer
     handles and render descriptions for light/model actions, per-action delay and
     start time, and one-shot flags so each sound/shake/decal/launch fires once.
     Reset in Setup()/Start()/Restore() and cleaned up by CleanUpSingleAction().
[RU] idFXLocalAction: рабочее состояние ОДНОГО действия эффекта idEntityFx (по
     элементу на запись fxEffect->events в том же порядке). Хранит дескрипторы
     рендерера и описания для действий света/модели, задержку и время старта
     действия и флаги однократного срабатывания, чтобы звук/тряска/декаль/запуск
     срабатывали один раз. Сбрасывается в Setup()/Start()/Restore(), очищается в
     CleanUpSingleAction().
====================
*/
typedef struct {
// [EN] renderLight: renderLight_t description built for a light action (FX_LIGHT) and passed to gameRenderWorld->AddLightDef(); for FX_ATTACHLIGHT the sibling action's light is reused. Original inline note: "light presented to the renderer".
// [RU] renderLight: описание renderLight_t, собираемое для действия-света (FX_LIGHT) и передаваемое в gameRenderWorld->AddLightDef(); для FX_ATTACHLIGHT используется свет родственного действия. Исходная пометка: «свет, передаваемый рендереру».
	renderLight_t			renderLight;			// light presented to the renderer
// [EN] lightDefHandle: renderer handle returned by AddLightDef for this action's light, or -1 when no light was added. Freed in CleanUpSingleAction() for standalone non-attached light actions. Original inline note: "handle to renderer light def".
// [RU] lightDefHandle: дескриптор рендерера от AddLightDef для света этого действия или -1, если свет не добавлялся. Освобождается в CleanUpSingleAction() для самостоятельных действий света (не FX_ATTACHLIGHT). Исходная пометка: «дескриптор описания света рендерера».
	qhandle_t				lightDefHandle;			// handle to renderer light def
// [EN] renderEntity: renderEntity_t description built for a model/particle/attached-entity action (FX_MODEL, FX_PARTICLE, FX_ATTACHENTITY) and passed to gameRenderWorld->AddEntityDef(); holds the model, origin/axis offset, shaderParms and bounds. Original inline note: "used to present a model to the renderer".
// [RU] renderEntity: описание renderEntity_t для действия модели/частиц/прикрепления сущности (FX_MODEL, FX_PARTICLE, FX_ATTACHENTITY), передаётся в gameRenderWorld->AddEntityDef(); хранит модель, смещение origin/axis, shaderParms и габариты. Исходная пометка: «используется для показа модели рендереру».
	renderEntity_t			renderEntity;			// used to present a model to the renderer
// [EN] modelDefHandle: renderer handle returned by AddEntityDef for renderEntity, or -1 when no model was added. Freed in CleanUpSingleAction() for standalone non-attached model actions. Original inline note: "handle to static renderer model".
// [RU] modelDefHandle: дескриптор рендерера от AddEntityDef для renderEntity или -1, если модель не добавлялась. Освобождается в CleanUpSingleAction() для самостоятельных действий модели (не FX_ATTACHENTITY). Исходная пометка: «дескриптор статической модели рендерера».
	int						modelDefHandle;			// handle to static renderer model
// [EN] delay: per-action start delay in SECONDS. Chosen in Setup() as fxaction.delay or as a random value between fxaction.random1 and fxaction.random2; on restart Run() picks a new delay. While time < start + delay*1000 the action does not run.
// [RU] delay: задержка старта действия в СЕКУНДАХ. Выбирается в Setup() как fxaction.delay или случайное значение между fxaction.random1 и fxaction.random2; при перезапуске Run() выбирает новую задержку. Пока time < start + delay*1000, действие не выполняется.
	float					delay;
// [EN] particleSystem: per-action particle-system identifier; -1 means none. Original-code note: in Fx.cpp it is only initialized/reset to -1 (Setup, Start, Restore, ReadFromSnapshot); snapshots explicitly reset it so the FX can regenerate the particleSystem, but no other code in Fx.cpp reads it.
// [RU] particleSystem: идентификатор системы частиц для действия; -1 — нет. Замечание об оригинале: в Fx.cpp он только инициализируется/сбрасывается в -1 (Setup, Start, Restore, ReadFromSnapshot); в снапшотах явно сбрасывается, чтобы FX мог пересоздать систему частиц, но больше нигде в Fx.cpp не читается.
	int						particleSystem;
// [EN] start: action start time in gameLocal.time milliseconds (-1 = action finished/inactive). Start() sets it to the effect start time; Run() sets it to -1 when the action's duration elapses (and to the current time on restart).
// [RU] start: время старта действия в миллисекундах gameLocal.time (-1 = действие завершено/неактивно). Start() ставит время старта эффекта; Run() сбрасывает в -1 по истечении длительности действия (и ставит текущее время при перезапуске).
	int						start;
// [EN] soundStarted: one-shot flag for FX_SOUND actions; false until the sound shader has been started once, then true so Run() does not restart it every frame. Reset to false by Setup()/Start().
// [RU] soundStarted: флаг однократного срабатывания для FX_SOUND; false, пока звуковой шейдер не запущен один раз, затем true, чтобы Run() не перезапускал его каждый кадр. Сбрасывается в false в Setup()/Start().
	bool					soundStarted;
// [EN] shakeStarted: one-shot flag for FX_SHAKE actions; set true after the shake/kick has been applied to nearby players (and optional RadiusPush done) so it happens once. Reset to false by Setup()/Start().
// [RU] shakeStarted: флаг однократного срабатывания для FX_SHAKE; ставится в true после применения тряски/толчка к игрокам рядом (и необязательного RadiusPush), чтобы это произошло один раз. Сбрасывается в false в Setup()/Start().
	bool					shakeStarted;
// [EN] decalDropped: one-shot flag for FX_DECAL actions; set true after gameLocal.ProjectDecal() projects the decal so it is done once. Reset to false by Setup()/Start().
// [RU] decalDropped: флаг однократного срабатывания для FX_DECAL; ставится в true после проецирования декали через gameLocal.ProjectDecal(), чтобы это произошло один раз. Сбрасывается в false в Setup()/Start().
	bool					decalDropped;
// [EN] launched: one-shot flag for FX_LAUNCH actions; set true after the projectile entityDef has been spawned and launched (on clients it is set immediately without spawning, since clients never spawn entities outside snapshot reads). Reset to false by Setup()/Start().
// [RU] launched: флаг однократного срабатывания для FX_LAUNCH; ставится в true после спавна и запуска снаряда из entityDef (на клиентах ставится сразу без спавна, так как клиенты не создают сущности вне чтения снапшотов). Сбрасывается в false в Setup()/Start().
	bool					launched;
} idFXLocalAction;

/*
====================
[EN] idEntityFx: map entity that plays a scripted multi-action special effect
     described by an idDeclFX declaration (.fx file, selected by spawnarg "fx").
     Lifecycle: spawned by the map or by idEntityFx::StartFx(); Setup() parses the
     declaration into actions[], Start(time) begins playback, Think()/Run(time)
     spawns lights/models/sounds/shakes/decals/projectiles over time, and Stop()/
     CleanUp() frees renderer resources. Can be triggered (EV_Activate) with a
     rate limit (nextTriggerTime) and optional delay before subclass FX_Action
     handlers run; state is saved/restored and replicated via snapshots.
[RU] idEntityFx: сущность карты, проигрывающая заданный многошаговый спецэффект
     из объявления idDeclFX (.fx-файл, выбирается spawnarg "fx"). Жизненный цикл:
     создаётся картой или через idEntityFx::StartFx(); Setup() разбирает объявление
     в actions[], Start(time) запускает воспроизведение, Think()/Run(time) по мере
     времени создаёт свет, модели, звуки, тряску, декали, снаряды, а Stop()/
     CleanUp() освобождают ресурсы рендерера. Может запускаться по триггеру
     (EV_Activate) с ограничением частоты (nextTriggerTime) и необязательной
     задержкой перед вызовом обработчика FX_Action у наследников; состояние
     сохраняется/загружается и репликуется через снапшоты.
====================
*/
class idEntityFx : public idEntity {
public:
// [EN] CLASS_PROTOTYPE(idEntityFx): registers idEntityFx in Doom 3's runtime class system so it can be spawned by name/scripts. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idEntityFx): регистрирует idEntityFx в системе классов Doom 3, чтобы его можно было спавнить по имени/из скриптов. Макрос не изменён.
	CLASS_PROTOTYPE( idEntityFx );

/*
====================
[EN] idEntityFx: constructor (Fx.cpp). Sets fxEffect = NULL, started = -1 (inactive), nextTriggerTime = -1 and marks fl.networkSync = true so the effect is replicated to clients.
[RU] idEntityFx: конструктор (Fx.cpp). Задаёт fxEffect = NULL, started = -1 (неактивен), nextTriggerTime = -1 и включает fl.networkSync = true, чтобы эффект репликовался клиентам.
====================
*/
							idEntityFx();
/*
====================
[EN] ~idEntityFx: virtual destructor. Calls CleanUp() to free renderer lights/entities created by actions and clears fxEffect (the declaration itself is owned by declManager and is not deleted).
[RU] ~idEntityFx: виртуальный деструктор. Вызывает CleanUp() для освобождения созданных светов/сущностей рендерера и очищает fxEffect (само объявление принадлежит declManager и не удаляется).
====================
*/
	virtual					~idEntityFx();

/*
====================
[EN] Spawn: map spawn entry point. Returns immediately if g_skipFX is enabled. Resets nextTriggerTime = 0 and fxEffect = NULL; if spawnarg "fx" has a name stores it in systemName. Unless spawnarg "triggered" is true, calls Setup(fx) right away and, if any of "test", "start" or "restart" spawnargs are set, posts EV_Activate to itself at time 0 so playback starts.
[RU] Spawn: точка входа при спавне на карте. Сразу выходит, если включён g_skipFX. Сбрасывает nextTriggerTime = 0 и fxEffect = NULL; при наличии spawnarg "fx" сохраняет имя в systemName. Если spawnarg "triggered" не истинен, сразу вызывает Setup(fx) и при заданных spawnargs "test"/"start"/"restart" откладывает EV_Activate самому себе на время 0 для запуска воспроизведения.
====================
*/
	void					Spawn( void );

/*
====================
[EN] Save: serializes the effect state: started, nextTriggerTime, fxEffect declaration reference and systemName; then for every entry of actions[] writes whether a renderLight exists (and the renderLight itself), whether a renderEntity exists (and the renderEntity), plus delay, start, soundStarted, shakeStarted, decalDropped and launched.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: сериализует состояние эффекта: started, nextTriggerTime, ссылку на объявление fxEffect и systemName; затем для каждого элемента actions[] пишет, есть ли renderLight (и сам renderLight), есть ли renderEntity (и сам renderEntity), а также delay, start, soundStarted, shakeStarted, decalDropped и launched.
====================
*/
	void					Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads the state written by Save(). Re-adds saved light/model definitions to the renderer (AddLightDef/AddEntityDef) and resets particleSystem = -1 for each action so the FX can regenerate it; the actions list is resized to the saved count.
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает состояние, записанное Save(). Заново добавляет сохранённые описания света/модели в рендерер (AddLightDef/AddEntityDef) и сбрасывает particleSystem = -1 для каждого действия, чтобы FX мог пересоздать систему частиц; список actions приводится к сохранённому числу.
====================
*/
	void					Restore( idRestoreGame *savefile );

/*
====================
[EN] Think: per-frame update while thinking. When TH_THINK is active and g_skipFX is off, calls Run(gameLocal.time) to advance all actions; always runs physics and Present().
[RU] Think: обновление каждый кадр, пока сущность активна. При включённом TH_THINK и выключенном g_skipFX вызывает Run(gameLocal.time) для продвижения действий; всегда выполняет физику и Present().
====================
*/
	virtual void			Think();
/*
====================
[EN] Setup: prepares the effect from an FX declaration name. Returns immediately if already started (started >= 0), or on a client when fx is empty (waits for snapshot). Stores systemName, sets started = 0, looks up the DECL_FX declaration by name and resizes actions[] to the number of events; for each action picks delay (random between random1/random2 if set, else delay), and initializes start, both renderer handles, particleSystem to -1 and all one-shot flags to false.
     @param fx [EN] name of the FX declaration to load (e.g. "fx/teleporter"); empty string allowed on clients to defer until snapshot.
     @param fx [RU] имя загружаемого объявления FX (например, "fx/teleporter"); пустая строка допустима на клиентах для отложенного запуска до снапшота.
[RU] Setup: готовит эффект по имени объявления FX. Сразу выходит, если запуск уже начат (started >= 0), или на клиенте при пустом fx (ждёт снапшот). Сохраняет systemName, ставит started = 0, ищет объявление DECL_FX по имени и задаёт размер actions[] по числу событий; для каждого действия выбирает delay (случайно между random1/random2, если они заданы, иначе delay), инициализирует start, оба дескриптора рендерера, particleSystem = -1 и все флаги однократного срабатывания в false.
====================
*/
	void					Setup( const char *fx );
/*
====================
[EN] Run: advances all actions for the given game time. For each active action (start != -1): skips while its delay*1000 ms has not elapsed; computes actualStart = start + delay*1000 and fraction pct = (time - actualStart)/(1000*duration); when pct >= 1 marks the action finished (start = -1) and, if fxaction.restart is set, chooses a new delay and restarts it at time; otherwise triggers any action named in fxaction.fire (sets that action's delay to 0), picks the target runtime action (own laction or its sibling action), and performs the action type: light (FX_LIGHT creates renderLight and AddLightDef; FX_ATTACHLIGHT reuses sibling), sound (starts shader once), decal (ProjectDecal once), shake (DamageImpulse to nearby players in shakeDistance and optional RadiusPush), model/particle/attach (creates renderEntity via AddEntityDef and tracks origin if trackOrigin), launch (spawns projectile entityDef and Launch on server), always applying ApplyFade() for light/model actions.
     @param time [EN] current game time in milliseconds (usually gameLocal.time).
     @param time [RU] текущее игровое время в миллисекундах (обычно gameLocal.time).
[RU] Run: продвигает все действия на переданное игровое время. Для каждого активного действия (start != -1): пропускает, пока не прошла задержка delay*1000 мс; вычисляет actualStart = start + delay*1000 и долю pct = (time - actualStart)/(1000*duration); при pct >= 1 помечает действие завершённым (start = -1) и, если задан fxaction.restart, выбирает новую задержку и перезапускает его в момент time; иначе запускает действия, указанные в fxaction.fire (ставит их delay в 0), выбирает целевое рабочее действие (своё laction или sibling) и выполняет тип действия: свет (FX_LIGHT создаёт renderLight и AddLightDef; FX_ATTACHLIGHT использует свет соседа), звук (запускает шейдер один раз), декаль (ProjectDecal один раз), тряска (DamageImpulse игрокам в радиусе shakeDistance и необязательный RadiusPush), модель/частицы/прикрепление (создаёт renderEntity через AddEntityDef и следит за origin при trackOrigin), запуск (спавн снаряда из entityDef и Launch на сервере), с ApplyFade() для действий света/модели.
====================
*/
	void					Run( int time );
/*
====================
[EN] Start: begins playback at the given time. Requires fxEffect (returns otherwise); sets started = time and for every action sets start = time and resets soundStarted, shakeStarted, particleSystem (-1), decalDropped and launched (delay is kept from Setup/previous run).
     @param time [EN] game time in milliseconds at which the effect starts.
     @param time [RU] игровое время в миллисекундах, с которого начинается эффект.
[RU] Start: начинает воспроизведение в заданное время. Требует fxEffect (иначе выходит); ставит started = time, а для каждого действия — start = time и сбрасывает soundStarted, shakeStarted, particleSystem (-1), decalDropped и launched (задержка delay сохраняется из Setup/прошлого запуска).
====================
*/
	void					Start( int time );
/*
====================
[EN] Stop: stops playback and frees renderer resources: calls CleanUp() (frees light/model defs via CleanUpSingleAction) and sets started = -1 and each action's start = -1 via cleanup.
[RU] Stop: останавливает воспроизведение и освобождает ресурсы рендерера: вызывает CleanUp() (освобождает описания света/модели через CleanUpSingleAction) и ставит started = -1, а также start = -1 у действий через очистку.
====================
*/
	void					Stop( void );
/*
====================
[EN] Duration: computes the effect's total length in milliseconds as the maximum over all events of (delay + duration) * 1000. Returns 0 if there is no fxEffect. Used to post EV_Fx_KillFx after the effect finishes. (Return type is const int in the original.)
     @return [EN] effect duration in milliseconds (0 when no declaration is loaded).
     @return [RU] длительность эффекта в миллисекундах (0, если объявление не загружено).
[RU] Duration: вычисляет полную длительность эффекта в миллисекундах как максимум по всем событиям (delay + duration) * 1000. Возвращает 0, если fxEffect нет. Используется для отложенной отправки EV_Fx_KillFx после окончания эффекта. (Тип возврата в оригинале — const int.)
====================
*/
	const int				Duration( void );
/*
====================
[EN] EffectName: returns the name of the loaded FX declaration (fxEffect->GetName()), or NULL when no effect is loaded.
     @return [EN] declaration name string (owned by the declaration, do not free), or NULL.
     @return [RU] строка имени объявления (принадлежит объявлению, не освобождать) или NULL.
[RU] EffectName: возвращает имя загруженного объявления FX (fxEffect->GetName()) или NULL, если эффект не загружен.
====================
*/
	const char *			EffectName( void );
/*
====================
[EN] Joint: returns the joint name stored in the FX declaration (fxEffect->joint, e.g. a weapon muzzle bone) to which the effect attaches, or NULL when no effect is loaded. StartFx() binds the spawned entity to that joint when non-empty.
     @return [EN] joint name string owned by the declaration, or NULL.
     @return [RU] строка имени сустава, принадлежащая объявлению, или NULL.
[RU] Joint: возвращает имя сустава из объявления FX (fxEffect->joint, например кость дула оружия), к которому крепится эффект, или NULL, если эффект не загружен. StartFx() привязывает созданную сущность к этому суставу, если строка непустая.
====================
*/
	const char *			Joint( void );
/*
====================
[EN] Done: returns true when playback has started (started > 0) and gameLocal.time is past started + Duration(), i.e. the effect has outlived its longest action. (Return type is const bool in the original.)
     @return [EN] true if the effect started and its full duration has elapsed; false otherwise.
     @return [RU] true, если эффект запущен и его полная длительность истекла; иначе false.
[RU] Done: возвращает true, когда воспроизведение начато (started > 0) и gameLocal.time превышает started + Duration(), то есть эффект пережил своё самое длинное действие. (Тип возврата в оригинале — const bool.)
====================
*/
	const bool				Done();

/*
====================
[EN] WriteToSnapshot: writes network state: physics pose/binding, the DECL_FX declaration index (server-remapped, -1 when no effect) and the started time in milliseconds.
     @param msg [EN] outgoing bit-message delta to write state into.
     @param msg [RU] исходящая дельта-битовая посылка для записи состояния.
[RU] WriteToSnapshot: записывает сетевое состояние: физическое положение/привязку, индекс объявления DECL_FX (переназначенный сервером, -1 при отсутствии эффекта) и время started в миллисекундах.
====================
*/
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
/*
====================
[EN] ReadFromSnapshot: reads snapshot state written by WriteToSnapshot and, if the effect is not loaded locally yet (fxEffect == NULL and started < 0) with start_time > 0, starts it late. Checks spawnarg "effect_lapse" (default 1000 ms): if the snapshot is older than that it skips the effect (started = 0); otherwise resolves the declaration by remapped index (error if missing), sets fxEffect, calls Setup(name) and Start(start_time).
     @param msg [EN] incoming bit-message delta to read state from.
     @param msg [RU] входящая дельта-битовая посылка для чтения состояния.
[RU] ReadFromSnapshot: читает состояние снапшота из WriteToSnapshot и, если эффект ещё не загружен локально (fxEffect == NULL и started < 0) при start_time > 0, запускает его с опозданием. Проверяет spawnarg "effect_lapse" (по умолчанию 1000 мс): если снапшот старше, эффект пропускается (started = 0); иначе находит объявление по переназначенному индексу (ошибка при отсутствии), задаёт fxEffect, вызывает Setup(name) и Start(start_time).
====================
*/
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );
/*
====================
[EN] ClientPredictionThink: client-side prediction update; when gameLocal.isNewFrame is true calls Run(gameLocal.time), then always RunPhysics() and Present().
[RU] ClientPredictionThink: обновление клиентского предсказания; при gameLocal.isNewFrame вызывает Run(gameLocal.time), затем всегда RunPhysics() и Present().
====================
*/
	virtual void			ClientPredictionThink( void );

/*
====================
[EN] StartFx: static convenience helper that spawns an idEntityFx playing the given effect name. Returns NULL if g_skipFX is on or fx is NULL/empty. Builds a spawnargs dict with "start"=true and "fx"=fx, spawns idEntityFx via gameLocal.SpawnEntityType(); if the declaration names a joint, binds the new entity to that joint of ent and sets its origin to zero; otherwise sets origin/axis from useOrigin/useAxis or falls back to ent's physics origin/axis. If bind is true and ent is not the world entity, binds the effect to ent (so it follows it). Shows the entity and returns it.
     @param fx [EN] name of the FX declaration to play; NULL/empty returns NULL.
     @param fx [RU] имя объявления FX для воспроизведения; NULL/пустое возвращает NULL.
     @param useOrigin [EN] optional world origin for the effect; NULL uses ent's physics origin (ignored when the effect is joint-bound).
     @param useOrigin [RU] необязательный мировой origin эффекта; NULL — берётся физический origin ent (игнорируется при привязке к суставу).
     @param useAxis [EN] optional world axis for the effect; NULL uses ent's physics axis (ignored when joint-bound).
     @param useAxis [RU] необязательная мировая ось эффекта; NULL — берётся физическая ось ent (игнорируется при привязке к суставу).
     @param ent [EN] entity the effect belongs to; must not be NULL (its physics origin/axis and joints are used).
     @param ent [RU] сущность, которой принадлежит эффект; не должна быть NULL (используются её физические origin/axis и суставы).
     @param bind [EN] if true, bind the effect entity to ent so it follows it (never binds to the world entity).
     @param bind [RU] если true, привязать сущность эффекта к ent, чтобы она следовала за ней (к мировой сущности не привязывается).
     @return [EN] pointer to the spawned idEntityFx, or NULL when effects are skipped or fx is empty.
     @return [RU] указатель на созданный idEntityFx или NULL, если эффекты отключены или fx пуст.
[RU] StartFx: статический вспомогательный метод, создающий idEntityFx с указанным эффектом. Возвращает NULL при включённом g_skipFX или пустом/нулевом fx. Формирует словарь spawnargs с "start"=true и "fx"=fx, создаёт idEntityFx через gameLocal.SpawnEntityType(); если в объявлении есть joint, привязывает новую сущность к этому суставу ent и обнуляет её origin; иначе задаёт origin/axis из useOrigin/useAxis или берёт физические origin/axis сущности ent. Если bind истинен и ent не является мировой сущностью (gameLocal.world), привязывает эффект к ent, чтобы он следовал за ней. Показывает сущность и возвращает указатель.
====================
*/
	static idEntityFx *		StartFx( const char *fx, const idVec3 *useOrigin, const idMat3 *useAxis, idEntity *ent, bool bind );

protected:
/*
====================
[EN] Event_Trigger: handler for EV_Activate (triggered by map/scripts). Ignores when g_skipFX is on or gameLocal.time < nextTriggerTime (rate limiter). If spawnarg "fx" is non-empty: Setup(fx), Start(gameLocal.time), posts EV_Fx_KillFx after Duration() ms and activates TH_THINK. Then reads "fxActionDelay" seconds; sets nextTriggerTime = now + SEC2MS(fxActionDelay) when non-zero, otherwise now + 1 ms (prevents multiple triggers in one frame); finally posts EV_Fx_Action after fxActionDelay seconds with activator as argument (subclasses such as idTeleporter handle that event).
     @param activator [EN] entity that activated this effect; forwarded as event argument to EV_Fx_Action handlers.
     @param activator [RU] сущность, активировавшая эффект; передаётся аргументом в обработчики EV_Fx_Action.
[RU] Event_Trigger: обработчик EV_Activate (от триггеров/скриптов). Ничего не делает при g_skipFX или gameLocal.time < nextTriggerTime (ограничитель частоты). Если spawnarg "fx" непустой: Setup(fx), Start(gameLocal.time), откладывает EV_Fx_KillFx через Duration() мс и включает TH_THINK. Затем читает "fxActionDelay" в секундах; ставит nextTriggerTime = now + SEC2MS(fxActionDelay) при ненулевом значении, иначе now + 1 мс (защита от нескольких триггеров в одном кадре); в конце откладывает EV_Fx_Action через fxActionDelay секунд с аргументом activator (его обрабатывают наследники вроде idTeleporter).
====================
*/
	void					Event_Trigger( idEntity *activator );
/*
====================
[EN] Event_ClearFx: handler for EV_Fx_KillFx. Does nothing when g_skipFX is on; otherwise calls Stop() and CleanUp(), deactivates TH_THINK. If spawnarg "test" is set, posts EV_Activate to itself at time 0; otherwise, if spawnarg "restart" is non-zero or "triggered" is false, reads restart seconds: 0 posts EV_Remove after 0.1 s, non-zero multiplies it by a random float and posts EV_Activate after that delay.
[RU] Event_ClearFx: обработчик EV_Fx_KillFx. Ничего не делает при g_skipFX; иначе вызывает Stop() и CleanUp() и выключает TH_THINK. При spawnarg "test" откладывает EV_Activate самому себе на время 0; иначе, если spawnarg "restart" ненулевой или "triggered" ложен, читает restart в секундах: 0 — откладывает EV_Remove через 0.1 с, ненулевое — умножает на случайное число и откладывает EV_Activate через эту задержку.
====================
*/
	void					Event_ClearFx( void );

/*
====================
[EN] CleanUp: frees the renderer resources of every action of the loaded effect. Does nothing if fxEffect is NULL; otherwise loops over fxEffect->events and calls CleanUpSingleAction() for the matching actions[i].
[RU] CleanUp: освобождает ресурсы рендерера у каждого действия загруженного эффекта. Ничего не делает при fxEffect == NULL; иначе перебирает fxEffect->events и вызывает CleanUpSingleAction() для соответствующего actions[i].
====================
*/
	void					CleanUp( void );
/*
====================
[EN] CleanUpSingleAction: frees the renderer light and/or model created for one action: if lightDefHandle != -1 and the action is not a sibling follower (sibling == -1) and its type is not FX_ATTACHLIGHT, frees the light def via gameRenderWorld->FreeLightDef and resets the handle to -1; the same for modelDefHandle with FreeEntityDef and FX_ATTACHENTITY. Always sets laction.start = -1.
     @param fxaction [EN] static action description from the FX declaration (provides sibling and type).
     @param fxaction [RU] статическое описание действия из объявления FX (даёт sibling и type).
     @param laction [EN] runtime action state whose renderer handles are freed and start cleared.
     @param laction [RU] рабочее состояние действия, чьи дескрипторы рендерера освобождаются, а start сбрасывается.
[RU] CleanUpSingleAction: освобождает свет и/или модель рендерера, созданные для одного действия: если lightDefHandle != -1, действие не является ведомым (sibling == -1) и его тип не FX_ATTACHLIGHT, освобождает свет через gameRenderWorld->FreeLightDef и сбрасывает дескриптор в -1; аналогично для modelDefHandle с FreeEntityDef и FX_ATTACHENTITY. Всегда ставит laction.start = -1.
====================
*/
	void					CleanUpSingleAction( const idFXSingleAction& fxaction, idFXLocalAction& laction );
/*
====================
[EN] ApplyFade: animates fade-in or fade-out for a light/model action. If fxaction has fadeInTime or fadeOutTime, computes fadePct = (time - actualStart) / (1000 * (fadeInTime if non-zero else fadeOutTime)) clamped to 1.0, then updates renderEntity shaderParms RED/GREEN/BLUE (and UpdateEntityDef) when a model exists, and renderLight shaderParms RGB scaled by fxaction.lightColor (and UpdateLightDef) when a light exists; fade-in goes 0->1, fade-out goes 1->0.
     @param fxaction [EN] static action description supplying fade times and light color.
     @param fxaction [RU] статическое описание действия с временами затухания и цветом света.
     @param laction [EN] runtime action state holding renderEntity/renderLight descriptions.
     @param laction [RU] рабочее состояние действия с описаниями renderEntity/renderLight.
     @param time [EN] current game time in milliseconds.
     @param time [RU] текущее игровое время в миллисекундах.
     @param actualStart [EN] action start time in milliseconds including its delay.
     @param actualStart [RU] время старта действия в миллисекундах с учётом задержки.
[RU] ApplyFade: выполняет плавное появление/исчезновение для действия света/модели. Если у fxaction задан fadeInTime или fadeOutTime, вычисляет fadePct = (time - actualStart) / (1000 * (fadeInTime если не ноль, иначе fadeOutTime)) с ограничением 1.0, затем обновляет shaderParms RED/GREEN/BLUE у renderEntity (и UpdateEntityDef) при наличии модели и RGB у renderLight с умножением на fxaction.lightColor (и UpdateLightDef) при наличии света; появление идёт 0->1, исчезновение 1->0.
====================
*/
	void					ApplyFade( const idFXSingleAction& fxaction, idFXLocalAction& laction, const int time, const int actualStart );

// [EN] started: effect playback state in gameLocal.time milliseconds: -1 = inactive/stopped, 0 = Setup() completed but Start() not called yet (and also value used to skip late snapshot effects), >0 = time when playback started. Used by Setup/Done/snapshots and saved/restored/sent in snapshots.
// [RU] started: состояние воспроизведения эффекта во времени gameLocal.time (мс): -1 — неактивен/остановлен, 0 — Setup() выполнен, но Start() ещё не вызван (также значение для пропуска опоздавших эффектов из снапшота), >0 — время начала воспроизведения. Используется в Setup/Done/снапшотах, сохраняется/загружается и передаётся в снапшотах.
	int						started;
// [EN] nextTriggerTime: gameLocal.time in milliseconds before which Event_Trigger ignores new activations (rate limit). Reset to 0 in Spawn(); after a trigger set to now + fxActionDelay*1000 or now + 1 ms. Saved/restored.
// [RU] nextTriggerTime: gameLocal.time в миллисекундах, до которого Event_Trigger игнорирует новые активации (ограничитель частоты). Сбрасывается в 0 в Spawn(); после срабатывания ставится now + fxActionDelay*1000 или now + 1 мс. Сохраняется/загружается.
	int						nextTriggerTime;
// [EN] fxEffect: pointer to the FX declaration (idDeclFX from declManager, not owned here) loaded by Setup(); NULL until loaded or after the destructor. Provides events (actions), joint name and duration. Original inline note: "GetFX() should be called before using fxEffect as a pointer" (kept as-is; no GetFX() is declared in this class). Saved/restored as a declaration reference and sent by index in snapshots.
// [RU] fxEffect: указатель на объявление FX (idDeclFX из declManager, здесь не принадлежит), загружается в Setup(); NULL до загрузки и после деструктора. Даёт события (actions), имя сустава и длительность. Исходная пометка: «Перед использованием fxEffect как указателя следует вызвать GetFX()» (сохранено как есть; метод GetFX() в этом классе не объявлен). Сохраняется/загружается как ссылка на объявление и передаётся индексом в снапшотах.
	const idDeclFX *		fxEffect;				// GetFX() should be called before using fxEffect as a pointer
// [EN] actions: list of per-action runtime states idFXLocalAction, sized and ordered to match fxEffect->events (one entry per FX action). Holds renderer handles, delays, start times and one-shot flags. Saved/restored (with lights/models when present).
// [RU] actions: список рабочих состояний idFXLocalAction, размер и порядок совпадают с fxEffect->events (по элементу на действие FX). Хранит дескрипторы рендерера, задержки, время старта и флаги однократного срабатывания. Сохраняется/загружается (вместе со светом/моделью при наличии).
	idList<idFXLocalAction>	actions;
// [EN] systemName: name of the FX declaration/system passed to Setup()/Spawn()/StartFx() (the "fx" spawnarg value, e.g. "fx/teleporter"); saved/restored and sent to clients so the effect can be identified.
// [RU] systemName: имя объявления/системы FX, переданное в Setup()/Spawn()/StartFx() (значение spawnarg "fx", например "fx/teleporter"); сохраняется/загружается и передаётся клиентам для идентификации эффекта.
	idStr					systemName;
};

/*
====================
[EN] idTeleporter: specialized idEntityFx. Its FX action event (EV_Fx_Action ->
     Event_DoAction) is overridden to teleport the activating entity to this
     entity's origin at a yaw taken from spawnarg "angle" (see Fx.cpp). Used for
     teleport pads/effects that combine a visual FX declaration with a teleport.
[RU] idTeleporter: специализированный idEntityFx. Его событие FX-действия (EV_Fx_Action ->
     Event_DoAction) переопределено: переносит активировавшую сущность в origin этой
     сущности с поворотом по yaw из spawnarg "angle" (см. Fx.cpp). Используется для
     телепортов, совмещающих визуальный FX с переносом сущности.
====================
*/
class idTeleporter : public idEntityFx {
public:
// [EN] CLASS_PROTOTYPE(idTeleporter): registers the teleporter class in Doom 3's runtime class system. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idTeleporter): регистрирует класс телепорта в системе классов Doom 3. Макрос не изменён.
	CLASS_PROTOTYPE( idTeleporter );

private:
// [EN] (translation of the existing comment) Original inline note: "teleporters to this location" (what this event does: sends the activator to this entity).
// [RU] (перевод существующего комментария) Исходная пометка: «телепортирует в это место» (событие отправляет активатор к этой сущности).
	// teleporters to this location
/*
====================
[EN] Event_DoAction: handles EV_Fx_Action for a teleporter (posted by idEntityFx::Event_Trigger after fxActionDelay). Teleports the activator to this entity's physics origin with yaw = spawnarg "angle" (degrees) and no velocity change: activator->Teleport(GetPhysics()->GetOrigin(), idAngles(0, angle, 0), NULL). Original-code quirk: the local float `angle` read before the Teleport call is never used; the spawnarg is read a second time inside the idAngles constructor.
     @param activator [EN] entity that triggered the teleport; must not be NULL in practice (dereferenced immediately).
     @param activator [RU] сущность, запустившая телепорт; на практике не должна быть NULL (сразу разыменовывается).
[RU] Event_DoAction: обрабатывает EV_Fx_Action для телепорта (отправляется из idEntityFx::Event_Trigger через fxActionDelay). Телепортирует активатор в физический origin этой сущности с yaw = spawnarg "angle" (градусы) без изменения скорости: activator->Teleport(GetPhysics()->GetOrigin(), idAngles(0, angle, 0), NULL). Особенность оригинала: локальная float-переменная `angle`, прочитанная до вызова Teleport, не используется; spawnarg читается второй раз в конструкторе idAngles.
====================
*/
	void					Event_DoAction( idEntity *activator );
};

#endif /* !__GAME_FX_H__ */
