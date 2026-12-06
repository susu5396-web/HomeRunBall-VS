#include "game/settings.hpp"

#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

namespace {
std::filesystem::path settingsPath() {
    PWSTR folder = nullptr;
    std::filesystem::path directory;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &folder))) {
        directory = folder;
        CoTaskMemFree(folder);
    } else {
        std::error_code error;
        directory = std::filesystem::temp_directory_path(error);
        if (error)
            return {};
    }
    return directory / L"HomeRunBall" / L"settings.txt";
}
} // namespace

Settings loadSettings() {
    return loadSettings(settingsPath());
}

Settings loadSettings(const std::filesystem::path &file) {
    Settings result;
    std::ifstream input(file);
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream fields(line);
        fields.imbue(std::locale::classic());
        std::string key;
        float value;
        char extra;
        if (!(fields >> key >> value) || !std::isfinite(value) || (fields >> extra))
            continue;
        if (key == "volume")
            result.volume = std::clamp(value, 0.f, 1.f);
    }
    return result;
}

bool saveSettings(const Settings &settings) {
    return saveSettings(settings, settingsPath());
}

bool saveSettings(const Settings &settings, const std::filesystem::path &file) {
    if (file.empty() || !std::isfinite(settings.volume))
        return false;
    std::error_code error;
    if (file.has_parent_path())
        std::filesystem::create_directories(file.parent_path(), error);
    if (error)
        return false;

    // Each writer owns its temporary file until the complete settings are published.
    static std::atomic<unsigned long> sequence{0};
    auto temporary = file;
    temporary += L"." + std::to_wstring(GetCurrentProcessId()) + L"." + std::to_wstring(sequence++) + L".tmp";
    std::ofstream output(temporary);
    output.imbue(std::locale::classic());
    output << std::setprecision(std::numeric_limits<float>::max_digits10)
           << "volume " << std::clamp(settings.volume, 0.f, 1.f) << '\n';
    output.close();
    if (output && MoveFileExW(temporary.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    std::filesystem::remove(temporary, error);
    return false;
}
