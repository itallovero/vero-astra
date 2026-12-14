@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "ENGINE=D:\epicgames\UE_5.9"
if defined UE59_ROOT set "ENGINE=%UE59_ROOT%"
if not exist "%ENGINE%\Engine\Build\Build.version" (
  echo A Unreal nao foi encontrada em "%ENGINE%".
  echo Confira a pasta do Editor ou defina UE59_ROOT com o caminho da instalacao.
  goto :erro
)
set "EPICPY=%ENGINE%\Engine\Binaries\ThirdParty\Python3\Win64\python.exe"
if not exist "%EPICPY%" (
  echo Falta o Python que acompanha a Unreal. Verifique a instalacao no Epic Games Launcher.
  goto :erro
)
set "MODE=play"
if /i "%~1"=="editor" set "MODE=editor"
if /i "%~1"=="diagnostico" set "MODE=probe"
if /i "%~1"=="pacote" set "MODE=package"
if /i "%~1"=="medir" set "MODE=capture"
"%EPICPY%" -X utf8 -u "unreal\Tools\win64.py" --ue "%ENGINE%" --mode %MODE%
if errorlevel 1 goto :erro
if /i not "%MODE%"=="play" pause
popd
exit /b 0
:erro
echo.
echo O VERO CITY nao iniciou. Veja a mensagem acima e a pasta build\logs.
pause
popd
exit /b 1
