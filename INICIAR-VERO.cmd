@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "ENGINE=D:\epicgames\UE_5.9"
if defined UE59_ROOT set "ENGINE=%UE59_ROOT%"
for %%I in ("%ENGINE%\.") do set "ENGINE=%%~fI"
set "UE=%ENGINE%\Engine"
set "MODE=play"
if /i "%~1"=="editor" set "MODE=editor"
if /i "%~1"=="diagnostico" set "MODE=probe"
if /i "%~1"=="pacote" set "MODE=package"
if /i "%~1"=="medir" set "MODE=capture"
set "CONFIG=Development"
if /i "%~3"=="Shipping" set "CONFIG=Shipping"
set "REUSE="
if /i "%~4"=="reuse" set "REUSE=--reuse"
:startlog
set "LOGDIR=%CD%\build\logs\inicio-%RANDOM%-%RANDOM%"
if exist "%LOGDIR%\" goto :startlog
mkdir "%LOGDIR%"
if not exist "%LOGDIR%\" (
  echo Extraia todos os arquivos em uma pasta gravavel, por exemplo D:\VeroCity.
  goto :erro
)
echo VERO CITY - Inicializador 2
echo Registros: "%LOGDIR%"
> "%LOGDIR%\inicio.txt" echo UE "%ENGINE%" / %MODE%
if not exist "unreal\VeroCity.uproject" (
  echo Copie este CMD para a pasta do VERO CITY que contem a pasta unreal.
  goto :erro
)
if not exist "%UE%\Build\Build.version" (
  echo A Unreal nao foi encontrada em "%ENGINE%".
  echo Confira a pasta do Editor ou defina UE59_ROOT com o caminho da instalacao.
  goto :erro
)
rem Only use a known, working standalone interpreter. Never launch Windows Store aliases.
set "PY="
if defined VERO_PYTHON set "PY=%VERO_PYTHON%"
if not defined PY if exist "%UE%\Binaries\ThirdParty\Python3\Win64\python.exe" set "PY=%UE%\Binaries\ThirdParty\Python3\Win64\python.exe"
if not defined PY goto :native
if not exist "%PY%" goto :native
"%PY%" -I -c "import sys, winreg, wave; sys.exit(0 if sys.version_info >= (3,11) and sys.maxsize > 2**32 else 1)" >nul 2>&1
if errorlevel 1 goto :native
echo Python auxiliar: "%PY%"
>>"%LOGDIR%\inicio.txt" echo Python "%PY%"
"%PY%" -X utf8 -u "unreal\Tools\win64.py" --ue "%ENGINE%" --mode %MODE% --configuration %CONFIG% %REUSE%
if errorlevel 1 goto :erro
goto :ok

