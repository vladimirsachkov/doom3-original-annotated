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

// [EN] Include guard: prevents this public collision-model header from being included more than once per translation unit.
// [RU] Защита от повторного включения: не даёт включить этот публичный заголовок коллизионных моделей более одного раза в единицу трансляции.
#ifndef __COLLISIONMODELMANAGER_H__
#define __COLLISIONMODELMANAGER_H__

/*
===============================================================================

	Trace model vs. polygonal model collision detection.

	Short translations are the least expensive. Retrieving contact points is
	about as cheap as a short translation. Position tests are more expensive
	and rotations are most expensive.

	There is no position test at the start of a translation or rotation. In other
	words if a translation with start != end or a rotation with angle != 0 starts
	in solid, this goes unnoticed and the collision result is undefined.

	A translation with start == end or a rotation with angle == 0 performs
	a position test and fills in the trace_t structure accordingly.

===============================================================================
*/
/*
===============================================================================

	[RU] Обнаружение столкновений модели трассировки (trace model) с
	полигональной моделью.

	Короткие поступательные перемещения — самые дешёвые. Получение контактных
	точек примерно так же дешево, как короткое перемещение. Проверки положения
	дороже, а вращения — самые дорогие.

	В начале поступательного перемещения или вращения проверка положения не
	выполняется. Иными словами, если перемещение с start != end или вращение с
	углом != 0 начинается внутри твёрдого тела, это остаётся незамеченным, а
	результат столкновения не определён.

	Перемещение с start == end или вращение с углом == 0 выполняет проверку
	положения и соответствующим образом заполняет структуру trace_t.

===============================================================================
*/

// contact type
// [RU] тип контакта
typedef enum {
	CONTACT_NONE,							// no contact
											// [RU] нет контакта
	CONTACT_EDGE,							// trace model edge hits model edge
											// [RU] ребро модели трассировки сталкивается с ребром модели
	CONTACT_MODELVERTEX,					// model vertex hits trace model polygon
											// [RU] вершина модели попадает в полигон модели трассировки
	CONTACT_TRMVERTEX						// trace model vertex hits model polygon
											// [RU] вершина модели трассировки попадает в полигон модели
} contactType_t;

// contact info
// [RU] информация о точке контакта
typedef struct {
	contactType_t			type;			// contact type
											// [RU] тип контакта
	idVec3					point;			// point of contact
											// [RU] точка контакта
	idVec3					normal;			// contact plane normal
											// [RU] нормаль плоскости контакта
	float					dist;			// contact plane distance
											// [RU] расстояние до плоскости контакта
	int						contents;		// contents at other side of surface
											// [RU] содержимое по другую сторону поверхности
	const idMaterial *		material;		// surface material
											// [RU] материал поверхности
	int						modelFeature;	// contact feature on model
											// [RU] элемент контакта на модели (номер вершины/ребра/полигона)
	int						trmFeature;		// contact feature on trace model
											// [RU] элемент контакта на модели трассировки
	int						entityNum;		// entity the contact surface is a part of
											// [RU] сущность, частью которой является контактная поверхность
	int						id;				// id of clip model the contact surface is part of
											// [RU] идентификатор клип-модели, частью которой является контактная поверхность
} contactInfo_t;

// trace result
// [RU] результат трассировки
typedef struct trace_s {
	float					fraction;		// fraction of movement completed, 1.0 = didn't hit anything
											// [RU] доля выполненного перемещения; 1.0 = ни с чем не столкнулись
	idVec3					endpos;			// final position of trace model
											// [RU] конечная позиция модели трассировки
	idMat3					endAxis;		// final axis of trace model
											// [RU] конечная ориентация (ось) модели трассировки
	contactInfo_t			c;				// contact information, only valid if fraction < 1.0
											// [RU] информация о контакте; действительна только при fraction < 1.0
} trace_t;

