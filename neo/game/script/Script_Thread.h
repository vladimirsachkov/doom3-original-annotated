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
[EN] File overview (Script_Thread.h): idThread — a scheduled script thread that
     owns an idInterpreter, run/spawn state, wait conditions and script-callable
     built-in events. Threads run map/entity/weapon scripts (doors, monsters,
     cutscenes, spawns, fades, signals, damage) in the 3D game world.
[RU] Обзор файла (Script_Thread.h): idThread — планируемый поток скрипта,
     владеющий idInterpreter, состоянием запуска/ожидания и встроенными событиями,
     доступными из скриптов. Потоки исполняют скрипты карт/сущностей/оружия (двери,
     монстры, катсцены, спавн, затемнение, сигналы, урон) в 3D-мире игры.
=============================================================================
*/
#ifndef __SCRIPT_THREAD_H__
#define __SCRIPT_THREAD_H__

/*
[EN] Built-in script-callable events provided by idThread (all implemented as
     Event_* methods below): thread control — Execute (run slice), SetCallback,
     TerminateThread, Pause, Wait, WaitFrame, WaitFor, WaitForThread, KillThread,
     SetThreadName, Restart; output/debug — Print, PrintLn, Say, Assert, Warning,
     Error, DebugLine, DebugArrow, DebugCircle, DebugBounds, DrawText; world/
     system — Trigger, SetCvar, GetCvar, Random, GetTime, GetFrameTime,
     GetTicsPerSecond, GetEntity, Spawn, SetSpawnArg/SpawnString/SpawnFloat/
     SpawnVector, ClearPersistantArgs, SetPersistantArg, GetPersistant*; vector/
     math — AngToForward/AngToRight/AngToUp, Sine, Cosine, Normalize, VecLength,
     VecDotProduct, VecCrossProduct; signals/camera/vision — OnSignal, ClearSignal,
     SetCamera, FirstPerson, TraceFraction, TracePos, FadeIn, FadeOut, FadeTo,
     SetShaderParm, StartMusic; strings — StrLen, StrLeft, StrRight, StrSkip,
     StrMid, StrToFloat; gameplay/multiplayer — RadiusDamage, IsClient,
     IsMultiplayer, InfluenceActive, CacheSoundShader. Changing these events changes
     what map/entity scripts can do to the player, monsters and level.
[RU] Встроенные события, вызываемые из скриптов через idThread (реализованы
     методами Event_* ниже): управление потоком — Execute (шаг выполнения),
     SetCallback, TerminateThread, Pause, Wait, WaitFrame, WaitFor, WaitForThread,
     KillThread, SetThreadName, Restart; вывод/отладка — Print, PrintLn, Say, Assert,
     Warning, Error, DebugLine, DebugArrow, DebugCircle, DebugBounds, DrawText;
     мир/система — Trigger, SetCvar, GetCvar, Random, GetTime, GetFrameTime,
     GetTicsPerSecond, GetEntity, Spawn, SetSpawnArg/SpawnString/SpawnFloat/
     SpawnVector, ClearPersistantArgs, SetPersistantArg, GetPersistant*; векторы/
     математика — AngToForward/AngToRight/AngToUp, Sine, Cosine, Normalize,
     VecLength, VecDotProduct, VecCrossProduct; сигналы/камера/видимость — OnSignal,
     ClearSignal, SetCamera, FirstPerson, TraceFraction, TracePos, FadeIn, FadeOut,
     FadeTo, SetShaderParm, StartMusic; строки — StrLen, StrLeft, StrRight, StrSkip,
     StrMid, StrToFloat; геймплей/сеть — RadiusDamage, IsClient, IsMultiplayer,
     InfluenceActive, CacheSoundShader. Эти события определяют, что скрипты карт и
     сущностей могут делать с игроком, монстрами и уровнем.
*/
extern const idEventDef EV_Thread_Execute;
extern const idEventDef EV_Thread_SetCallback;
extern const idEventDef EV_Thread_TerminateThread;
extern const idEventDef EV_Thread_Pause;
extern const idEventDef EV_Thread_Wait;
extern const idEventDef EV_Thread_WaitFrame;
extern const idEventDef EV_Thread_WaitFor;
extern const idEventDef EV_Thread_WaitForThread;
extern const idEventDef EV_Thread_Print;
extern const idEventDef EV_Thread_PrintLn;
extern const idEventDef EV_Thread_Say;
extern const idEventDef EV_Thread_Assert;
extern const idEventDef EV_Thread_Trigger;
extern const idEventDef EV_Thread_SetCvar;
extern const idEventDef EV_Thread_GetCvar;
extern const idEventDef EV_Thread_Random;
extern const idEventDef EV_Thread_GetTime;
extern const idEventDef EV_Thread_KillThread;
extern const idEventDef EV_Thread_SetThreadName;
extern const idEventDef EV_Thread_GetEntity;
extern const idEventDef EV_Thread_Spawn;
extern const idEventDef EV_Thread_SetSpawnArg;
extern const idEventDef EV_Thread_SpawnString;
extern const idEventDef EV_Thread_SpawnFloat;
extern const idEventDef EV_Thread_SpawnVector;
extern const idEventDef EV_Thread_AngToForward;
extern const idEventDef EV_Thread_AngToRight;
extern const idEventDef EV_Thread_AngToUp;
extern const idEventDef EV_Thread_Sine;
extern const idEventDef EV_Thread_Cosine;
extern const idEventDef EV_Thread_Normalize;
extern const idEventDef EV_Thread_VecLength;
extern const idEventDef EV_Thread_VecDotProduct;
extern const idEventDef EV_Thread_VecCrossProduct;
extern const idEventDef EV_Thread_OnSignal;
extern const idEventDef EV_Thread_ClearSignal;
extern const idEventDef EV_Thread_SetCamera;
extern const idEventDef EV_Thread_FirstPerson;
extern const idEventDef EV_Thread_TraceFraction;
extern const idEventDef EV_Thread_TracePos;
extern const idEventDef EV_Thread_FadeIn;
extern const idEventDef EV_Thread_FadeOut;
extern const idEventDef EV_Thread_FadeTo;
extern const idEventDef EV_Thread_Restart;

/*
====================
idThread
[EN] Scheduler/controller for one running script: owns interpreter, thread name/
     number, wait timers, spawn arguments and callbacks, and exposes thread control
     and built-in events to scripts. Threads drive gameplay scripts safely over
     many frames (doors, spawns, cutscenes, waits, signals, damage, sound).
[RU] Планировщик/контроллер одного выполняемого скрипта: владеет интерпретатором,
     именем/номером потока, таймерами ожидания, spawn-аргументами и колбэками, даёт
     скриптам управление потоком и встроенные события. Потоки безопасно ведут
     игровые скрипты через много кадров (двери, спавн, катсцены, ожидания, сигналы,
     урон, звук).
====================
*/
class idThread : public idClass {
private:
	// [EN] Static pointer to the thread currently executing (for script context/current-thread queries); NULL outside execution. / [RU] Статический указатель на текущий исполняемый поток (контекст скрипта); NULL вне выполнения.
	static idThread				*currentThread;

