#include "display/camera.hpp"
#include "display/camera_settings.hpp"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

namespace {
// Intersect the whole boom segment with the solid expanded by the camera clearance.
float hitFraction(glm::vec3 start, glm::vec3 delta, const Platform &solid) {
    start.y -= solid.slopeZ * (start.z - solid.p.z);
    delta.y -= solid.slopeZ * delta.z;
    float enter = 0, leave = 1;
    auto slab = [&](float origin, float step, float center, float size) {
        float extent = size * .5f + .16f;
        float offset = center - origin;
        if (std::abs(step) < .000001f)
            return std::abs(offset) <= extent;
        float a = (offset - extent) / step, b = (offset + extent) / step;
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
        return enter <= leave;
    };
    if (slab(start.x, delta.x, solid.p.x, solid.s.x) &&
        slab(start.y, delta.y, solid.p.y, solid.s.y) &&
        slab(start.z, delta.z, solid.p.z, solid.s.z))
        return std::max(0.f, enter - .002f);
    return 1;
}
} // namespace

CameraView shoulderView(glm::vec3 pivot, float yaw, float pitch, const std::vector<Platform> &map,
                        const std::vector<Platform> &walls) {
    const glm::vec3 forward = horizontalForward(yaw);
    const glm::vec3 right = glm::cross(forward, glm::vec3(0, 1, 0));
    const glm::vec3 direction = forward * std::cos(pitch) - glm::vec3(0, std::sin(pitch), 0);
    auto clearance = [&](glm::vec3 delta) {
        float fraction = 1;
        for (const auto &solid : map)
            fraction = std::min(fraction, hitFraction(pivot, delta, solid));
        for (const auto &solid : walls)
            fraction = std::min(fraction, hitFraction(pivot, delta, solid));
        return fraction;
    };
    // Tuck the shoulder inward beside a wall before shortening the rear boom.
    glm::vec3 shoulder = right * cameraSettings::shoulderOffset;
    glm::vec3 boom = shoulder * clearance(shoulder) - direction * cameraSettings::followDistance +
                     glm::vec3{0, cameraSettings::followHeightOffset, 0};
    return {pivot + boom * clearance(boom), direction};
}

glm::mat4 worldProjection(float fovDegrees, int width, int height) {
    const float aspect = cameraSettings::aspectRatio(width, height);
    return glm::perspective(glm::radians(fovDegrees), aspect, .04f, 300.f);
}

glm::mat4 hudProjection() {
    return glm::ortho(0.f, 1280.f, 800.f, 0.f, -1.f, 1.f);
}

glm::mat4 slopeTransform(const Platform &b) {
    glm::mat4 transform(1);
    transform[2][1] = b.slopeZ;
    transform[3][1] = -b.slopeZ * b.p.z;
    return transform;
}
