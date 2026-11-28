@echo off
REM NAM Player - lokaler Windows-Build (VST3 + Standalone)
REM Voraussetzungen: Visual Studio 2022 oder 2026 (oder Build Tools) mit "Desktopentwicklung mit C++", CMake, Git
REM ASIO: wird automatisch aktiviert, wenn das Steinberg-ASIO-SDK gefunden wird
REM       (Ordner mit "common\iasiodrv.h" z. B. nach C:\ASIO-SDK oder neben das Projekt legen).
cd /d "%~dp0\.."
where cmake >nul 2>nul || (echo CMake nicht gefunden. Bitte von https://cmake.org installieren. & pause & exit /b 1)
where git >nul 2>nul || (echo Git nicht gefunden. Bitte von https://git-scm.com installieren. & pause & exit /b 1)

REM WebView2 (fuer das eingebettete YouTube-Fenster) einmalig holen
if not exist "%USERPROFILE%\AppData\Local\PackageManagement\NuGet\Packages\Microsoft.Web.WebView2*" (
  echo Lade WebView2-Paket ...
  powershell -NoProfile -ExecutionPolicy Bypass -Command "Invoke-WebRequest https://dist.nuget.org/win-x86-commandline/latest/nuget.exe -OutFile $env:TEMP\nuget.exe; & $env:TEMP\nuget.exe install Microsoft.Web.WebView2 -OutputDirectory $env:USERPROFILE\AppData\Local\PackageManagement\NuGet\Packages"
)


REM Ohne -G waehlt CMake automatisch das neueste installierte Visual Studio (2022 oder 2026).
cmake -S . -B build-win -A x64 -DDTM_BUILD_STANDALONE=ON || (pause & exit /b 1)
cmake --build build-win --config Release --target NamPlayer_VST3 NamPlayer_Standalone --parallel || (pause & exit /b 1)

echo.
echo Fertig:
echo   VST3:       build-win\NamPlayer_artefacts\Release\VST3\NAM Player.vst3
echo   Standalone: build-win\NamPlayer_artefacts\Release\Standalone\NAM Player.exe
echo Zum Installieren Scripts\install_windows.bat als Administrator ausfuehren.
pause
