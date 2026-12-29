#pragma once

#include "Params.h"

#include <string>
#include <vector>

namespace an77
{

struct UserPreset
{
    std::string name;
    Params params;
};

// Per-user folder that survives project changes.
// macOS: ~/Library/Audio/Presets/Relyea/Analog770
// Windows: Documents/Relyea/Analog770
// Linux: ~/.config/Relyea/Analog770
std::string userPresetDirectory();

std::string sanitizePresetName (const std::string& raw);
bool isFactoryPresetName (const std::string& name);
bool presetNamesEqual (const std::string& a, const std::string& b);

std::string presetFilePath (const std::string& directory, const std::string& name);

bool writePresetFile (const std::string& path, const UserPreset& preset, std::string& error);
bool readPresetFile (const std::string& path, UserPreset& preset, std::string& error);

std::vector<std::string> listUserPresetNames (const std::string& directory);
bool saveUserPreset (const std::string& directory, const UserPreset& preset, std::string& error);
bool loadUserPreset (const std::string& directory, const std::string& name, UserPreset& preset, std::string& error);
bool deleteUserPreset (const std::string& directory, const std::string& name, std::string& error);

bool paramsEqual (const Params& a, const Params& b);

} // namespace an77
