#Requires -Version 5.1
$ErrorActionPreference = 'Stop'
$sync = Join-Path $PSScriptRoot '..\tools\Sync-Music.ps1'
$previous = $env:LOCALAPPDATA
$testRoot = Join-Path $PSScriptRoot "..\.test-results\music-$([guid]::NewGuid().ToString('N'))"
try {
    $env:LOCALAPPDATA = [IO.Directory]::CreateDirectory($testRoot).FullName
    $first = Join-Path $env:LOCALAPPDATA 'Xeno\workspace\ShiKopo'
    $second = Join-Path $env:LOCALAPPDATA 'Real\workspace'
    [void][IO.Directory]::CreateDirectory($first)
    [void][IO.Directory]::CreateDirectory($second)
    $source = Join-Path $first 'panzerknacker.mp3'
    $cache = Join-Path $env:LOCALAPPDATA 'ShiKopo\Audio\panzerknacker.mp3'
    $target = Join-Path $second 'ShiKopo\panzerknacker.mp3'
    [IO.File]::WriteAllBytes($source,[byte[]](1,2,0,255))
    $hash = (Get-FileHash -LiteralPath $source).Hash
    & $sync | Out-Null
    foreach ($file in @($cache,$target)) {
        if ((Get-FileHash -LiteralPath $file).Hash -ne $hash) { throw 'Copia incorreta' }
    }
    if ((& $sync) -match 'Instalado') { throw 'Cache reutilizado incorretamente' }
    [IO.File]::WriteAllText($target,'original')
    $refused = $false
    try { & $sync | Out-Null } catch { $refused = $_.Exception.Message -like 'Arquivo diferente*' }
    if (-not $refused -or [IO.File]::ReadAllText($target) -ne 'original') { throw 'Conflito ignorado' }
    & $sync -ReplaceExisting | Out-Null
    $backup = Get-ChildItem -LiteralPath (Split-Path $target) -Filter '*.bak'
    if ([IO.File]::ReadAllText($backup.FullName) -ne 'original') { throw 'Backup incorreto' }
    $other = [IO.Directory]::CreateDirectory((Join-Path $env:LOCALAPPDATA 'Other')).FullName
    & $sync -Workspace $other | Out-Null
    if ((Get-FileHash -LiteralPath (Join-Path $other 'ShiKopo\panzerknacker.mp3')).Hash -ne $hash) { throw 'Pasta adicional incorreta' }
    Write-Output '[PASS] Cache local, reuso, conflito, backup e outra pasta'
} finally {
    $env:LOCALAPPDATA = $previous
}
