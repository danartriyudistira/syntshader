#include "SpatialRenderVST.h"
#include "SpatialRenderEditor.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define FPI (float)M_PI

static juce::AudioProcessorValueTreeState::ParameterLayout createRenderParams()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>("roomW",  "Room W (cm)",  juce::NormalisableRange<float>(100.f, 2000.f, 1.f), 600.f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("roomD",  "Room D (cm)",  juce::NormalisableRange<float>(100.f, 2000.f, 1.f), 500.f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("roomH",  "Room H (cm)",  juce::NormalisableRange<float>(50.f, 1000.f, 1.f), 300.f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("userX",  "User X (cm)",  juce::NormalisableRange<float>(-2000.f, 2000.f, 0.1f), 0.f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("userY",  "User Y (cm)",  juce::NormalisableRange<float>(-2000.f, 2000.f, 0.1f), -100.f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("userZ",  "User Z (cm)",  juce::NormalisableRange<float>(0.f, 500.f, 0.1f), 170.f));
    layout.add(std::make_unique<juce::AudioParameterChoice>("speakers", "Speakers",
        juce::StringArray{"2","4","5","6","7","8","10","12","16"}, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>("spl",    "SPL (dB)",     juce::NormalisableRange<float>(70.f, 100.f, 0.1f), 85.f));
    layout.add(std::make_unique<juce::AudioParameterBool>("hrtfEnabled",  "HRTF",   true));
    layout.add(std::make_unique<juce::AudioParameterChoice>("hrtfQuality", "HRTF Q",
        juce::StringArray{"ITD","ITD+ILD","Full"}, 2));
    layout.add(std::make_unique<juce::AudioParameterFloat>("headRad", "Head R (cm)", juce::NormalisableRange<float>(5.f, 15.f, 0.01f), 8.75f));
    layout.add(std::make_unique<juce::AudioParameterBool>("roomFx",     "Room FX",  false));
    layout.add(std::make_unique<juce::AudioParameterFloat>("reverbMix", "Rev Mix",   juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.3f));

    for (int i = 0; i < SpatialRenderVST::kMaxSpeakers; ++i)
    {
        juce::String id = "spkCh" + juce::String(i);
        juce::String nm = "S" + juce::String(i + 1) + " Out";
        layout.add(std::make_unique<juce::AudioParameterInt>(id, nm, 0, SpatialRenderVST::kMaxOutChannels - 1, i + 1));
    }

    return layout;
}

SpatialRenderVST::SpatialRenderVST()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::discreteChannels(kMaxOutChannels), true))
    , mAPVTS(*this, nullptr, "SpatialRender", createRenderParams())
{
    mRoomWParam        = mAPVTS.getRawParameterValue("roomW");
    mRoomDParam        = mAPVTS.getRawParameterValue("roomD");
    mRoomHParam        = mAPVTS.getRawParameterValue("roomH");
    mUserXParam        = mAPVTS.getRawParameterValue("userX");
    mUserYParam        = mAPVTS.getRawParameterValue("userY");
    mUserZParam        = mAPVTS.getRawParameterValue("userZ");
    mNumSpkParam       = mAPVTS.getRawParameterValue("speakers");
    mSPLParam          = mAPVTS.getRawParameterValue("spl");
    mHRTFEnabledParam  = mAPVTS.getRawParameterValue("hrtfEnabled");
    mHRTFQualityParam  = mAPVTS.getRawParameterValue("hrtfQuality");
    mHeadRadiusParam   = mAPVTS.getRawParameterValue("headRad");
    mRoomFxParam       = mAPVTS.getRawParameterValue("roomFx");
    mReverbMixParam    = mAPVTS.getRawParameterValue("reverbMix");

    for (int i = 0; i < kMaxSpeakers; ++i)
    {
        juce::String id = "spkCh" + juce::String(i);
        mSpeakerChParams[i] = mAPVTS.getRawParameterValue(id);
        mSpeakerChannels[i] = (i < 2) ? (i + 1) : 0;
    }
}

SpatialRenderVST::~SpatialRenderVST() {}

void SpatialRenderVST::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    mSampleRate = (float)sampleRate;
    SpatialBus::Instance().SetSourceSampleRate(mSampleRate);
    mReverbIdx = 0;
    std::memset(mCombL1Buf, 0, sizeof(mCombL1Buf));
    std::memset(mCombL2Buf, 0, sizeof(mCombL2Buf));
    std::memset(mCombR1Buf, 0, sizeof(mCombR1Buf));
    std::memset(mCombR2Buf, 0, sizeof(mCombR2Buf));
    std::memset(mApLBuf, 0, sizeof(mApLBuf));
    std::memset(mApRBuf, 0, sizeof(mApRBuf));
    std::memset(mHRTFStates, 0, sizeof(mHRTFStates));
    std::memset(mSpeakerSignals, 0, sizeof(mSpeakerSignals));
    std::memset(mDirectOutL, 0, sizeof(mDirectOutL));
    std::memset(mDirectOutR, 0, sizeof(mDirectOutR));
}

void SpatialRenderVST::releaseResources() {}

bool SpatialRenderVST::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainInputChannels() > 2)
        return false;
    // Accept any output channel count up to our max
    return layouts.getMainOutputChannels() > 0 && layouts.getMainOutputChannels() <= kMaxOutChannels;
}

