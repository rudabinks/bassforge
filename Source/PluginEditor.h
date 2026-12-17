#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace bfui
{
const juce::Colour bg       { 0xff0d0d12 };
const juce::Colour panel    { 0xff181822 };
const juce::Colour panelHi  { 0xff222232 };
const juce::Colour accent   { 0xff8cff3a }; // acid green
const juce::Colour accent2  { 0xffb455ff }; // purple
const juce::Colour textDim  { 0xff9a9ab0 };

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (12.5f)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (13.f)); }
};

// One knob / combo / toggle bound to a parameter
class ParamControl : public juce::Component
{
public:
    ParamControl (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, juce::Colour);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String label;
    juce::Slider slider;
    juce::ComboBox combo;
    juce::ToggleButton toggle;
    enum Kind { knob, choice, onoff } kind = knob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bAtt;
};

class MatrixRow : public juce::Component
{
public:
    MatrixRow (juce::AudioProcessorValueTreeState&, int slot);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    int slot;
    juce::ComboBox src, dst;
    juce::Slider amt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAtt, dstAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amtAtt;
};
} // namespace bfui

class BassForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BassForgeEditor (BassForgeProcessor&);
    ~BassForgeEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Section
    {
        juce::String title;
        int cols = 3;
        juce::Colour colour;
        std::vector<juce::Component*> items;
        juce::Rectangle<int> bounds;
    };

    BassForgeProcessor& proc;
    bfui::Look look;
    std::vector<std::unique_ptr<bfui::ParamControl>> controls;
    std::vector<std::unique_ptr<bfui::MatrixRow>> matrixRows;
    std::vector<Section> sections;
    Section* matrixSection = nullptr;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, randomBtn { "RANDOM" }, mutateBtn { "MUTATE" };
    // Standalone only: on-screen keyboard playable with the computer keyboard (AZERTY)
    bool standalone = false;
    std::unique_ptr<juce::MidiKeyboardComponent> keyboard;
    juce::TextButton octDown { "OCT -" }, octUp { "OCT +" };
    juce::Label octLabel;
    int baseOctave = 3;
    void setBaseOctave (int);
    static constexpr int keyboardH = 110;
    float meter = 0.f;
    int shownProgram = -1;

    Section& addSection (const juce::String& title, int cols, juce::Colour c,
                         std::initializer_list<std::pair<const char*, const char*>> params);
    void layoutSection (Section&, juce::Rectangle<int>);
    void timerCallback() override;
    void refreshPresetBox();

    static constexpr int cellW = 74, cellH = 84, headerH = 22;
};
