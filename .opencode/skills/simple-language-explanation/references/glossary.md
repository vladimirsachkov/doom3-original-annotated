# Словарь терминов для новичков / Glossary for beginners

Короткие объяснения терминов, которые встречаются в C++ и Doom 3. Используй формулировки отсюда или в таком же духе.

| Термин / Term | Простыми словами (RU) | Plain explanation (EN) |
|---|---|---|
| Программа | Набор инструкций, которые компьютер выполняет по порядку. | A set of instructions the computer executes in order. |
| Переменная / Variable | Именованное место в памяти, где хранится значение. Значение можно менять. | A named place in memory that stores a value which can change. |
| Тип / Type | Описание того, какие значения можно хранить (число, строка) и какие операции с ними допустимы. | Describes which values are allowed (number, text) and which operations work on them. |
| Функция / Function | Именованный блок кода, который выполняет задачу; может принимать параметры и возвращать результат. | A named block of code that does one job; it may take parameters and return a result. |
| Параметр / Parameter | Переменная в объявлении функции, через которую функция получает входные данные. | A variable in a function declaration through which the function receives input. |
| Аргумент / Argument | Конкретное значение, которое передают в функцию при вызове. | The actual value passed to a function when it is called. |
| Возвращаемое значение / Return value | Результат, который функция отдаёт тому, кто её вызвал. `void` — результата нет. | The result a function hands back to its caller. `void` means no result. |
| Класс / Class | Шаблон для создания объектов: описывает поля (данные) и методы (поведение). | A blueprint for objects: it defines fields (data) and methods (behavior). |
| Объект / Object | Конкретный экземпляр класса, созданный в памяти. | A concrete instance of a class created in memory. |
| Поле / Field | Переменная внутри класса или структуры; хранит часть состояния объекта. | A variable inside a class or struct that holds part of an object's state. |
| Метод / Method | Функция, принадлежащая классу; обычно работает с полями объекта. | A function that belongs to a class and usually works with the object's fields. |
| Конструктор / Constructor | Метод, который запускается при создании объекта и задаёт начальные значения. | A method that runs when an object is created and initializes it. |
| Деструктор / Destructor | Метод, который запускается перед уничтожением объекта и освобождает ресурсы. | A method that runs before an object is destroyed and frees resources. |
| Наследование / Inheritance | Класс-наследник получает поля и методы базового класса и может добавлять свои. | A derived class inherits fields and methods from a base class and can add more. |
| Виртуальная функция / Virtual function | Метод, который наследник может переопределить; какой вариант вызовется, решается во время работы. | A method a derived class can override; the actual version is chosen at runtime. |
| Указатель / Pointer | Переменная, хранящая адрес другого объекта в памяти. Может быть `NULL` — тогда ни на что не указывает. | A variable storing the memory address of another object. It can be `NULL` (pointing nowhere). |
| Ссылка / Reference | Второе имя для уже существующего объекта; после создания всегда указывает на него. | Another name for an existing object; once bound, it always refers to that object. |
| `const` | Обещание «не менять»: `const`-значение или параметр нельзя изменить внутри функции. | A promise not to modify: a `const` value or parameter cannot be changed inside the function. |
| `static` | Внутри функции — переменная живёт между вызовами; в классе — общая для всех объектов; в файле — не видна другим файлам. | In a function it persists between calls; in a class it is shared by all objects; at file scope it is private to that file. |
| `enum` | Набор именованных целочисленных констант; делает код читаемее. | A set of named integer constants that makes code readable. |
| `struct` | Как класс, но поля и методы по умолчанию открыты для всех. | Like a class, but members are public by default. |
| `typedef` / `using` | Новое короткое имя для существующего типа. | A shorter new name for an existing type. |
| Макрос / Macro | Текстовая подстановка препроцессора до компиляции; может менять код неожиданным образом. | A preprocessor text substitution before compilation; it can change code in surprising ways. |
| `namespace` | Область имён, чтобы одинаковые имена из разных библиотек не конфликтовали. | A named scope that keeps identical names from different libraries apart. |
| Шаблон / Template | Заготовка функции или класса, которую компилятор подставляет под нужный тип. | A blueprint for a function or class that the compiler instantiates for a given type. |
| Строка / String | Последовательность символов. В Doom 3 часто используется класс `idStr`. | A sequence of characters. Doom 3 often uses the `idStr` class. |
| Массив / Array | Несколько элементов одного типа, расположенных подряд и доступных по индексу. | Several elements of one type stored together and accessed by index. |
| `NULL` / `nullptr` | Значение указателя «ни на что не указывает». Всегда проверяй перед разыменованием. | The value of a pointer that points nowhere. Check it before dereferencing. |
| cvar | Консольная переменная движка: настройка, которую можно менять из консоли или конфига. | An engine console variable: a setting changeable from console or config. |
| Консольная команда / Console command | Команда, которую вводят в консоли Doom 3 (например `map`, `give`). | A command typed in the Doom 3 console (e.g. `map`, `give`). |
| Сущность / Entity | Объект игрового мира (игрок, монстр, дверь, свет) с набором параметров `spawnArgs` и методом `Think`. | An object in the game world (player, monster, door, light) with `spawnArgs` and a `Think` method. |
| `spawnArgs` | Словарь параметров сущности из карты или `entityDef`: здоровье, модель, скорость и т.п. | The entity's dictionary of parameters from the map or `entityDef`: health, model, speed, etc. |
| `Think` | Метод сущности, который игра вызывает каждый игровой тик, чтобы обновить её состояние. | An entity method the game calls every tick to update its state. |
| Тик / Tic | Один шаг игровой симуляции; в Doom 3 обычно 16 мс (около 60 тиков в секунду). | One step of game simulation; in Doom 3 usually 16 ms (about 60 tics per second). |
| PVS | Potentially Visible Set — предрасчёт, какие области карты могут видеть друг друга; ускоряет отрисовку. | Potentially Visible Set — precomputed data about which map areas can see each other; speeds up rendering. |
| AAS | Area Awareness System — навигационные данные карты для ИИ: где можно ходить и как обходить препятствия. | Area Awareness System — navigation data for AI: where it can walk and how to path around obstacles. |
| `idVec3` | Вектор из трёх чисел с плавающей точкой: позиция `(x, y, z)` или направление. | A vector of three floats: a position `(x, y, z)` or a direction. |
| Юнит / Unit | Внутренняя единица длины Doom 3; примерно 1 юнит = 1 дюйм. | Doom 3's internal length unit; roughly 1 unit = 1 inch. |
| Collision model | Упрощённая геометрия объекта для проверки столкновений. | Simplified geometry used to detect collisions. |
| Материал / Material | Описание того, как поверхность выглядит и взаимодействует со светом; задаётся шейдером. | Description of how a surface looks and reacts to light; defined by a shader. |
| `.pk4` | ZIP-архив с ресурсами игры (карты, текстуры, скрипты); движок читает их как папки. | A ZIP archive of game resources (maps, textures, scripts) that the engine reads like folders. |
