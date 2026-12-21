#include "PluginEditor.h"

#include <juce_audio_utils/juce_audio_utils.h>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace
{
    const juce::Colour bgTop    (0xff151922);
    const juce::Colour bgBottom (0xff0b0d12);
    const juce::Colour panel    (0xff1c212c);
    const juce::Colour textCol  (0xffd8dde8);
    const juce::Colour dimText  (0xff7d8597);
    const juce::Colour teal     (0xff00c2a8);

    const char* noteNames[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };

    juce::String midiToName (float midi)
    {
        const int n = (int) std::round (midi);
        return juce::String (noteNames[((n % 12) + 12) % 12]) + " " + juce::String (n / 12 - 1);
    }

    struct Preset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> list {
            { "Natural",  {} },
            { "Voz de estudio", { { "gate", -55.0f }, { "lowCut", 100.0f }, { "comp", 55.0f }, { "revMix", 12.0f }, { "revSize", 40.0f } } },
            { "Podcast / Stream", { { "gate", -50.0f }, { "lowCut", 110.0f }, { "comp", 70.0f } } },
            { "Autotune fuerte", { { "tuneAmt", 100.0f }, { "tuneSpeed", 100.0f }, { "comp", 40.0f }, { "revMix", 15.0f } } },
            { "Autotune pop", { { "tuneAmt", 70.0f }, { "tuneSpeed", 55.0f }, { "comp", 50.0f }, { "chorus", 15.0f },
                                { "revMix", 20.0f }, { "delayMix", 10.0f }, { "delayTime", 180.0f } } },
            { "Voz doble (ancha)", { { "doubler", 70.0f }, { "comp", 40.0f }, { "revMix", 15.0f } } },
            { "Voz femenina", { { "pitch", 5.0f }, { "formant", 3.0f }, { "comp", 30.0f } } },
            { "Voz masculina", { { "pitch", -5.0f }, { "formant", -3.0f }, { "comp", 30.0f } } },
            { "Nene / Nena", { { "pitch", 7.0f }, { "formant", 5.0f } } },
            { "Gigante", { { "pitch", -9.0f }, { "formant", -6.0f }, { "revMix", 30.0f }, { "revSize", 85.0f } } },
            { "Ardilla",  { { "pitch", 8.0f }, { "formant", 7.0f }, { "chorus", 20.0f } } },
            { "Monstruo", { { "pitch", -7.0f }, { "formant", -5.0f }, { "drive", 35.0f }, { "revMix", 25.0f }, { "revSize", 60.0f } } },
            { "Robot",    { { "robotAmt", 100.0f }, { "robotFreq", 80.0f }, { "drive", 15.0f }, { "tuneAmt", 100.0f },
                            { "tuneSpeed", 100.0f }, { "delayMix", 15.0f }, { "delayTime", 90.0f }, { "delayFb", 30.0f } } },
            { "Radio / Telefono", { { "radio", 1.0f }, { "drive", 40.0f }, { "comp", 60.0f } } },
            { "Cueva",    { { "revSize", 95.0f }, { "revMix", 50.0f }, { "delayMix", 30.0f },
                            { "delayTime", 380.0f }, { "delayFb", 45.0f } } },
            { "Estadio",  { { "revSize", 80.0f }, { "revMix", 35.0f }, { "delayMix", 25.0f },
                            { "delayTime", 220.0f }, { "delayFb", 30.0f } } },
            { "Alien",    { { "pitch", 4.0f }, { "robotAmt", 50.0f }, { "robotFreq", 220.0f },
                            { "chorus", 70.0f }, { "revMix", 30.0f } } },
            { "Demonio",  { { "pitch", -12.0f }, { "formant", -7.0f }, { "drive", 50.0f }, { "robotAmt", 25.0f }, { "robotFreq", 40.0f },
                            { "revMix", 40.0f }, { "revSize", 80.0f } } },
        };
        return list;
    }

    void styleToggle (juce::TextButton& b, juce::Colour on)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a303c));
        b.setColour (juce::TextButton::buttonOnColourId, on);
        b.setColour (juce::TextButton::textColourOffId, dimText);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    }
}

//==============================================================================
VoxLookAndFeel::VoxLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, textCol);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, textCol);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff232833));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a4152));
    setColour (juce::ComboBox::textColourId, textCol);
    setColour (juce::ComboBox::arrowColourId, textCol);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c212c));
    setColour (juce::PopupMenu::textColourId, textCol);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, teal);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

void VoxLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                       float pos, float startAngle, float endAngle, juce::Slider& s)
{
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    auto r = area.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float lw = juce::jmax (3.0f, radius * 0.12f);
    const float arcR = radius - lw * 0.5f;
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const float angle = startAngle + pos * (endAngle - startAngle);

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float arcStart = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;

    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff2a303c));
    g.strokePath (track, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, arcStart, angle, true);
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (value, juce::PathStrokeType (lw * 2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto inner = r.reduced (lw * 1.9f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b4252), inner.getX(), inner.getY(),
                                             juce::Colour (0xff181c24), inner.getRight(), inner.getBottom(), false));
    g.fillEllipse (inner);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (inner, 1.0f);

    const float pl = inner.getWidth() * 0.5f;
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.6f, -pl + 3.0f, 3.2f, pl * 0.45f, 1.6f);
    g.setColour (accent.brighter (0.4f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
            const juce::String& name, const juce::String& suffix, juce::Colour accent)
{
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (label);

    auto* param = state.getParameter (paramId);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
    slider.setTextValueSuffix (suffix);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.setTooltip ("Doble clic para volver al valor inicial");
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}

ToggleItem::ToggleItem (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                        const juce::String& name, juce::Colour accent)
{
    button.setButtonText (name);
    styleToggle (button, accent);
    addAndMakeVisible (button);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, button);
}

void ToggleItem::resized()
{
    button.setBounds (getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 10, 90), 34));
}

ChoiceItem::ChoiceItem (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                        const juce::String& name, const juce::StringArray& choices)
{
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, dimText);
    addAndMakeVisible (label);

    box.addItemList (choices, 1);
    box.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (box);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, paramId, box);
}

void ChoiceItem::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (18));
    box.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 8, 140), 30));
}

void NoteDisplay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (6.0f, 4.0f);
    g.setColour (juce::Colour (0xff141820));
    g.fillRoundedRectangle (r, 8.0f);

    const float detected = proc.detectedMidi.load();
    const float target   = proc.targetMidi.load();
    if (detected > 0.0f)
        shownMidi = detected;

    g.setColour (dimText);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("NOTA", r.removeFromTop (20.0f), juce::Justification::centred);

    if (detected <= 0.0f)
    {
        g.setColour (dimText.withAlpha (0.6f));
        g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
        g.drawText ("--", r.removeFromTop (40.0f), juce::Justification::centred);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText ("canta algo", r.removeFromTop (18.0f), juce::Justification::centred);
        return;
    }

    g.setColour (colour);
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText (midiToName (target > 0.0f ? target : detected), r.removeFromTop (40.0f), juce::Justification::centred);

    // Barra de afinacion: desvio del canto respecto de la nota destino
    const float cents = juce::jlimit (-50.0f, 50.0f, (detected - std::round (detected)) * 100.0f);
    auto bar = r.removeFromTop (14.0f).reduced (14.0f, 4.0f);
    g.setColour (juce::Colour (0xff2a303c));
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (dimText);
    g.fillRect (bar.getCentreX() - 0.5f, bar.getY() - 2.0f, 1.0f, bar.getHeight() + 4.0f);
    const float x = bar.getCentreX() + cents / 50.0f * bar.getWidth() * 0.5f;
    g.setColour (std::abs (cents) < 10.0f ? colour : juce::Colour (0xffffc845));
    g.fillEllipse (x - 4.0f, bar.getCentreY() - 4.0f, 8.0f, 8.0f);

    g.setColour (dimText);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String (cents >= 0 ? "+" : "") + juce::String ((int) cents) + " cents",
                r.removeFromTop (16.0f), juce::Justification::centred);
}