	// [EN] Thread this thread is waiting for (WaitForThread); NULL if not waiting on another thread. / [RU] Поток, которого ждёт этот поток (WaitForThread); NULL если не ждёт другой поток.
	idThread					*waitingForThread;
	// [EN] Entity/thread number this thread is waiting for (WaitFor); 0/absent when not waiting. / [RU] Номер сущности/потока, которого ждёт поток (WaitFor); 0/нет при отсутствии ожидания.
	int							waitingFor;
	// [EN] Game time (ms) until which this thread waits (Wait/WaitMS/WaitSec); controls resume time. / [RU] Время игры (мс), до которого поток ждёт (Wait/WaitMS/WaitSec); задаёт момент возобновления.
	int							waitingUntil;
	// [EN] Bytecode interpreter that executes this thread's script function and stores its stacks/locals. / [RU] Интерпретатор байт-кода, исполняющий функцию потока и хранящий его стеки/локальные переменные.
	idInterpreter				interpreter;

	// [EN] Spawn argument dictionary used by Spawn/SpawnString/SpawnFloat/SpawnVector for entities created by script. / [RU] Словарь spawn-аргументов для Spawn/SpawnString/SpawnFloat/SpawnVector при создании сущностей скриптом.
	idDict						spawnArgs;

	// [EN] Unique numeric thread ID (from threadIndex); used by KillThread/WaitForThread/ObjectMoveDone and savegames. / [RU] Уникальный числовой ID потока (из threadIndex); используется KillThread/WaitForThread/ObjectMoveDone и сохранениями.
	int 						threadNum;
	// [EN] Human-readable thread name (default or SetThreadName); used to find/kill threads by name and debug. / [RU] Читаемое имя потока (по умолчанию или SetThreadName); поиск/убийство потока по имени и отладка.
	idStr 						threadName;

	// [EN] Game time (ms) when the thread last executed; used for scheduler fairness/timing. / [RU] Время игры (мс) последнего выполнения потока; для справедливости/тайминга планировщика.
	int							lastExecuteTime;
	// [EN] Game time (ms) when the thread was created; used for age/statistics and delayed starts. / [RU] Время игры (мс) создания потока; для возраста/статистики и отложенного старта.
	int							creationTime;

	// [EN] True when thread is under manual control (ManualControl) and not auto-executed by the event loop; scripts/tools step it explicitly. / [RU] true, когда поток под ручным управлением (ManualControl) и не исполняется автоматически циклом событий; шагается явно.
	bool						manualControl;

	// [EN] Static counter generating unique thread numbers for new threads; reset/used by Restart. / [RU] Статический счётчик уникальных номеров новых потоков; используется/сбрасывается в Restart.
	static int					threadIndex;
	// [EN] Static list of all live/idThread objects; scheduler iterates it and it is saved/restored. / [RU] Статический список всех живых объектов idThread; планировщик обходит его, список сохраняется/восстанавливается.
	static idList<idThread *>	threadList;

	// [EN] Shared trace_t result buffer used by Trace/TracePoint events and GetTrace* queries; overwritten by each trace. / [RU] Общий буфер trace_t для событий Trace/TracePoint и запросов GetTrace*; перезаписывается каждой трассировкой.
	static trace_t				trace;

	// [EN] Init: initializes thread fields (IDs/names/timers/interpreter/wait state) during construction. / [RU] Init: инициализирует поля потока (ID/имя/таймеры/интерпретатор/ожидание) при создании.
	void						Init( void );
	// [EN] Pause: pauses thread execution until explicitly resumed; used by Event_Pause/script pause. / [RU] Pause: приостанавливает выполнение потока до явного возобновления; используется Event_Pause/скриптом.
	void						Pause( void );

	// [EN] Event_Execute: scheduled callback that runs one interpreter slice (Execute) for this thread; main driver of script progress over frames. / [RU] Event_Execute: плановый колбэк, выполняющий один срез интерпретатора (Execute) для потока; основной драйвер продвижения скрипта по кадрам.
	void						Event_Execute( void );
	/* [EN] Event_SetThreadName: script event setting human-readable thread name for lookup/debug. [RU] Event_SetThreadName: скриптовое событие, задающее читаемое имя потока для поиска/отладки. @param name [EN] New thread name / [RU] Новое имя потока */
	void						Event_SetThreadName( const char *name );

