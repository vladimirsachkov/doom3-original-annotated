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
[EN] File overview (Anim.cpp): implements idMD5Anim (raw MD5 animation asset:
     .md5anim parser, frame rate/timing helpers, frame interpolation sampling,
     root movement delta/origin/rotation/bounds queries, reference counting) and
     idAnimManager (global cache mapping animation filenames to loaded
     idMD5Anim objects, global interned joint-name table/hash, reload/list/flush
     diagnostics). Every animated character, monster, weapon/viewmodel and prop
     ultimately samples its skeletal poses and root motion from these animation
     assets, so this file determines how creatures/weapons move and animate;
     the manager decides loading/reuse/freeing of animation data.
[RU] Обзор файла (Anim.cpp): реализация idMD5Anim (сырой ресурс MD5-анимации:
     парсер .md5anim, расчёт времени/кадров, интерполяционная выборка поз,
     запросы смещения/поворота/границ корня, подсчёт ссылок) и idAnimManager
     (глобальный кэш имён файлов анимаций в загруженные idMD5Anim, глобальная
     таблица/хеш интернированных имён суставов, перезагрузка/список/очистка
     неиспользуемых анимаций). Все анимированные персонажи, монстры, оружие/
     вьюмодели и объекты берут позы скелета и движение корня из этих ресурсов,
     поэтому файл определяет движение и анимацию существ/оружия; менеджер
     решает загрузку/повторное использование/освобождение данных анимаций.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, lexer/math/SIMD declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, объявления lexer/математики/SIMD).
#include "../../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: gameLocal, animation structures, entities, lexer helpers and animationLib global. / [RU] Главный заголовок игры: gameLocal, структуры анимаций, сущности, помощники lexer и глобальный animationLib.
#include "../Game_local.h"

// [EN] Global static forceExport flag declared in idAnimManager: when true it forces model/animation re-export tools (e.g. reexportmodels command / idModelExport) to overwrite exported files; not read in this file but shared engine-wide. / [RU] Глобальный статический флаг forceExport из idAnimManager: при true заставляет инструменты экспорта моделей/анимаций (команда reexportmodels / idModelExport) перезаписывать файлы; в этом файле не читается, но общий для движка.
bool idAnimManager::forceExport = false;

/***********************************************************************

	idMD5Anim

***********************************************************************/

/*
====================
idMD5Anim::idMD5Anim
====================
*/
/*
================
[EN] idMD5Anim::idMD5Anim: constructs an empty MD5 animation. Sets reference
     count 0, frame/joint counts 0, default MD5 frame rate 24 fps, animation
     length 0 and zero total movement delta. Lists (bounds, jointInfo,
     baseFrame, componentFrames) and name start empty via their own
     constructors. Original quirk: numAnimatedComponents is not initialized
     here (nor in Free); it gets a value only in LoadAnim. No game object is
     affected until an idAnim references and samples this data.
[RU] idMD5Anim::idMD5Anim: создаёт пустую MD5-анимацию. Задаёт счётчик ссылок 0,
     число кадров/суставов 0, частоту кадров MD5 по умолчанию 24 fps, длину 0 и
     нулевой суммарный сдвиг корня. Списки (bounds, jointInfo, baseFrame,
     componentFrames) и имя пусты через свои конструкторы. Особенность
     оригинала: numAnimatedComponents здесь не инициализируется (как и в Free);
     значение появляется только в LoadAnim. На игровые объекты не влияет, пока
     idAnim не начнёт использовать и выбирать эти данные.
================
*/
idMD5Anim::idMD5Anim() {
	// [EN] Reference count starts at 0 (incremented per idAnim owner; mutable for const methods). / [RU] Счётчик ссылок изначально 0 (увеличивается каждым владельцем idAnim; mutable для const-методов).
	ref_count	= 0;
	// [EN] No animation frames yet. / [RU] Кадров анимации пока нет.
	numFrames	= 0;
	// [EN] No skeleton joints yet. / [RU] Суставов скелета пока нет.
	numJoints	= 0;
	// [EN] Standard MD5 frame rate 24 frames per second until a file overrides it. / [RU] Стандартная частота MD5 24 кадра в секунду до переопределения из файла.
	frameRate	= 24;
	// [EN] Animation duration in milliseconds is initially 0. / [RU] Длительность анимации в миллисекундах изначально 0.
	animLength	= 0;
	// [EN] Clear accumulated root movement delta vector. / [RU] Обнулить накопленный вектор смещения корня.
	totaldelta.Zero();
}

/*
====================
idMD5Anim::idMD5Anim
====================
*/
/*
================
[EN] idMD5Anim::~idMD5Anim: destructor for a loaded MD5 animation; calls Free()
     to reset counts/name and free the dynamic jointInfo, bounds and
     componentFrames arrays. Usually runs when idAnimManager flushes an unused
     animation; no gameplay entity is referenced here.
[RU] idMD5Anim::~idMD5Anim: деструктор загруженной MD5-анимации; вызывает Free()
     для сброса счётчиков/имени и освобождения динамических массивов
     jointInfo, bounds и componentFrames. Обычно выполняется при очистке
     неиспользуемой анимации в idAnimManager; игровые сущности здесь не
     затрагиваются.
================
*/
idMD5Anim::~idMD5Anim() {
	// [EN] Release animation data arrays and reset fields. / [RU] Освободить массивы данных анимации и сбросить поля.
	Free();
}

/*
====================
idMD5Anim::Free
====================
*/
/*
================
[EN] idMD5Anim::Free: resets the animation to an empty state: zero frames,
     joints and length, frame rate back to 24, empty name, zero totaldelta, and
     clears jointInfo, bounds and componentFrames lists (freeing their
     allocations). Original quirks: ref_count, numAnimatedComponents and
     baseFrame list are not reset/cleared here (baseFrame is overwritten on
     next LoadAnim). Called by destructor, Reload and before parsing a newly
     loaded file; affects memory and reloaded animation data only.
[RU] idMD5Anim::Free: сбрасывает анимацию в пустое состояние: ноль кадров,
     суставов и длины, частота снова 24, пустое имя, нулевой totaldelta, очищает
     списки jointInfo, bounds и componentFrames (освобождая их память).
     Особенности оригинала: ref_count, numAnimatedComponents и список baseFrame
     здесь не сбрасываются/не очищаются (baseFrame перезапишется при следующем
     LoadAnim). Вызывается деструктором, Reload и перед разбором нового файла;
     влияет только на память и перезагружаемые данные анимации.
================
*/
void idMD5Anim::Free( void ) {
	// [EN] Reset frame count to zero. / [RU] Сбросить число кадров в ноль.
	numFrames	= 0;
	// [EN] Reset joint count to zero. / [RU] Сбросить число суставов в ноль.
	numJoints	= 0;
	// [EN] Restore default frame rate 24 fps. / [RU] Вернуть частоту кадров по умолчанию 24 fps.
	frameRate	= 24;
	// [EN] Reset animation length in milliseconds to zero. / [RU] Сбросить длительность анимации в мс в ноль.
	animLength	= 0;
	// [EN] Clear stored resource name/filename. / [RU] Очистить сохранённое имя/файл ресурса.
	name		= "";

	// [EN] Clear root movement delta vector. / [RU] Очистить вектор смещения корня.
	totaldelta.Zero();

	// [EN] Clear/free per-joint animation info list (names, parents, animBits, component offsets). / [RU] Очистить/освободить список информации суставов (имена, родители, animBits, смещения компонент).
	jointInfo.Clear();
	// [EN] Clear/free per-frame bounding boxes list. / [RU] Очистить/освободить список ограничивающих боксов по кадрам.
	bounds.Clear();
	// [EN] Clear/free flat array of animated scalar component values. / [RU] Очистить/освободить плоский массив значений анимированных компонент.
	componentFrames.Clear();
}

/*
====================
idMD5Anim::NumFrames
====================
*/
/*
================
[EN] idMD5Anim::NumFrames: returns the number of frames stored in this
     animation (used for frame lookup, timing and bounds loops). Read-only
     accessor, no gameplay side effects.
[RU] idMD5Anim::NumFrames: возвращает число кадров анимации (используется для
     поиска кадров, тайминга и циклов по границам). Read-only аксессор, без
     побочных эффектов на геймплей.
@return [EN] Frame count / [RU] Число кадров
================
*/
int	idMD5Anim::NumFrames( void ) const {
	// [EN] Return stored frame count. / [RU] Вернуть сохранённое число кадров.
	return numFrames;
}

/*
====================
idMD5Anim::NumJoints
====================
*/
/*
================
[EN] idMD5Anim::NumJoints: returns the number of skeleton joints described by
     this animation (must match the model's joint count; checked elsewhere by
     CheckModelHierarchy). Read-only accessor.
[RU] idMD5Anim::NumJoints: возвращает число суставов скелета в анимации
     (должно совпадать с числом суставов модели; проверяется в
     CheckModelHierarchy). Read-only аксессор.
@return [EN] Joint count / [RU] Число суставов
================
*/
int	idMD5Anim::NumJoints( void ) const {
	// [EN] Return stored joint count. / [RU] Вернуть сохранённое число суставов.
	return numJoints;
}

/*
====================
idMD5Anim::Length
====================
*/
/*
================
[EN] idMD5Anim::Length: returns animation duration in milliseconds computed
     from frame count and frame rate (see LoadAnim). Used by idAnim/idAnimBlend
     for playback timing, looping and frame selection; read-only.
[RU] idMD5Anim::Length: возвращает длительность анимации в миллисекундах,
     вычисленную по числу кадров и частоте (см. LoadAnim). Используется
     idAnim/idAnimBlend для тайминга воспроизведения, циклов и выбора кадров;
     read-only.
@return [EN] Length in milliseconds / [RU] Длительность в миллисекундах
================
*/
int idMD5Anim::Length( void ) const {
	// [EN] Return stored animation length. / [RU] Вернуть сохранённую длительность анимации.
	return animLength;
}

/*
=====================
idMD5Anim::TotalMovementDelta
=====================
*/
/*
================
[EN] idMD5Anim::TotalMovementDelta: returns the total root displacement vector
     accumulated over one full animation cycle (extracted from animated root
     translation components in LoadAnim). Used by movement/ragdoll code to move
     an entity according to animation root motion; returns a const reference
     to internal data.
[RU] idMD5Anim::TotalMovementDelta: возвращает суммарный вектор смещения корня
     за один полный цикл анимации (выделен из анимированных компонент
     трансляции корня в LoadAnim). Используется кодом движения/ragdoll для
     перемещения сущности по движению корня; возвращает const-ссылку на
     внутренние данные.
@return [EN] Total root delta vector / [RU] Суммарный вектор смещения корня
================
*/
const idVec3 &idMD5Anim::TotalMovementDelta( void ) const {
	// [EN] Return stored root delta vector by reference. / [RU] Вернуть сохранённый вектор смещения корня по ссылке.
	return totaldelta;
}

/*
=====================
idMD5Anim::TotalMovementDelta
=====================
*/
/*
================
[EN] idMD5Anim::Name: returns the animation resource name/filename string
     stored when LoadAnim succeeded. Note: the original banner above mistakenly
     says "TotalMovementDelta" (copy-paste), but the function returns `name`.
     Used in console/list output and model-animation diagnostics; const
     pointer to internal idStr buffer.
[RU] idMD5Anim::Name: возвращает строку имени/файла ресурса анимации,
     сохранённую при успешном LoadAnim. Примечание: оригинальный баннер выше
     ошибочно говорит "TotalMovementDelta" (копипаста), но функция возвращает
     `name`. Используется в консольном выводе/списках и диагностике анимаций;
     const-указатель на внутренний буфер idStr.
@return [EN] Animation name/filename / [RU] Имя/файл анимации
================
*/
const char *idMD5Anim::Name( void ) const {
	// [EN] Return C-string pointer of stored name. / [RU] Вернуть C-строку сохранённого имени.
	return name;
}

/*
====================
idMD5Anim::Reload
====================
*/
/*
================
[EN] idMD5Anim::Reload: reloads this animation from disk using its currently
     stored name/filename. Copies name to local filename, calls Free() to clear
     old data, then LoadAnim(filename) to parse the file again. Returns false
     if File load/parse fails; on failure data remains freed. Used by
     idAnimManager::ReloadAnims / animation reload commands so developers can
     edit .md5anim files and see changes; affects animation playback after
     reload but not savegames directly.
[RU] idMD5Anim::Reload: перезагружает анимацию с диска по текущему
     сохранённому имени/файлу. Копирует имя в локальный filename, вызывает
     Free() для сброса старых данных, затем LoadAnim(filename) для повторного
     разбора файла. Возвращает false при ошибке загрузки/разбора; при ошибке
     данные остаются очищенными. Используется в ReloadAnims / командах
     перезагрузки анимаций, чтобы разработчик мог править .md5anim и видеть
     изменения; влияет на воспроизведение после перезагрузки, но не на
     сохранения напрямую.
@return [EN] true if reloaded successfully / [RU] true при успешной перезагрузке
================
*/
bool idMD5Anim::Reload( void ) {
	// [EN] Local string: copy of stored name kept across Free() and passed to LoadAnim. / [RU] Локальная строка: копия сохранённого имени, переживающая Free() и передаваемая в LoadAnim.
	idStr filename;

	// [EN] Save current animation filename before clearing the object. / [RU] Сохранить текущее имя файла анимации перед очисткой объекта.
	filename = name;
	// [EN] Clear old animation data (Free resets name/counts and clears arrays). / [RU] Очистить старые данные анимации (Free сбрасывает имя/счётчики и очищает массивы).
	Free();

	// [EN] Parse the file again and return success status. / [RU] Заново разобрать файл и вернуть статус успеха.
	return LoadAnim( filename );
}

/*
====================
idMD5Anim::Allocated
====================
*/
/*
================
[EN] idMD5Anim::Allocated: estimates dynamic memory owned by this animation as
     the sum of allocated capacity of bounds, jointInfo, componentFrames and
     name strings/lists. Used by diagnostics/memory listing. Original quirk:
     baseFrame.Allocated() (and any other dynamic fields) is not included in
     this sum, matching original accounting. Does not include sizeof(*this).
[RU] idMD5Anim::Allocated: оценивает динамическую память анимации как сумму
     выделенной ёмкости bounds, jointInfo, componentFrames и строки/списков
     name. Используется диагностикой/списком памяти. Особенность оригинала:
     baseFrame.Allocated() (и прочие динамические поля) в сумму не входят, как
     в оригинальном учёте. Не включает sizeof(*this).
@return [EN] Allocated dynamic bytes / [RU] Выделенные динамические байты
================
*/
size_t idMD5Anim::Allocated( void ) const {
	// [EN] Local size_t: sum dynamic allocations of bounds, jointInfo, componentFrames and name (baseFrame omitted in original). / [RU] Локальный size_t: сумма динамических выделений bounds, jointInfo, componentFrames и name (baseFrame в оригинале не учтён).
	size_t	size = bounds.Allocated() + jointInfo.Allocated() + componentFrames.Allocated() + name.Allocated();
	// [EN] Return total allocated bytes estimate. / [RU] Вернуть оценку выделенных байт.
	return size;
}

