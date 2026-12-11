# Compila un pak por cada combinación de módulos opcionales (design\modulos\*.json).
# Cada pak es completo (obligatorios + los opcionales elegidos): solo se instala uno de los
# pakchunk99-Mods_RoNBlack*. Los módulos tocan los mismos archivos (INI de dificultad, asset del SWAT),
# por eso no pueden ir en paks separados.
$ErrorActionPreference = 'Stop'
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
. "$PSScriptRoot\modulos.ps1"
$m = Get-Modulos $T
$combinaciones = 1 -shl $m.Opcionales.Count
# Quitar paks viejos de RoN Black para que release\ solo tenga los de esta compilación.
Get-ChildItem "$T\release" -Filter 'pakchunk99*-Mods_RoNBlack*.pak' -ErrorAction SilentlyContinue | Remove-Item
for ($i = 0; $i -lt $combinaciones; $i++) {
  $sel = Get-Seleccion $m.Opcionales $i
  $pak = Get-NombrePak $sel
  "== [$($i + 1)/$combinaciones] $pak"
  & "$PSScriptRoot\build.ps1" -PakName $pak -Modulos (@($m.Obligatorios.Archivo) + @($sel.Archivo)) | Select-String 'bytes|caché|Dos módulos'
}
