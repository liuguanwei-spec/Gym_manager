@echo off
chcp 65001 >nul
echo [Info] Starting build process for Gym_Vip_mannage_sys...

if not exist build (
    mkdir build
)

cd build
cmake ..
if %ERRORLEVEL% NEQ 0 (
    echo [Error] CMake configuration failed.
    pause
    exit /b %ERRORLEVEL%
)

cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [Error] Build failed.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo [Success] Build successful! Executable is at build\Debug\main.exe
pause
