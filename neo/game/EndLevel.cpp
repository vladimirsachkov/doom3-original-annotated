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

[EN] File overview (EndLevel.cpp): implementation of idTarget_EndLevel (declared
     in EndLevel.h). Registers the entity class and its EV_Activate -> Event_Trigger
     binding; Spawn() loads the optional end-level GUI, Event_Trigger() takes over
     when activated (marks gameLocal.endLevel, saves the player's view for legacy
     code, silences all sounds), Draw() renders a full-screen 3D view with the GUI
     on top, PlayerCommand() waits for the attack button to be released and pressed
     again, and ExitCommand() returns the console command ("map <nextMap>") once
     the player may leave. Terms: class declaration/EVENT = runtime class system
     registration and script/event binding; GUI = idUserInterface screen from
     .gui files; spawnargs = map entity key/value settings; EV_Activate = generic
     'use/trigger' event; renderView_t = view description for the renderer.

[RU] Обзор файла (EndLevel.cpp): реализация idTarget_EndLevel (объявлен в
     EndLevel.h). Регистрирует класс сущности и привязку EV_Activate ->
     Event_Trigger; Spawn() загружает необязательный GUI конца уровня,
     Event_Trigger() перехватывает управление при активации (помечает
     gameLocal.endLevel, сохраняет вид игрока для устаревшего кода, глушит звуки),
     Draw() рисует полноэкранный 3D-вид с GUI поверх, PlayerCommand() ждёт
     отпускания и повторного нажатия кнопки атаки, а ExitCommand() возвращает
     консольную команду ("map <nextMap>"), когда игрок может выйти. Термины:
     CLASS_DECLARATION/EVENT — регистрация в системе классов и привязка событий;
     GUI — экран idUserInterface из .gui-файлов; spawnargs — пары «ключ-значение»
     сущности на карте; EV_Activate — общее событие «использовать/запустить»;
     renderView_t — описание вида для рендерера.

===============================================================================
*/
// [EN] (translation of the existing comment) Original note: "game_endlevel.cpp. This entity is targeted to complete a level, and it also handles running the stats and moving the camera." (historical description; this implementation draws a GUI over a 3D view and no longer runs stats itself).
// [RU] (перевод существующего комментария) Исходная заметка: «game_endlevel.cpp. Эта сущность является целью для завершения уровня и также отвечает за показ статистики и движение камеры» (историческое описание; данная реализация рисует GUI поверх 3D-вида и статистику сама уже не считает).
/*

  game_endlevel.cpp

  This entity is targeted to complete a level, and it also handles
  running the stats and moving the camera.

*/


/*
====================
[EN] CLASS_DECLARATION / END_CLASS: registers idTarget_EndLevel as a concrete subclass of idEntity in Doom 3's runtime class system and maps the script event EV_Activate to idTarget_EndLevel::Event_Trigger so triggers/scripts can activate the end of the level.
[RU] CLASS_DECLARATION / END_CLASS: регистрирует idTarget_EndLevel как конкретный наследник idEntity в системе классов Doom 3 и привязывает скриптовое событие EV_Activate к idTarget_EndLevel::Event_Trigger, чтобы триггеры/скрипты могли запускать конец уровня.
====================
*/
CLASS_DECLARATION( idEntity, idTarget_EndLevel )
	EVENT( EV_Activate,		idTarget_EndLevel::Event_Trigger )
END_CLASS

