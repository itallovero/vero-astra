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
$Python = Join-Path $UE 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
if (!(Test-Path -LiteralPath $Python -PathType Leaf)) { throw "Missing $Python" }
$Options = @('-X','utf8','-u',(Join-Path $PSScriptRoot 'win64.py'),'--ue',$UE,'--configuration',$Configuration,'--mode',$Mode)
if ($ReuseContent) { $Options += '--reuse' }
& $Python @Options
if ($LASTEXITCODE -ne 0) { throw "VERO CITY failed with exit code $LASTEXITCODE" }