//==============================================================================
VoxFXEditor::VoxFXEditor (VoxFXProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    sections.reserve (10);

    // Fila 1
    auto& voice = addSection ("VOZ", juce::Colour (0xff8a94a8));
    addKnob (voice, "inGain", "GANANCIA", " dB");
    addKnob (voice, "gate", "NOISE GATE", " dB");
    addKnob (voice, "lowCut", "LOW CUT", " Hz");
    addKnob (voice, "deess", "DE-ESSER", " %");
    addKnob (voice, "comp", "COMPRESOR", " %");

    const auto tuneCol = juce::Colour (0xffff5fa2);
    auto& tune = addSection ("AUTOTUNE", tuneCol);
    addKnob (tune, "tuneAmt", "CANTIDAD", " %");
    addKnob (tune, "tuneSpeed", "VELOCIDAD", " %");
    addItem (tune, std::make_unique<ChoiceItem> (proc.apvts, "tuneKey", "TONALIDAD", VoxFXProcessor::keyNames()));
    {
        auto nd = std::make_unique<NoteDisplay> (proc, tuneCol);
        noteDisplay = nd.get();
        addItem (tune, std::move (nd));
    }

    // Fila 2
    auto& pitch = addSection ("PITCH / FORMANTES", teal);
    addKnob (pitch, "pitch", "SEMITONOS", " st");
    formantKnob = addKnob (pitch, "formant", "FORMANTES", " st");
    addItem (pitch, std::make_unique<ChoiceItem> (proc.apvts, "pitchMode", "MOTOR",
                                                  juce::StringArray { "Alta calidad", "Baja latencia" }));

    auto& robot = addSection ("ROBOT", juce::Colour (0xff5aa9ff));
    addKnob (robot, "robotAmt", "CANTIDAD", " %");
    addKnob (robot, "robotFreq", "FRECUENCIA", " Hz");

    auto& drive = addSection ("DRIVE", juce::Colour (0xffff7a45));
    addKnob (drive, "drive", "DISTORSION", " %");
    addItem (drive, std::make_unique<ToggleItem> (proc.apvts, "radio", "RADIO", juce::Colour (0xffff7a45)));

    auto& chorus = addSection ("CHORUS / DOBLE", juce::Colour (0xffb07cff));
    addKnob (chorus, "chorus", "CHORUS", " %");
    addKnob (chorus, "doubler", "DOBLADOR", " %");

    // Fila 3
    auto& delay = addSection ("DELAY", juce::Colour (0xffffc845));
    addKnob (delay, "delayTime", "TIEMPO", " ms");
    addKnob (delay, "delayFb", "FEEDBACK", " %");
    addKnob (delay, "delayMix", "MEZCLA", " %");

    auto& rev = addSection ("REVERB", juce::Colour (0xff4fd1ff));
    addKnob (rev, "revSize", "TAMANO", " %");
    addKnob (rev, "revMix", "MEZCLA", " %");

    auto& out = addSection ("SALIDA", juce::Colour (0xff8a94a8));
    addKnob (out, "mix", "DRY/WET", " %");
    addKnob (out, "outGain", "GANANCIA", " dB");

    // Encabezado
    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    presetLabel.setColour (juce::Label::textColourId, dimText);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    refreshPresetList();
    presetBox.setTextWhenNothingSelected ("Elegir preset...");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= userPresetBaseId)
            loadUserPreset (userPresetFiles[id - userPresetBaseId]);
        else if (id > 0)
            applyPreset (id - 1);
    };
    addAndMakeVisible (presetBox);

    saveButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a303c));
    saveButton.setColour (juce::TextButton::textColourOffId, textCol);
    saveButton.setTooltip ("Guardar la configuracion actual como preset propio");
    saveButton.onClick = [this] { askPresetName(); };
    addAndMakeVisible (saveButton);

    styleToggle (bypassButton, juce::Colour (0xffff4a4a));
    bypassButton.setTooltip ("Escuchar la voz sin efectos");
    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    // En modo programa (standalone): boton para escuchar el microfono
    isStandalone = proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone;
    if (isStandalone)
    {
        styleToggle (micButton, teal);
        micButton.setButtonText ("MIC");
        micButton.setTooltip ("Escuchar el microfono en vivo (usa auriculares para evitar acople)");
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            micButton.setToggleState (! (bool) holder->getMuteInputValue().getValue(), juce::dontSendNotification);
        micButton.onClick = [this]
        {
            if (auto* holder = juce::StandalonePluginHolder::getInstance())
                holder->getMuteInputValue().setValue (! micButton.getToggleState());
        };
        addAndMakeVisible (micButton);
    }

    setSize (1180, 720);
    startTimerHz (30);
}

juce::File VoxFXEditor::presetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("VoxFX").getChildFile ("Presets");
}

void VoxFXEditor::refreshPresetList()
{
    presetBox.clear (juce::dontSendNotification);

    int id = 1;
    for (auto& pr : presets())
        presetBox.addItem (pr.name, id++);

    userPresetFiles = presetFolder().findChildFiles (juce::File::findFiles, false, "*.vxpreset");
    userPresetFiles.sort();

    if (! userPresetFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("MIS PRESETS");
        for (int i = 0; i < userPresetFiles.size(); ++i)
            presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), userPresetBaseId + i);
    }
}

