#pragma once
#include <glm/geometric.hpp>
#include <glm/vec3.hpp>
#include <glm/gtc/constants.hpp>
#include <cmath>

inline glm::vec3 safeNormalize(const glm::vec3 &v) {
    if (glm::length(v) <= .0001f)
        return glm::vec3(0.f);
    return glm::normalize(v);
}

inline glm::vec3 horizontalForward(float yaw) {
    return {std::sin(yaw), 0, -std::cos(yaw)};
}
