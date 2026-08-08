#include "SpatialSourceVST.h"
#include "SpatialSourceEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout createSourceParams()
{
    return {
        std::make_unique<juce::AudioParameterFloat>("x",        "X (cm)",     juce::NormalisableRange<float>(-2000.f, 2000.f, 0.1f), 0.f),
        std::make_unique<juce::AudioParameterFloat>("y",        "Y (cm)",     juce::NormalisableRange<float>(-2000.f, 2000.f, 0.1f), -200.f),
        std::make_unique<juce::AudioParameterFloat>("z",        "Z (cm)",     juce::NormalisableRange<float>(0.f, 1000.f, 0.1f), 100.f),
        std::make_unique<juce::AudioParameterFloat>("volume",   "Volume",     juce::NormalisableRange<float>(0.f, 2.f, 0.001f), 1.f),
        std::make_unique<juce::AudioParameterFloat>("occlusion", "Occlusion", juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.f),
        std::make_unique<juce::AudioParameterChoice>("animMode", "Animation",
            juce::StringArray{"Static","Orbit","LFO X","LFO XY","LFO XYZ"}, 0),
        std::make_unique<juce::AudioParameterFloat>("animRate", "Rate",      juce::NormalisableRange<float>(0.f, 5.f, 0.01f), 0.5f),
        std::make_unique<juce::AudioParameterFloat>("animDepth","Depth",     juce::NormalisableRange<float>(0.f, 1.f, 0.001f), 0.5f),
        std::make_unique<juce::AudioParameterBool>("orbitInvert", "Invert", false),
        std::make_unique<juce::AudioParameterChoice>("colorHue", "Color",
            juce::StringArray{"Red","Orange","Yellow","Green","Cyan","Blue","Magenta","White"}, 0),
    };
}

SpatialSourceVST::SpatialSourceVST()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , mAPVTS(*this, nullptr, "SpatialSource", createSourceParams())
{
    mSourceId = SpatialBus::Instance().RegisterSource("Source");

    mXParam           = mAPVTS.getRawParameterValue("x");
    mYParam           = mAPVTS.getRawParameterValue("y");
    mZParam           = mAPVTS.getRawParameterValue("z");
    mVolumeParam      = mAPVTS.getRawParameterValue("volume");
    mOcclusionParam   = mAPVTS.getRawParameterValue("occlusion");
    mAnimModeParam    = mAPVTS.getRawParameterValue("animMode");
    mAnimRateParam    = mAPVTS.getRawParameterValue("animRate");
    mAnimDepthParam   = mAPVTS.getRawParameterValue("animDepth");
    mOrbitInvertParam = mAPVTS.getRawParameterValue("orbitInvert");
    mColorHueParam    = mAPVTS.getRawParameterValue("colorHue");
}

SpatialSourceVST::~SpatialSourceVST()
{
    if (mSourceId != 0)
        SpatialBus::Instance().UnregisterSource(mSourceId);
}

void SpatialSourceVST::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(sampleRate, samplesPerBlock);
}

void SpatialSourceVST::releaseResources() {}

bool SpatialSourceVST::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

void SpatialSourceVST::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused(midi);
    juce::ScopedNoDenormals noDenormals;

    float x         = mXParam->load();
    float y         = mYParam->load();
    float z         = mZParam->load();
    float volume    = mVolumeParam->load();
    float occlusion = mOcclusionParam->load();
    int   animMode  = (int)mAnimModeParam->load();
    float animRate  = mAnimRateParam->load();
    float animDepth = mAnimDepthParam->load();
    bool  orbitInv  = mOrbitInvertParam->load() > 0.5f;

    if (mSourceId != 0 && buffer.getNumChannels() > 0 && buffer.getNumSamples() > 0)
    {
        const float* inputData = buffer.getReadPointer(0);

        float monoBuf[MAX_PROCESS_BUF_SIZE];
        int n = juce::jmin(buffer.getNumSamples(), MAX_PROCESS_BUF_SIZE);
        if (buffer.getNumChannels() >= 2)
        {
            const float* ch1 = buffer.getReadPointer(1);
            for (int i = 0; i < n; ++i)
                monoBuf[i] = (inputData[i] + ch1[i]) * 0.5f;
        }
        else
        {
            for (int i = 0; i < n; ++i)
                monoBuf[i] = inputData[i];
        }

        SpatialBus::Instance().WriteSourceAudio(mSourceId,
            monoBuf, n, x, y, z, volume, occlusion,
            animMode, animRate, animDepth, orbitInv);
    }

    buffer.clear();
}

juce::AudioProcessorEditor* SpatialSourceVST::createEditor()
{
    return new SpatialSourceEditor(*this);
}

void SpatialSourceVST::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = mAPVTS.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void SpatialSourceVST::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(mAPVTS.state.getType()))
        mAPVTS.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpatialSourceVST();
}
