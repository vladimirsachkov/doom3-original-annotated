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

#ifndef __DECLMANAGER_H__
#define __DECLMANAGER_H__

/*
===============================================================================

	[EN] File overview: declarations ("decls") are text-described resources of
	     the game: materials (.mtr), skins, sound shaders (.sndshd), entityDefs
	     (.def), model defs, FX, particles, AF, PDA, videos, tables... Each decl
	     has a type and a unique name (per type) and lives in text files inside
	     the game folders or .pk4 archives. idDeclManager finds all such files,
	     parses declarations on demand and caches them.
	[RU] Обзор файла: декларации (decl) — описанные текстом ресурсы игры: материалы
	     (.mtr), скины, звуковые шейдеры (.sndshd), entityDef'ы (.def), описания
	     моделей, эффекты FX, частицы, AF, PDA, видео, таблицы... У каждой декларации
	     есть тип и уникальное имя (в пределах типа), и она живёт в текстовых файлах
	     в папках игры или .pk4-архивах. idDeclManager находит все такие файлы,
	     разбирает декларации по мере надобности и кэширует их.

	[EN] Why modders should care: most mods are made by adding or overriding decls
	     (for example a new entityDef for a monster or weapon). A file with the
	     same name in a mod folder (loaded later) overrides the base game file.
	[RU] Почему это важно моддерам: большинство модов делают, добавляя или переопределяя
	     декларации (например, новый entityDef монстра или оружия). Файл с тем же именем
	     в папке мода (загружается позже) перекрывает файл основной игры.

	[EN] Key guarantees from the original comment:
	       - a decl object never disappears; Find* always returns the same pointer
	         for the same (type, name);
	       - its index in the per-type list never changes;
	       - BUT pointers to data INSIDE a decl (parsed strings, arrays) must not be
	         kept between frames: reloading or level changes may re-parse the decl
	         and move its internal data. Re-call the Find* function every frame.
	       - implicit decls (auto-created defaults) may get different indexes
	         depending on level load order.
	[RU] Ключевые гарантии из оригинального комментария:
	       - объект декларации никогда не исчезает; Find* всегда возвращает тот же
	         указатель для той же пары (тип, имя);
	       - её индекс в списке своего типа никогда не меняется;
	       - НО указатели на данные ВНУТРИ декларации (строки, массивы) нельзя хранить
	         между кадрами: перезагрузка или смена уровня может переразобрать декларацию
	         и переместить её внутренние данные. Вызывайте Find*-функцию каждый кадр.
	       - неявные декларации (автосозданные значения по умолчанию) могут получить
	         разные индексы в зависимости от порядка загрузки уровней.

===============================================================================
*/

/*
===============================================================================

	Declaration Manager

	All "small text" data types, like materials, sound shaders, fx files,
	entity defs, etc. are managed uniformly, allowing reloading, purging,
	listing, printing, etc. All "large text" data types that never have more
	than one declaration in a given file, like maps, models, AAS files, etc.
	are not handled here.

	A decl will never, ever go away once it is created. The manager is
	garranteed to always return the same decl pointer for a decl type/name
	combination. The index of a decl in the per type list also stays the
	same throughout the lifetime of the engine. Although the pointer to
	a decl always stays the same, one should never maintain pointers to
	data inside decls. The data stored in a decl is not garranteed to stay
	the same for more than one engine frame.

	The decl indexes of explicitely defined decls are garrenteed to be
	consistent based on the parsed decl files. However, the indexes of
	implicit decls may be different based on the order in which levels
	are loaded.

	The decl namespaces are separate for each type. Comments for decls go
	above the text definition to keep them associated with the proper decl.

	During decl parsing, errors should never be issued, only warnings
	followed by a call to MakeDefault().

===============================================================================
*/

/*
====================
[EN] declType_t: kinds of declarations known to the engine. Each type has its own
     namespace: a material and an entityDef may share a name without conflict.
       DECL_TABLE      - lookup tables (DeclTable);
       DECL_MATERIAL   - materials/shaders (.mtr);
       DECL_SKIN       - model skins;
       DECL_SOUND      - sound shaders (.sndshd);
       DECL_ENTITYDEF  - entity definitions (.def);
       DECL_MODELDEF   - model definitions (animations, joints);
       DECL_FX         - visual effects (.fx);
       DECL_PARTICLE   - particle systems;
       DECL_AF         - articulated figures (ragdolls);
       DECL_PDA        - PDA entries;
       DECL_VIDEO      - video/audio/email cutscene decls;
       DECL_AUDIO, DECL_EMAIL - sub-kinds of PDA media;
       DECL_MODELEXPORT- model export declarations;
       DECL_MAPDEF     - map definitions;
       DECL_MAX_TYPES  - upper bound (32); new types can be inserted before it.
[RU] declType_t: виды деклараций, известные движку. У каждого типа своё пространство
     имён: материал и entityDef могут иметь одинаковое имя без конфликта.
       DECL_TABLE      — таблицы значений (DeclTable);
       DECL_MATERIAL   — материалы/шейдеры (.mtr);
       DECL_SKIN       — скины моделей;
       DECL_SOUND      — звуковые шейдеры (.sndshd);
       DECL_ENTITYDEF  — описания сущностей (.def);
       DECL_MODELDEF   — описания моделей (анимации, суставы);
       DECL_FX         — визуальные эффекты (.fx);
       DECL_PARTICLE   — системы частиц;
       DECL_AF         — скелетные фигуры (ragdoll);
       DECL_PDA        — записи PDA;
       DECL_VIDEO      — видео/аудио/письма для катсцен;
       DECL_AUDIO, DECL_EMAIL — подвиды медиа PDA;
       DECL_MODELEXPORT— декларации экспорта моделей;
       DECL_MAPDEF     — декларации карт;
       DECL_MAX_TYPES  — верхняя граница (32); новые типы добавляются перед ней.
====================
*/
typedef enum {
	DECL_TABLE				= 0,
	DECL_MATERIAL,
	DECL_SKIN,
	DECL_SOUND,
	DECL_ENTITYDEF,
	DECL_MODELDEF,
	DECL_FX,
	DECL_PARTICLE,
	DECL_AF,
	DECL_PDA,
	DECL_VIDEO,
	DECL_AUDIO,
	DECL_EMAIL,
	DECL_MODELEXPORT,
	DECL_MAPDEF,

	// new decl types can be added here

	DECL_MAX_TYPES			= 32
} declType_t;

