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

[EN] File overview (EndLevel.h): declares idTarget_EndLevel, a target entity
     fired (EV_Activate) to finish the current level. When triggered it becomes
     gameLocal.endLevel, takes over player input, draws the end-level screen
     (a GUI over a 3D render view) and, once the player presses attack, returns a
     console command (exitCommand) such as "map <nextMap>" for the session to
     execute. Terms: target entity = entity activated by trigger/script; spawnargs
     = map entity key/value settings; GUI = idUserInterface UI screen; renderView_t
     = camera/view description used to render the 3D background; gameLocal.endLevel
     = global pointer to the active end-level controller. Original-code note: this
     header has no include guard (unlike most headers).

[RU] Обзор файла (EndLevel.h): объявляет idTarget_EndLevel — целевую сущность,
     срабатывающую (EV_Activate) для завершения текущего уровня. При срабатывании
     она становится gameLocal.endLevel, забирает ввод игрока, рисует экран конца
     уровня (GUI поверх 3D-вида) и после нажатия атаки возвращает консольную
     команду (exitCommand) вида "map <nextMap>" для выполнения сессией. Термины:
     целевая сущность — сущность, активируемая триггером/скриптом; spawnargs —
     пары «ключ-значение» сущности на карте; GUI — экран idUserInterface;
     renderView_t — описание вида для рендера 3D-фона; gameLocal.endLevel —
     глобальный указатель на активный контроллер конца уровня. Замечание об
     оригинале: у этого заголовка нет include guard (в отличие от большинства).