/*
====================
idMD5Anim::LoadAnim
====================
*/
/*
================
[EN] idMD5Anim::LoadAnim: parses an MD5 animation file (.md5anim) into this
     object and returns true on success, false if file can't be loaded (parse
     errors call parser.Error, usually fatal/abort). Uses an idLexer configured
     for path names, no string escape processing and no string concatenation.
     Format parsed:
       - "MD5Version <version>" must equal MD5_VERSION, "commandline" token
         skipped;
       - "numFrames" (>0), "numJoints" (>0), "frameRate" (>=0 in original,
         so 0 passes but would divide by zero in animLength calculation!),
         "numAnimatedComponents" (0..numJoints*6);
       - "hierarchy { name parent animBits firstComponent ... }": names are
         interned via animationLib.JointIndex; parent index must be < current
         joint and only joint 0 may have parent -1 (single root); animBits may
         only use 6 low bits (TX,TY,TZ,QX,QY,QZ); firstComponent must be in
         0..numAnimatedComponents-1 when there are animated components;
       - "bounds { <min> <max> ... }" parsed as 3 floats per corner per frame;
       - "baseframe { <tx ty tz> <qx qy qz> ... }": compact quaternions
         (idCQuat) converted to full idQuat via CalcW;
       - "frame <num> { <numAnimatedComponents floats> ... }" repeated
         numFrames times, stored flat frame-major in componentFrames; frame
         number must equal loop index i.
     Then computes root movement: if numAnimatedComponents == 0 totaldelta is
     zero; otherwise walks root joint (joint 0) animated TX/TY/TZ components:
     subtracts baseFrame[0].t component from every frame value and sets
     totaldelta component to the last frame's normalized value (root motion
     over the clip), zeroing baseFrame[0].t at the end. Finally animLength =
     ((numFrames - 1) * 1000 + frameRate - 1) / frameRate, intentionally not
     counting the last frame to avoid a 1-frame pause at the end. Affects all
     skeleton poses, root motion and timing for anything playing this anim.
[RU] idMD5Anim::LoadAnim: разбирает файл MD5-анимации (.md5anim) в объект и
     возвращает true при успехе, false если файл не загрузился (ошибки разбора
     вызывают parser.Error, обычно фатально/останавливают игру). Использует
     idLexer с разрешёнными путями, без обработки escape-последовательностей и
     склейки строк. Формат:
       - "MD5Version <версия>" должна равняться MD5_VERSION, токен
         "commandline" пропускается;
       - "numFrames" (>0), "numJoints" (>0), "frameRate" (в оригинале >=0,
         поэтому 0 проходит проверку, но даст деление на ноль в расчёте
         animLength!), "numAnimatedComponents" (0..numJoints*6);
       - "hierarchy { имя родитель animBits firstComponent ... }": имена
         интернируются через animationLib.JointIndex; индекс родителя меньше
         текущего сустава, и только сустав 0 может иметь родителя -1 (один
         корень); animBits использует только 6 младших бит (TX,TY,TZ,QX,QY,QZ);
         firstComponent в 0..numAnimatedComponents-1 при наличии компонент;
       - "bounds { <min> <max> ... }" — по 3 float на угол на кадр;
       - "baseframe { <tx ty tz> <qx qy qz> ... }": компактные кватернионы
         (idCQuat) преобразуются в полный idQuat через CalcW;
       - "frame <номер> { <numAnimatedComponents float> ... }" numFrames раз,
         хранится плоско покадрово в componentFrames; номер кадра должен
         совпадать с индексом i.
     Затем считается движение корня: при numAnimatedComponents == 0 totaldelta
     нулевой; иначе для компонент TX/TY/TZ корневого сустава (сустав 0) из
     каждого кадра вычитается соответствующая компонента baseFrame[0].t, а в
     totaldelta пишется нормализованное значение последнего кадра (смещение
     корня за клип); в конце baseFrame[0].t обнуляется. Длительность:
     animLength = ((numFrames - 1) * 1000 + frameRate - 1) / frameRate,
     последний кадр намеренно не считается, чтобы не было паузы в 1 кадр в
     конце. Влияет на все позы скелета, движение корня и тайминг анимации.
@param filename [EN] Path/name of .md5anim file to load / [RU] Путь/имя файла .md5anim для загрузки
@return [EN] true on successful parse, false if file could not be opened / [RU] true при успешном разборе, false если файл не открылся
================
*/
bool idMD5Anim::LoadAnim( const char *filename ) {
	// [EN] Local variable: MD5 version number parsed from the file header. / [RU] Локальная переменная: номер версии MD5 из заголовка файла.
	int		version;
	// [EN] Local lexer for the .md5anim text with path names allowed, no string escapes and no string concatenation. / [RU] Локальный лексер текста .md5anim: разрешены пути, без escape-строк и склейки строк.
	idLexer	parser( LEXFL_ALLOWPATHNAMES | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	// [EN] Local token: receives individual hierarchy names/commandline token. / [RU] Локальный токен: принимает отдельные имена иерархии/токен commandline.
	idToken	token;
	// [EN] Local loop counters i and j (frames/joints/components). / [RU] Локальные счётчики цикла i и j (кадры/суставы/компоненты).
	int		i, j;
	// [EN] Local integer: parsed frame number during frame blocks. / [RU] Локальное целое: номер кадра при разборе блоков frame.
	int		num;

	// [EN] Load the animation text file; if opening/reading fails return false without modifying stored data. / [RU] Загрузить текстовый файл анимации; при ошибке открытия/чтения вернуть false, не меняя данные.
	if ( !parser.LoadFile( filename ) ) {
		// [EN] Report load failure to caller. / [RU] Сообщить вызывающему о неудаче загрузки.
		return false;
	}

	// [EN] Reset any previously loaded animation data before filling from new file. / [RU] Сбросить ранее загруженные данные анимации перед заполнением из нового файла.
	Free();

	// [EN] Remember the filename as this animation's resource name (for Reload/listing/diagnostics). / [RU] Запомнить имя файла как имя ресурса анимации (для Reload/списков/диагностики).
	name = filename;

	// [EN] Expect the MD5 animation version keyword (MD5_VERSION_STRING). / [RU] Ожидать ключевое слово версии MD5-анимации (MD5_VERSION_STRING).
	parser.ExpectTokenString( MD5_VERSION_STRING );
	// [EN] Parse numeric version value. / [RU] Разобрать числовое значение версии.
	version = parser.ParseInt();
	// [EN] Version must match the engine's supported MD5_VERSION. / [RU] Версия должна совпадать с поддерживаемой движком MD5_VERSION.
	if ( version != MD5_VERSION ) {
		// [EN] Fatal parse error reporting invalid version. / [RU] Фатальная ошибка разбора: неверная версия.
		parser.Error( "Invalid version %d.  Should be version %d\n", version, MD5_VERSION );
	}

	// skip the commandline
	// [EN] Existing comment "skip the commandline" above translated: expect the literal "commandline" keyword. / [RU] Перевод существующего комментария «skip the commandline» выше: ожидать ключевое слово "commandline".
	parser.ExpectTokenString( "commandline" );
	// [EN] Read and discard the commandline value token into `token` (stored only for parse side effect). / [RU] Прочитать и отбросить токен значения commandline в `token` (нужен только для продвижения парсера).
	parser.ReadToken( &token );

	// parse num frames
	// [EN] Existing comment "parse num frames" above translated: expect "numFrames" keyword. / [RU] Перевод комментария «parse num frames» выше: ожидать ключ "numFrames".
	parser.ExpectTokenString( "numFrames" );
	// [EN] Parse frame count into numFrames. / [RU] Разобрать число кадров в numFrames.
	numFrames = parser.ParseInt();
	// [EN] An animation must have at least one frame. / [RU] В анимации должен быть хотя бы один кадр.
	if ( numFrames <= 0 ) {
		// [EN] Fatal parse error for non-positive frame count. / [RU] Фатальная ошибка разбора при неположительном числе кадров.
		parser.Error( "Invalid number of frames: %d", numFrames );
	}

	// parse num joints
	// [EN] Existing comment "parse num joints" above translated: expect "numJoints" keyword. / [RU] Перевод комментария «parse num joints» выше: ожидать ключ "numJoints".
	parser.ExpectTokenString( "numJoints" );
	// [EN] Parse skeleton joint count into numJoints. / [RU] Разобрать число суставов скелета в numJoints.
	numJoints = parser.ParseInt();
	// [EN] Skeleton must have at least one joint. / [RU] В скелете должен быть хотя бы один сустав.
	if ( numJoints <= 0 ) {
		// [EN] Fatal parse error for non-positive joint count. / [RU] Фатальная ошибка разбора при неположительном числе суставов.
		parser.Error( "Invalid number of joints: %d", numJoints );
	}

	// parse frame rate
	// [EN] Existing comment "parse frame rate" above translated: expect "frameRate" keyword. / [RU] Перевод комментария «parse frame rate» выше: ожидать ключ "frameRate".
	parser.ExpectTokenString( "frameRate" );
	// [EN] Parse animation frame rate (fps) into frameRate. / [RU] Разобрать частоту кадров анимации (fps) в frameRate.
	frameRate = parser.ParseInt();
	// [EN] Original check rejects only negative rates; frameRate == 0 passes here (later dividing by zero in animLength). / [RU] Оригинальная проверка отвергает только отрицательные значения; frameRate == 0 проходит (позже деление на ноль при расчёте animLength).
	if ( frameRate < 0 ) {
		// [EN] Fatal parse error for negative frame rate. / [RU] Фатальная ошибка разбора при отрицательной частоте кадров.
		parser.Error( "Invalid frame rate: %d", frameRate );
	}

	// parse number of animated components
	// [EN] Existing comment "parse number of animated components" above translated: expect "numAnimatedComponents" keyword. / [RU] Перевод комментария «parse number of animated components» выше: ожидать ключ "numAnimatedComponents".
	parser.ExpectTokenString( "numAnimatedComponents" );
	// [EN] Parse number of animated scalar components into numAnimatedComponents. / [RU] Разобрать число анимированных скалярных компонент в numAnimatedComponents.
	numAnimatedComponents = parser.ParseInt();
	// [EN] Valid range: 0..numJoints*6 (each joint has at most 3 translation + 3 quaternion components). / [RU] Допустимый диапазон: 0..numJoints*6 (у сустава максимум 3 компоненты переноса + 3 кватерниона).
	if ( ( numAnimatedComponents < 0 ) || ( numAnimatedComponents > numJoints * 6 ) ) {
		// [EN] Fatal parse error for out-of-range component count. / [RU] Фатальная ошибка разбора при недопустимом числе компонент.
		parser.Error( "Invalid number of animated components: %d", numAnimatedComponents );
	}

	// parse the hierarchy
	// [EN] Existing comment "parse the hierarchy" above translated: prepare jointInfo list with unit granularity and numJoints entries. / [RU] Перевод комментария «parse the hierarchy» выше: подготовить список jointInfo с шагом 1 и numJoints элементами.
	jointInfo.SetGranularity( 1 );
	// [EN] Resize jointInfo to hold one entry per joint. / [RU] Выделить jointInfo по одной записи на сустав.
	jointInfo.SetNum( numJoints );
	// [EN] Expect "hierarchy" keyword. / [RU] Ожидать ключ "hierarchy".
	parser.ExpectTokenString( "hierarchy" );
	// [EN] Expect opening brace of hierarchy block. / [RU] Ожидать открывающую скобку блока hierarchy.
	parser.ExpectTokenString( "{" );
	// [EN] Loop over every joint hierarchy line. / [RU] Цикл по строкам иерархии каждого сустава.
	for( i = 0; i < numJoints; i++ ) {
		// [EN] Read the joint name token. / [RU] Прочитать токен имени сустава.
		parser.ReadToken( &token );
		// [EN] Intern joint name in the global joint table; store its stable nameIndex. / [RU] Интернировать имя сустава в глобальной таблице и сохранить стабильный nameIndex.
		jointInfo[ i ].nameIndex = animationLib.JointIndex( token );

		// parse parent num
		// [EN] Existing comment "parse parent num" above translated: parse parent joint index (-1 for root). / [RU] Перевод комментария «parse parent num» выше: разобрать индекс родительского сустава (-1 для корня).
		jointInfo[ i ].parentNum = parser.ParseInt();
		// [EN] Parent must be a previous joint (index < i); self/forward references would make a cycle/invalid hierarchy. / [RU] Родитель должен быть предыдущим суставом (индекс < i); ссылки на себя/вперёд создают цикл/неверную иерархию.
		if ( jointInfo[ i ].parentNum >= i ) {
			// [EN] Fatal error for invalid parent index. / [RU] Фатальная ошибка при недопустимом индексе родителя.
			parser.Error( "Invalid parent num: %d", jointInfo[ i ].parentNum );
		}

		// [EN] Only joint 0 (root) may have no parent (-1); any other joint with parent < 0 is rejected. / [RU] Только сустав 0 (корень) может не иметь родителя (-1); любой другой сустав с parent < 0 отклоняется.
		if ( ( i != 0 ) && ( jointInfo[ i ].parentNum < 0 ) ) {
			// [EN] Fatal error: multiple roots unsupported. / [RU] Фатальная ошибка: несколько корней не поддерживаются.
			parser.Error( "Animations may have only one root joint" );
		}

		// parse anim bits
		// [EN] Existing comment "parse anim bits" above translated: parse bitmask of which components are animated for this joint. / [RU] Перевод комментария «parse anim bits» выше: разобрать битовую маску анимируемых компонент сустава.
		jointInfo[ i ].animBits = parser.ParseInt();
		// [EN] Only 6 low bits (translation X/Y/Z + quaternion X/Y/Z) are allowed; ~63 masks higher bits. / [RU] Допустимы только 6 младших бит (перенос X/Y/Z + кватернион X/Y/Z); ~63 проверяет старшие биты.
		if ( jointInfo[ i ].animBits & ~63 ) {
			// [EN] Fatal error for unknown animation component bits. / [RU] Фатальная ошибка при неизвестных битах компонент анимации.
			parser.Error( "Invalid anim bits: %d", jointInfo[ i ].animBits );
		}

		// parse first component
		// [EN] Existing comment "parse first component" above translated: parse offset of this joint's first animated scalar in each frame block. / [RU] Перевод комментария «parse first component» выше: разобрать смещение первой анимированной скалярной компоненты сустава в блоке кадра.
		jointInfo[ i ].firstComponent = parser.ParseInt();
		// [EN] If any animated components exist, firstComponent must index inside 0..numAnimatedComponents-1. / [RU] Если анимированные компоненты есть, firstComponent должен быть в 0..numAnimatedComponents-1.
		if ( ( numAnimatedComponents > 0 ) && ( ( jointInfo[ i ].firstComponent < 0 ) || ( jointInfo[ i ].firstComponent >= numAnimatedComponents ) ) ) {
			// [EN] Fatal error for out-of-range firstComponent. / [RU] Фатальная ошибка при недопустимом firstComponent.
			parser.Error( "Invalid first component: %d", jointInfo[ i ].firstComponent );
		}
	}

	// [EN] Expect closing brace of hierarchy block. / [RU] Ожидать закрывающую скобку блока hierarchy.
	parser.ExpectTokenString( "}" );

	// parse bounds
	// [EN] Existing comment "parse bounds" above translated: expect "bounds" block. / [RU] Перевод комментария «parse bounds» выше: ожидать блок "bounds".
	parser.ExpectTokenString( "bounds" );
	// [EN] Expect opening brace of bounds block. / [RU] Ожидать открывающую скобку блока bounds.
	parser.ExpectTokenString( "{" );
	// [EN] Set bounds list granularity to 1. / [RU] Задать шаг списка bounds 1.
	bounds.SetGranularity( 1 );
	// [EN] Allocate one idBounds entry per frame. / [RU] Выделить один idBounds на кадр.
	bounds.SetNum( numFrames );
	// [EN] Loop over every frame's bounding box line. / [RU] Цикл по строке ограничивающего бокса каждого кадра.
	for( i = 0; i < numFrames; i++ ) {
		// [EN] Parse 3 floats for bounds[i][0] (minimum corner) via Parse1DMatrix. / [RU] Разобрать 3 float в bounds[i][0] (минимальный угол) через Parse1DMatrix.
		parser.Parse1DMatrix( 3, bounds[ i ][ 0 ].ToFloatPtr() );
		// [EN] Parse 3 floats for bounds[i][1] (maximum corner). / [RU] Разобрать 3 float в bounds[i][1] (максимальный угол).
		parser.Parse1DMatrix( 3, bounds[ i ][ 1 ].ToFloatPtr() );
	}
	// [EN] Expect closing brace of bounds block. / [RU] Ожидать закрывающую скобку блока bounds.
	parser.ExpectTokenString( "}" );

	// parse base frame
	// [EN] Existing comment "parse base frame" above translated: prepare baseFrame list (unit granularity, one entry per joint). / [RU] Перевод комментария «parse base frame» выше: подготовить список baseFrame (шаг 1, по записи на сустав).
	baseFrame.SetGranularity( 1 );
	// [EN] Allocate numJoints base-pose joint quaternion/translation entries. / [RU] Выделить numJoints записей базовой позы (кватернион+перенос) по суставам.
	baseFrame.SetNum( numJoints );
	// [EN] Expect "baseframe" keyword. / [RU] Ожидать ключ "baseframe".
	parser.ExpectTokenString( "baseframe" );
	// [EN] Expect opening brace of baseframe block. / [RU] Ожидать открывающую скобку блока baseframe.
	parser.ExpectTokenString( "{" );
	// [EN] Loop over all joints' base pose lines. / [RU] Цикл по строкам базовой позы всех суставов.
	for( i = 0; i < numJoints; i++ ) {
		// [EN] Local compact quaternion (x,y,z only; w calculated later). / [RU] Локальный компактный кватернион (только x,y,z; w вычисляется позже).
		idCQuat q;
		// [EN] Parse 3 floats translation into baseFrame[i].t. / [RU] Разобрать 3 float переноса в baseFrame[i].t.
		parser.Parse1DMatrix( 3, baseFrame[ i ].t.ToFloatPtr() );
		// [EN] Parse 3 quaternion components into compact idCQuat q (original line has a commented-out direct-to-joint alternative). / [RU] Разобрать 3 компоненты кватерниона в компактный idCQuat q (в оригинале есть закомментированная альтернатива с прямой записью в сустав).
		parser.Parse1DMatrix( 3, q.ToFloatPtr() );//baseFrame[ i ].q.ToFloatPtr() );
		// [EN] Convert compact quaternion to full idQuat (calculates w) and store in baseFrame[i].q. / [RU] Преобразовать компактный кватернион в полный idQuat (вычисляет w) и сохранить в baseFrame[i].q.
		baseFrame[ i ].q = q.ToQuat();//.w = baseFrame[ i ].q.CalcW();
	}
	// [EN] Expect closing brace of baseframe block. / [RU] Ожидать закрывающую скобку блока baseframe.
	parser.ExpectTokenString( "}" );

	// parse frames
	// [EN] Existing comment "parse frames" above translated: prepare flat componentFrames list (granularity 1). / [RU] Перевод комментария «parse frames» выше: подготовить плоский список componentFrames (шаг 1).
	componentFrames.SetGranularity( 1 );
	// [EN] Allocate numAnimatedComponents * numFrames float slots (frame-major layout). / [RU] Выделить numAnimatedComponents * numFrames слотов float (покадровая раскладка).
	componentFrames.SetNum( numAnimatedComponents * numFrames );

	// [EN] Local pointer: current write cursor into flat componentFrames array. / [RU] Локальный указатель: текущая позиция записи в плоском массиве componentFrames.
	float *componentPtr = componentFrames.Ptr();
	// [EN] Loop over all frame blocks. / [RU] Цикл по всем блокам кадров.
	for( i = 0; i < numFrames; i++ ) {
		// [EN] Expect "frame" keyword before frame index. / [RU] Ожидать ключ "frame" перед номером кадра.
		parser.ExpectTokenString( "frame" );
		// [EN] Parse frame number into num. / [RU] Разобрать номер кадра в num.
		num = parser.ParseInt();
		// [EN] Frame number must equal sequential loop index i (no gaps/reordering). / [RU] Номер кадра должен совпадать с последовательным индексом i (без пропусков/перестановок).
		if ( num != i ) {
			// [EN] Fatal error expected frame number. / [RU] Фатальная ошибка: ожидался другой номер кадра.
			parser.Error( "Expected frame number %d", i );
		}
		// [EN] Expect opening brace of frame values. / [RU] Ожидать открывающую скобку значений кадра.
		parser.ExpectTokenString( "{" );

		// [EN] For each animated component slot j, advance write cursor componentPtr. / [RU] Для каждого слота анимированной компоненты j продвигать курсор записи componentPtr.
		for( j = 0; j < numAnimatedComponents; j++, componentPtr++ ) {
			// [EN] Parse next float component value into flat array at cursor. / [RU] Разобрать следующее значение float в плоский массив по курсору.
			*componentPtr = parser.ParseFloat();
		}

		// [EN] Expect closing brace of frame block. / [RU] Ожидать закрывающую скобку блока frame.
		parser.ExpectTokenString( "}" );
	}

	// get total move delta
	// [EN] Existing comment "get total move delta" above translated: if no animated components, root movement delta stays zero. / [RU] Перевод комментария «get total move delta» выше: при отсутствии анимированных компонент смещение корня остаётся нулевым.
	if ( !numAnimatedComponents ) {
		// [EN] No component tracks: zero total root delta. / [RU] Нет дорожек компонент: нулевое суммарное смещение корня.
		totaldelta.Zero();
	// [EN] Otherwise extract root translation delta from animated TX/TY/TZ components of joint 0. / [RU] Иначе выделить смещение корня из анимированных компонент TX/TY/TZ сустава 0.
	} else {
		// [EN] Start at the first frame's first animated component of root joint 0. / [RU] Начать с первой анимированной компоненты корневого сустава 0 в первом кадре.
		componentPtr = &componentFrames[ jointInfo[ 0 ].firstComponent ];
		// [EN] Root joint X translation is animated? (ANIM_TX bit). / [RU] Анимирован ли перенос корня по X? (бит ANIM_TX).
		if ( jointInfo[ 0 ].animBits & ANIM_TX ) {
			// [EN] Normalize every frame's root X by subtracting baseFrame[0].t.x so values are relative offsets. / [RU] Нормализовать X корня каждого кадра, вычитая baseFrame[0].t.x, чтобы значения стали относительными смещениями.
			for( i = 0; i < numFrames; i++ ) {
				// [EN] Access this frame's TX component at stride numAnimatedComponents and subtract base X. / [RU] Обратиться к компоненте TX этого кадра с шагом numAnimatedComponents и вычесть базовый X.
				componentPtr[ numAnimatedComponents * i ] -= baseFrame[ 0 ].t.x;
			}
			// [EN] Total X movement of the clip = normalized root X offset in the last frame. / [RU] Полное смещение X за клип = нормализованное смещение X корня в последнем кадре.
			totaldelta.x = componentPtr[ numAnimatedComponents * ( numFrames - 1 ) ];
			// [EN] Advance cursor to next animated root component (Y if present). / [RU] Продвинуть курсор к следующей анимированной компоненте корня (Y при наличии).
			componentPtr++;
		// [EN] Root X translation is not animated: total X delta is zero and cursor does not advance. / [RU] Перенос корня по X не анимирован: суммарный X равен нулю, курсор не сдвигается.
		} else {
			// [EN] No animated X component -> zero totaldelta.x. / [RU] Нет анимированной X-компоненты -> totaldelta.x = 0.
			totaldelta.x = 0.0f;
		}
		// [EN] Root joint Y translation is animated (ANIM_TY)? / [RU] Анимирован ли перенос корня по Y (ANIM_TY)?
		if ( jointInfo[ 0 ].animBits & ANIM_TY ) {
			// [EN] Loop over frames to normalize Y. / [RU] Цикл по кадрам для нормализации Y.
			for( i = 0; i < numFrames; i++ ) {
				// [EN] Subtract baseFrame[0].t.y from every frame's root TY component. / [RU] Вычесть baseFrame[0].t.y из компоненты TY корня каждого кадра.
				componentPtr[ numAnimatedComponents * i ] -= baseFrame[ 0 ].t.y;
			}
			// [EN] Total Y movement = normalized last-frame root Y. / [RU] Полное смещение Y = нормализованный Y корня последнего кадра.
			totaldelta.y = componentPtr[ numAnimatedComponents * ( numFrames - 1 ) ];
			// [EN] Advance cursor to next animated root component (Z if present). / [RU] Продвинуть курсор к следующей анимированной компоненте корня (Z при наличии).
			componentPtr++;
		// [EN] Y not animated: totaldelta.y = 0, cursor unchanged. / [RU] Y не анимирован: totaldelta.y = 0, курсор без изменений.
		} else {
			// [EN] Zero total Y delta. / [RU] Нулевое суммарное смещение Y.
			totaldelta.y = 0.0f;
		}
		// [EN] Root joint Z translation is animated (ANIM_TZ)? / [RU] Анимирован ли перенос корня по Z (ANIM_TZ)?
		if ( jointInfo[ 0 ].animBits & ANIM_TZ ) {
			// [EN] Loop over frames to normalize Z. / [RU] Цикл по кадрам для нормализации Z.
			for( i = 0; i < numFrames; i++ ) {
				// [EN] Subtract baseFrame[0].t.z from every frame's root TZ component. / [RU] Вычесть baseFrame[0].t.z из компоненты TZ корня каждого кадра.
				componentPtr[ numAnimatedComponents * i ] -= baseFrame[ 0 ].t.z;
			}
			// [EN] Total Z movement = normalized last-frame root Z. / [RU] Полное смещение Z = нормализованный Z корня последнего кадра.
			totaldelta.z = componentPtr[ numAnimatedComponents * ( numFrames - 1 ) ];
		// [EN] Z not animated: totaldelta.z = 0. / [RU] Z не анимирован: totaldelta.z = 0.
		} else {
			// [EN] Zero total Z delta. / [RU] Нулевое суммарное смещение Z.
			totaldelta.z = 0.0f;
		}
	}
	// [EN] Root base translation is zeroed after extracting deltas: root animation now stores offsets relative to zero. / [RU] Базовый перенос корня обнуляется после выделения дельт: анимация корня хранит смещения относительно нуля.
	baseFrame[ 0 ].t.Zero();

	// we don't count last frame because it would cause a 1 frame pause at the end
	// [EN] Existing comment "we don't count last frame because it would cause a 1 frame pause at the end" above translated: duration = ceil((numFrames-1)*1000/frameRate) milliseconds using integer arithmetic (+frameRate-1); note frameRate==0 would divide by zero. / [RU] Перевод комментария «we don't count last frame...» выше: длительность = ceil((numFrames-1)*1000/frameRate) мс целочисленной арифметикой (+frameRate-1); при frameRate==0 будет деление на ноль.
	animLength = ( ( numFrames - 1 ) * 1000 + frameRate - 1 ) / frameRate;

	// done
	// [EN] Parsing completed successfully; caller owns populated idMD5Anim data. / [RU] Разбор успешно завершён; данные idMD5Anim заполнены.
	return true;
}

/*
====================
idMD5Anim::IncreaseRefs
====================
*/
/*
================
[EN] idMD5Anim::IncreaseRefs: increments this animation's reference count
     (mutable ref_count) when an idAnim starts referencing it. Reference count
     tells idAnimManager::FlushUnusedAnims whether the cached animation is still
     used and must stay loaded; affects when animation memory can be freed, not
     animation playback itself.
[RU] idMD5Anim::IncreaseRefs: увеличивает счётчик ссылок анимации (mutable
     ref_count), когда idAnim начинает на неё ссылаться. По счётчику
     idAnimManager::FlushUnusedAnims решает, используется ли кэшированная
     анимация и должна ли оставаться загруженной; влияет на освобождение памяти
     анимаций, не на само воспроизведение.
================
*/
void idMD5Anim::IncreaseRefs( void ) const {
	// [EN] Increment reference count. / [RU] Увеличить счётчик ссылок.
	ref_count++;
}

/*
====================
idMD5Anim::DecreaseRefs
====================
*/
/*
================
[EN] idMD5Anim::DecreaseRefs: decrements this animation's reference count when
     an idAnim stops referencing it. When count reaches <= 0 the animation is
     eligible for deletion by idAnimManager::FlushUnusedAnims; affects lifetime
     of animation data/memory, not current pose math.
[RU] idMD5Anim::DecreaseRefs: уменьшает счётчик ссылок анимации, когда idAnim
     прекращает на неё ссылаться. При значении <= 0 анимацию можно удалить в
     idAnimManager::FlushUnusedAnims; влияет на время жизни данных/памяти
     анимации, а не на расчёт текущей позы.
================
*/
void idMD5Anim::DecreaseRefs( void ) const {
	// [EN] Decrement reference count. / [RU] Уменьшить счётчик ссылок.
	ref_count--;
}

/*
====================
idMD5Anim::NumRefs
====================
*/
/*
================
[EN] idMD5Anim::NumRefs: returns the current reference count of this animation
     (number of idAnim owners). Used by idAnimManager::FlushUnusedAnims and
     console diagnostics; read-only.
[RU] idMD5Anim::NumRefs: возвращает текущий счётчик ссылок анимации (число
     владельцев idAnim). Используется idAnimManager::FlushUnusedAnims и
     диагностикой; read-only.
@return [EN] Reference count / [RU] Счётчик ссылок
================
*/
int idMD5Anim::NumRefs( void ) const {
	// [EN] Return reference count. / [RU] Вернуть счётчик ссылок.
	return ref_count;
}

/*
====================
idMD5Anim::GetFrameBlend
====================
*/
/*
================
[EN] idMD5Anim::GetFrameBlend: builds a frameBlend_t for a single 1-based
     animation frame without interpolation. Sets cycleCount=0, backlerp=0,
     frontlerp=1; converts framenum from 1-based to 0-based and clamps below 0
     to 0 and at/above numFrames to numFrames-1; then sets both frame1 and
     frame2 to that clamped index (same frame sampled twice, pure frame pose).
     Original quirk: assumes numFrames > 0 (with 0 frames clamps to -1). Used by
     frame-by-frame/debug or fixed-frame sampling; affects visible pose only.
[RU] idMD5Anim::GetFrameBlend: формирует frameBlend_t для одного 1-based кадра
     анимации без интерполяции. Ставит cycleCount=0, backlerp=0, frontlerp=1;
     переводит framenum из 1-based в 0-based, ограничивая снизу 0, а на уровне
     numFrames и выше — numFrames-1; затем frame1 и frame2 равны этому индексу
     (один кадр дважды, чистая поза кадра). Особенность оригинала: предполагает
     numFrames > 0 (при 0 кадрах получается -1). Используется для покадровой/
     отладочной/фиксированной выборки; влияет только на видимую позу.
@param framenum [EN] 1-based frame number to sample / [RU] номер кадра с 1 для выборки
@param frame [EN] Output frame blend descriptor / [RU] выходной дескриптор смешивания кадров
================
*/
void idMD5Anim::GetFrameBlend( int framenum, frameBlend_t &frame ) const {
	// [EN] No completed cycles for a clamped single frame. / [RU] Нет завершённых циклов для одиночного кадра.
	frame.cycleCount	= 0;
	// [EN] Backlerp weight 0 (no interpolation toward frame2). / [RU] Вес backlerp 0 (без интерполяции ко frame2).
	frame.backlerp		= 0.0f;
	// [EN] Frontlerp weight 1 (use frame1 fully). / [RU] Вес frontlerp 1 (полностью использовать frame1).
	frame.frontlerp		= 1.0f;

	// frame 1 is first frame
	// [EN] Existing comment "frame 1 is first frame" above translated: convert 1-based input framenum to 0-based array index. / [RU] Перевод комментария «frame 1 is first frame» выше: перевести 1-based номер кадра в 0-based индекс массива.
	framenum--;
	// [EN] Negative (input <= 0) clamps to first frame. / [RU] Отрицательный индекс (вход <= 0) прижимается к первому кадру.
	if ( framenum < 0 ) {
		// [EN] Clamp lower bound to index 0. / [RU] Ограничить снизу индексом 0.
		framenum = 0;
	// [EN] At/after last frame? / [RU] На уровне последнего кадра или дальше?
	} else if ( framenum >= numFrames ) {
		// [EN] Clamp upper bound to last valid frame index. / [RU] Ограничить сверху последним допустимым индексом кадра.
		framenum = numFrames - 1;
	}

	// [EN] First sampled frame is clamped index. / [RU] Первый сэмплируемый кадр — ограниченный индекс.
	frame.frame1 = framenum;
	// [EN] Second sampled frame equals first (no interpolation). / [RU] Второй сэмплируемый кадр совпадает с первым (без интерполяции).
	frame.frame2 = framenum;
}

/*
====================
idMD5Anim::ConvertTimeToFrame
====================
*/
/*
================
[EN] idMD5Anim::ConvertTimeToFrame: converts animation time in ms and a cycle
     limit into frameBlend_t (frame1/frame2 indices, backlerp/frontlerp weights,
     completed cycle count). Special cases:
       - numFrames <= 1: frame1=frame2=0, backlerp=0, frontlerp=1,
         cycleCount=0;
       - time <= 0: frame1=0, frame2=1, backlerp=0, frontlerp=1,
         cycleCount=0.
     Otherwise frameTime = time * frameRate; frameNum = frameTime / 1000;
     cycleCount = frameNum / (numFrames - 1) (each cycle spans numFrames-1
     intervals). If cyclecount parameter > 0 and cycleCount >= cyclecount,
     clamps to the non-looping end: cycleCount = cyclecount-1, frame1=frame2=
     numFrames-1, weights 0/1 and returns. Otherwise interpolates inside a
     cycle: frame1 = frameNum % (numFrames-1); frame2 = frame1+1 (with a guard
     wrapping to 0 if >= numFrames, normally not triggered); backlerp = (frameTime % 1000) * 0.001f;
     frontlerp = 1 - backlerp. Determines which two keyframes are blended and
     how much root delta for cycleCount; directly affects smoothness/timing of
     every animation in game.
[RU] idMD5Anim::ConvertTimeToFrame: переводит время анимации в мс и лимит циклов
     в frameBlend_t (индексы frame1/frame2, веса backlerp/frontlerp, число
     завершённых циклов). Особые случаи:
       - numFrames <= 1: frame1=frame2=0, backlerp=0, frontlerp=1,
         cycleCount=0;
       - time <= 0: frame1=0, frame2=1, backlerp=0, frontlerp=1,
         cycleCount=0.
     Иначе frameTime = time * frameRate; frameNum = frameTime / 1000;
     cycleCount = frameNum / (numFrames - 1) (цикл занимает numFrames-1
     интервалов). Если параметр cyclecount > 0 и cycleCount >= cyclecount,
     прижать к концу нециклической анимации: cycleCount = cyclecount-1,
     frame1=frame2=numFrames-1, веса 0/1, выход. Иначе интерполяция внутри
     цикла: frame1 = frameNum % (numFrames-1); frame2 = frame1+1 (с проверкой
     переноса в 0 при >= numFrames, обычно не срабатывает); backlerp =
     (frameTime % 1000) * 0.001f; frontlerp = 1 - backlerp. Определяет, какие
     два ключевых кадра смешиваются и сколько циклов root delta учитывать;
     напрямую влияет на плавность/тайминг всех анимаций в игре.
@param time [EN] Animation time in milliseconds / [RU] Время анимации в миллисекундах
@param cyclecount [EN] Maximum cycles (0 = loop forever; >0 stops at end) / [RU] Максимум циклов (0 = бесконечно; >0 остановка в конце)
@param frame [EN] Output frame blend descriptor / [RU] Выходной дескриптор смешивания кадров
================
*/
void idMD5Anim::ConvertTimeToFrame( int time, int cyclecount, frameBlend_t &frame ) const {
	// [EN] Local variable: time scaled by frame rate (thousandths of frame units). / [RU] Локальная переменная: время, умноженное на частоту кадров (тысячные доли кадра).
	int frameTime;
	// [EN] Local variable: integer frame counter derived from frameTime. / [RU] Локальная переменная: целый счётчик кадров из frameTime.
	int frameNum;

	// [EN] Degenerate animation with zero or one frame? / [RU] Вырожденная анимация с нулём или одним кадром?
	if ( numFrames <= 1 ) {
		// [EN] Single-frame pose: frame1 = frame 0. / [RU] Однокадровая поза: frame1 = кадр 0.
		frame.frame1		= 0;
		// [EN] frame2 also frame 0 (no interpolation). / [RU] frame2 тоже кадр 0 (без интерполяции).
		frame.frame2		= 0;
		// [EN] Zero back blend weight. / [RU] Нулевой вес обратного смешивания.
		frame.backlerp		= 0.0f;
		// [EN] Full front weight 1. / [RU] Полный передний вес 1.
		frame.frontlerp		= 1.0f;
		// [EN] No cycles. / [RU] Циклов нет.
		frame.cycleCount	= 0;
		// [EN] Return single-frame blend result. / [RU] Вернуть результат однокадрового смешивания.
		return;
	}

	// [EN] Time at/before start of animation? / [RU] Время в начале анимации или раньше?
	if ( time <= 0 ) {
		// [EN] Start pair frame1=0, frame2=1, frontlerp=1 (show frame 0). / [RU] Начальная пара frame1=0, frame2=1, frontlerp=1 (показан кадр 0).
		frame.frame1		= 0;
		// [EN] Second frame is frame 1 for potential interpolation. / [RU] Второй кадр — 1 для возможной интерполяции.
		frame.frame2		= 1;
		// [EN] No backward interpolation at time 0. / [RU] Нет обратной интерполяции при времени 0.
		frame.backlerp		= 0.0f;
		// [EN] Use frame1 fully. / [RU] Полностью использовать frame1.
		frame.frontlerp		= 1.0f;
		// [EN] Cycle counter starts at 0. / [RU] Счётчик циклов начинается с 0.
		frame.cycleCount	= 0;
		// [EN] Return start-frame blend. / [RU] Вернуть смешивание стартового кадра.
		return;
	}

	// [EN] Scale tempo: time ms * frames/sec gives frame-time in thousandths of a frame (1/1000 frame units). / [RU] Масштабировать темп: время мс * кадры/с даёт время в тысячных долях кадра.
	frameTime			= time * frameRate;
	// [EN] Integer frame number elapsed (frameTime / 1000). / [RU] Целое число прошедших кадров (frameTime / 1000).
	frameNum			= frameTime / 1000;
	// [EN] Completed cycles = frameNum / frames-per-cycle (numFrames-1 intervals). / [RU] Завершённые циклы = frameNum / кадров-в-цикле (numFrames-1 интервалов).
	frame.cycleCount	= frameNum / ( numFrames - 1 );

	// [EN] Non-looping limit requested (cyclecount > 0) and reached? / [RU] Задан лимит циклов (cyclecount > 0) и он достигнут?
	if ( ( cyclecount > 0 ) && ( frame.cycleCount >= cyclecount ) ) {
		// [EN] Clamp cycle counter to last allowed cycle (cyclecount - 1) so additive root delta does not overshoot. / [RU] Прижать счётчик к последнему разрешённому циклу (cyclecount - 1), чтобы добавка root delta не превысила предел.
		frame.cycleCount	= cyclecount - 1;
		// [EN] Freeze on the final frame of the animation. / [RU] Заморозить на последнем кадре анимации.
		frame.frame1		= numFrames - 1;
		// [EN] frame2 equals frame1 (no interpolation at end). / [RU] frame2 равен frame1 (без интерполяции в конце).
		frame.frame2		= frame.frame1;
		// [EN] Back weight 0. / [RU] Обратный вес 0.
		frame.backlerp		= 0.0f;
		// [EN] Front weight 1. / [RU] Передний вес 1.
		frame.frontlerp		= 1.0f;
		// [EN] Return clamped end pose. / [RU] Вернуть прижатую конечную позу.
		return;
	}

	// [EN] First frame index within current cycle: frameNum modulo cycle length (numFrames-1). / [RU] Индекс первого кадра в текущем цикле: frameNum по модулю длины цикла (numFrames-1).
	frame.frame1 = frameNum % ( numFrames - 1 );
	// [EN] Second frame is next frame for interpolation. / [RU] Второй кадр — следующий для интерполяции.
	frame.frame2 = frame.frame1 + 1;
	// [EN] Guard: wrap frame2 to 0 if it passed the last frame (normally frame1 <= numFrames-2 so frame2 <= numFrames-1; kept as original). / [RU] Проверка: перенести frame2 в 0 при выходе за последний кадр (обычно frame1 <= numFrames-2, поэтому frame2 <= numFrames-1; оставлено как в оригинале).
	if ( frame.frame2 >= numFrames ) {
		// [EN] Wrap second frame to 0. / [RU] Перенести второй кадр в 0.
		frame.frame2 = 0;
	}

	// [EN] Sub-frame interpolation weight = fractional milliseconds part * 0.001 (0..~1). / [RU] Дробный вес интерполяции = дробная часть миллисекунд * 0.001 (0..~1).
	frame.backlerp	= ( frameTime % 1000 ) * 0.001f;
	// [EN] Complementary front weight = 1 - backlerp. / [RU] Дополнительный передний вес = 1 - backlerp.
	frame.frontlerp	= 1.0f - frame.backlerp;
}

/*
====================
idMD5Anim::GetOrigin
====================
*/
/*
================
[EN] idMD5Anim::GetOrigin: computes interpolated root joint (joint 0) translation
     offset at animation time/cyclecount for movement tracking. Starts with
     baseFrame[0].t. If root joint has no animated translation bits
     (ANIM_TX|TY|TZ), returns base offset immediately. Otherwise converts time to
     frame pair (ConvertTimeToFrame), locates each frame's root joint component
     pointer, and for each animated axis computes
     offset.axis = frame1value * frontlerp + frame2value * backlerp (advancing
     component pointers only when corresponding bit present, matching packed
     layout TX,TY,TZ). If frame.cycleCount != 0, adds totaldelta * cycleCount
     for accumulated root movement over completed cycles. Directly determines
     how far/where animated entities move from root motion each frame; this
     method itself only computes the offset vector.
[RU] idMD5Anim::GetOrigin: вычисляет интерполированное смещение корневого
     сустава (сустав 0) в момент time/cyclecount для отслеживания движения.
     Начинает с baseFrame[0].t. Если у корня нет анимированных компонент
     переноса (ANIM_TX|TY|TZ), сразу возвращает базовое смещение. Иначе
     переводит время в пару кадров (ConvertTimeToFrame), находит указатели на
     компоненты корня в каждом кадре и для каждой анимированной оси считает
     offset.axis = значение frame1 * frontlerp + значение frame2 * backlerp
     (сдвигая указатели только при наличии бита, в порядке упаковки TX,TY,TZ).
     При frame.cycleCount != 0 добавляет totaldelta * cycleCount — накопленное
     смещение корня за завершённые циклы. Напрямую определяет, куда и как далеко
     сдвигаются анимированные сущности; сам метод только считает вектор.
@param offset [EN] Output root translation offset / [RU] Выходное смещение переноса корня
@param time [EN] Animation time in milliseconds / [RU] Время анимации в миллисекундах
@param cyclecount [EN] Cycle limit (see ConvertTimeToFrame) / [RU] Лимит циклов (см. ConvertTimeToFrame)
================
*/
void idMD5Anim::GetOrigin( idVec3 &offset, int time, int cyclecount ) const {
	// [EN] Local frame blend descriptor from ConvertTimeToFrame. / [RU] Локальный дескриптор смешивания кадров из ConvertTimeToFrame.
	frameBlend_t frame;

	// [EN] Start from base root translation from baseframe. / [RU] Начать с базового переноса корня из baseframe.
	offset = baseFrame[ 0 ].t;
	// [EN] Root has no animated translation components at all? / [RU] У корня вообще нет анимированных компонент переноса?
	if ( !( jointInfo[ 0 ].animBits & ( ANIM_TX | ANIM_TY | ANIM_TZ ) ) ) {
		// just use the baseframe
		// [EN] Existing comment "just use the baseframe" above translated: return base offset unchanged. / [RU] Перевод комментария «just use the baseframe» выше: вернуть базовое смещение без изменений.
		return;
	}

	// [EN] Determine frame pair, interpolation weights and completed cycles for this time. / [RU] Определить пару кадров, веса интерполяции и число циклов для этого времени.
	ConvertTimeToFrame( time, cyclecount, frame );

	// [EN] Pointer to root joint's first component in frame1 (offset by firstComponent). / [RU] Указатель на первую компоненту корня в frame1 (со смещением firstComponent).
	const float *componentPtr1 = &componentFrames[ numAnimatedComponents * frame.frame1 + jointInfo[ 0 ].firstComponent ];
	// [EN] Pointer to root joint's first component in frame2. / [RU] Указатель на первую компоненту корня в frame2.
	const float *componentPtr2 = &componentFrames[ numAnimatedComponents * frame.frame2 + jointInfo[ 0 ].firstComponent ];

	// [EN] X translation animated? / [RU] Перенос по X анимирован?
	if ( jointInfo[ 0 ].animBits & ANIM_TX ) {
		// [EN] Interpolate offset.x between frame1 and frame2 values using front/back lerp weights. / [RU] Интерполировать offset.x между frame1 и frame2 весами front/back lerp.
		offset.x = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
		// [EN] Advance frame1 component pointer to next component. / [RU] Сдвинуть указатель компонент frame1 к следующей компоненте.
		componentPtr1++;
		// [EN] Advance frame2 component pointer to next component. / [RU] Сдвинуть указатель компонент frame2 к следующей компоненте.
		componentPtr2++;
	}

	// [EN] Y translation animated? / [RU] Перенос по Y анимирован?
	if ( jointInfo[ 0 ].animBits & ANIM_TY ) {
		// [EN] Interpolate offset.y between frame values. / [RU] Интерполировать offset.y между кадрами.
		offset.y = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
		// [EN] Advance frame1 pointer. / [RU] Сдвинуть указатель frame1.
		componentPtr1++;
		// [EN] Advance frame2 pointer. / [RU] Сдвинуть указатель frame2.
		componentPtr2++;
	}

	// [EN] Z translation animated? / [RU] Перенос по Z анимирован?
	if ( jointInfo[ 0 ].animBits & ANIM_TZ ) {
		// [EN] Interpolate offset.z between frame values. / [RU] Интерполировать offset.z между кадрами.
		offset.z = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
	}

	// [EN] Any completed cycles to add root motion for? / [RU] Есть завершённые циклы, за которые надо добавить смещение корня?
	if ( frame.cycleCount ) {
		// [EN] Add total root displacement per cycle multiplied by completed cycle count. / [RU] Прибавить суммарное смещение корня за цикл, умноженное на число завершённых циклов.
		offset += totaldelta * ( float )frame.cycleCount;
	}
}

/*
====================
idMD5Anim::GetOriginRotation
====================
*/
/*
================
[EN] idMD5Anim::GetOriginRotation: computes interpolated root joint (joint 0)
     rotation quaternion at time/cyclecount, e.g. for attacks that turn the
     entity. Takes root animBits; if no quaternion components (QX/QY/QZ) are
     animated, returns baseFrame[0].q unchanged. Otherwise converts time to
     frame pair, locates root joint components in both frames, skips any
     animated translation slots (TX,TY,TZ), then switches on the quaternion bit
     mask (7 nonzero combinations): copies animated x/y/z components from the
     two frames' packed component arrays (in x,y,z bit order), fills missing
     components from baseFrame[0].q, computes quaternion w via CalcW() for both
     q1 and q2, and slerps rotation = q1 -> q2 by frame.backlerp. Affects
     turning/rotating attacks and direction of animated entities; method only
     returns the orientation.
[RU] idMD5Anim::GetOriginRotation: вычисляет интерполированный кватернион
     поворота корневого сустава (сустав 0) в момент time/cyclecount, например
     для атак с разворотом сущности. Берёт animBits корня; если ни одна
     кватернионная компонента (QX/QY/QZ) не анимирована, возвращает
     baseFrame[0].q без изменений. Иначе переводит время в пару кадров, находит
     компоненты корня в обоих кадрах, пропускает анимированные слоты переноса
     (TX,TY,TZ), затем switch по маске кватернионных бит (7 ненулевых
     комбинаций): берёт анимированные x/y/z из упакованных массивов обоих
     кадров (в порядке бит x,y,z), недостающие компоненты — из baseFrame[0].q,
     вычисляет w через CalcW() для q1 и q2 и делает
     rotation.Slerp(q1, q2, frame.backlerp). Влияет на разворот/поворот при
     атаках и направление анимированных сущностей; метод только возвращает
     ориентацию.
@param rotation [EN] Output root rotation quaternion / [RU] Выходной кватернион поворота корня
@param time [EN] Animation time in milliseconds / [RU] Время анимации в миллисекундах
@param cyclecount [EN] Cycle limit / [RU] Лимит циклов
================
*/
void idMD5Anim::GetOriginRotation( idQuat &rotation, int time, int cyclecount ) const {
	// [EN] Local frame blend descriptor from time conversion. / [RU] Локальный дескриптор смешивания кадров из перевода времени.
	frameBlend_t	frame;
	// [EN] Local variable: copy of root joint animBits bitmask. / [RU] Локальная переменная: копия битовой маски animBits корневого сустава.
	int				animBits;

	// [EN] Read root joint animation bits. / [RU] Прочитать биты анимации корневого сустава.
	animBits = jointInfo[ 0 ].animBits;
	// [EN] No quaternion components animated on root (only translation or nothing)? / [RU] На корне не анимированы кватернионные компоненты (только перенос или ничего)?
	if ( !( animBits & ( ANIM_QX | ANIM_QY | ANIM_QZ ) ) ) {
		// just use the baseframe
		// [EN] Existing comment "just use the baseframe" above translated: return base root rotation unchanged. / [RU] Перевод комментария «just use the baseframe» выше: вернуть базовый поворот корня без изменений.
		rotation = baseFrame[ 0 ].q;
		// [EN] Return base rotation. / [RU] Вернуть базовый поворот.
		return;
	}

	// [EN] Compute frame pair/weights/cycles for requested time. / [RU] Вычислить пару кадров/веса/циклы для запрошенного времени.
	ConvertTimeToFrame( time, cyclecount, frame );

	// [EN] Pointer to root joint's first component in frame1. / [RU] Указатель на первую компоненту корня в frame1.
	const float	*jointframe1 = &componentFrames[ numAnimatedComponents * frame.frame1 + jointInfo[ 0 ].firstComponent ];
	// [EN] Pointer to root joint's first component in frame2. / [RU] Указатель на первую компоненту корня в frame2.
	const float	*jointframe2 = &componentFrames[ numAnimatedComponents * frame.frame2 + jointInfo[ 0 ].firstComponent ];

	// [EN] Skip animated root translation X slot in both frame pointers (packed component order). / [RU] Пропустить слот переноса X корня в обоих кадрах (порядок упакованных компонент).
	if ( animBits & ANIM_TX ) {
		// [EN] Advance frame1 pointer past T. x. / [RU] Сдвинуть указатель frame1 мимо T.x.
		jointframe1++;
		// [EN] Advance frame2 pointer past T. x. / [RU] Сдвинуть указатель frame2 мимо T.x.
		jointframe2++;
	}

	// [EN] Skip animated root translation Y slot. / [RU] Пропустить слот переноса Y корня.
	if ( animBits & ANIM_TY ) {
		// [EN] Advance frame1 pointer past T. y. / [RU] Сдвинуть указатель frame1 мимо T.y.
		jointframe1++;
		// [EN] Advance frame2 pointer past T. y. / [RU] Сдвинуть указатель frame2 мимо T.y.
		jointframe2++;
	}

	// [EN] Skip animated root translation Z slot. / [RU] Пропустить слот переноса Z корня.
	if ( animBits & ANIM_TZ ) {
		// [EN] Advance frame1 pointer past T. z. / [RU] Сдвинуть указатель frame1 мимо T.z.
		jointframe1++;
		// [EN] Advance frame2 pointer past T. z. / [RU] Сдвинуть указатель frame2 мимо T.z.
		jointframe2++;
	}

	// [EN] Local quaternion for frame1 sampled root rotation. / [RU] Локальный кватернион поворота корня из frame1.
	idQuat q1;
	// [EN] Local quaternion for frame2 sampled root rotation. / [RU] Локальный кватернион поворота корня из frame2.
	idQuat q2;

	// [EN] Dispatch on which quaternion components (QX/QY/QZ) are animated; each case builds q1/q2 from packed values and base quaternion. / [RU] Ветвление по анимированным компонентам кватерниона (QX/QY/QZ); каждый case собирает q1/q2 из упакованных значений и базового кватерниона.
	switch( animBits & (ANIM_QX|ANIM_QY|ANIM_QZ) ) {
		// [EN] Only QX animated: x comes from both frames' jointframe[0]; y,z copied from baseFrame[0].q; w computed via CalcW for both quaternions. / [RU] Анимирован только QX: x из jointframe[0] обоих кадров; y,z из baseFrame[0].q; w вычисляется CalcW для обоих кватернионов.
		case ANIM_QX:
			// [EN] Sample q1.x from jointframe1[0] (packed keyframe component). / [RU] Взять q1.x из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.x = jointframe1[0];
			// [EN] Sample q2.x from jointframe2[0] (packed keyframe component). / [RU] Взять q2.x из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.x = jointframe2[0];
			// [EN] Keep base root quaternion component y in q1.y. / [RU] Оставить базовую компоненту y кватерниона корня в q1.y.
			q1.y = baseFrame[ 0 ].q.y;
			// [EN] Mirror q1.y into q2.y so both frames keep the base component. / [RU] Скопировать q1.y в q2.y, чтобы оба кадра сохранили базовую компоненту.
			q2.y = q1.y;
			// [EN] Keep base root quaternion component z in q1.z. / [RU] Оставить базовую компоненту z кватерниона корня в q1.z.
			q1.z = baseFrame[ 0 ].q.z;
			// [EN] Mirror q1.z into q2.z so both frames keep the base component. / [RU] Скопировать q1.z в q2.z, чтобы оба кадра сохранили базовую компоненту.
			q2.z = q1.z;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] Only QY animated: y from both frames' jointframe[0]; x,z from base quaternion; w via CalcW. / [RU] Анимирован только QY: y из jointframe[0] обоих кадров; x,z из базового кватерниона; w через CalcW.
		case ANIM_QY:
			// [EN] Sample q1.y from jointframe1[0] (packed keyframe component). / [RU] Взять q1.y из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.y = jointframe1[0];
			// [EN] Sample q2.y from jointframe2[0] (packed keyframe component). / [RU] Взять q2.y из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.y = jointframe2[0];
			// [EN] Keep base root quaternion component x in q1.x. / [RU] Оставить базовую компоненту x кватерниона корня в q1.x.
			q1.x = baseFrame[ 0 ].q.x;
			// [EN] Mirror q1.x into q2.x so both frames keep the base component. / [RU] Скопировать q1.x в q2.x, чтобы оба кадра сохранили базовую компоненту.
			q2.x = q1.x;
			// [EN] Keep base root quaternion component z in q1.z. / [RU] Оставить базовую компоненту z кватерниона корня в q1.z.
			q1.z = baseFrame[ 0 ].q.z;
			// [EN] Mirror q1.z into q2.z so both frames keep the base component. / [RU] Скопировать q1.z в q2.z, чтобы оба кадра сохранили базовую компоненту.
			q2.z = q1.z;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] Only QZ animated: z from both frames' jointframe[0]; x,y from base quaternion; w via CalcW. / [RU] Анимирован только QZ: z из jointframe[0] обоих кадров; x,y из базового кватерниона; w через CalcW.
		case ANIM_QZ:
			// [EN] Sample q1.z from jointframe1[0] (packed keyframe component). / [RU] Взять q1.z из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.z = jointframe1[0];
			// [EN] Sample q2.z from jointframe2[0] (packed keyframe component). / [RU] Взять q2.z из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.z = jointframe2[0];
			// [EN] Keep base root quaternion component x in q1.x. / [RU] Оставить базовую компоненту x кватерниона корня в q1.x.
			q1.x = baseFrame[ 0 ].q.x;
			// [EN] Mirror q1.x into q2.x so both frames keep the base component. / [RU] Скопировать q1.x в q2.x, чтобы оба кадра сохранили базовую компоненту.
			q2.x = q1.x;
			// [EN] Keep base root quaternion component y in q1.y. / [RU] Оставить базовую компоненту y кватерниона корня в q1.y.
			q1.y = baseFrame[ 0 ].q.y;
			// [EN] Mirror q1.y into q2.y so both frames keep the base component. / [RU] Скопировать q1.y в q2.y, чтобы оба кадра сохранили базовую компоненту.
			q2.y = q1.y;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] QX and QY animated (packed x=jointframe[0], y=jointframe[1]); z from base quaternion; w via CalcW. / [RU] Анимированы QX и QY (упаковано x=jointframe[0], y=jointframe[1]); z из базового кватерниона; w через CalcW.
		case ANIM_QX|ANIM_QY:
			// [EN] Sample q1.x from jointframe1[0] (packed keyframe component). / [RU] Взять q1.x из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.x = jointframe1[0];
			// [EN] Sample q1.y from jointframe1[1] (packed keyframe component). / [RU] Взять q1.y из jointframe1[1] (упакованная компонента ключевого кадра).
			q1.y = jointframe1[1];
			// [EN] Sample q2.x from jointframe2[0] (packed keyframe component). / [RU] Взять q2.x из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.x = jointframe2[0];
			// [EN] Sample q2.y from jointframe2[1] (packed keyframe component). / [RU] Взять q2.y из jointframe2[1] (упакованная компонента ключевого кадра).
			q2.y = jointframe2[1];
			// [EN] Keep base root quaternion component z in q1.z. / [RU] Оставить базовую компоненту z кватерниона корня в q1.z.
			q1.z = baseFrame[ 0 ].q.z;
			// [EN] Mirror q1.z into q2.z so both frames keep the base component. / [RU] Скопировать q1.z в q2.z, чтобы оба кадра сохранили базовую компоненту.
			q2.z = q1.z;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] QX and QZ animated (x=jointframe[0], z=jointframe[1]); y from base quaternion; w via CalcW. / [RU] Анимированы QX и QZ (x=jointframe[0], z=jointframe[1]); y из базового кватерниона; w через CalcW.
		case ANIM_QX|ANIM_QZ:
			// [EN] Sample q1.x from jointframe1[0] (packed keyframe component). / [RU] Взять q1.x из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.x = jointframe1[0];
			// [EN] Sample q1.z from jointframe1[1] (packed keyframe component). / [RU] Взять q1.z из jointframe1[1] (упакованная компонента ключевого кадра).
			q1.z = jointframe1[1];
			// [EN] Sample q2.x from jointframe2[0] (packed keyframe component). / [RU] Взять q2.x из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.x = jointframe2[0];
			// [EN] Sample q2.z from jointframe2[1] (packed keyframe component). / [RU] Взять q2.z из jointframe2[1] (упакованная компонента ключевого кадра).
			q2.z = jointframe2[1];
			// [EN] Keep base root quaternion component y in q1.y. / [RU] Оставить базовую компоненту y кватерниона корня в q1.y.
			q1.y = baseFrame[ 0 ].q.y;
			// [EN] Mirror q1.y into q2.y so both frames keep the base component. / [RU] Скопировать q1.y в q2.y, чтобы оба кадра сохранили базовую компоненту.
			q2.y = q1.y;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] QY and QZ animated (y=jointframe[0], z=jointframe[1]); x from base quaternion; w via CalcW. / [RU] Анимированы QY и QZ (y=jointframe[0], z=jointframe[1]); x из базового кватерниона; w через CalcW.
		case ANIM_QY|ANIM_QZ:
			// [EN] Sample q1.y from jointframe1[0] (packed keyframe component). / [RU] Взять q1.y из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.y = jointframe1[0];
			// [EN] Sample q1.z from jointframe1[1] (packed keyframe component). / [RU] Взять q1.z из jointframe1[1] (упакованная компонента ключевого кадра).
			q1.z = jointframe1[1];
			// [EN] Sample q2.y from jointframe2[0] (packed keyframe component). / [RU] Взять q2.y из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.y = jointframe2[0];
			// [EN] Sample q2.z from jointframe2[1] (packed keyframe component). / [RU] Взять q2.z из jointframe2[1] (упакованная компонента ключевого кадра).
			q2.z = jointframe2[1];
			// [EN] Keep base root quaternion component x in q1.x. / [RU] Оставить базовую компоненту x кватерниона корня в q1.x.
			q1.x = baseFrame[ 0 ].q.x;
			// [EN] Mirror q1.x into q2.x so both frames keep the base component. / [RU] Скопировать q1.x в q2.x, чтобы оба кадра сохранили базовую компоненту.
			q2.x = q1.x;
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
		// [EN] All QX,QY,QZ animated (x,y,z = jointframe[0..2]) for both frames; w computed via CalcW for both; no base components needed. / [RU] Анимированы все QX,QY,QZ (x,y,z = jointframe[0..2]) в обоих кадрах; w вычисляется CalcW; базовые компоненты не нужны.
		case ANIM_QX|ANIM_QY|ANIM_QZ:
			// [EN] Sample q1.x from jointframe1[0] (packed keyframe component). / [RU] Взять q1.x из jointframe1[0] (упакованная компонента ключевого кадра).
			q1.x = jointframe1[0];
			// [EN] Sample q1.y from jointframe1[1] (packed keyframe component). / [RU] Взять q1.y из jointframe1[1] (упакованная компонента ключевого кадра).
			q1.y = jointframe1[1];
			// [EN] Sample q1.z from jointframe1[2] (packed keyframe component). / [RU] Взять q1.z из jointframe1[2] (упакованная компонента ключевого кадра).
			q1.z = jointframe1[2];
			// [EN] Sample q2.x from jointframe2[0] (packed keyframe component). / [RU] Взять q2.x из jointframe2[0] (упакованная компонента ключевого кадра).
			q2.x = jointframe2[0];
			// [EN] Sample q2.y from jointframe2[1] (packed keyframe component). / [RU] Взять q2.y из jointframe2[1] (упакованная компонента ключевого кадра).
			q2.y = jointframe2[1];
			// [EN] Sample q2.z from jointframe2[2] (packed keyframe component). / [RU] Взять q2.z из jointframe2[2] (упакованная компонента ключевого кадра).
			q2.z = jointframe2[2];
			// [EN] Recompute q1.w from x,y,z with CalcW. / [RU] Пересчитать q1.w из x,y,z через CalcW.
			q1.w = q1.CalcW();
			// [EN] Recompute q2.w from x,y,z with CalcW. / [RU] Пересчитать q2.w из x,y,z через CalcW.
			q2.w = q2.CalcW();
			// [EN] End this case branch. / [RU] Завершить эту ветку case.
			break;
	}

	// [EN] Interpolate root rotation by slerp between frame1 quaternion q1 and frame2 quaternion q2 with backlerp weight. / [RU] Интерполировать поворот корня сферической интерполяцией между q1 (frame1) и q2 (frame2) с весом backlerp.
	rotation.Slerp( q1, q2, frame.backlerp );
}

