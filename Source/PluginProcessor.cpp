#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace an77
{
namespace
{
juce::String indexText (float value, int last, const char* (*name) (int))
{
    const int i = std::clamp ((int) std::lround (value), 0, last);
    return name (i);
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayoutImpl()
{
    using F = juce::AudioParameterFloat;
    using Attr = juce::AudioParameterFloatAttributes;
    const Params d {};
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto add = [&] (const char* id, const char* name, float lo, float hi, float def, float step, auto text)
    {
        layout.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name,
                                         juce::NormalisableRange<float> (lo, hi, step), def,
                                         Attr().withStringFromValueFunction (text)));
    };

    auto num = [] (int decimals)
    {
        return [decimals] (float v, int)
        {
            return juce::String (v, decimals);
        };
    };

    add ("vco1Pitch", "VCO 1 Pitch", -5.f, 5.f, d.vco1Pitch, 0.f,
         [] (float v, int) { return juce::String (v, 2) + " st"; });
    add ("vco1Octave", "VCO 1 Octave", 0.f, 5.f, (float) d.vco1Octave, 1.f,
         [] (float v, int) { return indexText (v, 5, octaveName); });
    add ("vco1Wave", "VCO 1 Wave", 0.f, 6.f, (float) d.vco1Wave, 1.f,
         [] (float v, int) { return indexText (v, 6, vco1WaveName); });
    add ("vco2Fine", "VCO 2 Fine", -5.f, 5.f, d.vco2Fine, 0.f,
         [] (float v, int) { return juce::String (v, 2) + " st"; });
    add ("vco2Coarse", "VCO 2 Coarse", -12.f, 36.f, d.vco2Coarse, 0.f,
         [] (float v, int) { return juce::String (v, 2) + " st"; });
    add ("vco2Mode", "VCO 2 Mode", 0.f, 5.f, (float) d.vco2Mode, 1.f,
         [] (float v, int) { return indexText (v, 5, vco2ModeName); });
    add ("mixer", "Mixer", 0.f, 10.f, d.mixer, 0.f, num (2));
    add ("level", "Mixer Level", 0.f, 10.f, d.level, 0.f, num (2));
    add ("lfoSpeed", "LFO Speed", 0.f, 10.f, d.lfoSpeed, 0.f, num (2));
    add ("travelerHP", "Traveler High Pass", 0.f, 10.f, d.travelerHP, 0.f, num (2));
    add ("travelerLP", "Traveler Low Pass", 0.f, 10.f, d.travelerLP, 0.f, num (2));
    add ("bright", "Bright", 0.f, 2.f, (float) d.bright, 1.f,
         [] (float v, int) { return indexText (v, 2, brightName); });
    add ("filterLfo", "Filter LFO", 0.f, 2.f, (float) d.filterLfo, 1.f,
         [] (float v, int) { return indexText (v, 2, depthName); });
    add ("expandLP", "Expand Low Pass", 0.f, 2.f, (float) d.expandLP, 1.f,
         [] (float v, int) { return indexText (v, 2, expandName); });
    add ("expandHP", "Expand High Pass", 0.f, 2.f, (float) d.expandHP, 1.f,
         [] (float v, int) { return indexText (v, 2, expandName); });
    add ("attack", "Attack Time", 0.f, 10.f, d.attack, 0.f, num (2));
    add ("singing", "Singing Level", 0.f, 10.f, d.singing, 0.f, num (2));
    add ("egRange", "Envelope Range", 0.f, 2.f, (float) d.egRange, 1.f,
         [] (float v, int) { return indexText (v, 2, rangeName); });
    add ("egMode", "Envelope Mode", 0.f, 2.f, (float) d.egMode, 1.f,
         [] (float v, int) { return indexText (v, 2, egModeName); });
    add ("sustainTime", "Sustain Time", 0.f, 2.f, (float) d.sustainTime, 1.f,
         [] (float v, int) { return indexText (v, 2, sustainName); });
    add ("trigger", "Trigger", 0.f, 2.f, (float) d.trigger, 1.f,
         [] (float v, int) { return indexText (v, 2, triggerName); });
    add ("portamento", "Portamento", 0.f, 10.f, d.portamento, 0.f, num (2));
    add ("portMode", "Portamento Mode", 0.f, 2.f, (float) d.portMode, 1.f,
         [] (float v, int) { return indexText (v, 2, portModeName); });
    add ("bendDir", "Bend", 0.f, 2.f, (float) d.bendDir, 1.f,
         [] (float v, int) { return indexText (v, 2, bendDirName); });
    add ("bendDelay", "Bend Delay", 0.f, 10.f, d.bendDelay, 0.f, num (2));
    add ("bendSpeed", "Bend Speed", 0.f, 10.f, d.bendSpeed, 0.f, num (2));
    add ("vibratoMode", "Vibrato", 0.f, 2.f, (float) d.vibratoMode, 1.f,
         [] (float v, int) { return indexText (v, 2, vibratoModeName); });
    add ("vibratoDepth", "Vibrato Depth", 0.f, 10.f, d.vibratoDepth, 0.f, num (2));
    add ("vibratoSpeed", "Vibrato Speed", 0.f, 10.f, d.vibratoSpeed, 0.f, num (2));
    add ("volume", "Volume", 0.f, 10.f, d.volume, 0.f, num (2));
    add ("age", "Age", 0.f, 10.f, d.age, 0.f, num (2));
    add ("velocity", "Velocity", 0.f, 10.f, d.velocity, 0.f, num (2));
    add ("bendRange", "Pitch Bend Range", 0.f, 12.f, d.bendRange, 0.f,
         [] (float v, int) { return juce::String (v, 1) + " st"; });
    add ("keyTrack", "Key Track", 0.f, 10.f, d.keyTrack, 0.f, num (2));
    add ("pulseWidth", "Pulse Width", 0.05f, 0.95f, d.pulseWidth, 0.f,
         [] (float v, int) { return juce::String (juce::roundToInt (v * 100.f)) + "%"; });
    add ("notePriority", "Note Priority", 0.f, 1.f, (float) d.notePriority, 1.f,
         [] (float v, int) { return indexText (v, 1, priorityName); });
    add ("legato", "Legato", 0.f, 1.f, (float) d.legato, 1.f,
         [] (float v, int) { return indexText (v, 1, onOffName); });
    return layout;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
{
    return createLayoutImpl();
}

Processor::Processor()
    : juce::AudioProcessor (BusesProperties()
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AN77", createLayout())
{
    cacheAtoms();
    refreshUserPresets();
}

Processor::~Processor() = default;

void Processor::cacheAtoms()
{
    auto grab = [this] (const char* id) -> std::atomic<float>*
    {
        auto* p = apvts.getRawParameterValue (id);
        jassert (p != nullptr);
        return p;
    };
    atoms.vco1Pitch = grab ("vco1Pitch");
    atoms.vco1Octave = grab ("vco1Octave");
    atoms.vco1Wave = grab ("vco1Wave");
    atoms.vco2Fine = grab ("vco2Fine");
    atoms.vco2Coarse = grab ("vco2Coarse");
    atoms.vco2Mode = grab ("vco2Mode");
    atoms.mixer = grab ("mixer");
    atoms.level = grab ("level");
    atoms.lfoSpeed = grab ("lfoSpeed");
    atoms.travelerHP = grab ("travelerHP");
    atoms.travelerLP = grab ("travelerLP");
    atoms.bright = grab ("bright");
    atoms.filterLfo = grab ("filterLfo");
    atoms.expandLP = grab ("expandLP");
    atoms.expandHP = grab ("expandHP");
    atoms.attack = grab ("attack");
    atoms.singing = grab ("singing");
    atoms.egRange = grab ("egRange");
    atoms.egMode = grab ("egMode");
    atoms.sustainTime = grab ("sustainTime");
    atoms.trigger = grab ("trigger");
    atoms.portamento = grab ("portamento");
    atoms.portMode = grab ("portMode");
    atoms.bendDir = grab ("bendDir");
    atoms.bendDelay = grab ("bendDelay");
    atoms.bendSpeed = grab ("bendSpeed");
    atoms.vibratoMode = grab ("vibratoMode");
    atoms.vibratoDepth = grab ("vibratoDepth");
    atoms.vibratoSpeed = grab ("vibratoSpeed");
    atoms.volume = grab ("volume");
    atoms.age = grab ("age");
    atoms.velocity = grab ("velocity");
    atoms.bendRange = grab ("bendRange");
    atoms.keyTrack = grab ("keyTrack");
    atoms.pulseWidth = grab ("pulseWidth");
    atoms.notePriority = grab ("notePriority");
    atoms.legato = grab ("legato");
}

Params Processor::readParams() const
{
    auto f = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto i = [] (std::atomic<float>* a) { return (int) std::lround (a->load (std::memory_order_relaxed)); };
    Params p;
    p.vco1Pitch = f (atoms.vco1Pitch);
    p.vco1Octave = i (atoms.vco1Octave);
    p.vco1Wave = i (atoms.vco1Wave);
    p.vco2Fine = f (atoms.vco2Fine);
    p.vco2Coarse = f (atoms.vco2Coarse);
    p.vco2Mode = i (atoms.vco2Mode);
    p.mixer = f (atoms.mixer);
    p.level = f (atoms.level);
    p.lfoSpeed = f (atoms.lfoSpeed);
    p.travelerHP = f (atoms.travelerHP);
    p.travelerLP = f (atoms.travelerLP);
    p.bright = i (atoms.bright);
    p.filterLfo = i (atoms.filterLfo);
    p.expandLP = i (atoms.expandLP);
    p.expandHP = i (atoms.expandHP);
    p.attack = f (atoms.attack);
    p.singing = f (atoms.singing);
    p.egRange = i (atoms.egRange);
    p.egMode = i (atoms.egMode);
    p.sustainTime = i (atoms.sustainTime);
    p.trigger = i (atoms.trigger);
    p.portamento = f (atoms.portamento);
    p.portMode = i (atoms.portMode);
    p.bendDir = i (atoms.bendDir);
    p.bendDelay = f (atoms.bendDelay);
    p.bendSpeed = f (atoms.bendSpeed);
    p.vibratoMode = i (atoms.vibratoMode);
    p.vibratoDepth = f (atoms.vibratoDepth);
    p.vibratoSpeed = f (atoms.vibratoSpeed);
    p.volume = f (atoms.volume);
    p.age = f (atoms.age);
    p.velocity = f (atoms.velocity);
    p.bendRange = f (atoms.bendRange);
    p.keyTrack = f (atoms.keyTrack);
    p.pulseWidth = f (atoms.pulseWidth);
    p.notePriority = i (atoms.notePriority);
    p.legato = i (atoms.legato);
    return p;
}

void Processor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate > 0.0 ? sampleRate : 44100.0);
    engine.setParams (readParams());
    engine.snap();
}

void Processor::releaseResources()
{
    engine.reset();
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    // No audio input, so Reason lists this as an instrument rather than an effect.
    return layouts.getMainInputChannelSet().isDisabled();
}

void Processor::applyMidi (const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
        engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    else if (msg.isNoteOff())
        engine.noteOff (msg.getNoteNumber());
    else if (msg.isPitchWheel())
        engine.pitchBend (((float) msg.getPitchWheelValue() - 8192.f) / 8192.f);
    else if (msg.isController())
    {
        const int cc = msg.getControllerNumber();
        const float v = (float) msg.getControllerValue() / 127.f;
        if (cc == 1)
            engine.modWheel (v);
        else if (cc == 2)
            engine.breath (v);
        else if (cc == 64)
            engine.sustainPedal (msg.getControllerValue() >= 64);
        else if (cc == 120)
            engine.allSoundOff();
        else if (cc == 123)
            engine.allNotesOff();
    }
    else if (msg.isChannelPressure())
        engine.breath ((float) msg.getChannelPressureValue() / 127.f);
    else if (msg.isAftertouch())
        engine.breath ((float) msg.getAfterTouchValue() / 127.f);
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0)
        return;

    if (engine.sampleRate() <= 0.0)
        prepareToPlay (getSampleRate() > 0.0 ? getSampleRate() : 44100.0, n);

    engine.setParams (readParams());
    if (snapRequest.exchange (false))
        engine.snap();

    if (wrapperType == wrapperType_Standalone)
        keyboard.processNextMidiBuffer (midi, 0, n, true);

    auto outBus = getBusBuffer (buffer, false, 0);
    if (outBus.getNumChannels() <= 0)
        return;
    float* out0 = outBus.getWritePointer (0);

    int offset = 0;
    for (const auto meta : midi)
    {
        int at = meta.samplePosition;
        if (at < 0)
            at = 0;
        if (at > n)
            at = n;
        if (at > offset)
        {
            engine.process (out0 + offset, at - offset);
            offset = at;
        }
        applyMidi (meta.getMessage());
    }
    if (offset < n)
        engine.process (out0 + offset, n - offset);

    for (int ch = 1; ch < outBus.getNumChannels(); ++ch)
        juce::FloatVectorOperations::copy (outBus.getWritePointer (ch), out0, n);
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new Editor (*this);
}

