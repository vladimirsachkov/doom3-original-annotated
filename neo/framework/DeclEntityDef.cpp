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


/*
===============================================================================

	[EN] File overview: implementation of entityDef parsing. The most useful
	     part for modders is idDeclEntityDef::Parse(): it reads "key" "value"
	     pairs, forces "classname" to the declaration's name, and processes
	     "inherit*" keys so a def can reuse another entityDef's spawnargs.
	     It runs when the declaration is first needed (or reloaded), not when
	     the file is merely scanned.

	[RU] Обзор файла: реализация разбора entityDef. Самая полезная для
	     моддеров часть — idDeclEntityDef::Parse(): читает пары
	     "ключ" "значение", принудительно задаёт "classname" равным имени
	     декларации и обрабатывает ключи "inherit*", чтобы def мог
	     переиспользовать spawnargs другого entityDef. Выполняется при первом
	     обращении к декларации (или при перезагрузке), а не при простом
	     сканировании файла.

===============================================================================
*/

/*
=================
idDeclEntityDef::Size
=================
*/
/*
=================
[EN] Size: reports how much memory this entityDef occupies: the object itself
     plus the memory allocated by its spawnarg dictionary.
[RU] Size: сообщает, сколько памяти занимает entityDef: сам объект плюс память,
     выделенная его словарём spawnargs.
@return [EN] size in bytes / [RU] размер в байтах
=================
*/
size_t idDeclEntityDef::Size( void ) const {
	return sizeof( idDeclEntityDef ) + dict.Allocated();
}

/*
================
idDeclEntityDef::FreeData
================
*/
/*
================
[EN] FreeData: removes every key/value pair from dict. Called by the decl
     manager before a new Parse() and when the declaration is invalidated.
[RU] FreeData: удаляет все пары ключ/значение из dict. Вызывается менеджером
     деклараций перед новым Parse() и при инвалидации декларации.
================
*/
void idDeclEntityDef::FreeData( void ) {
	dict.Clear();
}

