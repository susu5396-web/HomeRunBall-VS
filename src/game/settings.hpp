#pragma once

#include <filesystem>

struct Settings {
    float volume = .7f;
};

Settings loadSettings();
Settings loadSettings(const std::filesystem::path &file);
bool saveSettings(const Settings &settings);
bool saveSettings(const Settings &settings, const std::filesystem::path &file);
