#include "PluginEditor.h"

// ============================================================================
// Custom Neural-DSP-Inspired LookAndFeel
// ============================================================================
ThunderLookAndFeel::ThunderLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff1b1e26));
    setColour(juce::ComboBox::outlineColourId,    juce::Colour(0xff353b4a));
    setColour(juce::ComboBox::textColourId,       juce::Colour(0xffe4e4e7));
    setColour(juce::ComboBox::arrowColourId,      juce::Colour(0xffa1a1aa));

    setColour(juce::PopupMenu::backgroundColourId,            juce::Colour(0xff181b22));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff2e3444));
    setColour(juce::PopupMenu::textColourId,                  juce::Colour(0xffe4e4e7));

    setColour(juce::TextButton::buttonColourId,   juce::Colour(0xff232733));
    setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff3b4254));
    setColour(juce::TextButton::textColourOffId,  juce::Colour(0xffe4e4e7));

    setColour(juce::Label::textColourId, juce::Colour(0xffd4d4d8));
}

void ThunderLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const auto accent = slider.findColour(juce::Slider::rotarySliderFillColourId);

    // Background track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff262a35));
    g.strokePath(bgArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active glowing value arc
    juce::Path valArc;
    valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(accent);
    g.strokePath(valArc, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Metallic knob body
    const float knobR = radius * 0.74f;
    juce::ColourGradient grad(juce::Colour(0xff323746), cx - knobR, cy - knobR,
                              juce::Colour(0xff14161d), cx + knobR, cy + knobR, false);
    g.setGradientFill(grad);
    g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

    // Subtle rim
    g.setColour(juce::Colour(0xff464d60));
    g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

    // Pointer indicator
    juce::Path pointer;
    const float pLen = knobR * 0.65f;
    pointer.addRoundedRectangle(-1.4f, -knobR + 2.5f, 2.8f, pLen, 1.2f);
    g.setColour(accent.brighter(0.35f));
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
}

void ThunderLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                          bool shouldDrawButtonAsHighlighted, bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    const bool isOn = button.getToggleState();
    const auto accent = button.findColour(juce::ToggleButton::tickColourId);

    g.setColour(isOn ? accent.withAlpha(0.20f)
                     : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff272c38) : juce::Colour(0xff1a1d25)));
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(isOn ? accent : juce::Colour(0xff383e4d));
    g.drawRoundedRectangle(bounds, 5.0f, 1.2f);

    // Glowing LED dot
    const float ledD = 7.0f;
    const float ledX = bounds.getX() + 8.0f;
    const float ledY = bounds.getCentreY() - ledD * 0.5f;
    if (isOn)
    {
        g.setColour(accent.withAlpha(0.35f));
        g.fillEllipse(ledX - 2.5f, ledY - 2.5f, ledD + 5.0f, ledD + 5.0f);
    }
    g.setColour(isOn ? accent.brighter(0.25f) : juce::Colour(0xff464b59));
    g.fillEllipse(ledX, ledY, ledD, ledD);

    g.setColour(isOn ? juce::Colours::white : juce::Colour(0xff9ca3af));
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText(button.getButtonText(),
               bounds.withTrimmedLeft(18.0f).withTrimmedRight(4.0f),
               juce::Justification::centred, true);
}

// ============================================================================
// Stereo Peak Meter
// ============================================================================
void LevelMeter::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0d0f14));
    g.fillRoundedRectangle(b, 3.0f);

    auto drawBar = [&](float level, float x, float w)
    {
        const float db = juce::Decibels::gainToDecibels(level, -60.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const float barH = (b.getHeight() - 4.0f) * norm;
        const float barY = b.getBottom() - 2.0f - barH;

        juce::Colour col = (db > -2.0f) ? juce::Colour(0xffef4444)
                         : (db > -12.0f ? juce::Colour(0xffeab308) : juce::Colour(0xff22c55e));
        g.setColour(col);
        g.fillRoundedRectangle(x, barY, w, barH, 1.5f);
    };

    const float halfW = (b.getWidth() - 6.0f) * 0.5f;
    drawBar(levelL, b.getX() + 2.0f, halfW);
    drawBar(levelR, b.getX() + 4.0f + halfW, halfW);
}

