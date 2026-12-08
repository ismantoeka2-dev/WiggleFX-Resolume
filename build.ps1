param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake was not found. Install CMake 3.21+ and make sure cmake.exe is on PATH.'
}
if (-not $env:VCPKG_ROOT) {
    throw 'VCPKG_ROOT is not set. Install vcpkg, then set VCPKG_ROOT to its folder (for example C:\vcpkg).'
}
$toolchain = Join-Path $env:VCPKG_ROOT 'scripts\buildsystems\vcpkg.cmake'
$vcpkgExe = Join-Path $env:VCPKG_ROOT 'vcpkg.exe'
if (-not (Test-Path $toolchain) -or -not (Test-Path $vcpkgExe)) {
    throw 'The VCPKG_ROOT folder does not contain vcpkg.exe and scripts\buildsystems\vcpkg.cmake.'
}

if (-not (Test-Path (Join-Path $root 'vendor\ffgl\CMakeLists.txt'))) {
    & (Join-Path $root 'bootstrap.ps1')
}

Push-Location $root
try {
    Write-Host 'Installing GLEW dependency through vcpkg manifest mode...' -ForegroundColor Cyan
    & $vcpkgExe install --triplet x64-windows-static-md
    if ($LASTEXITCODE -ne 0) { throw 'vcpkg dependency installation failed.' }

    Write-Host 'Configuring x64 Release/Debug build...' -ForegroundColor Cyan
    cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
        -DCMAKE_TOOLCHAIN_FILE="$toolchain" `
        -DVCPKG_TARGET_TRIPLET=x64-windows-static-md
    if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }

    Write-Host "Building WiggleFX ($Configuration)..." -ForegroundColor Cyan
    cmake --build build --config $Configuration --target WiggleFX --parallel
    if ($LASTEXITCODE -ne 0) { throw 'WiggleFX build failed.' }

    $dll = Join-Path $root "build\dist\$Configuration\WiggleFX.dll"
    if (-not (Test-Path $dll)) {
        throw "Build completed but expected DLL was not found at: $dll"
    }

    Write-Host ''
    Write-Host 'BUILD SUCCESSFUL' -ForegroundColor Green
    Write-Host "Plugin: $dll" -ForegroundColor Green
}
finally {
    Pop-Location
}
