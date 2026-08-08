#include "VideoSyncEditor.h"

// ── VideoPreviewComponent ──────────────────────────────────────────
VideoPreviewComponent::VideoPreviewComponent(VideoSyncVST& p)
    : mProcessor(p)
{
}

VideoPreviewComponent::~VideoPreviewComponent() { stopPreview(); }

void VideoPreviewComponent::startPreview()
{
    if (!mActive)
    {
        mActive = true;
        startTimerHz(30);
    }
}

void VideoPreviewComponent::stopPreview()
{
    mActive = false;
    stopTimer();
}

void VideoPreviewComponent::timerCallback()
{
    if (!mActive) return;
    if (!mProcessor.hasVideo()) return;

    double videoTime = mProcessor.getWarpedVideoTime();
    auto& decoder = mProcessor.getDecoder();
    decoder.decodeVideoFrameAt(videoTime);

    if (decoder.isFrameReady())
    {
        juce::ScopedLock lock(mImageLock);
        const VideoInfo& vi = mProcessor.getVideoInfo();
        if (vi.width > 0 && vi.height > 0)
        {
            if (mCurrentFrame.isNull() || mCurrentFrame.getWidth() != vi.width || mCurrentFrame.getHeight() != vi.height)
                mCurrentFrame = juce::Image(juce::Image::RGB, vi.width, vi.height, true);

            {
                juce::Image::BitmapData bmpData(mCurrentFrame, juce::Image::BitmapData::writeOnly);
                const uint8_t* rgbData = nullptr;
                int w, h, stride;
                decoder.lockFrame(&rgbData, w, h, stride);
                if (rgbData && w > 0 && h > 0)
                {
                    for (int y = 0; y < h; ++y)
                    {
                        uint8_t* dst = bmpData.getLinePointer(y);
                        const uint8_t* src = rgbData + y * stride;
                        memcpy(dst, src, (size_t)w * 3);
                    }
                }
                decoder.unlockFrame();
            }
        }
    }

    repaint();
}

void VideoPreviewComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(10, 12, 18));

    juce::ScopedLock lock(mImageLock);
    if (!mCurrentFrame.isNull())
    {
        auto bounds = getLocalBounds().toFloat();
        float imgAspect = (float)mCurrentFrame.getWidth() / (float)mCurrentFrame.getHeight();
        float compAspect = bounds.getWidth() / bounds.getHeight();

        float drawW, drawH;
        if (imgAspect > compAspect)
        {
            drawW = bounds.getWidth();
            drawH = bounds.getWidth() / imgAspect;
        }
        else
        {
            drawH = bounds.getHeight();
            drawW = bounds.getHeight() * imgAspect;
        }

        float x = (bounds.getWidth() - drawW) * 0.5f;
        float y = (bounds.getHeight() - drawH) * 0.5f;

        g.setOpacity(1.0f);
        g.drawImage(mCurrentFrame, x, y, drawW, drawH, 0, 0,
            mCurrentFrame.getWidth(), mCurrentFrame.getHeight(), false);
    }
    else
    {
        g.setColour(juce::Colour(60, 65, 80));
        g.setFont(juce::Font(14.f));
        g.drawText("Load a video file to preview", getLocalBounds(), juce::Justification::centred);
    }

    g.setColour(juce::Colour(45, 48, 60));
    g.drawRect(getLocalBounds().toFloat(), 1.f);
}

// ── VideoSyncEditor ────────────────────────────────────────────────

VideoSyncEditor::VideoSyncEditor(VideoSyncVST& p)
    : AudioProcessorEditor(&p), mProcessor(p), mPreview(p)
{
    auto& apvts = mProcessor.getAPVTS();

    mTitleLabel.setText("VideoSync", juce::dontSendNotification);
    mTitleLabel.setFont(juce::Font(14.f, juce::Font::bold));
    mTitleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mTitleLabel);

    addAndMakeVisible(mPreview);

    // Load button
    mLoadButton.setButtonText("LOAD VIDEO");
    mLoadButton.setColour(juce::TextButton::buttonColourId, juce::Colour(60, 80, 200));
    mLoadButton.onClick = [this] { loadVideo(); };
    addAndMakeVisible(mLoadButton);

    mFileNameLabel.setText("No file loaded", juce::dontSendNotification);
    mFileNameLabel.setFont(juce::Font(11.f));
    mFileNameLabel.setColour(juce::Label::textColourId, juce::Colour(120, 125, 140));
    addAndMakeVisible(mFileNameLabel);

    // Loop sliders
    auto makeSlider = [&](juce::Slider& s) {
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 20);
        s.setSliderStyle(juce::Slider::LinearBar);
        s.setColour(juce::Slider::trackColourId, juce::Colour(50, 55, 72));
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(35, 38, 50));
        addAndMakeVisible(s);
    };
    auto makeLabel = [&](juce::Label& l, const juce::String& t) {
        l.setText(t, juce::dontSendNotification);
        l.setFont(juce::Font(11.f));
        l.setColour(juce::Label::textColourId, juce::Colour(160, 165, 180));
        l.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(l);
    };

    makeSlider(mLoopStartSlider);
    makeLabel(mLoopStartLabel, "Start");
    mLoopStartSlider.setTextValueSuffix(" s");

    makeSlider(mLoopEndSlider);
    makeLabel(mLoopEndLabel, "End");
    mLoopEndSlider.setTextValueSuffix(" s");

    makeSlider(mOrigBPMSlider);
    makeLabel(mOrigBPMLabel, "BPM");
    mOrigBPMSlider.setTextValueSuffix("");

    makeSlider(mVolumeSlider);
    makeLabel(mVolLabel, "Vol");

    makeSlider(mOpacitySlider);
    makeLabel(mOpacityLabel, "Opacity");

    mWarpModeCombo.addItemList({"Re-Pitch", "Beats", "Tones", "Texture", "Complex"}, 1);
    mWarpModeCombo.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(mWarpModeCombo);
    makeLabel(mWarpLabel, "Warp");

    mLoopButton.setButtonText("Loop");
    mLoopButton.setColour(juce::ToggleButton::textColourId, juce::Colour(160, 165, 180));
    addAndMakeVisible(mLoopButton);

    // Attachments
    mLoopStartAttach = std::make_unique<SliderAttachment>(apvts, "loopStart", mLoopStartSlider);
    mLoopEndAttach   = std::make_unique<SliderAttachment>(apvts, "loopEnd", mLoopEndSlider);
    mOrigBPMAttach   = std::make_unique<SliderAttachment>(apvts, "origBPM", mOrigBPMSlider);
    mWarpModeAttach  = std::make_unique<ComboAttachment>(apvts, "warpMode", mWarpModeCombo);
    mVolumeAttach    = std::make_unique<SliderAttachment>(apvts, "volume", mVolumeSlider);
    mOpacityAttach   = std::make_unique<SliderAttachment>(apvts, "opacity", mOpacitySlider);
    mLoopAttach      = std::make_unique<ButtonAttachment>(apvts, "loopEnabled", mLoopButton);

    setSize(640, 520);
}