void Processor::applyParams (const Params& p)
{
    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    set ("vco1Pitch", p.vco1Pitch);
    set ("vco1Octave", (float) p.vco1Octave);
    set ("vco1Wave", (float) p.vco1Wave);
    set ("vco2Fine", p.vco2Fine);
    set ("vco2Coarse", p.vco2Coarse);
    set ("vco2Mode", (float) p.vco2Mode);
    set ("mixer", p.mixer);
    set ("level", p.level);
    set ("lfoSpeed", p.lfoSpeed);
    set ("travelerHP", p.travelerHP);
    set ("travelerLP", p.travelerLP);
    set ("bright", (float) p.bright);
    set ("filterLfo", (float) p.filterLfo);
    set ("expandLP", (float) p.expandLP);
    set ("expandHP", (float) p.expandHP);
    set ("attack", p.attack);
    set ("singing", p.singing);
    set ("egRange", (float) p.egRange);
    set ("egMode", (float) p.egMode);
    set ("sustainTime", (float) p.sustainTime);
    set ("trigger", (float) p.trigger);
    set ("portamento", p.portamento);
    set ("portMode", (float) p.portMode);
    set ("bendDir", (float) p.bendDir);
    set ("bendDelay", p.bendDelay);
    set ("bendSpeed", p.bendSpeed);
    set ("vibratoMode", (float) p.vibratoMode);
    set ("vibratoDepth", p.vibratoDepth);
    set ("vibratoSpeed", p.vibratoSpeed);
    set ("volume", p.volume);
    set ("age", p.age);
    set ("velocity", p.velocity);
    set ("bendRange", p.bendRange);
    set ("keyTrack", p.keyTrack);
    set ("pulseWidth", p.pulseWidth);
    set ("notePriority", (float) p.notePriority);
    set ("legato", (float) p.legato);
    snapRequest.store (true);
}

