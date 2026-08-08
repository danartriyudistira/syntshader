#include "SpatialSpeakerBridge.h"
#include "SpatialBridgeEditor.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define FPI (float)M_PI

// ============================================================
// SpeakerBridgeAudioCallback
// ============================================================

SpeakerBridgeAudioCallback::SpeakerBridgeAudioCallback()
{
    for (int i = 0; i < 16; ++i)
    {
        mPatches[i].enabled     = true;
        mPatches[i].asioChannel = i;
        mPatches[i].volume      = 0.0f;
    }
    std::memset(mLocalAnimPhases, 0, sizeof(mLocalAnimPhases));
    std::memset(mSpeakerSignals, 0, sizeof(mSpeakerSignals));
    std::memset(mPeakLevels, 0, sizeof(mPeakLevels));
}

void SpeakerBridgeAudioCallback::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device)
    {
        mSampleRate = (float)device->getCurrentSampleRate();
        std::memset(mLocalAnimPhases, 0, sizeof(mLocalAnimPhases));
    }
}

void SpeakerBridgeAudioCallback::audioDeviceStopped()
{
    std::memset(mLocalAnimPhases, 0, sizeof(mLocalAnimPhases));
    std::memset(mSpeakerSignals, 0, sizeof(mSpeakerSignals));
    std::memset(mPeakLevels, 0, sizeof(mPeakLevels));
    mActiveSourceCount = 0;
}

float SpeakerBridgeAudioCallback::softLimit(float x, float knee)
{
    float ax = std::fabs(x);
    if (ax <= knee) return x;
    float over = (ax - knee) / (1.0f - knee);
    float compressed = knee + (1.0f - knee) * over / (1.0f + over * 2.0f);
    return (x > 0.0f) ? compressed : -compressed;
}

void SpeakerBridgeAudioCallback::rebuildSpeakers(float roomW, float roomD, int numSpk)
{
    mSpeakerPositions.clear();
    mSpeakerSPL.clear();

    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    float halfW = roomW * 0.5f;
    float halfD = roomD * 0.5f;

    auto& bus = SpatialBus::Instance();
    auto* busSpk = bus.GetDataPtr()->speakers;

    for (int i = 0; i < numSpk && i < kMaxSpeakers; ++i)
    {
        if (busSpk[i].custom)
        {
            mSpeakerPositions.push_back({busSpk[i].x, busSpk[i].y});
            mSpeakerSPL.push_back(bus.GetDataPtr()->spl);
        }
        else
        {
            float sx, sy;
            if (numSpk == 2)
            {
                sx = (i == 0) ? -halfW * 0.6f : halfW * 0.6f;
                sy = 0;
            }
            else if (numSpk == 4)
            {
                float angle = (float)i / numSpk * FPI * 2 - FPI * 0.75f;
                sx = std::cos(angle) * halfW * 0.7f;
                sy = std::sin(angle) * halfD * 0.7f;
            }
            else
            {
                float startAngle = -FPI * 0.8f;
                float endAngle   = FPI * 0.8f;
                float t = (numSpk > 1) ? (float)i / (numSpk - 1) : 0.5f;
                float angle = startAngle + t * (endAngle - startAngle);
                sx = std::cos(angle) * halfW * 0.7f;
                sy = std::sin(angle) * halfD * 0.7f;
            }
            mSpeakerPositions.push_back({sx, sy});
            mSpeakerSPL.push_back(bus.GetDataPtr()->spl);
            busSpk[i].x = sx;
            busSpk[i].y = sy;
        }
    }
    for (int i = numSpk; i < MAX_SPEAKERS; ++i)
    {
        busSpk[i].custom = false;
        busSpk[i].x = 0.0f;
        busSpk[i].y = 0.0f;
    }
}

