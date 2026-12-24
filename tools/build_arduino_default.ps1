param([ValidateSet('Production','SourceVerifiedDev')][string]$ContentProfile='Production')
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cliPath = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path -LiteralPath $cliPath)) { throw 'Arduino IDE bundled arduino-cli.exe not found' }
$contentFlag = if ($ContentProfile -eq 'SourceVerifiedDev') { ' -DBB_ALLOW_SOURCE_VERIFIED_CONTENT=1' } else { '' }
$buildFolder = if ($ContentProfile -eq 'Production') { '.arduino-build-n16r8-default' } else { '.arduino-build-n16r8-default-source-dev' }
$buildPath = Join-Path $projectRoot $buildFolder
$fqbn = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200'
Write-Output "BUILD_ONLY fqbn=$fqbn"
Write-Output "BUILD_PATH $buildPath"
Write-Output 'No upload or flash write is performed.'
& $cliPath --config-file (Join-Path $projectRoot 'arduino-cli.yaml') compile `
  --fqbn $fqbn `
  --build-property "compiler.cpp.extra_flags=-DBB_PROFILE_STANDALONE_NO_MIC=1$contentFlag" `
  --build-path $buildPath `
  (Join-Path $projectRoot 'firmware\BrailleBuddyVN')
$compileExit = $LASTEXITCODE
if ($compileExit -ne 0) { exit $compileExit }
$compileDb = Get-Content -LiteralPath (Join-Path $buildPath 'compile_commands.json') -Raw
$opiHeader = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp32\tools\esp32s3-libs\3.3.11\dio_opi\include\sdkconfig.h'
if ($compileDb -notmatch 'dio_opi[/\\]include' -or -not (Test-Path -LiteralPath $opiHeader) -or
    (Get-Content -LiteralPath $opiHeader -Raw) -notmatch '(?m)^#define CONFIG_SPIRAM_MODE_OCT 1$') {
  throw 'Resolved compiler inputs do not prove ESP32-S3 OPI PSRAM mode.'
}
Write-Output 'PSRAM_MODE_VERIFIED OPI (dio_opi SDK include + CONFIG_SPIRAM_MODE_OCT)'
exit 0