void Processor::setCurrentProgram (int index)
{
    loadFactoryPreset (index);
}

bool Processor::loadFactoryPreset (int index)
{
    index = juce::jlimit (0, presetCount - 1, index);
    program = index;
    currentIsUser = false;
    currentPresetName = presetName (index);
    applyParams (preset (index));
    return true;
}

const juce::String Processor::getProgramName (int index)
{
    return presetName (index);
}

juce::File Processor::getUserPresetDirectory() const
{
    return juce::File (userPresetDirectory());
}

void Processor::refreshUserPresets()
{
    userPresetNames.clear();
    for (const auto& name : listUserPresetNames (userPresetDirectory()))
        userPresetNames.add (name);
}

juce::StringArray Processor::getUserPresetNames() const
{
    return userPresetNames;
}

bool Processor::loadUserPresetNamed (const juce::String& name, juce::String& error)
{
    UserPreset loaded;
    std::string err;
    if (! loadUserPreset (userPresetDirectory(), name.toStdString(), loaded, err))
    {
        error = err;
        return false;
    }
    currentIsUser = true;
    currentPresetName = loaded.name;
    applyParams (loaded.params);
    return true;
}

bool Processor::saveUserPresetNamed (const juce::String& name, juce::String& error)
{
    UserPreset stored;
    stored.name = name.toStdString();
    stored.params = readParams();
    std::string err;
    if (! saveUserPreset (userPresetDirectory(), stored, err))
    {
        error = err;
        return false;
    }
    currentIsUser = true;
    currentPresetName = sanitizePresetName (stored.name);
    refreshUserPresets();
    return true;
}

