# Compila RoN Black Plus y lo deja listo para instalar en release\RoNBlackPlus\.
# Uso: pwsh -File tools\scripts\build-plus.ps1
# La primera vez compila también UE4SS (tarda); después solo lo que cambió.
$ErrorActionPreference = 'Stop'
$raiz = (Resolve-Path "$PSScriptRoot\..\..").Path
. "$PSScriptRoot\env-plus.ps1"

$build = "$raiz\plus\build"
cmake -S "$raiz\plus" -B $build -G Ninja -DCMAKE_BUILD_TYPE=Game__Shipping__Win64
if ($LASTEXITCODE) { throw 'Falló la configuración de CMake.' }
cmake --build $build --target RoNBlackPlus
if ($LASTEXITCODE) { throw 'Falló la compilación.' }

$dll = Get-ChildItem $build -Recurse -Filter RoNBlackPlus.dll | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $dll) { throw 'No apareció RoNBlackPlus.dll' }

# Estructura de instalación: <juego>\ReadyOrNot\Binaries\Win64\ue4ss\Mods\RoNBlackPlus\
$out = "$raiz\release\RoNBlackPlus\ue4ss\Mods\RoNBlackPlus"
New-Item -ItemType Directory -Force "$out\dlls" | Out-Null
Copy-Item $dll.FullName "$out\dlls\main.dll" -Force
Set-Content "$out\enabled.txt" '' -NoNewline
Write-Host "Listo: $out" -ForegroundColor Green