/*
================
idDeclEntityDef::Parse
================
*/
/*
================
[EN] Parse: turns the text of an entityDef into a spawnarg dictionary.
     Input format: "key" "value" pairs separated by whitespace inside braces,
     e.g. { "spawnclass" "idMoveable" "model" "models/...". "health" "10" }.
     Steps:
       1) skip up to the opening "{" (the decl manager already consumed the
          type, name and opening brace header); note the lexer here ignores
          anything before the next "{" — this is how the outer "entityDef name {" header is skipped;
       2) read pairs: first token must be a quoted string (the key), the next
          token is the value; stop at "}";
       3) a duplicate key prints a warning and is overwritten by the new value;
       4) "classname" is always set to the declaration name (GetName());
       5) every key starting with "inherit" names another entityDef; those defs
          are collected and their keys are copied in as defaults (SetDefaults),
          so values written here win over inherited ones, and the "inherit*"
          keys are removed from the final dict. Inheritance is resolved by the
          decl manager, which guarantees each def is parsed only once, so
          cyclic "inherit" chains cannot loop forever;
       6) CacheDictionaryMedia() precaches models/sounds/materials referenced by
          the def, unless the radiant/AAS editor is active.
     Any malformed text calls MakeDefault() and returns false.
[RU] Parse: превращает текст entityDef в словарь spawnargs.
     Формат входа: пары "ключ" "значение" через пробелы внутри фигурных скобок,
     например { "spawnclass" "idMoveable" "model" "models/..." "health" "10" }.
     Шаги:
       1) пропустить всё до открывающей "{" (менеджер деклараций уже прочитал
          тип, имя и заголовок; лексер здесь просто игнорирует всё до
          следующей "{");
       2) читать пары: первый токен — строка в кавычках (ключ), следующий —
          значение; остановиться на "}";
       3) при повторе ключа печатается предупреждение, значение перезаписывается;
       4) "classname" всегда задаётся равным имени декларации (GetName());
       5) каждый ключ, начинающийся с "inherit", содержит имя другого
          entityDef; такие def собираются, а их ключи копируются как значения
          по умолчанию (SetDefaults) — свои значения главнее унаследованных, а
          сами ключи "inherit*" из итогового словаря удаляются. Наследование
          разрешает менеджер деклараций, гарантируя однократный разбор каждого
          def, поэтому циклическая цепочка "inherit" не зациклится;
       6) CacheDictionaryMedia() заранее кэширует модели/звуки/материалы из def,
          если не активен редактор radiant/AAS.
     При ошибке формата вызывается MakeDefault() и возвращается false.
@param text [EN] declaration text, usually starting with "{" / [RU] текст декларации, обычно начинающийся с "{"
@param textLength [EN] number of characters in text / [RU] число символов в text
@return [EN] true if the def parsed, false if it was replaced by the default / [RU] true если def разобран, false если заменён запасным
================
*/
bool idDeclEntityDef::Parse( const char *text, const int textLength ) {
	idLexer src;		// [EN] tokenizer over the declaration text / [RU] лексер (разборщик токенов) по тексту декларации
	idToken	token, token2;	// [EN] token = key, token2 = value / [RU] token = ключ, token2 = значение

	src.LoadMemory( text, textLength, GetFileName(), GetLineNum() );
	src.SetFlags( DECL_LEXER_FLAGS );
	src.SkipUntilString( "{" );	// [EN] skip the "entityDef <name> {" header part / [RU] пропускаем заголовок "entityDef <имя> {"

	while (1) {
		if ( !src.ReadToken( &token ) ) {
			break;	// [EN] end of text without closing brace / [RU] конец текста без закрывающей скобки
		}

		if ( !token.Icmp( "}" ) ) {
			break;	// [EN] end of the def body / [RU] конец тела def
		}
		if ( token.type != TT_STRING ) {
			src.Warning( "Expected quoted string, but found '%s'", token.c_str() );
			MakeDefault();
			return false;
		}

		if ( !src.ReadToken( &token2 ) ) {
			src.Warning( "Unexpected end of file" );
			MakeDefault();
			return false;
		}

		if ( dict.FindKey( token ) ) {
			src.Warning( "'%s' already defined", token.c_str() );	// [EN] duplicate key: warn, then override below / [RU] повтор ключа: предупреждаем, ниже значение перезапишется
		}
		dict.Set( token, token2 );	// [EN] store "key" -> "value" / [RU] сохраняем "ключ" -> "значение"
	}

	// we always automatically set a "classname" key to our name
	// [RU] Всегда автоматически задаём ключу "classname" имя этой декларации.
	dict.Set( "classname", GetName() );

	// "inherit" keys will cause all values from another entityDef to be copied into this one
	// if they don't conflict.  We can't have circular recursions, because each entityDef will
	// never be parsed mroe than once
	// [RU] Ключи "inherit" ("inherit", "inherit1", ...) копируют в этот def значения
	// [RU] другого entityDef, если они не конфликтуют с уже заданными. Рекурсии быть
	// [RU] не может: каждая декларация разбирается не более одного раза.

	// find all of the dicts first, because copying inherited values will modify the dict
	// [RU] Сначала собираем все родительские def в отдельный список: копирование
	// [RU] изменит наш dict, поэтому искать "inherit*" нужно заранее.
	idList<const idDeclEntityDef *> defList;	// [EN] parent entityDefs named by "inherit*" keys / [RU] родительские entityDef из ключей "inherit*"

	while ( 1 ) {
		const idKeyValue *kv;
		kv = dict.MatchPrefix( "inherit", NULL );	// [EN] first remaining "inherit*" key / [RU] первый оставшийся ключ "inherit*"
		if ( !kv ) {
			break;
		}

		const idDeclEntityDef *copy = static_cast<const idDeclEntityDef *>( declManager->FindType( DECL_ENTITYDEF, kv->GetValue(), false ) );
		if ( !copy ) {
			src.Warning( "Unknown entityDef '%s' inherited by '%s'", kv->GetValue().c_str(), GetName() );
		} else {
			defList.Append( copy );	// [EN] remember parent; its values will be copied later / [RU] запоминаем родителя; его значения скопируем позже
		}

		// delete this key/value pair
		// [RU] Удаляем сам ключ "inherit*": в итоговом словаре сущности его быть не должно.
		dict.Delete( kv->GetKey() );
	}

	// now copy over the inherited key / value pairs
	// [RU] Теперь копируем унаследованные пары ключ/значение как значения по умолчанию.
	for ( int i = 0 ; i < defList.Num() ; i++ ) {
		dict.SetDefaults( &defList[ i ]->dict );	// [EN] only adds keys that are not already in dict / [RU] добавляет только те ключи, которых ещё нет в dict
	}

	// precache all referenced media
	// do this as long as we arent in modview
	// [RU] Заранее кэшируем все упомянутые ресурсы (модели, звуки, материалы),
	// [RU] если мы не внутри редактора Radiant/AAS.
	if ( !( com_editors & (EDITOR_RADIANT|EDITOR_AAS) ) ) {
		game->CacheDictionaryMedia( &dict );
	}

	return true;
}

/*
================
idDeclEntityDef::DefaultDefinition
================
*/
/*
================
[EN] DefaultDefinition: minimal parseable body used by MakeDefault() when a
     def is absent or broken. "DEFAULTED" "1" lets the game detect that the
     entity only exists as a fallback.
[RU] DefaultDefinition: минимальное корректное тело, используемое MakeDefault(),
     когда def отсутствует или сломан. "DEFAULTED" "1" позволяет игре понять,
     что сущность существует только как запасной вариант.
@return [EN] fallback definition text / [RU] текст запасного определения
================
*/
const char *idDeclEntityDef::DefaultDefinition( void ) const {
	return
		"{\n"
	"\t"	"\"DEFAULTED\"\t\"1\"\n"
		"}";
}

/*
================
idDeclEntityDef::Print

Dumps all key/value pairs, including inherited ones
================
*/
/*
================
[EN] Print: prints the whole spawnarg dictionary to the console. Used by the
     "printEntityDef <name>" console command; inherited keys are already inside
     dict by the time this is called.
[RU] Print: печатает весь словарь spawnargs в консоль. Используется консольной
     командой "printEntityDef <имя>"; унаследованные ключи уже лежат в dict.
================
*/
void idDeclEntityDef::Print( void ) {
	dict.Print();
}
