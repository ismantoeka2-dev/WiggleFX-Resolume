param(
    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',
    [string]$TargetFolder = (Join-Path $env:USERPROFILE 'Documents\Resolume Arena\Extra Effects')
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$dll = Join-Path $root "build\dist\$Configuration\WiggleFX.dll"

if (-not (Test-Path $dll)) {
    throw "WiggleFX.dll not found. Run .\build.ps1 -Configuration $Configuration first."
}

New-Item -ItemType Directory -Force -Path $TargetFolder | Out-Null
Copy-Item -Path $dll -Destination (Join-Path $TargetFolder 'WiggleFX.dll') -Force
Write-Host "Installed WiggleFX.dll to: $TargetFolder" -ForegroundColor Green
Write-Host 'Close and restart Resolume Arena so it rescans the Extra Effects folder.' -ForegroundColor Yellow
