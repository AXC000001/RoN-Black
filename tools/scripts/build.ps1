param(
  # Tablas de módulos (design\modulos\*.json) que se juntan en un solo pak. Dos módulos no pueden dar
  # valores distintos a la misma clave: el pak saldría distinto según el orden, así que es un error.
  [string[]]$Modulos = @('design\modulos\ia.json'),
  [string]$PakName = "pakchunk99-Mods_RoNBlack_P"
)
# Construye un pak a partir de los archivos vanilla (work\base_actual) y las tablas de cambios (JSON).
# Modifica las dificultades del juego (Casual, Standard, Hard) y los assets indicados.
#
# Formato de cada tabla (el bloque "modulo" es para el instalador y aquí se ignora):
#   ini.all / ini.Casual / ini.Standard / ini.Hard : { "Clave": valor }
#       Un valor absoluto solo cambia [Global]: las misiones que fijan su propio valor lo conservan.
#       valor "*1.25" multiplica el valor vanilla; cualquier otro valor se escribe tal cual.
#       Un multiplicador se aplica en [Global] y en cada misión que ya sobrescriba esa clave.
#       Sufijo "r" redondea a entero ("*1.4r"). Una clave con * en el nombre ("MinSuspects_Group*")
#       se aplica a todas las que coincidan y no tiene que existir en [Global].
#   profiles : { "Perfil": { "Clave": valor } }   maps : { "Perfil": ["Mapa", ...] }
#   profileOffset : { "Clave": { "Casual": +x, "Hard": -y } }  (se suma al valor del perfil)
#       El perfil se escribe en todas las secciones del mapa (RoN_<Mapa>_...).
#   assets : { "ruta/del/asset": { "Export": { "Prop/Sub/0/Prop": valor } } }
#       Export "" = objeto principal (el que se llama como el asset o Default__..._C).
#       valor "*x" multiplica. Las propiedades que falten (solo primer nivel) se insertan
#       en el orden del esquema leído del .usmap.
$ErrorActionPreference = 'Stop'
$env:DOTNET_ROLL_FORWARD = "Major"
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
$base = "$T\work\base_actual"; $stage = "$T\work\build\$PakName"; $tmp = "$T\work\build\_json_$PakName"
$u = "$T\tools\UAssetGUI\UAssetGUI.exe"
function Merge-Tabla($dst, $src, [string]$ruta) {
  foreach ($k in $src.Keys) {
    if ($dst.Contains($k) -and $dst[$k] -is [Collections.IDictionary] -and $src[$k] -is [Collections.IDictionary]) { Merge-Tabla $dst[$k] $src[$k] "$ruta/$k" }
    elseif ($dst.Contains($k) -and (ConvertTo-Json $dst[$k] -Compress) -ne (ConvertTo-Json $src[$k] -Compress)) { throw "Dos módulos cambian $ruta/$k con valores distintos" }
    else { $dst[$k] = $src[$k] }
  }
}
$c = @{}
foreach ($x in @($Modulos | ForEach-Object { $_ -split ',' } | Where-Object { $_ })) {
  $e = Get-Content (Join-Path $T $x) -Raw | ConvertFrom-Json -AsHashtable
  $e.Remove('modulo')
  Merge-Tabla $c $e ''
}
foreach ($d in $stage, $tmp) { if (Test-Path $d) { Remove-Item $d -Recurse -Force }; New-Item -ItemType Directory -Force $d | Out-Null }
$inv = [Globalization.CultureInfo]::InvariantCulture

function Resolve-Value($vanilla, $val) {
  if ($val -is [string] -and $val.StartsWith('*')) {
    $redondo = $val.EndsWith('r'); $m = $val.Substring(1).TrimEnd('r')
    $num = [double]::Parse(($vanilla -replace '[^0-9eE+\-.].*$', ''), $inv) * [double]::Parse($m, $inv)
    if ($redondo) {
      $r = [math]::Round($num, [MidpointRounding]::AwayFromZero)
      if ($r -eq 0 -and $num -gt 0) { $r = 1 }   # reducir nunca deja en 0 lo que había (p. ej. el único civil de una misión)
      return $r.ToString($inv)
    }
    return [math]::Round($num, 4).ToString($inv)
  }
  return [string]$val
}