/*
====================
[EN] declState_t: parsing state of a declaration.
       DS_UNPARSED  - text is known, but the body has not been parsed yet (or was
                      purged at level start and must be re-parsed on next use);
       DS_DEFAULTED - parsing failed or the decl was not found: the default
                      definition is used instead (see MakeDefault());
       DS_PARSED    - parsed successfully, data is ready.
[RU] declState_t: состояние разбора декларации.
       DS_UNPARSED  - текст известен, но тело ещё не разобрано (или данные сброшены
                      в начале уровня и требуют повторного разбора при обращении);
       DS_DEFAULTED - разбор не удался или декларация не найдена: используется
                      определение по умолчанию (см. MakeDefault());
       DS_PARSED    - успешно разобрана, данные готовы.
====================
*/
typedef enum {
	DS_UNPARSED,
	DS_DEFAULTED,			// set if a parse failed due to an error, or the lack of any source
	DS_PARSED
} declState_t;

/*
====================
[EN] DECL_LEXER_FLAGS: idLexer options used when reading declaration files.
       LEXFL_NOSTRINGCONCAT          - "a" "b" separated by spaces stay two tokens;
       LEXFL_NOSTRINGESCAPECHARS     - backslash has no special meaning in strings;
       LEXFL_ALLOWPATHNAMES          - names may contain / and \\ (paths, material names);
       LEXFL_ALLOWMULTICHARLITERALS  - literals like 'abc' are allowed;
       LEXFL_ALLOWBACKSLASHSTRINGCONCAT - strings joined by a trailing \\ are concatenated;
       LEXFL_NOFATALERRORS           - a lexer error sets a flag instead of stopping
                                       the whole game, so a mod with a syntax error
                                       only breaks that one decl.
[RU] DECL_LEXER_FLAGS: опции idLexer для чтения файлов деклараций.
       LEXFL_NOSTRINGCONCAT          — "a" "b" через пробел остаются двумя токенами;
       LEXFL_NOSTRINGESCAPECHARS     — обратный слэш не имеет особого смысла в строках;
       LEXFL_ALLOWPATHNAMES          — имена могут содержать / и \\ (пути, имена материалов);
       LEXFL_ALLOWMULTICHARLITERALS  — литералы вида 'abc' разрешены;
       LEXFL_ALLOWBACKSLASHSTRINGCONCAT — строки, соединённые обратным слэшем, склеиваются;
       LEXFL_NOFATALERRORS           — ошибка лексера ставит флаг, а не останавливает игру,
                                       так что мод с синтаксической ошибкой ломает только
                                       одну эту декларацию.
====================
*/
const int DECL_LEXER_FLAGS	=	LEXFL_NOSTRINGCONCAT |				// multiple strings seperated by whitespaces are not concatenated
								LEXFL_NOSTRINGESCAPECHARS |			// no escape characters inside strings
								LEXFL_ALLOWPATHNAMES |				// allow path seperators in names
								LEXFL_ALLOWMULTICHARLITERALS |		// allow multi character literals
								LEXFL_ALLOWBACKSLASHSTRINGCONCAT |	// allow multiple strings seperated by '\' to be concatenated
								LEXFL_NOFATALERRORS;				// just set a flag instead of fatal erroring