	//
	// script callable Events
	//
	/* [EN] Event_TerminateThread: kills another thread by number; stops its script actions (e.g. cancels a cutscene/door sequence). [RU] Event_TerminateThread: убивает другой поток по номеру; останавливает его действия (катсцену/последовательность двери). @param num [EN] Thread number / [RU] Номер потока */
	void						Event_TerminateThread( int num );
	// [EN] Event_Pause: pauses this thread; resumes only when explicitly started again. / [RU] Event_Pause: приостанавливает этот поток; продолжит только после явного запуска.
	void						Event_Pause( void );
	/* [EN] Event_Wait: pauses thread for given seconds before continuing; used for delays/timers in map scripts. [RU] Event_Wait: приостанавливает поток на заданные секунды; задержки/таймеры в скриптах карт. @param time [EN] Seconds to wait / [RU] Секунды ожидания */
	void						Event_Wait( float time );
	// [EN] Event_WaitFrame: pauses thread until the next game frame; synchronizes script with rendering/game ticks. / [RU] Event_WaitFrame: приостанавливает поток до следующего кадра; синхронизирует скрипт с кадрами/тиками.
	void						Event_WaitFrame( void );
	/* [EN] Event_WaitFor: waits until entity ent finishes moving/acting (ObjectMoveDone); used for doors/platforms/scripted entities. [RU] Event_WaitFor: ждёт завершения движения/действия сущности ent (ObjectMoveDone); для дверей/платформ/сущностей. @param ent [EN] Entity to wait for / [RU] Сущность для ожидания */
	void						Event_WaitFor( idEntity *ent );
	/* [EN] Event_WaitForThread: waits for another thread number to finish before continuing. [RU] Event_WaitForThread: ждёт завершения другого потока по номеру, затем продолжает. @param num [EN] Thread number / [RU] Номер потока */
	void						Event_WaitForThread( int num );
	/* [EN] Event_Print: prints text to console/log without newline; debug output from scripts. [RU] Event_Print: печатает текст в консоль/лог без перевода строки; отладочный вывод скриптов. @param text [EN] Text / [RU] Текст */
	void						Event_Print( const char *text );
	/* [EN] Event_PrintLn: prints text to console/log with newline; script diagnostics. [RU] Event_PrintLn: печатает текст в консоль/лог с новой строкой; диагностика скриптов. @param text [EN] Text / [RU] Текст */
	void						Event_PrintLn( const char *text );
	/* [EN] Event_Say: prints localized/dialog text (e.g. subtitles/radio messages) visible to player. [RU] Event_Say: выводит локализованный/диалоговый текст (субтитры/радио) игроку. @param text [EN] Dialog text / [RU] Текст диалога */
	void						Event_Say( const char *text );
	/* [EN] Event_Assert: checks value is nonzero; reports script assertion failure if zero, helping catch script bugs. [RU] Event_Assert: проверяет, что значение не ноль; сообщает об ошибке assert скрипта, помогает ловить баги. @param value [EN] Value to assert / [RU] Проверяемое значение */
	void						Event_Assert( float value );
	/* [EN] Event_Trigger: triggers/activates entity ent (e.g. opens door/fires target) from script. [RU] Event_Trigger: активирует сущность ent (открыть дверь/запустить цель) из скрипта. @param ent [EN] Entity to trigger / [RU] Активируемая сущность */
	void						Event_Trigger( idEntity *ent );
	/* [EN] Event_SetCvar: sets console variable name to value from script; changes game settings/cheat state. [RU] Event_SetCvar: задаёт cvar name=value из скрипта; меняет настройки игры/состояние читов. @param name [EN] Cvar name / [RU] Имя cvar @param value [EN] New value / [RU] Новое значение */
	void						Event_SetCvar( const char *name, const char *value ) const;
	/* [EN] Event_GetCvar: reads cvar value back into script result; scripts can branch on settings/game state. [RU] Event_GetCvar: читает значение cvar в результат скрипта; скрипты могут зависеть от настроек/состояния. @param name [EN] Cvar name / [RU] Имя cvar */
	void						Event_GetCvar( const char *name ) const;
	/* [EN] Event_Random: returns random float in [0, range); used for randomized script behavior/timers. [RU] Event_Random: возвращает случайное float в [0, range); рандомизация поведения/таймеров скрипта. @param range [EN] Range / [RU] Диапазон */
	void						Event_Random( float range ) const;
	// [EN] Event_GetTime: returns current game time in ms to script; used for timers/comparisons. / [RU] Event_GetTime: возвращает текущее игровое время в мс в скрипт; для таймеров/сравнений.
	void						Event_GetTime( void );
	/* [EN] Event_KillThread: kills threads matching name; cancels scripted actions with that name. [RU] Event_KillThread: убивает потоки с именем name; отменяет действия скрипта с этим именем. @param name [EN] Thread name / [RU] Имя потока */
	void						Event_KillThread( const char *name );
	/* [EN] Event_GetEntity: finds entity by name and returns it to script; lets scripts reference map entities. [RU] Event_GetEntity: ищет сущность по имени и возвращает её в скрипт; ссылки на сущности карты. @param name [EN] Entity name / [RU] Имя сущности */
	void						Event_GetEntity( const char *name );
	/* [EN] Event_Spawn: spawns entity of classname using thread's spawnArgs; creates monsters/items/effects from map scripts. [RU] Event_Spawn: создаёт сущность класса classname с spawnArgs потока; спавн монстров/предметов/эффектов из скриптов. @param classname [EN] Entity class / [RU] Класс сущности */
	void						Event_Spawn( const char *classname );
	/* [EN] Event_CopySpawnArgs: copies spawn arguments from an existing entity into this thread's spawnArgs. [RU] Event_CopySpawnArgs: копирует spawn-аргументы сущности в spawnArgs потока. @param ent [EN] Source entity / [RU] Сущность-источник */
	void						Event_CopySpawnArgs( idEntity *ent );
	/* [EN] Event_SetSpawnArg: sets a key/value in thread's spawnArgs for the next Spawn call. [RU] Event_SetSpawnArg: задаёт ключ/значение в spawnArgs потока для следующего Spawn. @param key [EN] Spawn key / [RU] Ключ @param value [EN] Value / [RU] Значение */
	void						Event_SetSpawnArg( const char *key, const char *value );
	/* [EN] Event_SpawnString: reads a string spawn arg or returns default; scripts query entity definitions. [RU] Event_SpawnString: читает строковый spawn-аргумент или возвращает default; скрипты читают описания сущностей. @param key [EN] Key / [RU] Ключ @param defaultvalue [EN] Default / [RU] Значение по умолчанию */
	void						Event_SpawnString( const char *key, const char *defaultvalue );
	/* [EN] Event_SpawnFloat: reads a float spawn arg or default; scripts query numeric entity parameters. [RU] Event_SpawnFloat: читает дробный spawn-аргумент или default; числовые параметры сущностей. @param key [EN] Key / [RU] Ключ @param defaultvalue [EN] Default / [RU] Значение по умолчанию */
	void						Event_SpawnFloat( const char *key, float defaultvalue );
	/* [EN] Event_SpawnVector: reads a vector spawn arg or default; scripts query positions/colors. [RU] Event_SpawnVector: читает векторный spawn-аргумент или default; позиции/цвета в скриптах. @param key [EN] Key / [RU] Ключ @param defaultvalue [EN] Default vector / [RU] Вектор по умолчанию */
	void						Event_SpawnVector( const char *key, idVec3 &defaultvalue );
	// [EN] Event_ClearPersistantArgs: clears persistent script arguments dictionary used across threads/levels. / [RU] Event_ClearPersistantArgs: очищает словарь постоянных аргументов скриптов, общих для потоков/уровней.
	void						Event_ClearPersistantArgs( void );
	/* [EN] Event_SetPersistantArg: stores persistent key/value readable by later scripts/threads (e.g. level state). [RU] Event_SetPersistantArg: сохраняет постоянный ключ/значение для последующих скриптов/потоков (состояние уровня). @param key [EN] Key / [RU] Ключ @param value [EN] Value / [RU] Значение */
	void 						Event_SetPersistantArg( const char *key, const char *value );
	/* [EN] Event_GetPersistantString: returns persistent string value by key to script. [RU] Event_GetPersistantString: возвращает сохранённую строку по ключу в скрипт. @param key [EN] Key / [RU] Ключ */
	void 						Event_GetPersistantString( const char *key );
	/* [EN] Event_GetPersistantFloat: returns persistent float value by key to script. [RU] Event_GetPersistantFloat: возвращает сохранённое число по ключу в скрипт. @param key [EN] Key / [RU] Ключ */
	void 						Event_GetPersistantFloat( const char *key );
	/* [EN] Event_GetPersistantVector: returns persistent vector value by key to script. [RU] Event_GetPersistantVector: возвращает сохранённый вектор по ключу в скрипт. @param key [EN] Key / [RU] Ключ */
	void 						Event_GetPersistantVector( const char *key );
	/* [EN] Event_AngToForward: converts Euler angles to forward direction vector for scripts (aim/movement). [RU] Event_AngToForward: переводит углы Эйлера в вектор направления «вперёд» для скриптов (прицел/движение). @param ang [EN] Angles / [RU] Углы */
	void						Event_AngToForward( idAngles &ang );
	/* [EN] Event_AngToRight: converts angles to right direction vector. [RU] Event_AngToRight: переводит углы в вектор направления «вправо». @param ang [EN] Angles / [RU] Углы */
	void						Event_AngToRight( idAngles &ang );
	/* [EN] Event_AngToUp: converts angles to up direction vector. [RU] Event_AngToUp: переводит углы в вектор направления «вверх». @param ang [EN] Angles / [RU] Углы */
	void						Event_AngToUp( idAngles &ang );
	/* [EN] Event_GetSine: returns sine of angle in degrees (or engine angle units) to script. [RU] Event_GetSine: возвращает синус угла в скрипт. @param angle [EN] Angle / [RU] Угол */
	void						Event_GetSine( float angle );
	/* [EN] Event_GetCosine: returns cosine of angle to script. [RU] Event_GetCosine: возвращает косинус угла в скрипт. @param angle [EN] Angle / [RU] Угол */
	void						Event_GetCosine( float angle );
	/* [EN] Event_GetSquareRoot: returns square root of value to script; math helper. [RU] Event_GetSquareRoot: возвращает квадратный корень в скрипт; математический помощник. @param theSquare [EN] Value / [RU] Значение */
	void						Event_GetSquareRoot( float theSquare );
	/* [EN] Event_VecNormalize: returns normalized copy of vector for script direction math. [RU] Event_VecNormalize: возвращает нормированный вектор для расчётов направления. @param vec [EN] Vector / [RU] Вектор */
	void						Event_VecNormalize( idVec3 &vec );
	/* [EN] Event_VecLength: returns length of vector to script. [RU] Event_VecLength: возвращает длину вектора в скрипт. @param vec [EN] Vector / [RU] Вектор */
	void						Event_VecLength( idVec3 &vec );
	/* [EN] Event_VecDotProduct: returns dot product of two vectors; used for angles/facing checks in scripts. [RU] Event_VecDotProduct: возвращает скалярное произведение двух векторов; углы/направление в скриптах. @param vec1 [EN] First vector / [RU] Первый вектор @param vec2 [EN] Second vector / [RU] Второй вектор */
	void						Event_VecDotProduct( idVec3 &vec1, idVec3 &vec2 );
	/* [EN] Event_VecCrossProduct: returns cross product of two vectors; orientation math in scripts. [RU] Event_VecCrossProduct: возвращает векторное произведение двух векторов; ориентация в скриптах. @param vec1 [EN] First vector / [RU] Первый вектор @param vec2 [EN] Second vector / [RU] Второй вектор */
	void						Event_VecCrossProduct( idVec3 &vec1, idVec3 &vec2 );
	/* [EN] Event_VecToAngles: converts direction vector to Euler angles for script aiming. [RU] Event_VecToAngles: переводит вектор направления в углы Эйлера для прицеливания в скриптах. @param vec [EN] Vector / [RU] Вектор */
	void						Event_VecToAngles( idVec3 &vec );
	/* [EN] Event_OnSignal: registers a script function to run when entity ent receives signal (custom gameplay messaging). [RU] Event_OnSignal: регистрирует функцию скрипта на сигнал сущности ent (пользовательские игровые сообщения). @param signal [EN] Signal number / [RU] Номер сигнала @param ent [EN] Target entity / [RU] Целевая сущность @param func [EN] Callback function / [RU] Функция-колбэк */
	void						Event_OnSignal( int signal, idEntity *ent, const char *func );
	/* [EN] Event_ClearSignalThread: clears signal handler thread for signal/entity (removes registered callback). [RU] Event_ClearSignalThread: снимает обработчик сигнала для signal/entity (удаляет колбэк). @param signal [EN] Signal number / [RU] Номер сигнала @param ent [EN] Entity / [RU] Сущность */
	void						Event_ClearSignalThread( int signal, idEntity *ent );
	/* [EN] Event_SetCamera: switches player view/camera to entity ent (cutscene/camera view); affects player's view in game. [RU] Event_SetCamera: переключает вид игрока на сущность ent (катсцена/камера); влияет на обзор игрока. @param ent [EN] Camera entity / [RU] Сущность камеры */
	void						Event_SetCamera( idEntity *ent );
	// [EN] Event_FirstPerson: returns player view to first-person mode after a camera/cutscene. / [RU] Event_FirstPerson: возвращает игроку вид от первого лица после камеры/катсцены.
	void						Event_FirstPerson( void );
	/* [EN] Event_Trace: performs a world trace from start to end with box size/mask/pass entity and stores result in thread trace; scripts use for line-of-sight/obstacle checks. [RU] Event_Trace: трассирует мир от start до end с размерами бокса/маской/игнорируемой сущностью и сохраняет результат; скрипты проверяют видимость/препятствия. @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец @param mins [EN] Box mins / [RU] Минимум бокса @param maxs [EN] Box maxs / [RU] Максимум бокса @param contents_mask [EN] Contents mask / [RU] Маска содержимого @param passEntity [EN] Entity ignored by trace / [RU] Игнорируемая сущность */
	void						Event_Trace( const idVec3 &start, const idVec3 &end, const idVec3 &mins, const idVec3 &maxs, int contents_mask, idEntity *passEntity );
	/* [EN] Event_TracePoint: performs a zero-radius point trace from start to end with mask/pass entity; stores in trace. [RU] Event_TracePoint: точечная трассировка без радиуса от start до end с маской/игнорируемой сущностью; результат в trace. @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец @param contents_mask [EN] Mask / [RU] Маска @param passEntity [EN] Ignored entity / [RU] Игнорируемая сущность */
	void						Event_TracePoint( const idVec3 &start, const idVec3 &end, int contents_mask, idEntity *passEntity );
	// [EN] Event_GetTraceFraction: returns fraction (0..1) along last trace where hit occurred. / [RU] Event_GetTraceFraction: возвращает долю (0..1) последнего трейса до места попадания.
	void						Event_GetTraceFraction( void );
	// [EN] Event_GetTraceEndPos: returns end position of last trace to script. / [RU] Event_GetTraceEndPos: возвращает конечную позицию последнего трейса в скрипт.
	void						Event_GetTraceEndPos( void );
	// [EN] Event_GetTraceNormal: returns hit surface normal of last trace to script. / [RU] Event_GetTraceNormal: возвращает нормаль поверхности последнего трейса в скрипт.
	void						Event_GetTraceNormal( void );
	// [EN] Event_GetTraceEntity: returns entity hit by last trace to script. / [RU] Event_GetTraceEntity: возвращает сущность, задетую последним трейсом, в скрипт.
	void						Event_GetTraceEntity( void );
	// [EN] Event_GetTraceJoint: returns joint number hit by last trace (ragdoll/animated model) to script. / [RU] Event_GetTraceJoint: возвращает номер сустава, задетого последним трейсом, в скрипт.
	void						Event_GetTraceJoint( void );
	// [EN] Event_GetTraceBody: returns body id hit by last trace (rigid body) to script. / [RU] Event_GetTraceBody: возвращает id тела, задетого последним трейсом, в скрипт.
	void						Event_GetTraceBody( void );
	/* [EN] Event_FadeIn: fades screen/visual from black using color/time (scripted transitions); affects player screen visuals. [RU] Event_FadeIn: плавно проявляет экран/визуал из чёрного с цветом/временем (переходы); влияет на экран игрока. @param color [EN] Fade color / [RU] Цвет @param time [EN] Duration seconds / [RU] Длительность в секундах */
	void						Event_FadeIn( idVec3 &color, float time );
	/* [EN] Event_FadeOut: fades screen to color over time; used for cutscene/level transitions. [RU] Event_FadeOut: затемняет экран в цвет за время; переходы катсцен/уровней. @param color [EN] Fade color / [RU] Цвет @param time [EN] Duration / [RU] Длительность */
	void						Event_FadeOut( idVec3 &color, float time );
	/* [EN] Event_FadeTo: fades screen to color with target alpha and duration; precise overlay control for scripts. [RU] Event_FadeTo: плавно меняет экран к цвету с заданной альфой и длительностью; точный контроль оверлея. @param color [EN] Color / [RU] Цвет @param alpha [EN] Target alpha / [RU] Целевая альфа @param time [EN] Duration / [RU] Длительность */
	void						Event_FadeTo( idVec3 &color, float alpha, float time );
	/* [EN] Event_SetShaderParm: sets global shader parameter parmnum to value from script; affects material effects/visuals. [RU] Event_SetShaderParm: задаёт глобальный шейдерный параметр parmnum=value из скрипта; влияет на эффекты/визуал. @param parmnum [EN] Parameter index / [RU] Индекс параметра @param value [EN] Value / [RU] Значение */
	void						Event_SetShaderParm( int parmnum, float value );
	/* [EN] Event_StartMusic: starts playing named music track from script; changes game audio atmosphere. [RU] Event_StartMusic: запускает музыкальный трек по имени из скрипта; меняет музыкальную атмосферу игры. @param name [EN] Music name / [RU] Имя музыки */
	void						Event_StartMusic( const char *name );
	/* [EN] Event_Warning: prints script warning with current script context to console; diagnostics only. [RU] Event_Warning: печатает предупреждение скрипта с контекстом в консоль; только диагностика. @param text [EN] Message / [RU] Сообщение */
	void						Event_Warning( const char *text );
	/* [EN] Event_Error: reports script error and stops/fails current script execution; affects broken scripted events, not normal gameplay. [RU] Event_Error: сообщает об ошибке скрипта и останавливает его выполнение; влияет на сломанные скриптовые события. @param text [EN] Message / [RU] Сообщение */
	void						Event_Error( const char *text );
	/* [EN] Event_StrLen: returns length of string to script; string helper for UI/script logic. [RU] Event_StrLen: возвращает длину строки в скрипт; помощник для логики скриптов/UI. @param string [EN] String / [RU] Строка */
	void 						Event_StrLen( const char *string );
	/* [EN] Event_StrLeft: returns first num characters of string to script. [RU] Event_StrLeft: возвращает первые num символов строки в скрипт. @param string [EN] String / [RU] Строка @param num [EN] Count / [RU] Число символов */
	void 						Event_StrLeft( const char *string, int num );
	/* [EN] Event_StrRight: returns last num characters of string to script. [RU] Event_StrRight: возвращает последние num символов строки в скрипт. @param string [EN] String / [RU] Строка @param num [EN] Count / [RU] Число символов */
	void 						Event_StrRight( const char *string, int num );
	/* [EN] Event_StrSkip: returns string without its first num characters; substring helper. [RU] Event_StrSkip: возвращает строку без первых num символов; помощник подстрок. @param string [EN] String / [RU] Строка @param num [EN] Count / [RU] Число символов */
	void 						Event_StrSkip( const char *string, int num );
	/* [EN] Event_StrMid: returns substring of string starting at start with length num. [RU] Event_StrMid: возвращает подстроку с позиции start длиной num. @param string [EN] String / [RU] Строка @param start [EN] Start index / [RU] Начальный индекс @param num [EN] Length / [RU] Длина */
	void 						Event_StrMid( const char *string, int start, int num );
	/* [EN] Event_StrToFloat: converts string to float number for script math. [RU] Event_StrToFloat: преобразует строку в float для вычислений скрипта. @param string [EN] String / [RU] Строка */
	void						Event_StrToFloat( const char *string );
	/* [EN] Event_RadiusDamage: applies radius damage at origin with inflictor/attacker/ignore/damageDef/dmgPower; scripts/monsters can create explosions harming player/monsters. [RU] Event_RadiusDamage: наносит урон по радиусу в origin с inflictor/attacker/ignore/damageDef/dmgPower; скрипты/монстры создают взрывы, ранящие игрока/монстров. @param origin [EN] Explosion center / [RU] Центр взрыва @param inflictor [EN] Inflictor entity / [RU] Источник урона @param attacker [EN] Attacker / [RU] Атакующий @param ignore [EN] Entity ignored / [RU] Игнорируемая сущность @param damageDefName [EN] Damage definition / [RU] Описание урона @param dmgPower [EN] Damage multiplier / [RU] Множитель урона */
	void						Event_RadiusDamage( const idVec3 &origin, idEntity *inflictor, idEntity *attacker, idEntity *ignore, const char *damageDefName, float dmgPower );
	// [EN] Event_IsClient: returns true if the game is running a client; scripts branch on client/server network role. / [RU] Event_IsClient: возвращает true, если игра работает как клиент; скрипты различают роль клиент/сервер.
	void						Event_IsClient( void );
	// [EN] Event_IsMultiplayer: returns true in multiplayer mode; scripts adapt behavior/spawns for coop/deathmatch. / [RU] Event_IsMultiplayer: возвращает true в мультиплеере; скрипты адаптируют поведение/спавн для кооп/смертельной схватки.
	void 						Event_IsMultiplayer( void );
	// [EN] Event_GetFrameTime: returns current frame duration in ms; scripts can scale motion/timers. / [RU] Event_GetFrameTime: возвращает длительность текущего кадра в мс; скрипты масштабируют движение/таймеры.
	void 						Event_GetFrameTime( void );
	// [EN] Event_GetTicsPerSecond: returns game ticks per second (usually 60); scripts convert seconds/ticks. / [RU] Event_GetTicsPerSecond: возвращает число игровых тиков в секунду (обычно 60); перевод секунд/тиков.
	void 						Event_GetTicsPerSecond( void );
	/* [EN] Event_CacheSoundShader: precaches a sound shader by name so later scripted playback does not hitch; affects audio/memory only. [RU] Event_CacheSoundShader: предзагружает звуковой шейдер по имени, чтобы воспроизведение позже не давало рывка; влияет на звук/память. @param soundName [EN] Sound shader name / [RU] Имя звукового шейдера */
	void						Event_CacheSoundShader( const char *soundName );
	/* [EN] Event_DebugLine: draws a debug line in the world for lifetime seconds (developer/script debugging). [RU] Event_DebugLine: рисует отладочную линию в мире на lifetime секунд (отладка скриптов). @param color [EN] RGB color / [RU] Цвет @param start [EN] Start point / [RU] Начало @param end [EN] End point / [RU] Конец @param lifetime [EN] Lifetime seconds / [RU] Время жизни */
	void						Event_DebugLine( const idVec3 &color, const idVec3 &start, const idVec3 &end, const float lifetime );
	/* [EN] Event_DebugArrow: draws a debug arrow in the world with size/lifetime; developer debug. [RU] Event_DebugArrow: рисует отладочную стрелку в мире с размером/временем жизни; отладка. @param color [EN] Color / [RU] Цвет @param start [EN] Start / [RU] Начало @param end [EN] End / [RU] Конец @param size [EN] Arrow size / [RU] Размер @param lifetime [EN] Lifetime / [RU] Время жизни */
	void						Event_DebugArrow( const idVec3 &color, const idVec3 &start, const idVec3 &end, const int size, const float lifetime );
	/* [EN] Event_DebugCircle: draws a debug circle in the world with direction/radius/steps/lifetime; developer debug. [RU] Event_DebugCircle: рисует отладочную окружность в мире с направлением/радиусом/шагами/временем; отладка. @param color [EN] Color / [RU] Цвет @param origin [EN] Center / [RU] Центр @param dir [EN] Normal direction / [RU] Направление @param radius [EN] Radius / [RU] Радиус @param numSteps [EN] Steps / [RU] Шаги @param lifetime [EN] Lifetime / [RU] Время жизни */
	void						Event_DebugCircle( const idVec3 &color, const idVec3 &origin, const idVec3 &dir, const float radius, const int numSteps, const float lifetime );
	/* [EN] Event_DebugBounds: draws debug bounding box mins/maxs in world for lifetime; developer debug. [RU] Event_DebugBounds: рисует отладочный bounding box mins/maxs в мире на время жизни; отладка. @param color [EN] Color / [RU] Цвет @param mins [EN] Box min / [RU] Минимум @param maxs [EN] Box max / [RU] Максимум @param lifetime [EN] Lifetime / [RU] Время жизни */
	void						Event_DebugBounds( const idVec3 &color, const idVec3 &mins, const idVec3 &maxs, const float lifetime );
	/* [EN] Event_DrawText: draws floating debug text at world origin with scale/color/align/lifetime; developer debug or scripted labels. [RU] Event_DrawText: рисует плавающий отладочный текст в мировой точке с масштабом/цветом/выравниванием/временем; отладка/подписи. @param text [EN] Text / [RU] Текст @param origin [EN] World origin / [RU] Мировая точка @param scale [EN] Scale / [RU] Масштаб @param color [EN] Color / [RU] Цвет @param align [EN] Alignment / [RU] Выравнивание @param lifetime [EN] Lifetime / [RU] Время жизни */
	void						Event_DrawText( const char *text, const idVec3 &origin, float scale, const idVec3 &color, const int align, const float lifetime );
	// [EN] Event_InfluenceActive: checks whether an influence/trigger is active in script context; used for scripted state checks. / [RU] Event_InfluenceActive: проверяет активность influence/триггера в контексте скрипта; проверки состояния.
	void						Event_InfluenceActive( void );

public:
	// [EN] Registers idThread in the Doom 3 class/event system so scripts and classes can create/call threads. / [RU] Регистрирует idThread в системе классов/событий Doom 3 для создания/вызова потоков скриптами.
								CLASS_PROTOTYPE( idThread );

