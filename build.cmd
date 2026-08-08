@echo off
title Syntetika Spatial VST - Build (Release)
setlocal

set BUILD_DIR=%~dp0build
set EXE_DIR=%BUILD_DIR%\SpatialSourceVST_artefacts\Release\VST3
set RENDER_DIR=%BUILD_DIR%\SpatialRenderVST_artefacts\Release\VST3
set VIDEO_DIR=%BUILD_DIR%\VideoSyncVST_artefacts\Release\VST3
set FFMPEG_DLL_DIR=%~dp0libs\ffmpeg\bin

call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 > nul
if %errorlevel% neq 0 ( echo ERROR: VS dev env & pause & exit /b 1 )

echo Configuring CMake...
cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -S "%~dp0." -B "%BUILD_DIR%"
if %errorlevel% neq 0 ( echo ERROR: CMake configure & pause & exit /b 1 )

echo Copying FFmpeg DLLs to build dir (needed by juce_vst3_helper)...
copy /Y "%FFMPEG_DLL_DIR%\avformat-63.dll" "%BUILD_DIR%\" > nul
copy /Y "%FFMPEG_DLL_DIR%\avcodec-63.dll"  "%BUILD_DIR%\" > nul
copy /Y "%FFMPEG_DLL_DIR%\avutil-61.dll"   "%BUILD_DIR%\" > nul
copy /Y "%FFMPEG_DLL_DIR%\swscale-10.dll"  "%BUILD_DIR%\" > nul
copy /Y "%FFMPEG_DLL_DIR%\swresample-7.dll" "%BUILD_DIR%\" > nul

echo Building SpatialSourceVST...
cd /d "%BUILD_DIR%"
ninja SpatialSourceVST_VST3
if %errorlevel% neq 0 ( echo ERROR: Build SpatialSourceVST failed & pause & exit /b 1 )

echo Building SpatialRenderVST...
ninja SpatialRenderVST_VST3
if %errorlevel% neq 0 ( echo ERROR: Build SpatialRenderVST failed & pause & exit /b 1 )

echo Building SpatialSpeakerBridge...
ninja SpatialSpeakerBridge
if %errorlevel% neq 0 ( echo ERROR: Build SpatialSpeakerBridge failed & pause & exit /b 1 )

echo Building VideoSyncVST...
ninja VideoSyncVST_VST3
if %errorlevel% neq 0 ( echo WARNING: Build VideoSyncVST failed (may need setup_deps.cmd) ) else (
    echo Copying FFmpeg DLLs...
    copy /Y "%FFMPEG_DLL_DIR%\avformat-63.dll" "%VIDEO_DIR%\Syntetika VideoSync.vst3\Contents\x86_64-win\" > nul
    copy /Y "%FFMPEG_DLL_DIR%\avcodec-63.dll"  "%VIDEO_DIR%\Syntetika VideoSync.vst3\Contents\x86_64-win\" > nul
    copy /Y "%FFMPEG_DLL_DIR%\avutil-61.dll"   "%VIDEO_DIR%\Syntetika VideoSync.vst3\Contents\x86_64-win\" > nul
    copy /Y "%FFMPEG_DLL_DIR%\swscale-10.dll"  "%VIDEO_DIR%\Syntetika VideoSync.vst3\Contents\x86_64-win\" > nul
    copy /Y "%FFMPEG_DLL_DIR%\swresample-7.dll" "%VIDEO_DIR%\Syntetika VideoSync.vst3\Contents\x86_64-win\" > nul
)

echo.
echo ========================================
echo Build successful!
echo SpatialSource VST3: "%EXE_DIR%\SpatialSourceVST.vst3"
echo SpatialRender VST3: "%RENDER_DIR%\SpatialRenderVST.vst3"
echo SpatialSpeakerBridge: "%BUILD_DIR%\SpatialSpeakerBridge_artefacts\Release\SpatialSpeakerBridge.exe"
echo VideoSync VST3: "%BUILD_DIR%\VideoSyncVST_artefacts\Release\VST3\VideoSyncVST.vst3"
echo.
echo To install VST3s: copy both .vst3 folders to:
echo   C:\Program Files\Common Files\VST3\
echo.
echo Workflow:
echo   1. Add SpatialSourceVST on each track in DAW
echo   2. Add SpatialRenderVST on the master bus (binaural monitoring)
echo   3. Launch SpatialSpeakerBridge.exe for direct ASIO speaker routing
echo   4. Add VideoSyncVST on any track + load a video for synced playback
echo   5. Start playback to hear spatial audio on headphones + speakers
echo ========================================

pause
