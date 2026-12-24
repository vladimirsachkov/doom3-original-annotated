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
[EN] File overview (AI.h): public header of the Doom 3 monster AI system
     (idAI, derived from idActor, plus helper types). It declares:
       - tuning constants (SQUARE_ROOT_OF_2, AI_TURN_SCALE, AI_SEEK_PREDICTION,
         AI_FLY_DAMPENING, AI_HEARING_RANGE, DEFAULT_FLY_OFFSET, ATTACK_* bits);
       - enums describing how a monster moves (moveType_t), what a move
         command is doing (moveCommand_t), whether it can talk (talkState_t)
         and the result of a move (moveStatus_t);
       - helper structs for obstacle avoidance (obstaclePath_t), path
         prediction stop events (stopEvent_t/predictedPath_t), particle
         emitters (particleEmitter_t) and AAS area-filter callbacks
         (idAASFindCover/idAASFindAreaOutOfRange/idAASFindAttackPosition);
       - idMoveState: saved/restorable navigational state of a monster;
       - idAI: the AI actor itself - navigation (AAS, pathing, obstacle
         avoidance, wandering, flying, sliding, animation-based movement),
         enemy tracking/visibility/hearing, turning and look-at joint control,
         attacks (melee, projectiles, muzzle flashes, damage feedback),
         chatter/talking, cinematics, special effects/particles and all
         script events (Event_*) callable from ai_base/doom scripts;
       - idCombatNode: entity marking a place from which a monster can see
         and attack an enemy (used by Event_FindEnemyInCombatNodes,
         Event_GetCombatNode, Event_EnemyInCombatCone).
     In the game: this is the brain interface of every monster/NPC - it
     decides when a monster notices the player, chases, shoots, retreats,
     talks, dies or plays a cinematic. The implementation files are
     ai/AI.cpp, ai/AI_pathing.cpp and ai/AI_events.cpp.
[RU] Обзор файла (AI.h): публичный заголовок системы ИИ монстров Doom 3
     (idAI, наследник idActor, и вспомогательные типы). Объявляет:
       - настроечные константы (SQUARE_ROOT_OF_2, AI_TURN_SCALE,
         AI_SEEK_PREDICTION, AI_FLY_DAMPENING, AI_HEARING_RANGE,
         DEFAULT_FLY_OFFSET, биты ATTACK_*);
       - перечисления: как монстр двигается (moveType_t), какая команда
         движения выполняется (moveCommand_t), может ли он говорить
         (talkState_t) и результат движения (moveStatus_t);
       - вспомогательные структуры обхода препятствий (obstaclePath_t),
         событий остановки предсказания пути (stopEvent_t/predictedPath_t),
         эмиттеров частиц (particleEmitter_t) и фильтров-колбэков AAS-зон
         (idAASFindCover/idAASFindAreaOutOfRange/idAASFindAttackPosition);
       - idMoveState: сохраняемое/восстанавливаемое навигационное состояние
         монстра;
       - idAI: сам ИИ-актор - навигация (AAS, путь, обход препятствий,
         блуждание, полёт, скольжение, движение анимацией), отслеживание врага/
         видимость/слух, поворот и управление костями взгляда, атаки (ближний
         бой, снаряды, вспышки ствола, урон), болтовня/разговоры, катсцены,
         эффекты/частицы и все скриптовые события (Event_*), вызываемые из
         скриптов ai_base/doom;
       - idCombatNode: сущность-боевая точка, откуда монстр видит и может
         атаковать врага (используется в Event_FindEnemyInCombatNodes,
         Event_GetCombatNode, Event_EnemyInCombatCone).
     В игре: это интерфейс «мозга» каждого монстра/NPC - решает, когда монстр
     замечает игрока, преследует, стреляет, отступает, говорит, умирает или
     проигрывает катсцену. Реализация в ai/AI.cpp, ai/AI_pathing.cpp и
     ai/AI_events.cpp.
=============================================================================
*/
// [EN] Include guard: prevents this header from being included more than once per translation unit. / [RU] Защита от повторного включения заголовка в одном модуле компиляции.
#ifndef __AI_H__
// [EN] Define the include guard macro for AI.h. / [RU] Определить макрос защиты заголовка AI.h.
#define __AI_H__

// [EN] Existing header comment translation: the title block names this section "idAI" - the monster AI interface declared below. / [RU] Перевод существующего комментария-заголовка: блок озаглавлен "idAI" — ниже объявляется интерфейс ИИ монстров.
/*
===============================================================================

	idAI

===============================================================================
*/

// [EN] SQUARE_ROOT_OF_2: sqrt(2) = 1.414213562f. Declared as an AI math helper; no references remain in this source tree (unused legacy constant). / [RU] SQUARE_ROOT_OF_2: sqrt(2) = 1.414213562f. Объявлена как математическая константа ИИ; в этом дереве исходников ссылок нет (неиспользуемая устаревшая константа).
const float	SQUARE_ROOT_OF_2			= 1.414213562f;
// [EN] AI_TURN_PREDICTION: 0.2 (seconds) look-ahead for turning prediction; declared but not referenced in this source tree (legacy/unused). / [RU] AI_TURN_PREDICTION: 0.2 (секунды) упреждения при повороте; объявлена, но в этом дереве не используется (устаревшая).
const float	AI_TURN_PREDICTION			= 0.2f;
// [EN] AI_TURN_SCALE: 60.0 - scaling factor converting desired turn difference into angular velocity in Turn() (turnVel += AI_TURN_SCALE * diff * frame time). / [RU] AI_TURN_SCALE: 60.0 — коэффициент перевода разницы углов поворота в угловую скорость в Turn() (turnVel += AI_TURN_SCALE * diff * время кадра).
const float	AI_TURN_SCALE				= 60.0f;
// [EN] AI_SEEK_PREDICTION: 0.3 (seconds) look-ahead used when steering/aiming velocity toward moving goal positions (Seek, FlySeekGoal, AdjustFlyHeight). / [RU] AI_SEEK_PREDICTION: 0.3 (секунды) упреждения при наведении скорости на движущуюся цель (Seek, FlySeekGoal, AdjustFlyHeight).
const float	AI_SEEK_PREDICTION			= 0.3f;
// [EN] AI_FLY_DAMPENING: 0.15 - per-second damping factor subtracted from flying velocity to slow flyers smoothly. / [RU] AI_FLY_DAMPENING: 0.15 — коэффициент затухания в секунду, вычитаемый из скорости полёта для плавного торможения летающих монстров.
const float	AI_FLY_DAMPENING			= 0.15f;
// [EN] AI_HEARING_RANGE: 2048 Doom units - maximum squared-distance radius checked for sound alerts (Event_HeardSound). / [RU] AI_HEARING_RANGE: 2048 единиц Doom — радиус (в квадрате расстояния) проверки звукового оповещения (Event_HeardSound).
const float	AI_HEARING_RANGE			= 2048.0f;
// [EN] DEFAULT_FLY_OFFSET: 68 units - default vertical hover offset added to goal height for flying monsters (fly_offset spawn arg overrides). / [RU] DEFAULT_FLY_OFFSET: 68 единиц — стандартное вертикальное смещение парения над целью для летающих монстров (перекрывается spawn-аргументом fly_offset).
const int	DEFAULT_FLY_OFFSET			= 68;

// [EN] ATTACK_IGNORE (0): ReactionTo() result bitmask meaning ignore this entity (no reaction at all). / [RU] ATTACK_IGNORE (0): бит маски ReactionTo(), означающий «игнорировать сущность» (никакой реакции).
#define ATTACK_IGNORE			0
// [EN] ATTACK_ON_DAMAGE (1): becomes enemy when damaged by it. / [RU] ATTACK_ON_DAMAGE (1): становится врагом, если получил от него урон.
#define ATTACK_ON_DAMAGE		1
// [EN] ATTACK_ON_ACTIVATE (2): reacts when activated/touched by it (e.g. player walking into monster). / [RU] ATTACK_ON_ACTIVATE (2): реагирует при активации/касании им (например, игрок наткнулся на монстра).
#define ATTACK_ON_ACTIVATE		2
// [EN] ATTACK_ON_SIGHT (4): attacks immediately when it sees this entity. / [RU] ATTACK_ON_SIGHT (4): атакует сразу, как только увидит эту сущность.
#define ATTACK_ON_SIGHT			4

// [EN] Existing comment translation: "defined in script/ai_base.script. please keep them up to date." - moveType_t values must match the constants defined in the AI base script. / [RU] Перевод существующего комментария: «определено в script/ai_base.script. пожалуйста, поддерживайте в актуальном состоянии» — значения moveType_t должны совпадать с константами из базового скрипта ИИ.
// defined in script/ai_base.script.  please keep them up to date.
/*
====================
[EN] moveType_t: physical movement method of a monster, selects which move update
     runs each Think() tick and which travel flags are used. Must stay in sync
     with script/ai_base.script.
[RU] moveType_t: способ физического движения монстра; выбирает, какое
     обновление движения выполняется каждый тик Think(), и какие travel-флаги
     используются. Должен совпадать с script/ai_base.script.
====================
*/
typedef enum {
	// [EN] MOVETYPE_DEAD: dead monster - runs DeadMove() and the AI script, no active chases. / [RU] MOVETYPE_DEAD: мёртвый монстр — выполняет DeadMove() и скрипт ИИ, без активного преследования.
	MOVETYPE_DEAD,
	// [EN] MOVETYPE_ANIM: animation-driven walking (humanoids/zombies) - AnimMove() moves the physics along animation frames. / [RU] MOVETYPE_ANIM: ходьба через анимацию (гуманоиды/зомби) — AnimMove() двигает физику по кадрам анимации.
	MOVETYPE_ANIM,
	// [EN] MOVETYPE_SLIDE: velocity/sliding movement (e.g. lost souls or sliding corpses) - SlideMove(). / [RU] MOVETYPE_SLIDE: движение скольжением/скоростью (например, души или скользящие тела) — SlideMove().
	MOVETYPE_SLIDE,
	// [EN] MOVETYPE_FLY: flying movement (cherubs/imps in air) - FlyMove() with bobbing, roll/pitch, seek and fly_offset. / [RU] MOVETYPE_FLY: полёт (херувимы/импы в воздухе) — FlyMove() с покачиванием, креном/тангажом, наведением и fly_offset.
	MOVETYPE_FLY,
	// [EN] MOVETYPE_STATIC: stationary monster (turrets/tentacles/security bots) - StaticMove() only turns/attacks without walking. / [RU] MOVETYPE_STATIC: неподвижный монстр (турели/щупальца/роботы) — StaticMove() только поворачивается/атакует без ходьбы.
	MOVETYPE_STATIC,
	// [EN] NUM_MOVETYPES: sentinel count of valid moveType_t values. / [RU] NUM_MOVETYPES: ограничитель — число допустимых значений moveType_t.
	NUM_MOVETYPES
} moveType_t;

/*
====================
[EN] moveCommand_t: high-level navigation command currently assigned to a monster
     (`move.moveCommand`). Values below NUM_NONMOVING_COMMANDS do not change
     position (none/face); starting at NUM_NONMOVING_COMMANDS are actual move
     commands handled by MoveTo-commands/WanderAround/GetMovePos.
[RU] moveCommand_t: высокоуровневая навигационная команда монстра
     (`move.moveCommand`). Значения меньше NUM_NONMOVING_COMMANDS не меняют
     позицию (none/face); начиная с NUM_NONMOVING_COMMANDS идут команды
     движения, обрабатываемые MoveTo-командами/WanderAround/GetMovePos.
====================
*/
typedef enum {
	// [EN] MOVE_NONE: no move command. / [RU] MOVE_NONE: нет команды движения.
	MOVE_NONE,
	// [EN] MOVE_FACE_ENEMY: only turn to face the current enemy (no position change). / [RU] MOVE_FACE_ENEMY: только повернуться к текущему врагу (позиция не меняется).
	MOVE_FACE_ENEMY,
	// [EN] MOVE_FACE_ENTITY: only turn toward goalEntity (no position change). / [RU] MOVE_FACE_ENTITY: только повернуться к goalEntity (позиция не меняется).
	MOVE_FACE_ENTITY,

	// [EN] Existing comment translation: "commands < NUM_NONMOVING_COMMANDS don't cause a change in position" - the following sentinel separates non-moving face commands from actual movement commands. / [RU] Перевод существующего комментария: «команды < NUM_NONMOVING_COMMANDS не вызывают изменения позиции» — следующий ограничитель отделяет команды поворота от команд движения.
	// commands < NUM_NONMOVING_COMMANDS don't cause a change in position
	// [EN] NUM_NONMOVING_COMMANDS: count of non-moving commands; also the numeric value of MOVE_TO_ENEMY. / [RU] NUM_NONMOVING_COMMANDS: число неподвижных команд; одновременно числовое значение MOVE_TO_ENEMY.
	NUM_NONMOVING_COMMANDS,

	// [EN] MOVE_TO_ENEMY: path toward the enemy (MoveToEnemy). / [RU] MOVE_TO_ENEMY: путь к врагу (MoveToEnemy).
	MOVE_TO_ENEMY = NUM_NONMOVING_COMMANDS,
	// [EN] MOVE_TO_ENEMYHEIGHT: move/fly to the enemy's height/attack level (MoveToEnemyHeight). / [RU] MOVE_TO_ENEMYHEIGHT: подойти/подлететь на высоту врага (MoveToEnemyHeight).
	MOVE_TO_ENEMYHEIGHT,
	// [EN] MOVE_TO_ENTITY: move to goalEntity's origin (MoveToEntity). / [RU] MOVE_TO_ENTITY: идти к origin goalEntity (MoveToEntity).
	MOVE_TO_ENTITY,
	// [EN] MOVE_OUT_OF_RANGE: move away until goalEntity is farther than range (MoveOutOfRange). / [RU] MOVE_OUT_OF_RANGE: отойти, пока goalEntity не окажется дальше range (MoveOutOfRange).
	MOVE_OUT_OF_RANGE,
	// [EN] MOVE_TO_ATTACK_POSITION: find an AAS area from which the enemy can be hit and go there (MoveToAttackPosition). / [RU] MOVE_TO_ATTACK_POSITION: найти AAS-зону, откуда можно достать врага, и пойти туда (MoveToAttackPosition).
	MOVE_TO_ATTACK_POSITION,
	// [EN] MOVE_TO_COVER: find cover hidden from the given position and go there (MoveToCover). / [RU] MOVE_TO_COVER: найти укрытие, невидимое с указанной позиции, и пойти туда (MoveToCover).
	MOVE_TO_COVER,
	// [EN] MOVE_TO_POSITION: path to moveDest using AAS (MoveToPosition). / [RU] MOVE_TO_POSITION: путь к moveDest через AAS (MoveToPosition).
	MOVE_TO_POSITION,
	// [EN] MOVE_TO_POSITION_DIRECT: move straight toward moveDest without AAS pathing (DirectMoveToPosition). / [RU] MOVE_TO_POSITION_DIRECT: движение напрямую к moveDest без AAS-пути (DirectMoveToPosition).
	MOVE_TO_POSITION_DIRECT,
	// [EN] MOVE_SLIDE_TO_POSITION: slide to moveDest over duration seconds (SlideToPosition). / [RU] MOVE_SLIDE_TO_POSITION: скользить к moveDest за duration секунд (SlideToPosition).
	MOVE_SLIDE_TO_POSITION,
	// [EN] MOVE_WANDER: wander around randomly (WanderAround). / [RU] MOVE_WANDER: случайно блуждать (WanderAround).
	MOVE_WANDER,
	// [EN] NUM_MOVE_COMMANDS: sentinel count of all move commands. / [RU] NUM_MOVE_COMMANDS: ограничитель — общее число команд движения.
	NUM_MOVE_COMMANDS
} moveCommand_t;

/*
====================
[EN] talkState_t: whether an NPC can talk/trade barks with the player.
[RU] talkState_t: может ли NPC говорить/обмениваться репликами с игроком.
====================
*/
typedef enum {
	// [EN] TALK_NEVER: cannot talk (no npc_name spawn arg, hidden or dead in GetTalkState). / [RU] TALK_NEVER: не может говорить (нет spawn-аргумента npc_name, скрыт или мёртв в GetTalkState).
	TALK_NEVER,
	// [EN] TALK_DEAD: was able to talk but is now dead (returned by GetTalkState when AI_DEAD). / [RU] TALK_DEAD: мог говорить, но теперь мёртв (возвращается GetTalkState при AI_DEAD).
	TALK_DEAD,
	// [EN] TALK_OK: ready to talk (has npc_name and `talks` spawn arg), TalkTo() accepts a talk target. / [RU] TALK_OK: готов говорить (есть npc_name и spawn-аргумент `talks`), TalkTo() принимает цель разговора.
	TALK_OK,
	// [EN] TALK_BUSY: has npc_name but `talks` is false - refuses talk requests. / [RU] TALK_BUSY: есть npc_name, но `talks` выключен — отклоняет запросы на разговор.
	TALK_BUSY,
	// [EN] NUM_TALK_STATES: sentinel count of talk states. / [RU] NUM_TALK_STATES: ограничитель — число состояний разговора.
	NUM_TALK_STATES
} talkState_t;

// [EN] Existing comment translation: "status results from move commands / make sure to change script/doom_defs.script if you add any, or change their order" - moveStatus_t values are mirrored in script/doom_defs.script and read by AI scripts. / [RU] Перевод существующего комментария: «статусы-результаты команд движения / обязательно меняйте script/doom_defs.script, если добавляете значения или меняете их порядок» — значения moveStatus_t дублируются в script/doom_defs.script и читаются скриптами ИИ.
//
// status results from move commands
// make sure to change script/doom_defs.script if you add any, or change their order
//
/*
====================
[EN] moveStatus_t: result/status of the current move command, exposed to AI
     scripts as the return value of stopMove/moveStatus events.
[RU] moveStatus_t: результат/статус текущей команды движения, доступный
     AI-скриптам как возврат событий stopMove/moveStatus.
====================
*/
typedef enum {
	// [EN] MOVE_STATUS_DONE: movement finished / no active movement. / [RU] MOVE_STATUS_DONE: движение завершено / нет активного движения.
	MOVE_STATUS_DONE,
	// [EN] MOVE_STATUS_MOVING: still following the path/goal. / [RU] MOVE_STATUS_MOVING: всё ещё идёт по пути/к цели.
	MOVE_STATUS_MOVING,
	// [EN] MOVE_STATUS_WAITING: waiting (e.g. for a door/obstacle/clear path). / [RU] MOVE_STATUS_WAITING: ожидание (например, двери/препятствия/свободного пути).
	MOVE_STATUS_WAITING,
	// [EN] MOVE_STATUS_DEST_NOT_FOUND: destination has no reachable AAS area. / [RU] MOVE_STATUS_DEST_NOT_FOUND: у пункта назначения нет достижимой AAS-зоны.
	MOVE_STATUS_DEST_NOT_FOUND,
	// [EN] MOVE_STATUS_DEST_UNREACHABLE: destination area exists but no path leads to it. / [RU] MOVE_STATUS_DEST_UNREACHABLE: зона назначения есть, но путь к ней не найден.
	MOVE_STATUS_DEST_UNREACHABLE,
	// [EN] MOVE_STATUS_BLOCKED_BY_WALL: path blocked by world geometry. / [RU] MOVE_STATUS_BLOCKED_BY_WALL: путь заблокирован геометрией мира.
	MOVE_STATUS_BLOCKED_BY_WALL,
	// [EN] MOVE_STATUS_BLOCKED_BY_OBJECT: blocked by a moveable object. / [RU] MOVE_STATUS_BLOCKED_BY_OBJECT: заблокирован подвижным объектом.
	MOVE_STATUS_BLOCKED_BY_OBJECT,
	// [EN] MOVE_STATUS_BLOCKED_BY_ENEMY: blocked by the enemy. / [RU] MOVE_STATUS_BLOCKED_BY_ENEMY: заблокирован врагом.
	MOVE_STATUS_BLOCKED_BY_ENEMY,
	// [EN] MOVE_STATUS_BLOCKED_BY_MONSTER: blocked by another monster. / [RU] MOVE_STATUS_BLOCKED_BY_MONSTER: заблокирован другим монстром.
	MOVE_STATUS_BLOCKED_BY_MONSTER
} moveStatus_t;

// [EN] DI_NODIR (-1): missing direction index sentinel (legacy utility define, no references in this tree). / [RU] DI_NODIR (-1): ограничитель «нет направления» (устаревший define, ссылок в этом дереве нет).
#define	DI_NODIR	-1

// [EN] Existing comment translation: "obstacle avoidance" - declares the result structure used by FindPathAroundObstacles/PredictPath. / [RU] Перевод существующего комментария: «обход препятствий» — объявляет структуру результата для FindPathAroundObstacles/PredictPath.
// obstacle avoidance
/*
====================
[EN] obstaclePath_t: result of dynamic obstacle avoidance (FindPathAroundObstacles):
     the seek position adjusted around obstacles, and the obstacles touching the
     start or seek positions.
[RU] obstaclePath_t: результат динамического обхода препятствий
     (FindPathAroundObstacles): скорректированная точка цели и препятствия,
     задевающие старт или цель.
====================
*/
typedef struct obstaclePath_s {
	// [EN] seekPos: target position adjusted to avoid dynamic obstacles (original: "seek position avoiding obstacles"). / [RU] seekPos: целевая позиция, скорректированная в обход динамических препятствий (оригинал: "seek position avoiding obstacles").
	idVec3				seekPos;					// seek position avoiding obstacles
	// [EN] firstObstacle: if != NULL, the first obstacle along the path (original comment translated). / [RU] firstObstacle: если != NULL — первое препятствие на пути (перевод оригинального комментария).
	idEntity *			firstObstacle;				// if != NULL the first obstacle along the path
	// [EN] startPosOutsideObstacles: start/origin position pushed outside any obstacle (original comment translated). / [RU] startPosOutsideObstacles: стартовая позиция, вынесенная наружу из препятствий (перевод оригинального комментария).
	idVec3				startPosOutsideObstacles;	// start position outside obstacles
	// [EN] startPosObstacle: if != NULL, the obstacle entity containing the start position (original comment translated). / [RU] startPosObstacle: если != NULL — сущность-препятствие, содержащая стартовую позицию (перевод оригинального комментария).
	idEntity *			startPosObstacle;			// if != NULL the obstacle containing the start position
	// [EN] seekPosOutsideObstacles: seek position pushed outside any obstacle (original comment translated). / [RU] seekPosOutsideObstacles: целевая позиция, вынесенная наружу из препятствий (перевод оригинального комментария).
	idVec3				seekPosOutsideObstacles;	// seek position outside obstacles
	// [EN] seekPosObstacle: if != NULL, the obstacle entity containing the seek position (original comment translated). / [RU] seekPosObstacle: если != NULL — сущность-препятствие, содержащая целевую позицию (перевод оригинального комментария).
	idEntity *			seekPosObstacle;			// if != NULL the obstacle containing the seek position
} obstaclePath_t;

// [EN] Existing comment translation: "path prediction" - declares stop-event bits and predictedPath_t used by PredictPath. / [RU] Перевод существующего комментария: «предсказание пути» — объявляет биты событий остановки и predictedPath_t для PredictPath.
// path prediction
/*
====================
[EN] stopEvent_t: bit flags passed to PredictPath as the mask of events that
     should stop a simulated path (blocked, entering a ledge/obstacle, falling,
     landing); the first matching event is stored in predictedPath_t.endEvent.
[RU] stopEvent_t: битовые флаги, передаваемые в PredictPath как маска событий,
     останавливающих симуляцию пути (блокировка, вход в зону обрыва/
     препятствие, падение, приземление); первое сработавшее пишется в
     predictedPath_t.endEvent.
====================
*/
typedef enum {
	// [EN] SE_BLOCKED (BIT 0): movement was blocked by geometry/entity. / [RU] SE_BLOCKED (бит 0): движение заблокировано геометрией/сущностью.
	SE_BLOCKED			= BIT(0),
	// [EN] SE_ENTER_LEDGE_AREA (BIT 1): path would enter an area next to a ledge (risk of falling off). / [RU] SE_ENTER_LEDGE_AREA (бит 1): путь входит в зону у обрыва (риск упасть).
	SE_ENTER_LEDGE_AREA	= BIT(1),
	// [EN] SE_ENTER_OBSTACLE (BIT 2): path would enter a blocking obstacle entity. / [RU] SE_ENTER_OBSTACLE (бит 2): путь входит в сущность-препятствие.
	SE_ENTER_OBSTACLE	= BIT(2),
	// [EN] SE_FALL (BIT 3): path starts falling (left ground). / [RU] SE_FALL (бит 3): путь начинает падение (оторвался от земли).
	SE_FALL				= BIT(3),
	// [EN] SE_LAND (BIT 4): falling path landed on ground. / [RU] SE_LAND (бит 4): падающий путь приземлился.
	SE_LAND				= BIT(4)
} stopEvent_t;

