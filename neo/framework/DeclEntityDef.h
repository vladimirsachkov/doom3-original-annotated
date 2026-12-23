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

#ifndef __DECLENTITYDEF_H__
#define __DECLENTITYDEF_H__

/*
===============================================================================

	idDeclEntityDef

===============================================================================
*/
/*
===============================================================================

	[EN] File overview: idDeclEntityDef represents one "entityDef" declaration
	     loaded from .def files in the "def" folder of game data (base/def/*.def
	     or <mod>/def/*.def). An entityDef is a named list of key/value
	     spawnargs ("classname", "spawnclass", "model", "health", ...) that
	     describes a type of map entity. A map entity's "classname" is looked
	     up as an entityDef, the def dictionary supplies defaults, and then
	     either a C++ class ("spawnclass") or a script function ("spawnfunc")
	     is created. See idDeclEntityDef::Parse() in DeclEntityDef.cpp and
	     idGameLocal::SpawnEntityDef() in neo/game/Game_local.cpp.

	[RU] Обзор файла: idDeclEntityDef представляет одну декларацию
	     "entityDef", загруженную из .def-файлов в папке "def" игровых данных
	     (base/def/*.def или <мод>/def/*.def). entityDef — это именованный набор
	     пар «ключ/значение» (spawnargs: "classname", "spawnclass", "model",
	     "health", ...), описывающий тип сущности карты. По "classname" сущности
	     карты ищется entityDef, его словарь даёт значения по умолчанию, а затем
	     создаётся либо C++-класс ("spawnclass"), либо скриптовая функция
	     ("spawnfunc"). См. idDeclEntityDef::Parse() в DeclEntityDef.cpp и
	     idGameLocal::SpawnEntityDef() в neo/game/Game_local.cpp.

===============================================================================
*/

/*
===============================================================================

	[EN] idDeclEntityDef: a declaration whose payload is just one idDict.
	     The dict holds every spawnarg of the entity type, including the
	     automatically added "classname" and the keys copied from inherited
	     entityDefs ("inherit" "other_def").

	[RU] idDeclEntityDef: декларация, полезная нагрузка которой — один idDict.
	     Словарь хранит все spawnargs типа сущности, включая автоматически
	     добавленный "classname" и ключи, скопированные из унаследованных
	     entityDef ("inherit" "другой_def").

===============================================================================
*/

class idDeclEntityDef : public idDecl {
public:
	// [EN] All spawnargs of this entityDef: the file's key/value pairs after inheritance + "classname" = <decl name>. / [RU] Все spawnargs этого entityDef: пары из файла после наследования + "classname" = <имя декларации>.
	idDict					dict;

	/*
	====================
	[EN] Size: memory used by this declaration (object itself plus its dict).
	[RU] Size: память, занятая декларацией (сам объект плюс его словарь).
	@return [EN] approximate number of bytes / [RU] примерное число байт
	====================
	*/
	virtual size_t			Size( void ) const;
	/*
	====================
	[EN] DefaultDefinition: text used if the entityDef is missing or fails to
	     parse — a tiny dict with "DEFAULTED" "1".
	[RU] DefaultDefinition: текст, используемый если entityDef отсутствует или
	     не разобрался — крошечный словарь с "DEFAULTED" "1".
	@return [EN] fallback definition text / [RU] текст запасного определения
	====================
	*/
	virtual const char *	DefaultDefinition() const;
	/*
	====================
	[EN] Parse: reads "key" "value" pairs inside { ... }, sets "classname",
	     resolves "inherit*" entityDefs (copying missing keys) and precaches
	     referenced media.
	[RU] Parse: читает пары "ключ" "значение" внутри { ... }, задаёт
	     "classname", обрабатывает "inherit*" (копирует недостающие ключи из
	     других entityDef) и кэширует упомянутые ресурсы.
	@param text [EN] declaration text (between outer braces is enough) / [RU] текст декларации (достаточно содержимого внешних скобок)
	@param textLength [EN] length of text in bytes / [RU] длина текста в байтах
	@return [EN] true on success, false after MakeDefault() on error / [RU] true при успехе, false после MakeDefault() при ошибке
	====================
	*/
	virtual bool			Parse( const char *text, const int textLength );
	/*
	====================
	[EN] FreeData: drops the dictionary contents (called before re-parsing or
	     when the declaration is invalidated / made default).
	[RU] FreeData: очищает содержимое словаря (вызывается перед повторным
	     разбором или при инвалидации / сбросе в значение по умолчанию).
	====================
	*/
	virtual void			FreeData( void );
	/*
	====================
	[EN] Print: prints all key/value pairs (including inherited ones) to the
	     console (used by the "printEntityDef" command).
	[RU] Print: печатает все пары ключ/значение (включая унаследованные) в
	     консоль (используется командой "printEntityDef").
	====================
	*/
	virtual void			Print( void );
};

#endif /* !__DECLENTITYDEF_H__ */