// ============================================================================
// Reorderable Module Panel
// ============================================================================
ModulePanel::ModulePanel(ThunderFuzzProcessor& p, int modId, const juce::String& title,
                         const juce::String& bypassParamId, juce::Colour accent,
                         std::function<void(int, int)> onMoveCallback)
    : processor(p), moduleId(modId), moduleTitle(title), accentColour(accent)
{
    addAndMakeVisible(leftBtn);
    addAndMakeVisible(rightBtn);
    leftBtn.onClick  = [onMoveCallback, modId] { onMoveCallback(modId, -1); };
    rightBtn.onClick = [onMoveCallback, modId] { onMoveCallback(modId, +1); };

    bypassBtn.setButtonText(title);
    bypassBtn.setColour(juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible(bypassBtn);
    bypassAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, bypassParamId, bypassBtn);
}

void ModulePanel::addKnob(const juce::String& paramID, const juce::String& name)
{
    auto item = std::make_unique<KnobItem>();
    item->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    item->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 16);
    item->slider.setColour(juce::Slider::rotarySliderFillColourId, accentColour);
    item->slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    item->slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffa1a1aa));
    addAndMakeVisible(item->slider);

    item->label.setText(name, juce::dontSendNotification);
    item->label.setJustificationType(juce::Justification::centred);
    item->label.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    addAndMakeVisible(item->label);

    item->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.apvts, paramID, item->slider);
    knobs.push_back(std::move(item));
}

void ModulePanel::addChoice(const juce::String& paramID, const juce::String& labelText)
{
    auto item = std::make_unique<ChoiceItem>();
    item->label.setText(labelText, juce::dontSendNotification);
    item->label.setJustificationType(juce::Justification::centredLeft);
    item->label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(item->label);

    if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(processor.apvts.getParameter(paramID)))
        item->box.addItemList(choiceParam->choices, 1);

    addAndMakeVisible(item->box);
    item->att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, paramID, item->box);
    choices.push_back(std::move(item));
}

void ModulePanel::addSwitch(const juce::String& paramID, const juce::String& labelText)
{
    auto item = std::make_unique<SwitchItem>();
    item->btn.setButtonText(labelText);
    item->btn.setColour(juce::ToggleButton::tickColourId, accentColour);
    addAndMakeVisible(item->btn);
    item->att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, paramID, item->btn);
    switches.push_back(std::move(item));
}

void ModulePanel::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const bool active = bypassBtn.getToggleState();

    // Card Chassis
    g.setColour(juce::Colour(0xff161920));
    g.fillRoundedRectangle(b, 9.0f);

    // Subtle top accent strip
    g.setColour(active ? accentColour : juce::Colour(0xff323745));
    g.fillRoundedRectangle(b.getX() + 1.0f, b.getY() + 1.0f, b.getWidth() - 2.0f, 4.0f, 2.0f);

    // Outer border
    g.setColour(active ? accentColour.withAlpha(0.45f) : juce::Colour(0xff272c38));
    g.drawRoundedRectangle(b.reduced(0.5f), 9.0f, 1.2f);
}

void ModulePanel::resized()
{
    layoutChildren();
}