/*
====================
[EN] predictedPath_t: output of PredictPath - where and why a simulated movement
     stopped, its final velocity/surface normal and the blocking entity.
[RU] predictedPath_t: выход PredictPath — где и почему остановилось
     смоделированное движение, конечная скорость/нормаль поверхности и
     блокирующая сущность.
====================
*/
typedef struct predictedPath_s {
	// [EN] endPos: final position reached by the predicted movement (original comment translated). / [RU] endPos: конечная позиция предсказанного движения (перевод оригинального комментария).
	idVec3				endPos;						// final position
	// [EN] endVelocity: velocity at the final position (original comment translated). / [RU] endVelocity: скорость в конечной позиции (перевод оригинального комментария).
	idVec3				endVelocity;				// velocity at end position
	// [EN] endNormal: surface normal of the blocking surface (original comment translated). / [RU] endNormal: нормаль блокирующей поверхности (перевод оригинального комментария).
	idVec3				endNormal;					// normal of blocking surface
	// [EN] endTime: predicted elapsed time when movement stopped (original comment translated). / [RU] endTime: предсказанное прошедшее время до остановки (перевод оригинального комментария).
	int					endTime;					// time predicted
	// [EN] endEvent: which stop event (SE_*) stopped the prediction; 0 = none (original comment translated). / [RU] endEvent: какое событие остановки (SE_*) прервало предсказание; 0 = нет (перевод оригинального комментария).
	int					endEvent;					// event that stopped the prediction
	// [EN] blockingEntity: entity blocking the movement, if any (original comment translated). / [RU] blockingEntity: сущность, заблокировавшая движение, если есть (перевод оригинального комментария).
	const idEntity *	blockingEntity;				// entity that blocks the movement
} predictedPath_t;

// [EN] Existing comment translation: "events" - the following extern idEventDef descriptors register AI script events and entity events in the class event tables. / [RU] Перевод существующего комментария: «события» — следующие extern-дескрипторы idEventDef регистрируют скриптовые события ИИ и события сущностей в таблицах класса.
//
// events
//
// [EN] Event descriptor AI_BeginAttack: starts an attack state with a named weapon/attack (Event_BeginAttack -> BeginAttack). / [RU] Дескриптор события AI_BeginAttack: начать состояние атаки с именем оружия/атаки (Event_BeginAttack -> BeginAttack).
extern const idEventDef AI_BeginAttack;
// [EN] Event descriptor AI_EndAttack: ends the current attack state (Event_EndAttack -> EndAttack). / [RU] Дескриптор события AI_EndAttack: завершить текущее состояние атаки (Event_EndAttack -> EndAttack).
extern const idEventDef AI_EndAttack;
// [EN] Event descriptor AI_MuzzleFlash: show a muzzle flash at a named joint. / [RU] Дескриптор события AI_MuzzleFlash: показать вспышку выстрела на указанной кости.
extern const idEventDef AI_MuzzleFlash;
// [EN] Event descriptor AI_CreateMissile: create/attach a missile entity at a joint (Event_CreateMissile). / [RU] Дескриптор события AI_CreateMissile: создать/привязать сущность снаряда к кости (Event_CreateMissile).
extern const idEventDef AI_CreateMissile;
// [EN] Event descriptor AI_AttackMissile: launch a prepared missile from a joint (Event_AttackMissile). / [RU] Дескриптор события AI_AttackMissile: запустить подготовленный снаряд из кости (Event_AttackMissile).
extern const idEventDef AI_AttackMissile;
// [EN] Event descriptor AI_FireMissileAtTarget: fire a missile from a joint toward a named target entity. / [RU] Дескриптор события AI_FireMissileAtTarget: выстрелить снарядом из кости в указанную сущность-цель.
extern const idEventDef AI_FireMissileAtTarget;
// [EN] Event descriptor AI_AttackMelee: perform a melee attack using a named melee def. / [RU] Дескриптор события AI_AttackMelee: выполнить ближний удар по указанному melee-def.
extern const idEventDef AI_AttackMelee;
// [EN] Event descriptor AI_DirectDamage: apply a damage def directly to a target entity (Event_DirectDamage). / [RU] Дескриптор события AI_DirectDamage: применить damage-def напрямую к целевой сущности (Event_DirectDamage).
extern const idEventDef AI_DirectDamage;
// [EN] Event descriptor AI_JumpFrame: animation frame event notifying a jump (Event_JumpFrame sets AI_JUMP). / [RU] Дескриптор события AI_JumpFrame: кадровое событие анимации о прыжке (Event_JumpFrame ставит AI_JUMP).
extern const idEventDef AI_JumpFrame;
// [EN] Event descriptor AI_EnableClip: enable monster collision mask/gravity state (Event_EnableClip). / [RU] Дескриптор события AI_EnableClip: включить маску столкновений монстра/гравитацию (Event_EnableClip).
extern const idEventDef AI_EnableClip;
// [EN] Event descriptor AI_DisableClip: disable collision mask and gravity (Event_DisableClip). / [RU] Дескриптор события AI_DisableClip: отключить маску столкновений и гравитацию (Event_DisableClip).
extern const idEventDef AI_DisableClip;
// [EN] Event descriptor AI_EnableGravity: re-enable gravity (Event_EnableGravity). / [RU] Дескриптор события AI_EnableGravity: включить гравитацию (Event_EnableGravity).
extern const idEventDef AI_EnableGravity;
// [EN] Event descriptor AI_DisableGravity: disable gravity so animation can move vertically (Event_DisableGravity). / [RU] Дескриптор события AI_DisableGravity: отключить гравитацию, чтобы анимация могла двигать по вертикали (Event_DisableGravity).
extern const idEventDef AI_DisableGravity;
// [EN] Event descriptor AI_TriggerParticles: trigger particle emitters on a named joint. / [RU] Дескриптор события AI_TriggerParticles: запустить эмиттеры частиц на указанной кости.
extern const idEventDef AI_TriggerParticles;
// [EN] Event descriptor AI_RandomPath: start random wandering/pathing (Event_RandomPath). / [RU] Дескриптор события AI_RandomPath: запустить случайное блуждание/выбор пути (Event_RandomPath).
extern const idEventDef AI_RandomPath;

// [EN] Forward declaration of idPathCorner (path corner entity used for patrol/wander targets; not referenced by idAI in this header). / [RU] Предварительное объявление idPathCorner (сущность-угол пути для патрулирования/блуждания; в этом заголовке idAI на неё не ссылается).
class idPathCorner;

/*
====================
[EN] particleEmitter_t: one particle emitter attached to a monster; stores the
     particle decl, its active timer/end time and the joint it follows.
[RU] particleEmitter_t: один эмиттер частиц, привязанный к монстру; хранит
     декларацию частиц, таймер/время окончания и кость, за которой следует.
====================
*/
typedef struct particleEmitter_s {
	// [EN] Constructor: clears the particle decl (NULL), timer (0) and joint (INVALID_JOINT). / [RU] Конструктор: обнуляет декларацию частиц (NULL), таймер (0) и кость (INVALID_JOINT).
	particleEmitter_s() {
		// [EN] Initial particle decl pointer: none yet. / [RU] Начальный указатель декларации частиц: пока нет.
		particle = NULL;
		// [EN] Initial timer/end time: 0 (inactive). / [RU] Начальный таймер/время окончания: 0 (неактивен).
		time = 0;
		// [EN] Initial joint: INVALID_JOINT (not attached to a bone). / [RU] Начальная кость: INVALID_JOINT (не привязан к кости).
		joint = INVALID_JOINT;
	};
	// [EN] particle: particle declaration (idDeclParticle) to emit, or NULL. / [RU] particle: декларация частиц (idDeclParticle) для испускания или NULL.
	const idDeclParticle *particle;
	// [EN] time: emitter time / end time in game milliseconds (0 = inactive). / [RU] time: время/окончание работы эмиттера в игровых мс (0 = неактивен).
	int					time;
	// [EN] joint: joint handle the emitter is positioned at (INVALID_JOINT if unused). / [RU] joint: хэндл кости, к которой привязан эмиттер (INVALID_JOINT если не используется).
	jointHandle_t		joint;
} particleEmitter_t;

/*
====================
[EN] idMoveState: self-contained navigational state of an idAI monster (move
     method and command, destination, goal entity, path/wander data, obstacle
     avoidance and timing). idAI keeps two copies: `move` (current) and
     `savedMove` (snapshot used by script events SaveMove/RestoreMove to retry
     or resume movement). Save()/Restore() serialize all fields to savegames.
[RU] idMoveState: самостоятельное навигационное состояние монстра idAI (способ
     и команда движения, пункт назначения, цель-сущность, данные пути/блуждания,
     обход препятствий и тайминги). idAI хранит две копии: `move` (текущую) и
     `savedMove` (снимок для скриптовых событий SaveMove/RestoreMove, чтобы
     повторить или возобновить движение). Save()/Restore() пишут все поля в
     сохранения.
====================
*/
class idMoveState {
public:
							// [EN] Constructor: defaults to MOVETYPE_ANIM, MOVE_NONE, MOVE_STATUS_DONE, moveDir (1,0,0), speed/range 0, timers 0, NULL goal/obstacle; set up by Spawn()/move commands. / [RU] Конструктор: значения по умолчанию MOVETYPE_ANIM, MOVE_NONE, MOVE_STATUS_DONE, moveDir (1,0,0), speed/range 0, таймеры 0, goal/obstacle NULL; заполняется в Spawn()/командах движения.
							idMoveState();

	// [EN] Save: writes the full move state (moveType/command/status/dest/dir, goal entity/origin, AAS area, times, speed, range, wander, obstacle, lastMove, anim) to a savegame. / [RU] Save: записывает всё состояние движения (тип/команду/статус/цель/направление, сущность-цель/origin, AAS-зону, времена, скорость, range, блуждание, препятствие, lastMove, анимацию) в сохранение игры.
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads the fields written by Save() in the same order so loaded monsters resume their path, goal and obstacle state. / [RU] Restore: читает поля, записанные Save(), в том же порядке, чтобы загруженные монстры продолжили путь, цель и состояние препятствий.
	void					Restore( idRestoreGame *savefile );

	// [EN] moveType: how this monster physically moves (dead/anim/slide/fly/static); selects the Move routine in Think(). / [RU] moveType: как монстр физически движется (dead/anim/slide/fly/static); выбирает процедуру Move в Think().
	moveType_t				moveType;
	// [EN] moveCommand: active navigation command (none/face/move to enemy/entity/position/cover/attack position/wander/slide). / [RU] moveCommand: активная навигационная команда (none/face/идти к врагу/сущности/позиции/укрытию/позиции атаки/блуждать/скользить).
	moveCommand_t			moveCommand;
	// [EN] moveStatus: current result/status of moveCommand (done/moving/waiting/dest not found/unreachable/blocked by wall/object/enemy/monster). / [RU] moveStatus: текущий результат/статус moveCommand (done/moving/waiting/цель не найдена/недостижима/блокировано стеной/объектом/врагом/монстром).
	moveStatus_t			moveStatus;
	// [EN] moveDest: world-space destination point of the current move command. / [RU] moveDest: мировая точка назначения текущей команды движения.
	idVec3					moveDest;
	// [EN] moveDir: movement direction used for wandering and slide moves (original trailing comment: "used for wandering and slide moves"). / [RU] moveDir: направление движения для блуждания и скольжения (оригинальный комментарий: "used for wandering and slide moves").
	idVec3					moveDir;			// used for wandering and slide moves
	// [EN] goalEntity: optional entity being moved to/faced/avoided (safe entity pointer, may be NULL). / [RU] goalEntity: необязательная сущность, к которой идут/поворачиваются/которую избегают (безопасный указатель, может быть NULL).
	idEntityPtr<idEntity>	goalEntity;
	// [EN] goalEntityOrigin: cached origin of goalEntity so MOVE_TO_ENTITY does not re-check the floor position every frame (original trailing comment translated). / [RU] goalEntityOrigin: кэшированный origin goalEntity, чтобы MOVE_TO_ENTITY не проверял позицию на полу каждый кадр (перевод оригинального комментария).
	idVec3					goalEntityOrigin;	// move to entity uses this to avoid checking the floor position every frame
	// [EN] toAreaNum: AAS area number of the destination/target used for pathing. / [RU] toAreaNum: номер AAS-зоны пункта назначения/цели для прокладки пути.
	int						toAreaNum;
	// [EN] startTime: game time (ms) when the current move command started. / [RU] startTime: игровое время (мс), когда началась текущая команда движения.
	int						startTime;
	// [EN] duration: commanded duration in ms (used by slide moves/animations). / [RU] duration: заданная длительность в мс (для скользящих перемещений/анимаций).
	int						duration;
	// [EN] speed: movement speed, only used by flying creatures (original trailing comment translated). / [RU] speed: скорость движения, используется только летающими существами (перевод оригинального комментария).
	float					speed;				// only used by flying creatures
	// [EN] range: distance parameter for MOVE_OUT_OF_RANGE (keep this far from goalEntity). / [RU] range: параметр дистанции для MOVE_OUT_OF_RANGE (держаться на таком расстоянии от goalEntity).
	float					range;
	// [EN] wanderYaw: current yaw direction while wandering (MOVE_WANDER). / [RU] wanderYaw: текущее направление рыскания при блуждании (MOVE_WANDER).
	float					wanderYaw;
	// [EN] nextWanderTime: game time (ms) when the wander direction is re-evaluated. / [RU] nextWanderTime: игровое время (мс), когда направление блуждания выбирается заново.
	int						nextWanderTime;
	// [EN] blockTime: game time (ms) when the current blocking/obstacle condition started. / [RU] blockTime: игровое время (мс), когда началось текущее блокирующее состояние/препятствие.
	int						blockTime;
	// [EN] obstacle: entity currently blocking the path (safe entity pointer, may be NULL). / [RU] obstacle: сущность, сейчас блокирующая путь (безопасный указатель, может быть NULL).
	idEntityPtr<idEntity>	obstacle;
	// [EN] lastMoveOrigin: physics origin at the last movement check, used to detect being stuck/not making progress. / [RU] lastMoveOrigin: origin физики на прошлой проверке движения, для обнаружения застревания/отсутствия прогресса.
	idVec3					lastMoveOrigin;
	// [EN] lastMoveTime: game time (ms) of lastMoveOrigin, paired with lastMoveTime for stuck detection. / [RU] lastMoveTime: игровое время (мс) для lastMoveOrigin, используется вместе с ним для обнаружения застревания.
	int						lastMoveTime;
	// [EN] anim: animation index associated with the current move command (e.g. attack-position animation); 0 = none. / [RU] anim: индекс анимации, связанной с текущей командой движения (например, анимация позиции атаки); 0 = нет.
	int						anim;
};

/*
====================
[EN] idAASFindCover: idAASCallback filter passed to FindNearestGoal to pick an
     AAS area that is NOT visible (via PVS) from hideFromPos - i.e. cover from
     that point. Constructor sets up a PVS handle around hideFromPos; TestArea
     returns true for areas whose PVS does not overlap hidePVS.
[RU] idAASFindCover: фильтр idAASCallback для FindNearestGoal, выбирающий
     AAS-зону, НЕ видимую (по PVS) из hideFromPos — т.е. укрытие от этой точки.
     Конструктор создаёт PVS-хэндл вокруг hideFromPos; TestArea возвращает true
     для зон, чей PVS не пересекается с hidePVS.
====================
*/
class idAASFindCover : public idAASCallback {
public:
						// [EN] Constructor: computes and stores the PVS (hidePVS) of a box around hideFromPos so TestArea can reject areas visible from there. / [RU] Конструктор: вычисляет и сохраняет PVS (hidePVS) коробки вокруг hideFromPos, чтобы TestArea отбраковывал зоны, видимые оттуда.
						idAASFindCover( const idVec3 &hideFromPos );
						// [EN] Destructor: frees hidePVS in the global PVS system. / [RU] Деструктор: освобождает hidePVS в глобальной системе PVS.
						~idAASFindCover();

	// [EN] TestArea: returns true if candidate area's center is outside the PVS of hideFromPos (hidden cover); false if visible. / [RU] TestArea: возвращает true, если центр зоны-кандидата вне PVS hideFromPos (скрытое укрытие); false если видна.
	virtual bool		TestArea( const idAAS *aas, int areaNum );

private:
	// [EN] hidePVS: PVS handle of the area around hideFromPos (freed in destructor). / [RU] hidePVS: хэндл PVS области вокруг hideFromPos (освобождается в деструкторе).
	pvsHandle_t			hidePVS;
	// [EN] PVSAreas: scratch array of PVS area indices used while building hidePVS. / [RU] PVSAreas: вспомогательный массив индексов PVS-зон при построении hidePVS.
	int					PVSAreas[ idEntity::MAX_PVS_AREAS ];
};

/*
====================
[EN] idAASFindAreaOutOfRange: idAASCallback filter that finds an AAS area at
     least maxDist away (2D) from targetPos whose center is visible from
     targetPos (no MASK_OPAQUE hit). Used when a monster must move out of
     melee/attack range while keeping line of sight.
[RU] idAASFindAreaOutOfRange: фильтр idAASCallback, ищущий AAS-зону не ближе
     maxDist (2D) от targetPos, центр которой виден из targetPos (трасса
     MASK_OPAQUE не встречает преграду). Используется, когда монстр должен
     выйти из ближней зоны/дальности атаки, сохраняя линию видимости.
====================
*/
class idAASFindAreaOutOfRange : public idAASCallback {
public:
						// [EN] Constructor: stores targetPos and squared max distance (maxDistSqr). / [RU] Конструктор: сохраняет targetPos и квадрат максимальной дистанции (maxDistSqr).
						idAASFindAreaOutOfRange( const idVec3 &targetPos, float maxDist );

	// [EN] TestArea: false if closer than maxDist (when maxDistSqr>0); then traces MASK_OPAQUE from targetPos to the area center - false if blocked, true if out of range and visible. / [RU] TestArea: false если ближе maxDist (при maxDistSqr>0); затем трасса MASK_OPAQUE от targetPos к центру зоны — false если перекрыта, true если далеко и видна.
	virtual bool		TestArea( const idAAS *aas, int areaNum );

private:
	// [EN] targetPos: point from which distance and line of sight are measured. / [RU] targetPos: точка, от которой измеряются дистанция и линия видимости.
	idVec3				targetPos;
	// [EN] maxDistSqr: squared minimum allowed 2D distance from targetPos (0 = no distance requirement). / [RU] maxDistSqr: квадрат минимально допустимой 2D-дистанции от targetPos (0 — без требования дистанции).
	float				maxDistSqr;
};

/*
====================
[EN] idAASFindAttackPosition: idAASCallback used by MoveToAttackPosition to find
     an AAS area from which the monster can shoot/aim at target. Constructor
     stores self, target, targetPos, fireOffset and gravityAxis, builds
     excludeBounds around the monster and a PVS handle around targetPos;
     TestArea rejects areas inside excludeBounds or outside the target PVS,
     computes a firing origin at the area center offset along the direction to
     target projected onto the gravity plane and returns self->GetAimDir(...)
     (true if a projectile aimed from there can reach the target).
[RU] idAASFindAttackPosition: колбэк idAASCallback для MoveToAttackPosition —
     ищет AAS-зону, откуда монстр может стрелять/целиться в цель. Конструктор
     сохраняет self, target, targetPos, fireOffset и gravityAxis, строит
     excludeBounds вокруг монстра и PVS-хэндл вокруг targetPos; TestArea
     отбрасывает зоны внутри excludeBounds или вне PVS цели, вычисляет точку
     выстрела в центре зоны со смещением fireOffset по направлению к цели,
     спроецированному на плоскость гравитации, и возвращает
     self->GetAimDir(...) (true если снаряд оттуда может достать цель).
====================
*/
class idAASFindAttackPosition : public idAASCallback {
public:
						// [EN] Constructor: saves pointers/geometry, computes excludeBounds (near the AI) and targetPVS (PVS around targetPos). / [RU] Конструктор: сохраняет указатели/геометрию, вычисляет excludeBounds (около ИИ) и targetPVS (PVS вокруг targetPos).
						idAASFindAttackPosition( const idAI *self, const idMat3 &gravityAxis, idEntity *target, const idVec3 &targetPos, const idVec3 &fireOffset );
						// [EN] Destructor: frees targetPVS in the global PVS system. / [RU] Деструктор: освобождает targetPVS в глобальной системе PVS.
						~idAASFindAttackPosition();

	// [EN] TestArea: rejects areas near self or outside target PVS; returns true if self->GetAimDir(fromPos, target, self, dir) finds a valid firing direction from the candidate area. / [RU] TestArea: отбрасывает зоны рядом с self или вне PVS цели; возвращает true, если self->GetAimDir(fromPos, target, self, dir) находит допустимое направление стрельбы из зоны-кандидата.
	virtual bool		TestArea( const idAAS *aas, int areaNum );

private:
	// [EN] self: owning AI monster (used to aim/test line of fire). / [RU] self: монстр-владелец (используется для прицеливания/проверки линии огня).
	const idAI			*self;
	// [EN] target: entity to be attacked (used by GetAimDir). / [RU] target: сущность-цель атаки (используется GetAimDir).
	idEntity			*target;
	// [EN] excludeBounds: box around the monster's current origin; areas inside it are too close to move to. / [RU] excludeBounds: коробка вокруг текущего origin монстра; зоны внутри неё слишком близки для перехода.
	idBounds			excludeBounds;
	// [EN] targetPos: position of the target used to compute the firing direction. / [RU] targetPos: позиция цели для вычисления направления стрельбы.
	idVec3				targetPos;
	// [EN] fireOffset: local muzzle/fire offset from the candidate area center. / [RU] fireOffset: локальное смещение ствола/выстрела от центра зоны-кандидата.
	idVec3				fireOffset;
	// [EN] gravityAxis: gravity orientation of the monster (projection of fire direction/offset). / [RU] gravityAxis: ориентация гравитации монстра (проекция направления/смещения выстрела).
	idMat3				gravityAxis;
	// [EN] targetPVS: PVS handle around targetPos (freed in destructor); candidates must overlap it. / [RU] targetPVS: хэндл PVS вокруг targetPos (освобождается в деструкторе); кандидаты должны с ним пересекаться.
	pvsHandle_t			targetPVS;
	// [EN] PVSAreas: scratch array of PVS area indices for TestArea PVS queries. / [RU] PVSAreas: вспомогательный массив индексов PVS-зон для запросов TestArea.
	int					PVSAreas[ idEntity::MAX_PVS_AREAS ];
};

