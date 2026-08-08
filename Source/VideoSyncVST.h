#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "VideoDecoder.h"
#include "VideoWarp.h"

class VideoSyncVST : public juce::AudioProcessor
{
public:
    VideoSyncVST();
    ~VideoSyncVST() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VideoSync"; }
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

    VideoDecoder& getDecoder() { return mDecoder; }
    const VideoInfo& getVideoInfo() const { return mVideoInfo; }
    bool hasVideo() const { return mHasVideo.load(); }
    bool hasAudio() const { return mHasAudio.load(); }

    double getCurrentVideoTime() const { return mCurrentVideoTime.load(); }
    double getWarpedVideoTime() const { return mWarpedVideoTime.load(); }

    void loadVideoFile(const juce::String& path);

private:
    juce::AudioProcessorValueTreeState mAPVTS;
    VideoDecoder mDecoder;
    VideoWarp mWarp;
    VideoInfo mVideoInfo;

    std::atomic<float>* mFilePathParam = nullptr;
    std::atomic<float>* mLoopStartParam = nullptr;
    std::atomic<float>* mLoopEndParam = nullptr;
    std::atomic<float>* mOrigBPMParam = nullptr;
    std::atomic<float>* mWarpModeParam = nullptr;
    std::atomic<float>* mVolumeParam = nullptr;
    std::atomic<float>* mOpacityParam = nullptr;
    std::atomic<float>* mLoopEnabledParam = nullptr;

    double mSampleRate = 44100.0;
    int mSamplesPerBlock = 512;
    int mAudioChannels = 2;

    double mLastTransportTime = 0.0;
    bool mLastPlaying = false;
    double mLoopDuration = 0.0;

    std::atomic<bool> mHasVideo{false};
    std::atomic<bool> mHasAudio{false};
    std::atomic<double> mCurrentVideoTime{0.0};
    std::atomic<double> mWarpedVideoTime{0.0};

    std::vector<float> mAudioBuf;
    int mAudioBufPos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoSyncVST)
};
