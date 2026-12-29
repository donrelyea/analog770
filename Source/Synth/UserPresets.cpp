#include "UserPresets.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace an77
{
namespace
{
namespace fs = std::filesystem;

std::string trim (std::string s)
{
    auto notSpace = [] (unsigned char c) { return ! std::isspace (c); };
    s.erase (s.begin(), std::find_if (s.begin(), s.end(), notSpace));
    s.erase (std::find_if (s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

std::string toLower (std::string s)
{
    for (char& c : s)
        c = (char) std::tolower ((unsigned char) c);
    return s;
}

bool isReservedName (const std::string& lower)
{
    return lower == "." || lower == ".." || lower == "con" || lower == "prn"
        || lower == "aux" || lower == "nul";
}

std::string homeDirectory()
{
    if (const char* home = std::getenv ("HOME"))
        if (home[0] != '\0')
            return home;
    if (const char* profile = std::getenv ("USERPROFILE"))
        if (profile[0] != '\0')
            return profile;
    return ".";
}

void writeFloat (std::ostream& out, const char* id, float value)
{
    out << id << '=' << std::hexfloat << value << std::defaultfloat << '\n';
}

void writeInt (std::ostream& out, const char* id, int value)
{
    out << id << '=' << value << '\n';
}

bool parseFloat (const std::string& text, float& value)
{
    if (text.empty())
        return false;
    char* end = nullptr;
    const float v = std::strtof (text.c_str(), &end);
    if (end == text.c_str() || (end != nullptr && *end != '\0') || ! std::isfinite (v))
        return false;
    value = v;
    return true;
}

bool parseInt (const std::string& text, int& value)
{
    float f = 0.f;
    if (! parseFloat (text, f))
        return false;
    value = (int) std::lround (f);
    return true;
}

float clampFloat (float v, float lo, float hi)
{
    return std::clamp (v, lo, hi);
}

int clampInt (int v, int lo, int hi)
{
    return std::clamp (v, lo, hi);
}

bool applyField (Params& p, const std::string& key, const std::string& value, std::string& error)
{
    auto setF = [&] (float& dest, float lo, float hi) {
        float v = 0.f;
        if (! parseFloat (value, v))
        {
            error = "Preset field " + key + " is not a number.";
            return false;
        }
        dest = clampFloat (v, lo, hi);
        return true;
    };
    auto setI = [&] (int& dest, int lo, int hi) {
        int v = 0;
        if (! parseInt (value, v))
        {
            error = "Preset field " + key + " is not a number.";
            return false;
        }
        dest = clampInt (v, lo, hi);
        return true;
    };

    if (key == "vco1Pitch") return setF (p.vco1Pitch, -5.f, 5.f);
    if (key == "vco1Octave") return setI (p.vco1Octave, 0, 5);
    if (key == "vco1Wave") return setI (p.vco1Wave, 0, 6);
    if (key == "vco2Fine") return setF (p.vco2Fine, -5.f, 5.f);
    if (key == "vco2Coarse") return setF (p.vco2Coarse, -12.f, 36.f);
    if (key == "vco2Mode") return setI (p.vco2Mode, 0, 5);
    if (key == "mixer") return setF (p.mixer, 0.f, 10.f);
    if (key == "level") return setF (p.level, 0.f, 10.f);
    if (key == "lfoSpeed") return setF (p.lfoSpeed, 0.f, 10.f);
    if (key == "travelerHP") return setF (p.travelerHP, 0.f, 10.f);
    if (key == "travelerLP") return setF (p.travelerLP, 0.f, 10.f);
    if (key == "bright") return setI (p.bright, 0, 2);
    if (key == "filterLfo") return setI (p.filterLfo, 0, 2);
    if (key == "expandLP") return setI (p.expandLP, 0, 2);
    if (key == "expandHP") return setI (p.expandHP, 0, 2);
    if (key == "attack") return setF (p.attack, 0.f, 10.f);
    if (key == "singing") return setF (p.singing, 0.f, 10.f);
    if (key == "egRange") return setI (p.egRange, 0, 2);
    if (key == "egMode") return setI (p.egMode, 0, 2);
    if (key == "sustainTime") return setI (p.sustainTime, 0, 2);
    if (key == "trigger") return setI (p.trigger, 0, 2);
    if (key == "portamento") return setF (p.portamento, 0.f, 10.f);
    if (key == "portMode") return setI (p.portMode, 0, 2);
    if (key == "bendDir") return setI (p.bendDir, 0, 2);
    if (key == "bendDelay") return setF (p.bendDelay, 0.f, 10.f);
    if (key == "bendSpeed") return setF (p.bendSpeed, 0.f, 10.f);
    if (key == "vibratoMode") return setI (p.vibratoMode, 0, 2);
    if (key == "vibratoDepth") return setF (p.vibratoDepth, 0.f, 10.f);
    if (key == "vibratoSpeed") return setF (p.vibratoSpeed, 0.f, 10.f);
    if (key == "volume") return setF (p.volume, 0.f, 10.f);
    if (key == "age") return setF (p.age, 0.f, 10.f);
    if (key == "velocity") return setF (p.velocity, 0.f, 10.f);
    if (key == "bendRange") return setF (p.bendRange, 0.f, 12.f);
    if (key == "keyTrack") return setF (p.keyTrack, 0.f, 10.f);
    if (key == "pulseWidth") return setF (p.pulseWidth, 0.05f, 0.95f);
    if (key == "notePriority") return setI (p.notePriority, 0, 1);
    if (key == "legato") return setI (p.legato, 0, 1);
    return true; // unknown keys are ignored so later versions still load
}

int requiredFieldCount()
{
    return 37;
}
} // namespace

std::string userPresetDirectory()
{
    if (const char* overrideDir = std::getenv ("ANALOG770_PRESET_DIR"))
        if (overrideDir[0] != '\0')
            return overrideDir;

#if defined (_WIN32)
    const std::string home = homeDirectory();
    return (fs::path (home) / "Documents" / "Relyea" / "Analog770").string();
#elif defined (__APPLE__)
    return (fs::path (homeDirectory()) / "Library" / "Audio" / "Presets" / "Relyea" / "Analog770").string();
#else
    if (const char* xdg = std::getenv ("XDG_CONFIG_HOME"))
        if (xdg[0] != '\0')
            return (fs::path (xdg) / "Relyea" / "Analog770").string();
    return (fs::path (homeDirectory()) / ".config" / "Relyea" / "Analog770").string();
#endif
}

std::string sanitizePresetName (const std::string& raw)
{
    std::string s = trim (raw);
    std::string out;
    out.reserve (s.size());
    for (unsigned char c : s)
    {
        if (c < 32 || c == 127)
            continue;
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"'
            || c == '<' || c == '>' || c == '|')
        {
            out.push_back ('-');
            continue;
        }
        out.push_back ((char) c);
    }
    out = trim (out);
    while (! out.empty() && (out.back() == '.' || out.back() == ' '))
        out.pop_back();
    if (out.size() > 64)
        out.resize (64);
    out = trim (out);
    if (out.empty() || isReservedName (toLower (out)))
        return {};
    return out;
}

bool presetNamesEqual (const std::string& a, const std::string& b)
{
    return toLower (a) == toLower (b);
}

bool isFactoryPresetName (const std::string& name)
{
    for (int i = 0; i < presetCount; ++i)
        if (presetNamesEqual (name, presetName (i)))
            return true;
    return false;
}

std::string presetFilePath (const std::string& directory, const std::string& name)
{
    const std::string clean = sanitizePresetName (name);
    if (clean.empty())
        return {};
    return (fs::path (directory) / (clean + ".an77")).string();
}

bool writePresetFile (const std::string& path, const UserPreset& preset, std::string& error)
{
    const std::string clean = sanitizePresetName (preset.name);
    if (clean.empty())
    {
        error = "Give the preset a name.";
        return false;
    }
    if (isFactoryPresetName (clean))
    {
        error = "Factory programs cannot be overwritten. Choose another name.";
        return false;
    }

    const fs::path dest (path);
    std::error_code ec;
    if (dest.has_parent_path())
        fs::create_directories (dest.parent_path(), ec);

    const fs::path tmp = dest.string() + ".tmp";
    {
        std::ofstream out (tmp, std::ios::binary | std::ios::trunc);
        if (! out)
        {
            error = "Could not write the preset file.";
            return false;
        }
        const Params& p = preset.params;
        out << "Analog770Preset 1\n";
        out << "name=" << clean << '\n';
        writeFloat (out, "vco1Pitch", p.vco1Pitch);
        writeInt (out, "vco1Octave", p.vco1Octave);
        writeInt (out, "vco1Wave", p.vco1Wave);
        writeFloat (out, "vco2Fine", p.vco2Fine);
        writeFloat (out, "vco2Coarse", p.vco2Coarse);
        writeInt (out, "vco2Mode", p.vco2Mode);
        writeFloat (out, "mixer", p.mixer);
        writeFloat (out, "level", p.level);
        writeFloat (out, "lfoSpeed", p.lfoSpeed);
        writeFloat (out, "travelerHP", p.travelerHP);
        writeFloat (out, "travelerLP", p.travelerLP);
        writeInt (out, "bright", p.bright);
        writeInt (out, "filterLfo", p.filterLfo);
        writeInt (out, "expandLP", p.expandLP);
        writeInt (out, "expandHP", p.expandHP);
        writeFloat (out, "attack", p.attack);
        writeFloat (out, "singing", p.singing);
        writeInt (out, "egRange", p.egRange);
        writeInt (out, "egMode", p.egMode);
        writeInt (out, "sustainTime", p.sustainTime);
        writeInt (out, "trigger", p.trigger);
        writeFloat (out, "portamento", p.portamento);
        writeInt (out, "portMode", p.portMode);
        writeInt (out, "bendDir", p.bendDir);
        writeFloat (out, "bendDelay", p.bendDelay);
        writeFloat (out, "bendSpeed", p.bendSpeed);
        writeInt (out, "vibratoMode", p.vibratoMode);
        writeFloat (out, "vibratoDepth", p.vibratoDepth);
        writeFloat (out, "vibratoSpeed", p.vibratoSpeed);
        writeFloat (out, "volume", p.volume);
        writeFloat (out, "age", p.age);
        writeFloat (out, "velocity", p.velocity);
        writeFloat (out, "bendRange", p.bendRange);
        writeFloat (out, "keyTrack", p.keyTrack);
        writeFloat (out, "pulseWidth", p.pulseWidth);
        writeInt (out, "notePriority", p.notePriority);
        writeInt (out, "legato", p.legato);
        out.flush();
        if (! out)
        {
            error = "Could not write the preset file.";
            fs::remove (tmp, ec);
            return false;
        }
    }

    fs::rename (tmp, dest, ec);
    if (ec)
    {
        fs::remove (dest, ec);
        fs::rename (tmp, dest, ec);
    }
    if (ec)
    {
        error = "Could not replace the preset file.";
        fs::remove (tmp, ec);
        return false;
    }
    return true;
}

bool readPresetFile (const std::string& path, UserPreset& preset, std::string& error)
{
    std::ifstream in (path, std::ios::binary);
    if (! in)
    {
        error = "Could not open that preset file.";
        return false;
    }

    std::string line;
    if (! std::getline (in, line))
    {
        error = "That file is not an Analog770 preset.";
        return false;
    }
    if (! line.empty() && line.back() == '\r')
        line.pop_back();
    if (line != "Analog770Preset 1")
    {
        error = "That file is not an Analog770 preset.";
        return false;
    }

    UserPreset loaded;
    loaded.params = Params {};
    int fields = 0;
    bool sawName = false;
    while (std::getline (in, line))
    {
        if (! line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        const auto eq = line.find ('=');
        if (eq == std::string::npos)
        {
            error = "That preset file is damaged.";
            return false;
        }
        const std::string key = line.substr (0, eq);
        const std::string value = line.substr (eq + 1);
        if (key == "name")
        {
            loaded.name = sanitizePresetName (value);
            sawName = true;
            continue;
        }
        const int before = fields;
        if (! applyField (loaded.params, key, value, error))
            return false;
        if (key == "vco1Pitch" || key == "vco1Octave" || key == "vco1Wave" || key == "vco2Fine"
            || key == "vco2Coarse" || key == "vco2Mode" || key == "mixer" || key == "level"
            || key == "lfoSpeed" || key == "travelerHP" || key == "travelerLP" || key == "bright"
            || key == "filterLfo" || key == "expandLP" || key == "expandHP" || key == "attack"
            || key == "singing" || key == "egRange" || key == "egMode" || key == "sustainTime"
            || key == "trigger" || key == "portamento" || key == "portMode" || key == "bendDir"
            || key == "bendDelay" || key == "bendSpeed" || key == "vibratoMode" || key == "vibratoDepth"
            || key == "vibratoSpeed" || key == "volume" || key == "age" || key == "velocity"
            || key == "bendRange" || key == "keyTrack" || key == "pulseWidth" || key == "notePriority"
            || key == "legato")
            ++fields;
        (void) before;
    }

    if (! sawName || loaded.name.empty())
    {
        loaded.name = sanitizePresetName (fs::path (path).stem().string());
    }
    if (loaded.name.empty())
    {
        error = "That preset has no usable name.";
        return false;
    }
    if (fields < requiredFieldCount())
    {
        error = "That preset file is incomplete.";
        return false;
    }
    preset = loaded;
    return true;
}

std::vector<std::string> listUserPresetNames (const std::string& directory)
{
    std::vector<std::string> names;
    std::error_code ec;
    if (! fs::exists (directory, ec) || ! fs::is_directory (directory, ec))
        return names;

    for (const auto& entry : fs::directory_iterator (directory, ec))
    {
        if (ec)
            break;
        if (! entry.is_regular_file (ec))
            continue;
        const auto path = entry.path();
        if (path.extension() != ".an77")
            continue;
        UserPreset preset;
        std::string error;
        if (! readPresetFile (path.string(), preset, error))
            continue;
        names.push_back (preset.name);
    }
    std::sort (names.begin(), names.end(), [] (const std::string& a, const std::string& b)
    {
        return toLower (a) < toLower (b);
    });
    names.erase (std::unique (names.begin(), names.end(), presetNamesEqual), names.end());
    return names;
}

bool saveUserPreset (const std::string& directory, const UserPreset& preset, std::string& error)
{
    const std::string path = presetFilePath (directory, preset.name);
    if (path.empty())
    {
        error = "Give the preset a name.";
        return false;
    }
    UserPreset stored = preset;
    stored.name = sanitizePresetName (preset.name);
    return writePresetFile (path, stored, error);
}

bool loadUserPreset (const std::string& directory, const std::string& name, UserPreset& preset, std::string& error)
{
    const std::string path = presetFilePath (directory, name);
    if (path.empty())
    {
        error = "That preset name is not usable.";
        return false;
    }
    if (! readPresetFile (path, preset, error))
        return false;
    preset.name = sanitizePresetName (name);
    return true;
}

bool deleteUserPreset (const std::string& directory, const std::string& name, std::string& error)
{
    if (isFactoryPresetName (name))
    {
        error = "Factory programs cannot be deleted.";
        return false;
    }
    const std::string path = presetFilePath (directory, name);
    if (path.empty())
    {
        error = "That preset name is not usable.";
        return false;
    }
    std::error_code ec;
    if (! fs::exists (path, ec))
    {
        error = "That preset is already gone.";
        return false;
    }
    if (! fs::remove (path, ec) || ec)
    {
        error = "Could not delete that preset.";
        return false;
    }
    return true;
}

bool paramsEqual (const Params& a, const Params& b)
{
    auto sameF = [] (float x, float y) { return x == y; };
    return sameF (a.vco1Pitch, b.vco1Pitch)
        && a.vco1Octave == b.vco1Octave
        && a.vco1Wave == b.vco1Wave
        && sameF (a.vco2Fine, b.vco2Fine)
        && sameF (a.vco2Coarse, b.vco2Coarse)
        && a.vco2Mode == b.vco2Mode
        && sameF (a.mixer, b.mixer)
        && sameF (a.level, b.level)
        && sameF (a.lfoSpeed, b.lfoSpeed)
        && sameF (a.travelerHP, b.travelerHP)
        && sameF (a.travelerLP, b.travelerLP)
        && a.bright == b.bright
        && a.filterLfo == b.filterLfo
        && a.expandLP == b.expandLP
        && a.expandHP == b.expandHP
        && sameF (a.attack, b.attack)
        && sameF (a.singing, b.singing)
        && a.egRange == b.egRange
        && a.egMode == b.egMode
        && a.sustainTime == b.sustainTime
        && a.trigger == b.trigger
        && sameF (a.portamento, b.portamento)
        && a.portMode == b.portMode
        && a.bendDir == b.bendDir
        && sameF (a.bendDelay, b.bendDelay)
        && sameF (a.bendSpeed, b.bendSpeed)
        && a.vibratoMode == b.vibratoMode
        && sameF (a.vibratoDepth, b.vibratoDepth)
        && sameF (a.vibratoSpeed, b.vibratoSpeed)
        && sameF (a.volume, b.volume)
        && sameF (a.age, b.age)
        && sameF (a.velocity, b.velocity)
        && sameF (a.bendRange, b.bendRange)
        && sameF (a.keyTrack, b.keyTrack)
        && sameF (a.pulseWidth, b.pulseWidth)
        && a.notePriority == b.notePriority
        && a.legato == b.legato;
}

} // namespace an77