void ModulePanel::layoutChildren()
{
    const int w = getWidth();
    leftBtn.setBounds(8, 12, 24, 26);
    bypassBtn.setBounds(36, 12, w - 72, 26);
    rightBtn.setBounds(w - 32, 12, 24, 26);

    int y = 48;

    // 2-column grid of knobs
    const int colW = (w - 16) / 2;
    const int knobRowH = (knobs.size() > 4) ? 84 : 96;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int col = static_cast<int>(i % 2);
        const int row = static_cast<int>(i / 2);
        const bool isLastOdd = (i == knobs.size() - 1) && (knobs.size() % 2 == 1);
        const int kx = isLastOdd ? (w - colW) / 2 : (8 + col * colW);
        const int ky = y + row * knobRowH;

        knobs[i]->label.setBounds(kx, ky, colW, 16);
        knobs[i]->slider.setBounds(kx + 4, ky + 15, colW - 8, knobRowH - 18);
    }

    const int numRows = static_cast<int>((knobs.size() + 1) / 2);
    y += numRows * knobRowH + 8;

    // Choices
    for (auto& c : choices)
    {
        c->label.setBounds(10, y, 56, 24);
        c->box.setBounds(68, y, w - 78, 24);
        y += 30;
    }

    // Extra switches
    for (auto& s : switches)
    {
        s->btn.setBounds(12, y, w - 24, 26);
        y += 32;
    }

    // Optional Cab IR loader button & label
    if (extraButton != nullptr)
    {
        extraButton->setBounds(12, y + 4, w - 24, 30);
        y += 38;
    }
    if (extraLabel != nullptr)
    {
        extraLabel->setBounds(8, y + 2, w - 16, 36);
    }
}

