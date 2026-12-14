@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%SystemRoot%\System32" || exit /b 1
set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"
set "VSROOT=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
set "VERO_VS_URL=https://aka.ms/vs/stable/vs_community.exe"
set "CHECKONLY="
set "DOWNLOADONLY="
if /i "%~1"=="--verificar" set "CHECKONLY=1"
if /i "%~1"=="--validar-download" set "DOWNLOADONLY=1"
echo VERO CITY / Ferramentas C++ para Windows
echo.
if defined DOWNLOADONLY goto :download
"%PS%" -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop';" ^
  "$vswhere=Join-Path $env:VSROOT 'vswhere.exe'; $ok=$false;" ^
  "if(Test-Path -LiteralPath $vswhere -PathType Leaf){" ^
  "  $vs= & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath;" ^
  "  if($vs -and (Test-Path (Join-Path $vs 'VC\Tools\MSVC\*\bin\Hostx64\x64\cl.exe'))){$ok=$true; Write-Host ('OK MSVC x64: '+$vs)}" ^
  "  else {Write-Host 'Falta o compilador MSVC para x64 e x86.'}" ^
  "}else{Write-Host ('Nao encontrei o localizador do Visual Studio: '+$vswhere)};" ^
  "$kits=(Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -ErrorAction SilentlyContinue).KitsRoot10;" ^
  "$sdk=$null; if($kits){" ^
  "  $sdk=Get-ChildItem -Path (Join-Path $kits 'Include\10.*') -Directory -ErrorAction SilentlyContinue | Where-Object {" ^
  "    (Test-Path -LiteralPath (Join-Path $_.FullName 'um\Windows.h')) -and (Test-Path -LiteralPath (Join-Path $kits ('Lib\'+$_.Name+'\um\x64\kernel32.lib')))" ^
  "  } | Sort-Object Name -Descending | Select-Object -First 1" ^
  "}; if($sdk){Write-Host ('OK Windows SDK: '+$sdk.Name)}else{Write-Host 'Falta um SDK do Windows com suporte x64.'};" ^
  "if($ok -and $sdk){exit 0}; exit 2"
if errorlevel 2 goto :configure
if errorlevel 1 goto :error
echo.
echo Ferramentas encontradas. Use VERIFICAR-PC.cmd e depois INICIAR-VERO.cmd na pasta do jogo.
goto :done

:configure
if defined CHECKONLY goto :error
echo.
echo Na tela do Visual Studio, selecione:
echo   Desenvolvimento de jogos com C++
echo   MSVC para x64 e x86
echo   SDK do Windows 10 ou 11
echo Se ja tiver Visual Studio, escolha Modificar. Depois confirme a instalacao.
echo O Visual Studio Code sozinho nao inclui essas ferramentas.
echo.
set "INSTALLER="
if exist "%VSROOT%\setup.exe" set "INSTALLER=%VSROOT%\setup.exe"
if exist "%VSROOT%\vs_installer.exe" set "INSTALLER=%VSROOT%\vs_installer.exe"
if not defined INSTALLER goto :offer
choice /c SN /n /m "Abrir o Visual Studio Installer que ja esta no PC? [S/N] "
if errorlevel 2 goto :cancel
if not errorlevel 1 goto :cancel
start "" "%INSTALLER%" || goto :error
goto :next

:offer
echo Microsoft Visual Studio Community - instalador oficial
echo %VERO_VS_URL%
echo O instalador vai abrir para voce revisar os componentes e a licenca.
choice /c SN /n /m "Baixar, verificar a assinatura da Microsoft e abrir o instalador? [S/N] "
if errorlevel 2 goto :cancel
if not errorlevel 1 goto :cancel

:download
"%PS%" -NoProfile -NonInteractive -Command ^
  "$ErrorActionPreference='Stop';" ^
  "try {" ^
  "  $dir=Join-Path ([IO.Path]::GetTempPath()) ('VeroCity-'+[guid]::NewGuid().ToString('N'));" ^
  "  [void][IO.Directory]::CreateDirectory($dir); $exe=Join-Path $dir 'vs_community.exe';" ^
  "  Write-Host 'Baixando o instalador da Microsoft...';" ^
  "  $curl=Join-Path $env:SystemRoot 'System32\curl.exe';" ^
  "  & $curl --disable --fail --location --proto '=https' --proto-redir '=https' --connect-timeout 15 --max-time 180 --output $exe $env:VERO_VS_URL;" ^
  "  if($LASTEXITCODE -ne 0){throw 'Falha no download.'};" ^
  "  $sig=Get-AuthenticodeSignature -LiteralPath $exe;" ^
  "  if($sig.Status -ne 'Valid' -or $sig.SignerCertificate.GetNameInfo('SimpleName',$false) -ne 'Microsoft Corporation'){throw 'Nao foi possivel confirmar a assinatura da Microsoft. Arquivo bloqueado.'};" ^
  "  Write-Host 'Assinatura valida: Microsoft Corporation';" ^
  "  if($env:DOWNLOADONLY){exit 0};" ^
  "  Start-Process -FilePath $exe -WorkingDirectory $dir -ArgumentList @('--add','Microsoft.VisualStudio.Workload.NativeGame','--includeRecommended');" ^
  "}catch{Write-Host $_.Exception.Message; exit 1}"
if errorlevel 1 goto :error
if defined DOWNLOADONLY goto :done

:next
echo.
echo Quando o instalador terminar, reinicie se for solicitado.
echo Na pasta do jogo, abra VERIFICAR-PC.cmd e depois INICIAR-VERO.cmd.
goto :done
:error
echo Confira a mensagem acima. Site oficial: https://visualstudio.microsoft.com/pt-br/vs/community/
if not defined CHECKONLY if not defined DOWNLOADONLY pause
popd
exit /b 1
:done
if not defined CHECKONLY if not defined DOWNLOADONLY pause
:cancel
popd
exit /b 0
