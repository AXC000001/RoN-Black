param(
  # Carpeta del juego (la que contiene ReadyOrNot\).
  [Parameter(Mandatory)][string]$Juego,
  # Destino de los archivos vanilla que usa build.ps1.
  [string]$Salida = "work\base_actual"
)
# Extrae de los paks del juego los archivos vanilla que el mod modifica: las 3 INI de dificultad y cada
# asset (.uasset + .uexp) que aparece en las tablas de cambios (design\modulos\*.json).
# Uso: pwsh -File tools\scripts\extraer-base.ps1 -Juego "D:\Steam\steamapps\common\Ready Or Not"
$ErrorActionPreference = 'Stop'
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
$repak = "$T\tools\repak\repak.exe"
if (-not (Test-Path $repak)) { throw "Falta $repak (ver SETUP.md)" }
$pak = Join-Path $Juego 'ReadyOrNot\Content\Paks\pakchunk0-Windows.pak'
if (-not (Test-Path $pak)) { throw "No se encontró $pak" }

$incluir = [Collections.Generic.List[string]]::new()
foreach ($d in 'Casual', 'Standard', 'Hard') { $incluir.Add("ReadyOrNot/Config/Difficulties/${d}Difficulty.ini") }
foreach ($tabla in Get-ChildItem "$T\design\modulos" -Filter '*.json') {
  $c = Get-Content $tabla.FullName -Raw | ConvertFrom-Json -AsHashtable
  if (-not $c.assets) { continue }
  foreach ($a in $c.assets.Keys) {
    foreach ($ext in '.uasset', '.uexp') { if (-not $incluir.Contains("$a$ext")) { $incluir.Add("$a$ext") } }
  }
}

$destino = if ([IO.Path]::IsPathRooted($Salida)) { $Salida } else { Join-Path $T $Salida }
New-Item -ItemType Directory -Force $destino | Out-Null
$argumentos = @('unpack', '-q', '-f', '-o', $destino) + ($incluir | ForEach-Object { '-i', $_ }) + @($pak)
& $repak @argumentos
if ($LASTEXITCODE) { throw 'repak falló' }

$faltan = $incluir | Where-Object { -not (Test-Path (Join-Path $destino $_)) }
if ($faltan) { throw "No se extrajeron: $($faltan -join ', ')" }
Write-Host "Listo: $($incluir.Count) archivos en $destino" -ForegroundColor Green
