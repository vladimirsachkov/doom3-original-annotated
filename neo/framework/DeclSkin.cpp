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

	[EN] File overview: implementation of the "skin" declaration (idDeclSkin).
	     A skin is an ordered list of material replacements applied to a model's
	     surfaces at render time (for example, swapping the armour material for a
	     team-coloured one). See DeclSkin.h for the text syntax and rules.
	[RU] Обзор файла: реализация декларации "skin" (idDeclSkin).
	     Скин — упорядоченный список замен материалов, применяемых к поверхностям
	     модели при отрисовке (например, замена материала брони на цвет команды).
	     Синтаксис и правила — в DeclSkin.h.

	[EN] How it fits together: the renderer calls RemapShaderBySkin() for every
	     surface material when a model uses this skin; Parse() turns the skin text
	     into skinMapping_t entries pointing directly to idMaterial objects.
	[RU] Как это связано: рендер вызывает RemapShaderBySkin() для каждого материала
	     поверхности, когда модель использует этот скин; Parse() превращает текст
	     скина в записи skinMapping_t, указывающие прямо на объекты idMaterial.

===============================================================================
*/

/*
=================
idDeclSkin::Size
=================
*/
/*
====================
[EN] idDeclSkin::Size: reports the skin's memory size. The original returns only
     sizeof(idDeclSkin); the dynamic arrays (mappings, associatedModels) are not counted.
[RU] idDeclSkin::Size: сообщает размер памяти скина. Оригинал возвращает только
     sizeof(idDeclSkin); динамические массивы (mappings, associatedModels) не учитываются.
@return [EN] Size in bytes. [RU] Размер в байтах.
====================
*/
size_t idDeclSkin::Size( void ) const {
	return sizeof( idDeclSkin );
}

/*
================
idDeclSkin::FreeData
================
*/
/*
====================
[EN] idDeclSkin::FreeData: clears the material mapping list. Note: associatedModels
     is cleared separately at the start of Parse() (original behavior).
[RU] idDeclSkin::FreeData: очищает список замен материалов. Примечание: associatedModels
     очищается отдельно в начале Parse() (поведение оригинала).
====================
*/
void idDeclSkin::FreeData( void ) {
	mappings.Clear();
}

