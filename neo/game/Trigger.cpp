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
[EN] File overview (Trigger.cpp): implementations of Doom 3's trigger volume
     entities (idTrigger family). Triggers are invisible brush entities whose
     physics/clip contents detect touches (EV_Touch) or activations
     (EV_Activate); when fired they call ActivateTargets() to activate target
     entities and optionally run the script function named by spawnarg "call".
     Subclasses add repeat/cooldown/random wait (idTrigger_Multi), name-filtered
     activation (idTrigger_EntityName), periodic firing (idTrigger_Timer),
     activation counting (idTrigger_Count), touch damage (idTrigger_Hurt),
     screen fade (idTrigger_Fade) and continuous overlap scripting
     (idTrigger_Touch). Triggers drive doors, lights, scripted sequences,
     traps, damage volumes and level events in gameplay, while DrawDebugInfo
     only adds developer visualization.
[RU] Обзор файла (Trigger.cpp): реализации сущностей-триггеров Doom 3
     (семейство idTrigger). Триггеры — невидимые brush-сущности, чьё содержимое
     физики/клипа ловит касания (EV_Touch) или активации (EV_Activate); при
     срабатывании вызывают ActivateTargets() для активации целевых сущностей и
     при желании запускают функцию скрипта из spawnarg "call". Наследники
     добавляют повтор/паузу/случайную задержку (idTrigger_Multi), активацию по
     имени (idTrigger_EntityName), периодический запуск (idTrigger_Timer),
     подсчёт активаций (idTrigger_Count), урон при касании (idTrigger_Hurt),
     затемнение экрана (idTrigger_Fade) и постоянную проверку перекрытия
     (idTrigger_Touch). Триггеры управляют дверями, светом, скриптовыми
     сценами, ловушками, зонами урона и событиями уровня в геймплее, а
     DrawDebugInfo — только отладочная визуализация для разработчика.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, idEntity, idThread, script program, physics/clip and render debug APIs used by triggers. / [RU] Главный заголовок игры: gameLocal, idEntity, idThread, программа скриптов, физика/клип и отладочный рендер для триггеров.
#include "Game_local.h"


/*
===============================================================================

  idTrigger

===============================================================================
*/

// [EN] Existing section banner "idTrigger" above translated: define EV_Enable event ("enable", no args) used by scripts/entities to re-enable a trigger's clip and CONTENTS_TRIGGER. / [RU] Перевод баннера «idTrigger» выше: определить событие EV_Enable ("enable", без аргументов) для повторного включения клипа и CONTENTS_TRIGGER триггера скриптами/сущностями.
const idEventDef EV_Enable( "enable", NULL );
// [EN] Define EV_Disable event ("disable", no args) used to clear trigger contents and disable its clip so it stops reacting. / [RU] Определить событие EV_Disable ("disable", без аргументов) для очистки содержимого триггера и отключения клипа, чтобы он перестал реагировать.
const idEventDef EV_Disable( "disable", NULL );

// [EN] Register idTrigger in class system as subclass of idEntity with event table. / [RU] Зарегистрировать idTrigger в системе классов как наследника idEntity с таблицей событий.
CLASS_DECLARATION( idEntity, idTrigger )
	// [EN] Map EV_Enable event to idTrigger::Event_Enable (calls Enable()). / [RU] Связать событие EV_Enable с idTrigger::Event_Enable (вызывает Enable()).
	EVENT( EV_Enable,	idTrigger::Event_Enable )
	// [EN] Map EV_Disable event to idTrigger::Event_Disable (calls Disable()). / [RU] Связать событие EV_Disable с idTrigger::Event_Disable (вызывает Disable()).
	EVENT( EV_Disable,	idTrigger::Event_Disable )
// [EN] Close idTrigger event table. / [RU] Закрыть таблицу событий idTrigger.
END_CLASS

