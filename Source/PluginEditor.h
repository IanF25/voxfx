#pragma once

#include "PluginProcessor.h"

class VoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VoxLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
          const juce::String& name, const juce::String& suffix, juce::Colour accent);
    void resized() override;

private:
    juce::Label label;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class ToggleItem : public juce::Component
{
public:
    ToggleItem (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                const juce::String& name, juce::Colour accent);
    void resized() override;

private:
    juce::TextButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

class ChoiceItem : public juce::Component
{
public:
    ChoiceItem (juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
                const juce::String& name, const juce::StringArray& choices);
    void resized() override;

private:
    juce::Label label;
    juce::ComboBox box;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class NoteDisplay : public juce::Component
{
public:
    NoteDisplay (VoxFXProcessor& p, juce::Colour accent) : proc (p), colour (accent) {}
    void paint (juce::Graphics&) override;

private:
    VoxFXProcessor& proc;
    juce::Colour colour;
    float shownMidi = -1.0f;
};

class VoxFXEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VoxFXEditor (VoxFXProcessor&);
    ~VoxFXEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Section
    {
        juce::String title;
        juce::Colour colour;
        std::vector<juce::Component*> items;
        juce::Rectangle<int> bounds;
    };

    void timerCallback() override;
    void applyPreset (int index);
    void refreshPresetList();
    void askPresetName();
    void saveUserPreset (const juce::String& name);
    void loadUserPreset (const juce::File& file);
    static juce::File presetFolder();
    Section& addSection (const juce::String& title, juce::Colour colour);
    Knob* addKnob (Section&, const juce::String& id, const juce::String& name, const juce::String& suffix);
    void addItem (Section&, std::unique_ptr<juce::Component> item);
    void layoutRow (juce::Rectangle<int> row, int firstSection, int lastSection);
    void drawMeter (juce::Graphics&, juce::Rectangle<float> r, const juce::String& name, float frac, bool reverse);

    VoxFXProcessor& proc;
    VoxLookAndFeel lnf;
    std::vector<std::unique_ptr<juce::Component>> ownedItems;
    std::vector<Section> sections;
    NoteDisplay* noteDisplay = nullptr;
    Knob* formantKnob = nullptr;

    juce::ComboBox presetBox;
    juce::Label presetLabel;
    juce::TextButton saveButton { "GUARDAR" };
    juce::Array<juce::File> userPresetFiles;
    static constexpr int userPresetBaseId = 1000;
    juce::TextButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::TextButton micButton { "MIC" };
    bool isStandalone = false, lastBypassed = false;
    juce::TooltipWindow tooltipWindow { this, 600 };

    float meterIn = 0.0f, meterOut = 0.0f, meterGr = 0.0f;
    juce::Rectangle<int> meterArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxFXEditor)
};
