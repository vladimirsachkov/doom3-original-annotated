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
[EN] File overview (RenderWindow.cpp): implementation of idRenderWindow, a GUI
     window that draws a small live 3D scene (one model, optional looping
     animation, one light) inside an interface rectangle. Used for animated
     menu/PDA/background props; changes only the GUI preview, not the game world.
[RU] Обзор файла (RenderWindow.cpp): реализация idRenderWindow — окна GUI,
     рисующего небольшую живую 3D-сцену (модель, необязательная зацикленная
     анимация, один свет) внутри прямоугольника интерфейса. Используется для
     анимированных объектов меню/PDA/фона; меняет только предпросмотр GUI, а не
     игровой мир.
=============================================================================
*/
#include "../idlib/precompiled.h"
#pragma hdrstop

// [EN] Include device context (drawing/size) definitions used by the base window. / [RU] Подключение контекста устройства (отрисовка/размер), используемого базовым окном.
#include "DeviceContext.h"
// [EN] Include base idWindow declaration for widget behavior. / [RU] Подключение объявления базового idWindow для поведения виджета.
#include "Window.h"
// [EN] Include local user interface declaration for GUI ownership/state. / [RU] Подключение объявления локального интерфейса для владения GUI/состояния.
#include "UserInterfaceLocal.h"
// [EN] Include this class declaration (members, command signatures). / [RU] Подключение объявления этого класса (поля, сигнатуры методов).
#include "RenderWindow.h"

/*
====================
idRenderWindow::idRenderWindow
[EN] Constructor with device context: stores the drawing context and owning GUI
     and runs CommonInit to allocate the private render world and defaults. Only
     creates the embedded preview scene for this GUI window.
[RU] Конструктор с контекстом устройства: сохраняет контекст отрисовки и GUI и
     вызывает CommonInit для создания собственного мира рендера и значений по
     умолчанию. Создаёт только встроенную сцену предпросмотра этого окна GUI.
@param d [EN] Device context for 2D GUI drawing / [RU] Контекст устройства для 2D-отрисовки GUI
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
====================
*/
idRenderWindow::idRenderWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Store the device context used by the parent idWindow. / [RU] Сохранить контекст устройства для родительского idWindow.
	dc = d;
	// [EN] Store the owning GUI interface. / [RU] Сохранить интерфейс-владелец GUI.
	gui = g;
	CommonInit();
}

/*
====================
idRenderWindow::idRenderWindow
[EN] GUI-only constructor: stores the GUI pointer and calls CommonInit; the
     device context is inherited/unset by the base class. Same preview behavior.
[RU] Конструктор только с GUI: сохраняет указатель GUI и вызывает CommonInit;
     контекст устройства наследуется/не задаётся базовым классом. То же поведение
     предпросмотра.
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
====================
*/
idRenderWindow::idRenderWindow(idUserInterfaceLocal *g) : idWindow(g) {
	gui = g;
	CommonInit();
}

/*
====================
idRenderWindow::~idRenderWindow
[EN] Destructor: frees the private render world and all entities/lights created
     in it, so closing the GUI window releases its preview GPU/CPU resources.
[RU] Деструктор: освобождает собственный мир рендера и все созданные в нём
     сущности/свет, чтобы закрытие окна GUI освободило ресурсы предпросмотра.
====================
*/
idRenderWindow::~idRenderWindow() {
	renderSystem->FreeRenderWorld( world );
}