	// [EN] Default constructor: creates an empty thread (no function), initializes IDs/names/timers/interpreter; ready for delayed/manual start. / [RU] Конструктор по умолчанию: пустой поток без функции, инициализирует ID/имя/таймеры/интерпретатор; для отложенного/ручного запуска.
								idThread();
	/* [EN] Constructor: creates a thread running function func as method of entity self; starts executing script with entity context (AI/entity scripts). [RU] Конструктор: создаёт поток функции func как метода сущности self; запускает скрипт в контексте сущности (ИИ/скрипты сущностей). @param self [EN] Self entity / [RU] Сущность self @param func [EN] Script function / [RU] Функция скрипта */
								idThread( idEntity *self, const function_t *func );
	/* [EN] Constructor: creates a thread running global script function func. [RU] Конструктор: создаёт поток глобальной функции скрипта func. @param func [EN] Script function / [RU] Функция скрипта */
								idThread( const function_t *func );
	/* [EN] Constructor: creates a thread from another interpreter's call (ThreadCall) running func with argument bytes; used for script thread() calls. [RU] Конструктор: создаёт поток из вызова другого интерпретатора (ThreadCall) для func с аргументами; используется вызовами thread() в скриптах. @param source [EN] Calling interpreter / [RU] Вызывающий интерпретатор @param func [EN] Target function / [RU] Целевая функция @param args [EN] Argument bytes/words / [RU] Аргументы */
								idThread( idInterpreter *source, const function_t *func, int args );
	/* [EN] Constructor: creates an object-method thread from another interpreter with entity self and arguments. [RU] Конструктор: создаёт поток метода объекта из другого интерпретатора с сущностью self и аргументами. @param source [EN] Calling interpreter / [RU] Вызывающий интерпретатор @param self [EN] Self entity / [RU] Сущность self @param func [EN] Method function / [RU] Функция-метод @param args [EN] Arguments / [RU] Аргументы */
								idThread( idInterpreter *source, idEntity *self, const function_t *func, int args );

