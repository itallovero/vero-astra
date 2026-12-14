[CmdletBinding()]
param(
    [string] $UE = $env:UE59_ROOT,
    [ValidateSet('Development','Shipping')] [string] $Configuration = 'Development',
    [switch] $ReuseContent,
    [switch] $Probe,
    [ValidateSet('play','editor','capture','package','probe')] [string] $Mode = 'package'
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitOperatingSystem) { throw 'Windows x64 required.' }
if (!$UE) { $UE = 'D:\epicgames\UE_5.9' }
if ($Probe) { $Mode = 'probe' }
$actions = @{probe='diagnostico'; play='play'; editor='editor'; capture='medir'; package='pacote'}
$entry = Join-Path $PSScriptRoot '..\..\INICIAR-VERO.cmd'
$previous = $env:UE59_ROOT
try {
    $env:UE59_ROOT = $UE
    $argsCmd = @($actions[$Mode], 'batch', $Configuration)
    if ($ReuseContent) { $argsCmd += 'reuse' }
    & $entry @argsCmd
    if ($LASTEXITCODE -ne 0) { throw "VERO CITY failed with exit code $LASTEXITCODE" }
} finally {
    $env:UE59_ROOT = $previous
}
