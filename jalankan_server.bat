@echo off
rem Menjalankan WEDORA server. Klik dua kali file ini (MySQL XAMPP harus sudah Start).
rem Mode tanpa database: jalankan_server.bat --memori
cd /d "%~dp0"
rem DLL MariaDB dan runtime GCC dari MSYS2; ubah jika MSYS2 dipasang di folder lain
set "PATH=C:\msys64\mingw64\bin;%PATH%"
title WEDORA Server - http://localhost:8080
echo WEDORA server: http://localhost:8080
echo Tutup jendela ini atau tekan Ctrl+C untuk mematikan server.
echo.
start "" cmd /c "timeout /t 3 /nobreak >nul & start http://localhost:8080"
wedora_server.exe %*
echo.
echo Server berhenti. Jika muncul error database, pastikan MySQL di XAMPP sudah Start.
pause