/*
================
idDeclSkin::Parse
================
*/
/*
====================
[EN] idDeclSkin::Parse: parses the skin body. It creates a lexer, skips to the opening
     '{', clears associatedModels and then reads pairs of tokens until '}':
       - first token "model": second token is a model name, appended to
         associatedModels (editor preview only);
       - first token "*": adds a wildcard mapping (from = NULL) to the material
         named by the second token;
       - anything else: looks up both tokens as materials with
         declManager->FindMaterial() and appends the from -> to mapping.
     If the second token is missing: warning "Unexpected end of file", MakeDefault()
     and return false.
     Original quirk: after a successful parse the function still returns false; the
     decl manager ignores Parse()'s return value and marks the decl parsed beforehand,
     so skins work despite this.
     Note: mappings is not cleared here - the manager calls FreeData() before Parse().
[RU] idDeclSkin::Parse: разбирает тело скина. Создаёт лексер, пропускает до '{',
     очищает associatedModels и читает пары токенов до '}':
       - первый токен "model": второй — имя модели, добавляется в associatedModels
         (только для превью в редакторе);
       - первый токен "*": добавляет шаблонное правило (from = NULL) на материал из
         второго токена;
       - иначе: оба токена ищутся как материалы через declManager->FindMaterial() и
         добавляется правило from -> to.
     Если второго токена нет: предупреждение "Unexpected end of file", MakeDefault()
     и возврат false.
     Особенность оригинала: после успешного разбора функция всё равно возвращает false;
     менеджер деклараций игнорирует результат Parse() и помечает декларацию разобранной
     заранее, поэтому скины работают.
     Примечание: mappings здесь не очищается — менеджер вызывает FreeData() перед Parse().
@param text [EN] Declaration body text. [RU] Текст тела декларации.
@param textLength [EN] Length of the text in characters. [RU] Длина текста в символах.
@return [EN] Always false in the original source (see quirk above). [RU] Всегда false в оригинале (см. особенность выше).
====================
*/
bool idDeclSkin::Parse( const char *text, const int textLength ) {
	idLexer src;
	idToken	token, token2;

	// [EN] The lexer gets the source file and line from the decl so warnings show the right location.
	// [RU] Лексер получает файл и строку из декларации, чтобы предупреждения указывали верное место.
	src.LoadMemory( text, textLength, GetFileName(), GetLineNum() );
	src.SetFlags( DECL_LEXER_FLAGS );
	src.SkipUntilString( "{" );

	associatedModels.Clear();

	while (1) {
		if ( !src.ReadToken( &token ) ) {
			break;
		}

		if ( !token.Icmp( "}" ) ) {
			break;
		}
		if ( !src.ReadToken( &token2 ) ) {
			src.Warning( "Unexpected end of file" );
			MakeDefault();
			return false;
		}

	// [EN] "model <name>": only an editor hint, not a material mapping.
	// [RU] "model <имя>": только подсказка для редактора, а не замена материала.
		if ( !token.Icmp( "model" ) ) {
			associatedModels.Append( token2 );
			continue;
		}

		skinMapping_t	map;

	// [EN] "*" means "any drawn material": NULL from is the wildcard checked in RemapShaderBySkin().
	// [RU] "*" означает «любой рисуемый материал»: from == NULL — шаблон, проверяемый в RemapShaderBySkin().
		if ( !token.Icmp( "*" ) ) {
			// wildcard
			map.from = NULL;
		} else {
			map.from = declManager->FindMaterial( token );
		}

		map.to = declManager->FindMaterial( token2 );

		mappings.Append( map );
	}

	return false;
}

/*
================
idDeclSkin::SetDefaultText
================
*/
/*
====================
[EN] idDeclSkin::SetDefaultText: called when no skin text was found for this name.
     If a material with the same name exists (FindType(DECL_MATERIAL, name, false)),
     it generates an implicit skin text that maps "_default" to that material,
     stores it with SetText() and returns true. Otherwise returns false.
     This allows a material name to be used wherever a skin name is expected.
[RU] idDeclSkin::SetDefaultText: вызывается, когда текст скина с таким именем не найден.
     Если существует материал с тем же именем (FindType(DECL_MATERIAL, name, false)),
     генерируется неявный текст скина, отображающий "_default" на этот материал,
     сохраняется через SetText() и возвращается true. Иначе возвращается false.
     Это позволяет использовать имя материала там, где ожидается имя скина.
@return [EN] True if the default text was generated and set. [RU] true, если текст по умолчанию сгенерирован и задан.
====================
*/
bool idDeclSkin::SetDefaultText( void ) {
	// [EN] The material lookup uses makeDefault = false: only a real, explicitly declared material counts.
	// [RU] Поиск материала идёт с makeDefault = false: учитывается только реально объявленный материал.
	// if there exists a material with the same name
	if ( declManager->FindType( DECL_MATERIAL, GetName(), false ) ) {
		char generated[2048];

		idStr::snPrintf( generated, sizeof( generated ),
						"skin %s // IMPLICITLY GENERATED\n"
						"{\n"
						"_default %s\n"
						"}\n", GetName(), GetName() );
		SetText( generated );
		return true;
	} else {
		return false;
	}
}

/*
================
idDeclSkin::DefaultDefinition
================
*/
/*
====================
[EN] idDeclSkin::DefaultDefinition: default text of a skin that failed to load or was
     not found - one wildcard rule "*" -> "_default". The tabs and quotes are part
     of the original text and are parsed by the lexer like any other skin.
[RU] idDeclSkin::DefaultDefinition: текст скина по умолчанию для ненайденного или не
     разобранного скина — одно шаблонное правило "*" -> "_default". Табуляции и
     кавычки — часть оригинального текста, лексер разбирает его как обычный скин.
@return [EN] Pointer to the constant default text. [RU] Указатель на константный текст по умолчанию.
====================
*/
const char *idDeclSkin::DefaultDefinition( void ) const {
	return
		"{\n"
	"\t"	"\"*\"\t\"_default\"\n"
		"}";
}

