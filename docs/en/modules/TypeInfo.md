# The `neo/TypeInfo` module — the C++ type table generator

## What this is in plain words

Imagine that the game needs to save an object (for example, a monster) to a file. It has to know:

- which fields the class has (`health`, `origin`, `enemy`, …);
- what type they are (`int`, `idVec3`, `idStr`, …);
- which constants and enums exist;
- which class is its parent.

C++ does not have this information at run time. That is why id Software wrote the `TypeInfo` utility, which **reads the game's header files** and generates a big C++ file with tables. That file is then compiled into `neo/game` (see `neo/game/gamesys/TypeInfo.cpp`) and `neo/d3xp`.

## Files

| File | What it does in plain words |
|---|---|
| `TypeInfoGen.h` | The generator's data structures: `idConstantInfo` (a constant), `idEnumTypeInfo` (an enum), `idClassVariableInfo` (a class field), `idClassTypeInfo` (a class description), `idTypeInfoGen` (the generator itself). |
| `TypeInfoGen.cpp` | The C++ header parser: looks for `class`/`struct`/`enum`/`const`, parses inheritance, fields, templates, scopes and comments; builds lists and writes the result. |
| `main.cpp` | The utility's entry point: reads the command-line arguments (which files/folders to process), runs the generator, writes the output file. |

## Important limitations (from the header of `TypeInfoGen.h`)

- template classes do not get into the tables (it is unknown which concrete types they are used with);
- bit fields are not supported (you cannot take the address of a field);
- multiple inheritance is not supported (only one base type is tracked).

## How it works: an example

1. The developer runs `typeinfo.exe` with parameters (a list of source files/folders and the output file).
2. `TypeInfoGen.cpp` reads every `.h` and picks out the declarations.
3. Arrays with class names, field offsets, types, etc. are written to the output file.
4. The game DLL compiles this file; `idClass`/`SaveGame` use the tables to save and load fields by name.

## Where bilingual comments already exist

All three files of the module — `TypeInfoGen.h`, `TypeInfoGen.cpp`, `main.cpp` — are commented in Russian and English: every structure, field, function, parameter and key local variable.
