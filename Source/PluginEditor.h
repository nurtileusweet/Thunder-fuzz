#pragma once
#include "PluginProcessor.h"

class ThunderLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ThunderLookAndFeel();

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class LevelMeter : public juce::Component
{
public:
    void setLevels(float l, float r) noexcept
    {
        levelL = juce::jmax(l, levelL * 0.84f);
        levelR = juce::jmax(r, levelR * 0.84f);
        repaint();
    }

    void paint(juce::Graphics& g) override;

private:
    float levelL = 0.0f, levelR = 0.0f;
};

class ModulePanel : public juce::Component
{
public:
    ModulePanel(ThunderFuzzProcessor& p, int modId, const juce::String& title,
                const juce::String& bypassParamId, juce::Colour accent,
                std::function<void(int, int)> onMoveCallback);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void layoutChildren();

    struct KnobItem
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };

    void addKnob(const juce::String& paramID, const juce::String& name);
    void addChoice(const juce::String& paramID, const juce::String& labelText);
    void addSwitch(const juce::String& paramID, const juce::String& labelText);

    juce::TextButton leftBtn { "<" }, rightBtn { ">" };
    juce::ToggleButton bypassBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAtt;

    // Optional extra controls for Cabinet panel
    juce::TextButton* extraButton = nullptr;
    juce::Label* extraLabel = nullptr;

private:
    ThunderFuzzProcessor& processor;
    int moduleId;
    juce::String moduleTitle;
    juce::Colour accentColour;

    std::vector<std::unique_ptr<KnobItem>> knobs;

    struct ChoiceItem
    {
        juce::Label label;
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
    };
    std::vector<std::unique_ptr<ChoiceItem>> choices;

    struct SwitchItem
    {
        juce::ToggleButton btn;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
    };
    std::vector<std::unique_ptr<SwitchItem>> switches;
};

class ThunderFuzzEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ThunderFuzzEditor(ThunderFuzzProcessor&);
    ~ThunderFuzzEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void layoutModules();

    ThunderFuzzProcessor& processor;
    ThunderLookAndFeel lnf;

    // Top bar controls
    juce::Label inModeLabel, presetLabel;
    juce::ComboBox inModeBox, presetBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> inModeAtt;

    ModulePanel::KnobItem inGainKnob, gateKnob, outGainKnob;
    LevelMeter inMeter, outMeter;

    // 5 Reorderable Module Panels
    std::array<std::unique_ptr<ModulePanel>, ThunderFuzzProcessor::NumModules> panels;

    // IR Loader button & filename label owned here and attached to Cab panel
    juce::TextButton loadIrBtn { "LOAD .WAV IR" };
    juce::Label irNameLabel;
    std::unique_ptr<juce::FileChooser> fileChooser;

    std::array<int, ThunderFuzzProcessor::NumModules> lastRenderedOrder { 0, 1, 2, 3, 4 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ThunderFuzzEditor)
};
