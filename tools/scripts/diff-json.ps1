param([string]$BaseJson, [string]$ModJson, [int]$Max = 400)
# Compara dos assets exportados por UAssetGUI (tojson). Lista diferencias por ruta:
#   Export/Propiedad/Sub... : base -> mod
# Para DataTables la ruta es Export/Fila/Propiedad...
$ignore = @('$type','PropertyGuid','IsZero','PropertyTagFlags','PropertyTypeName','PropertyTagExtensions','ArrayIndex','DuplicationIndex','SerializeNone','StructGUID','ArrayType','DummyStruct','StructType','ShouldSerializeStructsDifferently','HasCustomStructSerialization')

function Key($o, $i) {
  if ($o -is [psobject] -and $o.PSObject.Properties['Name'] -and $o.Name -and $o.Name -notmatch '^\d+$') { return [string]$o.Name }
  return "[$i]"
}
function Walk($a, $b, [string]$path, $out) {
  if ($null -eq $a -and $null -eq $b) { return }
  if ($null -eq $a) { $out.Add("SOLO_MOD  $path = " + (Short $b)); return }
  if ($null -eq $b) { $out.Add("SOLO_BASE $path = " + (Short $a)); return }
  $isArrA = $a -is [array] -or $a -is [Collections.IList]; $isArrB = $b -is [array] -or $b -is [Collections.IList]
  if ($isArrA -and $isArrB) {
    $ma = [ordered]@{}; $i = 0; foreach ($x in $a) { $k = Key $x $i; while ($ma.Contains($k)) { $k += "'" }; $ma[$k] = $x; $i++ }
    $mb = [ordered]@{}; $i = 0; foreach ($x in $b) { $k = Key $x $i; while ($mb.Contains($k)) { $k += "'" }; $mb[$k] = $x; $i++ }
    foreach ($k in $ma.Keys) { Walk $ma[$k] $mb[$k] "$path/$k" $out }
    foreach ($k in $mb.Keys) { if (-not $ma.Contains($k)) { Walk $null $mb[$k] "$path/$k" $out } }
    return
  }
  if ($a -is [psobject] -and $a -isnot [string] -and $a -isnot [ValueType] -and $b -is [psobject] -and $b -isnot [string] -and $b -isnot [ValueType]) {
    $names = @($a.PSObject.Properties.Name) + @($b.PSObject.Properties.Name) | Select-Object -Unique
    foreach ($n in $names) {
      if ($ignore -contains $n -or $n -eq 'Name') { continue }
      $sub = if ($n -eq 'Value' -or $n -eq 'Data') { $path } else { "$path.$n" }
      Walk $a.$n $b.$n $sub $out
    }
    return
  }
  if ("$a" -ne "$b") { $out.Add("CAMBIO    $path : $(Short $a) -> $(Short $b)") }
}
function Short($v) { $s = if ($v -is [string] -or $v -is [ValueType]) { "$v" } else { $v | ConvertTo-Json -Compress -Depth 6 }; if ($s.Length -gt 160) { $s.Substring(0,160) + '…' } else { $s } }

$ja = Get-Content $BaseJson -Raw | ConvertFrom-Json; $jb = Get-Content $ModJson -Raw | ConvertFrom-Json
$out = [Collections.Generic.List[string]]::new()
$ea = @{}; foreach ($e in $ja.Exports) { $ea[$e.ObjectName] = $e }
foreach ($e in $jb.Exports) {
  $n = $e.ObjectName; $t = $e.'$type'.Split(',')[0].Split('.')[-1]
  if (-not $ea.ContainsKey($n)) { $out.Add("EXPORT_SOLO_MOD $n"); continue }
  $tb = $ea[$n].'$type'.Split(',')[0].Split('.')[-1]
  if ($t -eq 'RawExport') { $out.Add("ILEGIBLE_EN_MOD $n ($tb en base)"); continue }
  Walk $ea[$n].Data $e.Data $n $out
  if ($t -eq 'DataTableExport') { Walk $ea[$n].Table.Data $e.Table.Data "$n/Table" $out }
}
"{0} diferencias" -f $out.Count
$out | Select-Object -First $Max
