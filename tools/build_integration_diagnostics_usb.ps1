$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cliPath = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
$tool = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe'
if (-not (Test-Path -LiteralPath $cliPath)) { throw 'Arduino IDE bundled arduino-cli.exe not found' }
if (-not (Test-Path -LiteralPath $tool)) { throw 'Expected Arduino esptool 5.3.1 not found' }

$sourceSketch = Join-Path $projectRoot 'hardware\diagnostics\IntegrationDiagnosticsR93USB'
$sourceFile = Join-Path $sourceSketch 'IntegrationDiagnosticsR93USB.ino'
$uartFile = Join-Path $projectRoot 'hardware\diagnostics\IntegrationDiagnosticsR93\IntegrationDiagnosticsR93.ino'
$build = Join-Path $projectRoot '.arduino-build-integration-r93-usb'
$uartBuild = Join-Path $projectRoot '.arduino-build-integration-r93'
$fqbn = 'esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=cdc'

if (-not (Test-Path -LiteralPath $sourceFile)) { throw 'R9.3-USB sketch is missing' }
if ($build -eq $uartBuild) { throw 'USB build path must remain separate from UART0 build' }
$usbSource = Get-Content -LiteralPath $sourceFile -Raw -Encoding utf8
$uartSource = Get-Content -LiteralPath $uartFile -Raw -Encoding utf8
if ($usbSource.Replace('BRAILLEBUDDY IntegrationDiagnostics R9.3-USB', 'BRAILLEBUDDY IntegrationDiagnostics R9.3') -cne $uartSource) {
  throw 'R9.3-USB source differs from UART0 R9.3 beyond the diagnostic banner.'
}

Write-Output "BUILD_ONLY fqbn=$fqbn"
Write-Output "BUILD_PATH $build"
Write-Output 'No upload, flash erase, NVS write, partition write or eFuse operation is performed.'
& $cliPath --config-file (Join-Path $projectRoot 'arduino-cli.yaml') compile --fqbn $fqbn --build-path $build $sourceSketch
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$compileDb = Get-Content -LiteralPath (Join-Path $build 'compile_commands.json') -Raw -Encoding utf8
if ($compileDb -notmatch '(?m)"-DARDUINO_USB_MODE=1"' -or $compileDb -notmatch '(?m)"-DARDUINO_USB_CDC_ON_BOOT=1"') {
  throw 'Compiler commands do not prove Hardware CDC/JTAG and CDC-on-boot are enabled.'
}
$opiHeader = Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp32\tools\esp32s3-libs\3.3.11\dio_opi\include\sdkconfig.h'
if ($compileDb -notmatch 'dio_opi[/\\]include' -or -not (Test-Path -LiteralPath $opiHeader) -or
    (Get-Content -LiteralPath $opiHeader -Raw -Encoding utf8) -notmatch '(?m)^#define CONFIG_SPIRAM_MODE_OCT 1$') {
  throw 'Resolved compiler inputs do not prove ESP32-S3 OPI PSRAM mode.'
}

$binary = Join-Path $build 'IntegrationDiagnosticsR93USB.ino.bin'
$partition = Join-Path $build 'IntegrationDiagnosticsR93USB.ino.partitions.bin'
$uartPartition = Join-Path $uartBuild 'IntegrationDiagnosticsR93.ino.partitions.bin'
if (-not (Test-Path -LiteralPath $binary) -or -not (Test-Path -LiteralPath $partition)) { throw 'Expected app/partition outputs are missing' }
$partitionBytes = [IO.File]::ReadAllBytes($partition)
$uartPartitionBytes = [IO.File]::ReadAllBytes($uartPartition)
$partitionHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $partition).Hash
$uartPartitionHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $uartPartition).Hash
if ($partitionBytes.Length -ne $uartPartitionBytes.Length -or $partitionHash -ne $uartPartitionHash) {
  throw 'R9.3-USB compiled partition table differs from existing R9.3 default.csv partition table.'
}

$imageInfo = & $tool image-info $binary 2>&1
if ($LASTEXITCODE -ne 0) { $imageInfo | Write-Output; throw 'esptool image-info rejected R9.3-USB.' }
$imageText = $imageInfo -join "`n"
if ($imageText -notmatch 'ESP32-S3' -or $imageText -notmatch 'Flash size: 16MB' -or
    $imageText -notmatch 'Flash freq: 80m' -or $imageText -notmatch 'Flash mode: DIO' -or
    $imageText -notmatch 'Checksum: .*\(valid\)' -or $imageText -notmatch 'Validation hash: .*\(valid\)') {
  $imageText | Write-Output
  throw 'R9.3-USB image metadata/checksum validation failed.'
}

$size = (Get-Item -LiteralPath $binary).Length
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $binary).Hash
$start = 0x10000L
$app0End = 0x150000L
$payloadEnd = $start + $size
$eraseEnd = [long]([Math]::Ceiling($payloadEnd / 4096.0) * 4096)
if ($payloadEnd -gt $app0End -or $eraseEnd -gt $app0End) { throw 'R9.3-USB image exceeds app0 sector-aligned boundary.' }

Write-Output 'USB_MODE_VERIFIED USBMode=hwcdc CDCOnBoot=cdc ARDUINO_USB_MODE=1 ARDUINO_USB_CDC_ON_BOOT=1'
Write-Output 'PSRAM_MODE_VERIFIED OPI'
Write-Output "PARTITION_TABLE_BYTE_MATCH bytes=$($partitionBytes.Length) existing_R9.3_default_csv=PASS"
$imageText | Write-Output
Write-Output "APP_BIN=$binary"
Write-Output "APP_SIZE=$size"
Write-Output "APP_SHA256=$hash"
Write-Output ('APP0_PAYLOAD=[0x{0:X},0x{1:X})' -f $start, $payloadEnd)
Write-Output ('APP0_SECTOR_ENVELOPE=[0x{0:X},0x{1:X})' -f $start, $eraseEnd)
Write-Output ('APP0_PARTITION=[0x10000,0x{0:X})' -f $app0End)
exit 0