// [EN] Handle (index) identifying a loaded collision model; negative values are invalid.
// [RU] Дескриптор (индекс), идентифицирующий загруженную коллизионную модель; отрицательные значения недопустимы.
typedef int cmHandle_t;

#define CM_CLIP_EPSILON		0.25f			// always stay this distance away from any model
											// [RU] всегда держаться на таком расстоянии от любой модели
#define CM_BOX_EPSILON		1.0f			// should always be larger than clip epsilon
											// [RU] должен всегда быть больше clip epsilon (CM_CLIP_EPSILON)
#define CM_MAX_TRACE_DIST	4096.0f			// maximum distance a trace model may be traced, point traces are unlimited
											// [RU] максимальная дистанция трассировки модели; трассировка точки не ограничена

// [EN] Abstract interface to the collision model manager: loading, querying and tracing trace models against polygonal collision models.
// [RU] Абстрактный интерфейс менеджера коллизионных моделей: загрузка, запросы и трассировка моделей трассировки по полигональным коллизионным моделям.
class idCollisionModelManager {
public:
	/**
	 * [EN] Virtual destructor; allows derived managers to be destroyed through the interface pointer.
	 * [RU] Виртуальный деструктор; позволяет удалять производные менеджеры через указатель на интерфейс.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual					~idCollisionModelManager( void ) {}

	// Loads collision models from a map file.
	// [RU] Загружает коллизионные модели из файла карты.
	/**
	 * [EN] Builds collision models for the map entities and prepares the manager for queries.
	 * [RU] Строит коллизионные модели для сущностей карты и подготавливает менеджер к запросам.
	 * @param mapFile [EN] parsed map file whose entities provide brushes, patches and models; [RU] разобранный файл карты, сущности которого задают браши, патчи и модели.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			LoadMap( const idMapFile *mapFile ) = 0;
	// Frees all the collision models.
	// [RU] Освобождает все коллизионные модели.
	/**
	 * [EN] Releases all loaded collision models and internal collision data.
	 * [RU] Освобождает все загруженные коллизионные модели и внутренние данные столкновений.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			FreeMap( void ) = 0;

	// Gets the clip handle for a model.
	// [RU] Возвращает дескриптор (clip handle) модели.
	/**
	 * [EN] Loads (or finds an already loaded) collision model by name and returns its handle.
	 * [RU] Загружает (или находит уже загруженную) коллизионную модель по имени и возвращает её дескриптор.
	 * @param modelName [EN] name/path of the model (map entity, render model or trace model); [RU] имя/путь модели (сущность карты, render-модель или модель трассировки).
	 * @param precache [EN] true when the model is loaded as part of precaching; [RU] true, если модель загружается в рамках предзагрузки (precache).
	 * @return [EN] valid model handle, or a negative value on failure; [RU] корректный дескриптор модели или отрицательное значение при ошибке.
	 */
	virtual cmHandle_t		LoadModel( const char *modelName, const bool precache ) = 0;
	// Sets up a trace model for collision with other trace models.
	// [RU] Создаёт модель трассировки для столкновений с другими моделями трассировки.
	/**
	 * [EN] Registers a trace model as a collision model in a reusable slot so it can be used in model-vs-trace-model collisions.
	 * [RU] Регистрирует модель трассировки как коллизионную модель в переиспользуемом слоте, чтобы её можно было использовать в столкновениях «модель против модели трассировки».
	 * @param trm [EN] trace model geometry to register; [RU] геометрия регистрируемой модели трассировки.
	 * @param material [EN] material assigned to the generated trace-model collision surfaces; [RU] материал, назначаемый созданным поверхностям столкновений модели трассировки.
	 * @return [EN] TRACE_MODEL_HANDLE (the reusable trace-model slot index); [RU] TRACE_MODEL_HANDLE (индекс переиспользуемого слота модели трассировки).
	 */
	virtual cmHandle_t		SetupTrmModel( const idTraceModel &trm, const idMaterial *material ) = 0;
	// Creates a trace model from a collision model, returns true if succesfull.
	// [RU] Создаёт модель трассировки из коллизионной модели; возвращает true при успехе.
	/**
	 * [EN] Converts a named collision model into an equivalent trace model (for convex/shape queries).
	 * [RU] Преобразует именованную коллизионную модель в эквивалентную модель трассировки (для запросов по форме/выпуклому телу).
	 * @param modelName [EN] name of the collision model to convert; [RU] имя коллизионной модели для преобразования.
	 * @param trm [EN] output trace model that receives the generated geometry; [RU] выходная модель трассировки, получающая сгенерированную геометрию.
	 * @return [EN] true if conversion succeeded; [RU] true, если преобразование успешно.
	 */
	virtual bool			TrmFromModel( const char *modelName, idTraceModel &trm ) = 0;

