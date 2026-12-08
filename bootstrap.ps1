$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$vendor = Join-Path $root 'vendor'
$sdk = Join-Path $vendor 'ffgl'

if (Test-Path (Join-Path $sdk 'CMakeLists.txt')) {
    Write-Host 'Resolume FFGL SDK already exists in vendor\ffgl.' -ForegroundColor Green
    return
}

New-Item -ItemType Directory -Force -Path $vendor | Out-Null
$tempRoot = Join-Path $env:TEMP ('WiggleFX_FFGL_' + [guid]::NewGuid().ToString('N'))
$zipPath = Join-Path $tempRoot 'ffgl.zip'
New-Item -ItemType Directory -Force -Path $tempRoot | Out-Null

try {
    Write-Host 'Downloading the official Resolume FFGL SDK...' -ForegroundColor Cyan
    Invoke-WebRequest -Uri 'https://github.com/resolume/ffgl/archive/refs/heads/master.zip' -OutFile $zipPath
    Expand-Archive -Path $zipPath -DestinationPath $tempRoot -Force

    $extracted = Join-Path $tempRoot 'ffgl-master'
    if (-not (Test-Path (Join-Path $extracted 'CMakeLists.txt'))) {
        throw 'The SDK archive did not contain the expected CMakeLists.txt.'
    }

    if (Test-Path $sdk) { Remove-Item $sdk -Recurse -Force }
    Move-Item -Path $extracted -Destination $sdk
    Write-Host 'Official FFGL SDK installed in vendor\ffgl.' -ForegroundColor Green
}
finally {
    if (Test-Path $tempRoot) { Remove-Item $tempRoot -Recurse -Force }
}
