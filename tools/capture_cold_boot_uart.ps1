param(
  [int]$Trials = 1,
  [string]$Port = 'COM9',
  [string]$DeviceInstancePattern = 'VID_1A86&PID_55D3',
  [int]$BaselineSeconds = 6,
  [int]$ObserveSeconds = 15,
  [int]$WaitForDisconnectSeconds = 120,
  [int]$WaitForReconnectSeconds = 120,
  [switch]$DiagnosticR92,
  [string]$OutputDirectory = (Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\cold-boot-captures')
)
$ErrorActionPreference = 'Stop'
if ($Trials -lt 1 -or $Trials -gt 10) { throw 'Trials must be 1..10' }
if ($BaselineSeconds -lt 3 -or $ObserveSeconds -lt 5) { throw 'Baseline >=3 s and observation >=5 s required' }
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null

function Resolve-BoardPort {
  param([string]$Fallback, [string]$Pattern)
  $querySucceeded = $false
  try {
    $devices = @(Get-PnpDevice -Class Ports -PresentOnly -ErrorAction Stop)
    $querySucceeded = $true
    $device = @($devices | Where-Object { $_.InstanceId -match $Pattern } | Select-Object -First 1)
    if ($device.Count -gt 0) {
      $match = [regex]::Match($device[0].FriendlyName, '\((COM\d+)\)$')
      if ($match.Success) { return $match.Groups[1].Value }
    }
  } catch { }
  if ($querySucceeded) { return $null }
  if ([System.IO.Ports.SerialPort]::GetPortNames() -contains $Fallback) { return $Fallback }
  return $null
}

function Open-BoardSerial {
  param([string]$Name)
  $serial = [System.IO.Ports.SerialPort]::new($Name,115200,[System.IO.Ports.Parity]::None,8,[System.IO.Ports.StopBits]::One)
  $serial.Handshake = [System.IO.Ports.Handshake]::None
  $serial.DtrEnable = $false; $serial.RtsEnable = $false
  $serial.ReadTimeout = 100; $serial.WriteTimeout = 100
  try { $serial.Open(); return $serial }
  catch { $serial.Dispose(); throw }
}

function Read-Window {
  param($Serial, [int]$Seconds, $Output, [bool]$Discard)
  if ($Discard) { $Serial.DiscardInBuffer() }
  $buffer = New-Object byte[] 2048
  $deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
  $startLength = $Output.Length
  $connected = $true
  while ([DateTime]::UtcNow -lt $deadline) {
    try {
      $n = $Serial.Read($buffer,0,$buffer.Length)
      if ($n -gt 0) { $Output.Write($buffer,0,$n) }
    } catch [System.TimeoutException] { }
      catch [System.IO.IOException] { $connected = $false; break }
      catch [System.InvalidOperationException] { $connected = $false; break }
  }
  return [pscustomobject]@{ connected=$connected; bytes=($Output.Length-$startLength) }
}

function Get-Indicators {
  param([byte[]]$Data)
  $text = [System.Text.Encoding]::ASCII.GetString($Data)
  $heartbeats = @([regex]::Matches($text,'\[ALIVE\]\s+Count=(\d+)\s+\|\s+Uptime=(\d+)\s+s') | ForEach-Object {
    [pscustomobject]@{ count=[int]$_.Groups[1].Value; uptime=[int]$_.Groups[2].Value }
  })
  $reset = [regex]::Match($text,'(?im)^(?:Reset reason:\s*|RESET reason=)([^\r\n]+)')
  $rom = @([regex]::Matches($text,'(?m)^rst:([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value })
  return [pscustomobject]@{
    heartbeats=$heartbeats; heartbeat_count=$heartbeats.Count
    first_uptime=if($heartbeats.Count){$heartbeats[0].uptime}else{$null}
    last_uptime=if($heartbeats.Count){$heartbeats[-1].uptime}else{$null}
    reset_reason=if($reset.Success){$reset.Groups[1].Value.Trim()}else{$null}
    rom_reset_lines=$rom
    rom_fast_flash_boot=($text -match '(?i)\bboot:0x[0-9a-fA-F]+ \(SPI_FAST_FLASH_BOOT\)')
    diagnostic_revision_9_2=($text -match 'GPIO Revision\s+9\.2')
    board_only=($text -match '(?m)^STATE BOARD_ONLY\s*$')
    flash_bytes=if($text -match '(?m)^FLASH bytes=(\d+)'){[uint64]$Matches[1]}else{$null}
    psram_line=if($text -match '(?m)^PSRAM detected=.*$'){$Matches[0]}else{$null}
    heap_line=if($text -match '(?m)^HEAP free=.*$'){$Matches[0]}else{$null}
    startup_policy=($text -match 'STARTUP_POLICY: application pins are not configured during setup\(\)\.')
    help_response=($text -match '(?m)^COMMANDS: help')
    status_response=($text -match '(?m)^ACTIVE none\s*$' -and $text -match '(?m)^PENDING none\s*$' -and $text -match '(?m)^HEAP free=')
  }
}

function Open-BoardSerialRetry {
  param([string]$Fallback,[string]$Pattern,[int]$Seconds=15)
  $deadline=[DateTime]::UtcNow.AddSeconds($Seconds)
  $lastError='not attempted'
  while([DateTime]::UtcNow -lt $deadline){
    $candidate=Resolve-BoardPort $Fallback $Pattern
    if($candidate){
      try { return [pscustomobject]@{ Port=$candidate; Serial=(Open-BoardSerial $candidate) } }
      catch { $lastError=$_.Exception.Message }
    }
    Start-Sleep -Milliseconds 250
  }
  throw "Serial port did not become openable within ${Seconds}s; last_error=$lastError; ports=$([System.IO.Ports.SerialPort]::GetPortNames() -join ',')"
}

$initial = Open-BoardSerialRetry $Port $DeviceInstancePattern 15
$initialPort = $initial.Port
Write-Output "COLD_BOOT_COLLECTOR board_port=$initialPort baud=115200 dtr=False rts=False trials=$Trials diagnostic_r92=$([bool]$DiagnosticR92) local_output=$OutputDirectory"
Write-Output 'Physical action: USB-only board power, HW-131 OFF, peripherals isolated. At each READY, unplug USB for at least 10 seconds, then reconnect the same cable. Do not hold BOOT.'
if ($initial.Serial.IsOpen) { $initial.Serial.Close() }
$initial.Serial.Dispose()

for ($trial=1; $trial -le $Trials; $trial++) {
  $initial = Open-BoardSerialRetry $Port $DeviceInstancePattern 15
  $activePort = $initial.Port
  $serial = $initial.Serial
  $raw = [System.IO.MemoryStream]::new()
  try {
    $baseline = Read-Window $serial $BaselineSeconds $raw $true
  } finally {
    if ($serial.IsOpen) { $serial.Close() }
    $serial.Dispose()
  }
  if (-not $baseline.connected) { throw "Trial ${trial}: port disconnected during baseline; not counted" }
  $baselineData = $raw.ToArray()
  $base = Get-Indicators $baselineData
  $preUptime = $base.last_uptime
  $stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
  $prefix = Join-Path $OutputDirectory ("${stamp}_trial{0:D2}" -f $trial)
  $rawPath = "$prefix.bin"; $eventPath = "$prefix.events.csv"; $metaPath = "$prefix.json"
  $events = [System.Collections.Generic.List[object]]::new()
  $events.Add([pscustomobject]@{ utc=[DateTime]::UtcNow.ToString('o'); event='BASELINE'; port=$activePort; uptime_s=$preUptime })
  Write-Output "COLD_BOOT_READY trial=$trial/$Trials port=$activePort baseline_uptime_s=$preUptime baseline_heartbeats=$($base.heartbeat_count) log=$rawPath"

  $disconnectDeadline = [DateTime]::UtcNow.AddSeconds($WaitForDisconnectSeconds)
  $lostAt = $null
  while ([DateTime]::UtcNow -lt $disconnectDeadline) {
    $current = Resolve-BoardPort $Port $DeviceInstancePattern
    if (-not $current) { $lostAt=[DateTime]::UtcNow; break }
    Start-Sleep -Milliseconds 100
  }
  if (-not $lostAt) {
    $raw.Dispose()
    throw "Trial ${trial}: USB-UART disconnect not observed within ${WaitForDisconnectSeconds}s; no cold-boot trial counted"
  }
  $events.Add([pscustomobject]@{ utc=$lostAt.ToString('o'); event='USB_DEVICE_ABSENT'; port=$activePort; uptime_s=$null })
  Write-Output "COLD_BOOT_POWER_REMOVED trial=$trial utc=$($lostAt.ToString('o')); leave disconnected >=10s, then reconnect same cable"

  $reconnectDeadline = [DateTime]::UtcNow.AddSeconds($WaitForReconnectSeconds)
  $newPort = $null
  while ([DateTime]::UtcNow -lt $reconnectDeadline) {
    $newPort = Resolve-BoardPort $Port $DeviceInstancePattern
    if ($newPort) { break }
    Start-Sleep -Milliseconds 100
  }
  if (-not $newPort) {
    $raw.Dispose()
    throw "Trial ${trial}: board USB-UART did not return; raw baseline retained in memory only; reconnect and restart collector"
  }
  $appearedAt = [DateTime]::UtcNow
  $offSeconds = ($appearedAt-$lostAt).TotalSeconds
  $events.Add([pscustomobject]@{ utc=$appearedAt.ToString('o'); event='USB_DEVICE_RETURNED'; port=$newPort; uptime_s=$null })
  Write-Output "COLD_BOOT_USB_RETURNED trial=$trial port=$newPort off_seconds=$([math]::Round($offSeconds,2))"

  Start-Sleep -Milliseconds 150
  $opened=Open-BoardSerialRetry $Port $DeviceInstancePattern 15
  $newPort=$opened.Port
  $postSerial=$opened.Serial
  $postStartLength = $raw.Length
  try {
    # Do not discard this buffer: early boot output may already be queued.
    if($DiagnosticR92){
      $earlySeconds=[Math]::Min(5,[Math]::Max(3,$ObserveSeconds-5))
      $early=Read-Window $postSerial $earlySeconds $raw $false
      $commandUtc=[DateTime]::UtcNow.ToString('o')
      $postSerial.Write("help`r`nstatus`r`n")
      $commandRead=Read-Window $postSerial ([Math]::Max(5,$ObserveSeconds-$earlySeconds)) $raw $false
      $post=[pscustomobject]@{connected=($early.connected -and $commandRead.connected);bytes=($early.bytes+$commandRead.bytes)}
    } else {
      $commandUtc=$null
      $post = Read-Window $postSerial $ObserveSeconds $raw $false
    }
  } finally {
    if ($postSerial.IsOpen) { $postSerial.Close() }
    $postSerial.Dispose()
  }
  $allData = $raw.ToArray()
  [System.IO.File]::WriteAllBytes($rawPath,$allData)
  $postData = New-Object byte[] ([int]($allData.Length-$postStartLength))
  if ($postData.Length -gt 0) { [Array]::Copy($allData,$postStartLength,$postData,0,$postData.Length) }
  $postIndicators = Get-Indicators $postData
  $postUptimeRollback = $null -ne $preUptime -and $null -ne $postIndicators.first_uptime -and $postIndicators.first_uptime -lt $preUptime
  $bootEvidence = $post.connected -and $postIndicators.heartbeat_count -gt 0 -and $postUptimeRollback
  $diagnosticEvidence=$post.connected -and $DiagnosticR92 -and $postIndicators.diagnostic_revision_9_2 -and $postIndicators.board_only -and $postIndicators.flash_bytes -eq 16777216 -and $postIndicators.psram_line -and $postIndicators.heap_line -and $postIndicators.startup_policy -and $postIndicators.help_response -and $postIndicators.status_response
  $status = if ($offSeconds -lt 10) { 'FAIL_OFF_TIME_LT_10S' } elseif ($diagnosticEvidence) { 'PASS_R92_BOARD_ONLY_AND_COMMANDS' } elseif ($DiagnosticR92 -and $postData.Length -gt 0) { 'NOT_VERIFIED_INCOMPLETE_R92_OUTPUT' } elseif ($bootEvidence) { 'PASS_APP_HEARTBEAT_UPTIME_RESET' } elseif ($postIndicators.heartbeat_count -gt 0) { 'NOT_VERIFIED_UPTIME_NOT_RESET' } else { 'FAIL_NO_APP_EVIDENCE' }
  $events.Add([pscustomobject]@{ utc=[DateTime]::UtcNow.ToString('o'); event='OBSERVATION_END'; port=$newPort; uptime_s=$postIndicators.last_uptime })
  $events | Export-Csv -LiteralPath $eventPath -NoTypeInformation -Encoding utf8
  $meta = [ordered]@{
    trial=$trial; status=$status; port_before=$activePort; port_after=$newPort; baud=115200
    dtr=$false; rts=$false; off_seconds=[math]::Round($offSeconds,3)
    pre_reset_uptime_seconds=$preUptime; post_first_uptime_seconds=$postIndicators.first_uptime
    post_last_uptime_seconds=$postIndicators.last_uptime; post_heartbeat_count=$postIndicators.heartbeat_count
    post_reset_reason=$postIndicators.reset_reason; rom_reset_lines=$postIndicators.rom_reset_lines
    diagnostic_r92_mode=[bool]$DiagnosticR92; rom_spi_fast_flash_boot=$postIndicators.rom_fast_flash_boot
    diagnostic_revision_9_2=$postIndicators.diagnostic_revision_9_2; board_only=$postIndicators.board_only
    flash_bytes=$postIndicators.flash_bytes; psram_report=$postIndicators.psram_line; heap_report=$postIndicators.heap_line
    startup_policy=$postIndicators.startup_policy; help_response=$postIndicators.help_response
    status_response=$postIndicators.status_response; command_probe_utc=$commandUtc
    usb_disconnect_observed=$true; usb_reconnect_observed=$true; serial_connected_after_reconnect=$post.connected
    raw_bytes=$allData.Length; sha256=(Get-FileHash -LiteralPath $rawPath -Algorithm SHA256).Hash
    raw_path=$rawPath; events_path=$eventPath; captured_utc=[DateTime]::UtcNow.ToString('o')
  }
  [System.IO.File]::WriteAllText($metaPath,($meta|ConvertTo-Json -Depth 5),[System.Text.UTF8Encoding]::new($false))
  $raw.Dispose()
  Write-Output "COLD_BOOT_RESULT trial=$trial/$Trials status=$status port=$newPort rom_spi_fast_flash=$($postIndicators.rom_fast_flash_boot) r92_banner=$($postIndicators.diagnostic_revision_9_2) board_only=$($postIndicators.board_only) flash_bytes=$($postIndicators.flash_bytes) help=$($postIndicators.help_response) status_reply=$($postIndicators.status_response) heartbeat_count=$($postIndicators.heartbeat_count) reset_reason=$($postIndicators.reset_reason) off_s=$([math]::Round($offSeconds,2)) sha256=$($meta.sha256)"
}
Write-Output "COLD_BOOT_COLLECTOR_DONE trials=$Trials logs=$OutputDirectory"
