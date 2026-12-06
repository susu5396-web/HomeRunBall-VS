#include "core/color.hpp"
#include <cmath>

Color vividColor(std::mt19937 &rng) {
    // HSV keeps every random result bright and saturated, avoiding muddy greys or dark colours.
    std::uniform_real_distribution<float> hue(0.f, 1.f);
    std::uniform_real_distribution<float> saturation(.78f, .96f);
    std::uniform_real_distribution<float> value(.90f, 1.f);
    float h = hue(rng) * 6.f, s = saturation(rng), v = value(rng);
    float chroma = v * s;
    float x = chroma * (1.f - std::abs(std::fmod(h, 2.f) - 1.f));
    float m = v - chroma;
    Color c;
    if (h < 1.f)
        c = {chroma, x, 0};
    else if (h < 2.f)
        c = {x, chroma, 0};
    else if (h < 3.f)
        c = {0, chroma, x};
    else if (h < 4.f)
        c = {0, x, chroma};
    else if (h < 5.f)
        c = {x, 0, chroma};
    else
        c = {chroma, 0, x};
    return {c.r + m, c.g + m, c.b + m};
}
