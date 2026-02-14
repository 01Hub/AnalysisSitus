@echo off
REM Quick rebuild script for Windows
REM Double-click this file to rebuild search index

cd /d "%~dp0"

echo.
echo ====================================
echo  Rebuilding Search Index
echo ====================================
echo.

node build-search-index.js

echo.
echo ====================================
echo  Done!
echo ====================================
echo.

pause
