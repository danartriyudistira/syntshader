#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "SpatialSpeakerBridge.h"

class SpatialBridgeEditor : public juce::DocumentWindow,
                            public juce::ChangeListener,
                            public juce::Timer,
                            public juce::ComboBox::Listener,
                            public juce::Button::Listener,
                            public juce::Slider::Listener
{
public:
    SpatialBridgeEditor(SpatialSpeakerBridgeApp& app);
    ~SpatialBridgeEditor() override;

    void closeButtonPressed() override;

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void comboBoxChanged(juce::ComboBox* combo) override;
    void buttonClicked(juce::Button* btn) override;
    void sliderValueChanged(juce::Slider* slider) override;

    void resized() override;

    void updateDeviceList();
    void updateSampleRates();
    void updateBufferSizes();
    void applyPatchToUI();
    void applyUIPatchToModel(int spkIdx);
    void refreshStatus();

    SpatialSpeakerBridgeApp& mApp;

    std::unique_ptr<juce::ComboBox>   mDeviceCombo;
    std::unique_ptr<juce::ComboBox>   mSampleRateCombo;
    std::unique_ptr<juce::ComboBox>   mBufferSizeCombo;
    std::unique_ptr<juce::TextButton> mStartStopBtn;
    std::unique_ptr<juce::TextButton> mSaveBtn;
    std::unique_ptr<juce::TextButton> mLoadBtn;
    std::unique_ptr<juce::Label>      mStatusLabel;

    struct PatchRow
    {
        std::unique_ptr<juce::Label>        spkLabel;
        std::unique_ptr<juce::ToggleButton> enableBtn;
        std::unique_ptr<juce::ComboBox>     chCombo;
        std::unique_ptr<juce::Slider>       volSlider;
        std::unique_ptr<juce::Label>        volLabel;
    };
    PatchRow mPatchRows[16];

    std::unique_ptr<juce::Component> mPatchPanel;

    bool mInitialised = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialBridgeEditor)
};
