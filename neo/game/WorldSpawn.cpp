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
game_worldspawn.cpp

Worldspawn class.  Each map has one worldspawn which handles global spawnargs.

*/
/*
===============================================================================

	[EN] File overview: implementation of idWorldspawn (see WorldSpawn.h). This
	     is the first game entity spawned on a map. It does three global jobs:
	     1) stores itself in gameLocal.world;
	     2) applies map-wide cvars from spawnArgs ("gravity", "no_stamina");
	     3) loads and starts the map's script: it looks for
	        <mapname>.script, compiles it, calls its "main" function and then
	        launches every script function listed in worldspawn "call*" keys.
	     It also forbids removing the world.

	[RU] Обзор файла: реализация idWorldspawn (см. WorldSpawn.h). Это первая
	     игровая сущность, создаваемая на карте. Она выполняет три глобальные
	     задачи:
	     1) сохраняет себя в gameLocal.world;
	     2) применяет общие для карты cvar из spawnArgs ("gravity", "no_stamina");
	     3) загружает и запускает скрипт карты: ищет <имя_карты>.script,
	        компилирует его, вызывает функцию "main", а затем запускает все
	        скриптовые функции, перечисленные в ключах "call*" у worldspawn.
	     Кроме того, она запрещает удаление мира.

===============================================================================
*/

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"

/*
================
idWorldspawn

Every map should have exactly one worldspawn.
================
*/
/*
================
[EN] CLASS_DECLARATION registers idWorldspawn as a subclass of idEntity and
     wires the EV_Remove / EV_SafeRemove events to Event_Remove. Because the
     handler raises an error, neither script "remove()" nor the "remove"
     console command can delete the world entity.
[RU] CLASS_DECLARATION регистрирует idWorldspawn как наследника idEntity и
     привязывает события EV_Remove / EV_SafeRemove к Event_Remove. Обработчик
     вызывает ошибку, поэтому ни скриптовый "remove()", ни консольная команда
     "remove" не могут удалить сущность мира.
================
*/
CLASS_DECLARATION( idEntity, idWorldspawn )
	EVENT( EV_Remove,				idWorldspawn::Event_Remove )
	EVENT( EV_SafeRemove,			idWorldspawn::Event_Remove )
END_CLASS

/*
================
idWorldspawn::Spawn
================
*/
/*
================
[EN] Spawn: runs once while the map is loading. Steps in order:
     1) asserts there is no previous world and stores this entity in
        gameLocal.world (the rest of the game reads it from there);
     2) sets the global cvar g_gravity from the worldspawn "gravity" key
        (default DEFAULT_GRAVITY = 1066); modders change map gravity by adding
        "gravity" "<value>" to the worldspawn entity in the map;
     3) for hell levels ("no_stamina" "1") sets pm_stamina to 0;
     4) builds the script path from the map name with the ".script" extension
        and, if that file exists, compiles it and starts its "main" function;
     5) starts every script function named by "call*" keys (call, call1, ...).
     Script threads are only scheduled here (DelayedStart(0)); they run later
     through the regular thread scheduler.
[RU] Spawn: выполняется один раз при загрузке карты. Шаги по порядку:
     1) проверяет, что старого мира нет, и сохраняет эту сущность в
        gameLocal.world (остальная игра читает мир оттуда);
     2) задаёт глобальный cvar g_gravity из ключа worldspawn "gravity"
        (по умолчанию DEFAULT_GRAVITY = 1066); моддеры меняют гравитацию
        карты, добавляя "gravity" "<значение>" сущности worldspawn на карте;
     3) для адских уровней ("no_stamina" "1") обнуляет pm_stamina;
     4) составляет путь к скрипту из имени карты с расширением ".script" и,
        если файл существует, компилирует его и запускает функцию "main";
     5) запускает все скриптовые функции из ключей "call*" (call, call1, ...).
     Потоки скриптов здесь только планируются (DelayedStart(0)); выполняются
     они позже обычным планировщиком потоков.
================
*/
void idWorldspawn::Spawn( void ) {
	idStr				scriptname;		// [EN] path of the map script (<mapname>.script) / [RU] путь к скрипту карты (<имя_карты>.script)
	idThread			*thread;		// [EN] newly created script thread / [RU] только что созданный поток скрипта
	const function_t	*func;			// [EN] script function looked up by name / [RU] скриптовая функция, найденная по имени
	const idKeyValue	*kv;			// [EN] iterator over worldspawn "call*" keys / [RU] перебирает ключи "call*" у worldspawn

	assert( gameLocal.world == NULL );	// [EN] only one world per map / [RU] на карте может быть только один мир
	gameLocal.world = this;				// [EN] publish the world entity globally / [RU] публикуем сущность мира глобально

	g_gravity.SetFloat( spawnArgs.GetFloat( "gravity", va( "%f", DEFAULT_GRAVITY ) ) );	// [EN] map gravity from spawnargs, default 1066 / [RU] гравитация карты из spawnargs, по умолчанию 1066

	// disable stamina on hell levels
	// [RU] Отключаем выносливость на адских уровнях (ключ "no_stamina" "1").
	if ( spawnArgs.GetBool( "no_stamina" ) ) {
		pm_stamina.SetFloat( 0.0f );	// [EN] player movement stamina cvar set to zero / [RU] cvar выносливости игрока при движении = 0
	}

	// load script
	// [RU] Загружаем скрипт карты: maps/<имя_карты>.script (gameLocal.GetMapName() возвращает путь карты без расширения).
	scriptname = gameLocal.GetMapName();
	scriptname.SetFileExtension( ".script" );
	if ( fileSystem->ReadFile( scriptname, NULL, NULL ) > 0 ) {	// [EN] file exists and is not empty / [RU] файл существует и не пуст
		gameLocal.program.CompileFile( scriptname );	// [EN] compile the script into the running script program / [RU] компилируем скрипт в работающую программу скриптов

		// call the main function by default
		// [RU] По умолчанию вызываем функцию "main", если она объявлена в скрипте карты.
		func = gameLocal.program.FindFunction( "main" );
		if ( func != NULL ) {
			thread = new idThread( func );		// [EN] create a thread that will execute the function / [RU] создаём поток для выполнения функции
			thread->DelayedStart( 0 );		// [EN] schedule it to start with zero delay / [RU] планируем запуск с нулевой задержкой
		}
	}

	// call any functions specified in worldspawn
	// [RU] Вызываем все функции, перечисленные в ключах "call*" (call, call1, call2, ...) у worldspawn.
	kv = spawnArgs.MatchPrefix( "call" );
	while( kv != NULL ) {
		func = gameLocal.program.FindFunction( kv->GetValue() );
		if ( func == NULL ) {
			gameLocal.Error( "Function '%s' not found in script for '%s' key on worldspawn", kv->GetValue().c_str(), kv->GetKey().c_str() );
		}

		thread = new idThread( func );	// [EN] one script thread per listed function / [RU] по одному потоку скрипта на каждую функцию
		thread->DelayedStart( 0 );
		kv = spawnArgs.MatchPrefix( "call", kv );	// [EN] next "call*" key / [RU] следующий ключ "call*"
	}
}