/*
====================
[EN] Spawn: initializes the end-level target. Sets gui = NULL; reads spawnarg "noGui" (default false via idDict::GetBool); unless noGui, reads spawnarg "guiName" (default "guis/EndLevel.gui") into guiName and, if non-empty, calls idUserInterface::FindGui(guiName, true, false, true) (autoLoad=true, needUnique=false, forceUnique=true) storing the result in gui. Resets buttonsReleased = false, readyToExit = false and clears exitCommand.
[RU] Spawn: инициализирует цель конца уровня. Ставит gui = NULL; читает spawnarg "noGui" (по умолчанию false через idDict::GetBool); если не noGui, читает spawnarg "guiName" (по умолчанию "guis/EndLevel.gui") в guiName и при непустом значении вызывает idUserInterface::FindGui(guiName, true, false, true) (autoLoad=true, needUnique=false, forceUnique=true), сохраняя результат в gui. Сбрасывает buttonsReleased = false, readyToExit = false и очищает exitCommand.
====================
*/
/*
================
idTarget_EndLevel::Spawn
================
*/
void idTarget_EndLevel::Spawn( void ) {
// [EN] guiName: local idStr receiving the GUI path from spawnarg "guiName" (default "guis/EndLevel.gui" when the key is absent). Only used inside Spawn() to look up and store gui.
// [RU] guiName: локальная idStr, получающая путь GUI из spawnarg "guiName" (по умолчанию "guis/EndLevel.gui", если ключа нет). Используется только внутри Spawn() для поиска и сохранения gui.
	idStr		guiName;

	gui = NULL;
// [EN] gui / noGui / buttonsReleased / readyToExit / exitCommand assignments here: noGui gets spawnarg "noGui" (default false); gui is cleared before lookup; guiName comes from "guiName" defaulting to the standard end-level GUI; FindGui(guiName, true, false, true) loads/forces a unique GUI instance. Original-code note: FindGui may return NULL (e.g. file missing) and that is not checked before Draw() uses gui->Redraw().
// [RU] Присваивания gui / noGui / buttonsReleased / readyToExit / exitCommand: noGui получает spawnarg "noGui" (по умолчанию false); gui обнуляется перед поиском; guiName берётся из "guiName" по умолчанию из стандартного GUI конца уровня; FindGui(guiName, true, false, true) загружает/принудительно создаёт уникальный экземпляр GUI. Замечание об оригинале: FindGui может вернуть NULL (например, файла нет), и это не проверяется до вызова gui->Redraw() в Draw().
	noGui = spawnArgs.GetBool("noGui");
	if (!noGui) {
		spawnArgs.GetString( "guiName", "guis/EndLevel.gui", guiName );

		if (guiName.Length()) {
			gui = idUserInterface::FindGui( guiName, true, false, true );
		}
	}

	buttonsReleased = false;
	readyToExit = false;

	exitCommand = "";
}

/*
====================
[EN] ~idTarget_EndLevel: destructor. Original-code note: the body holds only a FIXME comment and a commented-out delete gui; the GUI found in Spawn() is never freed here, so its ownership/lifetime is unresolved in the original source.
[RU] ~idTarget_EndLevel: деструктор. Замечание об оригинале: тело содержит только комментарий FIXME и закомментированный delete gui; найденный в Spawn() GUI здесь не освобождается, то есть владение/время жизни GUI в оригинале не определены.
====================
*/
/*
================
idTarget_EndLevel::~idTarget_EndLevel()
================
*/
idTarget_EndLevel::~idTarget_EndLevel() {
// [EN] (translation of the existing comment) Original FIXME note: "need to go to smart ptrs for gui allocs or the unique method" (and the commented-out "delete gui;").
// [RU] (перевод существующего комментария) Исходная пометка FIXME: «нужно перейти на умные указатели для аллокаций gui или на метод unique» (и закомментированный «delete gui;»).
	//FIXME: need to go to smart ptrs for gui allocs or the unique method 
	//delete gui;
}

