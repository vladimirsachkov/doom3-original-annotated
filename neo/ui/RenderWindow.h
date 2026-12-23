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
===============================================================================

	[EN] File overview: GUI window that renders a small 3D scene (a model with
	     optional animation and a light) inside the 2D GUI. It owns a private
	     idRenderWorld created in CommonInit() and freed in the destructor; the
	     render world is populated lazily in PreRender() from GUI properties
	     (model, animClass, lightOrigin/lightColor, modelOrigin, modelRotate,
	     viewOffset) and drawn every frame in Draw() through a renderView_t.
	     Note: this window depends on gameEdit (game edit helpers) for spawnargs
	     parsing and animation frames.

	[RU] Обзор файла: GUI-окно, рисующее небольшую 3D-сцену (модель с
	     необязательной анимацией и источником света) внутри 2D-интерфейса. Владеет
	     собственным idRenderWorld, созданным в CommonInit() и освобождаемым в
	     деструкторе; мир заполняется лениво в PreRender() по свойствам GUI
	     (model, animClass, lightOrigin/lightColor, modelOrigin, modelRotate,
	     viewOffset) и рисуется каждый кадр в Draw() через renderView_t.
	     Замечание: окно зависит от gameEdit (помощники редактора игры) для
	     разбора spawnargs и кадров анимации.

===============================================================================
*/
#ifndef __RENDERWINDOW_H
#define __RENDERWINDOW_H

