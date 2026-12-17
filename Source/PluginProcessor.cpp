#include "PluginProcessor.h"
#include "PluginEditor.h"

ThunderFuzzProcessor::ThunderFuzzProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int i = 0; i < NumModules; ++i)
        slotOrder[i].store(i);
    apvts.addParameterListener("cabType", this);
}

ThunderFuzzProcessor::~ThunderFuzzProcessor()
{
    apvts.removeParameterListener("cabType", this);
}

void ThunderFuzzProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == "cabType")
    {
        const int idx = static_cast<int>(newValue);
        if ((idx == 0 || idx == 1) && idx != lastCabType)
        {
            cabDSP.loadBuiltInIR(idx);
            lastCabType = idx;
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout ThunderFuzzProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Global Input / Output / Gate
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "inMode", 1 }, "Input Routing",
        juce::StringArray { "L + R (Mono)", "Input L (1)", "Input R (2)", "Stereo" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "inGain", 1 }, "Input Gain", -18.0f, 18.0f, 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gateThresh", 1 }, "Noise Gate", -80.0f, -20.0f, -62.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "outGain", 1 }, "Output Gain", -24.0f, 12.0f, 0.0f));

    // 1. Frog Envelope Filter
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "frogOn", 1 }, "Frog On", false));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "frogSens", 1 }, "Frog Sens", 0.0f, 1.0f, 0.70f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "frogPeak", 1 }, "Frog Peak", 0.0f, 1.0f, 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "frogDecay", 1 }, "Frog Decay", 0.0f, 1.0f, 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "frogRange", 1 }, "Frog Range", 0.0f, 1.0f, 0.35f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "frogMix", 1 }, "Frog Mix", 0.0f, 1.0f, 0.85f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "frogMode", 1 }, "Frog Mode", juce::StringArray { "LP", "BP", "HP" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "frogDir", 1 }, "Frog Dir", juce::StringArray { "UP", "DOWN" }, 0));

    // 2. EHX Fuzz
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "fuzzOn", 1 }, "Fuzz On", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzSustain", 1 }, "Fuzz Sustain", 0.0f, 1.0f, 0.55f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzTone", 1 }, "Fuzz Tone", 0.0f, 1.0f, 0.54f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzMids", 1 }, "Fuzz Mids", -8.0f, 10.0f, 4.5f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "fuzzLevel", 1 }, "Fuzz Level", 0.0f, 1.0f, 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "fuzzVoice", 1 }, "Fuzz Voicing", juce::StringArray { "NYC", "Russian", "Gated" }, 0));

    // 3. Dynamic Overdrive
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "odOn", 1 }, "OD On", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odDrive", 1 }, "OD Drive", 0.0f, 1.0f, 0.30f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odTone", 1 }, "OD Tone", 0.0f, 1.0f, 0.60f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odBlend", 1 }, "OD Blend", 0.0f, 1.0f, 0.68f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "odLevel", 1 }, "OD Level", 0.0f, 1.0f, 0.72f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "odTight", 1 }, "OD Tight", true));

    // 4. Ampeg VT-40 Tube Amp
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "ampOn", 1 }, "Amp On", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampGain", 1 }, "Amp Gain", 0.0f, 1.0f, 0.62f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampBass", 1 }, "Amp Bass", 0.0f, 1.0f, 0.56f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampMid", 1 }, "Amp Mid", 0.0f, 1.0f, 0.72f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampTreble", 1 }, "Amp Treble", 0.0f, 1.0f, 0.60f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampSag", 1 }, "Amp Sag", 0.0f, 1.0f, 0.45f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "ampMaster", 1 }, "Amp Master", 0.0f, 1.0f, 0.65f));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "ampMidFreq", 1 }, "Mid Shift", juce::StringArray { "300 Hz", "1 kHz", "3 kHz" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "ampBright", 1 }, "Bright", true));

    // 5. Cabinet IR
    p.push_back(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { "cabOn", 1 }, "Cab On", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "cabType", 1 }, "Cab Model",
        juce::StringArray { "Ampeg 2x12", "4x12 Greenback", "Custom WAV" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "cabLoCut", 1 }, "Low Cut", 40.0f, 250.0f, 82.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "cabHiCut", 1 }, "High Cut", 3000.0f, 12000.0f, 6200.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "cabLevel", 1 }, "Cab Level", 0.0f, 1.5f, 0.85f));

    return { p.begin(), p.end() };
}

void ThunderFuzzProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    osPreCab.initProcessing(static_cast<size_t>(samplesPerBlock));
    osPostCab.initProcessing(static_cast<size_t>(samplesPerBlock));
    osPreCab.reset();
    osPostCab.reset();

    const double osRate = sampleRate * static_cast<double>(osPreCab.getOversamplingFactor());

    gateDSP.prepare(sampleRate);
    frogDSP.prepare(osRate);
    fuzzDSP.prepare(osRate);
    odDSP.prepare(osRate);
    ampDSP.prepare(osRate);
    cabDSP.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());

    smoothedInGain.reset(sampleRate, 0.015);
    smoothedOutGain.reset(sampleRate, 0.015);

    setLatencySamples(static_cast<int>(osPreCab.getLatencyInSamples()));
}

bool ThunderFuzzProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

std::array<int, ThunderFuzzProcessor::NumModules> ThunderFuzzProcessor::getSlotOrder() const noexcept
{
    std::array<int, NumModules> res;
    for (int i = 0; i < NumModules; ++i)
        res[i] = slotOrder[i].load();
    return res;
}

void ThunderFuzzProcessor::setSlotOrder(const std::array<int, NumModules>& order) noexcept
{
    for (int i = 0; i < NumModules; ++i)
        slotOrder[i].store(order[i]);
}

void ThunderFuzzProcessor::moveModule(int moduleId, int direction) noexcept
{
    auto order = getSlotOrder();
    int pos = -1;
    for (int i = 0; i < NumModules; ++i)
        if (order[i] == moduleId) { pos = i; break; }

    const int target = pos + direction;
    if (pos >= 0 && target >= 0 && target < NumModules)
    {
        std::swap(order[pos], order[target]);
        setSlotOrder(order);
    }
}

void ThunderFuzzProcessor::loadCustomIR(const juce::File& file)
{
    cabDSP.loadCustomWav(file);
    if (auto* param = apvts.getParameter("cabType"))
        param->setValueNotifyingHost(param->convertTo0to1(2.0f));
    lastCabType = 2;
}

void ThunderFuzzProcessor::selectCabIRType(int idx)
{
    if (idx == 0 || idx == 1)
        cabDSP.loadBuiltInIR(idx);
    lastCabType = idx;
}

