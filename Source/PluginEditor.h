#pragma once

#include "PluginProcessor.h"

namespace an77
{

struct DragSlider;

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    Processor& synth;
    std::unique_ptr<juce::LookAndFeel> look;
    std::vector<std::unique_ptr<DragSlider>> knobs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::ComboBox presets;
    juce::TextButton gang { "GANG" };
    juce::MidiKeyboardComponent keyboard;
    bool showKeys = false;
    bool updatingPreset = false;
    bool linking = false;
    int designW = 1280;
    int designH = 640;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};

} // namespace an77
