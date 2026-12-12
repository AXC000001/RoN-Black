# Modding RoN Black

How to change RoN Black or build your own version.
*Español más abajo.*

- [What lives where](#what-lives-where)
- [Before you start](#before-you-start)
- [RoN Black: change a value](#ron-black-change-a-value)
- [The modules (`design/modulos/`)](#the-modules-designmodulos)
- [Finding what to change](#finding-what-to-change)
- [Español](#español)

## What lives where

The repository holds the **recipe**, not the built mod. Game files are never committed (they belong to VOID Interactive); each build reads them from your own copy of the game.

| Path | What it is |
|---|---|
| `design/modulos/ia.json` | **The AI module, always installed.** Edit this to mod the core. |
| `design/modulos/*.json` | Optional modules: player, no traps, more suspects, fewer civilians, SWAT collision. |
| `design/DISENO.md` | The design: every value and the reason behind it (Spanish). |
| `tools/scripts/` | Build scripts (see below). |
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
| `portada.ps1` | Draws the cover image. |

## Before you start

Follow [`SETUP.md`](SETUP.md) once: tools (repak, UAssetGUI, UE4SS), the game's `.usmap` mappings. Then extract the vanilla files:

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

## License

GPL-3.0: you can modify and share your version as long as it stays GPL-3.0, keeps the notices, credits the original and its source is available. See [`LICENSE`](LICENSE).

---

## Español

<details>
<summary><b>Leer en español</b></summary>

<br>

Cómo modificar RoN Black o compilar tu propia versión.

### Qué hay en cada sitio

El repositorio guarda la **receta**, no el mod compilado. Los archivos del juego nunca se suben (son de VOID Interactive); cada compilación los lee de tu propia copia del juego.

| Ruta | Qué es |
|---|---|
| `design/modulos/ia.json` | **El módulo de IA, siempre instalado.** Edítalo para modificar el núcleo. |
| `design/modulos/*.json` | Módulos opcionales: jugador, sin trampas, más sospechosos, menos civiles, colisión SWAT. |
| `design/DISENO.md` | El diseño: cada valor y su razón. |
| `tools/scripts/` | Scripts de compilación. |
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
| `portada.ps1` | Dibuja la portada. |

### Antes de empezar

Sigue [`SETUP.md`](SETUP.md) una vez: herramientas (repak, UAssetGUI, UE4SS), el `.usmap` del juego. Después extrae los archivos originales:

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

### Licencia

GPL-3.0: puedes modificar y compartir tu versión mientras siga bajo GPL-3.0, conserve los avisos, dé crédito al original y su código esté disponible.

</details>