/*
====================
[EN] idDeclBase: manager-side bookkeeping object for one declaration (real
     implementation: idDeclLocal in DeclManager.cpp). It stores the name, type,
     source text, source file/line, checksum, parse state, index in the per-type
     list and usage flags. Every idDecl points to its idDeclBase through the
     `base` member, while the manager keeps an idDeclBase-derived object and
     creates the type-specific idDecl subclass (idMaterial, idEntityDef, ...)
     only when the declaration is actually parsed. Game code normally sees
     only idDecl and its subclasses, never idDeclBase directly.
[RU] idDeclBase: служебный объект менеджера для одной декларации (реализация —
     idDeclLocal в DeclManager.cpp). Хранит имя, тип, исходный текст, файл/строку
     источника, контрольную сумму, состояние разбора, индекс в списке своего типа
     и флаги использования. Каждый idDecl указывает на свой idDeclBase через член
     `base`, а менеджер держит объект-наследник idDeclBase и создаёт типизированный
     idDecl-подкласс (idMaterial, idEntityDef, ...) только когда декларация реально
     разбирается. Игровой код обычно видит только idDecl и его подклассы, но не
     idDeclBase напрямую.
====================
*/
class idDeclBase {
public:
	/*
====================
[EN] Destructor.
[RU] Деструктор.
====================
*/
	virtual 				~idDeclBase() {};
	/*
====================
[EN] GetName: declaration name as written in its header (canonical form, e.g. a material path).
[RU] GetName: имя декларации из её заголовка (каноническая форма, например путь материала).
====================
*/
	virtual const char *	GetName( void ) const = 0;
	/*
====================
[EN] GetType: declaration type (one of declType_t).
[RU] GetType: тип декларации (одно из значений declType_t).
====================
*/
	virtual declType_t		GetType( void ) const = 0;
	/*
====================
[EN] GetState: current parse state (DS_UNPARSED, DS_DEFAULTED, DS_PARSED).
[RU] GetState: текущее состояние разбора (DS_UNPARSED, DS_DEFAULTED, DS_PARSED).
====================
*/
	virtual declState_t		GetState( void ) const = 0;
	/*
====================
[EN] IsImplicit: true when the decl lives in the implicit declarations file (auto-created default or SetDefaultText), i.e. it has no own text in a mod file.
[RU] IsImplicit: true, если декларация лежит в файле неявных деклараций (автосозданное умолчание или SetDefaultText), то есть у неё нет собственного текста в файле мода.
====================
*/
	virtual bool			IsImplicit( void ) const = 0;
	/*
====================
[EN] IsValid: true when the state is not DS_UNPARSED (the decl body is available or defaulted).
[RU] IsValid: true, если состояние не DS_UNPARSED (тело декларации доступно или заменено умолчанием).
====================
*/
	virtual bool			IsValid( void ) const = 0;
	/*
====================
[EN] Invalidate: sets the state back to DS_UNPARSED so the next use re-parses the source text (used by decl editors to undo changes).
[RU] Invalidate: возвращает состояние в DS_UNPARSED, чтобы следующее обращение заново разобрало исходный текст (используется редакторами деклараций для отмены изменений).
====================
*/
	virtual void			Invalidate( void ) = 0;
	/*
====================
[EN] Reload: re-parses the declaration (used when its source file changes on disk).
[RU] Reload: заново разбирает декларацию (когда её файл-источник изменился на диске).
====================
*/
	virtual void			Reload( void ) = 0;
	/*
====================
[EN] EnsureNotPurged: if the parsed data was purged (for example at level start), parses it again so an old pointer is safe to use.
[RU] EnsureNotPurged: если разобранные данные были сброшены (например, в начале уровня), разбирает декларацию заново, чтобы старый указатель снова был безопасен.
====================
*/
	virtual void			EnsureNotPurged( void ) = 0;
	/*
====================
[EN] Index: index of the declaration in the list of its type (stable for the engine lifetime).
[RU] Index: индекс декларации в списке её типа (стабилен всё время работы движка).
====================
*/
	virtual int				Index( void ) const = 0;
	/*
====================
[EN] GetLineNum: line number in the source file where the declaration starts.
[RU] GetLineNum: номер строки в файле-источнике, где начинается декларация.
====================
*/
	virtual int				GetLineNum( void ) const = 0;
	/*
====================
[EN] GetFileName: virtual file name that contains the declaration.
[RU] GetFileName: виртуальное имя файла, содержащего декларацию.
====================
*/
	virtual const char *	GetFileName( void ) const = 0;
	/*
====================
[EN] GetText: copies the full declaration text (header and body) into a caller buffer; the buffer must be at least GetTextLength()+1 bytes.
[RU] GetText: копирует полный текст декларации (заголовок и тело) в буфер вызывающего; буфер должен быть не меньше GetTextLength()+1 байт.
====================
*/
	virtual void			GetText( char *text ) const = 0;
	/*
====================
[EN] GetTextLength: length of the declaration text in characters.
[RU] GetTextLength: длина текста декларации в символах.
====================
*/
	virtual int				GetTextLength( void ) const = 0;
	/*
====================
[EN] SetText: replaces the declaration text without saving it to disk (used by editors before Reparse/ReplaceSourceFileText).
[RU] SetText: заменяет текст декларации без записи на диск (используется редакторами перед повторным разбором/записью в файл).
====================
*/
	virtual void			SetText( const char *text ) = 0;
	/*
====================
[EN] ReplaceSourceFileText: writes the current declaration text back into its source file (editor support; returns false on failure).
[RU] ReplaceSourceFileText: записывает текущий текст декларации обратно в файл-источник (поддержка редакторов; false при ошибке).
====================
*/
	virtual bool			ReplaceSourceFileText( void ) = 0;
	/*
====================
[EN] SourceFileChanged: true when the source file on disk has a different timestamp/size than when it was loaded.
[RU] SourceFileChanged: true, если файл-источник на диске имеет другое время/размер, чем при загрузке.
====================
*/
	virtual bool			SourceFileChanged( void ) const = 0;
	/*
====================
[EN] MakeDefault: marks the decl as DS_DEFAULTED, frees its data and parses the default definition returned by DefaultDefinition(); used when a decl is missing or fails to parse.
[RU] MakeDefault: помечает декларацию как DS_DEFAULTED, освобождает её данные и разбирает определение по умолчанию из DefaultDefinition(); используется, когда декларация отсутствует или не разобралась.
====================
*/
	virtual void			MakeDefault( void ) = 0;
	/*
====================
[EN] EverReferenced: true if the game has looked up this declaration at least once since startup.
[RU] EverReferenced: true, если игра хотя бы раз обращалась к декларации с момента запуска.
====================
*/
	virtual bool			EverReferenced( void ) const = 0;
	/*
====================
[EN] SetDefaultText: overridden by decl types that can generate a default text from the name (for example a material falling back to a texture of the same name); returns true if text was generated.
[RU] SetDefaultText: переопределяется типами, умеющими сгенерировать текст по умолчанию из имени (например, материал, откатывающийся к текстуре с тем же именем); возвращает true, если текст сгенерирован.
====================
*/
	virtual bool			SetDefaultText( void ) = 0;
	/*
====================
[EN] DefaultDefinition: returns a minimal valid text for this decl type (starts with '{' and ends with '}'); the base default is "{ }".
[RU] DefaultDefinition: возвращает минимальный корректный текст для этого типа декларации (начинается с '{' и заканчивается '}'); базовое значение — "{ }".
====================
*/
	virtual const char *	DefaultDefinition( void ) const = 0;
	/*
====================
[EN] Parse: parses the declaration body (the manager passes text after the type, name and opening brace) and loads any referenced media; returns false if the subclass called MakeDefault() because of errors.
[RU] Parse: разбирает тело декларации (менеджер передаёт текст после типа, имени и открывающей скобки) и загружает упомянутые ресурсы; возвращает false, если подкласс вызвал MakeDefault() из-за ошибок.
====================
*/
	virtual bool			Parse( const char *text, const int textLength ) = 0;
	/*
====================
[EN] FreeData: releases everything the parsed declaration owns; always called before a new Parse(), and the constructor must leave the object safe for an immediate FreeData().
[RU] FreeData: освобождает всё, чем владеет разобранная декларация; всегда вызывается перед новым Parse(), а конструктор должен оставлять объект безопасным для немедленного FreeData().
====================
*/
	virtual void			FreeData( void ) = 0;
	/*
====================
[EN] Size: memory used by the parsed declaration data in bytes (statistics).
[RU] Size: память, занятая разобранными данными декларации, в байтах (статистика).
====================
*/
	virtual size_t			Size( void ) const = 0;
	/*
====================
[EN] List: prints a short one-line summary (name) for the list* console commands; subclasses may print more fields.
[RU] List: печатает краткую строку (имя) для консольных команд list*; подклассы могут печатать больше полей.
====================
*/
	virtual void			List( void ) const = 0;
	/*
====================
[EN] Print: prints detailed contents for the print* console commands (the manager has already printed the common header).
[RU] Print: печатает подробное содержимое для консольных команд print* (общий заголовок менеджер уже напечатал).
====================
*/
	virtual void			Print( void ) const = 0;
};


/*
====================
[EN] idDecl: base class for all declaration DATA objects (idMaterial, idEntityDef,
     idSoundShader, ...). A game object (for example a renderer material) is an
     instance of such a subclass that holds the parsed fields; it is created by
     the manager only when needed (lazy parsing) and its `base` pointer connects
     it to the manager's bookkeeping object (idDeclBase). The non-virtual methods
     below simply forward to base; virtual methods (SetDefaultText, Parse,
     FreeData, ...) are overridden by each decl type. The constructor must leave
     the object in a state where FreeData() can be called immediately.
[RU] idDecl: базовый класс всех объектов ДАННЫХ деклараций (idMaterial, idEntityDef,
     idSoundShader, ...). Игровой объект (например, материал рендера) — экземпляр
     такого подкласса с разобранными полями; менеджер создаёт его только при
     необходимости (ленивый разбор), а указатель `base` связывает его со служебным
     объектом менеджера (idDeclBase). Невиртуальные методы ниже просто пересылают
     вызов в base; виртуальные (SetDefaultText, Parse, FreeData, ...) переопределяются
     каждым типом декларации. Конструктор должен оставлять объект пригодным для
     немедленного вызова FreeData().
====================
*/
class idDecl {
public:
							// The constructor should initialize variables such that
							// an immediate call to FreeData() does no harm.
							/*
====================
[EN] idDecl: constructor; base is NULL until the manager links this object to its idDeclBase.
[RU] idDecl: конструктор; base равен NULL, пока менеджер не свяжет объект со своим idDeclBase.
====================
*/
							idDecl( void ) { base = NULL; }
	/*
====================
[EN] ~idDecl: virtual destructor.
[RU] ~idDecl: виртуальный деструктор.
====================
*/
	virtual 				~idDecl( void ) {};

