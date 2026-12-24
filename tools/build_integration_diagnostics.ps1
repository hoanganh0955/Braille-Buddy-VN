$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cliPath = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path -LiteralPath $cliPath)) { throw 'Arduino IDE bundled arduino-cli.exe not found' }
$sketch = Join-Path $projectRoot 'hardware\diagnostics\IntegrationDiagnosticsR93'
$build = Join-Path $projectRoot '.arduino-build-integration-r93'
$fqbn = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200'
Write-Output "BUILD_ONLY fqbn=$fqbn"
Write-Output "BUILD_PATH $build"
Write-Output 'No upload, flash erase, NVS write, partition write or eFuse operation is performed.'
& $cliPath --config-file (Join-Path $projectRoot 'arduino-cli.yaml') compile --fqbn $fqbn --build-path $build $sketch
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
$compileDb = Get-Content -LiteralPath (Join-Path $build 'compile_commands.json') -Raw
$opiHeader = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp32\tools\esp32s3-libs\3.3.11\dio_opi\include\sdkconfig.h'
if ($compileDb -notmatch 'dio_opi[/\\]include' -or -not (Test-Path -LiteralPath $opiHeader) -or
    (Get-Content -LiteralPath $opiHeader -Raw) -notmatch '(?m)^#define CONFIG_SPIRAM_MODE_OCT 1$') {
  throw 'Resolved compiler inputs do not prove ESP32-S3 OPI PSRAM mode.'
}
Write-Output 'PSRAM_MODE_VERIFIED OPI (dio_opi SDK include + CONFIG_SPIRAM_MODE_OCT)'
exit 0
