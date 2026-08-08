#include "VideoSyncVST.h"
#include "VideoSyncEditor.h"

#ifdef _WIN32
    #include <windows.h>
#endif

static juce::AudioProcessorValueTreeState::ParameterLayout createVideoSyncParams()
{
    return {
        std::make_unique<juce::AudioParameterFloat>("filePath",     "File Path",     juce::NormalisableRange<float>(0.f, 1.f, 1.f), 0.f),
        std::make_unique<juce::AudioParameterFloat>("loopStart",    "Loop Start",    juce::NormalisableRange<float>(0.f, 3600.f, 0.01f), 0.f),
        std::make_unique<juce::AudioParameterFloat>("loopEnd",      "Loop End",      juce::NormalisableRange<float>(0.f, 3600.f, 0.01f), 10.f),
        std::make_unique<juce::AudioParameterFloat>("origBPM",      "Original BPM",  juce::NormalisableRange<float>(20.f, 999.f, 0.1f), 120.f),
        std::make_unique<juce::AudioParameterChoice>("warpMode",    "Warp Mode",
            juce::StringArray{"Re-Pitch", "Beats", "Tones", "Texture", "Complex"}, 4),
        std::make_unique<juce::AudioParameterFloat>("volume",       "Volume",        juce::NormalisableRange<float>(0.f, 2.f, 0.001f), 1.f),
        std::make_unique<juce::AudioParameterFloat>("opacity",      "Opacity",       juce::NormalisableRange<float>(0.f, 1.f, 0.01f), 1.f),
        std::make_unique<juce::AudioParameterBool>("loopEnabled",   "Loop",          true),
    };
}

VideoSyncVST::VideoSyncVST()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), false)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , mAPVTS(*this, nullptr, "VideoSync", createVideoSyncParams())
{
    mFilePathParam    = mAPVTS.getRawParameterValue("filePath");
    mLoopStartParam   = mAPVTS.getRawParameterValue("loopStart");
    mLoopEndParam     = mAPVTS.getRawParameterValue("loopEnd");
    mOrigBPMParam     = mAPVTS.getRawParameterValue("origBPM");
    mWarpModeParam    = mAPVTS.getRawParameterValue("warpMode");
    mVolumeParam      = mAPVTS.getRawParameterValue("volume");
    mOpacityParam     = mAPVTS.getRawParameterValue("opacity");
    mLoopEnabledParam = mAPVTS.getRawParameterValue("loopEnabled");
}

VideoSyncVST::~VideoSyncVST()
{
    mDecoder.close();
}

void VideoSyncVST::loadVideoFile(const juce::String& path)
{
    if (path.isEmpty()) return;

    if (!IsFFmpegLoaded())
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "FFmpeg Not Loaded",
            "FFmpeg DLLs could not be loaded.\n\nMake sure avformat-63.dll, avcodec-63.dll, avutil-61.dll, "
            "swscale-10.dll, and swresample-7.dll are in the same folder as the plugin.");
        return;
    }

    mDecoder.close();
    mHasVideo.store(false);
    mHasAudio.store(false);

    try
    {
        if (!mDecoder.open(path))
        {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                "Video Error", "Could not open video file:\n" + path);
            return;
        }
    }
    catch (...)
    {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Video Error", "Unexpected error opening video file.");
        return;
    }

    const AudioInfo& ai = mDecoder.getAudioInfo();
    const VideoInfo& vi = mDecoder.getVideoInfo();

    mHasAudio.store(ai.sampleRate > 0);
    mHasVideo.store(vi.width > 0);
    mVideoInfo = vi;

    if (vi.duration > 0.0)
    {
        auto* loopEnd = mAPVTS.getParameter("loopEnd");
        if (loopEnd)
            loopEnd->setValueNotifyingHost((float)(vi.duration / loopEnd->getNormalisableRange().getRange().getEnd()));
    }
}