							// Returns the name of the decl.
	/*
====================
[EN] GetName: declaration name (forwarded to base).
[RU] GetName: имя декларации (пересылка в base).
====================
*/
	const char *			GetName( void ) const { return base->GetName(); }

							// Returns the decl type.
	/*
====================
[EN] GetType: declaration type (forwarded to base).
[RU] GetType: тип декларации (пересылка в base).
====================
*/
	declType_t				GetType( void ) const { return base->GetType(); }

							// Returns the decl state which is usefull for finding out if a decl defaulted.
	/*
====================
[EN] GetState: parse state - useful to detect whether the decl was defaulted.
[RU] GetState: состояние разбора — помогает понять, заменена ли декларация умолчанием.
====================
*/
	declState_t				GetState( void ) const { return base->GetState(); }

							// Returns true if the decl was defaulted or the text was created with a call to SetDefaultText.
	/*
====================
[EN] IsImplicit: true if the decl was defaulted or its text was created by SetDefaultText.
[RU] IsImplicit: true, если декларация заменена умолчанием или её текст создан через SetDefaultText.
====================
*/
	bool					IsImplicit( void ) const { return base->IsImplicit(); }

							// The only way non-manager code can have an invalid decl is if the *ByIndex()
							// call was used with forceParse = false to walk the lists to look at names
							// without touching the media.
	/*
====================
[EN] IsValid: false only for a decl obtained *ByIndex(forceParse = false) that was never parsed; normal lookups always return valid decls.
[RU] IsValid: false только для декларации из *ByIndex(forceParse = false), которая ещё не разбиралась; обычный поиск всегда возвращает валидные декларации.
====================
*/
	bool					IsValid( void ) const { return base->IsValid(); }

							// Sets state back to unparsed.
							// Used by decl editors to undo any changes to the decl.
	/*
====================
[EN] Invalidate: sets the state back to unparsed so editors can undo changes.
[RU] Invalidate: возвращает состояние в «не разобрано», чтобы редакторы могли отменить изменения.
====================
*/
	void					Invalidate( void ) { base->Invalidate(); }

							// if a pointer might possible be stale from a previous level,
							// call this to have it re-parsed
	/*
====================
[EN] EnsureNotPurged: call if a pointer might be stale from a previous level; re-parses the decl when its data was purged.
[RU] EnsureNotPurged: вызовите, если указатель мог устареть с прошлого уровня; заново разбирает декларацию, если её данные были сброшены.
====================
*/
	void					EnsureNotPurged( void ) { base->EnsureNotPurged(); }

							// Returns the index in the per-type list.
	/*
====================
[EN] Index: index of the decl in the per-type list (constant for the engine lifetime).
[RU] Index: индекс декларации в списке её типа (постоянен всё время работы движка).
====================
*/
	int						Index( void ) const { return base->Index(); }

							// Returns the line number the decl starts.
	/*
====================
[EN] GetLineNum: line number where the declaration starts in its source file.
[RU] GetLineNum: номер строки, где начинается декларация в файле-источнике.
====================
*/
	int						GetLineNum( void ) const { return base->GetLineNum(); }

							// Returns the name of the file in which the decl is defined.
	/*
====================
[EN] GetFileName: name of the file in which the decl is defined.
[RU] GetFileName: имя файла, в котором определена декларация.
====================
*/
	const char *			GetFileName( void ) const { return base->GetFileName(); }

							// Returns the decl text.
	/*
====================
[EN] GetText: copies the declaration text into the caller's buffer.
[RU] GetText: копирует текст декларации в буфер вызывающего.
====================
*/
	void					GetText( char *text ) const { base->GetText( text ); }

							// Returns the length of the decl text.
	/*
====================
[EN] GetTextLength: length of the declaration text in characters.
[RU] GetTextLength: длина текста декларации в символах.
====================
*/
	int						GetTextLength( void ) const { return base->GetTextLength(); }

							// Sets new decl text.
	/*
====================
[EN] SetText: replaces the declaration text (editor support).
[RU] SetText: заменяет текст декларации (для редакторов).
====================
*/
	void					SetText( const char *text ) { base->SetText( text ); }

							// Saves out new text for the decl.
							// Used by decl editors to replace the decl text in the source file.
	/*
====================
[EN] ReplaceSourceFileText: saves the new text back into the source file (editor support).
[RU] ReplaceSourceFileText: сохраняет новый текст обратно в файл-источник (для редакторов).
====================
*/
	bool					ReplaceSourceFileText( void ) { return base->ReplaceSourceFileText(); }

							// Returns true if the source file changed since it was loaded and parsed.
	/*
====================
[EN] SourceFileChanged: true if the source file changed on disk since it was loaded.
[RU] SourceFileChanged: true, если файл-источник изменился на диске с момента загрузки.
====================
*/
	bool					SourceFileChanged( void ) const { return base->SourceFileChanged(); }

							// Frees data and makes the decl a default.
	/*
====================
[EN] MakeDefault: frees the data and re-parses the default definition, marking the decl DS_DEFAULTED.
[RU] MakeDefault: освобождает данные и разбирает определение по умолчанию, помечая декларацию DS_DEFAULTED.
====================
*/
	void					MakeDefault( void ) { base->MakeDefault(); }

							// Returns true if the decl was ever referenced.
	/*
====================
[EN] EverReferenced: true if the decl was ever looked up.
[RU] EverReferenced: true, если к декларации хоть раз обращались.
====================
*/
	bool					EverReferenced( void ) const { return base->EverReferenced(); }

public:
							// Sets textSource to a default text if necessary.
							// This may be overridden to provide a default definition based on the
							// decl name. For instance materials may default to an implicit definition
							// using a texture with the same name as the decl.
	/*
====================
[EN] SetDefaultText: virtual hook; subclasses may generate default text from the name. Returns true if text was set.
[RU] SetDefaultText: виртуальный хук; подклассы могут сгенерировать текст по умолчанию из имени. Возвращает true, если текст задан.
====================
*/
	virtual bool			SetDefaultText( void ) { return base->SetDefaultText(); }