/*
====================
[EN] Event_Trigger: handler bound to EV_Activate. Returns immediately if gameLocal.endLevel is already set (only one active end level). Otherwise marks gameLocal.endLevel = this, casts activator to idPlayer* (unchecked C-style cast: activator is assumed to be the activating player), saves the player's eye position into initialViewOrg and copies viewAngles[0..2] into the idVec3 initialViewAngles, stops all sounds with gameSoundWorld->StopAllSounds(), and if noGui is true sets readyToExit = true immediately (no GUI interaction needed).
     @param activator [EN] entity that triggered the end level; assumed to be an idPlayer (unchecked cast, must not be NULL).
     @param activator [RU] сущность, запустившая конец уровня; предполагается idPlayer (непроверяемое приведение, не NULL).
[RU] Event_Trigger: обработчик, привязанный к EV_Activate. Сразу выходит, если gameLocal.endLevel уже задан (активен только один конец уровня). Иначе помечает gameLocal.endLevel = this, приводит activator к idPlayer* (непроверяемое приведение C: предполагается, что activator — активировавший игрок), сохраняет позицию глаз игрока в initialViewOrg и копирует viewAngles[0..2] в idVec3 initialViewAngles, глушит все звуки через gameSoundWorld->StopAllSounds() и при noGui сразу ставит readyToExit = true (взаимодействие с GUI не требуется).
====================
*/
/*
================
idTarget_EndLevel::Event_Trigger
================
*/
void idTarget_EndLevel::Event_Trigger( idEntity *activator ) {
	if ( gameLocal.endLevel ) {
		return;
	}
	
// [EN] (translation of the existing comment) Original comment: "mark the endLevel, which will modify some game actions and pass control to us for drawing the stats and camera position".
// [RU] (перевод существующего комментария) Исходный комментарий: «помечаем endLevel, что изменит некоторые игровые действия и передаст нам управление для отрисовки статистики и позиции камеры».
	// mark the endLevel, which will modify some game actions
	// and pass control to us for drawing the stats and camera position
	gameLocal.endLevel = this;

// [EN] (translation of the existing comment) Original comment: "grab the activating player view position" (the code then also stores view angles and stops all sounds).
// [RU] (перевод существующего комментария) Исходный комментарий: «запоминаем позицию вида активировавшего игрока» (далее код также сохраняет углы вида и глушит все звуки).
	// grab the activating player view position
// [EN] player: local pointer to the activating player, obtained by an unchecked C-style cast `(idPlayer *)(activator)`. Original-code quirk: no type check; activating this target from a non-player entity would cause undefined behavior. Used immediately to read GetEyePosition() and viewAngles.
// [RU] player: локальный указатель на активировавшего игрока, получен непроверяемым приведением в стиле C `(idPlayer *)(activator)`. Особенность оригинала: проверки типа нет; активация цели не игроком привела бы к неопределённому поведению. Сразу используется для чтения GetEyePosition() и viewAngles.
	idPlayer *player = (idPlayer *)(activator);

	initialViewOrg = player->GetEyePosition();
	initialViewAngles = idVec3( player->viewAngles[0], player->viewAngles[1], player->viewAngles[2] );

// [EN] (translation of the existing comment) Original comment: "kill all the sounds" (stops every sound in the sound world).
// [RU] (перевод существующего комментария) Исходный комментарий: «убить все звуки» (останавливает все звуки звукового мира).
	// kill all the sounds
	gameSoundWorld->StopAllSounds();

	if ( noGui ) {
		readyToExit = true;
	}
}

