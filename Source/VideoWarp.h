#pragma once
#include <SoundTouch.h>
#include <juce_core/juce_core.h>
#include <vector>

struct WarpSettings
{
    float originalBPM = 120.0f;
    int   warpMode = 4; // 0=RePitch, 1=Beats, 2=Tones, 3=Texture, 4=Complex
    int   sampleRate = 44100;
    int   numChannels = 2;
};

class VideoWarp
{
public:
    VideoWarp();
    ~VideoWarp();

    void prepare(const WarpSettings& settings);
    void reset();

    void setHostBPM(double bpm);
    double getStretchRatio() const;

    int processAudio(const float* input, int numSamples, float* output, int maxOutSamples);

    double mapVideoTimeToSource(double videoTimeSeconds, double loopStart, double loopEnd, double videoDuration);
    double getVideoStretchRatio() const { return m_stretchRatio; }
    bool isRePitch() const { return m_warpMode == 0; }

    int getWarpmode() const { return m_warpMode; }
    void setWarpMode(int mode);

private:
    soundtouch::SoundTouch m_soundTouch;
    WarpSettings m_settings;
    double m_stretchRatio = 1.0;
    int m_warpMode = 4;
    int m_sampleRate = 44100;
    int m_numChannels = 2;
    double m_lastHostBPM = 120.0;

    std::vector<float> m_tempBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoWarp)
};
