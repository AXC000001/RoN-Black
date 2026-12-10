# Prepara (o restaura) el entorno de compilación de RoN Black Plus en tools\.
# Uso: pwsh -File tools\scripts\setup-plus.ps1 [-SinCompilar]
#
# Requisitos que NO instala este script (ver SETUP.md):
#   - Visual Studio Build Tools 2022 con "Desarrollo para el escritorio con C++"
#   - Git
#   - Cuenta de GitHub vinculada a una cuenta (gratis) de Epic Games, para el submódulo UEPseudo
#
# Es seguro ejecutarlo varias veces: lo que ya está hecho se salta.

param(
    [string]$UE4SSVersion = 'v4.0.0',
    [switch]$SinCompilar
)
$ErrorActionPreference = 'Stop'
$tools = (Resolve-Path "$PSScriptRoot\..").Path
$src   = "$tools\RE-UE4SS"

function Paso($t) { Write-Host "`n== $t" -ForegroundColor Cyan }

# 1. Git
Paso 'Git'
if (-not (Get-Command git.exe -ErrorAction SilentlyContinue)) { throw 'Falta Git (git-scm.com).' }
git --version

# 2. Rust en tools\rust (no toca la instalación de Rust que haya en el usuario)
Paso 'Rust'
$env:RUSTUP_HOME = "$tools\rust\rustup"
$env:CARGO_HOME  = "$tools\rust\cargo"
if (-not (Test-Path "$env:CARGO_HOME\bin\rustc.exe")) {
    $dl = "$tools\tmp\rustup"; New-Item -ItemType Directory -Force $dl | Out-Null
    Invoke-WebRequest 'https://static.rust-lang.org/rustup/dist/x86_64-pc-windows-msvc/rustup-init.exe' -OutFile "$dl\rustup-init.exe"
    & "$dl\rustup-init.exe" -y --no-modify-path --profile minimal --default-toolchain stable
    if ($LASTEXITCODE) { throw 'rustup-init falló.' }
    Remove-Item $dl -Recurse -Force
}

# 3. Entorno (MSVC, CMake, Ninja, Rust, git por HTTPS)
Paso 'Entorno'
. "$PSScriptRoot\env-plus.ps1"

# 4. Código de UE4SS y submódulos
Paso "Código de UE4SS $UE4SSVersion"
if (-not (Test-Path "$src\.git")) {
    git -c advice.detachedHead=false clone --depth 1 --branch $UE4SSVersion https://github.com/UE4SS-RE/RE-UE4SS.git $src
    if ($LASTEXITCODE) { throw 'No se pudo clonar RE-UE4SS.' }
}
git -C $src submodule update --init --depth 1 deps/first/patternsleuth
git ls-remote https://github.com/Re-UE4SS/UEPseudo.git HEAD *> $null
if ($LASTEXITCODE) {
    throw @'
Sin acceso a UEPseudo (repositorio privado de Epic).
1. En epicgames.com: Account -> Apps and Accounts -> GitHub -> Connect.
2. Acepta la invitación en https://github.com/orgs/EpicGames/invitation
3. Vuelve a ejecutar este script.
'@
}
git -C $src submodule update --init --depth 1 deps/first/Unreal
if ($LASTEXITCODE) { throw 'No se pudo descargar UEPseudo.' }

# 5. Compilación de prueba (la primera tarda; las siguientes son incrementales)
if ($SinCompilar) { Write-Host "`nListo (sin compilar)."; return }
Paso 'Compilando UE4SS (CMake + Ninja)'
Push-Location $src
try {
    cmake -B build_cmake -G Ninja -DCMAKE_BUILD_TYPE=Game__Shipping__Win64
    if ($LASTEXITCODE) { throw 'Falló la configuración de CMake.' }
    cmake --build build_cmake
    if ($LASTEXITCODE) { throw 'Falló la compilación.' }
} finally { Pop-Location }

$dll = "$src\build_cmake\Game__Shipping__Win64\bin\UE4SS.dll"
if (-not (Test-Path $dll)) { throw "No apareció $dll" }
Write-Host "`nListo: $dll" -ForegroundColor Green
