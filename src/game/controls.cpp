#include "game/controls.hpp"
#include "display/camera_settings.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>

bool Controls::down(int k) const {
    return glfwGetKey(win, k) == GLFW_PRESS;
}
bool Controls::pressed(int k, bool &wasDown) const {
    bool isDown = down(k);
    bool justPressed = isDown && !wasDown;
    wasDown = isDown;
    return justPressed;
}
void Controls::capture(bool yes) {
    glfwSetInputMode(win, GLFW_CURSOR, yes ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    cursorReady = false;
}
void Controls::mouseLook(float &yaw, float &pitch) {
    double x, y;
    glfwGetCursorPos(win, &x, &y);
    if (cursorReady) {
        // 마우스 이동량만 사용하므로 창 크기와 관계없이 시점을 회전할 수 있다.
        yaw += static_cast<float>(x - lastCursorX) * cameraSettings::mouseSensitivity;
        pitch = std::clamp(pitch + static_cast<float>(y - lastCursorY) * cameraSettings::mouseSensitivity,
                           cameraSettings::minimumPitch, cameraSettings::maximumPitch);
    }
    lastCursorX = x;
    lastCursorY = y;
    cursorReady = true;
}

Actions Controls::actions() {
    return {pressed(GLFW_KEY_ENTER, previous.enter), pressed(GLFW_KEY_ESCAPE, previous.escape),
            pressed(GLFW_KEY_SPACE, previous.jump), pressed(GLFW_KEY_R, previous.respawn),
            pressed(GLFW_KEY_TAB, previous.changeColor), pressed(GLFW_KEY_T, previous.practice)};
}

bool Controls::focused() const {
    return glfwGetWindowAttrib(win, GLFW_FOCUSED) != 0;
}

glm::vec3 Controls::movement(float yaw) const {
    glm::vec3 forward = horizontalForward(yaw), right = glm::cross(forward, {0, 1, 0});
    return safeNormalize(forward * float(down(GLFW_KEY_W) - down(GLFW_KEY_S)) +
                right * float(down(GLFW_KEY_D) - down(GLFW_KEY_A)));
}

bool Controls::sprinting() const {
    return down(GLFW_KEY_LEFT_SHIFT);
}

bool Controls::sliding() const {
    return down(GLFW_KEY_LEFT_CONTROL) || down(GLFW_KEY_C);
}
