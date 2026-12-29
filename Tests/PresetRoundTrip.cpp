#include "PluginProcessor.h"
#include "Synth/UserPresets.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
int fails = 0;

void check (bool ok, const char* expr, int line)
{
    if (! ok)
    {
        std::cerr << "FAIL line " << line << ": " << expr << "\n";
        ++fails;
    }
}

#define CHECK(cond) check ((cond), #cond, __LINE__)

void setParam (an77::Processor& proc, const char* id, float value)
{
    if (auto* param = proc.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void scramble (an77::Processor& proc)
{
    proc.loadFactoryPreset (0);
}

bool paramsMatchProcessor (an77::Processor& proc, const an77::Params& expected)
{
    return an77::paramsEqual (proc.captureParams(), expected);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("analog770-processor-presets");
    dir.deleteRecursively();
    dir.createDirectory();
#if defined (_WIN32)
    _putenv_s ("ANALOG770_PRESET_DIR", dir.getFullPathName().toRawUTF8());
#else
    setenv ("ANALOG770_PRESET_DIR", dir.getFullPathName().toRawUTF8(), 1);
#endif

    an77::Processor proc;
    proc.prepareToPlay (48000.0, 256);

    setParam (proc, "vco1Pitch", -1.25f);
    setParam (proc, "vco1Octave", 4.f);
    setParam (proc, "vco1Wave", 5.f);
    setParam (proc, "vco2Fine", 2.5f);
    setParam (proc, "vco2Coarse", 19.75f);
    setParam (proc, "vco2Mode", 3.f);
    setParam (proc, "mixer", 6.125f);
    setParam (proc, "level", 3.5f);
    setParam (proc, "lfoSpeed", 8.25f);
    setParam (proc, "travelerHP", 1.75f);
    setParam (proc, "travelerLP", 4.5f);
    setParam (proc, "bright", 2.f);
    setParam (proc, "filterLfo", 1.f);
    setParam (proc, "expandLP", 2.f);
    setParam (proc, "expandHP", 1.f);
    setParam (proc, "attack", 3.125f);
    setParam (proc, "singing", 5.875f);
    setParam (proc, "egRange", 2.f);
    setParam (proc, "egMode", 0.f);
    setParam (proc, "sustainTime", 2.f);
    setParam (proc, "trigger", 1.f);
    setParam (proc, "portamento", 7.5f);
    setParam (proc, "portMode", 0.f);
    setParam (proc, "bendDir", 2.f);
    setParam (proc, "bendDelay", 6.25f);
    setParam (proc, "bendSpeed", 1.5f);
    setParam (proc, "vibratoMode", 2.f);
    setParam (proc, "vibratoDepth", 8.75f);
    setParam (proc, "vibratoSpeed", 9.125f);
    setParam (proc, "volume", 4.25f);
    setParam (proc, "age", 7.75f);
    setParam (proc, "velocity", 3.5f);
    setParam (proc, "bendRange", 7.5f);
    setParam (proc, "keyTrack", 6.25f);
    setParam (proc, "pulseWidth", 0.61f);
    setParam (proc, "notePriority", 1.f);
    setParam (proc, "legato", 0.f);

    const an77::Params saved = proc.captureParams();
    juce::String error;
    CHECK (proc.saveUserPresetNamed ("Night Lead", error));
    CHECK (proc.getCurrentPresetName() == "Night Lead");
    CHECK (proc.currentPresetIsUser());

    scramble (proc);
    CHECK (! paramsMatchProcessor (proc, saved));
    CHECK (proc.loadUserPresetNamed ("Night Lead", error));
    CHECK (paramsMatchProcessor (proc, saved));
    CHECK (proc.getCurrentPresetName() == "Night Lead");

    juce::MemoryBlock session;
    proc.getStateInformation (session);

    an77::Processor restored;
    restored.setStateInformation (session.getData(), (int) session.getSize());
    CHECK (paramsMatchProcessor (restored, saved));
    CHECK (restored.getCurrentPresetName() == "Night Lead");
    CHECK (restored.currentPresetIsUser());

    // Old sessions stored only the factory program index and APVTS values.
    juce::ValueTree oldState = proc.apvts.copyState();
    oldState.setProperty ("program", 1, nullptr);
    juce::MemoryBlock oldSession;
    if (auto xml = oldState.createXml())
        juce::AudioProcessor::copyXmlToBinary (*xml, oldSession);

    an77::Processor legacy;
    legacy.setStateInformation (oldSession.getData(), (int) oldSession.getSize());
    CHECK (paramsMatchProcessor (legacy, saved));
    CHECK (legacy.getCurrentProgram() == 1);
    CHECK (legacy.getCurrentPresetName() == "Forgetting How");
    CHECK (! legacy.currentPresetIsUser());

    CHECK (! proc.saveUserPresetNamed ("Forgetting How", error));
    CHECK (! proc.saveUserPresetNamed ("", error));
    CHECK (! proc.loadUserPresetNamed ("missing", error));

    const auto exported = dir.getChildFile ("export-test.an77");
    CHECK (proc.exportCurrentPresetFile (exported, error));
    scramble (proc);
    CHECK (proc.importUserPresetFile (exported, error));
    CHECK (paramsMatchProcessor (proc, saved));

    const auto corrupt = dir.getChildFile ("Broken.an77");
    corrupt.replaceWithText ("nope\n");
    CHECK (! proc.importUserPresetFile (corrupt, error));
    CHECK (paramsMatchProcessor (proc, saved));

    CHECK (proc.deleteUserPresetNamed ("Night Lead", error));
    CHECK (! proc.loadUserPresetNamed ("Night Lead", error));

    const an77::Params originalHow = an77::preset (1);
    proc.loadFactoryPreset (1);
    CHECK (proc.captureParams().vibratoMode == originalHow.vibratoMode);
    CHECK (proc.captureParams().mixer == originalHow.mixer);
    proc.loadFactoryPreset (16);
    CHECK (proc.getCurrentPresetName() == "Forgetting How 2");
    CHECK (proc.captureParams().sustainTime == 1);
    CHECK (proc.captureParams().vibratoMode == 1);

    dir.deleteRecursively();

    if (fails != 0)
    {
        std::cerr << fails << " checks failed\n";
        return 1;
    }
    std::cout << "preset round-trip ok\n";
    return 0;
}
