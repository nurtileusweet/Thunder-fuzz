#include "PluginProcessor.h"
#include "PluginEditor.h"

ThunderFuzzProcessor::ThunderFuzzProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ThunderFuzzProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Envelope Filter
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "envOn", 1 }, "Env On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "envSens", 1 }, "Env Sens", 0.1f, 1.0f, 0.65f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "envRes", 1 }, "Env Res", 0.7f, 8.0f, 3.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "envMix", 1 }, "Env Mix", 0.0f, 1.0f, 0.7f));

    // Fuzz (Garage / Velcro)
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "fuzzOn", 1 }, "Fuzz On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzDrive", 1 }, "Fuzz Drive", 1.0f, 45.0f, 22.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzBias", 1 }, "Fuzz Bias", 0.0f, 0.75f, 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzTone", 1 }, "Fuzz Tone", 600.0f, 7000.0f, 3200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzLevel", 1 }, "Fuzz Level", 0.0f, 1.5f, 0.75f));

    // Overdrive (Mid-Push)
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "odOn", 1 }, "OD On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odDrive", 1 }, "OD Drive", 1.0f, 20.0f, 8.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odMid", 1 }, "OD Mid dB", 0.0f, 12.0f, 6.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odTone", 1 }, "OD Tone", 1000.0f, 9000.0f, 4500.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odLevel", 1 }, "OD Level", 0.0f, 1.5f, 0.8f));

    // IR & Master
    params.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "irOn", 1 }, "IR On", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "outGain", 1 }, "Output", 0.0f, 2.0f, 0.8f));

    return { params.begin(), params.end() };
}

void ThunderFuzzProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    envFilter.prepare(spec);
    envFilter.setType(juce::dsp::StateVariableTPTFilterType::bandpass);
    envFollower = 0.0f;

    fuzzToneFilter.prepare(spec);
    odMidFilter.prepare(spec);
    odToneFilter.prepare(spec);
    irConvolution.prepare(spec);
}

bool ThunderFuzzProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ThunderFuzzProcessor::loadImpulseResponse(const juce::File& file)
{
    if (file.existsAsFile())
    {
        irConvolution.loadImpulseResponse(file,
                                          juce::dsp::Convolution::Stereo::yes,
                                          juce::dsp::Convolution::Trim::yes,
                                          0);
        loadedIRName = file.getFileName();
        irLoaded.store(true);
    }
}

void ThunderFuzzProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const bool envOn    = apvts.getRawParameterValue("envOn")->load() > 0.5f;
    const float envSens = apvts.getRawParameterValue("envSens")->load();
    const float envRes  = apvts.getRawParameterValue("envRes")->load();
    const float envMix  = apvts.getRawParameterValue("envMix")->load();

    const bool fuzzOn     = apvts.getRawParameterValue("fuzzOn")->load() > 0.5f;
    const float fuzzDrive = apvts.getRawParameterValue("fuzzDrive")->load();
    const float fuzzBias  = apvts.getRawParameterValue("fuzzBias")->load();
    const float fuzzTone  = apvts.getRawParameterValue("fuzzTone")->load();
    const float fuzzLevel = apvts.getRawParameterValue("fuzzLevel")->load();

    const bool odOn     = apvts.getRawParameterValue("odOn")->load() > 0.5f;
    const float odDrive = apvts.getRawParameterValue("odDrive")->load();
    const float odMid   = apvts.getRawParameterValue("odMid")->load();
    const float odTone  = apvts.getRawParameterValue("odTone")->load();
    const float odLevel = apvts.getRawParameterValue("odLevel")->load();

    const bool irOn     = apvts.getRawParameterValue("irOn")->load() > 0.5f;
    const float outGain = apvts.getRawParameterValue("outGain")->load();

    const int numChannels = buffer.getNumChannels();
    const int numSamples  = buffer.getNumSamples();

    // 1. ENVELOPE FILTER
    if (envOn)
    {
        envFilter.setResonance(envRes);
        const float attack  = 0.02f;
        const float release = 0.0005f;

        for (int i = 0; i < numSamples; ++i)
        {
            float monoIn = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                monoIn += std::abs(buffer.getSample(ch, i));
            monoIn /= static_cast<float>(numChannels);

            if (monoIn > envFollower)
                envFollower += attack * (monoIn - envFollower);
            else
                envFollower += release * (monoIn - envFollower);

            float cutoff = juce::jlimit(180.0f, 3800.0f, 220.0f + envFollower * envSens * 9000.0f);
            envFilter.setCutoffFrequency(cutoff);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float dry = buffer.getSample(ch, i);
                float wet = envFilter.processSample(ch, dry);
                buffer.setSample(ch, i, dry * (1.0f - envMix) + wet * envMix * 2.0f);
            }
        }
    }

    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    // 2. FUZZ (asymmetric clipping + Bias for garage velcro texture)
    if (fuzzOn)
    {
        const float dcOffsetCompensation = std::tanh(fuzzBias * 2.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i] * fuzzDrive + fuzzBias * 2.0f;
                float shaped = std::tanh(x) - dcOffsetCompensation;
                data[i] = shaped * fuzzLevel;
            }
        }

        *fuzzToneFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, fuzzTone);
        fuzzToneFilter.process(context);
    }

    // 3. OVERDRIVE (Mid-hump 900 Hz + soft clipping)
    if (odOn)
    {
        *odMidFilter.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            currentSampleRate, 900.0f, 1.2f, juce::Decibels::decibelsToGain(odMid));
        odMidFilter.process(context);

        constexpr float twoOverPi = 2.0f / juce::MathConstants<float>::pi;
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                data[i] = std::atan(data[i] * odDrive) * twoOverPi * odLevel;
            }
        }

        *odToneFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, odTone);
        odToneFilter.process(context);
    }

    // 4. IR LOADER
    if (irOn && irLoaded.load())
    {
        irConvolution.process(context);
    }

    // 5. MASTER OUTPUT
    buffer.applyGain(outGain);
}

void ThunderFuzzProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ThunderFuzzProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* ThunderFuzzProcessor::createEditor()
{
    return new ThunderFuzzEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ThunderFuzzProcessor();
}
