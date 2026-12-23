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
[EN] File overview (Anim_Testmodel.h): developer-only test model entity.
     Spawned by the testmodel/testanim console commands to preview models,
     animations, skins, shader particles and animation blending right in
     front of the player. It does not take part in normal gameplay unless a
     developer explicitly spawns it; its methods affect only that preview.
[RU] Обзор файла (Anim_Testmodel.h): отладочная сущность тестовой модели.
     Создаётся консольными командами testmodel/testanim, чтобы смотреть модели,
     анимации, скины, шейдерные частицы и смешивание анимаций прямо перед
     игроком. В обычном геймплее не участвует, если разработчик сам её не
     создал; методы влияют только на этот предпросмотр.
=============================================================================
*/
#ifndef __ANIM_TESTMODEL_H__
#define __ANIM_TESTMODEL_H__

/*
====================
idTestModel
[EN] Preview entity controlled by console commands: animates a model, attaches
     an optional head to a body joint, copies joints and rotates the model so a
     developer can inspect animations in-game. No effect on normal gameplay.
[RU] Сущность предпросмотра, управляемая консольными командами: анимирует модель,
     при необходимости прикрепляет голову к суставу тела, копирует суставы и
     вращает модель, чтобы разработчик проверял анимации прямо в игре. На обычный
     геймплей не влияет.
====================
*/
/*
==============================================================================================

	idTestModel

==============================================================================================
*/

class idTestModel : public idAnimatedEntity {
public:
	// [EN] Registers idTestModel in the Doom 3 class/reflection system so console commands can spawn it. / [RU] Регистрирует idTestModel в системе классов/рефлексии Doom 3, чтобы консольные команды могли её создать.
	CLASS_PROTOTYPE( idTestModel );

	// [EN] Constructor: initializes preview fields (no head/animation, mode 0); only used when spawning a test model. / [RU] Конструктор: обнуляет поля предпросмотра (нет головы/анимации, режим 0); используется только при создании тестовой модели.
							idTestModel();
	// [EN] Destructor: stops sounds, removes the attached head and clears gameLocal.testmodel if it points here; no effect on real gameplay entities. / [RU] Деструктор: останавливает звуки, удаляет прикреплённую голову и очищает gameLocal.testmodel, если он указывает сюда; на обычные игровые сущности не влияет.
							~idTestModel();

	// [EN] Save: empty because test models are not written to savegames; called only for API consistency. / [RU] Save: пустой, потому что тестовые модели не пишутся в сохранения; оставлен для единообразия API.
	// @param savefile [EN] Save game being written (unused) / [RU] Файл сохранения (не используется)
	void					Save( idSaveGame *savefile );
	// [EN] Restore: deletes this test model instead of restoring it, so old preview entities do not reappear after loading a save. / [RU] Restore: удаляет эту тестовую модель вместо восстановления, чтобы старые сущности предпросмотра не появлялись после загрузки.
	// @param savefile [EN] Save game being read (unused) / [RU] Файл сохранения (не используется)
	void					Restore( idRestoreGame *savefile );

	/*
	[EN] Spawn: sets up the preview from spawnArgs: reads model/head settings, creates
	     a simple clip box for the preview physics object, attaches the head entity to
	     a body joint, collects copy-joint pairs and starts the animation tick. Only
	     affects the developer preview model.
	[RU] Spawn: настраивает предпросмотр из spawnArgs: читает параметры модели/головы,
	     создаёт простой клип-бокс для физического объекта предпросмотра, крепит
	     сущность головы к суставу тела, собирает пары копируемых суставов и запускает
	     обновление анимации. Влияет только на отладочную модель предпросмотра.
	*/
	void					Spawn( void );

	/*
	[EN] Returns false: a test model must not create or run a map script object,
	     otherwise it could execute level scripts and disturb the real game.
	[RU] Возвращает false: тестовая модель не должна создавать и запускать объект
	     скрипта карты, иначе она могла бы выполнять скрипты уровня и мешать игре.
	@return [EN] Always false / [RU] Всегда false
	*/
	virtual bool			ShouldConstructScriptObjectAtSpawn( void ) const;