void SpeakerBridgeAudioCallback::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context)
{
    juce::ignoreUnused(inputChannelData, numInputChannels, context);

    // Clear output buffers
    for (int ch = 0; ch < numOutputChannels; ++ch)
        std::memset(outputChannelData[ch], 0, (size_t)numSamples * sizeof(float));

    if (numSamples <= 0 || numSamples > kMaxBlockSize)
        return;

    // Clear internal speaker buffers
    for (int spk = 0; spk < kMaxSpeakers; ++spk)
        std::memset(mSpeakerSignals[spk], 0, (size_t)numSamples * sizeof(float));

    // Read shared memory
    auto& bus = SpatialBus::Instance();
    auto* data = bus.GetDataPtr();
    if (!data || data->magic != 0x53504154)
        return;

    float roomW      = data->roomWidth;
    float roomD      = data->roomDepth;
    float userX      = data->userX;
    float userY      = data->userY;
    float userZ      = data->userZ;
    float spl        = data->spl;
    float srcSR      = data->sourceSampleRate;
    int   numSpk     = data->numSpeakers;

    // Clamp numSpk
    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    numSpk = spkCounts[juce::jlimit(0, 8, numSpk - 2 < 0 ? 0 :
        numSpk == 4 ? 1 : numSpk == 5 ? 2 : numSpk == 6 ? 3 :
        numSpk == 7 ? 4 : numSpk == 8 ? 5 : numSpk == 10 ? 6 :
        numSpk == 12 ? 7 : 8)];

    rebuildSpeakers(roomW, roomD, numSpk);

    float splGain = std::pow(10.0f, (spl - 85.0f) / 20.0f);
    float srRatio = (srcSR > 0.0f && mSampleRate > 0.0f) ? srcSR / mSampleRate : 1.0f;

    int blockSize = numSamples;
    auto* sources = bus.GetSourceSlots();
    int numSrc = bus.GetSourceCount();

    int newActiveCount = 0;
    int si = 0;
    for (int srcIdx = 0; srcIdx < MAX_SPATIAL_SOURCES && si < numSrc; ++srcIdx)
    {
        if (!sources[srcIdx].active || !sources[srcIdx].hasAudio)
            continue;
        si++;
        newActiveCount++;

        const auto& src = sources[srcIdx];
        float srcX = src.x, srcY = src.y, srcZ = src.z;

        // Animation (local phase)
        if (src.animMode != 0)
        {
            float& phase = mLocalAnimPhases[srcIdx];
            phase += src.animRate * blockSize / mSampleRate * 2.0f * FPI;
            if (phase > FPI * 2) phase -= FPI * 2;
            float d = src.animDepth;
            float p = phase;
            switch (src.animMode)
            {
            case 1: {
                float dir = src.orbitInvert ? -1.0f : 1.0f;
                srcX = src.x + std::cos(p) * d * 500 * dir;
                srcY = src.y + std::sin(p) * d * 500;
            } break;
            case 2: srcX = src.x + std::sin(p) * d * 300; break;
            case 3: srcX = src.x + std::sin(p) * d * 300; srcY = src.y + std::cos(p * 0.7f) * d * 150; break;
            case 4: srcX = src.x + std::sin(p) * d * 300; srcY = src.y + std::sin(p * 0.7f + 1.0f) * d * 150; srcZ = src.z + std::cos(p * 0.5f) * d * 150; break;
            }
        }

        float dx = srcX - userX;
        float dy = srcY - userY;
        float dz = srcZ - userZ;
        float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        float distAttn = 1.0f / (1.0f + dist * 0.002f);
        float occlusionGain = 1.0f - src.occlusion * 0.8f;
        float objAngle = std::atan2(dy, dx);

        for (int s = 0; s < blockSize; ++s)
        {
            float inIdx = (float)s / blockSize * src.bufferSize * srRatio;
            int idx0 = (int)inIdx;
            float frac = inIdx - idx0;
            idx0 = juce::jlimit(0, src.bufferSize - 1, idx0);
            int idx1 = juce::jmin(idx0 + 1, src.bufferSize - 1);
            float sample = (src.audioBuffer[idx0] * (1.0f - frac) +
                            src.audioBuffer[idx1] * frac) * src.volume * distAttn * occlusionGain;

            // VBAP to each speaker
            for (int spk = 0; spk < numSpk; ++spk)
            {
                float spkDx = mSpeakerPositions[spk].x - userX;
                float spkDy = mSpeakerPositions[spk].y - userY;
                float spkAngle = std::atan2(spkDy, spkDx);
                float angleDiff = objAngle - spkAngle;
                while (angleDiff > FPI) angleDiff -= 2 * FPI;
                while (angleDiff < -FPI) angleDiff += 2 * FPI;
                float vbapGain = std::max(0.0f, std::cos(angleDiff * 0.5f));
                vbapGain = std::pow(vbapGain, 1.5f);

                float spkDist = std::sqrt(spkDx * spkDx + spkDy * spkDy);
                float spkDistAttn = 1.0f / (1.0f + spkDist * 0.002f);
                float spkSpl = (spk < (int)mSpeakerSPL.size()) ? mSpeakerSPL[spk] : spl;
                float spkSplGain = std::pow(10.0f, (spkSpl - 85.0f) / 20.0f);
                float spkSample = sample * distAttn * vbapGain * splGain * spkSplGain * spkDistAttn;

                mSpeakerSignals[spk][s] += spkSample;
            }
        }
    }
    mActiveSourceCount = newActiveCount;

    // Soft limiting per speaker channel
    for (int spk = 0; spk < kMaxSpeakers; ++spk)
    {
        float peak = 0.001f;
        for (int s = 0; s < blockSize; ++s)
            peak = std::max(peak, std::fabs(mSpeakerSignals[spk][s]));
        if (peak > 0.95f)
        {
            float sc = 0.9f / peak;
            for (int s = 0; s < blockSize; ++s)
                mSpeakerSignals[spk][s] *= sc;
        }
        for (int s = 0; s < blockSize; ++s)
            mSpeakerSignals[spk][s] = softLimit(mSpeakerSignals[spk][s], 0.85f);
    }

    // Route to ASIO outputs via patch matrix
    for (int spk = 0; spk < kMaxSpeakers; ++spk)
    {
        if (!mPatches[spk].enabled)
            continue;

        int asioCh = mPatches[spk].asioChannel;
        if (asioCh < 0 || asioCh >= numOutputChannels)
            continue;

        float volLin = std::pow(10.0f, mPatches[spk].volume / 20.0f);
        float* dst = outputChannelData[asioCh];
        for (int s = 0; s < blockSize; ++s)
            dst[s] += mSpeakerSignals[spk][s] * volLin;
    }

    // Update peak meters
    for (int ch = 0; ch < 16; ++ch)
    {
        float peak = mPeakLevels[ch] * 0.9f;
        if (ch < numOutputChannels)
        {
            float* buf = outputChannelData[ch];
            for (int s = 0; s < blockSize; ++s)
                peak = std::max(peak, std::fabs(buf[s]));
        }
        mPeakLevels[ch] = peak;
    }
}

