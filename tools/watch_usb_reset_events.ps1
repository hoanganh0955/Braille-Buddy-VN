param(
  [string]$Port = 'COM10',
  [int]$DurationSeconds = 60,
  [int]$PollMilliseconds = 100,
  [string]$OutputDirectory = (Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\usb-reset-watch')
)
$ErrorActionPreference = 'Stop'
if ($DurationSeconds -lt 5 -or $DurationSeconds -gt 600) { throw 'DurationSeconds must be 5..600' }
if ($PollMilliseconds -lt 25 -or $PollMilliseconds -gt 1000) { throw 'PollMilliseconds must be 25..1000' }
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$stamp = [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ')
$path = Join-Path $OutputDirectory ("${stamp}_${Port}_events.csv")
$rows = [System.Collections.Generic.List[object]]::new()
$lastSignature = $null
$lastLogSample = [DateTime]::MinValue
$lastPnpSample = [DateTime]::MinValue
$pnpStatus = 'NOT_SAMPLED'
$pnpId = ''
$pnpName = ''
$deadline = [DateTime]::UtcNow.AddSeconds($DurationSeconds)
Write-Output "USB_WATCH_READY port=$Port duration_s=$DurationSeconds poll_ms=$PollMilliseconds log=$path"
while ([DateTime]::UtcNow -lt $deadline) {
  $now = [DateTime]::UtcNow
  $ports = [System.IO.Ports.SerialPort]::GetPortNames()
  $present = $ports -contains $Port
  if (($now - $lastPnpSample).TotalMilliseconds -ge 500) {
    try {
      $devices = @(Get-PnpDevice -Class Ports -PresentOnly -ErrorAction Stop)
      $native = @($devices | Where-Object { $_.InstanceId -match 'VID_303A&PID_1001' -or $_.FriendlyName -match 'USB.*Serial/JTAG|USB Serial Device \(COM10\)' } | Select-Object -First 1)
      $target = @($devices | Where-Object { $_.FriendlyName -match "\($([regex]::Escape($Port))\)$" } | Select-Object -First 1)
      $pnpStatus = if ($target.Count) { [string]$target[0].Status } else { 'ABSENT' }
      $pnpId = if ($target.Count) { [string]$target[0].InstanceId } else { '' }
      $pnpName = if ($native.Count) { [string]$native[0].FriendlyName } elseif ($target.Count) { [string]$target[0].FriendlyName } else { '' }
    } catch { $pnpStatus = 'QUERY_ERROR'; $pnpId = $_.Exception.Message; $pnpName = '' }
    $lastPnpSample = $now
  }
  $signature = "$present|$pnpStatus|$pnpId|$pnpName|$($ports -join ';')"
  if ($signature -ne $lastSignature -or $rows.Count -eq 0 -or ($now-$lastLogSample).TotalSeconds -ge 1) {
    $event = if ($null -eq $lastSignature) { 'INITIAL' } elseif ($signature -ne $lastSignature) { 'CHANGE' } else { 'SAMPLE' }
    $rows.Add([pscustomobject]@{
      utc = $now.ToString('o')
      event = $event
      target_port = $Port
      target_present = $present
      target_pnp_status = $pnpStatus
      target_instance_id = $pnpId
      native_usb_description = $pnpName
      all_serial_ports = ($ports -join ';')
    })
    $lastSignature = $signature
    $lastLogSample = $now
  }
  Start-Sleep -Milliseconds $PollMilliseconds
}
$rows | Export-Csv -LiteralPath $path -NoTypeInformation -Encoding utf8
Write-Output "USB_WATCH_DONE samples=$($rows.Count) sha256=$((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash) log=$path"