	// [EN] Destructor: ends/cleans up thread state and removes it from scheduling lists on deletion. / [RU] Деструктор: завершает/очищает состояние потока и убирает его из списков планирования при удалении.
	virtual						~idThread();

								// tells the thread manager not to delete this thread when it ends
	// [EN] ManualDelete: tells the thread manager not to delete this thread automatically when it ends; caller manages lifetime (used for editor/script manual control). / [RU] ManualDelete: запрещает менеджеру потоков автоматически удалять поток по завершении; временем жизни управляет вызывающий (ручное управление).
	void						ManualDelete( void );

	// save games
	// [EN] Save: serializes thread state (interpreter, IDs/names, timers, wait state, spawnArgs, manual control) into a savegame so script threads resume after loading. / [RU] Save: сохраняет состояние потока (интерпретатор, ID/имя, таймеры, ожидание, spawnArgs, ручное управление) в сохранение, чтобы потоки скриптов продолжились после загрузки. / @param savefile [EN] Save file / [RU] Файл сохранения
	void						Save( idSaveGame *savefile ) const;				// archives object for save game file
	// [EN] Restore: restores saved thread state and re-registers thread in scheduler lists. / [RU] Restore: восстанавливает сохранённое состояние потока и возвращает его в списки планировщика. / @param savefile [EN] Save file / [RU] Файл сохранения
	void						Restore( idRestoreGame *savefile );				// unarchives object from save game file