/*
================
idDeclSkin::GetNumModelAssociations
================
*/
/*
====================
[EN] idDeclSkin::GetNumModelAssociations: returns how many "model" associations the
     skin lists (for the editor preview dialog).
[RU] idDeclSkin::GetNumModelAssociations: возвращает, сколько связей "model" перечислено
     в скине (для окна превью в редакторе).
@return [EN] Number of associated models. [RU] Число связанных моделей.
====================
*/
const int idDeclSkin::GetNumModelAssociations(void ) const {
	return associatedModels.Num(); 
}

/*
================
idDeclSkin::GetAssociatedModel
================
*/
/*
====================
[EN] idDeclSkin::GetAssociatedModel: returns the model path of association `index`,
     or an empty string when the index is outside 0..GetNumModelAssociations()-1.
[RU] idDeclSkin::GetAssociatedModel: возвращает путь модели для связи `index` или
     пустую строку, если индекс вне 0..GetNumModelAssociations()-1.
@param index [EN] Association index. [RU] Индекс связи.
@return [EN] Model path or "". [RU] Путь модели или "".
====================
*/
const char *idDeclSkin::GetAssociatedModel( int index ) const {
	if ( index >= 0 && index < associatedModels.Num() ) {
		return associatedModels[ index ];
	}
	return "";
}

/*
===============
RemapShaderBySkin
===============
*/
/*
====================
[EN] idDeclSkin::RemapShaderBySkin: returns the material that should be drawn on a
     surface instead of `shader`.
       1. NULL in -> NULL out;
       2. a material that is not drawn (nodraw, collision hulls, etc. - IsDrawn() is
          false) is returned unchanged, so invisible helper surfaces stay invisible;
       3. mapping rules are checked in list order: the first rule with from == NULL
          (wildcard "*") or from == shader wins and its `to` material is returned;
       4. if no rule matched, the original `shader` is returned.
[RU] idDeclSkin::RemapShaderBySkin: возвращает материал, который нужно нарисовать на
     поверхности вместо `shader`.
       1. NULL на входе -> NULL на выходе;
       2. нерисуемый материал (nodraw, коллизионные оболочки и т. п. — IsDrawn() ложно)
          возвращается без изменений, чтобы невидимые служебные поверхности остались невидимыми;
       3. правила замены проверяются по порядку списка: побеждает первое правило с
          from == NULL (шаблон "*") или from == shader, возвращается его материал `to`;
       4. если ни одно правило не совпало, возвращается исходный `shader`.
@param shader [EN] Original material of the surface (may be NULL). [RU] Исходный материал поверхности (может быть NULL).
@return [EN] Material to use for drawing. [RU] Материал для использования при отрисовке.
====================
*/
const idMaterial *idDeclSkin::RemapShaderBySkin( const idMaterial *shader ) const {
	int		i;

	if ( !shader ) {
		return NULL;
	}

	// [EN] Non-drawn materials (nodraw / clip hulls) must stay invisible: never remap them.
	// [RU] Нерисуемые материалы (nodraw / оболочки коллизии) должны оставаться невидимыми: не заменяем их.
	// never remap surfaces that were originally nodraw, like collision hulls
	if ( !shader->IsDrawn() ) {
		return shader;
	}

	for ( i = 0; i < mappings.Num() ; i++ ) {
		const skinMapping_t	*map = &mappings[i];

		// [EN] First matching rule wins: either the wildcard (from == NULL) or the exact same material pointer.
		// [RU] Побеждает первое подходящее правило: либо шаблон (from == NULL), либо тот же самый материал (совпадение указателей).
		// NULL = wildcard match
		if ( !map->from || map->from == shader ) {
			return map->to;
		}
	}

	// didn't find a match or wildcard, so stay the same
	return shader;
}