void ThunderFuzzProcessor::applyFactoryPreset(int presetIndex)
{
    auto setParam = [&](const char* id, float realVal)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(realVal));
    };

    if (presetIndex == 0) // God of Thunder (EODM)
    {
        setSlotOrder({ ModFrog, ModFuzz, ModOD, ModAmp, ModCab });
        setParam("frogOn", 0.0f);
        setParam("fuzzOn", 1.0f); setParam("fuzzSustain", 0.55f); setParam("fuzzTone", 0.54f);
        setParam("fuzzMids", 4.5f); setParam("fuzzLevel", 0.65f); setParam("fuzzVoice", 0.0f);
        setParam("odOn", 1.0f); setParam("odDrive", 0.30f); setParam("odTone", 0.60f);
        setParam("odBlend", 0.68f); setParam("odLevel", 0.72f); setParam("odTight", 1.0f);
        setParam("ampOn", 1.0f); setParam("ampGain", 0.62f); setParam("ampBass", 0.56f);
        setParam("ampMid", 0.72f); setParam("ampTreble", 0.60f); setParam("ampSag", 0.45f);
        setParam("ampMaster", 0.65f); setParam("ampMidFreq", 1.0f); setParam("ampBright", 1.0f);
        setParam("cabOn", 1.0f); setParam("cabType", 0.0f); setParam("cabLoCut", 82.0f); setParam("cabHiCut", 6200.0f);
    }
    else if (presetIndex == 1) // Boots Electric Raw Crunch
    {
        setSlotOrder({ ModFrog, ModOD, ModAmp, ModFuzz, ModCab });
        setParam("frogOn", 0.0f);
        setParam("fuzzOn", 0.0f);
        setParam("odOn", 1.0f); setParam("odDrive", 0.45f); setParam("odTone", 0.65f);
        setParam("odBlend", 0.55f); setParam("odLevel", 0.80f); setParam("odTight", 1.0f);
        setParam("ampOn", 1.0f); setParam("ampGain", 0.78f); setParam("ampBass", 0.50f);
        setParam("ampMid", 0.78f); setParam("ampTreble", 0.64f); setParam("ampSag", 0.55f);
        setParam("ampMaster", 0.72f); setParam("ampMidFreq", 1.0f); setParam("ampBright", 1.0f);
        setParam("cabOn", 1.0f); setParam("cabType", 0.0f); setParam("cabLoCut", 85.0f); setParam("cabHiCut", 6800.0f);
    }
    else if (presetIndex == 2) // Frog Funk Stoner
    {
        setSlotOrder({ ModFrog, ModFuzz, ModOD, ModAmp, ModCab });
        setParam("frogOn", 1.0f); setParam("frogSens", 0.74f); setParam("frogPeak", 0.68f);
        setParam("frogDecay", 0.32f); setParam("frogRange", 0.36f); setParam("frogMix", 0.88f);
        setParam("frogMode", 1.0f); setParam("frogDir", 0.0f);
        setParam("fuzzOn", 1.0f); setParam("fuzzSustain", 0.48f); setParam("fuzzTone", 0.50f);
        setParam("fuzzMids", 3.5f); setParam("fuzzLevel", 0.62f); setParam("fuzzVoice", 2.0f);
        setParam("odOn", 0.0f);
        setParam("ampOn", 1.0f); setParam("ampGain", 0.44f); setParam("ampBass", 0.58f);
        setParam("ampMid", 0.64f); setParam("ampTreble", 0.58f); setParam("ampSag", 0.35f);
        setParam("ampMaster", 0.55f); setParam("ampMidFreq", 1.0f); setParam("ampBright", 1.0f);
        setParam("cabOn", 1.0f); setParam("cabType", 0.0f); setParam("cabLoCut", 75.0f); setParam("cabHiCut", 6500.0f);
    }
    else if (presetIndex == 3) // Russian Wall of Fuzz
    {
        setSlotOrder({ ModFrog, ModOD, ModFuzz, ModAmp, ModCab });
        setParam("frogOn", 0.0f);
        setParam("odOn", 1.0f); setParam("odDrive", 0.25f); setParam("odTone", 0.58f);
        setParam("odBlend", 0.50f); setParam("odLevel", 0.75f); setParam("odTight", 1.0f);
        setParam("fuzzOn", 1.0f); setParam("fuzzSustain", 0.84f); setParam("fuzzTone", 0.44f);
        setParam("fuzzMids", 3.0f); setParam("fuzzLevel", 0.70f); setParam("fuzzVoice", 1.0f);
        setParam("ampOn", 1.0f); setParam("ampGain", 0.68f); setParam("ampBass", 0.62f);
        setParam("ampMid", 0.68f); setParam("ampTreble", 0.56f); setParam("ampSag", 0.65f);
        setParam("ampMaster", 0.75f); setParam("ampMidFreq", 0.0f); setParam("ampBright", 0.0f);
        setParam("cabOn", 1.0f); setParam("cabType", 1.0f); setParam("cabLoCut", 75.0f); setParam("cabHiCut", 5600.0f);
    }
}

