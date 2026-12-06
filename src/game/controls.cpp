#include "game/controls.hpp"
#include <GLFW/glfw3.h>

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
