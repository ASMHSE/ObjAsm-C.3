@echo off
rem Pack Res\ADE_Default.ini into Res\ADE_Default.lznt (RCDATA 9100 of ADE.exe), then rebuild ADE.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0MakeDefaultIni.ps1"
if errorlevel 1 pause