/*
================
idTrigger::DrawDebugInfo
================
*/
/*
================
[EN] idTrigger::DrawDebugInfo: developer debug renderer (called when
     g_showTargets debug mode is enabled; assumes local player exists). Draws
     for every spawned trigger entity (physics contents include CONTENTS_TRIGGER
     or CONTENTS_FLASHLIGHT_TRIGGER):
       - considers it visible if its abs bounds intersect viewBounds (512-unit
         cube around player physics origin) or any target's abs bounds intersect
         it; skips otherwise;
       - draws orange DebugBounds of trigger abs bounds;
       - if trigger bounds intersect viewTextBounds (128-unit cube), draws
         trigger name and entityDef name at box center, and if trigger is
         idTrigger with resolved scriptFunction, draws "call script '<name>'"
         label below center;
       - for every target entity: draws yellow DebugArrow from trigger bounds
         center to target physics origin (size 10, flags 0), green DebugBounds
         of a 8x8x8 box at target origin, and if target bounds in
         viewTextBounds draws target name at its center.
     Only visual debug overlay; no gameplay state changed.
[RU] idTrigger::DrawDebugInfo: отладочная отрисовка разработчика (вызывается
     при включённом g_showTargets; предполагает наличие локального игрока).
     Для каждой заспавненной сущности-триггера (содержимое физики включает
     CONTENTS_TRIGGER или CONTENTS_FLASHLIGHT_TRIGGER):
       - считается видимой, если её abs bounds пересекают viewBounds (куб 512
         вокруг origin физики игрока) или пересекаются с abs bounds любой её
         цели; иначе пропуск;
       - рисует оранжевые DebugBounds триггера;
       - если bounds триггера в viewTextBounds (куб 128), рисует имя триггера и
         entityDef-имя в центре бокса, а для idTrigger с найденной
         scriptFunction — подпись "call script '<имя>'" ниже центра;
       - для каждой цели: жёлтую DebugArrow из центра бокса триггера в origin
         физики цели (размер 10, флаги 0), зелёные DebugBounds бокса 8x8x8 у
         origin цели и, если цель в viewTextBounds, её имя в центре.
     Только визуальный отладочный оверлей; состояние игры не меняет.
================
*/
void idTrigger::DrawDebugInfo( void ) {
	// [EN] Local matrix: local player view orientation for debug text/offset directions. / [RU] Локальная матрица: ориентация вида игрока для отладочного текста/смещений.
	idMat3		axis = gameLocal.GetLocalPlayer()->viewAngles.ToMat3();
	// [EN] Local vector: up offset (5 units along view up axis axis[2]). / [RU] Локальный вектор: смещение вверх (5 единиц по оси вверх axis[2]).
	idVec3		up = axis[ 2 ] * 5.0f;
	// [EN] Local bounds centered at local player physics origin for text label visibility. / [RU] Локальные границы у origin физики игрока для видимости текстовых подписей.
	idBounds	viewTextBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	// [EN] Local bounds centered at local player physics origin for trigger/target visibility. / [RU] Локальные границы у origin физики игрока для видимости триггеров/целей.
	idBounds	viewBounds( gameLocal.GetLocalPlayer()->GetPhysics()->GetOrigin() );
	// [EN] Local bounds: small 8x8x8 unit box (-4..4) drawn at target origins. / [RU] Локальные границы: малый бокс 8x8x8 (-4..4) у origin целей.
	idBounds	box( idVec3( -4.0f, -4.0f, -4.0f ), idVec3( 4.0f, 4.0f, 4.0f ) );
	// [EN] Local pointer: iterated spawned entity / trigger. / [RU] Локальный указатель: перебираемая сущность/триггер.
	idEntity	*ent;
	// [EN] Local pointer: target entity of current trigger. / [RU] Локальный указатель: целевая сущность текущего триггера.
	idEntity	*target;
	// [EN] Local loop index for targets list. / [RU] Локальный индекс цикла по списку целей.
	int			i;
	// [EN] Local flag: whether current trigger should be shown (near view or targets). / [RU] Локальный флаг: показывать ли триггер (рядом с видом или целями).
	bool		show;
	// [EN] Local pointer: script function bound to trigger type (for label). / [RU] Локальный указатель: функция скрипта триггера (для подписи).
	const function_t *func;

	// [EN] Expand text visibility bounds by 128 units. / [RU] Расширить границы видимости текста на 128 единиц.
	viewTextBounds.ExpandSelf( 128.0f );
	// [EN] Expand trigger/target visibility bounds by 512 units. / [RU] Расширить границы видимости триггеров/целей на 512 единиц.
	viewBounds.ExpandSelf( 512.0f );
	// [EN] Iterate every spawned entity through spawnNode list. / [RU] Перебрать все сущности по списку spawnNode.
	for( ent = gameLocal.spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {
		// [EN] Is this entity a trigger volume (normal or flashlight trigger contents)? / [RU] Это триггерный объём (обычный или flashlight trigger)?
		if ( ent->GetPhysics()->GetContents() & ( CONTENTS_TRIGGER | CONTENTS_FLASHLIGHT_TRIGGER ) ) {
			// [EN] Show trigger if its absolute bounds intersect viewBounds. / [RU] Показывать триггер, если его абсолютные границы пересекают viewBounds.
			show = viewBounds.IntersectsBounds( ent->GetPhysics()->GetAbsBounds() );
			// [EN] Not yet visible: also check whether any target is near player. / [RU] Ещё не видно: проверить, есть ли рядом с игроком хотя бы одна цель.
			if ( !show ) {
				// [EN] Loop over trigger's target list. / [RU] Цикл по списку целей триггера.
				for( i = 0; i < ent->targets.Num(); i++ ) {
					// [EN] Resolve safe entity pointer of target i. / [RU] Получить безопасный указатель цели i.
					target = ent->targets[ i ].GetEntity();
					// [EN] Valid target whose abs bounds intersect viewBounds? / [RU] Цель существует и её abs bounds пересекают viewBounds?
					if ( target && viewBounds.IntersectsBounds( target->GetPhysics()->GetAbsBounds() ) ) {
						// [EN] Show trigger because target near player. / [RU] Показать триггер, т.к. цель рядом с игроком.
						show = true;
						// [EN] Stop searching targets. / [RU] Прекратить поиск целей.
						break;
					}
				}
			}

			// [EN] Skip trigger not visible and with no visible targets. / [RU] Пропустить триггер, невидимый и без видимых целей.
			if ( !show ) {
				// [EN] Continue to next entity. / [RU] Перейти к следующей сущности.
				continue;
			}

			// [EN] Draw orange debug bounds of trigger. / [RU] Нарисовать оранжевые отладочные границы триггера.
			gameRenderWorld->DebugBounds( colorOrange, ent->GetPhysics()->GetAbsBounds() );
			// [EN] Are trigger bounds close enough for text labels? / [RU] Границы триггера достаточно близки для текстовых подписей?
			if ( viewTextBounds.IntersectsBounds( ent->GetPhysics()->GetAbsBounds() ) ) {
				// [EN] Draw trigger entity name at bounds center. / [RU] Нарисовать имя сущности триггера в центре границ.
				gameRenderWorld->DrawText( ent->name.c_str(), ent->GetPhysics()->GetAbsBounds().GetCenter(), 0.1f, colorWhite, axis, 1 );
				// [EN] Draw entityDef name offset upward above trigger center. / [RU] Нарисовать имя entityDef со смещением вверх от центра триггера.
				gameRenderWorld->DrawText( ent->GetEntityDefName(), ent->GetPhysics()->GetAbsBounds().GetCenter() + up, 0.1f, colorWhite, axis, 1 );
				// [EN] Is this entity specifically base idTrigger (with script function accessor) or another trigger subclass? / [RU] Это именно базовый idTrigger (с доступом к scriptFunction) или другой триггер?
				if ( ent->IsType( idTrigger::Type ) ) {
					// [EN] Read bound script function from idTrigger entity. / [RU] Прочитать привязанную функцию скрипта у сущности idTrigger.
					func = static_cast<idTrigger *>( ent )->GetScriptFunction();
				// [EN] Other entity type (non-idTrigger trigger volume like flashlight zone?): no script label. / [RU] Другой тип (не idTrigger): функция скрипта не показывается.
				} else {
					// [EN] No script function for non-idTrigger entity. / [RU] Нет функции скрипта для не-idTrigger.
					func = NULL;
				}

				// [EN] Has script function to display? / [RU] Есть функция скрипта для отображения?
				if ( func ) {
					// [EN] Draw "call script '<name>'" label below trigger center. / [RU] Нарисовать подпись "call script '<имя>'" ниже центра триггера.
					gameRenderWorld->DrawText( va( "call script '%s'", func->Name() ), ent->GetPhysics()->GetAbsBounds().GetCenter() - up, 0.1f, colorWhite, axis, 1 );
				}
			}

			// [EN] Loop over all targets of the trigger to draw arrows. / [RU] Цикл по всем целям триггера для рисования стрелок.
			for( i = 0; i < ent->targets.Num(); i++ ) {
				// [EN] Resolve target entity i. / [RU] Получить сущность цели i.
				target = ent->targets[ i ].GetEntity();
				// [EN] Valid target exists? / [RU] Цель существует?
				if ( target ) {
					// [EN] Draw yellow arrow from trigger bounds center to target physics origin (size 10). / [RU] Нарисовать жёлтую стрелку из центра триггера в origin физики цели (размер 10).
					gameRenderWorld->DebugArrow( colorYellow, ent->GetPhysics()->GetAbsBounds().GetCenter(), target->GetPhysics()->GetOrigin(), 10, 0 );
					// [EN] Draw green small debug box at target origin. / [RU] Нарисовать зелёный малый отладочный бокс у origin цели.
					gameRenderWorld->DebugBounds( colorGreen, box, target->GetPhysics()->GetOrigin() );
					// [EN] Target close enough for its name label? / [RU] Цель достаточно близка для подписи имени?
					if ( viewTextBounds.IntersectsBounds( target->GetPhysics()->GetAbsBounds() ) ) {
						// [EN] Draw target entity name at target bounds center. / [RU] Нарисовать имя целевой сущности в центре её границ.
						gameRenderWorld->DrawText( target->name.c_str(), target->GetPhysics()->GetAbsBounds().GetCenter(), 0.1f, colorWhite, axis, 1 );
					}
				}
			}
		}
	}
}

/*
================
idTrigger::Enable
================
*/
/*
================
[EN] idTrigger::Enable: re-enables the trigger volume: sets physics
     CONTENTS_TRIGGER and calls EnableClip() so the collision clip participates
     in traces/touches again. Called on spawn/EV_Enable and by subclasses; lets
     the trigger detect touches/activations again in gameplay.
[RU] idTrigger::Enable: снова включает триггерный объём: ставит физике
     CONTENTS_TRIGGER и вызывает EnableClip(), чтобы клип столкновений снова
     участвовал в трассировках/касаниях. Вызывается при спавне/EV_Enable и
     наследниками; позволяет триггеру снова ловить касания/активации в игре.
================
*/
void idTrigger::Enable( void ) {
	// [EN] Mark physics contents as trigger volume. / [RU] Пометить содержимое физики как триггерный объём.
	GetPhysics()->SetContents( CONTENTS_TRIGGER );
	// [EN] Enable collision clip so the trigger is active for touches. / [RU] Включить клип столкновений, чтобы триггер ловил касания.
	GetPhysics()->EnableClip();
}

/*
================
idTrigger::Disable
================
*/
/*
================
[EN] idTrigger::Disable: turns the trigger inert while keeping it linked:
     existing comment above notes it may be relinked if bound to another object
     so contents are cleared too: SetContents(0) and DisableClip(). No touches
     or activations can reach it until Enable()/EV_Enable; affects gameplay
     doors/scripts driven by this trigger.
[RU] idTrigger::Disable: делает триггер неактивным, оставляя привязанным;
     комментарий выше отмечает возможную перепривязку к другому объекту,
     поэтому содержимое тоже очищается: SetContents(0) и DisableClip(). Касания
     и активации не доходят до него до Enable()/EV_Enable; влияет на игровые
     двери/скрипты, управляемые этим триггером.
================
*/
void idTrigger::Disable( void ) {
	// we may be relinked if we're bound to another object, so clear the contents as well
	// [EN] Existing comment above translated: clear physics contents to 0 (no trigger detection) in addition to disabling clip. / [RU] Перевод комментария выше: очистить содержимое физики в 0 (нет обнаружения триггера) дополнительно к отключению клипа.
	GetPhysics()->SetContents( 0 );
	// [EN] Disable collision clip so physics no longer tests this trigger volume. / [RU] Отключить клип столкновений, чтобы физика больше не проверяла объём триггера.
	GetPhysics()->DisableClip();
}

/*
================
idTrigger::CallScript
================
*/
/*
================
[EN] idTrigger::CallScript: if the trigger has a resolved scriptFunction
     (from spawnarg "call"), creates a new idThread bound to that function and
     starts it with DelayedStart(0) (executes on the next script thread slice).
     Enables scripted level events when a trigger fires; no-op if no script.
[RU] idTrigger::CallScript: если у триггера есть найденная scriptFunction (из
     spawnarg "call"), создаёт новый idThread с этой функцией и запускает его
     через DelayedStart(0) (выполнится в ближайшем слоте потоков скриптов).
     Позволяет скриптовые события уровня при срабатывании триггера; если скрипта
     нет — ничего не делает.
================
*/
void idTrigger::CallScript( void ) const {
	// [EN] Local pointer: newly created script thread. / [RU] Локальный указатель: создаваемый поток скрипта.
	idThread *thread;

	// [EN] Has a script function been bound? / [RU] Привязана ли функция скрипта?
	if ( scriptFunction ) {
		// [EN] Allocate new script thread running scriptFunction. / [RU] Создать новый поток скрипта для scriptFunction.
		thread = new idThread( scriptFunction );
		// [EN] Schedule thread start with 0 ms delay (next thread update). / [RU] Запланировать запуск потока с задержкой 0 мс (на следующем обновлении потоков).
		thread->DelayedStart( 0 );
	}
}

/*
================
idTrigger::GetScriptFunction
================
*/
/*
================
[EN] idTrigger::GetScriptFunction: returns the script function pointer bound
     to this trigger (resolved from "call" spawnarg, or NULL). Used by debug
     drawing and editor inspection; const accessor, no gameplay change.
[RU] idTrigger::GetScriptFunction: возвращает указатель функции скрипта,
     привязанной к триггеру (из spawnarg "call", или NULL). Используется
     отладочной отрисовкой и инспектором; const-аксессор, игру не меняет.
@return [EN] Script function pointer or NULL / [RU] Указатель функции скрипта или NULL
================
*/
const function_t *idTrigger::GetScriptFunction( void ) const {
	// [EN] Return stored script function pointer. / [RU] Вернуть сохранённый указатель функции скрипта.
	return scriptFunction;
}

/*
================
idTrigger::Save
================
*/
/*
================
[EN] idTrigger::Save: saves trigger's script binding as a string (script
     function name, or empty string when scriptFunction==NULL) for savegames.
     Restore resolves the name back through gameLocal.program. Affects restore
     of scripted triggers after loading a saved game.
[RU] idTrigger::Save: сохраняет привязку скрипта строкой (имя функции скрипта
     или пустую строку при scriptFunction==NULL) в сохранение. Restore находит
     имя заново через gameLocal.program. Влияет на восстановление скриптовых
     триггеров после загрузки сохранения.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger::Save( idSaveGame *savefile ) const {
	// [EN] Script function bound? / [RU] Функция скрипта задана?
	if ( scriptFunction ) {
		// [EN] Write script function name to savegame. / [RU] Записать имя функции скрипта в сохранение.
		savefile->WriteString( scriptFunction->Name() );
	// [EN] No script function: write empty string marker. / [RU] Функции нет: записать пустую строку.
	} else {
		// [EN] Write empty string. / [RU] Записать пустую строку.
		savefile->WriteString( "" );
	}
}

/*
================
idTrigger::Restore
================
*/
/*
================
[EN] idTrigger::Restore: reads saved script function name; if non-empty finds
     it in gameLocal.program (FindFunction) and warns (message still says
     idTrigger_Multi) when missing, otherwise sets scriptFunction=NULL.
     Restores script callback of trigger so it works after load.
[RU] idTrigger::Restore: читает сохранённое имя функции скрипта; если оно
     непустое, ищет его в gameLocal.program (FindFunction) и предупреждает
     (сообщение всё ещё говорит idTrigger_Multi) при отсутствии, иначе ставит
     scriptFunction=NULL. Восстанавливает скриптовый вызов триггера после
     загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger::Restore( idRestoreGame *savefile ) {
	// [EN] Local string: function name read from savegame. / [RU] Локальная строка: имя функции из сохранения.
	idStr funcname;
	// [EN] Read saved function name. / [RU] Прочитать сохранённое имя функции.
	savefile->ReadString( funcname );
	// [EN] Non-empty function name? / [RU] Имя функции непустое?
	if ( funcname.Length() ) {
		// [EN] Resolve function by name in current script program. / [RU] Найти функцию по имени в текущей программе скриптов.
		scriptFunction = gameLocal.program.FindFunction( funcname );
		// [EN] Function missing from program? / [RU] Функция отсутствует в программе?
		if ( scriptFunction == NULL ) {
			// [EN] Warn about unknown script function at saved trigger location (original warning text uses idTrigger_Multi). / [RU] Предупредить о неизвестной функции скрипта у триггера (текст оригинала использует idTrigger_Multi).
			gameLocal.Warning( "idTrigger_Multi '%s' at (%s) calls unknown function '%s'", name.c_str(), GetPhysics()->GetOrigin().ToString(0), funcname.c_str() );
		}
	// [EN] Empty saved name: no script function. / [RU] Пустое имя: функции скрипта нет.
	} else {
		// [EN] Clear script function pointer. / [RU] Очистить указатель функции скрипта.
		scriptFunction = NULL;
	}
}

/*
================
idTrigger::Event_Enable
================
*/
/*
================
[EN] idTrigger::Event_Enable: EV_Enable event handler; simply calls Enable()
     to restore CONTENTS_TRIGGER and clip activation. Scripts/entities can
     re-enable a disabled trigger.
[RU] idTrigger::Event_Enable: обработчик события EV_Enable; просто вызывает
     Enable() для возврата CONTENTS_TRIGGER и включения клипа. Скрипты/
     сущности могут снова включить отключённый триггер.
================
*/
void idTrigger::Event_Enable( void ) {
	// [EN] Call Enable(). / [RU] Вызвать Enable().
	Enable();
}

/*
================
idTrigger::Event_Disable
================
*/
/*
================
[EN] idTrigger::Event_Disable: EV_Disable event handler; simply calls Disable()
     to clear contents and disable clip. Scripts/entities can turn a trigger
     off.
[RU] idTrigger::Event_Disable: обработчик события EV_Disable; просто вызывает
     Disable() для очистки содержимого и отключения клипа. Скрипты/сущности
     могут выключить триггер.
================
*/
void idTrigger::Event_Disable( void ) {
	// [EN] Call Disable(). / [RU] Вызвать Disable().
	Disable();
}

/*
================
idTrigger::idTrigger
================
*/
/*
================
[EN] idTrigger::idTrigger: constructor; initializes scriptFunction to NULL (no
     script callback until Spawn resolves "call"). Base state only.
[RU] idTrigger::idTrigger: конструктор; обнуляет scriptFunction (нет
     скриптового вызова до поиска "call" в Spawn). Только базовое состояние.
================
*/
idTrigger::idTrigger() {
	// [EN] No script function bound yet. / [RU] Функция скрипта ещё не привязана.
	scriptFunction = NULL;
}

/*
================
idTrigger::Spawn
================
*/
/*
================
[EN] idTrigger::Spawn: base trigger initialization. Sets physics contents to
     CONTENTS_TRIGGER (clip remains from brush model), reads optional spawnarg
     "call" (default ""), resolves it through gameLocal.program.FindFunction;
     warns with trigger name/origin/function if unknown, or stores NULL if no
     script. Trigger then can detect touches/activations; actual target firing
     depends on subclass/event handlers.
[RU] idTrigger::Spawn: базовая инициализация триггера. Ставит содержимое
     физики CONTENTS_TRIGGER (клип остаётся от brush-модели), читает
     необязательный spawnarg "call" (по умолчанию ""), ищет функцию в
     gameLocal.program.FindFunction; при отсутствии предупреждает с именем/
     позицией триггера/функции, иначе хранит NULL. Триггер готов ловить
     касания/активации; запуск целей зависит от наследника/обработчиков.
================
*/
void idTrigger::Spawn( void ) {
	// [EN] Mark physics as trigger volume so touches/activations detect it. / [RU] Пометить физику как триггерный объём для обнаружения касаний/активаций.
	GetPhysics()->SetContents( CONTENTS_TRIGGER );

	// [EN] Local string: spawnarg "call" script name (default empty). / [RU] Локальная строка: имя скрипта из spawnarg "call" (по умолчанию пусто).
	idStr funcname = spawnArgs.GetString( "call", "" );
	// [EN] Script function name specified? / [RU] Имя функции скрипта задано?
	if ( funcname.Length() ) {
		// [EN] Resolve script function by name in script program. / [RU] Найти функцию скрипта по имени в программе.
		scriptFunction = gameLocal.program.FindFunction( funcname );
		// [EN] Unknown function? / [RU] Функция не найдена?
		if ( scriptFunction == NULL ) {
			// [EN] Warn with trigger name, origin and requested function. / [RU] Предупредить с именем триггера, позицией и запрошенной функцией.
			gameLocal.Warning( "trigger '%s' at (%s) calls unknown function '%s'", name.c_str(), GetPhysics()->GetOrigin().ToString(0), funcname.c_str() );
		}
	// [EN] No "call" spawnarg: clear script function pointer. / [RU] Нет spawnarg "call": очистить указатель функции скрипта.
	} else {
		// [EN] Keep script function NULL. / [RU] Оставить функцию скрипта NULL.
		scriptFunction = NULL;
	}
}


/*
===============================================================================

  idTrigger_Multi

===============================================================================
*/

// [EN] Define EV_TriggerAction event "<triggerAction>" with format "e" (one entity argument: activator) used for delayed trigger firing. / [RU] Определить событие EV_TriggerAction "<triggerAction>" с форматом "e" (один аргумент-сущность: активатор) для отложенного срабатывания триггера.
const idEventDef EV_TriggerAction( "<triggerAction>", "e" );

// [EN] Register idTrigger_Multi as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Multi как наследника idTrigger в системе классов.
CLASS_DECLARATION( idTrigger, idTrigger_Multi )
	// [EN] Map touch event EV_Touch to Event_Touch. / [RU] Связать событие касания EV_Touch с Event_Touch.
	EVENT( EV_Touch,			idTrigger_Multi::Event_Touch )
	// [EN] Map activation event EV_Activate to Event_Trigger. / [RU] Связать событие активации EV_Activate с Event_Trigger.
	EVENT( EV_Activate,			idTrigger_Multi::Event_Trigger )
	// [EN] Map delayed EV_TriggerAction to Event_TriggerAction. / [RU] Связать отложенное EV_TriggerAction с Event_TriggerAction.
	EVENT( EV_TriggerAction,	idTrigger_Multi::Event_TriggerAction )
// [EN] Close idTrigger_Multi event table. / [RU] Закрыть таблицу событий idTrigger_Multi.
END_CLASS


/*
================
idTrigger_Multi::idTrigger_Multi
================
*/
/*
================
[EN] idTrigger_Multi::idTrigger_Multi: constructor; zeroes wait, random,
     delay, random_delay, nextTriggerTime, removeItem and touch/trigger flags
     (touchClient/Other false, triggerFirst/WithSelf false). Values are filled
     from spawnargs in Spawn()/Restore(); controls repeated trigger behavior.
[RU] idTrigger_Multi::idTrigger_Multi: конструктор; обнуляет wait, random,
     delay, random_delay, nextTriggerTime, removeItem и флаги касаний/триггера
     (touchClient/Other false, triggerFirst/WithSelf false). Значения
     заполняются из spawnargs в Spawn()/Restore(); управляют поведением
     повторного триггера.
================
*/
idTrigger_Multi::idTrigger_Multi( void ) {
	// [EN] wait cooldown seconds = 0 (Spawn sets default 0.5). / [RU] Пауза wait в секундах = 0 (Spawn ставит 0.5 по умолчанию).
	wait = 0.0f;
	// [EN] random cooldown spread seconds = 0. / [RU] Случайный разброс паузы random = 0.
	random = 0.0f;
	// [EN] delay before firing targets = 0 seconds. / [RU] Задержка перед запуском целей delay = 0 с.
	delay = 0.0f;
	// [EN] random spread of firing delay = 0 seconds. / [RU] Случайный разброс задержки random_delay = 0 с.
	random_delay = 0.0f;
	// [EN] Earliest next firing time (ms) = 0. / [RU] Ближайшее время следующего срабатывания (мс) = 0.
	nextTriggerTime = 0;
	// [EN] removeItem count/flag = 0. / [RU] Счётчик/флаг removeItem = 0.
	removeItem = 0;
	// [EN] Players cannot touch-trigger until configured by Spawn. / [RU] Игроки не могут запускать касанием до настройки в Spawn.
	touchClient = false;
	// [EN] Other entities cannot touch-trigger initially. / [RU] Другие сущности не могут запускать касанием изначально.
	touchOther = false;
	// [EN] triggerFirst disarmed initially. / [RU] Флаг triggerFirst сброшен.
	triggerFirst = false;
	// [EN] triggerWithSelf disabled initially (pass actual activator). / [RU] triggerWithSelf выключен (передаётся реальный активатор).
	triggerWithSelf = false;
}

/*
================
idTrigger_Multi::Save
================
*/
/*
================
[EN] idTrigger_Multi::Save: writes all persistent multi-trigger state in
     order: float wait, random, delay, random_delay; int nextTriggerTime;
     string requires; int removeItem; bool touchClient, touchOther,
     triggerFirst, triggerWithSelf. Used to restore trigger behavior after
     load; base idTrigger state is saved separately by entity framework.
[RU] idTrigger_Multi::Save: записывает всё постоянное состояние (в порядке):
     float wait, random, delay, random_delay; int nextTriggerTime; строку
     requires; int removeItem; bool touchClient, touchOther, triggerFirst,
     triggerWithSelf. Используется для восстановления поведения триггера
     после загрузки; база idTrigger сохраняется отдельно фреймворком сущностей.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_Multi::Save( idSaveGame *savefile ) const {
	// [EN] Save wait seconds. / [RU] Сохранить wait в секундах.
	savefile->WriteFloat( wait );
	// [EN] Save random cooldown spread. / [RU] Сохранить разброс паузы random.
	savefile->WriteFloat( random );
	// [EN] Save firing delay seconds. / [RU] Сохранить задержку delay.
	savefile->WriteFloat( delay );
	// [EN] Save random delay spread. / [RU] Сохранить разброс задержки random_delay.
	savefile->WriteFloat( random_delay );
	// [EN] Save next allowed trigger time (ms). / [RU] Сохранить время следующего срабатывания (мс).
	savefile->WriteInt( nextTriggerTime );
	// [EN] Save required inventory item string. / [RU] Сохранить строку требуемого предмета requires.
	savefile->WriteString( requires );
	// [EN] Save removeItem count/flag. / [RU] Сохранить removeItem.
	savefile->WriteInt( removeItem );
	// [EN] Save player-touch allowed flag. / [RU] Сохранить флаг касания игроком.
	savefile->WriteBool( touchClient );
	// [EN] Save other-entity touch allowed flag. / [RU] Сохранить флаг касания другими сущностями.
	savefile->WriteBool( touchOther );
	// [EN] Save triggerFirst arming flag. / [RU] Сохранить флаг triggerFirst.
	savefile->WriteBool( triggerFirst );
	// [EN] Save triggerWithSelf flag. / [RU] Сохранить флаг triggerWithSelf.
	savefile->WriteBool( triggerWithSelf );
}

/*
================
idTrigger_Multi::Restore
================
*/
/*
================
[EN] idTrigger_Multi::Restore: reads back all fields written by Save in the
     same order (wait, random, delay, random_delay, nextTriggerTime, requires,
     removeItem, touchClient, touchOther, triggerFirst, triggerWithSelf),
     restoring cooldown/delay/filter behavior after load. Base idTrigger restore
     happens in entity framework.
[RU] idTrigger_Multi::Restore: читает все поля, записанные Save, в том же
     порядке (wait, random, delay, random_delay, nextTriggerTime, requires,
     removeItem, touchClient, touchOther, triggerFirst, triggerWithSelf),
     восстанавливая паузы/задержки/фильтры после загрузки. База idTrigger
     восстанавливается фреймворком сущностей.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_Multi::Restore( idRestoreGame *savefile ) {
	// [EN] Restore wait seconds. / [RU] Восстановить wait.
	savefile->ReadFloat( wait );
	// [EN] Restore random cooldown spread. / [RU] Восстановить random.
	savefile->ReadFloat( random );
	// [EN] Restore delay seconds. / [RU] Восстановить delay.
	savefile->ReadFloat( delay );
	// [EN] Restore random delay spread. / [RU] Восстановить random_delay.
	savefile->ReadFloat( random_delay );
	// [EN] Restore next trigger time (ms). / [RU] Восстановить nextTriggerTime.
	savefile->ReadInt( nextTriggerTime );
	// [EN] Restore requires string. / [RU] Восстановить requires.
	savefile->ReadString( requires );
	// [EN] Restore removeItem. / [RU] Восстановить removeItem.
	savefile->ReadInt( removeItem );
	// [EN] Restore touchClient flag. / [RU] Восстановить touchClient.
	savefile->ReadBool( touchClient );
	// [EN] Restore touchOther flag. / [RU] Восстановить touchOther.
	savefile->ReadBool( touchOther );
	// [EN] Restore triggerFirst flag. / [RU] Восстановить triggerFirst.
	savefile->ReadBool( triggerFirst );
	// [EN] Restore triggerWithSelf flag. / [RU] Восстановить triggerWithSelf.
	savefile->ReadBool( triggerWithSelf );
}

/*
================
idTrigger_Multi::Spawn

"wait" : Seconds between triggerings, 0.5 default, -1 = one time only.
"call" : Script function to call when triggered
"random"	wait variance, default is 0
Variable sized repeatable trigger.  Must be targeted at one or more entities.
so, the basic time between firing is a random time between
(wait - random) and (wait + random)
================
*/
/*
================
[EN] idTrigger_Multi::Spawn: configures repeatable trigger from spawnargs.
     Original comment above: "wait" seconds between triggerings (0.5 default,
     -1 = one time only), "call" script function, "random" wait variance
     (default 0); variable sized repeatable trigger, must be targeted at one or
     more entities; basic time between firings is random between (wait-random)
     and (wait+random). Implementation reads wait/random/delay/random_delay
     floats (defaults 0.5/0/0/0); clamps random to wait-1 when random>=wait and
     wait>=0 (warning), same for random_delay>=delay; reads requires string,
     removeItem int, triggerFirst/triggerWithSelf bools; chooses touch filters:
     "anyTouch" -> both client+other, "noTouch" -> neither, "noClient" -> only
     other, default -> only client/player. Resets nextTriggerTime=0. Physics
     contents: "flashlight_trigger" -> CONTENTS_FLASHLIGHT_TRIGGER, otherwise
     CONTENTS_TRIGGER. Affects how/when gameplay triggers react to touches,
     uses and requires items.
[RU] idTrigger_Multi::Spawn: настраивает повторяемый триггер из spawnargs.
     Оригинальный комментарий выше: "wait" секунд между срабатываниями (0.5 по
     умолчанию, -1 = один раз), функция скрипта "call", разброс "random"
     (0), повторяемый триггер, который должен иметь цели; базовое время между
     срабатываниями случайно между (wait-random) и (wait+random). Реализация
     читает float wait/random/delay/random_delay (0.5/0/0/0); ограничивает
     random до wait-1 при random>=wait и wait>=0 (предупреждение), аналогично
     random_delay>=delay; читает строку requires, int removeItem, bool
     triggerFirst/triggerWithSelf; выбирает фильтры касаний: "anyTouch" — оба,
     "noTouch" — никого, "noClient" — только другие, по умолчанию — только
     игрок. Сбрасывает nextTriggerTime=0. Содержимое физики:
     "flashlight_trigger" -> CONTENTS_FLASHLIGHT_TRIGGER, иначе
     CONTENTS_TRIGGER. Влияет на то, как и когда игровые триггеры реагируют на
     касания/использование/предметы.
================
*/
void idTrigger_Multi::Spawn( void ) {
	// [EN] Read wait seconds (default 0.5) into wait. / [RU] Прочитать wait (по умолчанию 0.5) в wait.
	spawnArgs.GetFloat( "wait", "0.5", wait );
	// [EN] Read random cooldown variance (default 0) into random. / [RU] Прочитать разброс паузы random (по умолчанию 0).
	spawnArgs.GetFloat( "random", "0", random );
	// [EN] Read activation delay seconds (default 0) into delay. / [RU] Прочитать задержку delay (по умолчанию 0).
	spawnArgs.GetFloat( "delay", "0", delay );
	// [EN] Read random delay variance (default 0) into random_delay. / [RU] Прочитать разброс задержки random_delay (по умолчанию 0).
	spawnArgs.GetFloat( "random_delay", "0", random_delay );

	// [EN] Invalid random >= wait with non-negative wait? / [RU] Некорректный разброс random >= wait при wait >= 0?
	if ( random && ( random >= wait ) && ( wait >= 0 ) ) {
		// [EN] Clamp random to wait - 1. / [RU] Ограничить random до wait - 1.
		random = wait - 1;
		// [EN] Warn level designer about invalid random/wait relation. / [RU] Предупредить дизайнера уровня о неверном соотношении random/wait.
		gameLocal.Warning( "idTrigger_Multi '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Invalid random_delay >= delay with non-negative delay? / [RU] Некорректный random_delay >= delay при delay >= 0?
	if ( random_delay && ( random_delay >= delay ) && ( delay >= 0 ) ) {
		// [EN] Clamp random_delay to delay - 1. / [RU] Ограничить random_delay до delay - 1.
		random_delay = delay - 1;
		// [EN] Warn level designer about invalid random_delay/delay relation. / [RU] Предупредить о неверном соотношении random_delay/delay.
		gameLocal.Warning( "idTrigger_Multi '%s' at (%s) has random_delay >= delay", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Read required inventory item string (default empty) into requires. / [RU] Прочитать строку требуемого предмета requires (по умолчанию пусто).
	spawnArgs.GetString( "requires", "", requires );
	// [EN] Read removeItem int flag/count (default 0). / [RU] Прочитать int removeItem (по умолчанию 0).
	spawnArgs.GetInt( "removeItem", "0", removeItem );
	// [EN] Read triggerFirst bool (default false). / [RU] Прочитать triggerFirst (по умолчанию false).
	spawnArgs.GetBool( "triggerFirst", "0", triggerFirst );
	// [EN] Read triggerWithSelf bool (default false). / [RU] Прочитать triggerWithSelf (по умолчанию false).
	spawnArgs.GetBool( "triggerWithSelf", "0", triggerWithSelf );

	// [EN] anyTouch: both players and other entities can trigger by touch. / [RU] anyTouch: и игроки, и другие сущности могут запускать касанием.
	if ( spawnArgs.GetBool( "anyTouch" ) ) {
		// [EN] Allow player/client touches. / [RU] Разрешить касания игрока/клиента.
		touchClient = true;
		// [EN] Allow other entity touches. / [RU] Разрешить касания других сущностей.
		touchOther = true;
	// [EN] noTouch: disarm touch activation entirely. / [RU] noTouch: отключить запуск касанием полностью.
	} else if ( spawnArgs.GetBool( "noTouch" ) ) {
		// [EN] Disallow player touches. / [RU] Запретить касания игрока.
		touchClient = false;
		// [EN] Disallow other touches. / [RU] Запретить касания других.
		touchOther = false;
	// [EN] noClient: only non-player entities may trigger by touch. / [RU] noClient: запускать касанием могут только не-игровые сущности.
	} else if ( spawnArgs.GetBool( "noClient" ) ) {
		// [EN] Disallow player touches. / [RU] Запретить касания игрока.
		touchClient = false;
		// [EN] Allow other entity touches. / [RU] Разрешить касания других сущностей.
		touchOther = true;
	// [EN] Default touch policy: only clients/players can trigger by touch. / [RU] Политика по умолчанию: касанием запускает только игрок.
	} else {
		// [EN] Allow player touches. / [RU] Разрешить касания игрока.
		touchClient = true;
		// [EN] Disallow other entity touches. / [RU] Запретить касания других сущностей.
		touchOther = false;
	}

	// [EN] Allow triggering immediately. / [RU] Разрешить срабатывание сразу.
	nextTriggerTime = 0;

	// [EN] Should this trigger respond to flashlight beam instead of normal volume? / [RU] Должен ли триггер реагировать на луч фонарика вместо обычного объёма?
	if ( spawnArgs.GetBool( "flashlight_trigger" ) ) {
		// [EN] Use flashlight trigger contents. / [RU] Использовать содержимое flashlight trigger.
		GetPhysics()->SetContents( CONTENTS_FLASHLIGHT_TRIGGER );
	// [EN] Standard trigger volume contents otherwise. / [RU] Иначе стандартное содержимое триггерного объёма.
	} else {
		// [EN] Mark physics as normal CONTENTS_TRIGGER. / [RU] Пометить физику как обычный CONTENTS_TRIGGER.
		GetPhysics()->SetContents( CONTENTS_TRIGGER );
	}
}

/*
================
idTrigger_Multi::CheckFacing
================
*/
/*
================
[EN] idTrigger_Multi::CheckFacing: optional facing restriction. If spawnarg
     "facing" is true and activator is an idPlayer, computes dot product of
     player view forward vector with trigger's local +X axis (world axis[0]),
     angle = RAD2DEG(acos(dot)) and returns false if angle > spawnarg
     "angleLimit" (default 30 degrees); non-players always return true. If
     facing not requested returns true. Determines whether player must look at
     the trigger (within cone) for activation/touch; affects gameplay trigger
     usability.
[RU] idTrigger_Multi::CheckFacing: необязательная проверка направления. Если
     spawnarg "facing" истинен и активатор — idPlayer, считает скалярное
     произведение направления взгляда игрока с локальной осью +X триггера
     (axis[0]), угол = RAD2DEG(acos(dot)) и возвращает false при угле >
     spawnarg "angleLimit" (по умолчанию 30 градусов); не-игроки всегда дают
     true. Если facing не задан — true. Определяет, должен ли игрок смотреть на
     триггер (в конусе) для активации/касания; влияет на использование триггера
     в игре.
@param activator [EN] Entity touching/activating the trigger / [RU] Сущность, коснувшаяся/активировавшая триггер
@return [EN] true if facing constraint passes / [RU] true если проверка направления пройдена
================
*/
bool idTrigger_Multi::CheckFacing( idEntity *activator ) {
	// [EN] Is facing check enabled by spawnarg? / [RU] Включена ли проверка направления spawnarg "facing"?
	if ( spawnArgs.GetBool( "facing" ) ) {
		// [EN] Non-player activators always pass facing check. / [RU] Не-игровые активаторы всегда проходят проверку направления.
		if ( !activator->IsType( idPlayer::Type ) ) {
			// [EN] Skip angle check for non-player. / [RU] Пропустить проверку угла для не-игрока.
			return true;
		}
		// [EN] Local pointer: activator cast to idPlayer. / [RU] Локальный указатель: активатор как idPlayer.
		idPlayer *player = static_cast< idPlayer* >( activator );
		// [EN] Local dot: player view forward dot trigger +X axis. / [RU] Локальный dot: направление взгляда игрока · ось +X триггера.
		float dot = player->viewAngles.ToForward() * GetPhysics()->GetAxis()[0];
		// [EN] Local angle: angle between view and trigger axis in degrees. / [RU] Локальный угол: угол между взглядом и осью триггера в градусах.
		float angle = RAD2DEG( idMath::ACos( dot ) );
		// [EN] Outside allowed viewing cone (angleLimit default 30 degrees)? / [RU] Вне допустимого конуса обзора (angleLimit по умолчанию 30°)?
		if ( angle  > spawnArgs.GetFloat( "angleLimit", "30" ) ) {
			// [EN] Facing check failed. / [RU] Проверка направления не пройдена.
			return false;
		}
	}
	// [EN] Facing check passed or not required. / [RU] Проверка направления пройдена или не требуется.
	return true;
}


/*
================
idTrigger_Multi::TriggerAction
================
*/
/*
================
[EN] idTrigger_Multi::TriggerAction: actually fires the trigger: calls
     ActivateTargets with `this` when triggerWithSelf is true, otherwise with
     activator; calls CallScript() (starts script thread if "call" set). Then
     if wait >= 0 sets nextTriggerTime = gameLocal.time + SEC2MS(wait +
     random * random.CRandomFloat()) for next allowed firing; else (wait < 0,
     one-shot mode) sets nextTriggerTime = time+1 and posts EV_Remove at 0 ms
     to delete trigger after this frame (original comment notes cannot delete
     directly because touch loop iterates area links). Affects gameplay targets
     and scripts; called immediately or from delayed EV_TriggerAction.
[RU] idTrigger_Multi::TriggerAction: фактически запускает триггер: вызывает
     ActivateTargets с `this` при triggerWithSelf=true, иначе с activator;
     вызывает CallScript() (поток скрипта при "call"). Затем при wait >= 0
     ставит nextTriggerTime = gameLocal.time + SEC2MS(wait + random *
     CRandomFloat()) для следующего срабатывания; иначе (wait < 0, одноразовый)
     nextTriggerTime = time+1 и PostEventMS(EV_Remove, 0) удаляет триггер после
     кадра (оригинальный комментарий: нельзя удалять сразу, т.к. цикл касаний
     обходит area links). Влияет на игровые цели/скрипты; вызывается сразу или
     отложенным EV_TriggerAction.
@param activator [EN] Entity that triggered/activated / [RU] Сущность, запустившая триггер
================
*/
void idTrigger_Multi::TriggerAction( idEntity *activator ) {
	// [EN] Activate targets using this trigger or activator as activator entity. / [RU] Активировать цели, передав этот триггер или активатор.
	ActivateTargets( triggerWithSelf ? this : activator );
	// [EN] Start script callback thread if scriptFunction set. / [RU] Запустить поток скрипта, если задана scriptFunction.
	CallScript();

	// [EN] Non-negative wait (repeating mode)? / [RU] Неотрицательный wait (повторяемый режим)?
	if ( wait >= 0 ) {
		// [EN] Schedule next firing after wait + random spread seconds. / [RU] Запланировать следующее срабатывание через wait + random разброс секунд.
		nextTriggerTime = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat() );
	// [EN] Negative wait: one-shot trigger must remove itself after firing. / [RU] Отрицательный wait: одноразовый триггер удаляет себя после срабатывания.
	} else {
		// we can't just remove (this) here, because this is a touch function
		// called while looping through area links...
		// [EN] Existing comments above translated: cannot delete immediately because this may be called from touch handling while iterating area links; block retrigger and schedule removal next event tick. / [RU] Перевод комментариев выше: нельзя удалять сразу, т.к. вызов может идти из обработки касания при обходе area links; блокировать повтор и запланировать удаление на следующий тик.
		nextTriggerTime = gameLocal.time + 1;
		// [EN] Schedule entity removal at 0 ms delay (next event processing). / [RU] Запланировать удаление сущности с задержкой 0 мс (следующая обработка событий).
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
================
idTrigger_Multi::Event_TriggerAction
================
*/
/*
================
[EN] idTrigger_Multi::Event_TriggerAction: delayed event handler for
     EV_TriggerAction; receives stored activator and calls TriggerAction.
[RU] idTrigger_Multi::Event_TriggerAction: обработчик отложенного события
     EV_TriggerAction; получает сохранённый активатор и вызывает TriggerAction.
@param activator [EN] Activator delivered by delayed event / [RU] Активатор из отложенного события
================
*/
void idTrigger_Multi::Event_TriggerAction( idEntity *activator ) {
	// [EN] Fire trigger for activator now. / [RU] Запустить триггер для активатора сейчас.
	TriggerAction( activator );
}

/*
================
idTrigger_Multi::Event_Trigger

the trigger was just activated
activated should be the entity that originated the activation sequence (ie. the original target)
activator should be set to the activator so it can be held through a delay
so wait for the delay time before firing
================
*/
/*
================
[EN] idTrigger_Multi::Event_Trigger: EV_Activate handler. Original comment
     above: trigger was activated; activated should be original target and
     activator persists through delay. Returns if nextTriggerTime > gameLocal.time
     (cooldown); returns if !gameLocal.RequirementMet(activator,requires,
     removeItem) (requires item missing/not consumed); returns if !CheckFacing;
     if triggerFirst was true clears it and returns (first activation only arms,
     next fires); sets nextTriggerTime=time+1 to prevent double activation this
     frame; if delay>0 adds SEC2MS(delay + random_delay*CRandomFloat()) to
     nextTriggerTime and posts EV_TriggerAction after delay seconds; otherwise
     calls TriggerAction(activator) immediately. Plays doors/scripts/targets.
[RU] idTrigger_Multi::Event_Trigger: обработчик EV_Activate. Оригинальный
     комментарий выше: триггер активирован; activated — исходная цель,
     активатор сохраняется на время задержки. Выходит при
     nextTriggerTime > gameLocal.time (пауза); при
     !gameLocal.RequirementMet(activator,requires,removeItem) (нет предмета);
     при !CheckFacing; если triggerFirst был true — сбрасывает и выходит
     (первая активация только взводит, следующая стреляет); ставит
     nextTriggerTime=time+1 от двойного срабатывания в кадре; при delay>0
     добавляет SEC2MS(delay + random_delay*CRandomFloat()) к nextTriggerTime и
     ставит EV_TriggerAction через delay секунд; иначе сразу
     TriggerAction(activator). Управляет дверями/скриптами/целями.
@param activator [EN] Entity activating trigger / [RU] Сущность, активирующая триггер
================
*/
void idTrigger_Multi::Event_Trigger( idEntity *activator ) {
	// [EN] Trigger still in cooldown (nextTriggerTime > current game time)? / [RU] Триггер ещё на паузе (nextTriggerTime > текущего времени)?
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		// [EN] Existing comment above translated: cannot retrigger until wait is over; return. / [RU] Перевод комментария выше: нельзя сработать до окончания wait; выйти.
		return;
	}

	// see if this trigger requires an item
	// [EN] Existing comment "see if this trigger requires an item" above translated: RequirementMet checks requires/removeItem for activator; if false ignore activation. / [RU] Перевод комментария «see if this trigger requires an item» выше: RequirementMet проверяет requires/removeItem для активатора; при false игнорировать активацию.
	if ( !gameLocal.RequirementMet( activator, requires, removeItem ) ) {
		// [EN] Missing requirements: ignore. / [RU] Нет требуемых условий: игнорировать.
		return;
	}

	// [EN] Facing check failed (player not looking at trigger)? / [RU] Проверка направления не пройдена (игрок не смотрит на триггер)?
	if ( !CheckFacing( activator ) ) {
		// [EN] Ignore activation when facing fails. / [RU] Игнорировать активацию при провале направления.
		return;
	}

	// [EN] First activation arming mode active? / [RU] Активен ли режим взвода первым срабатыванием?
	if ( triggerFirst ) {
		// [EN] Disarm triggerFirst so next activation fires. / [RU] Сбросить triggerFirst, чтобы следующая активация сработала.
		triggerFirst = false;
		// [EN] Do not fire on arming activation. / [RU] Не запускать цели на взводящей активации.
		return;
	}

	// don't allow it to trigger twice in a single frame
	// [EN] Existing comment above translated: block another activation in the same frame. / [RU] Перевод комментария выше: запретить повторную активацию в том же кадре.
	nextTriggerTime = gameLocal.time + 1;

	// [EN] Delayed firing requested? / [RU] Запрошена отложенная активация?
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		// [EN] Existing comment above translated: keep trigger blocked throughout delay (plus random_delay spread). / [RU] Перевод комментария выше: держать триггер заблокированным на время delay (+ случайный random_delay).
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		// [EN] Queue EV_TriggerAction for activator after delay seconds. / [RU] Поставить EV_TriggerAction для активатора через delay секунд.
		PostEventSec( &EV_TriggerAction, delay, activator );
	// [EN] No delay: fire immediately. / [RU] Без задержки: запустить сразу.
	} else {
		// [EN] Fire trigger targets/script now. / [RU] Запустить цели/скрипт триггера сейчас.
		TriggerAction( activator );
	}
}

/*
================
idTrigger_Multi::Event_Touch
================
*/
/*
================
[EN] idTrigger_Multi::Event_Touch: EV_Touch handler (entity `other` entered
     trigger volume; trace unused). Returns immediately while triggerFirst is
     true (armed trigger ignores touches until activation clears it). Determines
     bool player = other->IsType(idPlayer::Type): for player returns if
     !touchClient or if player->spectating; for non-player returns if
     !touchOther. Checks cooldown nextTriggerTime > gameLocal.time; checks
     RequirementMet(other, requires, removeItem); checks CheckFacing(other);
     if spawnarg "toggleTriggerFirst" sets triggerFirst=true (re-arm for next
     touch? original toggles to true); sets nextTriggerTime=time+1; if delay>0
     adds SEC2MS(delay + random_delay*CRandomFloat()) and posts
     EV_TriggerAction after delay seconds for other; else TriggerAction(other)
     immediately. Gameplay triggers target activations/scripts on touch.
[RU] idTrigger_Multi::Event_Touch: обработчик EV_Touch (сущность `other`
     вошла в объём; trace не используется). Сразу выходит, пока triggerFirst
     true (взведённый триггер игнорирует касания до активации). Определяет
     player = other->IsType(idPlayer::Type): для игрока выходит при
     !touchClient или player->spectating; для не-игрока — при !touchOther.
     Проверяет паузу nextTriggerTime > gameLocal.time; RequirementMet(other,
     requires, removeItem); CheckFacing(other); при spawnarg
     "toggleTriggerFirst" ставит triggerFirst=true; ставит
     nextTriggerTime=time+1; при delay>0 добавляет SEC2MS(delay +
     random_delay*CRandomFloat()) и ставит EV_TriggerAction через delay секунд
     для other; иначе сразу TriggerAction(other). Игровой триггер целей/скриптов
     по касанию.
@param other [EN] Entity touching trigger volume / [RU] Сущность, коснувшаяся объёма
@param trace [EN] Collision trace (unused) / [RU] Трассировка касания (не используется)
================
*/
void idTrigger_Multi::Event_Touch( idEntity *other, trace_t *trace ) {
	// [EN] Armed triggerFirst ignores touches. / [RU] Взведённый triggerFirst игнорирует касания.
	if( triggerFirst ) {
		// [EN] Return without firing. / [RU] Выйти без срабатывания.
		return;
	}

	// [EN] Local bool player: is touching entity the player? / [RU] Локальный bool player: коснувшаяся сущность — игрок?
	bool player = other->IsType( idPlayer::Type );
	// [EN] Player touch branch. / [RU] Ветка касания игроком.
	if ( player ) {
		// [EN] Player touches disabled? / [RU] Касания игрока запрещены?
		if ( !touchClient ) {
			// [EN] Ignore player touch. / [RU] Игнорировать касание игрока.
			return;
		}
		// [EN] Spectating players cannot trigger. / [RU] Игроки-наблюдатели не могут запускать триггер.
		if ( static_cast< idPlayer * >( other )->spectating ) {
			// [EN] Ignore spectating player. / [RU] Игнорировать наблюдателя.
			return;
		}
	// [EN] Non-player touch policy check. / [RU] Проверка политики касания не-игроком.
	} else if ( !touchOther ) {
		// [EN] Other entity touches disallowed. / [RU] Касания других сущностей запрещены.
		return;
	}

	// [EN] Trigger still cooling down? / [RU] Триггер ещё на паузе?
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		// [EN] Existing comment above translated: cannot retrigger until wait is over; return. / [RU] Перевод комментария выше: нельзя сработать до конца wait; выйти.
		return;
	}

	// see if this trigger requires an item
	// [EN] Existing comment "see if this trigger requires an item" above translated: check requirements for touching entity. / [RU] Перевод комментария «see if this trigger requires an item» выше: проверить требования для коснувшейся сущности.
	if ( !gameLocal.RequirementMet( other, requires, removeItem ) ) {
		// [EN] Requirements not met: ignore touch. / [RU] Требования не выполнены: игнорировать касание.
		return;
	}

	// [EN] Facing check failed? / [RU] Проверка направления не пройдена?
	if ( !CheckFacing( other ) ) {
		// [EN] Ignore touch. / [RU] Игнорировать касание.
		return;
	}

	// [EN] Does spawnarg ask to re-arm triggerFirst after touch? / [RU] Spawnarg требует снова взвести triggerFirst после касания?
	if ( spawnArgs.GetBool( "toggleTriggerFirst" ) ) {
		// [EN] Set triggerFirst true so subsequent Event_Touch calls ignore until next activation. / [RU] Поставить triggerFirst=true, чтобы следующие Event_Touch игнорировались до новой активации.
		triggerFirst = true;
	}

	// [EN] Block repeated touch firing in same frame. / [RU] Заблокировать повторное срабатывание касанием в том же кадре.
	nextTriggerTime = gameLocal.time + 1;
	// [EN] Delay before firing? / [RU] Есть задержка перед запуском?
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		// [EN] Existing comment above translated: extend cooldown by delay + random_delay spread. / [RU] Перевод комментария выше: продлить паузу на delay + случайный random_delay.
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		// [EN] Queue EV_TriggerAction for touching entity after delay seconds. / [RU] Поставить EV_TriggerAction для коснувшейся сущности через delay секунд.
		PostEventSec( &EV_TriggerAction, delay, other );
	// [EN] No delay: trigger immediately. / [RU] Без задержки: запустить сразу.
	} else {
		// [EN] Execute trigger action now for touching entity. / [RU] Выполнить действие триггера сейчас для коснувшейся сущности.
		TriggerAction( other );
	}
}

/*
===============================================================================

  idTrigger_EntityName

===============================================================================
*/

// [EN] Register idTrigger_EntityName as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_EntityName как наследника idTrigger в системе классов.
CLASS_DECLARATION( idTrigger, idTrigger_EntityName )
	// [EN] Map EV_Touch to Event_Touch. / [RU] Связать EV_Touch с Event_Touch.
	EVENT( EV_Touch,			idTrigger_EntityName::Event_Touch )
	// [EN] Map EV_Activate to Event_Trigger. / [RU] Связать EV_Activate с Event_Trigger.
	EVENT( EV_Activate,			idTrigger_EntityName::Event_Trigger )
	// [EN] Map EV_TriggerAction to Event_TriggerAction. / [RU] Связать EV_TriggerAction с Event_TriggerAction.
	EVENT( EV_TriggerAction,	idTrigger_EntityName::Event_TriggerAction )
// [EN] Close idTrigger_EntityName event table. / [RU] Закрыть таблицу событий idTrigger_EntityName.
END_CLASS

/*
================
idTrigger_EntityName::idTrigger_EntityName
================
*/
/*
================
[EN] idTrigger_EntityName::idTrigger_EntityName: constructor; zeroes wait,
     random, delay, random_delay, nextTriggerTime and triggerFirst. entityName
     remains empty until Spawn reads required spawnarg. Trigger only reacts to
     the entity whose name equals entityName.
[RU] idTrigger_EntityName::idTrigger_EntityName: конструктор; обнуляет wait,
     random, delay, random_delay, nextTriggerTime и triggerFirst. entityName
     остаётся пустым до чтения обязательного spawnarg в Spawn. Триггер реагирует
     только на сущность с именем entityName.
================
*/
idTrigger_EntityName::idTrigger_EntityName( void ) {
	// [EN] wait cooldown seconds = 0. / [RU] Пауза wait = 0.
	wait = 0.0f;
	// [EN] random cooldown spread = 0. / [RU] Разброс паузы random = 0.
	random = 0.0f;
	// [EN] firing delay seconds = 0. / [RU] Задержка запуска delay = 0.
	delay = 0.0f;
	// [EN] random delay spread = 0. / [RU] Разброс задержки random_delay = 0.
	random_delay = 0.0f;
	// [EN] Earliest next trigger time (ms) = 0. / [RU] Ближайшее время срабатывания (мс) = 0.
	nextTriggerTime = 0;
	// [EN] triggerFirst disarmed initially. / [RU] Флаг triggerFirst сброшен.
	triggerFirst = false;
}

/*
================
idTrigger_EntityName::Save
================
*/
/*
================
[EN] idTrigger_EntityName::Save: writes timeline state (float wait, random,
     delay, random_delay; int nextTriggerTime; bool triggerFirst) and required
     entityName string into savegame so name-filtered trigger restores exactly.
[RU] idTrigger_EntityName::Save: записывает состояние таймингов (float wait,
     random, delay, random_delay; int nextTriggerTime; bool triggerFirst) и
     строку entityName в сохранение, чтобы триггер по имени восстановился точно.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_EntityName::Save( idSaveGame *savefile ) const {
	// [EN] Save wait seconds. / [RU] Сохранить wait.
	savefile->WriteFloat( wait );
	// [EN] Save random cooldown spread. / [RU] Сохранить random.
	savefile->WriteFloat( random );
	// [EN] Save delay seconds. / [RU] Сохранить delay.
	savefile->WriteFloat( delay );
	// [EN] Save random delay spread. / [RU] Сохранить random_delay.
	savefile->WriteFloat( random_delay );
	// [EN] Save next trigger time. / [RU] Сохранить nextTriggerTime.
	savefile->WriteInt( nextTriggerTime );
	// [EN] Save triggerFirst flag. / [RU] Сохранить triggerFirst.
	savefile->WriteBool( triggerFirst );
	// [EN] Save required activator entityName. / [RU] Сохранить имя активатора entityName.
	savefile->WriteString( entityName );
}

/*
================
idTrigger_EntityName::Restore
================
*/
/*
================
[EN] idTrigger_EntityName::Restore: reads fields saved by Save (timings,
     nextTriggerTime, triggerFirst, entityName) in same order, restoring
     name-filtered trigger state after loading.
[RU] idTrigger_EntityName::Restore: читает поля из Save (тайминги,
     nextTriggerTime, triggerFirst, entityName) в том же порядке, восстанавливая
     состояние триггера по имени после загрузки.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_EntityName::Restore( idRestoreGame *savefile ) {
	// [EN] Restore wait. / [RU] Восстановить wait.
	savefile->ReadFloat( wait );
	// [EN] Restore random. / [RU] Восстановить random.
	savefile->ReadFloat( random );
	// [EN] Restore delay. / [RU] Восстановить delay.
	savefile->ReadFloat( delay );
	// [EN] Restore random_delay. / [RU] Восстановить random_delay.
	savefile->ReadFloat( random_delay );
	// [EN] Restore nextTriggerTime. / [RU] Восстановить nextTriggerTime.
	savefile->ReadInt( nextTriggerTime );
	// [EN] Restore triggerFirst. / [RU] Восстановить triggerFirst.
	savefile->ReadBool( triggerFirst );
	// [EN] Restore entityName. / [RU] Восстановить entityName.
	savefile->ReadString( entityName );
}

/*
================
idTrigger_EntityName::Spawn
================
*/
/*
================
[EN] idTrigger_EntityName::Spawn: reads wait (default 0.5), random (0),
     delay (0), random_delay (0); clamps invalid random>=wait and
     random_delay>=delay (with warnings), reads triggerFirst bool, required
     "entityname" string (fatal gameLocal.Error if empty/missing), resets
     nextTriggerTime=0; unless spawnarg "noTouch" is true sets physics contents
     CONTENTS_TRIGGER. When noTouch is true contents are not enabled, so entity
     can only be activated by matching named activator events. Gameplay trigger
     awaits matching entity name.
[RU] idTrigger_EntityName::Spawn: читает wait (0.5), random (0), delay (0),
     random_delay (0); исправляет random>=wait и random_delay>=delay
     (предупреждения), читает triggerFirst, обязательный "entityname"
     (фатальная ошибка при пустом/отсутствующем), сбрасывает
     nextTriggerTime=0; если spawnarg "noTouch" не истинен, ставит физике
     CONTENTS_TRIGGER. При noTouch содержимое не включается — срабатывание
     возможно только по событиям с совпадающим именем. Триггер ждёт активации
     от сущности с нужным именем.
================
*/
void idTrigger_EntityName::Spawn( void ) {
	// [EN] Read wait seconds (default 0.5). / [RU] Прочитать wait (0.5).
	spawnArgs.GetFloat( "wait", "0.5", wait );
	// [EN] Read random spread (default 0). / [RU] Прочитать random (0).
	spawnArgs.GetFloat( "random", "0", random );
	// [EN] Read delay seconds (default 0). / [RU] Прочитать delay (0).
	spawnArgs.GetFloat( "delay", "0", delay );
	// [EN] Read random_delay spread (default 0). / [RU] Прочитать random_delay (0).
	spawnArgs.GetFloat( "random_delay", "0", random_delay );

	// [EN] Invalid random>=wait with non-negative wait? / [RU] Некорректный random>=wait при wait>=0?
	if ( random && ( random >= wait ) && ( wait >= 0 ) ) {
		// [EN] Clamp random to wait - 1. / [RU] Ограничить random до wait - 1.
		random = wait - 1;
		// [EN] Warn about invalid random>=wait. / [RU] Предупредить о random>=wait.
		gameLocal.Warning( "idTrigger_EntityName '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Invalid random_delay>=delay with non-negative delay? / [RU] Некорректный random_delay>=delay при delay>=0?
	if ( random_delay && ( random_delay >= delay ) && ( delay >= 0 ) ) {
		// [EN] Clamp random_delay to delay - 1. / [RU] Ограничить random_delay до delay - 1.
		random_delay = delay - 1;
		// [EN] Warn about invalid random_delay>=delay. / [RU] Предупредить о random_delay>=delay.
		gameLocal.Warning( "idTrigger_EntityName '%s' at (%s) has random_delay >= delay", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Read triggerFirst bool (default false). / [RU] Прочитать triggerFirst (false).
	spawnArgs.GetBool( "triggerFirst", "0", triggerFirst );

	// [EN] Read required activator name spawnarg "entityname". / [RU] Прочитать обязательное имя активатора "entityname".
	entityName = spawnArgs.GetString( "entityname" );
	// [EN] "entityname" must be non-empty. / [RU] "entityname" должен быть непустым.
	if ( !entityName.Length() ) {
		// [EN] Fatal error missing entityname with trigger name/origin. / [RU] Фатальная ошибка отсутствия entityname с именем/позицией триггера.
		gameLocal.Error( "idTrigger_EntityName '%s' at (%s) doesn't have 'entityname' key specified", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Allow immediate activation. / [RU] Разрешить немедленное срабатывание.
	nextTriggerTime = 0;

	// [EN] If "noTouch" not set, enable trigger volume touches. / [RU] Если "noTouch" не задан, включить касания объёма.
	if ( !spawnArgs.GetBool( "noTouch" ) ) {
		// [EN] Set physics contents to CONTENTS_TRIGGER. / [RU] Задать физике CONTENTS_TRIGGER.
		GetPhysics()->SetContents( CONTENTS_TRIGGER );
	}
}

/*
================
idTrigger_EntityName::TriggerAction
================
*/
/*
================
[EN] idTrigger_EntityName::TriggerAction: fires ActivateTargets(activator) and
     CallScript(); then wait>=0 sets nextTriggerTime = time + SEC2MS(wait +
     random*CRandomFloat()); wait<0 sets nextTriggerTime=time+1 and posts
     EV_Remove at 0 ms (original comment: cannot remove directly during touch
     area-link iteration). Affects gameplay targets/scripts; called immediate or
     delayed by Event_TriggerAction.
[RU] idTrigger_EntityName::TriggerAction: вызывает ActivateTargets(activator)
     и CallScript(); затем при wait>=0 ставит nextTriggerTime = time +
     SEC2MS(wait + random*CRandomFloat()); при wait<0 ставит
     nextTriggerTime=time+1 и PostEventMS(EV_Remove,0) (комментарий оригинала:
     нельзя удалять прямо во время обхода area links касания). Влияет на цели/
     скрипты; вызывается сразу или отложенно через Event_TriggerAction.
@param activator [EN] Matching entity passed to targets/script / [RU] Подходящая сущность для целей/скрипта
================
*/
void idTrigger_EntityName::TriggerAction( idEntity *activator ) {
	// [EN] Activate targets with matching activator. / [RU] Активировать цели с подходящим активатором.
	ActivateTargets( activator );
	// [EN] Call optional script function. / [RU] Вызвать необязательную функцию скрипта.
	CallScript();

	// [EN] Repeating mode (wait >= 0)? / [RU] Повторяемый режим (wait >= 0)?
	if ( wait >= 0 ) {
		// [EN] Schedule next activation after wait + random spread. / [RU] Запланировать следующую активацию через wait + random.
		nextTriggerTime = gameLocal.time + SEC2MS( wait + random * gameLocal.random.CRandomFloat() );
	// [EN] One-shot mode (wait < 0): schedule removal. / [RU] Одноразовый режим (wait < 0): запланировать удаление.
	} else {
		// we can't just remove (this) here, because this is a touch function
		// called while looping through area links...
		// [EN] Existing comments above translated: cannot delete directly during touch iteration; block retrigger and defer removal. / [RU] Перевод комментариев выше: нельзя удалять при обходе касаний; заблокировать повтор и отложить удаление.
		nextTriggerTime = gameLocal.time + 1;
		// [EN] Schedule EV_Remove at 0 ms delay. / [RU] Запланировать EV_Remove с задержкой 0 мс.
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
================
idTrigger_EntityName::Event_TriggerAction
================
*/
/*
================
[EN] idTrigger_EntityName::Event_TriggerAction: delayed event wrapper calling
     TriggerAction(activator).
[RU] idTrigger_EntityName::Event_TriggerAction: обёртка отложенного события,
     вызывающая TriggerAction(activator).
@param activator [EN] Stored activator from event / [RU] Сохранённый активатор из события
================
*/
void idTrigger_EntityName::Event_TriggerAction( idEntity *activator ) {
	// [EN] Execute trigger action for activator. / [RU] Выполнить действие триггера для активатора.
	TriggerAction( activator );
}

/*
================
idTrigger_EntityName::Event_Trigger

the trigger was just activated
activated should be the entity that originated the activation sequence (ie. the original target)
activator should be set to the activator so it can be held through a delay
so wait for the delay time before firing
================
*/
/*
================
[EN] idTrigger_EntityName::Event_Trigger: EV_Activate handler. Original
     comment above: trigger was just activated; activated should be original
     target, activator persists through delay. Returns if cooldown
     (nextTriggerTime > gameLocal.time); returns unless activator exists and
     activator->name equals entityName (string compare); if triggerFirst was
     true clears it and returns (first matching activation arms); sets
     nextTriggerTime=time+1 to prevent double firing this frame; delay>0 adds
     SEC2MS(delay + random_delay*CRandomFloat()) and posts EV_TriggerAction
     after delay seconds, else TriggerAction(activator) immediately. Affects
     gameplay targets/scripts tied to matching named entity.
[RU] idTrigger_EntityName::Event_Trigger: обработчик EV_Activate. Оригинальный
     комментарий выше: триггер только что активирован; activated — исходная
     цель, активатор сохраняется на время задержки. Выходит при паузе
     (nextTriggerTime > gameLocal.time); выходит, если activator отсутствует
     или activator->name не равен entityName; если triggerFirst был true —
     сбрасывает и выходит (первая подходящая активация взводит); ставит
     nextTriggerTime=time+1 против двойного срабатывания в кадре; при delay>0
     добавляет SEC2MS(delay + random_delay*CRandomFloat()) и ставит
     EV_TriggerAction через delay секунд, иначе TriggerAction(activator). Влияет
     на игровые цели/скрипты, привязанные к именованной сущности.
@param activator [EN] Entity activating trigger / [RU] Активирующая сущность
================
*/
void idTrigger_EntityName::Event_Trigger( idEntity *activator ) {
	// [EN] Cooldown active? / [RU] Действует пауза?
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		// [EN] Existing comment above translated: cannot retrigger until wait is over; return. / [RU] Перевод комментария выше: нельзя сработать до окончания wait; выйти.
		return;
	}

	// [EN] No activator or activator name doesn't match required entityName? / [RU] Нет активатора или его имя не равно entityName?
	if ( !activator || ( activator->name != entityName ) ) {
		// [EN] Ignore non-matching activator. / [RU] Игнорировать неподходящий активатор.
		return;
	}

	// [EN] triggerFirst armed for first matching activation? / [RU] Взведён ли triggerFirst на первую подходящую активацию?
	if ( triggerFirst ) {
		// [EN] First matching activation only clears triggerFirst (arms trigger). / [RU] Первая подходящая активация лишь сбрасывает triggerFirst (взводит).
		triggerFirst = false;
		// [EN] Return without firing on arming activation. / [RU] Выйти без запуска на взводящей активации.
		return;
	}

	// don't allow it to trigger twice in a single frame
	// [EN] Prevent duplicate firing in same frame. / [RU] Запретить повторное срабатывание в том же кадре.
	nextTriggerTime = gameLocal.time + 1;

	// [EN] Delayed firing requested? / [RU] Запрошена задержка?
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		// [EN] Existing comment above translated: keep trigger blocked during delay+random_delay window. / [RU] Перевод комментария выше: держать триггер заблокированным на delay+random_delay.
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		// [EN] Post delayed EV_TriggerAction after delay seconds. / [RU] Поставить отложенный EV_TriggerAction через delay секунд.
		PostEventSec( &EV_TriggerAction, delay, activator );
	// [EN] No delay: immediate firing. / [RU] Без задержки: немедленный запуск.
	} else {
		// [EN] Fire trigger action for activator now. / [RU] Выполнить действие триггера для активатора сейчас.
		TriggerAction( activator );
	}
}

/*
================
idTrigger_EntityName::Event_Touch
================
*/
/*
================
[EN] idTrigger_EntityName::Event_Touch: EV_Touch handler. Ignores while
     triggerFirst true (waiting to arm? original returns); checks cooldown;
     requires other non-NULL and other->name equals entityName (otherwise
     ignore); blocks same-frame repeat nextTriggerTime=time+1; delay>0 adds
     SEC2MS(delay + random_delay*CRandomFloat()) and posts delayed
     EV_TriggerAction for other; else TriggerAction(other) immediately. This
     makes trigger fire only when touched by the specific named entity.
[RU] idTrigger_EntityName::Event_Touch: обработчик EV_Touch. Выходит при
     triggerFirst true; проверяет паузу; требует other != NULL и
     other->name == entityName (иначе игнор); блокирует повтор в кадре
     nextTriggerTime=time+1; при delay>0 добавляет SEC2MS(delay +
     random_delay*CRandomFloat()) и ставит отложенный EV_TriggerAction для
     other; иначе сразу TriggerAction(other). Триггер срабатывает только при
     касании конкретной именованной сущности.
@param other [EN] Touching entity / [RU] Коснувшаяся сущность
@param trace [EN] Collision trace (unused) / [RU] Трассировка касания (не используется)
================
*/
void idTrigger_EntityName::Event_Touch( idEntity *other, trace_t *trace ) {
	// [EN] Armed triggerFirst ignores touches? / [RU] Взведённый triggerFirst игнорирует касания?
	if( triggerFirst ) {
		// [EN] Return without firing. / [RU] Выйти без запуска.
		return;
	}

	// [EN] Cooldown check. / [RU] Проверка паузы.
	if ( nextTriggerTime > gameLocal.time ) {
		// can't retrigger until the wait is over
		// [EN] Existing comment above translated: cannot retrigger until wait over; return. / [RU] Перевод комментария выше: нельзя до конца wait; выйти.
		return;
	}

	// [EN] Null other or wrong entity name? / [RU] other NULL или другое имя сущности?
	if ( !other || ( other->name != entityName ) ) {
		// [EN] Ignore touch by non-matching entity. / [RU] Игнорировать касание неподходящей сущности.
		return;
	}

	// [EN] Prevent duplicate firing same frame. / [RU] Запретить повтор в том же кадре.
	nextTriggerTime = gameLocal.time + 1;
	// [EN] Delay configured? / [RU] Задана задержка?
	if ( delay > 0 ) {
		// don't allow it to trigger again until our delay has passed
		// [EN] Existing comment above translated: keep cooldown through delay+random_delay. / [RU] Перевод комментария выше: пауза на delay+random_delay.
		nextTriggerTime += SEC2MS( delay + random_delay * gameLocal.random.CRandomFloat() );
		// [EN] Queue EV_TriggerAction after delay seconds for other. / [RU] Поставить EV_TriggerAction через delay секунд для other.
		PostEventSec( &EV_TriggerAction, delay, other );
	// [EN] No delay: immediate trigger. / [RU] Без задержки: сразу.
	} else {
		// [EN] Run trigger action with touching entity now. / [RU] Выполнить действие триггера с коснувшейся сущностью сейчас.
		TriggerAction( other );
	}
}

/*
===============================================================================

  idTrigger_Timer

===============================================================================
*/

// [EN] Define EV_Timer event "<timer>" with no args used by idTrigger_Timer to fire periodically. / [RU] Определить событие EV_Timer "<timer>" без аргументов для периодического срабатывания idTrigger_Timer.
const idEventDef EV_Timer( "<timer>", NULL );

// [EN] Register idTrigger_Timer as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Timer как наследника idTrigger в системе классов.
CLASS_DECLARATION( idTrigger, idTrigger_Timer )
	// [EN] Map EV_Timer to Event_Timer. / [RU] Связать EV_Timer с Event_Timer.
	EVENT( EV_Timer,		idTrigger_Timer::Event_Timer )
	// [EN] Map EV_Activate to Event_Use (toggle timer on/off). / [RU] Связать EV_Activate с Event_Use (переключение таймера).
	EVENT( EV_Activate,		idTrigger_Timer::Event_Use )
// [EN] Close idTrigger_Timer event table. / [RU] Закрыть таблицу событий idTrigger_Timer.
END_CLASS

/*
================
idTrigger_Timer::idTrigger_Timer
================
*/
/*
================
[EN] idTrigger_Timer::idTrigger_Timer: constructor; zeroes random, wait,
     delay and sets on=false (timer off until Spawn/Event_Use/Enable). Controls
     periodic target activation trigger.
[RU] idTrigger_Timer::idTrigger_Timer: конструктор; обнуляет random, wait,
     delay и ставит on=false (таймер выключен до Spawn/Event_Use/Enable).
     Управляет триггером периодической активации целей.
================
*/
idTrigger_Timer::idTrigger_Timer( void ) {
	// [EN] random extra interval = 0. / [RU] Случайная добавка к интервалу random = 0.
	random = 0.0f;
	// [EN] base interval wait = 0. / [RU] Базовый интервал wait = 0.
	wait = 0.0f;
	// [EN] Timer initially off. / [RU] Таймер изначально выключен.
	on = false;
	// [EN] initial play delay = 0. / [RU] Начальная задержка запуска delay = 0.
	delay = 0.0f;
}

/*
================
idTrigger_Timer::Save
================
*/
/*
================
[EN] idTrigger_Timer::Save: writes random, wait, on, delay, onName, offName to
     savegame in this order, preserving periodic trigger state/timings and name
     filters across load.
[RU] idTrigger_Timer::Save: записывает random, wait, on, delay, onName,
     offName в сохранение в этом порядке, сохраняя состояние/тайминги
     периодического триггера и фильтры имён при загрузке.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_Timer::Save( idSaveGame *savefile ) const {
	// [EN] Save random interval spread. / [RU] Сохранить random.
	savefile->WriteFloat( random );
	// [EN] Save base interval wait. / [RU] Сохранить wait.
	savefile->WriteFloat( wait );
	// [EN] Save on/off state. / [RU] Сохранить состояние on.
	savefile->WriteBool( on );
	// [EN] Save initial delay. / [RU] Сохранить delay.
	savefile->WriteFloat( delay );
	// [EN] Save allowed on-name string. / [RU] Сохранить onName.
	savefile->WriteString( onName );
	// [EN] Save allowed off-name string. / [RU] Сохранить offName.
	savefile->WriteString( offName );
}

/*
================
idTrigger_Timer::Restore
================
*/
/*
================
[EN] idTrigger_Timer::Restore: reads random, wait, on, delay, onName, offName
     from savegame in Save order, restoring timer state and name restrictions.
[RU] idTrigger_Timer::Restore: читает random, wait, on, delay, onName, offName
     из сохранения в порядке Save, восстанавливая состояние и ограничения имён.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_Timer::Restore( idRestoreGame *savefile ) {
	// [EN] Restore random. / [RU] Восстановить random.
	savefile->ReadFloat( random );
	// [EN] Restore wait. / [RU] Восстановить wait.
	savefile->ReadFloat( wait );
	// [EN] Restore on/off flag. / [RU] Восстановить on.
	savefile->ReadBool( on );
	// [EN] Restore delay. / [RU] Восстановить delay.
	savefile->ReadFloat( delay );
	// [EN] Restore onName. / [RU] Восстановить onName.
	savefile->ReadString( onName );
	// [EN] Restore offName. / [RU] Восстановить offName.
	savefile->ReadString( offName );
}

/*
================
idTrigger_Timer::Spawn

Repeatedly fires its targets.
Can be turned on or off by using.
================
*/
/*
================
[EN] idTrigger_Timer::Spawn: reads spawnargs and configures periodic trigger.
     Original comment above: "Repeatedly fires its targets. Can be turned on
     or off by using." Reads random default "1", wait default "1", start_on
     bool default false into on, delay default "0", onName and offName. If
     random >= wait and wait >= 0 clamps random=wait-0.001 with warning. If on
     posts first EV_Timer after delay seconds. Affects gameplay doors/light/
     script timers driven by this trigger.
[RU] idTrigger_Timer::Spawn: читает spawnargs и настраивает периодический
     триггер. Оригинальный комментарий выше: «Периодически запускает свои
     цели. Может включаться/выключаться использованием». Читает random (1),
     wait (1), start_on (false) в on, delay (0), onName, offName. Если
     random >= wait и wait >= 0, ставит random=wait-0.001 с предупреждением.
     Если on, ставит первый EV_Timer через delay секунд. Влияет на игровые
     таймеры дверей/света/скриптов, управляемые триггером.
================
*/
void idTrigger_Timer::Spawn( void ) {
	// [EN] Read random spread seconds (default 1). / [RU] Прочитать random (1).
	spawnArgs.GetFloat( "random", "1", random );
	// [EN] Read wait interval seconds (default 1). / [RU] Прочитать wait (1).
	spawnArgs.GetFloat( "wait", "1", wait );
	// [EN] Read start_on bool (default false) into on. / [RU] Прочитать start_on (false) в on.
	spawnArgs.GetBool( "start_on", "0", on );
	// [EN] Read initial delay seconds (default 0). / [RU] Прочитать delay (0).
	spawnArgs.GetFloat( "delay", "0", delay );
	// [EN] Read optional activator name required to turn timer on. / [RU] Прочитать необязательное имя активатора для включения.
	onName = spawnArgs.GetString( "onName" );
	// [EN] Read optional activator name required to turn timer off. / [RU] Прочитать необязательное имя активатора для выключения.
	offName = spawnArgs.GetString( "offName" );

	// [EN] Invalid random >= wait with non-negative wait? / [RU] Некорректный random >= wait при wait >= 0?
	if ( random >= wait && wait >= 0 ) {
		// [EN] Clamp random to slightly below wait (wait - 0.001). / [RU] Ограничить random чуть ниже wait (wait - 0.001).
		random = wait - 0.001;
		// [EN] Warn about invalid random >= wait interval. / [RU] Предупредить о random >= wait.
		gameLocal.Warning( "idTrigger_Timer '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Start active if start_on true. / [RU] Запустить, если start_on true.
	if ( on ) {
		// [EN] Schedule first EV_Timer after delay seconds. / [RU] Запланировать первый EV_Timer через delay секунд.
		PostEventSec( &EV_Timer, delay );
	}
}

/*
================
idTrigger_Timer::Enable
================
*/
/*
================
[EN] idTrigger_Timer::Enable: overrides base Enable. Original comment above:
     "if off, turn it on." If on is false, sets on=true and posts first
     EV_Timer after delay seconds; if already on does nothing. Periodic trigger
     then activates targets every wait+random seconds via Event_Timer.
[RU] idTrigger_Timer::Enable: переопределяет базовый Enable. Оригинальный
     комментарий выше: «если выключен, включить». При on==false ставит
     on=true и планирует первый EV_Timer через delay секунд; если уже включён,
     ничего не делает. Далее триггер периодически активирует цели каждые
     wait+random секунд через Event_Timer.
================
*/
void idTrigger_Timer::Enable( void ) {
	// if off, turn it on
	// [EN] Timer currently off? / [RU] Таймер сейчас выключен?
	if ( !on ) {
		// [EN] Mark timer on. / [RU] Включить таймер.
		on = true;
		// [EN] Schedule first EV_Timer after delay seconds. / [RU] Запланировать первый EV_Timer через delay секунд.
		PostEventSec( &EV_Timer, delay );
	}
}

/*
================
idTrigger_Timer::Disable
================
*/
/*
================
[EN] idTrigger_Timer::Disable: overrides base Disable. Original comment above:
     "if on, turn it off." If on is true sets on=false and calls
     CancelEvents(&EV_Timer) to cancel all pending timer events so periodic
     firing stops. Gameplay timer stops activating targets.
[RU] idTrigger_Timer::Disable: переопределяет базовый Disable. Оригинальный
     комментарий выше: «если включён, выключить». При on==true ставит on=false
     и вызывает CancelEvents(&EV_Timer) для отмены всех ожидающих событий
     таймера, останавливая периодический запуск. Игровой таймер перестаёт
     активировать цели.
================
*/
void idTrigger_Timer::Disable( void ) {
	// if on, turn it off
	// [EN] Timer currently on? / [RU] Таймер сейчас включён?
	if ( on ) {
		// [EN] Mark timer off. / [RU] Выключить таймер.
		on = false;
		// [EN] Cancel all pending EV_Timer events for this trigger. / [RU] Отменить все ожидающие EV_Timer этого триггера.
		CancelEvents( &EV_Timer );
	}
}

/*
================
idTrigger_Timer::Event_Timer
================
*/
/*
================
[EN] idTrigger_Timer::Event_Timer: timer tick. Activates targets with this
     trigger as activator (ActivateTargets(this)), then if wait >= 0 posts
     next EV_Timer after wait + random * random.CRandomFloat() seconds
     (negative wait stops rescheduling). Drives periodic gameplay events.
[RU] idTrigger_Timer::Event_Timer: тик таймера. Активирует цели, передавая этот
     триггер как активатор (ActivateTargets(this)), затем при wait >= 0 ставит
     следующий EV_Timer через wait + random * CRandomFloat() секунд
     (отрицательный wait останавливает планирование). Управляет периодическими
     игровыми событиями.
================
*/
void idTrigger_Timer::Event_Timer( void ) {
	// [EN] Fire all target entities (activator = this trigger). / [RU] Активировать все цели (активатор = этот триггер).
	ActivateTargets( this );

	// set time before next firing
	// [EN] Existing comment "set time before next firing" above translated: if wait >= 0 schedule next tick. / [RU] Перевод комментария «set time before next firing» выше: при wait >= 0 запланировать следующий тик.
	if ( wait >= 0.0f ) {
		// [EN] Reschedule EV_Timer after wait + random spread seconds. / [RU] Перепланировать EV_Timer через wait + случайный разброс секунд.
		PostEventSec( &EV_Timer, wait + gameLocal.random.CRandomFloat() * random );
	}
}

/*
================
idTrigger_Timer::Event_Use
================
*/
/*
================
[EN] idTrigger_Timer::Event_Use: EV_Activate handler toggling timer on/off.
     Original comments: "if on, turn it off"; "turn it on". If on: when
     offName non-empty and activator name differs (offName.Icmp(activator->
     GetName()) != 0) returns without toggling; else on=false and cancels
     EV_Timer. If off: when onName non-empty and activator name differs
     returns; else on=true and posts EV_Timer after delay seconds.
     Note original dereferences activator->GetName() assuming non-NULL.
[RU] idTrigger_Timer::Event_Use: обработчик EV_Activate, переключающий таймер.
     Оригинальные комментарии: «если включён — выключить», «включить». Если on:
     при непустом offName и несовпадении имени активатора
     (offName.Icmp(activator->GetName()) != 0) выходит без переключения; иначе
     on=false и отмена EV_Timer. Если выключен: при непустом onName и
     несовпадении имени выходит; иначе on=true и EV_Timer через delay секунд.
     Оригинал разыменовывает activator->GetName(), предполагая non-NULL.
@param activator [EN] Entity that used/activated timer / [RU] Сущность, использовавшая/активировавшая таймер
================
*/
void idTrigger_Timer::Event_Use( idEntity *activator ) {
	// if on, turn it off
	// [EN] Existing comment "if on, turn it off" above translated: timer currently on? / [RU] Перевод комментария «if on, turn it off» выше: таймер включён?
	if ( on ) {
		// [EN] offName restriction set and activator name differs? / [RU] Задан offName и имя активатора не совпадает?
		if ( offName.Length() && offName.Icmp( activator->GetName() ) ) {
			// [EN] Non-matching activator cannot turn timer off. / [RU] Неподходящий активатор не может выключить таймер.
			return;
		}
		// [EN] Turn timer off. / [RU] Выключить таймер.
		on = false;
		// [EN] Cancel pending timer events. / [RU] Отменить ожидающие события таймера.
		CancelEvents( &EV_Timer );
	// [EN] Timer off: handle turning it on. / [RU] Таймер выключен: обработка включения.
	} else {
		// turn it on
		// [EN] Existing comment "turn it on" above translated: onName restriction set and activator name differs? / [RU] Перевод комментария «turn it on» выше: задан onName и имя активатора не совпадает?
		if ( onName.Length() && onName.Icmp( activator->GetName() ) ) {
			// [EN] Non-matching activator cannot turn timer on. / [RU] Неподходящий активатор не может включить таймер.
			return;
		}
		// [EN] Turn timer on. / [RU] Включить таймер.
		on = true;
		// [EN] Schedule first EV_Timer after delay seconds. / [RU] Запланировать первый EV_Timer через delay секунд.
		PostEventSec( &EV_Timer, delay );
	}
}

/*
===============================================================================

  idTrigger_Count

===============================================================================
*/

// [EN] Register idTrigger_Count as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Count как наследника idTrigger.
CLASS_DECLARATION( idTrigger, idTrigger_Count )
	// [EN] Map EV_Activate to Event_Trigger (counts activation). / [RU] Связать EV_Activate с Event_Trigger (считает активации).
	EVENT( EV_Activate,	idTrigger_Count::Event_Trigger )
	// [EN] Map EV_TriggerAction to Event_TriggerAction (fires targets after count reached). / [RU] Связать EV_TriggerAction с Event_TriggerAction (запуск целей после набора count).
	EVENT( EV_TriggerAction,	idTrigger_Count::Event_TriggerAction )
// [EN] Close idTrigger_Count event table. / [RU] Закрыть таблицу событий idTrigger_Count.
END_CLASS

/*
================
idTrigger_Count::idTrigger_Count
================
*/
/*
================
[EN] idTrigger_Count::idTrigger_Count: constructor; zeroes goal (required
     count), current count and delay. Counts EV_Activate activations and fires
     targets when count reaches goal.
[RU] idTrigger_Count::idTrigger_Count: конструктор; обнуляет goal (требуемое
     число), текущий count и delay. Считает активации EV_Activate и запускает
     цели при достижении goal.
================
*/
idTrigger_Count::idTrigger_Count( void ) {
	// [EN] Required activation goal = 0 (set in Spawn). / [RU] Требуемое число срабатываний goal = 0 (задаётся в Spawn).
	goal = 0;
	// [EN] Current activation count = 0. / [RU] Текущее число активаций count = 0.
	count = 0;
	// [EN] Firing delay seconds = 0. / [RU] Задержка запуска delay = 0.
	delay = 0.0f;
}

/*
================
idTrigger_Count::Save
================
*/
/*
================
[EN] idTrigger_Count::Save: writes int goal, int count and float delay to
     savegame, preserving count trigger progress across loads.
[RU] idTrigger_Count::Save: записывает int goal, int count и float delay в
     сохранение, сохраняя прогресс счётчика срабатываний при загрузке.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_Count::Save( idSaveGame *savefile ) const {
	// [EN] Save required goal count. / [RU] Сохранить goal.
	savefile->WriteInt( goal );
	// [EN] Save current count. / [RU] Сохранить count.
	savefile->WriteInt( count );
	// [EN] Save delay seconds. / [RU] Сохранить delay.
	savefile->WriteFloat( delay );
}

/*
================
idTrigger_Count::Restore
================
*/
/*
================
[EN] idTrigger_Count::Restore: reads int goal, int count, float delay in Save
     order, restoring count trigger state.
[RU] idTrigger_Count::Restore: читает int goal, int count, float delay в
     порядке Save, восстанавливая состояние счётчика.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_Count::Restore( idRestoreGame *savefile ) {
	// [EN] Restore goal. / [RU] Восстановить goal.
	savefile->ReadInt( goal );
	// [EN] Restore count. / [RU] Восстановить count.
	savefile->ReadInt( count );
	// [EN] Restore delay. / [RU] Восстановить delay.
	savefile->ReadFloat( delay );
}

/*
================
idTrigger_Count::Spawn
================
*/
/*
================
[EN] idTrigger_Count::Spawn: reads required count spawnarg "count" (default 1)
     into goal, delay seconds (default 0), and resets current count=0. The
     trigger fires after goal activations (or repeats count when "repeat" true);
     if no repeat, goal becomes -1 after firing and trigger removes itself.
[RU] idTrigger_Count::Spawn: читает "count" (по умолчанию 1) в goal, delay
     (0) и сбрасывает count=0. Триггер срабатывает после goal активаций (или
     сбрасывает count при "repeat" true); без repeat после запуска goal
     становится -1 и триггер удаляет себя.
================
*/
void idTrigger_Count::Spawn( void ) {
	// [EN] Read required count (default 1) into goal. / [RU] Прочитать count (1) в goal.
	spawnArgs.GetInt( "count", "1", goal );
	// [EN] Read delay seconds (default 0). / [RU] Прочитать delay (0).
	spawnArgs.GetFloat( "delay", "0", delay );
	// [EN] Reset activation counter to 0. / [RU] Сбросить счётчик активаций в 0.
	count = 0;
}

/*
================
idTrigger_Count::Event_Trigger
================
*/
/*
================
[EN] idTrigger_Count::Event_Trigger: EV_Activate handler increments count
     only while goal >= 0 (goal==-1 means exhausted). When count >= goal: if
     spawnarg "repeat" is true resets count=0 (stays usable), otherwise marks
     goal=-1 (exhausted; will be removed after action). Then posts
     EV_TriggerAction after delay seconds with activator. Drives gameplay
     multi-use triggers (e.g. activate after N uses).
[RU] idTrigger_Count::Event_Trigger: обработчик EV_Activate; увеличивает count
     только пока goal >= 0 (goal==-1 — исчерпан). При count >= goal: если
     spawnarg "repeat" истинен, сбрасывает count=0 (многоразовый), иначе
     ставит goal=-1 (исчерпан; удалится после действия). Затем ставит
     EV_TriggerAction через delay секунд с активатором. Управляет игровыми
     многоразовыми триггерами (срабатывание после N использований).
@param activator [EN] Entity activating trigger / [RU] Активирующая сущность
================
*/
void idTrigger_Count::Event_Trigger( idEntity *activator ) {
	// goal of -1 means trigger has been exhausted
	// [EN] Existing comment above translated: goal >= 0 means not yet exhausted; goal=-1 means trigger has been exhausted. / [RU] Перевод комментария выше: goal >= 0 — ещё не исчерпан; goal=-1 — триггер исчерпан.
	if (goal >= 0) {
		// [EN] Count this activation. / [RU] Учесть эту активацию.
		count++;
		// [EN] Reached required activation count? / [RU] Достигнуто требуемое число активаций?
		if ( count >= goal ) {
			// [EN] Can trigger repeat after firing ("repeat" spawnarg)? / [RU] Может ли триггер повторяться ("repeat")?
			if (spawnArgs.GetBool("repeat")) {
				// [EN] Reset counter for another cycle. / [RU] Сбросить счётчик для нового цикла.
				count = 0;
			// [EN] No repeat: mark trigger exhausted. / [RU] Без repeat: пометить триггер исчерпанным.
			} else {
				// [EN] goal=-1 disables further counting and triggers removal after action. / [RU] goal=-1 отключает дальнейший счёт и запускает удаление после действия.
				goal = -1;
			}
			// [EN] Schedule EV_TriggerAction after delay seconds with activator. / [RU] Запланировать EV_TriggerAction через delay секунд с активатором.
			PostEventSec( &EV_TriggerAction, delay, activator );
		}
	}
}

/*
================
idTrigger_Count::Event_TriggerAction
================
*/
/*
================
[EN] idTrigger_Count::Event_TriggerAction: delayed action after count goal is
     reached: calls ActivateTargets(activator) and CallScript(); if goal == -1
     (exhausted/non-repeating) posts EV_Remove at 0 ms so trigger deletes itself
     after firing. Affects gameplay targets/scripts fired on Nth use.
[RU] idTrigger_Count::Event_TriggerAction: отложенное действие после набора
     count: вызывает ActivateTargets(activator) и CallScript(); если goal == -1
     (исчерпан/без повтора), ставит EV_Remove с задержкой 0 мс, и триггер
     удаляет себя после срабатывания. Влияет на цели/скрипты при N-м использовании.
@param activator [EN] Stored activator / [RU] Сохранённый активатор
================
*/
void idTrigger_Count::Event_TriggerAction( idEntity *activator ) {
	// [EN] Fire all targets with stored activator. / [RU] Активировать все цели с сохранённым активатором.
	ActivateTargets( activator );
	// [EN] Call trigger's script function if set. / [RU] Вызвать функцию скрипта триггера, если задана.
	CallScript();
	// [EN] Exhausted non-repeating trigger? / [RU] Исчерпанный неповторяемый триггер?
	if ( goal == -1 ) {
		// [EN] Schedule entity removal at 0 ms delay. / [RU] Запланировать удаление сущности с задержкой 0 мс.
		PostEventMS( &EV_Remove, 0 );
	}
}

/*
===============================================================================

  idTrigger_Hurt

===============================================================================
*/

// [EN] Register idTrigger_Hurt as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Hurt как наследника idTrigger.
CLASS_DECLARATION( idTrigger, idTrigger_Hurt )
	// [EN] Map touch event EV_Touch to Event_Touch (damage on touch). / [RU] Связать касание EV_Touch с Event_Touch (урон при касании).
	EVENT( EV_Touch,		idTrigger_Hurt::Event_Touch )
	// [EN] Map activation event EV_Activate to Event_Toggle (turn hurt volume on/off). / [RU] Связать EV_Activate с Event_Toggle (вкл/выкл зону урона).
	EVENT( EV_Activate,		idTrigger_Hurt::Event_Toggle )
// [EN] Close idTrigger_Hurt event table. / [RU] Закрыть таблицу событий idTrigger_Hurt.
END_CLASS


/*
================
idTrigger_Hurt::idTrigger_Hurt
================
*/
/*
================
[EN] idTrigger_Hurt::idTrigger_Hurt: constructor; sets on=false, delay=0,
     nextTime=0. Hurt trigger damages entities touching it while active, with
     delay cooldown between damage applications; can be toggled on/off.
[RU] idTrigger_Hurt::idTrigger_Hurt: конструктор; ставит on=false, delay=0,
     nextTime=0. Триггер урона наносит урон касающимся сущностям, пока активен,
     с паузой delay между нанесениями; может включаться/выключаться.
================
*/
idTrigger_Hurt::idTrigger_Hurt( void ) {
	// [EN] Hurt trigger initially off. / [RU] Триггер урона изначально выключен.
	on = false;
	// [EN] Damage cooldown delay seconds = 0. / [RU] Пауза между уроном delay = 0.
	delay = 0.0f;
	// [EN] Earliest next damage time (ms) = 0. / [RU] Ближайшее время следующего урона (мс) = 0.
	nextTime = 0;
}

/*
================
idTrigger_Hurt::Save
================
*/
/*
================
[EN] idTrigger_Hurt::Save: writes bool on, float delay and int nextTime to
     savegame, preserving hurt trigger active state/cooldown across load.
[RU] idTrigger_Hurt::Save: записывает bool on, float delay и int nextTime в
     сохранение, сохраняя активность/паузу триггера урона при загрузке.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_Hurt::Save( idSaveGame *savefile ) const {
	// [EN] Save on flag. / [RU] Сохранить on.
	savefile->WriteBool( on );
	// [EN] Save delay seconds. / [RU] Сохранить delay.
	savefile->WriteFloat( delay );
	// [EN] Save next damage time. / [RU] Сохранить nextTime.
	savefile->WriteInt( nextTime );
}

/*
================
idTrigger_Hurt::Restore
================
*/
/*
================
[EN] idTrigger_Hurt::Restore: reads bool on, float delay, int nextTime in Save
     order, restoring hurt trigger state.
[RU] idTrigger_Hurt::Restore: читает bool on, float delay, int nextTime в
     порядке Save, восстанавливая состояние триггера урона.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_Hurt::Restore( idRestoreGame *savefile ) {
	// [EN] Restore on flag. / [RU] Восстановить on.
	savefile->ReadBool( on );
	// [EN] Restore delay seconds. / [RU] Восстановить delay.
	savefile->ReadFloat( delay );
	// [EN] Restore nextTime. / [RU] Восстановить nextTime.
	savefile->ReadInt( nextTime );
}

/*
================
idTrigger_Hurt::Spawn

	Damages activator
	Can be turned on or off by using.
================
*/
/*
================
[EN] idTrigger_Hurt::Spawn: configures damage-on-touch trigger. Original
     comment above: "Damages activator. Can be turned on or off by using."
     Reads bool spawnarg "on" (default true) into on, float "delay" (default
     "1.0") into delay, sets nextTime=gameLocal.time, calls Enable() (base
     Enable sets CONTENTS_TRIGGER and EnableClip). Affects player/monster
     health on touch while on; gameplay trap/damage volume.
[RU] idTrigger_Hurt::Spawn: настраивает триггер урона по касанию. Оригинальный
     комментарий выше: «Наносит урон активатору. Может включаться/выключаться
     использованием». Читает bool "on" (по умолчанию true) в on, float "delay"
     (1.0) в delay, ставит nextTime=gameLocal.time, вызывает Enable() (базовый
     включает CONTENTS_TRIGGER и EnableClip). Влияет на здоровье игрока/монстров
     при касании, пока on; игровая ловушка/зона урона.
================
*/
void idTrigger_Hurt::Spawn( void ) {
	// [EN] Read "on" bool (default true) into on. / [RU] Прочитать "on" (true) в on.
	spawnArgs.GetBool( "on", "1", on );
	// [EN] Read damage cooldown "delay" seconds (default 1.0). / [RU] Прочитать паузу "delay" (1.0 с).
	spawnArgs.GetFloat( "delay", "1.0", delay );
	// [EN] Allow damage immediately (nextTime = current game time). / [RU] Разрешить урон сразу (nextTime = текущее время).
	nextTime = gameLocal.time;
	// [EN] Enable trigger volume contents/clip. / [RU] Включить содержимое/клип триггерного объёма.
	Enable();
}

/*
================
idTrigger_Hurt::Event_Touch
================
*/
/*
================
[EN] idTrigger_Hurt::Event_Touch: EV_Touch handler. If on, other non-NULL
     and gameLocal.time >= nextTime: reads damage declaration name from
     spawnarg "def_damage" (default "damage_painTrigger"), applies
     other->Damage(NULL, NULL, vec3_origin, damage, 1.0f, INVALID_JOINT) (full
     damage scale 1, no inflictor/attacker), activates targets with other as
     activator, calls CallScript(), then sets nextTime=gameLocal.time +
     SEC2MS(delay) cooldown. This is a gameplay damage volume trap affecting
     health/armor/death of touching entities.
[RU] idTrigger_Hurt::Event_Touch: обработчик EV_Touch. Если on, other не NULL
     и gameLocal.time >= nextTime: берёт имя декларации урона из "def_damage"
     (по умолчанию "damage_painTrigger"), наносит
     other->Damage(NULL, NULL, vec3_origin, damage, 1.0f, INVALID_JOINT)
     (масштаб 1, без inflictor/attacker), активирует цели с other как
     активатором, вызывает CallScript(), затем ставит nextTime=gameLocal.time +
     SEC2MS(delay). Игровая зона урона/ловушка, влияет на здоровье/броню/смерть
     коснувшихся сущностей.
@param other [EN] Entity touching damage volume / [RU] Сущность, коснувшаяся зоны урона
@param trace [EN] Collision trace (unused) / [RU] Трассировка касания (не используется)
================
*/
void idTrigger_Hurt::Event_Touch( idEntity *other, trace_t *trace ) {
	// [EN] Local pointer: damage declaration name string. / [RU] Локальный указатель: имя декларации урона.
	const char *damage;

	// [EN] Active damage and cooldown elapsed with valid victim? / [RU] Урон активен, пауза прошла и есть цель?
	if ( on && other && gameLocal.time >= nextTime ) {
		// [EN] Read damage def name from spawnarg "def_damage" (default damage_painTrigger). / [RU] Прочитать имя урона из "def_damage" (по умолчанию damage_painTrigger).
		damage = spawnArgs.GetString( "def_damage", "damage_painTrigger" );
		// [EN] Apply full damage (scale 1.0) to other entity with no attacker/inflictor. / [RU] Нанести полный урон (масштаб 1.0) сущности other без атакующего/inflictor.
		other->Damage( NULL, NULL, vec3_origin, damage, 1.0f, INVALID_JOINT );

		// [EN] Also activate targets using touched entity as activator. / [RU] Также активировать цели, передав коснувшуюся сущность как активатор.
		ActivateTargets( other );
		// [EN] Call trigger script function if present. / [RU] Вызвать функцию скрипта триггера, если есть.
		CallScript();

		// [EN] Set next damage time = now + delay ms. / [RU] Назначить следующий урон = сейчас + delay мс.
		nextTime = gameLocal.time + SEC2MS( delay );
	}
}

/*
================
idTrigger_Hurt::Event_Toggle
================
*/
/*
================
[EN] idTrigger_Hurt::Event_Toggle: EV_Activate handler toggles on flag
     (on = !on), turning damage delivery on/off from scripts/other entities.
     Affects whether touching this volume hurts entities.
[RU] idTrigger_Hurt::Event_Toggle: обработчик EV_Activate переключает on
     (on = !on), включая/выключая нанесение урона скриптами/другими
     сущностями. Определяет, наносит ли объём урон при касании.
@param activator [EN] Entity activating toggle (unused) / [RU] Активирующая сущность (не используется)
================
*/
void idTrigger_Hurt::Event_Toggle( idEntity *activator ) {
	// [EN] Invert active flag. / [RU] Инвертировать флаг активности.
	on = !on;
}


/*
===============================================================================

  idTrigger_Fade

===============================================================================
*/

// [EN] Register idTrigger_Fade as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Fade как наследника idTrigger.
CLASS_DECLARATION( idTrigger, idTrigger_Fade )
	// [EN] Map EV_Activate to Event_Trigger. / [RU] Связать EV_Activate с Event_Trigger.
	EVENT( EV_Activate,		idTrigger_Fade::Event_Trigger )
// [EN] Close idTrigger_Fade event table. / [RU] Закрыть таблицу событий idTrigger_Fade.
END_CLASS

/*
================
idTrigger_Fade::Event_Trigger
================
*/
/*
================
[EN] idTrigger_Fade::Event_Trigger: EV_Activate handler for screen fade
     trigger. Gets local player (if exists): reads RGBA fade color spawnarg
     "fadeColor" (default "0, 0, 0, 1"), fade time seconds "fadeTime" (default
     0.5) converted SEC2MS, calls player->playerView.Fade(fadeColor,fadeTime)
     to fade the screen for the player, then posts EV_ActivateTargets after
     fadeTime ms with activator so target entities fire when fade completes.
     Gameplay/cinematic effect affecting player's view; no effect without local
     player.
[RU] idTrigger_Fade::Event_Trigger: обработчик EV_Activate для триггера
     затемнения экрана. Берёт локального игрока (если есть): читает RGBA-цвет
     "fadeColor" (по умолчанию "0, 0, 0, 1"), время затемнения в секундах
     "fadeTime" (0.5) через SEC2MS, вызывает
     player->playerView.Fade(fadeColor,fadeTime) для затемнения экрана и затем
     ставит EV_ActivateTargets через fadeTime мс с активатором, чтобы цели
     сработали после завершения затемнения. Игровой/кинематографический эффект
     на экран игрока; без локального игрока ничего не делает.
@param activator [EN] Entity activating trigger (forwarded to targets after fade) / [RU] Активирующая сущность (передаётся целям после затемнения)
================
*/
void idTrigger_Fade::Event_Trigger( idEntity *activator ) {
	// [EN] Local vector: fade RGBA color. / [RU] Локальный вектор: RGBA-цвет затемнения.
	idVec4		fadeColor;
	// [EN] Local int: fade duration in milliseconds. / [RU] Локальный int: длительность затемнения в мс.
	int			fadeTime;
	// [EN] Local pointer: local player whose view is faded. / [RU] Локальный указатель: локальный игрок, чей вид затемняется.
	idPlayer	*player;

	// [EN] Get local player (may be NULL). / [RU] Получить локального игрока (может быть NULL).
	player = gameLocal.GetLocalPlayer();
	// [EN] Only fade/delay targets if local player exists. / [RU] Затемнять/задерживать цели только при наличии локального игрока.
	if ( player ) {
		// [EN] Read fade RGBA vector (default black opaque) from spawnarg fadeColor. / [RU] Прочитать RGBA-цвет (по умолчанию чёрный непрозрачный) из "fadeColor".
		fadeColor = spawnArgs.GetVec4( "fadeColor", "0, 0, 0, 1" );
		// [EN] Read fade duration seconds (default 0.5) and convert to milliseconds. / [RU] Прочитать длительность "fadeTime" (0.5 с) и перевести в мс.
		fadeTime = SEC2MS( spawnArgs.GetFloat( "fadeTime", "0.5" ) );
		// [EN] Start player's screen fade with color over fadeTime ms. / [RU] Запустить затемнение экрана игрока этим цветом на fadeTime мс.
		player->playerView.Fade( fadeColor, fadeTime );
		// [EN] Schedule EV_ActivateTargets with activator after fade time completes. / [RU] Запланировать EV_ActivateTargets с активатором по завершении затемнения.
		PostEventMS( &EV_ActivateTargets, fadeTime, activator );
	}
}

/*
===============================================================================

  idTrigger_Touch

===============================================================================
*/

// [EN] Register idTrigger_Touch as subclass of idTrigger in class system. / [RU] Зарегистрировать idTrigger_Touch как наследника idTrigger.
CLASS_DECLARATION( idTrigger, idTrigger_Touch )
	// [EN] Map EV_Activate to Event_Trigger (toggles continuous touch thinking). / [RU] Связать EV_Activate с Event_Trigger (переключает постоянное отслеживание касаний).
	EVENT( EV_Activate,		idTrigger_Touch::Event_Trigger )
// [EN] Close idTrigger_Touch event table. / [RU] Закрыть таблицу событий idTrigger_Touch.
END_CLASS


/*
================
idTrigger_Touch::idTrigger_Touch
================
*/
/*
================
[EN] idTrigger_Touch::idTrigger_Touch: constructor; initializes separately
     owned/kept clipModel pointer to NULL (allocated in Spawn). This trigger
     periodically tests overlap of its clip volume with other clip models.
[RU] idTrigger_Touch::idTrigger_Touch: конструктор; инициализирует отдельный
     указатель clipModel в NULL (создаётся в Spawn). Этот триггер периодически
     проверяет перекрытие своего клип-объёма с другими клип-моделями.
================
*/
idTrigger_Touch::idTrigger_Touch( void ) {
	// [EN] No copied clip model yet. / [RU] Копия клип-модели ещё не создана.
	clipModel = NULL;
}

/*
================
idTrigger_Touch::Spawn
================
*/
/*
================
[EN] idTrigger_Touch::Spawn: prepares continuous overlap trigger. Original
     comments above: "get the clip model" and "remove the collision model from
     the physics object". Creates new idClipModel copying the physics clip
     model geometry (stored in member clipModel), then detaches it from physics
     via GetPhysics()->SetClipModel(NULL,1.0f) so entity itself isn't solid/touch
     volume; if spawnarg "start_on" true calls BecomeActive(TH_THINK) so Think
     runs TouchEntities each frame. Gameplay trigger for volumetric overlaps.
[RU] idTrigger_Touch::Spawn: готовит триггер постоянного перекрытия. Оригинальные
     комментарии выше: «получить клип-модель» и «убрать модель столкновений из
     физического объекта». Создаёт новую idClipModel — копию геометрии клипа
     физики (в члене clipModel), затем отвязывает её от физики через
     GetPhysics()->SetClipModel(NULL,1.0f), чтобы сама сущность не была
     твёрдой/объёмом касаний; при spawnarg "start_on" вызывает
     BecomeActive(TH_THINK), и Think каждый кадр запускает TouchEntities.
     Игровой триггер объёмных перекрытий.
================
*/
void idTrigger_Touch::Spawn( void ) {
	// get the clip model
	// [EN] Existing comment "get the clip model" above translated: allocate a copy of entity's physics clip model for overlap queries. / [RU] Перевод комментария «get the clip model» выше: создать копию клип-модели физики сущности для проверки перекрытий.
	clipModel = new idClipModel( GetPhysics()->GetClipModel() );

	// remove the collision model from the physics object
	// [EN] Existing comment "remove the collision model from the physics object" above translated: detach clip model from entity physics so only independent clipModel is used by TouchEntities. / [RU] Перевод комментария «remove the collision model from the physics object» выше: отвязать клип-модель от физики сущности, чтобы TouchEntities использовал только независимую clipModel.
	GetPhysics()->SetClipModel( NULL, 1.0f );

	// [EN] Start active by default if spawnarg start_on true. / [RU] Запустить сразу, если spawnarg start_on истинен.
	if ( spawnArgs.GetBool( "start_on" ) ) {
		// [EN] Enable TH_THINK so Think calls TouchEntities each frame. / [RU] Включить TH_THINK, чтобы Think вызывал TouchEntities каждый кадр.
		BecomeActive( TH_THINK );
	}
}

/*
================
idTrigger_Touch::Save
================
*/
/*
================
[EN] idTrigger_Touch::Save: saves the independent clipModel using
     savefile->WriteClipModel(clipModel) so overlap volume restores after load.
[RU] idTrigger_Touch::Save: сохраняет независимую clipModel через
     savefile->WriteClipModel(clipModel), чтобы объём перекрытия восстановился
     после загрузки.
@param savefile [EN] Savegame writer / [RU] Писатель сохранения
================
*/
void idTrigger_Touch::Save( idSaveGame *savefile ) {
	// [EN] Serialize clip model geometry/reference. / [RU] Записать клип-модель.
	savefile->WriteClipModel( clipModel );
}

/*
================
idTrigger_Touch::Restore
================
*/
/*
================
[EN] idTrigger_Touch::Restore: reads saved clip model via
     savefile->ReadClipModel(clipModel) to restore overlap volume after load.
[RU] idTrigger_Touch::Restore: читает сохранённую клип-модель через
     savefile->ReadClipModel(clipModel), восстанавливая объём перекрытия.
@param savefile [EN] Savegame reader / [RU] Читатель сохранения
================
*/
void idTrigger_Touch::Restore( idRestoreGame *savefile ) {
	// [EN] Deserialize clip model. / [RU] Прочитать клип-модель.
	savefile->ReadClipModel( clipModel );
}

/*
================
idTrigger_Touch::TouchEntities
================
*/
/*
================
[EN] idTrigger_Touch::TouchEntities: continuous overlap check. Requires
     clipModel non-NULL and scriptFunction set (from spawnarg "call"),
     otherwise returns. Computes world bounds of clipModel via
     FromTransformedBounds(clipModel bounds, origin, axis); asks
     gameLocal.clip.ClipModelsTouchingBounds(bounds,-1,clipModelList,
     MAX_GENTITIES) for all clip models touching that box. For each clip model:
       - skips non-trace models;
       - skips entities with no entity owner;
       - checks exact overlap via gameLocal.clip.ContentsModel(entity clip
         origin/axis, clipModel handle/origin/axis); skips non-intersecting;
       - for each overlapping entity calls ActivateTargets(entity) and creates
         new idThread that calls scriptFunction with entity as argument and
         DelayedStart(0) (next thread slice).
     Thus when active, triggers targets/scripts for every entity overlapping
     the volume each frame; affects gameplay scripted volumes; heavy per-frame
     physics query.
[RU] idTrigger_Touch::TouchEntities: проверка постоянного перекрытия. Требует
     clipModel != NULL и заданную scriptFunction (spawnarg "call"), иначе
     выходит. Считает мировые границы clipModel через
     FromTransformedBounds(bounds, origin, axis); запрашивает
     gameLocal.clip.ClipModelsTouchingBounds(bounds,-1,clipModelList,
     MAX_GENTITIES) для всех клип-моделей в боксе. Для каждой:
       - пропускает не-trace модели;
       - пропускает без сущности-владельца;
       - проверяет точное перекрытие через gameLocal.clip.ContentsModel(origin/
         axis модели, handle/origin/axis clipModel); непересекающиеся —
         пропускает;
       - для каждой пересекающейся сущности вызывает ActivateTargets(entity) и
         создаёт новый idThread, вызывающий scriptFunction с entity как
         аргументом, DelayedStart(0) (следующий слот потоков).
     Пока активно, каждый кадр запускает цели/скрипты для всех сущностей в
     объёме; влияет на игровые скриптовые зоны; тяжёлый физический запрос каждый
     кадр.
================
*/
void idTrigger_Touch::TouchEntities( void ) {
	// [EN] Local ints: number of found clip models and loop index. / [RU] Локальные int: число найденных клип-моделей и индекс цикла.
	int numClipModels, i;
	// [EN] Local bounds: world-space bounding box of trigger clip volume. / [RU] Локальные границы: мировой бокс клип-объёма триггера.
	idBounds bounds;
	// [EN] Local clip model pointer and output array of touching clip models. / [RU] Локальный указатель клип-модели и выходной массив касающихся клип-моделей.
	idClipModel *cm, *clipModelList[ MAX_GENTITIES ];

	// [EN] Need both clip volume and script function to run overlap logic. / [RU] Нужны и клип-объём, и функция скрипта для логики перекрытия.
	if ( clipModel == NULL || scriptFunction == NULL ) {
		// [EN] Nothing configured: return. / [RU] Нечего выполнять: выйти.
		return;
	}

	// [EN] Compute world-space bounds of trigger clip model from local bounds/origin/axis. / [RU] Вычислить мировые границы клип-модели триггера из локальных bounds/origin/axis.
	bounds.FromTransformedBounds( clipModel->GetBounds(), clipModel->GetOrigin(), clipModel->GetAxis() );
	// [EN] Collect all clip models touching bounds (contents -1 = any) into clipModelList up to MAX_GENTITIES. / [RU] Собрать все клип-модели, пересекающие bounds (contents -1 = любые), в clipModelList до MAX_GENTITIES.
	numClipModels = gameLocal.clip.ClipModelsTouchingBounds( bounds, -1, clipModelList, MAX_GENTITIES );

	// [EN] Loop over every clip model found in bounds. / [RU] Цикл по всем найденным клип-моделям в границах.
	for ( i = 0; i < numClipModels; i++ ) {
		// [EN] Current clip model from result list. / [RU] Текущая клип-модель из списка.
		cm = clipModelList[ i ];

		// [EN] Only trace models represent physical collision volumes; skip others. / [RU] Только trace-модели представляют физические объёмы; остальные пропустить.
		if ( !cm->IsTraceModel() ) {
			// [EN] Skip this clip model. / [RU] Пропустить эту клип-модель.
			continue;
		}

		// [EN] Get owning entity of current clip model. / [RU] Получить сущность-владельца текущей клип-модели.
		idEntity *entity = cm->GetEntity();

		// [EN] Skip models without entity owner. / [RU] Пропустить модели без сущности.
		if ( !entity ) {
			// [EN] Continue loop. / [RU] Продолжить цикл.
			continue;
		}

		// [EN] Exact overlap test: does clipModel intersect trial clip model cm at its origin/axis? (contents -1 means any). / [RU] Точная проверка перекрытия: пересекает ли clipModel модель cm в её origin/axis? (contents -1 — любой).
		if ( !gameLocal.clip.ContentsModel( cm->GetOrigin(), cm, cm->GetAxis(), -1,
									clipModel->Handle(), clipModel->GetOrigin(), clipModel->GetAxis() ) ) {
			continue;
		}

		// [EN] Entity overlaps trigger volume: activate its targets with entity as activator. / [RU] Сущность перекрывает объём: активировать цели с entity как активатором.
		ActivateTargets( entity );

		// [EN] Local pointer: new script thread for overlap callback. / [RU] Локальный указатель: новый поток скрипта для обработки перекрытия.
		idThread *thread = new idThread();
		// [EN] Configure thread to call scriptFunction(entity, false) — entity passed as script parameter. / [RU] Настроить поток на вызов scriptFunction(entity, false) — сущность передаётся параметром скрипта.
		thread->CallFunction( entity, scriptFunction, false );
		// [EN] Start thread with 0 ms delay (next script thread update). / [RU] Запустить поток с задержкой 0 мс (следующее обновление потоков).
		thread->DelayedStart( 0 );
	}
}

/*
================
idTrigger_Touch::Think
================
*/
/*
================
[EN] idTrigger_Touch::Think: per-frame logic. While TH_THINK is active calls
     TouchEntities() to detect overlapping entities and fire targets/scripts;
     then always calls idEntity::Think() for base entity behavior. Developer/
     gameplay overlap trigger update; affects scripts/targets in volume.
[RU] idTrigger_Touch::Think: покадровая логика. Пока активен TH_THINK,
     вызывает TouchEntities() для поиска пересекающихся сущностей и запуска
     целей/скриптов; затем всегда вызывает idEntity::Think() для базового
     поведения. Обновление игрового триггера перекрытия; влияет на скрипты/цели
     в объёме.
================
*/
void idTrigger_Touch::Think( void ) {
	// [EN] Overlap watching active? / [RU] Отслеживание перекрытий активно?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Run continuous overlap test/targets/scripts. / [RU] Выполнить проверку перекрытий/цели/скрипты.
		TouchEntities();
	}
	// [EN] Run base idEntity Think (entity updates/rendering flags). / [RU] Выполнить базовый Think idEntity.
	idEntity::Think();
}

/*
================
idTrigger_Touch::Event_Trigger
================
*/
/*
================
[EN] idTrigger_Touch::Event_Trigger: EV_Activate handler toggles overlap
     monitoring: if TH_THINK active calls BecomeInactive(TH_THINK) (turn off),
     otherwise BecomeActive(TH_THINK) (turn on). Scripts/entities can toggle
     this volume trigger; affects whether touching entities activate its
     targets/scripts each frame.
[RU] idTrigger_Touch::Event_Trigger: обработчик EV_Activate переключает
     отслеживание перекрытий: при активном TH_THINK вызывает
     BecomeInactive(TH_THINK) (выключить), иначе BecomeActive(TH_THINK)
     (включить). Скрипты/сущности могут переключать объёмный триггер; влияет на
     то, активирует ли он цели/скрипты для касающихся сущностей каждый кадр.
@param activator [EN] Entity activating toggle (unused) / [RU] Активирующая сущность (не используется)
================
*/
void idTrigger_Touch::Event_Trigger( idEntity *activator ) {
	// [EN] Monitoring currently enabled via TH_THINK? / [RU] Отслеживание включено через TH_THINK?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Turn off overlap monitoring. / [RU] Выключить отслеживание перекрытий.
		BecomeInactive( TH_THINK );
	// [EN] Otherwise turn it on. / [RU] Иначе включить.
	} else {
		// [EN] Enable overlap monitoring (Think calls TouchEntities). / [RU] Включить отслеживание (Think вызывает TouchEntities).
		BecomeActive( TH_THINK );
	}
}

/*
================
idTrigger_Touch::Enable
================
*/
/*
================
[EN] idTrigger_Touch::Enable: overrides idTrigger::Enable to simply activate
     TH_THINK so Think runs TouchEntities every frame (does not change physics
     contents). Used by base spawn/events to turn continuous trigger on.
[RU] idTrigger_Touch::Enable: переопределяет idTrigger::Enable, просто
     активируя TH_THINK, чтобы Think каждый кадр запускал TouchEntities (не
     меняет содержимое физики). Используется базовым спавном/событиями для
     включения постоянного триггера.
================
*/
void idTrigger_Touch::Enable( void ) {
	// [EN] Activate TH_THINK for continuous overlap checking. / [RU] Активировать TH_THINK для постоянной проверки перекрытий.
	BecomeActive( TH_THINK );
}

/*
================
idTrigger_Touch::Disable
================
*/
/*
================
[EN] idTrigger_Touch::Disable: overrides idTrigger::Disable to deactivate
     TH_THINK, stopping Think/TouchEntities overlap checks while leaving physics
     clip detached as in Spawn. Used to turn continuous trigger off.
[RU] idTrigger_Touch::Disable: переопределяет idTrigger::Disable, снимая
     TH_THINK и останавливая проверки Think/TouchEntities, оставляя физический
     клип отвязанным как в Spawn. Используется для выключения постоянного
     триггера.
================
*/
void idTrigger_Touch::Disable( void ) {
	// [EN] Deactivate TH_THINK to stop overlap scanning. / [RU] Снять TH_THINK, чтобы прекратить сканирование перекрытий.
	BecomeInactive( TH_THINK );
}