							// Each declaration type must have a default string that it is guaranteed
							// to parse acceptably. When a decl is not explicitly found, is purged, or
							// has an error while parsing, MakeDefault() will do a FreeData(), then a
							// Parse() with DefaultDefinition(). The defaultDefintion should start with
							// an open brace and end with a close brace.
	/*
====================
[EN] DefaultDefinition: virtual hook returning the default text for this type (base: "{ }"); must parse without errors.
[RU] DefaultDefinition: виртуальный хук, возвращающий текст по умолчанию для этого типа (база: "{ }"); должен разбираться без ошибок.
====================
*/
	virtual const char *	DefaultDefinition( void ) const { return base->DefaultDefinition(); }

							// The manager will have already parsed past the type, name and opening brace.
							// All necessary media will be touched before return.
							// The manager will have called FreeData() before issuing a Parse().
							// The subclass can call MakeDefault() internally at any point if
							// there are parse errors.
	/*
====================
[EN] Parse: virtual hook that parses the declaration body; FreeData() was already called, and the method may call MakeDefault() internally on errors.
[RU] Parse: виртуальный хук разбора тела декларации; FreeData() уже вызван, при ошибках метод может сам вызвать MakeDefault().
====================
*/
	virtual bool			Parse( const char *text, const int textLength ) { return base->Parse( text, textLength ); }

							// Frees any pointers held by the subclass. This may be called before
							// any Parse(), so the constructor must have set sane values. The decl will be
							// invalid after issuing this call, but it will always be immediately followed
							// by a Parse()
	/*
====================
[EN] FreeData: virtual hook that frees all data held by the subclass; must be safe to call right after construction.
[RU] FreeData: виртуальный хук освобождения всех данных подкласса; должен быть безопасен сразу после конструктора.
====================
*/
	virtual void			FreeData( void ) { base->FreeData(); }

							// Returns the size of the decl in memory.
	/*
====================
[EN] Size: virtual hook returning memory used by the parsed data in bytes.
[RU] Size: виртуальный хук, возвращающий занятую разобранными данными память в байтах.
====================
*/
	virtual size_t			Size( void ) const { return base->Size(); }

							// If this isn't overridden, it will just print the decl name.
							// The manager will have printed 7 characters on the line already,
							// containing the reference state and index number.
	/*
====================
[EN] List: virtual hook printing a one-line summary (base prints only the name; the manager already printed the reference marker and index).
[RU] List: виртуальный хук печати краткой строки (база печатает только имя; маркер ссылки и индекс менеджер уже напечатал).
====================
*/
	virtual void			List( void ) const { base->List(); }

							// The print function will already have dumped the text source
							// and common data, subclasses can override this to dump more
							// explicit data.
	/*
====================
[EN] Print: virtual hook printing detailed decl contents after the manager has dumped the common header.
[RU] Print: виртуальный хук печати подробного содержимого после того, как менеджер вывел общий заголовок.
====================
*/
	virtual void			Print( void ) const { base->Print(); }

public:
	// [EN] base: manager-side bookkeeping object (idDeclBase) that owns name/type/text/state/index for this decl.
	// [RU] base: служебный объект менеджера (idDeclBase), хранящий имя/тип/текст/состояние/индекс этой декларации.
	idDeclBase *			base;
};


/*
====================
[EN] idDeclAllocator: template factory used with RegisterDeclType(). For a decl class
     `type` it returns new type as idDecl*, so the manager can allocate an empty
     object of the right subclass without knowing its concrete C++ type.
     Usage example: RegisterDeclType("material", DECL_MATERIAL, idDeclAllocator<idMaterial>);
[RU] idDeclAllocator: шаблонная фабрика для RegisterDeclType(). Для класса `type`
     возвращает new type как idDecl*, чтобы менеджер мог создать пустой объект нужного
     подкласса, не зная его конкретного C++ типа.
     Пример: RegisterDeclType("material", DECL_MATERIAL, idDeclAllocator<idMaterial>);
@return [EN] Newly allocated, unparsed declaration object. [RU] Новый неразобранный объект декларации.
====================
*/
template< class type >
ID_INLINE idDecl *idDeclAllocator( void ) {
	return new type;
}


// [EN] Forward declarations of the most frequently used decl subclasses; their full
//      definitions live in renderer/Material.h, DeclSkin.h and sound/SoundShader.h.
// [RU] Предварительные объявления самых частых подклассов деклараций; их полные
//      определения — в renderer/Material.h, DeclSkin.h и sound/SoundShader.h.
class idMaterial;
class idDeclSkin;
class idSoundShader;

/*
====================
[EN] idDeclManager: abstract interface of the declaration manager (the single instance
     is declManager, implemented by idDeclManagerLocal in DeclManager.cpp). It reads
     decl files, registers decl types and folders, finds declarations by type/name,
     reloads them and exposes console list/print helpers. Use it from game code like:
       const idMaterial *m = declManager->FindMaterial( "textures/foo" );
[RU] idDeclManager: абстрактный интерфейс менеджера деклараций (единственный экземпляр —
     declManager, реализация — idDeclManagerLocal в DeclManager.cpp). Читает файлы
     деклараций, регистрирует типы и папки, ищет декларации по типу/имени, перезагружает
     их и даёт консольные помощники list/print. Пример использования в коде игры:
       const idMaterial *m = declManager->FindMaterial( "textures/foo" );
====================
*/
class idDeclManager {
public:
	virtual					~idDeclManager( void ) {}

	/*
====================
[EN] Init: starts the declaration manager (sets up implicit decls and built-in settings).
[RU] Init: запускает менеджер деклараций (готовит неявные декларации и встроенные настройки).
====================
*/
	virtual void			Init( void ) = 0;
	/*
====================
[EN] Shutdown: frees all decl files, declaration objects and lists.
[RU] Shutdown: освобождает все файлы деклараций, объекты деклараций и списки.
====================
*/
	virtual void			Shutdown( void ) = 0;
	/*
====================
[EN] Reload: reloads every loaded declaration file. With force == false only files whose timestamp/size changed (or that are already marked modified) are re-read; with force == true all files are re-parsed.
[RU] Reload: перезагружает все загруженные файлы деклараций. При force == false заново читаются только файлы с изменившимся временем/размером (или уже помеченные изменёнными); при force == true все файлы разбираются заново.
@param force [EN] True to re-parse everything even if unchanged. [RU] true — разобрать всё заново, даже если файлы не менялись.
====================
*/
	virtual void			Reload( bool force ) = 0;

