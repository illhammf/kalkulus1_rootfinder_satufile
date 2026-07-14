@echo off
title Program Kalkulus 1
echo Mengompilasi main.cpp...
g++ -std=c++17 -Wall -Wextra -Wpedantic main.cpp -o kalkulus1.exe

if %errorlevel% neq 0 (
    echo.
    echo Kompilasi gagal. Pastikan g++ sudah terpasang.
    pause
    exit /b 1
)

echo.
echo Kompilasi berhasil.
echo.
kalkulus1.exe
pause