	/*
	[EN] Switches the preview to the next animation of the body (and matching head
	     animation when a head is attached), prints its length and frames. Developer
	     preview only — does not change animations of real monsters or the player.
	[RU] Переключает предпросмотр на следующую анимацию тела (и подходящую анимацию
	     головы, если она прикреплена), печатает длительность и число кадров. Только
	     предпросмотр разработчика — не меняет анимации реальных монстров или игрока.
	@param args [EN] Console command arguments (not used by this method) / [RU] Аргументы консольной команды (методом не используются)
	*/
	void					NextAnim( const idCmdArgs &args );
	/*
	[EN] Switches the preview to the previous animation (wrapping to the last one),
	     prints its info; affects only the test model preview.
	[RU] Переключает предпросмотр на предыдущую анимацию (с переходом к последней)
	     и печатает информацию; влияет только на модель предпросмотра.
	@param args [EN] Console command arguments (not used by this method) / [RU] Аргументы консольной команды (методом не используются)
	*/
	void					PrevAnim( const idCmdArgs &args );
	/*
	[EN] Advances the preview to the next animation frame when g_testModelAnimate is
	     3 or 5 (frame-by-frame inspection mode); prints frame number. Preview only.
	[RU] Переводит предпросмотр на следующий кадр анимации, когда g_testModelAnimate
	     равен 3 или 5 (режим покадрового просмотра); печатает номер кадра. Только
	     предпросмотр.
	@param args [EN] Console command arguments (not used by this method) / [RU] Аргументы консольной команды (методом не используются)
	*/
	void					NextFrame( const idCmdArgs &args );
	/*
	[EN] Steps the preview to the previous animation frame (wrapping to the last
	     frame) in frame-by-frame inspection modes; preview only.
	[RU] Переводит предпросмотр на предыдущий кадр анимации (с переходом к последнему)
	     в режимах покадрового просмотра; только предпросмотр.
	@param args [EN] Console command arguments (not used by this method) / [RU] Аргументы консольной команды (методом не используются)
	*/
	void					PrevFrame( const idCmdArgs &args );
	/*
	[EN] Selects a named animation on the body/head by name, resets playback mode
	     and prints animation length; used by the testanim console command for preview.
	[RU] Выбирает именованную анимацию тела/головы по имени, сбрасывает режим
	     воспроизведения и печатает длительность; используется консольной командой
	     testanim для предпросмотра.
	@param args [EN] Console arguments: args[1] = animation name to play / [RU] Аргументы консоли: args[1] = имя анимации для показа
	*/
	void					TestAnim( const idCmdArgs &args );
	/*
	[EN] Blends two body animations over a given number of frames to preview
	     transitions between animations; developer preview only.
	[RU] Смешивает две анимации тела за заданное число кадров для просмотра переходов
	     между анимациями; только предпросмотр разработчика.
	@param args [EN] args[1], args[2] = animation names; args[3] = blend time in frames / [RU] args[1], args[2] = имена анимаций; args[3] = время смешивания в кадрах
	*/
	void					BlendAnim( const idCmdArgs &args );

