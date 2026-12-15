@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 (echo C++ compiler g++ was not found. & pause & exit /b 1)
where node >nul 2>nul
if errorlevel 1 (echo Node.js was not found. & pause & exit /b 1)
rem Use a separate temporary executable so another running demo cannot lock the build.
set "SCHEDULER_EXECUTABLE=%TEMP%\scheduler-web-%RANDOM%-%RANDOM%.exe"
g++ -std=c++17 -Wall -Wextra -Wpedantic src\main.cpp -o "%SCHEDULER_EXECUTABLE%"
if errorlevel 1 (echo Build failed. & pause & exit /b 1)
echo Starting the web server...
node web\server.js
del "%SCHEDULER_EXECUTABLE%" 2>nul
pause
