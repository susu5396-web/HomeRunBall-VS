#pragma once

#include <random>

struct Color {
    float r, g, b;
};

Color vividColor(std::mt19937 &rng);
