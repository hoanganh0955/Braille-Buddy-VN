# Development build: Native USB console, SOURCE_VERIFIED content, diagnostics on. Not a production release.
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$cli=Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
$tool=Join-Path $env:LOCALAPPDATA 'Arduino15\packages\esp32\tools\esptool_py\5.3.1\esptool.exe'
$sketch=Join-Path $root 'firmware\BrailleBuddyVN'
$source=Join-Path $sketch 'BrailleBuddyVN.ino'
$build=Join-Path $root '.arduino-build-master-usb'
# SHA-256 of the default.csv partition table that is on the device (same as the R9.3-USB build).
$refHash='148B959CBFF1C38AA8E1D5C0BA9D612C54997B945E56A63F41223EEF650653A1'
# Optional: local Arduino folders. Without the file, the Arduino IDE defaults are used.
$config=Join-Path $root 'arduino-cli.yaml'
$configArgs=@();if(Test-Path $config){$configArgs=@('--config-file',$config)}
$artifactDir=Join-Path $root 'hardware\diagnostics\artifacts'
$fqbn='esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=default,FlashMode=dio,UploadSpeed=115200,USBMode=hwcdc,CDCOnBoot=cdc'
if(-not(Test-Path $source)){throw 'Master source missing'}
if(-not(Test-Path $cli) -or -not(Test-Path $tool)){throw 'Arduino Core bundled CLI or esptool 5.3.1 missing'}
Write-Output "BUILD_ONLY fqbn=$fqbn"
Write-Output "BUILD_PATH $build"
Write-Output 'No upload or flash operation is performed.'
& $cli @configArgs compile --fqbn $fqbn --build-property "compiler.cpp.extra_flags=-DBB_PROFILE_STANDALONE_NO_MIC=1 -DBB_ALLOW_SOURCE_VERIFIED_CONTENT=1 -DBB_ENABLE_DIAGNOSTICS=1 -DBB_AUDIO_VOLUME_PERCENT=35" --build-path $build $sketch
if($LASTEXITCODE -ne 0){exit $LASTEXITCODE}
$db=Get-Content (Join-Path $build 'compile_commands.json') -Raw -Encoding utf8
if($db -notmatch '(?m)"-DARDUINO_USB_MODE=1"' -or $db -notmatch '(?m)"-DARDUINO_USB_CDC_ON_BOOT=1"'){throw 'USB CDC options not proven in compiler commands'}
if($db -notmatch 'dio_opi[/\\]include'){throw 'OPI toolchain selection not proven'}
$bin=Join-Path $build 'BrailleBuddyVN.ino.bin'
$part=Join-Path $build 'BrailleBuddyVN.ino.partitions.bin'
if(-not(Test-Path $bin) -or -not(Test-Path $part)){throw 'Expected app/partition output missing'}
$partHash=(Get-FileHash $part -Algorithm SHA256).Hash
if($partHash -ne $refHash){throw 'Master partition table differs from verified default.csv R9.3-USB table'}
$img=& $tool image-info $bin 2>&1;if($LASTEXITCODE -ne 0){$img;throw 'image-info failed'};$imgText=$img -join "`n"
if($imgText -notmatch 'ESP32-S3' -or $imgText -notmatch 'Flash size: 16MB' -or $imgText -notmatch 'Flash freq: 80m' -or $imgText -notmatch 'Flash mode: DIO' -or $imgText -notmatch 'Checksum: .*\(valid\)' -or $imgText -notmatch 'Validation hash: .*\(valid\)'){$imgText;throw 'Image metadata/checksum failed'}
$size=(Get-Item $bin).Length;$hash=(Get-FileHash $bin -Algorithm SHA256).Hash;$start=0x10000L;$end=$start+$size;$erase=[long]([Math]::Ceiling($end/4096.0)*4096);$appEnd=0x150000L;if($erase -gt $appEnd){throw 'App image/erase envelope exceeds app0'}
New-Item -ItemType Directory -Force $artifactDir|Out-Null
$final=Join-Path $artifactDir 'BrailleBuddyVN_Master_USB_SourceVerifiedDev.bin';Copy-Item -LiteralPath $bin -Destination $final -Force
Write-Output 'USB_MODE_VERIFIED CDCOnBoot=cdc USBMode=hwcdc ARDUINO_USB_MODE=1 ARDUINO_USB_CDC_ON_BOOT=1'
Write-Output "PARTITION_TABLE_HASH=$partHash MATCH_R93_USB=PASS"
$imgText|Write-Output
Write-Output "APP_BIN=$final`nAPP_SIZE=$size`nAPP_SHA256=$hash"
Write-Output ('APP0_PAYLOAD=[0x{0:X},0x{1:X})' -f $start,$end)
Write-Output ('APP0_SECTOR_ENVELOPE=[0x{0:X},0x{1:X})' -f $start,$erase)
Write-Output ('APP0_PARTITION=[0x10000,0x{0:X})' -f $appEnd)
