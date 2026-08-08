#include "SpatialRenderEditor.h"
#include "SpatialIPC.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define FPI (float)M_PI

// ---- SpeakerChannelSelector ----

SpeakerChannelSelector::SpeakerChannelSelector(int spkIndex, juce::AudioProcessorValueTreeState& apvts)
    : mIndex(spkIndex), mAPVTS(&apvts)
{
    mLabel.setText("Spk " + juce::String(spkIndex + 1), juce::dontSendNotification);
    mLabel.setFont(juce::Font(11.f, juce::Font::bold));
    mLabel.setColour(juce::Label::textColourId, juce::Colour(100, 200, 255));
    mLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mLabel);

    mChannelCombo.addItem("bin", 1);
    for (int ch = 1; ch <= 17; ++ch)
        mChannelCombo.addItem("ch" + juce::String(ch), ch + 1);
    mChannelCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mChannelCombo);

    juce::String paramId = "spkCh" + juce::String(spkIndex);
    mParam = apvts.getParameter(paramId);

    if (mParam)
    {
        int val = juce::jlimit(0, 17, (int)mParam->getValue());
        mChannelCombo.setSelectedId(val + 1, juce::dontSendNotification);
    }

    mChannelCombo.onChange = [this]()
    {
        if (mParam && mAPVTS)
        {
            int chVal = juce::jlimit(0, 17, mChannelCombo.getSelectedId() - 1);
            mParam->beginChangeGesture();
            mParam->setValueNotifyingHost((float)chVal / 17.0f);
            mParam->endChangeGesture();
        }
    };
}

int SpeakerChannelSelector::getChannel() const
{
    return mChannelCombo.getSelectedId() - 1;
}

void SpeakerChannelSelector::resized()
{
    auto area = getLocalBounds().reduced(2, 2);
    mLabel.setBounds(area.removeFromLeft(30));
    area.removeFromLeft(3);
    mChannelCombo.setBounds(area);
}

// ---- RoomCanvas ----

RoomCanvas::RoomCanvas(SpatialRenderVST& p) : mProcessor(p)
{
    startTimerHz(30);
}

void RoomCanvas::timerCallback() { repaint(); }

juce::Point<float> RoomCanvas::toScreen(float px, float py) const
{
    return {mCXC + px * mScale, mCYC + py * mScale};
}

juce::Point<float> RoomCanvas::fromScreen(float sx, float sy) const
{
    return {(sx - mCXC) / mScale, (sy - mCYC) / mScale};
}