:native
rem Standalone python.exe is optional. The editor runs build_orla.py via PythonScriptPlugin.
set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "SRC=%CD%\unreal"
set "WORK=%CD%\build\UE59"
set "EDITOR=%UE%\Binaries\Win64\UnrealEditor.exe"
set "IMPORTER=%UE%\Binaries\Win64\UnrealEditor-Cmd.exe"
set "UBT=%UE%\Build\BatchFiles\Build.bat"
echo Modo nativo do Windows. A importacao usa o plugin Python dentro do Editor.
>>"%LOGDIR%\inicio.txt" echo Modo nativo do Windows
if not exist "%PS%" (
  echo Windows PowerShell indisponivel. Defina VERO_PYTHON com o caminho do Python 3.11 ou superior x64.
  goto :erro
)
"%PS%" -NoLogo -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop';" ^
  "try {" ^
  "  $v=Get-Content -Raw -LiteralPath (Join-Path $env:UE 'Build\Build.version') -Encoding UTF8 | ConvertFrom-Json;" ^
  "  $version='Unreal '+$v.MajorVersion+'.'+$v.MinorVersion+'.'+$v.PatchVersion; Write-Host $version;" ^
  "  $version | Add-Content -LiteralPath (Join-Path $env:LOGDIR 'inicio.txt');" ^
  "  if($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9){throw 'Esta revisao requer UE 5.9.x. Confira UE59_ROOT.'};" ^
  "  foreach($f in @($env:EDITOR,$env:IMPORTER,$env:UBT)){if(!(Test-Path -LiteralPath $f -PathType Leaf)){throw ('Arquivo da engine ausente: '+$f)}};" ^
  "  $plugins=Join-Path $env:UE 'Plugins';" ^
  "  $plugin=Get-ChildItem -LiteralPath $plugins -Recurse -Filter PythonScriptPlugin.uplugin -File -ErrorAction SilentlyContinue | Select-Object -First 1;" ^
  "  if(!$plugin){throw 'Nao encontrei PythonScriptPlugin.uplugin em Engine\Plugins. Verifique a instalacao da engine no Epic Games Launcher.'};" ^
  "  Write-Host ('Plugin do Editor: '+$plugin.FullName);" ^
  "  $vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe';" ^
  "  if(!(Test-Path -LiteralPath $vswhere)){throw 'Nao encontrei vswhere.exe. Use CONFIGURAR-CPP.cmd para verificar o Visual Studio e o SDK do Windows.'};" ^
  "  $vs= & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath;" ^
  "  if(!$vs -or !(Test-Path (Join-Path $vs 'VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe'))){throw 'Adicione MSVC x64 em Desenvolvimento de jogos em C++ no Visual Studio Installer.'};" ^
  "  $sdk=(Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue).KitsRoot10;" ^
  "  if(!$sdk -or !(Test-Path (Join-Path $sdk 'Include\10.*\um\Windows.h')) -or !(Test-Path (Join-Path $sdk 'Lib\10.*\um\x64\kernel32.lib'))){throw 'Adicione o SDK do Windows no Visual Studio Installer.'};" ^
  "  Write-Host ('Visual Studio: '+$vs) ('SDK: '+$sdk);" ^
  "  function Get-VeroDigest([string]$filePath){$digest=[Security.Cryptography.SHA256]::Create(); $stream=[IO.File]::OpenRead($filePath); try{[BitConverter]::ToString($digest.ComputeHash($stream)).Replace('-','')}finally{$stream.Dispose();$digest.Dispose()}};" ^
  "  $art=Join-Path $env:SRC 'Art'; $count=0;" ^
  "  foreach($name in 'orla.json','Mare\mare.json','Mare\porto.json','Sol\sol.json'){" ^
  "    $path=Join-Path $art $name; $spec=Get-Content -Raw -Encoding UTF8 -LiteralPath $path | ConvertFrom-Json;" ^
  "    foreach($model in $spec.meshes.PSObject.Properties){" ^
  "      $file=Join-Path (Split-Path $path) ($model.Name+'.fbx');" ^
  "      if((Get-VeroDigest $file) -ne $model.Value.sha256){throw ('FBX danificado: '+$file)}; $count++" ^
  "    }" ^
  "  };" ^
  "  if($count -ne 40){throw 'Manifestos incompletos. Extraia o ZIP inteiro.'}; Write-Host 'OK: 40 FBX';" ^
  "  if($env:MODE -eq 'probe'){exit 0};" ^
  "  $files=@(Get-Item -LiteralPath (Join-Path $env:SRC 'VeroCity.uproject'));" ^
  "  foreach($folder in 'Art','Config','Source','Content\Python'){" ^
  "    $files+=@(Get-ChildItem -LiteralPath (Join-Path $env:SRC $folder) -Recurse -File | Where-Object {$_.Extension -ne '.pyc'})" ^
  "  };" ^
  "  $inputs=@((Get-VeroDigest (Join-Path $env:UE 'Build\Build.version')));" ^
  "  foreach($file in $files){$inputs+=($file.FullName.Substring($env:SRC.Length)+(Get-VeroDigest $file.FullName))};" ^
  "  $sha=[Security.Cryptography.SHA256]::Create(); $key=[BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes(($inputs -join '|')))).Replace('-','');" ^
  "  $key | Set-Content -Encoding ASCII -LiteralPath (Join-Path $env:LOGDIR 'chave.txt');" ^
  "}catch{ $msg=$_.Exception.Message; Write-Host $msg; $msg | Set-Content -Encoding UTF8 -LiteralPath (Join-Path $env:LOGDIR 'erro.txt'); exit 1 }"
