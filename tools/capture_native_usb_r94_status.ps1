param(
  [int]$ListenSeconds = 2,
  [int]$ResponseWaitMs = 4000,
  [string]$CommandList = 'help|status|pins|health',
  [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\hardware\diagnostics\logs')
)
$ErrorActionPreference = 'Stop'
$Commands = @($CommandList -split '\|')
if ($ListenSeconds -lt 1 -or $ListenSeconds -gt 30) { throw 'ListenSeconds must be 1..30' }
if ($ResponseWaitMs -lt 250 -or $ResponseWaitMs -gt 120000) { throw 'ResponseWaitMs must be 250..120000' }
$OutputDirectory = (Resolve-Path (New-Item -ItemType Directory -Force -Path $OutputDirectory)).Path
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
$prefix = Join-Path $OutputDirectory "${stamp}_r94_runtime"
$rawPath = "$prefix.bin"; $asciiPath = "$prefix.ascii.txt"; $hexPath = "$prefix.hex.txt"; $metaPath = "$prefix.json"
$device = Get-PnpDevice -Class Ports -PresentOnly -ErrorAction Stop | Where-Object { $_.InstanceId -match 'VID_303A&PID_1001' -and $_.FriendlyName -match '\((COM\d+)\)' } | Select-Object -First 1
if (-not $device) { throw 'Native USB ESP32-S3 (VID 303A:1001) is not present.' }
$problem = (Get-PnpDeviceProperty -InstanceId $device.InstanceId -KeyName 'DEVPKEY_Device_ProblemCode' -ErrorAction SilentlyContinue).Data
if ($null -ne $problem -and $problem -ne 0) { throw "Native USB PnP ProblemCode=$problem" }
$port = [regex]::Match($device.FriendlyName,'\((COM\d+)\)').Groups[1].Value
$sp = [IO.Ports.SerialPort]::new($port,115200,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
$sp.Handshake=[IO.Ports.Handshake]::None; $sp.DtrEnable=$false; $sp.RtsEnable=$false; $sp.ReadTimeout=100; $sp.WriteTimeout=500
$raw = [IO.MemoryStream]::new(); $lines=[Collections.Generic.List[string]]::new(); $errors=[Collections.Generic.List[string]]::new(); $sent=[Collections.Generic.List[string]]::new()
$timeline=[Collections.Generic.List[object]]::new(); $clock=[Diagnostics.Stopwatch]::StartNew()
try {
  $sp.Open(); $sp.DiscardInBuffer()
  Write-Output "R94_STATUS_CAPTURE_READY port=$port baud=115200 vidpid=303A:1001 pnp=$problem dtr=off rts=off raw=$rawPath"
  $deadline=[DateTime]::UtcNow.AddSeconds($ListenSeconds); $buf=New-Object byte[] 2048
  while([DateTime]::UtcNow -lt $deadline) { try { $n=$sp.Read($buf,0,$buf.Length); if($n -gt 0){$raw.Write($buf,0,$n);$timeline.Add([ordered]@{ms=$clock.ElapsedMilliseconds;dir='RX';data=[Text.Encoding]::ASCII.GetString($buf,0,$n)})}} catch [TimeoutException]{} }
  foreach($command in $Commands) {
    $sp.Write("$command`r`n"); $sent.Add($command); $timeline.Add([ordered]@{ms=$clock.ElapsedMilliseconds;dir='TX';data=$command}); Write-Output "TX $command"
    # Stop at the known final line, or after 400 ms of silence; ResponseWaitMs is the upper bound.
    $endPattern=switch($command){'scan i2c'{'I2C_SCAN done[^\n]*\n'} 'sd verify'{'SD_VERIFY (DONE|FAIL|BLOCKED)[^\n]*\n'} 'sd info'{'SD_(INFO (DONE|BLOCKED)|ROOT FAIL)[^\n]*\n'} 'confirm sd'{'(SD_MOUNT|CONFIRM REJECTED|SD already)[^\n]*\n'} 'health'{'HEALTH [^\n]*\n'} 'status'{'STATUS state=[^\n]*\n'} default{if($command -match '^(tone|play) '){'AUDIO(_DONE| BLOCKED)[^\n]*\n'}else{$null}}}
    $reply=''; $lastRx=$null
    $until=[DateTime]::UtcNow.AddMilliseconds($ResponseWaitMs)
    while([DateTime]::UtcNow -lt $until) { try { $n=$sp.Read($buf,0,$buf.Length); if($n -gt 0){$raw.Write($buf,0,$n);$timeline.Add([ordered]@{ms=$clock.ElapsedMilliseconds;dir='RX';data=[Text.Encoding]::ASCII.GetString($buf,0,$n)}); $reply+=[Text.Encoding]::ASCII.GetString($buf,0,$n); $lastRx=[DateTime]::UtcNow}} catch [TimeoutException]{}
      if($endPattern){if($reply -cmatch $endPattern){break}} elseif($lastRx -and ([DateTime]::UtcNow-$lastRx).TotalMilliseconds -ge 400){break} }
  }
} catch { $errors.Add($_.Exception.ToString()); Write-Output "COLLECTOR_ERROR $($_.Exception.Message)" }
finally { try{$raw.Flush()}catch{}; try{if($sp.IsOpen){$sp.Close()}}catch{$errors.Add("Close: $($_.Exception.Message)")}; try{$sp.Dispose()}catch{$errors.Add("Dispose: $($_.Exception.Message)")} }
$bytes=$raw.ToArray(); [IO.File]::WriteAllBytes($rawPath,$bytes); $text=[Text.Encoding]::ASCII.GetString($bytes); [IO.File]::WriteAllText($asciiPath,$text,[Text.UTF8Encoding]::new($false))
$hex=([BitConverter]::ToString($bytes) -replace '-', ' '); [IO.File]::WriteAllText($hexPath,$hex,[Text.UTF8Encoding]::new($false))
$allText=[Text.Encoding]::ASCII.GetString($bytes)
$meta=[ordered]@{utc=$stamp;port=$port;instance_id=$device.InstanceId;problem_code=$problem;listen_seconds=$ListenSeconds;response_wait_ms=$ResponseWaitMs;commands_sent=@($sent.ToArray());timeline=@($timeline.ToArray());raw_bytes=$bytes.Length;banner_r94=($allText -match 'R9\.[4-6]-USB');board_only=($allText -match 'STATUS state=BOARD_ONLY');help_seen=($allText -match 'COMMANDS help');status_seen=($allText -match 'STATUS state=');pins_seen=($allText -match 'GPIO_REV=9\.2');health_seen=($allText -match 'HEALTH ');errors=@($errors.ToArray());sha256=(Get-FileHash -LiteralPath $rawPath -Algorithm SHA256).Hash;raw_path=$rawPath}
$meta|ConvertTo-Json -Depth 4|Set-Content -LiteralPath $metaPath -Encoding utf8
Write-Output "R94_STATUS_CAPTURE_DONE bytes=$($bytes.Length) banner=$($meta.banner_r94) board_only=$($meta.board_only) help=$($meta.help_seen) status=$($meta.status_seen) pins=$($meta.pins_seen) health=$($meta.health_seen) sha256=$($meta.sha256) raw=$rawPath"
