# Restaurar el proyecto en un PC nuevo

> **English summary.** 1) Clone the repo. 2) Put the tools in `tools\`: repak v0.2.3 (`tools\repak\repak.exe`), UAssetGUI v1.1.0 (`tools\UAssetGUI\UAssetGUI.exe`, needs the .NET 8 Desktop Runtime) and UE4SS. 3) Dump the game's `.usmap` with UE4SS and copy it to `%LOCALAPPDATA%\UAssetGUI\Mappings\ReadyOrNot.usmap` and `work\ReadyOrNot.usmap`. 4) `pwsh -File tools\scripts\extraer-base.ps1 -Juego "<Ready Or Not folder>"`. 5) `pwsh -File tools\scripts\build-all.ps1`, then `build-fomod.ps1 -Version x.y.z`. To change the mod, see [`MODDING.md`](MODDING.md).

1. `git clone` de este repositorio.
2. Descargar las herramientas a `tools\`:
   - repak v0.2.3 → `tools\repak\repak.exe` (github.com/trumank/repak)
   - UAssetGUI v1.1.0 → `tools\UAssetGUI\UAssetGUI.exe` (github.com/atenfyr/UAssetGUI). Requiere el .NET 8 Desktop Runtime.
   - UE4SS (solo para generar mappings o probar) → `tools\UE4SS\` (github.com/UE4SS-RE/RE-UE4SS)
3. Regenerar el `.usmap` del juego con UE4SS (mod AutoUsmap) y copiarlo a `%LOCALAPPDATA%\UAssetGUI\Mappings\ReadyOrNot.usmap` y a `work\ReadyOrNot.usmap`.
4. Extraer los archivos vanilla que usa el mod (las 3 INI de dificultad y cada asset de `design\modulos\*.json`) a `work\base_actual\`:
   `pwsh -File tools\scripts\extraer-base.ps1 -Juego "<carpeta de Ready Or Not>"`
5. Compilar todo (un pak por cada combinación de módulos opcionales; con 5 módulos, 32 paks): `pwsh -File tools\scripts\build-all.ps1`. Los assets ya convertidos se guardan en `work\build\_cache`, así que solo la primera vez tarda. Para un solo pak:
   - `pwsh -File tools\scripts\build.ps1` → `release\pakchunk99-Mods_RoNBlack_P.pak` (solo la IA)
   - `pwsh -File tools\scripts\build.ps1 -Modulos design\modulos\ia.json,design\modulos\jugador.json -PakName pakchunk99-Mods_RoNBlack_Jugador_P` → IA + jugador
6. Instalador: `pwsh -File tools\scripts\build-fomod.ps1 -Version 0.2.0` genera `dist\RoN-Black-0.2.0.zip` (FOMOD para Vortex / Mod Organizer 2).
7. El diseño completo del mod está en `design\DISENO.md`; los valores, en `design\modulos\` (un archivo por módulo).
8. **Para modificar el mod** (cambiar valores o agregar assets), ver [`MODDING.md`](MODDING.md).
