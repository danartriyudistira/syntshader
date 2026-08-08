cmake_minimum_required(VERSION 3.16)
cmake_policy(SET CMP0091 NEW)

project(SpatialVST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(SYNTETIKA_JUCE_LOCATION "${CMAKE_SOURCE_DIR}/../Syntetika Studio/libs/JUCE" CACHE STRING "Path to JUCE")
if(NOT EXISTS "${SYNTETIKA_JUCE_LOCATION}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${SYNTETIKA_JUCE_LOCATION}. Please set SYNTETIKA_JUCE_LOCATION to the JUCE library path.")
endif()

add_subdirectory("${SYNTETIKA_JUCE_LOCATION}" JUCE_BINARY_DIR)

# --- FFmpeg ---
set(FFMPEG_ROOT "${CMAKE_SOURCE_DIR}/libs/ffmpeg" CACHE STRING "Path to FFmpeg dev (with include/ and lib/)")
if(EXISTS "${FFMPEG_ROOT}/include")
    set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
    set(FFMPEG_LIB_DIR "${CMAKE_SOURCE_DIR}/libs/ffmpeg_libs")
endif()

# --- SoundTouch ---
set(SOUNDTOUCH_DIR "${CMAKE_SOURCE_DIR}/libs/SoundTouch")
if(EXISTS "${SOUNDTOUCH_DIR}/CMakeLists.txt")
    set(SOUNDTOUCH_DLLIMPORT "" CACHE STRING "SoundTouch DLL export macro")
    set(INTEGER_SAMPLES OFF CACHE BOOL "Use integer samples")
    set(SOUNDSTRETCH OFF CACHE BOOL "Build soundstretch")
    add_subdirectory("${SOUNDTOUCH_DIR}" SoundTouch_build)
endif()

add_compile_options(
    $<$<CXX_COMPILER_ID:MSVC>:/MP>
    $<$<CXX_COMPILER_ID:MSVC>:/EHsc>
    $<$<CXX_COMPILER_ID:MSVC>:/GR>
)

if(MSVC)
    add_compile_definitions(_USE_MATH_DEFINES NOMINMAX)
endif()

set(COMMON_SOURCES
    Source/SpatialData.h
    Source/SpatialIPC.h
    Source/SpatialIPC.cpp
)

# --- SpatialSourceVST ---
juce_add_plugin(SpatialSourceVST
    PRODUCT_NAME                   "Syntetika SpatialSource"
    COMPANY_NAME                   "Syntetika"
    PLUGIN_MANUFACTURER_CODE       Synt
    PLUGIN_CODE                    SpSr
    FORMATS                        VST3
    VST3_CATEGORIES                "Fx|Spatial"
    BUNDLE_ID                      com.syntetika.spatialsource
    IS_SYNTH                       FALSE
    NEEDS_MIDI_INPUT               FALSE
    NEEDS_MIDI_OUTPUT              FALSE
    AU_MAIN_TYPE                   kAudioUnitType_Effect
    EDITOR_WANTS_KEYBOARD_FOCUS    FALSE
    COPY_PLUGIN_AFTER_BUILD        FALSE
)

target_sources(SpatialSourceVST PRIVATE
    ${COMMON_SOURCES}
    Source/SpatialSourceVST.h
    Source/SpatialSourceVST.cpp
    Source/SpatialSourceEditor.h
    Source/SpatialSourceEditor.cpp
)

target_link_libraries(SpatialSourceVST PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
)

target_compile_definitions(SpatialSourceVST PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# --- SpatialRenderVST ---
juce_add_plugin(SpatialRenderVST
    PRODUCT_NAME                   "Syntetika SpatialRender"
    COMPANY_NAME                   "Syntetika"
    PLUGIN_MANUFACTURER_CODE       Synt
    PLUGIN_CODE                    SpRd
    FORMATS                        VST3
    VST3_CATEGORIES                "Fx|Spatial"
    BUNDLE_ID                      com.syntetika.spatialrender
    IS_SYNTH                       FALSE
    NEEDS_MIDI_INPUT               FALSE
    NEEDS_MIDI_OUTPUT              FALSE
    AU_MAIN_TYPE                   kAudioUnitType_Effect
    EDITOR_WANTS_KEYBOARD_FOCUS    FALSE
    COPY_PLUGIN_AFTER_BUILD        FALSE
)

target_sources(SpatialRenderVST PRIVATE
    ${COMMON_SOURCES}
    Source/SpatialRenderVST.h
    Source/SpatialRenderVST.cpp
    Source/SpatialRenderEditor.h
    Source/SpatialRenderEditor.cpp
)

target_link_libraries(SpatialRenderVST PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
)

target_compile_definitions(SpatialRenderVST PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# --- SpatialSpeakerBridge (Standalone) ---
juce_add_gui_app(SpatialSpeakerBridge
    PRODUCT_NAME "Syntetika SpeakerBridge"
    COMPANY_NAME "Syntetika"
    BUNDLE_ID    com.syntetika.spatialbridge
)

target_sources(SpatialSpeakerBridge PRIVATE
    ${COMMON_SOURCES}
    Source/SpatialSpeakerBridge.h
    Source/SpatialSpeakerBridge.cpp
    Source/SpatialBridgeEditor.h
    Source/SpatialBridgeEditor.cpp
)

target_link_libraries(SpatialSpeakerBridge PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_devices
    juce::juce_gui_basics
)

# --- VideoSyncVST ---
if(FFMPEG_INCLUDE_DIR AND FFMPEG_LIB_DIR AND TARGET SoundTouch)
    juce_add_plugin(VideoSyncVST
        PRODUCT_NAME                   "Syntetika VideoSync"
        COMPANY_NAME                   "Syntetika"
        PLUGIN_MANUFACTURER_CODE       Synt
        PLUGIN_CODE                    ViSy
        FORMATS                        VST3
        VST3_CATEGORIES                "Fx|Spatial"
        BUNDLE_ID                      com.syntetika.videosync
        IS_SYNTH                       FALSE
        NEEDS_MIDI_INPUT               FALSE
        NEEDS_MIDI_OUTPUT              FALSE
        AU_MAIN_TYPE                   kAudioUnitType_Effect
        EDITOR_WANTS_KEYBOARD_FOCUS    FALSE
        COPY_PLUGIN_AFTER_BUILD        FALSE
    )

    target_sources(VideoSyncVST PRIVATE
        Source/VideoSyncVST.h
        Source/VideoSyncVST.cpp
        Source/VideoSyncEditor.h
        Source/VideoSyncEditor.cpp
        Source/VideoDecoder.h
        Source/VideoDecoder.cpp
        Source/VideoWarp.h
        Source/VideoWarp.cpp
        Source/FFmpegLoader.h
        Source/FFmpegLoader.cpp
    )

    target_include_directories(VideoSyncVST PRIVATE
        ${FFMPEG_INCLUDE_DIR}
        ${SOUNDTOUCH_DIR}/include
    )

    target_link_directories(VideoSyncVST PRIVATE "${FFMPEG_LIB_DIR}")
    target_link_directories(VideoSyncVST_VST3 PRIVATE "${FFMPEG_LIB_DIR}")

    target_link_libraries(VideoSyncVST PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        SoundTouch
    )

    target_compile_definitions(VideoSyncVST PRIVATE
        JUCE_VST3_CAN_REPLACE_VST2=0
        FFMPEG_DYNAMIC
    )

    if(MSVC)
        target_compile_options(VideoSyncVST PRIVATE /bigobj)
    endif()
else()
    message(WARNING "VideoSyncVST skipped: FFmpeg or SoundTouch not found. Run setup_deps.cmd first.")
endif()