/*
====================
idRenderWindow::CommonInit
[EN] CommonInit: allocates a private idRenderWorld and initializes preview
     defaults: needsRender=true (setup on first Draw), white light at (-128,0,0),
     zero model origin, camera viewOffset (-128,0,0), no animation, no model, and
     updateAnimation=true. Prepares the embedded 3D preview only.
[RU] CommonInit: выделяет собственный idRenderWorld и задаёт значения по
     умолчанию: needsRender=true (настройка при первом Draw), белый свет в
     (-128,0,0), нулевой origin модели, камера viewOffset (-128,0,0), без анимации
     и модели, updateAnimation=true. Готовит только встроенный 3D-предпросмотр.
====================
*/
void idRenderWindow::CommonInit() {
	// [EN] Private render world owned by this window (freed in destructor). / [RU] Собственный мир рендера окна (освобождается в деструкторе).
	world = renderSystem->AllocRenderWorld();
	// [EN] Mark the world as not built yet, so PreRender runs full setup on first Draw. / [RU] Пометить мир как несобранный, чтобы PreRender выполнил настройку при первом Draw.
	needsRender = true;
	// [EN] Default light position (x,y,z,w) in the private preview world. / [RU] Позиция света по умолчанию (x,y,z,w) в мире предпросмотра.
	lightOrigin = idVec4(-128.0f, 0.0f, 0.0f, 1.0f);
	// [EN] Default light color: white RGBA (RGB used for light). / [RU] Цвет света по умолчанию: белый RGBA (RGB используется светом).
	lightColor = idVec4(1.0f, 1.0f, 1.0f, 1.0f);
	// [EN] Model origin starts at zero (model centered at world origin). / [RU] Origin модели начинается с нуля (модель в центре мира).
	modelOrigin.Zero();
	// [EN] Default camera position in the private world (looking along +X). / [RU] Позиция камеры по умолчанию в собственном мире (взгляд вдоль +X).
	viewOffset = idVec4(-128.0f, 0.0f, 0.0f, 1.0f);
	// [EN] No animation resource loaded yet. / [RU] Ресурс анимации пока не загружен.
	modelAnim = NULL;
	// [EN] Current animation length in ms (0 until BuildAnimation). / [RU] Длительность текущей анимации в мс (0 до BuildAnimation).
	animLength = 0;
	// [EN] Time when current animation loop ends (-1 before animation setup). / [RU] Время окончания текущего цикла анимации (-1 до настройки).
	animEndTime = -1;
	// [EN] Render-world entity handle for the model; -1 means not added yet. / [RU] Хэндл сущности модели в мире рендера; -1 — ещё не добавлена.
	modelDef = -1;
	// [EN] Animation needs initial setup in BuildAnimation. / [RU] Анимации нужна начальная настройка в BuildAnimation.
	updateAnimation = true;
}


/*
====================
idRenderWindow::BuildAnimation
[EN] One-time animation setup: when updateAnimation is true and both animName
     and animClass are set, allocates joint matrices for the model, looks up the
     animation via gameEdit and stores its length/end time. Affects only the
     animated preview model in this GUI window.
[RU] Однократная настройка анимации: если updateAnimation истинно и заданы
     animName и animClass, выделяет матрицы суставов, находит анимацию через
     gameEdit и сохраняет длительность/время окончания. Влияет только на
     анимированную модель предпросмотра этого окна GUI.
@param time [EN] Current GUI time in ms used as animation start / [RU] Текущее время GUI в мс как старт анимации
====================
*/
void idRenderWindow::BuildAnimation(int time) {

	// [EN] Skip if animation is already built. / [RU] Пропустить, если анимация уже построена.
	if (!updateAnimation) {
		return;
	}

	// [EN] Both animation and class names are required to look up the animation. / [RU] Нужны оба имени — анимации и класса — для поиска анимации.
	if (animName.Length() && animClass.Length()) {
	// [EN] Request joint count from the model for animation matrix allocation. / [RU] Получить число суставов модели для выделения матриц анимации.
		worldEntity.numJoints = worldEntity.hModel->NumJoints();
	// [EN] Allocate joint matrices for all model joints (16-byte aligned); stored in worldEntity.joints. / [RU] Выделить матрицы для всех суставов модели (выравнивание 16); хранятся в worldEntity.joints.
		worldEntity.joints = ( idJointMat * )Mem_Alloc16( worldEntity.numJoints * sizeof( *worldEntity.joints ) );
	// [EN] Look up the animation asset by entity class and animation name. / [RU] Найти ресурс анимации по классу сущности и имени анимации.
		modelAnim = gameEdit->ANIM_GetAnimFromEntityDef(animClass, animName);
		if (modelAnim) {
	// [EN] Store animation length in ms for looping. / [RU] Сохранить длительность анимации в мс для зацикливания.
			animLength = gameEdit->ANIM_GetLength(modelAnim);
	// [EN] First loop ends at current time + animation length. / [RU] Первый цикл заканчивается в текущее время + длительность анимации.
			animEndTime = time + animLength;
		}
	}
	// [EN] Mark animation setup complete so BuildAnimation runs only once. / [RU] Отметить настройку анимации завершённой, чтобы BuildAnimation выполнялась один раз.
	updateAnimation = false;

}