/*
====================
idMD5Anim::GetBounds
====================
*/
/*
================
[EN] idMD5Anim::GetBounds: computes conservative interpolated bounding box for
     this animation at time/cyclecount. Converts time to frame pair, takes
     bounds[frame1], adds bounds[frame2] (union), then accounts for root origin
     offset: starts with baseFrame[0].t; if root has animated translation
     (TX/TY/TZ), interpolates animated components from both frames' packed data
     exactly like GetOrigin (advancing pointers only for present bits), then
     subtracts that origin offset from both bnds[0] and bnds[1] so bounds are
     relative to the moving root position. Used for visibility culling/entity
     bounds and rock/weapon pose extents; affects rendering/culling and
     collision bounds derived from animated frames, not gameplay logic itself.
[RU] idMD5Anim::GetBounds: вычисляет консервативный интерполированный
     ограничивающий бокс анимации на time/cyclecount. Переводит время в пару
     кадров, берёт bounds[frame1], объединяет с bounds[frame2], затем учитывает
     смещение корня: начинает с baseFrame[0].t; при анимированном переносе
     корня (TX/TY/TZ) интерполирует компоненты из упакованных данных обоих
     кадров, как в GetOrigin (сдвигая указатели только для присутствующих
     битов), и вычитает это смещение из bnds[0] и bnds[1], чтобы границы были
     относительно движущегося корня. Используется для отсечения видимости/
     границ сущностей и габаритов поз оружия; влияет на отрисовку/отсечение и
     границы столкновений из кадров, но не на игровую логику напрямую.
@param bnds [EN] Output bounding box / [RU] Выходной ограничивающий бокс
@param time [EN] Animation time in ms / [RU] Время анимации в мс
@param cyclecount [EN] Cycle limit / [RU] Лимит циклов
================
*/
void idMD5Anim::GetBounds( idBounds &bnds, int time, int cyclecount ) const {
	// [EN] Local frame blend descriptor. / [RU] Локальный дескриптор смешивания кадров.
	frameBlend_t	frame;
	// [EN] Local vector: computed root origin offset to subtract from bounds. / [RU] Локальный вектор: вычисленное смещение корня для вычитания из границ.
	idVec3			offset;

	// [EN] Convert requested time/cycle limit into frame pair and weights. / [RU] Перевести время/лимит циклов в пару кадров и веса.
	ConvertTimeToFrame( time, cyclecount, frame );

	// [EN] Start bounds with frame1's bounding box. / [RU] Начать границы с бокса кадра frame1.
	bnds = bounds[ frame.frame1 ];
	// [EN] Extend to include frame2's bounding box (union of both poses). / [RU] Расширить, включив бокс frame2 (объединение обеих поз).
	bnds.AddBounds( bounds[ frame.frame2 ] );

	// origin position
	// [EN] Existing comment "origin position" above translated: start with base root translation. / [RU] Перевод комментария «origin position» выше: начать с базового переноса корня.
	offset = baseFrame[ 0 ].t;
	// [EN] Root has any animated translation component? / [RU] У корня есть анимированная компонента переноса?
	if ( jointInfo[ 0 ].animBits & ( ANIM_TX | ANIM_TY | ANIM_TZ ) ) {
		// [EN] Pointer to root joint components in frame1. / [RU] Указатель на компоненты корня в frame1.
		const float *componentPtr1 = &componentFrames[ numAnimatedComponents * frame.frame1 + jointInfo[ 0 ].firstComponent ];
		// [EN] Pointer to root joint components in frame2. / [RU] Указатель на компоненты корня в frame2.
		const float *componentPtr2 = &componentFrames[ numAnimatedComponents * frame.frame2 + jointInfo[ 0 ].firstComponent ];

		// [EN] Animated TX? / [RU] Анимирован TX?
		if ( jointInfo[ 0 ].animBits & ANIM_TX ) {
			// [EN] Interpolate root offset.x between frame1/frame2. / [RU] Интерполировать offset.x корня между frame1/frame2.
			offset.x = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
			// [EN] Advance frame1 pointer. / [RU] Сдвинуть указатель frame1.
			componentPtr1++;
			// [EN] Advance frame2 pointer. / [RU] Сдвинуть указатель frame2.
			componentPtr2++;
		}

		// [EN] Animated TY? / [RU] Анимирован TY?
		if ( jointInfo[ 0 ].animBits & ANIM_TY ) {
			// [EN] Interpolate root offset.y. / [RU] Интерполировать offset.y корня.
			offset.y = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
			// [EN] Advance frame1 pointer. / [RU] Сдвинуть указатель frame1.
			componentPtr1++;
			// [EN] Advance frame2 pointer. / [RU] Сдвинуть указатель frame2.
			componentPtr2++;
		}

		// [EN] Animated TZ? / [RU] Анимирован TZ?
		if ( jointInfo[ 0 ].animBits & ANIM_TZ ) {
			// [EN] Interpolate root offset.z. / [RU] Интерполировать offset.z корня.
			offset.z = *componentPtr1 * frame.frontlerp + *componentPtr2 * frame.backlerp;
		}
	}

	// [EN] Shift minimum bounds corner by -root offset so bounds are root-relative. / [RU] Сдвинуть минимальный угол границ на -offset корня, чтобы границы были относительно корня.
	bnds[ 0 ] -= offset;
	// [EN] Shift maximum bounds corner by -root offset. / [RU] Сдвинуть максимальный угол границ на -offset корня.
	bnds[ 1 ] -= offset;
}

