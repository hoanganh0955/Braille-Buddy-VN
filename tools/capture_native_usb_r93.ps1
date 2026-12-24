param(
  [int]$DurationSeconds = 90,
  [int]$ReconnectTimeoutSeconds = 15,
  [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\hardware\diagnostics\logs')
)

$ErrorActionPreference = 'Stop'
if ($DurationSeconds -lt 15 -or $DurationSeconds -gt 300) { throw 'DurationSeconds must be 15..300' }
if ($ReconnectTimeoutSeconds -lt 3 -or $ReconnectTimeoutSeconds -gt 60) { throw 'ReconnectTimeoutSeconds must be 3..60' }
$OutputDirectory = (Resolve-Path (New-Item -ItemType Directory -Force -Path $OutputDirectory)).Path
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
$prefix = Join-Path $OutputDirectory "${stamp}_native_usb_r93"
$rawPath = "$prefix.bin"
$asciiPath = "$prefix.ascii.txt"
$hexPath = "$prefix.hex.txt"
$eventsPath = "$prefix.events.csv"
$metaPath = "$prefix.json"

function Find-EspressifNativePort {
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

function New-NativeSerial([string]$PortName) {
  $candidate = [System.IO.Ports.SerialPort]::new($PortName,115200,
    [System.IO.Ports.Parity]::None,8,[System.IO.Ports.StopBits]::One)
  $candidate.Handshake = [System.IO.Ports.Handshake]::None
  $candidate.DtrEnable = $false
  $candidate.RtsEnable = $false
  $candidate.ReadTimeout = 100
  $candidate.WriteTimeout = 500
  $candidate.Open()
  return $candidate
}

$events = [System.Collections.Generic.List[string]]::new()
$events.Add('utc,event,detail')
$raw = [System.IO.File]::Open($rawPath,[System.IO.FileMode]::CreateNew,
  [System.IO.FileAccess]::Write,[System.IO.FileShare]::Read)
$serial = $null
$portInfo = $null
$closeErrors = [System.Collections.Generic.List[string]]::new()
$sessionErrors = [System.Collections.Generic.List[string]]::new()
$lineBuffer = [System.Text.StringBuilder]::new()
$bytesRead = 0
$firstByte = $null
$lastByte = $null
$bannerSeen = $false
$startupHelpSeen = $false
$commandsSent = $false
$statusSeen = $false
$gpioSeen = $false
$healthSeen = $false
$monitorSeen = $false
$monitorStopped = $false
$reconnectCount = 0
$startUtc = [DateTime]::UtcNow
$deadline = $startUtc.AddSeconds($DurationSeconds)

try {
  $portInfo = Find-EspressifNativePort
  if (-not $portInfo) { throw 'No present Espressif VID 303A:1001 Native USB COM port found.' }
  try { $serial = New-NativeSerial $portInfo.Port }
  catch { throw "Native USB port $($portInfo.Port) was enumerated but could not be opened: $($_.Exception.Message)" }
  $events.Add("$([DateTime]::UtcNow.ToString('o')),OPEN,$($portInfo.Port) $($portInfo.InstanceId) problem=$($portInfo.ProblemCode) DTR=off RTS=off")
  # Safe here: firmware is still in ROM Download Mode and has not been reset.
  $serial.DiscardInBuffer()
  Write-Output "CAPTURE_READY port=$($portInfo.Port) baud=115200 vid=303A pid=1001 duration_s=$DurationSeconds raw=$rawPath"

  $buffer = New-Object byte[] 2048
  while ([DateTime]::UtcNow -lt $deadline) {
    if ($null -eq $serial -or -not $serial.IsOpen) {
      $reconnectDeadline = [DateTime]::UtcNow.AddSeconds($ReconnectTimeoutSeconds)
      $reconnected = $false
      while ([DateTime]::UtcNow -lt $reconnectDeadline -and [DateTime]::UtcNow -lt $deadline) {
        $next = Find-EspressifNativePort
        if ($next) {
          try {
            $serial = New-NativeSerial $next.Port
            $portInfo = $next
            $reconnectCount++
            $events.Add("$([DateTime]::UtcNow.ToString('o')),REOPEN,$($next.Port) $($next.InstanceId)")
            Write-Output "USB_REOPENED port=$($next.Port) reconnect_count=$reconnectCount"
            $reconnected = $true
            break
          } catch {
            $sessionErrors.Add("REOPEN $($next.Port): $($_.Exception.Message)")
          }
        }
        Start-Sleep -Milliseconds 200
      }
      if (-not $reconnected) {
        $sessionErrors.Add("RECONNECT_TIMEOUT seconds=$ReconnectTimeoutSeconds")
        break
      }
      continue
    }

    try {
      $count = $serial.Read($buffer,0,$buffer.Length)
      if ($count -gt 0) {
        $now = [DateTime]::UtcNow
        if ($null -eq $firstByte) { $firstByte = $now }
        $lastByte = $now
        $raw.Write($buffer,0,$count)
        $raw.Flush() # preserve received bytes before any serial close attempt
        $bytesRead += $count
        $text = [System.Text.Encoding]::ASCII.GetString($buffer,0,$count)
        [void]$lineBuffer.Append($text)
        while ($lineBuffer.ToString().Contains("`n")) {
          $all = $lineBuffer.ToString()
          $newline = $all.IndexOf("`n")
          $line = $all.Substring(0,$newline).Trim("`r")
          $lineBuffer.Clear() | Out-Null
          if ($newline + 1 -lt $all.Length) { [void]$lineBuffer.Append($all.Substring($newline+1)) }
          if ($line -match 'BRAILLEBUDDY IntegrationDiagnostics R9\.3-USB') { $bannerSeen=$true }
          if ($line -match 'No OLED/SD/Wi-Fi/microphone initialization in this firmware\.') { $startupHelpSeen=$true }
          if ($line -match '^STATUS state=BOARD_ONLY') { $statusSeen=$true }
          if ($line -match '^GPIO_REV=9\.2') { $gpioSeen=$true }
          if ($line -match '^HEALTH\s') { $healthSeen=$true }
          if ($line -match '^MONITOR ACTIVE') { $monitorSeen=$true }
          $events.Add("$($now.ToString('o')),RX_LINE,$($line -replace ',',';')")
        }
        if ($bannerSeen -and $startupHelpSeen -and -not $commandsSent) {
          foreach ($command in @('help','status','pins','health','monitor start')) {
            try {
              $serial.Write("$command`r`n")
              $events.Add("$([DateTime]::UtcNow.ToString('o')),TX,$command")
            } catch {
              $sessionErrors.Add("TX ${command}: $($_.Exception.Message)")
              break
            }
          }
          $commandsSent = $true
        }
      }
    } catch [System.TimeoutException] {
      continue
    } catch {
      $message = $_.Exception.Message
      $events.Add("$([DateTime]::UtcNow.ToString('o')),SERIAL_IO_ERROR,$($message -replace ',',';')")
      $sessionErrors.Add("SERIAL_IO: $message")
      try { if ($serial -and $serial.IsOpen) { $serial.Close() } } catch { $closeErrors.Add($_.Exception.Message) }
      try { if ($serial) { $serial.Dispose() } } catch { $closeErrors.Add($_.Exception.Message) }
      $serial = $null
      continue
    }
  }

  if ($commandsSent -and $monitorSeen -and $serial -and $serial.IsOpen) {
    try { $serial.Write("monitor stop`r`n"); $events.Add("$([DateTime]::UtcNow.ToString('o')),TX,monitor stop"); $monitorStopped=$true }
    catch { $sessionErrors.Add("TX monitor stop: $($_.Exception.Message)") }
  }
} finally {
  # Flush and close the evidence file before attempting to close the serial port.
  try { $raw.Flush() } catch {}
  try { $raw.Dispose() } catch {}
  try { if ($serial -and $serial.IsOpen) { $serial.Close() } } catch { $closeErrors.Add($_.Exception.Message) }
  try { if ($serial) { $serial.Dispose() } } catch { $closeErrors.Add($_.Exception.Message) }
}

$bytes = [System.IO.File]::ReadAllBytes($rawPath)
$ascii = [System.Text.StringBuilder]::new()
$hex = [System.Text.StringBuilder]::new()
for ($i=0;$i -lt $bytes.Length;$i++) {
  $value = [int]$bytes[$i]
  if ($value -eq 10) { [void]$ascii.Append("`n") }
  elseif ($value -eq 13) { [void]$ascii.Append("`r") }
  elseif ($value -ge 32 -and $value -le 126) { [void]$ascii.Append([char]$value) }
  else { [void]$ascii.Append(('\x{0:X2}' -f $value)) }
  if (($i % 16) -eq 0) { [void]$hex.Append(('{0:X8}: ' -f $i)) }
  [void]$hex.Append(('{0:X2} ' -f $value))
  if (($i % 16) -eq 15) { [void]$hex.Append("`n") }
}
if (($bytes.Length % 16) -ne 0) { [void]$hex.Append("`n") }
[System.IO.File]::WriteAllText($asciiPath,$ascii.ToString(),[System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($hexPath,$hex.ToString(),[System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllLines($eventsPath,$events,[System.Text.UTF8Encoding]::new($false))
$metadata = [ordered]@{
  vid='303A'; pid='1001'; initial_port=if($portInfo){$portInfo.Port}else{$null}
  baud=115200; dtr=$false; rts=$false; raw_bytes=$bytes.Length
  banner_r93_usb=$bannerSeen; board_only_status=$statusSeen; gpio_rev_9_2=$gpioSeen
  help_status_commands_sent=$commandsSent; health_seen=$healthSeen; monitor_started=$monitorSeen
  monitor_stop_sent=$monitorStopped; reconnect_count=$reconnectCount
  close_errors=@($closeErrors.ToArray()); session_errors=@($sessionErrors.ToArray())
  start_utc=$startUtc.ToString('o'); end_utc=[DateTime]::UtcNow.ToString('o')
  first_byte_utc=if($firstByte){$firstByte.ToString('o')}else{$null}
  last_byte_utc=if($lastByte){$lastByte.ToString('o')}else{$null}
  raw_path=$rawPath; sha256=(Get-FileHash -Algorithm SHA256 -LiteralPath $rawPath).Hash
}
$metadata | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $metaPath -Encoding utf8
Write-Output "CAPTURE_COMPLETE bytes=$($bytes.Length) banner=$bannerSeen board_only=$statusSeen gpio_rev_9_2=$gpioSeen health=$healthSeen reconnects=$reconnectCount close_errors=$($closeErrors.Count) raw=$rawPath"
