#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "VideoSyncVST.h"

class VideoPreviewComponent : public juce::Component, public juce::Timer
{
public:
    VideoPreviewComponent(VideoSyncVST& p);
    ~VideoPreviewComponent() override;

    void paint(juce::Graphics& g) override;
    void timerCallback() override;
    void startPreview();
    void stopPreview();

private:
    VideoSyncVST& mProcessor;
    juce::Image mCurrentFrame;
    juce::CriticalSection mImageLock;
    bool mActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoPreviewComponent)
};

class VideoSyncEditor : public juce::AudioProcessorEditor
{
public:
    VideoSyncEditor(VideoSyncVST& p);
    ~VideoSyncEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    VideoSyncVST& mProcessor;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    juce::Label mTitleLabel;
    VideoPreviewComponent mPreview;

    juce::TextButton mLoadButton;
    juce::Label mFileNameLabel;

    juce::Slider mLoopStartSlider;
    juce::Slider mLoopEndSlider;
    juce::Label mLoopStartLabel, mLoopEndLabel;

    juce::Slider mOrigBPMSlider;
    juce::ComboBox mWarpModeCombo;
    juce::ToggleButton mLoopButton;

    juce::Slider mVolumeSlider;
    juce::Slider mOpacitySlider;
    juce::Label mOrigBPMLabel, mWarpLabel, mVolLabel, mOpacityLabel;

    std::unique_ptr<SliderAttachment> mLoopStartAttach;
    std::unique_ptr<SliderAttachment> mLoopEndAttach;
    std::unique_ptr<SliderAttachment> mOrigBPMAttach;
    std::unique_ptr<SliderAttachment> mVolumeAttach;
    std::unique_ptr<SliderAttachment> mOpacityAttach;
    std::unique_ptr<ComboAttachment>  mWarpModeAttach;
    std::unique_ptr<ButtonAttachment> mLoopAttach;

    void loadVideo();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VideoSyncEditor)
};
