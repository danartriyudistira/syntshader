#include "SpatialBridgeEditor.h"

SpatialBridgeEditor::SpatialBridgeEditor(SpatialSpeakerBridgeApp& app)
    : DocumentWindow("Syntetika SpeakerBridge",
                     juce::Desktop::getInstance().getDefaultLookAndFeel()
                         .findColour(juce::ResizableWindow::backgroundColourId),
                     DocumentWindow::allButtons,
                     false)
    , mApp(app)
{
    setResizable(true, true);
    setUsingNativeTitleBar(true);

    // Create content component (required by ResizableWindow - cannot add children directly)
    auto* content = new juce::Component();
    setContentOwned(content, false);

    // Add all components to content (not directly to ResizableWindow)
    mDeviceCombo.reset(new juce::ComboBox("deviceCombo"));
    content->addAndMakeVisible(*mDeviceCombo);
    mDeviceCombo->setTextWhenNothingSelected("Select ASIO Device...");
    mDeviceCombo->addListener(this);

    mSampleRateCombo.reset(new juce::ComboBox("srCombo"));
    content->addAndMakeVisible(*mSampleRateCombo);
    mSampleRateCombo->setTextWhenNothingSelected("Sample Rate");
    mSampleRateCombo->addListener(this);

    mBufferSizeCombo.reset(new juce::ComboBox("bufCombo"));
    content->addAndMakeVisible(*mBufferSizeCombo);
    mBufferSizeCombo->setTextWhenNothingSelected("Buffer Size");
    mBufferSizeCombo->addListener(this);

    mStartStopBtn.reset(new juce::TextButton("Start"));
    content->addAndMakeVisible(*mStartStopBtn);
    mStartStopBtn->addListener(this);

    mSaveBtn.reset(new juce::TextButton("Save Config"));
    content->addAndMakeVisible(*mSaveBtn);
    mSaveBtn->addListener(this);

    mLoadBtn.reset(new juce::TextButton("Load Config"));
    content->addAndMakeVisible(*mLoadBtn);
    mLoadBtn->addListener(this);

    mStatusLabel.reset(new juce::Label());
    content->addAndMakeVisible(*mStatusLabel);
    mStatusLabel->setText("Device: none | Sources: 0", juce::dontSendNotification);
    mStatusLabel->setJustificationType(juce::Justification::centredLeft);

    mPatchPanel.reset(new juce::Component());
    content->addAndMakeVisible(*mPatchPanel);

    for (int i = 0; i < 16; ++i)
    {
        auto& row = mPatchRows[i];

        row.spkLabel.reset(new juce::Label("Spk" + juce::String(i),
                                            "S" + juce::String(i + 1)));
        row.spkLabel->setJustificationType(juce::Justification::centred);
        mPatchPanel->addAndMakeVisible(*row.spkLabel);

        row.enableBtn.reset(new juce::ToggleButton("On"));
        row.enableBtn->addListener(this);
        row.enableBtn->setName("patchEnable_" + juce::String(i));
        mPatchPanel->addAndMakeVisible(*row.enableBtn);

        row.chCombo.reset(new juce::ComboBox("patchCh_" + juce::String(i)));
        row.chCombo->addListener(this);
        row.chCombo->setName("patchCh_" + juce::String(i));
        row.chCombo->setTextWhenNothingSelected("--");
        mPatchPanel->addAndMakeVisible(*row.chCombo);

        row.volSlider.reset(new juce::Slider(juce::Slider::LinearHorizontal,
                                              juce::Slider::TextBoxRight));
        row.volSlider->setRange(-24.0, 12.0, 0.1);
        row.volSlider->setValue(0.0);
        row.volSlider->setName("patchVol_" + juce::String(i));
        row.volSlider->addListener(this);
        mPatchPanel->addAndMakeVisible(*row.volSlider);

        row.volLabel.reset(new juce::Label("volLbl" + juce::String(i), "0.0 dB"));
        row.volLabel->setJustificationType(juce::Justification::centredRight);
        mPatchPanel->addAndMakeVisible(*row.volLabel);
    }

    updateDeviceList();
    updateSampleRates();
    updateBufferSizes();
    applyPatchToUI();

    mApp.getDeviceManager().addChangeListener(this);

    centreWithSize(680, 580);
    setVisible(true);
    startTimerHz(10);
    mInitialised = true;
}

SpatialBridgeEditor::~SpatialBridgeEditor()
{
    stopTimer();
    mApp.getDeviceManager().removeChangeListener(this);
}

void SpatialBridgeEditor::closeButtonPressed()
{
    mApp.systemRequestedQuit();
}

void SpatialBridgeEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    auto* dev = mApp.getDeviceManager().getCurrentAudioDevice();
    if (dev && dev->isOpen())
        mStartStopBtn->setButtonText("Stop");
    else
        mStartStopBtn->setButtonText("Start");

    updateDeviceList();
    updateSampleRates();
    updateBufferSizes();
}