	// Gets the name of a model.
	// [RU] Возвращает имя модели.
	/**
	 * [EN] Returns the stored name of a collision model.
	 * [RU] Возвращает сохранённое имя коллизионной модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @return [EN] model name string, or NULL for an invalid handle; [RU] строка имени модели или NULL при недопустимом дескрипторе.
	 */
	virtual const char *	GetModelName( cmHandle_t model ) const = 0;
	// Gets the bounds of a model.
	// [RU] Возвращает габариты (bounds) модели.
	/**
	 * [EN] Retrieves the axis-aligned bounding box of a collision model.
	 * [RU] Получает выровненный по осям ограничивающий бокс коллизионной модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param bounds [EN] output bounds of the model; [RU] выходные габариты модели.
	 * @return [EN] true if the handle is valid and bounds were written; [RU] true, если дескриптор корректен и габариты записаны.
	 */
	virtual bool			GetModelBounds( cmHandle_t model, idBounds &bounds ) const = 0;
	// Gets all contents flags of brushes and polygons of a model ored together.
	// [RU] Возвращает все флаги содержимого брашей и полигонов модели, объединённые побитовым ИЛИ.
	/**
	 * [EN] Retrieves the combined contents mask of all brushes and polygons in a collision model.
	 * [RU] Получает объединённую маску содержимого всех брашей и полигонов коллизионной модели.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param contents [EN] output bitwise OR of the model's CONTENTS_* flags; [RU] выходное побитовое ИЛИ флагов CONTENTS_* модели.
	 * @return [EN] true if the handle is valid and contents were written; [RU] true, если дескриптор корректен и содержимое записано.
	 */
	virtual bool			GetModelContents( cmHandle_t model, int &contents ) const = 0;
	// Gets a vertex of a model.
	// [RU] Возвращает вершину модели.
	/**
	 * [EN] Retrieves the position of one model vertex by index.
	 * [RU] Получает позицию одной вершины модели по индексу.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param vertexNum [EN] zero-based vertex index; [RU] индекс вершины, начиная с нуля.
	 * @param vertex [EN] output vertex position in model space; [RU] выходная позиция вершины в пространстве модели.
	 * @return [EN] true if the handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	virtual bool			GetModelVertex( cmHandle_t model, int vertexNum, idVec3 &vertex ) const = 0;
	// Gets an edge of a model.
	// [RU] Возвращает ребро модели.
	/**
	 * [EN] Retrieves the two endpoints of one model edge by index.
	 * [RU] Получает две конечные точки одного ребра модели по индексу.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param edgeNum [EN] zero-based edge index; [RU] индекс ребра, начиная с нуля.
	 * @param start [EN] output start vertex position of the edge; [RU] выходная позиция начальной вершины ребра.
	 * @param end [EN] output end vertex position of the edge; [RU] выходная позиция конечной вершины ребра.
	 * @return [EN] true if the handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	virtual bool			GetModelEdge( cmHandle_t model, int edgeNum, idVec3 &start, idVec3 &end ) const = 0;
	// Gets a polygon of a model.
	// [RU] Возвращает полигон модели.
	/**
	 * [EN] Retrieves one model polygon as a winding of its boundary vertices.
	 * [RU] Получает один полигон модели в виде контура (winding) из его граничных вершин.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param polygonNum [EN] zero-based polygon index; [RU] индекс полигона, начиная с нуля.
	 * @param winding [EN] output winding filled with the polygon's vertices; [RU] выходной контур, заполняемый вершинами полигона.
	 * @return [EN] true if the handle and index are valid; [RU] true, если дескриптор и индекс корректны.
	 */
	virtual bool			GetModelPolygon( cmHandle_t model, int polygonNum, idFixedWinding &winding ) const = 0;