	/*
	[EN] Console callback: keeps the current test model in the world and clears
	     gameLocal.testmodel so another test model can be spawned. Dev preview only.
	[RU] Консольный обработчик: оставляет текущую тестовую модель в мире и очищает
	     gameLocal.testmodel, чтобы можно было создать следующую. Только предпросмотр.
	@param args [EN] Console command arguments (not used) / [RU] Аргументы консольной команды (не используются)
	*/
	static void 			KeepTestModel_f( const idCmdArgs &args );
	/*
	[EN] Console command testmodel <name>: spawns an entity/model 100 units in front
	     of the player as a preview and stores it in gameLocal.testmodel (requires
	     cheats allowed). Does not alter the level or real gameplay state.
	[RU] Консольная команда testmodel <name>: создаёт сущность/модель в 100 юнитах
	     перед игроком для предпросмотра и сохраняет её в gameLocal.testmodel
	     (требует разрешённых читов). Не меняет уровень и обычное состояние игры.
	@param args [EN] args[1] = entityDef, modelDef or model filename to preview / [RU] args[1] = entityDef, modelDef или имя файла модели для показа
	*/
	static void 			TestModel_f( const idCmdArgs &args );
	/*
	[EN] Tab-completion helper for testmodel: suggests entityDef names, modelDef
	     names and model files from models/ (development convenience only).
	[RU] Помощник автодополнения testmodel: подсказывает имена entityDef, modelDef
	     и файлы моделей из models/ (только удобство разработки).
	@param args [EN] Current command arguments / [RU] Текущие аргументы команды
	@param callback [EN] Callback that adds each suggestion to console / [RU] Колбэк для добавления подсказки в консоль
	*/
	static void				ArgCompletion_TestModel( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	[EN] Console command testskin [skin]: sets or removes a skin on the active preview
	     model so a developer can check textures; no effect on real game models.
	[RU] Консольная команда testskin [skin]: ставит или снимает скин активной
	     модели предпросмотра, чтобы проверить текстуры; на реальные игровые модели
	     не влияет.
	@param args [EN] args[1] = skin name, or omit to remove the skin / [RU] args[1] = имя скина или не указывать для снятия
	*/
	static void 			TestSkin_f( const idCmdArgs &args );
	/*
	[EN] Console command testShaderParm <parmNum> <value|time>: sets one material
	     shader parameter on the preview model to inspect glow/particle effects.
	[RU] Консольная команда testShaderParm <parmNum> <value|time>: задаёт один
	     шейдерный параметр материала модели предпросмотра для проверки свечения и
	     частиц.
	@param args [EN] args[1] = parameter index (0..MAX_ENTITY_SHADER_PARMS-1); args[2] = float or "time" / [RU] args[1] = индекс параметра (0..MAX_ENTITY_SHADER_PARMS-1); args[2] = число или "time"
	*/
	static void 			TestShaderParm_f( const idCmdArgs &args );
	/*
	[EN] Console command: freezes particle effects on the preview model at the current
	     game time and refreshes its visuals, so a developer can inspect a particle pose.
	[RU] Консольная команда: замораживает частицы модели предпросмотра на текущем
	     игровом времени и обновляет визуальные данные, чтобы рассмотреть позу частиц.
	@param args [EN] Console command arguments (not used) / [RU] Аргументы консольной команды (не используются)
	*/
	static void 			TestParticleStopTime_f( const idCmdArgs &args );
	/*
	[EN] Console command testanim <name>: plays the named animation on the active
	     preview model; no effect on real entities.
	[RU] Консольная команда testanim <name>: проигрывает именованную анимацию на
	     активной модели предпросмотра; на реальные сущности не влияет.
	@param args [EN] Console arguments forwarded to idTestModel::TestAnim / [RU] Аргументы консоли, передаваемые в idTestModel::TestAnim
	*/
	static void 			TestAnim_f( const idCmdArgs &args );
	/*
	[EN] Tab-completion helper for testanim: lists animation names available on the
	     currently active preview model (development convenience only).
	[RU] Помощник автодополнения testanim: перечисляет имена анимаций текущей модели
	     предпросмотра (только удобство разработки).
	@param args [EN] Current command arguments / [RU] Текущие аргументы команды
	@param callback [EN] Callback that adds each animation name / [RU] Колбэк для добавления имени анимации
	*/
	static void				ArgCompletion_TestAnim( const idCmdArgs &args, void(*callback)( const char *s ) );
	/*
	[EN] Console command testblend <anim1> <anim2> <frames>: forwards an animation
	     blend request to the active preview model; developer preview only.
	[RU] Консольная команда testblend <anim1> <anim2> <frames>: передаёт запрос
	     смешивания анимаций активной модели предпросмотра; только предпросмотр.
	@param args [EN] Console arguments forwarded to BlendAnim / [RU] Аргументы консоли, передаваемые в BlendAnim
	*/
	static void 			TestBlend_f( const idCmdArgs &args );
	// [EN] Console command testmodelnextanim: shows the next animation on the active preview model; preview only. / [RU] Консольная команда testmodelnextanim: показывает следующую анимацию активной модели предпросмотра. / @param args [EN] Console arguments / [RU] Аргументы консоли
	static void 			TestModelNextAnim_f( const idCmdArgs &args );
	// [EN] Console command testmodelprevanim: shows the previous animation on the active preview model; preview only. / [RU] Консольная команда testmodelprevanim: показывает предыдущую анимацию активной модели предпросмотра. / @param args [EN] Console arguments / [RU] Аргументы консоли
	static void 			TestModelPrevAnim_f( const idCmdArgs &args );
	// [EN] Console command testmodelnextframe: advances one frame on the active preview model; preview only. / [RU] Консольная команда testmodelnextframe: переводит активную модель предпросмотра на следующий кадр. / @param args [EN] Console arguments / [RU] Аргументы консоли
	static void 			TestModelNextFrame_f( const idCmdArgs &args );
	// [EN] Console command testmodelprevframe: goes back one frame on the active preview model; preview only. / [RU] Консольная команда testmodelprevframe: переводит активную модель предпросмотра на предыдущий кадр. / @param args [EN] Console arguments / [RU] Аргументы консоли
	static void 			TestModelPrevFrame_f( const idCmdArgs &args );

private:
	// [EN] Weak-safe pointer to the optional head entity created from def_head and attached to the body joint; NULL when no head model is configured. / [RU] Безопасный указатель на необязательную сущность головы из def_head, прикреплённую к суставу тела; NULL, если голова не задана.
	idEntityPtr<idEntity>	head;
	// [EN] Animator of the attached head entity; used to sync head animations with body animations during preview; NULL if no head. / [RU] Аниматор прикреплённой сущности головы; синхронизирует анимации головы с телом в предпросмотре; NULL, если головы нет.
	idAnimator				*headAnimator;
	// [EN] Temporary custom animation object reserved for previewing external animation data (currently used in disabled #if 0 export path). / [RU] Временный объект пользовательской анимации для просмотра внешних анимаций (сейчас используется в отключённой ветке #if 0 экспорта).
	idAnim					customAnim;
	// [EN] Parametric physics object that moves/rotates the preview model; separate from normal gameplay physics, affects only how the preview is posed. / [RU] Параметрический физический объект, двигающий/вращающий модель предпросмотра; отделён от обычной физики игры и влияет только на позу предпросмотра.
	idPhysics_Parametric	physicsObj;
	// [EN] Name of the animation currently shown, printed in console messages and used for head animation lookup. / [RU] Имя текущей показываемой анимации; печатается в консоли и используется для поиска анимации головы.
	idStr					animname;
	// [EN] Index of the current body animation in the animator (0 means no animation); changed by NextAnim/PrevAnim/TestAnim. / [RU] Индекс текущей анимации тела в аниматоре (0 — без анимации); меняется в NextAnim/PrevAnim/TestAnim.
	int						anim;
	// [EN] Index of the current head animation in headAnimator; 0 if no head or no matching animation. / [RU] Индекс текущей анимации головы в headAnimator; 0, если головы или подходящей анимации нет.
	int						headAnim;
	// [EN] Preview playback mode read from g_testModelAnimate cvar (-1 after manual reset; 0/1/3/5 select cycle, frame or reset behavior). / [RU] Режим воспроизведения предпросмотра из cvar g_testModelAnimate (-1 после ручного сброса; 0/1/3/5 задают циклическое/покадровое поведение).
	int						mode;
	// [EN] Current frame number within the selected animation for frame-by-frame preview; 1-based. / [RU] Номер текущего кадра выбранной анимации для покадрового просмотра; нумерация с 1.
	int						frame;
	// [EN] gameLocal.time (ms) when the current animation started; used to compute elapsed/remaining animation time. / [RU] gameLocal.time (мс) в момент старта текущей анимации; используется для расчёта прошедшего/оставшегося времени.
	int						starttime;
	// [EN] Duration in ms of the current animation (maximum of body and head lengths); controls when preview restarts or stops. / [RU] Длительность текущей анимации в мс (максимум из длин тела и головы); определяет момент перезапуска/остановки предпросмотра.
	int						animtime;

	// [EN] Pairs of body-to-head joints copied every Think so the attached head follows body motion during preview. / [RU] Пары суставов «тело → голова», копируемые на каждом Think, чтобы прикреплённая голова следовала за движением тела в предпросмотре.
	idList<copyJoints_t>	copyJoints;

	/*
	[EN] Per-tick update of the test model: advances/loops animation according to
	     g_testModelAnimate, updates attached head animation, copies joint transforms,
	     rotates the preview by g_testModelRotate and prints debug info when requested.
	     Affects only the test model entity, not normal game entities.
	[RU] Обновление тестовой модели каждый тик: продвигает/зацикливает анимацию по
	     g_testModelAnimate, обновляет анимацию головы, копирует трансформации суставов,
	     вращает предпросмотр по g_testModelRotate и печатает отладочную информацию.
	     Влияет только на тестовую модель, а не на обычные игровые сущности.
	*/
	virtual void			Think( void );

	/*
	[EN] Animation footstep event: starts snd_footstep on the body channel when an
	     animation frame command fires, giving audible footstep timing for the preview.
	[RU] Событие шага анимации: запускает snd_footstep на канале тела, когда
	     срабатывает команда кадра анимации; так слышно ритм шагов в предпросмотре.
	*/
	void					Event_Footstep( void );
};

// [EN] End of test model header include guard. / [RU] Конец стража включения заголовка тестовой модели.
#endif /* !__ANIM_TESTMODEL_H__*/