void SpatialBridgeEditor::timerCallback()
{
    refreshStatus();
}

void SpatialBridgeEditor::refreshStatus()
{
    auto& cb = mApp.getCallback();
    int srcCount = cb.getActiveSourceCount();

    auto* dev = mApp.getDeviceManager().getCurrentAudioDevice();
    juce::String status;
    if (dev && dev->isOpen())
        status = "Device: " + dev->getName() + " | SR: " +
                 juce::String((int)dev->getCurrentSampleRate()) + " Hz | Sources: " +
                 juce::String(srcCount) + " | Latency: " +
                 juce::String((int)(dev->getOutputLatencyInSamples() * 1000.0f / dev->getCurrentSampleRate())) + " ms";
    else
        status = "Device: none | Sources: " + juce::String(srcCount);

    mStatusLabel->setText(status, juce::dontSendNotification);
}

void SpatialBridgeEditor::updateDeviceList()
{
    auto& dm = mApp.getDeviceManager();
    const auto& types = dm.getAvailableDeviceTypes();

    int selId = mDeviceCombo->getSelectedId();

    mDeviceCombo->clear(juce::dontSendNotification);

    int id = 1;
    for (auto* t : types)
    {
        t->scanForDevices();
        auto names = t->getDeviceNames();
        for (auto& n : names)
        {
            mDeviceCombo->addItem(t->getTypeName() + ": " + n, id);
            juce::String curName = dm.getCurrentAudioDevice()
                ? dm.getCurrentAudioDevice()->getName() : juce::String();
            if (n == curName)
                selId = id;
            id++;
        }
    }

    if (selId > 0 && selId <= mDeviceCombo->getNumItems())
        mDeviceCombo->setSelectedId(selId, juce::dontSendNotification);
}

void SpatialBridgeEditor::updateSampleRates()
{
    auto* dev = mApp.getDeviceManager().getCurrentAudioDevice();
    if (!dev) { mSampleRateCombo->setEnabled(false); return; }
    mSampleRateCombo->setEnabled(true);

    auto rates = dev->getAvailableSampleRates();
    double current = dev->getCurrentSampleRate();

    mSampleRateCombo->clear(juce::dontSendNotification);
    for (auto r : rates)
    {
        mSampleRateCombo->addItem(juce::String((int)r) + " Hz", (int)r);
        if (r == current)
            mSampleRateCombo->setText(juce::String((int)r) + " Hz", juce::dontSendNotification);
    }
}

void SpatialBridgeEditor::updateBufferSizes()
{
    auto* dev = mApp.getDeviceManager().getCurrentAudioDevice();
    if (!dev) { mBufferSizeCombo->setEnabled(false); return; }
    mBufferSizeCombo->setEnabled(true);

    auto sizes = dev->getAvailableBufferSizes();
    int current = dev->getCurrentBufferSizeSamples();

    mBufferSizeCombo->clear(juce::dontSendNotification);
    for (auto s : sizes)
    {
        mBufferSizeCombo->addItem(juce::String(s) + " samples", s);
        if (s == current)
            mBufferSizeCombo->setText(juce::String(s) + " samples", juce::dontSendNotification);
    }
}

void SpatialBridgeEditor::comboBoxChanged(juce::ComboBox* combo)
{
    if (!mInitialised) return;

    auto& dm = mApp.getDeviceManager();

    if (combo == mDeviceCombo.get())
    {
        juce::String text = combo->getText();
        int colon = text.indexOf(": ");
        juce::String devName = (colon > 0) ? text.substring(colon + 2) : text;
        auto setup = dm.getAudioDeviceSetup();
        setup.outputDeviceName = devName;
        dm.setAudioDeviceSetup(setup, true);
    }
    else if (combo == mSampleRateCombo.get())
    {
        auto setup = dm.getAudioDeviceSetup();
        setup.sampleRate = (double)combo->getSelectedId();
        dm.setAudioDeviceSetup(setup, true);
    }
    else if (combo == mBufferSizeCombo.get())
    {
        auto setup = dm.getAudioDeviceSetup();
        setup.bufferSize = combo->getSelectedId();
        dm.setAudioDeviceSetup(setup, true);
    }
    else
    {
        for (int i = 0; i < 16; ++i)
        {
            if (combo == mPatchRows[i].chCombo.get())
            {
                applyUIPatchToModel(i);
                return;
            }
        }
    }
}

