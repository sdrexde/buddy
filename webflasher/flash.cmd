@echo off
REM Flashen ohne Browser, direkt mit esptool.
REM Aufruf:  flash.cmd            (Port wird gesucht)
REM          flash.cmd COM7       (Port vorgeben)
cd /d "%~dp0"

set PY=python
%PY% --version >nul 2>&1
if errorlevel 1 set PY=py -3
%PY% --version >nul 2>&1
if errorlevel 1 (
  echo Python nicht gefunden. Von python.org installieren,
  echo dabei "Add python.exe to PATH" ankreuzen.
  pause
  exit /b 1
)

%PY% -m esptool version >nul 2>&1
if errorlevel 1 (
  echo esptool wird installiert ...
  %PY% -m pip install --quiet esptool || (echo Installation fehlgeschlagen & pause & exit /b 1)
)

set PORTARG=
if not "%1"=="" set PORTARG=--port %1

echo.
echo Wenn das Schreiben nicht startet: BOOT gedrueckt halten, RST kurz tippen,
echo BOOT weiter halten, bis der Balken laeuft.
echo.

%PY% -m esptool --chip esp32 %PORTARG% --baud 460800 ^
  --before default_reset --after hard_reset ^
  write_flash -z --flash_mode dio --flash_freq 40m --flash_size 4MB ^
  0x0 firmware\buddy-0.1.0-esp32-2432S024R.bin

echo.
pause
