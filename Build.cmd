@echo off
cd /d "%~dp0"
call Prepare.cmd
if errorlevel 1 exit /b 1
g++ -std=c++17 -O3 -static -s -mwindows source/club.cpp -o DiscoMortis.exe -lopengl32 -lgdi32 -lwinmm -luser32 -lole32 -lwindowscodecs -luuid
exit /b %errorlevel%
