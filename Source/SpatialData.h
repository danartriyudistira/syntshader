#pragma once
#include <juce_core/juce_core.h>

#define MAX_SPATIAL_SOURCES 32
#define MAX_SPEAKERS 16
#define MAX_PROCESS_BUF_SIZE 4096
#define REVERB_BUF_SIZE 16384

struct SourceSlot
{
    float audioBuffer[MAX_PROCESS_BUF_SIZE];
    int   bufferSize = 0;
    float x = 0.0f, y = -200.0f, z = 100.0f;
    float volume = 1.0f;
    float occlusion = 0.0f;
    int   animMode = 0;
    float animRate = 0.5f;
    float animDepth = 0.5f;
    bool  orbitInvert = false;
    float animPhase = 0.0f;
    bool  hasAudio = false;
    bool  active = false;
    juce::uint32 sourceId = 0;
    char  sourceName[64] = {};
};

struct SpatialSpeakerSlot
{
    float x = 0.0f, y = 0.0f;
    float spl = 85.0f;
    int   outChannel = 0;
    bool  custom = false;
};

struct SpatialBusData
{
    SourceSlot sources[MAX_SPATIAL_SOURCES];
    juce::uint32 sourceCount = 0;
    juce::uint32 magic = 0x53504154;

    SpatialSpeakerSlot speakers[MAX_SPEAKERS];

    float roomWidth  = 600.0f;
    float roomDepth  = 500.0f;
    float roomHeight = 300.0f;
    float userX = 0.0f;
    float userY = -100.0f;
    float userZ = 170.0f;
    int   numSpeakers = 2;
    bool  hrtfEnabled = true;
    int   hrtfQuality = 2;
    float headRadius = 8.75f;
    float spl = 85.0f;
    bool  roomEffectEnabled = false;
    float reverbMix = 0.3f;
    float sourceSampleRate = 44100.0f;
};