int SpatialRenderVST::computeActiveSpeakerOutputs() const
{
    int count = 0;
    // Count unique output channels used by speakers (skipping 1,2 = binaural)
    bool used[kMaxOutChannels] = {};
    used[0] = used[1] = true; // ch 1 and 2 are always binaural
    for (int i = 0; i < mNumSpeakers; ++i)
    {
        int ch = mSpeakerChannels[i];
        if (ch > 2 && ch < kMaxOutChannels && !used[ch])
        {
            used[ch] = true;
            count++;
        }
    }
    return count;
}

void SpatialRenderVST::rebuildSpeakers()
{
    mSpeakerPositions.clear();
    mSpeakerSPL.clear();

    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    int nIdx = juce::jlimit(0, 8, (int)mNumSpkParam->load());
    int n = spkCounts[nIdx];
    mNumSpeakers = n;
    float halfW = mRoomWParam->load() * 0.5f;
    float halfD = mRoomDParam->load() * 0.5f;
    float spl = mSPLParam->load();

    auto& bus = SpatialBus::Instance();
    auto* busSpk = bus.GetDataPtr()->speakers;

    for (int i = 0; i < n && i < kMaxSpeakers; ++i)
    {
        if (busSpk[i].custom)
        {
            mSpeakerPositions.push_back({busSpk[i].x, busSpk[i].y});
            mSpeakerSPL.push_back(spl);
        }
        else
        {
            float sx, sy;
            if (n == 2)
            {
                sx = (i == 0) ? -halfW * 0.6f : halfW * 0.6f;
                sy = 0;
            }
            else if (n == 4)
            {
                float angle = (float)i / n * FPI * 2 - FPI * 0.75f;
                sx = std::cos(angle) * halfW * 0.7f;
                sy = std::sin(angle) * halfD * 0.7f;
            }
            else
            {
                float startAngle = -FPI * 0.8f;
                float endAngle = FPI * 0.8f;
                float t = (n > 1) ? (float)i / (n - 1) : 0.5f;
                float angle = startAngle + t * (endAngle - startAngle);
                sx = std::cos(angle) * halfW * 0.7f;
                sy = std::sin(angle) * halfD * 0.7f;
            }
            mSpeakerPositions.push_back({sx, sy});
            mSpeakerSPL.push_back(spl);
            busSpk[i].x = sx;
            busSpk[i].y = sy;
        }
    }
    for (int i = n; i < MAX_SPEAKERS; ++i)
    {
        busSpk[i].custom = false;
        busSpk[i].x = 0.0f;
        busSpk[i].y = 0.0f;
    }
}

float SpatialRenderVST::softLimit(float x, float knee)
{
    float ax = std::fabs(x);
    if (ax <= knee) return x;
    float over = (ax - knee) / (1.0f - knee);
    float compressed = knee + (1.0f - knee) * over / (1.0f + over * 2.0f);
    return (x > 0.0f) ? compressed : -compressed;
}