void VoxFXEditor::askPresetName()
{
    auto* window = new juce::AlertWindow ("Guardar preset", "Nombre del preset:", juce::MessageBoxIconType::NoIcon, this);
    window->addTextEditor ("name", "Mi preset");
    window->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    juce::Component::SafePointer<VoxFXEditor> safeThis (this);
    window->enterModalState (true, juce::ModalCallbackFunction::create ([safeThis, window] (int result)
    {
        if (result == 1 && safeThis != nullptr)
            safeThis->saveUserPreset (window->getTextEditorContents ("name"));
    }), true);
}

void VoxFXEditor::saveUserPreset (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty())
        return;

    auto folder = presetFolder();
    folder.createDirectory();
    auto file = folder.getChildFile (name + ".vxpreset");

    if (auto xml = proc.apvts.copyState().createXml())
        xml->writeTo (file);

    refreshPresetList();
    const int index = userPresetFiles.indexOf (file);
    if (index >= 0)
        presetBox.setSelectedId (userPresetBaseId + index, juce::dontSendNotification);
}

void VoxFXEditor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (proc.apvts.state.getType()))
        return;

    const float bypass = proc.apvts.getRawParameterValue ("bypass")->load();
    proc.apvts.replaceState (juce::ValueTree::fromXml (*xml));
    if (auto* b = proc.apvts.getParameter ("bypass"))
        b->setValueNotifyingHost (bypass > 0.5f ? 1.0f : 0.0f);
}

VoxFXEditor::~VoxFXEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

VoxFXEditor::Section& VoxFXEditor::addSection (const juce::String& title, juce::Colour colour)
{
    sections.push_back ({ title, colour, {}, {} });
    return sections.back();
}

void VoxFXEditor::addItem (Section& s, std::unique_ptr<juce::Component> item)
{
    addAndMakeVisible (*item);
    s.items.push_back (item.get());
    ownedItems.push_back (std::move (item));
}

Knob* VoxFXEditor::addKnob (Section& s, const juce::String& id, const juce::String& name, const juce::String& suffix)
{
    auto knob = std::make_unique<Knob> (proc.apvts, id, name, suffix, s.colour);
    auto* raw = knob.get();
    addItem (s, std::move (knob));
    return raw;
}

void VoxFXEditor::applyPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size()))
        return;

    const auto& preset = presets()[(size_t) index];

    for (auto* p : proc.getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p);
        if (ranged == nullptr || ranged->getParameterID() == "bypass" || ranged->getParameterID() == "tuneKey"
                                || ranged->getParameterID() == "pitchMode")
            continue;

        float norm = ranged->getDefaultValue();
        for (auto& [pid, value] : preset.values)
            if (ranged->getParameterID() == pid)
                norm = ranged->convertTo0to1 (value);

        ranged->beginChangeGesture();
        ranged->setValueNotifyingHost (norm);
        ranged->endChangeGesture();
    }
}

void VoxFXEditor::timerCallback()
{
    meterIn  = juce::jmax (proc.levelIn.load(),  meterIn  * 0.88f);
    meterOut = juce::jmax (proc.levelOut.load(), meterOut * 0.88f);
    meterGr  = juce::jmax (-proc.gainReductionDb.load(), meterGr * 0.9f);
    repaint (meterArea);
    if (noteDisplay != nullptr)
        noteDisplay->repaint();

    // Los formantes solo funcionan con el motor de alta calidad
    const bool highQuality = proc.apvts.getRawParameterValue ("pitchMode")->load() < 0.5f;
    if (formantKnob != nullptr && formantKnob->isEnabled() != highQuality)
    {
        formantKnob->setEnabled (highQuality);
        formantKnob->setAlpha (highQuality ? 1.0f : 0.35f);
    }

    const bool bypassed = proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypassed != lastBypassed)
    {
        lastBypassed = bypassed;
        repaint();
    }

    if (isStandalone)
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
            micButton.setToggleState (! (bool) holder->getMuteInputValue().getValue(), juce::dontSendNotification);
}