	/*
====================
[EN] BeginLevelLoad: called by the game before loading a level. Marks that loading is inside level load and purges parsed data of all declarations (except those parsed outside level load, like menu materials); the next Find* re-parses them, which lets media from the previous level be freed.
[RU] BeginLevelLoad: вызывается игрой перед загрузкой уровня. Помечает, что идёт загрузка уровня, и сбрасывает разобранные данные всех деклараций (кроме разобранных вне загрузки уровней, например материалов меню); следующий Find* разберёт их заново, что позволяет освободить медиа предыдущего уровня.
====================
*/
	virtual void			BeginLevelLoad() = 0;
	/*
====================
[EN] EndLevelLoad: called after the level finishes loading. Clears the "inside level load" flag; media managers (images, models, sounds) use this point to free unreferenced assets.
[RU] EndLevelLoad: вызывается после окончания загрузки уровня. Снимает флаг «идёт загрузка уровня»; менеджеры медиа (картинки, модели, звуки) в этот момент освобождают неиспользуемые ресурсы.
====================
*/
	virtual void			EndLevelLoad() = 0;

							// Registers a new decl type.
	/*
====================
[EN] RegisterDeclType: registers a new declaration type: its name as written in files, its declType_t number and the factory function that allocates an empty object (usually idDeclAllocator<MyDecl>). Prints a warning and ignores a duplicate type.
[RU] RegisterDeclType: регистрирует новый тип декларации: его имя, как оно пишется в файлах, номер declType_t и фабричную функцию, создающую пустой объект (обычно idDeclAllocator<MyDecl>). При дубликате типа печатает предупреждение и ничего не делает.
@param typeName [EN] Keyword used in files (e.g. "material", "entityDef"). [RU] Ключевое слово в файлах (например, "material", "entityDef").
@param type [EN] Unique declType_t value. [RU] Уникальное значение declType_t.
@param allocator [EN] Function returning new idDecl subclass instance. [RU] Функция, возвращающая новый экземпляр подкласса idDecl.
====================
*/
	virtual void			RegisterDeclType( const char *typeName, declType_t type, idDecl *(*allocator)( void ) ) = 0;

							// Registers a new folder with decl files.
	/*
====================
[EN] RegisterDeclFolder: registers a folder + file extension to scan for declarations (for example folder "materials", extension ".mtr", defaultType DECL_MATERIAL). The folder is listed with fileSystem->ListFiles (which sees inside .pk4 archives too) and every new file is loaded and parsed; files already registered are not loaded twice.
[RU] RegisterDeclFolder: регистрирует папку + расширение файлов для поиска деклараций (например, папка "materials", расширение ".mtr", defaultType DECL_MATERIAL). Папка просматривается через fileSystem->ListFiles (видит и содержимое .pk4), каждый новый файл загружается и разбирается; уже зарегистрированные файлы повторно не загружаются.
@param folder [EN] Virtual folder to scan (e.g. "materials"). [RU] Виртуальная папка для просмотра (например, "materials").
@param extension [EN] File extension including the dot (e.g. ".mtr"). [RU] Расширение файлов с точкой (например, ".mtr").
@param defaultType [EN] declType_t used for files whose first keyword does not name another registered type. [RU] declType_t для файлов, чьё первое слово не является другим зарегистрированным типом.
====================
*/
	virtual void			RegisterDeclFolder( const char *folder, const char *extension, declType_t defaultType ) = 0;

							// Returns a checksum for all loaded decl text.
	/*
====================
[EN] GetChecksum: computes an MD5-based checksum over all explicitly declared (non-implicit) decl texts, skipping localized PDA/video/audio/email decls. Used to check that client and server have the same data.
[RU] GetChecksum: вычисляет контрольную сумму (MD5) по текстам всех явно объявленных (не неявных) деклараций, пропуская локализованные PDA/видео/аудио/email. Нужна для проверки совпадения данных клиента и сервера.
@return [EN] Checksum value. [RU] Значение контрольной суммы.
====================
*/
	virtual int				GetChecksum( void ) const = 0;

							// Returns the number of decl types.
	/*
====================
[EN] GetNumDeclTypes: number of registered decl types (size of the type table).
[RU] GetNumDeclTypes: число зарегистрированных типов деклараций (размер таблицы типов).
@return [EN] Type count. [RU] Количество типов.
====================
*/
	virtual int				GetNumDeclTypes( void ) const = 0;

							// Returns the type name for a decl type.
	/*
====================
[EN] GetDeclNameFromType: returns the file keyword of a registered type (e.g. "material"); FatalError if the type is unknown.
[RU] GetDeclNameFromType: возвращает ключевое слово зарегистрированного типа (например, "material"); FatalError, если тип неизвестен.
@param type [EN] Decl type. [RU] Тип декларации.
@return [EN] Type name string. [RU] Строка имени типа.
====================
*/
	virtual const char *	GetDeclNameFromType( declType_t type ) const = 0;

							// Returns the decl type for a type name.
	/*
====================
[EN] GetDeclTypeFromName: looks up a type by its keyword (case-insensitive); returns DECL_MAX_TYPES when the keyword is unknown.
[RU] GetDeclTypeFromName: ищет тип по ключевому слову (без учёта регистра); возвращает DECL_MAX_TYPES, если слово неизвестно.
@param typeName [EN] Keyword (e.g. "entityDef"). [RU] Ключевое слово (например, "entityDef").
@return [EN] Matching declType_t or DECL_MAX_TYPES. [RU] Найденный declType_t или DECL_MAX_TYPES.
====================
*/
	virtual declType_t		GetDeclTypeFromName( const char *typeName ) const = 0;

							// If makeDefault is true, a default decl of appropriate type will be created
							// if an explicit one isn't found. If makeDefault is false, NULL will be returned
							// if the decl wasn't explcitly defined.
	/*
====================
[EN] FindType: finds a declaration by type and name (case-insensitive). If makeDefault is true, a missing declaration gets an auto-created default (which may also be generated from the name via SetDefaultText) instead of NULL; if false, NULL is returned when the decl is not explicitly defined in files. Found decls are parsed on demand and marked as referenced this level.
[RU] FindType: ищет декларацию по типу и имени (без учёта регистра). Если makeDefault истинно, отсутствующая декларация получает автосозданное значение по умолчанию (которое также может быть сгенерировано из имени через SetDefaultText) вместо NULL; если false, возвращается NULL, когда декларация не определена явно в файлах. Найденные декларации разбираются по мере надобности и помечаются использованными на этом уровне.
@param type [EN] Decl type. [RU] Тип декларации.
@param name [EN] Decl name (empty/NULL is treated as "_emptyName"). [RU] Имя декларации (пустое/NULL трактуется как "_emptyName").
@param makeDefault [EN] True to create/return a default decl when missing. [RU] true — создать/вернуть умолчание, если декларации нет.
@return [EN] Pointer to the decl (never NULL if makeDefault), or NULL. [RU] Указатель на декларацию (никогда не NULL при makeDefault) или NULL.
====================
*/
	virtual const idDecl *	FindType( declType_t type, const char *name, bool makeDefault = true ) = 0;

