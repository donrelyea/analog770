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
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void scheduleScreenFit();
    void applyScreenFit (int attempt, int generation);
    void applyFittedContentSize (int w, int h);
    void rebuildPresetMenu();
    void syncPresetMenu();
    void saveCurrentPreset();
    void promptSavePresetAs (const juce::String& suggested);
    void deleteCurrentPreset();
    void showPresetFileMenu();
    void importPresetFile();
    void exportPresetFile();
    void showPresetMessage (const juce::String& title, const juce::String& message);

    Processor& synth;
    std::unique_ptr<juce::LookAndFeel> look;
    std::vector<std::unique_ptr<DragSlider>> knobs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::ComboBox presets;
    juce::TextButton savePreset { "SAVE" };
    juce::TextButton saveAsPreset { "SAVE AS" };
    juce::TextButton deletePreset { "DEL" };
    juce::TextButton filePreset { "FILE" };
    juce::TextButton gang { "GANG" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::ScopedMessageBox dialog;
    juce::MidiKeyboardComponent keyboard;
    bool showKeys = false;
    bool updatingPreset = false;
    bool linking = false;
    int designW = 1280;
    int designH = 640;
    int screenFitGeneration = 0;
    int screenFitStableHits = 0;
    bool screenFitDone = false;
    bool haveFitFrame = false;
    juce::Rectangle<int> lastFitFrame;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};

} // namespace an77
