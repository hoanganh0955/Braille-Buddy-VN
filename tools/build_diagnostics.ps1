param([ValidateSet('Hardware')][string]$Kind='Hardware')
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cliPath = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path -LiteralPath $cliPath)) { throw 'Arduino IDE bundled arduino-cli.exe not found' }
$sketch = Join-Path $projectRoot 'hardware\diagnostics\HardwareDiagnostics'
$build = Join-Path $projectRoot '.arduino-build-diagnostics'
& $cliPath --config-file (Join-Path $projectRoot 'arduino-cli.yaml') compile `
  --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200' `
  --build-path $build $sketch
exit $LASTEXITCODE