# ---------------- INI ----------------
$rel = "ReadyOrNot\Config\Difficulties"
if ($c.ini) {
  New-Item -ItemType Directory -Force "$stage\$rel" | Out-Null
  foreach ($dif in 'Casual', 'Standard', 'Hard') {
    $keys = @{}
    foreach ($k in @($c.ini.all, $c.ini[$dif])) { if ($k) { foreach ($n in $k.Keys) { $keys[$n] = $k[$n] } } }
    # Perfiles: clave -> valor por mapa
    $mapKeys = @{}
    if ($c.maps) {
      foreach ($prof in $c.maps.Keys) {
        foreach ($map in $c.maps[$prof]) {
          $kv = @{}
          foreach ($n in $c.profiles[$prof].Keys) {
            $v = [double]$c.profiles[$prof][$n]
            if ($c.profileOffset -and $c.profileOffset[$n] -and $c.profileOffset[$n][$dif]) { $v += [double]$c.profileOffset[$n][$dif] }
            $kv[$n] = ([math]::Round($v, 4)).ToString($inv)
          }
          $mapKeys[$map.ToLower()] = $kv
        }
      }
    }
    $src = [IO.File]::ReadAllLines("$base\$rel\${dif}Difficulty.ini")
    # Agrupar en secciones
    $sections = [Collections.Generic.List[object]]::new(); $cur = @{ Name = ''; Lines = [Collections.Generic.List[string]]::new() }
    foreach ($l in $src) {
      if ($l -match '^\s*\[(.+)\]') { $sections.Add($cur); $cur = @{ Name = $Matches[1]; Lines = [Collections.Generic.List[string]]::new() } }
      $cur.Lines.Add($l)
    }
    $sections.Add($cur)
    $hechoGlobal = @{}; $mapasUsados = @{}
    foreach ($s in $sections) {
      $isGlobal = $s.Name -eq 'Global'
      $map = $null
      if ($s.Name -match '^(?i)ron_(.+?)_(BarricadedSuspects|Raid|BombThreat)') { $map = $Matches[1].ToLower() }
      $prof = if ($map -and $mapKeys.ContainsKey($map)) { $mapKeys[$map] } else { $null }
      if ($prof) { $mapasUsados[$map] = $true }
      $puestos = @{}
      for ($i = 0; $i -lt $s.Lines.Count; $i++) {
        if ($s.Lines[$i] -notmatch '^\s*([\w\.]+)\s*=\s*(.*)$') { continue }
        $k = $Matches[1]; $vanilla = $Matches[2].Trim()
        if ($prof -and $prof.ContainsKey($k)) { $s.Lines[$i] = "$k = $($prof[$k])"; $puestos[$k] = $true; continue }
        $kk = if ($keys.ContainsKey($k)) { $k } else { $keys.Keys | Where-Object { $_.Contains('*') -and $k -like $_ } | Select-Object -First 1 }
        if (-not $kk) { continue }
        $esMult = $keys[$kk] -is [string] -and $keys[$kk].StartsWith("*")
        if ($isGlobal -or $esMult) {
          $s.Lines[$i] = "$k = $(Resolve-Value $vanilla $keys[$kk])"
          if ($isGlobal) { $hechoGlobal[$kk] = $true }
        }
      }
      # Añadir claves de perfil que la sección no tenía
      if ($prof) {
        $at = $s.Lines.Count; while ($at -gt 1 -and $s.Lines[$at - 1].Trim() -eq '') { $at-- }
        foreach ($k in ($prof.Keys | Sort-Object)) { if (-not $puestos[$k]) { $s.Lines.Insert($at, "$k = $($prof[$k])"); $at++ } }
      }
    }
    $faltan = @($keys.Keys | Where-Object { -not $_.Contains('*') -and -not $hechoGlobal[$_] })
    if ($faltan) { throw "${dif}: claves no encontradas en [Global]: $faltan" }
    $sinUsar = @($mapKeys.Keys | Where-Object { -not $mapasUsados[$_] })
    if ($sinUsar) { "${dif}: mapas sin sección en esta dificultad (vanilla): $sinUsar" }
    $file = "${dif}Difficulty.ini"
    $out = foreach ($s in $sections) { $s.Lines }
    [IO.File]::WriteAllLines("$stage\$rel\$file", [string[]]$out, [Text.UTF8Encoding]::new($false))
  }
}

