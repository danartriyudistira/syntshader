#include "SpatialSourceEditor.h"

static constexpr int kLabelW  = 52;
static constexpr int kSliderH = 24;
static constexpr int kRowH    = 26;
static constexpr int kPad     = 8;

SpatialSourceEditor::SpatialSourceEditor(SpatialSourceVST& p)
    : AudioProcessorEditor(&p), mProcessor(p)
{
    auto& apvts = mProcessor.getAPVTS();

    mTitleLabel.setText("SpatialSource", juce::dontSendNotification);
    mTitleLabel.setFont(juce::Font(15.f, juce::Font::bold));
    mTitleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mTitleLabel);

    auto makeHeader = [&](juce::Label& h, const juce::String& t, juce::Colour c)
    {
        h.setText(t, juce::dontSendNotification);
        h.setFont(juce::Font(11.f, juce::Font::bold));
        h.setColour(juce::Label::textColourId, c);
        addAndMakeVisible(h);
    };
    makeHeader(mPosHeader,   "POSITION",   juce::Colours::orange);
    makeHeader(mSoundHeader, "SOUND",      juce::Colour(80, 220, 100));
    makeHeader(mAnimHeader,  "ANIMATION",  juce::Colour(60, 180, 255));

    auto makeSlider = [&](juce::Slider& s) {
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 65, 20);
        s.setSliderStyle(juce::Slider::LinearBar);
        s.setColour(juce::Slider::trackColourId,    juce::Colour(50, 55, 72));
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(35, 38, 50));
        addAndMakeVisible(s);
    };
    auto makeInlineLabel = [&](juce::Label& l, const juce::String& t) {
        l.setText(t, juce::dontSendNotification);
        l.setFont(juce::Font(12.f));
        l.setJustificationType(juce::Justification::centredRight);
        l.setColour(juce::Label::textColourId, juce::Colour(180, 185, 200));
        addAndMakeVisible(l);
    };

    makeSlider(mXSlider);          makeInlineLabel(mXLabel, "X (cm)");
    makeSlider(mYSlider);          makeInlineLabel(mYLabel, "Y (cm)");
    makeSlider(mZSlider);          makeInlineLabel(mZLabel, "Z (cm)");
    makeSlider(mVolumeSlider);     makeInlineLabel(mVolLabel, "Volume");
    makeSlider(mOcclusionSlider);  makeInlineLabel(mOccLabel, "Occlus.");

    mAnimModeCombo.addItemList({"Static","Orbit","LFO X","LFO XY","LFO XYZ"}, 1);
    mAnimModeCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mAnimModeCombo);

    makeSlider(mAnimRateSlider);   makeInlineLabel(mRateLabel, "Rate");
    makeSlider(mAnimDepthSlider);  makeInlineLabel(mDepthLabel, "Depth");

    mOrbitInvertButton.setButtonText("Invert");
    mOrbitInvertButton.setColour(juce::ToggleButton::textColourId, juce::Colour(180, 185, 200));
    addAndMakeVisible(mOrbitInvertButton);

    mColorCombo.addItemList({"Red","Orange","Yellow","Green","Cyan","Blue","Magenta","White"}, 1);
    addAndMakeVisible(mColorCombo);

    makeInlineLabel(mColorLabel, "Color");
    makeInlineLabel(mModeLabel, "Mode");

    mXAttach       = std::make_unique<SliderAttachment>(apvts, "x", mXSlider);
    mYAttach       = std::make_unique<SliderAttachment>(apvts, "y", mYSlider);
    mZAttach       = std::make_unique<SliderAttachment>(apvts, "z", mZSlider);
    mVolAttach     = std::make_unique<SliderAttachment>(apvts, "volume", mVolumeSlider);
    mOccAttach     = std::make_unique<SliderAttachment>(apvts, "occlusion", mOcclusionSlider);
    mRateAttach    = std::make_unique<SliderAttachment>(apvts, "animRate", mAnimRateSlider);
    mDepthAttach   = std::make_unique<SliderAttachment>(apvts, "animDepth", mAnimDepthSlider);
    mAnimAttach    = std::make_unique<ComboAttachment>(apvts, "animMode", mAnimModeCombo);
    mColorAttach   = std::make_unique<ComboAttachment>(apvts, "colorHue", mColorCombo);
    mInvertAttach  = std::make_unique<ButtonAttachment>(apvts, "orbitInvert", mOrbitInvertButton);

    setSize(300, 440);
}

SpatialSourceEditor::~SpatialSourceEditor() {}

void SpatialSourceEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(22, 25, 34));

    auto box = [&](int x, int y, int w, int h, juce::Colour c)
    {
        g.setColour(c.withAlpha(0.08f));
        g.fillRoundedRectangle((float)x, (float)y, (float)w, (float)h, 6.f);
        g.setColour(c.withAlpha(0.35f));
        g.drawRoundedRectangle((float)x, (float)y, (float)w, (float)h, 6.f, 1.f);
    };

    box(6, 34, 288, 114, juce::Colours::orange);                 // Position: 3 sliders
    box(6, 156, 288, 76,  juce::Colour(80, 220, 100));           // Sound: 2 sliders
    box(6, 240, 288, 192, juce::Colour(60, 180, 255));           // Animation: combo + 2 sliders + invert + color
}

void SpatialSourceEditor::resized()
{
    const int outer   = 10;
    const int labelW  = 54;
    const int gap     = 5;
    const int innerX  = outer + 6;
    const int sliderX = innerX + labelW + gap;

    auto area = getLocalBounds().reduced(outer, 0);

    mTitleLabel.setBounds(area.removeFromTop(26));
    area.removeFromTop(2);

    auto rowSlider = [&](juce::Slider& s, juce::Label& l) {
        auto row = area.removeFromTop(kSliderH);
        l.setBounds(innerX, row.getY(), labelW, kSliderH);
        s.setBounds(sliderX, row.getY(), row.getRight() - sliderX - innerX + outer, kSliderH);
        area.removeFromTop(2);
    };

    // ── POSITION ──
    mPosHeader.setBounds(innerX, area.getY(), 100, 16);
    area.removeFromTop(20);
    rowSlider(mXSlider, mXLabel);
    rowSlider(mYSlider, mYLabel);
    rowSlider(mZSlider, mZLabel);
    area.removeFromTop(2);

    // ── SOUND ──
    mSoundHeader.setBounds(innerX, area.getY(), 100, 16);
    area.removeFromTop(20);
    rowSlider(mVolumeSlider,    mVolLabel);
    rowSlider(mOcclusionSlider, mOccLabel);
    area.removeFromTop(2);

    // ── ANIMATION ──
    mAnimHeader.setBounds(innerX, area.getY(), 100, 16);
    area.removeFromTop(20);

    mModeLabel.setBounds(innerX, area.getY(), labelW, 22);
    mAnimModeCombo.setBounds(sliderX, area.getY(),
                             area.getRight() - sliderX - innerX + outer, 22);
    area.removeFromTop(26);

    rowSlider(mAnimRateSlider,  mRateLabel);
    rowSlider(mAnimDepthSlider, mDepthLabel);
    area.removeFromTop(6);

    auto botRow = area.removeFromTop(22);
    mOrbitInvertButton.setBounds(sliderX, botRow.getY(), 58, 22);
    mColorLabel.setBounds(sliderX + 68, botRow.getY(), 34, 22);
    mColorCombo.setBounds(sliderX + 106, botRow.getY(), 80, 22);
}