	// [EN] EnableDebugInfo: turns on interpreter debug tracing for this thread; developer diagnostics only. / [RU] EnableDebugInfo: включает отладочную трассировку интерпретатора потока; только диагностика разработчика.
	void						EnableDebugInfo( void ) { interpreter.debug = true; };
	// [EN] DisableDebugInfo: turns off interpreter debug tracing for this thread. / [RU] DisableDebugInfo: выключает отладочную трассировку интерпретатора потока.
	void						DisableDebugInfo( void ) { interpreter.debug = false; };

	/* [EN] WaitMS: pauses this thread for given milliseconds (sets wait time) before continuing; script timer helper. [RU] WaitMS: приостанавливает поток на заданные миллисекунды до продолжения; таймер скрипта. @param time [EN] Milliseconds / [RU] Миллисекунды */
	void						WaitMS( int time );
	/* [EN] WaitSec: pauses this thread for given seconds; script timer helper. [RU] WaitSec: приостанавливает поток на заданные секунды; таймер скрипта. @param time [EN] Seconds / [RU] Секунды */
	void						WaitSec( float time );
	// [EN] WaitFrame: pauses this thread until next frame; synchronizes script with render/game frame. / [RU] WaitFrame: приостанавливает поток до следующего кадра; синхронизация скрипта с кадром игры.
	void						WaitFrame( void );

								// NOTE: If this is called from within a event called by this thread, the function arguments will be invalid after calling this function.
	/* [EN] CallFunction(func, clearStack): calls a script function in this thread with option to clear locals; starts new script code. NOTE: args of current event invalid after call. [RU] CallFunction(func, clearStack): вызывает функцию скрипта в этом потоке с опцией очистки локальных; запускает новый код. ВНИМАНИЕ: аргументы текущего события недействительны после вызова. @param func [EN] Function / [RU] Функция @param clearStack [EN] Clear local stack / [RU] Очистить стек */
	void						CallFunction( const function_t	*func, bool clearStack );

								// NOTE: If this is called from within a event called by this thread, the function arguments will be invalid after calling this function.
	/* [EN] CallFunction(obj, func, clearStack): calls a script method on entity obj in this thread; lets scripts invoke entity/AI methods. NOTE: current event arguments invalid after. [RU] CallFunction(obj, func, clearStack): вызывает метод сущности obj в этом потоке; позволяет скриптам вызывать методы сущностей/ИИ. ВНИМАНИЕ: аргументы текущего события недействительны после. @param obj [EN] Target entity / [RU] Целевая сущность @param func [EN] Method function / [RU] Функция-метод @param clearStack [EN] Clear stack / [RU] Очистить стек */
	void						CallFunction( idEntity *obj, const function_t *func, bool clearStack );

