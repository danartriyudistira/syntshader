# VideoSyncVST - Session Summary

## Project Status
**VST3 builds & loads in Ableton. LOAD VIDEO dialog appears. But crash when loading video file (Ableton closes).**

Last fix: Added `__try/__except` SEH guards + error alerts. Needs testing.

---

## Build Instructions
```cmd
# First time: download dependencies
setup_deps.cmd

# Build everything
build.cmd
```

Output: `build\VideoSyncVST_artefacts\Release\VST3\Syntetika VideoSync.vst3\`

Install: copy that folder to `C:\Program Files\Common Files\VST3\`

---

## File Structure (new files)
```
Source/
├── VideoSyncVST.h / .cpp       → AudioProcessor (transport sync, processBlock)
├── VideoSyncEditor.h / .cpp    → Editor UI + video preview (640x520)
├── VideoDecoder.h / .cpp        → FFmpeg wrapper (demux, decode audio+video)
├── VideoWarp.h / .cpp           → SoundTouch time-stretch + frame sync
├── FFmpegLoader.h / .cpp        → Runtime dynamic loading of FFmpeg DLLs

libs/
├── ffmpeg/                      → FFmpeg headers + DLLs (from BtbN GitHub)
├── ffmpeg_libs/                 → .lib import files (flat path for linker)
├── SoundTouch/                  → SoundTouch source (from Codeberg)

setup_deps.cmd                   → Download FFmpeg + SoundTouch
build.cmd                        → Build all targets + copy FFmpeg DLLs
```

---

## Key Architecture Decisions

### 1. FFmpeg Dynamic Loading (NOT static linking)
**Problem:** Windows `LoadLibrary` searches for DLLs in Ableton.exe directory, not plugin directory.

**Solution:** `FFMPEG_DYNAMIC` (defined in CMakeLists.txt). FFmpeg DLLs loaded manually via `LoadLibraryW()` with full path from `createPluginFilter()`. All 32 FFmpeg functions resolved via `GetProcAddress` and called through function pointers. Macros in `FFmpegLoader.h` redirect all calls transparently (e.g. `avformat_open_input → (*pfn_avformat_open_input)`).

**No FFmpeg .lib links needed.** VST3 binary has zero FFmpeg import dependencies.

### 2. SoundTouch (STATIC linking)
SoundTouch linked statically. No DLL needed. `/DELAYLOAD` not required.

### 3. CMake Quirks
- `target_link_directories` doesn't propagate from `VideoSyncVST` → `VideoSyncVST_VST3`. Use `target_link_directories(VideoSyncVST_VST3 ...)` explicitly.
- FFmpeg `.lib` path: copied to `libs/ffmpeg_libs/` (flat dir, no spaces) to avoid cmd.exe `)` parsing bug.
- `SoundTouch/CMakeLists.txt` patched: `cmake_minimum_required(VERSION 3.1)` → `3.16`.

### 4. JUCE 7.0.12 API Differences
- `Optional<T>::getValue()` → use `operator*()` instead
- `Optional<T>::value_or()` → doesn't exist → use `hasValue()` + `*opt`
- `AudioPlayHead::getIsPlaying()` → returns `bool` directly (not `Optional<bool>`)
- `FileChooser::browseForFileToOpen()` → under `#if JUCE_MODAL_LOOPS_PERMITTED` (disabled for VST3). Use `launchAsync()`.
- `FileChooser::launchAsync()` → object MUST be heap-allocated (local var destroyed before dialog appears)

---

## Current Issue: Crash on Video Load (UNRESOLVED)

### What happens:
1. Plugin loads in Ableton ✓
2. Click LOAD VIDEO → file browser appears ✓  
3. Select video file → **Ableton closes/crashes** ✗

### Defenses tried but still crash:
- `__try/__except` in `VideoDecoder::open()` — crash bypasses this (no alert)
- `__try/__except` in `VideoDecoder::close()`
- `IsFFmpegLoaded()` check in `VideoDecoder::open()`
- `try/catch` + alert in `VideoSyncVST::loadVideoFile()`

### Why SEH guards might not work:
- `__try/__except` doesn't need `/EHa`, but the crash might be **stack corruption** (e.g. calling convention mismatch) which bypasses SEH entirely
- Crash might be in `createPluginFilter()` during FFmpeg DLL loading (before any guard)
- Crash might be in the `VideoPreviewComponent::timerCallback()` which calls `decodeVideoFrameAt()` → not guarded

### NEXT STEPS (prioritized):
1. **Verify FFmpeg DLLs are actually loaded:** Add a `juce::AlertWindow` immediately after `LoadFFmpegFromDir()` in `createPluginFilter()` to confirm FFmpeg loaded successfully before plugin appears
2. **Guard all FFmpeg entry points with `__try/__except`:**
   - `decodeAudio()` (called from audio thread)
   - `decodeVideoFrameAt()` (called from timer/GUI thread)
   - `seek()` 
   - `decodeAudioPacket()`
3. **Test with a known-good tiny MP4 file** to rule out file-specific FFmpeg bugs
4. **Consider calling-convention mismatch:** Verify FFmpeg function pointer typedefs match the DLL's actual signatures
5. **Try with Ableton transport STOPPED** (no audio thread running) → if no crash, it's a thread safety issue

### Diagnostic: Test VST3 binary loading
```powershell
# Test if VST3 loads without Ableton (from project dir):
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class NT2 {
    [DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)]
    public static extern IntPtr LoadLibraryW(string lp);
    [DllImport("kernel32", SetLastError=true)]
    public static extern uint GetLastError();
}
"@
$bin = "build\VideoSyncVST_artefacts\Release\VST3\Syntetika VideoSync.vst3\Contents\x86_64-win\Syntetika VideoSync.vst3"
$h = [NT2]::LoadLibraryW($bin)
if ($h -eq [IntPtr]::Zero) { Write-Host "FAIL: 0x$([Convert]::ToString([NT2]::GetLastError(),16))" }
else { Write-Host "LOAD OK" }
```

---

## Plugin Features
| Feature | Detail |
|---------|--------|
| Video formats | mp4, mov, avi, mkv, webm, flv, wmv |
| Audio | Video audio → DAW output |
| Transport sync | Follows Ableton playhead position |
| Loop | Like Session View clip loop |
| Warp modes | Re-Pitch, Beats, Tones, Texture, Complex (SoundTouch) |
| Video preview | 30fps in plugin window |
| Parameters | Loop Start/End, Original BPM, Warp Mode, Volume, Opacity, Loop toggle |

## Parameters (AudioProcessorValueTreeState)
- `filePath`, `loopStart`, `loopEnd`, `origBPM`, `warpMode`, `volume`, `opacity`, `loopEnabled`