void RoomCanvas::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced(3);
    float w = area.getWidth(), h = area.getHeight();

    g.setColour(juce::Colour(30, 33, 42));
    g.fillRoundedRectangle(area, 5.f);

    auto& apvts = mProcessor.getAPVTS();
    float roomW  = apvts.getRawParameterValue("roomW")->load();
    float roomD  = apvts.getRawParameterValue("roomD")->load();
    float userX  = apvts.getRawParameterValue("userX")->load();
    float userY  = apvts.getRawParameterValue("userY")->load();

    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    int nIdx = juce::jlimit(0, 8, (int)apvts.getRawParameterValue("speakers")->load());
    int numSpk = spkCounts[nIdx];
    mHalfW = roomW * 0.5f;
    mHalfD = roomD * 0.5f;
    mNumSpk = numSpk;
    float halfRange = std::max(std::max(roomW, roomD) * 0.5f + 300.f, 500.f);
    mScale = std::min(w, h) / (halfRange * 2);
    mCXC = area.getX() + w * 0.5f;
    mCYC = area.getY() + h * 0.5f;

    // Room rect
    auto r0 = toScreen(-mHalfW, -mHalfD);
    auto r1 = toScreen(mHalfW, mHalfD);
    g.setColour(juce::Colour(45, 50, 62));
    g.fillRect(r0.x, r0.y, r1.x - r0.x, r1.y - r0.y);
    g.setColour(juce::Colour(80, 85, 105));
    g.drawRect(r0.x, r0.y, r1.x - r0.x, r1.y - r0.y, 1.f);

    // Crosshair
    g.setColour(juce::Colour((juce::uint8)60, (juce::uint8)65, (juce::uint8)80, 0.35f));
    float dash[] = {4, 4};
    juce::Line<float> hLine(mCXC, area.getY(), mCXC, area.getY() + h);
    g.drawDashedLine(hLine, dash, 2);
    juce::Line<float> vLine(area.getX(), mCYC, area.getX() + w, mCYC);
    g.drawDashedLine(vLine, dash, 2);

    // Dim labels
    g.setColour(juce::Colour(130, 135, 150));
    g.setFont(9.f);
    auto dl = toScreen(0, mHalfD + 22);
    g.drawText("w:" + juce::String((int)roomW) + "cm", (int)dl.x - 30, (int)dl.y, 60, 12, juce::Justification::centred);
    dl = toScreen(mHalfW + 22, 0);
    g.drawText("d:" + juce::String((int)roomD) + "cm", (int)dl.x - 30, (int)dl.y, 60, 12, juce::Justification::centred);

    // Room FX indicator
    if (apvts.getRawParameterValue("roomFx")->load() > 0.5f)
    {
        g.setColour(juce::Colour((juce::uint8)80, (juce::uint8)200, (juce::uint8)80, 0.4f));
        auto re = toScreen(0, mHalfD);
        g.fillRect(re.x - 50.f, re.y - 1.f, 100.f, 3.f);
    }

    // Source count
    auto& bus = SpatialBus::Instance();
    int activeSrc = 0;
    for (int i = 0; i < MAX_SPATIAL_SOURCES; ++i)
        if (bus.GetSourceSlots()[i].active) activeSrc++;
    g.setColour(juce::Colour(150, 155, 170));
    g.setFont(8.f);
    g.drawText(juce::String(activeSrc) + " src", (int)area.getX() + 4, (int)area.getY() + 3, 40, 12, juce::Justification::left);

    // Speakers
    auto* busSpk = bus.GetDataPtr() ? bus.GetDataPtr()->speakers : nullptr;
    for (int i = 0; i < mNumSpk; ++i)
    {
        float sx, sy;
        if (busSpk && busSpk[i].custom)
        {
            sx = busSpk[i].x;
            sy = busSpk[i].y;
        }
        else
        {
            if (mNumSpk == 2) { sx = (i == 0) ? -mHalfW * 0.6f : mHalfW * 0.6f; sy = 0; }
            else if (mNumSpk == 4) { float a = (float)i / mNumSpk * M_PI * 2 - M_PI * 0.75f; sx = std::cos(a) * mHalfW * 0.7f; sy = std::sin(a) * mHalfD * 0.7f; }
            else { float sA = -M_PI * 0.8f, eA = M_PI * 0.8f; float t = (mNumSpk > 1) ? (float)i / (mNumSpk - 1) : 0.5f; float a = sA + t * (eA - sA); sx = std::cos(a) * mHalfW * 0.7f; sy = std::sin(a) * mHalfD * 0.7f; }
        }

        auto sp = toScreen(sx, sy);
        int ch = (int)apvts.getRawParameterValue("spkCh" + juce::String(i))->load();

        if (ch == 0) {
            g.setColour(juce::Colour((juce::uint8)200, (juce::uint8)180, (juce::uint8)100, 0.55f));
            g.drawEllipse(sp.x - 6, sp.y - 6, 12, 12, 1.5f);
            g.setColour(juce::Colour((juce::uint8)200, (juce::uint8)180, (juce::uint8)100, 0.2f));
            g.fillEllipse(sp.x - 4, sp.y - 4, 8, 8);
        } else {
            g.setColour(juce::Colour(80, 185, 240));
            g.fillEllipse(sp.x - 5, sp.y - 5, 10, 10);
        }
        g.setColour(juce::Colours::white);
        g.setFont(8.f);
        g.drawText(juce::String(i + 1), (int)sp.x - 6, (int)sp.y - 5, 12, 10, juce::Justification::centred);

        g.setFont(7.f);
        g.setColour(juce::Colour(140, 145, 165));
        juce::String chL = (ch == 0) ? "bin" : "ch" + juce::String(ch);
        g.drawText(chL, (int)sp.x - 14, (int)sp.y + 7, 28, 9, juce::Justification::centred);
    }

    // Listener
    auto up = toScreen(userX, userY);
    g.setColour(juce::Colour(255, 240, 80));
    g.fillEllipse(up.x - 5, up.y - 5, 10, 10);
    g.setColour(juce::Colour(20, 22, 30));
    g.setFont(8.f);
    g.drawText("U", (int)up.x - 3, (int)up.y - 3, 6, 6, juce::Justification::centred);

    // Sources
    auto* sources = bus.GetSourceSlots();
    int si = 0;
    for (int i = 0; i < MAX_SPATIAL_SOURCES && si < bus.GetSourceCount(); ++i)
    {
        if (!sources[i].active) continue;
        si++;
        float sx = sources[i].x;
        float sy = sources[i].y;
        if (sources[i].animMode != 0)
        {
            float animPhase = sources[i].animPhase;
            float d = sources[i].animDepth;
            switch (sources[i].animMode)
            {
            case 1: {
                float dir = sources[i].orbitInvert ? -1.0f : 1.0f;
                sx += std::cos(animPhase) * d * 500 * dir;
                sy += std::sin(animPhase) * d * 500;
            } break;
            case 2: sx += std::sin(animPhase) * d * 300; break;
            case 3: sx += std::sin(animPhase) * d * 300; sy += std::cos(animPhase * 0.7f) * d * 150; break;
            case 4: sx += std::sin(animPhase) * d * 300; sy += std::sin(animPhase * 0.7f + 1.0f) * d * 150; break;
            }
        }
        auto sp = toScreen(sx, sy);
        g.setColour(juce::Colour(255, 140, 40));
        g.fillEllipse(sp.x - 3, sp.y - 3, 6, 6);
        g.setColour(juce::Colour(210, 215, 225));
        g.setFont(7.f);
        juce::String nm(sources[i].sourceName);
        if (nm.isEmpty()) nm = "S";
        g.drawText(juce::String(i + 1) + ":" + nm, (int)sp.x - 14, (int)sp.y - 13, 28, 10, juce::Justification::centred);
    }
}

