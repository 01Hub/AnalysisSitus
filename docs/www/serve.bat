@echo off
REM Simple HTTP server for testing documentation
REM Usage: Double-click this file or run "serve.bat [port]"

cd /d "%~dp0"

echo.
echo ========================================
echo  Starting Documentation Server
echo ========================================
echo.

if "%1"=="" (
  node serve.js 8000
) else (
  node serve.js %1
)

pause