/*
====================
idMD5Anim::GetInterpolatedFrame
====================
*/
/*
================
[EN] idMD5Anim::GetInterpolatedFrame: core skeletal pose sampler. Copies the
     animation's baseFrame into output joints for all joints, then for each
     mapped joint index in index[0..numIndexes-1] (j = index[i]) prepares:
     jointPtr = &joints[j] holding frame1 values and blendPtr =
     &blendJoints[j] holding frame2 values. For joints with nonzero animBits it
     records j in lerpIndex[] (numLerpJoints), computes pointers into frame1 and
     frame2 component arrays at infoPtr->firstComponent, then two switches:
       - translation bits (TX/TY/TZ): copies only animated components from
         frame1 into jointPtr->t and from frame2 into blendPtr->t, keeping
         unanimated components copied from the base pose; advances component
         pointers by number of present bits;
       - quaternion bits (QX/QY/QZ): same for q x/y/z for frame1/frame2 and
         computes q.w via CalcW() on each.
     After the loop SIMDProcessor->BlendJoints(joints, blendJoints,
     frame.backlerp, lerpIndex, numLerpJoints) linearly blends frame1/frame2
     poses for all joints whose animBits != 0 by backlerp; finally if
     frame.cycleCount != 0 adds totaldelta * cycleCount to root joint
     joints[0].t for accumulated root motion. The resulting joint quats drive
     the entity's skeleton pose/physics each frame; this is the main function
     converting MD5 keyframe data into visible monster/player/weapon motion.
[RU] idMD5Anim::GetInterpolatedFrame: основной сэмплер позы скелета. Копирует
     baseFrame анимации в выходные joints для всех суставов, затем для каждого
     отображённого индекса сустава из index[0..numIndexes-1] (j = index[i])
     подготавливает: jointPtr = &joints[j] со значениями frame1 и blendPtr =
     &blendJoints[j] со значениями frame2. Для суставов с ненулевым animBits
     записывает j в lerpIndex[] (numLerpJoints), вычисляет указатели в массивы
     компонент frame1/frame2 по infoPtr->firstComponent, затем два switch:
       - биты переноса (TX/TY/TZ): копирует только анимированные компоненты из
         frame1 в jointPtr->t и из frame2 в blendPtr->t, оставляя
         неанимированные из базовой позы; сдвигает указатели на число
         присутствующих битов;
       - биты кватерниона (QX/QY/QZ): то же для q x/y/z в frame1/frame2 и
         вычисляет q.w через CalcW() у каждого.
     После цикла SIMDProcessor->BlendJoints(joints, blendJoints,
     frame.backlerp, lerpIndex, numLerpJoints) линейно смешивает позы
     frame1/frame2 для всех суставов с animBits != 0 весом backlerp; в конце
     при frame.cycleCount != 0 добавляет totaldelta * cycleCount к joints[0].t
     корня для накопленного смещения. Полученные кватернионы суставов задают
     позу скелета/физику сущности каждый кадр; это главная функция превращения
     ключевых кадров MD5 в видимое движение монстров/игрока/оружия.
@param frame [EN] Frame pair, weights and cycle count from ConvertTimeToFrame / [RU] Пара кадров, веса и число циклов из ConvertTimeToFrame
@param joints [EN] Output joint array (pre-sized for model joints) receiving blended pose / [RU] Выходной массив суставов (размер модели), получающий смешанную позу
@param index [EN] Mapping array: output/lerp joint index -> model joint index / [RU] Массив отображения: индекс сустава для lerp -> индекс сустава модели
@param numIndexes [EN] Number of entries in index / [RU] Число элементов в index
================
*/
void idMD5Anim::GetInterpolatedFrame( frameBlend_t &frame, idJointQuat *joints, const int *index, int numIndexes ) const {
	// [EN] Local loop counters: i over mapped joints and numLerpJoints count of animating joints. / [RU] Локальные счётчики: i по отображённым суставам и numLerpJoints — число анимируемых суставов.
	int						i, numLerpJoints;
	// [EN] Local pointer: first frame's component data for the whole animation (frame1 * numAnimatedComponents). / [RU] Локальный указатель: данные компонент первого кадра анимации (frame1 * numAnimatedComponents).
	const float				*frame1;
	// [EN] Local pointer: second frame's component data (frame2 * numAnimatedComponents). / [RU] Локальный указатель: данные компонент второго кадра (frame2 * numAnimatedComponents).
	const float				*frame2;
	// [EN] Local pointer: current joint's packed component cursor in frame1. / [RU] Локальный указатель: курсор упакованных компонент текущего сустава в frame1.
	const float				*jointframe1;
	// [EN] Local pointer: current joint's packed component cursor in frame2. / [RU] Локальный указатель: курсор упакованных компонент текущего сустава в frame2.
	const float				*jointframe2;
	// [EN] Local pointer: jointInfo metadata for current joint (animBits, firstComponent). / [RU] Локальный указатель: метаданные jointInfo текущего сустава (animBits, firstComponent).
	const jointAnimInfo_t	*infoPtr;
	// [EN] Local variable: current joint's animation bitmask. / [RU] Локальная переменная: битовая маска анимации текущего сустава.
	int						animBits;
	// [EN] Local pointer: temporary frame2 joint poses array (stack allocated with _alloca16). / [RU] Локальный указатель: временный массив поз суставов frame2 (на стеке через _alloca16).
	idJointQuat				*blendJoints;
	// [EN] Local pointer: output pose of current joint (frame1 values, then blended result). / [RU] Локальный указатель: выходная поза текущего сустава (значения frame1, затем смешанный результат).
	idJointQuat				*jointPtr;
	// [EN] Local pointer: temporary frame2 pose of current joint used by blending. / [RU] Локальный указатель: временная поза frame2 текущего сустава для смешивания.
	idJointQuat				*blendPtr;
	// [EN] Local pointer: compact list of joint indices that need blending. / [RU] Локальный указатель: компактный список индексов суставов для смешивания.
	int						*lerpIndex;

	// copy the baseframe
	// [EN] Existing comment "copy the baseframe" above translated: copy all baseFrame joint quats into output joints via SIMDProcessor->Memcpy. / [RU] Перевод комментария «copy the baseframe» выше: скопировать все базовые позы суставов baseFrame в joints через SIMDProcessor->Memcpy.
	SIMDProcessor->Memcpy( joints, baseFrame.Ptr(), baseFrame.Num() * sizeof( baseFrame[ 0 ] ) );

	// [EN] No animated components at all? / [RU] Анимированных компонент вообще нет?
	if ( !numAnimatedComponents ) {
		// just use the base frame
		// [EN] Existing comment "just use the base frame" above translated: output already holds base pose; nothing to sample/blend, return. / [RU] Перевод комментария «just use the base frame» выше: на выходе уже базовая поза, выбирать/смешивать нечего, выйти.
		return;
	}

	// [EN] Allocate temporary frame2 pose array for all baseFrame joints on the stack (16-byte aligned). / [RU] Выделить на стеке (выравнивание 16) временный массив поз frame2 для всех суставов baseFrame.
	blendJoints = (idJointQuat *)_alloca16( baseFrame.Num() * sizeof( blendPtr[ 0 ] ) );
	// [EN] Allocate temporary lerp index array on the stack (16-byte aligned). / [RU] Выделить на стеке (выравнивание 16) временный массив индексов lerp.
	lerpIndex = (int *)_alloca16( baseFrame.Num() * sizeof( lerpIndex[ 0 ] ) );
	// [EN] Initialize count of joints that will be blended to zero. / [RU] Обнулить счётчик суставов, которые будут смешиваться.
	numLerpJoints = 0;

	// [EN] Point frame1 to the start of frame1's component block. / [RU] Направить frame1 на начало блока компонент кадра frame1.
	frame1 = &componentFrames[ frame.frame1 * numAnimatedComponents ];
	// [EN] Point frame2 to the start of frame2's component block. / [RU] Направить frame2 на начало блока компонент кадра frame2.
	frame2 = &componentFrames[ frame.frame2 * numAnimatedComponents ];

	// [EN] Loop over every mapped joint index. / [RU] Цикл по каждому отображённому индексу сустава.
	for ( i = 0; i < numIndexes; i++ ) {
		// [EN] Local variable j: actual model joint index from mapping array. / [RU] Локальная переменная j: реальный индекс сустава модели из массива отображения.
		int j = index[i];
		// [EN] Point output joint pointer at joints[j] (frame1/base values). / [RU] Направить указатель выходного сустава на joints[j] (значения frame1/базы).
		jointPtr = &joints[j];
		// [EN] Point temporary blend joint pointer at blendJoints[j] (frame2 values). / [RU] Направить указатель временного сустава на blendJoints[j] (значения frame2).
		blendPtr = &blendJoints[j];
		// [EN] Get joint metadata for joint j. / [RU] Получить метаданные сустава j.
		infoPtr = &jointInfo[j];

		// [EN] Read current joint's animated components bitmask. / [RU] Прочитать битовую маску анимированных компонент сустава.
		animBits = infoPtr->animBits;
		// [EN] Does this joint animate any component? Joints with animBits==0 keep the copied base pose and are not blended. / [RU] Анимирует ли сустав какую-либо компоненту? При animBits==0 остаётся скопированная базовая поза, сустав не смешивается.
		if ( animBits ) {

			// [EN] Record joint index for SIMD blending and increment numLerpJoints. / [RU] Записать индекс сустава для SIMD-смешивания и увеличить numLerpJoints.
			lerpIndex[numLerpJoints++] = j;

			// [EN] Point jointframe1 at joint j's first animated component within frame1. / [RU] Направить jointframe1 на первую анимированную компоненту сустава j в frame1.
			jointframe1 = frame1 + infoPtr->firstComponent;
			// [EN] Point jointframe2 at joint j's first animated component within frame2. / [RU] Направить jointframe2 на первую анимированную компоненту сустава j в frame2.
			jointframe2 = frame2 + infoPtr->firstComponent;

			// [EN] Pick translation layout based on which TX/TY/TZ components exist; fill jointPtr->t (frame1) and blendPtr->t (frame2), keeping base values for unanimated axes. / [RU] Выбрать раскладку переноса по наличию TX/TY/TZ; заполнить jointPtr->t (frame1) и blendPtr->t (frame2), сохраняя базу для неанимированных осей.
			switch( animBits & (ANIM_TX|ANIM_TY|ANIM_TZ) ) {
				// [EN] No translation components animated: both frame translations equal base jointPtr->t. / [RU] Компоненты переноса не анимированы: перенос обоих кадров равен базовому jointPtr->t.
				case 0:
					// [EN] Copy base translation into blend frame. / [RU] Скопировать базовый перенос в кадр blend.
					blendPtr->t = jointPtr->t;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only TX animated: frame1 T.x from jointframe1[0], frame2 T.x from jointframe2[0]; y,z stay base; advance pointers once. / [RU] Анимирован только TX: T.x кадра1 из jointframe1[0], кадра2 из jointframe2[0]; y,z базовые; сдвинуть указатели на 1.
				case ANIM_TX:
					// [EN] Read frame1 translation x from packed component 0. / [RU] Прочитать перенос x кадра frame1 из упакованной компоненты 0.
					jointPtr->t.x = jointframe1[0];
					// [EN] Read frame2 (blend) translation x from packed component 0. / [RU] Прочитать перенос x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.x = jointframe2[0];
					// [EN] Keep base translation component y in frame2 blend pose. / [RU] Оставить базовую компоненту переноса y в позе frame2.
					blendPtr->t.y = jointPtr->t.y;
					// [EN] Keep base translation component z in frame2 blend pose. / [RU] Оставить базовую компоненту переноса z в позе frame2.
					blendPtr->t.z = jointPtr->t.z;
					// [EN] Advance frame1 component cursor past one component. / [RU] Сдвинуть курсор компонент frame1 на одну компоненту.
					jointframe1++;
					// [EN] Advance frame2 component cursor past one component. / [RU] Сдвинуть курсор компонент frame2 на одну компоненту.
					jointframe2++;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only TY animated: frame1/frame2 T.y taken from component[0]; x,z stay base; advance pointers once. / [RU] Анимирован только TY: T.y кадра1/2 из component[0]; x,z базовые; сдвинуть указатели на 1.
				case ANIM_TY:
					// [EN] Read frame1 translation y from packed component 0. / [RU] Прочитать перенос y кадра frame1 из упакованной компоненты 0.
					jointPtr->t.y = jointframe1[0];
					// [EN] Read frame2 (blend) translation y from packed component 0. / [RU] Прочитать перенос y кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.y = jointframe2[0];
					// [EN] Keep base translation component x in frame2 blend pose. / [RU] Оставить базовую компоненту переноса x в позе frame2.
					blendPtr->t.x = jointPtr->t.x;
					// [EN] Keep base translation component z in frame2 blend pose. / [RU] Оставить базовую компоненту переноса z в позе frame2.
					blendPtr->t.z = jointPtr->t.z;
					// [EN] Advance frame1 component cursor past one component. / [RU] Сдвинуть курсор компонент frame1 на одну компоненту.
					jointframe1++;
					// [EN] Advance frame2 component cursor past one component. / [RU] Сдвинуть курсор компонент frame2 на одну компоненту.
					jointframe2++;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only TZ animated: frame1/frame2 T.z from component[0]; x,y stay base; advance pointers once. / [RU] Анимирован только TZ: T.z кадра1/2 из component[0]; x,y базовые; сдвинуть указатели на 1.
				case ANIM_TZ:
					// [EN] Read frame1 translation z from packed component 0. / [RU] Прочитать перенос z кадра frame1 из упакованной компоненты 0.
					jointPtr->t.z = jointframe1[0];
					// [EN] Read frame2 (blend) translation z from packed component 0. / [RU] Прочитать перенос z кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.z = jointframe2[0];
					// [EN] Keep base translation component x in frame2 blend pose. / [RU] Оставить базовую компоненту переноса x в позе frame2.
					blendPtr->t.x = jointPtr->t.x;
					// [EN] Keep base translation component y in frame2 blend pose. / [RU] Оставить базовую компоненту переноса y в позе frame2.
					blendPtr->t.y = jointPtr->t.y;
					// [EN] Advance frame1 component cursor past one component. / [RU] Сдвинуть курсор компонент frame1 на одну компоненту.
					jointframe1++;
					// [EN] Advance frame2 component cursor past one component. / [RU] Сдвинуть курсор компонент frame2 на одну компоненту.
					jointframe2++;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] TX+TY animated (packed X=0,Y=1): frame1/frame2 x,y filled; z stays base; advance pointers by 2. / [RU] Анимированы TX+TY (упаковано X=0,Y=1): x,y кадров заполняются; z базовый; сдвиг указателей на 2.
				case ANIM_TX|ANIM_TY:
					// [EN] Read frame1 translation x from packed component 0. / [RU] Прочитать перенос x кадра frame1 из упакованной компоненты 0.
					jointPtr->t.x = jointframe1[0];
					// [EN] Read frame1 translation y from packed component 1. / [RU] Прочитать перенос y кадра frame1 из упакованной компоненты 1.
					jointPtr->t.y = jointframe1[1];
					// [EN] Read frame2 (blend) translation x from packed component 0. / [RU] Прочитать перенос x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.x = jointframe2[0];
					// [EN] Read frame2 (blend) translation y from packed component 1. / [RU] Прочитать перенос y кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->t.y = jointframe2[1];
					// [EN] Keep base translation component z in frame2 blend pose. / [RU] Оставить базовую компоненту переноса z в позе frame2.
					blendPtr->t.z = jointPtr->t.z;
					// [EN] Advance frame1 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame1 на 2 компонент(ы).
					jointframe1 += 2;
					// [EN] Advance frame2 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame2 на 2 компонент(ы).
					jointframe2 += 2;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] TX+TZ animated (X=0,Z=1): frame1/frame2 x,z filled; y stays base; advance pointers by 2. / [RU] Анимированы TX+TZ (X=0,Z=1): x,z кадров заполняются; y базовый; сдвиг указателей на 2.
				case ANIM_TX|ANIM_TZ:
					// [EN] Read frame1 translation x from packed component 0. / [RU] Прочитать перенос x кадра frame1 из упакованной компоненты 0.
					jointPtr->t.x = jointframe1[0];
					// [EN] Read frame1 translation z from packed component 1. / [RU] Прочитать перенос z кадра frame1 из упакованной компоненты 1.
					jointPtr->t.z = jointframe1[1];
					// [EN] Read frame2 (blend) translation x from packed component 0. / [RU] Прочитать перенос x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.x = jointframe2[0];
					// [EN] Read frame2 (blend) translation z from packed component 1. / [RU] Прочитать перенос z кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->t.z = jointframe2[1];
					// [EN] Keep base translation component y in frame2 blend pose. / [RU] Оставить базовую компоненту переноса y в позе frame2.
					blendPtr->t.y = jointPtr->t.y;
					// [EN] Advance frame1 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame1 на 2 компонент(ы).
					jointframe1 += 2;
					// [EN] Advance frame2 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame2 на 2 компонент(ы).
					jointframe2 += 2;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] TY+TZ animated (Y=0,Z=1): frame1/frame2 y,z filled; x stays base; advance pointers by 2. / [RU] Анимированы TY+TZ (Y=0,Z=1): y,z кадров заполняются; x базовый; сдвиг указателей на 2.
				case ANIM_TY|ANIM_TZ:
					// [EN] Read frame1 translation y from packed component 0. / [RU] Прочитать перенос y кадра frame1 из упакованной компоненты 0.
					jointPtr->t.y = jointframe1[0];
					// [EN] Read frame1 translation z from packed component 1. / [RU] Прочитать перенос z кадра frame1 из упакованной компоненты 1.
					jointPtr->t.z = jointframe1[1];
					// [EN] Read frame2 (blend) translation y from packed component 0. / [RU] Прочитать перенос y кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.y = jointframe2[0];
					// [EN] Read frame2 (blend) translation z from packed component 1. / [RU] Прочитать перенос z кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->t.z = jointframe2[1];
					// [EN] Keep base translation component x in frame2 blend pose. / [RU] Оставить базовую компоненту переноса x в позе frame2.
					blendPtr->t.x = jointPtr->t.x;
					// [EN] Advance frame1 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame1 на 2 компонент(ы).
					jointframe1 += 2;
					// [EN] Advance frame2 component cursor by 2 components. / [RU] Сдвинуть курсор компонент frame2 на 2 компонент(ы).
					jointframe2 += 2;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] All TX/TY/TZ animated (X=0,Y=1,Z=2): fill full translation for frame1 and frame2; advance pointers by 3. / [RU] Анимированы TX/TY/TZ (X=0,Y=1,Z=2): заполнить весь перенос frame1 и frame2; сдвиг указателей на 3.
				case ANIM_TX|ANIM_TY|ANIM_TZ:
					// [EN] Read frame1 translation x from packed component 0. / [RU] Прочитать перенос x кадра frame1 из упакованной компоненты 0.
					jointPtr->t.x = jointframe1[0];
					// [EN] Read frame1 translation y from packed component 1. / [RU] Прочитать перенос y кадра frame1 из упакованной компоненты 1.
					jointPtr->t.y = jointframe1[1];
					// [EN] Read frame1 translation z from packed component 2. / [RU] Прочитать перенос z кадра frame1 из упакованной компоненты 2.
					jointPtr->t.z = jointframe1[2];
					// [EN] Read frame2 (blend) translation x from packed component 0. / [RU] Прочитать перенос x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->t.x = jointframe2[0];
					// [EN] Read frame2 (blend) translation y from packed component 1. / [RU] Прочитать перенос y кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->t.y = jointframe2[1];
					// [EN] Read frame2 (blend) translation z from packed component 2. / [RU] Прочитать перенос z кадра frame2 (blend) из упакованной компоненты 2.
					blendPtr->t.z = jointframe2[2];
					// [EN] Advance frame1 component cursor by 3 components. / [RU] Сдвинуть курсор компонент frame1 на 3 компонент(ы).
					jointframe1 += 3;
					// [EN] Advance frame2 component cursor by 3 components. / [RU] Сдвинуть курсор компонент frame2 на 3 компонент(ы).
					jointframe2 += 3;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
			}

			// [EN] Pick quaternion layout based on QX/QY/QZ bits; fill jointPtr->q (frame1) and blendPtr->q (frame2), copying base components for unanimated axes and recomputing w via CalcW. / [RU] Выбрать раскладку кватерниона по битам QX/QY/QZ; заполнить jointPtr->q (frame1) и blendPtr->q (frame2), копируя базовые оси и пересчитывая w через CalcW.
			switch( animBits & (ANIM_QX|ANIM_QY|ANIM_QZ) ) {
				// [EN] No quaternion components animated: both frames use base q. / [RU] Компоненты кватерниона не анимированы: оба кадра используют базовый q.
				case 0:
					// [EN] Copy base quaternion into blend frame. / [RU] Скопировать базовый кватернион в кадр blend.
					blendPtr->q = jointPtr->q;
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only QX animated: frame1/frame2 q.x from component[0]; y,z stay base; recompute w with CalcW for both. / [RU] Анимирован только QX: q.x кадров из component[0]; y,z базовые; пересчитать w через CalcW для обоих.
				case ANIM_QX:
					// [EN] Read frame1 quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame1 из упакованной компоненты 0.
					jointPtr->q.x = jointframe1[0];
					// [EN] Read frame2 (blend) quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.x = jointframe2[0];
					// [EN] Keep base quaternion component y in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона y в позе frame2.
					blendPtr->q.y = jointPtr->q.y;
					// [EN] Keep base quaternion component z in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона z в позе frame2.
					blendPtr->q.z = jointPtr->q.z;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only QY animated: frame1/frame2 q.y from component[0]; x,z stay base; recompute w. / [RU] Анимирован только QY: q.y кадров из component[0]; x,z базовые; пересчитать w.
				case ANIM_QY:
					// [EN] Read frame1 quaternion y from packed component 0. / [RU] Прочитать кватернион y кадра frame1 из упакованной компоненты 0.
					jointPtr->q.y = jointframe1[0];
					// [EN] Read frame2 (blend) quaternion y from packed component 0. / [RU] Прочитать кватернион y кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.y = jointframe2[0];
					// [EN] Keep base quaternion component x in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона x в позе frame2.
					blendPtr->q.x = jointPtr->q.x;
					// [EN] Keep base quaternion component z in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона z в позе frame2.
					blendPtr->q.z = jointPtr->q.z;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] Only QZ animated: frame1/frame2 q.z from component[0]; x,y stay base; recompute w. / [RU] Анимирован только QZ: q.z кадров из component[0]; x,y базовые; пересчитать w.
				case ANIM_QZ:
					// [EN] Read frame1 quaternion z from packed component 0. / [RU] Прочитать кватернион z кадра frame1 из упакованной компоненты 0.
					jointPtr->q.z = jointframe1[0];
					// [EN] Read frame2 (blend) quaternion z from packed component 0. / [RU] Прочитать кватернион z кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.z = jointframe2[0];
					// [EN] Keep base quaternion component x in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона x в позе frame2.
					blendPtr->q.x = jointPtr->q.x;
					// [EN] Keep base quaternion component y in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона y в позе frame2.
					blendPtr->q.y = jointPtr->q.y;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] QX+QY animated (packed X=0,Y=1): q.x,q.y filled for both frames; q.z stays base; recompute w. / [RU] Анимированы QX+QY (X=0,Y=1): q.x,q.y обоих кадров; q.z базовый; пересчитать w.
				case ANIM_QX|ANIM_QY:
					// [EN] Read frame1 quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame1 из упакованной компоненты 0.
					jointPtr->q.x = jointframe1[0];
					// [EN] Read frame1 quaternion y from packed component 1. / [RU] Прочитать кватернион y кадра frame1 из упакованной компоненты 1.
					jointPtr->q.y = jointframe1[1];
					// [EN] Read frame2 (blend) quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.x = jointframe2[0];
					// [EN] Read frame2 (blend) quaternion y from packed component 1. / [RU] Прочитать кватернион y кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->q.y = jointframe2[1];
					// [EN] Keep base quaternion component z in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона z в позе frame2.
					blendPtr->q.z = jointPtr->q.z;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] QX+QZ animated (X=0,Z=1): q.x,q.z filled for both frames; q.y stays base; recompute w. / [RU] Анимированы QX+QZ (X=0,Z=1): q.x,q.z обоих кадров; q.y базовый; пересчитать w.
				case ANIM_QX|ANIM_QZ:
					// [EN] Read frame1 quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame1 из упакованной компоненты 0.
					jointPtr->q.x = jointframe1[0];
					// [EN] Read frame1 quaternion z from packed component 1. / [RU] Прочитать кватернион z кадра frame1 из упакованной компоненты 1.
					jointPtr->q.z = jointframe1[1];
					// [EN] Read frame2 (blend) quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.x = jointframe2[0];
					// [EN] Read frame2 (blend) quaternion z from packed component 1. / [RU] Прочитать кватернион z кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->q.z = jointframe2[1];
					// [EN] Keep base quaternion component y in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона y в позе frame2.
					blendPtr->q.y = jointPtr->q.y;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] QY+QZ animated (Y=0,Z=1): q.y,q.z filled for both frames; q.x stays base; recompute w. / [RU] Анимированы QY+QZ (Y=0,Z=1): q.y,q.z обоих кадров; q.x базовый; пересчитать w.
				case ANIM_QY|ANIM_QZ:
					// [EN] Read frame1 quaternion y from packed component 0. / [RU] Прочитать кватернион y кадра frame1 из упакованной компоненты 0.
					jointPtr->q.y = jointframe1[0];
					// [EN] Read frame1 quaternion z from packed component 1. / [RU] Прочитать кватернион z кадра frame1 из упакованной компоненты 1.
					jointPtr->q.z = jointframe1[1];
					// [EN] Read frame2 (blend) quaternion y from packed component 0. / [RU] Прочитать кватернион y кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.y = jointframe2[0];
					// [EN] Read frame2 (blend) quaternion z from packed component 1. / [RU] Прочитать кватернион z кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->q.z = jointframe2[1];
					// [EN] Keep base quaternion component x in frame2 blend pose. / [RU] Оставить базовую компоненту кватерниона x в позе frame2.
					blendPtr->q.x = jointPtr->q.x;
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
				// [EN] All QX/QY/QZ animated (X=0,Y=1,Z=2): fill q.x,y,z for both frames and compute w via CalcW for each. / [RU] Анимированы QX/QY/QZ (X=0,Y=1,Z=2): заполнить q.x,y,z обоих кадров и вычислить w через CalcW.
				case ANIM_QX|ANIM_QY|ANIM_QZ:
					// [EN] Read frame1 quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame1 из упакованной компоненты 0.
					jointPtr->q.x = jointframe1[0];
					// [EN] Read frame1 quaternion y from packed component 1. / [RU] Прочитать кватернион y кадра frame1 из упакованной компоненты 1.
					jointPtr->q.y = jointframe1[1];
					// [EN] Read frame1 quaternion z from packed component 2. / [RU] Прочитать кватернион z кадра frame1 из упакованной компоненты 2.
					jointPtr->q.z = jointframe1[2];
					// [EN] Read frame2 (blend) quaternion x from packed component 0. / [RU] Прочитать кватернион x кадра frame2 (blend) из упакованной компоненты 0.
					blendPtr->q.x = jointframe2[0];
					// [EN] Read frame2 (blend) quaternion y from packed component 1. / [RU] Прочитать кватернион y кадра frame2 (blend) из упакованной компоненты 1.
					blendPtr->q.y = jointframe2[1];
					// [EN] Read frame2 (blend) quaternion z from packed component 2. / [RU] Прочитать кватернион z кадра frame2 (blend) из упакованной компоненты 2.
					blendPtr->q.z = jointframe2[2];
					// [EN] Recompute frame1 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame1 из x,y,z через CalcW.
					jointPtr->q.w = jointPtr->q.CalcW();
					// [EN] Recompute frame2 quaternion w from x,y,z with CalcW. / [RU] Пересчитать w кватерниона frame2 из x,y,z через CalcW.
					blendPtr->q.w = blendPtr->q.CalcW();
					// [EN] End this case branch. / [RU] Завершить эту ветку case.
					break;
			}
		}
	}

	// [EN] Blend frame1/frame2 joint poses for active joints by frame.backlerp using SIMD-optimized interpolation. / [RU] Смешать позы суставов frame1/frame2 для активных суставов весом frame.backlerp через SIMD-оптимизированную интерполяцию.
	SIMDProcessor->BlendJoints( joints, blendJoints, frame.backlerp, lerpIndex, numLerpJoints );

	// [EN] Were complete animation cycles accumulated (nonzero cycleCount)? / [RU] Накоплены ли завершённые циклы анимации (cycleCount != 0)?
	if ( frame.cycleCount ) {
		// [EN] Add accumulated root displacement (totaldelta * cycles) to root joint 0 translation. / [RU] Прибавить накопленное смещение корня (totaldelta * циклы) к переносу корневого сустава 0.
		joints[ 0 ].t += totaldelta * ( float )frame.cycleCount;
	}
}

