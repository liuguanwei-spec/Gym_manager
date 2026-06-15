@echo off
chcp 65001 >nul
if exist build\Debug\main.exe (
    build\Debug\main.exe
) else (
    echo [Error] Executable not found. Please run build.bat first.
)
pause
