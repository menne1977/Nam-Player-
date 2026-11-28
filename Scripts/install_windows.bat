@echo off
REM Kopiert das VST3-Plugin in den Standard-Ordner (Rechtsklick -> Als Administrator ausfuehren)
set SRC=%~dp0NAM Player.vst3
if not exist "%SRC%" set SRC=%~dp0..\build-win\NamPlayer_artefacts\Release\VST3\NAM Player.vst3
if not exist "%SRC%" set SRC=%~dp0..\build\NamPlayer_artefacts\Release\VST3\NAM Player.vst3
if not exist "%SRC%" (echo VST3 nicht gefunden. & pause & exit /b 1)
set DST=%CommonProgramFiles%\VST3
if not exist "%DST%" mkdir "%DST%"
xcopy /E /I /Y "%SRC%" "%DST%\NAM Player.vst3" >nul || (echo Kopieren fehlgeschlagen - als Administrator starten! & pause & exit /b 1)
echo Installiert nach: %DST%\NAM Player.vst3
echo In der DAW ggf. neu nach Plugins scannen lassen.
pause