/*
====================
[EN] idAI: base class of all AI-controlled monsters/NPCs in Doom 3 (inherits
     idActor for health, animation, script, physics, sounds, team, rank and
     enemy list). It owns monster physics (idPhysics_Monster), an AAS
     navigation reference, current and saved move state, turning/look-at
     control, flying parameters, weapon/projectile data, chatter, cinematics,
     particles/muzzle flash effects and script variables. Its brain is driven
     by Think() (called every game frame while active) and by AI scripts
     (ai_*.script) through Event_* handlers in AI_events.cpp; navigation and
     movement helpers live in AI.cpp/AI_pathing.cpp. Subclasses/entityDefs
     customise it via spawnArgs and scripts.
[RU] idAI: базовый класс всех управляемых ИИ монстров/NPC Doom 3 (наследует
     idActor: здоровье, анимация, скрипт, физика, звуки, команда, ранг, список
     врагов). Владеет физикой монстра (idPhysics_Monster), ссылкой на AAS-
     навигацию, текущим и сохранённым состоянием движения, поворотом и
     управлением взглядом, параметрами полёта, данными оружия/снарядов,
     болтовнёй, катсценами, частицами/вспышками ствола и скриптовыми
     переменными. «Мозг» работает в Think() (каждый игровой кадр, пока активен)
     и в AI-скриптах (ai_*.script) через обработчики Event_* в AI_events.cpp;
     навигация и движение — в AI.cpp/AI_pathing.cpp. Наследники/entityDef
     настраивают его через spawnArgs и скрипты.
====================
*/
class idAI : public idActor {
public:
	// [EN] CLASS_PROTOTYPE(idAI): registers the class type info and event table so idAI derives from idActor and scripts/events can create and address it. / [RU] CLASS_PROTOTYPE(idAI): регистрирует информацию о типе и таблицу событий, чтобы idAI наследовал idActor и был доступен скриптам/событиям.
	CLASS_PROTOTYPE( idAI );

							// [EN] Constructor: sets defaults for navigation/flight/turning/attack/chatter/look/fx fields (no AAS, MOVETYPE values, turnRate 360, fly offsets, no enemy, TALK_NEVER, etc.); actual monster data comes from Spawn(). / [RU] Конструктор: задаёт умолчания навигации/полёта/поворотов/атаки/болтовни/взгляда/эффектов (нет AAS, значения MOVETYPE, turnRate 360, смещения полёта, нет врага, TALK_NEVER и т.д.); реальные данные монстра приходят в Spawn().
							idAI();
							// [EN] Destructor: deletes the cached projectile clip model, deconstructs/frees the script object, frees the world muzzle-flash light and related resources. / [RU] Деструктор: удаляет кэшированную модель столкновений снаряда, деструктурирует/освобождает скриптовый объект, освобождает свет вспышки ствола и связанные ресурсы.
							~idAI();

	// [EN] Save: serializes AI state to a savegame (travelFlags, move/savedMove, script variables, timers, flying/turning/attack/focus fields, particles/muzzle flash, enemy pointers, etc.). / [RU] Save: сериализует состояние ИИ в сохранение (travelFlags, move/savedMove, скриптовые переменные, таймеры, поля полёта/поворота/атаки/взгляда, частицы/вспышку ствола, указатели врага и т.д.).
	void					Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads back the state written by Save() so a loaded monster keeps its path, enemy, timers, script state and effects. / [RU] Restore: читает состояние, записанное Save(), чтобы загруженный монстр сохранил путь, врага, таймеры, состояние скрипта и эффекты.
	void					Restore( idRestoreGame *savefile );

	// [EN] Spawn: initializes a monster after creation from spawnArgs (team/rank/fly/melee/turn/talk/animate_z/af_push moveables/kick/ignore_obstacles/blocked times, script variable links, physics setup, AAS, projectile data, particles, muzzle light, health, chatter, moves). If g_monsters is 0 it queues EV_Remove. / [RU] Spawn: инициализирует монстра после создания по spawnArgs (team/rank/полёт/ближний бой/поворот/разговор/animate_z/af_push/kick/ignore_obstacles/времена блокировки, привязка скриптовых переменных, физика, AAS, данные снаряда, частицы, свет вспышки, здоровье, болтовня, движение). При g_monsters == 0 ставит в очередь EV_Remove.
	void					Spawn( void );
	// [EN] HeardSound: declared in the original header but has no definition or call anywhere in this source tree (legacy/dead declaration); actual hearing is handled by Event_HeardSound/AlertEntity in AI scripts. / [RU] HeardSound: объявлен в оригинальном заголовке, но не имеет определения и вызовов в этом дереве (устаревшее/мёртвое объявление); реальный слух обрабатывается Event_HeardSound/AlertEntity в AI-скриптах.
	void					HeardSound( idEntity *ent, const char *action );
	// [EN] GetEnemy: returns the current enemy actor pointer or NULL (reads the safe enemy entity pointer). / [RU] GetEnemy: возвращает указатель на текущего врага-актора или NULL (безопасный указатель enemy).
	idActor					*GetEnemy( void ) const;
	// [EN] TalkTo: if talk_state == TALK_OK, sets talkTarget = actor and AI_TALK = (actor != NULL) so scripts start/stop a conversation; otherwise ignores the request. / [RU] TalkTo: если talk_state == TALK_OK, задаёт talkTarget = actor и AI_TALK = (actor != NULL), чтобы скрипты начали/остановили разговор; иначе запрос игнорируется.
	void					TalkTo( idActor *actor );
	// [EN] GetTalkState: returns TALK_NEVER when hidden, TALK_DEAD when was talkable and now AI_DEAD, otherwise the stored talk_state. / [RU] GetTalkState: возвращает TALK_NEVER если скрыт, TALK_DEAD если раньше мог говорить и теперь AI_DEAD, иначе сохранённый talk_state.
	talkState_t				GetTalkState( void ) const;

	// [EN] GetAimDir: computes a direction from firePos toward aimAtEnt (or predicted enemy position) that a projectile can use to hit; writes aimDir and returns true on success. Used by attack-position callbacks and launch/aim tests. / [RU] GetAimDir: вычисляет направление из firePos к aimAtEnt (или предсказанной позиции врага) для попадания снаряда; пишет aimDir и возвращает true при успехе. Используется колбэками позиций атаки и проверками прицеливания/запуска.
	bool					GetAimDir( const idVec3 &firePos, idEntity *aimAtEnt, const idEntity *ignore, idVec3 &aimDir ) const;

	// [EN] TouchedByFlashlight: if wakeOnFlashlight is set, calls Activate(flashlight_owner) - lets the player's flashlight wake/aggro some monsters. / [RU] TouchedByFlashlight: если включён wakeOnFlashlight, вызывает Activate(flashlight_owner) — фонарик игрока может разбудить/разозлить некоторых монстров.
	void					TouchedByFlashlight( idActor *flashlight_owner );

							// [EN] Existing comment translation: "Outputs a list of all monsters to the console." - List_f console command/static helper. / [RU] Перевод существующего комментария: «Выводит список всех монстров в консоль» — консольная команда/статический помощник List_f.
							// Outputs a list of all monsters to the console.
	// [EN] List_f: static console command callback that iterates active/idle monsters and prints their class, origin, state and target to the console (debug/diagnostic tool; no gameplay effect). / [RU] List_f: статический обработчик консольной команды — перебирает монстров и печатает их класс, позицию, состояние и цель в консоль (отладка/диагностика; на геймплей не влияет).
	static void				List_f( const idCmdArgs &args );

							// [EN] Existing comment translation: "Finds a path around dynamic obstacles." - describes FindPathAroundObstacles. / [RU] Перевод существующего комментария: «Находит путь в обход динамических препятствий» — описывает FindPathAroundObstacles.
							// Finds a path around dynamic obstacles.
	// [EN] FindPathAroundObstacles: builds a 2D path tree around dynamic obstacles (moveables, other monsters/AI entities near the line start->seekPos) using the AAS area and physics; fills obstaclePath_t (adjusted seekPos, first obstacle, start/seek obstacles and points outside them) and returns true if a way around exists. Used by GetMovePos/CheckObstacleAvoidance so monsters walk around crates/characters instead of getting stuck. / [RU] FindPathAroundObstacles: строит 2D-дерево пути вокруг динамических препятствий (moveable-объекты, другие монстры/сущности рядом с линией start->seekPos) по AAS-зоне и физике; заполняет obstaclePath_t (скорректированный seekPos, первое препятствие, препятствия на старте/цели и точки вне них) и возвращает true при наличии обхода. Используется GetMovePos/CheckObstacleAvoidance, чтобы монстры обходили ящики/персонажей, а не застревали.
	static bool				FindPathAroundObstacles( const idPhysics *physics, const idAAS *aas, const idEntity *ignore, const idVec3 &startPos, const idVec3 &seekPos, obstaclePath_t &path );
							// [EN] Existing comment translation: "Frees any nodes used for the dynamic obstacle avoidance." - describes FreeObstacleAvoidanceNodes. / [RU] Перевод существующего комментария: «Освобождает все узлы, использованные для динамического обхода препятствий» — описывает FreeObstacleAvoidanceNodes.
							// Frees any nodes used for the dynamic obstacle avoidance.
	// [EN] FreeObstacleAvoidanceNodes: shuts down the shared pathNodeAllocator allocator for obstacle avoidance path trees (frees cached nodes; called on level shutdown). / [RU] FreeObstacleAvoidanceNodes: завершает общий аллокатор pathNodeAllocator для деревьев обхода препятствий (освобождает узлы; вызывается при выгрузке уровня).
	static void				FreeObstacleAvoidanceNodes( void );
							// [EN] Existing comment translation: "Predicts movement, returns true if a stop event was triggered." - describes PredictPath. / [RU] Перевод существующего комментария: «Предсказывает движение, возвращает true, если сработало событие остановки» — описывает PredictPath.
							// Predicts movement, returns true if a stop event was triggered.
	// [EN] PredictPath: simulates movement of ent from start with velocity over totalTime in frameTime steps, tracing against the AAS/world for stopEvent flags (SE_BLOCKED, ledge, obstacle, fall, land) and filling predictedPath_t (endPos/time/velocity/normal/event/blockingEntity); returns true if a stop event fired. Used by AI scripts (canHitEnemyFromAnim, testChargeAttack, predictEnemyPos, GetJumpVelocity, test* events). / [RU] PredictPath: моделирует движение ent из start со скоростью velocity за totalTime шагами frameTime, проверяя по AAS/миру флаги stopEvent (SE_BLOCKED, обрыв, препятствие, падение, приземление) и заполняет predictedPath_t (endPos/время/скорость/нормаль/событие/blockingEntity); возвращает true при срабатывании остановки. Используется AI-скриптами (canHitEnemyFromAnim, testChargeAttack, predictEnemyPos, GetJumpVelocity, test*-события).
	static bool				PredictPath( const idEntity *ent, const idAAS *aas, const idVec3 &start, const idVec3 &velocity, int totalTime, int frameTime, int stopEvent, predictedPath_t &path );
							// [EN] Existing comment translation: "Return true if the trajectory of the clip model is collision free." - describes TestTrajectory. / [RU] Перевод существующего комментария: «Возвращает true, если траектория модели столкновений свободна» — описывает TestTrajectory.
							// Return true if the trajectory of the clip model is collision free.
	// [EN] TestTrajectory: traces a ballistic arc (start->end plus vertical zVel/gravity/time, bounded by max_height) with a clip model/mask and entities to ignore; returns true if the path is collision free (used by PredictTrajectory/jump checks). / [RU] TestTrajectory: трассирует баллистическую дугу (start->end плюс вертикальные zVel/гравитация/время с ограничением max_height) моделью столкновений/маской с игнорируемыми сущностями; возвращает true, если путь свободен (используется PredictTrajectory/проверками прыжков).
	static bool				TestTrajectory( const idVec3 &start, const idVec3 &end, float zVel, float gravity, float time, float max_height, const idClipModel *clip, int clipmask, const idEntity *ignore, const idEntity *targetEntity, int drawtime );
							// [EN] Existing comment translation: "Finds the best collision free trajectory for a clip model." - describes PredictTrajectory. / [RU] Перевод существующего комментария: «Находит лучшую свободную от столкновений траекторию для модели столкновений» — описывает PredictTrajectory.
							// Finds the best collision free trajectory for a clip model.
	// [EN] PredictTrajectory: searches for a launch direction from firePos so a projectile clip moving at projectileSpeed under projGravity can hit target; returns true and writes aimDir if a collision-free trajectory is found (uses TestTrajectory/iterative aim). Used for monster projectiles and jump/throw calculations. / [RU] PredictTrajectory: ищет направление запуска из firePos, при котором клип снаряда со скоростью projectileSpeed под гравитацией projGravity попадёт в target; при успехе возвращает true и пишет aimDir (через TestTrajectory/итеративное прицеливание). Используется для снарядов монстров и расчётов прыжков/бросков.
	static bool				PredictTrajectory( const idVec3 &firePos, const idVec3 &target, float projectileSpeed, const idVec3 &projGravity, const idClipModel *clip, int clipmask, float max_height, const idEntity *ignore, const idEntity *targetEntity, int drawtime, idVec3 &aimDir );

protected:
	// [EN] Existing section comment translation: "navigation" - AAS pathing and move-state fields below. / [RU] Перевод существующего комментария-раздела: «навигация» — поля AAS-пути и состояния движения ниже.
	// navigation
	// [EN] aas: pointer to the AAS navigation structure for this monster's movement class (walk/fly), or NULL until SetAAS(); all pathing uses it. / [RU] aas: указатель на структуру AAS-навигации класса движения монстра (ходьба/полёт) или NULL до SetAAS(); всё прокладывание пути идёт через неё.
	idAAS *					aas;
	// [EN] travelFlags: TFL_* travel flags (TFL_WALK|TFL_AIR, plus TFL_FLY for flyers) passed to AAS path queries. / [RU] travelFlags: флаги движения TFL_* (TFL_WALK|TFL_AIR, плюс TFL_FLY для летунов), передаваемые в запросы пути AAS.
	int						travelFlags;

	// [EN] move: current navigation state (command, destination, goal, path/obstacle, status). / [RU] move: текущее навигационное состояние (команда, цель, путь/препятствие, статус).
	idMoveState				move;
	// [EN] savedMove: snapshot of move saved by Event_SaveMove and replayed by Event_RestoreMove. / [RU] savedMove: снимок move, сохраняемый Event_SaveMove и воспроизводимый Event_RestoreMove.
	idMoveState				savedMove;

	// [EN] kickForce: force used to push moveable objects out of the way (KickObstacles; spawn arg kick_force). / [RU] kickForce: сила расталкивания подвижных объектов (KickObstacles; spawn-аргумент kick_force).
	float					kickForce;
	// [EN] ignore_obstacles: if true the monster does not avoid/push dynamic obstacles (spawn arg ignore_obstacles). / [RU] ignore_obstacles: если true, монстр не обходит/расталкивает динамические препятствия (spawn-аргумент ignore_obstacles).
	bool					ignore_obstacles;
	// [EN] blockedRadius: obstacle radius (spawn arg blockedRadius, default -1 = disabled) for obstacle-avoidance redirection. / [RU] blockedRadius: радиус препятствия (spawn-аргумент blockedRadius, по умолчанию -1 = отключён) для перенаправления при блокировке.
	float					blockedRadius;
	// [EN] blockedMoveTime: milliseconds of being blocked before the monster treats a move as failed (spawn arg blockedMoveTime). / [RU] blockedMoveTime: миллисекунды блокировки, после которых монстр считает перемещение неудачным (spawn-аргумент blockedMoveTime).
	int						blockedMoveTime;
	// [EN] blockedAttackTime: milliseconds of blocked attack movement before failing/giving up (spawn arg blockedAttackTime). / [RU] blockedAttackTime: миллисекунды блокировки движения при атаке до отказа/сдачи (spawn-аргумент blockedAttackTime).
	int						blockedAttackTime;

	// [EN] Existing section comment translation: "turning" - yaw/turning-rate fields below. / [RU] Перевод существующего комментария-раздела: «повороты» — поля рыскания/скорости поворота ниже.
	// turning
	// [EN] ideal_yaw: desired body yaw (degrees) that Turn() tries to reach. / [RU] ideal_yaw: желаемый yaw тела (градусы), к которому стремится Turn().
	float					ideal_yaw;
	// [EN] current_yaw: current body yaw (degrees) used to build viewAxis. / [RU] current_yaw: текущий yaw тела (градусы) для построения viewAxis.
	float					current_yaw;
	// [EN] turnRate: maximum turning rate in degrees/second (spawn arg turn_rate, default 360). / [RU] turnRate: максимальная скорость поворота в градусах/сек (spawn-аргумент turn_rate, по умолчанию 360).
	float					turnRate;
	// [EN] turnVel: current angular turn velocity accumulated by Turn(). / [RU] turnVel: текущая угловая скорость поворота, накопленная Turn().
	float					turnVel;
	// [EN] anim_turn_yaw: yaw recorded when an animation-driven turn started (Event_AnimTurn). / [RU] anim_turn_yaw: yaw, записанный при старте поворота анимацией (Event_AnimTurn).
	float					anim_turn_yaw;
	// [EN] anim_turn_amount: remaining/total angle used by animation turn blending. / [RU] anim_turn_amount: оставшийся/полный угол для смешивания поворота анимацией.
	float					anim_turn_amount;
	// [EN] anim_turn_angles: maximum angle allowed for the current animation turn. / [RU] anim_turn_angles: максимальный угол, разрешённый текущему анимационному повороту.
	float					anim_turn_angles;

	// [EN] Existing section comment translation: "physics" - monster physics object below. / [RU] Перевод существующего комментария-раздела: «физика» — физический объект монстра ниже.
	// physics
	// [EN] physicsObj: idPhysics_Monster physics body used by idAI (step/slide/anim/fly movement, clip model, gravity); set as the entity's physics in Spawn(). / [RU] physicsObj: физическое тело idPhysics_Monster, используемое idAI (шаг/скольжение/анимация/полёт, клип-модель, гравитация); назначается физикой сущности в Spawn().
	idPhysics_Monster		physicsObj;

	// [EN] Existing section comment translation: "flying" - flight parameters below. / [RU] Перевод существующего комментария-раздела: «полёт» — параметры полёта ниже.
	// flying
	// [EN] flyTiltJoint: joint handle tilted by roll/pitch while flying (spawn arg bone_flytilt). / [RU] flyTiltJoint: хэндл кости, наклоняемой креном/тангажом в полёте (spawn-аргумент bone_flytilt).
	jointHandle_t			flyTiltJoint;
	// [EN] fly_speed: target flying speed (spawn arg fly_speed, default 100). / [RU] fly_speed: целевая скорость полёта (spawn-аргумент fly_speed, по умолчанию 100).
	float					fly_speed;
	// [EN] fly_bob_strength: amplitude of vertical bobbing while hovering/flying (spawn arg fly_bob_strength). / [RU] fly_bob_strength: амплитуда вертикального покачивания при парении/полёте (spawn-аргумент fly_bob_strength).
	float					fly_bob_strength;
	// [EN] fly_bob_vert: vertical bob speed/scale factor for flying (spawn arg fly_bob_vert). / [RU] fly_bob_vert: коэффициент скорости/масштаба вертикального покачивания (spawn-аргумент fly_bob_vert).
	float					fly_bob_vert;
	// [EN] fly_bob_horz: horizontal bob speed/scale factor for flying (spawn arg fly_bob_horz). / [RU] fly_bob_horz: коэффициент скорости/масштаба горизонтального покачивания (spawn-аргумент fly_bob_horz).
	float					fly_bob_horz;
	// [EN] fly_offset: preferred vertical offset from the player's/target's view while flying (spawn arg fly_offset; original trailing comment "prefered offset from player's view"). / [RU] fly_offset: предпочитаемое вертикальное смещение от взгляда игрока/цели в полёте (spawn-аргумент fly_offset; оригинальный комментарий "prefered offset from player's view").
	int						fly_offset;					// prefered offset from player's view
	// [EN] fly_seek_scale: steering force scale used by Seek toward flying goals (spawn arg fly_seek_scale). / [RU] fly_seek_scale: масштаб силы наведения Seek к целям полёта (spawn-аргумент fly_seek_scale).
	float					fly_seek_scale;
	// [EN] fly_roll_scale: scale converting lateral velocity/acceleration into body roll angle (spawn arg fly_roll_scale). / [RU] fly_roll_scale: коэффициент перевода боковой скорости/ускорения в крен тела (spawn-аргумент fly_roll_scale).
	float					fly_roll_scale;
	// [EN] fly_roll_max: maximum roll angle in degrees while flying (spawn arg fly_roll_max). / [RU] fly_roll_max: максимальный угол крена в градусах в полёте (spawn-аргумент fly_roll_max).
	float					fly_roll_max;
	// [EN] fly_roll: current smoothed roll angle of the flying monster. / [RU] fly_roll: текущий сглаженный угол крена летающего монстра.
	float					fly_roll;
	// [EN] fly_pitch_scale: scale converting vertical velocity/acceleration into pitch angle (spawn arg fly_pitch_scale). / [RU] fly_pitch_scale: коэффициент перевода вертикальной скорости/ускорения в тангаж (spawn-аргумент fly_pitch_scale).
	float					fly_pitch_scale;
	// [EN] fly_pitch_max: maximum pitch angle in degrees while flying (spawn arg fly_pitch_max). / [RU] fly_pitch_max: максимальный угол тангажа в градусах в полёте (spawn-аргумент fly_pitch_max).
	float					fly_pitch_max;
	// [EN] fly_pitch: current smoothed pitch angle of the flying monster. / [RU] fly_pitch: текущий сглаженный угол тангажа летающего монстра.
	float					fly_pitch;

	// [EN] allowMove: disables any animation-driven movement while false (original trailing comment translated). / [RU] allowMove: запрещает любое движение через анимацию, пока false (перевод оригинального комментария).
	bool					allowMove;					// disables any animation movement
	// [EN] allowHiddenMovement: allows the character to keep moving/animating while hidden (original trailing comment translated; AI script event AllowHiddenMovement). / [RU] allowHiddenMovement: позволяет персонажу двигаться/анимироваться, оставаясь скрытым (перевод оригинального комментария; скриптовое событие AllowHiddenMovement).
	bool					allowHiddenMovement;		// allows character to still move around while hidden
	// [EN] disableGravity: disables gravity and allows vertical movement from animation (original trailing comment translated; spawn arg animate_z / events EnableGravity-DisableGravity). / [RU] disableGravity: отключает гравитацию и позволяет вертикальное движение анимацией (перевод оригинального комментария; spawn-аргумент animate_z / события EnableGravity-DisableGravity).
	bool					disableGravity;				// disables gravity and allows vertical movement by the animation
	// [EN] af_push_moveables: lets the monster's articulated figure push moveable objects (original trailing comment translated; spawn arg af_push_moveables; PushWithAF). / [RU] af_push_moveables: позволяет артикулированной фигуре монстра расталкивать подвижные объекты (перевод оригинального комментария; spawn-аргумент af_push_moveables; PushWithAF).
	bool					af_push_moveables;			// allow the articulated figure to push moveable objects

	// [EN] Existing section comment translation: "weapon/attack vars" - attack, melee and projectile parameters below. / [RU] Перевод существующего комментария-раздела: «переменные оружия/атаки» — параметры атаки, ближнего боя и снарядов ниже.
	// weapon/attack vars
	// [EN] lastHitCheckResult: cached result of the last line-of-sight hit test (canHitEnemy), reused within the same frame. / [RU] lastHitCheckResult: кэшированный результат прошлой проверки линии выстрела (canHitEnemy), переиспользуется в том же кадре.
	bool					lastHitCheckResult;
	// [EN] lastHitCheckTime: game time (ms) when lastHitCheckResult was computed (prevents duplicate traces per frame). / [RU] lastHitCheckTime: игровое время (мс), когда вычислен lastHitCheckResult (не даёт делать повторные трассы в кадре).
	int						lastHitCheckTime;
	// [EN] lastAttackTime: game time (ms) of the last attack action (used for attack timing/cooldowns). / [RU] lastAttackTime: игровое время (мс) последнего действия атаки (для таймингов/задержек атаки).
	int						lastAttackTime;
	// [EN] melee_range: reach in world units for melee attacks (spawn arg melee_range, default 64). / [RU] melee_range: дальность ближнего удара в единицах мира (spawn-аргумент melee_range, по умолчанию 64).
	float					melee_range;
	// [EN] projectile_height_to_distance_ratio: max height/distance ratio allowed for a thrown/launched projectile arc (spawn arg projectile_height_to_distance_ratio; original trailing comment translated). / [RU] projectile_height_to_distance_ratio: максимальное отношение высоты к дистанции для дуги брошенного/запущенного снаряда (spawn-аргумент projectile_height_to_distance_ratio; перевод оригинального комментария).
	float					projectile_height_to_distance_ratio;	// calculates the maximum height a projectile can be thrown
	// [EN] missileLaunchOffset: per-animation projectile launch offsets (local space), filled by CalculateAttackOffsets() from attack animation frames. / [RU] missileLaunchOffset: смещения точки запуска снаряда для каждой анимации (локально), заполняются CalculateAttackOffsets() по кадрам анимаций атаки.
	idList<idVec3>			missileLaunchOffset;