void RoomCanvas::mouseDown(const juce::MouseEvent& e)
{
    auto wp = fromScreen(e.x, e.y);
    float clickX = wp.x, clickY = wp.y;
    float hitRadius = 25.0f;

    auto& apvts = mProcessor.getAPVTS();
    mDragTarget = DragTarget::None;
    mDragIndex = -1;

    // Check listener (U)
    float ux = apvts.getRawParameterValue("userX")->load();
    float uy = apvts.getRawParameterValue("userY")->load();
    if (std::sqrt((clickX - ux) * (clickX - ux) + (clickY - uy) * (clickY - uy)) < hitRadius)
    {
        mDragTarget = DragTarget::Listener;
        return;
    }

    // Check sources
    auto& bus = SpatialBus::Instance();
    auto* sources = bus.GetSourceSlots();
    int si = 0;
    for (int i = 0; i < MAX_SPATIAL_SOURCES && si < bus.GetSourceCount(); ++i)
    {
        if (!sources[i].active) continue;
        si++;
        float sx = sources[i].x, sy = sources[i].y;
        if (sources[i].animMode != 0)
        {
            float p = sources[i].animPhase;
            float d = sources[i].animDepth;
            switch (sources[i].animMode)
            {
            case 1: { float dir = sources[i].orbitInvert ? -1.0f : 1.0f; sx += std::cos(p) * d * 500 * dir; sy += std::sin(p) * d * 500; } break;
            case 2: sx += std::sin(p) * d * 300; break;
            case 3: sx += std::sin(p) * d * 300; sy += std::cos(p * 0.7f) * d * 150; break;
            case 4: sx += std::sin(p) * d * 300; sy += std::sin(p * 0.7f + 1.0f) * d * 150; break;
            }
        }
        if (std::sqrt((clickX - sx) * (clickX - sx) + (clickY - sy) * (clickY - sy)) < hitRadius)
        {
            mDragTarget = DragTarget::Source;
            mDragIndex = i;
            return;
        }
    }

    // Check speakers
    auto* spkArr = bus.GetDataPtr() ? bus.GetDataPtr()->speakers : nullptr;
    for (int i = 0; i < mNumSpk; ++i)
    {
        float sx, sy;
        if (spkArr && spkArr[i].custom)
        {
            sx = spkArr[i].x;
            sy = spkArr[i].y;
        }
        else
        {
            if (mNumSpk == 2) { sx = (i == 0) ? -mHalfW * 0.6f : mHalfW * 0.6f; sy = 0; }
            else if (mNumSpk == 4) { float a = (float)i / mNumSpk * (float)M_PI * 2 - (float)M_PI * 0.75f; sx = std::cos(a) * mHalfW * 0.7f; sy = std::sin(a) * mHalfD * 0.7f; }
            else { float sA = -(float)M_PI * 0.8f, eA = (float)M_PI * 0.8f; float t = (mNumSpk > 1) ? (float)i / (mNumSpk - 1) : 0.5f; float a = sA + t * (eA - sA); sx = std::cos(a) * mHalfW * 0.7f; sy = std::sin(a) * mHalfD * 0.7f; }
        }
        if (std::sqrt((clickX - sx) * (clickX - sx) + (clickY - sy) * (clickY - sy)) < hitRadius)
        {
            mDragTarget = DragTarget::Speaker;
            mDragIndex = i;
            return;
        }
    }
}

