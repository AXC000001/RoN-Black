# Modding RoN Black

How to change RoN Black and RoN Black Plus, or build your own version.
*Español más abajo.*

- [What lives where](#what-lives-where)
- [Before you start](#before-you-start)
- [RoN Black: change a value](#ron-black-change-a-value)
- [The modules (`design/modulos/`)](#the-modules-designmodulos)
- [Finding what to change](#finding-what-to-change)
- [RoN Black Plus: the code](#ron-black-plus-the-code)
- [Add a Plus feature](#add-a-plus-feature)
- [Build, test and package Plus](#build-test-and-package-plus)
- [Español](#español)

## What lives where

The repository holds the **recipe**, not the built mod. Game files are never committed (they belong to VOID Interactive); each build reads them from your own copy of the game.

| Path | What it is |
|---|---|
| `design/modulos/ia.json` | **The AI module, always installed.** Edit this to mod the core. |
| `design/modulos/*.json` | Optional modules: player, no traps, more suspects, fewer civilians, SWAT collision. |
| `design/DISENO.md` | The design: every value and the reason behind it (Spanish). |
| `tools/scripts/` | Build scripts (see below). |
| `plus/RoNBlackPlus/` | RoN Black Plus: C++ source and default `config.ini`. |
| `work/` *(not in git)* | Extracted game files and build temp. |
| `release/`, `dist/` *(not in git)* | Build output: paks, installer zips. |

| Script | Does |
|---|---|
| `extraer-base.ps1` | Extracts the vanilla files the mod changes (difficulty INIs, assets) from your game into `work\base_actual`. |
| `build.ps1` | Builds one pak from one or more modules. |
| `build-all.ps1` | Builds one pak per combination of optional modules. |
| `build-fomod.ps1` | Packs the installer zip for Vortex / Mod Organizer 2. |
| `modulos.ps1` | Shared module list for `build-all` and `build-fomod`. |
| `tojson-all.ps1` | Exports game assets to JSON with UAssetGUI, to read them. |
| `diff-json.ps1` | Compares two exported assets (vanilla vs modded). |
| `setup-plus.ps1`, `env-plus.ps1` | Prepare the C++ toolchain for Plus. |
| `build-plus.ps1` | Builds Plus and its release zip. |
| `portada.ps1` | Draws the cover image. |

## Before you start

Follow [`SETUP.md`](SETUP.md) once: tools (repak, UAssetGUI, UE4SS), the game's `.usmap` mappings and, for Plus, the C++ toolchain. Then extract the vanilla files:

```powershell
pwsh -File tools\scripts\extraer-base.ps1 -Juego "C:\...\steamapps\common\Ready Or Not"
```

> [!IMPORTANT]
> After a game update, run `extraer-base.ps1` again and rebuild. The change table is applied on top of the new vanilla files, so most updates need nothing else.

## RoN Black: change a value

1. Edit the module it belongs to in `design/modulos/` (AI values in `ia.json`, player values in `jugador.json`).
2. Build:
   ```powershell
   pwsh -File tools\scripts\build.ps1 -Modulos design\modulos\ia.json,design\modulos\jugador.json -PakName pakchunk99-Mods_RoNBlack_Jugador_P
   ```
   Output: `release\pakchunk99-Mods_RoNBlack_Jugador_P.pak`. Without `-Modulos` it builds the AI only.
3. Copy the pak into `Ready Or Not\ReadyOrNot\Content\Paks\~mods\` (remove any other `pakchunk99-Mods_RoNBlack*` pak first) and play on any difficulty.

Example: give the player 250 health on Standard (`jugador.json`).

```json
"ini": {
  "Standard": { "PlayerHealth": "250.0" }
}
```

For a release with every combination, run `build-all.ps1` and then `build-fomod.ps1 -Version x.y.z`.

## The modules (`design/modulos/`)

Each module is a change table. `build.ps1` merges the ones you pass into one pak. Two modules can't give different values to the same key: the build stops with an error instead of picking one.

### `modulo`: installer data

```json
"modulo": {
  "flag": "SinTrampas", "orden": 2, "recomendado": "No",
  "nombre": "Door traps / Trampas",
  "si": "No traps / Sin trampas", "no": "Vanilla traps / Trampas normales",
  "descSi": "EN: ...", "descNo": "EN: ..."
}
```

- `ia.json` has `{ "obligatorio": true }`: it goes into every pak.
- Optional modules need every field above. `flag` is the name added to the pak, `orden` its place in the name and in the installer, `recomendado` which answer the installer suggests (`"Si"` or `"No"`).
- **A new module is just a new JSON file:** `build-all.ps1` and `build-fomod.ps1` pick it up. Each optional module doubles the number of paks.

Besides `modulo`, a table has up to four parts.

### `ini`: difficulty settings

```json
"ini": {
  "Casual":   { "SwatAccuracy": "2.4" },
  "Standard": { "SwatAccuracy": "2.7" },
  "Hard":     { "SwatAccuracy": "3.0" }
  "Hard":     { "PlayerHealth": "200.0" }
}
```

- `all` applies to the three difficulties; `Casual` / `Standard` / `Hard` to one. They are written into the game's own difficulty files.
- **A plain value** (`"250.0"`) is written as-is into `[Global]`. Missions that set their own value keep it.
- **A multiplier** (`"*1.25"`) multiplies the vanilla value, in `[Global]` **and** in every mission that overrides that key.
- **Suffix `r`** rounds to a whole number (`"*1.4r"`). Rounding never turns a non-zero value into 0.
- **A `*` in the key name** (`"MaxTraps*"`) matches every key that starts that way, even if it's not in `[Global]`.
- Struct values are written in Unreal syntax: `"(X=10.0,Y=15.0)"`.

### `profiles`, `maps` and `profileOffset`: suspects per map

```json
"profiles": {
  "Criminales": { "SuspectMinMorale": 0.65, "SuspectAccuracy": 3.4 }
},
"maps": {
  "Criminales": ["Hotel", "Club", "Bank"]
},
"profileOffset": {
  "SuspectAccuracy": { "Casual": 0.5, "Hard": -0.5 }
}
```

- A profile is a set of keys. `maps` says which maps use it; the keys are written into every section of that map (`RoN_<Map>_...`).
- `profileOffset` adds a per-difficulty amount to a profile key (above: suspects aim worse on Casual, better on Hard).
- Plus's suspect-reaction prototype reads `maps` too: `build-plus.ps1` generates `plus/RoNBlackPlus/src/Mapas.generado.hpp` from it, so there is no copy to keep in sync.

### `assets`: game assets

```json
"assets": {
  "ReadyOrNot/Content/Blueprints/AI/ActionPresets/AP_Cover_Precombat": {
    "": {
      "Action/CommitTime": 12.0,
      "Action/Considerations/1/Weight": "*0.6"
    }
  },
  "ReadyOrNot/Content/Blueprints/Characters/AI/BP_SWAT_GOAP_Controller": {
    "Hearing Config": { "HearingRange": 3000.0 }
  }
}
```

- The key is the asset path without extension.
- Next level is the **export** (object inside the asset). `""` means the main one: the object named like the asset, or its `Default__..._C`.
- Property paths go down with `/`. Numbers are array indices (`Considerations/1/Weight`).
- `"*x"` multiplies; any other value is written as-is (numbers, `true` / `false`).
- A first-level property missing in the vanilla asset is inserted, in the order the `.usmap` schema gives.
- **A new asset in the table** also needs extracting: run `extraer-base.ps1` again (it reads the table).

## Finding what to change

- **Difficulty keys:** open the vanilla INIs in `work\base_actual\ReadyOrNot\Config\Difficulties\`. Each key in `[Global]` or in a mission section can go in the table.
- **Assets:** extract the one you want with repak (`tools\repak\repak.exe unpack -i <path>.uasset -i <path>.uexp ...\pakchunk0-Windows.pak`), then export it to JSON to read its properties:
  ```powershell
  pwsh -File tools\scripts\tojson-all.ps1 -SrcRoot <folder with .uasset> -OutDir work\json
  ```
  Open the JSON or the asset in UAssetGUI to find the export and property path.
- **Check a build:** export the built asset too and compare:
  ```powershell
  pwsh -File tools\scripts\diff-json.ps1 -BaseJson vanilla.json -ModJson modded.json
  ```
- **Live values:** UE4SS's console and Lua mods can read a property in game; handy to confirm a change took effect.

> [!WARNING]
> Prefer INI keys over assets: they survive game updates. Each asset you change can break after a patch that adds properties to it.

## RoN Black Plus: the code

Plus is a C++ mod for **UE4SS 4.0.0**. It talks to the game **by reflection** (class, function and property names), never by fixed memory addresses. If an update renames something, only the feature that uses it turns off.

| File | Role |
|---|---|
| `src/dllmain.cpp` | Entry point: loads `config.ini`, detects SWAT Unleashed, registers features, runs the tick. |
| `src/Funcion.hpp` | The interface every feature implements. |
| `src/Funciones.cpp` | The list of features. |
| `src/Config.hpp/.cpp` | `config.ini` options: fields, reading and writing. |
| `src/Juego.hpp/.cpp` | Game access: call functions, read properties, find objects. |
| `src/Escuadra.hpp/.cpp` | Shared state of the AI SWAT team (members, calm time, current activity) and of other AI characters. |
| `src/Enfriamiento.hpp` | Per-character cooldown, so orders aren't repeated while an animation plays. |
| `src/Log.hpp` | `Log::info`, `Log::aviso` (warning), `Log::detalle` (only with `LogDetallado = 1`). |
| `src/Medicion.hpp` | Measures how long each feature takes on the game thread; with `LogDetallado = 1` the log shows the average and maximum every minute. |
| `src/features/Arrestos.cpp` | Assisted arrests and evidence. |
| `src/features/Armas.cpp` | Tactical reload, back to the primary. |
| `src/features/Combate.cpp` | Reaction under fire, line of fire, hostage-takers. |
| `src/features/Sospechosos.cpp` | Stuck suspects. |
| `src/features/Movimiento.cpp` | No walking backwards. |

Each file starts with a comment that explains what it does and why. Code and comments are in Spanish.

### Lifecycle of a feature (`Funcion`)

| Method | When |
|---|---|
| `nombre()` | Name shown in the log. |
| `activa_en_config()` | Is it on in `config.ini`? If not, it's skipped. |
| `preparar()` | Once, when the game starts: find the classes and functions it needs. Return `false` and it stays off, without affecting the rest. |
| `tick(dt)` | Every 0.25 s on the game thread: make decisions here. |
| `cada_frame()` | Optional, every frame: only for tiny work already decided in `tick`. |
| `reiniciar()` | On map change: forget old state. |

### Talking to the game (`Juego`)

```cpp
// A function with no parameters
Juego::llamar_bool(personaje, STR("IsArrested"));
Juego::llamar_float(personaje, STR("GetCurrentHealth"));

// A function with parameters
Juego::Llamada l(personaje, STR("IsSurrenderedFor"));
l.poner(STR("Seconds"), 20.0f);
const bool rendido = l.ejecutar(personaje) && l.retorno<bool>().value_or(false);

// Properties, also inside structs
UObject* inventario = Juego::propiedad_objeto(personaje, STR("InventoryComp"));
void* p = Juego::campo(personaje, STR("LastDamageEvent.Instigator"));

// Objects
Juego::todos(STR("CyberneticCharacter"));        // every live instance
Juego::es(objeto, STR("SWATCharacter"));          // class check
Juego::funcion(STR("/Script/ReadyOrNot.CyberneticCharacter:Surrender")); // does it exist?
```

`Escuadra::miembros()` gives the AI SWAT officers (weak pointers: always `.Get()` and check for null). `Escuadra::otros()` gives suspects and civilians.

To find names, use UE4SS's header dump (UHT headers) of your game version: every class, function, parameter and property the game exposes.

## Add a Plus feature

1. **Create** `src/features/MiFuncion.cpp`:
   ```cpp
   #include "../Config.hpp"
   #include "../Escuadra.hpp"
   #include "../Funcion.hpp"
   #include "../Juego.hpp"
   #include "../Log.hpp"

   using namespace RC;
   using namespace RC::Unreal;

   namespace RoNBlack
   {
       class MiFuncion final : public Funcion
       {
       public:
           auto nombre() const -> const CharType* override { return STR("Mi funcion"); }
           auto activa_en_config() const -> bool override { return config().miFuncionActiva; }

           auto preparar() -> bool override
           {
               // Check everything you will call exists in this game version.
               return Juego::funcion(STR("/Script/ReadyOrNot.ReadyOrNotCharacter:IsArrested")) != nullptr;
           }

           auto tick(float) -> void override
           {
               for (auto& m : Escuadra::miembros())
               {
                   UObject* swat = m.personaje.Get();
                   if (!swat) continue;
                   // decide and act
               }
           }
       };

       auto crear_mi_funcion() -> std::unique_ptr<Funcion> { return std::make_unique<MiFuncion>(); }
   } // namespace RoNBlack
   ```
2. **Register** it in `src/Funciones.cpp`: declare `crear_mi_funcion()` and `push_back` it.
3. **Add its option** (see below). The build picks up new `.cpp` files on its own.

### Add a `config.ini` option

1. `Config.hpp`: add the field with its default (`bool miFuncionActiva = true;`).
2. `Config.cpp`, in `cargar`: read it (`leer(t, "mifuncion.activo", c.miFuncionActiva);`). Keys are `section.key` in lower case.
3. `Config.cpp`, in `guardar`: write the section with a one-line comment, so new installs get it.
4. `plus/RoNBlackPlus/config.ini`: add the same section; this file ships in the release zip.

### Rules that keep Plus safe

- Only touch the game from `tick` / `cada_frame` (the game thread).
- Characters can die or disappear between ticks: keep weak pointers, check for null.
- Don't interrupt the SWAT while they're busy: check `Escuadra::siguiendo(m)` or the team's calm time before giving orders.
- Use an `Enfriamiento` so you don't repeat an order every tick.
- Use the game's own actions (its activities, cover moves, functions) instead of forcing positions or animations.
- If SWAT Unleashed should turn your feature off too, add it in `dllmain.cpp` next to the others.

## Build, test and package Plus

```powershell
pwsh -File tools\scripts\build-plus.ps1
```

- `release\RoNBlackPlus\ue4ss\Mods\RoNBlackPlus\` → copy its `dlls\main.dll` over the installed one (game closed): `Ready Or Not\ReadyOrNot\Binaries\Win64\ue4ss\Mods\RoNBlackPlus\dlls\`.
- `dist\RoN-Black-Plus-<version>.zip` → the release zip (version from `ModVersion` in `dllmain.cpp`).
- Set `LogDetallado = 1` in `config.ini` and read `ReadyOrNot\Binaries\Win64\ue4ss\UE4SS.log`: each feature logs whether it's active and what it does.

## License

GPL-3.0: you can modify and share your version as long as it stays GPL-3.0, keeps the notices, credits the original and its source is available. See [`LICENSE`](LICENSE).

---

## Español

<details>
<summary><b>Leer en español</b></summary>

<br>

Cómo modificar RoN Black y RoN Black Plus, o compilar tu propia versión.

### Qué hay en cada sitio

El repositorio guarda la **receta**, no el mod compilado. Los archivos del juego nunca se suben (son de VOID Interactive); cada compilación los lee de tu propia copia del juego.

| Ruta | Qué es |
|---|---|
| `design/modulos/ia.json` | **El módulo de IA, siempre instalado.** Edítalo para modificar el núcleo. |
| `design/modulos/*.json` | Módulos opcionales: jugador, sin trampas, más sospechosos, menos civiles, colisión SWAT. |
| `design/DISENO.md` | El diseño: cada valor y su razón. |
| `tools/scripts/` | Scripts de compilación. |
| `plus/RoNBlackPlus/` | RoN Black Plus: código C++ y `config.ini` por defecto. |
| `work/` *(fuera de git)* | Archivos extraídos del juego y temporales. |
| `release/`, `dist/` *(fuera de git)* | Resultado: paks y zips del instalador. |

| Script | Hace |
|---|---|
| `extraer-base.ps1` | Extrae de tu juego a `work\base_actual` los archivos originales que cambia el mod (INI de dificultad y assets). |
| `build.ps1` | Compila un pak con uno o varios módulos. |
| `build-all.ps1` | Compila un pak por cada combinación de módulos opcionales. |
| `build-fomod.ps1` | Arma el zip del instalador para Vortex / Mod Organizer 2. |
| `modulos.ps1` | Lista de módulos que comparten `build-all` y `build-fomod`. |
| `tojson-all.ps1` | Exporta assets del juego a JSON con UAssetGUI, para leerlos. |
| `diff-json.ps1` | Compara dos assets exportados (original contra modificado). |
| `setup-plus.ps1`, `env-plus.ps1` | Preparan las herramientas de C++ para Plus. |
| `build-plus.ps1` | Compila Plus y su zip. |
| `portada.ps1` | Dibuja la portada. |

### Antes de empezar

Sigue [`SETUP.md`](SETUP.md) una vez: herramientas (repak, UAssetGUI, UE4SS), el `.usmap` del juego y, para Plus, el compilador de C++. Después extrae los archivos originales:

```powershell
pwsh -File tools\scripts\extraer-base.ps1 -Juego "C:\...\steamapps\common\Ready Or Not"
```

> [!IMPORTANT]
> Tras una actualización del juego, vuelve a ejecutar `extraer-base.ps1` y recompila. La tabla se aplica sobre los archivos originales nuevos, así que casi nunca hace falta nada más.

### RoN Black: cambiar un valor

1. Edita el módulo al que pertenece en `design/modulos/` (la IA en `ia.json`, el jugador en `jugador.json`).
2. Compila: `pwsh -File tools\scripts\build.ps1 -Modulos design\modulos\ia.json,design\modulos\jugador.json -PakName pakchunk99-Mods_RoNBlack_Jugador_P`. Sin `-Modulos` compila solo la IA.
3. Copia el pak a `Ready Or Not\ReadyOrNot\Content\Paks\~mods\` (quita antes cualquier otro `pakchunk99-Mods_RoNBlack*`) y juega en cualquier dificultad.

Para una versión con todas las combinaciones: `build-all.ps1` y luego `build-fomod.ps1 -Version x.y.z`.

### Los módulos (`design/modulos/`)

Cada módulo es una tabla de cambios; `build.ps1` junta los que le pases en un solo pak. Dos módulos no pueden dar valores distintos a la misma clave: la compilación se detiene con un error en vez de elegir uno.

**`modulo`, datos del instalador:** `ia.json` lleva `{ "obligatorio": true }` y va en todos los paks. Los opcionales llevan `flag` (el nombre que se añade al pak), `orden` (su sitio en el nombre y en el instalador), `recomendado` (`"Si"` o `"No"`), `nombre`, `si`, `no`, `descSi` y `descNo`. **Un módulo nuevo es solo un JSON nuevo:** `build-all.ps1` y `build-fomod.ps1` lo recogen solos. Cada opcional duplica el número de paks.

**`ini`, ajustes de dificultad:**
- `all` vale para las tres dificultades; `Casual` / `Standard` / `Hard`, para una. Se escriben en las dificultades del propio juego.
- **Un valor fijo** (`"250.0"`) se escribe tal cual en `[Global]`. Las misiones que fijan su propio valor lo conservan.
- **Un multiplicador** (`"*1.25"`) multiplica el valor original, en `[Global]` **y** en cada misión que sobrescriba esa clave.
- **El sufijo `r`** redondea a entero (`"*1.4r"`); nunca deja en 0 algo que no lo era.
- **Un `*` en el nombre** (`"MaxTraps*"`) aplica a todas las claves que empiecen así.
- Los structs van en sintaxis de Unreal: `"(X=10.0,Y=15.0)"`.

**`profiles`, `maps` y `profileOffset`, sospechosos por mapa:** un perfil es un grupo de claves; `maps` dice qué mapas lo usan y se escribe en cada sección del mapa (`RoN_<Mapa>_...`). `profileOffset` suma una cantidad por dificultad a una clave del perfil.

El prototipo de reacción de Plus también usa `maps`: `build-plus.ps1` genera con ellos `plus/RoNBlackPlus/src/Mapas.generado.hpp`, así que no hay que copiarlos a mano.

**`assets`, archivos del juego:**
- La clave es la ruta del asset sin extensión.
- Debajo va el **export** (objeto dentro del asset); `""` es el principal.
- Las rutas de propiedades bajan con `/`, y los números son índices de lista (`Considerations/1/Weight`).
- `"*x"` multiplica; cualquier otro valor se escribe tal cual.
- Si una propiedad de primer nivel falta en el original, se inserta en el orden del `.usmap`.
- **Un asset nuevo en la tabla** también hay que extraerlo: vuelve a ejecutar `extraer-base.ps1`.


### Encontrar qué cambiar

- **Claves de dificultad:** abre las INI originales en `work\base_actual\ReadyOrNot\Config\Difficulties\`.
- **Assets:** extrae el que quieras con repak, expórtalo con `tojson-all.ps1` y busca el export y la ruta de la propiedad en el JSON o en UAssetGUI.
- **Comprobar una compilación:** exporta también el asset compilado y compáralos con `diff-json.ps1`.

> [!WARNING]
> Mejor las claves INI que los assets: las INI sobreviven a las actualizaciones; un asset puede romperse con un parche que le agregue propiedades.

### RoN Black Plus: el código

Plus es un mod C++ para **UE4SS 4.0.0**. Habla con el juego **por reflexión** (nombres de clases, funciones y propiedades), nunca con direcciones de memoria fijas. Si una actualización renombra algo, solo se apaga la función que lo usa.

| Archivo | Papel |
|---|---|
| `src/dllmain.cpp` | Arranque: carga `config.ini`, detecta SWAT Unleashed, registra las funciones y corre el tick. |
| `src/Funcion.hpp` | La interfaz que implementa cada función. |
| `src/Funciones.cpp` | La lista de funciones. |
| `src/Config.hpp/.cpp` | Opciones de `config.ini`. |
| `src/Juego.hpp/.cpp` | Acceso al juego: llamar funciones, leer propiedades, buscar objetos. |
| `src/Escuadra.hpp/.cpp` | Estado compartido del equipo SWAT y de los demás personajes de IA. |
| `src/Enfriamiento.hpp` | Espera por personaje para no repetir órdenes. |
| `src/Log.hpp` | `Log::info`, `Log::aviso`, `Log::detalle` (solo con `LogDetallado = 1`). |
| `src/Medicion.hpp` | Mide cuánto tarda cada función en el hilo del juego; con `LogDetallado = 1` el log muestra la media y el máximo cada minuto. |
| `src/features/*.cpp` | Cada función: arrestos, armas, combate, sospechosos, movimiento. |

Cada archivo empieza con un comentario que explica qué hace y por qué.

**Ciclo de una función:** `preparar()` busca lo que necesita al arrancar (si falta algo, queda apagada); `tick(dt)` decide cada 0.25 s en el hilo del juego; `cada_frame()` es opcional; `reiniciar()` borra el estado al cambiar de mapa.

### Agregar una función a Plus

1. Crea `src/features/MiFuncion.cpp` siguiendo el ejemplo de la parte en inglés (una clase que hereda de `Funcion` y una función `crear_mi_funcion()`).
2. Regístrala en `src/Funciones.cpp`.
3. Agrega su opción: el campo en `Config.hpp`, leerla en `cargar` y escribirla en `guardar` de `Config.cpp`, y la misma sección en `plus/RoNBlackPlus/config.ini`.

**Reglas para que Plus siga siendo seguro:** tocar el juego solo desde `tick` / `cada_frame`; usar referencias débiles y comprobar nulos; no interrumpir a los SWAT ocupados (`Escuadra::siguiendo`); usar un `Enfriamiento`; usar las acciones del propio juego en lugar de forzar posiciones o animaciones.

### Compilar, probar y empaquetar Plus

- `pwsh -File tools\scripts\build-plus.ps1`.
- Copia `release\RoNBlackPlus\ue4ss\Mods\RoNBlackPlus\dlls\main.dll` sobre la instalada, con el juego cerrado.
- `dist\RoN-Black-Plus-<versión>.zip` es el zip para publicar.
- Con `LogDetallado = 1`, el log `ReadyOrNot\Binaries\Win64\ue4ss\UE4SS.log` dice qué funciones están activas y qué hace cada una.

### Licencia

GPL-3.0: puedes modificar y compartir tu versión mientras siga bajo GPL-3.0, conserve los avisos, dé crédito al original y su código esté disponible.

</details>