	// [EN] projectileDef: entityDef dictionary of this monster's projectile (spawn arg def_projectile), or NULL if none. / [RU] projectileDef: словарь entityDef снаряда монстра (spawn-аргумент def_projectile) или NULL, если снаряда нет.
	const idDict *			projectileDef;
	// [EN] projectileClipModel: lazily created (mutable) clip model matching the projectile bounds, used for trajectory/jump/trajectory tests; deleted in destructor. / [RU] projectileClipModel: лениво создаваемая (mutable) модель столкновений по габаритам снаряда для проверок траекторий/прыжков; удаляется в деструкторе.
	mutable idClipModel		*projectileClipModel;
	// [EN] projectileRadius: bounding radius of the projectile clip model (spawn measurement). / [RU] projectileRadius: радиус габаритов модели столкновений снаряда (измеряется в Spawn).
	float					projectileRadius;
	// [EN] projectileSpeed: length of the projectile's initial velocity vector. / [RU] projectileSpeed: длина вектора начальной скорости снаряда.
	float					projectileSpeed;
	// [EN] projectileVelocity: initial velocity vector of the projectile from projectileDef. / [RU] projectileVelocity: вектор начальной скорости снаряда из projectileDef.
	idVec3					projectileVelocity;
	// [EN] projectileGravity: gravity vector applied to the projectile from projectileDef. / [RU] projectileGravity: вектор гравитации снаряда из projectileDef.
	idVec3					projectileGravity;
	// [EN] projectile: safe pointer to the currently spawned/prepared idProjectile entity (launch/create/attack events). / [RU] projectile: безопасный указатель на текущую созданную/подготовленную сущность idProjectile (события launch/create/attack).
	idEntityPtr<idProjectile> projectile;
	// [EN] attack: name of the active attack/weapon animation or attack definition (BeginAttack/EndAttack). / [RU] attack: имя активной атаки/анимации оружия или определения атаки (BeginAttack/EndAttack).
	idStr					attack;

	// [EN] Existing section comment translation: "chatter/talking" - vocal chatter and NPC talk fields below. / [RU] Перевод существующего комментария-раздела: «болтовня/разговор» — поля вокализаций и разговоров NPC ниже.
	// chatter/talking
	// [EN] chat_snd: sound shader played for idle/combat chatter, or NULL if silent/hidden. / [RU] chat_snd: звуковой шейдер для болтовни (в бою/простое), или NULL если молчит/скрыт.
	const idSoundShader		*chat_snd;
	// [EN] chat_min: minimum delay in ms before the next chatter sound (spawn arg chatter_min/chatter_combat_min, seconds -> ms). / [RU] chat_min: минимальная задержка в мс до следующей болтовни (spawn-аргумент chatter_min/chatter_combat_min, секунды -> мс).
	int						chat_min;
	// [EN] chat_max: maximum delay in ms before the next chatter sound (spawn arg chatter_max/chatter_combat_max, seconds -> ms). / [RU] chat_max: максимальная задержка в мс до следующей болтовни (spawn-аргумент chatter_max/chatter_combat_max, секунды -> мс).
	int						chat_max;
	// [EN] chat_time: game time (ms) when the next chatter sound may play. / [RU] chat_time: игровое время (мс), когда можно проиграть следующую болтовню.
	int						chat_time;
	// [EN] talk_state: current talk availability (TALK_NEVER/TALK_OK/TALK_BUSY; GetTalkState maps dead/hidden to TALK_DEAD/TALK_NEVER). / [RU] talk_state: текущая доступность разговора (TALK_NEVER/TALK_OK/TALK_BUSY; GetTalkState превращает мёртвого/скрытого в TALK_DEAD/TALK_NEVER).
	talkState_t				talk_state;
	// [EN] talkTarget: safe pointer to the actor this NPC is talking to (set by TalkTo/Event_SetTalkTarget). / [RU] talkTarget: безопасный указатель на актёра, с которым говорит NPC (TalkTo/Event_SetTalkTarget).
	idEntityPtr<idActor>	talkTarget;

	// [EN] Existing section comment translation: "cinematics" - scripted animation sequence fields below. / [RU] Перевод существующего комментария-раздела: «катсцены» — поля сценарных анимационных последовательностей ниже.
	// cinematics
	// [EN] num_cinematics: number of cinematic animations (anim1..animN spawn args) played one per activation before hiding (spawn arg num_cinematics). / [RU] num_cinematics: число катсцен-анимаций (spawn-аргументы anim1..animN), проигрываемых по одной на активацию до скрытия (spawn-аргумент num_cinematics).
	int						num_cinematics;
	// [EN] current_cinematic: index of the next/current cinematic animation (0..num_cinematics; reset when finished). / [RU] current_cinematic: индекс следующей/текущей катсцен-анимации (0..num_cinematics; сбрасывается по завершении).
	int						current_cinematic;

	// [EN] allowJointMod: when true, IK/look-at joint controllers may rotate head/eye joints (disabled during cinematics; Event_SetJointMod). / [RU] allowJointMod: если true, IK/взглядовые контроллеры костей могут вращать голову/глаза (отключается в катсценах; Event_SetJointMod).
	bool					allowJointMod;
	// [EN] focusEntity: entity the monster currently looks at (LookAtEntity/LookAtEnemy; safe pointer). / [RU] focusEntity: сущность, на которую монстр сейчас смотрит (LookAtEntity/LookAtEnemy; безопасный указатель).
	idEntityPtr<idEntity>	focusEntity;
	// [EN] currentFocusPos: world position of the point being looked at, computed from focusEntity. / [RU] currentFocusPos: мировая точка, на которую смотрят, вычисляется из focusEntity.
	idVec3					currentFocusPos;
	// [EN] focusTime: game time (ms) until which the focus/look-at target remains valid. / [RU] focusTime: игровое время (мс), до которого цель взгляда остаётся активной.
	int						focusTime;
	// [EN] alignHeadTime: game time (ms) when the head began aligning to a new focus target. / [RU] alignHeadTime: игровое время (мс), когда голова начала выравниваться на новую цель взгляда.
	int						alignHeadTime;
	// [EN] forceAlignHeadTime: game time (ms) until which head alignment ignores normal smoothing/rates. / [RU] forceAlignHeadTime: игровое время (мс), до которого выравнивание головы идёт без обычного сглаживания/скоростей.
	int						forceAlignHeadTime;
	// [EN] eyeAng: current eye/eye-bone angles (pitch/yaw/roll) updated by focus controllers. / [RU] eyeAng: текущие углы глаз/глазной кости (pitch/yaw/roll), обновляются контроллерами взгляда.
	idAngles				eyeAng;
	// [EN] lookAng: current look-at angles applied to the look joints. / [RU] lookAng: текущие углы взгляда, применяемые к костям взгляда.
	idAngles				lookAng;
	// [EN] destLookAng: desired look-at angles toward the focus target, blended into lookAng. / [RU] destLookAng: желаемые углы взгляда на цель, смешиваются в lookAng.
	idAngles				destLookAng;
	// [EN] lookMin: minimum look angles (spawn arg look_min) limiting head/eye pitch/yaw. / [RU] lookMin: минимальные углы взгляда (spawn-аргумент look_min), ограничивают наклон/поворот головы и глаз.
	idAngles				lookMin;
	// [EN] lookMax: maximum look angles (spawn arg look_max). / [RU] lookMax: максимальные углы взгляда (spawn-аргумент look_max).
	idAngles				lookMax;
	// [EN] lookJoints: joint handles affected by look-at code (spawn args look_joint <name> <angles>); pairs with lookJointAngles. / [RU] lookJoints: хэндлы костей, на которые действует код взгляда (spawn-аргументы look_joint <имя> <углы>); в паре с lookJointAngles.
	idList<jointHandle_t>	lookJoints;
	// [EN] lookJointAngles: per-joint angle limits/scales for lookJoints (same order/index). / [RU] lookJointAngles: угловые пределы/масштабы для каждой кости lookJoints (в том же порядке/индексе).
	idList<idAngles>		lookJointAngles;
	// [EN] eyeVerticalOffset: vertical eye offset from head origin for focus calculations (spawn arg eye_verticle_offset). / [RU] eyeVerticalOffset: вертикальное смещение глаз от origin головы для расчёта взгляда (spawn-аргумент eye_verticle_offset).
	float					eyeVerticalOffset;
	// [EN] eyeHorizontalOffset: horizontal eye offset for focus calculations (spawn arg eye_horizontal_offset). / [RU] eyeHorizontalOffset: горизонтальное смещение глаз для расчёта взгляда (spawn-аргумент eye_horizontal_offset).
	float					eyeHorizontalOffset;
	// [EN] eyeFocusRate: interpolation speed of eyeAng toward the focus target (spawn arg eye_focus_rate). / [RU] eyeFocusRate: скорость интерполяции eyeAng к цели взгляда (spawn-аргумент eye_focus_rate).
	float					eyeFocusRate;
	// [EN] headFocusRate: interpolation speed of head/look joint angles toward the focus target (spawn arg head_focus_rate). / [RU] headFocusRate: скорость интерполяции углов головы/костей взгляда к цели (spawn-аргумент head_focus_rate).
	float					headFocusRate;
	// [EN] focusAlignTime: duration in ms for aligning the head to a new focus target (spawn arg focus_align_time, seconds -> ms). / [RU] focusAlignTime: длительность в мс выравнивания головы на новую цель (spawn-аргумент focus_align_time, секунды -> мс).
	int						focusAlignTime;

	// [EN] Existing section comment translation: "special fx" - shrivel, particles and muzzle flash effect fields below. / [RU] Перевод существующего комментария-раздела: «спецэффекты» — поля усыхания, частиц и вспышки ствола ниже.
	// special fx
	// [EN] shrivel_rate: rate of the shriveling/soul-leaving visual effect (0.001 / shrivel_time), used by Event_Shrivel. / [RU] shrivel_rate: скорость визуального эффекта усыхания/выхода души (0.001 / shrivel_time), используется Event_Shrivel.
	float					shrivel_rate;
	// [EN] shrivel_start: game time (ms) when the shrivel effect began. / [RU] shrivel_start: игровое время (мс), когда начался эффект усыхания.
	int						shrivel_start;

	// [EN] restartParticles: when true, smoke/particle emissions should be restarted on next update (original trailing comment translated). / [RU] restartParticles: если true, испускание дыма/частиц должно перезапуститься при следующем обновлении (перевод оригинального комментария).
	bool					restartParticles;			// should smoke emissions restart
	// [EN] useBoneAxis: if true effects (particles/muzzle) use the bone axis instead of the model axis (original trailing comment translated; spawn arg useBoneAxis). / [RU] useBoneAxis: если true, эффекты (частицы/вспышка) используют ось кости вместо оси модели (перевод оригинального комментария; spawn-аргумент useBoneAxis).
	bool					useBoneAxis;				// use the bone vs the model axis
	// [EN] particles: list of monster particle emitters (smoke, burn, etc.) with particle decl, timer and joint (original trailing comment: "particle data"). / [RU] particles: список эмиттеров частиц монстра (дым, горение и т.п.) с декларацией частиц, таймером и костью (оригинальный комментарий: "particle data").
	idList<particleEmitter_t> particles;				// particle data

	// [EN] worldMuzzleFlash: render light definition for the muzzle flash positioned on the world weapon bone (original trailing comment translated). / [RU] worldMuzzleFlash: описание света вспышки выстрела, размещаемого на кости оружия в мире (перевод оригинального комментария).
	renderLight_t			worldMuzzleFlash;			// positioned on world weapon bone
	// [EN] worldMuzzleFlashHandle: handle returned by gameRenderWorld->AddLightDef, or -1 when the light is not added. / [RU] worldMuzzleFlashHandle: хэндл от gameRenderWorld->AddLightDef или -1, когда свет не добавлен.
	int						worldMuzzleFlashHandle;
	// [EN] flashJointWorld: joint handle named "flash" where the world muzzle flash light is positioned. / [RU] flashJointWorld: хэндл кости с именем "flash", где размещается мировой свет вспышки.
	jointHandle_t			flashJointWorld;
	// [EN] muzzleFlashEnd: game time (ms) when the current muzzle flash expires. / [RU] muzzleFlashEnd: игровое время (мс), когда истекает текущая вспышка выстрела.
	int						muzzleFlashEnd;
	// [EN] flashTime: duration of a muzzle flash in ms (spawn arg flashTime, seconds -> ms; default 0.25s). / [RU] flashTime: длительность вспышки выстрела в мс (spawn-аргумент flashTime, секунды -> мс; по умолчанию 0.25с).
	int						flashTime;

	// [EN] Existing section comment translation: "joint controllers" - IK/look-at joint angle limits and focus joints below. / [RU] Перевод существующего комментария-раздела: «контроллеры костей» — ограничения углов и кости взгляда/ориентации ниже.
	// joint controllers
	// [EN] eyeMin: minimum eye turn angles (spawn arg eye_turn_min) clamping eyeAng. / [RU] eyeMin: минимальные углы поворота глаз (spawn-аргумент eye_turn_min), ограничивают eyeAng.
	idAngles				eyeMin;
	// [EN] eyeMax: maximum eye turn angles (spawn arg eye_turn_max). / [RU] eyeMax: максимальные углы поворота глаз (spawn-аргумент eye_turn_max).
	idAngles				eyeMax;
	// [EN] focusJoint: joint handle of the bone used to focus head/eyes (spawn arg bone_focus; may be on head entity). / [RU] focusJoint: хэндл кости для фокусировки головы/глаз (spawn-аргумент bone_focus; может быть на сущности головы).
	jointHandle_t			focusJoint;
	// [EN] orientationJoint: joint handle whose orientation defines the model's facing/aim orientation (spawn arg bone_orientation). / [RU] orientationJoint: хэндл кости, чья ориентация задаёт направление взгляда/лица модели (spawn-аргумент bone_orientation).
	jointHandle_t			orientationJoint;

	// [EN] Existing section comment translation: "enemy variables" - current enemy and last-seen enemy positions below. / [RU] Перевод существующего комментария-раздела: «переменные врага» — текущий враг и последние увиденные позиции врага ниже.
	// enemy variables
	// [EN] enemy: safe pointer to the current enemy actor (NULL = no enemy; SetEnemy/ClearEnemy). / [RU] enemy: безопасный указатель на текущего врага-актёра (NULL = нет врага; SetEnemy/ClearEnemy).
	idEntityPtr<idActor>	enemy;
	// [EN] lastVisibleEnemyPos: world position where the enemy was last actually visible. / [RU] lastVisibleEnemyPos: мировая позиция, где враг был последний раз реально виден.
	idVec3					lastVisibleEnemyPos;
	// [EN] lastVisibleEnemyEyeOffset: eye offset/position of the enemy at the last visual check (used for aiming at the eyes). / [RU] lastVisibleEnemyEyeOffset: смещение/позиция глаз врага при последней проверке видимости (для прицеливания в глаза).
	idVec3					lastVisibleEnemyEyeOffset;
	// [EN] lastVisibleReachableEnemyPos: last visible enemy position pushed into a reachable AAS area (for chasing targets off-mesh). / [RU] lastVisibleReachableEnemyPos: последняя видимая позиция врага, приведённая в достижимую AAS-зону (для погони за целями вне сетки).
	idVec3					lastVisibleReachableEnemyPos;
	// [EN] lastReachableEnemyPos: last known reachable position of the enemy used as fallback target when visibility is lost. / [RU] lastReachableEnemyPos: последняя известная достижимая позиция врага — запасная цель при потере видимости.
	idVec3					lastReachableEnemyPos;
	// [EN] wakeOnFlashlight: if true, being touched by the player's flashlight calls Activate() (TouchedByFlashlight). / [RU] wakeOnFlashlight: если true, касание фонарика игрока вызывает Activate() (TouchedByFlashlight).
	bool					wakeOnFlashlight;

	// [EN] Existing section comment translation: "script variables" - idScriptBool/idScriptFloat values linked to the monster's AI script below. / [RU] Перевод существующего комментария-раздела: «скриптовые переменные» — значения idScriptBool/idScriptFloat, связанные с AI-скриптом монстра, ниже.
	// script variables
	// [EN] AI_TALK: script bool, true while the NPC is talking to talkTarget (set by TalkTo/Event_SetTalkTarget). / [RU] AI_TALK: скриптовый bool, true пока NPC говорит с talkTarget (TalkTo/Event_SetTalkTarget).
	idScriptBool			AI_TALK;
	// [EN] AI_DAMAGE: script bool set true when the monster takes damage (Pain/Killed); scripts react to being hurt. / [RU] AI_DAMAGE: скриптовый bool, ставится true при получении урона (Pain/Killed); скрипты реагируют на ранение.
	idScriptBool			AI_DAMAGE;
	// [EN] AI_PAIN: script bool for pain reaction (set by Pain(); reset to false in Think after the script ran). / [RU] AI_PAIN: скриптовый bool реакции на боль (ставится Pain(); сбрасывается в false в Think после работы скрипта).
	idScriptBool			AI_PAIN;
	// [EN] AI_SPECIAL_DAMAGE: script float containing the inflictor's "special_damage" spawn value (0 if none, reset in Think); lets scripts trigger special reactions (e.g. specific death). / [RU] AI_SPECIAL_DAMAGE: скриптовый float со значением spawn-аргумента "special_damage" у источника урона (0 если нет, сбрасывается в Think); позволяет скриптам запускать особые реакции (например, особую смерть).
	idScriptFloat			AI_SPECIAL_DAMAGE;
	// [EN] AI_DEAD: script bool true when the monster is dead (set in Killed; reset by SetHealth event if revived). / [RU] AI_DEAD: скриптовый bool, true когда монстр мёртв (ставится в Killed; сбрасывается событием SetHealth при оживлении).
	idScriptBool			AI_DEAD;
	// [EN] AI_ENEMY_VISIBLE: script bool true when the current enemy is visible (seen by traces); cleared when hidden/lost. / [RU] AI_ENEMY_VISIBLE: скриптовый bool, true когда текущий враг видим (проверено трассами); сбрасывается при скрытии/потере.
	idScriptBool			AI_ENEMY_VISIBLE;
	// [EN] AI_ENEMY_IN_FOV: script bool true when the enemy is inside the monster's field-of-view cone (not only visible). / [RU] AI_ENEMY_IN_FOV: скриптовый bool, true когда враг внутри конуса обзора монстра (а не просто видим).
	idScriptBool			AI_ENEMY_IN_FOV;
	// [EN] AI_ENEMY_DEAD: script bool set true when the enemy dies (EnemyDead); reset on new enemy. / [RU] AI_ENEMY_DEAD: скриптовый bool, ставится true при смерти врага (EnemyDead); сбрасывается при новом враге.
	idScriptBool			AI_ENEMY_DEAD;
	// [EN] AI_MOVE_DONE: script bool true when the current movement command is finished/stopped. / [RU] AI_MOVE_DONE: скриптовый bool, true когда текущая команда движения завершена/остановлена.
	idScriptBool			AI_MOVE_DONE;
	// [EN] AI_ONGROUND: script bool true while the monster's physics is on the ground (updated in movement routines). / [RU] AI_ONGROUND: скриптовый bool, true пока физика монстра на земле (обновляется в процедурах движения).
	idScriptBool			AI_ONGROUND;
	// [EN] AI_ACTIVATED: script bool set true when the monster is activated by trigger/flashlight/sound (Activate). / [RU] AI_ACTIVATED: скриптовый bool, ставится true при активации монстра триггером/фонариком/звуком (Activate).
	idScriptBool			AI_ACTIVATED;
	// [EN] AI_FORWARD: script bool true while the monster is actively moving forward toward its goal. / [RU] AI_FORWARD: скриптовый bool, true пока монстр активно идёт вперёд к цели.
	idScriptBool			AI_FORWARD;
	// [EN] AI_JUMP: script bool set true by jump animation frame/events (AI_JumpFrame/Event_JumpFrame) to signal a jump. / [RU] AI_JUMP: скриптовый bool, ставится true кадром/событием прыжка анимации (AI_JumpFrame/Event_JumpFrame) для сигнала о прыжке.
	idScriptBool			AI_JUMP;
	// [EN] AI_ENEMY_REACHABLE: declared script bool, but never linked to the script object and never read/written anywhere in this tree (dead field). / [RU] AI_ENEMY_REACHABLE: объявленный скриптовый bool, но нигде не привязан к скриптовому объекту и не читается/пишется в этом дереве (мёртвое поле).
	idScriptBool			AI_ENEMY_REACHABLE;
	// [EN] AI_BLOCKED: script bool set true when movement is blocked/failsafe triggers. / [RU] AI_BLOCKED: скриптовый bool, ставится true при блокировке движения/срабатывании failsafe.
	idScriptBool			AI_BLOCKED;
	// [EN] AI_OBSTACLE_IN_PATH: script bool true when a dynamic obstacle prevents reaching the goal/needs avoidance. / [RU] AI_OBSTACLE_IN_PATH: скриптовый bool, true когда динамическое препятствие мешает дойти до цели/нужен обход.
	idScriptBool			AI_OBSTACLE_IN_PATH;
	// [EN] AI_DEST_UNREACHABLE: script bool true when the destination/goal has no path (kept until a reachable goal is found). / [RU] AI_DEST_UNREACHABLE: скриптовый bool, true когда у пункта назначения/цели нет пути (держится до нахождения достижимой цели).
	idScriptBool			AI_DEST_UNREACHABLE;
	// [EN] AI_HIT_ENEMY: script bool set true when a melee/projectile attack hits the enemy; cleared in UpdateAIScript each tick. / [RU] AI_HIT_ENEMY: скриптовый bool, ставится true при попадании ближней/снарядной атаки по врагу; сбрасывается в UpdateAIScript каждый тик.
	idScriptBool			AI_HIT_ENEMY;
	// [EN] AI_PUSHED: script bool set true when the monster is touched/pushed by another entity (Event_Touch); reset in Think. / [RU] AI_PUSHED: скриптовый bool, ставится true при касании/толчке другой сущностью (Event_Touch); сбрасывается в Think.
	idScriptBool			AI_PUSHED;

