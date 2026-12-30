@echo off
cd /d "%~dp0"
set "COMPILER=C:\w64devkit\bin"
if not exist "%COMPILER%\g++.exe" set "COMPILER=C:\raylib\w64devkit\bin"
if not exist "%COMPILER%\g++.exe" (
    echo g++ not found. Install raylib for Windows from raylib.com
    pause
    exit /b 1
)
set "PATH=%COMPILER%;%PATH%"

g++ -std=c++17 -O2 start.cpp -o SortingVisualizer.exe ^
  -IC:\raylib\w64devkit\include -IC:\raylib\raylib\src ^
  -LC:\raylib\w64devkit\lib -LC:\raylib\raylib\src ^
  -static -lraylib -lopengl32 -lgdi32 -lwinmm

if errorlevel 1 (
    echo Build failed. Read the error above.
    pause
    exit /b 1
)
echo Built SortingVisualizer.exe
start "" SortingVisualizer.exe
