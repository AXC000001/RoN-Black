# Restaurar el proyecto en un PC nuevo

1. `git clone` de este repositorio.
2. Descargar las herramientas a `tools\`:
   - repak v0.2.3 → `tools\repak\repak.exe` (github.com/trumank/repak)
   - UAssetGUI v1.1.0 → `tools\UAssetGUI\UAssetGUI.exe` (github.com/atenfyr/UAssetGUI). Requiere el .NET 8 Desktop Runtime.
   - UE4SS (solo para generar mappings o probar) → `tools\UE4SS\` (github.com/UE4SS-RE/RE-UE4SS)
3. Regenerar el `.usmap` del juego con UE4SS (mod AutoUsmap) y copiarlo a `%LOCALAPPDATA%\UAssetGUI\Mappings\ReadyOrNot.usmap` y a `work\ReadyOrNot.usmap`.
4. Extraer de los paks del juego a `work\base_actual\` (conservando la ruta `ReadyOrNot\...`) los archivos vanilla que usa el mod:
   - `Config\Difficulties\CasualDifficulty.ini`, `StandardDifficulty.ini`, `HardDifficulty.ini`
   - cada asset (`.uasset` + `.uexp`) listado en `design\cambios.json` y `design\cambios-colision15.json`
5. Compilar todo (8 combinaciones de variantes + colisión): `pwsh -File tools\scripts\build-all.ps1`. O por partes:
   - `pwsh -File tools\scripts\build.ps1` → `release\pakchunk99-Mods_RoNBlack_P.pak` (+ las INI sueltas en `release\pakchunk99-Mods_RoNBlack_P-INI\`)
   - `pwsh -File tools\scripts\build.ps1 -Cambios design\cambios-colision15.json -PakName pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P` → pak opcional de colisión
6. Instalador: `pwsh -File tools\scripts\build-fomod.ps1 -Version 0.1.0` genera `dist\RoN-Black-0.1.0.zip` (FOMOD para Vortex / Mod Organizer 2).
7. El diseño completo del mod está en `design\DISENO.md`; los valores, en `design\cambios.json`.
