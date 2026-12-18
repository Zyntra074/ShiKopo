#Requires -Version 5.1
<#
.SYNOPSIS
Mantem um cache de audio por usuario e abastece pastas locais sem baixar novamente.
.EXAMPLE
.\Sync-Music.ps1 -SourceFile 'D:\Musica\panzerknacker.mp3'
.EXAMPLE
.\Sync-Music.ps1 -Workspace 'D:\Aplicativo\workspace'
#>
[CmdletBinding()]
param(
    [string]$SourceFile,
    [string[]]$Workspace,
    [switch]$ReplaceExisting
)
$ErrorActionPreference = 'Stop'
$root = Join-Path $env:LOCALAPPDATA 'ShiKopo\Audio'
$name = 'panzerknacker.mp3'
$cache = Join-Path $root $name
if (-not $Workspace) {
    $Workspace = @('Xeno','Real') | ForEach-Object {
        Join-Path $env:LOCALAPPDATA "$_\workspace"
    } | Where-Object { Test-Path -LiteralPath $_ -PathType Container }
}

function Get-TrackHash([string]$Path) {
    if (Test-Path -LiteralPath $Path -PathType Leaf) {
        if ((Get-Item -LiteralPath $Path).Length -eq 0) { return }
        return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    }
}

function Install-Track([string]$Source,[string]$Target,[string]$Hash) {
    if ((Get-TrackHash $Target) -eq $Hash) {
        Write-Output "OK $Target"
        return
    }
    $folder = Split-Path -Parent $Target
    [void][IO.Directory]::CreateDirectory($folder)
    $temp = Join-Path $folder ([IO.Path]::GetRandomFileName())
    try {
        [IO.File]::Copy($Source,$temp,$false)
        if ((Get-TrackHash $temp) -ne $Hash) { throw "Falha de integridade em $temp" }
        if ([IO.File]::Exists($Target)) {
            if (-not $ReplaceExisting) { throw "Arquivo diferente em $Target. Use -ReplaceExisting para preservar um backup e substituir." }
            $backup = "$Target.$([guid]::NewGuid().ToString('N')).bak"
            [IO.File]::Replace($temp,$Target,$backup)
            Write-Output "Backup $backup"
        } else {
            [IO.File]::Move($temp,$Target)
        }
        Write-Output "Instalado $Target"
    } finally {
        if ([IO.File]::Exists($temp)) { Remove-Item -LiteralPath $temp }
    }
}

if (-not $SourceFile -and -not (Get-TrackHash $cache)) {
    foreach ($path in $Workspace) {
        $candidate = Join-Path $path "ShiKopo\$name"
        if (Get-TrackHash $candidate) {
            $SourceFile = $candidate
            break
        }
    }
}
if ($SourceFile) {
    $source = (Get-Item -LiteralPath $SourceFile).FullName
    $hash = Get-TrackHash $source
    if (-not $hash -or [IO.Path]::GetExtension($source) -ne '.mp3') { throw 'Selecione um MP3 local valido.' }
    Install-Track $source $cache $hash
}
$hash = Get-TrackHash $cache
if (-not $hash) { throw 'Cache vazio. Informe -SourceFile com o caminho do MP3.' }
if (-not $Workspace) { Write-Warning 'Cache pronto. Informe -Workspace quando a pasta de destino existir.' }
foreach ($path in $Workspace) {
    if (-not (Test-Path -LiteralPath $path -PathType Container)) { throw "Pasta ausente: $path" }
    $folder = Join-Path (Get-Item -LiteralPath $path).FullName 'ShiKopo'
    Install-Track $cache (Join-Path $folder $name) $hash
}