/*
====================
idRenderWindow::PreRender
[EN] Lazily builds the private preview scene once (needsRender): clears the
     render world, creates a light from lightOrigin/lightColor spawnargs, creates
     a func_static model entity from modelName/modelOrigin/modelRotate and adds
     both to the private world. Re-running duplicates entities (original behavior).
[RU] Лениво строит сцену предпросмотра один раз (needsRender): очищает мир,
     создаёт свет из spawnargs lightOrigin/lightColor, сущность func_static из
     modelName/modelOrigin/modelRotate и добавляет обе в мир. Повторный запуск
     дублирует сущности (так в оригинале).
====================
*/
void idRenderWindow::PreRender() {
	if (needsRender) {
	// [EN] Start with an empty map-derived world (no BSP level, only entities/lights). / [RU] Начать с пустого мира без BSP-карты (только сущности/свет).
		world->InitFromMap( NULL );
	// [EN] Temporary spawnArgs dictionary used to parse light/model properties. / [RU] Временный словарь spawnArgs для разбора свойств света/модели.
		idDict spawnArgs;
	// [EN] Set light class and name for the temporary light entity. / [RU] Задать класс и имя временной сущности света.
		spawnArgs.Set("classname", "light");
		spawnArgs.Set("name", "light_1");
	// [EN] Pass lightOrigin as the spawn origin string. / [RU] Передать lightOrigin строкой как origin спавна.
		spawnArgs.Set("origin", lightOrigin.ToVec3().ToString());
	// [EN] Pass light RGB color as _color spawn arg. / [RU] Передать RGB-цвет как spawn-аргумент _color.
		spawnArgs.Set("_color", lightColor.ToVec3().ToString());
	// [EN] Parse spawnArgs into a renderLight_t description (shader, origin, color, falloff). / [RU] Разобрать spawnArgs в описание renderLight_t (шейдер, origin, цвет, спад).
		gameEdit->ParseSpawnArgsToRenderLight( &spawnArgs, &rLight );
	// [EN] Add the light to the private render world and keep its handle in lightDef. / [RU] Добавить свет в собственный мир рендера и сохранить его хэндл в lightDef.
		lightDef = world->AddLightDef( &rLight );
	// [EN] Warn if the GUI did not specify a model for this render window. / [RU] Предупредить, если в GUI не задана модель для окна рендера.
		if ( !modelName[0] ) {
			common->Warning( "Window '%s' in gui '%s': no model set", GetName(), GetGui()->GetSourceFile() );
		}
	// [EN] Reset the model render entity structure before filling it. / [RU] Сбросить структуру renderEntity модели перед заполнением.
		memset( &worldEntity, 0, sizeof( worldEntity ) );
	// [EN] Clear previous spawn args to build model entity spawn args. / [RU] Очистить прежние spawnArgs для сборки аргументов сущности модели.
		spawnArgs.Clear();
	// [EN] Set model entity class, model name, and origin spawn args. / [RU] Задать класс сущности, имя модели и origin в spawn args.
		spawnArgs.Set("classname", "func_static");
		spawnArgs.Set("model", modelName);
		spawnArgs.Set("origin", modelOrigin.c_str());
	// [EN] Parse model spawn args into renderEntity_t (hModel, origin, etc.). / [RU] Разобрать spawn args модели в renderEntity_t (hModel, origin и т.д.).
		gameEdit->ParseSpawnArgsToRenderEntity( &spawnArgs, &worldEntity );
	// [EN] If a valid model was found, set its rotation, shader parms and add it to the world. / [RU] Если модель найдена, задать поворот, шейдерные параметры и добавить в мир.
		if ( worldEntity.hModel ) {
	// [EN] Convert modelRotate Euler angles into a rotation matrix for the entity axis. / [RU] Преобразовать углы Эйлера modelRotate в матрицу поворота оси сущности.
			idVec3 v = modelRotate.ToVec3();
			worldEntity.axis = v.ToMat3();
	// [EN] Enable all four shader parameters (default 1) so shaders/animations display normally. / [RU] Включить четыре шейдерных параметра (1) для нормального отображения шейдеров/анимаций.
			worldEntity.shaderParms[0] = 1;
			worldEntity.shaderParms[1] = 1;
			worldEntity.shaderParms[2] = 1;
			worldEntity.shaderParms[3] = 1;
	// [EN] Add the model entity to the private world and store its handle in modelDef. / [RU] Добавить сущность модели в мир и сохранить её хэндл в modelDef.
			modelDef = world->AddEntityDef( &worldEntity );
		}
	// [EN] Scene setup done; PreRender will not rebuild until needsRender is set again. / [RU] Сцена собрана; PreRender не будет пересобирать её до повторной установки needsRender.
		needsRender = false;
	}
}

