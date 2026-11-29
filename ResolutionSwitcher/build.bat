@echo off
echo Building Resolution Switcher...

g++ -std=c++17 -O2 -s -mwindows -municode ^
src/main.cpp ^
-o ResolutionSwitcher.exe ^
-luser32 -lgdi32 -lcomctl32 -lshell32

if %errorlevel% equ 0 (
    echo.
    echo Build successful!
) else (
    echo.
    echo Build failed!
)

pause