void VoxFXEditor::drawMeter (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, float frac, bool reverse)
{
    g.setColour (dimText);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (name, r.removeFromLeft (32.0f), juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff232833));
    g.fillRoundedRectangle (r, 3.0f);

    frac = juce::jlimit (0.0f, 1.0f, frac);
    if (reverse)
    {
        g.setColour (juce::Colour (0xffff5fa2));
        g.fillRoundedRectangle (r.withLeft (r.getRight() - r.getWidth() * frac), 3.0f);
        return;
    }

    juce::ColourGradient grad (teal, r.getX(), 0.0f, juce::Colour (0xffff4a4a), r.getRight(), 0.0f, false);
    grad.addColour (0.75, juce::Colour (0xffffc845));
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r.withWidth (r.getWidth() * frac), 3.0f);
}

void VoxFXEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.setColour (textCol);
    g.drawText ("VOX", 24, 14, 80, 44, juce::Justification::centredLeft);
    g.setColour (teal);
    g.drawText ("FX", 98, 14, 60, 44, juce::Justification::centredLeft);
    g.setColour (dimText);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("VOICE EFFECTS RACK  v3", 150, 26, 200, 20, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff262c38));
    g.fillRect (20, 74, getWidth() - 40, 1);

    auto dbFrac = [] (float level) { return (juce::Decibels::gainToDecibels (level, -60.0f) + 60.0f) / 66.0f; };
    auto m = meterArea.toFloat();
    const float rowH = m.getHeight() / 3.0f;
    drawMeter (g, m.removeFromTop (rowH).reduced (0.0f, 2.5f), "IN",  dbFrac (meterIn), false);
    drawMeter (g, m.removeFromTop (rowH).reduced (0.0f, 2.5f), "OUT", dbFrac (meterOut), false);
    drawMeter (g, m.reduced (0.0f, 2.5f), "COMP", meterGr / 20.0f, true);

    const bool bypassed = proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f;

    for (auto& s : sections)
    {
        auto b = s.bounds.toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (s.colour.withAlpha (bypassed ? 0.08f : 0.25f));
        g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);

        g.setColour (bypassed ? dimText : s.colour);
        g.fillRoundedRectangle (b.getX() + 14.0f, b.getY() + 14.0f, 4.0f, 14.0f, 2.0f);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (s.title, (int) b.getX() + 24, (int) b.getY() + 10, 200, 22, juce::Justification::centredLeft);
    }
}

void VoxFXEditor::layoutRow (juce::Rectangle<int> row, int first, int last)
{
    int totalItems = 0;
    for (int i = first; i <= last; ++i)
        totalItems += (int) sections[(size_t) i].items.size();

    const int gap = 12;
    const int available = row.getWidth() - gap * (last - first);
    int x = row.getX();

    for (int i = first; i <= last; ++i)
    {
        auto& s = sections[(size_t) i];
        const int w = (i == last) ? row.getRight() - x
                                  : available * (int) s.items.size() / totalItems;
        s.bounds = { x, row.getY(), w, row.getHeight() };
        x += w + gap;

        auto content = s.bounds.reduced (8).withTrimmedTop (28);
        const int itemW = content.getWidth() / juce::jmax (1, (int) s.items.size());
        for (auto* item : s.items)
            item->setBounds (content.removeFromLeft (itemW));
    }
}

void VoxFXEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (74).reduced (20, 12);

    meterArea = header.removeFromRight (220);
    header.removeFromRight (20);
    if (isStandalone)
    {
        micButton.setBounds (header.removeFromRight (70).withSizeKeepingCentre (70, 32));
        header.removeFromRight (8);
    }
    bypassButton.setBounds (header.removeFromRight (90).withSizeKeepingCentre (90, 32));
    header.removeFromRight (16);
    saveButton.setBounds (header.removeFromRight (84).withSizeKeepingCentre (84, 32));
    header.removeFromRight (6);
    presetBox.setBounds (header.removeFromRight (210).withSizeKeepingCentre (210, 32));
    presetLabel.setBounds (header.removeFromRight (64));

    auto body = r.reduced (20, 14);
    const int gap = 12;
    const int rowH = (body.getHeight() - gap * 2) / 3;
    auto row1 = body.removeFromTop (rowH); body.removeFromTop (gap);
    auto row2 = body.removeFromTop (rowH); body.removeFromTop (gap);
    auto row3 = body;

    layoutRow (row1, 0, 1);  // VOZ, AUTOTUNE
    layoutRow (row2, 2, 5);  // PITCH, ROBOT, DRIVE, CHORUS
    layoutRow (row3, 6, 8);  // DELAY, REVERB, SALIDA
}
