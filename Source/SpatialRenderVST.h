#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SpatialIPC.h"

class SpatialRenderVST : public juce::AudioProcessor
{
public:
    SpatialRenderVST();
    ~SpatialRenderVST() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SpatialRender"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return mAPVTS; }
    int getNumOutChannels() const { return mLastNumOutChannels; }

    static constexpr int kMaxSpeakers = 16;
    static constexpr int kMaxOutChannels = 18; // 2 binaural + 16 speakers

private:
    void rebuildSpeakers();
    static float softLimit(float x, float knee);
    int computeActiveSpeakerOutputs() const;

    juce::AudioProcessorValueTreeState mAPVTS;
    float mSampleRate = 44100.0f;

    std::atomic<float>* mRoomWParam = nullptr;
    std::atomic<float>* mRoomDParam = nullptr;
    std::atomic<float>* mRoomHParam = nullptr;
    std::atomic<float>* mUserXParam = nullptr;
    std::atomic<float>* mUserYParam = nullptr;
    std::atomic<float>* mUserZParam = nullptr;
    std::atomic<float>* mNumSpkParam = nullptr;
    std::atomic<float>* mSPLParam = nullptr;
    std::atomic<float>* mHRTFEnabledParam = nullptr;
    std::atomic<float>* mHRTFQualityParam = nullptr;
    std::atomic<float>* mHeadRadiusParam = nullptr;
    std::atomic<float>* mRoomFxParam = nullptr;
    std::atomic<float>* mReverbMixParam = nullptr;
    std::atomic<float>* mSpeakerChParams[kMaxSpeakers] = {};

    std::vector<juce::Point<float>> mSpeakerPositions;
    std::vector<float> mSpeakerSPL;
    int mSpeakerChannels[kMaxSpeakers] = {};
    int mNumSpeakers = 2;
    int mLastNumOutChannels = 2;

    static constexpr int kCombL1 = 1323;
    static constexpr int kCombL2 = 1500;
    static constexpr int kCombR1 = 1411;
    static constexpr int kCombR2 = 1600;
    static constexpr int kApL = 347;
    static constexpr int kApR = 389;
    static constexpr float kApGain = 0.5f;

    float mCombL1Buf[REVERB_BUF_SIZE]{};
    float mCombL2Buf[REVERB_BUF_SIZE]{};
    float mCombR1Buf[REVERB_BUF_SIZE]{};
    float mCombR2Buf[REVERB_BUF_SIZE]{};
    float mApLBuf[REVERB_BUF_SIZE]{};
    float mApRBuf[REVERB_BUF_SIZE]{};
    int mReverbIdx = 0;

    struct HRTFState
    {
        float delayLineL[256]{};
        float delayLineR[256]{};
        int   delayWritePos = 0;
    };
    HRTFState mHRTFStates[MAX_SPATIAL_SOURCES];
    float mSpeakerSignals[kMaxSpeakers][MAX_PROCESS_BUF_SIZE] = {};
    float mDirectOutL[MAX_PROCESS_BUF_SIZE] = {};
    float mDirectOutR[MAX_PROCESS_BUF_SIZE] = {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialRenderVST)
};
