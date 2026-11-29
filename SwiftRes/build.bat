
@echo off
cd /d "%~dp0"

echo Building SwiftRes...

windres app.rc -O coff -o app_resource.o

if errorlevel 1 (
    echo Resource compilation failed!
    pause
    exit /b 1
)

g++ -std=c++17 -O2 -s -mwindows -municode ^
src/main.cpp app_resource.o ^
-o SwiftRes.exe ^
-luser32 -lgdi32 -lcomctl32 -lshell32

if errorlevel 1 (
    echo Build failed!
) else (
    echo.
    echo SwiftRes built successfully!
    echo Output: %~dp0SwiftRes.exe
)

pause
