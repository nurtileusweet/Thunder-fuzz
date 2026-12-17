#pragma once
#include <JuceHeader.h>
#include "DSPModules.h"
#include <array>
#include <atomic>

class ThunderFuzzProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener
{
public:
    enum ModuleID
    {
        ModFrog = 0,
        ModFuzz = 1,
        ModOD   = 2,
        ModAmp  = 3,
        ModCab  = 4,
        NumModules = 5
    };

    ThunderFuzzProcessor();
    ~ThunderFuzzProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ThunderFuzz Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Chain Order Management (thread-safe)
    std::array<int, NumModules> getSlotOrder() const noexcept;
    void moveModule(int moduleId, int direction) noexcept; // direction: -1 left, +1 right
    void setSlotOrder(const std::array<int, NumModules>& order) noexcept;

    // IR & Presets
    void loadCustomIR(const juce::File& file);
    void selectCabIRType(int idx); // 0 = Built-in Ampeg, 1 = Built-in 4x12, 2 = Custom
    juce::String getLoadedIRName() const { return cabDSP.getLoadedName(); }
    void applyFactoryPreset(int presetIndex);

    // Live Metering (for UI)
    float getInputLevelL()  const noexcept { return inLevelL.load(); }
    float getInputLevelR()  const noexcept { return inLevelR.load(); }
    float getOutputLevelL() const noexcept { return outLevelL.load(); }
    float getOutputLevelR() const noexcept { return outLevelR.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void processOversampledModule(int modId, juce::dsp::AudioBlock<float>& osBlock);

    // DSP Modules
    thunderdsp::NoiseGateDSP gateDSP;
    thunderdsp::FrogFilterDSP frogDSP;
    thunderdsp::EhxFuzzDSP fuzzDSP;
    thunderdsp::OverdriveDSP odDSP;
    thunderdsp::VT40AmpDSP ampDSP;
    thunderdsp::CabinetDSP cabDSP;

    // Dual 4x Oversampling (Pre-Cab & Post-Cab so ANY chain order is alias-free!)
    juce::dsp::Oversampling<float> osPreCab  { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };
    juce::dsp::Oversampling<float> osPostCab { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false };

    // Smoothed gains
    juce::SmoothedValue<float> smoothedInGain, smoothedOutGain;

    // Thread-safe slot order
    std::array<std::atomic<int>, NumModules> slotOrder;
    int lastCabType = 0;

    // Metering
    std::atomic<float> inLevelL { 0.0f }, inLevelR { 0.0f };
    std::atomic<float> outLevelL { 0.0f }, outLevelR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ThunderFuzzProcessor)
};