	/*
====================
[EN] FindDeclWithoutParsing: same lookup as FindType, but the declaration body is NOT parsed (no media is loaded, state may stay DS_UNPARSED). Useful for listing names or checking existence; the object is valid only for metadata (name, file, line) until parsed.
[RU] FindDeclWithoutParsing: тот же поиск, что FindType, но тело декларации НЕ разбирается (медиа не загружается, состояние может остаться DS_UNPARSED). Удобно для перечисления имён или проверки наличия; объект годится только для метаданных (имя, файл, строка), пока не разобран.
@param type [EN] Decl type. [RU] Тип декларации.
@param name [EN] Decl name. [RU] Имя декларации.
@param makeDefault [EN] True to return a default decl when not found. [RU] true — вернуть умолчание, если не найдено.
@return [EN] Pointer to the decl or NULL. [RU] Указатель на декларацию или NULL.
====================
*/
	virtual const idDecl*	FindDeclWithoutParsing( declType_t type, const char *name, bool makeDefault = true ) = 0;

	/*
====================
[EN] ReloadFile: reloads one already loaded declaration file by its virtual file name. With force == true the file is re-parsed even if its timestamp did not change.
[RU] ReloadFile: перезагружает один уже загруженный файл деклараций по его виртуальному имени. При force == true файл разбирается заново, даже если время изменения не поменялось.
@param filename [EN] Virtual path of the decl file. [RU] Виртуальный путь файла деклараций.
@param force [EN] True to force re-parsing. [RU] true — принудительно переразобрать.
====================
*/
	virtual void			ReloadFile( const char* filename, bool force ) = 0;

							// Returns the number of decls of the given type.
	/*
====================
[EN] GetNumDecls: number of declarations of the given type known to the manager (parsed or not). FatalError for an unknown type.
[RU] GetNumDecls: число деклараций указанного типа, известных менеджеру (разобранных или нет). FatalError для неизвестного типа.
@param type [EN] Decl type. [RU] Тип декларации.
@return [EN] Count of decls. [RU] Количество деклараций.
====================
*/
	virtual int				GetNumDecls( declType_t type ) = 0;

							// The complete lists of decls can be walked to populate editor browsers.
							// If forceParse is set false, you can get the decl to check name / filename / etc.
							// without causing it to parse the source and load media.
	/*
====================
[EN] DeclByIndex: returns the declaration with the given index in the per-type list (for editors and the list* commands). With forceParse == true an unparsed decl is parsed (and its media loaded); with false only metadata is available. An out-of-range index reports an error.
[RU] DeclByIndex: возвращает декларацию с указанным индексом в списке своего типа (для редакторов и команд list*). При forceParse == true неразобранная декларация разбирается (и загружаются её ресурсы); при false доступны только метаданные. Индекс вне диапазона вызывает ошибку.
@param type [EN] Decl type. [RU] Тип декларации.
@param index [EN] Index 0..GetNumDecls(type)-1. [RU] Индекс 0..GetNumDecls(type)-1.
@param forceParse [EN] True to parse the decl if needed. [RU] true — разобрать декларацию при необходимости.
@return [EN] Pointer to the decl. [RU] Указатель на декларацию.
====================
*/
	virtual const idDecl *	DeclByIndex( declType_t type, int index, bool forceParse = true ) = 0;

							// List and print decls.
	/*
====================
[EN] ListType: implements the list* console commands. args[1] selects the mode: "all" lists every declared decl, "ever" lists everything referenced at least once since launch, and no keyword lists decls referenced in the current level. Each line has a marker ('*' used this level, '.' ever used), 'D' if defaulted, the index and the decl's List() text.
[RU] ListType: реализует консольные команды list*. args[1] задаёт режим: "all" — все объявленные декларации, "ever" — всё, к чему обращались хотя бы раз с запуска, без слова — декларации, использованные на текущем уровне. В строке: маркер ('*' — использована на уровне, '.' — использовалась когда-либо), 'D' при умолчании, индекс и текст из List().
@param args [EN] Tokenized console command; args[0] is the command name. [RU] Разобранная консольная команда; args[0] — имя команды.
@param type [EN] Decl type to list. [RU] Тип деклараций для вывода.
====================
*/
	virtual void			ListType( const idCmdArgs &args, declType_t type ) = 0;
	/*
====================
[EN] PrintType: implements the print* console commands: prints the declaration named args[1] (common header plus detailed Print()); prints usage when the name is missing and a message when the decl is not found.
[RU] PrintType: реализует консольные команды print*: печатает декларацию с именем args[1] (общий заголовок плюс подробный Print()); без имени печатает подсказку, а если декларация не найдена — сообщение.
@param args [EN] Tokenized console command: args[0]=command, args[1]=decl name. [RU] Разобранная команда: args[0]=команда, args[1]=имя декларации.
@param type [EN] Decl type to print. [RU] Тип деклараций для печати.
====================
*/
	virtual void			PrintType( const idCmdArgs &args, declType_t type ) = 0;

							// Creates a new default decl of the given type with the given name in
							// the given file used by editors to create a new decls.
	/*
====================
[EN] CreateNewDecl: editor helper - creates a new declaration of the given type and name, appends it to the given file (creating a new decl file if needed) and saves the text; returns the new decl.
[RU] CreateNewDecl: помощник редакторов — создаёт новую декларацию заданного типа и имени, добавляет её в указанный файл (при необходимости создаёт новый файл деклараций) и сохраняет текст; возвращает новую декларацию.
@param type [EN] Decl type. [RU] Тип декларации.
@param name [EN] New decl name. [RU] Имя новой декларации.
@param fileName [EN] Virtual file name to store the decl in. [RU] Виртуальное имя файла для хранения декларации.
@return [EN] New idDecl pointer. [RU] Указатель на новую idDecl.
====================
*/
	virtual idDecl *		CreateNewDecl( declType_t type, const char *name, const char *fileName ) = 0;

							// BSM - Added for the material editors rename capabilities
	/*
====================
[EN] RenameDecl: editor helper - renames a declaration and updates references in stored text; returns true on success.
[RU] RenameDecl: помощник редакторов — переименовывает декларацию и обновляет ссылки в сохранённом тексте; возвращает true при успехе.
@param type [EN] Decl type. [RU] Тип декларации.
@param oldName [EN] Current name. [RU] Текущее имя.
@param newName [EN] New name. [RU] Новое имя.
@return [EN] True on success. [RU] true при успехе.
====================
*/
	virtual bool			RenameDecl( declType_t type, const char* oldName, const char* newName ) = 0;