if errorlevel 1 goto :erro
if "%MODE%"=="probe" goto :ok
set "KEY="
set /p "KEY="<"%LOGDIR%\chave.txt"
if not defined KEY goto :erro
set "ID=%KEY:~0,16%"
set "STAGE="
if exist "%WORK%\%ID%.txt" set /p "STAGE="<"%WORK%\%ID%.txt"
if not defined STAGE goto :fresh
rem The cache contains a numeric suffix only, not an executable or a command line.
"%PS%" -NoProfile -NonInteractive -Command "if($env:STAGE -notmatch '^\d+-\d+$'){exit 1}"
if errorlevel 1 goto :fresh
set "STAGE=%WORK%\%ID%-%STAGE%"
if not exist "%STAGE%\import-ok.txt" goto :fresh
findstr /x /c:"%KEY%" "%STAGE%\import-ok.txt" >nul || goto :fresh
call :checkmap
if errorlevel 1 goto :fresh
set "READY=1"
goto :build

:fresh
if defined REUSE (
  echo Nao ha importacao completa para esta versao. Inicie sem -ReuseContent.
  goto :erro
)
set "READY="
set "SUFFIX=%RANDOM%-%RANDOM%"
set "STAGE=%WORK%\%ID%-%SUFFIX%"
mkdir "%STAGE%" || goto :erro
copy /y "%SRC%\VeroCity.uproject" "%STAGE%\" >nul || goto :erro
for %%D in (Art Config Source Content\Python) do (
  xcopy "%SRC%\%%D\*" "%STAGE%\%%D\" /E /I /Q /Y >nul
  if errorlevel 1 goto :erro
)

:build
set "PROJECT=%STAGE%\VeroCity.uproject"
echo Projeto local: "%PROJECT%"
> "%LOGDIR%\projeto.txt" echo "%PROJECT%"
if defined READY if exist "%STAGE%\Binaries\Win64\UnrealEditor-Vero.dll" if not "%MODE%"=="editor" goto :launch
echo Compilando VeroCityEditor. Aguarde...
call "%UBT%" VeroCityEditor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2 >"%LOGDIR%\Build.log" 2>&1
if errorlevel 1 (
  type "%LOGDIR%\Build.log"
  goto :erro
)
if defined READY goto :launch
echo Importando o mapa no Editor da Unreal. Na primeira abertura os shaders podem demorar.
"%IMPORTER%" "%PROJECT%" -ExecutePythonScript="%STAGE%\Content\Python\build_orla.py" -unattended -NoP4 -nosplash -NoSound -stdout -FullStdOutLogOutput -abslog="%LOGDIR%\Import.log"
if errorlevel 1 goto :erro
findstr /c:"ORLA_IMPORT_OK 40" "%LOGDIR%\Import.log" >nul
if errorlevel 1 (
  echo O Editor nao confirmou a importacao. Confira Import.log.
  goto :erro
)
call :checkmap
if errorlevel 1 goto :erro
> "%STAGE%\import-ok.txt" echo %KEY%
> "%WORK%\%ID%.txt" echo %SUFFIX%

