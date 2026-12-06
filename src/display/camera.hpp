#pragma once
#include "game/world.hpp"
#include <glm/mat4x4.hpp>

struct CameraView {
    glm::vec3 eye{0.f}, direction{0.f};
};

CameraView shoulderView(glm::vec3 pivot, float yaw, float pitch, const std::vector<Platform> &map,
                        const std::vector<Platform> &walls);

glm::mat4 worldProjection(float fovDegrees, int width, int height);
glm::mat4 hudProjection();
glm::mat4 slopeTransform(const Platform &platform);