/*
====================
[EN] Draw: draws the end-level screen. If noGui is true returns immediately. Otherwise declares a zeroed renderView_t renderView (memset), fills full-screen dimensions SCREEN_WIDTH x SCREEN_HEIGHT at (0,0), sets fov_x = 90, computes fov_y = gameLocal.CalcFovY(fov_x), sets time = gameLocal.time, and sets vieworg/viewaxis from renderEntity.origin/axis (the #if 0 branch using initialViewOrg/initialViewAngles is compiled out). Calls gameRenderWorld->RenderScene(&renderView) to draw the 3D background, then gui->Redraw(gameLocal.time) to draw the GUI on top. Original-code note: gui is dereferenced without a NULL check.
[RU] Draw: рисует экран конца уровня. При noGui сразу выходит. Иначе объявляет обнулённый renderView_t renderView (memset), задаёт полноэкранные размеры SCREEN_WIDTH x SCREEN_HEIGHT в (0,0), fov_x = 90, вычисляет fov_y = gameLocal.CalcFovY(fov_x), ставит time = gameLocal.time и задаёт vieworg/viewaxis из renderEntity.origin/axis (ветка #if 0 с initialViewOrg/initialViewAngles отключена при компиляции). Вызывает gameRenderWorld->RenderScene(&renderView) для 3D-фона, затем gui->Redraw(gameLocal.time) для отрисовки GUI поверх. Замечание об оригинале: gui разыменовывается без проверки на NULL.
====================
*/
/*
================
idTarget_EndLevel::Draw
================
*/
void idTarget_EndLevel::Draw() {

	if (noGui) {
		return;
	}

// [EN] renderView: local renderView_t describing the 3D scene rendered behind the end-level GUI: full-screen size in pixels, fov_x = 90 degrees, fov_y derived via gameLocal.CalcFovY(), time = gameLocal.time, vieworg/viewaxis from the entity's renderEntity (or, in disabled #if 0 code, the saved initial player view).
// [RU] renderView: локальная renderView_t с описанием 3D-сцены за GUI конца уровня: полноэкранный размер в пикселях, fov_x = 90 градусов, fov_y из gameLocal.CalcFovY(), time = gameLocal.time, vieworg/viewaxis из renderEntity сущности (или, в отключённом коде #if 0, сохранённый начальный вид игрока).
	renderView_t			renderView;

	memset( &renderView, 0, sizeof( renderView ) );

// [EN] renderView.width/height/x/y: full-screen render rectangle in screen pixels (SCREEN_WIDTH, SCREEN_HEIGHT at top-left 0,0).
// [RU] renderView.width/height/x/y: полноэкранный прямоугольник рендера в пикселях экрана (SCREEN_WIDTH, SCREEN_HEIGHT в левом верхнем углу 0,0).
	renderView.width = SCREEN_WIDTH;
	renderView.height = SCREEN_HEIGHT;
	renderView.x = 0;
	renderView.y = 0;

// [EN] renderView.fov_x / fov_y: horizontal field of view fixed at 90 degrees; vertical FOV derived by gameLocal.CalcFovY(fov_x) from the engine's display aspect ratio. renderView.time: gameLocal.time in milliseconds stamped into the view for shader animation and caching.
// [RU] renderView.fov_x / fov_y: горизонтальный угол обзора зафиксирован на 90 градусах; вертикальный FOV вычисляется gameLocal.CalcFovY(fov_x) по соотношению сторон экрана движка. renderView.time: gameLocal.time в миллисекундах, записывается в вид для анимации шейдеров и кэширования.
	renderView.fov_x = 90;
	renderView.fov_y = gameLocal.CalcFovY( renderView.fov_x );
	renderView.time = gameLocal.time;

// [EN] Conditional view pose: the original #if 0 branch would restore the saved player view (renderView.vieworg = initialViewOrg; renderView.viewaxis = idAngles(initialViewAngles).toMat3()), but it is disabled. The #else branch actually used takes renderEntity.origin and renderEntity.axis (the end-level camera entity's own pose). This also makes the initialViewOrg/initialViewAngles stores in Event_Trigger dead in the current build.
// [RU] Позиция вида: исходная ветка #if 0 восстанавливала бы сохранённый вид игрока (renderView.vieworg = initialViewOrg; renderView.viewaxis = idAngles(initialViewAngles).toMat3()), но она отключена. Реально используется ветка #else: renderEntity.origin и renderEntity.axis (собственное положение сущности-камеры конца уровня). Из-за этого записи initialViewOrg/initialViewAngles в Event_Trigger в текущей сборке не используются.
#if 0
	renderView.vieworg = initialViewOrg;
	renderView.viewaxis = idAngles(initialViewAngles).toMat3();
#else
	renderView.vieworg = renderEntity.origin;
	renderView.viewaxis = renderEntity.axis;
#endif

// [EN] gameRenderWorld->RenderScene(&renderView): renders the 3D world from the end-level camera view; it is drawn before the GUI so the UI appears on top.
// [RU] gameRenderWorld->RenderScene(&renderView): рендерит 3D-мир с вида камеры конца уровня; вызывается до GUI, чтобы интерфейс оказался сверху.
	gameRenderWorld->RenderScene( &renderView );

// [EN] (translation of the existing comment) Original comment: "draw the gui on top of the 3D view".
// [RU] (перевод существующего комментария) Исходный комментарий: «нарисовать GUI поверх 3D-вида».
	// draw the gui on top of the 3D view
	gui->Redraw(gameLocal.time);
}

/*
====================
[EN] PlayerCommand: per-frame button handler while the endLevel is active (the game redirects player buttons here). If BUTTON_ATTACK is not held, sets buttonsReleased = true and returns. If attack is held but buttonsReleased is still false, returns (the original press must be released first). Once attack is held after a release, sets readyToExit = true so the level exits at the end of the next game frame.
     @param buttons [EN] bitmask of currently pressed player buttons (bits from the player's usercmd, the per-frame input/movement command struct; e.g. BUTTON_ATTACK).
     @param buttons [RU] битовая маска нажатых кнопок игрока (биты кнопок из usercmd — покадровой структуры команд ввода/движения игрока, например BUTTON_ATTACK).
[RU] PlayerCommand: покадровый обработчик кнопок, пока активен endLevel (игра перенаправляет кнопки игрока сюда). Если BUTTON_ATTACK не удерживается — ставит buttonsReleased = true и выходит. Если атака удерживается, но buttonsReleased ещё false — выходит (исходное нажатие надо сначала отпустить). Когда атака удерживается после отпускания — ставит readyToExit = true, и уровень завершается в конце следующего игрового кадра.
====================
*/
/*
================
idTarget_EndLevel::PlayerCommand
================
*/
void idTarget_EndLevel::PlayerCommand( int buttons ) {
// [EN] Attack button logic: no BUTTON_ATTACK held -> set buttonsReleased latch and return; BUTTON_ATTACK held but latch still false -> wait; latch true and attack held -> readyToExit = true (exit next frame).
// [RU] Логика кнопки атаки: BUTTON_ATTACK не нажата -> ставим защёлку buttonsReleased и выходим; BUTTON_ATTACK нажата, но защёлка ещё false -> ждём; защёлка true и атака нажата -> readyToExit = true (выход на следующем кадре).
	if ( !( buttons & BUTTON_ATTACK ) ) {
		buttonsReleased = true;
		return;
	}
	if ( !buttonsReleased ) {
		return;
	}

// [EN] (translation of the existing comment) Original inline comment: "we will exit at the end of the next game frame".
// [RU] (перевод существующего комментария) Исходный комментарий: «мы выйдем в конце следующего игрового кадра».
	// we will exit at the end of the next game frame
	readyToExit = true;
}

