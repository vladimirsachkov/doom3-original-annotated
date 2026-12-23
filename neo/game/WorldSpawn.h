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

#ifndef __GAME_WORLDSPAWN_H__
#define __GAME_WORLDSPAWN_H__

/*
===============================================================================

  World entity.

===============================================================================
*/
/*
===============================================================================

	[EN] File overview: idWorldspawn is the special entity that represents the
	     whole map (the "world"). Every map has exactly one worldspawn entity;
	     it is the first entity stored in the compiled map. It does not move or
	     render anything: it applies map-wide settings from spawnArgs (gravity,
	     stamina) and starts the map script (maps/<mapname>.script, function
	     "main") plus every function named by "call*" keys on the worldspawn
	     entity. Removing the world is treated as a fatal error.

	[RU] Обзор файла: idWorldspawn — особая сущность, которая представляет всю
	     карту целиком («мир»). На каждой карте есть ровно один worldspawn;
	     это первая сущность в скомпилированной карте. Он ничего не двигает и
	     не рисует: он применяет общие настройки карты из spawnArgs (гравитацию,
	     выносливость) и запускает скрипт карты (maps/<имя_карты>.script,
	     функция "main"), а также все функции, перечисленные в ключах "call*"
	     у worldspawn. Попытка удалить мир считается фатальной ошибкой.

===============================================================================
*/

/*
===============================================================================

	[EN] idWorldspawn: the map-wide entity. It inherits idEntity so the engine
	     can create it from the map's worldspawn dictionary like any other
	     entity, but it adds no new data members. Its Spawn() method is the only
	     place that reads global map settings.

	[RU] idWorldspawn: сущность «мир». Наследует idEntity, чтобы движок мог
	     создать её из словаря worldspawn карты как любую другую сущность, но
	     новых полей не добавляет. Только её метод Spawn() читает глобальные
	     настройки карты.

===============================================================================
*/
class idWorldspawn : public idEntity {
public:
	// [EN] Registers the class in the Doom 3 class system (spawn/reflection/scripting). / [RU] Регистрирует класс в системе классов Doom 3 (спавн/рефлексия/скрипты).
	CLASS_PROTOTYPE( idWorldspawn );

	/*
	====================
	[EN] Destructor: if this entity is the current game world, clears the
	     gameLocal.world pointer so it never dangles.
	[RU] Деструктор: если эта сущность — текущий мир игры, обнуляет указатель
	     gameLocal.world, чтобы он не остался «висячим».
	====================
	*/
					~idWorldspawn();

	/*
	====================
	[EN] Spawn: called once when the map loads. Saves itself as gameLocal.world,
	     reads "gravity" and "no_stamina" from spawnArgs, compiles the map
	     script when present and starts "main" plus all "call*" functions.
	[RU] Spawn: вызывается один раз при загрузке карты. Сохраняет себя в
	     gameLocal.world, читает "gravity" и "no_stamina" из spawnArgs,
	     компилирует скрипт карты (если он есть) и запускает "main" и все
	     функции из ключей "call*".
	     @return [EN] nothing / [RU] ничего не возвращает
	====================
	*/
	void			Spawn( void );

	/*
	====================
	[EN] Save: empty in the original release — worldspawn stores no state of its
	     own that is not already part of the map/spawnArgs. The parameter type
	     in the original declaration is idRestoreGame * (kept unchanged).
	[RU] Save: пустая в оригинальном релизе — у worldspawn нет собственного
	     состояния, которого не было бы в карте/spawnArgs. Тип параметра в
	     оригинальном объявлении — idRestoreGame * (оставлен без изменений).
	     @param savefile [EN] save-game object (unused) / [RU] объект сохранения (не используется)
	====================
	*/
	void			Save( idRestoreGame *savefile );

	/*
	====================
	[EN] Restore: called when a save game is loaded. Re-applies the map-wide
	     settings (gravity, stamina) that were read in Spawn(), because global
	     cvars are not stored inside the entity itself.
	[RU] Restore: вызывается при загрузке сохранения. Заново применяет общие
	     настройки карты (гравитацию, выносливость), прочитанные в Spawn(), так
	     как глобальные cvar не хранятся внутри самой сущности.
	     @param savefile [EN] save game being read / [RU] читаемое сохранение
	====================
	*/
	void			Restore( idRestoreGame *savefile );

private:
	/*
	====================
	[EN] Event_Remove: handler for the script/console "remove" event. Removing
	     the world is never allowed, so it raises a game error.
	[RU] Event_Remove: обработчик события "remove" из скрипта/консоли. Удалять
	     мир нельзя, поэтому обработчик вызывает игровую ошибку.
	====================
	*/
	void			Event_Remove( void );
};

#endif /* !__GAME_WORLDSPAWN_H__ */
