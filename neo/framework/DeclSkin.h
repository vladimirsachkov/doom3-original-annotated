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

#ifndef __DECLSKIN_H__
#define __DECLSKIN_H__

/*
===============================================================================

	idDeclSkin

===============================================================================
*/

/*
====================
[EN] skinMapping_t: one replacement rule: replace material `from` with material `to`.
     from == NULL is the wildcard "*" (matches any drawn material).
[RU] skinMapping_t: одно правило замены: заменить материал `from` на материал `to`.
     from == NULL — шаблон "*" (совпадает с любым рисуемым материалом).
====================
*/
typedef struct {
	// [EN] from: source material, or NULL for the wildcard "*".
	// [RU] from: исходный материал или NULL для шаблона "*".
	const idMaterial *		from;			// 0 == any unmatched shader
	// [EN] to: replacement material returned when this rule matches.
	// [RU] to: материал-замена, возвращаемый при совпадении правила.
	const idMaterial *		to;
} skinMapping_t;

/*
====================
[EN] idDeclSkin: a "skin" declaration - a list of material replacements that can be
     applied to the surfaces of a model (for example a red or blue player skin in
     multiplayer, or a damaged variant of a monster). Declared in text files with the
     keyword "skin" (console commands listSkins / printSkin exist in DeclManager).
     Example syntax:
         skin mySkin {
             model "models/characters/player"   // optional: model association for the
                                                // material editor preview only
             textures/old_armor textures/new_armor   // from -> to
             * _default                              // wildcard: any unmatched material
         }
     Rules: the first matching mapping wins; "*" matches any drawn material;
     surfaces whose original material is not drawn (nodraw/collision) are never remapped.
[RU] idDeclSkin: декларация "skin" — список замен материалов, применяемых к
     поверхностям модели (например, красный или синий скин игрока в мультиплеере или
     повреждённый вариант монстра). Объявляется в текстовых файлах ключевым словом
     "skin" (в DeclManager есть команды listSkins / printSkin).
     Пример синтаксиса:
         skin mySkin {
             model "models/characters/player"   // необязательно: связь с моделью только
                                                // для превью в редакторе материалов
             textures/old_armor textures/new_armor   // откуда -> куда
             * _default                              // шаблон: любой несовпавший материал
         }
     Правила: побеждает первое подходящее соответствие; "*" совпадает с любым рисуемым
     материалом; поверхности, чей исходный материал не рисуется (nodraw/коллизия),
     не заменяются никогда.
====================
*/
class idDeclSkin : public idDecl {
public:
/*
====================
[EN] Size: memory used by the skin object. The original returns only sizeof(idDeclSkin) and does not count the lists.
[RU] Size: память, занятая объектом скина. Оригинал возвращает только sizeof(idDeclSkin) и не учитывает списки.
@return [EN] Size in bytes. [RU] Размер в байтах.
====================
*/
	virtual size_t			Size( void ) const;
/*
====================
[EN] SetDefaultText: if a material with the same name as the skin exists, generates an implicit skin text mapping _default to that material and stores it via SetText(); returns true. Otherwise returns false. This lets a material name be used where a skin name is expected.
[RU] SetDefaultText: если существует материал с тем же именем, что и скин, генерирует неявный текст скина, отображающий _default на этот материал, и сохраняет его через SetText(); возвращает true. Иначе возвращает false. Так имя материала можно использовать там, где ожидается имя скина.
@return [EN] True if default text was generated. [RU] true, если текст по умолчанию сгенерирован.
====================
*/
	virtual bool			SetDefaultText( void );
/*
====================
[EN] DefaultDefinition: minimal valid skin text - a wildcard "*" mapped to "_default".
[RU] DefaultDefinition: минимальный корректный текст скина — шаблон "*", отображённый на "_default".
@return [EN] Pointer to the constant default text. [RU] Указатель на константный текст по умолчанию.
====================
*/
	virtual const char *	DefaultDefinition( void ) const;
/*
====================
[EN] Parse: parses pairs of tokens inside the body braces: "model <name>" adds an editor-only model association; "* <material>" adds a wildcard mapping; "<from> <to>" adds a material replacement. Any missing second token warns and calls MakeDefault(). Original quirk: the function always returns false at the end, even after a successful parse; the manager ignores Parse()'s return value (the decl state is set before the call), so skins still work.
[RU] Parse: разбирает пары токенов внутри фигурных скобок тела: "model <имя>" добавляет связь с моделью только для редактора; "* <материал>" добавляет шаблонное правило; "<откуда> <куда>" добавляет замену материала. Отсутствие второго токена вызывает предупреждение и MakeDefault(). Особенность оригинала: функция всегда возвращает false в конце, даже после успешного разбора; менеджер игнорирует результат Parse() (состояние декларации ставится до вызова), поэтому скины работают.
@param text [EN] Declaration body text. [RU] Текст тела декларации.
@param textLength [EN] Length of text in characters. [RU] Длина текста в символах.
@return [EN] Always false in the original source (quirk; see description). [RU] Всегда false в оригинальном исходнике (особенность; см. описание).
====================
*/
	virtual bool			Parse( const char *text, const int textLength );
/*
====================
[EN] FreeData: clears the material mappings list. Original quirk: associatedModels is not cleared here; it is cleared at the start of Parse().
[RU] FreeData: очищает список замен материалов. Особенность оригинала: список associatedModels здесь не очищается; он очищается в начале Parse().
====================
*/
	virtual void			FreeData( void );

/*
====================
[EN] RemapShaderBySkin: returns the material to draw instead of `shader` according to this skin. NULL stays NULL; a non-drawn material (nodraw/collision) is returned unchanged. Otherwise the mappings are checked in order; the first rule whose `from` is NULL (wildcard) or equals `shader` wins and its `to` material is returned. If nothing matches, `shader` itself is returned.
[RU] RemapShaderBySkin: возвращает материал, который нужно рисовать вместо `shader`, согласно скину. NULL остаётся NULL; нерисуемый материал (nodraw/коллизия) возвращается без изменений. Иначе правила проверяются по порядку; побеждает первое правило, у которого `from` равен NULL (шаблон) или совпадает с `shader`, и возвращается его материал `to`. Если ничего не совпало, возвращается сам `shader`.
@param shader [EN] Original surface material. [RU] Исходный материал поверхности.
@return [EN] Material to draw (replacement or the original). [RU] Материал для отрисовки (замена или исходный).
====================
*/
	const idMaterial *		RemapShaderBySkin( const idMaterial *shader ) const;

