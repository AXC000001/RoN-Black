param([string]$SrcRoot, [string]$OutDir, [string]$Mappings = "ReadyOrNot")
# Convierte cada .uasset bajo SrcRoot a JSON con UAssetGUI (via .NET roll-forward).
$env:DOTNET_ROLL_FORWARD = "Major"
$u = (Resolve-Path "$PSScriptRoot\..\UAssetGUI\UAssetGUI.exe").Path
New-Item -ItemType Directory -Force $OutDir | Out-Null
Get-ChildItem $SrcRoot -Recurse -Filter *.uasset | ForEach-Object {
  $out = Join-Path $OutDir ($_.BaseName + ".json")
  if (Test-Path $out) { Remove-Item $out }
  $p = Start-Process $u -ArgumentList "tojson", "`"$($_.FullName)`"", "`"$out`"", "VER_UE5_3", $Mappings -Wait -PassThru -NoNewWindow
  $ok = Test-Path $out
  $raw = if ($ok) { Get-Content $out -Raw } else { "" }
  $unk = ([regex]::Matches($raw, 'RawExport|UnknownProperty|"Extras": "[^"]{8,}')).Count
  "{0,-35} exit={1} json={2} sospechosos={3}" -f $_.BaseName, $p.ExitCode, $ok, $unk
}
