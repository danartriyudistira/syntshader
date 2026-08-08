#pragma once
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "SpatialIPC.h"

class SpatialBridgeEditor;

struct SpeakerPatch
{
    bool enabled = true;
    int  asioChannel = 0;
    float volume = 0.0f;
};

class SpeakerBridgeAudioCallback : public juce::AudioIODeviceCallback
{
public:
    SpeakerBridgeAudioCallback();

    void audioDeviceIOCallbackWithContext(
        const float* const* inputChannelData,
        int numInputChannels,
        float* const* outputChannelData,
        int numOutputChannels,
        int numSamples,
        const juce::AudioIODeviceCallbackContext& context) override;

    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    int getActiveSourceCount() const { return mActiveSourceCount; }
    float getPeakLevel(int ch) const { return ch >= 0 && ch < 16 ? mPeakLevels[ch] : 0.0f; }

    SpeakerPatch mPatches[16];

private:
    void rebuildSpeakers(float roomW, float roomD, int numSpk);
    static float softLimit(float x, float knee);

    static constexpr int kMaxSpeakers = 16;
    static constexpr int kMaxBlockSize = 4096;

    std::vector<juce::Point<float>> mSpeakerPositions;
    std::vector<float> mSpeakerSPL;

    float mLocalAnimPhases[32] = {};
    float mSampleRate = 44100.0f;

    float mSpeakerSignals[16][kMaxBlockSize] = {};
    float mPeakLevels[16] = {};

    int mActiveSourceCount = 0;
};

class SpatialSpeakerBridgeApp : public juce::JUCEApplication
{
public:
    SpatialSpeakerBridgeApp();

    const juce::String getApplicationName() override       { return "Syntetika SpeakerBridge"; }
    const juce::String getApplicationVersion() override    { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override              { return true; }

    void initialise(const juce::String& commandLine) override;
    void shutdown() override;
    void systemRequestedQuit() override;

    juce::AudioDeviceManager& getDeviceManager() { return mDeviceManager; }
    SpeakerBridgeAudioCallback& getCallback()    { return mAudioCallback; }

    void saveConfig();
    void loadConfig();

    SpeakerPatch& getPatch(int idx) { return mAudioCallback.mPatches[idx]; }

private:
    static constexpr const char* kConfigFile = "SpatialBridgeConfig.xml";

    juce::AudioDeviceManager mDeviceManager;
    SpeakerBridgeAudioCallback mAudioCallback;
    std::unique_ptr<juce::ApplicationProperties> mAppProperties;

    juce::File getConfigFile() const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialSpeakerBridgeApp)
};