	// [EN] Existing section comment translation: "ai/ai.cpp" - declarations below are implemented in neo/game/ai/AI.cpp (navigation, movement, damage, turning, enemy management, attacks, effects, script state). / [RU] Перевод существующего комментария-раздела: «ai/ai.cpp» — объявления ниже реализованы в neo/game/ai/AI.cpp (навигация, движение, урон, повороты, управление врагом, атаки, эффекты, состояние скрипта).
	//
	// ai/ai.cpp
	//
	// [EN] SetAAS: reads spawn arg use_aas, looks up the AAS file via gameLocal.GetAAS(), validates the monster bounds, sets physics max step height; warns/errors if missing or too big. / [RU] SetAAS: читает spawn-аргумент use_aas, находит AAS-файл через gameLocal.GetAAS(), проверяет габариты монстра, задаёт макс. высоту шага физики; предупреждает/ошибается при отсутствии или несоответствии размеров.
	void					SetAAS( void );
	// [EN] DormantBegin: virtual override called when the monster becomes dormant (closed off from player): zeroes particle timers, removes itself from its enemy's enemyList, then calls idActor::DormantBegin. Original trailing comment translated: "called when entity becomes dormant". / [RU] DormantBegin: виртуальное переопределение при переходе монстра в спячку (закрыт от игрока): обнуляет таймеры частиц, убирает себя из enemyList врага, затем вызывает idActor::DormantBegin. Перевод оригинального комментария: «вызывается, когда сущность становится спящей».
	virtual	void			DormantBegin( void );	// called when entity becomes dormant
	// [EN] DormantEnd: virtual override called when the monster wakes from dormancy: re-adds enemyNode to its enemy's enemyList if it has an enemy, restarts particle timers, then calls idActor::DormantEnd. Original trailing comment translated: "called when entity wakes from being dormant". / [RU] DormantEnd: виртуальное переопределение при пробуждении монстра: возвращает enemyNode в enemyList врага, если враг есть, перезапускает таймеры частиц, затем вызывает idActor::DormantEnd. Перевод оригинального комментария: «вызывается, когда сущность просыпается от спячки».
	virtual	void			DormantEnd( void );		// called when entity wakes from being dormant
	// [EN] Think: main AI tick called every game frame while active: skips if dormant; clears dead enemy; applies view angles; handles cinematics, hidden monsters or dispatches movement by moveType (DeadMove/AnimMove/SlideMove/FlyMove/StaticMove); runs UpdateEnemyPosition/UpdateAIScript/PlayChatter/CheckBlink; clears pain/special damage/pushed flags; runs physics, PushWithAF, effects/particles/animation/visual updates. Drives all monster behavior seen by the player. / [RU] Think: главный тик ИИ каждый игровой кадр, пока активен: выход при спячке; сброс мёртвого врага; применение углов обзора; катсцены, скрытые монстры или выбор движения по moveType (DeadMove/AnimMove/SlideMove/FlyMove/StaticMove); UpdateEnemyPosition/UpdateAIScript/PlayChatter/CheckBlink; сброс флагов боли/особого урона/толчка; физика, PushWithAF, эффекты/частицы/анимация/визуал. Управляет всем поведением монстров, которое видит игрок.
	void					Think( void );
	// [EN] Activate: called by triggers, flashlight or touches: ignores dead monsters, resets dormant timer; if num_cinematics plays the next cinematic; else sets AI_ACTIVATED, picks activator (or local player) and if ReactionTo(player) has ATTACK_ON_ACTIVATE makes the player the enemy; in cinematic updates script/animation immediately. Wakes/aggros monsters for the player. / [RU] Activate: вызывается триггерами, фонариком или касанием: игнорирует мёртвых, сбрасывает таймер спячки; при num_cinematics запускает следующую катсцену; иначе ставит AI_ACTIVATED, выбирает активатора (или локального игрока) и при ATTACK_ON_ACTIVATE в ReactionTo(player) назначает игрока врагом; в катсцене сразу обновляет скрипт/анимацию. Будит/агрит монстров для игрока.
	void					Activate( idEntity *activator );
	// [EN] ReactionTo: returns ATTACK_* bitmask describing how this monster reacts to ent: ATTACK_IGNORE for hidden/non-actors/noclip players; for different team ATTACK_ON_SIGHT|ON_DAMAGE|ON_ACTIVATE (without ON_SIGHT if notarget); for same team lower-rank attacker only ATTACK_ON_DAMAGE; otherwise ATTACK_IGNORE. Decides who attacks the player and infighting. / [RU] ReactionTo: возвращает битовую маску ATTACK_*, описывающую реакцию монстра на ent: ATTACK_IGNORE для скрытых/не-актёров/noclip-игрока; для чужой команды ATTACK_ON_SIGHT|ON_DAMAGE|ON_ACTIVATE (без ON_SIGHT при notarget); для своей команды и меньшего ранга только ATTACK_ON_DAMAGE; иначе ATTACK_IGNORE. Определяет, кто нападает на игрока и междоусобицу.
	int						ReactionTo( const idEntity *ent );
	// [EN] CheckForEnemy: declared in the original header but never defined or called in this source tree (legacy/dead declaration); enemy detection uses Event_FindEnemy/Event_FindEnemyAI and UpdateEnemyPosition instead. / [RU] CheckForEnemy: объявлен в оригинальном заголовке, но не определён и не вызывается в этом дереве (устаревшее/мёртвое объявление); поиск врага идёт через Event_FindEnemy/Event_FindEnemyAI и UpdateEnemyPosition.
	bool					CheckForEnemy( void );
	// [EN] EnemyDead: clears the current enemy and sets AI_ENEMY_DEAD = true so scripts know the target died. / [RU] EnemyDead: очищает текущего врага и ставит AI_ENEMY_DEAD = true, чтобы скрипты знали о смерти цели.
	void					EnemyDead( void );
	// [EN] CanPlayChatterSounds: virtual override returning false if AI_DEAD or hidden; true if it has an enemy; otherwise false when spawn arg no_idle_chatter is set, else true. Controls whether idle/combat voice chatter is allowed. / [RU] CanPlayChatterSounds: виртуальное переопределение: false если AI_DEAD или скрыт; true при наличии врага; иначе false при spawn-аргументе no_idle_chatter, иначе true. Управляет разрешением болтовни в бою/простое.
	virtual bool			CanPlayChatterSounds( void ) const;
	// [EN] SetChatSound: chooses chatter sound and interval: hidden -> none; has enemy -> snd_chatter_combat with chatter_combat_min/max; idle and no no_idle_chatter -> snd_chatter with chatter_min/max; sets chat_time to now + random delay. Affects monster voice barks the player hears. / [RU] SetChatSound: выбирает звук и интервал болтовни: скрыт -> нет; есть враг -> snd_chatter_combat с chatter_combat_min/max; простой и без no_idle_chatter -> snd_chatter с chatter_min/max; ставит chat_time = сейчас + случайная задержка. Влияет на голосовые реплики монстров, которые слышит игрок.
	void					SetChatSound( void );
	// [EN] PlayChatter: if alive, has chat_snd and chat_time has passed, plays it on SND_CHANNEL_VOICE and schedules the next random chatter time. Gives occasional monster idle/combat growls to the player. / [RU] PlayChatter: если жив, есть chat_snd и chat_time наступил, проигрывает звук в SND_CHANNEL_VOICE и планирует следующий случайный момент болтовни. Даёт игроку периодические рыки/реплики монстров в бою и простое.
	void					PlayChatter( void );
	// [EN] Hide: virtual override hiding the monster: idActor::Hide, disables damage, clears physics contents/unlinks clip, stops ambient sound, refreshes chat sound, clears enemy visibility/FOV flags and stops movement. Makes teleported/dormant/cinematic monsters invisible and harmless. / [RU] Hide: виртуальное переопределение скрытия монстра: idActor::Hide, отключает урон, обнуляет contents физики/убирает клип из мира, останавливает фоновый звук, обновляет болтовню, сбрасывает флаги видимости/FOV врага и останавливает движение. Делает телепортированных/спящих/кинематографических монстров невидимыми и безвредными.
	virtual void			Hide( void );
	// [EN] Show: virtual override revealing the monster: idActor::Show, restores physics contents/clip link, restores takedamage (unless noDamage), chat sound and ambient sound. Reverses Hide for teleports, ambushes and cinematics. / [RU] Show: виртуальное переопределение показа монстра: idActor::Show, восстанавливает contents/привязку клипа физики, урон (если не noDamage), болтовню и фоновый звук. Обратно Hide для телепортов, засад и катсцен.
	virtual void			Show( void );
	// [EN] FirstVisiblePointOnPath: without AAS or areas returns origin; if same area or origin already visible returns origin; otherwise advances up to 10 AAS reachability steps toward target and returns the first point visible from the monster, target if reachable without further reach nodes, or origin as fallback. Used to pick a visible aim/observation point along a route. / [RU] FirstVisiblePointOnPath: без AAS/зон возвращает origin; в той же зоне или если origin уже виден возвращает origin; иначе проходит до 10 шагов AAS-достижимости к цели и возвращает первую видимую монстру точку, target если достижимость закончилась, либо origin. Используется для выбора видимой точки прицеливания/наблюдения на маршруте.
	idVec3					FirstVisiblePointOnPath( const idVec3 origin, const idVec3 &target, int travelFlags ) const;
	// [EN] CalculateAttackOffsets: scans every model animation's frame commands for attack/projectile launch frames and fills missileLaunchOffset[anim] so projectiles and "can hit" checks start from the right joint offset. Affects where monster projectiles appear and hit. / [RU] CalculateAttackOffsets: сканирует команды кадров всех анимаций модели на кадры запуска снаряда и заполняет missileLaunchOffset[anim], чтобы снаряды и проверки «может попасть» стартовали с правильного смещения кости. Влияет на точку появления/попадания снарядов.
	void					CalculateAttackOffsets( void );
	// [EN] PlayCinematic: advances num_cinematics scripted animations: if all played, optionally hides the monster, activates targets with local player, clears neverDormant; otherwise shows it, sets current_cinematic++, disables joint mods/eye focus, plays animN torso animation, forces animation/physics/visual updates and sets neverDormant. Drives scripted monster appearances in intros/events. / [RU] PlayCinematic: проигрывает сценарные анимации num_cinematics: если все сыграны — при необходимости скрывает монстра, активирует targets локальным игроком, сбрасывает neverDormant; иначе показывает его, увеличивает current_cinematic, отключает joint mods/фокус глаз, запускает анимацию animN на торсе, принудительно обновляет анимацию/физику/визуал и ставит neverDormant. Обеспечивает сценарные появления монстров во вступлении/событиях.
	void					PlayCinematic( void );

	// [EN] Existing section comment translation: "movement" - per-move-type movement helpers below. / [RU] Перевод существующего комментария-раздела: «движение» — помощники движения по типам перемещения ниже.
	// movement
	// [EN] ApplyImpulse: virtual override applying a physics impulse to a monster; ignores impulses for MOVETYPE_STATIC and MOVETYPE_SLIDE monsters (so Sabaoth/static monsters are not knocked off their path), otherwise forwards to idActor::ApplyImpulse. Determines whether explosives/attacks push monsters. / [RU] ApplyImpulse: виртуальное переопределение импульса физики монстра; игнорирует импульсы для MOVETYPE_STATIC и MOVETYPE_SLIDE (чтобы Sabaoth/неподвижных не сбивало с пути), иначе вызывает idActor::ApplyImpulse. Определяет, отбрасывают ли взрывы/атаки монстров.
	virtual void			ApplyImpulse( idEntity *ent, int id, const idVec3 &point, const idVec3 &impulse );
	// [EN] GetMoveDelta: computes the world-space movement delta produced by the current animation frame (animator.GetDelta), rotates it by axis, compensates modelOffset pivot rotation and transforms by the physics gravity axis. Used by AnimMove to translate monsters along walk animations. / [RU] GetMoveDelta: вычисляет мировое смещение от текущего кадра анимации (animator.GetDelta), поворачивает по axis, компенсирует поворот пивота modelOffset и переводит в систему гравитации физики. Используется AnimMove для перемещения монстров по анимации ходьбы.
	void					GetMoveDelta( const idMat3 &oldaxis, const idMat3 &axis, idVec3 &delta );
	// [EN] CheckObstacleAvoidance: calls FindPathAroundObstacles for goalPos and, if an obstacle is in the way, adjusts newPos to a point outside obstacles and records move.obstacle/block timers; lets monsters walk around crates/characters. / [RU] CheckObstacleAvoidance: вызывает FindPathAroundObstacles для goalPos и при препятствии на пути корректирует newPos на точку вне препятствий и фиксирует move.obstacle/таймеры блокировки; позволяет монстрам обходить ящики/персонажей.
	void					CheckObstacleAvoidance( const idVec3 &goalPos, idVec3 &newPos );
	// [EN] DeadMove: movement update for MOVETYPE_DEAD monsters (dead body physics/animation continuation after death). / [RU] DeadMove: обновление движения мёртвых монстров MOVETYPE_DEAD (физика/анимация тела после смерти).
	void					DeadMove( void );
	// [EN] AnimMove: main movement update for MOVETYPE_ANIM monsters: follows AAS path/goal, turns, steps along animation delta while allowMove is true, handles blocked/stuck cases and attacks; drives walking monsters like zombies/imps/hellknights. / [RU] AnimMove: основное обновление движения монстров MOVETYPE_ANIM: идёт по AAS-пути/цели, поворачивается, шагает по дельте анимации пока allowMove, обрабатывает блокировки/застревание и атаки; двигает ходячих монстров (зомби/импы/рыцари ада).
	void					AnimMove( void );
	// [EN] SlideMove: velocity-based movement update for MOVETYPE_SLIDE monsters (e.g. charging or sliding monsters): steers linear velocity toward goal, handles gravity/obstacles. / [RU] SlideMove: обновление движения по скорости для монстров MOVETYPE_SLIDE (например, несущихся/скользящих): направляет линейную скорость к цели, учитывает гравитацию/препятствия.
	void					SlideMove( void );
	// [EN] AdjustFlyingAngles: computes/updates flying body tilt (roll/pitch and flyTiltJoint angles) based on velocity and limits. / [RU] AdjustFlyingAngles: вычисляет/обновляет наклон тела в полёте (крен/тангаж и углы flyTiltJoint) по скорости и ограничениям.
	void					AdjustFlyingAngles( void );
	// [EN] AddFlyBob: adds sinusoidal vertical/horizontal bobbing velocity (fly_bob_strength/vert/horz) to flying velocity for hovering motion. / [RU] AddFlyBob: добавляет синусоидальное вертикальное/горизонтальное покачивание (fly_bob_strength/vert/horz) к скорости полёта для парения.
	void					AddFlyBob( idVec3 &vel );
	// [EN] AdjustFlyHeight: steers vertical velocity so the flyer stays fly_offset above the goal height (default fly_offset or DEFAULT_FLY_OFFSET). / [RU] AdjustFlyHeight: управляет вертикальной скоростью, чтобы летун держался на fly_offset выше высоты цели (fly_offset или DEFAULT_FLY_OFFSET).
	void					AdjustFlyHeight( idVec3 &vel, const idVec3 &goalPos );
	// [EN] FlySeekGoal: steers flying velocity toward goalPos using Seek with AI_SEEK_PREDICTION and fly_seek_scale. / [RU] FlySeekGoal: направляет скорость полёта к goalPos через Seek с AI_SEEK_PREDICTION и fly_seek_scale.
	void					FlySeekGoal( idVec3 &vel, idVec3 &goalPos );
	// [EN] AdjustFlySpeed: damps/limits flying velocity to fly_speed and applies fly damping. / [RU] AdjustFlySpeed: гасит/ограничивает скорость полёта значением fly_speed и применяет демпфирование.
	void					AdjustFlySpeed( idVec3 &vel );
	// [EN] FlyTurn: adjusts flying monster facing/turn velocity toward ideal_yaw (turn rate limited). / [RU] FlyTurn: поворачивает летающего монстра/его угловую скорость к ideal_yaw (с ограничением скорости поворота).
	void					FlyTurn( void );
	// [EN] FlyMove: main movement update for MOVETYPE_FLY monsters: gets move goal, seeks, adjusts height/speed/bob/turn/angles, moves physics and triggers flight attacks; drives flying monsters like cherubs. / [RU] FlyMove: основное обновление движения монстров MOVETYPE_FLY: получает цель, наводится, корректирует высоту/скорость/покачивание/поворот/углы, двигает физику и запускает атаки в полёте; двигает летающих монстров (херувимы).
	void					FlyMove( void );
	// [EN] StaticMove: movement update for MOVETYPE_STATIC monsters: keeps position fixed, only turns toward enemy/goal and handles attacks/timers. / [RU] StaticMove: обновление неподвижных монстров MOVETYPE_STATIC: позиция фиксирована, только поворот к врагу/цели и обработка атак/таймеров.
	void					StaticMove( void );