// ============================================================================
// Main Editor
// ============================================================================
ThunderFuzzEditor::ThunderFuzzEditor(ThunderFuzzProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    setSize(1120, 565);

    // Top Bar: Input Routing
    inModeLabel.setText("INPUT", juce::dontSendNotification);
    inModeLabel.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    inModeLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9ca3af));
    addAndMakeVisible(inModeLabel);

    if (auto* param = dynamic_cast<juce::AudioParameterChoice*>(processor.apvts.getParameter("inMode")))
        inModeBox.addItemList(param->choices, 1);
    addAndMakeVisible(inModeBox);
    inModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "inMode", inModeBox);

    auto initTopKnob = [&](ModulePanel::KnobItem& k, const juce::String& id, const juce::String& name, juce::Colour col)
    {
        k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        k.slider.setColour(juce::Slider::rotarySliderFillColourId, col);
        k.slider.setPopupDisplayEnabled(true, false, this);
        addAndMakeVisible(k.slider);

        k.label.setText(name, juce::dontSendNotification);
        k.label.setJustificationType(juce::Justification::centred);
        k.label.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        addAndMakeVisible(k.label);

        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.apvts, id, k.slider);
    };

    initTopKnob(inGainKnob,  "inGain",     "IN dB",  juce::Colour(0xff38bdf8));
    initTopKnob(gateKnob,    "gateThresh", "GATE",   juce::Colour(0xffa855f7));
    initTopKnob(outGainKnob, "outGain",    "OUT dB", juce::Colour(0xfff43f5e));

    addAndMakeVisible(inMeter);
    addAndMakeVisible(outMeter);

    // Presets
    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetLabel.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    presetLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9ca3af));
    addAndMakeVisible(presetLabel);

    presetBox.addItem("God of Thunder (EODM)", 1);
    presetBox.addItem("Boots Electric Raw Crunch", 2);
    presetBox.addItem("Frog Funk Stoner", 3);
    presetBox.addItem("Russian Wall of Fuzz", 4);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0)
        {
            processor.applyFactoryPreset(idx);
            layoutModules();
            repaint();
        }
    };
    addAndMakeVisible(presetBox);

    // Move Callback for Reorderable Modules
    auto onMove = [this](int modId, int dir)
    {
        processor.moveModule(modId, dir);
        layoutModules();
        repaint();
    };

    // 1. FROG FILTER
    panels[ThunderFuzzProcessor::ModFrog] = std::make_unique<ModulePanel>(
        processor, ThunderFuzzProcessor::ModFrog, "FROG ENV", "frogOn", juce::Colour(0xff22c55e), onMove);
    panels[ThunderFuzzProcessor::ModFrog]->addKnob("frogSens",  "SENS");
    panels[ThunderFuzzProcessor::ModFrog]->addKnob("frogPeak",  "PEAK");
    panels[ThunderFuzzProcessor::ModFrog]->addKnob("frogDecay", "DECAY");
    panels[ThunderFuzzProcessor::ModFrog]->addKnob("frogRange", "RANGE");
    panels[ThunderFuzzProcessor::ModFrog]->addKnob("frogMix",   "MIX");
    panels[ThunderFuzzProcessor::ModFrog]->addChoice("frogMode", "MODE");
    panels[ThunderFuzzProcessor::ModFrog]->addChoice("frogDir",  "SWEEP");

    // 2. EHX FUZZ
    panels[ThunderFuzzProcessor::ModFuzz] = std::make_unique<ModulePanel>(
        processor, ThunderFuzzProcessor::ModFuzz, "EHX FUZZ", "fuzzOn", juce::Colour(0xfff97316), onMove);
    panels[ThunderFuzzProcessor::ModFuzz]->addKnob("fuzzSustain", "SUSTAIN");
    panels[ThunderFuzzProcessor::ModFuzz]->addKnob("fuzzTone",    "TONE");
    panels[ThunderFuzzProcessor::ModFuzz]->addKnob("fuzzMids",    "MIDS dB");
    panels[ThunderFuzzProcessor::ModFuzz]->addKnob("fuzzLevel",   "LEVEL");
    panels[ThunderFuzzProcessor::ModFuzz]->addChoice("fuzzVoice", "VOICE");

    // 3. OVERDRIVE
    panels[ThunderFuzzProcessor::ModOD] = std::make_unique<ModulePanel>(
        processor, ThunderFuzzProcessor::ModOD, "OVERDRIVE", "odOn", juce::Colour(0xffeab308), onMove);
    panels[ThunderFuzzProcessor::ModOD]->addKnob("odDrive", "DRIVE");
    panels[ThunderFuzzProcessor::ModOD]->addKnob("odTone",  "TONE");
    panels[ThunderFuzzProcessor::ModOD]->addKnob("odBlend", "BLEND");
    panels[ThunderFuzzProcessor::ModOD]->addKnob("odLevel", "LEVEL");
    panels[ThunderFuzzProcessor::ModOD]->addSwitch("odTight", "TIGHT BASS");

    // 4. AMPEG VT-40 AMP
    panels[ThunderFuzzProcessor::ModAmp] = std::make_unique<ModulePanel>(
        processor, ThunderFuzzProcessor::ModAmp, "VT-40 AMP", "ampOn", juce::Colour(0xffef4444), onMove);
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampGain",   "GAIN");
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampBass",   "BASS");
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampMid",    "MID");
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampTreble", "TREBLE");
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampSag",    "TUBE SAG");
    panels[ThunderFuzzProcessor::ModAmp]->addKnob("ampMaster", "MASTER");
    panels[ThunderFuzzProcessor::ModAmp]->addChoice("ampMidFreq", "MID FRQ");
    panels[ThunderFuzzProcessor::ModAmp]->addSwitch("ampBright",  "ULTRA-HI BRIGHT");

    // 5. CABINET IR
    panels[ThunderFuzzProcessor::ModCab] = std::make_unique<ModulePanel>(
        processor, ThunderFuzzProcessor::ModCab, "CAB IR", "cabOn", juce::Colour(0xff06b6d4), onMove);
    panels[ThunderFuzzProcessor::ModCab]->addKnob("cabLoCut", "LO CUT");
    panels[ThunderFuzzProcessor::ModCab]->addKnob("cabHiCut", "HI CUT");
    panels[ThunderFuzzProcessor::ModCab]->addKnob("cabLevel", "LEVEL");
    panels[ThunderFuzzProcessor::ModCab]->addChoice("cabType", "CAB");

    loadIrBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>("Select Cabinet IR (.wav)", juce::File(), "*.wav");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                 [this](const juce::FileChooser& fc)
                                 {
                                     auto file = fc.getResult();
                                     if (file.existsAsFile())
                                     {
                                         processor.loadCustomIR(file);
                                         irNameLabel.setText(processor.getLoadedIRName(), juce::dontSendNotification);
                                     }
                                 });
    };

    irNameLabel.setText(processor.getLoadedIRName(), juce::dontSendNotification);
    irNameLabel.setJustificationType(juce::Justification::centred);
    irNameLabel.setFont(juce::Font(juce::FontOptions(11.0f)));
    irNameLabel.setColour(juce::Label::textColourId, juce::Colour(0xff67e8f9));

    panels[ThunderFuzzProcessor::ModCab]->addAndMakeVisible(loadIrBtn);
    panels[ThunderFuzzProcessor::ModCab]->addAndMakeVisible(irNameLabel);
    panels[ThunderFuzzProcessor::ModCab]->extraButton = &loadIrBtn;
    panels[ThunderFuzzProcessor::ModCab]->extraLabel  = &irNameLabel;

    for (auto& panel : panels)
        addAndMakeVisible(*panel);

    layoutModules();
    startTimerHz(30);
}

