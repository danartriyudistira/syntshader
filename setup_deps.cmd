@echo off
title Syntetika VideoSync - Download Dependencies
setlocal enabledelayedexpansion

set LIBS_DIR=%~dp0libs
set TMP_DIR=%LIBS_DIR%\_tmp

echo ============================================
echo Downloading VideoSync dependencies...
echo ============================================
echo.

:: Clean temp
if exist "%TMP_DIR%" rmdir /s /q "%TMP_DIR%"
mkdir "%TMP_DIR%"

:: ── FFmpeg shared build (Windows x64) ──
set FFMPEG_URL=https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-full-shared.7z
set FFMPEG_7Z=%TMP_DIR%\ffmpeg.7z
set FFMPEG_DIR=%LIBS_DIR%\ffmpeg

echo [1/2] Downloading FFmpeg...
if exist "%FFMPEG_DIR%" (
    echo   FFmpeg already exists, skipping.
) else (
    powershell -Command "Invoke-WebRequest -Uri '%FFMPEG_URL%' -OutFile '%FFMPEG_7Z%'" 2>&1
    if %errorlevel% neq 0 ( echo ERROR: FFmpeg download failed & pause & exit /b 1 )
    echo   Extracting...
    powershell -Command "Expand-Archive -LiteralPath '%FFMPEG_7Z%' -DestinationPath '%TMP_DIR%\ffmpeg_extracted' -Force" 2>&1
    for /d %%i in ("%TMP_DIR%\ffmpeg_extracted\*") do (
        move "%%i" "%FFMPEG_DIR%" > nul
        goto :ffmpeg_done
    )
    :ffmpeg_done
    echo   FFmpeg installed to libs\ffmpeg\
)

:: ── SoundTouch (source) ──
set SOUNDTOUCH_URL=https://gitlab.com/soundtouch/soundtouch/-/archive/2.3.3/soundtouch-2.3.3.tar.gz
set SOUNDTOUCH_TGZ=%TMP_DIR%\soundtouch.tgz
set SOUNDTOUCH_DIR=%LIBS_DIR%\SoundTouch

echo.
echo [2/2] Downloading SoundTouch 2.3.3...
if exist "%SOUNDTOUCH_DIR%" (
    echo   SoundTouch already exists, skipping.
) else (
    powershell -Command "Invoke-WebRequest -Uri '%SOUNDTOUCH_URL%' -OutFile '%SOUNDTOUCH_TGZ%'" 2>&1
    if %errorlevel% neq 0 ( echo ERROR: SoundTouch download failed & pause & exit /b 1 )
    echo   Extracting...
    :: Extract tar.gz via PowerShell
    powershell -Command "$tgz='%SOUNDTOUCH_TGZ%'; $out='%TMP_DIR%\soundtouch_extracted'; New-Item -ItemType Directory -Force -Path $out | Out-Null; tar -xzf $tgz -C $out" 2>&1
    for /d %%i in ("%TMP_DIR%\soundtouch_extracted\*") do (
        move "%%i" "%SOUNDTOUCH_DIR%" > nul
        goto :soundtouch_done
    )
    :soundtouch_done
    echo   SoundTouch installed to libs\SoundTouch\
)

:: Cleanup
if exist "%TMP_DIR%" rmdir /s /q "%TMP_DIR%"

echo.
echo ============================================
echo Dependencies ready.
echo.
echo FFmpeg:    %FFMPEG_DIR%\
echo SoundTouch: %SOUNDTOUCH_DIR%\
echo.
echo Next: run build.cmd to build the project.
echo ============================================
pause