	// [EN] Existing section comment translation: "damage" - Pain/Killed virtual overrides below. / [RU] Перевод существующего комментария-раздела: «урон» — виртуальные переопределения Pain/Killed ниже.
	// damage
	// [EN] Pain: virtual damage reaction: runs idActor::Pain and sets AI_PAIN/AI_DAMAGE/AI_SPECIAL_DAMAGE from inflictor->spawnArgs "special_damage", returns whether pain was triggered. Wakes the AI/plays pain reaction when the player hurts it. / [RU] Pain: виртуальная реакция на урон: вызывает idActor::Pain и ставит AI_PAIN/AI_DAMAGE/AI_SPECIAL_DAMAGE из "special_damage" в spawnArgs источника, возвращает признак боли. Будит ИИ/запускает реакцию на ранение игроком.
	virtual bool			Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	// [EN] Killed: virtual death handler: idActor::Killed plus AI state (AI_DEAD=true, AI_PAIN/AI_DAMAGE, special damage, stops movement, drops/ragdoll/af rest, hides/noDamage rules, alerts enemies etc.); handles how the monster dies for the player. / [RU] Killed: виртуальный обработчик смерти: idActor::Killed плюс состояние ИИ (AI_DEAD=true, AI_PAIN/AI_DAMAGE, особый урон, остановка движения, ragdoll/af rest и т.п.); определяет, как монстр умирает для игрока.
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );

	// [EN] Existing section comment translation: "navigation" - AAS pathing, obstacle and move-goal helpers below. / [RU] Перевод существующего комментария-раздела: «навигация» — помощники AAS-пути, препятствий и целей движения ниже.
	// navigation
	// [EN] KickObstacles: traces a volume in direction dir from the monster and applies kickForce impulses to nearby moveable entities (alwaysKick is always pushed) to clear its path. Lets monsters shove crates/barrels out of the way. / [RU] KickObstacles: трассирует объём по направлению dir от монстра и применяет импульсы kickForce к nearby moveable-сущностям (alwaysKick толкается всегда), освобождая путь. Позволяет монстрам отпихивать ящики/бочки.
	void					KickObstacles( const idVec3 &dir, float force, idEntity *alwaysKick );
	// [EN] ReachedPos: tests whether monster bounds (tolerance depends on moveType/moveCommand) contain/reach pos; returns true when the move destination counts as reached. / [RU] ReachedPos: проверяет, содержат/достигают ли габариты монстра (допуск зависит от moveType/moveCommand) точку pos; true когда цель движения считается достигнутой.
	bool					ReachedPos( const idVec3 &pos, const moveCommand_t moveCommand ) const;
	// [EN] TravelDistance: returns approximate AAS travel time/distance from start to end (RouteToGoalArea travelTime), straight-line 2D distance when no AAS or same area, or -1 if a position is unreachable. Used by distance script events/timing. / [RU] TravelDistance: возвращает примерное время/дистанцию пути AAS от start до end (travelTime из RouteToGoalArea), прямую 2D-дистанцию без AAS или в той же зоне, либо -1 если цель недостижима. Используется событиями дистанции/таймингами.
	float					TravelDistance( const idVec3 &start, const idVec3 &end ) const;
	// [EN] PointReachableAreaNum: returns the AAS area number containing pos (with bounds scaled by boundsScale, default 2.0) for walk/fly reachability, or 0 if none. / [RU] PointReachableAreaNum: возвращает номер AAS-зоны, содержащей pos (с габаритами, умноженными на boundsScale, по умолчанию 2.0), для ходьбы/полёта, либо 0 если нет.
	int						PointReachableAreaNum( const idVec3 &pos, const float boundsScale = 2.0f ) const;
	// [EN] PathToGoal: pushes origin/goal into their AAS areas and computes aasPath_t via aas->FlyPathToGoal or WalkPathToGoal using travelFlags; returns false if no AAS/areas. Core path step for monster movement. / [RU] PathToGoal: приводит origin/цель в их AAS-зоны и вычисляет aasPath_t через aas->FlyPathToGoal или WalkPathToGoal с travelFlags; false если нет AAS/зон. Основной шаг пути для движения монстра.
	bool					PathToGoal( aasPath_t &path, int areaNum, const idVec3 &origin, int goalAreaNum, const idVec3 &goalOrigin ) const;
	// [EN] DrawRoute: debug-only visualization of the current AAS plan using aas->ShowWalkPath/ShowFlyPath for real move commands (not none/wander/face/direct); no gameplay effect. / [RU] DrawRoute: отладочная визуализация текущего AAS-плана через aas->ShowWalkPath/ShowFlyPath для реальных команд движения (кроме none/wander/face/direct); на геймплей не влияет.
	void					DrawRoute( void ) const;
	// [EN] GetMovePos: computes the next world position seekPos toward the current move destination/goal using AAS/path/obstacle checks; returns true if a seek point exists. Drives every movement type. / [RU] GetMovePos: вычисляет следующую мировую точку seekPos к текущей цели движения через AAS/путь/проверки препятствий; возвращает true если точка есть. Управляет всеми типами движения.
	bool					GetMovePos( idVec3 &seekPos );
	// [EN] MoveDone: returns true when no move command is active (move.moveCommand == MOVE_NONE). / [RU] MoveDone: возвращает true, когда нет активной команды движения (move.moveCommand == MOVE_NONE).
	bool					MoveDone( void ) const;
	// [EN] EntityCanSeePos: performs visibility/LOS test from actor (its eyes/position) to world position pos (traces/clip mask), returns true if visible. Used for enemy visibility and attack checks. / [RU] EntityCanSeePos: проверяет видимость/линию обзора от actor (глаз/позиции) к мировой точке pos (трассы/маска), возвращает true если видно. Используется для видимости врага и проверок атаки.
	bool					EntityCanSeePos( idActor *actor, const idVec3 &actorOrigin, const idVec3 &pos );
	// [EN] BlockedFailSafe: fallback when the monster has been stuck/blocked too long: sets AI_BLOCKED, stops/resets or changes the move/obstacle reaction so monsters do not freeze forever. / [RU] BlockedFailSafe: запасной выход, когда монстр слишком долго застрял/заблокирован: ставит AI_BLOCKED, останавливает/сбрасывает или меняет реакцию на препятствие, чтобы монстры не застревали навсегда.
	void					BlockedFailSafe( void );

	// [EN] Existing section comment translation: "movement control" - commands that start/stop monster movement below. / [RU] Перевод существующего комментария-раздела: «управление движением» — команды запуска/остановки движения монстра ниже.
	// movement control
	// [EN] StopMove: resets current movement: sets AI_MOVE_DONE=true, AI_FORWARD=false, moveCommand=MOVE_NONE, stores given moveStatus, clears goal/toArea/dest/duration/range/speed/anim and unreachable/obstacle/blocked flags, updates timers. / [RU] StopMove: сбрасывает текущее движение: AI_MOVE_DONE=true, AI_FORWARD=false, moveCommand=MOVE_NONE, сохраняет заданный moveStatus, очищает цель/зону/точку/длительность/range/скорость/анимацию и флаги недостижимости/препятствия/блокировки, обновляет таймеры.
	void					StopMove( moveStatus_t status );
	// [EN] FaceEnemy: if an enemy exists, turns toward its last visible position and sets MOVE_FACE_ENEMY with MOVE_STATUS_WAITING; returns false if no enemy. Keeps the monster facing the player. / [RU] FaceEnemy: при наличии врага поворачивается к его последней видимой позиции и ставит MOVE_FACE_ENEMY с MOVE_STATUS_WAITING; false если врага нет. Держит монстра лицом к игроку.
	bool					FaceEnemy( void );
	// [EN] FaceEntity: sets MOVE_FACE_ENTITY toward the origin of ent, turning toward it; returns false if ent is NULL. / [RU] FaceEntity: ставит MOVE_FACE_ENTITY к origin сущности ent и поворачивается к ней; false если ent == NULL.
	bool					FaceEntity( idEntity *ent );
	// [EN] DirectMoveToPosition: sets MOVE_TO_POSITION_DIRECT toward pos (without AAS path; flyers get linear velocity directly); returns true if already reached. / [RU] DirectMoveToPosition: ставит MOVE_TO_POSITION_DIRECT к pos (без AAS-пути; летуны сразу получают линейную скорость); true если уже на месте.
	bool					DirectMoveToPosition( const idVec3 &pos );
	// [EN] MoveToEnemyHeight: sets a move to reach the enemy's height/attack level (especially flying/jumping monsters). / [RU] MoveToEnemyHeight: команда движения на высоту врага/уровень атаки (особенно для летающих/прыгающих монстров).
	bool					MoveToEnemyHeight( void );
	// [EN] MoveOutOfRange: moves away from entity until farther than range units; returns true if command started. Used by ranged monsters to keep distance. / [RU] MoveOutOfRange: отходит от сущности, пока дистанция не станет больше range; true если команда запущена. Используется стреляющими монстрами для сохранения дистанции.
	bool					MoveOutOfRange( idEntity *entity, float range );
	// [EN] MoveToAttackPosition: selects an AAS attack spot for ent using idAASFindAttackPosition with attack_anim and moves there; sets MOVE_TO_ATTACK_POSITION; returns false if no spot found. Positions ranged monsters where they can hit the player. / [RU] MoveToAttackPosition: выбирает AAS-точку атаки для ent через idAASFindAttackPosition с attack_anim и идёт туда; ставит MOVE_TO_ATTACK_POSITION; false если место не найдено. Ставит стреляющих монстров туда, откуда они могут достать игрока.
	bool					MoveToAttackPosition( idEntity *ent, int attack_anim );
	// [EN] MoveToEnemy: starts MOVE_TO_ENEMY toward the current enemy (or stops with DEST_NOT_FOUND if none); returns true if started. Main chase command against the player. / [RU] MoveToEnemy: запускает MOVE_TO_ENEMY к текущему врагу (или StopMove с DEST_NOT_FOUND если врага нет); true если запущено. Основная команда преследования игрока.
	bool					MoveToEnemy( void );
	// [EN] MoveToEntity: starts MOVE_TO_ENTITY to goalEntity ent, caching its origin; returns false on NULL/no path. Used by scripts to walk monsters to objects/patrol points. / [RU] MoveToEntity: запускает MOVE_TO_ENTITY к goalEntity ent с кэшированием origin; false при NULL/нет пути. Используется скриптами для подхода монстров к объектам/точкам патруля.
	bool					MoveToEntity( idEntity *ent );
	// [EN] MoveToPosition: starts MOVE_TO_POSITION to world point pos using AAS pathing; returns false if point unreachable; AI_DEST_UNREACHABLE set on failure. Used for scripted movement/patrols. / [RU] MoveToPosition: запускает MOVE_TO_POSITION к мировой точке pos через AAS-путь; false если точка недостижима; при ошибке ставится AI_DEST_UNREACHABLE. Используется для сценарного движения/патрулирования.
	bool					MoveToPosition( const idVec3 &pos );
	// [EN] MoveToCover: finds a hiding AAS area for entity using idAASFindCover around pos (hide from pos) and starts MOVE_TO_COVER; returns false if none. Lets monsters take cover from the player. / [RU] MoveToCover: находит AAS-зону укрытия для entity через idAASFindCover вокруг pos (спрятаться от pos) и запускает MOVE_TO_COVER; false если нет. Позволяет монстрам прятаться от игрока.
	bool					MoveToCover( idEntity *entity, const idVec3 &pos );
	// [EN] SlideToPosition: starts MOVE_SLIDE_TO_POSITION with destination pos and duration time (ms) for sliding monsters; returns true if started. / [RU] SlideToPosition: запускает MOVE_SLIDE_TO_POSITION с целью pos и длительностью time (мс) для скользящих монстров; true если запущено.
	bool					SlideToPosition( const idVec3 &pos, float time );
	// [EN] WanderAround: starts MOVE_WANDER: picks a point 256 units ahead along viewAxis, calls NewWanderDir to select a valid random direction, sets MOVE_WANDER/status/speed; returns false if no wander direction exists. Gives idle monsters patrol-like wandering. / [RU] WanderAround: запускает MOVE_WANDER: выбирает точку в 256 единицах вперёд по viewAxis, через NewWanderDir выбирает допустимое случайное направление, ставит MOVE_WANDER/статус/скорость; false если направления нет. Даёт простаивающим монстрам подобие патрулирования.
	bool					WanderAround( void );
	// [EN] StepDirection: tests whether the monster can move in world yaw `dir` by updating wander yaw/moveDir and running PredictPath (including special fly climb/descend logic); returns true if the step is free or blocked by the goal entity. Used by NewWanderDir. / [RU] StepDirection: проверяет, может ли монстр шагнуть в мировом направлении `dir`: задаёт wander yaw/moveDir и запускает PredictPath (с особой логикой подъёма/спуска для летунов); true если шаг свободен или упирается в цель. Используется NewWanderDir.
	bool					StepDirection( float dir );
	// [EN] NewWanderDir: chooses a wander direction (one of cardinal directions relative to dest, avoiding straight back/turnaround with randomness) and stores it in move.wanderYaw/moveDir; returns false if no valid direction; sets nextWanderTime. / [RU] NewWanderDir: выбирает направление блуждания (одно из кардинальных относительно dest, избегая разворота назад со случайностью) и пишет в move.wanderYaw/moveDir; false если направлений нет; ставит nextWanderTime.
	bool					NewWanderDir( const idVec3 &dest );

	// [EN] Existing section comment translation: "effects" - particle spawning helpers below. / [RU] Перевод существующего комментария-раздела: «эффекты» — помощники создания частиц ниже.
	// effects
	// [EN] SpawnParticlesOnJoint: resolves particleName via declManager, finds jointName joint handle (or INVALID_JOINT with warning), stores decl/time/joint in pe and returns the particle decl (NULL if not found). / [RU] SpawnParticlesOnJoint: находит декларацию частиц particleName через declManager, получает хэндл кости jointName (или INVALID_JOINT с предупреждением), пишет декларацию/время/кость в pe и возвращает декларацию (NULL если не найдена).
	const idDeclParticle	*SpawnParticlesOnJoint( particleEmitter_t &pe, const char *particleName, const char *jointName );
	// [EN] SpawnParticles: reads all particle spawn args under keyName (e.g. smokeParticleSystem) from spawnArgs, appends emitters to particles (clearing first) and initializes them. Creates monster smoke/fire effects. / [RU] SpawnParticles: читает все spawn-аргументы частиц с ключом keyName (например smokeParticleSystem) из spawnArgs, добавляет эмиттеры в particles (предварительно очистив) и инициализирует их. Создаёт дым/огонь монстра.
	void					SpawnParticles( const char *keyName );
	// [EN] ParticlesActive: returns true if any particle emitter is currently active (used to keep particle think active). / [RU] ParticlesActive: возвращает true, если сейчас активен хотя бы один эмиттер частиц (чтобы не отключать обновление частиц).
	bool					ParticlesActive( void );

	// [EN] Existing section comment translation: "turning" - facing/turn helpers below. / [RU] Перевод существующего комментария-раздела: «повороты» — помощники направления/поворота ниже.
	// turning
	// [EN] FacingIdeal: returns true if current_yaw is already aligned with ideal_yaw within angular tolerance. / [RU] FacingIdeal: возвращает true, если current_yaw уже совпадает с ideal_yaw в пределах углового допуска.
	bool					FacingIdeal( void );
	// [EN] Turn: updates turnVel toward the angle difference ideal_yaw - current_yaw using AI_TURN_SCALE, limits by turnRate, advances current_yaw and viewAxis; handles animation turn contribution. Turns monsters toward their target. / [RU] Turn: обновляет turnVel к разнице ideal_yaw - current_yaw с AI_TURN_SCALE, ограничивает turnRate, двигает current_yaw и viewAxis; учитывает анимационный поворот. Поворачивает монстров к цели.
	void					Turn( void );
	// [EN] TurnToward(float yaw): sets ideal_yaw to the normalized given yaw (so Turn() rotates toward that absolute facing). / [RU] TurnToward(float yaw): задаёт ideal_yaw нормализованным значением yaw (чтобы Turn() повернул к этому абсолютному направлению).
	bool					TurnToward( float yaw );
	// [EN] TurnToward(const idVec3 &pos): computes yaw toward world point pos (gravity-aware horizontal direction) and calls TurnToward(yaw). / [RU] TurnToward(const idVec3 &pos): вычисляет yaw к мировой точке pos (горизонтальное направление с учётом гравитации) и вызывает TurnToward(yaw).
	bool					TurnToward( const idVec3 &pos );

	// [EN] Existing section comment translation: "enemy management" - enemy tracking helpers below. / [RU] Перевод существующего комментария-раздела: «управление врагом» — помощники отслеживания врага ниже.
	// enemy management
	// [EN] ClearEnemy: stops MOVE_TO_ENEMY if active, removes enemyNode from the enemy's enemyList, clears enemy pointer, sets AI_ENEMY_IN_FOV/AI_ENEMY_VISIBLE false, AI_ENEMY_DEAD true, refreshes chat sound; stops the monster treating the player as a target. / [RU] ClearEnemy: останавливает MOVE_TO_ENEMY при активности, убирает enemyNode из enemyList врага, очищает указатель enemy, ставит AI_ENEMY_IN_FOV/AI_ENEMY_VISIBLE в false, AI_ENEMY_DEAD в true, обновляет болтовню; монстр перестаёт видеть цель в игроке.
	void					ClearEnemy( void );
	// [EN] EnemyPositionValid: returns true if enemy exists and (AI_ENEMY_VISIBLE or line from eye to lastVisibleEnemyPos+eyeOffset is blocked so the old position cannot be disproved); false if enemy missing and last spot is in clear view. Decides whether last known enemy position is trustworthy. / [RU] EnemyPositionValid: true если враг есть и (AI_ENEMY_VISIBLE или линия от глаз к lastVisibleEnemyPos+eyeOffset перекрыта, т.е. старую позицию нельзя опровергнуть); false если врага нет и последняя точка на виду. Решает, можно ли доверять последней известной позиции врага.
	bool					EnemyPositionValid( void ) const;
	// [EN] SetEnemyPosition: computes cached enemy positions (lastVisibleEnemyPos, eye offset, reachable AAS spots) for the current enemy using its eye/origin and traces/AAS location. / [RU] SetEnemyPosition: вычисляет кэшированные позиции врага (lastVisibleEnemyPos, смещение глаз, достижимые AAS-точки) для текущего врага по его глазам/origin и трассам/AAS-локации.
	void					SetEnemyPosition( void );
	// [EN] UpdateEnemyPosition: called each Think tick: checks if the enemy is visible/in FOV (CanSee), updates lastVisibleEnemyPos/eye offset/lastVisibleReachableEnemyPos and AI_ENEMY_VISIBLE/AI_ENEMY_IN_FOV; may clear dead enemy. Controls when monsters see the player and start chasing/shooting. / [RU] UpdateEnemyPosition: вызывается каждый тик Think: проверяет видимость врага/попадание в FOV (CanSee), обновляет lastVisibleEnemyPos/смещение глаз/lastVisibleReachableEnemyPos и AI_ENEMY_VISIBLE/AI_ENEMY_IN_FOV; может сбросить мёртвого врага. Определяет, когда монстры видят игрока и начинают преследовать/стрелять.
	void					UpdateEnemyPosition( void );
	// [EN] SetEnemy: sets newEnemy as current enemy: if AI_DEAD clears enemy; clears AI_ENEMY_DEAD; if NULL clears; otherwise registers enemyNode in newEnemy->enemyList, handles already-dead target via EnemyDead, computes reachable/visible enemy positions, sets chat sound. Makes the player (or another actor) the target of this monster. / [RU] SetEnemy: назначает newEnemy текущим врагом: если AI_DEAD очищает врага; сбрасывает AI_ENEMY_DEAD; при NULL очищает; иначе добавляет enemyNode в enemyList нового врага, обрабатывает уже мёртвую цель через EnemyDead, вычисляет достижимые/видимые позиции врага, ставит звук болтовни. Делает игрока (или другого актёра) целью монстра.
	void					SetEnemy( idActor *newEnemy );

	// [EN] Existing section comment translation: "attacks" - projectile, melee and attack-state methods below. / [RU] Перевод существующего комментария-раздела: «атаки» — методы снарядов, ближнего боя и состояния атаки ниже.
	// attacks
	// [EN] CreateProjectileClipModel: lazily creates (mutable) projectileClipModel with the projectile's bounds/contents for trajectory/attack-position tests; callable from const methods. / [RU] CreateProjectileClipModel: лениво создаёт (mutable) projectileClipModel с габаритами/содержимым снаряда для проверок траекторий/позиций атаки; вызывается из const-методов.
	void					CreateProjectileClipModel( void ) const;
	// [EN] CreateProjectile: spawns an idProjectile entity from projectileDef at world pos with initial direction dir, remembers it in `projectile`, returns it (NULL if no projectileDef). Used by Spawn measurement and attack events. / [RU] CreateProjectile: создаёт сущность idProjectile из projectileDef в мировой точке pos с начальным направлением dir, запоминает в `projectile` и возвращает её (NULL если нет projectileDef). Используется замером в Spawn и событиями атаки.
	idProjectile			*CreateProjectile( const idVec3 &pos, const idVec3 &dir );
	// [EN] RemoveProjectile: frees/removes the prepared projectile entity and clears the `projectile` pointer. / [RU] RemoveProjectile: удаляет/освобождает подготовленную сущность снаряда и очищает указатель `projectile`.
	void					RemoveProjectile( void );
	// [EN] LaunchProjectile: launches a projectile from the named joint toward target (or enemy/aim direction), optionally clamping to the attack cone, using muzzle offsets/trajectory; returns the launched projectile or NULL. This is what makes monsters shoot the player. / [RU] LaunchProjectile: запускает снаряд из указанной кости в target (или врага/по направлению прицела), при необходимости ограничивая конусом атаки, с учётом смещений ствола/траектории; возвращает снаряд или NULL. Именно это заставляет монстров стрелять в игрока.
	idProjectile			*LaunchProjectile( const char *jointname, idEntity *target, bool clampToAttackCone );
	// [EN] DamageFeedback: virtual damage modifier: if the victim is this monster and inflictor is a projectile, halves the damage (rounded up); else if victim is its enemy sets AI_HIT_ENEMY=true. Affects self-damage/rocket jumps and hit feedback. / [RU] DamageFeedback: виртуальный модификатор урона: если жертва — этот монстр, а источник — снаряд, уменьшает урон вдвое (с округлением вверх); иначе если жертва — его враг, ставит AI_HIT_ENEMY=true. Влияет на самоурон/ракетные прыжки и сигнал попадания.
	virtual void			DamageFeedback( idEntity *victim, idEntity *inflictor, int &damage );
	// [EN] DirectDamage: applies a melee damage def directly to ent (plays snd_miss if ent is invulnerable, snd_hit on hit, computes kickDir from viewAxis*gravityAxis and calls ent->Damage), then ends multi-frame attack. Used by animation frame commands for melee. / [RU] DirectDamage: применяет damage-def ближнего боя напрямую к ent (snd_miss если ent неуязвим, snd_hit при попадании, kickDir из viewAxis*gravityAxis и ent->Damage), затем завершает многокадровую атаку. Используется командами кадров анимации для ближнего боя.
	void					DirectDamage( const char *meleeDefName, idEntity *ent );
	// [EN] TestMelee: if enemy exists and melee_range > 0, traces forward from monster bounds up to melee_range to see if the enemy would be hit; returns true if in melee reach. Used before melee damage and by TestMeleeAttack script event. / [RU] TestMelee: если есть враг и melee_range > 0, трассирует вперёд от габаритов монстра на melee_range, чтобы проверить попадание по врагу; true если враг в зоне удара. Используется перед уроном в ближнем бою и событием TestMeleeAttack.
	bool					TestMelee( void ) const;
	// [EN] AttackMelee: attempts a melee hit with meleeDefName on the current enemy: saving-throw miss on lower skills, TestMelee range check, hit/miss sound, applies Damage with kickDir, updates lastAttackTime; returns true on hit. Causes monster claw/smash damage to the player. / [RU] AttackMelee: пытается нанести ближний удар по текущему врагу с meleeDefName: промах-«спасбросок» на низкой сложности, проверка дальности TestMelee, звук попадания/промаха, урон с kickDir, обновление lastAttackTime; true при попадании. Наносит урон когтями/ударом монстра игроку.
	bool					AttackMelee( const char *meleeDefName );
	// [EN] BeginAttack: sets the current attack state name (attack = name) at the start of an attack/multi-frame weapon action. / [RU] BeginAttack: задаёт имя текущего состояния атаки (attack = name) в начале атаки/многокадрового действия оружия.
	void					BeginAttack( const char *name );
	// [EN] EndAttack: clears the current attack state name (attack = ""), ending attack/PushWithAF damage mode. / [RU] EndAttack: очищает имя текущего состояния атаки (attack = ""), завершая режим атаки/урона PushWithAF.
	void					EndAttack( void );
	// [EN] PushWithAF: moves the articulated figure (ragdoll) to the current pose and pushes/damages entities touched by its bodies: enemy actors get Damage with current `attack` def, other physics objects get linear velocity; avoids duplicate pushes. Makes melee attacks/collisions physically push or hurt the player/objects. / [RU] PushWithAF: двигает артикулированную фигуру (ragdoll) в текущую позу и толкает/ранит сущности, задетые её телами: враги-актёры получают Damage с текущим `attack`, прочие объекты — линейную скорость; без повторного толчка. Заставляет удары/столкновения физически толкать или ранить игрока/объекты.
	void					PushWithAF( void );

	// [EN] Existing section comment translation: "special effects" - muzzle, particles and animation-controller methods below. / [RU] Перевод существующего комментария-раздела: «спецэффекты» — методы вспышки ствола, частиц и контроллеров анимации ниже.
	// special effects
	// [EN] GetMuzzle: fills muzzle world position and axis (orientation) of the named joint (e.g. weapon/flash joint) for spawning projectiles, lights and effects. / [RU] GetMuzzle: получает мировую позицию muzzle и axis (ориентацию) указанной кости (например оружия/вспышки) для создания снарядов, света и эффектов.
	void					GetMuzzle( const char *jointname, idVec3 &muzzle, idMat3 &axis );
	// [EN] InitMuzzleFlash: configures the renderLight_t worldMuzzleFlash from spawnArgs (mtr_flashShader, flashColor, flashRadius, flashTime) for a point light at the weapon muzzle; called in Spawn. / [RU] InitMuzzleFlash: настраивает renderLight_t worldMuzzleFlash по spawnArgs (mtr_flashShader, flashColor, flashRadius, flashTime) как точечный свет у ствола; вызывается в Spawn.
	void					InitMuzzleFlash( void );
	// [EN] TriggerWeaponEffects: starts muzzle flash/render effects and any related particles/sounds at the given muzzle position when a shot is fired. / [RU] TriggerWeaponEffects: запускает вспышку/визуальные эффекты ствола и связанные частицы/звуки в точке muzzle при выстреле.
	void					TriggerWeaponEffects( const idVec3 &muzzle );
	// [EN] UpdateMuzzleFlash: adds, updates or frees the world muzzle-flash light according to flashTime/muzzleFlashEnd and current muzzle position; called each Think tick. / [RU] UpdateMuzzleFlash: добавляет, обновляет или удаляет мировой свет вспышки ствола по flashTime/muzzleFlashEnd и текущей позиции ствола; вызывается каждый тик Think.
	void					UpdateMuzzleFlash( void );
	// [EN] UpdateAnimationControllers: virtual override running IK/look-at controllers: eye/head focus on focusEntity (player), look joint limits, fly tilt; updates currentFocusPos/eyeAng/lookAng/align timers; returns true if controllers modified the pose. Monster visibly tracks the player with head/eyes and tilts in flight. / [RU] UpdateAnimationControllers: виртуальное переопределение IK/взглядовых контроллеров: фокус глаз/головы на focusEntity (игроке), пределы костей взгляда, наклон в полёте; обновляет currentFocusPos/eyeAng/lookAng/таймеры выравнивания; true если поза изменена. Монстр заметно следит за игроком головой/глазами и наклоняется в полёте.
	virtual bool			UpdateAnimationControllers( void );
	// [EN] UpdateParticles: updates active particle emitters' timers, emits smoke/effects at their joints and removes expired ones. / [RU] UpdateParticles: обновляет таймеры активных эмиттеров частиц, испускает дым/эффекты на их костях и удаляет истёкшие.
	void					UpdateParticles( void );
	// [EN] TriggerParticles: activates particle emitters attached to the named joint (e.g. on burn/hit/shot frame). / [RU] TriggerParticles: активирует эмиттеры частиц на указанной кости (например, в кадре горения/попадания/выстрела).
	void					TriggerParticles( const char *jointName );

	// [EN] Existing section comment translation: "AI script state management" - script variable linking and script tick methods below. / [RU] Перевод существующего комментария-раздела: «управление состоянием AI-скрипта» — привязка скриптовых переменных и тик скрипта ниже.
	// AI script state management
	// [EN] LinkScriptVariables: binds every AI_* idScriptBool/Float member to the same-named variable of this monster's scriptObject so Think/damage/events write and scripts read them. Missing link would leave scripts without state feedback. / [RU] LinkScriptVariables: привязывает каждую idScriptBool/Float переменную AI_* к одноимённой переменной scriptObject монстра, чтобы Think/урон/события писали в них, а скрипты читали. Без привязки скрипты не получали бы состояние.
	void					LinkScriptVariables( void );
	// [EN] UpdateAIScript: calls UpdateScript() to let the AI script think, clears AI_HIT_ENEMY so hits register once, and updates animation state unless hidden without allowHiddenMovement. This is where ai_base/doom scripts drive monster behavior. / [RU] UpdateAIScript: вызывает UpdateScript() для работы AI-скрипта, сбрасывает AI_HIT_ENEMY (попадание фиксируется один раз) и обновляет состояние анимации, если монстр не скрыт без allowHiddenMovement. Здесь скрипты ai_base/doom управляют поведением монстра.
	void					UpdateAIScript( void );

	// [EN] Existing section comment translation: "ai/ai_events.cpp" - declarations below are script/entity event handlers implemented in neo/game/ai/AI_events.cpp and callable from AI scripts (ai_base.script/doom scripts) through the idThread event system; each returns a value to the calling script. / [RU] Перевод существующего комментария-раздела: «ai/ai_events.cpp» — объявления ниже являются обработчиками скриптовых/сущностных событий из neo/game/ai/AI_events.cpp, вызываемыми AI-скриптами (ai_base.script/doom-скрипты) через систему событий idThread; каждое возвращает значение вызывающему скрипту.
	//
	// ai/ai_events.cpp
	//
	// [EN] Event_Activate: EV_Activate handler - calls Activate(activator) so a trigger/flashlight wakes or aggros the monster (or advances its cinematic). / [RU] Event_Activate: обработчик EV_Activate — вызывает Activate(activator), чтобы триггер/фонарик разбудил или разозлил монстра (или запустил его катсцену).
	void					Event_Activate( idEntity *activator );
	// [EN] Event_Touch: EV_Touch handler - if no enemy, other is not notarget and ReactionTo(other) has ATTACK_ON_ACTIVATE, calls Activate(other); always sets AI_PUSHED=true. Reacts when the player bumps into it. / [RU] Event_Touch: обработчик EV_Touch — если врага нет, other не notarget и ReactionTo(other) содержит ATTACK_ON_ACTIVATE, вызывает Activate(other); всегда ставит AI_PUSHED=true. Реакция на толчок игроком.
	void					Event_Touch( idEntity *other, trace_t *trace );
	// [EN] Event_FindEnemy: scans player clients in PVS that can be attacked on sight and are visible via CanSee(useFOV); returns that actor or NULL to the script. / [RU] Event_FindEnemy: ищет клиентов-игроков в PVS, которых можно атаковать при виде и которые видны через CanSee(useFOV); возвращает актёра или NULL в скрипт.
	void					Event_FindEnemy( int useFOV );
	// [EN] Event_FindEnemyAI: scans active actors in the monster's PVS that have ATTACK_ON_SIGHT, picks the closest visible one (CanSee(useFOV)); returns it or NULL (AI-vs-AI/infighting support). / [RU] Event_FindEnemyAI: ищет среди активных актёров в PVS монстра тех, у кого есть ATTACK_ON_SIGHT, выбирает ближайшего видимого (CanSee(useFOV)); возвращает его или NULL (поддержка боёв ИИ друг с другом).
	void					Event_FindEnemyAI( int useFOV );
	// [EN] Event_FindEnemyInCombatNodes: if the monster is in the player's PVS and any enabled idCombatNode in targets sees a player in its cone (EntityInView), returns that player actor; else NULL. / [RU] Event_FindEnemyInCombatNodes: если монстр в PVS игрока и какой-либо включённый idCombatNode из targets видит игрока в своём конусе (EntityInView), возвращает актёра-игрока; иначе NULL.
	void					Event_FindEnemyInCombatNodes( void );
	// [EN] Event_ClosestReachableEnemyOfEntity: from team_mate's enemyList returns the closest enemy whose position is reachable from this monster via AAS PathToGoal; errors if team_mate is not an idActor. / [RU] Event_ClosestReachableEnemyOfEntity: из enemyList сущности team_mate возвращает ближайшего врага, до позиции которого есть AAS-путь PathToGoal от монстра; ошибка если team_mate не idActor.
	void					Event_ClosestReachableEnemyOfEntity( idEntity *team_mate );
	// [EN] Event_HeardSound: takes gameLocal.GetAlertEntity() (last alerting actor) and returns it if in player PVS, within AI_HEARING_RANGE, and (when ignore_team != 0) ReactionTo(actor) has ATTACK_ON_SIGHT; else NULL. Lets scripts react to gunfire/noise. / [RU] Event_HeardSound: берёт gameLocal.GetAlertEntity() (последнего издавшего звук актёра) и возвращает его, если он в PVS игрока, в пределах AI_HEARING_RANGE и (при ignore_team != 0) ReactionTo(actor) содержит ATTACK_ON_SIGHT; иначе NULL. Позволяет скриптам реагировать на выстрелы/шум.
	void					Event_HeardSound( int ignore_team );
	// [EN] Event_SetEnemy: sets ent as the enemy actor (SetEnemy), clears it for NULL, or errors if ent is not an idActor. / [RU] Event_SetEnemy: назначает ent врагом-актёром (SetEnemy), очищает при NULL или выдаёт ошибку, если ent не idActor.
	void					Event_SetEnemy( idEntity *ent );
	// [EN] Event_ClearEnemy: clears the current enemy (ClearEnemy). / [RU] Event_ClearEnemy: очищает текущего врага (ClearEnemy).
	void					Event_ClearEnemy( void );
	// [EN] Event_MuzzleFlash: gets the muzzle transform at jointname and calls TriggerWeaponEffects(muzzle) to show the muzzle flash. / [RU] Event_MuzzleFlash: получает трансформацию ствола на кости jointname и вызывает TriggerWeaponEffects(muzzle) для показа вспышки выстрела.
	void					Event_MuzzleFlash( const char *jointname );
	// [EN] Event_CreateMissile: warns if no projectileDef; otherwise creates a projectile at the joint muzzle and binds it to the monster or that joint; returns the prepared entity (not launched yet) or NULL. / [RU] Event_CreateMissile: предупреждает при отсутствии projectileDef; иначе создаёт снаряд у ствола на кости и привязывает его к монстру или этой кости; возвращает подготовленную (ещё не запущенную) сущность или NULL.
	void					Event_CreateMissile( const char *jointname );
	// [EN] Event_AttackMissile: launches a projectile from jointname toward the current enemy with attack-cone clamp (LaunchProjectile) and returns the projectile entity or NULL. / [RU] Event_AttackMissile: запускает снаряд из кости jointname в текущего врага с ограничением конусом атаки (LaunchProjectile) и возвращает сущность снаряда или NULL.
	void					Event_AttackMissile( const char *jointname );
	// [EN] Event_FireMissileAtTarget: finds entity named targetname (warns if missing), launches a projectile from jointname toward it without attack-cone clamp; returns projectile or NULL. / [RU] Event_FireMissileAtTarget: находит сущность с именем targetname (предупреждает, если нет), запускает снаряд из кости jointname в неё без ограничения конусом атаки; возвращает снаряд или NULL.
	void					Event_FireMissileAtTarget( const char *jointname, const char *targetname );
	// [EN] Event_LaunchMissile: creates/uses the projectile at org along ang, ensures the start point is inside owner bounds and traces to the muzzle, launches it, triggers muzzle effects and updates lastAttackTime; returns the entity. / [RU] Event_LaunchMissile: создаёт/использует снаряд в org по направлению ang, проверяет старт внутри габаритов монстра и трассирует к стволу, запускает его, показывает эффекты ствола и обновляет lastAttackTime; возвращает сущность.
	void					Event_LaunchMissile( const idVec3 &muzzle, const idAngles &ang );
	// [EN] Event_AttackMelee: performs AttackMelee(meleeDefName) on the enemy and returns whether it hit (int). / [RU] Event_AttackMelee: выполняет AttackMelee(meleeDefName) по врагу и возвращает, попало ли (int).
	void					Event_AttackMelee( const char *meleeDefName );
	// [EN] Event_DirectDamage: applies melee/damage def damageDefName directly to damageTarget (DirectDamage). / [RU] Event_DirectDamage: применяет damage-def damageDefName напрямую к damageTarget (DirectDamage).
	void					Event_DirectDamage( idEntity *damageTarget, const char *damageDefName );
	// [EN] Event_RadiusDamageFromJoint: applies gameLocal.RadiusDamage with damageDefName centered on jointname (or monster origin when joint is empty). Area/explosive attack from a bone. / [RU] Event_RadiusDamageFromJoint: применяет gameLocal.RadiusDamage с damageDefName в точке кости jointname (или в origin монстра, если кость пустая). Площадная/взрывная атака из кости.
	void					Event_RadiusDamageFromJoint( const char *jointname, const char *damageDefName );
	// [EN] Event_BeginAttack: sets the current attack state name (BeginAttack(name)). / [RU] Event_BeginAttack: задаёт имя текущего состояния атаки (BeginAttack(name)).
	void					Event_BeginAttack( const char *name );
	// [EN] Event_EndAttack: ends the current attack state (EndAttack). / [RU] Event_EndAttack: завершает текущее состояние атаки (EndAttack).
	void					Event_EndAttack( void );
	// [EN] Event_MeleeAttackToJoint: traces from the monster's eyes to the named joint and applies DirectDamage(meleeDefName) to the first actor hit; returns true if an actor was hit. / [RU] Event_MeleeAttackToJoint: трассирует от глаз монстра к указанной кости и применяет DirectDamage(meleeDefName) к первому задетому актёру; возвращает true при попадании.
	void					Event_MeleeAttackToJoint( const char *jointname, const char *meleeDefName );
	// [EN] Event_RandomPath: returns a random idPathCorner for this AI (idPathCorner::RandomPath) used by patrol/path scripts. / [RU] Event_RandomPath: возвращает случайный idPathCorner для этого ИИ (idPathCorner::RandomPath), используется скриптами патрулирования/путей.
	void					Event_RandomPath( void );
	// [EN] Event_CanBecomeSolid: returns false if any damageable non-render clip model would overlap the monster's bounds (ClipContents), true if it can become solid safely. / [RU] Event_CanBecomeSolid: возвращает false, если какая-либо уязвимая не-рендер модель столкновений перекрывает габариты монстра (ClipContents), true если можно безопасно стать твёрдым.
	void					Event_CanBecomeSolid( void );
	// [EN] Event_BecomeSolid: re-enables clipping/damage and links the clip model with proper contents (like the physics part of Show). / [RU] Event_BecomeSolid: включает столкновения/урон и привязывает клип-модель с нужными contents (физическая часть Show).
	void					Event_BecomeSolid( void );
	// [EN] Event_BecomeNonSolid: disables damage, sets physics contents 0 and unlinks the clip model (monster can be walked through). / [RU] Event_BecomeNonSolid: отключает урон, ставит contents физики 0 и отвязывает клип-модель (сквозь монстра можно пройти).
	void					Event_BecomeNonSolid( void );
	// [EN] Event_BecomeRagdoll: starts ragdoll physics (StartRagdoll) and returns success. / [RU] Event_BecomeRagdoll: запускает физику ragdoll (StartRagdoll) и возвращает успех.
	void					Event_BecomeRagdoll( void );
	// [EN] Event_StopRagdoll: stops ragdoll and restores monster physicsObj as the entity physics. / [RU] Event_StopRagdoll: останавливает ragdoll и возвращает физику монстра physicsObj.
	void					Event_StopRagdoll( void );
	// [EN] Event_SetHealth: sets health, enables takedamage and updates AI_DEAD = (health <= 0). / [RU] Event_SetHealth: задаёт здоровье, включает урон и обновляет AI_DEAD = (health <= 0).
	void					Event_SetHealth( float newHealth );
	// [EN] Event_GetHealth: returns current health to the script. / [RU] Event_GetHealth: возвращает текущее здоровье в скрипт.
	void					Event_GetHealth( void );
	// [EN] Event_AllowDamage: re-enables receiving damage (fl.takedamage = true). / [RU] Event_AllowDamage: снова разрешает получать урон (fl.takedamage = true).
	void					Event_AllowDamage( void );
	// [EN] Event_IgnoreDamage: makes the monster ignore damage (fl.takedamage = false). / [RU] Event_IgnoreDamage: заставляет монстра игнорировать урон (fl.takedamage = false).
	void					Event_IgnoreDamage( void );
	// [EN] Event_GetCurrentYaw: returns current_yaw (degrees) to the script. / [RU] Event_GetCurrentYaw: возвращает current_yaw (градусы) в скрипт.
	void					Event_GetCurrentYaw( void );
	// [EN] Event_TurnTo: sets ideal_yaw via TurnToward(angle). / [RU] Event_TurnTo: задаёт ideal_yaw через TurnToward(angle).
	void					Event_TurnTo( float angle );
	// [EN] Event_TurnToPos: turns toward world position pos (TurnToward(pos)). / [RU] Event_TurnToPos: поворачивает к мировой точке pos (TurnToward(pos)).
	void					Event_TurnToPos( const idVec3 &pos );
	// [EN] Event_TurnToEntity: turns toward ent's origin if ent is non-NULL. / [RU] Event_TurnToEntity: поворачивает к origin сущности ent, если ent не NULL.
	void					Event_TurnToEntity( idEntity *ent );
	// [EN] Event_MoveStatus: returns move.moveStatus (MOVE_STATUS_*) to the script. / [RU] Event_MoveStatus: возвращает move.moveStatus (MOVE_STATUS_*) в скрипт.
	void					Event_MoveStatus( void );
	// [EN] Event_StopMove: stops movement with MOVE_STATUS_DONE (StopMove). / [RU] Event_StopMove: останавливает движение с MOVE_STATUS_DONE (StopMove).
	void					Event_StopMove( void );
	// [EN] Event_MoveToCover: clears move and calls MoveToCover(enemy, lastVisibleEnemyPos); requires an enemy. / [RU] Event_MoveToCover: сбрасывает движение и вызывает MoveToCover(enemy, lastVisibleEnemyPos); нужен враг.
	void					Event_MoveToCover( void );
	// [EN] Event_MoveToEnemy: clears move and starts MoveToEnemy if an enemy exists. / [RU] Event_MoveToEnemy: сбрасывает движение и запускает MoveToEnemy при наличии врага.
	void					Event_MoveToEnemy( void );
	// [EN] Event_MoveToEnemyHeight: clears move and calls MoveToEnemyHeight(). / [RU] Event_MoveToEnemyHeight: сбрасывает движение и вызывает MoveToEnemyHeight().
	void					Event_MoveToEnemyHeight( void );
	// [EN] Event_MoveOutOfRange: clears move and calls MoveOutOfRange(entity, range). / [RU] Event_MoveOutOfRange: сбрасывает движение и вызывает MoveOutOfRange(entity, range).
	void					Event_MoveOutOfRange( idEntity *entity, float range );
	// [EN] Event_MoveToAttackPosition: clears move, looks up the leg animation attack_anim (errors if unknown) and calls MoveToAttackPosition(entity, anim). / [RU] Event_MoveToAttackPosition: сбрасывает движение, находит анимацию ног attack_anim (ошибка если неизвестна) и вызывает MoveToAttackPosition(entity, anim).
	void					Event_MoveToAttackPosition( idEntity *entity, const char *attack_anim );
	// [EN] Event_MoveToEntity: clears move and calls MoveToEntity(ent) if ent is non-NULL. / [RU] Event_MoveToEntity: сбрасывает движение и вызывает MoveToEntity(ent), если ent не NULL.
	void					Event_MoveToEntity( idEntity *ent );
	// [EN] Event_MoveToPosition: clears move and starts MoveToPosition(pos). / [RU] Event_MoveToPosition: сбрасывает движение и запускает MoveToPosition(pos).
	void					Event_MoveToPosition( const idVec3 &pos );
	// [EN] Event_SlideTo: starts SlideToPosition(pos, time). / [RU] Event_SlideTo: запускает SlideToPosition(pos, time).
	void					Event_SlideTo( const idVec3 &pos, float time );
	// [EN] Event_Wander: starts WanderAround(). / [RU] Event_Wander: запускает WanderAround().
	void					Event_Wander( void );
	// [EN] Event_FacingIdeal: returns whether the monster is already facing ideal_yaw (FacingIdeal). / [RU] Event_FacingIdeal: возвращает, повёрнут ли монстр уже к ideal_yaw (FacingIdeal).
	void					Event_FacingIdeal( void );
	// [EN] Event_FaceEnemy: calls FaceEnemy(). / [RU] Event_FaceEnemy: вызывает FaceEnemy().
	void					Event_FaceEnemy( void );
	// [EN] Event_FaceEntity: calls FaceEntity(ent). / [RU] Event_FaceEntity: вызывает FaceEntity(ent).
	void					Event_FaceEntity( idEntity *ent );
	// [EN] Event_WaitAction: multi-frame script wait: begins AI_WaitAction multi-frame event, sets the thread's wait state to waitForState and keeps the event open until WaitState() becomes false. Lets scripts wait for an animation/state transition. / [RU] Event_WaitAction: многокадровое ожидание скрипта: начинает многокадровое событие AI_WaitAction, ставит состояние ожидания потока waitForState и держит событие, пока WaitState() не станет false. Позволяет скриптам ждать смены анимации/состояния.
	void					Event_WaitAction( const char *waitForState );
	// [EN] Event_GetCombatNode: returns the closest enabled idCombatNode in targets that sees the last visible enemy position and is closer than the enemy (requires enemy and valid position); else NULL. / [RU] Event_GetCombatNode: возвращает ближайший включённый idCombatNode из targets, который видит последнюю видимую позицию врага и ближе врага (нужен враг и валидная позиция); иначе NULL.
	void					Event_GetCombatNode( void );
	// [EN] Event_EnemyInCombatCone: returns true if combat node ent sees the enemy at its current position (use_current_enemy_location) or at lastVisibleEnemyPos; requires enemy and targets. / [RU] Event_EnemyInCombatCone: возвращает true, если боевой узел ent видит врага в текущей позиции (use_current_enemy_location) или в lastVisibleEnemyPos; нужны враг и targets.
	void					Event_EnemyInCombatCone( idEntity *ent, int use_current_enemy_location );
	// [EN] Event_WaitMove: multi-frame script wait until MoveDone() becomes true (movement finished). / [RU] Event_WaitMove: многокадровое ожидание скрипта, пока MoveDone() не станет true (движение завершено).
	void					Event_WaitMove( void );
	// [EN] Event_GetJumpVelocity: if enemy exists and speed > 0, predicts a launch velocity (dir*speed) using PredictTrajectory from monster origin toward pos (16 units short) with speed/gravity/max_height; returns that velocity or vec3_zero if impossible. / [RU] Event_GetJumpVelocity: при наличии врага и speed > 0 предсказывает скорость запуска (dir*speed) через PredictTrajectory из origin монстра к pos (на 16 единиц ближе) со скоростью/гравитацией/max_height; возвращает вектор скорости или vec3_zero если невозможно.
	void					Event_GetJumpVelocity( const idVec3 &pos, float speed, float max_height );
	// [EN] Event_EntityInAttackCone: projects ent origin onto the gravity plane and returns true if its yaw is within attack_cone/2 (spawn arg attack_cone, default 70 deg) of ideal_yaw. / [RU] Event_EntityInAttackCone: проецирует origin сущности ent на плоскость гравитации и возвращает true, если её yaw в пределах attack_cone/2 (spawn-аргумент attack_cone, по умолчанию 70°) от ideal_yaw.
	void					Event_EntityInAttackCone( idEntity *ent );
	// [EN] Event_CanSeeEntity: returns CanSee(ent, false) as int (line-of-sight to entity), false for NULL. / [RU] Event_CanSeeEntity: возвращает CanSee(ent, false) как int (линия видимости к сущности), false для NULL.
	void					Event_CanSeeEntity( idEntity *ent );
	// [EN] Event_SetTalkTarget: sets talkTarget to target (errors if target is not an idActor) and sets AI_TALK true/false. / [RU] Event_SetTalkTarget: задаёт talkTarget = target (ошибка если target не idActor) и ставит AI_TALK true/false.
	void					Event_SetTalkTarget( idEntity *target );
	// [EN] Event_GetTalkTarget: returns current talkTarget entity or NULL. / [RU] Event_GetTalkTarget: возвращает текущую сущность talkTarget или NULL.
	void					Event_GetTalkTarget( void );
	// [EN] Event_SetTalkState: sets talk_state to state (validates 0..NUM_TALK_STATES-1, errors if invalid). / [RU] Event_SetTalkState: задаёт talk_state = state (проверяет 0..NUM_TALK_STATES-1, ошибка если неверно).
	void					Event_SetTalkState( int state );
	// [EN] Event_EnemyRange: returns 3D distance to the enemy origin, or idMath::INFINITY when there is no enemy. / [RU] Event_EnemyRange: возвращает 3D-дистанцию до origin врага или idMath::INFINITY, если врага нет.
	void					Event_EnemyRange( void );
	// [EN] Event_EnemyRange2D: returns horizontal (2D) distance to the enemy origin, or INFINITY when there is no enemy. / [RU] Event_EnemyRange2D: возвращает горизонтальную (2D) дистанцию до origin врага или INFINITY, если врага нет.
	void					Event_EnemyRange2D( void );
	// [EN] Event_GetEnemy: returns current enemy entity or NULL. / [RU] Event_GetEnemy: возвращает сущность текущего врага или NULL.
	void					Event_GetEnemy( void );
	// [EN] Event_GetEnemyPos: returns lastVisibleEnemyPos (last recorded visible position of the enemy) as a vector. / [RU] Event_GetEnemyPos: возвращает lastVisibleEnemyPos (последнюю видимую позицию врага) как вектор.
	void					Event_GetEnemyPos( void );
	// [EN] Event_GetEnemyEyePos: returns lastVisibleEnemyPos + lastVisibleEnemyEyeOffset (where the enemy's eyes were last seen). / [RU] Event_GetEnemyEyePos: возвращает lastVisibleEnemyPos + lastVisibleEnemyEyeOffset (где последний раз видели глаза врага).
	void					Event_GetEnemyEyePos( void );
	// [EN] Event_PredictEnemyPos: predicts enemy position after `time` seconds using PredictPath with lastVisibleEnemyPos and enemy velocity; returns path.endPos (own origin if no enemy). / [RU] Event_PredictEnemyPos: предсказывает позицию врага через `time` секунд через PredictPath от lastVisibleEnemyPos со скоростью врага; возвращает path.endPos (свой origin, если врага нет).
	void					Event_PredictEnemyPos( float time );
	// [EN] Event_CanHitEnemy: if enemy is visible, traces from monster eyes through enemy eyes out to MAX_WORLD_SIZE (cached per frame) and returns true if clear, hit enemy, or hit a different-team AI; else false. / [RU] Event_CanHitEnemy: если враг видим, трассирует от глаз монстра через глаза врага на MAX_WORLD_SIZE (с кэшем на кадр) и возвращает true, если свободно, попал во врага или в ИИ другой команды; иначе false.
	void					Event_CanHitEnemy( void );
	// [EN] Event_CanHitEnemyFromAnim: checks if a projectile launched during leg animation animname can hit the visible enemy (bounds ray test / clip trace + GetAimDir); returns bool. / [RU] Event_CanHitEnemyFromAnim: проверяет, может ли снаряд, запущенный во время анимации ног animname, попасть в видимого врага (луч по габаритам / трасса клипа + GetAimDir); возвращает bool.
	void					Event_CanHitEnemyFromAnim( const char *animname );
	// [EN] Event_CanHitEnemyFromJoint: checks whether a projectile from the named joint can hit the visible enemy (trace/clip test and GetAimDir); returns bool. / [RU] Event_CanHitEnemyFromJoint: проверяет, может ли снаряд из указанной кости попасть в видимого врага (трасса/клип и GetAimDir); возвращает bool.
	void					Event_CanHitEnemyFromJoint( const char *jointname );
	// [EN] Event_EnemyPositionValid: returns EnemyPositionValid() as int. / [RU] Event_EnemyPositionValid: возвращает EnemyPositionValid() как int.
	void					Event_EnemyPositionValid( void );
	// [EN] Event_ChargeAttack: stops move, starts BeginAttack(damageDef), moves directly toward the enemy (eye position adjusted by fly_offset for flyers) and turns to it; a charging melee rush. / [RU] Event_ChargeAttack: останавливает движение, начинает BeginAttack(damageDef), двигается напрямую к врагу (позиция глаз с поправкой fly_offset для летунов) и поворачивается к нему; рывок ближней атаки.
	void					Event_ChargeAttack( const char *damageDef );
	// [EN] Event_TestChargeAttack: PredictPath toward the enemy's origin/eye for 1000ms; returns travel time (float) if path is clear or blocked only by the enemy, else 0. / [RU] Event_TestChargeAttack: PredictPath к origin/глазам врага на 1000мс; возвращает время пути (float), если путь свободен или блокируется только врагом, иначе 0.
	void					Event_TestChargeAttack( void );
	// [EN] Event_TestAnimMoveTowardEnemy: predicts leg animation animname moved toward the enemy (errors/warns if missing) and returns true if no blocking/ledge/obstacle stop event occurs. / [RU] Event_TestAnimMoveTowardEnemy: предсказывает движение анимацией ног animname к врагу (предупреждает при отсутствии) и возвращает true, если нет блокировки/обрыва/препятствия.
	void					Event_TestAnimMoveTowardEnemy( const char *animname );
	// [EN] Event_TestAnimMove: predicts leg animation animname movement along ideal_yaw and returns true if the path has no stop event. / [RU] Event_TestAnimMove: предсказывает движение анимацией ног animname вдоль ideal_yaw и возвращает true, если путь без событий остановки.
	void					Event_TestAnimMove( const char *animname );
	// [EN] Event_TestMoveToPosition: predicts straight movement to position for 1000ms and returns true if no blocking/ledge/obstacle event occurs. / [RU] Event_TestMoveToPosition: предсказывает прямое движение к position на 1000мс и возвращает true, если нет блокировки/обрыва/препятствия.
	void					Event_TestMoveToPosition( const idVec3 &position );
	// [EN] Event_TestMeleeAttack: returns TestMelee() as int (whether the enemy is within melee reach). / [RU] Event_TestMeleeAttack: возвращает TestMelee() как int (находится ли враг в зоне ближнего удара).
	void					Event_TestMeleeAttack( void );
	// [EN] Event_TestAnimAttack: predicts leg attack animation animname movement and returns true if the blocking entity is the current enemy. / [RU] Event_TestAnimAttack: предсказывает движение анимацией атаки ног animname и возвращает true, если блокирующая сущность — текущий враг.
	void					Event_TestAnimAttack( const char *animname );
	// [EN] Event_Shrivel: multi-frame shriveling visual effect over shrivel_time: sets shrivel_rate/start, shrinks skin via SHADERPARM_MD5_SKINSCALE, disables shadows after 25% and ends at 100%. Used for soul/body vanishing death effect. / [RU] Event_Shrivel: многокадровый визуальный эффект усыхания за shrivel_time: ставит shrivel_rate/start, сжимает модель через SHADERPARM_MD5_SKINSCALE, отключает тени после 25% и завершает на 100%. Эффект исчезновения тела/души при смерти.
	void					Event_Shrivel( float shirvel_time );
	// [EN] Event_Burn: starts burning visuals: sets SHADERPARM_TIME_OF_DEATH, spawns smoke_burnParticleSystem and updates visuals. / [RU] Event_Burn: запускает визуал горения: ставит SHADERPARM_TIME_OF_DEATH, создаёт smoke_burnParticleSystem и обновляет визуал.
	void					Event_Burn( void );
	// [EN] Event_PreBurn: turns off shadow casting (renderEntity.noShadow = true) in preparation for burning. / [RU] Event_PreBurn: отключает отбрасывание тени (renderEntity.noShadow = true) перед горением.
	void					Event_PreBurn( void );
	// [EN] Event_ClearBurn: clears the burning visual state (restores normal render params/particles). / [RU] Event_ClearBurn: сбрасывает визуальное состояние горения (возвращает обычные параметры рендера/частицы).
	void					Event_ClearBurn( void );
	// [EN] Event_SetSmokeVisibility: turns smoke emitter number num on/off (time 0 or gameLocal.time). / [RU] Event_SetSmokeVisibility: включает/выключает эмиттер дыма номер num (time 0 или gameLocal.time).
	void					Event_SetSmokeVisibility( int num, int on );
	// [EN] Event_NumSmokeEmitters: returns the number of particle emitters in particles (int) and finishes script thread processing. / [RU] Event_NumSmokeEmitters: возвращает число эмиттеров частиц в particles (int) и завершает обработку потока скрипта.
	void					Event_NumSmokeEmitters( void );
	// [EN] Event_StopThinking: makes the monster inactive for TH_THINK and calls DoneProcessing() on the current script thread (halts AI thinking/script; used for disabled/fixed monsters). / [RU] Event_StopThinking: переводит монстра в неактивное состояние TH_THINK и вызывает DoneProcessing() текущего потока скрипта (останавливает мышление/скрипт ИИ; для отключённых/неподвижных монстров).
	void					Event_StopThinking( void );
	// [EN] Event_GetTurnDelta: returns normalized angle difference ideal_yaw - current_yaw if turnRate != 0, else 0. / [RU] Event_GetTurnDelta: возвращает нормализованную разницу ideal_yaw - current_yaw при turnRate != 0, иначе 0.
	void					Event_GetTurnDelta( void );
	// [EN] Event_GetMoveType: returns move.moveType (MOVETYPE_*) as int. / [RU] Event_GetMoveType: возвращает move.moveType (MOVETYPE_*) как int.
	void					Event_GetMoveType( void );
	// [EN] Event_SetMoveType: validates/sets move.moveType and updates travelFlags (TFL_WALK|TFL_AIR, plus TFL_FLY when MOVETYPE_FLY). / [RU] Event_SetMoveType: проверяет/ставит move.moveType и обновляет travelFlags (TFL_WALK|TFL_AIR, плюс TFL_FLY для MOVETYPE_FLY).
	void					Event_SetMoveType( int moveType );
	// [EN] Event_SaveMove: copies current move state to savedMove for later RestoreMove. / [RU] Event_SaveMove: копирует текущее состояние move в savedMove для последующего RestoreMove.
	void					Event_SaveMove( void );
	// [EN] Event_RestoreMove: replays the savedMove command (StopMove/Face/MoveTo-commands/Slide/Wander), then recomputes goal via GetMovePos and obstacle avoidance CheckObstacleAvoidance; lets scripts retry/resume a movement. / [RU] Event_RestoreMove: повторяет команду из savedMove (StopMove/Face/MoveTo-команды/Slide/Wander), затем пересчитывает цель через GetMovePos и обход препятствий CheckObstacleAvoidance; позволяет скриптам повторить/возобновить движение.
	void					Event_RestoreMove( void );
	// [EN] Event_AllowMovement: sets allowMove = (flag != 0), enabling/disabling animation-driven movement. / [RU] Event_AllowMovement: ставит allowMove = (flag != 0), включая/отключая движение через анимацию.
	void					Event_AllowMovement( float flag );
	// [EN] Event_JumpFrame: sets AI_JUMP = true (jump animation frame signal for scripts). / [RU] Event_JumpFrame: ставит AI_JUMP = true (сигнал кадра прыжка для скриптов).
	void					Event_JumpFrame( void );
	// [EN] Event_EnableClip: enables physics clip mask MASK_MONSTERSOLID and clears disableGravity. / [RU] Event_EnableClip: включает маску столкновений MASK_MONSTERSOLID и сбрасывает disableGravity.
	void					Event_EnableClip( void );
	// [EN] Event_DisableClip: sets clip mask 0 and disableGravity = true (monster passes through world while animated/moved by script). / [RU] Event_DisableClip: ставит маску столкновений 0 и disableGravity = true (монстр проходит сквозь мир, пока двигается скриптом/анимацией).
	void					Event_DisableClip( void );
	// [EN] Event_EnableGravity: sets disableGravity = false (gravity applies). / [RU] Event_EnableGravity: ставит disableGravity = false (гравитация действует).
	void					Event_EnableGravity( void );
	// [EN] Event_DisableGravity: sets disableGravity = true (no gravity; vertical animation movement allowed). / [RU] Event_DisableGravity: ставит disableGravity = true (без гравитации; разрешено вертикальное движение анимацией).
	void					Event_DisableGravity( void );
	// [EN] Event_EnableAFPush: sets af_push_moveables = true (articulated figure pushes moveables). / [RU] Event_EnableAFPush: ставит af_push_moveables = true (артикулированная фигура толкает объекты).
	void					Event_EnableAFPush( void );
	// [EN] Event_DisableAFPush: sets af_push_moveables = false. / [RU] Event_DisableAFPush: ставит af_push_moveables = false.
	void					Event_DisableAFPush( void );
	// [EN] Event_SetFlySpeed: updates fly_speed and, if move.speed was equal to the old value, updates move.speed too. / [RU] Event_SetFlySpeed: обновляет fly_speed и, если move.speed равнялся старому значению, обновляет и move.speed.
	void					Event_SetFlySpeed( float speed );
	// [EN] Event_SetFlyOffset: sets fly_offset = offset (hover height relative to target view). / [RU] Event_SetFlyOffset: задаёт fly_offset = offset (высота парения относительно взгляда цели).
	void					Event_SetFlyOffset( int offset );
	// [EN] Event_ClearFlyOffset: resets fly_offset to spawn arg "fly_offset" (default 0). / [RU] Event_ClearFlyOffset: сбрасывает fly_offset к spawn-аргументу "fly_offset" (по умолчанию 0).
	void					Event_ClearFlyOffset( void );
	// [EN] Event_GetClosestHiddenTarget: requires an enemy; among targets with entityDefName == type returns the closest by TravelDistance that the enemy cannot see from lastVisibleEnemyPos (EntityCanSeePos false); with one target just checks it; else NULL. / [RU] Event_GetClosestHiddenTarget: нужен враг; среди targets с entityDefName == type возвращает ближайшую по TravelDistance, которую враг не видит из lastVisibleEnemyPos (EntityCanSeePos false); для одной цели просто проверяет её; иначе NULL.
	void					Event_GetClosestHiddenTarget( const char *type );
	// [EN] Event_GetRandomTarget: returns a random entity from targets whose entityDefName == type, or NULL if none. / [RU] Event_GetRandomTarget: возвращает случайную сущность из targets с entityDefName == type или NULL, если таких нет.
	void					Event_GetRandomTarget( const char *type );
	// [EN] Event_TravelDistanceToPoint: returns TravelDistance from monster origin to pos. / [RU] Event_TravelDistanceToPoint: возвращает TravelDistance от origin монстра к pos.
	void					Event_TravelDistanceToPoint( const idVec3 &pos );
	// [EN] Event_TravelDistanceToEntity: returns TravelDistance from monster origin to ent origin. / [RU] Event_TravelDistanceToEntity: возвращает TravelDistance от origin монстра к origin сущности ent.
	void					Event_TravelDistanceToEntity( idEntity *ent );
	// [EN] Event_TravelDistanceBetweenPoints: returns TravelDistance between two world points. / [RU] Event_TravelDistanceBetweenPoints: возвращает TravelDistance между двумя мировыми точками.
	void					Event_TravelDistanceBetweenPoints( const idVec3 &source, const idVec3 &dest );
	// [EN] Event_TravelDistanceBetweenEntities: returns TravelDistance between source and dest origins (asserts both non-NULL). / [RU] Event_TravelDistanceBetweenEntities: возвращает TravelDistance между origin сущностей source и dest (assert на не-NULL).
	void					Event_TravelDistanceBetweenEntities( idEntity *source, idEntity *dest );
	// [EN] Event_LookAtEntity: makes the monster focus/look at ent (NULL if ent==this) for duration seconds, resetting head align timers and blink; triggers head/eye tracking. / [RU] Event_LookAtEntity: заставляет монстра смотреть на ent (NULL если ent==this) в течение duration секунд, сбрасывая таймеры выравнивания головы и blink; включает слежение головой/глазами.
	void					Event_LookAtEntity( idEntity *ent, float duration );
	// [EN] Event_LookAtEnemy: makes the monster focus/look at the current enemy for duration seconds (resets align/blink timers). / [RU] Event_LookAtEnemy: заставляет монстра смотреть на текущего врага duration секунд (сбрасывает таймеры выравнивания/blink).
	void					Event_LookAtEnemy( float duration );
	// [EN] Event_SetJointMod: sets allowJointMod = (allow != 0), enabling/disabling joint controllers (look-at/fly tilt). / [RU] Event_SetJointMod: ставит allowJointMod = (allow != 0), включая/отключая контроллеры костей (взгляд/наклон в полёте).
	void					Event_SetJointMod( int allowJointMod );
	// [EN] Event_ThrowMoveable: finds an idMoveable bound to this monster, unbinds it and schedules EV_SetOwner NULL after 200ms (releases a carried throwable object). / [RU] Event_ThrowMoveable: находит привязанный к монстру idMoveable, отвязывает и планирует EV_SetOwner NULL через 200мс (отпускает несомый объект).
	void					Event_ThrowMoveable( void );
	// [EN] Event_ThrowAF: finds an idAFEntity_Base bound to this monster, unbinds it and schedules EV_SetOwner NULL after 200ms (throws a held ragdoll/articulated figure). / [RU] Event_ThrowAF: находит привязанную к монстру idAFEntity_Base, отвязывает и планирует EV_SetOwner NULL через 200мс (бросает удерживаемую ragdoll/артикулированную фигуру).
	void					Event_ThrowAF( void );
	// [EN] Event_SetAngles: sets current_yaw to ang.yaw and rebuilds viewAxis from it. / [RU] Event_SetAngles: задаёт current_yaw = ang.yaw и перестраивает viewAxis.
	void					Event_SetAngles( idAngles const &ang );
	// [EN] Event_GetAngles: returns idVec3(0, current_yaw, 0) (current yaw as an angle vector). / [RU] Event_GetAngles: возвращает idVec3(0, current_yaw, 0) (текущий yaw как вектор углов).
	void					Event_GetAngles( void );
	// [EN] Event_RealKill: sets health=0, rests/reset articulated figure physics if loaded, and calls Killed(this,this,0,vec3_zero,INVALID_JOINT) immediately. / [RU] Event_RealKill: ставит health=0, сбрасывает покой/физику артикулированной фигуры при наличии и немедленно вызывает Killed(this,this,0,vec3_zero,INVALID_JOINT).
	void					Event_RealKill( void );
	// [EN] Event_Kill: posts AI_RealKill with 0 delay (kills on next event processing). / [RU] Event_Kill: ставит AI_RealKill с задержкой 0 (убивает при следующей обработке событий).
	void					Event_Kill( void );
	// [EN] Event_WakeOnFlashlight: sets wakeOnFlashlight = (enable != 0). / [RU] Event_WakeOnFlashlight: ставит wakeOnFlashlight = (enable != 0).
	void					Event_WakeOnFlashlight( int enable );
	// [EN] Event_LocateEnemy: if an enemy exists, gets its AAS location (lastReachableEnemyPos/area) and updates SetEnemyPosition/UpdateEnemyPosition immediately. / [RU] Event_LocateEnemy: при наличии врага получает его AAS-локацию (lastReachableEnemyPos/зону) и сразу вызывает SetEnemyPosition/UpdateEnemyPosition.
	void					Event_LocateEnemy( void );
	// [EN] Event_KickObstacles: chooses kickEnt or move.obstacle; direction is toward it from the monster origin (or viewAxis if none) and calls KickObstacles(dir, force, obEnt). / [RU] Event_KickObstacles: выбирает kickEnt или move.obstacle; направление — к нему от origin монстра (или viewAxis если нет) и вызывает KickObstacles(dir, force, obEnt).
	void					Event_KickObstacles( idEntity *kickEnt, float force );
	// [EN] Event_GetObstacle: returns move.obstacle entity or NULL. / [RU] Event_GetObstacle: возвращает сущность move.obstacle или NULL.
	void					Event_GetObstacle( void );
	// [EN] Event_PushPointIntoAAS: finds the reachable AAS area for pos and pushes pos into that area (aas->PushPointIntoAreaNum); returns the corrected vector or the original pos if no area. / [RU] Event_PushPointIntoAAS: находит достижимую AAS-зону для pos и вдвигает pos в неё (aas->PushPointIntoAreaNum); возвращает исправленный вектор или исходный pos, если зоны нет.
	void					Event_PushPointIntoAAS( const idVec3 &pos );
	// [EN] Event_GetTurnRate: returns turnRate. / [RU] Event_GetTurnRate: возвращает turnRate.
	void					Event_GetTurnRate( void );
	// [EN] Event_SetTurnRate: sets turnRate = rate. / [RU] Event_SetTurnRate: задаёт turnRate = rate.
	void					Event_SetTurnRate( float rate );
	// [EN] Event_AnimTurn: sets turnVel=0 and configures an animation-driven turn of `angles` degrees: records anim_turn_yaw/current_yaw and clamped anim_turn_amount; when angles==0 resets leg/torso synced anim weights. Used for scripted turning animations. / [RU] Event_AnimTurn: ставит turnVel=0 и настраивает поворот анимацией на `angles` градусов: запоминает anim_turn_yaw/current_yaw и ограниченный anim_turn_amount; при angles==0 сбрасывает synced-веса анимаций ног/торса. Для сценарных анимаций поворота.
	void					Event_AnimTurn( float angles );
	// [EN] Event_AllowHiddenMovement: sets allowHiddenMovement = (enable != 0). / [RU] Event_AllowHiddenMovement: ставит allowHiddenMovement = (enable != 0).
	void					Event_AllowHiddenMovement( int enable );
	// [EN] Event_TriggerParticles: calls TriggerParticles(jointName) to start emitters at that joint. / [RU] Event_TriggerParticles: вызывает TriggerParticles(jointName) для запуска эмиттеров на этой кости.
	void					Event_TriggerParticles( const char *jointName );
	// [EN] Event_FindActorsInBounds: lists actors touching bounds mins..maxs with CONTENTS_BODY, skips self/hidden/dead, returns the first live idActor or NULL. / [RU] Event_FindActorsInBounds: перебирает актёров, касающихся bounds mins..maxs с CONTENTS_BODY, пропускает себя/скрытых/мёртвых, возвращает первого живого idActor или NULL.
	void					Event_FindActorsInBounds( const idVec3 &mins, const idVec3 &maxs );
	// [EN] Event_CanReachPosition: returns true if pos has a reachable AAS area and PathToGoal finds a path there from the monster's area. / [RU] Event_CanReachPosition: возвращает true, если у pos есть достижимая AAS-зона и PathToGoal находит путь от зоны монстра.
	void 					Event_CanReachPosition( const idVec3 &pos );
	// [EN] Event_CanReachEntity: for non-flyers requires ent floor position and rejects actors on ladders; for flyers uses origin; then returns whether an AAS PathToGoal exists to it. / [RU] Event_CanReachEntity: для не-летунов требует позицию на полу и отклоняет актёров на лестницах; для летунов берёт origin; затем возвращает, есть ли AAS-путь PathToGoal к ней.
	void 					Event_CanReachEntity( idEntity *ent );
	// [EN] Event_CanReachEnemy: returns false if no enemy or enemy is on a ladder (non-flyers); gets enemy AAS location/origin and returns whether PathToGoal exists from the monster. / [RU] Event_CanReachEnemy: false если врага нет или враг на лестнице (не-летуны); берёт AAS-локацию/origin врага и возвращает, есть ли путь PathToGoal от монстра.
	void					Event_CanReachEnemy( void );
	// [EN] Event_GetReachableEntityPosition: returns ent's floor position pushed into its AAS area (for flyers ent origin); returns vec3_zero when no floor/ladder applies. / [RU] Event_GetReachableEntityPosition: возвращает позицию ent на полу, вдвинутую в её AAS-зону (для летунов origin ent); vec3_zero если пол не найден/лестница.
	void					Event_GetReachableEntityPosition( idEntity *ent );
};

