#include "game/records.hpp"
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace {
std::wstring formatCentiseconds(long long cs) {
    wchar_t s[64];
    swprintf_s(s, L"%02lld:%02lld.%02lld", cs / 6000, (cs / 100) % 60, cs % 100);
    return s;
}

std::filesystem::path recordPath() {
    PWSTR p = nullptr;
    std::filesystem::path result;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) {
        result = std::filesystem::path(p) / L"HomeRunBall";
        CoTaskMemFree(p);
    } else
        result = std::filesystem::temp_directory_path() / L"HomeRunBall";
    return result / L"records_flow_v2.txt";
}
} // namespace

std::wstring timeText(double t) {
    return formatCentiseconds(static_cast<long long>(t * 100));
}

FinishResult addFinishTime(std::vector<double> &records, double elapsed) {
    FinishResult result;
    if (records.empty()) {
        result.comparison = L"첫 완주 기록";
    } else {
        auto delta = static_cast<long long>(elapsed * 100) - static_cast<long long>(records.front() * 100);
        if (delta < 0)
            result.comparison = L"개인 최고 갱신  ·  " + formatCentiseconds(-delta) + L" 단축";
        else if (delta == 0)
            result.comparison = L"개인 최고와 같은 시간";
        else
            result.comparison = L"개인 최고보다 " + formatCentiseconds(delta) + L" 느림";
    }
    auto pos = std::lower_bound(records.begin(), records.end(), elapsed);
    int row = static_cast<int>(pos - records.begin());
    if (row < 5) {
        records.insert(pos, elapsed);
        if (records.size() > 5)
            records.resize(5);
        result.row = row;
    }
    return result;
}

std::vector<double> readRecords() {
    std::vector<double> r;
    std::ifstream f(recordPath());
    double v;
    while (r.size() < 1000 && f >> v)
        if (std::isfinite(v) && v > 0 && v < 86400)
            r.push_back(v);
    std::sort(r.begin(), r.end());
    if (r.size() > 5)
        r.resize(5);
    return r;
}
bool saveRecords(const std::vector<double> &r) {
    std::error_code ec;
    auto path = recordPath();
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec)
        return false;
    auto tmp = path;
    tmp += L".tmp";
    {
        std::ofstream f(tmp);
        for (double x : r)
            f << std::setprecision(12) << x << '\n';
        if (!f)
            return false;
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}
