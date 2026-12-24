param(
  [int]$DurationSeconds = 90,
  [switch]$IncludeI2S,
  [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\hardware\diagnostics\logs')
)

$ErrorActionPreference = 'Stop'
if ($DurationSeconds -lt 30 -or $DurationSeconds -gt 300) { throw 'DurationSeconds must be 30..300' }
$OutputDirectory = (Resolve-Path (New-Item -ItemType Directory -Force -Path $OutputDirectory)).Path
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
$prefix = Join-Path $OutputDirectory "${stamp}_r93usb_buttons"
$rawPath = "$prefix.bin"
$asciiPath = "$prefix.ascii.txt"
$hexPath = "$prefix.hex.txt"
$eventsPath = "$prefix.events.csv"
$metaPath = "$prefix.json"

function Find-NativePort {
  foreach ($device in (Get-PnpDevice -Class Ports -PresentOnly -ErrorAction SilentlyContinue)) {
    if ($device.InstanceId -notmatch 'VID_303A&PID_1001') { continue }
    $problem = (Get-PnpDeviceProperty -InstanceId $device.InstanceId -KeyName 'DEVPKEY_Device_ProblemCode' -ErrorAction SilentlyContinue).Data
    if ($null -ne $problem -and $problem -ne 0) { continue }
    if ($device.FriendlyName -match '\((COM\d+)\)') {
      return [pscustomobject]@{ Port=$Matches[1]; InstanceId=$device.InstanceId; Name=$device.FriendlyName; ProblemCode=$problem }
    }
  }
  return $null
}

$events = [System.Collections.Generic.List[string]]::new(); $events.Add('utc,event,detail')
$lines = [System.Collections.Generic.List[string]]::new()
$lineBuffer = [System.Text.StringBuilder]::new()
$raw = [System.IO.File]::Open($rawPath,[System.IO.FileMode]::CreateNew,[System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$serial = $null
$closeErrors = [System.Collections.Generic.List[string]]::new()
$sessionErrors = [System.Collections.Generic.List[string]]::new()
$markers = @{ pending=$false; active=$false; status=$false; health=$false; monitor=$false; events=0; maxMask=0; i2sPending=$false; i2sActive=$false; i2sDisabled=$false; i2sErrors=0; tonesDone=0; stopAll=$false }
$rxBytes = 0; $uartLost=$false; $lastRxUtc=[DateTime]::UtcNow; $port=$null
$startUtc=[DateTime]::UtcNow

function Receive-Available([int]$Milliseconds) {
  $until=[DateTime]::UtcNow.AddMilliseconds($Milliseconds)
  $buffer=New-Object byte[] 2048
  while ([DateTime]::UtcNow -lt $until) {
    # Telemetry arrives every second; SerialPort does not throw when the USB device disappears.
    if ($markers.monitor -and ([DateTime]::UtcNow-$script:lastRxUtc).TotalSeconds -gt 10) {
      $script:sessionErrors.Add('No telemetry for 10 s; device disconnected or stalled.'); $script:uartLost=$true; break
    }
    try {
      if ($serial.BytesToRead -gt 0) {
        $n=$serial.Read($buffer,0,[Math]::Min($buffer.Length,$serial.BytesToRead))
        if ($n -gt 0) {
          $raw.Write($buffer,0,$n); $raw.Flush(); $script:rxBytes += $n; $script:lastRxUtc=[DateTime]::UtcNow
          $text=[System.Text.Encoding]::ASCII.GetString($buffer,0,$n)
          [void]$lineBuffer.Append($text)
          while ($lineBuffer.ToString().Contains("`n")) {
            $all=$lineBuffer.ToString(); $ix=$all.IndexOf("`n")
            $line=$all.Substring(0,$ix).Trim("`r")
            $lineBuffer.Clear() | Out-Null
            if ($ix+1 -lt $all.Length) { [void]$lineBuffer.Append($all.Substring($ix+1)) }
            $lines.Add($line)
            $events.Add("$([DateTime]::UtcNow.ToString('o')),RX,$($line -replace ',',';')")
            if ($line -match '^STATUS state=(BOARD_ONLY|ACTIVE)') { $markers.status=$true }
            if ($line -match '^STATUS .*buttons=ON') { $markers.active=$true }
            if ($line -match '^HEALTH\s') { $markers.health=$true }
            if ($line -match '^PENDING buttons;') { $markers.pending=$true }
            if ($line -match '^BUTTONS ACTIVE;') { $markers.active=$true }
            if ($line -match '^MONITOR ACTIVE') { $markers.monitor=$true }
            if ($line -match '^BUTTON event=') { $markers.events++; if ($line -match 'braille_mask=(\d+)') { $v=[int]$Matches[1]; if ($v -gt $markers.maxMask) { $markers.maxMask=$v } } }
            if ($line -match '^PENDING i2s;') { $markers.i2sPending=$true }
            if ($line -match '^I2S_ACTIVE ') { $markers.i2sActive=$true; $markers.i2sDisabled=$false }
            if ($line -match '^I2S DISABLED;') { $markers.i2sDisabled=$true; $markers.i2sActive=$false }
            if ($line -match '^I2S_WRITE FAIL') { $markers.i2sErrors++ }
            if ($line -match '^TONE_DONE') { $markers.tonesDone++ }
            if ($line -match '^STOP_ALL complete;') { $markers.stopAll=$true }
            Write-Output "RX $line"
          }
        }
      } else { Start-Sleep -Milliseconds 10 }
    } catch [System.TimeoutException] { }
    catch { $script:sessionErrors.Add("RX: $($_.Exception.Message)"); $script:uartLost=$true; break }
  }
}

function Send-Line([string]$Text) {
  $serial.Write("$Text`r`n")
  $events.Add("$([DateTime]::UtcNow.ToString('o')),TX,$Text")
  Write-Output "TX $Text"
}

try {
  $port=Find-NativePort
  if (-not $port) { throw 'No present Espressif Native USB VID 303A:1001 port with PnP ProblemCode 0.' }
  $serial=[System.IO.Ports.SerialPort]::new($port.Port,115200,[System.IO.Ports.Parity]::None,8,[System.IO.Ports.StopBits]::One)
  $serial.Handshake=[System.IO.Ports.Handshake]::None; $serial.DtrEnable=$false; $serial.RtsEnable=$false
  $serial.ReadTimeout=100; $serial.WriteTimeout=500; $serial.Open()
  $events.Add("$([DateTime]::UtcNow.ToString('o')),OPEN,$($port.Port) $($port.InstanceId) PnP=$($port.ProblemCode) DTR=off RTS=off")
  Write-Output "BUTTON_TEST_CAPTURE_READY port=$($port.Port) baud=115200 duration_s=$DurationSeconds raw=$rawPath"

  Send-Line 'status'; Receive-Available 500
  Send-Line 'health'; Receive-Available 500
  if (-not $markers.active) {
    Send-Line 'enable buttons'; Receive-Available 1000
    if (-not $markers.pending) { throw 'Did not receive the firmware button confirmation prompt; buttons were not confirmed.' }
    Send-Line 'confirm buttons'; Receive-Available 1000
    if (-not $markers.active) { throw 'Did not receive BUTTONS ACTIVE; stopping without enabling other hardware.' }
  } else { Write-Output 'BUTTONS_ALREADY_ACTIVE; retaining current state.' }
  Send-Line 'monitor start'; Receive-Available 500
  if (-not $markers.monitor) { throw 'Monitor did not report active; button input is active but telemetry is unverified.' }

  if ($IncludeI2S) {
    Send-Line 'enable i2s'; Receive-Available 1000
    if (-not $markers.i2sPending) { throw 'I2S confirmation prompt was not received; I2S was not enabled.' }
    Send-Line 'confirm i2s'; Receive-Available 1000
    if (-not $markers.i2sActive) { throw 'I2S did not report active; stopping without tone.' }
    foreach ($tone in @(@(440,500),@(880,500))) {
      Send-Line "tone $($tone[0]) $($tone[1])"; Receive-Available 800
    }
    foreach ($frequency in @(440,880)) {
      Send-Line "tone $frequency 2000"
      Write-Output "PRESS_BUTTON_DURING_TONE_NOW hz=$frequency duration_ms=2000"
      Receive-Available 2300
    }
    Write-Output "INTEGRATED_STABILITY_ACTIVE: buttons and I2S enabled, tone idle, observing ${DurationSeconds}s telemetry."
    Receive-Available ($DurationSeconds*1000)
    Send-Line 'stop audio'; Receive-Available 300
    Send-Line 'disable i2s'; Receive-Available 1500
    if (-not $markers.i2sDisabled) { throw 'I2S disable/release was not confirmed; stop sequence ended here.' }
    Send-Line 'health'; Receive-Available 500
    Send-Line 'enable i2s'; Receive-Available 1000
    if (-not $markers.i2sPending) { throw 'I2S re-enable prompt was not received.' }
    Send-Line 'confirm i2s'; Receive-Available 1000
    if (-not $markers.i2sActive) { throw 'I2S re-enable did not report active.' }
    Send-Line 'tone 440 500'; Receive-Available 800
    Send-Line 'stop all'; Receive-Available 1800
    Send-Line 'status'; Receive-Available 500
    Send-Line 'health'; Receive-Available 500
  } else {
    Write-Output 'BUTTONS_ACTIVE_READY: test each of the 9 keys, then brief Braille chords; keep wiring and power unchanged.'
    Receive-Available ($DurationSeconds*1000)
  }
  if (-not $uartLost -and $serial.IsOpen) { Send-Line 'monitor stop'; Receive-Available 500 }
} catch {
  $sessionErrors.Add($_.Exception.Message)
  Write-Output "COLLECTOR_ERROR $($_.Exception.Message)"
} finally {
  try { $raw.Flush(); $raw.Dispose() } catch { }
  try { if ($serial -and $serial.IsOpen) { $serial.Close() } } catch { $closeErrors.Add($_.Exception.Message) }
  try { if ($serial) { $serial.Dispose() } } catch { $closeErrors.Add($_.Exception.Message) }
}

$bytes=[System.IO.File]::ReadAllBytes($rawPath)
$ascii=[System.Text.StringBuilder]::new(); $hex=[System.Text.StringBuilder]::new()
for($i=0;$i -lt $bytes.Length;$i++) {
  $v=[int]$bytes[$i]
  if($v -eq 10){[void]$ascii.Append("`n")} elseif($v -eq 13){[void]$ascii.Append("`r")} elseif($v -ge 32 -and $v -le 126){[void]$ascii.Append([char]$v)} else {[void]$ascii.Append(('\x{0:X2}' -f $v))}
  if(($i%16)-eq 0){[void]$hex.Append(('{0:X8}: ' -f $i))}; [void]$hex.Append(('{0:X2} ' -f $v)); if(($i%16)-eq 15){[void]$hex.Append("`n")}
}
if(($bytes.Length%16)-ne 0){[void]$hex.Append("`n")}
[System.IO.File]::WriteAllText($asciiPath,$ascii.ToString(),[System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($hexPath,$hex.ToString(),[System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllLines($eventsPath,$events,[System.Text.UTF8Encoding]::new($false))
$meta=[ordered]@{ port=if($port){$port.Port}else{$null}; instance_id=if($port){$port.InstanceId}else{$null}; rx_bytes=$bytes.Length; status=$markers.status; health=$markers.health; buttons_active=$markers.active; monitor_active=$markers.monitor; button_events=$markers.events; maximum_reported_braille_mask=$markers.maxMask; i2s_requested=[bool]$IncludeI2S; i2s_active=$markers.i2sActive; i2s_disabled=$markers.i2sDisabled; i2s_errors=$markers.i2sErrors; tones_done=$markers.tonesDone; stop_all=$markers.stopAll; uart_lost=$uartLost; close_errors=@($closeErrors.ToArray()); session_errors=@($sessionErrors.ToArray()); start_utc=$startUtc.ToString('o'); end_utc=[DateTime]::UtcNow.ToString('o'); raw_path=$rawPath; sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath $rawPath).Hash }
$meta | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $metaPath -Encoding utf8
Write-Output "BUTTON_CAPTURE_COMPLETE bytes=$($bytes.Length) status=$($markers.status) health=$($markers.health) buttons=$($markers.active) monitor=$($markers.monitor) events=$($markers.events) uart_lost=$uartLost close_errors=$($closeErrors.Count) raw=$rawPath"