/*
=================
idWorldspawn::Save
=================
*/
/*
=================
[EN] Save: intentionally empty in the original code. worldspawn has no state
     that is not rebuilt from the map/spawnArgs, so nothing is written.
     Note: the header declares the parameter as idRestoreGame * (original quirk).
[RU] Save: намеренно пустая в оригинальном коде. У worldspawn нет состояния,
     которое не восстанавливалось бы из карты/spawnArgs, поэтому писать нечего.
     Примечание: в заголовке тип параметра — idRestoreGame * (особенность оригинала).
     @param savefile [EN] save game object (unused) / [RU] объект сохранения (не используется)
=================
*/
void idWorldspawn::Save( idRestoreGame *savefile ) {
}

/*
=================
idWorldspawn::Restore
=================
*/
/*
=================
[EN] Restore: re-applies map-wide cvars after loading a save game.
     g_gravity and (for "no_stamina" maps) pm_stamina live in global cvars,
     so they are restored from spawnArgs here instead of being serialized.
[RU] Restore: заново применяет общие для карты cvar после загрузки сохранения.
     g_gravity и (для карт с "no_stamina") pm_stamina — глобальные cvar, поэтому
     они восстанавливаются из spawnArgs, а не сериализуются.
     @param savefile [EN] save game being read / [RU] читаемое сохранение
=================
*/
void idWorldspawn::Restore( idRestoreGame *savefile ) {
	assert( gameLocal.world == this );	// [EN] the world must already be the current one / [RU] мир должен быть уже текущим

	g_gravity.SetFloat( spawnArgs.GetFloat( "gravity", va( "%f", DEFAULT_GRAVITY ) ) );	// [EN] same formula as in Spawn() / [RU] та же формула, что и в Spawn()

	// disable stamina on hell levels
	// [RU] Снова отключаем выносливость на адских уровнях.
	if ( spawnArgs.GetBool( "no_stamina" ) ) {
		pm_stamina.SetFloat( 0.0f );
	}
}

/*
================
idWorldspawn::~idWorldspawn
================
*/
/*
================
[EN] Destructor: clears gameLocal.world when this world goes away (normally on
     map shutdown), so other code never uses a dangling pointer.
[RU] Деструктор: обнуляет gameLocal.world при удалении мира (обычно при
     выгрузке карты), чтобы остальной код не обращался к «висячему» указателю.
================
*/
idWorldspawn::~idWorldspawn() {
	if ( gameLocal.world == this ) {
		gameLocal.world = NULL;
	}
}

/*
================
idWorldspawn::Event_Remove
================
*/
/*
================
[EN] Event_Remove: called if a script or console command tries to remove the
     world entity. This is always an error, so the game stops with a message.
[RU] Event_Remove: вызывается, если скрипт или консольная команда пытается
     удалить сущность мира. Это всегда ошибка, поэтому игра останавливается с
     сообщением.
================
*/
void idWorldspawn::Event_Remove( void ) {
	gameLocal.Error( "Tried to remove world" );
}
