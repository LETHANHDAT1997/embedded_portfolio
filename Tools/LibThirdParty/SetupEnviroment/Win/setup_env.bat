@echo off
chcp 65001 > nul
title Setup Moi Truong - Python Excel Project

echo.
echo ======================================================
echo    SETUP MOI TRUONG - Python Excel Project
echo ======================================================
echo.

REM Chuyen den thu muc cua script nay
cd /d "%~dp0"

REM Kiem tra PowerShell co san khong
where powershell > nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [XX] Khong tim thay PowerShell. Vui long cai dat Windows PowerShell.
    pause
    exit /b 1
)

REM Chay PowerShell script voi quyen ExecutionPolicy bypass
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup_env.ps1"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo [XX] Setup that bai. Xem loi phia tren.
    pause
    exit /b 1
)

echo.
pause