// [EN] Forward declaration of the owning local user interface.
// [RU] Предварительное объявление владеющего локального интерфейса.
class idUserInterfaceLocal;
/*
====================
[EN] idRenderWindow: window class that embeds a live 3D render world in the GUI
     (used for animated menu props or model previews). Lifecycle: constructed by
     the GUI loader/editor (CommonInit allocates the render world), parsed,
     drawn each frame (PreRender once + Render + RenderScene), destroyed with the
     GUI (destructor frees the render world via renderSystem->FreeRenderWorld).
[RU] idRenderWindow: класс окна, встраивающий живой 3D-мир рендера в GUI
     (используется для анимированных объектов меню или предпросмотра моделей).
     Жизненный цикл: создаётся загрузчиком/редактором GUI (CommonInit выделяет
     мир рендера), разбирается свойствами, рисуется каждый кадр (PreRender один
     раз + Render + RenderScene), уничтожается вместе с GUI (деструктор
     освобождает мир через renderSystem->FreeRenderWorld).
====================
*/
class idRenderWindow : public idWindow {
public:
/*
====================
[EN] Constructor (GUI-only form): stores the GUI pointer and calls CommonInit().
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор (без контекста устройства): запоминает указатель GUI и вызывает CommonInit().
====================
*/
	idRenderWindow(idUserInterfaceLocal *gui);
/*
====================
[EN] Constructor with device context: stores dc and gui, calls CommonInit().
     @param d [EN] device context used for 2D drawing.
              [RU] контекст устройства для 2D-рисования.
     @param gui [EN] owning local user interface.
                [RU] владеющий локальный интерфейс.
[RU] Конструктор с контекстом устройства: запоминает dc и gui, вызывает CommonInit().
====================
*/
	idRenderWindow(idDeviceContext *d, idUserInterfaceLocal *gui);
/*
====================
[EN] Destructor: frees the private render world via renderSystem->FreeRenderWorld(world).
     Note (original behavior): worldEntity.joints allocated with Mem_Alloc16 in
     BuildAnimation() is not freed here, and child render entities/lights are only
     cleaned up through the world teardown.
[RU] Деструктор: освобождает собственный мир рендера через renderSystem->FreeRenderWorld(world).
     Замечание (так в оригинале): worldEntity.joints, выделенный Mem_Alloc16 в
     BuildAnimation(), здесь не освобождается, а дочерние сущности/свет очищаются
     только при разрушении мира.
====================
*/
	virtual ~idRenderWindow();

// [EN] PostParse: currently only forwards to idWindow::PostParse() (no extra properties to finalise).
// [RU] PostParse: сейчас только передаёт вызов в idWindow::PostParse() (дополнительных свойств нет).
	virtual void PostParse();
/*
====================
[EN] Draw: main per-frame entry. Calls PreRender() (builds entities/light once),
     Render(time) (updates light/animation/entity), fills refdef (camera at
     viewOffset looking along +X, identity axis, viewport = drawRect, fov_x=90,
     fov_y derived from aspect, time) and renders the private world into the window.
     @param time [EN] current GUI time in milliseconds (drives animation).
                  [RU] текущее время GUI в миллисекундах (управляет анимацией).
     @param x [EN] parent-relative x offset (unused; drawRect is used).
              [RU] смещение по x относительно родителя (не используется; берётся drawRect).
     @param y [EN] parent-relative y offset (unused).
              [RU] смещение по y относительно родителя (не используется).
[RU] Draw: главная функция кадра. Вызывает PreRender() (один раз создаёт
     сущности/свет), Render(time) (обновляет свет/анимацию/сущность), заполняет
     refdef (камера в viewOffset с взглядом вдоль +X, единичная ориентация,
     вьюпорт = drawRect, fov_x=90, fov_y из соотношения сторон, время) и рисует
     собственный мир в окно.
====================
*/
	virtual void Draw(int time, float x, float y);
// [EN] Allocated: memory usage query; original returns only the base idWindow size
//      and ignores the extra members of idRenderWindow (under-reporting, original behavior).
// [RU] Allocated: запрос занятой памяти; в оригинале возвращается только размер базового
//      idWindow без дополнительных полей idRenderWindow (заниженная оценка, так в оригинале).
	virtual size_t Allocated(){return idWindow::Allocated();};
// 
//  
/*
====================
[EN] GetWinVarByName: resolves GUI variable names "model", "anim", "lightOrigin",
     "lightColor", "modelOrigin", "modelRotate", "viewOffset", "needsRender" to
     members; other names go to idWindow.
     @param _name [EN] variable name (case-insensitive).
                  [RU] имя переменной (без учёта регистра).
     @param winLookup [EN] forwarded to base lookup.
                      [RU] передаётся в базовый поиск.
     @param owner [EN] optional output: owning window.
                  [RU] необязательный выход: окно-владелец.
     @return [EN] pointer to variable or NULL.
             [RU] указатель на переменную или NULL.
[RU] GetWinVarByName: сопоставляет имена "model", "anim", "lightOrigin",
     "lightColor", "modelOrigin", "modelRotate", "viewOffset", "needsRender"
     с полями окна; остальные передаёт в idWindow.
====================
*/
	virtual idWinVar *GetWinVarByName(const char *_name, bool winLookup = false, drawWin_t** owner = NULL);
// 
	
private:
// [EN] CommonInit: allocates the private render world and sets defaults: needsRender=true,
//      lightOrigin=(-128,0,0,1), lightColor=white, modelOrigin=zero, viewOffset=(-128,0,0,1),
//      modelAnim=NULL, animLength=0, animEndTime=-1, modelDef=-1, updateAnimation=true.
// [RU] CommonInit: выделяет собственный мир рендера и задаёт значения по умолчанию:
//      needsRender=true, lightOrigin=(-128,0,0,1), lightColor=белый, modelOrigin=ноль,
//      viewOffset=(-128,0,0,1), modelAnim=NULL, animLength=0, animEndTime=-1,
//      modelDef=-1, updateAnimation=true.
	void CommonInit();
/*
====================
[EN] ParseInternalVar: parses the "animClass" property (class name used to look up
     the animation from entity defs); other names go to idWindow.
     @param name [EN] property name.
                [RU] имя свойства.
     @param src [EN] parser at the property value.
               [RU] парсер на значении свойства.
     @return [EN] true if recognised and consumed, false otherwise.
             [RU] true, если распознано и прочитано, иначе false.
[RU] ParseInternalVar: разбирает свойство "animClass" (имя класса для поиска
     анимации в описаниях сущностей); остальные имена передаёт в idWindow.
====================
*/
	virtual bool ParseInternalVar(const char *name, idParser *src);
/*
====================
[EN] Render: per-frame update of the private world: moves the light to lightOrigin
     and applies lightColor via shader parms, updates the model entity (builds
     animation on first use, advances the looping animation frame from time,
     sets axis from modelRotate angles) and updates the entity definition.
     @param time [EN] current GUI time in milliseconds.
                  [RU] текущее время GUI в миллисекундах.
[RU] Render: обновление собственного мира за кадр: переносит свет в lightOrigin и
     задаёт lightColor через shader parms, обновляет сущность модели (при первом
     вызове строит анимацию, вычисляет кадр зацикленной анимации по time, задаёт
     ось из углов modelRotate) и обновляет описание сущности в мире.
====================
*/
	void Render(int time);
// [EN] PreRender: one-time (guarded by needsRender) setup of the private world:
//      InitFromMap(NULL), creates a light from lightOrigin/lightColor spawnargs,
//      creates a func_static model entity from modelName/modelOrigin/modelRotate,
//      adds both to the world and clears needsRender. Setting needsRender=true again
//      re-runs the whole setup (without removing previous lights/entities).
// [RU] PreRender: однократная (по флагу needsRender) настройка собственного мира:
//      InitFromMap(NULL), создаёт свет из spawnargs lightOrigin/lightColor,
//      создаёт сущность func_static из modelName/modelOrigin/modelRotate, добавляет
//      обе в мир и сбрасывает needsRender. Повторная установка needsRender=true
//      заново выполняет всю настройку (не удаляя прежние свет/сущности).
	void PreRender();
/*
====================
[EN] BuildAnimation: called once (when updateAnimation is true) from Render(); if both
     animName and animClass are set, allocates joints for the model and looks up the
     animation and its length in ms via gameEdit; animEndTime = time + animLength.
     @param time [EN] current GUI time in milliseconds used as the animation start.
                  [RU] текущее время GUI в миллисекундах, используемое как начало анимации.
[RU] BuildAnimation: вызывается один раз (пока updateAnimation истинно) из Render();
     если заданы animName и animClass, выделяет joints для модели и находит анимацию
     и её длительность в мс через gameEdit; animEndTime = time + animLength.
====================
*/
	void BuildAnimation(int time);
// [EN] refdef: view definition passed to world->RenderScene(): camera origin/axis,
//      viewport rectangle, FOV (degrees) and time. Rebuilt with memset on every Draw().
// [RU] refdef: описание вида для world->RenderScene(): позиция/ось камеры, прямоугольник
//      вьюпорта, угол обзора (градусы) и время. Пересобирается через memset каждый Draw().
	renderView_t refdef;
// [EN] world: private render world owned by this window (AllocRenderWorld in CommonInit,
//      FreeRenderWorld in destructor).
// [RU] world: собственный мир рендера, принадлежащий окну (AllocRenderWorld в CommonInit,
//      FreeRenderWorld в деструкторе).
	idRenderWorld *world;
// [EN] worldEntity: render entity describing the displayed model (hModel, origin, axis,
//      joints, shaderParms); filled in PreRender() and updated in Render().
// [RU] worldEntity: сущность рендера отображаемой модели (hModel, origin, axis, joints,
//      shaderParms); заполняется в PreRender() и обновляется в Render().
	renderEntity_t worldEntity;
// [EN] rLight: render light created in PreRender() from lightOrigin/lightColor and
//      updated in Render() (only origin and RGB shader parms are updated).
// [RU] rLight: источник света, созданный в PreRender() из lightOrigin/lightColor и
//      обновляемый в Render() (обновляются только origin и RGB shader parms).
	renderLight_t rLight;
// [EN] modelAnim: animation asset looked up by animClass/animName, or NULL if none.
// [RU] modelAnim: ресурс анимации, найденный по animClass/animName, либо NULL.
	const idMD5Anim *modelAnim;

// [EN] worldModelDef: declared but never used anywhere in the code (dead field, original behavior);
//      the model's entity handle is stored in modelDef instead.
// [RU] worldModelDef: объявлено, но нигде в коде не используется (мёртвое поле, так в оригинале);
//      хэндл сущности модели хранится в modelDef.
	qhandle_t	worldModelDef;
// [EN] lightDef: handle of the light in the private render world (from AddLightDef).
// [RU] lightDef: хэндл света в собственном мире рендера (из AddLightDef).
	qhandle_t	lightDef;
// [EN] modelDef: handle of the model entity in the private render world (from AddEntityDef),
//      or -1 until the entity has been added.
// [RU] modelDef: хэндл сущности модели в собственном мире рендера (из AddEntityDef)
//      либо -1, пока сущность не добавлена.
	qhandle_t   modelDef;
// [EN] modelName: GUI variable with the model path/name ("model" property).
// [RU] modelName: GUI-переменная с путём/именем модели (свойство "model").
	idWinStr modelName;
// [EN] animName: GUI variable with the animation name ("anim" property).
// [RU] animName: GUI-переменная с именем анимации (свойство "anim").
	idWinStr animName;
// [EN] animClass: entity class name used by gameEdit->ANIM_GetAnimFromEntityDef to find the animation.
// [RU] animClass: имя класса сущности для gameEdit->ANIM_GetAnimFromEntityDef при поиске анимации.
	idStr	 animClass;
// [EN] lightOrigin: light position (x,y,z) and w flag; default (-128,0,0,1).
// [RU] lightOrigin: позиция света (x,y,z) и флаг w; по умолчанию (-128,0,0,1).
	idWinVec4 lightOrigin;
// [EN] lightColor: light RGB colour (w unused for the light); default white (1,1,1,1).
// [RU] lightColor: RGB-цвет света (w для света не используется); по умолчанию белый (1,1,1,1).
	idWinVec4 lightColor;
// [EN] modelOrigin: model origin passed as spawnarg "origin" text when building the entity.
// [RU] modelOrigin: позиция модели, передаваемая текстом в spawnarg "origin" при создании сущности.
	idWinVec4 modelOrigin;
// [EN] modelRotate: model rotation as Euler angles in degrees (x=pitch, y=yaw, z=roll);
//      used as idAngles(modelRotate.x(), modelRotate.y(), modelRotate.z()).ToMat3().
// [RU] modelRotate: поворот модели в углах Эйлера (градусы; x=pitch, y=yaw, z=roll);
//      преобразуется как idAngles(modelRotate.x(), modelRotate.y(), modelRotate.z()).ToMat3().
	idWinVec4 modelRotate;
// [EN] viewOffset: camera position in the private world (x,y,z); default (-128,0,0,1).
// [RU] viewOffset: позиция камеры в собственном мире (x,y,z); по умолчанию (-128,0,0,1).
	idWinVec4 viewOffset;
// [EN] needsRender: if true, PreRender() rebuilds the world entities/light on the next Draw().
// [RU] needsRender: если true, PreRender() заново создаёт сущности/свет мира при следующем Draw().
	idWinBool needsRender;
// [EN] animLength: length of the current animation in milliseconds.
// [RU] animLength: длительность текущей анимации в миллисекундах.
	int animLength;
// [EN] animEndTime: GUI time in milliseconds when the current animation loop ends (-1 before setup).
// [RU] animEndTime: время GUI в миллисекундах окончания текущего цикла анимации (-1 до настройки).
	int animEndTime;
// [EN] updateAnimation: true until BuildAnimation() has been executed once for the current model.
// [RU] updateAnimation: true, пока BuildAnimation() не выполнена один раз для текущей модели.
	bool updateAnimation;
};

#endif // __RENDERWINDOW_H