	// Translates a trace model and reports the first collision if any.
	// [RU] Перемещает модель трассировки поступательно и сообщает о первом столкновении, если оно есть.
	/**
	 * [EN] Sweeps a trace model (or a point when trm is NULL/zero-sized) from start to end and returns the earliest collision.
	 * [RU] Перемещает модель трассировки (или точку, если trm равен NULL/нулевого размера) из start в end и возвращает самое раннее столкновение.
	 * @param results [EN] output trace result (fraction, end position/axis, contact info); [RU] выходной результат трассировки (доля, конечные позиция/ось, информация о контакте).
	 * @param start [EN] movement start position in world space; [RU] начальная позиция перемещения в мировых координатах.
	 * @param end [EN] movement end position in world space; [RU] конечная позиция перемещения в мировых координатах.
	 * @param trm [EN] trace model to sweep, or NULL to trace a single point; [RU] перемещаемая модель трассировки или NULL для трассировки одной точки.
	 * @param trmAxis [EN] orientation of the trace model; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] bit mask of contents flags that stop the trace; [RU] битовая маска флагов содержимого, останавливающих трассировку.
	 * @param model [EN] handle of the collision model to trace against; [RU] дескриптор коллизионной модели, по которой идёт трассировка.
	 * @param modelOrigin [EN] world-space origin of the collision model; [RU] начало коллизионной модели в мировых координатах.
	 * @param modelAxis [EN] world-space orientation of the collision model; [RU] ориентация коллизионной модели в мировых координатах.
	 * @return [EN] nothing (results are written through results); [RU] ничего (результаты записываются через results).
	 */
	virtual void			Translation( trace_t *results, const idVec3 &start, const idVec3 &end,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) = 0;
	// Rotates a trace model and reports the first collision if any.
	// [RU] Вращает модель трассировки и сообщает о первом столкновении, если оно есть.
	/**
	 * [EN] Rotates a trace model around the given rotation and returns the earliest collision along the swept arc.
	 * [RU] Вращает модель трассировки заданным вращением и возвращает самое раннее столкновение на заметаемой дуге.
	 * @param results [EN] output trace result (fraction, end position/axis, contact info); [RU] выходной результат трассировки (доля, конечные позиция/ось, информация о контакте).
	 * @param start [EN] initial position of the trace model in world space; [RU] начальная позиция модели трассировки в мировых координатах.
	 * @param rotation [EN] rotation (origin, axis, angle) applied to the trace model; [RU] вращение (начало, ось, угол), применяемое к модели трассировки.
	 * @param trm [EN] trace model to rotate, or NULL to rotate a single point; [RU] вращаемая модель трассировки или NULL для вращения одной точки.
	 * @param trmAxis [EN] orientation of the trace model; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] bit mask of contents flags that stop the rotation; [RU] битовая маска флагов содержимого, останавливающих вращение.
	 * @param model [EN] handle of the collision model to test against; [RU] дескриптор коллизионной модели, с которой проверяется столкновение.
	 * @param modelOrigin [EN] world-space origin of the collision model; [RU] начало коллизионной модели в мировых координатах.
	 * @param modelAxis [EN] world-space orientation of the collision model; [RU] ориентация коллизионной модели в мировых координатах.
	 * @return [EN] nothing (results are written through results); [RU] ничего (результаты записываются через results).
	 */
	virtual void			Rotation( trace_t *results, const idVec3 &start, const idRotation &rotation,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) = 0;
	// Returns the contents touched by the trace model or 0 if the trace model is in free space.
	// [RU] Возвращает содержимое, которого касается модель трассировки, или 0, если модель находится в свободном пространстве.
	/**
	 * [EN] Position test: returns the contents of brushes/polygons the trace model overlaps at start without moving it.
	 * [RU] Проверка положения: возвращает содержимое брашей/полигонов, с которыми модель трассировки пересекается в start, не перемещая её.
	 * @param start [EN] position of the trace model in world space; [RU] позиция модели трассировки в мировых координатах.
	 * @param trm [EN] trace model to test, or NULL for a point test; [RU] проверяемая модель трассировки или NULL для проверки точки.
	 * @param trmAxis [EN] orientation of the trace model; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] bit mask of contents flags to test for; [RU] битовая маска проверяемых флагов содержимого.
	 * @param model [EN] handle of the collision model to test against; [RU] дескриптор коллизионной модели для проверки.
	 * @param modelOrigin [EN] world-space origin of the collision model; [RU] начало коллизионной модели в мировых координатах.
	 * @param modelAxis [EN] world-space orientation of the collision model; [RU] ориентация коллизионной модели в мировых координатах.
	 * @return [EN] matching contents flags at the trace model's position, or 0 in free space; [RU] совпавшие флаги содержимого в позиции модели трассировки или 0 в свободном пространстве.
	 */
	virtual int				Contents( const idVec3 &start,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) = 0;
	// Stores all contact points of the trace model with the model, returns the number of contacts.
	// [RU] Сохраняет все точки контакта модели трассировки с моделью и возвращает количество контактов.
	/**
	 * [EN] Collects all contacts encountered while translating the trace model along dir by depth.
	 * [RU] Собирает все контакты, возникающие при поступательном перемещении модели трассировки вдоль dir на величину depth.
	 * @param contacts [EN] output array receiving contact descriptions; [RU] выходной массив для описаний контактов.
	 * @param maxContacts [EN] maximum number of contacts that may be written; [RU] максимальное число записываемых контактов.
	 * @param start [EN] start position of the trace model in world space; [RU] начальная позиция модели трассировки в мировых координатах.
	 * @param dir [EN] idVec6 motion: SubVec3(0) is translation direction, SubVec3(1) is reserved for rotation (unimplemented); [RU] движение idVec6: SubVec3(0) — направление перемещения, SubVec3(1) зарезервирован под вращение (не реализовано).
	 * @param depth [EN] translation distance along dir.SubVec3(0); [RU] дистанция перемещения вдоль dir.SubVec3(0).
	 * @param trm [EN] trace model to move, or NULL for a point; [RU] перемещаемая модель трассировки или NULL для точки.
	 * @param trmAxis [EN] orientation of the trace model; [RU] ориентация модели трассировки.
	 * @param contentMask [EN] bit mask of contents flags to collide with; [RU] битовая маска флагов содержимого для столкновений.
	 * @param model [EN] handle of the collision model to test against; [RU] дескриптор коллизионной модели для проверки.
	 * @param modelOrigin [EN] world-space origin of the collision model; [RU] начало коллизионной модели в мировых координатах.
	 * @param modelAxis [EN] world-space orientation of the collision model; [RU] ориентация коллизионной модели в мировых координатах.
	 * @return [EN] number of contacts stored in contacts; [RU] количество контактов, сохранённых в contacts.
	 */
	virtual int				Contacts( contactInfo_t *contacts, const int maxContacts, const idVec3 &start, const idVec6 &dir, const float depth,
								const idTraceModel *trm, const idMat3 &trmAxis, int contentMask,
								cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis ) = 0;