# ---------------- Assets ----------------
function Invoke-UAssetGui([string[]]$GuiArgs, [string]$Expected) {
  $p = Start-Process $u -ArgumentList ($GuiArgs | ForEach-Object { "`"$_`"" }) -Wait -PassThru -NoNewWindow
  if ($p.ExitCode -ne 0 -or -not (Test-Path $Expected)) { throw "UAssetGUI fallo ($($p.ExitCode)): $GuiArgs" }
}
$usmap = $null
function Get-Usmap { if (-not $script:usmap) { Add-Type -Path "$T\tools\scripts\Usmap.cs" -ErrorAction SilentlyContinue; $script:usmap = [Usmap]::Load("$T\work\ReadyOrNot.usmap") }; $script:usmap }

function Find-Export($j, $assetName, $exportName) {
  if ($exportName) { $e = @($j.Exports | Where-Object { $_.ObjectName -eq $exportName }) }
  else { $e = @($j.Exports | Where-Object { $_.ObjectName -eq $assetName -or $_.ObjectName -eq "Default__${assetName}_C" }) }
  if ($e.Count -ne 1) { throw "$assetName : export '$exportName' encontrado $($e.Count) veces" }
  $e[0]
}

function Insert-Prop($exp, $prop, $val) {
  $um = Get-Usmap
  $names = @($exp.Data | ForEach-Object { $_.Name })
  $best = $null; $bestScore = -1
  foreach ($sn in $um.StructsWithProp($prop)) {
    $st = $um.Find($sn); $pn = @($st.Props | ForEach-Object { $um.N($_.Name) })
    $score = @($names | Where-Object { $pn -contains $_ }).Count
    if ($score -gt $bestScore) { $best = $st; $bestScore = $score }
  }
  if (-not $best -or $bestScore -lt 1) { throw "No se sabe dónde insertar $prop" }
  $idx = @{}; foreach ($p in $best.Props) { $idx[$um.N($p.Name)] = [int]$p.Index }
  $mine = $idx[$prop]
  $at = -1
  for ($i = 0; $i -lt $exp.Data.Count; $i++) {
    $n = $exp.Data[$i].Name
    if ($idx.ContainsKey($n)) { if ($idx[$n] -gt $mine) { $at = $i; break } else { $at = $i + 1 } }
  }
  $tipo = if ($val -is [bool]) { 'Bool' } else { 'Float' }
  $new = [ordered]@{ '$type' = "UAssetAPI.PropertyTypes.Objects.${tipo}PropertyData, UAssetAPI"; Name = $prop; ArrayIndex = 0; IsZero = $false; Value = $val }
  $list = [Collections.Generic.List[object]]::new([object[]]$exp.Data); $list.Insert($at, $new); $exp.Data = $list.ToArray()
}

function Get-Node($exp, [string]$path, [switch]$Create, $val) {
  $parts = $path.Split('/'); $props = $exp.Data; $node = $null
  for ($i = 0; $i -lt $parts.Count; $i++) {
    $p = $parts[$i]
    $node = if ($p -match '^\d+$') { $props[[int]$p] } else { $props | Where-Object { $_.Name -eq $p } | Select-Object -First 1 }
    if (-not $node) {
      if ($Create -and $i -eq 0 -and $parts.Count -eq 1) { Insert-Prop $exp $p $val; return (Get-Node $exp $path) }
      throw "No existe '$p' en '$path'"
    }
    if ($i -lt $parts.Count - 1) { $props = $node.Value }
  }
  $node
}

# Caché: build-all.ps1 compila muchas combinaciones con los mismos assets. Un asset con los mismos cambios
# y el mismo original vanilla da siempre el mismo resultado, así que se convierte una sola vez.
function ConvertTo-Canonico($v) {
  if ($v -is [Collections.IDictionary]) { $o = [ordered]@{}; foreach ($k in ($v.Keys | Sort-Object)) { $o[$k] = ConvertTo-Canonico $v[$k] }; return $o }
  return $v
}
$cache = "$T\work\build\_cache"
foreach ($asset in $c.assets.Keys) {
  $name = Split-Path $asset -Leaf; $src = "$base\$($asset.Replace('/', '\')).uasset"
  $out = "$stage\$($asset.Replace('/', '\')).uasset"
  New-Item -ItemType Directory -Force (Split-Path $out) | Out-Null
  $huella = "$asset|$(ConvertTo-Json (ConvertTo-Canonico $c.assets[$asset]) -Depth 20 -Compress)|" + (@($src, [IO.Path]::ChangeExtension($src, '.uexp')) | ForEach-Object { (Get-FileHash $_).Hash }) -join '|'
  $clave = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes($huella))).Substring(0, 16)
  $guardado = "$cache\$clave"
  if (Test-Path "$guardado\$name.uexp") {
    Copy-Item "$guardado\$name.uasset", "$guardado\$name.uexp" (Split-Path $out)
    "$name : sin cambios desde la última compilación (caché $clave)"
    continue
  }
  Invoke-UAssetGui tojson, $src, "$tmp\$name.json", VER_UE5_3, ReadyOrNot "$tmp\$name.json"
  $j = Get-Content "$tmp\$name.json" -Raw | ConvertFrom-Json -AsHashtable -Depth 100
  $want = @()
  foreach ($exportName in $c.assets[$asset].Keys) {
    $exp = Find-Export $j $name $exportName
    foreach ($path in $c.assets[$asset][$exportName].Keys) {
      $val = $c.assets[$asset][$exportName][$path]
      $node = Get-Node $exp $path -Create $val
      if ($val -is [string] -and $val.StartsWith('*')) { $val = [double](Resolve-Value ([string]([double]$node.Value).ToString($inv)) $val) }
      $node.Value = $val; $node.IsZero = $false
      $want += , @($exportName, $path, $val)
    }
  }
  $j | ConvertTo-Json -Depth 100 | Set-Content "$tmp\$name.mod.json" -Encoding utf8NoBOM
  Invoke-UAssetGui fromjson, "$tmp\$name.mod.json", $out, ReadyOrNot $out
  # Verificación: releer el asset generado y comparar.
  Invoke-UAssetGui tojson, $out, "$tmp\$name.check.json", VER_UE5_3, ReadyOrNot "$tmp\$name.check.json"
  $chk = Get-Content "$tmp\$name.check.json" -Raw | ConvertFrom-Json -AsHashtable -Depth 100
  foreach ($w in $want) {
    $got = (Get-Node (Find-Export $chk $name $w[0]) $w[1]).Value
    if ($null -eq $got -or [math]::Abs([double]$got - [double]$w[2]) -gt 1e-4) { throw "$name [$($w[0])] $($w[1]) = $got (esperado $($w[2]))" }
    "{0} [{1}] {2} = {3}" -f $name, $w[0], $w[1], $got
  }
  # Solo se guarda en caché lo que pasó la verificación.
  New-Item -ItemType Directory -Force $guardado | Out-Null
  Copy-Item ([IO.Path]::ChangeExtension($out, '.uasset')), ([IO.Path]::ChangeExtension($out, '.uexp')) $guardado
}

New-Item -ItemType Directory -Force "$T\release" | Out-Null
$pak = "$T\release\$PakName.pak"
& "$T\tools\repak\repak.exe" pack --version V11 --compression Oodle -q $stage $pak
if ($LASTEXITCODE -ne 0) { throw "repak fallo" }
& "$T\tools\repak\repak.exe" list $pak
"{0}: {1} bytes" -f $pak, (Get-Item $pak).Length