void VideoSyncVST::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    mSampleRate = sampleRate;
    mSamplesPerBlock = samplesPerBlock;

    const AudioInfo& ai = mDecoder.getAudioInfo();
    mAudioChannels = ai.channels > 0 ? ai.channels : 2;
    int srcSampleRate = mDecoder.getAudioSampleRate();

    WarpSettings ws;
    ws.originalBPM = mOrigBPMParam->load();
    ws.warpMode = (int)mWarpModeParam->load();
    ws.sampleRate = srcSampleRate;
    ws.numChannels = mAudioChannels;
    mWarp.prepare(ws);

    // Audio buffer: 2 seconds of source audio
    mAudioBuf.resize((size_t)(srcSampleRate * mAudioChannels * 2));
    mAudioBufPos = 0;

    mLastTransportTime = 0.0;
    mLastPlaying = false;
}

void VideoSyncVST::releaseResources()
{
    mWarp.reset();
}

bool VideoSyncVST::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void VideoSyncVST::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    if (!mHasAudio.load() && !mHasVideo.load())
        return;

    auto playHead = getPlayHead();
    if (!playHead) return;

    auto posInfo = playHead->getPosition();
    if (!posInfo.hasValue()) return;

    bool isPlaying = posInfo->getIsPlaying();
    double ppqPos = 0.0;
    double bpm = 120.0;
    double timeInSecs = 0.0;
    {
        auto optPpq = posInfo->getPpqPosition();
        if (optPpq.hasValue()) ppqPos = *optPpq;
        auto optBpm = posInfo->getBpm();
        if (optBpm.hasValue()) bpm = *optBpm;
        auto optTime = posInfo->getTimeInSeconds();
        if (optTime.hasValue()) timeInSecs = *optTime;
    }

    float loopStart = mLoopStartParam->load();
    float loopEnd = mLoopEndParam->load();
    bool loopEnabled = mLoopEnabledParam->load() > 0.5f;
    double loopLen = (double)(loopEnd - loopStart);
    if (loopLen <= 0.0) loopLen = 0.01;

    // Update warp BPM
    mWarp.setHostBPM(bpm);
    double stretchRatio = mWarp.getStretchRatio();

    // Calculate video position from transport
    // If just started or looped around, reset position
    double videoTime;
    if (!mLastPlaying && isPlaying)
    {
        // Transport started: video from loop start
        videoTime = (double)loopStart;
    }
    else if (mLastPlaying && isPlaying)
    {
        double dt = timeInSecs - mLastTransportTime;
        if (dt < 0.0 || dt > 1.0) dt = 0.0;
        videoTime = mCurrentVideoTime.load() + dt;
    }
    else
    {
        videoTime = mCurrentVideoTime.load();
    }

    // Loop wrapping for video time
    if (loopEnabled)
    {
        double loopBase = videoTime - (double)loopStart;
        double wrapped = std::fmod(loopBase, loopLen);
        if (wrapped < 0.0) wrapped += loopLen;
        videoTime = (double)loopStart + wrapped;
    }

    mCurrentVideoTime.store(videoTime);
    mWarpedVideoTime.store(mWarp.mapVideoTimeToSource(videoTime, loopStart, loopEnd, mVideoInfo.duration));
    mLastTransportTime = timeInSecs;
    mLastPlaying = isPlaying;

    if (!isPlaying)
    {
        // Video frame at current position (for pause display)
        if (mHasVideo.load())
            mDecoder.decodeVideoFrameAt(videoTime);
        return;
    }

    // Audio processing
    if (!mHasAudio.load())
        return;

    int srcSampleRate = mDecoder.getAudioSampleRate();
    int samplesPerBlock = buffer.getNumSamples();
    float volume = mVolumeParam->load();
    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);

    int outOffset = 0;

    while (outOffset < samplesPerBlock)
    {
        // Refill audio buffer if needed
        int readyInBuf = (int)mAudioBuf.size() - mAudioBufPos;
        if (readyInBuf < samplesPerBlock)
        {
            // Compact buffer
            if (mAudioBufPos > 0 && readyInBuf > 0)
            {
                std::memmove(mAudioBuf.data(), mAudioBuf.data() + mAudioBufPos,
                    (size_t)readyInBuf * sizeof(float));
            }
            mAudioBufPos = 0;
            readyInBuf = (int)mAudioBuf.size();

            double decodeTime = 0.0;
            int decoded = mDecoder.decodeAudio(
                mAudioBuf.data() + readyInBuf,
                ((int)mAudioBuf.size() - readyInBuf) / mAudioChannels,
                decodeTime);

            if (decoded <= 0)
            {
                // End of file: reset to loop start if looping
                if (loopEnabled)
                {
                    mDecoder.seek((double)loopStart);
                    decoded = mDecoder.decodeAudio(
                        mAudioBuf.data(),
                        (int)mAudioBuf.size() / mAudioChannels,
                        decodeTime);
                    mAudioBufPos = 0;
                }
                if (decoded <= 0) break;
            }
        }

        // Warp/stretch audio
        int samplesAvailable = ((int)mAudioBuf.size() - mAudioBufPos) / mAudioChannels;
        int toProcess = juce::jmin(samplesAvailable, samplesPerBlock - outOffset);

        juce::AudioBuffer<float> tempBuf(mAudioChannels, samplesPerBlock);
        tempBuf.clear();
        float* tempOutL = tempBuf.getWritePointer(0);
        float* tempOutR = tempBuf.getWritePointer(1);

        int warped = mWarp.processAudio(
            mAudioBuf.data() + mAudioBufPos,
            toProcess,
            tempOutL,
            samplesPerBlock * mAudioChannels);

        if (mWarp.isRePitch())
        {
            // Re-pitch: stretch ratio affects how many source samples we consume
            // Playback at stretchRatio speed
            int consumed = (int)(toProcess / stretchRatio);
            if (consumed < 1) consumed = 1;
            mAudioBufPos += consumed * mAudioChannels;
            warped = toProcess;
        }
        else
        {
            if (warped > 0)
                mAudioBufPos += toProcess * mAudioChannels;
            else
                mAudioBufPos += mAudioChannels; // consume at least something
        }

        // Write to output
        if (mAudioChannels >= 2)
        {
            for (int i = 0; i < warped && outOffset + i < samplesPerBlock; ++i)
            {
                outL[outOffset + i] += tempOutL[i] * volume;
                outR[outOffset + i] += tempOutR[i] * volume;
            }
        }
        else
        {
            for (int i = 0; i < warped && outOffset + i < samplesPerBlock; ++i)
            {
                outL[outOffset + i] += tempOutL[i] * volume;
                outR[outOffset + i] += tempOutL[i] * volume;
            }
        }
        outOffset += warped;

        if (mAudioBufPos >= (int)mAudioBuf.size())
            break;
    }
}

juce::AudioProcessorEditor* VideoSyncVST::createEditor()
{
    return new VideoSyncEditor(*this);
}

void VideoSyncVST::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = mAPVTS.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VideoSyncVST::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(mAPVTS.state.getType()))
        mAPVTS.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
#ifdef FFMPEG_DYNAMIC
    {
        WCHAR path[MAX_PATH] = {};
        HMODULE self = NULL;
        if (GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)&createPluginFilter, &self) && self)
        {
            if (GetModuleFileNameW(self, path, MAX_PATH))
            {
                size_t len = wcslen(path);
                while (len > 0 && path[len - 1] != L'\\') len--;
                if (len > 0) { path[len - 1] = 0; LoadFFmpegFromDir(path); }
            }
        }
    }
    if (!IsFFmpegLoaded())
    {
        // FFmpeg DLLs not found - plugin will open but loading videos will fail gracefully
    }
#endif
    return new VideoSyncVST();
}