bool Processor::deleteUserPresetNamed (const juce::String& name, juce::String& error)
{
    std::string err;
    if (! deleteUserPreset (userPresetDirectory(), name.toStdString(), err))
    {
        error = err;
        return false;
    }
    if (currentIsUser && currentPresetName == name)
        currentIsUser = false;
    refreshUserPresets();
    return true;
}

bool Processor::importUserPresetFile (const juce::File& file, juce::String& error)
{
    UserPreset loaded;
    std::string err;
    if (! readPresetFile (file.getFullPathName().toStdString(), loaded, err))
    {
        error = err;
        return false;
    }
    if (isFactoryPresetName (loaded.name))
    {
        error = "That name is reserved for a factory program. Rename the file and try again.";
        return false;
    }
    if (! saveUserPreset (userPresetDirectory(), loaded, err))
    {
        error = err;
        return false;
    }
    refreshUserPresets();
    currentIsUser = true;
    currentPresetName = loaded.name;
    applyParams (loaded.params);
    return true;
}

bool Processor::exportCurrentPresetFile (const juce::File& file, juce::String& error)
{
    UserPreset stored;
    stored.name = currentPresetName.toStdString();
    if (sanitizePresetName (stored.name).empty())
        stored.name = "Analog770 Preset";
    stored.params = readParams();
    std::string err;
    juce::File dest = file;
    if (! dest.hasFileExtension (".an77"))
        dest = dest.withFileExtension (".an77");
    if (! writePresetFile (dest.getFullPathName().toStdString(), stored, err))
    {
        error = err;
        return false;
    }
    return true;
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    state.setProperty ("presetName", currentPresetName, nullptr);
    state.setProperty ("presetUser", currentIsUser ? 1 : 0, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid())
        {
            program = juce::jlimit (0, presetCount - 1, (int) tree.getProperty ("program", 0));
            const juce::String savedName = tree.getProperty ("presetName").toString();
            currentIsUser = ((int) tree.getProperty ("presetUser", 0)) != 0;
            if (savedName.isNotEmpty())
                currentPresetName = savedName;
            else
            {
                currentIsUser = false;
                currentPresetName = presetName (program);
            }
            apvts.replaceState (tree);
            snapRequest.store (true);
        }
    }
}

} // namespace an77

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new an77::Processor();
}