	// [EN] The next two methods expose the "model <name>" lines; they are only used by the editor preview.
	// [RU] Два следующих метода отдают строки "model <имя>"; они нужны только для превью в редакторе.
							// model associations are just for the preview dialog in the editor
/*
====================
[EN] GetNumModelAssociations: number of "model" associations listed in the skin (used only by the editor preview dialog).
[RU] GetNumModelAssociations: число связей "model", перечисленных в скине (используется только для превью в редакторе).
@return [EN] Number of associated models. [RU] Число связанных моделей.
====================
*/
	const int				GetNumModelAssociations() const;
/*
====================
[EN] GetAssociatedModel: returns the model path of association `index`, or "" when the index is out of range.
[RU] GetAssociatedModel: возвращает путь модели для связи `index` или "", если индекс вне диапазона.
@param index [EN] Association index 0..GetNumModelAssociations()-1. [RU] Индекс связи 0..GetNumModelAssociations()-1.
@return [EN] Model path or "". [RU] Путь модели или "".
====================
*/
	const char *			GetAssociatedModel( int index ) const;

private:
	// [EN] mappings: ordered replacement rules (exact from->to pairs and wildcard rules with from == NULL).
	// [RU] mappings: упорядоченные правила замены (точные пары from->to и шаблонные правила с from == NULL).
	idList<skinMapping_t>	mappings;
	// [EN] associatedModels: model names listed with "model" keywords, for the editor preview.
	// [RU] associatedModels: имена моделей из ключевых слов "model" для превью в редакторе.
	idStrList				associatedModels;
};

#endif /* !__DECLSKIN_H__ */