/*
====================
idRenderWindow::Render
[EN] Per-frame update of the private preview: moves light and updates RGB shader
     parms, updates/creates animation frame for the model, sets model rotation
     from modelRotate and sends updated light/entity definitions to the world.
     Affects only the 3D preview displayed inside this GUI window.
[RU] Покадровое обновление предпросмотра: двигает свет и обновляет RGB-параметры
     шейдера, обновляет/создаёт кадр анимации модели, задаёт поворот из
     modelRotate и отправляет обновлённые свет/сущность в мир. Влияет только на
     3D-предпросмотр этого окна GUI.
@param time [EN] Current GUI time in ms / [RU] Текущее время GUI в мс
====================
*/
void idRenderWindow::Render( int time ) {
	// [EN] Move light to configured lightOrigin. / [RU] Перенести свет в заданный lightOrigin.
	rLight.origin = lightOrigin.ToVec3();
	// [EN] Apply lightColor RGB to the light's shader parameters. / [RU] Применить RGB света к шейдерным параметрам света.
	rLight.shaderParms[SHADERPARM_RED] = lightColor.x();
	rLight.shaderParms[SHADERPARM_GREEN] = lightColor.y();
	rLight.shaderParms[SHADERPARM_BLUE] = lightColor.z();
	// [EN] Push updated light definition to the private render world. / [RU] Отправить обновлённое описание света в собственный мир рендера.
	world->UpdateLightDef(lightDef, &rLight);
	// [EN] Update the model entity only if the model exists. / [RU] Обновлять сущность модели, только если модель существует.
	if ( worldEntity.hModel ) {
	// [EN] Build animation data on first use. / [RU] Построить данные анимации при первом использовании.
		if (updateAnimation) {
			BuildAnimation(time);
		}
		if (modelAnim) {
	// [EN] Loop animation: when time passes animEndTime, advance end time by animLength. / [RU] Зациклить анимацию: когда time проходит animEndTime, сдвинуть конец на animLength.
			if (time > animEndTime) {
				animEndTime = time + animLength;
			}
	// [EN] Generate the animated joint matrices for the current frame. / [RU] Сгенерировать матрицы суставов для текущего кадра анимации.
			gameEdit->ANIM_CreateAnimFrame(worldEntity.hModel, modelAnim, worldEntity.numJoints, worldEntity.joints, animLength - (animEndTime - time), vec3_origin, false );
		}
	// [EN] Update entity rotation from modelRotate angles (pitch, yaw, roll in degrees). / [RU] Обновить поворот сущности из углов modelRotate (pitch, yaw, roll в градусах).
		worldEntity.axis = idAngles(modelRotate.x(), modelRotate.y(), modelRotate.z()).ToMat3();
	// [EN] Send updated model entity to the private render world. / [RU] Отправить обновлённую сущность модели в собственный мир рендера.
		world->UpdateEntityDef(modelDef, &worldEntity);
	}
}