void SpatialBridgeEditor::buttonClicked(juce::Button* btn)
{
    if (btn == mStartStopBtn.get())
    {
        auto& dm = mApp.getDeviceManager();
        auto* dev = dm.getCurrentAudioDevice();

        if (dev && dev->isOpen())
        {
            dm.closeAudioDevice();
            mStartStopBtn->setButtonText("Start");
        }
        else
        {
            dm.addAudioCallback(&mApp.getCallback());
            auto setup = dm.getAudioDeviceSetup();
            juce::String err = dm.initialise(0, 2, nullptr, true,
                                              setup.outputDeviceName, &setup);
            if (err.isNotEmpty())
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon,
                    "Audio Device Error", err);
                return;
            }
            mStartStopBtn->setButtonText("Stop");
            updateSampleRates();
            updateBufferSizes();
        }
    }
    else if (btn == mSaveBtn.get())
    {
        for (int i = 0; i < 16; ++i)
            applyUIPatchToModel(i);
        mApp.saveConfig();
    }
    else if (btn == mLoadBtn.get())
    {
        mApp.loadConfig();
        applyPatchToUI();
    }
    else
    {
        for (int i = 0; i < 16; ++i)
        {
            if (btn == mPatchRows[i].enableBtn.get())
            {
                applyUIPatchToModel(i);
                return;
            }
        }
    }
}

void SpatialBridgeEditor::sliderValueChanged(juce::Slider* slider)
{
    if (!mInitialised) return;

    for (int i = 0; i < 16; ++i)
    {
        if (slider == mPatchRows[i].volSlider.get())
        {
            float val = (float)slider->getValue();
            mPatchRows[i].volLabel->setText(juce::String(val, 1) + " dB", juce::dontSendNotification);
            applyUIPatchToModel(i);
            return;
        }
    }
}

void SpatialBridgeEditor::applyPatchToUI()
{
    auto* dev = mApp.getDeviceManager().getCurrentAudioDevice();
    int maxCh = dev ? dev->getOutputChannelNames().size() : 2;
    juce::StringArray chNames;
    if (dev)
        chNames = dev->getOutputChannelNames();

    for (int i = 0; i < 16; ++i)
    {
        auto& p = mApp.getPatch(i);
        auto& row = mPatchRows[i];

        row.enableBtn->setToggleState(p.enabled, juce::dontSendNotification);

        row.chCombo->clear(juce::dontSendNotification);
        row.chCombo->addItem("none", -1);
        for (int c = 0; c < maxCh; ++c)
        {
            juce::String name = juce::String(c + 1);
            if (c < chNames.size() && chNames[c].isNotEmpty())
                name += ": " + chNames[c];
            row.chCombo->addItem(name, c);
        }

        int selId = -1;
        if (p.enabled && p.asioChannel >= 0 && p.asioChannel < maxCh)
            selId = p.asioChannel;
        if (selId >= 0)
            row.chCombo->setSelectedId(selId, juce::dontSendNotification);

        row.volSlider->setValue(p.volume, juce::dontSendNotification);
        row.volLabel->setText(juce::String(p.volume, 1) + " dB", juce::dontSendNotification);
    }
}

void SpatialBridgeEditor::applyUIPatchToModel(int spkIdx)
{
    if (spkIdx < 0 || spkIdx >= 16) return;
    auto& p  = mApp.getPatch(spkIdx);
    auto& row = mPatchRows[spkIdx];
    p.enabled     = row.enableBtn->getToggleState();
    p.asioChannel = row.chCombo->getSelectedId();
    p.volume      = (float)row.volSlider->getValue();
}

void SpatialBridgeEditor::resized()
{
    auto* content = getContentComponent();
    if (!content) return;
    auto area = content->getLocalBounds().reduced(8);
    int w = area.getWidth();

    auto topBar = area.removeFromTop(28);
    int btnW = 80;
    mDeviceCombo->setBounds(topBar.removeFromLeft(w * 2 / 5));
    topBar.removeFromLeft(4);
    mSampleRateCombo->setBounds(topBar.removeFromLeft(110));
    topBar.removeFromLeft(4);
    mBufferSizeCombo->setBounds(topBar.removeFromLeft(110));
    topBar.removeFromLeft(8);
    mStartStopBtn->setBounds(topBar.removeFromLeft(btnW));
    topBar.removeFromLeft(4);
    mSaveBtn->setBounds(topBar.removeFromLeft(btnW));
    topBar.removeFromLeft(4);
    mLoadBtn->setBounds(topBar.removeFromLeft(btnW));

    area.removeFromTop(6);

    auto bottomBar = area.removeFromBottom(24);
    mStatusLabel->setBounds(bottomBar);

    area.removeFromBottom(4);

    mPatchPanel->setBounds(area);

    auto pa = mPatchPanel->getLocalBounds().reduced(4);
    int rowH = 26;

    for (int i = 0; i < 16; ++i)
    {
        auto r = pa.removeFromTop(rowH);
        mPatchRows[i].spkLabel->setBounds(r.removeFromLeft(36));
        r.removeFromLeft(4);
        mPatchRows[i].enableBtn->setBounds(r.removeFromLeft(36));
        r.removeFromLeft(4);
        mPatchRows[i].chCombo->setBounds(r.removeFromLeft(160));
        r.removeFromLeft(4);
        mPatchRows[i].volLabel->setBounds(r.removeFromRight(50));
        mPatchRows[i].volSlider->setBounds(r);
    }
}