/*
====================
idMD5Anim::GetSingleFrame
====================
*/
/*
================
[EN] idMD5Anim::GetSingleFrame: samples one exact 0-based animation frame into
     output joints without interpolation. First copies baseFrame into joints.
     If framenum == 0 or there are no animated components, returns immediately
     (base pose). Otherwise points `frame` at component block
     framenum * numAnimatedComponents, loops over mapped joint indices
     index[0..numIndexes-1], and for each joint with nonzero animBits points
     jointframe at its firstComponent and sequentially reads TX/TY/TZ
     components if their bits are set, then QX/QY/QZ if their bits are set
     (recomputing q.w via CalcW when any quaternion bit was animated).
     Unanimated components remain from baseFrame. Used for deterministic poses
     such as AF ragdoll base pose/restore or frame editor; affects visual/physics
     pose only.
[RU] idMD5Anim::GetSingleFrame: выбирает один точный 0-based кадр анимации в
     выходные суставы без интерполяции. Сначала копирует baseFrame в joints.
     Если framenum == 0 или анимированных компонент нет — сразу выход (базовая
     поза). Иначе frame указывает на блок компонент
     framenum * numAnimatedComponents, цикл по отображённым индексам
     index[0..numIndexes-1], и для каждого сустава с ненулевым animBits
     jointframe указывает на firstComponent и последовательно читает компоненты
     TX/TY/TZ при наличии битов, затем QX/QY/QZ при наличии битов (пересчёт
     q.w через CalcW, если анимирована хоть одна компонента кватерниона).
     Неанимированные компоненты остаются из baseFrame. Используется для
     детерминированных поз (базовая поза AF ragdoll/восстановление, редактор
     кадров); влияет только на визуальную/физическую позу.
@param framenum [EN] 0-based frame index to sample / [RU] 0-based индекс кадра для выборки
@param joints [EN] Output joint array / [RU] Выходной массив суставов
@param index [EN] Mapping of output joints to model joint indices / [RU] Отображение выходных суставов в индексы суставов модели
@param numIndexes [EN] Number of entries in index / [RU] Число элементов в index
================
*/
void idMD5Anim::GetSingleFrame( int framenum, idJointQuat *joints, const int *index, int numIndexes ) const {
	// [EN] Local loop counter i over mapped joints. / [RU] Локальный счётчик i по отображённым суставам.
	int						i;
	// [EN] Local pointer: start of requested frame's packed component block. / [RU] Локальный указатель: начало блока компонент выбранного кадра.
	const float				*frame;
	// [EN] Local pointer: current joint's component cursor within the frame block. / [RU] Локальный указатель: курсор компонент текущего сустава внутри блока кадра.
	const float				*jointframe;
	// [EN] Local variable: current joint's animBits bitmask. / [RU] Локальная переменная: битовая маска animBits текущего сустава.
	int						animBits;
	// [EN] Local pointer: output joints[j] for current joint. / [RU] Локальный указатель: выходной joints[j] текущего сустава.
	idJointQuat				*jointPtr;
	// [EN] Local pointer: jointInfo metadata for current joint. / [RU] Локальный указатель: метаданные jointInfo текущего сустава.
	const jointAnimInfo_t	*infoPtr;

	// copy the baseframe
	// [EN] Existing comment "copy the baseframe" above translated: copy baseFrame joint quats into output joints. / [RU] Перевод комментария «copy the baseframe» выше: скопировать базовые позы baseFrame в выходные joints.
	SIMDProcessor->Memcpy( joints, baseFrame.Ptr(), baseFrame.Num() * sizeof( baseFrame[ 0 ] ) );

	// [EN] Frame 0 means base pose already copied; no animated components also returns base pose. / [RU] Кадр 0 означает уже скопированную базовую позу; без анимированных компонент тоже возвращается базовая поза.
	if ( ( framenum == 0 ) || !numAnimatedComponents ) {
		// just use the base frame
		// [EN] Existing comment "just use the base frame" above translated: return base pose. / [RU] Перевод комментария «just use the base frame» выше: вернуть базовую позу.
		return;
	}

	// [EN] Point to the packed component block of requested 0-based frame. / [RU] Направить на блок компонент выбранного 0-based кадра.
	frame = &componentFrames[ framenum * numAnimatedComponents ];

	// [EN] Loop over mapped joints. / [RU] Цикл по отображённым суставам.
	for ( i = 0; i < numIndexes; i++ ) {
		// [EN] Local variable j: model joint index from mapping array. / [RU] Локальная переменная j: индекс сустава модели из массива отображения.
		int j = index[i];
		// [EN] Output joint pointer for joints[j]. / [RU] Указатель выходного сустава joints[j].
		jointPtr = &joints[j];
		// [EN] Metadata pointer for joint j. / [RU] Указатель метаданных сустава j.
		infoPtr = &jointInfo[j];

		// [EN] Read joint j animation component bits. / [RU] Прочитать биты компонент сустава j.
		animBits = infoPtr->animBits;
		// [EN] Only modify joints that have animated components. / [RU] Изменять только суставы с анимированными компонентами.
		if ( animBits ) {

			// [EN] Point jointframe at this joint's first component in the selected frame. / [RU] Направить jointframe на первую компоненту сустава в выбранном кадре.
			jointframe = frame + infoPtr->firstComponent;

			// [EN] Any translation components animated? / [RU] Есть ли анимированные компоненты переноса?
			if ( animBits & (ANIM_TX|ANIM_TY|ANIM_TZ) ) {

				// [EN] TX animated: read next component into t.x and advance jointframe. / [RU] TX анимирован: прочитать следующую компоненту в t.x и сдвинуть jointframe.
				if ( animBits & ANIM_TX ) {
					// [EN] Store X translation value from packed frame data. / [RU] Сохранить значение переноса X из упакованных данных кадра.
					jointPtr->t.x = *jointframe++;
				}

				// [EN] TY animated? / [RU] TY анимирован?
				if ( animBits & ANIM_TY ) {
					// [EN] Store Y translation from next packed value. / [RU] Сохранить перенос Y из следующего упакованного значения.
					jointPtr->t.y = *jointframe++;
				}

				// [EN] TZ animated? / [RU] TZ анимирован?
				if ( animBits & ANIM_TZ ) {
					// [EN] Store Z translation from next packed value. / [RU] Сохранить перенос Z из следующего упакованного значения.
					jointPtr->t.z = *jointframe++;
				}
			}

			// [EN] Any quaternion components animated? / [RU] Есть ли анимированные компоненты кватерниона?
			if ( animBits & (ANIM_QX|ANIM_QY|ANIM_QZ) ) {

				// [EN] QX animated? / [RU] QX анимирован?
				if ( animBits & ANIM_QX ) {
					// [EN] Read q.x from packed data and advance cursor. / [RU] Прочитать q.x из упакованных данных и сдвинуть курсор.
					jointPtr->q.x = *jointframe++;
				}

				// [EN] QY animated? / [RU] QY анимирован?
				if ( animBits & ANIM_QY ) {
					// [EN] Read q.y from packed data and advance cursor. / [RU] Прочитать q.y из упакованных данных и сдвинуть курсор.
					jointPtr->q.y = *jointframe++;
				}

				// [EN] QZ animated? / [RU] QZ анимирован?
				if ( animBits & ANIM_QZ ) {
					// [EN] Read q.z from last packed quaternion component. / [RU] Прочитать q.z из последней упакованной компоненты кватерниона.
					jointPtr->q.z = *jointframe;
				}

				// [EN] Recompute quaternion w from x,y,z via CalcW after modifying any component. / [RU] Пересчитать кватернион w из x,y,z через CalcW после изменения компонент.
				jointPtr->q.w = jointPtr->q.CalcW();
			}
		}
	}
}

