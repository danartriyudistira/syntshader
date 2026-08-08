#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "SpatialRenderVST.h"

class RoomCanvas : public juce::Component, public juce::Timer
{
public:
    RoomCanvas(SpatialRenderVST& p);
    void paint(juce::Graphics& g) override;
    void timerCallback() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    SpatialRenderVST& mProcessor;

    enum class DragTarget { None, Source, Listener, Speaker };
    DragTarget mDragTarget = DragTarget::None;
    int mDragIndex = -1;

    float mCXC = 0.0f, mCYC = 0.0f, mScale = 1.0f;
    float mHalfW = 0.0f, mHalfD = 0.0f;
    int mNumSpk = 2;

    juce::Point<float> toScreen(float px, float py) const;
    juce::Point<float> fromScreen(float sx, float sy) const;

    void worldToScreen(float wx, float wy, float& sx, float& sy) const;
    void screenToWorld(float sx, float sy, float& wx, float& wy) const;
};

class SpeakerChannelSelector : public juce::Component
{
public:
    SpeakerChannelSelector(int spkIndex, juce::AudioProcessorValueTreeState& apvts);
    void resized() override;
    int getChannel() const;

private:
    int mIndex;
    juce::Label mLabel;
    juce::ComboBox mChannelCombo;
    juce::RangedAudioParameter* mParam = nullptr;
    juce::AudioProcessorValueTreeState* mAPVTS = nullptr;
};

class SpatialRenderEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    SpatialRenderEditor(SpatialRenderVST& p);
    ~SpatialRenderEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    SpatialRenderVST& mProcessor;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    RoomCanvas mRoomCanvas;

    juce::Label mTitleLabel;
    juce::Label mRoomHdr, mListenerHdr, mSpatialHdr, mPatchHdr;

    juce::Slider mRoomWSlider, mRoomDSlider, mRoomHSlider;
    juce::Slider mUserXSlider, mUserYSlider, mUserZSlider;
    juce::ComboBox mSpeakerCombo;
    juce::Slider mSPLSlider;
    juce::ToggleButton mHRFToggle;
    juce::ComboBox mHRTFQCombo;
    juce::Slider mHeadRSlider;
    juce::ToggleButton mRoomFxToggle;
    juce::Slider mReverbSlider;

    juce::Label mRWLabel, mRDLabel, mRHLabel;
    juce::Label mUXLabel, mUYLabel, mUZLabel;
    juce::Label mSPLLabel, mHeadRLabel, mReverbLabel;
    juce::Label mSpkLbl, mHrtfQLbl;
    juce::Label mOutChLabel;

    std::unique_ptr<SliderAttachment> mRWAttach, mRDAttach, mRHAttach;
    std::unique_ptr<SliderAttachment> mUXAttach, mUYAttach, mUZAttach;
    std::unique_ptr<SliderAttachment> mSPLAttach, mHRAttach, mRevAttach;
    std::unique_ptr<ComboAttachment>  mSpkAttach, mHqAttach;
    std::unique_ptr<ButtonAttachment> mHrtfAttach, mRfxAttach;

    std::vector<std::unique_ptr<SpeakerChannelSelector>> mSpeakerPatching;
    juce::Viewport mPatchViewport;
    juce::Component mPatchContent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialRenderEditor)
};