/*
====================
idRenderWindow::Draw
[EN] Draw entry called by the GUI each frame: ensures the scene exists (PreRender),
     updates animation/light (Render), builds a camera view at viewOffset with a
     90-degree horizontal FOV and aspect-correct vertical FOV, viewport = drawRect,
     and renders the private world into the window. Visual preview inside GUI only.
[RU] Точка входа отрисовки, вызываемая GUI каждый кадр: готовит сцену (PreRender),
     обновляет анимацию/свет (Render), строит камеру в viewOffset с горизонтальным
     FOV 90°, вертикальным FOV по соотношению сторон, вьюпорт = drawRect, и рисует
     собственный мир в окно. Только визуальный предпросмотр внутри GUI.
@param time [EN] Current GUI time in ms (drives animation) / [RU] Текущее время GUI в мс (двигает анимацию)
@param x [EN] Window X (unused; refdef uses drawRect) / [RU] X окна (не используется; refdef берёт drawRect)
@param y [EN] Window Y (unused) / [RU] Y окна (не используется)
====================
*/
void idRenderWindow::Draw(int time, float x, float y) {
	// [EN] Build light/model once if needed. / [RU] Один раз собрать свет/модель при необходимости.
	PreRender();
	// [EN] Update light, animation and model transform for this frame. / [RU] Обновить свет, анимацию и трансформацию модели на этот кадр.
	Render(time);

	// [EN] Reset view definition structure before filling camera parameters. / [RU] Сбросить структуру вида перед заполнением параметров камеры.
	memset( &refdef, 0, sizeof( refdef ) );
	// [EN] Camera position in the private world from viewOffset. / [RU] Позиция камеры в собственном мире из viewOffset.
	refdef.vieworg = viewOffset.ToVec3();;
	//refdef.vieworg.Set(-128, 0, 0);

	// [EN] Camera orientation: identity (looking along +X). / [RU] Ориентация камеры: единичная (взгляд вдоль +X).
	refdef.viewaxis.Identity();
	// [EN] Set default shader parameters for the rendered preview. / [RU] Задать шейдерные параметры по умолчанию для отрисовки предпросмотра.
	refdef.shaderParms[0] = 1;
	refdef.shaderParms[1] = 1;
	refdef.shaderParms[2] = 1;
	refdef.shaderParms[3] = 1;

	// [EN] Viewport rectangle in GUI coordinates (window drawRect becomes the 3D viewport). / [RU] Прямоугольник вьюпорта в координатах GUI (drawRect окна становится 3D-вьюпортом).
	refdef.x = drawRect.x;
	refdef.y = drawRect.y;
	refdef.width = drawRect.w;
	refdef.height = drawRect.h;
	// [EN] Horizontal field of view: 90 degrees. / [RU] Горизонтальный угол обзора: 90 градусов.
	refdef.fov_x = 90;
	// [EN] Vertical FOV derived from viewport aspect ratio so the preview is not distorted. / [RU] Вертикальный FOV из соотношения сторон вьюпорта, чтобы предпросмотр не искажался.
	refdef.fov_y = 2 * atan((float)drawRect.h / drawRect.w) * idMath::M_RAD2DEG;

	// [EN] Pass GUI time to the world for animations/shaders. / [RU] Передать время GUI миру для анимаций/шейдеров.
	refdef.time = time;
	// [EN] Render the private world into the GUI window rectangle. / [RU] Отрисовать собственный мир в прямоугольник окна GUI.
	world->RenderScene(&refdef);
}

	// [EN] PostParse: finalizes parsing after .gui load; here just calls base implementation. / [RU] PostParse: завершает разбор после загрузки .gui; здесь только вызов базового метода.
void idRenderWindow::PostParse() {
	idWindow::PostParse();
}