/*
====================
[EN] ExitCommand: called by the game each frame to learn whether it should leave the level. Returns NULL while readyToExit is false. When ready, reads spawnarg "nextMap" into local nextMap; if the key exists, writes "map <nextMap>" into exitCommand via sprintf, otherwise sets exitCommand to an empty string. Returns exitCommand (idStr converted to const char*). Original-code note: sprintf writes unbounded into exitCommand's internal idStr buffer (initial base capacity is small), so very long map names could overflow it.
     @return [EN] NULL if not ready to exit; otherwise pointer to the internal exitCommand string (empty when no nextMap spawnarg).
     @return [RU] NULL, если выходить ещё нельзя; иначе указатель на внутреннюю строку exitCommand (пустую, если spawnarg nextMap отсутствует).
[RU] ExitCommand: вызывается игрой каждый кадр, чтобы узнать, пора ли покинуть уровень. Пока readyToExit ложно — возвращает NULL. Когда готово, читает spawnarg "nextMap" в локальную nextMap; если ключ есть, пишет "map <nextMap>" в exitCommand через sprintf, иначе делает exitCommand пустой строкой. Возвращает exitCommand (idStr, преобразованный в const char*). Замечание об оригинале: sprintf пишет без ограничения длины во внутренний буфер idStr exitCommand (начальная ёмкость мала), поэтому очень длинное имя карты может его переполнить.
====================
*/
/*
================
idTarget_EndLevel::ExitCommand
================
*/
const char *idTarget_EndLevel::ExitCommand() {
	if ( !readyToExit ) {
		return NULL;
	}

// [EN] nextMap: local idStr receiving spawnarg "nextMap" (default empty). If the key is present (GetString returns true), its value is embedded into the "map <name>" console command; otherwise exitCommand is cleared.
// [RU] nextMap: локальная idStr, получающая spawnarg "nextMap" (по умолчанию пусто). Если ключ присутствует (GetString возвращает true), его значение подставляется в консольную команду "map <имя>"; иначе exitCommand очищается.
	idStr nextMap;

// [EN] Branch: GetString("nextMap", "", nextMap) returns true when the spawnarg exists (even if empty) -> build "map <nextMap>" with sprintf; false -> exitCommand = "". Note exitCommand is an idStr member (not freed here); the non-empty command is what the session executes to start the next level.
// [RU] Ветка: GetString("nextMap", "", nextMap) возвращает true, если spawnarg существует (даже пустой) -> формируем "map <nextMap>" через sprintf; false -> exitCommand = "". exitCommand — поле idStr (здесь не освобождается); непустую команду сессия выполняет для запуска следующего уровня.
	if (spawnArgs.GetString( "nextMap", "", nextMap )) {
// [EN] sprintf(exitCommand, "map %s", nextMap.c_str()): original formatting helper writing into the idStr buffer. Original-code quirk: no length limit is supplied; the idStr starts with a small inline base buffer (STR_ALLOC_BASE = 20 bytes) and is not grown for direct sprintf writes, so map names making the command longer than the current buffer are unsafe.
// [RU] sprintf(exitCommand, "map %s", nextMap.c_str()): исходное форматирование команды в буфер idStr. Особенность оригинала: ограничение длины не передаётся; idStr начинает с маленького встроенного буфера (STR_ALLOC_BASE = 20 байт), который не расширяется при прямой записи sprintf, поэтому имена карт длиннее текущего буфера небезопасны.
		sprintf( exitCommand, "map %s", nextMap.c_str() );
	} else {
		exitCommand = "";
	}

	return exitCommand;
}