	// Tests collision detection.
	// [RU] Тестирует обнаружение столкновений.
	/**
	 * [EN] Runs the built-in collision performance/self-test routine (active only when cm_testCollision is set).
	 * [RU] Запускает встроенную процедуру тестирования/бенчмарка столкновений (активна только при включённом cm_testCollision).
	 * @param origin [EN] current origin used as the benchmark start when cm_testWalk is enabled; [RU] текущее начало, используемое как старт бенчмарка при включённом cm_testWalk.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			DebugOutput( const idVec3 &origin ) = 0;
	// Draws a model.
	// [RU] Рисует модель.
	/**
	 * [EN] Debug-renders a collision model (polygons/edges) around the current view position.
	 * [RU] Отладочно отрисовывает коллизионную модель (полигоны/рёбра) вокруг текущей позиции обзора.
	 * @param model [EN] collision model handle; [RU] дескриптор коллизионной модели.
	 * @param modelOrigin [EN] world-space origin of the model; [RU] начало модели в мировых координатах.
	 * @param modelAxis [EN] world-space orientation of the model; [RU] ориентация модели в мировых координатах.
	 * @param viewOrigin [EN] world-space view position used for radius culling; [RU] позиция обзора в мировых координатах для отсечения по радиусу.
	 * @param radius [EN] radius around viewOrigin to draw, 0 for no radius culling; [RU] радиус вокруг viewOrigin для отрисовки, 0 — без отсечения по радиусу.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			DrawModel( cmHandle_t model, const idVec3 &modelOrigin, const idMat3 &modelAxis,
												const idVec3 &viewOrigin, const float radius ) = 0;
	// Prints model information, use -1 handle for accumulated model info.
	// [RU] Печатает информацию о модели; используйте дескриптор -1 для суммарной информации по всем моделям.
	/**
	 * [EN] Prints statistics/information for one collision model, or accumulated statistics when model is -1.
	 * [RU] Выводит статистику/информацию по одной коллизионной модели или суммарную статистику при model == -1.
	 * @param model [EN] collision model handle, or -1 for accumulated model information; [RU] дескриптор коллизионной модели или -1 для суммарной информации по моделям.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			ModelInfo( cmHandle_t model ) = 0;
	// Lists all loaded models.
	// [RU] Выводит список всех загруженных моделей.
	/**
	 * [EN] Prints a list of all currently loaded collision models.
	 * [RU] Печатает список всех загруженных на данный момент коллизионных моделей.
	 * @return [EN] nothing; [RU] ничего.
	 */
	virtual void			ListModels( void ) = 0;
	// Writes a collision model file for the given map entity.
	// [RU] Записывает файл коллизионной модели для указанной сущности карты.
	/**
	 * [EN] Builds collision geometry for one map entity and writes it to a .cm collision model file.
	 * [RU] Строит геометрию столкновений для одной сущности карты и записывает её в файл коллизионной модели .cm.
	 * @param mapEnt [EN] map entity whose brushes/patches define the model; [RU] сущность карты, браши/патчи которой задают модель.
	 * @param filename [EN] output .cm file path; [RU] путь к выходному файлу .cm.
	 * @param testTraceModel [EN] when true, validates the generated geometry by converting it to a trace model; [RU] при true проверяет сгенерированную геометрию преобразованием в модель трассировки.
	 * @return [EN] true if the file was written successfully; [RU] true, если файл успешно записан.
	 */
	virtual bool			WriteCollisionModelForMapEntity( const idMapEntity *mapEnt, const char *filename, const bool testTraceModel = true ) = 0;
};

// [EN] Global pointer to the active collision model manager implementation, created during engine initialization.
// [RU] Глобальный указатель на активную реализацию менеджера коллизионных моделей, создаваемую при инициализации движка.
extern idCollisionModelManager *		collisionModelManager;

#endif /* !__COLLISIONMODELMANAGER_H__ */
