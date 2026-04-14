@echo off
echo ================================================
echo   ADVANCED HOSPITAL BILLING SYSTEM AND RECORDS
echo   Build Script for Windows
echo ================================================

REM Check if gcc is available (MinGW/MSYS2)
where gcc >nul 2>nul
if %errorlevel% == 0 (
    echo [INFO] Building with GCC (MinGW)...
    gcc src/server.c -o hospital_server.exe -lws2_32 -Wall -O2
    if %errorlevel% == 0 (
        echo [OK] Build successful! -> hospital_server.exe
        echo [RUN] Double-click hospital_server.exe or run: hospital_server.exe
    ) else (
        echo [ERROR] Build failed. Check the error messages above.
    )
) else (
    echo [ERROR] GCC not found.
    echo [FIX]  Install MinGW-w64 from: https://www.mingw-w64.org/
    echo         OR use MSYS2: https://www.msys2.org/
    echo         Then add gcc to your PATH.
)
pause
