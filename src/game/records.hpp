#pragma once

#include <string>
#include <vector>

struct FinishResult {
    std::wstring comparison;
    int row = -1;
};

FinishResult addFinishTime(std::vector<double> &records, double elapsed);
std::wstring timeText(double t);
std::vector<double> readRecords();
bool saveRecords(const std::vector<double> &records);