VideoSyncEditor::~VideoSyncEditor() {}

void VideoSyncEditor::loadVideo()
{
    auto* chooser = new juce::FileChooser("Load Video File", juce::File(),
        "*.mp4;*.mov;*.avi;*.mkv;*.webm;*.flv;*.wmv");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc)
        {
            juce::File file = fc.getResult();
            if (file != juce::File())
            {
                mProcessor.loadVideoFile(file.getFullPathName());
                mFileNameLabel.setText(file.getFileName(), juce::dontSendNotification);

                const VideoInfo& vi = mProcessor.getVideoInfo();
                auto* loopEndParam = mProcessor.getAPVTS().getParameter("loopEnd");
                if (loopEndParam && vi.duration > 0.0)
                    loopEndParam->setValueNotifyingHost((float)(vi.duration / loopEndParam->getNormalisableRange().getRange().getEnd()));

                mPreview.startPreview();
            }
            juce::MessageManager::callAsync([chooser] { delete chooser; });
        });
}

void VideoSyncEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(22, 25, 34));
}

void VideoSyncEditor::resized()
{
    auto area = getLocalBounds().reduced(8, 4);

    mTitleLabel.setBounds(area.removeFromTop(20));
    area.removeFromTop(4);

    // Video preview area
    auto videoArea = area.removeFromTop(area.getWidth() * 9 / 16);
    videoArea = videoArea.reduced(0, 0).withTrimmedBottom(4);
    mPreview.setBounds(videoArea);
    area.removeFromTop(4);

    // Control rows
    int rowH = 24;
    int gap = 4;

    // Row 1: Load button + filename
    {
        auto row = area.removeFromTop(rowH);
        mLoadButton.setBounds(row.removeFromLeft(100));
        mFileNameLabel.setBounds(row.reduced(4, 0));
        area.removeFromTop(gap);
    }

    // Row 2: Loop Start, Loop End
    {
        auto row = area.removeFromTop(rowH);
        int halfW = row.getWidth() / 2;
        mLoopStartLabel.setBounds(row.getX(), row.getY(), 36, rowH);
        mLoopStartSlider.setBounds(row.getX() + 40, row.getY(), halfW - 44, rowH);
        mLoopEndLabel.setBounds(row.getX() + halfW + 4, row.getY(), 36, rowH);
        mLoopEndSlider.setBounds(row.getX() + halfW + 44, row.getY(), halfW - 48, rowH);
        area.removeFromTop(gap);
    }

    // Row 3: Original BPM, Warp Mode, Loop toggle
    {
        auto row = area.removeFromTop(rowH);
        int third = row.getWidth() / 3;
        mOrigBPMLabel.setBounds(row.getX(), row.getY(), 36, rowH);
        mOrigBPMSlider.setBounds(row.getX() + 40, row.getY(), third - 44, rowH);
        mWarpLabel.setBounds(row.getX() + third, row.getY(), 36, rowH);
        mWarpModeCombo.setBounds(row.getX() + third + 40, row.getY(), third - 44, rowH);
        mLoopButton.setBounds(row.getX() + third * 2 + 8, row.getY(), 60, rowH);
        area.removeFromTop(gap);
    }

    // Row 4: Volume, Opacity
    {
        auto row = area.removeFromTop(rowH);
        int halfW = row.getWidth() / 2;
        mVolLabel.setBounds(row.getX(), row.getY(), 36, rowH);
        mVolumeSlider.setBounds(row.getX() + 40, row.getY(), halfW - 44, rowH);
        mOpacityLabel.setBounds(row.getX() + halfW + 4, row.getY(), 48, rowH);
        mOpacitySlider.setBounds(row.getX() + halfW + 56, row.getY(), halfW - 60, rowH);
    }
}
