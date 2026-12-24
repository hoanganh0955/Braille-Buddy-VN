# Sends Wi-Fi settings to Braille Buddy over the USB cable. Run it yourself in a
# PowerShell window. The password is typed hidden and never logged or stored here.
param([string]$Port = 'COM10', [int]$WaitSeconds = 300)
$ErrorActionPreference = 'Stop'
$ssid = Read-Host 'Ten mang Wi-Fi 2.4 GHz (SSID)'
$secure = Read-Host 'Mat khau Wi-Fi (khong hien thi)' -AsSecureString
if ([Text.Encoding]::UTF8.GetByteCount($ssid) -lt 1 -or [Text.Encoding]::UTF8.GetByteCount($ssid) -gt 32) { throw 'SSID phai dai 1-32 byte.' }
if ($secure.Length -ne 0 -and ($secure.Length -lt 8 -or $secure.Length -gt 63)) { throw 'Mat khau phai dai 8-63 ky tu, hoac de trong voi mang mo.' }
$serial = New-Object IO.Ports.SerialPort $Port, 115200
$serial.DtrEnable = $false; $serial.RtsEnable = $false
$serial.Encoding = New-Object Text.UTF8Encoding $false
$bytes = $null
try {
  $serial.Open()
  Write-Host 'Da mo cong. Tren may: dang nhap bang PIN, ve trang chu, roi giu Submit 2 giay de vao Cai dat.'
  $text = ''; $clock = [Diagnostics.Stopwatch]::StartNew()
  while ($text -notmatch 'SETTINGS READY 60S') {
    if ($clock.Elapsed.TotalSeconds -gt $WaitSeconds) { throw 'Het thoi gian cho man hinh Cai dat.' }
    Start-Sleep -Milliseconds 50; $text += $serial.ReadExisting()
  }
  $pointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
  try {
    $json = @{ kind = 'wifi'; ssid = $ssid; password = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer) } | ConvertTo-Json -Compress
    $bytes = [Text.Encoding]::UTF8.GetBytes($json + "`n")
  } finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer); $json = $null }
  for ($at = 0; $at -lt $bytes.Length; $at += 64) {
    $serial.BaseStream.Write($bytes, $at, [Math]::Min(64, $bytes.Length - $at)); Start-Sleep -Milliseconds 30
  }
  $text = ''; $clock.Restart()
  while ($text -notmatch '(?m)^(OK|ERR INVALID)\r?$' -and $clock.Elapsed.TotalSeconds -lt 10) { Start-Sleep -Milliseconds 50; $text += $serial.ReadExisting() }
  if ($text -match '(?m)^OK\r?$') { Write-Host 'DA LUU. May se tu ket noi; man hinh hien Wi-Fi: ON khi thanh cong.' }
  elseif ($text -match 'ERR INVALID') { throw 'May tu choi thong tin Wi-Fi.' }
  else { throw 'May khong tra loi.' }
} finally {
  if ($bytes) { [Array]::Clear($bytes, 0, $bytes.Length) }
  $secure.Dispose(); $serial.Dispose()
}
