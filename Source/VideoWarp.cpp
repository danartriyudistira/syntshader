#include "VideoWarp.h"
#include <juce_audio_basics/juce_audio_basics.h>

VideoWarp::VideoWarp() {}
VideoWarp::~VideoWarp() {}

void VideoWarp::prepare(const WarpSettings& settings)
{
    m_settings = settings;
    m_warpMode = settings.warpMode;
    m_sampleRate = settings.sampleRate;
    m_numChannels = settings.numChannels;
    m_stretchRatio = 1.0;
    m_lastHostBPM = settings.originalBPM;

    m_tempBuffer.clear();
    m_tempBuffer.reserve(4096);

    m_soundTouch.setSampleRate(m_sampleRate);
    m_soundTouch.setChannels(m_numChannels);
    m_soundTouch.setSetting(SETTING_USE_QUICKSEEK, 1);
    m_soundTouch.setSetting(SETTING_USE_AA_FILTER, 1);
    m_soundTouch.setTempo(0.0);
    setWarpMode(m_warpMode);
}

void VideoWarp::reset()
{
    m_soundTouch.clear();
    m_stretchRatio = 1.0;
    m_soundTouch.setTempo(0.0);
    m_lastHostBPM = m_settings.originalBPM;
}

void VideoWarp::setHostBPM(double bpm)
{
    if (m_warpMode == 0)
    {
        // Re-Pitch: no time stretching, playback rate changes
        m_stretchRatio = (bpm > 0.0) ? m_settings.originalBPM / bpm : 1.0;
        m_soundTouch.setTempo(0.0);
    }
    else
    {
        // Time-stretch: tempo change compensates BPM difference
        if (bpm > 0.0 && m_settings.originalBPM > 0.0)
        {
            // e.g. orig=120, host=100 → we need to slow down
            // SoundTouch tempo: positive = faster, negative = slower
            // To slow to 100 from 120: tempo = (100/120 - 1) * 100 = -16.67
            double tempo = ((bpm / m_settings.originalBPM) - 1.0) * 100.0;
            m_soundTouch.setTempo((float)tempo);
            m_stretchRatio = m_settings.originalBPM / bpm;
        }
        else
        {
            m_soundTouch.setTempo(0.0);
            m_stretchRatio = 1.0;
        }
    }
    m_lastHostBPM = bpm;
}

double VideoWarp::getStretchRatio() const
{
    return m_stretchRatio;
}

int VideoWarp::processAudio(const float* input, int numSamples, float* output, int maxOutSamples)
{
    if (m_warpMode == 0)
    {
        // Re-Pitch: pass through (sample rate conversion handles pitch)
        int toCopy = juce::jmin(numSamples * m_numChannels, maxOutSamples);
        juce::FloatVectorOperations::copy(output, input, toCopy);
        return numSamples;
    }

    m_soundTouch.putSamples(input, numSamples);

    int totalOut = 0;
    int remaining = maxOutSamples / m_numChannels;

    while (totalOut < remaining)
    {
        int received = (int)m_soundTouch.receiveSamples(output + totalOut * m_numChannels,
            (uint32_t)(remaining - totalOut));
        if (received <= 0) break;
        totalOut += received;
    }

    return totalOut;
}

void VideoWarp::setWarpMode(int mode)
{
    m_warpMode = mode;

    switch (mode)
    {
    case 0: // RePitch
        m_soundTouch.setSetting(SETTING_SEQUENCE_MS, 0);
        m_soundTouch.setTempo(0.0);
        break;
    case 1: // Beats
        m_soundTouch.setSetting(SETTING_SEQUENCE_MS, 30);
        m_soundTouch.setSetting(SETTING_SEEKWINDOW_MS, 8);
        break;
    case 2: // Tones
        m_soundTouch.setSetting(SETTING_SEQUENCE_MS, 50);
        m_soundTouch.setSetting(SETTING_SEEKWINDOW_MS, 12);
        break;
    case 3: // Texture
        m_soundTouch.setSetting(SETTING_SEQUENCE_MS, 75);
        m_soundTouch.setSetting(SETTING_SEEKWINDOW_MS, 18);
        break;
    case 4: // Complex
    default:
        m_soundTouch.setSetting(SETTING_SEQUENCE_MS, 100);
        m_soundTouch.setSetting(SETTING_SEEKWINDOW_MS, 25);
        break;
    }

    setHostBPM(m_lastHostBPM);
}

double VideoWarp::mapVideoTimeToSource(double videoTimeSeconds, double loopStart, double loopEnd, double videoDuration)
{
    juce::ignoreUnused(videoDuration);

    double loopLen = loopEnd - loopStart;
    if (loopLen <= 0.0) return videoTimeSeconds;

    // When not warping (Re-Pitch), video also plays at stretch ratio
    double srcTime = videoTimeSeconds * m_stretchRatio;

    // Wrap within loop
    double normalized = std::fmod(srcTime, loopLen);
    if (normalized < 0.0) normalized += loopLen;

    return loopStart + normalized;
}