// ============================================================
// SpatialSpeakerBridgeApp
// ============================================================

SpatialSpeakerBridgeApp::SpatialSpeakerBridgeApp()
{
    juce::PropertiesFile::Options opts;
    opts.applicationName     = "SpatialBridge";
    opts.filenameSuffix      = ".xml";
    opts.folderName          = "Syntetika";
    opts.osxLibrarySubFolder = "Application Support";
    opts.storageFormat       = juce::PropertiesFile::storeAsXML;

    mAppProperties.reset(new juce::ApplicationProperties());
    mAppProperties->setStorageParameters(opts);
}

juce::File SpatialSpeakerBridgeApp::getConfigFile() const
{
    return mAppProperties->getUserSettings()->getFile().getSiblingFile(kConfigFile);
}

void SpatialSpeakerBridgeApp::initialise(const juce::String& commandLine)
{
    juce::ignoreUnused(commandLine);

    loadConfig();

    juce::String err = mDeviceManager.initialiseWithDefaultDevices(0, 2);

    auto* editor = new SpatialBridgeEditor(*this);
    mDeviceManager.addChangeListener(editor);
}

void SpatialSpeakerBridgeApp::shutdown()
{
    mDeviceManager.closeAudioDevice();
    saveConfig();
    mAppProperties->closeFiles();
}