/*
====================
idMD5Anim::CheckModelHierarchy
====================
*/
/*
================
[EN] idMD5Anim::CheckModelHierarchy: validates that a render model's skeleton
     matches this animation's joint layout at load time. Errors (gameLocal.Error,
     fatal) if joint count differs, if any `modelJoints[i].name` string pointer
     differs from global interned `animationLib.JointName(jointInfo[i].nameIndex)`
     (equal names share pointers via the joint intern table), or if the model
     joint's parent index (pointer difference modelJoints[i].parent -
     modelJoints, or -1 for NULL parent) differs from jointInfo[i].parentNum.
     Prevents playing an animation on an incompatible skeleton (would deform
     monsters/weapons wrongly); only validation/diagnostic, no normal gameplay
     effect when model and animation match.
[RU] idMD5Anim::CheckModelHierarchy: проверяет, что скелет модели рендера
     совпадает с раскладкой суставов анимации при загрузке. Выдаёт
     gameLocal.Error (фатально), если число суставов отличается, если указатель
     строки modelJoints[i].name не совпадает с глобальным интернированным
     animationLib.JointName(jointInfo[i].nameIndex) (одинаковые имена имеют
     общий указатель через таблицу интернирования), или если индекс родителя
     сустава модели (разность указателей modelJoints[i].parent - modelJoints,
     либо -1 при NULL) не равен jointInfo[i].parentNum. Не даёт проигрывать
     анимацию на несовместимом скелете (иначе монстры/оружие деформировались бы
     неправильно); только проверка/диагностика, при совпадении на геймплей не
     влияет.
@param model [EN] Render model whose joints are checked / [RU] Модель рендера, чьи суставы проверяются
================
*/
void idMD5Anim::CheckModelHierarchy( const idRenderModel *model ) const {
	// [EN] Local loop index i over joints. / [RU] Локальный индекс цикла i по суставам.
	int	i;
	// [EN] Local variable: global joint name index of animation joint i. / [RU] Локальная переменная: глобальный индекс имени сустава анимации i.
	int	jointNum;
	// [EN] Local variable: computed parent index of model joint i (-1 for root). / [RU] Локальная переменная: вычисленный индекс родителя сустава модели i (-1 для корня).
	int	parent;

	// [EN] Joint counts must match exactly. / [RU] Число суставов должно точно совпадать.
	if ( jointInfo.Num() != model->NumJoints() ) {
		// [EN] Fatal error: model and animation have different joint counts. / [RU] Фатальная ошибка: разное число суставов у модели и анимации.
		gameLocal.Error( "Model '%s' has different # of joints than anim '%s'", model->Name(), name.c_str() );
	}

	// [EN] Local pointer to render model's joint array (name + parent pointers). / [RU] Локальный указатель на массив суставов модели рендера (указатели имя + родитель).
	const idMD5Joint *modelJoints = model->GetJoints();
	// [EN] Loop over all joints in animation order. / [RU] Цикл по всем суставам в порядке анимации.
	for( i = 0; i < jointInfo.Num(); i++ ) {
		// [EN] Get global interned joint-name index stored in animation's jointInfo[i]. / [RU] Получить глобальный индекс имени сустава из jointInfo[i] анимации.
		jointNum = jointInfo[ i ].nameIndex;
		// [EN] Compare interned name pointers: model joint name must equal animationLib.JointName(jointNum). / [RU] Сравнить интернированные указатели имён: имя сустава модели должно совпадать с animationLib.JointName(jointNum).
		if ( modelJoints[ i ].name != animationLib.JointName( jointNum ) ) {
			// [EN] Fatal error: joint names differ between model and animation at index i. / [RU] Фатальная ошибка: имена суставов модели и анимации различаются по индексу i.
			gameLocal.Error( "Model '%s''s joint names don't match anim '%s''s", model->Name(), name.c_str() );
		}
		// [EN] Does model joint i have a parent pointer? / [RU] Есть ли у сустава модели i указатель на родителя?
		if ( modelJoints[ i ].parent ) {
			// [EN] Parent index = pointer difference between parent joint entry and array start. / [RU] Индекс родителя = разность указателей между записью родителя и началом массива.
			parent = modelJoints[ i ].parent - modelJoints;
		// [EN] No parent pointer means root joint (index -1). / [RU] Нет указателя родителя — корневой сустав (индекс -1).
		} else {
			// [EN] Set parent index -1 for root. / [RU] Установить индекс родителя -1 для корня.
			parent = -1;
		}
		// [EN] Model parent hierarchy must match animation's parentNum for joint i. / [RU] Иерархия родителей модели должна совпадать с parentNum анимации для сустава i.
		if ( parent != jointInfo[ i ].parentNum ) {
			// [EN] Fatal error: model and animation joint hierarchies differ. / [RU] Фатальная ошибка: иерархии суставов модели и анимации различаются.
			gameLocal.Error( "Model '%s' has different joint hierarchy than anim '%s'", model->Name(), name.c_str() );
		}
	}
}

