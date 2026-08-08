#pragma once
#include "SpatialData.h"
#include <juce_core/juce_core.h>

class SpatialBus
{
public:
    static SpatialBus& Instance();

    SpatialBus(const SpatialBus&) = delete;
    SpatialBus& operator=(const SpatialBus&) = delete;

    juce::uint32 RegisterSource(const char* name);
    void UnregisterSource(juce::uint32 sourceId);
    bool WriteSourceAudio(juce::uint32 sourceId,
                          const float* audio, int numSamples,
                          float x, float y, float z,
                          float volume, float occlusion,
                          int animMode, float animRate, float animDepth,
                          bool orbitInvert);

    int GetSourceCount() const;
    const SourceSlot* GetSourceSlots() const;
    SourceSlot* GetSourceSlots();

    void SetRenderParams(float roomW, float roomD, float roomH,
                         float ux, float uy, float uz,
                         int numSpk, bool hrtf, int hrtfQ,
                         float headR, float splVal,
                         bool roomFx, float revMix);

    void SetSourceSampleRate(float sr);

    SpatialBusData& GetData() { return *mData; }
    SpatialBusData* GetDataPtr() { return mData; }

private:
    SpatialBus();
    ~SpatialBus();

    static constexpr const char* kSharedMemName = "Syntetika_SpatialBus_Memory";
    static constexpr const char* kMutexName     = "Syntetika_SpatialBus_Mutex";
    static constexpr size_t kSharedMemSize = sizeof(SpatialBusData) + 4096;

    SpatialBusData* mData = nullptr;
    void* mMapHandle = nullptr;
#ifdef _WIN32
    void* mFileHandle = nullptr;
#endif
    juce::InterProcessLock* mLock = nullptr;
};