	// [EN] DisplayInfo: prints this thread's info (name/number/state/function/location) to console for debugging; no gameplay effect. / [RU] DisplayInfo: печатает информацию о потоке (имя/номер/состояние/функцию/место) в консоль для отладки; на геймплей не влияет.
	void						DisplayInfo();
	/* [EN] GetThread: returns live thread by number num or NULL; used by scripts/scheduler to find threads. [RU] GetThread: возвращает живой поток по номеру num или NULL; поиск потоков скриптами/планировщиком. @param num [EN] Thread number / [RU] Номер потока @return [EN] Thread or NULL / [RU] Поток или NULL */
	static idThread				*GetThread( int num );
	/* [EN] ListThreads_f: console command handler listing all active threads (numbers/names/state) for developers; diagnostic only. [RU] ListThreads_f: консольная команда, выводящая все активные потоки (номер/имя/состояние) для разработчика; только диагностика. @param args [EN] Console args / [RU] Аргументы консоли */
	static void					ListThreads_f( const idCmdArgs &args );
	// [EN] Restart: resets/starts all script threads again (e.g. map reload/reinit); affects which scripts are running. / [RU] Restart: сбрасывает/запускает потоки скриптов заново (перезагрузка/инициализация карты); влияет на активные скрипты.
	static void					Restart( void );
	/* [EN] ObjectMoveDone(threadnum,obj): static callback called when entity obj finishes moving, waking thread threadnum waiting via WaitFor. [RU] ObjectMoveDone(threadnum,obj): статический колбэк по завершении движения obj, будит поток threadnum, ждавший через WaitFor. @param threadnum [EN] Waiting thread number / [RU] Номер ожидающего потока @param obj [EN] Entity that finished moving / [RU] Завершившая движение сущность */
	static void					ObjectMoveDone( int threadnum, idEntity *obj );

	// [EN] GetThreads: returns reference to global list of all live threads for scheduler/debug iteration. / [RU] GetThreads: возвращает ссылку на глобальный список всех живых потоков для планировщика/отладки. / @return [EN] Thread list reference / [RU] Ссылка на список потоков
	static idList<idThread*>&	GetThreads ( void );

	// [EN] IsDoneProcessing: returns interpreter.doneProcessing flag (thread finished its slice/processing). / [RU] IsDoneProcessing: возвращает флаг interpreter.doneProcessing (поток закончил срез обработки). / @return [EN] True if done / [RU] true если завершён
	bool						IsDoneProcessing ( void );
	// [EN] IsDying: returns true if thread is marked to terminate/destroy. / [RU] IsDying: true, если поток помечен на завершение/уничтожение. / @return [EN] True if dying / [RU] true если умирает
	bool						IsDying			 ( void );

	// [EN] End: marks the thread as ending/terminated and schedules cleanup; stops its script. / [RU] End: помечает поток завершённым и планирует очистку; останавливает его скрипт.
	void						End( void );
	/* [EN] KillThread(name): static helper killing threads with matching name; cancels scripted actions by name. [RU] KillThread(name): статический помощник, убивающий потоки с именем name; отменяет скриптовые действия по имени. @param name [EN] Thread name / [RU] Имя потока */
	static void					KillThread( const char *name );
	/* [EN] KillThread(num): static helper killing thread by number. [RU] KillThread(num): статический помощник, убивающий поток по номеру. @param num [EN] Thread number / [RU] Номер потока */
	static void					KillThread( int num );
	// [EN] Execute: runs one interpreter slice for this thread; returns true if thread should keep running. Drives script progress each scheduler tick. / [RU] Execute: исполняет один срез интерпретатора потока; true если поток должен продолжать работу. Двигает скрипт каждый тик планировщика. / @return [EN] True if still running / [RU] true если ещё работает
	bool						Execute( void );
	// [EN] ManualControl: switches thread to manual stepping and cancels scheduled EV_Thread_Execute; caller runs Execute explicitly. / [RU] ManualControl: переводит поток на ручное выполнение и отменяет плановый EV_Thread_Execute; вызывающий сам вызывает Execute.
	void						ManualControl( void ) { manualControl = true; CancelEvents( &EV_Thread_Execute ); };
	// [EN] DoneProcessing: marks interpreter as finished processing current slice; scheduler can re-run later. / [RU] DoneProcessing: помечает интерпретатор завершившим текущий срез; планировщик может запустить позже.
	void						DoneProcessing( void ) { interpreter.doneProcessing = true; };
	// [EN] ContinueProcessing: clears doneProcessing flag so thread continues running. / [RU] ContinueProcessing: сбрасывает флаг doneProcessing, чтобы поток продолжил выполнение.
	void						ContinueProcessing( void ) { interpreter.doneProcessing = false; };
	// [EN] ThreadDying: returns interpreter.threadDying flag (thread should terminate). / [RU] ThreadDying: возвращает флаг interpreter.threadDying (поток должен завершиться). / @return [EN] True if thread is ending / [RU] true если поток завершается
	bool						ThreadDying( void ) { return interpreter.threadDying; };
	// [EN] EndThread: marks interpreter.threadDying=true to terminate current script execution. / [RU] EndThread: ставит interpreter.threadDying=true для остановки выполнения скрипта.
	void						EndThread( void ) { interpreter.threadDying = true; };
	// [EN] IsWaiting: returns true if thread is blocked on a wait timer/entity/thread; paused script. / [RU] IsWaiting: true, если поток ждёт таймер/сущность/поток; скрипт приостановлен. / @return [EN] True if waiting / [RU] true если ждёт
	bool						IsWaiting( void );
	// [EN] ClearWaitFor: cancels WaitFor condition (stop waiting for entity/thread) so thread can resume. / [RU] ClearWaitFor: отменяет условие WaitFor (ожидание сущности/потока), позволяя потоку продолжить.
	void						ClearWaitFor( void );
	/* [EN] IsWaitingFor(obj): returns true if thread is waiting for entity obj (WaitFor); lets scheduler check wait state. [RU] IsWaitingFor(obj): true, если поток ждёт сущность obj (WaitFor); проверка состояния ожидания. @param obj [EN] Entity / [RU] Сущность @return [EN] True if waiting for obj / [RU] true если ждёт obj */
	bool						IsWaitingFor( idEntity *obj );
	/* [EN] ObjectMoveDone(obj): instance callback when entity obj finishes moving, waking this thread if it waited for that entity. [RU] ObjectMoveDone(obj): колбэк по завершении движения obj, будит поток, если он ждал эту сущность. @param obj [EN] Entity that finished moving / [RU] Завершившая движение сущность */
	void						ObjectMoveDone( idEntity *obj );
	/* [EN] ThreadCallback(thread): callback invoked when the waited-on thread finishes, resuming this thread. [RU] ThreadCallback(thread): колбэк при завершении ожидаемого потока, возобновляет этот поток. @param thread [EN] Finished thread / [RU] Завершившийся поток */
	void						ThreadCallback( idThread *thread );
	/* [EN] DelayedStart(delay): schedules thread execution after delay ms; used for timed script starts. [RU] DelayedStart(delay): планирует запуск потока через задержку в мс; отложенный старт скрипта. @param delay [EN] Delay in ms / [RU] Задержка в мс */
	void						DelayedStart( int delay );
	// [EN] Start: starts thread execution (schedules first Execute slice or runs immediately); returns true if started. / [RU] Start: запускает выполнение потока (планирует первый Execute или запускает сразу); true если запущен. / @return [EN] True if started / [RU] true если запущен
	bool						Start( void );
	// [EN] WaitingOnThread: returns thread this thread waits for (WaitForThread), or NULL. / [RU] WaitingOnThread: возвращает поток, которого ждёт этот поток (WaitForThread), или NULL. / @return [EN] Waiting thread or NULL / [RU] Ожидаемый поток или NULL
	idThread					*WaitingOnThread( void );
	/* [EN] SetThreadNum: sets numeric ID of this thread (used when restoring/scheduling). [RU] SetThreadNum: задаёт числовой ID потока (при восстановлении/планировании). @param num [EN] Thread number / [RU] Номер потока */
	void						SetThreadNum( int num );
	// [EN] GetThreadNum: returns numeric thread ID; used in WaitForThread/KillThread/save data. / [RU] GetThreadNum: возвращает числовой ID потока; для WaitForThread/KillThread/сохранений. / @return [EN] Thread number / [RU] Номер потока
	int 						GetThreadNum( void );
	/* [EN] SetThreadName: sets readable thread name for lookup/debug. [RU] SetThreadName: задаёт читаемое имя потока для поиска/отладки. @param name [EN] Thread name / [RU] Имя потока */
	void						SetThreadName( const char *name );
	// [EN] GetThreadName: returns readable thread name; used by KillThread(name)/debug output. / [RU] GetThreadName: возвращает читаемое имя потока; для KillThread(name)/отладки. / @return [EN] Thread name / [RU] Имя потока
	const char					*GetThreadName( void );