void RoomCanvas::mouseDrag(const juce::MouseEvent& e)
{
    if (mDragTarget == DragTarget::None) return;
    auto wp = fromScreen(e.x, e.y);
    float wx = wp.x, wy = wp.y;

    if (mDragTarget == DragTarget::Listener)
    {
        auto& apvts = mProcessor.getAPVTS();
        auto* px = apvts.getParameter("userX");
        auto* py = apvts.getParameter("userY");
        if (px && py)
        {
            px->beginChangeGesture();
            px->setValueNotifyingHost(px->convertTo0to1(juce::jlimit(-2000.f, 2000.f, wx)));
            px->endChangeGesture();
            py->beginChangeGesture();
            py->setValueNotifyingHost(py->convertTo0to1(juce::jlimit(-2000.f, 2000.f, wy)));
            py->endChangeGesture();
        }
    }
    else if (mDragTarget == DragTarget::Source && mDragIndex >= 0)
    {
        auto& bus = SpatialBus::Instance();
        auto* sources = bus.GetSourceSlots();
        if (mDragIndex < MAX_SPATIAL_SOURCES && sources[mDragIndex].active)
        {
            sources[mDragIndex].x = juce::jlimit(-2000.f, 2000.f, wx);
            sources[mDragIndex].y = juce::jlimit(-2000.f, 2000.f, wy);
        }
    }
    else if (mDragTarget == DragTarget::Speaker && mDragIndex >= 0)
    {
        auto& bus = SpatialBus::Instance();
        auto* spkArr = bus.GetDataPtr() ? bus.GetDataPtr()->speakers : nullptr;
        if (spkArr && mDragIndex < MAX_SPEAKERS)
        {
            spkArr[mDragIndex].x = juce::jlimit(-2000.f, 2000.f, wx);
            spkArr[mDragIndex].y = juce::jlimit(-2000.f, 2000.f, wy);
            spkArr[mDragIndex].custom = true;
        }
    }
}

void RoomCanvas::mouseUp(const juce::MouseEvent&)
{
    mDragTarget = DragTarget::None;
    mDragIndex = -1;
}

// ---- SpatialRenderEditor ----

static constexpr int kLblW = 45;