void ThunderFuzzProcessor::processOversampledModule(int modId, juce::dsp::AudioBlock<float>& osBlock)
{
    if (modId == ModFrog && apvts.getRawParameterValue("frogOn")->load() > 0.5f)
    {
        frogDSP.process(osBlock,
                        apvts.getRawParameterValue("frogSens")->load(),
                        apvts.getRawParameterValue("frogPeak")->load(),
                        apvts.getRawParameterValue("frogDecay")->load(),
                        apvts.getRawParameterValue("frogRange")->load(),
                        apvts.getRawParameterValue("frogMix")->load(),
                        static_cast<int>(apvts.getRawParameterValue("frogMode")->load()),
                        static_cast<int>(apvts.getRawParameterValue("frogDir")->load()));
    }
    else if (modId == ModFuzz && apvts.getRawParameterValue("fuzzOn")->load() > 0.5f)
    {
        fuzzDSP.process(osBlock,
                        apvts.getRawParameterValue("fuzzSustain")->load(),
                        apvts.getRawParameterValue("fuzzTone")->load(),
                        apvts.getRawParameterValue("fuzzMids")->load(),
                        apvts.getRawParameterValue("fuzzLevel")->load(),
                        static_cast<int>(apvts.getRawParameterValue("fuzzVoice")->load()));
    }
    else if (modId == ModOD && apvts.getRawParameterValue("odOn")->load() > 0.5f)
    {
        odDSP.process(osBlock,
                      apvts.getRawParameterValue("odDrive")->load(),
                      apvts.getRawParameterValue("odTone")->load(),
                      apvts.getRawParameterValue("odBlend")->load(),
                      apvts.getRawParameterValue("odLevel")->load(),
                      apvts.getRawParameterValue("odTight")->load() > 0.5f);
    }
    else if (modId == ModAmp && apvts.getRawParameterValue("ampOn")->load() > 0.5f)
    {
        ampDSP.process(osBlock,
                       apvts.getRawParameterValue("ampGain")->load(),
                       apvts.getRawParameterValue("ampBass")->load(),
                       apvts.getRawParameterValue("ampMid")->load(),
                       apvts.getRawParameterValue("ampTreble")->load(),
                       apvts.getRawParameterValue("ampSag")->load(),
                       apvts.getRawParameterValue("ampMaster")->load(),
                       static_cast<int>(apvts.getRawParameterValue("ampMidFreq")->load()),
                       apvts.getRawParameterValue("ampBright")->load() > 0.5f);
    }
}

void ThunderFuzzProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples == 0 || numChannels == 0)
        return;

    // Clear extra channels beyond stereo
    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear(ch, 0, numSamples);

    const int activeCh = std::min(numChannels, 2);

    // ========================================================================
    // 1. INPUT ROUTING (Fixes Right-Ear-Only Guitar Issue!)
    //    0 = L+R Mono Sum -> both ears
    //    1 = Input L (Ch 1) -> both ears
    //    2 = Input R (Ch 2) -> both ears
    //    3 = True Stereo
    // ========================================================================
    const int inMode = static_cast<int>(apvts.getRawParameterValue("inMode")->load());
    if (activeCh == 2)
    {
        auto* L = buffer.getWritePointer(0);
        auto* R = buffer.getWritePointer(1);

        if (inMode == 0) // L + R Mono Sum (works regardless of which jack you plug into!)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float mono = L[i] + R[i];
                L[i] = mono;
                R[i] = mono;
            }
        }
        else if (inMode == 1) // Input L -> Dual Mono
        {
            juce::FloatVectorOperations::copy(R, L, numSamples);
        }
        else if (inMode == 2) // Input R -> Dual Mono
        {
            juce::FloatVectorOperations::copy(L, R, numSamples);
        }
    }

    // 2. INPUT GAIN (smoothed)
    const float targetInGain = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("inGain")->load());
    smoothedInGain.setTargetValue(targetInGain);
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedInGain.getNextValue();
        for (int ch = 0; ch < activeCh; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * g);
    }

    // Input Metering
    inLevelL.store(buffer.getMagnitude(0, 0, numSamples));
    inLevelR.store(activeCh > 1 ? buffer.getMagnitude(1, 0, numSamples) : inLevelL.load());

    // 3. NOISE GATE (on clean DI before gain stages)
    gateDSP.process(buffer, apvts.getRawParameterValue("gateThresh")->load());

    // 4. REORDERABLE SIGNAL CHAIN WITH DUAL 4x OVERSAMPLING
    const auto order = getSlotOrder();
    int cabPos = NumModules;
    for (int i = 0; i < NumModules; ++i)
        if (order[i] == ModCab) { cabPos = i; break; }

    juce::dsp::AudioBlock<float> mainBlock(buffer.getArrayOfWritePointers(),
                                           static_cast<size_t>(activeCh),
                                           static_cast<size_t>(numSamples));

    // Pre-Cab Oversampled Block (4x)
    if (cabPos > 0)
    {
        auto osBlock = osPreCab.processSamplesUp(mainBlock);
        for (int s = 0; s < cabPos; ++s)
            processOversampledModule(order[s], osBlock);
        osPreCab.processSamplesDown(mainBlock);
    }

    // Cabinet IR (Base Sample Rate)
    if (cabPos < NumModules && apvts.getRawParameterValue("cabOn")->load() > 0.5f)
    {
        cabDSP.process(buffer,
                       apvts.getRawParameterValue("cabLoCut")->load(),
                       apvts.getRawParameterValue("cabHiCut")->load(),
                       apvts.getRawParameterValue("cabLevel")->load());
    }

    // Post-Cab Oversampled Block (if user moved any FX after Cab!)
    if (cabPos + 1 < NumModules)
    {
        auto osBlock = osPostCab.processSamplesUp(mainBlock);
        for (int s = cabPos + 1; s < NumModules; ++s)
            processOversampledModule(order[s], osBlock);
        osPostCab.processSamplesDown(mainBlock);
    }

    // 5. OUTPUT GAIN + SAFETY SOFT LIMITER (prevents nasty digital clipping)
    const float targetOutGain = juce::Decibels::decibelsToGain(apvts.getRawParameterValue("outGain")->load());
    smoothedOutGain.setTargetValue(targetOutGain);
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = smoothedOutGain.getNextValue();
        for (int ch = 0; ch < activeCh; ++ch)
        {
            float s = buffer.getSample(ch, i) * g;
            // Transparent soft ceiling above -1 dBFS
            if (std::abs(s) > 0.90f)
                s = std::tanh(s * 0.95f) * 1.03f;
            buffer.setSample(ch, i, s);
        }
    }

    // Output Metering
    outLevelL.store(buffer.getMagnitude(0, 0, numSamples));
    outLevelR.store(activeCh > 1 ? buffer.getMagnitude(1, 0, numSamples) : outLevelL.load());
}

void ThunderFuzzProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto order = getSlotOrder();
    juce::String orderStr;
    for (int i = 0; i < NumModules; ++i)
        orderStr += juce::String(order[i]) + (i < NumModules - 1 ? "," : "");
    state.setProperty("slotOrder", orderStr, nullptr);

    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ThunderFuzzProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
    {
        auto vt = juce::ValueTree::fromXml(*xmlState);
        if (vt.hasProperty("slotOrder"))
        {
            auto tokens = juce::StringArray::fromTokens(vt.getProperty("slotOrder").toString(), ",", "");
            if (tokens.size() == NumModules)
            {
                std::array<int, NumModules> restored;
                bool valid = true;
                std::array<bool, NumModules> seen { false, false, false, false, false };
                for (int i = 0; i < NumModules; ++i)
                {
                    int id = tokens[i].getIntValue();
                    if (id < 0 || id >= NumModules || seen[id]) { valid = false; break; }
                    seen[id] = true;
                    restored[i] = id;
                }
                if (valid)
                    setSlotOrder(restored);
            }
        }
        apvts.replaceState(vt);
    }
}

juce::AudioProcessorEditor* ThunderFuzzProcessor::createEditor()
{
    return new ThunderFuzzEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ThunderFuzzProcessor();
}
