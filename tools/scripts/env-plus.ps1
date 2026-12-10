# Entorno de compilación de RoN Black Plus (C++).
# Uso: . .\tools\scripts\env-plus.ps1   (con el punto delante, para que quede en la sesión)
# Todo lo que se descarga o cachea queda dentro de tools\, en el disco del proyecto.
# Solo se usa de fuera Visual Studio Build Tools 2022 (compilador MSVC, CMake y Ninja).

$tools = (Resolve-Path "$PSScriptRoot\..").Path

$env:RUSTUP_HOME = "$tools\rust\rustup"
$env:CARGO_HOME  = "$tools\rust\cargo"
$env:TEMP = $env:TMP = "$tools\tmp"          # temporales de la compilación
New-Item -ItemType Directory -Force $env:TEMP | Out-Null

# Las dependencias de UE4SS se clonan por SSH (git@github.com:); aquí se usan por HTTPS.
# Solo afecta a esta sesión, no a la configuración global de git.
$env:GIT_CONFIG_COUNT   = '1'
$env:GIT_CONFIG_KEY_0   = 'url.https://github.com/.insteadOf'
$env:GIT_CONFIG_VALUE_0 = 'git@github.com:'

# Compilador de Visual Studio (cl, link, cmake, ninja) para x64.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) { & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath }
if (-not $vs) { throw "Falta Visual Studio Build Tools 2022 con 'Desarrollo para el escritorio con C++'. Ver SETUP.md." }
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
}

$env:PATH = "$tools\rust\cargo\bin;$env:PATH"

if (Get-Command rustc.exe -ErrorAction SilentlyContinue) {
    Write-Host "RoN Black Plus: $(rustc --version) | $((cmake --version)[0]) | MSVC $env:VCToolsVersion"
} else {
    Write-Host "RoN Black Plus: falta Rust en tools\rust (ejecuta tools\scripts\setup-plus.ps1)"
}