:launch
if "%MODE%"=="package" goto :package
set "OPTIONS=-game -windowed -ResX=1920 -ResY=1080 -d3d12"
if "%MODE%"=="editor" set "OPTIONS="
if "%MODE%"=="capture" set "OPTIONS=%OPTIONS% -OrlaCapture -OrlaCaptureExit"
echo Abrindo Orla do Sol...
start "" /wait "%EDITOR%" "%PROJECT%" /Game/Orla/Orla -NoP4 -abslog="%LOGDIR%\Unreal.log" %OPTIONS%
if errorlevel 1 goto :erro
if "%MODE%"=="capture" echo Confira frames.csv e as oito imagens em "%STAGE%\Saved\Orla". Para o relatorio JSON use Tools\report.py com Python 3.11+.
goto :ok

:package
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJECT%" -NoP4 -unattended -platform=Win64 -clientconfig=%CONFIG% -build -cook -map=/Game/Orla/Orla -stage -pak -iostore -compressed -archive -archivedirectory="%LOGDIR%\Pacote" -prereqs -utf8output
if errorlevel 1 goto :erro
if not exist "%LOGDIR%\Pacote\Windows\VeroCity.exe" goto :erro
copy /y "licenses\ART.txt" "%LOGDIR%\Pacote\Windows\CREDITOS.txt" >nul || goto :erro
copy /y "unreal\Tools\LEIA-ME.txt" "%LOGDIR%\Pacote\Windows\LEIA-ME.txt" >nul || goto :erro
"%PS%" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; $dir=Join-Path $env:LOGDIR 'Pacote'; $zip=Join-Path $dir 'VERO-CITY-UE59-Win64.zip'; [IO.Compression.ZipFile]::CreateFromDirectory((Join-Path $dir 'Windows'),$zip,[IO.Compression.CompressionLevel]::Optimal,$true); $stream=[IO.File]::OpenRead($zip); try{$hash=[BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($stream)).Replace('-','')}finally{$stream.Dispose()}; ($hash+'  VERO-CITY-UE59-Win64.zip') | Set-Content -Encoding ASCII -LiteralPath (Join-Path $dir 'SHA256SUMS.txt'); Write-Host $zip"
if errorlevel 1 goto :erro
goto :ok

:checkmap
"%PS%" -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop'; $base=Join-Path $env:STAGE 'Content\Orla'; $art=Join-Path $env:SRC 'Art';" ^
  "$files=@('Orla.umap','Audio\Motor.uasset','Mesh\Movimento.uasset');" ^
  "foreach($name in 'orla.json','Mare\mare.json','Mare\porto.json','Sol\sol.json'){" ^
  "  $spec=Get-Content -LiteralPath (Join-Path $art $name) -Raw -Encoding UTF8 | ConvertFrom-Json;" ^
  "  foreach($k in $spec.meshes.PSObject.Properties.Name){$files+='Mesh\'+$k+'.uasset'};" ^
  "  if($spec.materials){foreach($k in $spec.materials.PSObject.Properties.Name){$files+='Surface\M_'+$k+'.uasset'}}" ^
  "}; foreach($n in 0..6){$files+='Mesh\Movimento'+$n+'.uasset'};" ^
  "foreach($n in 0..25){$files+=('Surface\M_L{0:D2}.uasset' -f $n)};" ^
  "foreach($t in Get-ChildItem -LiteralPath $art -Filter '*.png' -Recurse -File){$files+='Detail\'+$t.BaseName+'.uasset'};" ^
  "foreach($file in $files){$f=Join-Path $base $file; if(!(Test-Path -LiteralPath $f -PathType Leaf) -or (Get-Item -LiteralPath $f).Length -eq 0){Write-Host ('Arquivo ausente ou vazio: '+$f);exit 1}}"
exit /b %errorlevel%

:ok
if /i not "%~2"=="batch" if not "%MODE%"=="play" pause
popd
exit /b 0

:erro
echo.
echo O VERO CITY nao iniciou. Veja a mensagem acima e os registros em "%LOGDIR%".
if /i not "%~2"=="batch" pause
popd
exit /b 1