void SpatialRenderVST::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;

    int blockSize = buffer.getNumSamples();
    int numOutChannels = buffer.getNumChannels();
    mLastNumOutChannels = numOutChannels;
    if (blockSize == 0 || numOutChannels < 2) return;

    // Read parameters
    for (int i = 0; i < kMaxSpeakers; ++i)
        mSpeakerChannels[i] = juce::jlimit(0, kMaxOutChannels - 1, (int)mSpeakerChParams[i]->load());

    float roomW   = mRoomWParam->load();
    float roomD   = mRoomDParam->load();
    float roomH   = mRoomHParam->load();
    float userX   = mUserXParam->load();
    float userY   = mUserYParam->load();
    float userZ   = mUserZParam->load();
    float spl     = mSPLParam->load();
    bool  hrtfOn  = mHRTFEnabledParam->load() > 0.5f;
    int   hrtfQ   = (int)mHRTFQualityParam->load();
    float headR   = mHeadRadiusParam->load();
    bool  roomFx  = mRoomFxParam->load() > 0.5f;
    float revMix  = mReverbMixParam->load();

    static const int spkCounts[] = {2, 4, 5, 6, 7, 8, 10, 12, 16};
    int nIdx = juce::jlimit(0, 8, (int)mNumSpkParam->load());
    int numSpk = spkCounts[nIdx];
    mNumSpeakers = numSpk;

    rebuildSpeakers();

    float splGain = std::pow(10.0f, (spl - 85.0f) / 20.0f);

    // Clear buffers
    std::memset(mDirectOutL, 0, MAX_PROCESS_BUF_SIZE * sizeof(float));
    std::memset(mDirectOutR, 0, MAX_PROCESS_BUF_SIZE * sizeof(float));
    for (int spk = 0; spk < kMaxSpeakers; ++spk)
        std::memset(mSpeakerSignals[spk], 0, MAX_PROCESS_BUF_SIZE * sizeof(float));

    // --- Process sources ---
    {
        auto& bus = SpatialBus::Instance();
        auto* sources = bus.GetSourceSlots();
        int numSrc = bus.GetSourceCount();
        int si = 0;
        for (int i = 0; i < MAX_SPATIAL_SOURCES && si < numSrc; ++i)
        {
            if (!sources[i].active || !sources[i].hasAudio) continue;
            si++;

            const auto& src = sources[i];
            float srcX = src.x, srcY = src.y, srcZ = src.z;

            // Animation
            if (src.animMode != 0)
            {
                float animPhase = src.animPhase;
                animPhase += src.animRate * blockSize / mSampleRate * 2.0f * FPI;
                if (animPhase > FPI * 2) animPhase -= FPI * 2;
                float d = src.animDepth;
                float p = animPhase;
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
                sources[i].animPhase = animPhase;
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
                float inIdx = (float)s / blockSize * src.bufferSize;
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

                    int spkCh = mSpeakerChannels[spk];

                    if (spkCh == 0)
                    {
                        // Route to binaural mix
                        float speakerPan = juce::jlimit(-1.0f, 1.0f, mSpeakerPositions[spk].x / (roomW * 0.4f));
                        float panAngle = (speakerPan + 1.0f) * FPI / 4.0f;
                        mDirectOutL[s] += spkSample * std::cos(panAngle);
                        mDirectOutR[s] += spkSample * std::sin(panAngle);
                    }
                    else if (spkCh >= 1 && spkCh < kMaxOutChannels)
                    {
                        if (spkCh == 1)
                            mDirectOutL[s] += spkSample;
                        else if (spkCh == 2)
                            mDirectOutR[s] += spkSample;
                        else
                            mSpeakerSignals[spk][s] += spkSample;
                    }
                }

                // HRTF binaural
                if (hrtfOn)
                {
                    float hdx = srcX - userX;
                    float hdy = srcY - userY;
                    float hdz = srcZ - userZ;
                    float hdist = std::sqrt(hdx * hdx + hdy * hdy + hdz * hdz);
                    float azimuth = std::atan2(hdx, hdy);
                    float elevation = std::atan2(hdz, std::sqrt(hdx * hdx + hdy * hdy));

                    float headAz = azimuth;
                    if (headAz > FPI * 0.5f) headAz = FPI - headAz;
                    else if (headAz < -FPI * 0.5f) headAz = -FPI - headAz;

                    float distGain = 1.0f / (1.0f + hdist * 0.002f);
                    float c = 34300.0f;
                    float cosElev = std::cos(elevation);
                    float itdSec = (headR / c) * (headAz + std::sin(headAz)) * cosElev;
                    if (hdist < 10.0f)
                        itdSec *= 1.0f + (10.0f - hdist) / 10.0f * 0.1f;
                    float itdAbs = std::fabs(itdSec);
                    int itdSamp = (int)(itdAbs * mSampleRate);
                    float itdFrac = (itdAbs * mSampleRate) - itdSamp;
                    itdSamp = juce::jlimit(0, 220, itdSamp);
                    float smp = sample * distGain;

                    auto& hs = mHRTFStates[i];
                    int wp = hs.delayWritePos;
                    hs.delayLineL[wp] = smp;
                    hs.delayLineR[wp] = smp;
                    int writtenPos = wp;
                    wp = (wp + 1) & 255;
                    hs.delayWritePos = wp;

                    float smpL, smpR;
                    if (itdSamp == 0) { smpL = smp; smpR = smp; }
                    else if (headAz > 0.01f)
                    {
                        int rp  = (writtenPos - itdSamp) & 255;
                        int rp2 = (writtenPos - itdSamp - 1) & 255;
                        smpL = hs.delayLineL[rp] * (1.0f - itdFrac) + hs.delayLineL[rp2] * itdFrac;
                        smpR = hs.delayLineR[writtenPos];
                    }
                    else if (headAz < -0.01f)
                    {
                        int rp  = (writtenPos - itdSamp) & 255;
                        int rp2 = (writtenPos - itdSamp - 1) & 255;
                        smpL = hs.delayLineL[writtenPos];
                        smpR = hs.delayLineR[rp] * (1.0f - itdFrac) + hs.delayLineR[rp2] * itdFrac;
                    }
                    else { smpL = smp; smpR = smp; }

                    if (hrtfQ >= 1)
                    {
                        float ildNorm = 2.0f * std::fabs(headAz) / FPI * std::max(0.0f, cosElev);
                        float ildGain = 1.0f - ildNorm * 0.6f;
                        if (headAz > 0.01f) smpL *= ildGain;
                        else if (headAz < -0.01f) smpR *= ildGain;
                    }
                    mDirectOutL[s] += smpL;
                    mDirectOutR[s] += smpR;
                }
            }
        }
    }

    // --- Room reverb ---
    if (roomFx)
    {
        float roomVolume = roomW * roomD * roomH;
        float volumeNorm = roomVolume / 90000000.0f;
        float feedback = juce::jlimit(0.25f, 0.8f, 0.4f + volumeNorm * 0.3f);
        int combDL1 = (int)(kCombL1 * roomW / 600.0f);
        int combDL2 = (int)(kCombL2 * roomD / 500.0f);
        int combDR1 = (int)(kCombR1 * roomW / 600.0f);
        int combDR2 = (int)(kCombR2 * roomD / 500.0f);
        float wetMix = revMix * juce::jlimit(0.15f, 1.0f, 0.3f + volumeNorm * 0.5f);

        for (int s = 0; s < blockSize; ++s)
        {
            float mono = (mDirectOutL[s] + mDirectOutR[s]) * 0.5f;
            int idx = mReverbIdx;

            int cL1 = (idx - combDL1 + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            int cL2 = (idx - combDL2 + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            int aL   = (idx - kApL + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            float cb1 = mCombL1Buf[cL1], cb2 = mCombL2Buf[cL2];
            float cbSumL = cb1 + cb2;
            mCombL1Buf[idx] = mono + cb1 * feedback;
            mCombL2Buf[idx] = mono + cb2 * feedback;
            float apLDelayed = mApLBuf[aL];
            mApLBuf[idx] = cbSumL + apLDelayed * kApGain;
            mDirectOutL[s] += (apLDelayed - cbSumL * kApGain) * wetMix;

            int cR1 = (idx - combDR1 + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            int cR2 = (idx - combDR2 + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            int aR   = (idx - kApR + REVERB_BUF_SIZE) % REVERB_BUF_SIZE;
            float cr1 = mCombR1Buf[cR1], cr2 = mCombR2Buf[cR2];
            float cbSumR = cr1 + cr2;
            mCombR1Buf[idx] = mono + cr1 * feedback;
            mCombR2Buf[idx] = mono + cr2 * feedback;
            float apRDelayed = mApRBuf[aR];
            mApRBuf[idx] = cbSumR + apRDelayed * kApGain;
            mDirectOutR[s] += (apRDelayed - cbSumR * kApGain) * wetMix;

            mReverbIdx = (idx + 1) % REVERB_BUF_SIZE;
        }
    }

    // --- Limiters ---
    auto limitStereo = [&](float* L, float* R)
    {
        float peak = 0.001f;
        for (int s = 0; s < blockSize; ++s) { peak = std::max(peak, std::fabs(L[s])); peak = std::max(peak, std::fabs(R[s])); }
        if (peak > 0.95f) { float sc = 0.88f / peak; for (int s = 0; s < blockSize; ++s) { L[s] *= sc; R[s] *= sc; } }
        for (int s = 0; s < blockSize; ++s) { L[s] = softLimit(L[s], 0.85f); R[s] = softLimit(R[s], 0.85f); }
    };
    limitStereo(mDirectOutL, mDirectOutR);

    for (int spk = 0; spk < kMaxSpeakers; ++spk)
    {
        float peak = 0.001f;
        for (int s = 0; s < blockSize; ++s) peak = std::max(peak, std::fabs(mSpeakerSignals[spk][s]));
        if (peak > 0.95f) { float sc = 0.9f / peak; for (int s = 0; s < blockSize; ++s) mSpeakerSignals[spk][s] *= sc; }
        for (int s = 0; s < blockSize; ++s) mSpeakerSignals[spk][s] = softLimit(mSpeakerSignals[spk][s], 0.85f);
    }

    // --- Output to multi-channel buffer ---
    buffer.clear();

    // Channels 2+: Speaker direct outputs, down-mix to stereo if channel not available
    bool needDownmix = false;
    for (int spk = 0; spk < numSpk; ++spk)
    {
        int ch = mSpeakerChannels[spk];
        if (ch >= 3 && ch < numOutChannels)
        {
            buffer.copyFrom(ch, 0, mSpeakerSignals[spk], blockSize);
        }
        else if (ch >= 3 && numOutChannels >= 2)
        {
            needDownmix = true;
            float spkX = mSpeakerPositions[spk].x;
            float spkY = mSpeakerPositions[spk].y;
            float panNorm = juce::jlimit(-1.0f, 1.0f,
                (spkX - userX) / (roomW * 0.5f + 1.0f));
            float leftGain = std::sqrt(0.5f * (1.0f - panNorm));
            float rightGain = std::sqrt(0.5f * (1.0f + panNorm));
            for (int s = 0; s < blockSize; ++s)
            {
                mDirectOutL[s] += mSpeakerSignals[spk][s] * leftGain;
                mDirectOutR[s] += mSpeakerSignals[spk][s] * rightGain;
            }
        }
    }

    if (needDownmix)
    {
        limitStereo(mDirectOutL, mDirectOutR);
    }

    // Channels 0-1: Binaural L/R
    if (numOutChannels >= 1) buffer.copyFrom(0, 0, mDirectOutL, blockSize);
    if (numOutChannels >= 2) buffer.copyFrom(1, 0, mDirectOutR, blockSize);
}

juce::AudioProcessorEditor* SpatialRenderVST::createEditor()
{
    return new SpatialRenderEditor(*this);
}

void SpatialRenderVST::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = mAPVTS.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SpatialRenderVST::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(mAPVTS.state.getType()))
        mAPVTS.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpatialRenderVST();
}