ThunderFuzzEditor::~ThunderFuzzEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ThunderFuzzEditor::timerCallback()
{
    inMeter.setLevels(processor.getInputLevelL(), processor.getInputLevelR());
    outMeter.setLevels(processor.getOutputLevelL(), processor.getOutputLevelR());

    const auto currentIR = processor.getLoadedIRName();
    if (irNameLabel.getText() != currentIR)
        irNameLabel.setText(currentIR, juce::dontSendNotification);

    const auto order = processor.getSlotOrder();
    if (order != lastRenderedOrder)
    {
        layoutModules();
        repaint();
    }
}

void ThunderFuzzEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d0f14));

    // Top Header Bar
    g.setColour(juce::Colour(0xff14171f));
    g.fillRect(0, 0, getWidth(), 74);
    g.setColour(juce::Colour(0xff252a36));
    g.drawLine(0.0f, 74.0f, static_cast<float>(getWidth()), 74.0f, 1.5f);

    // Brand Logo
    g.setColour(juce::Colour(0xffef4444));
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("THUNDERFUZZ", 16, 12, 185, 26, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("EODM // VT-40 PRO SUITE  •  4x OS", 16, 38, 210, 18, juce::Justification::centredLeft);

    // Signal flow arrows between the 5 panels
    g.setColour(juce::Colour(0xff525866));
    g.setFont(juce::Font(juce::FontOptions(16.0f, juce::Font::bold)));
    const int startX = 14;
    const int cardW  = 206;
    const int gap    = 15;
    for (int i = 0; i < 4; ++i)
    {
        const int ax = startX + (i + 1) * cardW + i * gap;
        g.drawText(">", ax, 280, gap, 30, juce::Justification::centred);
    }
}

void ThunderFuzzEditor::resized()
{
    // Top bar layout
    inModeLabel.setBounds(235, 10, 115, 16);
    inModeBox.setBounds(235, 28, 125, 28);

    inMeter.setBounds(372, 12, 18, 50);

    inGainKnob.label.setBounds(398, 6, 56, 14);
    inGainKnob.slider.setBounds(400, 18, 52, 52);

    gateKnob.label.setBounds(460, 6, 56, 14);
    gateKnob.slider.setBounds(462, 18, 52, 52);

    presetLabel.setBounds(545, 10, 220, 16);
    presetBox.setBounds(545, 28, 250, 28);

    outGainKnob.label.setBounds(990, 6, 56, 14);
    outGainKnob.slider.setBounds(992, 18, 52, 52);

    outMeter.setBounds(1058, 12, 22, 50);

    layoutModules();
}

void ThunderFuzzEditor::layoutModules()
{
    const auto order = processor.getSlotOrder();
    lastRenderedOrder = order;

    const int startX = 14;
    const int startY = 86;
    const int cardW  = 206;
    const int cardH  = getHeight() - startY - 14;
    const int gap    = 15;

    for (int slot = 0; slot < ThunderFuzzProcessor::NumModules; ++slot)
    {
        const int modId = order[slot];
        if (modId >= 0 && modId < ThunderFuzzProcessor::NumModules && panels[modId])
        {
            const int x = startX + slot * (cardW + gap);
            panels[modId]->setBounds(x, startY, cardW, cardH);
            panels[modId]->leftBtn.setEnabled(slot > 0);
            panels[modId]->rightBtn.setEnabled(slot < ThunderFuzzProcessor::NumModules - 1);
            panels[modId]->repaint();
        }
    }
}
