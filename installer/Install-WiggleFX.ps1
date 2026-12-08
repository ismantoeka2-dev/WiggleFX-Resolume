param(
    [string]$TargetFolder = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Resolume Arena\Extra Effects')
)
$ErrorActionPreference = 'Stop'
$dll = Join-Path $PSScriptRoot 'WiggleFX.dll'
if (-not (Test-Path $dll)) { throw "WiggleFX.dll is missing from $PSScriptRoot" }
New-Item -ItemType Directory -Force -Path $TargetFolder | Out-Null
Copy-Item -Path $dll -Destination (Join-Path $TargetFolder 'WiggleFX.dll') -Force
Write-Host "Wiggle FX installed to: $TargetFolder" -ForegroundColor Green
Write-Host 'Close and restart Resolume Arena to rescan Extra Effects.' -ForegroundColor Yellow
