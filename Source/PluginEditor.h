#pragma once
#include "PluginProcessor.h"

class ThunderFuzzEditor : public juce::AudioProcessorEditor
{
public:
    explicit ThunderFuzzEditor(ThunderFuzzProcessor&);
    ~ThunderFuzzEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ThunderFuzzProcessor& processor;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initKnob(Knob& k, const juce::String& paramID, const juce::String& name);

    // Toggles
    juce::ToggleButton envBtn { "ENV FILTER" }, fuzzBtn { "FUZZ" }, odBtn { "OVERDRIVE" }, irBtn { "IR CAB" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> envBtnAtt, fuzzBtnAtt, odBtnAtt, irBtnAtt;

    // Knobs
    Knob envSens, envRes, envMix;
    Knob fuzzDrive, fuzzBias, fuzzTone, fuzzLevel;
    Knob odDrive, odMid, odTone, odLevel;
    Knob outGain;

    // IR Loader UI
    juce::TextButton loadIrBtn { "Load IR (.wav)" };
    juce::Label irNameLabel;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ThunderFuzzEditor)
};
