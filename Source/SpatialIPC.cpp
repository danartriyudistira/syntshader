#include "SpatialIPC.h"
#include <cstring>

#ifdef _WIN32
#include <windows.h>
#endif

SpatialBus& SpatialBus::Instance()
{
    static SpatialBus bus;
    return bus;
}

SpatialBus::SpatialBus()
{
    mLock = new juce::InterProcessLock(kMutexName);

#ifdef _WIN32
    mFileHandle = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0,
        (DWORD)kSharedMemSize,
        kSharedMemName);

    if (mFileHandle)
    {
        mMapHandle = MapViewOfFile(mFileHandle, FILE_MAP_ALL_ACCESS, 0, 0, kSharedMemSize);
        if (mMapHandle)
        {
            mData = (SpatialBusData*)mMapHandle;

            if (GetLastError() != ERROR_ALREADY_EXISTS)
            {
                std::memset(mData, 0, sizeof(SpatialBusData));
                mData->magic = 0x53504154;
                mData->roomWidth = 600.0f;
                mData->roomDepth = 500.0f;
                mData->roomHeight = 300.0f;
                mData->userX = 0.0f;
                mData->userY = -100.0f;
                mData->userZ = 170.0f;
                mData->numSpeakers = 2;
                mData->hrtfEnabled = true;
                mData->hrtfQuality = 2;
                mData->headRadius = 8.75f;
                mData->spl = 85.0f;
            }
        }
    }

    if (!mData)
    {
        mFileHandle = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, kSharedMemName);
        if (mFileHandle)
        {
            mMapHandle = MapViewOfFile(mFileHandle, FILE_MAP_ALL_ACCESS, 0, 0, kSharedMemSize);
            mData = (SpatialBusData*)mMapHandle;
        }
    }
#else
    static SpatialBusData fallbackData;
    std::memset(&fallbackData, 0, sizeof(fallbackData));
    fallbackData.magic = 0x53504154;
    fallbackData.roomWidth = 600.0f;
    fallbackData.roomDepth = 500.0f;
    fallbackData.roomHeight = 300.0f;
    fallbackData.userX = 0.0f;
    fallbackData.userY = -100.0f;
    fallbackData.userZ = 170.0f;
    fallbackData.numSpeakers = 2;
    fallbackData.hrtfEnabled = true;
    fallbackData.hrtfQuality = 2;
    fallbackData.headRadius = 8.75f;
    fallbackData.spl = 85.0f;
    mData = &fallbackData;
#endif
}

SpatialBus::~SpatialBus()
{
    delete mLock;
#ifdef _WIN32
    if (mMapHandle) UnmapViewOfFile(mMapHandle);
    if (mFileHandle) CloseHandle(mFileHandle);
#endif
}

juce::uint32 SpatialBus::RegisterSource(const char* name)
{
    if (!mData) return 0;
    mLock->enter();
    for (int i = 0; i < MAX_SPATIAL_SOURCES; ++i)
    {
        if (!mData->sources[i].active)
        {
            std::memset(&mData->sources[i], 0, sizeof(SourceSlot));
            mData->sources[i].active = true;
            mData->sources[i].sourceId = (juce::uint32)(i + 1);
            mData->sources[i].volume = 1.0f;
            mData->sources[i].x = 0.0f;
            mData->sources[i].y = -200.0f;
            mData->sources[i].z = 100.0f;
            mData->sources[i].animRate = 0.5f;
            mData->sources[i].animDepth = 0.5f;
            if (name && name[0])
            {
                juce::String n(name);
                n.copyToUTF8(mData->sources[i].sourceName, 63);
            }
            mData->sourceCount++;
            mLock->exit();
            return mData->sources[i].sourceId;
        }
    }
    mLock->exit();
    return 0;
}

void SpatialBus::UnregisterSource(juce::uint32 sourceId)
{
    if (!mData) return;
    mLock->enter();
    for (int i = 0; i < MAX_SPATIAL_SOURCES; ++i)
    {
        if (mData->sources[i].active && mData->sources[i].sourceId == sourceId)
        {
            mData->sources[i].active = false;
            mData->sources[i].hasAudio = false;
            if (mData->sourceCount > 0)
                mData->sourceCount--;
            break;
        }
    }
    mLock->exit();
}

bool SpatialBus::WriteSourceAudio(juce::uint32 sourceId,
                                   const float* audio, int numSamples,
                                   float x, float y, float z,
                                   float volume, float occlusion,
                                   int animMode, float animRate, float animDepth,
                                   bool orbitInvert)
{
    if (!mData) return false;
    mLock->enter();
    for (int i = 0; i < MAX_SPATIAL_SOURCES; ++i)
    {
        if (mData->sources[i].active && mData->sources[i].sourceId == sourceId)
        {
            auto& s = mData->sources[i];
            int copySize = juce::jmin(numSamples, MAX_PROCESS_BUF_SIZE);
            std::memcpy(s.audioBuffer, audio, copySize * sizeof(float));
            s.bufferSize = copySize;
            s.x = x;
            s.y = y;
            s.z = z;
            s.volume = volume;
            s.occlusion = occlusion;
            s.animMode = animMode;
            s.animRate = animRate;
            s.animDepth = animDepth;
            s.orbitInvert = orbitInvert;
            s.hasAudio = true;
            mLock->exit();
            return true;
        }
    }
    mLock->exit();
    return false;
}

int SpatialBus::GetSourceCount() const
{
    if (!mData) return 0;
    return (int)mData->sourceCount;
}

const SourceSlot* SpatialBus::GetSourceSlots() const
{
    return mData ? mData->sources : nullptr;
}

SourceSlot* SpatialBus::GetSourceSlots()
{
    return mData ? mData->sources : nullptr;
}

void SpatialBus::SetRenderParams(float roomW, float roomD, float roomH,
                                  float ux, float uy, float uz,
                                  int numSpk, bool hrtf, int hrtfQ,
                                  float headR, float splVal,
                                  bool roomFx, float revMix)
{
    if (!mData) return;
    mLock->enter();
    mData->roomWidth  = roomW;
    mData->roomDepth  = roomD;
    mData->roomHeight = roomH;
    mData->userX = ux;
    mData->userY = uy;
    mData->userZ = uz;
    mData->numSpeakers = juce::jlimit(2, MAX_SPEAKERS, numSpk);
    mData->hrtfEnabled = hrtf;
    mData->hrtfQuality = juce::jlimit(0, 2, hrtfQ);
    mData->headRadius = juce::jlimit(5.0f, 15.0f, headR);
    mData->spl = juce::jlimit(70.0f, 100.0f, splVal);
    mData->roomEffectEnabled = roomFx;
    mData->reverbMix = juce::jlimit(0.0f, 1.0f, revMix);
    mLock->exit();
}

void SpatialBus::SetSourceSampleRate(float sr)
{
    if (!mData) return;
    mLock->enter();
    mData->sourceSampleRate = sr;
    mLock->exit();
}
