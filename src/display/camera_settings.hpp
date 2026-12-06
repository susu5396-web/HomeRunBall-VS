#pragma once

namespace cameraSettings {
constexpr float fieldOfViewDegrees = 58.f;
constexpr float initialPitchRadians = .785398163f;
constexpr float previewStartZ = -25.f;
constexpr float previewOffset = 32.f;
constexpr float shoulderOffset = .35f;
constexpr float followDistance = 3.5f;
constexpr float followHeightOffset = 0.55f;
constexpr float mouseSensitivity = .0025f;
constexpr float minimumPitch = -.35f;
constexpr float maximumPitch = 1.35f;

inline float aspectRatio(int width, int height) {
    return static_cast<float>(width) / static_cast<float>(height > 0 ? height : 1);
}
}
