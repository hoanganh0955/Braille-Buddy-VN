# Sends the LAN trial server profile (tools/lan_backend.py init) to Braille Buddy
# over the USB cable while the device shows SETTINGS. Prints no secret.
param([string]$Port = 'COM10', [int]$WaitSeconds = 300)
$ErrorActionPreference = 'Stop'
$profilePath = Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\lan-backend\device_profile.json'
if (-not (Test-Path -LiteralPath $profilePath)) { throw 'Chua co ho so may chu: chay lan_backend.py init truoc.' }
$bytes = [Text.Encoding]::UTF8.GetBytes([IO.File]::ReadAllText($profilePath).Trim() + "`n")
if ($bytes.Length -gt 4096) { throw 'Ho so may chu qua dai.' }
$serial = New-Object IO.Ports.SerialPort $Port, 115200
$serial.DtrEnable = $false; $serial.RtsEnable = $false
try {
  $serial.Open()
  Write-Host 'WAITING_FOR_SETTINGS'
  $text = ''; $clock = [Diagnostics.Stopwatch]::StartNew()
  while ($text -notmatch 'SETTINGS READY 60S') {
    if ($clock.Elapsed.TotalSeconds -gt $WaitSeconds) { throw 'Het thoi gian cho man hinh Cai dat.' }
    Start-Sleep -Milliseconds 50; $text += $serial.ReadExisting()
  }
  # The device is busy drawing and opening the prompt right after READY, and its
  # USB receive buffer holds only 256 bytes: wait, send slowly, retry if damaged.
  $saved = $false
  for ($try = 1; $try -le 4 -and -not $saved; $try++) {
    Start-Sleep -Milliseconds 2500
    [void]$serial.ReadExisting()
    for ($at = 0; $at -lt $bytes.Length; $at += 32) {
      $serial.BaseStream.Write($bytes, $at, [Math]::Min(32, $bytes.Length - $at)); Start-Sleep -Milliseconds 40
    }
    $text = ''; $clock.Restart()
    while ($text -notmatch '(?m)^(OK|ERR INVALID)\r?$' -and $clock.Elapsed.TotalSeconds -lt 6) { Start-Sleep -Milliseconds 50; $text += $serial.ReadExisting() }
    $saved = $text -match '(?m)^OK\r?$'
    Write-Host "TRY $try saved=$saved rejected=$($text -match 'ERR INVALID')"
  }
  if (-not $saved) { throw 'May khong nhan ho so may chu.' }
  Write-Host 'BACKEND_SAVED. Khoi dong lai may de ap dung.'
} finally { [Array]::Clear($bytes, 0, $bytes.Length); $serial.Dispose() }
