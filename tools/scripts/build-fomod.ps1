param([string]$Version = "0.1.0")
# Empaqueta los paks de release\ en un instalador FOMOD bilingüe (Vortex / Mod Organizer 2).
# El usuario elige Si/No en cada opción; el instalador copia el único pak principal que corresponde
# a esa combinación (flags + conditionalFileInstalls) y, si quiere, el pak de colisión.
# Requiere haber corrido antes tools\scripts\build-all.ps1.
$ErrorActionPreference = 'Stop'
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
$out = "$T\dist\RoN Black"
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force "$out\fomod", "$out\paks" | Out-Null

# Opciones: flag, sufijo en el nombre del pak (mismo orden que build-all.ps1), textos.
$opciones = @(
  @{ Flag = 'SinTrampas'; Name = 'Door traps / Trampas'
     Yes = 'No traps / Sin trampas'; No = 'Vanilla traps / Trampas normales'; NoDesc = "EN: Keeps the game's door traps.`n`nES: Mantiene las trampas del juego."
     Desc = "EN: Removes every door trap (MaxTraps = 0 in all missions).`n`nES: Quita todas las trampas de las puertas (MaxTraps = 0 en todas las misiones)." }
  @{ Flag = 'MasSospechosos'; Name = 'Suspects / Sospechosos'
     Yes = 'More suspects / Mas sospechosos'; No = 'Normal amount / Cantidad normal'; NoDesc = "EN: Same number of suspects as the game. Recommended for 1-3 players.`n`nES: Misma cantidad de sospechosos que el juego. Recomendado para 1-3 jugadores."
     Desc = "EN: Suspects x1.4 on every map (rounded). Meant for 4 or more players.`n`nES: Sospechosos x1.4 en cada mapa (redondeado). Pensado para 4 o mas jugadores." }
  @{ Flag = 'MenosCiviles'; Name = 'Civilians / Civiles'
     Yes = 'Fewer civilians / Menos civiles'; No = 'Normal amount / Cantidad normal'; NoDesc = "EN: Same number of civilians as the game.`n`nES: Misma cantidad de civiles que el juego."
     Desc = "EN: Civilians x0.4 (rounded). A mission never drops below 1 civilian if it had any.`n`nES: Civiles x0.4 (redondeado). Una mision nunca baja de 1 civil si tenia alguno." }
)

function Esc([string]$s) { [Security.SecurityElement]::Escape($s) }

