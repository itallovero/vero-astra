[CmdletBinding()]
param(
    [string] $UE = $env:UE55_ROOT,
    [ValidateSet('Development','Shipping')] [string] $Configuration = 'Development',
    [switch] $ReuseContent,
    [switch] $Probe
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($env:OS -ne 'Windows_NT' -or ![Environment]::Is64BitOperatingSystem) { throw 'Windows x64 required.' }
if (!$UE) { $UE = 'C:\Program Files\Epic Games\UE_5.5' }
$Here = Split-Path -Parent $PSScriptRoot
$Root = Split-Path -Parent $Here
$Project = Join-Path $Here 'VeroCity.uproject'
$Build = Join-Path $UE 'Engine\Build\BatchFiles\Build.bat'
$Uat = Join-Path $UE 'Engine\Build\BatchFiles\RunUAT.bat'
$Editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Version = Join-Path $UE 'Engine\Build\Build.version'
$Python = Join-Path $UE 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
$Automation = Join-Path $Here 'Content\Python\build_orla.py'
$GameMap = Join-Path $Here 'Content\Orla\Orla.umap'
$Out = Join-Path $Root ("build\Win64-" + $Configuration + '-' + (Get-Date -Format yyyyMMdd-HHmmss))
foreach ($File in @($Project,$Build,$Uat,$Editor,$Version,$Python,$Automation)) {
    if (!(Test-Path -LiteralPath $File -PathType Leaf)) { throw "Missing $File" }
}
$Engine = Get-Content $Version -Raw | ConvertFrom-Json
if ($Engine.MajorVersion -ne 5 -or $Engine.MinorVersion -ne 5) { throw 'Expected UE 5.5.x.' }
$VSWhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$VS = & $VSWhere -latest -products '*' -version '[17.8,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$VS) { throw 'Visual Studio 2022 17.8+ with C++ x64 required.' }
$Kits = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
if (!(Get-ChildItem "$Kits\Include\*\um\Windows.h")) { throw 'Windows SDK missing.' }
Write-Host "UE 5.5.$($Engine.PatchVersion) | $VS | Windows SDK $Kits"
Get-CimInstance Win32_VideoController | Format-Table Name,DriverVersion
Get-PSDrive -PSProvider FileSystem | Format-Table Name,Free
& $Python "$Here\Tests\check.py"
if ($LASTEXITCODE) { throw 'Art or catalog check failed.' }
if ($Probe) { return }
if (!$ReuseContent -and (Test-Path "$Here\Content\Orla") -and (Get-ChildItem "$Here\Content\Orla" -Recurse -File)) {
    throw 'Generated assets already present. Use a clean checkout or -ReuseContent for an audited map.'
}
New-Item -ItemType Directory -Path $Out | Out-Null
& $Build VeroCityEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
if ($LASTEXITCODE) { throw 'UBT Editor failed.' }
if (!$ReuseContent) {
    $Log = Join-Path $Out 'Import.log'
    & $Editor $Project "-ExecutePythonScript=$Automation" -unattended -NoP4 -nosplash -NoSound "-abslog=$Log"
    if ($LASTEXITCODE -or !(Select-String -Path $Log -SimpleMatch 'ORLA_IMPORT_OK 31')) { throw 'Import failed.' }
}
if (!(Test-Path "$Here\Content\Orla\Mesh\Morador6.uasset") -or !(Test-Path "$Here\Content\Orla\Mesh\Trapiche.uasset")) { throw 'Missing Maré Alta cast. Use a clean checkout without -ReuseContent.' }
if (!(Test-Path $GameMap)) { throw 'Orla map missing.' }
& $Uat BuildCookRun "-project=$Project" -NoP4 -unattended -platform=Win64 "-clientconfig=$Configuration" -build -cook -map=/Game/Orla/Orla -stage -pak -iostore -compressed -archive "-archivedirectory=$Out" -prereqs -utf8output
if ($LASTEXITCODE) { throw 'UAT failed.' }
$Dir = Join-Path $Out 'Windows'
if (!(Test-Path "$Dir\VeroCity.exe")) { throw 'Launcher missing.' }
Copy-Item "$Root\licenses\ART.txt" "$Dir\CREDITOS.txt"
Copy-Item "$Here\Tools\LEIA-ME.txt" "$Dir\LEIA-ME.txt"
$Archive = Join-Path $Out "VeroCity-Orla-$Configuration-Win64.zip"
& tar.exe -a -cf $Archive -C $Out Windows
if ($LASTEXITCODE) { throw 'Archive failed.' }
$Hash = (Get-FileHash -Algorithm SHA256 $Archive).Hash.ToLowerInvariant()
"$Hash  $(Split-Path -Leaf $Archive)" | Set-Content "$Out\SHA256SUMS.txt" -Encoding ascii
if ((Get-Item $Archive).Length -ge 2GB) { Write-Warning 'Over GitHub single-file limit. Do not upload.' }
Write-Host "Local candidate only: $Archive"
