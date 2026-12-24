param(
  [ValidateSet('StandaloneNoMic')][string]$Profile='StandaloneNoMic',
  [ValidateSet('Production','SourceVerifiedDev')][string]$ContentProfile='Production'
)
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cliPath = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
if (-not (Test-Path -LiteralPath $cliPath)) { throw 'Arduino IDE bundled arduino-cli.exe not found' }
$profileFlag = '-DBB_PROFILE_STANDALONE_NO_MIC=1'
$contentFlag = if ($ContentProfile -eq 'SourceVerifiedDev') { ' -DBB_ALLOW_SOURCE_VERIFIED_CONTENT=1' } else { '' }
$buildPath = '.arduino-build-n16r8'
if ($ContentProfile -eq 'SourceVerifiedDev') { $buildPath += '-source-dev' }
& $cliPath --config-file (Join-Path $projectRoot 'arduino-cli.yaml') compile `
  --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=esp_sr_16' `
  --build-property "compiler.cpp.extra_flags=$profileFlag$contentFlag" `
  --build-path (Join-Path $projectRoot $buildPath) `
  (Join-Path $projectRoot 'firmware\BrailleBuddyVN')
exit $LASTEXITCODE