/***********************************************************************

	idAnimManager

***********************************************************************/

/*
====================
idAnimManager::idAnimManager
====================
*/
/*
================
[EN] idAnimManager::idAnimManager: constructor; member objects (animations hash table, jointnames list, jointnamesHash index) self-initialize to empty, leaving the body empty. The manager owns all loaded idMD5Anim objects and the global joint-name table used by every model definition/animator.
[RU] idAnimManager::idAnimManager: конструктор; члены (хеш-таблица animations, список jointnames, индекс jointnamesHash) сами инициализируются пустыми, тело пустое. Менеджер владеет всеми загруженными idMD5Anim и глобальной таблицей имён суставов для всех моделей/аниматоров.
================
*/
idAnimManager::idAnimManager() {
}

/*
====================
idAnimManager::~idAnimManager
====================
*/
/*
================
[EN] idAnimManager::~idAnimManager: destructor calls Shutdown() to delete all cached animations and clear/free the joint-name table and hash before the global manager is destroyed at program/DLL teardown. Affects only animation resource memory cleanup.
[RU] idAnimManager::~idAnimManager: деструктор вызывает Shutdown() для удаления всех кэшированных анимаций и очистки/освобождения таблицы имён суставов и хеша при завершении программы/DLL. Влияет только на очистку памяти ресурсов анимаций.
================
*/
idAnimManager::~idAnimManager() {
	// [EN] Release all cached animation data and joint-name tables. / [RU] Освободить все кэшированные данные анимаций и таблицы имён суставов.
	Shutdown();
}

/*
====================
idAnimManager::Shutdown
====================
*/
/*
================
[EN] idAnimManager::Shutdown: global cleanup called at shutdown (and destructor). Deletes every cached idMD5Anim object owned by the animations hash table via DeleteContents(), clears interned joint names list jointnames, and frees the jointnamesHash hash index. Any still-referenced animation is force-freed here; joint name strings disappear with it. Only resource cleanup; no active gameplay should be running at this point.
[RU] idAnimManager::Shutdown: глобальная очистка при завершении работы (и в деструкторе). Удаляет все кэшированные объекты idMD5Anim в хеш-таблице animations через DeleteContents(), очищает список интернированных имён jointnames и освобождает хеш-индекс jointnamesHash. Любая ещё используемая анимация принудительно освобождается; строки имён суставов исчезают вместе с таблицей. Только очистка ресурсов; активный геймплей в этот момент уже не идёт.
================
*/
void idAnimManager::Shutdown( void ) {
	// [EN] Delete all idMD5Anim pointers stored in the cache and clear the hash table. / [RU] Удалить все указатели idMD5Anim из кэша и очистить хеш-таблицу.
	animations.DeleteContents();
	// [EN] Clear global interned joint-name string list. / [RU] Очистить глобальный список интернированных имён суставов.
	jointnames.Clear();
	// [EN] Free joint name hash index memory. / [RU] Освободить память хеш-индекса имён суставов.
	jointnamesHash.Free();
}