	/* [EN] Error: reports thread/script error with formatting and halts/fails script; developer/runtime diagnostics. [RU] Error: сообщает ошибку потока/скрипта с форматированием и останавливает скрипт; диагностика. @param fmt [EN] Format string / [RU] Формат */
	void						Error( const char *fmt, ... ) const id_attribute((format(printf,2,3)));
	/* [EN] Warning: prints non-fatal thread warning with formatting; diagnostics only. [RU] Warning: печатает некритичное предупреждение потока; только диагностика. @param fmt [EN] Format string / [RU] Формат */
	void						Warning( const char *fmt, ... ) const id_attribute((format(printf,2,3)));

	// [EN] CurrentThread: returns currently executing thread pointer or NULL; scripts/events query current context. / [RU] CurrentThread: возвращает указатель текущего исполняемого потока или NULL; контекст скрипта. / @return [EN] Current thread or NULL / [RU] Текущий поток или NULL
	static idThread				*CurrentThread( void );
	// [EN] CurrentThreadNum: returns numeric ID of current thread (0 if none); used in script/event context reporting. / [RU] CurrentThreadNum: возвращает числовой ID текущего потока (0 если нет); отчёт контекста скрипта/события. / @return [EN] Thread number / [RU] Номер потока
	static int					CurrentThreadNum( void );
	/* [EN] BeginMultiFrameEvent: starts a multi-frame wait event for entity/event in current thread context; used by scripted waits. [RU] BeginMultiFrameEvent: запускает многофреймовое ожидание события для сущности/события в текущем потоке; для ожиданий скрипта. @param ent [EN] Event entity / [RU] Сущность @param event [EN] Event definition / [RU] Событие @return [EN] True if started / [RU] true если запущено */
	static bool					BeginMultiFrameEvent( idEntity *ent, const idEventDef *event );
	/* [EN] EndMultiFrameEvent: ends multi-frame wait for entity/event, allowing waiting scripts to resume. [RU] EndMultiFrameEvent: завершает многофреймовое ожидание для сущности/события, позволяя скриптам продолжить. @param ent [EN] Event entity / [RU] Сущность @param event [EN] Event definition / [RU] Событие */
	static void					EndMultiFrameEvent( idEntity *ent, const idEventDef *event );

	/* [EN] ReturnString: returns a string result from a script event/call to the interpreter/script (e.g. sys events). [RU] ReturnString: возвращает строковый результат из события/вызова скрипта интерпретатору (например, sys-события). @param text [EN] Result string / [RU] Строка результата */
	static void					ReturnString( const char *text );
	/* [EN] ReturnFloat: returns a float result from a script event/call to interpreter/script. [RU] ReturnFloat: возвращает дробный результат из события/вызова скрипта интерпретатору. @param value [EN] Result value / [RU] Значение результата */
	static void					ReturnFloat( float value );
	/* [EN] ReturnInt: returns an integer result from a script event/call to interpreter/script. [RU] ReturnInt: возвращает целый результат из события/вызова скрипта интерпретатору. @param value [EN] Result value / [RU] Значение результата */
	static void					ReturnInt( int value );
	/* [EN] ReturnVector: returns a 3D vector result from a script event/call to interpreter/script. [RU] ReturnVector: возвращает векторный результат из события/вызова скрипта интерпретатору. @param vec [EN] Result vector / [RU] Вектор результата */
	static void					ReturnVector( idVec3 const &vec );
	/* [EN] ReturnEntity: returns an entity pointer result from a script event/call to interpreter/script (NULL allowed). [RU] ReturnEntity: возвращает указатель сущности из события/вызова скрипта интерпретатору (NULL допустим). @param ent [EN] Result entity / [RU] Сущность-результат */
	static void					ReturnEntity( idEntity *ent );
};

/*
================
idThread::WaitingOnThread
================
*/
/* [EN] WaitingOnThread inline: returns the idThread this thread waits for (WaitForThread), or NULL. [RU] WaitingOnThread inline: возвращает поток, которого ждёт этот поток (WaitForThread), или NULL. */
ID_INLINE idThread *idThread::WaitingOnThread( void ) {
	return waitingForThread;
}

/*
================
idThread::SetThreadNum
================
*/
/* [EN] SetThreadNum inline: assigns numeric thread ID (used when restoring/scheduling threads). [RU] SetThreadNum inline: задаёт числовой ID потока (при восстановлении/планировании). @param num [EN] New thread number / [RU] Новый номер потока */
ID_INLINE void idThread::SetThreadNum( int num ) {
	threadNum = num;
}

/*
================
idThread::GetThreadNum
================
*/
/* [EN] GetThreadNum inline: returns numeric thread ID for script wait/kill/save operations. [RU] GetThreadNum inline: возвращает числовой ID потока для ожиданий/убийства/сохранений. @return [EN] Thread number / [RU] Номер потока */
ID_INLINE int idThread::GetThreadNum( void ) {
	return threadNum;
}

/*
================
idThread::GetThreadName
================
*/
/* [EN] GetThreadName inline: returns C-string thread name for diagnostics and KillThread(name). [RU] GetThreadName inline: возвращает C-строку имени потока для диагностики и KillThread(name). @return [EN] Thread name C-string / [RU] C-строка имени потока */
ID_INLINE const char *idThread::GetThreadName( void ) {
	return threadName.c_str();
}

/*
================
idThread::GetThreads
================
*/
/* [EN] GetThreads inline: returns reference to global list of all live threads for iteration/scheduling. [RU] GetThreads inline: возвращает ссылку на глобальный список всех живых потоков для обхода/планирования. @return [EN] Reference to thread list / [RU] Ссылка на список потоков */
ID_INLINE idList<idThread*>& idThread::GetThreads ( void ) {
	return threadList;
}

/*
================
idThread::IsDoneProcessing
================
*/
/* [EN] IsDoneProcessing inline: returns interpreter.doneProcessing (thread finished current processing slice). [RU] IsDoneProcessing inline: возвращает interpreter.doneProcessing (поток завершил срез обработки). @return [EN] True if done / [RU] true если завершён */
ID_INLINE bool idThread::IsDoneProcessing ( void ) {
	return interpreter.doneProcessing;
}

/*
================
idThread::IsDying
================
*/
/* [EN] IsDying inline: returns interpreter.threadDying flag (thread marked for termination). [RU] IsDying inline: возвращает флаг interpreter.threadDying (поток помечен на завершение). @return [EN] True if dying / [RU] true если завершается */
ID_INLINE bool idThread::IsDying ( void ) {
	return interpreter.threadDying;
}

// [EN] End of script thread header include guard. / [RU] Конец стража включения заголовка потока скриптов.
#endif /* !__SCRIPT_THREAD_H__ */
