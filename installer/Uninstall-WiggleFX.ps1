param(
    [string]$TargetFolder = (Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Resolume Arena\Extra Effects')
)
$ErrorActionPreference = 'Stop'
$dll = Join-Path $TargetFolder 'WiggleFX.dll'
if (Test-Path $dll) {
    Remove-Item -Path $dll -Force
    Write-Host "Wiggle FX removed from: $TargetFolder" -ForegroundColor Green
} else {
    Write-Host "WiggleFX.dll was not found in: $TargetFolder" -ForegroundColor Yellow
}
Write-Host 'Close and restart Resolume Arena if it is still running.' -ForegroundColor Yellow
