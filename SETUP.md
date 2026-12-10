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

# RoN Black Plus (C++, opcional)

Todo se instala dentro de `tools\` (Rust, código de UE4SS, compilación y temporales). De fuera solo se usa:

1. **Visual Studio Build Tools 2022** con la carga de trabajo **"Desarrollo para el escritorio con C++"** (trae MSVC, Windows SDK, CMake y Ninja). Se instala en C: y no se puede mover.
2. **Git**.
3. **Acceso a UEPseudo** (submódulo privado de UE4SS con código de Unreal Engine): cuenta gratis de Epic Games → *Account → Apps and Accounts → GitHub → Connect*, y aceptar la invitación en https://github.com/orgs/EpicGames/invitation. No hace falta tener el juego en Epic.

Después:

- `pwsh -File tools\scripts\setup-plus.ps1` descarga Rust en `tools\rust`, clona UE4SS v4.0.0 con sus submódulos en `tools\RE-UE4SS` y lo compila con CMake + Ninja. La primera vez tarda; se puede ejecutar de nuevo sin problema. `-SinCompilar` solo prepara.
- Para trabajar en una consola: `. .\tools\scripts\env-plus.ps1` (con el punto) deja listos MSVC, CMake, Ninja y Rust, con las cachés en `tools\`.

Nota: UE4SS 4.0.0 no compila con xmake 3.x (espera 2.9.3); por eso se usa CMake.