/*
====================
[EN] idCombatNode: entity (derived from idEntity) that marks a tactical firing
     spot. It defines a horizontal cone (from the entity's axis +/- fov/2,
     between min_dist and max_dist along its forward axis, and between
     min_height and max_height vertically) via EntityInView(). AI scripts use it
     through Event_FindEnemyInCombatNodes, Event_GetCombatNode and
     Event_EnemyInCombatCone to decide if a player is visible in a combat node
     or where a monster should move to shoot/ambush. Can be toggled by
     triggers (Event_Activate), start disabled via start_off, and can be
     marked use_once on use.
[RU] idCombatNode: сущность (наследник idEntity), обозначающая тактическую
     огневую точку. Задаёт горизонтальный конус (от оси сущности +/- fov/2,
     между min_dist и max_dist вдоль передней оси и между min_height и
     max_height по вертикали) через EntityInView(). AI-скрипты используют её
     через Event_FindEnemyInCombatNodes, Event_GetCombatNode и
     Event_EnemyInCombatCone, чтобы понять, виден ли игрок в боевом узле и куда
     монстру идти для стрельбы/засады. Переключается триггерами
     (Event_Activate), может стартовать выключенной (start_off) и помечаться
     use_once при использовании.
====================
*/
class idCombatNode : public idEntity {
public:
	// [EN] CLASS_PROTOTYPE(idCombatNode): registers the class type/event table (EV_Activate, EV_CombatNode_MarkUsed). / [RU] CLASS_PROTOTYPE(idCombatNode): регистрирует тип класса/таблицу событий (EV_Activate, EV_CombatNode_MarkUsed).
	CLASS_PROTOTYPE( idCombatNode );

