@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if errorlevel 1 (echo C++ compiler g++ was not found. & pause & exit /b 1)
g++ -std=c++17 -Wall -Wextra -Wpedantic src\main.cpp -o scheduler.exe
if errorlevel 1 (echo Build failed. & pause & exit /b 1)
echo Starting the C++ simulator. Type help to see the commands.
scheduler.exe %*
pause