SpatialRenderEditor::SpatialRenderEditor(SpatialRenderVST& p)
    : AudioProcessorEditor(&p), mProcessor(p), mRoomCanvas(p)
{
    auto& apvts = mProcessor.getAPVTS();

    mTitleLabel.setText("SpatialRender", juce::dontSendNotification);
    mTitleLabel.setFont(juce::Font(15.f, juce::Font::bold));
    mTitleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mTitleLabel);

    mOutChLabel.setText("ch out: 2", juce::dontSendNotification);
    mOutChLabel.setFont(juce::Font(10.f, juce::Font::bold));
    mOutChLabel.setColour(juce::Label::textColourId, juce::Colour(80, 220, 100));
    mOutChLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(mOutChLabel);

    auto makeHdr = [&](juce::Label& h, const juce::String& t, juce::Colour c) {
        h.setText(t, juce::dontSendNotification);
        h.setFont(juce::Font(10.f, juce::Font::bold));
        h.setColour(juce::Label::textColourId, c);
        addAndMakeVisible(h);
    };
    makeHdr(mRoomHdr,    "ROOM",      juce::Colours::orange);
    makeHdr(mListenerHdr, "LISTENER", juce::Colour(120, 180, 255));
    makeHdr(mSpatialHdr,  "SPATIAL",  juce::Colour(80, 220, 100));
    makeHdr(mPatchHdr,    "OUTPUT PATCHING", juce::Colour(180, 140, 255));

    auto makeSlider = [&](juce::Slider& s) {
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
        s.setSliderStyle(juce::Slider::LinearBar);
        s.setColour(juce::Slider::trackColourId, juce::Colour(50, 55, 72));
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(35, 38, 50));
        addAndMakeVisible(s);
    };
    auto makeLbl = [&](juce::Label& l, const juce::String& t) {
        l.setText(t, juce::dontSendNotification);
        l.setFont(juce::Font(11.f));
        l.setJustificationType(juce::Justification::centredRight);
        l.setColour(juce::Label::textColourId, juce::Colour(175, 180, 195));
        addAndMakeVisible(l);
    };

    makeSlider(mRoomWSlider);  makeLbl(mRWLabel, "W (cm)");
    makeSlider(mRoomDSlider);  makeLbl(mRDLabel, "D (cm)");
    makeSlider(mRoomHSlider);  makeLbl(mRHLabel, "H (cm)");
    makeSlider(mUserXSlider);  makeLbl(mUXLabel, "X (cm)");
    makeSlider(mUserYSlider);  makeLbl(mUYLabel, "Y (cm)");
    makeSlider(mUserZSlider);  makeLbl(mUZLabel, "Z (cm)");

    mSpeakerCombo.addItemList({"2","4","5","6","7","8","10","12","16"}, 1);
    addAndMakeVisible(mSpeakerCombo);

    makeSlider(mSPLSlider);    makeLbl(mSPLLabel, "SPL");

    mHRFToggle.setButtonText("HRTF");
    mHRFToggle.setColour(juce::ToggleButton::textColourId, juce::Colour(175, 180, 195));
    addAndMakeVisible(mHRFToggle);
    mHRTFQCombo.addItemList({"ITD","ITD+ILD","Full"}, 1);
    addAndMakeVisible(mHRTFQCombo);

    makeSlider(mHeadRSlider);  makeLbl(mHeadRLabel, "Head");
    makeLbl(mHrtfQLbl, "");

    mRoomFxToggle.setButtonText("Room FX");
    mRoomFxToggle.setColour(juce::ToggleButton::textColourId, juce::Colour(175, 180, 195));
    addAndMakeVisible(mRoomFxToggle);
    makeSlider(mReverbSlider); makeLbl(mReverbLabel, "Mix");
    makeLbl(mSpkLbl, "");

    addAndMakeVisible(mRoomCanvas);

    for (int i = 0; i < SpatialRenderVST::kMaxSpeakers; ++i)
    {
        auto sel = std::make_unique<SpeakerChannelSelector>(i, apvts);
        mPatchContent.addAndMakeVisible(*sel);
        mSpeakerPatching.push_back(std::move(sel));
    }
    mPatchViewport.setViewedComponent(&mPatchContent, false);
    mPatchViewport.setScrollBarsShown(true, false);
    addAndMakeVisible(mPatchViewport);

    mRWAttach  = std::make_unique<SliderAttachment>(apvts, "roomW",  mRoomWSlider);
    mRDAttach  = std::make_unique<SliderAttachment>(apvts, "roomD",  mRoomDSlider);
    mRHAttach  = std::make_unique<SliderAttachment>(apvts, "roomH",  mRoomHSlider);
    mUXAttach  = std::make_unique<SliderAttachment>(apvts, "userX",  mUserXSlider);
    mUYAttach  = std::make_unique<SliderAttachment>(apvts, "userY",  mUserYSlider);
    mUZAttach  = std::make_unique<SliderAttachment>(apvts, "userZ",  mUserZSlider);
    mSPLAttach = std::make_unique<SliderAttachment>(apvts, "spl",    mSPLSlider);
    mHRAttach  = std::make_unique<SliderAttachment>(apvts, "headRad", mHeadRSlider);
    mRevAttach = std::make_unique<SliderAttachment>(apvts, "reverbMix", mReverbSlider);
    mSpkAttach = std::make_unique<ComboAttachment>(apvts, "speakers", mSpeakerCombo);
    mHqAttach  = std::make_unique<ComboAttachment>(apvts, "hrtfQuality", mHRTFQCombo);
    mHrtfAttach = std::make_unique<ButtonAttachment>(apvts, "hrtfEnabled", mHRFToggle);
    mRfxAttach  = std::make_unique<ButtonAttachment>(apvts, "roomFx", mRoomFxToggle);

    startTimerHz(4);

    setSize(480, 560);
}

SpatialRenderEditor::~SpatialRenderEditor()
{
    stopTimer();
}

void SpatialRenderEditor::timerCallback()
{
    mOutChLabel.setText("ch out: " + juce::String(mProcessor.getNumOutChannels()), juce::dontSendNotification);
}

void SpatialRenderEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(22, 25, 34));

    auto box = [&](int x, int y, int w, int h, juce::Colour c)
    {
        g.setColour(c.withAlpha(0.08f));
        g.fillRoundedRectangle((float)x, (float)y, (float)w, (float)h, 5.f);
        g.setColour(c.withAlpha(0.3f));
        g.drawRoundedRectangle((float)x, (float)y, (float)w, (float)h, 5.f, 1.f);
    };

    box(6, 30,  280, 236, juce::Colours::orange);         // canvas
    box(292, 30, 182, 236, juce::Colours::orange);         // room + listener params
    box(6, 274, 468, 136, juce::Colour(80, 220, 100));     // spatial
    box(6, 414, 468, 136, juce::Colour(180, 140, 255));    // patching
}

void SpatialRenderEditor::resized()
{
    const int padX = 10, padY = 8;
    const int cvW = 272, cvH = 232;

    auto area = getLocalBounds().reduced(padX, 0);
    mTitleLabel.setBounds(area.removeFromTop(26));
    area.removeFromTop(2);

    // ── ROOM CANVAS (left) ──
    mRoomCanvas.setBounds(padX, 32, cvW, cvH);

    // ── ROOM & LISTENER PARAMS (right) ──
    int rightX = padX + cvW + 14;
    int rightW = getWidth() - rightX - padX;
    int rightInner = rightX + 6;

    mRoomHdr.setBounds(rightInner, 34, 60, 14);
    int y = 52;

    auto rowSlider = [&](juce::Slider& s, juce::Label& l, int yy) {
        l.setBounds(rightInner, yy + 1, kLblW, 20);
        s.setBounds(rightInner + kLblW + 4, yy, rightW - 12 - kLblW - 4, 20);
    };
    rowSlider(mRoomWSlider, mRWLabel, y);  y += 24;
    rowSlider(mRoomDSlider, mRDLabel, y);  y += 24;
    rowSlider(mRoomHSlider, mRHLabel, y);  y += 36;

    mListenerHdr.setBounds(rightInner, y, 70, 14);
    y += 18;
    rowSlider(mUserXSlider, mUXLabel, y);  y += 24;
    rowSlider(mUserYSlider, mUYLabel, y);  y += 24;
    rowSlider(mUserZSlider, mUZLabel, y);

    // ── SPATIAL (full width) ──
    int sx = padX + 6;
    int sw = getWidth() - padX * 2 - 12;
    int sy = 276;
    mSpatialHdr.setBounds(sx, sy, 60, 14);
    sy += 18;

    mSpeakerCombo.setBounds(sx, sy, 48, 22);
    mSPLLabel.setBounds(sx + 56, sy + 1, 28, 20);
    mSPLSlider.setBounds(sx + 86, sy, sw - 86, 22);
    sy += 28;

    mHRFToggle.setBounds(sx, sy, 48, 22);
    mHrtfQLbl.setBounds(sx + 52, sy + 1, 16, 20);
    mHRTFQCombo.setBounds(sx + 68, sy, 72, 22);
    mHeadRLabel.setBounds(sx + 148, sy + 1, 32, 20);
    mHeadRSlider.setBounds(sx + 182, sy, sw - 182, 22);
    sy += 28;

    mRoomFxToggle.setBounds(sx, sy, 66, 22);
    mReverbLabel.setBounds(sx + 72, sy + 1, 26, 20);
    mReverbSlider.setBounds(sx + 100, sy, sw - 100, 22);
    sy += 28;

    mOutChLabel.setBounds(sx, sy, sw, 16);

    // ── OUTPUT PATCHING ──
    int py = 420;
    mPatchHdr.setBounds(sx, py, 120, 14);
    py += 18;
    int pw = sw - 8; // viewport width

    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    int nIdx = juce::jlimit(0, 8, (int)mProcessor.getAPVTS().getRawParameterValue("speakers")->load());
    int numSpk = spkCounts[nIdx];

    int cols = 3;
    int colW = pw / cols;
    int rowH = 22;
    int rows = (numSpk + cols - 1) / cols;
    int totalH = rows * rowH + 4;
    mPatchContent.setBounds(0, 0, pw, totalH);

    for (int i = 0; i < SpatialRenderVST::kMaxSpeakers; ++i)
    {
        if (i < numSpk)
        {
            int col = i % cols;
            int row = i / cols;
            mSpeakerPatching[i]->setBounds(col * colW + 2, row * rowH + 2, colW - 4, rowH - 4);
        }
        else
        {
            mSpeakerPatching[i]->setBounds(-1000, -1000, 1, 1);
        }
    }

    mPatchViewport.setBounds(padX + 4, py, pw, getHeight() - py - padX);
}
