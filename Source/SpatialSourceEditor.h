#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SpatialSourceVST.h"

class SpatialSourceEditor : public juce::AudioProcessorEditor
{
public:
    SpatialSourceEditor(SpatialSourceVST& p);
    ~SpatialSourceEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    SpatialSourceVST& mProcessor;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    juce::Label mTitleLabel;
    juce::Label mPosHeader, mSoundHeader, mAnimHeader;

    juce::Slider mXSlider, mYSlider, mZSlider;
    juce::Slider mVolumeSlider, mOcclusionSlider;
    juce::ComboBox mAnimModeCombo;
    juce::Slider mAnimRateSlider, mAnimDepthSlider;
    juce::ToggleButton mOrbitInvertButton;
    juce::ComboBox mColorCombo;

    juce::Label mXLabel, mYLabel, mZLabel;
    juce::Label mVolLabel, mOccLabel;
    juce::Label mModeLabel, mRateLabel, mDepthLabel;
    juce::Label mColorLabel;

    std::unique_ptr<SliderAttachment> mXAttach, mYAttach, mZAttach;
    std::unique_ptr<SliderAttachment> mVolAttach, mOccAttach;
    std::unique_ptr<SliderAttachment> mRateAttach, mDepthAttach;
    std::unique_ptr<ComboAttachment>  mAnimAttach, mColorAttach;
    std::unique_ptr<ButtonAttachment> mInvertAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialSourceEditor)
};