							// When media files are loaded, a reference line can be printed at a
							// proper indentation if decl_show is set
	/*
====================
[EN] MediaPrint: printf-style debug output printed with indentation when the decl_show cvar is enabled, showing which media files a declaration references while parsing.
[RU] MediaPrint: отладочный вывод в стиле printf с отступом при включённом cvar decl_show; показывает, на какие медиафайлы ссылается декларация во время разбора.
@param fmt [EN] printf format string. [RU] Строка формата printf.
@param ... [EN] Format arguments. [RU] Аргументы формата.
====================
*/
	virtual void			MediaPrint( const char *fmt, ... ) id_attribute((format(printf,2,3))) = 0;

	/*
====================
[EN] WritePrecacheCommands: writes console commands ("precache <type> <name>") for every declaration into the given file, so a level build can precache the decls the map needs.
[RU] WritePrecacheCommands: записывает в указанный файл консольные команды ("precache <тип> <имя>") для каждой декларации, чтобы при сборке уровня можно было предзагрузить нужные карте декларации.
@param f [EN] Output text file. [RU] Выходной текстовый файл.
====================
*/
	virtual void			WritePrecacheCommands( idFile *f ) = 0;

									// Convenience functions for specific types.
	/*
====================
[EN] FindMaterial: convenience wrapper for FindType(DECL_MATERIAL, name, makeDefault) returning the concrete material pointer.
[RU] FindMaterial: удобная обёртка над FindType(DECL_MATERIAL, name, makeDefault), возвращающая указатель на материал.
@param name [EN] Material name (e.g. "textures/rock"). [RU] Имя материала (например, "textures/rock").
@param makeDefault [EN] True to return a default material when missing. [RU] true — вернуть материал по умолчанию, если не найден.
@return [EN] Material pointer or NULL. [RU] Указатель на материал или NULL.
====================
*/
	virtual	const idMaterial *		FindMaterial( const char *name, bool makeDefault = true ) = 0;
	/*
====================
[EN] FindSkin: convenience wrapper for FindType(DECL_SKIN, name, makeDefault).
[RU] FindSkin: удобная обёртка над FindType(DECL_SKIN, name, makeDefault).
@param name [EN] Skin name. [RU] Имя скина.
@param makeDefault [EN] True to return a default skin when missing. [RU] true — вернуть скин по умолчанию, если не найден.
@return [EN] Skin pointer or NULL. [RU] Указатель на скин или NULL.
====================
*/
	virtual const idDeclSkin *		FindSkin( const char *name, bool makeDefault = true ) = 0;
	/*
====================
[EN] FindSound: convenience wrapper for FindType(DECL_SOUND, name, makeDefault).
[RU] FindSound: удобная обёртка над FindType(DECL_SOUND, name, makeDefault).
@param name [EN] Sound shader name. [RU] Имя звукового шейдера.
@param makeDefault [EN] True to return a default sound when missing. [RU] true — вернуть звук по умолчанию, если не найден.
@return [EN] Sound shader pointer or NULL. [RU] Указатель на звуковой шейдер или NULL.
====================
*/
	virtual const idSoundShader *	FindSound( const char *name, bool makeDefault = true ) = 0;

	/*
====================
[EN] MaterialByIndex: typed wrapper for DeclByIndex(DECL_MATERIAL, index, forceParse).
[RU] MaterialByIndex: типизированная обёртка над DeclByIndex(DECL_MATERIAL, index, forceParse).
@param index [EN] Index in the material list. [RU] Индекс в списке материалов.
@param forceParse [EN] True to parse the material if needed. [RU] true — разобрать материал при необходимости.
@return [EN] Material pointer. [RU] Указатель на материал.
====================
*/
	virtual const idMaterial *		MaterialByIndex( int index, bool forceParse = true ) = 0;
	/*
====================
[EN] SkinByIndex: typed wrapper for DeclByIndex(DECL_SKIN, index, forceParse).
[RU] SkinByIndex: типизированная обёртка над DeclByIndex(DECL_SKIN, index, forceParse).
@param index [EN] Index in the skin list. [RU] Индекс в списке скинов.
@param forceParse [EN] True to parse the skin if needed. [RU] true — разобрать скин при необходимости.
@return [EN] Skin pointer. [RU] Указатель на скин.
====================
*/
	virtual const idDeclSkin *		SkinByIndex( int index, bool forceParse = true ) = 0;
	/*
====================
[EN] SoundByIndex: typed wrapper for DeclByIndex(DECL_SOUND, index, forceParse).
[RU] SoundByIndex: типизированная обёртка над DeclByIndex(DECL_SOUND, index, forceParse).
@param index [EN] Index in the sound shader list. [RU] Индекс в списке звуковых шейдеров.
@param forceParse [EN] True to parse the sound shader if needed. [RU] true — разобрать звуковой шейдер при необходимости.
@return [EN] Sound shader pointer. [RU] Указатель на звуковой шейдер.
====================
*/
	virtual const idSoundShader *	SoundByIndex( int index, bool forceParse = true ) = 0;
};

// [EN] declManager: global pointer to the single declaration manager (set to
//      &declManagerLocal in DeclManager.cpp). Available after idCommonLocal::Init
//      has created the subsystems.
// [RU] declManager: глобальный указатель на единственный менеджер деклараций
//      (указывает на declManagerLocal в DeclManager.cpp). Доступен после того, как
//      idCommonLocal::Init создаст подсистемы.
extern idDeclManager *		declManager;


/*
====================
[EN] idListDecls_f: template console-command handler. For a fixed decl type it calls
     declManager->ListType(args, type); used with cmdSystem->AddCommand, for example
     AddCommand("listMaterials", idListDecls_f<DECL_MATERIAL>, ...).
[RU] idListDecls_f: шаблонный обработчик консольной команды. Для заданного типа
     декларации вызывает declManager->ListType(args, type); используется с
     cmdSystem->AddCommand, например AddCommand("listMaterials", idListDecls_f<DECL_MATERIAL>, ...).
@param args [EN] Tokenized console command. [RU] Разобранная консольная команда.
====================
*/
template< declType_t type >
ID_INLINE void idListDecls_f( const idCmdArgs &args ) {
	declManager->ListType( args, type );
}

/*
====================
[EN] idPrintDecls_f: template console-command handler that calls
     declManager->PrintType(args, type) for a fixed decl type (the print* commands).
[RU] idPrintDecls_f: шаблонный обработчик консольной команды, вызывающий
     declManager->PrintType(args, type) для заданного типа декларации (команды print*).
@param args [EN] Tokenized console command: args[1] is the decl name. [RU] Разобранная консольная команда: args[1] — имя декларации.
====================
*/
template< declType_t type >
ID_INLINE void idPrintDecls_f( const idCmdArgs &args ) {
	declManager->PrintType( args, type );
}

#endif /* !__DECLMANAGER_H__ */
