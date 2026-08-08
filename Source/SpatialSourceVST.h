#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "SpatialIPC.h"

class SpatialSourceVST : public juce::AudioProcessor
{
public:
    SpatialSourceVST();
    ~SpatialSourceVST() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SpatialSource"; }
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

private:
    juce::AudioProcessorValueTreeState mAPVTS;
    juce::uint32 mSourceId = 0;

    std::atomic<float>* mXParam = nullptr;
    std::atomic<float>* mYParam = nullptr;
    std::atomic<float>* mZParam = nullptr;
    std::atomic<float>* mVolumeParam = nullptr;
    std::atomic<float>* mOcclusionParam = nullptr;
    std::atomic<float>* mAnimModeParam = nullptr;
    std::atomic<float>* mAnimRateParam = nullptr;
    std::atomic<float>* mAnimDepthParam = nullptr;
    std::atomic<float>* mOrbitInvertParam = nullptr;
    std::atomic<float>* mColorHueParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialSourceVST)
};
