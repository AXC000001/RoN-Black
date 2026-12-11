# Compila RoN Black Plus y lo deja listo para instalar en release\RoNBlackPlus\.
# Uso: pwsh -File tools\scripts\build-plus.ps1
# La primera vez compila también UE4SS (tarda); después solo lo que cambió.
$ErrorActionPreference = 'Stop'
$raiz = (Resolve-Path "$PSScriptRoot\..\..").Path
. "$PSScriptRoot\env-plus.ps1"

# Tabla mapa -> perfil para el prototipo de reacción, generada desde el módulo IA para que no haya dos copias.
$ia = Get-Content "$raiz\design\modulos\ia.json" -Raw | ConvertFrom-Json -AsHashtable
$perfiles = @($ia.maps.Keys | Sort-Object)
$filas = foreach ($p in $perfiles) { foreach ($mapa in ($ia.maps[$p] | Sort-Object)) { "        {STR(`"$mapa`"), Perfil::$p}," } }
$cabecera = @"
#pragma once
// Generado por tools/scripts/build-plus.ps1 desde design/modulos/ia.json ("maps"). No editar a mano.

#include <String/StringType.hpp>

namespace RoNBlack::Generado
{
    enum class Perfil
    {
$(($perfiles | ForEach-Object { "        $_," }) -join "`n")
    };

    struct MapaPerfil
    {
        const RC::CharType* mapa;
        Perfil perfil;
    };

    inline constexpr MapaPerfil kMapas[] = {
$($filas -join "`n")
    };
} // namespace RoNBlack::Generado

"@ -replace "`r`n", "`n"
$destino = "$raiz\plus\RoNBlackPlus\src\Mapas.generado.hpp"
if (-not (Test-Path $destino) -or [IO.File]::ReadAllText($destino) -ne $cabecera) {
  [IO.File]::WriteAllText($destino, $cabecera, [Text.UTF8Encoding]::new($false))
  Write-Host "Generado: $destino"
}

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

# Paquete para publicar: dist\RoN-Black-Plus-<versión>.zip con la ruta desde ReadyOrNot\, así sirve igual
# para instalar con Mod Organizer 2 (plugin de Ready or Not) que copiándolo a mano en <juego>\ReadyOrNot\.
$version = [regex]::Match((Get-Content "$raiz\plus\RoNBlackPlus\src\dllmain.cpp" -Raw), 'ModVersion = STR\("([^"]+)"\)').Groups[1].Value
if (-not $version) { throw 'No se encontró ModVersion en dllmain.cpp' }
$tmp = "$raiz\release\paquete-plus"
Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
$dest = "$tmp\Binaries\Win64\ue4ss\Mods\RoNBlackPlus"
New-Item -ItemType Directory -Force "$dest\dlls" | Out-Null
Copy-Item "$out\dlls\main.dll" "$dest\dlls\main.dll"
Copy-Item "$out\enabled.txt" "$dest\enabled.txt"
Copy-Item "$raiz\plus\RoNBlackPlus\config.ini" "$dest\config.ini"
New-Item -ItemType Directory -Force "$raiz\dist" | Out-Null
$zip = "$raiz\dist\RoN-Black-Plus-$version.zip"
Remove-Item $zip -Force -ErrorAction SilentlyContinue
Compress-Archive -Path "$tmp\Binaries" -DestinationPath $zip
Remove-Item $tmp -Recurse -Force
Write-Host "Paquete: $zip" -ForegroundColor Green
