#include "PluginEditor.h"

ThunderFuzzEditor::ThunderFuzzEditor(ThunderFuzzProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 420);

    auto setupBtn = [&](juce::ToggleButton& btn, const juce::String& id,
                        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>& att)
    {
        addAndMakeVisible(btn);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.apvts, id, btn);
    };

    setupBtn(envBtn,  "envOn",  envBtnAtt);
    setupBtn(fuzzBtn, "fuzzOn", fuzzBtnAtt);
    setupBtn(odBtn,   "odOn",   odBtnAtt);
    setupBtn(irBtn,   "irOn",   irBtnAtt);

    initKnob(envSens,   "envSens",   "Sens");
    initKnob(envRes,    "envRes",    "Res");
    initKnob(envMix,    "envMix",    "Mix");

    initKnob(fuzzDrive, "fuzzDrive", "Drive");
    initKnob(fuzzBias,  "fuzzBias",  "Bias");
    initKnob(fuzzTone,  "fuzzTone",  "Tone");
    initKnob(fuzzLevel, "fuzzLevel", "Level");

    initKnob(odDrive,   "odDrive",   "Drive");
    initKnob(odMid,     "odMid",     "Mid dB");
    initKnob(odTone,    "odTone",    "Tone");
    initKnob(odLevel,   "odLevel",   "Level");

    initKnob(outGain,   "outGain",   "Master");

    addAndMakeVisible(loadIrBtn);
    loadIrBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>("Select Impulse Response (.wav)", juce::File(), "*.wav");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                 [this](const juce::FileChooser& fc)
                                 {
                                     auto file = fc.getResult();
                                     if (file.existsAsFile())
                                     {
                                         processor.loadImpulseResponse(file);
                                         irNameLabel.setText(processor.getLoadedIRName(), juce::dontSendNotification);
                                     }
                                 });
    };

    addAndMakeVisible(irNameLabel);
    irNameLabel.setText(processor.getLoadedIRName(), juce::dontSendNotification);
    irNameLabel.setJustificationType(juce::Justification::centred);
}

void ThunderFuzzEditor::initKnob(Knob& k, const juce::String& paramID, const juce::String& name)
{
    k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 18);
    addAndMakeVisible(k.slider);

    k.label.setText(name, juce::dontSendNotification);
    k.label.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, paramID, k.slider);
}

void ThunderFuzzEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff18181b));

    g.setColour(juce::Colour(0xffe11d48));
    g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    g.drawText("THUNDERFUZZ // EODM EDITION", 0, 10, getWidth(), 30, juce::Justification::centred);

    g.setColour(juce::Colour(0xff27272a));
    for (int i = 0; i < 4; ++i)
        g.fillRoundedRectangle(15.0f + i * 185.0f, 50.0f, 175.0f, 355.0f, 8.0f);
}

void ThunderFuzzEditor::resized()
{
    auto placeKnob = [](Knob& k, int x, int y)
    {
        k.label.setBounds(x, y, 80, 18);
        k.slider.setBounds(x, y + 18, 80, 75);
    };

    // Col 1: Env Filter
    envBtn.setBounds(30, 60, 140, 28);
    placeKnob(envSens, 62, 100);
    placeKnob(envRes,  62, 200);
    placeKnob(envMix,  62, 300);

    // Col 2: Fuzz
    fuzzBtn.setBounds(215, 60, 140, 28);
    placeKnob(fuzzDrive, 205, 110);
    placeKnob(fuzzBias,  290, 110);
    placeKnob(fuzzTone,  205, 240);
    placeKnob(fuzzLevel, 290, 240);

    // Col 3: Overdrive
    odBtn.setBounds(400, 60, 140, 28);
    placeKnob(odDrive, 390, 110);
    placeKnob(odMid,   475, 110);
    placeKnob(odTone,  390, 240);
    placeKnob(odLevel, 475, 240);

    // Col 4: IR Loader & Master
    irBtn.setBounds(585, 60, 140, 28);
    loadIrBtn.setBounds(585, 115, 145, 35);
    irNameLabel.setBounds(580, 160, 155, 40);
    placeKnob(outGain, 617, 250);
}
