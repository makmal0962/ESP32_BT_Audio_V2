@echo off
setlocal
set "ROOT=%~dp0"

call "%ROOT%esp-idf\export.bat"
if errorlevel 1 (pause & exit /b 1)

where code >nul 2>&1 || (echo VS Code "code" command not found. & pause & exit /b 1)
call code "%ROOT%bt_audio_sink"
