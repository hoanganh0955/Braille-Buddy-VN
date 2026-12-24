param(
    [string]$Port = 'COM9',
    [string]$ExpectedMac = '9c:13:9e:aa:ee:14',
    [string]$BackupDirectory = (Join-Path $env:LOCALAPPDATA 'BrailleBuddyVN\flash-backups\2026-12-16-resumable'),
    [string]$SeedFirst256K = '',
    [int]$TimeoutSeconds = 45
)

$ErrorActionPreference = 'Stop'
$scriptPath = Join-Path $PSScriptRoot 'backup_flash_readonly.py'
$argsList = @($scriptPath, '--port', $Port, '--expected-mac', $ExpectedMac, '--output-dir', $BackupDirectory, '--timeout', $TimeoutSeconds)
if ($SeedFirst256K) { $argsList += @('--seed-first-256k', $SeedFirst256K) }
& python @argsList
exit $LASTEXITCODE
