# Stores the Zalo Bot token for the LAN trial server. Type or paste it here only:
# the input is hidden and the file can be read only by this Windows account (DPAPI).
param([string]$Folder = (Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\lan-backend'))
$ErrorActionPreference = 'Stop'
$token = Read-Host 'Dan Bot Token (khong hien thi)' -AsSecureString
if ($token.Length -lt 10) { throw 'Token qua ngan, chua luu.' }
[void](New-Item -ItemType Directory -Force $Folder)
ConvertFrom-SecureString $token | Out-File (Join-Path $Folder 'zalo_token.dpapi') -Encoding ascii
Write-Host 'DA LUU. Khong gui token nay cho ai.'