/*
====================
idAnimManager::GetAnim
====================
*/
/*
================
[EN] idAnimManager::GetAnim: returns the cached idMD5Anim for an animation
     filename, loading it on first request. Looks up name in the animations hash
     table; if found returns stored pointer (which may be NULL for a previously
     failed load!). If not found: extracts filename extension; unless extension
     equals MD5_ANIM_EXT returns NULL without caching. Otherwise allocates
     `new idMD5Anim`, calls LoadAnim(filename); on failure logs warning
     "Couldn't load anim", deletes object and sets anim=NULL. Stores the result
     (object or NULL) in animations under filename, then returns anim.
     Original quirk: failed loads are cached as NULL and later requests return
     NULL silently without retrying/loading until cache shutdown/flush; note
     also cache key is filename string after extension check. Used by model
     definitions/idAnim code to load shared animation assets once; affects
     which animations are available in game and memory reuse.
[RU] idAnimManager::GetAnim: возвращает кэшированный idMD5Anim для файла
     анимации, загружая его при первом запросе. Ищет имя в хеш-таблице
     animations; если найдено — возвращает сохранённый указатель (может быть
     NULL для ранее неудачной загрузки!). Если не найдено: извлекает
     расширение файла; если расширение не MD5_ANIM_EXT — возвращает NULL без
     кэширования. Иначе создаёт `new idMD5Anim`, вызывает LoadAnim(filename);
     при ошибке пишет предупреждение "Couldn't load anim", удаляет объект и
     ставит anim=NULL. Сохраняет результат (объект или NULL) в animations под
     filename и возвращает anim. Особенность оригинала: неудачные загрузки
     кэшируются как NULL, и последующие запросы тихо возвращают NULL без
     повторной попытки/загрузки до очистки кэша; ключ — строка filename после
     проверки расширения. Используется определениями моделей/idAnim для
     однократной загрузки общих анимаций; влияет на доступность анимаций в игре
     и переиспользование памяти.
@param name [EN] Animation filename/path requested (must end with MD5_ANIM_EXT) / [RU] Запрошенный файл/путь анимации (должен оканчиваться на MD5_ANIM_EXT)
@return [EN] Loaded/cached animation pointer or NULL / [RU] Указатель загруженной/кэшированной анимации или NULL
================
*/
idMD5Anim *idAnimManager::GetAnim( const char *name ) {
	// [EN] Local pointer: receives address of the stored hash-table value pointer. / [RU] Локальный указатель: получает адрес указателя значения в хеш-таблице.
	idMD5Anim **animptrptr;
	// [EN] Local pointer: animation object to return. / [RU] Локальный указатель: возвращаемый объект анимации.
	idMD5Anim *anim;

	// see if it has been asked for before
	// [EN] Existing comment "see if it has been asked for before" above translated: initialize lookup pointer to NULL before cache lookup. / [RU] Перевод комментария «see if it has been asked for before» выше: инициализировать указатель поиска NULL перед обращением к кэшу.
	animptrptr = NULL;
	// [EN] Is name already present in the animation cache hash table? / [RU] Имя уже есть в хеш-таблице кэша анимаций?
	if ( animations.Get( name, &animptrptr ) ) {
		// [EN] Retrieve cached pointer (may be NULL if earlier load failed). / [RU] Получить кэшированный указатель (может быть NULL после неудачной загрузки).
		anim = *animptrptr;
	// [EN] Not cached yet: validate extension and load file. / [RU] В кэше ещё нет: проверить расширение и загрузить файл.
	} else {
		// [EN] Local string: extracted file extension for validation. / [RU] Локальная строка: извлечённое расширение файла для проверки.
		idStr extension;
		// [EN] Local string: animation filename copy, also cache key on success/failure. / [RU] Локальная строка: копия имени файла анимации, также ключ кэша при успехе/неудаче.
		idStr filename = name;

		// [EN] Extract extension (after last dot) from filename into extension. / [RU] Извлечь расширение (после последней точки) из filename в extension.
		filename.ExtractFileExtension( extension );
		// [EN] Only files with MD5 animation extension are accepted by the animation manager. / [RU] Менеджер анимаций принимает только файлы с расширением MD5-анимации.
		if ( extension != MD5_ANIM_EXT ) {
			// [EN] Wrong extension: return NULL without caching the request. / [RU] Неверное расширение: вернуть NULL, не кэшируя запрос.
			return NULL;
		}

		// [EN] Allocate a new empty MD5 animation object. / [RU] Выделить новый пустой объект MD5-анимации.
		anim = new idMD5Anim();
		// [EN] Try to load the animation file from disk; if it fails handle below. / [RU] Попытаться загрузить файл анимации с диска; при неудаче обработать ниже.
		if ( !anim->LoadAnim( filename ) ) {
			// [EN] Log warning with filename for failed load. / [RU] Вывести предупреждение с именем файла при ошибке загрузки.
			gameLocal.Warning( "Couldn't load anim: '%s'", filename.c_str() );
			// [EN] Delete the partly initialized animation object on failure. / [RU] Удалить частично созданный объект анимации при ошибке.
			delete anim;
			// [EN] Store NULL result (failure is cached below as a NULL entry in original). / [RU] Записать NULL-результат (неудача ниже кэшируется как NULL-запись, как в оригинале).
			anim = NULL;
		}
		// [EN] Insert result (valid pointer or NULL on failed load) into cache under filename; note successful load stores under filename same as name. / [RU] Вставить результат (указатель или NULL при ошибке) в кэш под filename; при успехе ключ совпадает с name.
		animations.Set( filename, anim );
	}

	// [EN] Return cached/loaded animation pointer (may be NULL). / [RU] Вернуть кэшированный/загруженный указатель анимации (может быть NULL).
	return anim;
}

/*
================
idAnimManager::ReloadAnims
================
*/
/*
================
[EN] idAnimManager::ReloadAnims: refreshes every successfully cached animation
     by calling Reload() on each non-NULL idMD5Anim pointer in the animations
     hash table (iterating by index so it accesses values, not keys). NULL
     entries cached from failed loads are skipped (and thus not retried).
     Developer reload command helper so edited .md5anim files are reread;
     affects subsequent animation playback/poses, no savegame data.
[RU] idAnimManager::ReloadAnims: обновляет все успешно кэшированные анимации,
     вызывая Reload() у каждого ненулевого указателя idMD5Anim в хеш-таблице
     animations (перебор по индексу, доступ к значениям, а не ключам).
     NULL-записи от неудачных загрузок пропускаются (и не повторяются).
     Помощник команды перезагрузки для разработчика: изменённые .md5anim
     перечитываются; влияет на последующее воспроизведение/позы, не на
     сохранения.
================
*/
void idAnimManager::ReloadAnims( void ) {
	// [EN] Local loop index i over all cached hash entries. / [RU] Локальный индекс i по всем записям кэша.
	int			i;
	// [EN] Local pointer: address of value pointer stored at current hash index. / [RU] Локальный указатель: адрес указателя значения текущей записи хеша.
	idMD5Anim	**animptr;

	// [EN] Iterate every occupied index in the animation hash table. / [RU] Пройти каждый занятый индекс хеш-таблицы анимаций.
	for( i = 0; i < animations.Num(); i++ ) {
		// [EN] Get pointer-to-value slot at hash index i (NULL if empty). / [RU] Получить слот указателя значения по индексу i (NULL если пусто).
		animptr = animations.GetIndex( i );
		// [EN] Skip empty slots and cached NULL failed-load entries. / [RU] Пропустить пустые слоты и NULL-записи неудачных загрузок.
		if ( animptr && *animptr ) {
			// [EN] Reload animation file from disk using stored name. / [RU] Перезагрузить файл анимации с диска по сохранённому имени.
			( *animptr )->Reload();
		}
	}
}

/*
================
idAnimManager::JointIndex
================
*/
/*
================
[EN] idAnimManager::JointIndex: interns a joint name globally and returns its
     stable integer index. Computes hash for name; scans hash bucket chain via
     First/Next starting at hash, comparing interned strings with Cmp; if equal
     returns existing index. Otherwise appends name to jointnames list, adds
     bucket mapping hash -> new index in jointnamesHash, and returns the new
     index. Every animation/model/animator uses these indexes as joint name IDs
     so matching names share compact IDs/pointers; affects joint/hierarchy
     matching, name comparisons and animation data loading.
[RU] idAnimManager::JointIndex: интернирует имя сустава глобально и возвращает
     его стабильный целочисленный индекс. Вычисляет хеш имени; проходит цепочку
     корзины через First/Next от hash, сравнивая строки Cmp; при равенстве
     возвращает существующий индекс. Иначе добавляет имя в список jointnames,
     добавляет в jointnamesHash связь hash -> новый индекс и возвращает новый
     индекс. Все анимации/модели/аниматоры используют эти индексы как ID имён
     суставов, поэтому одинаковые имена получают общие компактные ID/указатели;
     влияет на сопоставление суставов/иерархий, сравнение имён и загрузку
     анимаций.
@param name [EN] Joint name C-string to intern / [RU] C-строка имени сустава для интернирования
@return [EN] Stable unique index for this name / [RU] Стабильный уникальный индекс имени
================
*/
int	idAnimManager::JointIndex( const char *name ) {
	// [EN] Local variables: index i and computed hash bucket. / [RU] Локальные переменные: индекс i и вычисленная корзина хеша.
	int i, hash;

	// [EN] Compute hash key for the joint name in the joint names hash index. / [RU] Вычислить хеш-ключ имени сустава в индексе jointnamesHash.
	hash = jointnamesHash.GenerateKey( name );
	// [EN] Walk all interned names in this hash bucket chain (First -> Next until -1). / [RU] Пройти все интернированные имена в цепочке корзины (First -> Next до -1).
	for ( i = jointnamesHash.First( hash ); i != -1; i = jointnamesHash.Next( i ) ) {
		// [EN] Does interned name i exactly match requested name? / [RU] Совпадает ли интернированное имя i с запрошенным?
		if ( jointnames[i].Cmp( name ) == 0 ) {
			// [EN] Already interned: return existing stable index. / [RU] Уже интернировано: вернуть существующий стабильный индекс.
			return i;
		}
	}

	// [EN] New name: append string to jointnames list; i gets its new index. / [RU] Новое имя: добавить строку в список jointnames; i получает новый индекс.
	i = jointnames.Append( name );
	// [EN] Register new index in hash bucket for future lookups. / [RU] Зарегистрировать новый индекс в корзине хеша для будущих поисков.
	jointnamesHash.Add( hash, i );
	// [EN] Return new joint name index. / [RU] Вернуть новый индекс имени сустава.
	return i;
}

/*
================
idAnimManager::JointName
================
*/
/*
================
[EN] idAnimManager::JointName: returns the interned joint-name string pointer
     for a global joint index (as produced by JointIndex). No bounds check in
     original (caller must pass valid index); used in animation/model hierarchy
     comparisons (e.g. CheckModelHierarchy pointer comparison) and joint name
     lookup. Read-only accessor affecting data interpretation, not gameplay
     directly.
[RU] idAnimManager::JointName: возвращает указатель интернированной строки имени
     сустава по глобальному индексу (из JointIndex). В оригинале без проверки
     границ (вызывающий обязан передать корректный индекс); используется в
     сравнениях иерархий анимации/модели (например, сравнение указателей в
     CheckModelHierarchy) и поиске имён суставов. Read-only аксессор, влияет на
     интерпретацию данных, не на геймплей напрямую.
@param index [EN] Global joint name index / [RU] Глобальный индекс имени сустава
@return [EN] Interned C-string joint name / [RU] Интернированная C-строка имени сустава
================
*/
const char *idAnimManager::JointName( int index ) const {
	// [EN] Return interned name string for index. / [RU] Вернуть интернированную строку имени по индексу.
	return jointnames[ index ];
}

/*
================
idAnimManager::ListAnims
================
*/
/*
================
[EN] idAnimManager::ListAnims: developer console/diagnostic function printing
     memory statistics for all cached animations. Loops all hash-table indices;
     for each non-NULL animation prints a line "bytes : refs : name" using
     anim->Size(), NumRefs(), Name(), accumulates total bytes and count. Then
     computes joint-name table memory: jointnames.Size() + jointnamesHash.Size()
     + sum of jointnames[i].Size() strings. Finally prints total animation bytes
     in count anims and total joint-name bytes in jointnames.Num() names.
     Console output only; no gameplay state changes.
[RU] idAnimManager::ListAnims: отладочная консольная функция, печатающая
     статистику памяти всех кэшированных анимаций. Перебирает все индексы
     хеш-таблицы; для каждой ненулевой анимации печатает строку
     "байты : ссылки : имя" по anim->Size(), NumRefs(), Name(), накапливает
     общие байты и счётчик. Затем считает память таблицы имён суставов:
     jointnames.Size() + jointnamesHash.Size() + сумма jointnames[i].Size().
     В конце печатает общие байты анимаций в count анимациях и байты имён
     суставов в jointnames.Num() именах. Только вывод в консоль; состояние игры
     не меняется.
================
*/
void idAnimManager::ListAnims( void ) const {
	// [EN] Local loop index i over animations/jointnames. / [RU] Локальный индекс i по animations/jointnames.
	int			i;
	// [EN] Local pointer: address of current hash-table value slot. / [RU] Локальный указатель: адрес текущего слота значения хеш-таблицы.
	idMD5Anim	**animptr;
	// [EN] Local pointer: current animation object. / [RU] Локальный указатель: текущий объект анимации.
	idMD5Anim	*anim;
	// [EN] Local size_t: accumulated memory of all listed animations. / [RU] Локальный size_t: накопленная память всех перечисленных анимаций.
	size_t		size;
	// [EN] Local size_t: size of one animation. / [RU] Локальный size_t: размер одной анимации.
	size_t		s;
	// [EN] Local size_t: accumulated memory of joint names table/hash/strings. / [RU] Локальный size_t: накопленная память таблицы/хеша/строк имён суставов.
	size_t		namesize;
	// [EN] Local int: count of listed animations. / [RU] Локальный int: число перечисленных анимаций.
	int			num;

	// [EN] Initialize animation count to 0. / [RU] Обнулить счётчик анимаций.
	num = 0;
	// [EN] Initialize accumulated animation bytes to 0. / [RU] Обнулить накопленные байты анимаций.
	size = 0;
	// [EN] Loop over every hash-table index. / [RU] Цикл по всем индексам хеш-таблицы.
	for( i = 0; i < animations.Num(); i++ ) {
		// [EN] Get pointer-to-value at index i. / [RU] Получить указатель на значение по индексу i.
		animptr = animations.GetIndex( i );
		// [EN] Only process occupied slots with non-NULL animation pointer. / [RU] Обрабатывать только занятые слоты с ненулевым указателем анимации.
		if ( animptr && *animptr ) {
			// [EN] Local animation pointer from slot. / [RU] Локальный указатель анимации из слота.
			anim = *animptr;
			// [EN] Compute total estimated memory of this animation (sizeof + Allocated). / [RU] Вычислить общую оценку памяти анимации (sizeof + Allocated).
			s = anim->Size();
			// [EN] Print one line: size in bytes, reference count and animation name. / [RU] Вывести строку: размер в байтах, счётчик ссылок и имя анимации.
			gameLocal.Printf( "%8d bytes : %2d refs : %s\n", s, anim->NumRefs(), anim->Name() );
			// [EN] Add this animation's bytes to total. / [RU] Прибавить байты анимации к итогу.
			size += s;
			// [EN] Count this animation. / [RU] Учесть эту анимацию.
			num++;
		}
	}

	// [EN] Start joint-name memory total with list and hash structures' sizes. / [RU] Начать подсчёт памяти имён суставов с размеров списка и хеша.
	namesize = jointnames.Size() + jointnamesHash.Size();
	// [EN] Loop over all interned joint name strings. / [RU] Цикл по всем интернированным строкам имён суставов.
	for( i = 0; i < jointnames.Num(); i++ ) {
		// [EN] Add allocated size of each joint name string. / [RU] Прибавить выделенный размер каждой строки имени сустава.
		namesize += jointnames[ i ].Size();
	}

	// [EN] Print total bytes used by num animations. / [RU] Вывести общие байты, занятые num анимациями.
	gameLocal.Printf( "\n%d memory used in %d anims\n", size, num );
	// [EN] Print total bytes used by jointnames.Num() interned names. / [RU] Вывести общие байты, занятые jointnames.Num() интернированными именами.
	gameLocal.Printf( "%d memory used in %d joint names\n", namesize, jointnames.Num() );
}

/*
================
idAnimManager::FlushUnusedAnims
================
*/
/*
================
[EN] idAnimManager::FlushUnusedAnims: frees cached animations that no idAnim
     references anymore. First pass over all animation hash entries collects
     pointers whose NumRefs() <= 0 into local removeAnims list (NULL entries
     from failed loads are skipped by the *animptr check). Second pass removes
     each collected animation from the hash table using its Name() key and
     deletes the idMD5Anim object. Interned joint names are not removed here.
     Frees memory of unused animation assets; if a flushed animation is later
     requested by GetAnim it must be loaded again from disk. Affects resource
     memory/reload behavior, not current gameplay logic.
[RU] idAnimManager::FlushUnusedAnims: освобождает кэшированные анимации, на
     которые больше не ссылается ни один idAnim. Первый проход по всем записям
     хеш-таблицы собирает указатели с NumRefs() <= 0 в локальный список
     removeAnims (NULL-записи неудачных загрузок пропускаются проверкой
     *animptr). Второй проход удаляет каждую собранную анимацию из хеш-таблицы
     по ключу Name() и удаляет объект idMD5Anim. Интернированные имена суставов
     здесь не удаляются. Освобождает память неиспользуемых ресурсов анимаций;
     при последующем запросе GetAnim очищенную анимацию придётся загружать с
     диска заново. Влияет на память ресурсов/перезагрузку, не на текущую логику
     игры.
================
*/
void idAnimManager::FlushUnusedAnims( void ) {
	// [EN] Local loop index i. / [RU] Локальный индекс цикла i.
	int						i;
	// [EN] Local pointer: address of hash-table value slot. / [RU] Локальный указатель: адрес слота значения хеш-таблицы.
	idMD5Anim				**animptr;
	// [EN] Local list: animation pointers selected for removal. / [RU] Локальный список: указатели анимаций, выбранных на удаление.
	idList<idMD5Anim *>		removeAnims;

	// [EN] First pass: scan all animation hash entries. / [RU] Первый проход: перебрать все записи кэша анимаций.
	for( i = 0; i < animations.Num(); i++ ) {
		// [EN] Get value slot at index i. / [RU] Получить слот значения по индексу i.
		animptr = animations.GetIndex( i );
		// [EN] Skip empty and cached-NULL slots. / [RU] Пропустить пустые и NULL-слоты.
		if ( animptr && *animptr ) {
			// [EN] Reference count <= 0 means no idAnim owns this animation. / [RU] Счётчик ссылок <= 0 означает, что анимацию не использует ни один idAnim.
			if ( ( *animptr )->NumRefs() <= 0 ) {
				// [EN] Add unused animation pointer to removal list. / [RU] Добавить неиспользуемый указатель анимации в список удаления.
				removeAnims.Append( *animptr );
			}
		}
	}

	// [EN] Second pass: process every animation selected for removal. / [RU] Второй проход: обработать все выбранные на удаление анимации.
	for( i = 0; i < removeAnims.Num(); i++ ) {
		// [EN] Remove its hash-table entry using stored animation name as key. / [RU] Удалить запись из хеш-таблицы по сохранённому имени анимации.
		animations.Remove( removeAnims[ i ]->Name() );
		// [EN] Delete the idMD5Anim object, freeing its arrays/name memory. / [RU] Удалить объект idMD5Anim, освободив его массивы/имя.
		delete removeAnims[ i ];
	}
}
