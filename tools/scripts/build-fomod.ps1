param([string]$Version = "0.2.0")
# Empaqueta los paks de release\ en un instalador FOMOD bilingüe (Vortex / Mod Organizer 2).
# Una pregunta Sí/No por módulo opcional (design\modulos\*.json); el instalador copia el único pak que
# corresponde a esa combinación (flags + conditionalFileInstalls).
# Requiere haber corrido antes tools\scripts\build-all.ps1.
$ErrorActionPreference = 'Stop'
$T = (Resolve-Path "$PSScriptRoot\..\..").Path
. "$PSScriptRoot\modulos.ps1"
$opciones = (Get-Modulos $T).Opcionales
$out = "$T\dist\RoN Black"
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory -Force "$out\fomod", "$out\paks" | Out-Null

function Esc([string]$s) { [Security.SecurityElement]::Escape($s) }

$x = [Text.StringBuilder]::new()
function L([string]$s) { [void]$x.AppendLine($s) }
L '<?xml version="1.0" encoding="UTF-8"?>'
L '<config xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xsi:noNamespaceSchemaLocation="http://qconsulting.ca/fo3/ModConfig5.0.xsd">'
L '  <moduleName>RoN Black</moduleName>'
L '  <installSteps order="Explicit">'
L '    <installStep name="Modules / Modulos">'
L '      <optionalFileGroups order="Explicit">'
foreach ($o in $opciones) {
  L "        <group name=`"$(Esc $o.nombre)`" type=`"SelectExactlyOne`">"
  L '          <plugins order="Explicit">'
  foreach ($p in @(@{ L = $o.no; V = 'No'; D = $o.descNo }, @{ L = $o.si; V = 'Si'; D = $o.descSi })) {
    $tipo = if ($p.V -eq $o.recomendado) { 'Recommended' } else { 'Optional' }
    L "            <plugin name=`"$(Esc $p.L)`">"
    L "              <description>$(Esc $p.D)</description>"
    L "              <conditionFlags><flag name=`"$($o.flag)`">$($p.V)</flag></conditionFlags>"
    L "              <typeDescriptor><type name=`"$tipo`" /></typeDescriptor>"
    L '            </plugin>'
  }
  L '          </plugins>'
  L '        </group>'
}
L '      </optionalFileGroups>'
L '    </installStep>'
L '  </installSteps>'

# Un patrón por combinación: instala el pak que le toca.
$paks = [Collections.Generic.List[string]]::new()
L '  <conditionalFileInstalls>'
L '    <patterns>'
for ($i = 0; $i -lt (1 -shl $opciones.Count); $i++) {
  $pak = "$(Get-NombrePak (Get-Seleccion $opciones $i)).pak"
  if (-not (Test-Path "$T\release\$pak")) { throw "Falta release\$pak (corre build-all.ps1)" }
  Copy-Item "$T\release\$pak" "$out\paks\$pak"; $paks.Add($pak)
  L '      <pattern>'
  L '        <dependencies operator="And">'
  for ($b = 0; $b -lt $opciones.Count; $b++) {
    $v = if ($i -band (1 -shl $b)) { 'Si' } else { 'No' }
    L "          <flagDependency flag=`"$($opciones[$b].flag)`" value=`"$v`" />"
  }
  L '        </dependencies>'
  L "        <files><file source=`"paks\$pak`" destination=`"$pak`" /></files>"
  L '      </pattern>'
}
L '    </patterns>'
L '  </conditionalFileInstalls>'
L '</config>'
[IO.File]::WriteAllText("$out\fomod\ModuleConfig.xml", $x.ToString(), [Text.UTF8Encoding]::new($false))

@"
<?xml version="1.0" encoding="UTF-8"?>
<fomod>
  <Name>RoN Black</Name>
  <Author>AXC000001</Author>
  <Version>$Version</Version>
  <Website>https://github.com/AXC000001/RoN-AI</Website>
  <Description>AI overhaul for Ready or Not, built from the vanilla files. Changes the game's own difficulties; optional modules for the player, traps, suspects, civilians and SWAT collision. Pak-only, no UE4SS. / Rediseno de la IA de Ready or Not, hecho desde los archivos vanilla. Cambia las dificultades del juego; modulos opcionales para el jugador, trampas, sospechosos, civiles y colision SWAT. Solo paks, sin UE4SS.</Description>
  <Groups>
    <element>AI</element>
    <element>Gameplay</element>
  </Groups>
</fomod>
"@ | Set-Content "$out\fomod\info.xml" -Encoding utf8NoBOM

# Validación: XML bien formado, un patrón por combinación y cada pak referenciado existe.
foreach ($f in 'ModuleConfig.xml', 'info.xml') { [void]([xml](Get-Content "$out\fomod\$f" -Raw)) }
$cfg = [xml](Get-Content "$out\fomod\ModuleConfig.xml" -Raw)
$refs = @($cfg.SelectNodes('//file') | ForEach-Object { $_.source })
foreach ($r in $refs) { if (-not (Test-Path (Join-Path $out $r))) { throw "El FOMOD apunta a un archivo que no existe: $r" } }
if ($cfg.SelectNodes('//pattern').Count -ne (1 -shl $opciones.Count)) { throw 'Faltan patrones en el FOMOD' }
"Modulos opcionales: $($opciones.Count)  Patrones: $($cfg.SelectNodes('//pattern').Count)"

$tabla = ($opciones | ForEach-Object { "  {0,-16} {1}" -f $_.flag, $_.si }) -join "`n"
@"
RoN Black $Version

== EN: Manual install (without Vortex / Mod Organizer 2) ==
1. Open the "paks" folder. The plain one, pakchunk99-Mods_RoNBlack_P.pak, is the AI only.
2. Each extra module adds its name to the file name. Pick the ONE file whose name lists
   exactly the modules you want, and copy it into:
   Ready Or Not\ReadyOrNot\Content\Paks\~mods\
3. Ignore the "fomod" folder.
RoN Black changes the game's own difficulties (Casual, Standard, Hard). To play vanilla, remove the pak.

== ES: Instalacion manual (sin Vortex / Mod Organizer 2) ==
1. Abre la carpeta "paks". El basico, pakchunk99-Mods_RoNBlack_P.pak, es solo la IA.
2. Cada modulo extra agrega su nombre al del archivo. Elige UN solo archivo cuyo nombre lleve
   justo los modulos que quieres, y copialo en:
   Ready Or Not\ReadyOrNot\Content\Paks\~mods\
3. Ignora la carpeta "fomod".
RoN Black cambia las dificultades del juego (Casual, Estandar, Dificil). Para jugar vanilla, quita el pak.

== Modules / Modulos ==
$tabla
Recommended / Recomendado: $(Get-NombrePak @($opciones | Where-Object { $_.recomendado -eq 'Si' })).pak

Source / Codigo: https://github.com/AXC000001/RoN-AI  (GPL-3.0)
"@ | Set-Content "$out\README - LEEME.txt" -Encoding utf8NoBOM

$zip = "$T\dist\RoN-Black-$Version.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path "$out\*" -DestinationPath $zip
"{0}: {1:N0} bytes" -f $zip, (Get-Item $zip).Length
