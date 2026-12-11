# Lista de módulos de RoN Black (design\modulos\*.json), compartida por build-all.ps1 y build-fomod.ps1.
# Cada tabla lleva un bloque "modulo": el obligatorio ({ "obligatorio": true }) va en todos los paks;
# los opcionales tienen flag, orden y los textos del instalador. Para añadir un módulo basta con un JSON nuevo.

function Get-Modulos([string]$Raiz) {
  $todos = foreach ($f in Get-ChildItem "$Raiz\design\modulos" -Filter *.json) {
    $m = (Get-Content $f.FullName -Raw | ConvertFrom-Json -AsHashtable).modulo
    if (-not $m) { throw "$($f.Name): falta el bloque 'modulo'" }
    $m.Archivo = "design\modulos\$($f.Name)"
    $m
  }
  $obligatorios = @($todos | Where-Object { $_.obligatorio })
  $opcionales = @($todos | Where-Object { -not $_.obligatorio } | Sort-Object { [int]$_.orden })
  foreach ($o in $opcionales) { foreach ($k in 'flag', 'nombre', 'si', 'no', 'descSi', 'descNo', 'recomendado') { if (-not $o[$k]) { throw "$($o.Archivo): falta modulo.$k" } } }
  if (@($opcionales.flag | Select-Object -Unique).Count -ne $opcionales.Count) { throw 'Hay dos módulos con el mismo flag' }
  @{ Obligatorios = $obligatorios; Opcionales = $opcionales }
}

# Opcionales elegidos en la combinación $Mascara (bit i = opcional i).
function Get-Seleccion($Opcionales, [int]$Mascara) {
  @(for ($i = 0; $i -lt $Opcionales.Count; $i++) { if ($Mascara -band (1 -shl $i)) { $Opcionales[$i] } })
}

function Get-NombrePak($Seleccion) {
  if ($Seleccion) { "pakchunk99-Mods_RoNBlack_$(@($Seleccion.flag) -join '_')_P" } else { 'pakchunk99-Mods_RoNBlack_P' }
}
