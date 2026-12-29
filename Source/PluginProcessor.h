#pragma once

#include "Synth/Engine.h"
#include "Synth/UserPresets.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

namespace an77
{

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Analog770"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 9.0; }

    int getNumPrograms() override { return presetCount; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboard;
    std::atomic<bool> showKeyboard { false };

    float lamp() const { return engine.meter(); }

    Params captureParams() const { return readParams(); }
    void applyParams (const Params& p);
    juce::String getCurrentPresetName() const { return currentPresetName; }
    bool currentPresetIsUser() const { return currentIsUser; }
    juce::StringArray getUserPresetNames() const;
    juce::File getUserPresetDirectory() const;
    bool loadFactoryPreset (int index);
    bool loadUserPresetNamed (const juce::String& name, juce::String& error);
    bool saveUserPresetNamed (const juce::String& name, juce::String& error);
    bool deleteUserPresetNamed (const juce::String& name, juce::String& error);
    bool importUserPresetFile (const juce::File& file, juce::String& error);
    bool exportCurrentPresetFile (const juce::File& file, juce::String& error);
    void refreshUserPresets();

private:
    struct Atoms
    {
        std::atomic<float>* vco1Pitch = nullptr;
        std::atomic<float>* vco1Octave = nullptr;
        std::atomic<float>* vco1Wave = nullptr;
        std::atomic<float>* vco2Fine = nullptr;
        std::atomic<float>* vco2Coarse = nullptr;
        std::atomic<float>* vco2Mode = nullptr;
        std::atomic<float>* mixer = nullptr;
        std::atomic<float>* level = nullptr;
        std::atomic<float>* lfoSpeed = nullptr;
        std::atomic<float>* travelerHP = nullptr;
        std::atomic<float>* travelerLP = nullptr;
        std::atomic<float>* bright = nullptr;
        std::atomic<float>* filterLfo = nullptr;
        std::atomic<float>* expandLP = nullptr;
        std::atomic<float>* expandHP = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* singing = nullptr;
        std::atomic<float>* egRange = nullptr;
        std::atomic<float>* egMode = nullptr;
        std::atomic<float>* sustainTime = nullptr;
        std::atomic<float>* trigger = nullptr;
        std::atomic<float>* portamento = nullptr;
        std::atomic<float>* portMode = nullptr;
        std::atomic<float>* bendDir = nullptr;
        std::atomic<float>* bendDelay = nullptr;
        std::atomic<float>* bendSpeed = nullptr;
        std::atomic<float>* vibratoMode = nullptr;
        std::atomic<float>* vibratoDepth = nullptr;
        std::atomic<float>* vibratoSpeed = nullptr;
        std::atomic<float>* volume = nullptr;
        std::atomic<float>* age = nullptr;
        std::atomic<float>* velocity = nullptr;
        std::atomic<float>* bendRange = nullptr;
        std::atomic<float>* keyTrack = nullptr;
        std::atomic<float>* pulseWidth = nullptr;
        std::atomic<float>* notePriority = nullptr;
        std::atomic<float>* legato = nullptr;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void cacheAtoms();
    Params readParams() const;
    void applyMidi (const juce::MidiMessage& msg);

    Engine engine;
    Atoms atoms;
    int program = 0;
    juce::String currentPresetName { presetName (0) };
    bool currentIsUser = false;
    juce::StringArray userPresetNames;
    std::atomic<bool> snapRequest { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};

} // namespace an77
