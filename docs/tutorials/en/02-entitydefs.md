# Tutorial 2. `entityDef`: describing entities in `.def` files

**Goal:** understand what an `entityDef` is, how to write one, and how it relates to a map entity, a C++ class or a script.
**What you need:** [Tutorial 1](01-game-data-and-mods.md) and a working mod launch.

## 1. What happens when a map loads

A `.map` file is text listing entities. Every entity has a dictionary of spawn arguments (`spawnArgs`): `classname`, `origin`, `angle`, `model`, `health` and any other key → value pairs.

When the map loads, `idGameLocal::SpawnMapEntities()` (`neo/game/Game_local.cpp`) does this:

1. Spawns the `worldspawn` entity first (a special class `idWorldspawn`, see [tutorial 3](03-map-scripts.md)).
2. For every other entity calls `InhibitEntitySpawn()`: keys `not_easy`, `not_medium`, `not_hard`, `not_multiplayer` hide an entity on a difficulty or in multiplayer. Hardcoded rules also live there: on Nightmare (`g_skill == 3`) medkits do not spawn, and in multiplayer BFG and Soul Cube do not spawn.
3. Calls `SpawnEntityDef( args )` — this is where `entityDef` comes in.

## 2. How `SpawnEntityDef` works

A simplified walk through `idGameLocal::SpawnEntityDef()` (`neo/game/Game_local.cpp`):

```
classname from the map entity
        |
        v
find entityDef with that name   (multiplayer tries "<classname>_mp" first)
        |
        v
map entity spawnArgs  +  defaults from entityDef
(map values win: SetDefaults never overwrites a key that is already set)
        |
        +--> has "spawnclass" ?  -> create the C++ class with that name (idClass::GetClass)
        |
        +--> else has "spawnfunc" ? -> start the script function with that name
        |
        +--> else warning: "... doesn't include a spawnfunc or spawnclass"
```

What a modder takes from this:

- **The map `classname`** is the `entityDef` name. An unknown `classname` warns `Unknown classname '<...>'` and the entity is not created.
- **Map spawnargs override** `entityDef` keys. So put defaults in the `entityDef` and tweak individual map entities as needed.
- **`spawnclass`** names a registered C++ class. Real classes in `neo/game`: `idStaticEntity` (`Misc.cpp`), `idMoveable` (`Moveable.cpp`), `idItem` (`Item.cpp`), `idLight` (`Light.cpp`), `idMover` (`Mover.cpp`).
- **`spawnfunc`** names a global script function known to the loaded script program (for example from `script/doom_main.script` and the files it includes). The function is started as a separate `idThread`.

## 3. `entityDef` format

Example (a template, not a file from this repository):

```
entityDef my_custom_crate {
    "spawnclass"   "idStaticEntity"
    "model"        "models/myprops/my_crate.lwo"
    "health"       "25"
}
```

Parsing rules (verified against `idDeclEntityDef::Parse()` in `neo/framework/DeclEntityDef.cpp`):

- After the `entityDef <name> {` header come **`"key" "value"`** pairs; both key and value are quoted strings. `}` closes the body.
- Parsing starts at the first `{`, so the `entityDef my_custom_crate` header itself is skipped — the block of pairs is what matters.
- **`classname` is set automatically** to the `entityDef` name (`my_custom_crate`). Do not write it by hand.
- A **duplicate key** prints `'...' already defined` and the last value wins.
- **Comments** in `.def` files use C style, `// ...` and `/* ... */`. The `idLexer` tokenizer skips them (`neo/idlib/Lexer.cpp`, `SkipWhitespace`), while `DECL_LEXER_FLAGS` (`DeclManager.h`) additionally allows paths in names and turns off fatal errors. If a def fails to parse, it is replaced by a stub with `"DEFAULTED" "1"` and a warning is printed.

## 4. Inheritance: `inherit`

An `entityDef` can refer to another `entityDef` instead of copying keys. Any key **starting with** `inherit` works (`inherit`, `inherit1`, ...): the parser looks them up with `MatchPrefix( "inherit" )`.

```
entityDef my_base_crate {
    "spawnclass"   "idStaticEntity"
    "model"        "models/myprops/my_crate.lwo"
    "health"       "25"
}

entityDef my_weak_crate {
    "inherit"      "my_base_crate"
    "health"       "5"
}
```

What happens (per `idDeclEntityDef::Parse()`):

1. Every `inherit*` key is collected and its value is looked up among `entityDef`s.
2. If a parent is missing, the parser warns `Unknown entityDef '...' inherited by '...'`.
3. Parent keys are copied **as defaults**: keys written in `my_weak_crate` win. So `health` becomes `5`, while `model` and `spawnclass` come from `my_base_crate`.
4. The `inherit*` keys themselves are deleted and never reach the final dictionary.
5. Cycles cannot loop: the declaration manager guarantees each `entityDef` is parsed only once.

> Inheritance only works between text `.def` declarations; it does not pull values from the map. Map spawnargs override the already-resolved dictionary.

## 5. Where keys come from: read the code

There is no universal list of "all Doom 3 keys": each C++ class reads its own keys from `spawnArgs`. Verified examples from `neo/game/Entity.cpp` (`idEntity::Spawn`):

| Key | Meaning |
|---|---|
| `model` | model (mesh) shown in the world, loaded by `SetModel()` |
| `health` | initial entity health |
| `name` | entity name (an automatic unique name is generated if missing) |
| `hide` | `1` — start hidden |
| `neverDormant` | `1` — entity never goes dormant outside the PVS |
| `solidForTeam` | `1` — treated as solid for its own physics team |
| `cinematic` | `1` — during cinematics the entity keeps thinking only if this key is set |
| `bind` | bind the entity to another one (`EV_SpawnBind`) |
| `cameraTarget` | camera target |
| `networkSync` | `1` — synchronise state over the network |

> How to find a key: open the class `.h`/`.cpp` (e.g. `neo/game/Player.cpp`) and search for `spawnArgs.GetFloat(`, `GetBool(`, `GetString(`. The key name is the first quoted string.

Another example from `idWorldspawn::Spawn()` (`WorldSpawn.cpp`): `worldspawn` uses `gravity`, `no_stamina` and `call*` keys.

## 6. Testing your `entityDef` in game

Put the file into `<mod>/def/myfirstmod.def`, start the game with the mod and use the console:

```
listEntityDefs            // is our def in the list?
printEntityDef my_weak_crate   // shows the result: classname, inherited keys, the rest
reloadDecls               // re-read .def files after editing
spawn my_weak_crate       // spawn in front of the player (must be in a game)
listSpawnArgs <name>      // inspect spawnargs of a live entity
```

If the console says `Unknown classname '...'` — the `entityDef` was not found (typo in the name, file not in `def/`, declarations not reloaded).
If it says `Could not spawn '...'. Class '...' not found` — the `spawnclass` is wrong: no such class exists.
If it says `... doesn't include a spawnfunc or spawnclass` — the `entityDef` has neither `spawnclass` nor `spawnfunc`.

## 7. Check yourself

1. What happens if a map entity has `"health" "100"` while its `entityDef` has `"health" "25"`? *(The result is 100: map keys win.)*
2. Why is `classname` not written in an `entityDef`? *(It is filled in automatically from the declaration name.)*
3. How do `spawnclass` and `spawnfunc` differ? *(`spawnclass` is a C++ class, `spawnfunc` is a global script function.)*

Next: [Tutorial 3. Map scripts](03-map-scripts.md).
