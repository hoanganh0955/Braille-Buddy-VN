param(
    [string]$Port = 'COM9',
    [int]$DurationSeconds = 30,
    [string]$OutputDirectory = (Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\uart-captures'),
    [int]$ProbeIntervalSeconds = 0,
    [int]$PreResetBaselineSeconds = 0,
    [switch]$MonitorUsb
)

$ErrorActionPreference = 'Stop'
if ($DurationSeconds -lt 1 -or $DurationSeconds -gt 3600) { throw 'DurationSeconds must be 1..3600' }
if ($ProbeIntervalSeconds -lt 0 -or $ProbeIntervalSeconds -ge $DurationSeconds) { throw 'ProbeIntervalSeconds must be 0 or less than DurationSeconds' }
if ($PreResetBaselineSeconds -lt 0 -or $PreResetBaselineSeconds -gt 60) { throw 'PreResetBaselineSeconds must be 0..60' }
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
$prefix = Join-Path $OutputDirectory ("${stamp}_${Port}_115200")
$rawPath = "${prefix}.bin"
$asciiPath = "${prefix}.ascii.txt"
$hexPath = "${prefix}.hex.txt"
$eventsPath = "${prefix}.events.csv"
$metaPath = "${prefix}.json"
$usbPath = "${prefix}.usb.csv"

$serial = [System.IO.Ports.SerialPort]::new($Port, 115200, [System.IO.Ports.Parity]::None, 8, [System.IO.Ports.StopBits]::One)
$serial.Handshake = [System.IO.Ports.Handshake]::None
$serial.DtrEnable = $false
$serial.RtsEnable = $false
$serial.ReadTimeout = 100
$serial.WriteTimeout = 100
$buffer = New-Object byte[] 4096
$started = [DateTime]::UtcNow
$firstByteUtc = $null
$lastByteUtc = $null
$total = 0
$events = [System.Collections.Generic.List[string]]::new()
$events.Add('utc,offset,length')
$usbEvents = [System.Collections.Generic.List[string]]::new()
$usbEvents.Add('utc,ports')
$probeEvents = [System.Collections.Generic.List[string]]::new()
$probeEvents.Add('utc,probe,port')
$closeError = $null
$raw = [System.IO.File]::Open($rawPath, [System.IO.FileMode]::CreateNew, [System.IO.FileAccess]::Write)
try {
    $serial.Open()
    # Drop bytes buffered before this capture so a manual reset after READY has a clear boundary.
    $serial.DiscardInBuffer()
    $preResetUptime = $null
    $baselineText = [System.Text.StringBuilder]::new()
    $baselineSawRom = $false
    $baselinePreviousUptime = $null
    $baselineRollback = $false
    $baselineSequenceValid = $true
    $baselineHeartbeatCount = 0
    if ($PreResetBaselineSeconds -gt 0) {
        $baselineDeadline = [DateTime]::UtcNow.AddSeconds($PreResetBaselineSeconds)
        while ([DateTime]::UtcNow -lt $baselineDeadline) {
            try {
                $baselineCount = $serial.Read($buffer, 0, $buffer.Length)
                if ($baselineCount -gt 0) {
                    $now = [DateTime]::UtcNow
                    if ($null -eq $firstByteUtc) { $firstByteUtc = $now }
                    $lastByteUtc = $now
                    $events.Add("$($now.ToString('o')),$total,$baselineCount")
                    $raw.Write($buffer, 0, $baselineCount)
                    [void]$baselineText.Append([System.Text.Encoding]::ASCII.GetString($buffer, 0, $baselineCount))
                    $total += $baselineCount
                }
            } catch [System.TimeoutException] { continue }
        }
        $baselineContent = $baselineText.ToString()
        $baselineSawRom = $baselineContent -match '(?m)^(ESP-ROM:|rst:|boot:)'
        foreach ($line in ($baselineContent -split "`r?`n")) {
            if ($line -match '\[ALIVE\]\s+Count=\d+\s+\|\s+Uptime=(\d+)\s+s') {
                $currentUptime = [int]$Matches[1]
                if ($null -ne $baselinePreviousUptime -and $currentUptime -le $baselinePreviousUptime) { $baselineRollback = $true }
                if ($null -ne $baselinePreviousUptime -and $currentUptime -ne ($baselinePreviousUptime + 1)) { $baselineSequenceValid = $false }
                $baselinePreviousUptime = $currentUptime
                $preResetUptime = $currentUptime
                $baselineHeartbeatCount++
            }
        }
    }
    $captureStarted = [DateTime]::UtcNow
    $baselineLabel = if ($null -eq $preResetUptime) { 'unknown' } else { [string]$preResetUptime }
    $minimumBaselineHeartbeats = [Math]::Max(3, $PreResetBaselineSeconds - 2)
    $preResetBaselineValid = $PreResetBaselineSeconds -gt 0 -and $baselineHeartbeatCount -ge $minimumBaselineHeartbeats -and $null -ne $preResetUptime -and -not $baselineSawRom -and -not $baselineRollback -and $baselineSequenceValid
    $resetWindowStartOffset = $total
    $readyLabel = if ($PreResetBaselineSeconds -eq 0) { 'CAPTURE_READY' } elseif ($preResetBaselineValid) { 'CAPTURE_READY' } else { 'CAPTURE_OBSERVE_ONLY' }
    Write-Output "$readyLabel port=$Port baud=115200 baseline_valid=$preResetBaselineValid baseline_heartbeats=$baselineHeartbeatCount sequence_valid=$baselineSequenceValid saw_rom=$baselineSawRom uptime_rollback=$baselineRollback pre_reset_uptime_s=$baselineLabel duration_s=$DurationSeconds raw=$rawPath"
    $deadline = $captureStarted.AddSeconds($DurationSeconds)
    $nextProbe = if ($ProbeIntervalSeconds -gt 0) { [DateTime]::UtcNow.AddSeconds($ProbeIntervalSeconds) } else { $deadline }
    $nextUsbSample = [DateTime]::UtcNow
    while ([DateTime]::UtcNow -lt $deadline) {
        $now = [DateTime]::UtcNow
        if ($MonitorUsb -and $now -ge $nextUsbSample) {
            $ports = [System.IO.Ports.SerialPort]::GetPortNames() -join ';'
            $usbEvents.Add("$($now.ToString('o')),$ports")
            $nextUsbSample = $now.AddSeconds(5)
        }
        if ($ProbeIntervalSeconds -gt 0 -and $now -ge $nextProbe) {
            # Stability Test documents P as a read-only PONG responsiveness probe.
            $serial.Write('P')
            $probeEvents.Add("$($now.ToString('o')),P,$Port")
            $nextProbe = $now.AddSeconds($ProbeIntervalSeconds)
        }
        try {
            $count = $serial.Read($buffer, 0, $buffer.Length)
            if ($count -gt 0) {
                $now = [DateTime]::UtcNow
                if ($null -eq $firstByteUtc) { $firstByteUtc = $now }
                $lastByteUtc = $now
                $events.Add("$($now.ToString('o')),$total,$count")
                $raw.Write($buffer, 0, $count)
                $total += $count
            }
        } catch [System.TimeoutException] {
            continue
        }
    }
} finally {
    # A USB-UART driver may report a device error while closing after a board reset.
    # Preserve the received bytes and continue generating evidence files regardless.
    try { if ($serial.IsOpen) { $serial.Close() } } catch { $closeError = $_.Exception.Message }
    try { $serial.Dispose() } catch { if (-not $closeError) { $closeError = $_.Exception.Message } }
    try { $raw.Flush() } catch { if (-not $closeError) { $closeError = $_.Exception.Message } }
    try { $raw.Dispose() } catch { if (-not $closeError) { $closeError = $_.Exception.Message } }
}

$bytes = [System.IO.File]::ReadAllBytes($rawPath)
$postText = if ($resetWindowStartOffset -lt $bytes.Length) { [System.Text.Encoding]::ASCII.GetString($bytes, $resetWindowStartOffset, $bytes.Length - $resetWindowStartOffset) } else { '' }
$postRomBootCount = [regex]::Matches($postText, '(?m)^ESP-ROM:').Count
$postRomResetMatch = [regex]::Match($postText, '(?m)^rst:([^\r\n]+)')
$postResetReasonMatch = [regex]::Match($postText, 'Reset reason:\s*([^\r\n]+)')
$postHeartbeatMatches = [regex]::Matches($postText, '\[ALIVE\]\s+Count=(\d+)\s+\|\s+Uptime=(\d+)\s+s')
$r93HealthRecords = [System.Collections.Generic.List[object]]::new()
foreach ($line in ($postText -split "`r?`n")) {
    if ($line -match '^HEALTH\s+') {
        $fields = @{}
        foreach ($fieldMatch in [regex]::Matches($line, '([a-z_]+)=([^\s]+)')) {
            $fields[$fieldMatch.Groups[1].Value] = $fieldMatch.Groups[2].Value
        }
        $r93HealthRecords.Add($fields)
    }
}
$r93BrownoutSeen = $postText -match '(?i)BROWNOUT'
$r93WatchdogSeen = $postText -match '(?i)(?:INT_WDT|TASK_WDT|WDT|WATCHDOG)'
$r93PanicSeen = $postText -match '(?i)(?:PANIC|GURU MEDITATION)'
$postResetUptime = $null
$uptimeRollbackIndex = -1
$previousUptime = $preResetUptime
for ($i = 0; $i -lt $postHeartbeatMatches.Count; $i++) {
    $observedUptime = [int]$postHeartbeatMatches[$i].Groups[2].Value
    if ($null -ne $previousUptime -and $observedUptime -le $previousUptime -and $uptimeRollbackIndex -lt 0) { $uptimeRollbackIndex = $i }
    if ($postRomBootCount -gt 0 -and $null -eq $postResetUptime) { $postResetUptime = $observedUptime }
    if ($uptimeRollbackIndex -eq $i) { $postResetUptime = $observedUptime }
    $previousUptime = $observedUptime
}
$postResetObserved = $postRomBootCount -gt 0 -or $uptimeRollbackIndex -ge 0
$ascii = [System.Text.StringBuilder]::new()
$hex = [System.Text.StringBuilder]::new()
for ($i = 0; $i -lt $bytes.Length; $i++) {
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
[System.IO.File]::WriteAllText($asciiPath, $ascii.ToString(), [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllText($hexPath, $hex.ToString(), [System.Text.UTF8Encoding]::new($false))
[System.IO.File]::WriteAllLines($eventsPath, $events, [System.Text.UTF8Encoding]::new($false))
if ($MonitorUsb) { [System.IO.File]::WriteAllLines($usbPath, $usbEvents, [System.Text.UTF8Encoding]::new($false)) }
$probePath = $null
if ($ProbeIntervalSeconds -gt 0) {
    $probePath = "${prefix}.probes.csv"
    [System.IO.File]::WriteAllLines($probePath, $probeEvents, [System.Text.UTF8Encoding]::new($false))
}
$metadata = [ordered]@{
    port = $Port
    baud = 115200
    data_bits = 8
    parity = 'None'
    stop_bits = 1
    handshake = 'None'
    dtr = $false
    rts = $false
    pre_capture_rx_buffer_discarded = $true
    pre_reset_baseline_seconds = $PreResetBaselineSeconds
    pre_reset_uptime_seconds = $preResetUptime
    pre_reset_baseline_valid = $preResetBaselineValid
    baseline_saw_rom_boot = $baselineSawRom
    baseline_uptime_rollback = $baselineRollback
    baseline_heartbeats = $baselineHeartbeatCount
    baseline_heartbeat_sequence_valid = $baselineSequenceValid
    reset_window_start_offset = $resetWindowStartOffset
    post_reset_observed = $postResetObserved
    post_rom_boot_count = $postRomBootCount
    post_rom_reset_line = if ($postRomResetMatch.Success) { $postRomResetMatch.Groups[1].Value } else { $null }
    post_application_reset_reason = if ($postResetReasonMatch.Success) { $postResetReasonMatch.Groups[1].Value } else { $null }
    integration_r93_health_samples = $r93HealthRecords.Count
    integration_r93_health_records = @($r93HealthRecords.ToArray())
    integration_r93_brownout_seen = [bool]$r93BrownoutSeen
    integration_r93_watchdog_seen = [bool]$r93WatchdogSeen
    integration_r93_panic_seen = [bool]$r93PanicSeen
    post_heartbeat_count = $postHeartbeatMatches.Count
    post_reset_uptime_seconds = $postResetUptime
    post_uptime_rollback_index = if ($uptimeRollbackIndex -ge 0) { $uptimeRollbackIndex } else { $null }
    port_open_utc = $started.ToString('o')
    start_utc = $captureStarted.ToString('o')
    end_utc = [DateTime]::UtcNow.ToString('o')
    first_byte_utc = if ($null -eq $firstByteUtc) { $null } else { $firstByteUtc.ToString('o') }
    last_byte_utc = if ($null -eq $lastByteUtc) { $null } else { $lastByteUtc.ToString('o') }
    byte_count = $bytes.Length
    serial_close_error = $closeError
    sha256 = (Get-FileHash -LiteralPath $rawPath -Algorithm SHA256).Hash
    raw_path = $rawPath
    duration_seconds_requested = $DurationSeconds
    probe_interval_seconds = $ProbeIntervalSeconds
    usb_enumeration_monitored = [bool]$MonitorUsb
    usb_events_path = if ($MonitorUsb) { $usbPath } else { $null }
    probe_events_path = $probePath
}
[System.IO.File]::WriteAllText($metaPath, ($metadata | ConvertTo-Json -Depth 3), [System.Text.UTF8Encoding]::new($false))
Write-Output "CAPTURE_DONE bytes=$($bytes.Length) sha256=$($metadata.sha256) ascii=$asciiPath hex=$hexPath metadata=$metaPath"
