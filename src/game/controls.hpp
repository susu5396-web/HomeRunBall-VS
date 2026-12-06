#pragma once

#include "core/vector.hpp"

struct GLFWwindow;

struct Actions {
    bool enter, escape, jump, respawn, changeColor, practice;
};

class Controls {
  public:
    explicit Controls(GLFWwindow *window) : win(window) {}
    Actions actions();
    void capture(bool yes);
    void mouseLook(float &yaw, float &pitch);
    bool focused() const;
    glm::vec3 movement(float yaw) const;
    bool jumpHeld() const { return previous.jump; }
    bool sprinting() const;
    bool sliding() const;

  private:
    GLFWwindow *win;
    Actions previous{};
    bool cursorReady = false;
    double lastCursorX = 0, lastCursorY = 0;
    bool down(int k) const;
    bool pressed(int k, bool &wasDown) const;
};
