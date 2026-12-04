@echo off
REM Lokaler Testserver (Windows). Siehe serve.py -- der sperrt zusaetzlich
REM den Cache, damit der Browser kein altes manifest.json festhaelt.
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

%PY% serve.py %*