$x = [Text.StringBuilder]::new()
[void]$x.AppendLine('<?xml version="1.0" encoding="UTF-8"?>')
[void]$x.AppendLine('<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">')
[void]$x.AppendLine('  <moduleName>RoN Black</moduleName>')
[void]$x.AppendLine('  <installSteps order="Explicit">')
[void]$x.AppendLine('    <installStep name="Options / Opciones">')
[void]$x.AppendLine('      <optionalFileGroups order="Explicit">')
foreach ($o in $opciones) {
  [void]$x.AppendLine("        <group name=`"$(Esc $o.Name)`" type=`"SelectExactlyOne`">")
  [void]$x.AppendLine('          <plugins order="Explicit">')
  foreach ($p in @(@{ L = $o.No; V = 'No'; Ty = 'Recommended'; D = $o.NoDesc }, @{ L = $o.Yes; V = 'Si'; Ty = 'Optional'; D = $o.Desc })) {
    [void]$x.AppendLine("            <plugin name=`"$(Esc $p.L)`">")
    [void]$x.AppendLine("              <description>$(Esc $p.D)</description>")
    [void]$x.AppendLine("              <conditionFlags><flag name=`"$($o.Flag)`">$($p.V)</flag></conditionFlags>")
    [void]$x.AppendLine("              <typeDescriptor><type name=`"$($p.Ty)`" /></typeDescriptor>")
    [void]$x.AppendLine('            </plugin>')
  }
  [void]$x.AppendLine('          </plugins>')
  [void]$x.AppendLine('        </group>')
}
# Extra: colisión
$col = 'pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P.pak'
Copy-Item "$T\release\$col" "$out\paks\$col"
[void]$x.AppendLine('        <group name="Extras" type="SelectAny">')
[void]$x.AppendLine('          <plugins order="Explicit">')
[void]$x.AppendLine('            <plugin name="Slimmer SWAT collision / Colision SWAT reducida">')
[void]$x.AppendLine("              <description>$(Esc "EN: Your SWAT team blocks doorways less (capsule radius 20 -> 15). Includes the faster SWAT turning, so install it on top of the main mod.`n`nES: Tus SWAT estorban menos en las puertas (radio 20 -> 15). Incluye el giro SWAT mas rapido, asi que va encima del mod principal.")</description>")
[void]$x.AppendLine("              <files><file source=`"paks\$col`" destination=`"$col`" /></files>")
[void]$x.AppendLine('              <typeDescriptor><type name="Recommended" /></typeDescriptor>')
[void]$x.AppendLine('            </plugin>')
[void]$x.AppendLine('          </plugins>')
[void]$x.AppendLine('        </group>')
[void]$x.AppendLine('      </optionalFileGroups>')
[void]$x.AppendLine('    </installStep>')
[void]$x.AppendLine('  </installSteps>')

# Un patrón por combinación: instala el pak principal que le toca.
[void]$x.AppendLine('  <conditionalFileInstalls>')
[void]$x.AppendLine('    <patterns>')
for ($m = 0; $m -lt 8; $m++) {
  $sel = @(for ($i = 0; $i -lt 3; $i++) { if ($m -band (1 -shl $i)) { $opciones[$i].Flag } })
  $pak = if ($sel) { "pakchunk99-Mods_RoNBlack_$($sel -join '_')_P.pak" } else { 'pakchunk99-Mods_RoNBlack_P.pak' }
  if (-not (Test-Path "$T\release\$pak")) { throw "Falta release\$pak (corre build-all.ps1)" }
  Copy-Item "$T\release\$pak" "$out\paks\$pak"
  [void]$x.AppendLine('      <pattern>')
  [void]$x.AppendLine('        <dependencies operator="And">')
  for ($i = 0; $i -lt 3; $i++) {
    $v = if ($m -band (1 -shl $i)) { 'Si' } else { 'No' }
    [void]$x.AppendLine("          <flagDependency flag=`"$($opciones[$i].Flag)`" value=`"$v`" />")
  }
  [void]$x.AppendLine('        </dependencies>')
  [void]$x.AppendLine("        <files><file source=`"paks\$pak`" destination=`"$pak`" /></files>")
  [void]$x.AppendLine('      </pattern>')
}
[void]$x.AppendLine('    </patterns>')
[void]$x.AppendLine('  </conditionalFileInstalls>')
[void]$x.AppendLine('</config>')
[IO.File]::WriteAllText("$out\fomod\ModuleConfig.xml", $x.ToString(), [Text.UTF8Encoding]::new($false))

@"
<?xml version="1.0" encoding="UTF-8"?>
<fomod>
  <Name>RoN Black</Name>
  <Author>AXC000001</Author>
  <Version>$Version</Version>
  <Website>https://github.com/AXC000001/RoN-AI</Website>
  <Description>AI and difficulty overhaul for Ready or Not, built from the vanilla files. Adds CASUAL+, STANDARD+ and HARD+. Pak-only, no UE4SS. / Rediseno de IA y dificultad para Ready or Not, hecho desde los archivos vanilla. Agrega CASUAL+, STANDARD+ y HARD+. Solo paks, sin UE4SS.</Description>
  <Groups>
    <element>AI</element>
    <element>Gameplay</element>
  </Groups>
</fomod>
"@ | Set-Content "$out\fomod\info.xml" -Encoding utf8NoBOM

# Validación: XML bien formado y cada pak referenciado existe.
foreach ($f in 'ModuleConfig.xml', 'info.xml') { [void]([xml](Get-Content "$out\fomod\$f" -Raw)) }
$cfg = [xml](Get-Content "$out\fomod\ModuleConfig.xml" -Raw)
$refs = @($cfg.SelectNodes('//file') | ForEach-Object { $_.source })
foreach ($r in $refs) { if (-not (Test-Path (Join-Path $out $r))) { throw "El FOMOD apunta a un archivo que no existe: $r" } }
"Patrones: $($cfg.SelectNodes('//pattern').Count)  Archivos referenciados: $($refs.Count)"

@"
RoN Black $Version

== EN: Manual install (without Vortex / Mod Organizer 2) ==
1. Open the "paks" folder.
2. Copy ONLY ONE "pakchunk99-Mods_RoNBlack..." file into:
   Ready Or Not\ReadyOrNot\Content\Paks\~mods\
3. Optional: also copy "pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P.pak" (SWAT block doorways less).
4. Ignore the "fomod" folder.
In game, pick CASUAL+, STANDARD+ or HARD+ when creating a save.

== ES: Instalacion manual (sin Vortex / Mod Organizer 2) ==
1. Abre la carpeta "paks".
2. Copia SOLO UNO de los "pakchunk99-Mods_RoNBlack..." en:
   Ready Or Not\ReadyOrNot\Content\Paks\~mods\
3. Opcional: copia tambien "pakchunk9999-Mods_RoNBlack_ColisionSWAT15_P.pak" (los SWAT estorban menos en las puertas).
4. Ignora la carpeta "fomod".
En el juego, elige CASUAL+, STANDARD+ o HARD+ al crear un archivo de guardado.

== Which pak / Que pak ==
pakchunk99-Mods_RoNBlack_P.pak                                   Recommended / Recomendado
pakchunk99-Mods_RoNBlack_SinTrampas_P.pak                        No traps / Sin trampas
pakchunk99-Mods_RoNBlack_MasSospechosos_P.pak                    More suspects (4+ players) / Mas sospechosos (4+ jugadores)
pakchunk99-Mods_RoNBlack_MenosCiviles_P.pak                      Fewer civilians / Menos civiles
pakchunk99-Mods_RoNBlack_SinTrampas_MasSospechosos_P.pak         No traps + more suspects
pakchunk99-Mods_RoNBlack_SinTrampas_MenosCiviles_P.pak           No traps + fewer civilians
pakchunk99-Mods_RoNBlack_MasSospechosos_MenosCiviles_P.pak       More suspects + fewer civilians
pakchunk99-Mods_RoNBlack_SinTrampas_MasSospechosos_MenosCiviles_P.pak   All three / Las tres

Source / Codigo: https://github.com/AXC000001/RoN-AI  (GPL-3.0)
"@ | Set-Content "$out\README - LEEME.txt" -Encoding utf8NoBOM

$zip = "$T\dist\RoN-Black-$Version.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$out\*" -DestinationPath $zip
"{0}: {1:N0} bytes" -f $zip, (Get-Item $zip).Length