===============================================================================
*/
/*
====================
[EN] idTarget_EndLevel: target entity that ends the level. Lifecycle: spawned from
     the map (Spawn resolves the optional GUI using spawnargs "noGui"/"guiName"),
     activated once via Event_Trigger (becomes gameLocal.endLevel, records the
     activating player's view, stops all sounds), then each frame the game calls
     Draw(), routes player buttons to PlayerCommand() and polls ExitCommand() for
     the level-change command. Holds a GUI pointer (allocated/found in Spawn, never
     deleted in the original destructor - see FIXME in EndLevel.cpp).
[RU] idTarget_EndLevel: целевая сущность завершения уровня. Жизненный цикл:
     создаётся картой (Spawn находит необязательный GUI по spawnargs "noGui"/
     "guiName"), один раз активируется через Event_Trigger (становится
     gameLocal.endLevel, запоминает вид игрока, глушит все звуки), затем каждый кадр
     игра вызывает Draw(), передаёт кнопки игрока в PlayerCommand() и опрашивает
     ExitCommand() на команду смены уровня. Хранит указатель на GUI (найден в Spawn,
     в оригинальном деструкторе не удаляется — см. FIXME в EndLevel.cpp).
====================
*/
class idTarget_EndLevel : public idEntity {
public:
// [EN] CLASS_PROTOTYPE(idTarget_EndLevel): registers the end-level target class in Doom 3's runtime class system so maps/scripts can spawn it. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idTarget_EndLevel): регистрирует класс цели конца уровня в системе классов Doom 3, чтобы карты/скрипты могли его создать. Макрос не изменён.
	CLASS_PROTOTYPE( idTarget_EndLevel );

/*
====================
[EN] Spawn: initializes the end-level target. Sets gui = NULL; reads spawnarg "noGui" (default false, via idDict::GetBool); unless noGui, reads "guiName" (default "guis/EndLevel.gui") and, if non-empty, finds that GUI with idUserInterface::FindGui(guiName, true, false, true). Resets buttonsReleased = false, readyToExit = false and clears exitCommand.
[RU] Spawn: инициализирует цель конца уровня. Ставит gui = NULL; читает spawnarg "noGui" (по умолчанию false, через idDict::GetBool); если не noGui — читает "guiName" (по умолчанию "guis/EndLevel.gui") и при непустом имени находит GUI через idUserInterface::FindGui(guiName, true, false, true). Сбрасывает buttonsReleased = false, readyToExit = false и очищает exitCommand.
====================
*/
	void	Spawn( void );
/*
====================
[EN] ~idTarget_EndLevel: destructor. Original-code note: the body contains only a FIXME comment and no delete of gui; the GUI found in Spawn() is not freed here (comment says it needs smart pointers or a unique allocation method).
[RU] ~idTarget_EndLevel: деструктор. Особенность оригинала: тело содержит только комментарий FIXME и не удаляет gui; GUI, найденный в Spawn(), здесь не освобождается (в комментарии сказано, что нужны умные указатели или уникальный способ выделения).
====================
*/
			~idTarget_EndLevel();

/*
====================
[EN] Draw: draws the end-level screen when active. Returns immediately if noGui is true. Otherwise builds a zeroed renderView_t with full screen size (SCREEN_WIDTH x SCREEN_HEIGHT at 0,0), fov_x = 90, fov_y = gameLocal.CalcFovY(fov_x) and time = gameLocal.time; sets vieworg/viewaxis from renderEntity.origin/axis (the initialViewOrg/initialViewAngles assignment is inside a disabled #if 0 branch), renders the 3D scene via gameRenderWorld->RenderScene(&renderView), then redraws the GUI on top with gui->Redraw(gameLocal.time). Original-code note: gui is dereferenced without a NULL check here (safe only if guiName was non-empty and FindGui succeeded).
[RU] Draw: рисует экран конца уровня, когда активен. Сразу выходит при noGui. Иначе строит обнулённый renderView_t размером во весь экран (SCREEN_WIDTH x SCREEN_HEIGHT в 0,0), fov_x = 90, fov_y = gameLocal.CalcFovY(fov_x) и time = gameLocal.time; задаёт vieworg/viewaxis из renderEntity.origin/axis (присваивание initialViewOrg/initialViewAngles находится в отключённой ветке #if 0), рендерит 3D-сцену через gameRenderWorld->RenderScene(&renderView) и затем перерисовывает GUI сверху через gui->Redraw(gameLocal.time). Особенность оригинала: gui разыменовывается без проверки на NULL (безопасно только если guiName непуст и FindGui сработал).
====================
*/
	void	Draw();
// [EN] (translation of the existing comment) Original inline note for Draw: "the endLevel will be responsible for drawing the entire screen when it is active".
// [RU] (перевод существующего комментария) Исходная пометка к Draw: «endLevel отвечает за отрисовку всего экрана, когда активен».
	// the endLevel will be responsible for drawing the entire screen
	// when it is active

/*
====================
[EN] PlayerCommand: receives the player's button bitmask while this endLevel is active. If the attack button (BUTTON_ATTACK) is not held, sets buttonsReleased = true and returns (so the initial press that triggered the end level must be released first). Once released, a later frame with BUTTON_ATTACK held sets readyToExit = true, allowing the level to end at the next game frame.
     @param buttons [EN] bitmask of currently held player buttons (bits from the player's usercmd, the per-frame input/movement command struct; e.g. BUTTON_ATTACK).
     @param buttons [RU] битовая маска удерживаемых кнопок игрока (биты кнопок из usercmd — покадровой структуры команд ввода/движения игрока, например BUTTON_ATTACK).
[RU] PlayerCommand: получает битовую маску кнопок игрока, пока активен этот endLevel. Если кнопка атаки (BUTTON_ATTACK) не нажата, ставит buttonsReleased = true и выходит (поэтому начальное нажатие, запустившее конец уровня, нужно сначала отпустить). После отпускания следующий кадр с нажатой BUTTON_ATTACK ставит readyToExit = true, позволяя завершить уровень на следующем игровом кадре.
====================
*/
	void	PlayerCommand( int buttons );
// [EN] (translation of the existing comment) Original inline note for PlayerCommand: "when an endlevel is active, plauer buttons get sent here instead of doing anything to the player, which will allow moving to the next level" (typo "plauer" is in the source).
// [RU] (перевод существующего комментария) Исходная пометка к PlayerCommand: «когда endlevel активен, кнопки игрока (в исходнике опечатка plauer) приходят сюда, а не игроку, что позволяет перейти на следующий уровень».
	// when an endlevel is active, plauer buttons get sent here instead
	// of doing anything to the player, which will allow moving to
	// the next level

/*
====================
[EN] ExitCommand: returns the console command to execute for leaving the level, or NULL while not ready. If readyToExit is false returns NULL. Otherwise reads spawnarg "nextMap": if present, formats exitCommand as "map <nextMap>"; if absent, sets exitCommand to an empty string. Returns exitCommand (original type const char *). The game polls this each frame and passes a non-empty command to the session.
     @return [EN] pointer to exitCommand string (owned by this entity) or NULL if not ready; empty string when ready but no nextMap spawnarg.
     @return [RU] указатель на строку exitCommand (принадлежит сущности) или NULL, если не готово; пустая строка, если готово, но нет spawnarg nextMap.
[RU] ExitCommand: возвращает консольную команду для выхода с уровня или NULL, пока не готово. Если readyToExit ложно — возвращает NULL. Иначе читает spawnarg "nextMap": если задан, формирует exitCommand как "map <nextMap>"; если отсутствует — делает exitCommand пустой строкой. Возвращает exitCommand (в оригинале тип const char *). Игра опрашивает метод каждый кадр и передаёт непустую команду сессии.
====================
*/
	const char *ExitCommand();
// [EN] (translation of the existing comment) Original inline note for ExitCommand: "the game will check this each frame, and return it to the session when there is something to give".
// [RU] (перевод существующего комментария) Исходная пометка к ExitCommand: «игра проверяет это каждый кадр и передаёт сессии, когда есть что вернуть».
	// the game will check this each frame, and return it to the
	// session when there is something to give

private:
// [EN] exitCommand: idStr buffer holding the generated exit console command ("map <nextMap>") built by ExitCommand(); returned as const char* and cleared in Spawn(). Owned by the entity.
// [RU] exitCommand: буфер idStr для сгенерированной консольной команды выхода ("map <nextMap>"), собирается в ExitCommand(); возвращается как const char* и очищается в Spawn(). Принадлежит сущности.
	idStr	exitCommand;

// [EN] initialViewOrg: world-space position of the activating player's eyes saved in Event_Trigger() (world units). Original-code quirk: in EndLevel.cpp it is only used inside a disabled #if 0 branch in Draw(), so in the shipped build it is a dead store.
// [RU] initialViewOrg: мировая позиция глаз активировавшего игрока, сохранённая в Event_Trigger() (мировые юниты). Особенность оригинала: в EndLevel.cpp используется только в отключённой ветке #if 0 в Draw(), поэтому в текущей сборке это запись «в никуда».
	idVec3	initialViewOrg;
// [EN] initialViewAngles: the activating player's view angles (pitch/yaw/roll in degrees) stored as an idVec3 in Event_Trigger(). Original-code quirk: only used in the disabled #if 0 branch of Draw() (converted with idAngles(initialViewAngles).toMat3()), so effectively unused; the vector type is used as a plain 3-component container.
// [RU] initialViewAngles: углы вида активировавшего игрока (тангаж/рыскание/крен в градусах), хранятся как idVec3 в Event_Trigger(). Особенность оригинала: используются только в отключённой ветке #if 0 в Draw() (преобразование idAngles(initialViewAngles).toMat3()), то есть фактически не работают; векторный тип используется как простой контейнер из 3 компонент.
	idVec3	initialViewAngles;
// [EN] (translation of the existing comment) Original note: "set when the player triggers the exit" (refers to the initial view fields set in Event_Trigger; the original placement of this comment is slightly ambiguous).
// [RU] (перевод существующего комментария) Исходная пометка: «задаётся, когда игрок запускает выход» (относится к полям начального вида из Event_Trigger; исходное расположение комментария несколько двусмысленно).
	// set when the player triggers the exit

// [EN] gui: pointer to the end-level GUI (idUserInterface) found in Spawn() via idUserInterface::FindGui(); owned by the UI/GUI system (not deleted in the destructor - see FIXME in EndLevel.cpp). NULL when noGui is true or guiName is empty; dereferenced in Draw().
// [RU] gui: указатель на GUI конца уровня (idUserInterface), найденный в Spawn() через idUserInterface::FindGui(); принадлежит системе UI/GUI (не удаляется в деструкторе — см. FIXME в EndLevel.cpp). NULL при noGui или пустом guiName; разыменовывается в Draw().
	idUserInterface	*gui;

// [EN] buttonsReleased: latch used by PlayerCommand(): false initially and after Spawn(); becomes true once BUTTON_ATTACK is seen released. The attack press is only accepted after this flag is true, preventing the same press that triggered the end level from immediately confirming it.
// [RU] buttonsReleased: защёлка в PlayerCommand(): false изначально и после Spawn(); становится true, как только замечено отпускание BUTTON_ATTACK. Нажатие атаки принимается только после этого флага, чтобы то же нажатие, что запустило конец уровня, не подтвердило его сразу.
	bool	buttonsReleased;
// [EN] (translation of the existing comment) Original inline note for buttonsReleased: "don't skip out until buttons are released, then pressed".
// [RU] (перевод существующего комментария) Исходная пометка к buttonsReleased: «не выходим, пока кнопки не будут отпущены, а затем нажаты».
	// don't skip out until buttons are released, then pressed

// [EN] readyToExit: true once the level is allowed to end. Set in Event_Trigger() immediately when noGui is true, or in PlayerCommand() after the attack button is released and pressed again. ExitCommand() returns NULL while false, so the game does not change levels until it becomes true.
// [RU] readyToExit: true, когда уровень разрешено завершить. Ставится в Event_Trigger() сразу при noGui, либо в PlayerCommand() после отпускания и повторного нажатия атаки. Пока false, ExitCommand() возвращает NULL, поэтому игра не меняет уровень до true.
	bool	readyToExit;
// [EN] noGui: copied from spawnarg "noGui" in Spawn(). When true the end-level screen is skipped: Draw() returns immediately, no GUI is loaded, and Event_Trigger() sets readyToExit = true at once.
// [RU] noGui: копия spawnarg "noGui" из Spawn(). При true экран конца уровня пропускается: Draw() сразу выходит, GUI не загружается, а Event_Trigger() немедленно ставит readyToExit = true.
	bool	noGui;

/*
====================
[EN] Event_Trigger: handler for EV_Activate (mapped in EndLevel.cpp's CLASS_DECLARATION). If gameLocal.endLevel is already set, returns (only one end-level sequence at a time). Otherwise stores itself in gameLocal.endLevel, casts activator to idPlayer* without type check, saves the player's eye position into initialViewOrg and view angles into initialViewAngles, stops all sounds via gameSoundWorld->StopAllSounds(), and if noGui is true sets readyToExit = true immediately.
     @param activator [EN] entity that triggered the end level; must be an idPlayer (unchecked C-style cast in EndLevel.cpp).
     @param activator [RU] сущность, запустившая конец уровня; должна быть idPlayer (непроверяемое приведение в стиле C в EndLevel.cpp).
[RU] Event_Trigger: обработчик EV_Activate (привязан в CLASS_DECLARATION в EndLevel.cpp). Если gameLocal.endLevel уже задан — выходит (одна последовательность конца уровня за раз). Иначе сохраняет себя в gameLocal.endLevel, приводит activator к idPlayer* без проверки типа, сохраняет позицию глаз игрока в initialViewOrg и углы вида в initialViewAngles, глушит все звуки через gameSoundWorld->StopAllSounds() и при noGui сразу ставит readyToExit = true.
====================
*/
	void	Event_Trigger( idEntity *activator );
};