void SpatialSpeakerBridgeApp::systemRequestedQuit()
{
    quit();
}

void SpatialSpeakerBridgeApp::saveConfig()
{
    juce::XmlElement root("SpatialBridgeConfig");

    auto* dev = mDeviceManager.getCurrentAudioDevice();
    if (dev)
    {
        auto* devEl = new juce::XmlElement("AudioDevice");
        devEl->setAttribute("name",       dev->getName());
        devEl->setAttribute("sampleRate", (int)dev->getCurrentSampleRate());
        devEl->setAttribute("bufferSize", dev->getCurrentBufferSizeSamples());
        root.addChildElement(devEl);
    }

    auto* patchesEl = new juce::XmlElement("SpeakerPatches");
    for (int i = 0; i < 16; ++i)
    {
        auto& p = mAudioCallback.mPatches[i];
        auto* pe = new juce::XmlElement("Patch");
        pe->setAttribute("virtual", i);
        pe->setAttribute("enabled", p.enabled ? 1 : 0);
        pe->setAttribute("asio",    p.asioChannel);
        pe->setAttribute("volume",  p.volume);
        patchesEl->addChildElement(pe);
    }
    root.addChildElement(patchesEl);

    root.writeTo(getConfigFile());
}

void SpatialSpeakerBridgeApp::loadConfig()
{
    juce::File f = getConfigFile();
    if (!f.existsAsFile())
    {
        // Apply device defaults
        auto* dev = mDeviceManager.getCurrentAudioDevice();
        int maxCh = dev ? juce::jmin(16, dev->getOutputChannelNames().size()) : 2;
        for (int i = 0; i < 16; ++i)
        {
            mAudioCallback.mPatches[i].enabled     = (i < maxCh);
            mAudioCallback.mPatches[i].asioChannel = i;
            mAudioCallback.mPatches[i].volume      = 0.0f;
        }
        return;
    }

    auto xml = juce::XmlDocument::parse(f);
    if (!xml || !xml->hasTagName("SpatialBridgeConfig"))
        return;

    auto* devEl = xml->getChildByName("AudioDevice");
    if (devEl)
    {
        juce::String devName = devEl->getStringAttribute("name");
        int sr   = devEl->getIntAttribute("sampleRate", 44100);
        int buf  = devEl->getIntAttribute("bufferSize", 256);

        auto& dm = mDeviceManager;
        auto setup = dm.getAudioDeviceSetup();
        setup.sampleRate = sr;
        setup.bufferSize = buf;
        setup.outputDeviceName = devName;
        dm.setAudioDeviceSetup(setup, true);
    }

    auto* patchesEl = xml->getChildByName("SpeakerPatches");
    if (patchesEl)
    {
        for (int i = 0; i < 16; ++i)
        {
            auto& p = mAudioCallback.mPatches[i];
            p.enabled     = true;
            p.asioChannel = i;
            p.volume      = 0.0f;
        }
        for (auto* pe : patchesEl->getChildIterator())
        {
            if (pe->hasTagName("Patch"))
            {
                int idx = pe->getIntAttribute("virtual", -1);
                if (idx >= 0 && idx < 16)
                {
                    auto& p = mAudioCallback.mPatches[idx];
                    p.enabled     = pe->getIntAttribute("enabled", 1) != 0;
                    p.asioChannel = pe->getIntAttribute("asio", idx);
                    p.volume      = (float)pe->getDoubleAttribute("volume", 0.0);
                }
            }
        }
    }
}

START_JUCE_APPLICATION(SpatialSpeakerBridgeApp)