						// [EN] Constructor: zeroes min/max distance, cone_dist, heights, cone vectors and offset, and sets disabled=false. / [RU] Конструктор: обнуляет min/max дистанции, cone_dist, высоты, векторы конуса и offset, ставит disabled=false.
						idCombatNode();

	// [EN] Save: writes combat-node fields (min/max_dist, cone_dist, min/max_height, cone_left/right, offset, disabled) to a savegame. / [RU] Save: записывает поля боевого узла (min/max_dist, cone_dist, min/max_height, cone_left/right, offset, disabled) в сохранение.
	void				Save( idSaveGame *savefile ) const;
	// [EN] Restore: reads the fields saved by Save() in the same order. / [RU] Restore: читает поля, записанные Save(), в том же порядке.
	void				Restore( idRestoreGame *savefile );

	// [EN] Spawn: reads spawnArgs min, max, height, fov (default 60), offset, computes cone_left/cone_right direction vectors from the entity yaw and fov, sets min_height/max_height around origin+offset, and sets disabled = start_off. / [RU] Spawn: читает spawnArgs min, max, height, fov (по умолчанию 60), offset, вычисляет направляющие векторы cone_left/cone_right из yaw сущности и fov, ставит min_height/max_height вокруг origin+offset и задаёт disabled = start_off.
	void				Spawn( void );
	// [EN] IsDisabled: returns the disabled flag (true = node cannot be used by AI until activated). / [RU] IsDisabled: возвращает флаг disabled (true = узел недоступен ИИ до активации).
	bool				IsDisabled( void ) const;
	// [EN] EntityInView: returns true if actor (alive) at pos lies in the combat node's firing volume: height between min_height and max_height, forward-axis distance between min_dist and max_dist, and within both cone_left/cone_right half-planes (fov cone). Used to judge if an enemy can be attacked from this node. / [RU] EntityInView: возвращает true, если актёр (живой) в позиции pos попадает в объём огня боевого узла: высота между min_height и max_height, дистанция по передней оси между min_dist и max_dist и внутри обеих полуплоскостей cone_left/cone_right (конус fov). Определяет, можно ли атаковать врага из этого узла.
	bool				EntityInView( idActor *actor, const idVec3 &pos );
	// [EN] DrawDebugInfo: debug renderer that draws each idCombatNode's cone/height volume and bounds (grey disabled, yellow if local player inside, red otherwise); called from Game_local debug draw when enabled; no gameplay effect. / [RU] DrawDebugInfo: отладочная отрисовка конусов/высоты и габаритов каждого idCombatNode (серый — выключен, жёлтый — локальный игрок внутри, красный — иначе); вызывается из отладки Game_local; на геймплей не влияет.
	static void			DrawDebugInfo( void );

private:
	// [EN] min_dist: minimum forward distance from the node origin where the cone starts (spawn arg min). / [RU] min_dist: минимальная дистанция вперёд от origin узла, где начинается конус (spawn-аргумент min).
	float				min_dist;
	// [EN] max_dist: maximum forward distance from the node origin where the cone ends (spawn arg max). / [RU] max_dist: максимальная дистанция вперёд от origin узла, где конус заканчивается (spawn-аргумент max).
	float				max_dist;
	// [EN] cone_dist: helper/debug value for the cone distance along the axis (declared in header; used in debug drawing; not set in Spawn). / [RU] cone_dist: вспомогательное/отладочное значение дистанции конуса вдоль оси (объявлено в заголовке; используется в отладочной отрисовке; в Spawn не задаётся).
	float				cone_dist;
	// [EN] min_height: bottom of the allowed height band (origin.z+offset.z - height/2) (spawn arg height). / [RU] min_height: нижняя граница допустимой высоты (origin.z+offset.z - height/2) (spawn-аргумент height).
	float				min_height;
	// [EN] max_height: top of the allowed height band (min_height + height) (spawn arg height). / [RU] max_height: верхняя граница допустимой высоты (min_height + height) (spawn-аргумент height).
	float				max_height;
	// [EN] cone_left: world direction vector of the left boundary of the horizontal field-of-view cone. / [RU] cone_left: мировой направляющий вектор левой границы горизонтального конуса обзора.
	idVec3				cone_left;
	// [EN] cone_right: world direction vector of the right boundary of the horizontal field-of-view cone. / [RU] cone_right: мировой направляющий вектор правой границы горизонтального конуса обзора.
	idVec3				cone_right;
	// [EN] offset: local offset added to the node origin for the cone center/height band (spawn arg offset). / [RU] offset: локальное смещение, добавляемое к origin узла для центра конуса/полосы высоты (spawn-аргумент offset).
	idVec3				offset;
	// [EN] disabled: when true the node is ignored by AI lookups; initialized from start_off and toggled by Event_Activate. / [RU] disabled: если true, узел игнорируется поиском ИИ; инициализируется из start_off и переключается Event_Activate.
	bool				disabled;

	// [EN] Event_Activate: EV_Activate handler toggling disabled (enabled/disabled on each trigger activation). / [RU] Event_Activate: обработчик EV_Activate, переключающий disabled (вкл/выкл при каждом срабатывании триггера).
	void				Event_Activate( idEntity *activator );
	// [EN] Event_MarkUsed: EV_CombatNode_MarkUsed handler: if spawn arg use_once is true, sets disabled = true so the node is used only once. / [RU] Event_MarkUsed: обработчик EV_CombatNode_MarkUsed: если spawn-аргумент use_once истинен, ставит disabled = true, чтобы узел использовался только один раз.
	void				Event_MarkUsed( void );
};

// [EN] End of AI.h include guard (defines no code; closes the __AI_H__ block). / [RU] Конец защиты включения AI.h (кода не добавляет; закрывает блок __AI_H__).
#endif /* !__AI_H__ */
