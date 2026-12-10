# Compila el pak principal en sus 8 combinaciones de variantes y el pak opcional de colisión.
# Cada combinación es un pak completo: solo se instala uno de los pakchunk99-Mods_RoNBlack*.
$ErrorActionPreference = 'Stop'
$b = "$PSScriptRoot\build.ps1"
$v = [ordered]@{ SinTrampas = 'design\variantes\sin-trampas.json'; MasSospechosos = 'design\variantes\mas-sospechosos.json'; MenosCiviles = 'design\variantes\menos-civiles.json' }
$nombres = @($v.Keys)
for ($m = 0; $m -lt 8; $m++) {
  $sel = @(for ($i = 0; $i -lt 3; $i++) { if ($m -band (1 -shl $i)) { $nombres[$i] } })
  $pak = if ($sel) { "pakchunk99-Mods_RoNBlack_$($sel -join '_')_P" } else { 'pakchunk99-Mods_RoNBlack_P' }
  "== $pak"
  & $b -PakName $pak -Extra @($sel | ForEach-Object { $v[$_] }) | Select-String 'bytes'
}
& $b -Cambios design\cambios-colision15.json -PakName pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P | Select-String 'bytes'
