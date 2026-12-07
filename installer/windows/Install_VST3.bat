@echo off
setlocal
set "SRC=%~dp0VLT Sadalaras.vst3"
set "DST=C:\Program Files\Common Files\VST3\VLT Sadalaras.vst3"

echo ==========================================
echo   VLT Sadalaras - Install VST3 (Windows)
echo ==========================================

if not exist "%SRC%" (
    echo [ERROR] Folder "VLT Sadalaras.vst3" tidak ditemukan di sebelah script ini.
    pause
    exit /b 1
)

echo Menyalin VST3 ke "%DST%"...
xcopy /E /I /Y "%SRC%" "%DST%" >nul
if errorlevel 1 (
    echo [GAGAL] Jalankan script ini dengan Klik Kanan -^> Run as Administrator.
    pause
    exit /b 1
)

echo.
echo Berhasil! Plugin VST3 terpasang di "%DST%".
echo Buka DAW kamu dan lakukan Rescan Plugins.
pause
