@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "EXIT_CODE=1"
set "REPO_ROOT=%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

pushd "%REPO_ROOT%"
if errorlevel 1 goto directory_error

if not exist "%VSWHERE%" (
    echo [ERRORE] Visual Studio Installer o vswhere non trovato.
    echo Installa Visual Studio 2022/2026 con Sviluppo di applicazioni desktop con C++.
    goto failure
)

set "VS_ROOT="
for /f "usebackq delims=" %%I in (`call "%VSWHERE%" -latest -prerelease -products * -version "[17.0,19.0)" -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_ROOT=%%I"
if not defined VS_ROOT (
    echo [ERRORE] Toolchain Microsoft C++ x64 non trovata.
    echo Apri Visual Studio Installer e installa il carico di lavoro
    echo Sviluppo di applicazioni desktop con C++, incluso un Windows SDK.
    goto failure
)

set "MSBUILD=%VS_ROOT%\MSBuild\Current\Bin\MSBuild.exe"
if not exist "%MSBUILD%" (
    echo [ERRORE] MSBuild non trovato nell'installazione selezionata.
    goto failure
)

echo Compilazione Arcane Ritual - Debug x64...
"%MSBUILD%" "%REPO_ROOT%ArcaneRitual.sln" /nologo /m /t:Build /p:Configuration=Debug /p:Platform=x64
if errorlevel 1 (
    echo [ERRORE] Compilazione fallita. Il gioco non verra' avviato.
    goto failure
)

rem Query the same project rather than duplicate its executable output path.
rem Quotes preserve the equals signs when CALL reparses the FOR /F command.
set "GAME_EXE="
for /f "usebackq delims=" %%I in (`call "%MSBUILD%" "%REPO_ROOT%ArcaneRitual\ArcaneRitual.vcxproj" /nologo "/p:Configuration=Debug" "/p:Platform=x64" -getProperty:TargetPath`) do set "GAME_EXE=%%I"
if not defined GAME_EXE (
    echo [ERRORE] Impossibile determinare il percorso dell'eseguibile.
    goto failure
)
if not exist "%GAME_EXE%" (
    echo [ERRORE] Eseguibile non trovato: "%GAME_EXE%"
    goto failure
)

for %%I in ("%GAME_EXE%") do pushd "%%~dpI"
if errorlevel 1 goto failure
"%GAME_EXE%"
set "EXIT_CODE=%ERRORLEVEL%"
popd
if not "%EXIT_CODE%"=="0" (
    echo [ERRORE] Il gioco e' terminato con codice %EXIT_CODE%.
    goto failure
)
popd
exit /b 0

:failure
popd
echo.
pause
exit /b %EXIT_CODE%

:directory_error
echo [ERRORE] Impossibile aprire la directory del progetto.
pause
exit /b 1