//
//
/*
====================
idRenderWindow::GetWinVarByName
[EN] Exposes render-window properties to GUI scripts/expressions: model, anim,
     lightOrigin, lightColor, modelOrigin, modelRotate, viewOffset and needsRender;
     other names fall back to idWindow. Changing them alters the embedded 3D preview.
[RU] Отдаёт свойства окна рендера скриптам/выражениям GUI: model, anim,
     lightOrigin, lightColor, modelOrigin, modelRotate, viewOffset и needsRender;
     остальные имена — в idWindow. Их изменение меняет встроенный 3D-предпросмотр.
@param _name [EN] Variable name (case-insensitive) / [RU] Имя переменной (без учёта регистра)
@param fixup [EN] Lookup/fixup mode forwarded to base / [RU] Режим поиска/привязки, передаётся базовому
@param owner [EN] Optional output owner window / [RU] Необязательный выходной указатель окна-владельца
@return [EN] Matching GUI variable or base lookup result / [RU] Найденная переменная GUI или результат базового метода
====================
*/
idWinVar *idRenderWindow::GetWinVarByName(const char *_name, bool fixup, drawWin_t** owner ) {
//
	// [EN] "model": model path/name shown in the preview. / [RU] "model": путь/имя модели предпросмотра.
	if (idStr::Icmp(_name, "model") == 0) {
		return &modelName;
	}
	// [EN] "anim": animation name to play on the model. / [RU] "anim": имя анимации для проигрывания.
	if (idStr::Icmp(_name, "anim") == 0) {
		return &animName;
	}
	// [EN] "lightOrigin": light position in the preview world. / [RU] "lightOrigin": позиция света в мире предпросмотра.
	if (idStr::Icmp(_name, "lightOrigin") == 0) {
		return &lightOrigin;
	}
	// [EN] "lightColor": RGB light color. / [RU] "lightColor": RGB-цвет света.
	if (idStr::Icmp(_name, "lightColor") == 0) {
		return &lightColor;
	}
	// [EN] "modelOrigin": model position in the preview world. / [RU] "modelOrigin": позиция модели в мире предпросмотра.
	if (idStr::Icmp(_name, "modelOrigin") == 0) {
		return &modelOrigin;
	}
	// [EN] "modelRotate": Euler rotation angles of the model. / [RU] "modelRotate": углы поворота модели (Эйлер).
	if (idStr::Icmp(_name, "modelRotate") == 0) {
		return &modelRotate;
	}
	// [EN] "viewOffset": camera position used to render the preview. / [RU] "viewOffset": позиция камеры для отрисовки предпросмотра.
	if (idStr::Icmp(_name, "viewOffset") == 0) {
		return &viewOffset;
	}
	// [EN] "needsRender": when true, PreRender rebuilds the preview scene. / [RU] "needsRender": при true PreRender пересобирает сцену предпросмотра.
	if (idStr::Icmp(_name, "needsRender") == 0) {
		return &needsRender;
	}

//
//
	// [EN] Fallback for all other variable names to the base window lookup. / [RU] Остальные имена переменных искать через базовое окно.
	return idWindow::GetWinVarByName(_name, fixup, owner);
//
}

/*
====================
idRenderWindow::ParseInternalVar
[EN] Parses the window-private property "animClass" (entity class used to look
     up the animation); other properties are delegated to idWindow. Controls which
     animation resource the embedded 3D preview uses.
[RU] Разбирает приватное свойство окна "animClass" (класс сущности для поиска
     анимации); остальные свойства — в idWindow. Определяет, какой ресурс анимации
     использует встроенный 3D-предпросмотр.
@param _name [EN] Property name / [RU] Имя свойства
@param src [EN] Parser at property value / [RU] Парсер на значении свойства
@return [EN] True if handled here / [RU] true, если обработано здесь
====================
*/
bool idRenderWindow::ParseInternalVar(const char *_name, idParser *src) {
	if (idStr::Icmp(_name, "animClass") == 0) {
	// [EN] Read the animClass string value into animClass. / [RU] Прочитать строковое значение animClass в поле animClass.
		ParseString(src, animClass);
		return true;
	}
	// [EN] Delegate unknown properties to the base window parser. / [RU] Неизвестные свойства передать базовому парсеру окна.
	return idWindow::ParseInternalVar(_name, src);
}
